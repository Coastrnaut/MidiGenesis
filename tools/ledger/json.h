// Ordered JSON value with Python json semantics (MG-837, R6-261).
//
// Reads what Python's json.loads accepts (NaN/Infinity, lone surrogates, duplicate keys: the last value wins at the
// first key's position) and writes exactly what json.dumps(value, indent=2) writes (ensure_ascii escapes, Python float
// repr, key order as read). Integers keep their decimal text so arbitrarily large values survive a round trip; strings
// are UTF-8 with lone surrogates kept as 3-byte sequences. Standard C++20 only.
#pragma once

#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace mgledger {

struct Member;

struct Value {
    enum class Kind { Null, Bool, Int, Float, String, Array, Object };
    Kind kind = Kind::Null;
    bool b = false;
    double f = 0.0;
    std::string text;  // Int: canonical decimal text; String: UTF-8 (lone surrogates as 3-byte sequences)
    std::vector<Value> arr;
    std::vector<Member> obj;

    bool isNull() const { return kind == Kind::Null; }
    bool isString() const { return kind == Kind::String; }
    bool isObject() const { return kind == Kind::Object; }
    bool isArray() const { return kind == Kind::Array; }
    bool isNumber() const { return kind == Kind::Bool || kind == Kind::Int || kind == Kind::Float; }

    const Value* find(std::string_view key) const;  // nullptr when absent (objects only)
    Value* find(std::string_view key);
    void set(std::string_view key, Value v);         // replace in place or append

    static Value null();  // defined after Member: libc++ needs Member complete for ~vector<Member>
    static Value boolean(bool v);
    static Value str(std::string s);
    static Value integer(long long v);
};

struct Member {
    std::string key;
    Value value;
};

inline Value Value::null() { return Value{}; }

struct ParseError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Parse a whole document (text already decoded and validated as UTF-8). Throws ParseError.
Value parse(std::string_view text);

// json.dumps(v, indent=2) (no trailing newline).
std::string dumpIndent2(const Value& v);

// Python float repr (as used by json.dumps for finite values and by str()/repr()).
std::string floatRepr(double v);

}  // namespace mgledger
