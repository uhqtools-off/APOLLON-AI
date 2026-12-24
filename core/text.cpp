#include "core/text.hpp"

#include <cctype>
#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

namespace apollon {

std::string strprintf(const char* fmt, ...) {
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    const int n = std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (n < 0) {
        return std::string();
    }
    if (static_cast<std::size_t>(n) < sizeof(buf)) {
        return std::string(buf, static_cast<std::size_t>(n));
    }
    std::string out(static_cast<std::size_t>(n) + 1, '\0');
    va_start(args, fmt);
    std::vsnprintf(&out[0], out.size(), fmt, args);
    va_end(args);
    out.resize(static_cast<std::size_t>(n));
    return out;
}

std::string trim(const std::string& s) {
    std::size_t a = 0;
    std::size_t b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a])) != 0) {
        ++a;
    }
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1])) != 0) {
        --b;
    }
    return s.substr(a, b - a);
}

std::string collapse_spaces(const std::string& s) {
    std::string out;
    bool pending = false;
    for (char ch : s) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f') {
            if (!out.empty()) {
                pending = true;
            }
            continue;
        }
        if (pending) {
            out.push_back(' ');
            pending = false;
        }
        out.push_back(ch);
    }
    return out;
}

std::string shorten(const std::string& text, std::size_t max_len) {
    std::string s = collapse_spaces(text);
    if (max_len == 0) {
        return std::string();
    }
    if (s.size() <= max_len) {
        return s;
    }
    if (max_len <= 3) {
        return s.substr(0, max_len);
    }
    return s.substr(0, max_len - 3) + "...";
}

std::vector<std::string> wrap_text(const std::string& text, std::size_t width, int max_lines) {
    std::vector<std::string> lines;
    if (max_lines < 1) {
        max_lines = 1;
    }
    if (width < 4) {
        width = 4;
    }
    const std::string s = collapse_spaces(text);
    if (s.empty()) {
        lines.push_back(std::string());
        return lines;
    }

    std::vector<std::string> words;
    std::size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && s[i] == ' ') {
            ++i;
        }
        std::size_t j = i;
        while (j < s.size() && s[j] != ' ') {
            ++j;
        }
        if (j > i) {
            std::string word = s.substr(i, j - i);
            while (word.size() > width) {
                words.push_back(word.substr(0, width));
                word = word.substr(width);
            }
            if (!word.empty()) {
                words.push_back(word);
            }
        }
        i = j;
    }

    std::string cur;
    for (const std::string& w : words) {
        if (cur.empty()) {
            cur = w;
        } else if (cur.size() + 1 + w.size() <= width) {
            cur.push_back(' ');
            cur += w;
        } else {
            lines.push_back(cur);
            cur = w;
        }
    }
    if (!cur.empty()) {
        lines.push_back(cur);
    }

    if (static_cast<int>(lines.size()) > max_lines) {
        lines.resize(static_cast<std::size_t>(max_lines));
        lines.back() = lines.back().substr(0, width - 3) + "...";
    }
    return lines;
}

std::string redact(const std::string& text, const std::string& secret) {
    std::string cleaned = text;
    if (!secret.empty()) {
        std::size_t pos = 0;
        while ((pos = cleaned.find(secret, pos)) != std::string::npos) {
            cleaned.replace(pos, secret.size(), "***");
            pos += 3;
        }
    }
    cleaned = collapse_spaces(cleaned);
    if (cleaned.size() > 300) {
        cleaned = cleaned.substr(0, 297) + "...";
    }
    return cleaned;
}

std::string redact_lines(const std::string& text, const std::string& secret, std::size_t max_len) {
    std::string out = text;
    if (!secret.empty()) {
        std::size_t pos = 0;
        while ((pos = out.find(secret, pos)) != std::string::npos) {
            out.replace(pos, secret.size(), "***");
            pos += 3;
        }
    }
    if (out.size() > max_len) {
        out.resize(max_len);
        out += "...";
    }
    return out;
}

std::string hex_u32(uint32_t value) {
    return strprintf("%08X", static_cast<unsigned>(value));
}

namespace {

unsigned char fold_codepoint_raw(unsigned int cp) {
    switch (cp) {
        case 0x00C0: case 0x00C1: case 0x00C2: case 0x00C3: case 0x00C4: case 0x00C5: return 'A';
        case 0x00E0: case 0x00E1: case 0x00E2: case 0x00E3: case 0x00E4: case 0x00E5: return 'a';
        case 0x00C7: return 'C';
        case 0x00E7: return 'c';
        case 0x00C8: case 0x00C9: case 0x00CA: case 0x00CB: return 'E';
        case 0x00E8: case 0x00E9: case 0x00EA: case 0x00EB: return 'e';
        case 0x00CC: case 0x00CD: case 0x00CE: case 0x00CF: return 'I';
        case 0x00EC: case 0x00ED: case 0x00EE: case 0x00EF: return 'i';
        case 0x00D1: return 'N';
        case 0x00F1: return 'n';
        case 0x00D2: case 0x00D3: case 0x00D4: case 0x00D5: case 0x00D6: case 0x00D8: return 'O';
        case 0x00F2: case 0x00F3: case 0x00F4: case 0x00F5: case 0x00F6: case 0x00F8: return 'o';
        case 0x00D9: case 0x00DA: case 0x00DB: case 0x00DC: return 'U';
        case 0x00F9: case 0x00FA: case 0x00FB: case 0x00FC: return 'u';
        case 0x00DD: return 'Y';
        case 0x00FD: case 0x00FF: return 'y';
        case 0x00DF: return 's';
        case 0x0152: return 'O';
        case 0x0153: return 'o';
        case 0x00C6: return 'A';
        case 0x00E6: return 'a';
        case 0x2018: case 0x2019: case 0x201A: return '\'';
        case 0x201C: case 0x201D: case 0x201E: return '"';
        case 0x00AB: case 0x00BB: return '"';
        case 0x2013: case 0x2014: case 0x2212: return '-';
        case 0x2026: return '.';
        case 0x20AC: return 'E';
        case 0x00B0: return 'o';
        case 0x2022: return '*';
        case 0x00A0: return ' ';
        default: return 0;
    }
}

// Decode un point de code UTF-8 a la position i et avance i.
unsigned int next_codepoint(const std::string& s, std::size_t& i) {
    const unsigned char c = static_cast<unsigned char>(s[i]);
    const std::size_t n = s.size();
    auto cont = [&](std::size_t k) -> bool {
        return k < n && (static_cast<unsigned char>(s[k]) & 0xC0u) == 0x80u;
    };
    if (c < 0x80u) {
        ++i;
        return c;
    }
    if ((c & 0xE0u) == 0xC0u && cont(i + 1)) {
        const unsigned int cp = ((static_cast<unsigned int>(c & 0x1Fu)) << 6) |
                                static_cast<unsigned int>(static_cast<unsigned char>(s[i + 1]) & 0x3Fu);
        i += 2;
        return cp;
    }
    if ((c & 0xF0u) == 0xE0u && cont(i + 1) && cont(i + 2)) {
        const unsigned int cp = ((static_cast<unsigned int>(c & 0x0Fu)) << 12) |
                                ((static_cast<unsigned int>(static_cast<unsigned char>(s[i + 1]) & 0x3Fu)) << 6) |
                                static_cast<unsigned int>(static_cast<unsigned char>(s[i + 2]) & 0x3Fu);
        i += 3;
        return cp;
    }
    if ((c & 0xF8u) == 0xF0u && cont(i + 1) && cont(i + 2) && cont(i + 3)) {
        const unsigned int cp = ((static_cast<unsigned int>(c & 0x07u)) << 18) |
                                ((static_cast<unsigned int>(static_cast<unsigned char>(s[i + 1]) & 0x3Fu)) << 12) |
                                ((static_cast<unsigned int>(static_cast<unsigned char>(s[i + 2]) & 0x3Fu)) << 6) |
                                static_cast<unsigned int>(static_cast<unsigned char>(s[i + 3]) & 0x3Fu);
        i += 4;
        return cp;
    }
    ++i;
    return '?';
}

}  // namespace

char fold_codepoint_ascii(unsigned int cp) {
    if (cp >= 0x20u && cp <= 0x7Eu) {
        return static_cast<char>(cp);
    }
    return static_cast<char>(fold_codepoint_raw(cp));
}

std::string fold_to_ascii(const std::string& utf8) {
    std::string out;
    out.reserve(utf8.size());
    std::size_t i = 0;
    while (i < utf8.size()) {
        const unsigned int cp = next_codepoint(utf8, i);
        if (cp >= 0x20u && cp <= 0x7Eu) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x20u) {
            out.push_back(' ');
        } else {
            const unsigned char folded = fold_codepoint_raw(cp);
            out.push_back(static_cast<char>(folded != 0 ? folded : '?'));
        }
    }
    return out;
}

uint64_t unix_now() {
    const std::time_t t = std::time(nullptr);
    return t > 0 ? static_cast<uint64_t>(t) : 0;
}

std::string utc_now_iso(uint64_t epoch_seconds) {
    const long long days = static_cast<long long>(epoch_seconds / 86400ull);
    const int rem = static_cast<int>(epoch_seconds % 86400ull);
    const int hh = rem / 3600;
    const int mm = (rem % 3600) / 60;
    const int ss = rem % 60;
    const long long z = days + 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long year = static_cast<long long>(yoe) + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    const unsigned day = doy - (153 * mp + 2) / 5 + 1;
    const unsigned month = mp + (mp < 10 ? 3 : -9);
    year += (month <= 2) ? 1 : 0;
    return strprintf("%04lld-%02u-%02uT%02d:%02d:%02dZ", year, month, day, hh, mm, ss);
}

std::string random_hex(uint64_t seed, int bytes) {
    uint64_t state = seed != 0 ? seed : 0x9E3779B97F4A7C15ull;
    static const char kDigits[] = "0123456789abcdef";
    std::string out;
    for (int i = 0; i < bytes; ++i) {
        state += 0x9E3779B97F4A7C15ull;
        uint64_t z = state;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        z = z ^ (z >> 31);
        const unsigned char b = static_cast<unsigned char>(z & 0xFFu);
        out.push_back(kDigits[b >> 4]);
        out.push_back(kDigits[b & 15u]);
    }
    return out;
}

void wipe_string(std::string& secret) {
    volatile char* p = secret.empty() ? nullptr : &secret[0];
    for (std::size_t i = 0; i < secret.size(); ++i) {
        p[i] = 0;
    }
    secret.clear();
}

}  // namespace apollon
