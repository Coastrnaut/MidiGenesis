// Minimal JSON reader of the independent metric-family oracle (MG-843, R6-267).
// Standard C++20 only. It shares no code with the product (independence rule): never include product headers here.
#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace oracle {

class JValue {
public:
    enum class Kind { Null, Bool, Number, String, Array, Object };

    Kind kind = Kind::Null;
    bool b = false;
    double num = 0.0;
    bool isInt = false;  // number token without fraction or exponent
    std::string str;
    std::vector<JValue> arr;
    std::vector<std::pair<std::string, JValue>> obj;  // insertion order kept

    // Special members declared here and defaulted after the class: left implicit, clang with libstdc++ 13 defines them
    // while std::pair<std::string, JValue> is still being instantiated and rejects the incomplete pair (fix round F1).
    JValue();
    JValue(const JValue&);
    JValue(JValue&&) noexcept;
    JValue& operator=(const JValue&);
    JValue& operator=(JValue&&) noexcept;
    ~JValue();

    bool isNull() const { return kind == Kind::Null; }
    bool has(const std::string& key) const;
    // Member access; throws std::runtime_error naming the key when missing.
    const JValue& operator[](const std::string& key) const;
    const JValue& operator[](std::size_t i) const;
    std::size_t size() const;
    double d() const;                // number (or bool as 0/1)
    std::int64_t i() const;          // number truncated to integer
    bool truthy() const;             // bool, or number != 0
    const std::string& s() const;    // string
};

inline JValue::JValue() = default;
inline JValue::JValue(const JValue&) = default;
inline JValue::JValue(JValue&&) noexcept = default;
inline JValue& JValue::operator=(const JValue&) = default;
inline JValue& JValue::operator=(JValue&&) noexcept = default;
inline JValue::~JValue() = default;
inline std::size_t JValue::size() const { return kind == Kind::Array ? arr.size() : obj.size(); }

// Parses a whole JSON document; throws std::runtime_error with the byte offset on malformed input.
JValue parseJson(const std::string& text);
// Reads and parses a file; throws std::runtime_error naming the file when it cannot be read or parsed.
JValue readJsonFile(const std::string& path);

}  // namespace oracle
