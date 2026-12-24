// HTTPS PS4 : SceNet/SceSsl/SceHttp, verification TLS par callback, mode debug explicite.
#pragma once

#include <atomic>
#include <cstdint>
#include <string>

#include "app/app.hpp"
#include "core/log.hpp"

namespace apollon {

class Ps4Http : public IHttpClient {
public:
    Ps4Http(Log& log, std::string base_dir);
    ~Ps4Http() override;
    Ps4Http(const Ps4Http&) = delete;
    Ps4Http& operator=(const Ps4Http&) = delete;

    HttpResponse request(const HttpRequest& req) override;
    void shutdown();

private:
    bool init();
    HttpResponse perform(const HttpRequest& req);
    bool insecure_debug_enabled() const;
    int32_t on_ssl(int32_t libssl_ctx_id, uint32_t verify_err, int32_t cert_num);
    static int32_t ssl_callback_static(int32_t libssl_ctx_id, uint32_t verify_err, void* const ssl_cert[],
                                       int32_t cert_num, void* user_arg);

    Log& log_;
    std::string base_dir_;
    std::string init_error_;
    bool initialised_ = false;
    bool insecure_ = false;
    int32_t net_pool_ = -1;
    int32_t ssl_ctx_ = -1;
    int32_t http_ctx_ = -1;
    uint32_t last_verify_err_ = 0;
    int callback_count_ = 0;
    std::atomic<bool> busy_{false};
};

}  // namespace apollon
