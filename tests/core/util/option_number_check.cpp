// MG-4870: option_number.h, the one reader of a number typed as an option: the whole text is the number or it is refused,
// and the refusal names the option, the text and what is allowed.
//   option_number_check
#include <cstdint>
#include <iostream>
#include <string>

#include "mg_test_main.h"
#include "midigenesis/core/option_number.h"

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    ++g_failures;
    std::cerr << "FAIL: " << what << "\n";
}

}  // namespace

MG_TEST_MAIN(option_number_check) {
    for (const char* text : {"", " ", "1,5", "1 2", "1x", "0x", "inf", "nan", "1e999", "1.2.3", "-", "120 bpm"}) {
        expect(!mg::readNumber("--tempo", text).ok(), std::string("a number read from '") + text + "'");
        expect(!mg::readWhole("--seed", text).ok(), std::string("a whole number read from '") + text + "'");
    }
    for (const char* text : {"-1", "+-1", "1.5", ".0", "1.0x", "1.0.0", "-1.0", "1e3", "0x10", "18446744073709551616"})
        expect(!mg::readWhole("--seed", text).ok(), std::string("a whole number read from '") + text + "'");

    const auto tempo = mg::readNumber("--tempo", "120.5"), low = mg::readNumber("--x", "-2.5"), power = mg::readNumber("--x", "1e3");
    // what was read before with a clear meaning stays: blanks around, a plus sign, and 0x78 where an exponent is fine too
    for (const char* text : {" 7", "7 ", "+7", " +7 ", "7\r", "7\r\n", "7.0", "7.000", "+7.0 "})
        expect(mg::readNumber("--x", text).ok() && mg::readNumber("--x", text).value() == 7 && mg::readWhole("--x", text).ok() && mg::readWhole("--x", text).value() == 7,
               std::string("7 read from '") + text + "'");
    expect(mg::readNumber("--x", "0x78").ok() && mg::readNumber("--x", "0x78").value() == 120, "0x78 as a number");
    expect(tempo.ok() && tempo.value() == 120.5 && low.ok() && low.value() == -2.5 && power.ok() && power.value() == 1000, "good numbers");
    expect(mg::readNumberFromZero("--hours", "0").ok() && !mg::readNumberFromZero("--hours", "-0.5").ok(), "a number from 0");
    const auto top = mg::readWhole("--seed", "18446744073709551615"), zeros = mg::readWhole("--seed", "007");
    expect(top.ok() && top.value() == UINT64_MAX && zeros.ok() && zeros.value() == 7, "good whole numbers");
    expect(mg::readWhole("--limit", "1", 1, 9).ok() && mg::readWhole("--limit", "9", 1, 9).ok() && !mg::readWhole("--limit", "0", 1, 9).ok() &&
               !mg::readWhole("--limit", "10", 1, 9).ok(), "the ends of a range");

    expect(mg::readNumber("--tempo", "120,5").error().message == "--tempo must be a number, with a point before decimals (got '120,5')", "the sentence of a number");
    expect(mg::readNumberFromZero("--qa-hours", "-1").error().message == "--qa-hours must be a number from 0, with a point before decimals (got '-1')",
           "the sentence of a number from 0");
    const auto whole = mg::readWhole("--limit", "1,500", 1, 1000);
    expect(whole.error().message == "--limit must be a whole number from 1 to 1000 (got '1,500')" && whole.error().code == "cli.usage", "the sentence of a whole number");
    if (g_failures) return 1;
    std::cout << "option_number_check: OK\n";
    return 0;
}
