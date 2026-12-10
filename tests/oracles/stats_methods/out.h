// Result values and canonical JSON output of the independent statistics oracle mg_oracle_stats_methods (MG-1047).
// Standard C++20 only; shares no code with the product (oracle independence rules R1-R7).
#pragma once

#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace sm {

// One result field: a number, an integer, a string, a list of numbers (MG-1048 adjusted p) or null.
struct Field {
    enum class Kind { Null, Number, Integer, Text, List };
    Kind kind = Kind::Null;
    double num = 0.0;
    std::int64_t integer = 0;
    std::string text;
    std::vector<double> list;
};

Field num(double v);
Field integer(std::int64_t v);
Field text(const std::string& v);
Field list(const std::vector<double>& v);
Field null();

// Result of one case: fields by name (printed in key order). A null value is accompanied by a `reason` text field.
using Result = std::map<std::string, Field>;

// A refused input (exit code 5): the field named and the reason.
struct Refusal : std::runtime_error {
    std::string field;
    std::string reason;
    Refusal(std::string f, std::string r) : std::runtime_error(f + ": " + r), field(std::move(f)), reason(std::move(r)) {}
};

// Shortest round-trip decimal form of a double (std::to_chars); integral values keep a ".0".
std::string formatNumber(double v);
std::string quote(const std::string& s);
std::string fieldJson(const Field& f);
std::string resultJson(const std::string& name, const Result& r);

}  // namespace sm
