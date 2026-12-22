// MG-3385 (DRAFT-02e): a stated metre or length wins over a preset default and every control says where it came from.
//   ac01  "waltz in 4/4": metre 4/4, source explicit (planted: 3/4 from the preset is rejected); plan JSON round trip;
//         a bad saved "sources" is refused; a replayed stored brief has no sources and plans as before
//   ac02  "waltz": 3/4, source inherited (planted: the explicit label is rejected); no metre word: 4/4, default
//   ac03  "two-minute waltz": 120 s, source explicit (planted: the preset length labelled explicit is rejected); other
//         number words; digits win; a replayed brief ignores words; the sources line columns
// Qt-free, offline. Prints "control_sources_check <case>: OK".
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/ai/ai.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

ai::ConstraintSet fresh(const std::string& prompt) {
    auto c = ai::compilePrompt(prompt);
    ai::readAsNewBrief(c);
    return c;
}

std::string source(const ai::SongPlan& p, const std::string& control) {
    const auto it = p.sources.find(control);
    return it == p.sources.end() ? "" : it->second;
}

// The draft's check: the metre is the one the brief states (digits), and the label says so.
bool metreHonest(const ai::SongPlan& p, int num, int den, const std::string& label) {
    return p.meterNumerator == num && p.meterDenominator == den && source(p, "meter") == label;
}

double planSeconds(const ai::SongPlan& p) {
    const double beatsPerBar = p.meterNumerator * 4.0 / p.meterDenominator;
    return p.totalBars() * beatsPerBar * 60.0 / p.tempo;
}

int explicitMetre() {
    const auto c = fresh("waltz in 4/4");
    CHECK(c.meterSource == "explicit");
    auto plan = ai::planFromConstraints(c, 3);
    CHECK(plan.ok() && metreHonest(plan.value(), 4, 4, "explicit"));
    auto planted = plan.value();
    planted.meterNumerator = 3;  // 3/4 from the preset
    CHECK(!metreHonest(planted, 4, 4, "explicit"));
    // Saved and read back.
    const Json j = ai::planToJson(plan.value());
    CHECK(j.contains("sources") && j["sources"]["meter"].asString() == "explicit");
    auto back = ai::planFromJson(Json::parse(j.dump()).value());
    CHECK(back.ok() && back.value().sources == plan.value().sources);
    for (const char* bad : {R"({"tempo":"explicit"})", R"({"meter":"guessed"})", R"({"meter":3})", R"("explicit")"}) {
        auto doc = Json::parse(j.dump()).value();
        doc["sources"] = Json::parse(bad).value();
        const auto refused = ai::planFromJson(doc);
        CHECK(!refused.ok() && refused.error().code == "plan.sources");
    }
    auto old = Json::parse(j.dump()).value();
    old.mutObject().erase("sources");
    CHECK(ai::planFromJson(old).ok() && ai::planFromJson(old).value().sources.empty());
    // A stored brief replayed: no sources, the plan as before.
    const auto replayed = ai::planFromConstraints(ai::compilePrompt("waltz in 4/4"), 3);
    CHECK(replayed.ok() && replayed.value().sources.empty() && !ai::planToJson(replayed.value()).contains("sources"));
    CHECK(ai::planToJson(replayed.value()).dump() == old.dump());
    return 0;
}

int inheritedMetre() {
    const auto c = fresh("waltz");
    CHECK(c.meterSource == "inherited");
    auto plan = ai::planFromConstraints(c, 3);
    CHECK(plan.ok() && metreHonest(plan.value(), 3, 4, "inherited"));
    CHECK(!metreHonest(plan.value(), 3, 4, "explicit"));  // planted: 3/4 labelled explicit
    auto none = ai::planFromConstraints(fresh("a pop song in D minor"), 3);
    CHECK(none.ok() && metreHonest(none.value(), 4, 4, "default"));
    CHECK(source(none.value(), "length") == "inherited");  // the pop preset's form
    auto fallback = ai::planFromConstraints(fresh("a song"), 3);
    CHECK(fallback.ok() && source(fallback.value(), "length") == "default");
    return 0;
}

int lengthFromWords() {
    const auto c = fresh("two-minute waltz");
    CHECK(c.durationSeconds && std::abs(*c.durationSeconds - 120) < 1e-9 && c.durationText == "two-minute");
    auto plan = ai::planFromConstraints(c, 3);
    CHECK(plan.ok() && source(plan.value(), "length") == "explicit" && metreHonest(plan.value(), 3, 4, "inherited"));
    const double bar = 3 * 60.0 / plan.value().tempo;
    CHECK(std::abs(planSeconds(plan.value()) - 120) <= bar / 2 + 1e-9);  // whole bars
    // Planted: the preset length labelled explicit.
    auto presetLength = ai::planFromConstraints(ai::compilePrompt("waltz"), 3);
    CHECK(presetLength.ok() && std::abs(planSeconds(presetLength.value()) - 120) > bar);
    for (const auto& [text, seconds] : {std::pair<const char*, double>{"three minutes of trance", 180}, {"ninety seconds of pop", 90},
                                        {"a twenty second jingle", 20}, {"a 2 minute song, not a three-minute one", 120}}) {
        const auto w = fresh(text);
        CHECK(w.durationSeconds && std::abs(*w.durationSeconds - seconds) < 1e-9);
    }
    for (const char* text : {"two and a half minutes", "a minute of pop", "someone minute"}) CHECK(!fresh(text).proseDurationSeconds);
    // A replayed brief does not take the words: the plan is the one before MG-3385.
    const auto replayed = ai::compilePrompt("two-minute waltz");
    CHECK(!replayed.durationSeconds && replayed.proseDurationSeconds);
    auto again = ai::planFromConstraints(replayed, 3);
    CHECK(again.ok() && ai::planToJson(again.value()).dump() == ai::planToJson(presetLength.value()).dump());
    // The words are read, so the ignored-words notice does not list them.
    for (const auto& w : ai::unsupportedPromptWords("two-minute waltz")) CHECK(w != "two-minute");
    // The take comparison columns.
    CHECK(ai::sourcesLine({{"meter", "4/4", "explicit", ""}, {"length", "32 bars", "inherited", ""}}) ==
          "prompt sources: requested meter 4/4; inherited length 32 bars; defaulted none");
    CHECK(ai::sourcesLine({{"meter", "3/4", "explicit", "--meter"}, {"length", "40 bars", "default", ""}}) ==
          "prompt sources: requested meter 3/4 (--meter); inherited none; defaulted length 40 bars");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(control_sources_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac01") rc = explicitMetre();
    else if (which == "ac02") rc = inheritedMetre();
    else if (which == "ac03") rc = lengthFromWords();
    else std::fprintf(stderr, "usage: control_sources_check ac01|ac02|ac03\n");
    if (rc == 0) std::printf("control_sources_check %s: OK\n", which.c_str());
    return rc;
}
