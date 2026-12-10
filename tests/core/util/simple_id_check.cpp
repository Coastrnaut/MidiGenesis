// MG-1032 core.util_simple_id (Qt-free, every preset): the simple-id grammars of midigenesis/core/simple_id.h, by
// hand table. Each refusal carries code id.malformed and names its reason.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/errors.h"
#include "midigenesis/core/simple_id.h"

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr, "FAIL %s\n", what.c_str());
}

struct NumberRow {
    char kind;  // 'F' feature id, 'E' experiment id
    std::string in;
    long long value;     // expected value, or -1 for a refusal
    std::string reason;  // expected reason substring for a refusal
};

}  // namespace

MG_TEST_MAIN(util_simple_id_check) {
    const std::vector<NumberRow> numbers = {
        {'F', "MG-999", 999, ""},
        {'F', "MG-1000", 1000, ""},
        {'F', "MG-099", 99, ""},
        {'F', "MG-001", 1, ""},
        {'F', "MG-123456789012345678", 123456789012345678LL, ""},
        {'F', "MG-99", -1, "expected 3..18 digits"},
        {'F', "mg-999", -1, "expected prefix 'MG-'"},
        {'F', "MG--999", -1, "byte 3 is not an ASCII digit"},
        {'F', "MG-+999", -1, "byte 3 is not an ASCII digit"},
        {'F', "MG- 999", -1, "byte 3 is not an ASCII digit"},
        {'F', "MG-999 ", -1, "byte 6 is not an ASCII digit"},
        {'F', "MG-999\n", -1, "byte 6 is not an ASCII digit"},
        {'F', "MG-\xEF\xBC\x99\xEF\xBC\x99\xEF\xBC\x99", -1, "byte 3 is not an ASCII digit"},  // full-width 999
        {'F', "MG-\xD9\xA9\xD9\xA9\xD9\xA9", -1, "byte 3 is not an ASCII digit"},              // Arabic-Indic 999
        {'F', "MG-0999", -1, "leading zero"},
        {'F', "MG-" + std::string(25, '1'), -1, "expected 3..18 digits"},
        {'F', std::string("MG-99\0" "9", 7), -1, "byte 5 is not an ASCII digit"},
        {'F', "", -1, "empty"},
        {'F', "MG-", -1, "expected 3..18 digits"},
        {'E', "E02", 2, ""},
        {'E', "E100", 100, ""},
        {'E', "E99", 99, ""},
        {'E', "E2", -1, "expected 2..3 digits"},
        {'E', "E0002", -1, "expected 2..3 digits"},
        {'E', "E-02", -1, "byte 1 is not an ASCII digit"},
        {'E', "E012", -1, "leading zero"},
        {'E', "e02", -1, "expected prefix 'E'"},
        {'E', "", -1, "empty"},
    };
    for (const auto& r : numbers) {
        const auto got = r.kind == 'F' ? mg::ids::parseFeatureId(r.in) : mg::ids::parseExperimentId(r.in);
        if (r.value >= 0) {
            check(got.ok() && got.value() == static_cast<unsigned long long>(r.value), "accepts '" + r.in + "'");
        } else {
            check(!got.ok(), "refuses '" + r.in + "'");
            if (!got.ok()) {
                check(got.error().code == "id.malformed", "code of '" + r.in + "'");
                check(got.error().message.find(r.reason) != std::string::npos,
                      "reason of '" + r.in + "': " + got.error().message);
            }
        }
    }
    // Messages show non-printable bytes escaped.
    {
        const auto got = mg::ids::parseFeatureId(std::string("MG-1\x01", 5));
        check(!got.ok() && got.error().message.find("'MG-1\\x01'") != std::string::npos, "escaped message");
    }
    const std::string hex32 = "0123456789abcdef0123456789abcdef";
    struct HexRow {
        std::string in, prefix;
        std::size_t digits;
        bool ok;
    };
    const std::vector<HexRow> hexes = {
        {"s_" + hex32, "s_", 32, true},
        {"p_" + hex32, "p_", 32, true},
        {"c_" + hex32, "c_", 32, true},
        {"s_0123456789ABCDEF0123456789abcdef", "s_", 32, false},  // upper hex
        {"s_" + hex32.substr(1), "s_", 32, false},                 // 31 digits
        {"s_" + hex32 + "0", "s_", 32, false},                     // 33 digits
        {"p_" + hex32, "s_", 32, false},                           // wrong prefix
        {"s_" + hex32 + "\n", "s_", 32, false},                    // trailing newline
        {"s_" + hex32.substr(0, 16) + std::string(1, '\0') + hex32.substr(17), "s_", 32, false},  // embedded NUL
        {"S_" + hex32, "s_", 32, false},
        {hex32 + hex32, "", 64, true},                              // sha256 digest
        {(hex32 + hex32).substr(1), "", 64, false},                 // 63 digits
        {"0123456789ABCDEF" + hex32.substr(16) + hex32, "", 64, false},
        {"", "", 0, true},
    };
    for (const auto& h : hexes) {
        const bool got = h.prefix.empty() ? mg::ids::isLowerHex(h.in, h.digits) : mg::ids::isPrefixedHex(h.in, h.prefix, h.digits);
        check(got == h.ok, "hex '" + h.in + "'");
    }
    // MG-1042 kit simple names and path-like values (hand-written table)
    struct Name {
        std::string in;
        bool simple, path;
    };
    const std::string max64(64, 'a'), over64(65, 'a');
    const std::vector<Name> names = {
        {"a", true, false},           {"dev-x1-pocket", true, false}, {"base.repeat", true, false},
        {"9_x", true, false},         {max64, true, false},           {over64, false, false},
        {"", false, false},           {"-a", false, false},           {".a", false, false},
        {"A", false, false},          {"a b", false, false},          {"a..b", false, true},
        {"docs/lab/x.md", false, true}, {"..\\x", false, true},       {"C:/abs/x", false, true},
        {"a\xc3\xa9", false, false}};
    for (const auto& n : names) {
        check(mg::ids::isSimpleName(n.in) == n.simple, "simple name '" + n.in + "'");
        check(mg::ids::hasPathSyntax(n.in) == n.path, "path syntax '" + n.in + "'");
    }
    check(mg::err::isRegistered("id.malformed"), "id.malformed registered");
    check(mg::err::isWellFormedCode(mg::err::kIdMalformed), "id.malformed well formed");
    bool family = false;
    for (auto f : mg::err::kFamilies) family = family || f == "id";
    check(family, "family id");
    if (failures) {
        std::fprintf(stderr, "util_simple_id_check: %d failures\n", failures);
        return 1;
    }
    std::puts("util_simple_id_check: OK");
    return 0;
}
