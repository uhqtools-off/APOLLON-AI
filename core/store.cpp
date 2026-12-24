#include "core/store.hpp"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <vector>

#include "core/defaults.hpp"
#include "core/groq.hpp"
#include "core/text.hpp"

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace apollon {

namespace {

const char* const kDocumentNames[Store::kDocumentCount] = {
    "config.json", "conversations.json", "memory.json",
    "plugins.json", "activity.json", "user.json",
};

const char* const kFallbackLanguage = "fr";
const char* const kAllowedLanguages[3] = {"fr", "en", "es"};

int make_dir(const std::string& path) {
#ifdef _WIN32
    return _mkdir(path.c_str());
#else
    return mkdir(path.c_str(), 0777);
#endif
}

enum class ReadStatus { Ok, Missing, Error };

constexpr std::size_t kMaxDocumentBytes = 16u * 1024u * 1024u;

ReadStatus read_file(const std::string& path, std::string* out, std::size_t max_bytes) {
    std::FILE* file = std::fopen(path.c_str(), "rb");
    if (file == nullptr) {
        return ReadStatus::Missing;
    }
    std::string data;
    char buf[4096];
    bool too_big = false;
    for (;;) {
        const std::size_t n = std::fread(buf, 1, sizeof(buf), file);
        if (n == 0) {
            break;
        }
        if (data.size() + n > max_bytes) {
            too_big = true;
            break;
        }
        data.append(buf, n);
    }
    const bool failed = std::ferror(file) != 0;
    std::fclose(file);
    if (too_big || failed) {
        return ReadStatus::Error;
    }
    *out = std::move(data);
    return ReadStatus::Ok;
}

bool write_file_raw(const std::string& path, const std::string& data) {
    std::FILE* file = std::fopen(path.c_str(), "wb");
    if (file == nullptr) {
        return false;
    }
    const bool ok = std::fwrite(data.data(), 1, data.size(), file) == data.size() && std::fflush(file) == 0;
    const bool closed = std::fclose(file) == 0;
    return ok && closed;
}

bool file_exists(const std::string& path) {
    std::FILE* file = std::fopen(path.c_str(), "rb");
    if (file == nullptr) {
        return false;
    }
    std::fclose(file);
    return true;
}

// Copie en flux (sans charger tout le fichier en memoire), pour sauvegarder un document trop gros.
bool copy_file_stream(const std::string& from, const std::string& to) {
    std::FILE* in = std::fopen(from.c_str(), "rb");
    if (in == nullptr) {
        return false;
    }
    std::FILE* out = std::fopen(to.c_str(), "wb");
    if (out == nullptr) {
        std::fclose(in);
        return false;
    }
    char buf[65536];
    bool ok = true;
    for (;;) {
        const std::size_t n = std::fread(buf, 1, sizeof(buf), in);
        if (n == 0) {
            if (std::ferror(in) != 0) {
                ok = false;
            }
            break;
        }
        if (std::fwrite(buf, 1, n, out) != n) {
            ok = false;
            break;
        }
    }
    if (std::fflush(out) != 0) {
        ok = false;
    }
    if (std::fclose(out) != 0) {
        ok = false;
    }
    std::fclose(in);
    if (!ok) {
        std::remove(to.c_str());
    }
    return ok;
}

bool replace_file(const std::string& from, const std::string& to) {
#ifdef _WIN32
    return MoveFileExA(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return std::rename(from.c_str(), to.c_str()) == 0;
#endif
}

bool write_file_atomic(const std::string& path, const std::string& data) {
    const std::string tmp = path + ".tmp";
    if (!write_file_raw(tmp, data)) {
        std::remove(tmp.c_str());
        return false;
    }
    if (!replace_file(tmp, path)) {
        std::remove(tmp.c_str());
        return false;
    }
    return true;
}

bool is_int(const Json* value) {
    return value != nullptr && value->is_number();
}

bool is_string_or_null(const Json* value) {
    return value != nullptr && (value->is_string() || value->is_null());
}

bool is_object(const Json* value) {
    return value != nullptr && value->is_object();
}

}  // namespace

Store::Store(Log* log, std::string base_override) : log_(log), base_override_(std::move(base_override)) {}

const char* Store::document_name(int index) {
    if (index < 0 || index >= kDocumentCount) {
        return "";
    }
    return kDocumentNames[index];
}

std::string Store::join(const std::string& a, const std::string& b) {
    if (a.empty()) {
        return b;
    }
    if (b.empty()) {
        return a;
    }
    const char last = a[a.size() - 1];
    if (last == '/' || last == '\\') {
        return a + b;
    }
    return a + "/" + b;
}

void Store::note(const std::string& text) {
    if (log_ != nullptr) {
        log_->line("APOLLON store: " + text);
    }
}

bool Store::ensure_writable_dir(const std::string& dir, std::string* error) {
    if (dir.empty()) {
        if (error != nullptr) {
            *error = "chemin vide";
        }
        return false;
    }
    if (make_dir(dir) != 0) {
        const int err = errno;
        if (err != EEXIST) {
            if (error != nullptr) {
                *error = strprintf("creation de %s impossible (errno=%d)", dir.c_str(), err);
            }
            return false;
        }
        // EEXIST : le dossier existe deja, on verifie qu'il est utilisable.
    }
    const std::string probe = join(dir, ".apollon_write_test");
    if (!write_file_raw(probe, "ok")) {
        if (error != nullptr) {
            *error = "ecriture impossible dans " + dir;
        }
        return false;
    }
    std::remove(probe.c_str());
    return true;
}

Json Store::default_doc(int index) const {
    const std::string now = utc_now_iso(unix_now());
    Json data = Json::object();
    switch (index) {
        case 0: {
            data.set("language", Json("fr"));
            data.set("theme", Json("apollon-dark"));
            Json groq = Json::object();
            groq.set("default_model", Json(kDefaultModel));
            groq.set("default_key_applied", Json(false));
            data.set("groq", groq);
            Json probe = Json::object();
            probe.set("boot_count", Json(0));
            probe.set("last_boot_at", Json());
            probe.set("last_boot_id", Json());
            probe.set("previous_boot_id", Json());
            probe.set("last_https", Json());
            data.set("probe", probe);
            break;
        }
        case 1:
            data.set("items", Json::array());
            break;
        case 2:
            data.set("notes", Json::array());
            break;
        case 3:
            data.set("enabled", Json::array());
            data.set("disabled", Json::array());
            break;
        case 4:
            data.set("events", Json::array());
            break;
        case 5:
            data.set("preferred_name", Json());
            data.set("timezone", Json("Europe/Paris"));
            break;
        default:
            break;
    }
    Json doc = Json::object();
    doc.set("schema_version", Json(1));
    doc.set("updated_at", Json(now));
    doc.set("data", std::move(data));
    return doc;
}

bool Store::validate(int index, const Json& doc) const {
    if (!doc.is_object()) {
        return false;
    }
    const Json* version = doc.find("schema_version");
    if (version == nullptr || version->as_int(-1) != 1) {
        return false;
    }
    const Json* updated = doc.find("updated_at");
    if (updated == nullptr || !updated->is_string() || trim(updated->as_string()).empty()) {
        return false;
    }
    const Json* data = doc.find("data");
    if (!is_object(data)) {
        return false;
    }
    switch (index) {
        case 0: {
            const Json* language = data->find("language");
            const Json* theme = data->find("theme");
            const Json* groq = data->find("groq");
            const Json* probe = data->find("probe");
            if (language == nullptr || !language->is_string() || trim(language->as_string()).empty()) {
                return false;
            }
            if (theme == nullptr || !theme->is_string() || trim(theme->as_string()).empty()) {
                return false;
            }
            if (!is_object(groq) || !is_string_or_null(groq->find("default_model"))) {
                return false;
            }
            const Json* key_applied = groq->find("default_key_applied");
            if (key_applied != nullptr && !key_applied->is_bool()) {
                return false;
            }
            if (!is_object(probe)) {
                return false;
            }
            const Json* boot_count = probe->find("boot_count");
            if (!is_int(boot_count) || boot_count->as_int(-1) < 0) {
                return false;
            }
            if (!is_string_or_null(probe->find("last_boot_at")) ||
                !is_string_or_null(probe->find("last_boot_id")) ||
                !is_string_or_null(probe->find("previous_boot_id"))) {
                return false;
            }
            const Json* last_https = probe->find("last_https");
            if (last_https == nullptr || !(last_https->is_object() || last_https->is_null())) {
                return false;
            }
            return true;
        }
        case 1:
            return data->find("items") != nullptr && data->find("items")->is_array();
        case 2:
            return data->find("notes") != nullptr && data->find("notes")->is_array();
        case 3:
            return data->find("enabled") != nullptr && data->find("enabled")->is_array() &&
                   data->find("disabled") != nullptr && data->find("disabled")->is_array();
        case 4:
            return data->find("events") != nullptr && data->find("events")->is_array();
        case 5: {
            const Json* name = data->find("preferred_name");
            const Json* tz = data->find("timezone");
            return name != nullptr && (name->is_string() || name->is_null()) && tz != nullptr && tz->is_string();
        }
        default:
            return false;
    }
}

bool Store::save(int index, std::string* error) {
    Json& doc = docs_[index];
    doc.set("updated_at", Json(utc_now_iso(unix_now())));
    const std::string path = join(runtime_dir_, kDocumentNames[index]);
    if (!write_file_atomic(path, doc.dump(2) + "\n")) {
        if (error != nullptr) {
            *error = "ecriture impossible : " + path;
        }
        return false;
    }
    return true;
}

bool Store::backup_document(int index, const std::string& source_path, const std::string* raw) {
    const std::string name = kDocumentNames[index];
    const std::string backup_dir = join(runtime_dir_, "backups");
    const std::string stamp = std::to_string(static_cast<long long>(unix_now()));
    std::string backup = join(backup_dir, name + "." + stamp + ".bak");
    for (int suffix = 2; suffix < 100 && file_exists(backup); ++suffix) {
        backup = join(backup_dir, name + "." + stamp + "-" + std::to_string(suffix) + ".bak");
    }
    if (raw != nullptr) {
        return write_file_raw(backup, *raw);
    }
    return copy_file_stream(source_path, backup);
}

bool Store::load_or_create(int index, std::string* error) {
    const std::string name = kDocumentNames[index];
    const std::string path = join(runtime_dir_, name);
    std::string raw;
    const ReadStatus status = read_file(path, &raw, kMaxDocumentBytes);
    if (status == ReadStatus::Ok) {
        Json doc;
        if (Json::parse(raw, &doc) && validate(index, doc)) {
            docs_[index] = std::move(doc);
            ++docs_ok_;
            return true;
        }
        // Document corrompu : sauvegarde integrale puis recreation.
        if (!backup_document(index, path, &raw)) {
            if (error != nullptr) {
                *error = "sauvegarde de " + name + " impossible";
            }
            note(name + " invalide, sauvegarde impossible : document conserve");
            return false;
        }
        note(name + " invalide, sauvegarde .bak puis recreation");
    } else if (status == ReadStatus::Error) {
        // Fichier present mais illisible ou > 16 Mio : copie en flux avant toute reecriture.
        if (!backup_document(index, path, nullptr)) {
            if (error != nullptr) {
                *error = "sauvegarde de " + name + " impossible";
            }
            note(name + " illisible ou trop volumineux, sauvegarde impossible : document conserve");
            return false;
        }
        note(name + " illisible ou trop volumineux, copie .bak puis recreation");
    }
    docs_[index] = default_doc(index);
    if (!save(index, error)) {
        return false;
    }
    ++docs_ok_;
    return true;
}

bool Store::roundtrip(std::string* error) {
    const std::string path = join(runtime_dir_, "_roundtrip.json");
    Json value = Json::object();
    value.set("marker", Json("apollon-cxx"));
    value.set("value", Json(1));
    Json nested = Json::object();
    nested.set("ok", Json(true));
    value.set("nested", nested);
    if (!write_file_atomic(path, value.dump(0))) {
        if (error != nullptr) {
            *error = "roundtrip : ecriture impossible";
        }
        return false;
    }
    std::string raw;
    Json back;
    if (read_file(path, &raw, 65536) != ReadStatus::Ok || !Json::parse(raw, &back) || back != value) {
        if (error != nullptr) {
            *error = "roundtrip : relecture impossible ou differente";
        }
        std::remove(path.c_str());
        return false;
    }
    value.set("value", Json(2));
    if (!write_file_atomic(path, value.dump(0))) {
        if (error != nullptr) {
            *error = "roundtrip : seconde ecriture impossible";
        }
        return false;
    }
    raw.clear();
    Json again;
    if (read_file(path, &raw, 65536) != ReadStatus::Ok || !Json::parse(raw, &again) || again != value) {
        if (error != nullptr) {
            *error = "roundtrip : second contenu relu different";
        }
        std::remove(path.c_str());
        return false;
    }
    std::remove(path.c_str());
    return true;
}

bool Store::prepare(std::string* error) {
    ready_ = false;
    docs_ok_ = 0;
    roundtrip_ok_ = false;
    used_fallback_ = false;
    error_.clear();

    std::vector<std::string> candidates;
    if (!base_override_.empty()) {
        candidates.push_back(base_override_);
    } else {
        candidates.push_back("/data/apollon");
        candidates.push_back("/temp/apollon");
    }

    std::string last_error = "aucun emplacement essaye";
    bool found = false;
    for (const std::string& candidate : candidates) {
        std::string why;
        if (!ensure_writable_dir(candidate, &why)) {
            last_error = why;
            note("emplacement refuse : " + why);
            continue;
        }
        const std::string logs = join(candidate, "logs");
        const std::string runtime = join(candidate, "runtime");
        const std::string backups = join(runtime, "backups");
        if (!ensure_writable_dir(logs, &why) || !ensure_writable_dir(runtime, &why) || !ensure_writable_dir(backups, &why)) {
            last_error = why;
            note("sous-dossier refuse : " + why);
            continue;
        }
        base_dir_ = candidate;
        runtime_dir_ = runtime;
        log_path_ = join(logs, "runtime.log");
        used_fallback_ = base_override_.empty() && candidate != "/data/apollon";
        if (log_ != nullptr) {
            log_->set_path(log_path_);
        }
        found = true;
        break;
    }
    if (!found) {
        error_ = last_error;
        if (error != nullptr) {
            *error = last_error;
        }
        return false;
    }

    bool all_ok = true;
    std::string first_error;
    std::string why;
    for (int i = 0; i < kDocumentCount; ++i) {
        if (!load_or_create(i, &why)) {
            all_ok = false;
            if (first_error.empty()) {
                first_error = why;
            }
        }
    }
    if (all_ok && !migrate_defaults(&why)) {
        all_ok = false;
        first_error = why;
    }
    why.clear();
    roundtrip_ok_ = roundtrip(&why);
    if (!roundtrip_ok_ && first_error.empty()) {
        first_error = why;
    }
    if (!all_ok || !roundtrip_ok_) {
        error_ = first_error.empty() ? "controle du stockage impossible" : first_error;
        if (error != nullptr) {
            *error = error_;
        }
        return false;
    }
    ready_ = true;
    return true;
}

bool Store::append_event(const Json& event, std::string* error) {
    if (!ready_) {
        if (error != nullptr) {
            *error = "stockage non pret";
        }
        return false;
    }
    Json& activity = docs_[4];
    Json* data = activity.find("data");
    if (data == nullptr) {
        if (error != nullptr) {
            *error = "activity.json invalide";
        }
        return false;
    }
    Json* events = data->find("events");
    if (events == nullptr || !events->is_array()) {
        data->set("events", Json::array());
        events = data->find("events");
    }
    events->push(event);
    while (events->items().size() > 300) {
        events->items().erase(events->items().begin());
    }
    return save(4, error);
}

bool Store::start_boot(uint64_t entropy, std::string* error) {
    if (!ready_) {
        if (error != nullptr) {
            *error = error_.empty() ? "stockage non pret" : error_;
        }
        return false;
    }
    Json& config = docs_[0];
    Json* data = config.find("data");
    Json* probe = data != nullptr ? data->find("probe") : nullptr;
    if (probe == nullptr || !probe->is_object()) {
        if (error != nullptr) {
            *error = "config.json invalide";
        }
        return false;
    }
    const long long boot = probe->find("boot_count") != nullptr ? probe->find("boot_count")->as_int(0) : 0;
    const Json* last_id = probe->find("last_boot_id");
    const std::string previous = (last_id != nullptr && last_id->is_string()) ? last_id->as_string() : std::string();
    const Json* old_https = probe->find("last_https");
    const Json saved_https = old_https != nullptr ? *old_https : Json();

    const uint64_t now = unix_now();
    const uint64_t seed = entropy ^ (now * 0x9E3779B97F4A7C15ull) ^ static_cast<uint64_t>(boot + 1);
    const std::string id = random_hex(seed, 6);

    Json next = Json::object();
    next.set("boot_count", Json(boot + 1));
    next.set("last_boot_at", Json(utc_now_iso(now)));
    next.set("last_boot_id", Json(id));
    next.set("previous_boot_id", previous.empty() ? Json() : Json(previous));
    next.set("last_https", saved_https);
    data->set("probe", next);
    if (!save(0, error)) {
        return false;
    }
    boot_count_ = static_cast<int>(boot + 1);
    boot_id_ = id;
    previous_boot_id_ = previous;
    last_boot_at_ = utc_now_iso(now);

    // Memes types d'evenements que la version precedente : probe_boot, probe_roundtrip, probe_https.
    Json event = Json::object();
    event.set("kind", Json("probe_boot"));
    event.set("at", Json(last_boot_at_));
    event.set("boot_count", Json(boot_count_));
    event.set("boot_id", Json(boot_id_));
    event.set("previous_boot_id", previous.empty() ? Json() : Json(previous));
    std::string event_error;
    if (!append_event(event, &event_error)) {
        note("evenement probe_boot non enregistre : " + event_error);
    }
    Json roundtrip_event = Json::object();
    roundtrip_event.set("kind", Json("probe_roundtrip"));
    roundtrip_event.set("at", Json(last_boot_at_));
    roundtrip_event.set("ok", Json(roundtrip_ok_));
    roundtrip_event.set("documents", Json(docs_ok_));
    if (!append_event(roundtrip_event, &event_error)) {
        note("evenement probe_roundtrip non enregistre : " + event_error);
    }
    return true;
}

bool Store::record_https(const HttpRecord& record, std::string* error) {
    if (!ready_) {
        if (error != nullptr) {
            *error = error_.empty() ? "stockage non pret" : error_;
        }
        return false;
    }
    Json& config = docs_[0];
    Json* data = config.find("data");
    Json* probe = data != nullptr ? data->find("probe") : nullptr;
    if (probe == nullptr || !probe->is_object()) {
        if (error != nullptr) {
            *error = "config.json invalide";
        }
        return false;
    }
    const std::string at = record.checked_at.empty() ? utc_now_iso(unix_now()) : record.checked_at;
    Json last = Json::object();
    last.set("checked_at", Json(at));
    last.set("ok", Json(record.ok));
    last.set("tls_reached", Json(record.tls_reached));
    last.set("outcome", Json(record.outcome));
    last.set("status_code", record.has_status ? Json(record.status_code) : Json());
    last.set("latency_ms", record.has_latency ? Json(record.latency_ms) : Json());
    last.set("key_present", Json(record.key_present));
    probe->set("last_https", std::move(last));
    if (!save(0, error)) {
        return false;
    }
    Json event = Json::object();
    event.set("kind", Json("probe_https"));
    event.set("at", Json(at));
    event.set("ok", Json(record.ok));
    event.set("outcome", Json(record.outcome));
    event.set("tls_reached", Json(record.tls_reached));
    event.set("status_code", record.has_status ? Json(record.status_code) : Json());
    event.set("latency_ms", record.has_latency ? Json(record.latency_ms) : Json());
    event.set("key_present", Json(record.key_present));
    std::string event_error;
    if (!append_event(event, &event_error)) {
        note("evenement probe_https non enregistre : " + event_error);
    }
    return true;
}

bool Store::last_https(HttpRecord* out) const {
    if (!ready_ || out == nullptr) {
        return false;
    }
    const Json* data = docs_[0].find("data");
    const Json* probe = data != nullptr ? data->find("probe") : nullptr;
    const Json* last = probe != nullptr ? probe->find("last_https") : nullptr;
    if (last == nullptr || !last->is_object()) {
        return false;
    }
    HttpRecord rec;
    if (const Json* v = last->find("checked_at")) {
        rec.checked_at = v->as_string();
    }
    if (const Json* v = last->find("outcome")) {
        rec.outcome = v->as_string();
    }
    if (const Json* v = last->find("ok")) {
        rec.ok = v->as_bool(false);
    }
    if (const Json* v = last->find("tls_reached")) {
        rec.tls_reached = v->as_bool(false);
    }
    if (const Json* v = last->find("key_present")) {
        rec.key_present = v->as_bool(false);
    }
    if (const Json* v = last->find("status_code"); v != nullptr && v->is_number()) {
        rec.status_code = static_cast<int>(v->as_int(0));
        rec.has_status = true;
    }
    if (const Json* v = last->find("latency_ms"); v != nullptr && v->is_number()) {
        rec.latency_ms = static_cast<int>(v->as_int(0));
        rec.has_latency = true;
    }
    *out = rec;
    return true;
}

bool Store::migrate_defaults(std::string* error) {
    Json* data = docs_[0].find("data");
    Json* groq = data != nullptr ? data->find("groq") : nullptr;
    if (groq == nullptr || !groq->is_object()) {
        return true;
    }
    bool changed = false;
    const Json* model = groq->find("default_model");
    const std::string value = (model != nullptr && model->is_string()) ? trim(model->as_string()) : std::string();
    // Ancienne valeur par defaut (0.50 a 0.52) ou vide : migre vers le modele courant.
    if (value.empty() || value == "llama-3.3-70b-versatile") {
        groq->set("default_model", Json(kDefaultModel));
        changed = true;
    }
    if (groq->find("default_key_applied") == nullptr) {
        groq->set("default_key_applied", Json(false));
        changed = true;
    }
    if (changed && !save(0, error)) {
        return false;
    }
    return true;
}

std::string Store::default_model() const {
    if (!ready_) {
        return std::string(kDefaultModel);
    }
    const Json* data = docs_[0].find("data");
    const Json* groq = data != nullptr ? data->find("groq") : nullptr;
    const Json* model = groq != nullptr ? groq->find("default_model") : nullptr;
    if (model == nullptr || !model->is_string()) {
        return std::string(kDefaultModel);
    }
    const std::string value = trim(model->as_string());
    return value.empty() ? std::string(kDefaultModel) : value;
}

bool Store::default_key_applied() const {
    if (!ready_) {
        return false;
    }
    const Json* data = docs_[0].find("data");
    const Json* groq = data != nullptr ? data->find("groq") : nullptr;
    const Json* applied = groq != nullptr ? groq->find("default_key_applied") : nullptr;
    return applied != nullptr && applied->is_bool() && applied->as_bool(false);
}

bool Store::set_default_key_applied(bool value, std::string* error) {
    if (!ready_) {
        if (error != nullptr) {
            *error = error_.empty() ? "stockage non pret" : error_;
        }
        return false;
    }
    Json* data = docs_[0].find("data");
    Json* groq = data != nullptr ? data->find("groq") : nullptr;
    if (groq == nullptr || !groq->is_object()) {
        if (error != nullptr) {
            *error = "config.json invalide";
        }
        return false;
    }
    groq->set("default_key_applied", Json(value));
    return save(0, error);
}

bool Store::install_default_key(const std::string& key_path, const std::string& default_key, bool* installed,
                                std::string* error) {
    if (installed != nullptr) {
        *installed = false;
    }
    if (default_key.empty() || !valid_api_key(default_key)) {
        return true;
    }
    if (!ready_) {
        return true;
    }
    if (default_key_applied()) {
        return true;
    }
    std::string existing = read_key_file(key_path);
    const bool has_key = !existing.empty();
    wipe_string(existing);
    if (!has_key) {
        std::string write_error;
        if (!write_key_file(key_path, default_key, &write_error)) {
            if (error != nullptr) {
                *error = write_error;
            }
            return false;
        }
        if (installed != nullptr) {
            *installed = true;
        }
    }
    // Marqueur persistant : une cle supprimee ensuite n'est jamais reinstallee.
    return set_default_key_applied(true, error);
}

std::string Store::language() const {
    if (!ready_) {
        return std::string(kFallbackLanguage);
    }
    const Json* data = docs_[0].find("data");
    const Json* language = data != nullptr ? data->find("language") : nullptr;
    if (language == nullptr || !language->is_string()) {
        return std::string(kFallbackLanguage);
    }
    const std::string value = language->as_string();
    for (const char* allowed : kAllowedLanguages) {
        if (value == allowed) {
            return value;
        }
    }
    return std::string(kFallbackLanguage);
}

bool Store::set_language(const std::string& code, std::string* error) {
    if (!ready_) {
        if (error != nullptr) {
            *error = error_.empty() ? "stockage non pret" : error_;
        }
        return false;
    }
    bool allowed = false;
    for (const char* value : kAllowedLanguages) {
        if (code == value) {
            allowed = true;
        }
    }
    if (!allowed) {
        if (error != nullptr) {
            *error = "langue non prise en charge";
        }
        return false;
    }
    Json* data = docs_[0].find("data");
    if (data == nullptr || !data->is_object()) {
        if (error != nullptr) {
            *error = "config.json invalide";
        }
        return false;
    }
    data->set("language", Json(code));
    if (!save(0, error)) {
        return false;
    }
    Json event = Json::object();
    event.set("kind", Json("language_changed"));
    event.set("at", Json(utc_now_iso(unix_now())));
    event.set("language", Json(code));
    std::string event_error;
    if (!append_event(event, &event_error)) {
        note("evenement language_changed non enregistre : " + event_error);
    }
    return true;
}

const Json* Store::activity_events() const {
    if (!ready_) {
        return nullptr;
    }
    const Json* data = docs_[4].find("data");
    const Json* events = data != nullptr ? data->find("events") : nullptr;
    if (events == nullptr || !events->is_array()) {
        return nullptr;
    }
    return events;
}

int Store::activity_count() const {
    const Json* events = activity_events();
    return events != nullptr ? static_cast<int>(events->items().size()) : 0;
}

bool tls_debug_file_active(const std::string& base_dir) {
    if (base_dir.empty()) {
        return false;
    }
    std::FILE* file = std::fopen(Store::join(base_dir, "insecure_tls_debug.txt").c_str(), "rb");
    if (file == nullptr) {
        return false;
    }
    char buf[64];
    const std::size_t n = std::fread(buf, 1, sizeof(buf), file);
    std::fclose(file);
    std::string text(buf, n);
    for (char& ch : text) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (c >= 'A' && c <= 'Z') {
            ch = static_cast<char>(c - 'A' + 'a');
        }
    }
    return text.find("oui") != std::string::npos || text.find('1') != std::string::npos;
}

}  // namespace apollon
