// evidence.mg5009.e32_only_hit: planted, synthetic checks of the words and the count that E32 uses for a pair that could not be
// compared (tools/evidence/entries/e32_guards.h). The whole command is checked in research.r7_equiv_e32 (not_compared_cases).
//   1. only "hit" (and the old word "flagged") is found; "clear" is not found; the words of MG-5009 are not compared; others are unknown.
//   2. the count is written only when a pair could not be compared, split into guard and screen, planted and negative.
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

}  // namespace

int main() {
    using W = g::ScreenWord;
    expect(g::screenWord(Json("hit")) == W::Found && g::screenWord(Json("flagged")) == W::Found, "1: hit and flagged are found");
    expect(g::screenWord(Json("clear")) == W::NotFound, "1: clear is not found");
    for (const char* word : {"not_all_compared", "not_compared", "not_screened"})
        expect(g::screenWord(Json(word)) == W::NotCompared, std::string("1: ") + word + " is not compared");
    expect(g::screenWord(Json("some_later_word")) == W::Unknown && g::screenWord(Json()) == W::Unknown, "1: other words and null are unknown");

    Json none = Json::object(), some = Json::object();
    g::countNotCompared(none, {0, 0, 0, 0});
    expect(!none.contains("pairs_not_compared"), "2: without such a pair the result has no new field");
    g::countNotCompared(some, {1, 2, 3, 4});
    const Json& n = some["pairs_not_compared"];
    expect(n["guard"]["planted"].asInt() == 1 && n["guard"]["negative"].asInt() == 2 && n["screen"]["planted"].asInt() == 3 &&
               n["screen"]["negative"].asInt() == 4,
           "2: guard and screen, planted and negative: " + n.dump());
    if (failures) return 1;
    std::cout << "e32_not_compared: OK\n";
    return 0;
}
