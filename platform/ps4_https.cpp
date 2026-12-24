#include "platform/ps4_https.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <orbis/Http.h>
#include <orbis/Net.h>
#include <orbis/Ssl.h>
#include <orbis/Sysmodule.h>
#include <orbis/libkernel.h>

#include "core/store.hpp"
#include "core/text.hpp"
#include "core/version.hpp"
#include "platform/ps4_system.hpp"

namespace apollon {

namespace {

constexpr int32_t kNetPoolSize = 1024 * 1024;   // 1 Mio
constexpr int32_t kSslPoolSize = 256 * 1024;    // 256 Kio
constexpr int32_t kHttpPoolSize = 1024 * 1024;  // 1 Mio
constexpr std::size_t kMaxBody = 1024 * 1024;   // 1 Mio
constexpr std::size_t kMaxHeaders = 32;

// Les en-tetes OpenOrbis declarent ces fonctions sans parametres ; en C++ une liste vide
// signifie "aucun argument" : on passe par un pointeur au prototype reel.
using RecvTimeoutFn = int32_t (*)(int32_t, uint32_t);

std::string lower_copy(std::string text) {
    for (char& c : text) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

bool is_https_url(const std::string& url) {
    return url.compare(0, 8, "https://") == 0;
}

struct HttpIds {
    int32_t tpl = -1;
    int32_t conn = -1;
    int32_t req = -1;
    ~HttpIds() {
        if (req >= 0) {
            sceHttpDeleteRequest(req);
        }
        if (conn >= 0) {
            sceHttpDeleteConnection(conn);
        }
        if (tpl >= 0) {
            sceHttpDeleteTemplate(tpl);
        }
    }
};

}  // namespace

Ps4Http::Ps4Http(Log& log, std::string base_dir) : log_(log), base_dir_(std::move(base_dir)) {}

Ps4Http::~Ps4Http() {
    shutdown();
}

void Ps4Http::shutdown() {
    if (http_ctx_ >= 0) {
        sceHttpTerm(http_ctx_);
        http_ctx_ = -1;
    }
    if (ssl_ctx_ >= 0) {
        sceSslTerm();
        ssl_ctx_ = -1;
    }
    if (net_pool_ >= 0) {
        sceNetPoolDestroy(net_pool_);
        net_pool_ = -1;
    }
    initialised_ = false;
}

bool Ps4Http::insecure_debug_enabled() const {
    const std::string path = base_dir_ + "/insecure_tls_debug.txt";
    const bool active = tls_debug_file_active(base_dir_);
    if (active) {
        log_.printf("APOLLON https: ATTENTION %s actif -> verification TLS DESACTIVEE (mode debug)", path.c_str());
    }
    return active;
}

int32_t Ps4Http::on_ssl(int32_t /*libssl_ctx_id*/, uint32_t verify_err, int32_t cert_num) {
    last_verify_err_ = verify_err;
    ++callback_count_;
    if (verify_err == 0) {
        log_.printf("APOLLON https: callback TLS OK (verifyErr=0x00000000, certs=%d)", cert_num);
        return 1;
    }
    if (insecure_) {
        log_.printf("APOLLON https: callback TLS ERREUR IGNOREE mode debug (verifyErr=0x%08X, certs=%d) - connexion NON verifiee",
                    verify_err, cert_num);
        return 1;
    }
    log_.printf("APOLLON https: callback TLS REFUSE (verifyErr=0x%08X, certs=%d)", verify_err, cert_num);
    return 0;
}

int32_t Ps4Http::ssl_callback_static(int32_t libssl_ctx_id, uint32_t verify_err, void* const /*ssl_cert*/[],
                                     int32_t cert_num, void* user_arg) {
    Ps4Http* self = static_cast<Ps4Http*>(user_arg);
    if (self == nullptr) {
        return 0;
    }
    return self->on_ssl(libssl_ctx_id, verify_err, cert_num);
}

bool Ps4Http::init() {
    if (initialised_) {
        return true;
    }
    init_error_.clear();
    const uint32_t m_net = sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET);
    const uint32_t m_http = sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_HTTP);
    const uint32_t m_ssl = sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SSL);
    log_.printf("APOLLON https: modules NET=0x%08X HTTP=0x%08X SSL=0x%08X", m_net, m_http, m_ssl);

    int32_t rc = sceNetInit();
    log_.printf("APOLLON https: sceNetInit rc=0x%08X", static_cast<unsigned>(rc));

    rc = sceNetPoolCreate("apollon-net", kNetPoolSize, 0);
    log_.printf("APOLLON https: sceNetPoolCreate rc=0x%08X (pool %d o)", static_cast<unsigned>(rc), kNetPoolSize);
    if (rc < 0) {
        init_error_ = strprintf("sceNetPoolCreate rc=0x%08X", static_cast<unsigned>(rc));
        shutdown();
        return false;
    }
    net_pool_ = rc;

    rc = sceSslInit(static_cast<size_t>(kSslPoolSize));
    log_.printf("APOLLON https: sceSslInit rc=0x%08X (pool %d o)", static_cast<unsigned>(rc), kSslPoolSize);
    if (rc < 0) {
        init_error_ = strprintf("sceSslInit rc=0x%08X", static_cast<unsigned>(rc));
        shutdown();
        return false;
    }
    ssl_ctx_ = rc;

    rc = sceHttpInit(net_pool_, ssl_ctx_, static_cast<size_t>(kHttpPoolSize));
    log_.printf("APOLLON https: sceHttpInit rc=0x%08X (pool %d o)", static_cast<unsigned>(rc), kHttpPoolSize);
    if (rc < 0) {
        init_error_ = strprintf("sceHttpInit rc=0x%08X", static_cast<unsigned>(rc));
        shutdown();
        return false;
    }
    http_ctx_ = rc;
    initialised_ = true;
    return true;
}

HttpResponse Ps4Http::request(const HttpRequest& req) {
    bool expected = false;
    if (!busy_.compare_exchange_strong(expected, true)) {
        HttpResponse res;
        res.error = "une requete HTTPS est deja en cours";
        return res;
    }
    HttpResponse res = perform(req);
    busy_.store(false);
    return res;
}

HttpResponse Ps4Http::perform(const HttpRequest& req) {
    HttpResponse res;
    const uint64_t start_ms = monotonic_ms();
    int timeout_ms = req.timeout_ms;
    if (timeout_ms < 1000) {
        timeout_ms = 1000;
    }
    if (timeout_ms > 120000) {
        timeout_ms = 120000;
    }
    res.elapsed_ms = 0;

    auto fail = [&](const std::string& what, int32_t code) {
        const uint64_t elapsed = monotonic_ms() >= start_ms ? monotonic_ms() - start_ms : 0;
        res.ok = false;
        res.native_error = code;
        res.verify_err = last_verify_err_;
        res.tls_callback = callback_count_ > 0;
        res.elapsed_ms = elapsed;
        res.error = what + strprintf(" rc=0x%08X", static_cast<unsigned>(code));
        log_.printf("APOLLON https: ECHEC %s rc=0x%08X duree=%llu ms callback=%d verifyErr=0x%08X", what.c_str(),
                    static_cast<unsigned>(code), static_cast<unsigned long long>(elapsed), callback_count_,
                    last_verify_err_);
        return res;
    };

    if (!is_https_url(req.url)) {
        return fail("URL refusee (https uniquement)", 0);
    }
    if (!initialised_) {
        shutdown();
        if (!init()) {
            return fail("initialisation reseau impossible : " + init_error_, 0);
        }
    }
    insecure_ = insecure_debug_enabled();
    last_verify_err_ = 0;
    callback_count_ = 0;

    const bool is_post = lower_copy(req.method) == "post";
    bool has_auth = false;
    for (const auto& h : req.headers) {
        if (lower_copy(h.first) == "authorization") {
            has_auth = true;
        }
    }
    log_.printf("APOLLON https: requete %s %s (timeout %d ms, corps=%zu o, cle=%s, tls=%s)",
                is_post ? "POST" : "GET", req.url.c_str(), timeout_ms, is_post ? req.body.size() : static_cast<size_t>(0),
                has_auth ? "presente" : "absente", insecure_ ? "NON VERIFIE (debug)" : "verifiee");

    HttpIds ids;
    ids.tpl = sceHttpCreateTemplate(http_ctx_, kUserAgent, ORBIS_HTTP_VERSION_1_1, 1);
    if (ids.tpl < 0) {
        return fail("sceHttpCreateTemplate", ids.tpl);
    }

    const uint32_t usec = static_cast<uint32_t>(timeout_ms) * 1000u;
    int32_t rc = sceHttpSetConnectTimeOut(ids.tpl, usec);
    if (rc < 0) {
        log_.printf("APOLLON https: sceHttpSetConnectTimeOut rc=0x%08X", static_cast<unsigned>(rc));
    }
    rc = sceHttpSetSendTimeOut(ids.tpl, usec);
    if (rc < 0) {
        log_.printf("APOLLON https: sceHttpSetSendTimeOut rc=0x%08X", static_cast<unsigned>(rc));
    }
    rc = sceHttpSetResolveTimeOut(ids.tpl, usec);
    if (rc < 0) {
        log_.printf("APOLLON https: sceHttpSetResolveTimeOut rc=0x%08X", static_cast<unsigned>(rc));
    }
    const RecvTimeoutFn set_recv_timeout = reinterpret_cast<RecvTimeoutFn>(sceHttpSetRecvTimeOut);
    rc = set_recv_timeout(ids.tpl, usec);
    if (rc < 0) {
        log_.printf("APOLLON https: sceHttpSetRecvTimeOut rc=0x%08X", static_cast<unsigned>(rc));
    }
    rc = sceHttpsSetSslCallback(ids.tpl, &Ps4Http::ssl_callback_static, this);
    if (rc < 0) {
        log_.printf("APOLLON https: sceHttpsSetSslCallback rc=0x%08X", static_cast<unsigned>(rc));
        return fail("sceHttpsSetSslCallback", rc);
    }

    ids.conn = sceHttpCreateConnectionWithURL(ids.tpl, req.url.c_str(), 1);
    if (ids.conn < 0) {
        return fail("sceHttpCreateConnectionWithURL", ids.conn);
    }
    ids.req = sceHttpCreateRequestWithURL(ids.conn, is_post ? ORBIS_METHOD_POST : ORBIS_METHOD_GET, req.url.c_str(),
                                          static_cast<uint64_t>(is_post ? req.body.size() : 0));
    if (ids.req < 0) {
        return fail("sceHttpCreateRequestWithURL", ids.req);
    }

    std::size_t header_count = 0;
    for (const auto& h : req.headers) {
        if (header_count >= kMaxHeaders) {
            log_.printf("APOLLON https: entetes limitees a %zu, %s ignore", kMaxHeaders, h.first.c_str());
            continue;
        }
        const std::string lowered = lower_copy(h.first);
        const int32_t hr = sceHttpAddRequestHeader(ids.req, h.first.c_str(), h.second.c_str(), 0);
        if (hr < 0) {
            log_.printf("APOLLON https: entete %s NON ajoute (rc=0x%08X)", h.first.c_str(), static_cast<unsigned>(hr));
            if (lowered == "authorization") {
                // Sans cle transmise, le resultat serait trompeur (401) : on echoue explicitement.
                return fail("ajout de l'entete Authorization impossible", hr);
            }
        } else if (lowered == "authorization") {
            log_.line("APOLLON https: entete Authorization ajoute (valeur masquee)");
        } else {
            log_.printf("APOLLON https: entete %s ajoute", h.first.c_str());
        }
        ++header_count;
    }

    rc = sceHttpSendRequest(ids.req, is_post && !req.body.empty() ? req.body.data() : nullptr,
                            is_post ? req.body.size() : static_cast<size_t>(0));
    if (rc < 0) {
        int32_t probe = 0;
        const int32_t probe_rc = sceHttpGetStatusCode(ids.req, &probe);
        log_.printf("APOLLON https: sceHttpSendRequest rc=0x%08X -> sonde statut rc=0x%08X status=%d",
                    static_cast<unsigned>(rc), static_cast<unsigned>(probe_rc), probe);
        if (!(probe_rc >= 0 && probe > 0)) {
            return fail("envoi HTTP refuse (sceHttpSendRequest)", rc);
        }
    }

    int32_t status = 0;
    rc = sceHttpGetStatusCode(ids.req, &status);
    if (rc < 0 || status <= 0) {
        return fail("statut HTTP illisible", rc < 0 ? rc : status);
    }

    std::string body;
    char buf[16384];
    bool read_error = false;
    int32_t read_rc = 0;
    while (body.size() < kMaxBody) {
        const int32_t n = sceHttpReadData(ids.req, buf, static_cast<uint32_t>(sizeof(buf)));
        if (n < 0) {
            read_error = true;
            read_rc = n;
            break;
        }
        if (n == 0) {
            break;
        }
        const std::size_t want = std::min(static_cast<std::size_t>(n), kMaxBody - body.size());
        body.append(buf, want);
        if (want < static_cast<std::size_t>(n)) {
            break;
        }
    }
    if (read_error && body.empty()) {
        return fail("lecture du corps impossible (sceHttpReadData)", read_rc);
    }
    if (read_error) {
        log_.printf("APOLLON https: lecture du corps interrompue rc=0x%08X (octets=%zu)",
                    static_cast<unsigned>(read_rc), body.size());
    }

    const uint64_t end_ms = monotonic_ms();
    const uint64_t elapsed = end_ms >= start_ms ? end_ms - start_ms : 0;
    res.ok = true;
    res.status_code = static_cast<int>(status);
    res.body = std::move(body);
    res.elapsed_ms = elapsed;
    res.native_error = 0;
    res.verify_err = last_verify_err_;
    res.tls_callback = callback_count_ > 0;
    // Verifie uniquement si : URL https, mode debug inactif, callback TLS appele, verifyErr nul.
    res.tls_verified = !insecure_ && callback_count_ > 0 && last_verify_err_ == 0;
    log_.printf("APOLLON https: statut=%d octets=%zu duree=%llu ms tls_verifie=%d callback=%d verifyErr=0x%08X",
                static_cast<int>(status), res.body.size(), static_cast<unsigned long long>(elapsed),
                res.tls_verified ? 1 : 0, callback_count_, last_verify_err_);
    return res;
}

}  // namespace apollon
