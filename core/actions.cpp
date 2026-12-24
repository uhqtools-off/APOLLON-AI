#include "core/actions.hpp"

#include <vector>

#include "core/text.hpp"

namespace apollon {

namespace {

char lower_ascii(char c) {
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

std::string lower_ascii_str(const std::string& s) {
    std::string out = s;
    for (char& c : out) {
        c = lower_ascii(c);
    }
    return out;
}

std::string upper_ascii_str(const std::string& s) {
    std::string out = s;
    for (char& c : out) {
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - 'a' + 'A');
        }
    }
    return out;
}

bool starts_with_ci(const std::string& s, std::size_t pos, const char* prefix) {
    for (std::size_t i = 0; prefix[i] != '\0'; ++i) {
        if (pos + i >= s.size() || lower_ascii(s[pos + i]) != lower_ascii(prefix[i])) {
            return false;
        }
    }
    return true;
}

// Nettoie le texte affiche apres retrait des balises : espaces de fin de ligne retires,
// lignes vides de debut/fin retirees, suites de lignes vides reduites a une seule.
std::string clean_display_text(const std::string& in) {
    std::vector<std::string> lines;
    std::size_t pos = 0;
    while (pos <= in.size()) {
        std::size_t end = in.find('\n', pos);
        if (end == std::string::npos) {
            end = in.size();
        }
        std::string line = in.substr(pos, end - pos);
        while (!line.empty() && (line.back() == ' ' || line.back() == '\t' || line.back() == '\r')) {
            line.pop_back();
        }
        lines.push_back(line);
        if (end >= in.size()) {
            break;
        }
        pos = end + 1;
    }
    std::size_t first = 0;
    while (first < lines.size() && trim(lines[first]).empty()) {
        ++first;
    }
    std::size_t last = lines.size();
    while (last > first && trim(lines[last - 1]).empty()) {
        --last;
    }
    std::string out;
    bool prev_blank = false;
    for (std::size_t i = first; i < last; ++i) {
        const bool blank = trim(lines[i]).empty();
        if (blank && prev_blank) {
            continue;
        }
        if (!out.empty()) {
            out.push_back('\n');
        }
        if (!blank) {
            out += lines[i];
        }
        prev_blank = blank;
    }
    return trim(out);
}

bool parse_tag(const std::string& raw, AssistantAction* out) {
    const std::string folded = collapse_spaces(fold_to_ascii(raw));
    if (folded.empty()) {
        return false;
    }
    const std::size_t sp = folded.find(' ');
    const std::string verb = upper_ascii_str(sp == std::string::npos ? folded : folded.substr(0, sp));
    const std::string arg = sp == std::string::npos ? std::string() : trim(folded.substr(sp + 1));

    auto no_arg = [&](ActionKind kind) {
        if (!arg.empty()) {
            return false;  // ces actions n'acceptent aucun argument
        }
        out->kind = kind;
        out->arg.clear();
        return true;
    };

    if (verb == "CAPTURE" || verb == "SCREENSHOT") {
        return no_arg(ActionKind::Capture);
    }
    if (verb == "INFOS" || verb == "INFO") {
        return no_arg(ActionKind::Infos);
    }
    if (verb == "ACCUEIL" || verb == "HOME") {
        return no_arg(ActionKind::Accueil);
    }
    if (verb == "EXTINCTION" || verb == "POWEROFF" || verb == "ETEINDRE") {
        return no_arg(ActionKind::Extinction);
    }
    if (verb == "REDEMARRAGE" || verb == "REBOOT" || verb == "REDEMARRER") {
        return no_arg(ActionKind::Redemarrage);
    }
    if (verb == "NOTIF" || verb == "NOTIFICATION") {
        const std::string text = sanitize_action_text(arg, kMaxNotifChars);
        if (text.empty()) {
            return false;
        }
        out->kind = ActionKind::Notif;
        out->arg = text;
        return true;
    }
    if (verb == "MANETTE" || verb == "LIGHTBAR") {
        std::string hex;
        if (!normalize_color(arg, &hex)) {
            return false;
        }
        out->kind = ActionKind::Manette;
        out->arg = hex;
        return true;
    }
    if (verb == "LANGUE" || verb == "LANG") {
        const std::string code = normalize_language(arg);
        if (code.empty()) {
            return false;
        }
        out->kind = ActionKind::Langue;
        out->arg = code;
        return true;
    }
    if (verb == "LANCER" || verb == "LAUNCH") {
        const std::string id = upper_ascii_str(collapse_spaces(fold_to_ascii(arg)));
        if (!valid_title_id(id)) {
            return false;
        }
        out->kind = ActionKind::Lancer;
        out->arg = id;
        return true;
    }
    return false;
}

bool is_mark_wrap(char c) {
    return c == '*' || c == '_' || c == '`';
}

// Caracteres toleres apres une balise en fin de ligne (ponctuation, marques Markdown).
bool is_line_tail(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '*' || c == '_' || c == '`' || c == '.' || c == ',' ||
           c == ';' || c == '!' || c == ')';
}

// Reconnait "[ACTION" suivi d'espaces optionnels puis de ":" (insensible a la casse).
bool match_action_open(const std::string& text, std::size_t open, std::size_t* content_start) {
    if (open >= text.size() || text[open] != '[' || !starts_with_ci(text, open + 1, "action")) {
        return false;
    }
    std::size_t i = open + 7;
    while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) {
        ++i;
    }
    if (i >= text.size() || text[i] != ':') {
        return false;
    }
    *content_start = i + 1;
    return true;
}

}  // namespace

AssistantAction extract_assistant_action(std::string* reply, bool* invalid) {
    if (invalid != nullptr) {
        *invalid = false;
    }
    AssistantAction result;
    if (reply == nullptr) {
        return result;
    }
    const std::string text = *reply;
    std::string kept;
    kept.reserve(text.size());
    bool found_tag = false;
    bool bad_tag = false;
    std::size_t pos = 0;
    while (pos < text.size()) {
        const std::size_t open = text.find('[', pos);
        if (open == std::string::npos) {
            kept.append(text, pos, std::string::npos);
            break;
        }
        std::size_t content_start = 0;
        if (!match_action_open(text, open, &content_start)) {
            kept.append(text, pos, open - pos + 1);
            pos = open + 1;
            continue;
        }
        std::size_t close = text.find(']', content_start);
        if (close == std::string::npos) {
            // Balise non fermee : on la laisse telle quelle.
            kept.append(text, pos, std::string::npos);
            break;
        }
        // Pour NOTIF (texte libre), un dernier ']' qui ferme la ligne (suivi seulement de
        // ponctuation/Markdown) ferme la balise : le texte peut contenir un ']'.
        const std::string head = lower_ascii_str(trim(text.substr(content_start, close - content_start)));
        std::size_t head_len = 0;
        while (head_len < head.size() && head[head_len] >= 'a' && head[head_len] <= 'z') {
            ++head_len;
        }
        const std::string verb = head.substr(0, head_len);
        if (verb == "notif" || verb == "notification") {
            std::size_t close_line_end = close;
            while (close_line_end < text.size() && text[close_line_end] != '\n') {
                ++close_line_end;
            }
            std::size_t last_close = std::string::npos;
            for (std::size_t i = close_line_end; i > close; --i) {
                if (text[i - 1] == ']') {
                    last_close = i - 1;
                    break;
                }
            }
            if (last_close != std::string::npos) {
                bool tail_ok = true;
                for (std::size_t i = last_close + 1; i < close_line_end; ++i) {
                    if (!is_line_tail(text[i])) {
                        tail_ok = false;
                        break;
                    }
                }
                if (tail_ok) {
                    close = last_close;
                }
            }
        }
        found_tag = true;
        const std::string content = text.substr(content_start, close - content_start);
        AssistantAction parsed;
        if (parse_tag(content, &parsed)) {
            if (result.kind == ActionKind::None) {
                result = parsed;
            }
        } else {
            bad_tag = true;
        }
        // Debut de la ligne du crochet ouvrant.
        std::size_t line_start = open;
        while (line_start > 0 && text[line_start - 1] != '\n') {
            --line_start;
        }
        // Etendue retiree : la balise et les marques Markdown collees (**...**, `...`).
        std::size_t tag_start = open;
        while (tag_start > line_start && is_mark_wrap(text[tag_start - 1])) {
            --tag_start;
        }
        std::size_t tag_end = close + 1;
        while (tag_end < text.size() && text[tag_end] != '\n' && is_mark_wrap(text[tag_end])) {
            ++tag_end;
        }
        // Fin de la ligne du crochet fermant (la balise peut couvrir plusieurs lignes).
        std::size_t line_end = tag_end;
        while (line_end < text.size() && text[line_end] != '\n') {
            ++line_end;
        }
        bool alone_before = true;
        for (std::size_t i = line_start; i < tag_start; ++i) {
            if (text[i] != ' ' && text[i] != '\t' && text[i] != '\r') {
                alone_before = false;
                break;
            }
        }
        bool alone_after = true;
        for (std::size_t i = tag_end; i < line_end; ++i) {
            if (!is_line_tail(text[i])) {
                alone_after = false;
                break;
            }
        }
        if (alone_before && alone_after) {
            // Balise seule sur sa ligne : retirer toute la ligne (pas de ligne vide residuelle).
            kept.append(text, pos, line_start - pos);
            while (!kept.empty() && kept.back() != '\n' &&
                   (kept.back() == ' ' || kept.back() == '\t' || kept.back() == '\r')) {
                kept.pop_back();
            }
            pos = line_end < text.size() ? line_end + 1 : line_end;
        } else {
            kept.append(text, pos, tag_start - pos);
            pos = tag_end;
        }
    }
    if (!found_tag) {
        return result;
    }
    *reply = clean_display_text(kept);
    if (result.kind == ActionKind::None && bad_tag && invalid != nullptr) {
        *invalid = true;
    }
    return result;
}

bool valid_title_id(const std::string& id) {
    if (id.size() != 9) {
        return false;
    }
    for (int i = 0; i < 4; ++i) {
        if (id[static_cast<std::size_t>(i)] < 'A' || id[static_cast<std::size_t>(i)] > 'Z') {
            return false;
        }
    }
    for (int i = 4; i < 9; ++i) {
        if (id[static_cast<std::size_t>(i)] < '0' || id[static_cast<std::size_t>(i)] > '9') {
            return false;
        }
    }
    return true;
}

bool parse_hex_color(const std::string& hex, uint8_t* r, uint8_t* g, uint8_t* b) {
    std::string h = trim(hex);
    if (!h.empty() && h[0] == '#') {
        h.erase(0, 1);
    }
    if (h.size() != 6) {
        return false;
    }
    int v[6];
    for (int i = 0; i < 6; ++i) {
        const char c = h[static_cast<std::size_t>(i)];
        if (c >= '0' && c <= '9') {
            v[i] = c - '0';
        } else if (c >= 'a' && c <= 'f') {
            v[i] = c - 'a' + 10;
        } else if (c >= 'A' && c <= 'F') {
            v[i] = c - 'A' + 10;
        } else {
            return false;
        }
    }
    if (r != nullptr) {
        *r = static_cast<uint8_t>(v[0] * 16 + v[1]);
    }
    if (g != nullptr) {
        *g = static_cast<uint8_t>(v[2] * 16 + v[3]);
    }
    if (b != nullptr) {
        *b = static_cast<uint8_t>(v[4] * 16 + v[5]);
    }
    return true;
}

bool normalize_color(const std::string& input, std::string* out) {
    const std::string folded = lower_ascii_str(collapse_spaces(fold_to_ascii(input)));
    if (folded.empty()) {
        return false;
    }
    struct Named {
        const char* name;
        uint8_t r;
        uint8_t g;
        uint8_t b;
    };
    static const Named kColors[] = {
        {"rouge", 0xFF, 0x3B, 0x30},   {"red", 0xFF, 0x3B, 0x30},      {"rojo", 0xFF, 0x3B, 0x30},
        {"vert", 0x34, 0xD3, 0x99},    {"green", 0x34, 0xD3, 0x99},    {"verde", 0x34, 0xD3, 0x99},
        {"bleu", 0x3B, 0x82, 0xF6},    {"blue", 0x3B, 0x82, 0xF6},     {"azul", 0x3B, 0x82, 0xF6},
        {"jaune", 0xFB, 0xBF, 0x24},   {"yellow", 0xFB, 0xBF, 0x24},   {"amarillo", 0xFB, 0xBF, 0x24},
        {"violet", 0xA7, 0x8B, 0xFA},  {"purple", 0xA7, 0x8B, 0xFA},   {"morado", 0xA7, 0x8B, 0xFA},
        {"cyan", 0x22, 0xD3, 0xEE},    {"cian", 0x22, 0xD3, 0xEE},
        {"rose", 0xF4, 0x72, 0xB6},    {"pink", 0xF4, 0x72, 0xB6},     {"rosa", 0xF4, 0x72, 0xB6},
        {"blanc", 0xFF, 0xFF, 0xFF},   {"white", 0xFF, 0xFF, 0xFF},    {"blanco", 0xFF, 0xFF, 0xFF},
        {"orange", 0xFF, 0x8A, 0x1E},  {"naranja", 0xFF, 0x8A, 0x1E},
        {"turquoise", 0x2D, 0xD4, 0xBF},
    };
    for (const Named& c : kColors) {
        if (folded == c.name) {
            if (out != nullptr) {
                *out = strprintf("#%02X%02X%02X", static_cast<unsigned>(c.r), static_cast<unsigned>(c.g),
                                 static_cast<unsigned>(c.b));
            }
            return true;
        }
    }
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    if (parse_hex_color(folded, &r, &g, &b)) {
        if (out != nullptr) {
            *out = strprintf("#%02X%02X%02X", static_cast<unsigned>(r), static_cast<unsigned>(g),
                             static_cast<unsigned>(b));
        }
        return true;
    }
    return false;
}

std::string normalize_language(const std::string& input) {
    const std::string f = lower_ascii_str(collapse_spaces(fold_to_ascii(input)));
    if (f == "fr" || f == "fr-fr" || f == "francais" || f == "french" || f == "frances") {
        return "fr";
    }
    if (f == "en" || f == "en-us" || f == "en-gb" || f == "english" || f == "anglais" || f == "ingles") {
        return "en";
    }
    if (f == "es" || f == "es-es" || f == "espanol" || f == "spanish" || f == "castellano") {
        return "es";
    }
    return std::string();
}

std::string sanitize_action_text(const std::string& input, std::size_t max_len) {
    const std::string folded = fold_to_ascii(input);
    std::string out;
    out.reserve(folded.size());
    for (char ch : folded) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (c >= 0x20u && c <= 0x7Eu) {
            out.push_back(ch);
        } else {
            out.push_back(' ');
        }
    }
    out = collapse_spaces(out);
    if (out.size() > max_len) {
        out.resize(max_len);
    }
    while (!out.empty() && out.back() == ' ') {
        out.pop_back();
    }
    return out;
}

const char* action_name(ActionKind kind) {
    switch (kind) {
        case ActionKind::Capture:
            return "CAPTURE";
        case ActionKind::Infos:
            return "INFOS";
        case ActionKind::Notif:
            return "NOTIF";
        case ActionKind::Manette:
            return "MANETTE";
        case ActionKind::Langue:
            return "LANGUE";
        case ActionKind::Lancer:
            return "LANCER";
        case ActionKind::Accueil:
            return "ACCUEIL";
        case ActionKind::Extinction:
            return "EXTINCTION";
        case ActionKind::Redemarrage:
            return "REDEMARRAGE";
        default:
            return "AUCUNE";
    }
}

}  // namespace apollon
