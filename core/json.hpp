// JSON minimal (Valeur, analyse, ecriture indantee) sans dependance externe.
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace apollon {

class Json {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    Json() = default;
    explicit Json(bool value);
    explicit Json(int value);
    explicit Json(long long value);
    explicit Json(const char* value);
    explicit Json(std::string value);

    static Json object();
    static Json array();

    // Retourne false si le texte n'est pas un JSON valide.
    static bool parse(const std::string& text, Json* out);

    Type type() const { return type_; }
    bool is_null() const { return type_ == Type::Null; }
    bool is_bool() const { return type_ == Type::Bool; }
    bool is_number() const { return type_ == Type::Number; }
    bool is_string() const { return type_ == Type::String; }
    bool is_array() const { return type_ == Type::Array; }
    bool is_object() const { return type_ == Type::Object; }

    bool as_bool(bool fallback = false) const;
    long long as_int(long long fallback = 0) const;
    const std::string& as_string() const;

    const std::vector<Json>& items() const { return array_; }
    std::vector<Json>& items() { return array_; }
    const std::map<std::string, Json>& members() const { return object_; }
    std::map<std::string, Json>& members() { return object_; }

    const Json* find(const std::string& key) const;
    Json* find(const std::string& key);
    bool has(const std::string& key) const { return find(key) != nullptr; }

    void set(const std::string& key, Json value);
    bool erase(const std::string& key);
    void push(Json value);

    std::string dump(int indent = 2) const;

    bool operator==(const Json& other) const;
    bool operator!=(const Json& other) const { return !(*this == other); }

private:
    void dump_to(std::string& out, int indent, int level) const;

    Type type_ = Type::Null;
    bool bool_ = false;
    long long number_ = 0;
    std::string string_;
    std::vector<Json> array_;
    std::map<std::string, Json> object_;
};

}  // namespace apollon
