// MG-1024 (the refactor plan F08-2): exact-or-refused integers, valid-or-refused UTF-8 (opt-in strict parse), stable key order and
// one float spelling. Expected values are typed here by hand.
//   util_json_precision_check int | utf8 | order | float_repr
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/analysis/py_json.h"
#include "midigenesis/core/errors.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/text.h"
#include "midigenesis/mgl/ast.h"
#include "mg_test_main.h"
#ifdef MG_UTIL_WITH_REPO_CHECK
#include "helpers/py_json.h"
#endif

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}

bool failsWith(const mg::Result<mg::Json>& r, std::string_view code, std::string_view suffix) {
    if (r.ok()) return false;
    const auto& m = r.error().message;
    return r.error().code == code && m.size() >= suffix.size() && m.compare(m.size() - suffix.size(), suffix.size(), suffix) == 0;
}

void intCase() {
    using mg::Json;
    expect(mg::err::isRegistered("json.not_int"), "json.not_int registered");
    auto big = Json::parse("9223372036854775807");
    expect(big.ok() && big.value().isInt() && big.value().asInt() == INT64_MAX, "int64 max is Int");
    for (const char* t : {"9223372036854775808", "-9223372036854775809"}) {
        auto d = Json::parse(t);
        expect(d.ok() && d.value().type() == Json::Type::Double, std::string("default double ") + t);
        expect(failsWith(Json::parseStrict(t), "json.int_range", " at offset 0"), std::string("strict int_range ") + t);
    }
    expect(failsWith(Json::parseStrict("[1, 99999999999999999999]"), "json.int_range", " at offset 4"),
           "strict int_range offset inside array");
    expect(Json::parseStrict("[1.5e300, 1e3]").ok(), "strict keeps floats");
    auto i = Json(std::int64_t{42}).asIntExact();
    expect(i.ok() && i.value() == 42, "asIntExact int");
    auto f = Json(1.5).asIntExact();
    expect(!f.ok() && f.error().code == "json.not_int" && f.error().message == "not an integer value (double)",
           "asIntExact 1.5");
    expect(Json(1.5).asInt() == 1, "asInt still truncates");
    auto e3 = Json::parse("1e3");
    expect(e3.ok() && !e3.value().asIntExact().ok(), "1e3 is not an integer value");
    expect(!Json("x").asIntExact().ok() && !Json().asIntExact().ok(), "string/null not_int");
    auto u1 = Json::fromUint64(static_cast<std::uint64_t>(INT64_MAX));
    expect(u1.ok() && u1.value().asInt() == INT64_MAX, "fromUint64 max");
    auto u2 = Json::fromUint64(static_cast<std::uint64_t>(INT64_MAX) + 1u);
    expect(!u2.ok() && u2.error().code == "json.int_range", "fromUint64 above max");
    Json::Limits agg{1024, 8, 100};
    expect(Json::parse("[1]", agg).ok() && !agg.strictIntegers && !agg.strictUtf8, "Limits aggregate form");
    for (bool strict : {false, true}) {
        auto z = strict ? Json::parseStrict("-0") : Json::parse("-0");
        expect(z.ok() && z.value().isInt() && z.value().asInt() == 0, "-0 is Int 0");
        auto nz = strict ? Json::parseStrict("-0.0") : Json::parse("-0.0");
        expect(nz.ok() && nz.value().type() == Json::Type::Double && std::signbit(nz.value().asDouble()),
               "-0.0 is negative zero");
    }
}

void utf8Case() {
    using mg::Json;
    const std::vector<std::string> bad = {"\xC3\x28", "\xED\xA0\x80", "\xC0\xAF"};
    for (const auto& b : bad) {
        const std::string str = "\"" + b + "\"";
        expect(failsWith(Json::parseStrict(str), "json.utf8", " at offset 1"), "strict bad string");
        expect(Json::parse(str).ok(), "default accepts bad string");
        const std::string key = "{\"" + b + "\":1}";
        expect(failsWith(Json::parseStrict(key), "json.utf8", " at offset 2"), "strict bad key");
        expect(mg::text::firstInvalidUtf8(b) == 0, "firstInvalidUtf8 at 0");
        expect(!mg::text::isValidUtf8(b) && !mg::mgl::isValidUtf8(b), "both validators refuse");
    }
    expect(failsWith(Json::parseStrict("\"ab\xC3\xA9\xC3\x28\""), "json.utf8", " at offset 5"),
           "offset after a valid sequence");
    expect(mg::text::firstInvalidUtf8("ab\xC3\xA9\xF0\x9F") == 4, "truncated tail offset");
    for (const std::string good : {"\xC3\xA9", "\xF0\x9F\x8E\xB5", "a\xC3\xA9z\xE2\x82\xAC"}) {
        const std::string str = "\"" + good + "\"";
        auto r = Json::parseStrict(str);
        expect(r.ok() && r.value().asString() == good && r.value().dump() == str, "strict accepts valid UTF-8");
        expect(mg::text::isValidUtf8(good) && mg::mgl::isValidUtf8(good), "both validators accept");
    }
    expect(Json::parseStrict("\"\\u0001\"").ok(), "escape accepted");
    for (bool strict : {false, true}) {
        auto r = strict ? Json::parseStrict(std::string("\"\x01\"")) : Json::parse(std::string("\"\x01\""));
        expect(!r.ok() && r.error().code == "json.syntax", "raw control byte json.syntax");
    }
}

void orderCase() {
    using mg::Json;
    std::vector<std::string> compact, indented;
    for (const auto& order : std::vector<std::vector<std::string>>{{"b", "a", "c"}, {"c", "b", "a"}, {"a", "c", "b"}}) {
        Json o = Json::object();
        for (const auto& k : order) o[k] = Json(static_cast<int>(k[0] - 'a'));
        compact.push_back(o.dump());
        indented.push_back(o.dump(2));
    }
    for (std::size_t i = 0; i < compact.size(); ++i) {
        expect(compact[i] == "{\"a\":0,\"b\":1,\"c\":2}", "compact sorted");
        expect(indented[i] == indented[0], "indented identical");
        expect(indented[i] == "{\n  \"a\": 0,\n  \"b\": 1,\n  \"c\": 2\n}", "indented hand-written text");
    }
    auto arr = Json::parse("[3,1,2,{\"z\":1,\"y\":2},{\"x\":0}]");
    expect(arr.ok() && arr.value().dump() == "[3,1,2,{\"y\":2,\"z\":1},{\"x\":0}]", "array order kept");
    auto again = Json::parse(arr.value().dump());
    expect(again.ok() && again.value().dump() == arr.value().dump(), "serialize-parse-serialize");
    auto dup = Json::parse("{\"a\":1,\"a\":2}");
    expect(!dup.ok() && dup.error().code == "json.duplicate_key", "duplicate key refused");
}

// The repo_check py::floatRepr body as it was before MG-1024 forwarded it to pyjson::repr (frozen reference copy
// from tools/repo_check/helpers/py_json.h at 87c432260; the parity sweep below is the proof that the forward is
// behaviour-preserving).
std::string legacyFloatRepr(double d) {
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

// The ux_json.cpp floatRepr body as it was before MG-1024 forwarded its finite branch (frozen reference copy from
// tools/repo_check/checks/ux_json.cpp at b5328f39c; MG-1024 T019).
std::string legacyUxFloatRepr(double d) {
    if (std::isnan(d)) return "NaN";
    if (std::isinf(d)) return d > 0 ? "Infinity" : "-Infinity";
    char buf[64];
    const auto r = std::to_chars(buf, buf + sizeof buf, d, std::chars_format::scientific);
    std::string sci(buf, r.ptr);
    const auto epos = sci.find('e');
    std::string mant = sci.substr(0, epos);
    const int exp = std::stoi(sci.substr(epos + 1));
    const bool neg = !mant.empty() && mant[0] == '-';
    if (neg) mant.erase(0, 1);
    std::string digits;
    for (const char c : mant)
        if (c != '.') digits += c;
    std::string out;
    if (exp >= -4 && exp < 16) {
        if (exp >= 0) {
            if (static_cast<int>(digits.size()) <= exp + 1) {
                out = digits + std::string(static_cast<std::size_t>(exp + 1) - digits.size(), '0') + ".0";
            } else {
                out = digits.substr(0, static_cast<std::size_t>(exp + 1)) + "." + digits.substr(static_cast<std::size_t>(exp + 1));
            }
        } else {
            out = "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
        }
    } else {
        out = digits.substr(0, 1);
        if (digits.size() > 1) out += "." + digits.substr(1);
        char e[16];
        std::snprintf(e, sizeof e, "e%c%02d", exp < 0 ? '-' : '+', exp < 0 ? -exp : exp);
        out += e;
    }
    return neg ? "-" + out : out;
}

void floatReprCase() {
    namespace pj = mg::analysis::pyjson;
    const std::vector<std::pair<double, std::string>> hand = {
        {0.1, "0.1"},           {1e16, "1e+16"},  {1e-5, "1e-05"},
        {123456789.0, "123456789.0"}, {-0.0, "-0.0"}, {5e-324, "5e-324"},
        {1.7976931348623157e308, "1.7976931348623157e+308"}};
    for (const auto& [d, s] : hand) expect(pj::repr(d) == s, "repr " + s);
#ifdef MG_UTIL_WITH_REPO_CHECK
    for (const auto& [d, s] : hand) expect(mg::repo_check::py::floatRepr(d) == s, "py::floatRepr " + s);
#endif
    // The statistics keep their own function (the text of recorded numbers): the same spelling, here and in the sweep below.
    for (const auto& [d, s] : hand) expect(mg::xstats::pyRepr(d) == s, "statistics pyRepr " + s);
    for (const auto& [d, s] : hand) expect(legacyFloatRepr(d) == s, "legacy floatRepr " + s);
    for (const auto& [d, s] : hand) expect(legacyUxFloatRepr(d) == s, "legacy ux floatRepr " + s);
    std::uint64_t x = 0x9E3779B97F4A7C15ull;
    int mismatches = 0;
    for (int i = 0; i < 100000; ++i) {
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        double d;
        std::memcpy(&d, &x, sizeof d);
        if (!std::isfinite(d)) continue;
        if ((legacyFloatRepr(d) != pj::repr(d) || legacyUxFloatRepr(d) != pj::repr(d) || mg::xstats::pyRepr(d) != pj::repr(d)) &&
            ++mismatches <= 3)
            std::cerr << "parity mismatch " << pj::repr(d) << "\n";
    }
    expect(mismatches == 0, "legacy py::floatRepr parity sweep");
}

}  // namespace

MG_TEST_MAIN_ARGS(util_json_precision_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "int")
        intCase();
    else if (mode == "utf8")
        utf8Case();
    else if (mode == "order")
        orderCase();
    else if (mode == "float_repr")
        floatReprCase();
    else {
        std::cerr << "usage: util_json_precision_check int|utf8|order|float_repr\n";
        return 2;
    }
    if (g_failures) return 1;
    std::cout << "json_precision_check: OK\n";
    return 0;
}
