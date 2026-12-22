#pragma once
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <cstdlib>

namespace c18 {

// Минимальный JSON-парсер (объекты, массивы, строки, числа, bool, null).
class Json {
public:
    enum Type { Null, Bool, Number, String, Array, Object };
    Type type = Null;
    bool b = false;
    double num = 0;
    std::string str;
    std::vector<Json> arr;
    std::vector<std::pair<std::string, Json>> obj;

    bool IsObject() const { return type == Object; }
    bool IsArray() const { return type == Array; }

    const Json* Get(const std::string& key) const {
        if (type != Object) return nullptr;
        for (auto& kv : obj) if (kv.first == key) return &kv.second;
        return nullptr;
    }
    std::string Str(const std::string& key, const std::string& def = "") const {
        const Json* v = Get(key);
        return (v && v->type == String) ? v->str : def;
    }
    double Num(const std::string& key, double def = 0) const {
        const Json* v = Get(key);
        return (v && v->type == Number) ? v->num : def;
    }
    int Int(const std::string& key, int def = 0) const { return (int)Num(key, def); }
    bool Flag(const std::string& key, bool def = false) const {
        const Json* v = Get(key);
        return (v && v->type == Bool) ? v->b : def;
    }

    // --- парсер ---
    static Json Parse(const std::string& t, std::string* err = nullptr) {
        Json p; p.s = t; p.i = 0;
        Json v = p.parseValue();
        p.ws();
        if (err) *err = p.err;
        return v;
    }
    static Json LoadFile(const std::string& path, std::string* err = nullptr) {
        std::ifstream f(path, std::ios::binary);
        if (!f) { if (err) *err = "не открыт файл " + path; return Json(); }
        std::stringstream ss; ss << f.rdbuf();
        return Parse(ss.str(), err);
    }

private:
    std::string s;
    size_t i = 0;
    std::string err;

    void ws() { while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) ++i; }
    Json parseValue() {
        ws();
        Json v;
        if (i >= s.size()) return v;
        char c = s[i];
        if (c == '{') { return parseObject(); }
        if (c == '[') { return parseArray(); }
        if (c == '"') { v.type = String; v.str = parseString(); return v; }
        if (c == 't' || c == 'f') {
            if (s.compare(i, 4, "true") == 0) { v.type = Bool; v.b = true; i += 4; return v; }
            if (s.compare(i, 5, "false") == 0) { v.type = Bool; v.b = false; i += 5; return v; }
            err = "bad literal"; return v;
        }
        if (c == 'n') { i += 4; v.type = Null; return v; }
        // число
        size_t j = i;
        while (j < s.size() && (s[j] == '-' || s[j] == '+' || s[j] == '.' || s[j] == 'e' || s[j] == 'E' || (s[j] >= '0' && s[j] <= '9'))) ++j;
        v.type = Number;
        v.num = std::atof(s.substr(i, j - i).c_str());
        i = j;
        return v;
    }
    std::string parseString() {
        std::string out;
        ++i; // "
        while (i < s.size() && s[i] != '"') {
            if (s[i] == '\\' && i + 1 < s.size()) {
                char e = s[++i];
                if (e == 'n') out += '\n';
                else if (e == 't') out += '\t';
                else if (e == 'r') out += '\r';
                else out += e;
            } else out += s[i];
            ++i;
        }
        ++i; // закрывающая "
        return out;
    }
    Json parseArray() {
        Json v; v.type = Array; ++i; // [
        for (;;) {
            ws();
            if (i < s.size() && s[i] == ']') { ++i; break; }
            v.arr.push_back(parseValue());
            ws();
            if (i < s.size() && s[i] == ',') ++i;
            else { ws(); if (i < s.size() && s[i] == ']') { ++i; break; } if (i >= s.size()) { err = "array eof"; break; } }
        }
        return v;
    }
    Json parseObject() {
        Json v; v.type = Object; ++i; // {
        for (;;) {
            ws();
            if (i < s.size() && s[i] == '}') { ++i; break; }
            if (i >= s.size() || s[i] != '"') { err = "object key"; break; }
            std::string k = parseString();
            ws();
            if (i < s.size() && s[i] == ':') ++i;
            v.obj.emplace_back(k, parseValue());
            ws();
            if (i < s.size() && s[i] == ',') ++i;
            else { ws(); if (i < s.size() && s[i] == '}') { ++i; break; } }
        }
        return v;
    }
};

} // namespace c18
