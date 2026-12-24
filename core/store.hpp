// Stockage JSON persistant : memes fichiers et meme schema que la version precedente.
//   <base>/runtime/{config,conversations,memory,plugins,activity,user}.json
//   <base>/logs/runtime.log
// Base : /data/apollon, secours /temp/apollon (ou dossier impose par les tests).
#pragma once

#include <string>

#include "core/json.hpp"
#include "core/log.hpp"

namespace apollon {

struct HttpRecord {
    std::string checked_at;
    std::string outcome;
    bool ok = false;
    bool tls_reached = false;
    bool key_present = false;
    int status_code = 0;
    bool has_status = false;
    int latency_ms = 0;
    bool has_latency = false;
};

class Store {
public:
    static constexpr int kDocumentCount = 6;

    explicit Store(Log* log = nullptr, std::string base_override = std::string());

    // Choisit la base, cree les dossiers, charge/valide les 6 documents, teste un aller-retour.
    bool prepare(std::string* error);
    bool ready() const { return ready_; }
    bool used_fallback() const { return used_fallback_; }
    const std::string& base_dir() const { return base_dir_; }
    const std::string& runtime_dir() const { return runtime_dir_; }
    const std::string& log_path() const { return log_path_; }
    const std::string& error() const { return error_; }
    int documents_count() const { return docs_ok_; }
    bool roundtrip_ok() const { return roundtrip_ok_; }

    // Incremente le compteur de demarrage, ecrit config.json et un evenement d'activite.
    bool start_boot(uint64_t entropy, std::string* error);
    int boot_count() const { return boot_count_; }
    const std::string& boot_id() const { return boot_id_; }
    const std::string& previous_boot_id() const { return previous_boot_id_; }
    const std::string& last_boot_at() const { return last_boot_at_; }

    // Enregistre le dernier test HTTPS dans config.json et activity.json.
    bool record_https(const HttpRecord& record, std::string* error);
    bool last_https(HttpRecord* out) const;
    bool append_event(const Json& event, std::string* error);

    // Langue de l'interface ("fr", "en" ou "es") stockee dans config.json.
    std::string language() const;
    bool set_language(const std::string& code, std::string* error);

    // Modele Groq par defaut (config.json data.groq.default_model, sinon kDefaultModel).
    std::string default_model() const;

    // Vrai si la cle API par defaut a deja ete installee (ou si l'utilisateur l'a supprimee).
    bool default_key_applied() const;
    bool set_default_key_applied(bool value, std::string* error);

    // Installe une cle API par defaut dans key_path, une seule fois et seulement si aucune cle
    // n'existe deja. N'ecrit jamais la cle dans *error. *installed = true si le fichier a ete cree.
    bool install_default_key(const std::string& key_path, const std::string& default_key, bool* installed,
                             std::string* error);

    // Evenements reels de activity.json (plus recents a la fin), nullptr si indisponible.
    const Json* activity_events() const;
    int activity_count() const;

    const Json& config() const { return docs_[0]; }
    static std::string join(const std::string& a, const std::string& b);
    static const char* document_name(int index);

private:
    bool ensure_writable_dir(const std::string& dir, std::string* error);
    bool load_or_create(int index, std::string* error);
    bool backup_document(int index, const std::string& source_path, const std::string* raw);
    bool save(int index, std::string* error);
    bool validate(int index, const Json& doc) const;
    Json default_doc(int index) const;
    bool roundtrip(std::string* error);
    bool migrate_defaults(std::string* error);
    void note(const std::string& text);

    Log* log_;
    std::string base_override_;
    std::string base_dir_;
    std::string runtime_dir_;
    std::string log_path_;
    std::string error_;
    bool ready_ = false;
    bool used_fallback_ = false;
    int docs_ok_ = 0;
    bool roundtrip_ok_ = false;
    Json docs_[kDocumentCount];
    int boot_count_ = 0;
    std::string boot_id_;
    std::string previous_boot_id_;
    std::string last_boot_at_;
};

// Vrai si <base>/insecure_tls_debug.txt existe et contient "oui" ou "1" (64 premiers octets, sans casse).
// Meme regle que le client HTTPS PS4 : l'ecran Systeme et la barre superieure utilisent cette fonction.
bool tls_debug_file_active(const std::string& base_dir);

}  // namespace apollon
