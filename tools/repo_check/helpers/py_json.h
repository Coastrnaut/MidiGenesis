#pragma once
// Python-faithful value helpers for ported checks (MG-845, R6-269). Header-only so a porting batch adds no entry to the
// shared helper list. Portable standard C++20; no process start, no network.
//
//   py::Value        JSON value that keeps object key order and the int/float distinction (json.loads semantics)
//   py::eq / less    Python == (numeric cross-type, order-free dicts) and < on numbers and strings
//   py::dumps        json.dumps(value, indent=..., ensure_ascii=...) byte for byte
//   py::str / repr   str() and repr() of values, py::floatRepr for float.__repr__
//   py::fixed        format(x, '.Nf');  py::round(x, n) as Python round() on floats
//   py::Error        a Python exception kind (KeyError, TypeError, ValueError, IndexError) raised by accessors
//   UTF-8 helpers    code point length, slicing, str.split()/strip() whitespace, ord sums
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace mg::repo_check::py {

enum class ErrorKind { Key, Type, Value, Index };

struct Error : std::runtime_error {
    ErrorKind kind;
    Error(ErrorKind k, const std::string& what) : std::runtime_error(what), kind(k) {}
};

[[noreturn]] inline void raise(ErrorKind k, const std::string& what) { throw Error(k, what); }

// ---------------------------------------------------------------------------------------------- UTF-8 helpers
inline std::vector<char32_t> codepoints(std::string_view s) {
    std::vector<char32_t> out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
        if (i + n > s.size()) n = 1;
        char32_t cp = n == 1 ? c : n == 2 ? (c & 0x1F) : n == 3 ? (c & 0x0F) : (c & 0x07);
        for (int k = 1; k < n; ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
        out.push_back(cp);
        i += n;
    }
    return out;
}

inline void appendUtf8(std::string& out, char32_t cp) {
    if (cp < 0x80) {
        out += static_cast<char>(cp);
    } else if (cp < 0x800) {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (cp >> 18));
        out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
}

inline std::size_t cpLen(std::string_view s) { return codepoints(s).size(); }

// s[:n] by code points.
inline std::string cpPrefix(std::string_view s, std::size_t n) {
    const auto cps = codepoints(s);
    std::string out;
    for (std::size_t i = 0; i < cps.size() && i < n; ++i) appendUtf8(out, cps[i]);
    return out;
}

inline long long ordSum(std::string_view s) {
    long long t = 0;
    for (char32_t c : codepoints(s)) t += static_cast<long long>(c);
    return t;
}

// str.isspace() for one code point.
inline bool isSpace(char32_t c) {
    return (c >= 0x09 && c <= 0x0D) || (c >= 0x1C && c <= 0x20) || c == 0x85 || c == 0xA0 || c == 0x1680 ||
           (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000;
}

// str.split() without arguments.
inline std::vector<std::string> split(std::string_view s) {
    std::vector<std::string> out;
    std::string cur;
    bool in = false;
    for (char32_t c : codepoints(s)) {
        if (isSpace(c)) {
            if (in) out.push_back(cur);
            cur.clear();
            in = false;
        } else {
            appendUtf8(cur, c);
            in = true;
        }
    }
    if (in) out.push_back(cur);
    return out;
}

// str.strip() without arguments.
inline std::string strip(std::string_view s) {
    const auto cps = codepoints(s);
    std::size_t b = 0, e = cps.size();
    while (b < e && isSpace(cps[b])) ++b;
    while (e > b && isSpace(cps[e - 1])) --e;
    std::string out;
    for (std::size_t i = b; i < e; ++i) appendUtf8(out, cps[i]);
    return out;
}

inline std::string lowerAscii(std::string_view s) {
    std::string out(s);
    for (auto& ch : out)
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    return out;
}

inline std::string replaceAll(std::string s, std::string_view from, std::string_view to) {
    if (from.empty()) return s;
    std::string out;
    std::size_t pos = 0;
    for (;;) {
        const auto hit = s.find(from, pos);
        if (hit == std::string::npos) break;
        out.append(s, pos, hit - pos);
        out.append(to);
        pos = hit + from.size();
    }
    out.append(s, pos, std::string::npos);
    return out;
}

inline bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
inline bool endsWith(std::string_view s, std::string_view p) {
    return s.size() >= p.size() && s.substr(s.size() - p.size()) == p;
}

// ---------------------------------------------------------------------------------------------- numbers
// float.__repr__: shortest round trip, fixed between 1e-4 and 1e16, '.0' for integral values.
inline std::string floatRepr(double d) {
    if (std::isnan(d)) return "nan";
    if (std::isinf(d)) return d < 0 ? "-inf" : "inf";
    char buf[64];
    const auto r = std::to_chars(buf, buf + sizeof buf, d, std::chars_format::scientific);
    std::string sci(buf, r.ptr);
    std::string sign;
    if (!sci.empty() && sci[0] == '-') {
        sign = "-";
        sci.erase(0, 1);
    }
    const auto epos = sci.find('e');
    std::string mant = sci.substr(0, epos);
    const int exp = std::atoi(sci.c_str() + epos + 1);
    std::string digits;
    for (char c : mant)
        if (c != '.') digits += c;
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
    std::string out;
    if (exp < -4 || exp >= 16) {
        out = digits.substr(0, 1);
        if (digits.size() > 1) out += "." + digits.substr(1);
        const int a = exp < 0 ? -exp : exp;
        out += std::string("e") + (exp < 0 ? "-" : "+") + (a < 10 ? "0" : "") + std::to_string(a);
    } else if (exp >= 0) {
        std::string ip = digits.substr(0, std::min<std::size_t>(digits.size(), static_cast<std::size_t>(exp) + 1));
        while (ip.size() < static_cast<std::size_t>(exp) + 1) ip += '0';
        const std::string fp = digits.size() > static_cast<std::size_t>(exp) + 1 ? digits.substr(exp + 1) : "";
        out = ip + "." + (fp.empty() ? "0" : fp);
    } else {
        out = "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
    }
    return sign + out;
}

// format(x, '.Nf')
inline std::string fixed(double x, int prec) {
    if (std::isnan(x)) return "nan";
    if (std::isinf(x)) return x < 0 ? "-inf" : "inf";
    char buf[512];
    const auto r = std::to_chars(buf, buf + sizeof buf, x, std::chars_format::fixed, prec);
    return std::string(buf, r.ptr);
}

// round(x, n) for a float x.
inline double round(double x, int n) {
    if (!std::isfinite(x)) return x;
    const std::string s = fixed(x, n);
    double v = 0;
    std::from_chars(s.data(), s.data() + s.size(), v);
    return v;
}

// float(text) as Python parses it (surrounding whitespace allowed); nullopt on ValueError.
inline std::optional<double> parseFloat(std::string_view text) {
    std::string t = strip(text);
    if (t.empty()) return std::nullopt;
    std::string low = lowerAscii(t);
    std::string body = low;
    double sign = 1;
    if (!body.empty() && (body[0] == '+' || body[0] == '-')) {
        sign = body[0] == '-' ? -1 : 1;
        body.erase(0, 1);
    }
    if (body == "inf" || body == "infinity") return sign * HUGE_VAL;
    if (body == "nan") return std::nan("");
    std::string clean;
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (t[i] == '_') {
            if (i == 0 || i + 1 >= t.size() || !std::isdigit(static_cast<unsigned char>(t[i - 1])) ||
                !std::isdigit(static_cast<unsigned char>(t[i + 1])))
                return std::nullopt;
            continue;
        }
        clean += t[i];
    }
    const char* b = clean.data();
    if (*b == '+') ++b;
    double v = 0;
    const auto r = std::from_chars(b, clean.data() + clean.size(), v);
    if (r.ec != std::errc() || r.ptr != clean.data() + clean.size()) return std::nullopt;
    return v;
}

// int(text) for base-10 strings (surrounding whitespace, sign and underscores between digits allowed).
inline std::optional<long long> parseInt(std::string_view text) {
    std::string t = strip(text);
    std::string clean;
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (t[i] == '_') {
            if (i == 0 || i + 1 >= t.size() || !std::isdigit(static_cast<unsigned char>(t[i - 1])) ||
                !std::isdigit(static_cast<unsigned char>(t[i + 1])))
                return std::nullopt;
            continue;
        }
        clean += t[i];
    }
    if (clean.empty()) return std::nullopt;
    const char* b = clean.data();
    if (*b == '+') ++b;
    long long v = 0;
    const auto r = std::from_chars(b, clean.data() + clean.size(), v);
    if (r.ec != std::errc() || r.ptr != clean.data() + clean.size() || b == clean.data() + clean.size()) return std::nullopt;
    return v;
}

// ---------------------------------------------------------------------------------------------- Value
class Value {
public:
    enum class Type { Null, Bool, Int, Float, Str, Arr, Obj };

    Value() = default;
    static Value null() { return Value(); }
    static Value boolean(bool b) {
        Value v;
        v.t_ = Type::Bool;
        v.b_ = b;
        return v;
    }
    static Value integer(long long i) {
        Value v;
        v.t_ = Type::Int;
        v.i_ = i;
        return v;
    }
    static Value real(double d) {
        Value v;
        v.t_ = Type::Float;
        v.d_ = d;
        return v;
    }
    static Value string(std::string s) {
        Value v;
        v.t_ = Type::Str;
        v.s_ = std::move(s);
        return v;
    }
    static Value array(std::vector<Value> items = {}) {
        Value v;
        v.t_ = Type::Arr;
        v.items_ = std::move(items);
        return v;
    }
    static Value object() {
        Value v;
        v.t_ = Type::Obj;
        return v;
    }

    Type type() const { return t_; }
    bool isNull() const { return t_ == Type::Null; }
    bool isBool() const { return t_ == Type::Bool; }
    bool isInt() const { return t_ == Type::Int; }
    bool isFloat() const { return t_ == Type::Float; }
    bool isNumber() const { return t_ == Type::Bool || t_ == Type::Int || t_ == Type::Float; }
    bool isStr() const { return t_ == Type::Str; }
    bool isArr() const { return t_ == Type::Arr; }
    bool isObj() const { return t_ == Type::Obj; }

    bool boolean() const { return b_; }
    long long integer() const { return t_ == Type::Bool ? (b_ ? 1 : 0) : i_; }
    double real() const { return t_ == Type::Float ? d_ : static_cast<double>(integer()); }
    // A number as double; TypeError otherwise.
    double num() const {
        if (!isNumber()) raise(ErrorKind::Type, "'<' not supported between instances of '" + typeName() + "' and 'int'");
        return real();
    }
    const std::string& str() const {
        if (!isStr()) raise(ErrorKind::Type, "expected str, got " + typeName());
        return s_;
    }

    // Python truthiness.
    bool truthy() const {
        switch (t_) {
            case Type::Null: return false;
            case Type::Bool: return b_;
            case Type::Int: return i_ != 0;
            case Type::Float: return d_ != 0.0;
            case Type::Str: return !s_.empty();
            case Type::Arr: return !items_.empty();
            case Type::Obj: return !keys_.empty();
        }
        return false;
    }

    std::string typeName() const {
        switch (t_) {
            case Type::Null: return "NoneType";
            case Type::Bool: return "bool";
            case Type::Int: return "int";
            case Type::Float: return "float";
            case Type::Str: return "str";
            case Type::Arr: return "list";
            case Type::Obj: return "dict";
        }
        return "object";
    }

    // len()
    std::size_t size() const {
        if (t_ == Type::Arr) return items_.size();
        if (t_ == Type::Obj) return keys_.size();
        if (t_ == Type::Str) return cpLen(s_);
        raise(ErrorKind::Type, "object of type '" + typeName() + "' has no len()");
    }

    // ---- dict access
    const Value* find(std::string_view key) const {
        if (t_ != Type::Obj) return nullptr;
        for (std::size_t i = 0; i < keys_.size(); ++i)
            if (keys_[i] == key) return &vals_[i];
        return nullptr;
    }
    Value* find(std::string_view key) {
        if (t_ != Type::Obj) return nullptr;
        for (std::size_t i = 0; i < keys_.size(); ++i)
            if (keys_[i] == key) return &vals_[i];
        return nullptr;
    }
    bool contains(std::string_view key) const { return find(key) != nullptr; }
    // d[key]: KeyError when missing, TypeError when not a dict.
    const Value& operator[](std::string_view key) const {
        if (t_ != Type::Obj) raise(ErrorKind::Type, "'" + typeName() + "' object is not subscriptable by str");
        if (const Value* v = find(key)) return *v;
        raise(ErrorKind::Key, "'" + std::string(key) + "'");
    }
    Value& operator[](std::string_view key) {
        if (t_ != Type::Obj) raise(ErrorKind::Type, "'" + typeName() + "' object is not subscriptable by str");
        if (Value* v = find(key)) return *v;
        raise(ErrorKind::Key, "'" + std::string(key) + "'");
    }
    // d.get(key, default): AttributeError (modelled as TypeError) when not a dict.
    // Two overloads instead of a default argument: GCC rejects `Value def = Value()` inside class Value while the
    // class is still incomplete for its default member initializers (CWG 1397). MSVC accepted it (chore C45, B1).
    Value get(std::string_view key) const { return get(key, Value()); }
    Value get(std::string_view key, Value def) const {
        if (t_ != Type::Obj) raise(ErrorKind::Type, "'" + typeName() + "' object has no attribute 'get'");
        if (const Value* v = find(key)) return *v;
        return def;
    }
    void set(std::string_view key, Value v) {
        if (t_ != Type::Obj) raise(ErrorKind::Type, "not a dict");
        if (Value* cur = find(key)) {
            *cur = std::move(v);
            return;
        }
        keys_.emplace_back(key);
        vals_.push_back(std::move(v));
    }
    bool erase(std::string_view key) {
        for (std::size_t i = 0; i < keys_.size(); ++i)
            if (keys_[i] == key) {
                keys_.erase(keys_.begin() + static_cast<std::ptrdiff_t>(i));
                vals_.erase(vals_.begin() + static_cast<std::ptrdiff_t>(i));
                return true;
            }
        return false;
    }
    const std::vector<std::string>& keys() const { return keys_; }
    const std::vector<Value>& values() const { return vals_; }
    std::vector<Value>& values() { return vals_; }

    // ---- list access
    const std::vector<Value>& items() const {
        if (t_ != Type::Arr) raise(ErrorKind::Type, "'" + typeName() + "' object is not iterable as a list");
        return items_;
    }
    std::vector<Value>& items() {
        if (t_ != Type::Arr) raise(ErrorKind::Type, "'" + typeName() + "' object is not iterable as a list");
        return items_;
    }
    const Value& at(long long i) const {
        const auto& it = items();
        const long long n = static_cast<long long>(it.size());
        if (i < 0) i += n;
        if (i < 0 || i >= n) raise(ErrorKind::Index, "list index out of range");
        return it[static_cast<std::size_t>(i)];
    }
    Value& at(long long i) {
        auto& it = items();
        const long long n = static_cast<long long>(it.size());
        if (i < 0) i += n;
        if (i < 0 || i >= n) raise(ErrorKind::Index, "list index out of range");
        return it[static_cast<std::size_t>(i)];
    }
    void push(Value v) { items().push_back(std::move(v)); }

private:
    Type t_ = Type::Null;
    bool b_ = false;
    long long i_ = 0;
    double d_ = 0.0;
    std::string s_;
    std::vector<Value> items_;
    std::vector<std::string> keys_;
    std::vector<Value> vals_;
};

// ---------------------------------------------------------------------------------------------- equality, order
inline bool eq(const Value& a, const Value& b) {
    if (a.isNumber() && b.isNumber()) {
        if (a.isFloat() || b.isFloat()) return a.real() == b.real();
        return a.integer() == b.integer();
    }
    if (a.type() != b.type()) return false;
    switch (a.type()) {
        case Value::Type::Null: return true;
        case Value::Type::Str: return a.str() == b.str();
        case Value::Type::Arr: {
            const auto& x = a.items();
            const auto& y = b.items();
            if (x.size() != y.size()) return false;
            for (std::size_t i = 0; i < x.size(); ++i)
                if (!eq(x[i], y[i])) return false;
            return true;
        }
        case Value::Type::Obj: {
            if (a.keys().size() != b.keys().size()) return false;
            for (std::size_t i = 0; i < a.keys().size(); ++i) {
                const Value* o = b.find(a.keys()[i]);
                if (!o || !eq(a.values()[i], *o)) return false;
            }
            return true;
        }
        default: return false;
    }
}

// a < b for numbers or strings; TypeError otherwise.
inline bool less(const Value& a, const Value& b) {
    if (a.isNumber() && b.isNumber()) {
        if (a.isFloat() || b.isFloat()) return a.real() < b.real();
        return a.integer() < b.integer();
    }
    if (a.isStr() && b.isStr()) return a.str() < b.str();
    raise(ErrorKind::Type, "'<' not supported between instances of '" + a.typeName() + "' and '" + b.typeName() + "'");
}

// ---------------------------------------------------------------------------------------------- str / repr
inline std::string reprString(std::string_view s) {
    const bool hasSingle = s.find('\'') != std::string_view::npos;
    const bool hasDouble = s.find('"') != std::string_view::npos;
    const char q = hasSingle && !hasDouble ? '"' : '\'';
    std::string out(1, q);
    for (char32_t c : codepoints(s)) {
        if (c == '\\') out += "\\\\";
        else if (c == static_cast<char32_t>(q)) {
            out += '\\';
            out += q;
        } else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c < 0x20 || (c >= 0x7F && c <= 0xA0) || c == 0xAD) {
            static const char* hex = "0123456789abcdef";
            out += "\\x";
            out += hex[(c >> 4) & 0xF];
            out += hex[c & 0xF];
        } else if (c == 0x2028 || c == 0x2029) {
            out += c == 0x2028 ? "\\u2028" : "\\u2029";
        } else {
            appendUtf8(out, c);
        }
    }
    out += q;
    return out;
}

inline std::string repr(const Value& v);

inline std::string str(const Value& v) {
    switch (v.type()) {
        case Value::Type::Null: return "None";
        case Value::Type::Bool: return v.boolean() ? "True" : "False";
        case Value::Type::Int: return std::to_string(v.integer());
        case Value::Type::Float: return floatRepr(v.real());
        case Value::Type::Str: return v.str();
        case Value::Type::Arr: {
            std::string out = "[";
            const auto& it = v.items();
            for (std::size_t i = 0; i < it.size(); ++i) out += (i ? ", " : "") + repr(it[i]);
            return out + "]";
        }
        case Value::Type::Obj: {
            std::string out = "{";
            for (std::size_t i = 0; i < v.keys().size(); ++i)
                out += (i ? ", " : "") + reprString(v.keys()[i]) + ": " + repr(v.values()[i]);
            return out + "}";
        }
    }
    return "";
}

inline std::string repr(const Value& v) { return v.isStr() ? reprString(v.str()) : str(v); }

inline std::string reprList(const std::vector<std::string>& items) {
    std::string out = "[";
    for (std::size_t i = 0; i < items.size(); ++i) out += (i ? ", " : "") + reprString(items[i]);
    return out + "]";
}

inline std::string reprIntList(const std::vector<long long>& items) {
    std::string out = "[";
    for (std::size_t i = 0; i < items.size(); ++i) out += (i ? ", " : "") + std::to_string(items[i]);
    return out + "]";
}

// ---------------------------------------------------------------------------------------------- json.dumps
inline void dumpString(std::string& out, std::string_view s, bool ensureAscii) {
    static const char* hex = "0123456789abcdef";
    const auto u4 = [&](unsigned v) {
        out += "\\u";
        out += hex[(v >> 12) & 0xF];
        out += hex[(v >> 8) & 0xF];
        out += hex[(v >> 4) & 0xF];
        out += hex[v & 0xF];
    };
    out += '"';
    for (char32_t c : codepoints(s)) {
        switch (c) {
            case '"': out += "\\\""; continue;
            case '\\': out += "\\\\"; continue;
            case '\n': out += "\\n"; continue;
            case '\r': out += "\\r"; continue;
            case '\t': out += "\\t"; continue;
            case '\b': out += "\\b"; continue;
            case '\f': out += "\\f"; continue;
            default: break;
        }
        if (c < 0x20) {
            u4(c);
        } else if (ensureAscii && c > 0x7E) {
            if (c >= 0x10000) {
                const char32_t v = c - 0x10000;
                u4(0xD800 | ((v >> 10) & 0x3FF));
                u4(0xDC00 | (v & 0x3FF));
            } else {
                u4(c);
            }
        } else {
            appendUtf8(out, c);
        }
    }
    out += '"';
}

inline void dumpTo(std::string& out, const Value& v, int indent, bool ensureAscii, int level) {
    const auto nl = [&](int lv) {
        out += '\n';
        out.append(static_cast<std::size_t>(indent * lv), ' ');
    };
    switch (v.type()) {
        case Value::Type::Null: out += "null"; return;
        case Value::Type::Bool: out += v.boolean() ? "true" : "false"; return;
        case Value::Type::Int: out += std::to_string(v.integer()); return;
        case Value::Type::Float: {
            const double d = v.real();
            out += std::isnan(d) ? "NaN" : std::isinf(d) ? (d < 0 ? "-Infinity" : "Infinity") : floatRepr(d);
            return;
        }
        case Value::Type::Str: dumpString(out, v.str(), ensureAscii); return;
        case Value::Type::Arr: {
            const auto& it = v.items();
            if (it.empty()) {
                out += "[]";
                return;
            }
            out += '[';
            for (std::size_t i = 0; i < it.size(); ++i) {
                if (i) out += indent >= 0 ? "," : ", ";
                if (indent >= 0) nl(level + 1);
                dumpTo(out, it[i], indent, ensureAscii, level + 1);
            }
            if (indent >= 0) nl(level);
            out += ']';
            return;
        }
        case Value::Type::Obj: {
            if (v.keys().empty()) {
                out += "{}";
                return;
            }
            out += '{';
            for (std::size_t i = 0; i < v.keys().size(); ++i) {
                if (i) out += indent >= 0 ? "," : ", ";
                if (indent >= 0) nl(level + 1);
                dumpString(out, v.keys()[i], ensureAscii);
                out += ": ";
                dumpTo(out, v.values()[i], indent, ensureAscii, level + 1);
            }
            if (indent >= 0) nl(level);
            out += '}';
            return;
        }
    }
}

// json.dumps(v, indent=indent (negative: None), ensure_ascii=ensureAscii)
inline std::string dumps(const Value& v, int indent = -1, bool ensureAscii = true) {
    std::string out;
    dumpTo(out, v, indent, ensureAscii, 0);
    return out;
}

// ---------------------------------------------------------------------------------------------- json.loads
class Parser {
public:
    explicit Parser(std::string_view t) : t_(t) {}
    std::optional<Value> run(std::string* err) {
        try {
            if (t_.size() >= 3 && static_cast<unsigned char>(t_[0]) == 0xEF && static_cast<unsigned char>(t_[1]) == 0xBB &&
                static_cast<unsigned char>(t_[2]) == 0xBF)
                fail("Unexpected UTF-8 BOM (decode using utf-8-sig)");
            ws();
            Value v = value(0);
            ws();
            if (p_ != t_.size()) fail("Extra data");
            return v;
        } catch (const std::runtime_error& e) {
            if (err) *err = e.what();
            return std::nullopt;
        }
    }

private:
    std::string_view t_;
    std::size_t p_ = 0;

    [[noreturn]] void fail(const std::string& msg) const {
        int line = 1, col = 1;
        for (std::size_t i = 0; i < p_ && i < t_.size(); ++i) {
            if (t_[i] == '\n') {
                ++line;
                col = 1;
            } else {
                ++col;
            }
        }
        throw std::runtime_error(msg + ": line " + std::to_string(line) + " column " + std::to_string(col) + " (char " +
                                 std::to_string(p_) + ")");
    }
    void ws() {
        while (p_ < t_.size() && (t_[p_] == ' ' || t_[p_] == '\t' || t_[p_] == '\n' || t_[p_] == '\r')) ++p_;
    }
    bool lit(std::string_view w) {
        if (t_.substr(p_, w.size()) == w) {
            p_ += w.size();
            return true;
        }
        return false;
    }
    Value value(int depth) {
        if (depth > 512) fail("too deeply nested");
        if (p_ >= t_.size()) fail("Expecting value");
        const char c = t_[p_];
        if (c == '{') return obj(depth);
        if (c == '[') return arr(depth);
        if (c == '"') return Value::string(string());
        if (lit("null")) return Value();
        if (lit("true")) return Value::boolean(true);
        if (lit("false")) return Value::boolean(false);
        if (lit("NaN")) return Value::real(std::nan(""));
        if (lit("Infinity")) return Value::real(HUGE_VAL);
        if (lit("-Infinity")) return Value::real(-HUGE_VAL);
        if (c == '-' || (c >= '0' && c <= '9')) return number();
        fail("Expecting value");
    }
    Value number() {
        const std::size_t b = p_;
        if (t_[p_] == '-') ++p_;
        if (p_ >= t_.size() || !(t_[p_] >= '0' && t_[p_] <= '9')) {
            p_ = b;
            fail("Expecting value");
        }
        if (t_[p_] == '0') ++p_;
        else
            while (p_ < t_.size() && t_[p_] >= '0' && t_[p_] <= '9') ++p_;
        bool isFloat = false;
        if (p_ + 1 < t_.size() && t_[p_] == '.' && t_[p_ + 1] >= '0' && t_[p_ + 1] <= '9') {
            isFloat = true;
            ++p_;
            while (p_ < t_.size() && t_[p_] >= '0' && t_[p_] <= '9') ++p_;
        }
        if (p_ < t_.size() && (t_[p_] == 'e' || t_[p_] == 'E')) {
            std::size_t q = p_ + 1;
            if (q < t_.size() && (t_[q] == '+' || t_[q] == '-')) ++q;
            if (q < t_.size() && t_[q] >= '0' && t_[q] <= '9') {
                isFloat = true;
                p_ = q;
                while (p_ < t_.size() && t_[p_] >= '0' && t_[p_] <= '9') ++p_;
            }
        }
        const std::string_view s = t_.substr(b, p_ - b);
        if (!isFloat) {
            long long v = 0;
            const auto r = std::from_chars(s.data(), s.data() + s.size(), v);
            if (r.ec == std::errc()) return Value::integer(v);
        }
        double d = 0;
        std::from_chars(s.data(), s.data() + s.size(), d);
        return Value::real(d);
    }
    unsigned hex4() {
        if (p_ + 4 > t_.size()) fail("Invalid \\uXXXX escape");
        unsigned v = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = t_[p_ + i];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= static_cast<unsigned>(c - '0');
            else if (c >= 'a' && c <= 'f') v |= static_cast<unsigned>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') v |= static_cast<unsigned>(c - 'A' + 10);
            else fail("Invalid \\uXXXX escape");
        }
        p_ += 4;
        return v;
    }
    std::string string() {
        ++p_;
        std::string out;
        for (;;) {
            if (p_ >= t_.size()) fail("Unterminated string starting at");
            const char c = t_[p_];
            if (c == '"') {
                ++p_;
                return out;
            }
            if (static_cast<unsigned char>(c) < 0x20) fail("Invalid control character at");
            if (c != '\\') {
                out += c;
                ++p_;
                continue;
            }
            ++p_;
            if (p_ >= t_.size()) fail("Unterminated string starting at");
            const char e = t_[p_++];
            switch (e) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    char32_t cp = hex4();
                    if (cp >= 0xD800 && cp <= 0xDBFF && t_.substr(p_, 2) == "\\u") {
                        const std::size_t save = p_;
                        p_ += 2;
                        const unsigned lo = hex4();
                        if (lo >= 0xDC00 && lo <= 0xDFFF) cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                        else p_ = save;
                    }
                    appendUtf8(out, cp);
                    break;
                }
                default: fail("Invalid \\escape");
            }
        }
    }
    Value arr(int depth) {
        ++p_;
        Value v = Value::array();
        ws();
        if (p_ < t_.size() && t_[p_] == ']') {
            ++p_;
            return v;
        }
        for (;;) {
            ws();
            v.push(value(depth + 1));
            ws();
            if (p_ < t_.size() && t_[p_] == ',') {
                ++p_;
                continue;
            }
            if (p_ < t_.size() && t_[p_] == ']') {
                ++p_;
                return v;
            }
            fail("Expecting ',' delimiter");
        }
    }
    Value obj(int depth) {
        ++p_;
        Value v = Value::object();
        ws();
        if (p_ < t_.size() && t_[p_] == '}') {
            ++p_;
            return v;
        }
        for (;;) {
            ws();
            if (p_ >= t_.size() || t_[p_] != '"') fail("Expecting property name enclosed in double quotes");
            std::string k = string();
            ws();
            if (p_ >= t_.size() || t_[p_] != ':') fail("Expecting ':' delimiter");
            ++p_;
            ws();
            v.set(k, value(depth + 1));
            ws();
            if (p_ < t_.size() && t_[p_] == ',') {
                ++p_;
                continue;
            }
            if (p_ < t_.size() && t_[p_] == '}') {
                ++p_;
                return v;
            }
            fail("Expecting ',' delimiter");
        }
    }
};

inline std::optional<Value> loads(std::string_view text, std::string* err = nullptr) { return Parser(text).run(err); }

// ---------------------------------------------------------------------------------------------- files
// Path.read_text(encoding="utf-8"): universal newlines (CRLF and CR become LF). nullopt when unreadable (OSError).
inline std::optional<std::string> readText(const std::filesystem::path& p) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(p, ec)) return std::nullopt;
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    std::string raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::string out;
    out.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\r') {
            out += '\n';
            if (i + 1 < raw.size() && raw[i + 1] == '\n') ++i;
        } else {
            out += raw[i];
        }
    }
    return out;
}

// Path.write_text(text, encoding="utf-8", newline="\n").
inline bool writeText(const std::filesystem::path& p, std::string_view text) {
    std::error_code ec;
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path(), ec);
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    return static_cast<bool>(out);
}

// Copies a folder tree (planted cases start from a copy of the real input).
inline bool copyTree(const std::filesystem::path& from, const std::filesystem::path& to) {
    std::error_code ec;
    std::filesystem::create_directories(to, ec);
    std::filesystem::copy(from, to, std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing, ec);
    return !ec;
}

}  // namespace mg::repo_check::py
