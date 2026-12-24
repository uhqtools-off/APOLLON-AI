// Apollon AI - point d'entree PS4 (100 % C++17, OpenOrbis).
#include <exception>
#include <string>

#include "app/app.hpp"
#include "core/log.hpp"
#include "core/store.hpp"
#include "core/text.hpp"
#include "core/trace.hpp"
#include "core/version.hpp"
#include "platform/ps4_actions.hpp"
#include "platform/ps4_https.hpp"
#include "platform/ps4_keyboard.hpp"
#include "platform/ps4_pad.hpp"
#include "platform/ps4_system.hpp"
#include "platform/ps4_video.hpp"

namespace {

class Ps4Platform : public apollon::IPlatform {
public:
    Ps4Platform(apollon::Ps4Video& video, apollon::Ps4Pad& pad, apollon::Ps4Keyboard& keyboard, apollon::Ps4Http& http,
                apollon::Log& log)
        : video_(video), pad_(pad), keyboard_(keyboard), http_(http), log_(log) {}

    apollon::Canvas* render_begin() override { return video_.begin(); }
    bool render_flip() override { return video_.flip(); }
    apollon::PadReading pad_read() override { return pad_.read(); }
    apollon::KeyboardInput keyboard_read() override { return keyboard_.read(); }
    apollon::IHttpClient& http() override { return http_; }
    uint64_t now_ms() override { return apollon::monotonic_ms(); }
    void sleep_ms(int ms) override { apollon::sleep_ms(ms); }
    uint64_t entropy() override { return apollon::entropy_seed(); }
    bool run_action(apollon::ActionKind kind, const std::string& arg, std::string* detail) override {
        return apollon::ps4_run_action(kind, arg, pad_.handle(), log_, detail);
    }

private:
    apollon::Ps4Video& video_;
    apollon::Ps4Pad& pad_;
    apollon::Ps4Keyboard& keyboard_;
    apollon::Ps4Http& http_;
    apollon::Log& log_;
};

}  // namespace

int main() {
    // Trace tres precoce (open/write bruts, sans stdio) : premiere chose executee.
    apollon::trace::begin();
    apollon::trace::mark("main:enter");

    try {
        apollon::Log log;
        apollon::Store store(&log);
        std::string err;
        apollon::trace::mark("store:prepare:begin");
        const bool prepared = store.prepare(&err);
        if (prepared) {
            apollon::trace::mark("store:prepare:ok");
        } else {
            apollon::trace::mark("store:prepare:fail");
            apollon::trace::mark(err.empty() ? "store:error:inconnue" : err.c_str());
        }
        log.set_path(store.log_path());
        apollon::trace::mark("log:printf:begin");
        log.printf("=== APOLLON AI %s (C++ natif) ===", apollon::kProgramVersion);
        log.printf("APOLLON: donnees=%s%s", store.base_dir().empty() ? "(aucun)" : store.base_dir().c_str(),
                   store.used_fallback() ? " (secours temporaire)" : "");
        if (!prepared) {
            // On continue quand meme : l'accueil affiche l'erreur de stockage (mode degrade).
            log.printf("APOLLON: stockage indisponible : %s (interface en mode degrade)", err.c_str());
        }
        if (store.used_fallback()) {
            log.line("APOLLON: /data/apollon refuse, stockage dans /temp/apollon");
        }
        apollon::trace::mark("log:printf:done");

        apollon::trace::mark("objects:begin");
        apollon::Ps4Video video(log);
        apollon::Ps4Pad pad(log);
        apollon::Ps4Keyboard keyboard(log);
        apollon::Ps4Http http(log, store.base_dir());
        apollon::trace::mark("objects:done");

        apollon::trace::mark("video:open:begin");
        const bool video_ok = video.open();
        apollon::trace::mark(video_ok ? "video:open:ok" : "video:open:fail");
        if (!video_ok) {
            log.line("APOLLON: rendu PS4 indisponible (SceVideoOut), arret");
            apollon::trace::mark("show_dialog:begin");
            apollon::show_dialog("Apollon AI - ECHEC\nRendu PS4 (SceVideoOut) indisponible.\nVoir les lignes APOLLON render du journal.\nJournal : " +
                                 store.log_path());
            apollon::trace::mark("show_dialog:end");
            http.shutdown();
            keyboard.shutdown();
            pad.shutdown();
            video.close();
            log.line("APOLLON: fermeture de l'application");
            apollon::trace::mark("exit_to_menu:begin");
            apollon::exit_to_menu();
        }

        Ps4Platform platform(video, pad, keyboard, http, log);
        apollon::trace::mark("app:ctor:begin");
        apollon::App app(platform, log, store, store.base_dir() + "/groq_key.txt");
        apollon::trace::mark("app:ctor:done");
        apollon::trace::mark("app:run:begin");
        const int status = app.run();
        apollon::trace::mark("app:run:end");
        apollon::trace::mark_int("app:run:status", status);

        apollon::trace::mark("cleanup:begin");
        video.close();
        keyboard.shutdown();
        pad.shutdown();
        http.shutdown();
        apollon::trace::mark("cleanup:done");
        log.printf("APOLLON: cleanup rendu/manette/clavier/https OK (status=%d)", status);
        if (status != 0) {
            log.line("APOLLON: resume : " + app.summary());
        }
        log.line("APOLLON: fermeture de l'application");
        apollon::trace::mark("exit_to_menu:begin");
        apollon::exit_to_menu();
    } catch (const std::exception& e) {
        apollon::trace::mark("EXCEPTION_STD");
        apollon::trace::mark(e.what());
    } catch (...) {
        apollon::trace::mark("EXCEPTION_UNKNOWN");
    }
    apollon::trace::mark("main:exception_exit");
    apollon::exit_to_menu();
    return 0;
}
