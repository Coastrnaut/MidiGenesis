// MG-4144: help_request.h, the one question "does this line ask for help?" that every program asks first.
//   help_request_check
#include <iostream>
#include <string>
#include <vector>

#include "mg_test_main.h"
#include "midigenesis/core/help_request.h"

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    ++g_failures;
    std::cerr << "FAIL: " << what << "\n";
}

using Words = std::vector<std::string>;

void check(Words words, bool asked, const Words& left, const std::string& what) {
    const auto valued = [](const std::string& option) { return option == "out"; };
    expect(mg::takeHelp(words, 0, valued) == asked, what + ": asked for help or not");
    expect(words == left, what + ": the words that are left");
}

}  // namespace

MG_TEST_MAIN(help_request_check) {
    check({}, false, {}, "an empty line");
    check({"run", "a", "--out", "b"}, false, {"run", "a", "--out", "b"}, "a line without help");
    check({"--help", "run", "a"}, true, {"run", "a"}, "first");
    check({"run", "--help", "a"}, true, {"run", "a"}, "in the middle");
    check({"run", "a", "-h"}, true, {"run", "a"}, "last");
    check({"-h", "run", "--help"}, true, {"run"}, "twice");
    check({"run", "--out", "-h"}, false, {"run", "--out", "-h"}, "-h as a value");
    check({"run", "--out", "--help"}, true, {"run", "--out"}, "--help is never a value");
    check({"run", "--json", "-h"}, true, {"run", "--json"}, "-h after an option without a value");
    check({"run", "--helpful", "-hx"}, false, {"run", "--helpful", "-hx"}, "words that only begin like help");

    Words program{"--help", "run"};
    expect(!mg::takeHelp(program, 1) && program.size() == 2, "a word before the start was read");
    Words none;
    expect(!mg::takeHelp(none, 1) && none.empty(), "a start behind the end");
    Words plain{"--out", "-h"};
    expect(mg::takeHelp(plain, 0), "-h where no option takes a value");
    if (g_failures) return 1;
    std::cout << "help_request_check: OK\n";
    return 0;
}
