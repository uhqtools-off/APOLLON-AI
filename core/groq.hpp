// Verification HTTPS de l'API Groq (liste des modeles, chat) via une interface HTTP injectable.
// Gestion du fichier de cle API : ecriture atomique, permissions restreintes, aucune journalisation.
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace apollon {

struct HttpRequest {
    std::string method = "GET";
    std::string url;
    std::vector<std::pair<std::string, std::string>> headers;
    std::string body;
    int timeout_ms = 15000;
};

struct HttpResponse {
    bool ok = false;
    int status_code = 0;
    std::string body;
    std::string error;
    int native_error = 0;
    uint32_t verify_err = 0;
    uint64_t elapsed_ms = 0;
    bool tls_verified = false;
    bool tls_callback = false;
};

class IHttpClient {
public:
    virtual ~IHttpClient() = default;
    virtual HttpResponse request(const HttpRequest& request) = 0;
};

struct GroqResult {
    bool ok = false;
    std::string outcome;
    std::string endpoint;
    std::string checked_at;
    std::string message;
    bool tls_reached = false;
    bool key_present = false;
    int status_code = 0;
    bool has_status = false;
    int latency_ms = 0;
    bool has_latency = false;
    int model_count = -1;
};

// Lit la cle API dans un fichier (espaces retires, 512 octets max). Vide si absent.
std::string read_key_file(const std::string& path);

// Vrai si la cle (apres trim) fait 1 a 512 caracteres ASCII visibles, sans espace.
bool valid_api_key(const std::string& key);

// Ecrit la cle dans <path> (fichier temporaire + renommage, permissions 0600 sur POSIX).
// N'ecrit jamais la cle dans un journal ; *error ne contient jamais la cle.
bool write_key_file(const std::string& path, const std::string& key, std::string* error);

// Supprime <path>. Un fichier deja absent est considere comme supprime.
bool delete_key_file(const std::string& path, std::string* error);

// Message d'erreur lisible extrait d'un corps JSON Groq ("" si aucun).
std::string extract_error_message(const std::string& body);

// Execute GET <base_url>/models. Ne journalise jamais la cle.
// lang : "fr" (defaut), "en" ou "es" pour les messages lisibles.
GroqResult run_groq_probe(IHttpClient& http, const std::string& api_key, const std::string& checked_at,
                          const std::string& base_url, int timeout_ms, const std::string& lang = "fr");

// Un message envoye a /chat/completions : role "system", "user" ou "assistant".
struct ChatTurn {
    std::string role;
    std::string content;
};

struct ChatResult {
    bool ok = false;
    std::string outcome;   // ok, auth_required, auth_failed, http_error, invalid_response, network_error
    std::string endpoint;
    std::string checked_at;
    std::string message;   // message lisible (erreur ou info), cle API expurgee
    std::string reply;     // texte de la reponse de l'assistant quand ok
    bool tls_reached = false;
    bool key_present = false;
    int status_code = 0;
    bool has_status = false;
    int latency_ms = 0;
    bool has_latency = false;
};

// Corps JSON de POST /chat/completions (model, messages ; raisonnement bas pour gpt-oss).
std::string build_chat_request(const std::string& model, const std::vector<ChatTurn>& turns);

// Extrait choices[0].message.content ; false si absent, vide ou non textuel.
bool extract_chat_reply(const std::string& body, std::string* out);

// Execute POST <base_url>/chat/completions. Ne journalise jamais la cle ni le contenu.
ChatResult run_groq_chat(IHttpClient& http, const std::string& api_key, const std::string& model,
                         const std::vector<ChatTurn>& turns, const std::string& checked_at,
                         const std::string& base_url, int timeout_ms, const std::string& lang = "fr");

}  // namespace apollon
