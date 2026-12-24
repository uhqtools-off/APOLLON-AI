#include "app/app.hpp"

#include <algorithm>
#include <cstdio>
#include <new>
#include <utility>

#include "app/tables.hpp"
#include "app/ui.hpp"
#include "core/defaults.hpp"
#include "core/text.hpp"
#include "core/trace.hpp"
#include "core/version.hpp"

namespace apollon {

namespace {

// Argument d'action tel qu'ecrit au journal : jamais le texte d'une notification.
std::string action_log_arg(const AssistantAction& act) {
    if (act.arg.empty()) {
        return "aucun";
    }
    if (act.kind == ActionKind::Notif) {
        return strprintf("texte(%d)", static_cast<int>(act.arg.size()));
    }
    return act.arg;
}

}  // namespace

App::App(IPlatform& platform, Log& log, Store& store, std::string key_path)
    : platform_(platform), log_(log), store_(store), key_path_(std::move(key_path)) {
    log_path_ = store_.log_path();
}

App::~App() {
    if (worker_.joinable()) {
        worker_.join();
    }
    wipe_string(kb_buffer_);
    wipe_string(chat_draft_);
    for (ChatMessage& message : chat_) {
        wipe_string(message.text);
    }
}

void App::note(const std::string& text) {
    log_.line(text);
}

void App::refresh_key_present() {
    std::string k = read_key_file(key_path_);
    key_present_ = !k.empty();
    wipe_string(k);
}

void App::start() {
    trace::mark("start:begin");
    log_path_ = store_.log_path();
    base_valid_ = false;
    trace::mark("start:key");
    refresh_key_present();
    tls_debug_ = tls_debug_file_active(store_.base_dir());
    if (!store_.ready()) {
        start_error_ = store_.error().empty() ? "stockage indisponible" : store_.error();
        note("APOLLON: stockage indisponible : " + start_error_);
        trace::mark("start:storage_unavailable");
        return;
    }
    std::string err;
    trace::mark("start:boot:begin");
    if (!store_.start_boot(platform_.entropy(), &err)) {
        start_error_ = err.empty() ? "demarrage impossible" : err;
        note("APOLLON: demarrage impossible : " + start_error_);
        trace::mark("start:boot:fail");
        return;
    }
    trace::mark("start:boot:done");
    lang_ = lang_from_code(store_.language());
    has_last_https_ = store_.last_https(&last_https_);
    seed_default_key();
    note(strprintf("APOLLON: stockage %s%s", store_.base_dir().c_str(),
                   store_.used_fallback() ? " (secours temporaire)" : ""));
    note(strprintf("APOLLON: documents=%d/%d roundtrip=%s", store_.documents_count(), Store::kDocumentCount,
                   store_.roundtrip_ok() ? "OK" : "ECHEC"));
    note(strprintf("APOLLON: boot #%d boot_id=%s previous=%s", store_.boot_count(), store_.boot_id().c_str(),
                   store_.previous_boot_id().empty() ? "aucun" : store_.previous_boot_id().c_str()));
    note(strprintf("APOLLON: runtime=C++17 natif version=%s", kProgramVersion));
    note(strprintf("APOLLON: langue=%s", lang_code(lang_)));
    note("APOLLON: ecran=accueil");
}

bool App::flip() {
    last_screen_text_.clear();
    for (const std::string& text : frame_texts_) {
        if (!last_screen_text_.empty()) {
            last_screen_text_.push_back(' ');
        }
        last_screen_text_ += text;
    }
    frame_texts_.clear();
    const bool shown = platform_.render_flip();
    if (shown) {
        ++frames_;
    }
    return shown;
}

void App::ensure_base_cache() {
    if (base_cache_attempted_) {
        return;
    }
    base_cache_attempted_ = true;
    trace::mark("cache:alloc:begin");
    uint32_t* raw = new (std::nothrow) uint32_t[static_cast<std::size_t>(Canvas::kWidth) *
                                                  static_cast<std::size_t>(Canvas::kHeight)]();
    if (raw == nullptr) {
        base_cache_enabled_ = false;
        base_valid_ = false;
        trace::mark("cache:alloc:fail");
        return;
    }
    base_pixels_.reset(raw);
    base_canvas_.reset(raw);
    base_cache_enabled_ = true;
    trace::mark("cache:alloc:ok");
}

void App::ensure_base() {
    ensure_base_cache();
    if (!base_cache_enabled_) {
        return;
    }
    const uint64_t minute = ui::wall_minute();
    if (base_valid_ && base_minute_ == minute) {
        return;
    }
    base_minute_ = minute;
    tls_debug_ = tls_debug_file_active(store_.base_dir());
    base_canvas_.reset(base_pixels_.get());
    frame_texts_.clear();
    base_canvas_.set_text_trace(&frame_texts_);
    trace::mark_int("base:render:screen", static_cast<long long>(screen_));
    render_base(base_canvas_);
    base_texts_ = frame_texts_;
    base_canvas_.set_text_trace(nullptr);
    base_valid_ = true;
    trace::mark("base:render:done");
}

void App::render_base(Canvas& c) {
    switch (screen_) {
        case Screen::Home:
            base_home(c);
            break;
        case Screen::Waiting:
            base_waiting(c);
            break;
        case Screen::Result:
            base_result(c);
            break;
        case Screen::Settings:
            base_settings(c);
            break;
        case Screen::Activity:
            base_activity(c);
            break;
        case Screen::System:
            base_system(c);
            break;
        case Screen::KeyEditor:
            base_key_editor(c);
            break;
        case Screen::Chat:
            base_chat(c);
            break;
        case Screen::ConfirmDelete:
            base_confirm(c);
            break;
        case Screen::Menu:
            base_menu(c);
            break;
    }
}

void App::draw_current() {
    ensure_base_cache();
    Canvas* cv = platform_.render_begin();
    if (cv == nullptr) {
        return;
    }
    if (base_cache_enabled_) {
        ensure_base();
        trace::mark("draw:blit:begin");
        cv->blit(base_pixels_.get());
        trace::mark("draw:blit:done");
        cv->set_text_trace(&frame_texts_);
        frame_texts_ = base_texts_;
    } else {
        // Repli sans cache memoire : le fond est redessine directement dans le tampon affiche.
        frame_texts_.clear();
        cv->set_text_trace(&frame_texts_);
        tls_debug_ = tls_debug_file_active(store_.base_dir());
        trace::mark_int("base:direct:screen", static_cast<long long>(screen_));
        render_base(*cv);
        trace::mark("base:direct:done");
    }
    now_ms_ = platform_.now_ms();
    trace::mark("draw:dynamic:begin");
    draw_dynamic(*cv);
    trace::mark("draw:dynamic:done");
}

void App::draw_dynamic(Canvas& c) {
    switch (screen_) {
        case Screen::Home:
            dyn_home(c);
            break;
        case Screen::Waiting:
            dyn_waiting(c);
            break;
        case Screen::Result:
            dyn_result(c);
            break;
        case Screen::Settings:
            dyn_settings(c);
            break;
        case Screen::Activity:
            dyn_activity(c);
            break;
        case Screen::System:
            dyn_system(c);
            break;
        case Screen::KeyEditor:
            dyn_key_editor(c);
            break;
        case Screen::Chat:
            dyn_chat(c);
            break;
        case Screen::ConfirmDelete:
            dyn_confirm(c);
            break;
        case Screen::Menu:
            dyn_menu(c);
            break;
    }
}

int App::dock_index() const {
    switch (screen_) {
        case Screen::Activity:
            return ui::kDockActivity;
        case Screen::System:
            return ui::kDockSystem;
        case Screen::Settings:
        case Screen::KeyEditor:
        case Screen::ConfirmDelete:
            return ui::kDockSettings;
        case Screen::Chat:
            return ui::kDockAssistant;
        default:
            return ui::kDockAssistant;
    }
}

bool App::greeting_active() const {
    return greeting_until_ms_ != 0 && now_ms_ < greeting_until_ms_;
}

void App::trigger_greeting() {
    greeting_shown_ = greeting_index_ % 4;
    greeting_index_ = (greeting_index_ + 1) % 4;
    greeting_until_ms_ = platform_.now_ms() + 1800;
    note("APOLLON: Orbi salue (Triangle)");
}

MascotMood App::wanted_mood() const {
    const bool can_greet = screen_ == Screen::Home || screen_ == Screen::Settings || screen_ == Screen::Activity ||
                           screen_ == Screen::System || screen_ == Screen::Result;
    if (can_greet && greeting_active()) {
        return MascotMood::Waving;
    }
    switch (screen_) {
        case Screen::Home:
            return start_error_.empty() ? MascotMood::Idle : MascotMood::Sad;
        case Screen::Waiting:
            return MascotMood::Thinking;
        case Screen::Result:
            return result_.ok ? MascotMood::Happy : MascotMood::Sad;
        case Screen::KeyEditor:
            return MascotMood::Thinking;
        default:
            return MascotMood::Idle;
    }
}

std::string App::mascot_line() const {
    if (greeting_active() && (screen_ == Screen::Home || screen_ == Screen::Settings || screen_ == Screen::Activity ||
                              screen_ == Screen::System || screen_ == Screen::Result)) {
        switch (greeting_shown_ % 4) {
            case 0:
                return t(Str::Greet1);
            case 1:
                return t(Str::Greet2);
            case 2:
                return t(Str::Greet3);
            default:
                return t(Str::Greet4);
        }
    }
    switch (screen_) {
        case Screen::Home:
            if (!start_error_.empty()) {
                return t(Str::MascotHomeStorage);
            }
            if (focus_home_ == 1) {
                return t(Str::MascotHomeTestFocus);
            }
            if (focus_home_ == 2) {
                return t(Str::MascotHomeSettingsFocus);
            }
            if (focus_home_ == 3) {
                return t(Str::MascotHomeActivityFocus);
            }
            if (focus_home_ == 4) {
                return t(Str::MascotHomeSystemFocus);
            }
            return key_present_ ? t(Str::MascotHomeReady) : t(Str::MascotHomeNoKey);
        case Screen::Settings:
            return t(Str::MascotSettings);
        case Screen::KeyEditor:
            return t(Str::MascotKeyboard);
        case Screen::ConfirmDelete:
            return t(Str::MascotConfirm);
        case Screen::Activity:
            return t(Str::MascotActivity);
        case Screen::System:
            return t(Str::MascotSystem);
        case Screen::Waiting:
            return t(Str::WaitMascot);
        case Screen::Result:
            if (result_.outcome == "ok") {
                return t(Str::ResultMascotOk);
            }
            if (result_.outcome == "auth_required") {
                return t(Str::ResultMascotAuthRequired);
            }
            if (result_.outcome == "auth_failed") {
                return t(Str::ResultMascotAuthFailed);
            }
            return t(Str::ResultMascotFail);
        default:
            return t(Str::MenuSubtitle);
    }
}

std::string App::last_test_summary() const {
    if (!has_last_https_) {
        return t(Str::LastTestNone);
    }
    std::string out = outcome_label(lang_, last_https_.outcome);
    if (last_https_.has_status) {
        out += strprintf(" - HTTP %d", last_https_.status_code);
    }
    if (last_https_.has_latency) {
        out += strprintf(" - %d ms", last_https_.latency_ms);
    }
    return out;
}

void App::open_menu() {
    menu_return_ = screen_;
    menu_index_ = 0;
    screen_ = Screen::Menu;
    flash_.clear();
    invalidate_base();
    note("APOLLON: menu principal ouvert");
}

void App::close_menu() {
    screen_ = menu_return_;
    flash_.clear();
    invalidate_base();
    note("APOLLON: menu ferme");
}

void App::activate_menu_tile() {
    if (menu_index_ < 0 || menu_index_ >= 10) {
        return;
    }
    const MenuEntry& entry = kMenuEntries[menu_index_];
    Screen target = Screen::Menu;
    switch (entry.target) {
        case MenuTarget::Home:
            target = Screen::Home;
            break;
        case MenuTarget::System:
            target = Screen::System;
            break;
        case MenuTarget::Activity:
            target = Screen::Activity;
            break;
        case MenuTarget::Settings:
            target = Screen::Settings;
            break;
        case MenuTarget::Chat:
            target = Screen::Chat;
            break;
        default:
            break;
    }
    const std::string name = t(entry.name);
    if (target == Screen::Menu) {
        flash_ = strprintf(t(Str::MenuSoonFlash), name.c_str());
        note("APOLLON: module bientot disponible : " + name);
        return;
    }
    if (target == Screen::Chat && !start_error_.empty()) {
        flash_ = t(Str::ChatStorageFlash);
        note("APOLLON: module ignore (stockage en erreur) : " + name);
        return;
    }
    screen_ = target;
    flash_.clear();
    if (screen_ == Screen::Settings) {
        settings_row_ = 0;
    } else if (screen_ == Screen::Activity) {
        activity_scroll_ = 0;
    } else if (screen_ == Screen::Home) {
        focus_home_ = 0;
    } else if (screen_ == Screen::Chat) {
        chat_scroll_ = 0;
        kb_layout_ = 0;
        kb_row_ = 0;
        kb_col_ = 0;
    }
    invalidate_base();
    note("APOLLON: menu -> " + name);
}

void App::append_activity(const char* kind) {
    Json event = Json::object();
    event.set("kind", Json(kind));
    event.set("at", Json(utc_now_iso(unix_now())));
    std::string err;
    if (!store_.append_event(event, &err)) {
        note(std::string("APOLLON: evenement ") + kind + " non enregistre : " + err);
    }
    invalidate_base();
}

void App::apply_language(Lang next, bool announce) {
    lang_ = next;
    chat_lines_dirty_ = true;  // libelles VOUS/ORBI/ERREUR et erreurs dans la nouvelle langue
    invalidate_base();
    if (!announce) {
        return;
    }
    flash_ = strprintf(t(Str::FlashLangApplied), lang_native_name(lang_));
    note(strprintf("APOLLON: langue=%s", lang_code(lang_)));
    std::string err;
    if (store_.ready() && !store_.set_language(lang_code(lang_), &err)) {
        note("APOLLON: langue non enregistree : " + err);
        flash_ = strprintf(t(Str::FlashLangError), err.c_str());
    }
    invalidate_base();
}

void App::open_key_editor() {
    wipe_string(kb_buffer_);
    kb_layout_ = 0;
    kb_row_ = 0;
    kb_col_ = 0;
    kb_usb_logged_ = false;
    flash_.clear();
    screen_ = Screen::KeyEditor;
    invalidate_base();
    note("APOLLON: editeur cle API ouvert");
}

void App::keyboard_backspace() {
    if (!kb_buffer_.empty()) {
        kb_buffer_.back() = '\0';
        kb_buffer_.pop_back();
    }
}

void App::keyboard_cancel() {
    wipe_string(kb_buffer_);
    screen_ = Screen::Settings;
    settings_row_ = 1;
    flash_.clear();
    invalidate_base();
    note("APOLLON: edition cle API annulee");
}

void App::keyboard_save() {
    if (kb_buffer_.empty()) {
        flash_ = t(Str::KeyEmptyFlash);
        return;
    }
    std::string key = kb_buffer_;
    std::string err;
    const bool ok = write_key_file(key_path_, key, &err);
    wipe_string(key);
    if (!ok) {
        // Le tampon masque est conserve pour permettre de reessayer sans tout retaper.
        flash_ = strprintf(t(Str::FlashKeyError), err.c_str());
        note("APOLLON: echec enregistrement cle API : " + err);
        return;
    }
    wipe_string(kb_buffer_);
    key_present_ = true;
    append_activity("api_key_updated");
    screen_ = Screen::Settings;
    settings_row_ = 1;
    flash_ = t(Str::FlashKeySaved);
    invalidate_base();
    note("APOLLON: cle API enregistree (valeur masquee)");
}

bool App::keyboard_append_char(char ch) {
    if (kb_buffer_.size() >= 512) {
        flash_ = t(Str::KeyLimitFlash);
        return false;
    }
    kb_buffer_.push_back(ch);
    return true;
}

void App::keyboard_activate() {
    if (kb_row_ < 0 || kb_row_ >= 4 || kb_col_ < 0) {
        return;
    }
    if (kb_row_ < 3) {
        if (kb_col_ >= 10) {
            return;
        }
        const char* key = kKeyboardRows[kb_layout_][kb_row_][kb_col_];
        if (key != nullptr && key[0] != '\0') {
            keyboard_append_char(key[0]);
        }
        return;
    }
    switch (kb_col_) {
        case 0:
            kb_layout_ = next_keyboard_layout(kb_layout_);
            flash_.clear();
            invalidate_base();
            break;
        case 1:
            keyboard_backspace();
            break;
        case 2:
            keyboard_cancel();
            break;
        case 3:
            keyboard_save();
            break;
        default:
            break;
    }
}

void App::handle_keyboard_input() {
    const KeyboardInput in = platform_.keyboard_read();
    if (in.text.empty() && in.backspaces == 0 && !in.submit && !in.cancel) {
        return;
    }
    if (in.cancel) {
        keyboard_cancel();
        return;
    }
    bool changed = false;
    for (int i = 0; i < in.backspaces; ++i) {
        if (!kb_buffer_.empty()) {
            changed = true;
        }
        keyboard_backspace();
    }
    bool limit_hit = false;
    int typed = 0;
    for (char ch : in.text) {
        const unsigned char c = static_cast<unsigned char>(ch);
        // La cle API n'accepte que l'ASCII imprimable (pas d'espace ni de controle).
        if (c < 0x21u || c > 0x7Eu) {
            continue;
        }
        if (!keyboard_append_char(static_cast<char>(c))) {
            limit_hit = true;
            break;
        }
        changed = true;
        ++typed;
    }
    if (changed) {
        flash_.clear();
    }
    if (limit_hit) {
        flash_ = t(Str::KeyLimitFlash);
    }
    if (typed > 0 && !kb_usb_logged_) {
        kb_usb_logged_ = true;
        note("APOLLON clavier USB: saisie recue (valeur masquee)");
    }
    if (in.submit) {
        keyboard_save();
    }
}

void App::confirm_delete() {
    std::string err;
    if (delete_key_file(key_path_, &err)) {
        key_present_ = false;
        append_activity("api_key_deleted");
        flash_ = t(Str::FlashKeyDeleted);
        note("APOLLON: cle API supprimee");
    } else {
        flash_ = strprintf(t(Str::FlashDeleteError), err.c_str());
        note("APOLLON: suppression cle API impossible : " + err);
    }
    screen_ = Screen::Settings;
    settings_row_ = 1;
    invalidate_base();
}

void App::seed_default_key() {
    bool installed = false;
    std::string err;
    if (!store_.install_default_key(key_path_, kLocalDefaultApiKey, &installed, &err)) {
        note("APOLLON: cle API par defaut non installee : " + err);
        return;
    }
    if (installed) {
        refresh_key_present();
        note("APOLLON: cle API par defaut installee (valeur masquee)");
    }
}

void App::open_chat() {
    if (!start_error_.empty()) {
        flash_ = t(Str::ChatStorageFlash);
        note("APOLLON: Croix ignoree (stockage en erreur)");
        return;
    }
    flash_.clear();
    chat_scroll_ = 0;
    chat_usb_logged_ = false;
    kb_layout_ = 0;
    kb_row_ = 0;
    kb_col_ = 0;
    screen_ = Screen::Chat;
    invalidate_base();
    note("APOLLON: assistant IA ouvert");
}

void App::chat_backspace() {
    if (!chat_draft_.empty()) {
        chat_draft_.pop_back();
    }
}

bool App::chat_append_char(char ch) {
    if (chat_draft_.size() >= static_cast<std::size_t>(chatui::kMaxChars)) {
        flash_ = t(Str::ChatLimitFlash);
        return false;
    }
    chat_draft_.push_back(ch);
    return true;
}

void App::chat_activate() {
    if (kb_row_ < 0 || kb_row_ >= 4 || kb_col_ < 0) {
        return;
    }
    if (kb_row_ < 3) {
        if (kb_col_ >= 10) {
            return;
        }
        const char* key = kKeyboardRows[kb_layout_][kb_row_][kb_col_];
        if (key != nullptr && key[0] != '\0') {
            if (chat_append_char(key[0])) {
                flash_.clear();
            }
        }
        return;
    }
    switch (kb_col_) {
        case 0:
            kb_layout_ = next_keyboard_layout(kb_layout_);
            flash_.clear();
            invalidate_base();
            break;
        case 1:
            if (chat_append_char(' ')) {
                flash_.clear();
            }
            break;
        case 2:
            chat_backspace();
            flash_.clear();
            break;
        case 3:
            chat_send();
            break;
        default:
            break;
    }
}

void App::handle_chat_keyboard_input() {
    const KeyboardInput in = platform_.keyboard_read();
    if (in.text.empty() && in.backspaces == 0 && !in.submit && !in.cancel) {
        return;
    }
    if (chat_action_.kind != ActionKind::None) {
        // Action en attente de confirmation : Entree execute, Echap refuse, le texte est ignore.
        if (in.submit) {
            accept_chat_action();
        } else if (in.cancel) {
            refuse_chat_action();
        }
        return;
    }
    if (in.cancel) {
        screen_ = Screen::Home;
        focus_home_ = 0;
        flash_.clear();
        invalidate_base();
        note("APOLLON: retour accueil (Echap, assistant)");
        return;
    }
    bool changed = false;
    for (int i = 0; i < in.backspaces; ++i) {
        if (!chat_draft_.empty()) {
            changed = true;
        }
        chat_backspace();
    }
    int typed = 0;
    for (char ch : in.text) {
        const unsigned char c = static_cast<unsigned char>(ch);
        // L'assistant accepte tout l'ASCII imprimable, espace comprise.
        if (c < 0x20u || c > 0x7Eu) {
            continue;
        }
        if (!chat_append_char(static_cast<char>(c))) {
            break;
        }
        changed = true;
        ++typed;
    }
    if (changed) {
        flash_.clear();
    }
    if (typed > 0 && !chat_usb_logged_) {
        chat_usb_logged_ = true;
        note("APOLLON clavier USB: saisie recue dans l'assistant (contenu masque)");
    }
    if (in.submit) {
        chat_send();
    }
}

void App::chat_send() {
    if (screen_ != Screen::Chat) {
        return;
    }
    if (chat_action_.kind != ActionKind::None) {
        return;  // une action attend la confirmation de l'utilisateur
    }
    if (!start_error_.empty()) {
        flash_ = t(Str::ChatStorageFlash);
        return;
    }
    if (chat_waiting_ || busy()) {
        flash_ = t(Str::ChatWaitingFlash);
        note("APOLLON chat: envoi ignore (reponse deja en cours)");
        return;
    }
    std::string text = trim(chat_draft_);
    if (text.empty()) {
        wipe_string(text);
        flash_ = t(Str::ChatEmptyFlash);
        note("APOLLON chat: envoi ignore (message vide)");
        return;
    }
    std::string api_key = read_key_file(key_path_);
    if (api_key.empty()) {
        wipe_string(text);
        flash_ = t(Str::ChatNoKeyFlash);
        note("APOLLON chat: envoi ignore (cle API absente)");
        return;
    }
    chat_.push_back({"user", text});
    std::vector<ChatTurn> turns;
    turns.push_back({"system", t(Str::ChatSystemPrompt)});
    std::vector<const ChatMessage*> history;
    for (const ChatMessage& message : chat_) {
        if (message.role == "user" || message.role == "assistant" || message.role == "action" ||
            message.role == "action_fail") {
            history.push_back(&message);
        }
    }
    const std::size_t max_history = 8;
    const std::size_t first = history.size() > max_history ? history.size() - max_history : 0;
    for (std::size_t i = first; i < history.size(); ++i) {
        std::string content = history[i]->text;
        if (content.size() > 2000) {
            content.resize(2000);
        }
        if (history[i]->role == "action" || history[i]->role == "action_fail") {
            // Resultat d'action transmis a l'IA comme message assistant, fusionne avec la reponse
            // precedente pour eviter deux messages assistant de suite.
            content = "[ACTION RESULT] " + content;
            if (!turns.empty() && turns.back().role == "assistant") {
                turns.back().content += "\n" + content;
            } else {
                turns.push_back({"assistant", content});
            }
            continue;
        }
        turns.push_back({history[i]->role, content});
    }
    const int chars = static_cast<int>(text.size());
    wipe_string(text);
    wipe_string(chat_draft_);
    chat_draft_.clear();
    chat_scroll_ = 0;
    chat_lines_dirty_ = true;
    flash_.clear();
    const std::string model = store_.default_model();
    join_worker();
    {
        std::lock_guard<std::mutex> lock(worker_mu_);
        worker_done_ = false;
        worker_has_result_ = false;
        worker_error_.clear();
        worker_result_ = GroqResult();
        worker_chat_result_ = ChatResult();
        worker_chat_has_result_ = false;
    }
    worker_job_ = WorkerJob::Chat;
    chat_waiting_ = true;
    chat_abandoned_ = false;
    chat_started_ms_ = platform_.now_ms();
    note(strprintf("APOLLON chat: demande envoyee (modele=%s, caracteres=%d)", model.c_str(), chars));
    worker_running_.store(true);
    const std::string lang = lang_code(lang_);
    try {
        worker_ = std::thread(&App::chat_worker_main, this, api_key, model, turns, lang);
    } catch (...) {
        {
            std::lock_guard<std::mutex> lock(worker_mu_);
            worker_done_ = true;
            worker_chat_has_result_ = false;
            worker_error_ = "fil HTTPS impossible a lancer";
        }
        worker_running_.store(false);
    }
    wipe_string(api_key);
}

void App::chat_worker_main(std::string api_key, std::string model, std::vector<ChatTurn> turns, std::string lang) {
    ChatResult result;
    std::string error;
    try {
        result = run_groq_chat(platform_.http(), api_key, model, turns, utc_now_iso(unix_now()), kGroqBaseUrl, kChatTimeoutMs,
                               lang);
    } catch (...) {
        error = "exception interne pendant la demande a l'IA";
    }
    wipe_string(api_key);
    for (ChatTurn& turn : turns) {
        wipe_string(turn.content);
    }
    {
        std::lock_guard<std::mutex> lock(worker_mu_);
        worker_chat_result_ = result;
        worker_chat_has_result_ = error.empty();
        worker_error_ = error;
        worker_done_ = true;
    }
    worker_running_.store(false);
}

void App::poll_chat() {
    if (!chat_waiting_ && !chat_abandoned_) {
        return;
    }
    ChatResult result;
    bool has_result = false;
    bool done = false;
    std::string error;
    {
        std::lock_guard<std::mutex> lock(worker_mu_);
        done = worker_done_ && worker_job_ == WorkerJob::Chat;
        if (done) {
            has_result = worker_chat_has_result_;
            result = worker_chat_result_;
            error = worker_error_;
        }
    }
    if (done) {
        worker_job_ = WorkerJob::None;
        const bool was_abandoned = chat_abandoned_;
        chat_waiting_ = false;
        chat_abandoned_ = false;
        if (was_abandoned) {
            // Reponse arrivee apres la garde de 75 s : deja signalee par l'erreur de delai.
            wipe_string(result.reply);
            note("APOLLON chat: resultat tardif ignore apres delai");
            return;
        }
        if (!has_result) {
            result = ChatResult();
            result.outcome = "internal_error";
            result.message = error.empty() ? "resultat interne indisponible" : error;
        }
        finish_chat(result);
        return;
    }
    if (!chat_waiting_) {
        return;  // delai deja signale : on attend simplement la fin du fil
    }
    const uint64_t now = platform_.now_ms();
    const uint64_t elapsed = now >= chat_started_ms_ ? now - chat_started_ms_ : 0;
    if (elapsed > static_cast<uint64_t>(kChatWaitLimitMs)) {
        chat_waiting_ = false;
        chat_abandoned_ = true;
        ChatResult timeout;
        timeout.outcome = "internal_error";
        timeout.message = strprintf(t(Str::ChatTimeout), kChatWaitLimitMs / 1000);
        finish_chat(timeout);
        note(strprintf("APOLLON chat: delai depasse (%llu ms), fil encore actif",
                       static_cast<unsigned long long>(elapsed)));
    }
}

void App::finish_chat(const ChatResult& result) {
    ChatResult res = result;
    std::string key = read_key_file(key_path_);
    res.message = redact(res.message, key);
    res.reply = redact_lines(res.reply, key);
    wipe_string(key);
    const std::string outcome = res.outcome.empty() ? "internal_error" : res.outcome;
    if (res.ok && !trim(res.reply).empty()) {
        std::string reply = trim(res.reply);
        bool invalid_action = false;
        const AssistantAction act = extract_assistant_action(&reply, &invalid_action);
        reply = trim(reply);
        if (!reply.empty()) {
            chat_.push_back({"assistant", reply});
        }
        if (invalid_action) {
            chat_.push_back({"action_fail", t(Str::ActInvalid)});
            note("APOLLON action: balise d'action invalide ignoree");
        } else if (act.kind != ActionKind::None) {
            chat_action_ = act;
            const std::string log_arg = action_log_arg(act);
            note(strprintf("APOLLON action: demande=%s arg=%s", action_name(act.kind), log_arg.c_str()));
        }
        note(strprintf("APOLLON chat: reponse recue (outcome=ok, caracteres=%d, latence_ms=%d)",
                       static_cast<int>(reply.size()), res.has_latency ? res.latency_ms : -1));
    } else {
        std::string friendly;
        if (outcome == "auth_required") {
            friendly = t(Str::ChatErrNoKey);
        } else if (outcome == "auth_failed") {
            friendly = t(Str::ChatErrAuth);
        } else if (outcome == "network_error") {
            friendly = strprintf(t(Str::ChatErrNetwork), res.message.empty() ? "reseau indisponible" : res.message.c_str());
        } else if (outcome == "http_error") {
            friendly = strprintf(t(Str::ChatErrHttp), res.message.c_str());
        } else if (outcome == "invalid_response") {
            friendly = t(Str::ChatErrInvalid);
        } else {
            friendly = res.message.empty() ? std::string(t(Str::OutInternal)) : res.message;
        }
        chat_.push_back({"error", friendly});
        const std::string status_text = res.has_status ? strprintf("%d", res.status_code) : std::string("aucun");
        note(strprintf("APOLLON chat: echec outcome=%s status=%s message=%s", outcome.c_str(), status_text.c_str(),
                       res.message.c_str()));
    }
    if (chat_.size() > 24) {
        chat_.erase(chat_.begin(), chat_.begin() + static_cast<std::ptrdiff_t>(chat_.size() - 24));
    }
    chat_scroll_ = 0;
    chat_lines_dirty_ = true;
    if (screen_ == Screen::Chat) {
        flash_.clear();
    } else {
        flash_ = t(Str::ChatReadyFlash);
    }
}

std::string App::action_description(const AssistantAction& action) const {
    switch (action.kind) {
        case ActionKind::Capture:
            return t(Str::ActCapture);
        case ActionKind::Infos:
            return t(Str::ActInfos);
        case ActionKind::Notif:
            return strprintf(t(Str::ActNotif), action.arg.c_str());
        case ActionKind::Manette:
            return strprintf(t(Str::ActManette), action.arg.c_str());
        case ActionKind::Langue:
            return strprintf(t(Str::ActLangue), lang_native_name(lang_from_code(action.arg)));
        case ActionKind::Lancer:
            return strprintf(t(Str::ActLancer), action.arg.c_str());
        case ActionKind::Accueil:
            return t(Str::ActAccueil);
        case ActionKind::Extinction:
            return t(Str::ActExtinction);
        case ActionKind::Redemarrage:
            return t(Str::ActRedemarrage);
        default:
            return std::string();
    }
}

std::string App::action_warning(const AssistantAction& action) const {
    switch (action.kind) {
        case ActionKind::Accueil:
            return t(Str::ActWarnHome);
        case ActionKind::Lancer:
            return t(Str::ActWarnLaunch);
        case ActionKind::Extinction:
            return t(Str::ActWarnOff);
        case ActionKind::Redemarrage:
            return t(Str::ActWarnReboot);
        default:
            return std::string();
    }
}

void App::append_chat_action_result(const std::string& text, bool ok) {
    chat_.push_back({ok ? "action" : "action_fail", text});
    if (chat_.size() > 24) {
        chat_.erase(chat_.begin(), chat_.begin() + static_cast<std::ptrdiff_t>(chat_.size() - 24));
    }
    chat_scroll_ = 0;
    chat_lines_dirty_ = true;
}

void App::accept_chat_action() {
    if (chat_action_.kind == ActionKind::None) {
        return;
    }
    const AssistantAction act = chat_action_;
    chat_action_ = AssistantAction();
    const std::string log_arg = action_log_arg(act);
    note(strprintf("APOLLON action: confirmee demande=%s arg=%s", action_name(act.kind), log_arg.c_str()));
    if (act.kind == ActionKind::Langue) {
        // La langue est une action interne : interface + config.json, aucun appel systeme.
        apply_language(lang_from_code(act.arg), true);
        append_chat_action_result(strprintf(t(Str::ActResOk), action_description(act).c_str()), true);
        note(strprintf("APOLLON action: resultat=%s ok=1", action_name(act.kind)));
        return;
    }
    std::string detail;
    const bool ok = platform_.run_action(act.kind, act.arg, &detail);
    detail = sanitize_action_text(detail, 200);
    std::string text;
    if (ok) {
        if (act.kind == ActionKind::Infos && !detail.empty()) {
            text = strprintf(t(Str::ActResInfo), detail.c_str());
        } else {
            text = strprintf(t(Str::ActResOk), action_description(act).c_str());
        }
    } else {
        if (detail.empty()) {
            detail = t(Str::ActFailUnknown);
        }
        text = strprintf(t(Str::ActResFail), action_description(act).c_str(), detail.c_str());
    }
    append_chat_action_result(text, ok);
    if (ok) {
        note(strprintf("APOLLON action: resultat=%s ok=1", action_name(act.kind)));
    } else {
        note(strprintf("APOLLON action: resultat=%s ok=0 detail=%s", action_name(act.kind), detail.c_str()));
    }
}

void App::refuse_chat_action() {
    if (chat_action_.kind == ActionKind::None) {
        return;
    }
    const AssistantAction act = chat_action_;
    chat_action_ = AssistantAction();
    append_chat_action_result(t(Str::ActRefused), false);
    note(strprintf("APOLLON action: refusee demande=%s", action_name(act.kind)));
}

void App::begin_https() {
    if (!start_error_.empty()) {
        flash_ = t(Str::FlashStorageDisabled);
        note("APOLLON: Croix ignoree (stockage en erreur)");
        return;
    }
    if (chat_waiting_ || chat_abandoned_) {
        poll_chat();
    }
    if (busy()) {
        const bool chat_job = worker_job_ == WorkerJob::Chat;
        flash_ = chat_job ? t(Str::ChatBusyTest) : t(Str::FlashBusyAgain);
        note(chat_job ? "APOLLON: Croix ignoree (reponse IA encore en cours)"
                      : "APOLLON: Croix ignoree (test HTTPS encore en cours)");
        return;
    }
    join_worker();
    std::string api_key = read_key_file(key_path_);
    pending_key_present_ = !api_key.empty();
    key_present_ = pending_key_present_;
    flash_.clear();
    has_result_ = false;
    {
        std::lock_guard<std::mutex> lock(worker_mu_);
        worker_done_ = false;
        worker_has_result_ = false;
        worker_error_.clear();
        worker_result_ = GroqResult();
        worker_chat_has_result_ = false;
    }
    worker_job_ = WorkerJob::Probe;
    note(strprintf("APOLLON: test HTTPS demande (cle API : %s)", pending_key_present_ ? "presente" : "absente"));
    wait_started_ms_ = platform_.now_ms();
    screen_ = Screen::Waiting;
    skip_poll_once_ = true;
    invalidate_base();
    worker_running_.store(true);
    const std::string lang = lang_code(lang_);
    try {
        worker_ = std::thread(&App::worker_main, this, api_key, lang);
    } catch (...) {
        {
            std::lock_guard<std::mutex> lock(worker_mu_);
            worker_done_ = true;
            worker_has_result_ = false;
            worker_error_ = "fil HTTPS impossible a lancer";
        }
        worker_running_.store(false);
    }
    wipe_string(api_key);
}

void App::join_worker() {
    if (worker_.joinable()) {
        worker_.join();
    }
}

void App::worker_main(std::string api_key, std::string lang) {
    GroqResult result;
    std::string error;
    try {
        result = run_groq_probe(platform_.http(), api_key, utc_now_iso(unix_now()), kGroqBaseUrl, kHttpsTimeoutMs, lang);
    } catch (...) {
        error = "exception interne pendant le test HTTPS";
    }
    wipe_string(api_key);
    {
        std::lock_guard<std::mutex> lock(worker_mu_);
        worker_result_ = result;
        worker_has_result_ = error.empty();
        worker_error_ = error;
        worker_done_ = true;
    }
    worker_running_.store(false);
}

bool App::poll_https() {
    GroqResult result;
    bool has_result = false;
    bool done = false;
    std::string error;
    {
        std::lock_guard<std::mutex> lock(worker_mu_);
        done = worker_done_;
        if (done) {
            has_result = worker_has_result_;
            result = worker_result_;
            error = worker_error_;
        }
    }
    if (done) {
        worker_job_ = WorkerJob::None;
        if (has_result) {
            finish_result(result, "");
        } else {
            finish_result(GroqResult(), error.empty() ? "resultat interne indisponible" : error);
        }
        return true;
    }
    const uint64_t now = platform_.now_ms();
    const uint64_t elapsed = now >= wait_started_ms_ ? now - wait_started_ms_ : 0;
    if (elapsed > static_cast<uint64_t>(kWaitLimitMs)) {
        timeout_result(elapsed);
        return true;
    }
    return false;
}

void App::timeout_result(uint64_t elapsed_ms) {
    note(strprintf("APOLLON: delai HTTPS depasse (%llu ms), fil encore actif",
                   static_cast<unsigned long long>(elapsed_ms)));
    GroqResult r;
    r.outcome = "internal_error";
    r.ok = false;
    r.checked_at = utc_now_iso(unix_now());
    r.key_present = pending_key_present_;
    r.message = strprintf(t(Str::TimeoutMessage), static_cast<int>(elapsed_ms / 1000));
    finish_result(r, "");
}

void App::finish_result(const GroqResult& result, const std::string& fallback_message) {
    GroqResult r = result;
    if (r.outcome.empty()) {
        r.outcome = "internal_error";
        r.ok = false;
        r.key_present = pending_key_present_;
        r.message = fallback_message.empty() ? "erreur interne" : fallback_message;
    }
    if (r.checked_at.empty()) {
        r.checked_at = utc_now_iso(unix_now());
    }
    std::string key = read_key_file(key_path_);
    r.message = redact(r.message, key);
    wipe_string(key);

    ++tests_run_;
    result_ = r;
    has_result_ = true;

    HttpRecord rec;
    rec.checked_at = r.checked_at;
    rec.outcome = r.outcome;
    rec.ok = r.ok;
    rec.tls_reached = r.tls_reached;
    rec.key_present = r.key_present;
    rec.status_code = r.status_code;
    rec.has_status = r.has_status;
    rec.latency_ms = r.latency_ms;
    rec.has_latency = r.has_latency;
    std::string store_error;
    if (!store_.record_https(rec, &store_error)) {
        note("APOLLON: stockage last_https non ecrit : " + store_error);
    }
    last_https_ = rec;
    has_last_https_ = true;

    const std::string status_text = r.has_status ? strprintf("%d", r.status_code) : std::string("aucun");
    const std::string latency_text = r.has_latency ? strprintf("%d", r.latency_ms) : std::string("aucun");
    const std::string models_text = r.model_count >= 0 ? strprintf("%d", r.model_count) : std::string("aucun");
    note(strprintf("APOLLON: resultat HTTPS outcome=%s ok=%d tls_reached=%d status=%s latency_ms=%s model_count=%s "
                   "key_present=%d message=%s",
                   r.outcome.c_str(), r.ok ? 1 : 0, r.tls_reached ? 1 : 0, status_text.c_str(), latency_text.c_str(),
                   models_text.c_str(), r.key_present ? 1 : 0, r.message.c_str()));

    screen_ = Screen::Result;
    flash_.clear();
    invalidate_base();
}

void App::handle_input(uint32_t p) {
    const bool left = (p & kPadLeft) != 0;
    const bool right = (p & kPadRight) != 0;
    const bool up = (p & kPadUp) != 0;
    const bool down = (p & kPadDown) != 0;
    const bool cross = (p & kPadCross) != 0;
    const bool circle = (p & kPadCircle) != 0;
    const bool square = (p & kPadSquare) != 0;
    const bool triangle = (p & kPadTriangle) != 0;
    const bool options = (p & kPadOptions) != 0;
    const bool l1 = (p & kPadL1) != 0;
    const bool r1 = (p & kPadR1) != 0;

    switch (screen_) {
        case Screen::Home:
            if (left || right) {
                focus_home_ = (focus_home_ + (right ? 1 : 4)) % 5;
                flash_.clear();
            }
            if (cross) {
                if (focus_home_ == 0) {
                    open_chat();
                } else if (focus_home_ == 1) {
                    begin_https();
                } else if (focus_home_ == 2) {
                    screen_ = Screen::Settings;
                    settings_row_ = 0;
                    flash_.clear();
                    invalidate_base();
                    note("APOLLON: ecran=reglages");
                } else if (focus_home_ == 3) {
                    screen_ = Screen::Activity;
                    activity_scroll_ = 0;
                    flash_.clear();
                    invalidate_base();
                    note("APOLLON: ecran=activite");
                } else {
                    screen_ = Screen::System;
                    flash_.clear();
                    invalidate_base();
                    note("APOLLON: ecran=systeme");
                }
            }
            if (triangle) {
                trigger_greeting();
            }
            if (options) {
                open_menu();
            }
            if (circle) {
                if (busy()) {
                    const bool chat_job = worker_job_ == WorkerJob::Chat;
                    flash_ = chat_job ? t(Str::ChatBusyQuit) : t(Str::FlashBusyQuit);
                    note(chat_job ? "APOLLON: sortie ignoree (reponse IA encore en cours)"
                                  : "APOLLON: sortie ignoree (test HTTPS encore en cours)");
                } else {
                    note("APOLLON: sortie demandee (Rond, ecran accueil)");
                    quit_ = true;
                }
            }
            break;

        case Screen::Settings:
            if (up || down) {
                settings_row_ = (settings_row_ + (down ? 1 : 2)) % 3;
                flash_.clear();
            }
            if (left || right) {
                if (settings_row_ == 0) {
                    apply_language(lang_next(lang_, right ? 1 : -1), true);
                }
            }
            if (cross) {
                if (settings_row_ == 0) {
                    apply_language(lang_next(lang_, 1), true);
                } else if (settings_row_ == 1) {
                    open_key_editor();
                } else {
                    if (key_present_) {
                        confirm_focus_ = 0;
                        screen_ = Screen::ConfirmDelete;
                        flash_.clear();
                        invalidate_base();
                        note("APOLLON: confirmation suppression cle API");
                    } else {
                        flash_ = t(Str::FlashNoKeyDelete);
                        note("APOLLON: suppression cle ignoree (aucune cle)");
                    }
                }
            }
            if (circle) {
                screen_ = Screen::Home;
                focus_home_ = 0;
                flash_.clear();
                invalidate_base();
                note("APOLLON: retour accueil (Rond, reglages)");
            }
            if (triangle) {
                trigger_greeting();
            }
            if (options) {
                open_menu();
            }
            break;

        case Screen::KeyEditor:
            if (up || down) {
                const int dir = down ? 1 : -1;
                kb_row_ = (kb_row_ + dir + 4) % 4;
                const int cols = kb_row_ < 3 ? 10 : 4;
                if (kb_col_ >= cols) {
                    kb_col_ = cols - 1;
                }
                flash_.clear();
            }
            if (left || right) {
                const int cols = kb_row_ < 3 ? 10 : 4;
                if (kb_col_ >= cols) {
                    kb_col_ = 0;
                }
                kb_col_ = (kb_col_ + (right ? 1 : cols - 1)) % cols;
                flash_.clear();
            }
            if (cross) {
                keyboard_activate();
            }
            if (square) {
                keyboard_backspace();
            }
            if (triangle) {
                kb_layout_ = next_keyboard_layout(kb_layout_);
                flash_.clear();
                invalidate_base();
            }
            if (options) {
                keyboard_save();
            }
            if (circle) {
                keyboard_cancel();
            }
            break;

        case Screen::Chat:
            if (chat_action_.kind != ActionKind::None) {
                // Confirmation d'action : Croix execute, Rond refuse, le reste est ignore.
                if (cross) {
                    accept_chat_action();
                } else if (circle) {
                    refuse_chat_action();
                }
                break;
            }
            if (left || right) {
                const int cols = kb_row_ < 3 ? 10 : 4;
                if (kb_col_ >= cols) {
                    kb_col_ = 0;
                }
                kb_col_ = (kb_col_ + (right ? 1 : cols - 1)) % cols;
                flash_.clear();
            }
            if (up || down) {
                const int dir = down ? 1 : -1;
                kb_row_ = (kb_row_ + dir + 4) % 4;
                const int cols = kb_row_ < 3 ? 10 : 4;
                if (kb_col_ >= cols) {
                    kb_col_ = cols - 1;
                }
                flash_.clear();
            }
            if (cross) {
                chat_activate();
            }
            if (square) {
                chat_backspace();
                flash_.clear();
            }
            if (triangle) {
                kb_layout_ = next_keyboard_layout(kb_layout_);
                flash_.clear();
                invalidate_base();
            }
            if (options) {
                chat_send();
            }
            if (l1) {
                chat_scroll_ += 3;
            }
            if (r1) {
                chat_scroll_ = std::max(0, chat_scroll_ - 3);
            }
            if (circle) {
                screen_ = Screen::Home;
                focus_home_ = 0;
                flash_.clear();
                invalidate_base();
                note("APOLLON: retour accueil (Rond, assistant)");
            }
            break;

        case Screen::ConfirmDelete:
            if (left || right) {
                confirm_focus_ ^= 1;
            }
            if (cross) {
                if (confirm_focus_ == 1) {
                    confirm_delete();
                } else {
                    screen_ = Screen::Settings;
                    settings_row_ = 1;
                    flash_.clear();
                    invalidate_base();
                    note("APOLLON: suppression cle API annulee");
                }
            }
            if (circle) {
                screen_ = Screen::Settings;
                settings_row_ = 1;
                flash_.clear();
                invalidate_base();
                note("APOLLON: suppression cle API annulee");
            }
            break;

        case Screen::Menu:
            if (left || right) {
                const int col = (menu_index_ % 5 + (right ? 1 : 4)) % 5;
                menu_index_ = (menu_index_ / 5) * 5 + col;
                flash_.clear();
            }
            if (up || down) {
                const int row = (menu_index_ / 5 + 1) % 2;
                menu_index_ = row * 5 + (menu_index_ % 5);
                flash_.clear();
            }
            if (cross) {
                activate_menu_tile();
            }
            if (circle || options) {
                close_menu();
            }
            break;

        case Screen::Activity:
            if (up || down) {
                const int max_scroll = std::max(0, store_.activity_count() - 6);
                activity_scroll_ = std::max(0, std::min(max_scroll, activity_scroll_ + (down ? 1 : -1)));
            }
            if (triangle) {
                trigger_greeting();
            }
            if (circle) {
                screen_ = Screen::Home;
                focus_home_ = 0;
                flash_.clear();
                invalidate_base();
                note("APOLLON: retour accueil (Rond, activite)");
            }
            if (options) {
                open_menu();
            }
            break;

        case Screen::System:
            if (triangle) {
                trigger_greeting();
            }
            if (circle) {
                screen_ = Screen::Home;
                focus_home_ = 0;
                flash_.clear();
                invalidate_base();
                note("APOLLON: retour accueil (Rond, systeme)");
            }
            if (options) {
                open_menu();
            }
            break;

        case Screen::Waiting:
            if (circle && busy()) {
                flash_ = t(Str::FlashBusyQuit);
                note("APOLLON: sortie ignoree (test HTTPS encore en cours)");
            }
            if (cross && busy()) {
                flash_ = t(Str::FlashBusyAgain);
                note("APOLLON: Croix ignoree (test HTTPS encore en cours)");
            }
            break;

        case Screen::Result:
            if (circle) {
                screen_ = Screen::Home;
                focus_home_ = 0;
                flash_.clear();
                invalidate_base();
                note("APOLLON: retour accueil (Rond)");
            } else if (cross) {
                begin_https();
            }
            if (triangle) {
                trigger_greeting();
            }
            if (options) {
                open_menu();
            }
            break;
    }
}

int App::run() {
    trace::mark("run:begin");
    start();
    trace::mark("run:started");
    ButtonTracker pad;
    pad_connected_ = false;
    pad_state_logged_ = false;
    last_mask_ = 0;
    pad_text_.clear();
    flash_.clear();
    quit_ = false;
    skip_poll_once_ = false;
    screen_ = Screen::Home;
    focus_home_ = 0;
    invalidate_base();

    // Premier affichage avant toute lecture manette (comme l'ancienne version).
    trace::mark("run:first_draw:begin");
    draw_current();
    trace::mark("run:first_draw:done");
    trace::mark("run:first_flip:begin");
    flip();
    trace::mark("run:first_flip:done");
    // Gestes de diagnostic installes apres le premier affichage : un sigaction defaillant
    // ne peut pas casser le lancement, et la trace par etapes reste disponible.
    trace::install_crash_handler();
    trace::install_terminate_handler();

    bool first_pad = true;
    for (;;) {
        if (chat_waiting_ || chat_abandoned_) {
            poll_chat();
        }
        if (first_pad) {
            trace::mark("run:first_pad:begin");
        }
        const PadReading rd = platform_.pad_read();
        if (first_pad) {
            trace::mark("run:first_pad:done");
            first_pad = false;
        }
        const uint32_t pressed = pad.pressed(rd.buttons);
        const bool was_connected = pad_connected_;
        pad_connected_ = rd.connected || rd.buttons != 0;
        if (!pad_state_logged_ || was_connected != pad_connected_) {
            note(strprintf("APOLLON pad: manette %s (connected=%d, boutons=0x%s)", pad_connected_ ? "detectee" : "absente",
                           rd.connected ? 1 : 0, hex_u32(rd.buttons).c_str()));
            pad_state_logged_ = true;
        }
        if (rd.buttons != last_mask_) {
            last_mask_ = rd.buttons;
            pad_text_ = button_names(rd.buttons);
            note(strprintf("APOLLON pad: boutons=0x%s (%s)", hex_u32(rd.buttons).c_str(),
                           pad_text_.empty() ? "aucun" : pad_text_.c_str()));
        }

        handle_input(pressed);
        if (screen_ == Screen::KeyEditor) {
            handle_keyboard_input();
        } else if (screen_ == Screen::Chat) {
            handle_chat_keyboard_input();
        }
        if (quit_) {
            break;
        }
        if (screen_ == Screen::Waiting) {
            if (skip_poll_once_) {
                skip_poll_once_ = false;
            } else {
                poll_https();
            }
        }
        draw_current();
        flip();
        platform_.sleep_ms(kFrameSleepMs);
    }
    join_worker();
    wipe_string(kb_buffer_);
    wipe_string(chat_draft_);
    note(strprintf("APOLLON: arret propre - images=%d tests_https=%d", frames_, tests_run_));
    return start_error_.empty() ? 0 : 1;
}

std::string App::summary() const {
    std::string out = std::string(kProgramName) + " - version C++ " + kProgramVersion + "\n";
    out += strprintf("Rendu interne : OK (%d images affichees)\n", frames_);
    if (!start_error_.empty()) {
        out += "Stockage : ECHEC - " + start_error_ + "\n";
    } else if (store_.ready()) {
        out += strprintf("Stockage : %s - demarrage #%d\n", store_.base_dir().c_str(), store_.boot_count());
    }
    if (has_result_) {
        out += "Dernier test HTTPS : " + result_.message + "\n";
    }
    out += "Journal : " + log_path_ + "\n";
    if (out.size() > 700) {
        out = out.substr(0, 697) + "...";
    }
    return out;
}

}  // namespace apollon
