// MG-1364 (backlog.cap_0078.ac04): brief redaction keeps the tempo and mood words of contracts/intent-words.md and takes
// out the listed personal terms; a listed term that is also such a word is still taken out and counted as a conflict.
// Qt-free, offline, no provider.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/ai/intent_words.h"
#include "midigenesis/ai/privacy.h"

using namespace mg::ai;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

int countWord(const std::string& hay, const std::string& w) {
    int n = 0;
    for (auto at = hay.find(w); at != std::string::npos; at = hay.find(w, at + 1)) ++n;
    return n;
}

int brief() {
    // Every listed word, one sentence each, around two personal terms.
    PrivacyPolicy p;
    p.personalTerms = {"Maria", "Leeds"};
    int words = 0;
    for (const auto& w : intentWords()) {
        const std::string text = "for Maria from Leeds: a " + w + " song at 92 bpm";
        RedactionReport r;
        const std::string out = redactText(text, p, &r);
        CHECK(countWord(out, w) == 1);              // the tempo or mood word survives (SC-003)
        CHECK(countWord(out, "92 bpm") == 1);
        CHECK(countWord(out, "Maria") == 0 && countWord(out, "Leeds") == 0);
        CHECK(r.personal == 2 && r.intentConflicts == 0);
        ++words;
    }
    CHECK(words == 31);
    CHECK(isIntentWord("Dreamy") && isIntentWord("120 BPM") && isIntentWord("92bpm") && !isIntentWord("1bpm") && !isIntentWord("Maria"));
    // PF-4: a listed personal term that is also a mood word is still removed, and it is counted once.
    PrivacyPolicy q = p;
    q.personalTerms.push_back("dreamy");
    RedactionReport r;
    const std::string out = redactText("a dreamy song for Maria, slow", q, &r);
    CHECK(countWord(out, "dreamy") == 0 && countWord(out, "slow") == 1);
    CHECK(r.intentConflicts == 1 && r.personal == 2 && r.total() == 2);  // the conflict count is outside total()
    RedactionReport sum;
    sum += r;
    sum += r;
    CHECK(sum.intentConflicts == 2);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(payload_guard_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode != "brief") {
        std::fprintf(stderr, "usage: payload_guard_check brief\n");
        return 2;
    }
    if (brief()) return 1;
    std::printf("payload_guard_check: OK (%s)\n", mode.c_str());
    return 0;
}
