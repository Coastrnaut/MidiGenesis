// evidence.mg5009.e32_only_hit: planted, synthetic checks of how E32 reads a pair in which nothing was compared
// (tools/evidence/entries/e32_guards.h). No recorded run, no studio process.
//   1. only the result "hit" counts as found by the screen; "clear" on one side counts as not found.
//   2. when neither side compared anything, and for an unknown word, the pair has no verdict at all.
//   3. a pair without any measured value has no score; 0 stays the score of a pair that was compared and shares nothing.
#include "entries/e32_guards.h"

#include <iostream>
#include <string>

namespace g = mgevidence::entries::e32guards;
using mg::Json;

namespace {

int failures = 0;

void expect(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::cout << "FAIL: " << what << "\n";
}

std::string verdict(const char* ab, const char* ba) {
    const auto v = g::screenVerdict(Json(ab), Json(ba));
    return !v ? "none" : *v ? "found" : "not found";
}

}  // namespace

int main() {
    // What old records hold: the same answers as before.
    expect(verdict("hit", "clear") == "found" && verdict("clear", "hit") == "found" && verdict("hit", "hit") == "found", "1: a hit on either side is found");
    expect(verdict("flagged", "clear") == "found", "1: the word of the old planted records still counts");
    expect(verdict("clear", "clear") == "not found", "1: clear on both sides is not found");
    expect(verdict("not_compared", "clear") == "not found" && verdict("not_all_compared", "not_compared") == "not found", "1: one side compared, no hit");
    expect(verdict("not_compared", "hit") == "found", "1: a hit stays a hit");
    for (const char* word : {"not_compared", "not_screened", "some_later_word"})
        expect(verdict(word, word) == "none", std::string("2: ") + word + " is neither found nor missed, got " + verdict(word, word));
    expect(!g::screenVerdict(Json(), Json()), "2: null has no verdict");

    expect(!g::pairScore({}), "3: without a measured value there is no score");
    expect(g::pairScore({0.0}) == 0.0 && g::pairScore({0.25, 1.5, 0.5}) == 1.5, "3: the largest ratio, 0 included");
    if (failures) return 1;
    std::cout << "e32_not_compared: OK\n";
    return 0;
}
