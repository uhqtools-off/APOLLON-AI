#include "core/groq.hpp"

#include <cerrno>
#include <cstdio>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "core/defaults.hpp"
#include "core/json.hpp"
#include "core/text.hpp"
#include "core/version.hpp"

namespace apollon {

namespace {

bool replace_file(const std::string& from, const std::string& to) {
#ifdef _WIN32
    return MoveFileExA(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return std::rename(from.c_str(), to.c_str()) == 0;
#endif
}

}  // namespace

std::string read_key_file(const std::string& path) {
    if (path.empty()) {
        return std::string();
    }
    std::FILE* file = std::fopen(path.c_str(), "rb");
    if (file == nullptr) {
        return std::string();
    }
    std::string raw;
    char buf[1024];
    for (;;) {
        const std::size_t n = std::fread(buf, 1, sizeof(buf), file);
        if (n == 0) {
            break;
        }
        raw.append(buf, n);
        if (raw.size() > 4096) {
            break;
        }
    }
    std::fclose(file);
    std::string key = trim(raw);
    wipe_string(raw);
    if (key.size() > 512) {
        key.resize(512);
    }
    return key;
}

bool valid_api_key(const std::string& key) {
    const std::string k = trim(key);
    if (k.empty() || k.size() > 512) {
        return false;
    }
    for (char ch : k) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (c < 0x21u || c > 0x7Eu) {
            return false;
        }
    }
    return true;
}

bool write_key_file(const std::string& path, const std::string& key, std::string* error) {
    if (path.empty()) {
        if (error != nullptr) {
            *error = "chemin de cle vide";
        }
        return false;
    }
    const std::string clean = trim(key);
    if (!valid_api_key(clean)) {
        if (error != nullptr) {
            *error = "cle API vide ou invalide";
        }
        return false;
    }
    const std::string tmp = path + ".tmp";
#ifdef _WIN32
    std::FILE* file = std::fopen(tmp.c_str(), "wb");
#else
    // Permissions 0600 des la creation du fichier temporaire (aucune fenetre lisible).
    const int fd = ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    std::FILE* file = fd >= 0 ? ::fdopen(fd, "wb") : nullptr;
    if (fd >= 0 && file == nullptr) {
        ::close(fd);
    }
#endif
    if (file == nullptr) {
        if (error != nullptr) {
            *error = "ecriture impossible : " + path;
        }
        return false;
    }
    const bool wrote = std::fwrite(clean.data(), 1, clean.size(), file) == clean.size() && std::fputc('\n', file) != EOF &&
                       std::fflush(file) == 0;
    const bool closed = std::fclose(file) == 0;
    if (!wrote || !closed) {
        std::remove(tmp.c_str());
        if (error != nullptr) {
            *error = "ecriture impossible : " + path;
        }
        return false;
    }
#ifndef _WIN32
    chmod(tmp.c_str(), 0600);
#else
    // Sur Windows, le fichier reste dans le dossier utilisateur du test.
#endif
    if (!replace_file(tmp, path)) {
        std::remove(tmp.c_str());
        if (error != nullptr) {
            *error = "remplacement impossible : " + path;
        }
        return false;
    }
    return true;
}

bool delete_key_file(const std::string& path, std::string* error) {
    if (path.empty()) {
        if (error != nullptr) {
            *error = "chemin de cle vide";
        }
        return false;
    }
    errno = 0;
    if (std::remove(path.c_str()) != 0 && errno != ENOENT) {
        if (error != nullptr) {
            *error = "suppression impossible : " + path;
        }
        return false;
    }
    return true;
}

std::string extract_error_message(const std::string& body) {
    if (body.empty()) {
        return std::string();
    }
    Json doc;
    if (!Json::parse(body, &doc) || !doc.is_object()) {
        return std::string();
    }
    const Json* err = doc.find("error");
    if (err == nullptr) {
        const Json* msg = doc.find("message");
        return (msg != nullptr && msg->is_string()) ? shorten(msg->as_string(), 160) : std::string();
    }
    if (err->is_string()) {
        return shorten(err->as_string(), 160);
    }
    if (err->is_object()) {
        const Json* msg = err->find("message");
        if (msg != nullptr && msg->is_string() && !trim(msg->as_string()).empty()) {
            return shorten(msg->as_string(), 160);
        }
    }
    return std::string();
}

GroqResult run_groq_probe(IHttpClient& http, const std::string& api_key, const std::string& checked_at,
                          const std::string& base_url, int timeout_ms, const std::string& lang) {
    const std::string key = trim(api_key);
    const bool en = lang == "en";
    const bool es = lang == "es";
    GroqResult result;
    result.endpoint = base_url + "/models";
    result.checked_at = checked_at;
    result.key_present = !key.empty();

    HttpRequest req;
    req.method = "GET";
    req.url = result.endpoint;
    req.timeout_ms = timeout_ms;
    req.headers.push_back({"Accept", "application/json"});
    req.headers.push_back({"User-Agent", std::string(kUserAgent)});
    if (result.key_present) {
        req.headers.push_back({"Authorization", "Bearer " + key});
    }

    const HttpResponse res = http.request(req);
    const bool https = req.url.compare(0, 8, "https://") == 0;
    result.tls_reached = https && res.tls_verified;
    result.latency_ms = static_cast<int>(res.elapsed_ms);
    result.has_latency = res.ok;
    std::string prefix;
    if (https && !res.tls_verified) {
        prefix = en ? "TLS NOT VERIFIED — " : (es ? "TLS NO VERIFICADO — " : "TLS NON VERIFIE — ");
    }

    if (!res.ok) {
        result.outcome = "network_error";
        std::string raw = res.error.empty()
                              ? (en ? "Network or TLS error without message."
                                    : (es ? "Error de red o TLS sin mensaje." : "Erreur reseau ou TLS sans message."))
                              : res.error;
        raw += strprintf(" (verifyErr=0x%08X, code=0x%08X) apres %llu ms", res.verify_err,
                         static_cast<unsigned>(res.native_error), static_cast<unsigned long long>(res.elapsed_ms));
        result.message = redact(raw, key);
        result.ok = false;
        return result;
    }

    result.status_code = res.status_code;
    result.has_status = res.status_code != 0;
    if (res.status_code == 200) {
        Json doc;
        const Json* data = nullptr;
        if (Json::parse(res.body, &doc) && doc.is_object()) {
            data = doc.find("data");
        }
        if (data != nullptr && data->is_array()) {
            result.outcome = "ok";
            result.ok = true;
            result.model_count = static_cast<int>(data->items().size());
            if (en) {
                result.message = prefix + strprintf("HTTPS OK — %d model(s) listed.", result.model_count);
            } else if (es) {
                result.message = prefix + strprintf("HTTPS OK — %d modelo(s) listado(s).", result.model_count);
            } else {
                result.message = prefix + strprintf("HTTPS OK — %d modele(s) liste(s).", result.model_count);
            }
        } else {
            // 200 mais corps inattendu (liste des modeles illisible) : reponse invalide.
            result.outcome = "invalid_response";
            result.model_count = 0;
            result.message = prefix + (en ? "HTTPS OK but model list unreadable."
                                          : (es ? "HTTPS OK pero lista de modelos ilegible."
                                                : "HTTPS OK mais liste des modeles illisible."));
        }
    } else if (res.status_code == 401) {
        if (result.key_present) {
            result.outcome = "auth_failed";
            result.message = prefix + (en ? "HTTPS OK but API key rejected (HTTP 401)."
                                          : (es ? "HTTPS OK pero clave API rechazada (HTTP 401)."
                                                : "HTTPS OK mais cle API refusee (HTTP 401)."));
        } else {
            result.outcome = "auth_required";
            result.message = prefix + (en ? "HTTPS OK — no API key provided (HTTP 401 expected)."
                                          : (es ? "HTTPS OK — ninguna clave API (se esperaba HTTP 401)."
                                                : "HTTPS OK — aucune cle API fournie (HTTP 401 attendu)."));
        }
    } else {
        result.outcome = "http_error";
        result.message = prefix + strprintf("HTTP %d", res.status_code);
        const std::string detail = redact(extract_error_message(res.body), key);
        if (!detail.empty()) {
            result.message += " : " + detail;
        }
    }
    return result;
}

std::string build_chat_request(const std::string& model, const std::vector<ChatTurn>& turns) {
    const std::string use_model = trim(model).empty() ? std::string(kDefaultModel) : trim(model);
    Json body = Json::object();
    body.set("model", Json(use_model));
    Json messages = Json::array();
    for (const ChatTurn& turn : turns) {
        if (turn.role.empty() || turn.content.empty()) {
            continue;
        }
        Json item = Json::object();
        item.set("role", Json(turn.role));
        item.set("content", Json(turn.content));
        messages.push(item);
    }
    body.set("messages", messages);
    // Les modeles gpt-oss acceptent reasoning_effort ; les autres le refuseraient (HTTP 400).
    if (use_model.find("gpt-oss") != std::string::npos) {
        body.set("reasoning_effort", Json("low"));
    }
    // 2048 : les tokens de raisonnement de gpt-oss comptent dans max_completion_tokens.
    body.set("max_completion_tokens", Json(2048));
    return body.dump(0);
}

bool extract_chat_reply(const std::string& body, std::string* out) {
    if (out != nullptr) {
        out->clear();
    }
    Json doc;
    if (!Json::parse(body, &doc) || !doc.is_object()) {
        return false;
    }
    const Json* choices = doc.find("choices");
    if (choices == nullptr || !choices->is_array() || choices->items().empty()) {
        return false;
    }
    const Json& first = choices->items().front();
    if (!first.is_object()) {
        return false;
    }
    const Json* message = first.find("message");
    if (message == nullptr || !message->is_object()) {
        return false;
    }
    const Json* content = message->find("content");
    if (content == nullptr || !content->is_string()) {
        return false;
    }
    std::string text = trim(content->as_string());
    if (text.empty()) {
        return false;
    }
    if (text.size() > 6000) {
        text.resize(6000);
        text += "...";
    }
    if (out != nullptr) {
        *out = std::move(text);
    }
    return true;
}

ChatResult run_groq_chat(IHttpClient& http, const std::string& api_key, const std::string& model,
                         const std::vector<ChatTurn>& turns, const std::string& checked_at,
                         const std::string& base_url, int timeout_ms, const std::string& lang) {
    const std::string key = trim(api_key);
    const std::string use_model = trim(model).empty() ? std::string(kDefaultModel) : trim(model);
    const bool en = lang == "en";
    const bool es = lang == "es";
    ChatResult result;
    result.endpoint = base_url + "/chat/completions";
    result.checked_at = checked_at;
    result.key_present = !key.empty();

    HttpRequest req;
    req.method = "POST";
    req.url = result.endpoint;
    req.timeout_ms = timeout_ms;
    req.headers.push_back({"Accept", "application/json"});
    req.headers.push_back({"Content-Type", "application/json"});
    req.headers.push_back({"User-Agent", std::string(kUserAgent)});
    if (result.key_present) {
        req.headers.push_back({"Authorization", "Bearer " + key});
    }
    req.body = build_chat_request(use_model, turns);

    const HttpResponse res = http.request(req);
    const bool https = req.url.compare(0, 8, "https://") == 0;
    result.tls_reached = https && res.tls_verified;
    result.latency_ms = static_cast<int>(res.elapsed_ms);
    result.has_latency = res.ok;
    std::string prefix;
    if (https && !res.tls_verified) {
        prefix = en ? "TLS NOT VERIFIED — " : (es ? "TLS NO VERIFICADO — " : "TLS NON VERIFIE — ");
    }

    if (!res.ok) {
        result.outcome = "network_error";
        std::string raw = res.error.empty()
                              ? (en ? "Network or TLS error without message."
                                    : (es ? "Error de red o TLS sin mensaje." : "Erreur reseau ou TLS sans message."))
                              : res.error;
        raw += strprintf(" (verifyErr=0x%08X, code=0x%08X) apres %llu ms", res.verify_err,
                         static_cast<unsigned>(res.native_error), static_cast<unsigned long long>(res.elapsed_ms));
        result.message = redact(raw, key);
        result.ok = false;
        return result;
    }

    result.status_code = res.status_code;
    result.has_status = res.status_code != 0;
    if (res.status_code == 200) {
        std::string reply;
        if (extract_chat_reply(res.body, &reply)) {
            result.outcome = "ok";
            result.ok = true;
            result.reply = redact_lines(reply, key);
            result.message = prefix + (en ? "AI reply received." : (es ? "Respuesta de la IA recibida."
                                                                        : "Reponse de l'IA recue."));
        } else {
            result.outcome = "invalid_response";
            result.message = prefix + (en ? "AI reply unreadable or empty."
                                          : (es ? "Respuesta de la IA ilegible o vacia."
                                                : "Reponse de l'IA illisible ou vide."));
        }
    } else if (res.status_code == 401) {
        if (result.key_present) {
            result.outcome = "auth_failed";
            result.message = en ? "API key rejected (HTTP 401)."
                                : (es ? "Clave API rechazada (HTTP 401)." : "Cle API refusee (HTTP 401).");
        } else {
            result.outcome = "auth_required";
            result.message = en ? "No API key provided (HTTP 401)."
                                : (es ? "Ninguna clave API (HTTP 401)." : "Aucune cle API fournie (HTTP 401).");
        }
    } else {
        result.outcome = "http_error";
        result.message = prefix + strprintf("HTTP %d", res.status_code);
        const std::string detail = redact(extract_error_message(res.body), key);
        if (!detail.empty()) {
            result.message += " : " + detail;
        }
    }
    return result;
}

}  // namespace apollon
