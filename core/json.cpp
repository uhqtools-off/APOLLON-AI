#include "core/json.hpp"

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace apollon {

Json::Json(bool value) : type_(Type::Bool), bool_(value) {}
Json::Json(int value) : type_(Type::Number), number_(value) {}
Json::Json(long long value) : type_(Type::Number), number_(value) {}
Json::Json(const char* value) : type_(Type::String), string_(value != nullptr ? value : "") {}
Json::Json(std::string value) : type_(Type::String), string_(std::move(value)) {}

Json Json::object() {
    Json j;
    j.type_ = Type::Object;
    return j;
}

Json Json::array() {
    Json j;
    j.type_ = Type::Array;
    return j;
}

bool Json::as_bool(bool fallback) const {
    return type_ == Type::Bool ? bool_ : fallback;
}

long long Json::as_int(long long fallback) const {
    return type_ == Type::Number ? number_ : fallback;
}

const std::string& Json::as_string() const {
    static const std::string kEmpty;
    return type_ == Type::String ? string_ : kEmpty;
}

const Json* Json::find(const std::string& key) const {
    if (type_ != Type::Object) {
        return nullptr;
    }
    const auto it = object_.find(key);
    return it == object_.end() ? nullptr : &it->second;
}

Json* Json::find(const std::string& key) {
    if (type_ != Type::Object) {
        return nullptr;
    }
    const auto it = object_.find(key);
    return it == object_.end() ? nullptr : &it->second;
}

void Json::set(const std::string& key, Json value) {
    if (type_ != Type::Object) {
        type_ = Type::Object;
        object_.clear();
    }
    object_[key] = std::move(value);
}

bool Json::erase(const std::string& key) {
    return type_ == Type::Object ? object_.erase(key) > 0 : false;
}

void Json::push(Json value) {
    if (type_ != Type::Array) {
        type_ = Type::Array;
        array_.clear();
    }
    array_.push_back(std::move(value));
}

bool Json::operator==(const Json& other) const {
    if (type_ != other.type_) {
        return false;
    }
    switch (type_) {
        case Type::Null: return true;
        case Type::Bool: return bool_ == other.bool_;
        case Type::Number: return number_ == other.number_;
        case Type::String: return string_ == other.string_;
        case Type::Array: return array_ == other.array_;
        case Type::Object: return object_ == other.object_;
    }
    return false;
}

namespace {

class Parser {
public:
    explicit Parser(const std::string& text) : s_(text) {}

    bool parse_document(Json* out) {
        skip_ws();
        if (!parse_value(out)) {
            return false;
        }
        skip_ws();
        return pos_ == s_.size();
    }

private:
    const std::string& s_;
    std::size_t pos_ = 0;
    int depth_ = 0;

    void skip_ws() {
        while (pos_ < s_.size()) {
            const char c = s_[pos_];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                ++pos_;
            } else {
                break;
            }
        }
    }

    bool literal(const char* word) {
        const std::size_t n = std::strlen(word);
        if (s_.compare(pos_, n, word) != 0) {
            return false;
        }
        pos_ += n;
        return true;
    }

    static void append_utf8(std::string& out, unsigned int cp) {
        if (cp < 0x80u) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800u) {
            out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else if (cp < 0x10000u) {
            out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else {
            out.push_back(static_cast<char>(0xF0u | (cp >> 18)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        }
    }

    bool hex4(unsigned int* out) {
        if (pos_ + 4 > s_.size()) {
            return false;
        }
        unsigned int v = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = s_[pos_ + static_cast<std::size_t>(i)];
            unsigned int d = 0;
            if (c >= '0' && c <= '9') {
                d = static_cast<unsigned int>(c - '0');
            } else if (c >= 'a' && c <= 'f') {
                d = static_cast<unsigned int>(c - 'a' + 10);
            } else if (c >= 'A' && c <= 'F') {
                d = static_cast<unsigned int>(c - 'A' + 10);
            } else {
                return false;
            }
            v = (v << 4) | d;
        }
        pos_ += 4;
        *out = v;
        return true;
    }

    bool parse_string(std::string* out) {
        if (pos_ >= s_.size() || s_[pos_] != '"') {
            return false;
        }
        ++pos_;
        std::string result;
        while (pos_ < s_.size()) {
            const unsigned char c = static_cast<unsigned char>(s_[pos_]);
            if (c == '"') {
                ++pos_;
                *out = std::move(result);
                return true;
            }
            if (c < 0x20u) {
                return false;
            }
            if (c != '\\') {
                result.push_back(static_cast<char>(c));
                ++pos_;
                continue;
            }
            ++pos_;
            if (pos_ >= s_.size()) {
                return false;
            }
            const char esc = s_[pos_++];
            switch (esc) {
                case '"': result.push_back('"'); break;
                case '\\': result.push_back('\\'); break;
                case '/': result.push_back('/'); break;
                case 'b': result.push_back('\b'); break;
                case 'f': result.push_back('\f'); break;
                case 'n': result.push_back('\n'); break;
                case 'r': result.push_back('\r'); break;
                case 't': result.push_back('\t'); break;
                case 'u': {
                    unsigned int cp = 0;
                    if (!hex4(&cp)) {
                        return false;
                    }
                    if (cp >= 0xD800u && cp <= 0xDBFFu) {
                        if (pos_ + 2 > s_.size() || s_[pos_] != '\\' || s_[pos_ + 1] != 'u') {
                            return false;
                        }
                        pos_ += 2;
                        unsigned int low = 0;
                        if (!hex4(&low) || low < 0xDC00u || low > 0xDFFFu) {
                            return false;
                        }
                        cp = 0x10000u + ((cp - 0xD800u) << 10) + (low - 0xDC00u);
                    }
                    append_utf8(result, cp);
                    break;
                }
                default: return false;
            }
        }
        return false;
    }

    bool parse_number(Json* out) {
        const std::size_t start = pos_;
        if (pos_ < s_.size() && s_[pos_] == '-') {
            ++pos_;
        }
        const std::size_t digits_start = pos_;
        while (pos_ < s_.size() && s_[pos_] >= '0' && s_[pos_] <= '9') {
            ++pos_;
        }
        if (pos_ == digits_start) {
            return false;
        }
        bool is_float = false;
        if (pos_ < s_.size() && s_[pos_] == '.') {
            is_float = true;
            ++pos_;
            const std::size_t frac_start = pos_;
            while (pos_ < s_.size() && s_[pos_] >= '0' && s_[pos_] <= '9') {
                ++pos_;
            }
            if (pos_ == frac_start) {
                return false;
            }
        }
        if (pos_ < s_.size() && (s_[pos_] == 'e' || s_[pos_] == 'E')) {
            is_float = true;
            ++pos_;
            if (pos_ < s_.size() && (s_[pos_] == '+' || s_[pos_] == '-')) {
                ++pos_;
            }
            const std::size_t exp_start = pos_;
            while (pos_ < s_.size() && s_[pos_] >= '0' && s_[pos_] <= '9') {
                ++pos_;
            }
            if (pos_ == exp_start) {
                return false;
            }
        }
        const std::string token = s_.substr(start, pos_ - start);
        long long value = 0;
        if (is_float) {
            value = static_cast<long long>(std::strtod(token.c_str(), nullptr));
        } else {
            errno = 0;
            char* end = nullptr;
            value = std::strtoll(token.c_str(), &end, 10);
            if (errno == ERANGE || end == nullptr || *end != '\0') {
                return false;
            }
        }
        *out = Json(value);
        return true;
    }

    bool parse_value(Json* out) {
        if (++depth_ > 48) {
            return false;
        }
        skip_ws();
        if (pos_ >= s_.size()) {
            return false;
        }
        bool ok = false;
        const char c = s_[pos_];
        if (c == 'n') {
            ok = literal("null");
            *out = Json();
        } else if (c == 't') {
            ok = literal("true");
            *out = Json(true);
        } else if (c == 'f') {
            ok = literal("false");
            *out = Json(false);
        } else if (c == '"') {
            std::string text;
            ok = parse_string(&text);
            if (ok) {
                *out = Json(std::move(text));
            }
        } else if (c == '[') {
            ++pos_;
            Json arr = Json::array();
            skip_ws();
            if (pos_ < s_.size() && s_[pos_] == ']') {
                ++pos_;
                ok = true;
            } else {
                ok = true;
                for (;;) {
                    Json item;
                    if (!parse_value(&item)) {
                        ok = false;
                        break;
                    }
                    arr.push(std::move(item));
                    skip_ws();
                    if (pos_ < s_.size() && s_[pos_] == ',') {
                        ++pos_;
                        continue;
                    }
                    if (pos_ < s_.size() && s_[pos_] == ']') {
                        ++pos_;
                        break;
                    }
                    ok = false;
                    break;
                }
            }
            if (ok) {
                *out = std::move(arr);
            }
        } else if (c == '{') {
            ++pos_;
            Json obj = Json::object();
            skip_ws();
            if (pos_ < s_.size() && s_[pos_] == '}') {
                ++pos_;
                ok = true;
            } else {
                ok = true;
                for (;;) {
                    skip_ws();
                    std::string key;
                    if (!parse_string(&key)) {
                        ok = false;
                        break;
                    }
                    skip_ws();
                    if (pos_ >= s_.size() || s_[pos_] != ':') {
                        ok = false;
                        break;
                    }
                    ++pos_;
                    Json item;
                    if (!parse_value(&item)) {
                        ok = false;
                        break;
                    }
                    obj.set(key, std::move(item));
                    skip_ws();
                    if (pos_ < s_.size() && s_[pos_] == ',') {
                        ++pos_;
                        continue;
                    }
                    if (pos_ < s_.size() && s_[pos_] == '}') {
                        ++pos_;
                        break;
                    }
                    ok = false;
                    break;
                }
            }
            if (ok) {
                *out = std::move(obj);
            }
        } else if (c == '-' || (c >= '0' && c <= '9')) {
            ok = parse_number(out);
        } else {
            ok = false;
        }
        --depth_;
        return ok;
    }
};

void escape_string(const std::string& in, std::string& out) {
    out.push_back('"');
    for (char ch : in) {
        const unsigned char c = static_cast<unsigned char>(ch);
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20u) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04X", static_cast<unsigned>(c));
                    out += buf;
                } else {
                    out.push_back(ch);
                }
                break;
        }
    }
    out.push_back('"');
}

void append_indent(std::string& out, int indent, int level) {
    if (indent <= 0) {
        return;
    }
    out.append(static_cast<std::size_t>(indent * level), ' ');
}

}  // namespace

bool Json::parse(const std::string& text, Json* out) {
    if (out == nullptr) {
        return false;
    }
    Parser parser(text);
    Json value;
    if (!parser.parse_document(&value)) {
        return false;
    }
    *out = std::move(value);
    return true;
}

void Json::dump_to(std::string& out, int indent, int level) const {
    switch (type_) {
        case Type::Null:
            out += "null";
            break;
        case Type::Bool:
            out += bool_ ? "true" : "false";
            break;
        case Type::Number:
            out += std::to_string(number_);
            break;
        case Type::String:
            escape_string(string_, out);
            break;
        case Type::Array: {
            if (array_.empty()) {
                out += "[]";
                break;
            }
            out += '[';
            for (std::size_t i = 0; i < array_.size(); ++i) {
                if (i != 0) {
                    out += ',';
                }
                if (indent > 0) {
                    out += '\n';
                    append_indent(out, indent, level + 1);
                }
                array_[i].dump_to(out, indent, level + 1);
            }
            if (indent > 0) {
                out += '\n';
                append_indent(out, indent, level);
            }
            out += ']';
            break;
        }
        case Type::Object: {
            if (object_.empty()) {
                out += "{}";
                break;
            }
            out += '{';
            bool first = true;
            for (const auto& kv : object_) {
                if (!first) {
                    out += ',';
                }
                first = false;
                if (indent > 0) {
                    out += '\n';
                    append_indent(out, indent, level + 1);
                }
                escape_string(kv.first, out);
                out += (indent > 0) ? ": " : ":";
                kv.second.dump_to(out, indent, level + 1);
            }
            if (indent > 0) {
                out += '\n';
                append_indent(out, indent, level);
            }
            out += '}';
            break;
        }
    }
}

std::string Json::dump(int indent) const {
    std::string out;
    dump_to(out, indent, 0);
    return out;
}

}  // namespace apollon
