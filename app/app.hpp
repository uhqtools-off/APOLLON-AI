// Machine a etats de l'application (bureau Apollon, reglages, activite, systeme, clavier, resultats).
#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "app/mascot.hpp"
#include "core/actions.hpp"
#include "core/canvas.hpp"
#include "core/groq.hpp"
#include "core/i18n.hpp"
#include "core/input.hpp"
#include "core/log.hpp"
#include "core/store.hpp"

namespace apollon {

struct PadReading {
    bool connected = false;
    uint32_t buttons = 0;
    int rc = 0;
};

// Evenements du clavier physique (USB) : saisie de la cle API ou message de l'assistant.
// text ne contient que de l'ASCII imprimable (33..126), majuscules comprises ; l'espace (0x20)
// n'arrive que dans l'assistant (ignore dans la cle API par App::handle_keyboard_input).
struct KeyboardInput {
    std::string text;
    int backspaces = 0;
    bool submit = false;
    bool cancel = false;
};

// Interface de plateforme implementee par la PS4 (src/platform) et par les tests hote.
class IPlatform {
public:
    virtual ~IPlatform() = default;
    virtual Canvas* render_begin() = 0;
    virtual bool render_flip() = 0;
    virtual PadReading pad_read() = 0;
    virtual KeyboardInput keyboard_read() = 0;
    virtual IHttpClient& http() = 0;
    virtual uint64_t now_ms() = 0;
    virtual void sleep_ms(int ms) = 0;
    virtual uint64_t entropy() = 0;
    // Execute une action systeme PS4 demandee par l'assistant et confirmee par l'utilisateur
    // (jamais Langue, geree par App). Retourne true si OK ; *detail = texte ASCII court.
    virtual bool run_action(ActionKind kind, const std::string& arg, std::string* detail) = 0;
};

class App {
public:
    enum class Screen { Home, Waiting, Result, Settings, Activity, System, KeyEditor, ConfirmDelete, Chat, Menu };

    App(IPlatform& platform, Log& log, Store& store, std::string key_path);
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    // Boucle principale. Retourne 0 si l'application s'est terminee normalement.
    int run();
    std::string summary() const;

    Screen screen() const { return screen_; }
    const GroqResult& result() const { return result_; }
    int frames() const { return frames_; }
    int tests_run() const { return tests_run_; }
    const std::string& last_screen_text() const { return last_screen_text_; }
    bool busy() const { return worker_running_.load(); }
    Lang language() const { return lang_; }
    bool key_present() const { return key_present_; }

private:
    // Cycle de vie.
    void start();
    bool flip();
    void draw_current();
    void ensure_base();
    void ensure_base_cache();
    void render_base(Canvas& c);
    void draw_dynamic(Canvas& c);
    void invalidate_base() { base_valid_ = false; }
    void note(const std::string& text);
    const char* t(Str id) const { return tr(lang_, id); }

    // Entrees et transitions.
    void handle_input(uint32_t pressed);
    void begin_https();
    bool poll_https();
    void finish_result(const GroqResult& result, const std::string& fallback_message);
    void timeout_result(uint64_t elapsed_ms);
    void worker_main(std::string api_key, std::string lang);
    void join_worker();
    void refresh_key_present();
    void open_menu();
    void close_menu();
    void activate_menu_tile();
    void apply_language(Lang next, bool announce);
    void trigger_greeting();
    void append_activity(const char* kind);
    void open_key_editor();
    void keyboard_activate();
    void handle_keyboard_input();
    bool keyboard_append_char(char ch);
    void keyboard_backspace();
    void keyboard_save();
    void keyboard_cancel();
    void confirm_delete();
    void seed_default_key();

    // Assistant IA : saisie du message, clavier virtuel / USB, envoi et reponse.
    struct ChatMessage {
        std::string role;  // "user", "assistant", "error", "action" ou "action_fail"
        std::string text;
    };
    struct ChatLine {
        // 0 VOUS, 1 texte utilisateur, 2 ORBI, 3 texte IA, 4 ERREUR, 5 texte erreur, 6 blanc,
        // 7 ACTION (OK), 8 texte action, 9 ACTION (echec/refus), 10 texte action en echec
        unsigned char kind = 0;
        std::string text;
    };
    void open_chat();
    void chat_activate();
    void chat_backspace();
    bool chat_append_char(char ch);
    void chat_send();
    void handle_chat_keyboard_input();
    void chat_worker_main(std::string api_key, std::string model, std::vector<ChatTurn> turns, std::string lang);
    void poll_chat();
    void finish_chat(const ChatResult& result);
    std::string action_description(const AssistantAction& action) const;
    std::string action_warning(const AssistantAction& action) const;
    void accept_chat_action();
    void refuse_chat_action();
    void append_chat_action_result(const std::string& text, bool ok);

    // Etat derive pour l'affichage.
    bool greeting_active() const;
    MascotMood wanted_mood() const;
    std::string mascot_line() const;
    std::string last_test_summary() const;
    int dock_index() const;

    // Rendu de base (cache) : fond, panneaux, textes fixes.
    void base_home(Canvas& c);
    void base_settings(Canvas& c);
    void base_key_editor(Canvas& c);
    void base_chat(Canvas& c);
    void base_confirm(Canvas& c);
    void base_activity(Canvas& c);
    void base_system(Canvas& c);
    void base_waiting(Canvas& c);
    void base_result(Canvas& c);
    void base_menu(Canvas& c);
    void base_mascot_panel(Canvas& c);

    // Rendu dynamique : mascotte, focus, textes qui changent, notifications.
    void dyn_home(Canvas& c);
    void dyn_settings(Canvas& c);
    void dyn_key_editor(Canvas& c);
    void dyn_chat(Canvas& c);
    void dyn_confirm(Canvas& c);
    void dyn_activity(Canvas& c);
    void dyn_system(Canvas& c);
    void dyn_waiting(Canvas& c);
    void dyn_result(Canvas& c);
    void dyn_menu(Canvas& c);
    void dyn_mascot(Canvas& c, MascotMood mood, const std::string& line, uint32_t accent, bool sparkle, float scale);
    void dyn_toast(Canvas& c);

    IPlatform& platform_;
    Log& log_;
    Store& store_;
    std::string key_path_;
    std::string log_path_;
    std::string start_error_;
    std::string flash_;
    std::string pad_text_;
    std::string last_screen_text_;
    std::vector<std::string> frame_texts_;
    std::vector<std::string> base_texts_;

    Screen screen_ = Screen::Home;
    Screen menu_return_ = Screen::Home;
    Lang lang_ = Lang::Fr;
    bool has_result_ = false;
    GroqResult result_;
    int frames_ = 0;
    int tests_run_ = 0;
    bool pad_connected_ = false;
    bool pad_state_logged_ = false;
    uint32_t last_mask_ = 0;
    bool pending_key_present_ = false;
    uint64_t wait_started_ms_ = 0;
    bool key_present_ = false;
    bool tls_debug_ = false;  // fichier insecure_tls_debug.txt actif (relu a chaque reconstruction de base)
    bool quit_ = false;
    bool skip_poll_once_ = false;
    uint64_t now_ms_ = 0;

    int focus_home_ = 0;      // 0 = assistant IA, 1 = tester, 2 = reglages, 3 = activite, 4 = systeme
    int settings_row_ = 0;    // 0 = langue, 1 = modifier cle, 2 = supprimer cle
    int activity_scroll_ = 0;
    int menu_index_ = 0;
    int kb_layout_ = 0;       // 0 = minuscules, 1 = majuscules, 2 = chiffres/symboles
    int kb_row_ = 0;
    int kb_col_ = 0;
    std::string kb_buffer_;
    bool kb_usb_logged_ = false;
    std::string chat_draft_;
    std::vector<ChatMessage> chat_;
    std::vector<ChatLine> chat_lines_;
    bool chat_lines_dirty_ = false;
    int chat_scroll_ = 0;
    bool chat_waiting_ = false;    // fil chat actif et resultat attendu
    bool chat_abandoned_ = false;  // garde 75 s depassee : on attend la fin du fil sans afficher sa reponse
    bool chat_usb_logged_ = false;
    AssistantAction chat_action_;  // action proposee par Orbi, en attente de confirmation (kind != None)
    uint64_t chat_started_ms_ = 0;
    int confirm_focus_ = 0;   // 0 = annuler, 1 = supprimer
    int greeting_index_ = 0;
    int greeting_shown_ = 0;
    uint64_t greeting_until_ms_ = 0;
    HttpRecord last_https_;
    bool has_last_https_ = false;

    // Cache du fond et des parties fixes (8 Mio), alloue apres le demarrage avec repli sans cache.
    std::unique_ptr<uint32_t[]> base_pixels_;
    Canvas base_canvas_;
    bool base_cache_attempted_ = false;
    bool base_cache_enabled_ = false;
    bool base_valid_ = false;
    uint64_t base_minute_ = ~0ull;

    enum class WorkerJob { None, Probe, Chat };
    WorkerJob worker_job_ = WorkerJob::None;
    std::thread worker_;
    mutable std::mutex worker_mu_;
    bool worker_done_ = false;
    bool worker_has_result_ = false;
    GroqResult worker_result_;
    ChatResult worker_chat_result_;
    bool worker_chat_has_result_ = false;
    std::string worker_error_;
    std::atomic<bool> worker_running_{false};
};

}  // namespace apollon
