// MG-3323 (DRAFT-03d): return entries of the recurrence report, read from the notes. One case per acceptance point:
//   ac01  a hook in bars 1-2 that comes back in bars 17-18 is found there, also with every tag removed
//   ac02  a hook played once is "not found" with the section types searched; without sections, the whole song
//   ac03  later notes that carry the theme's tag but other pitches are no return (the plan label never counts)
// Planted faults: an entry built from tags, or one that says "not found" for the 17-18 return, is rejected.
// Qt-free, offline, read-only. Prints "hook_return_check <case>: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/hook_recurrence.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick kQuarter = 480;
constexpr Tick kBar = 1920;
const std::vector<int> kTheme = {60, 64, 62, 67, 65};  // five quarters: bars 1-2
const std::vector<int> kOther = {72, 71, 72, 69, 64};

// verse, chorus, verse, chorus of eight bars each, one lead, the hook recorded as the first theme.
Composition song(bool withSections = true) {
    Composition c;
    c.key = {0, "major"};
    if (withSections) {
        int s = 0;
        for (const char* type : {"verse", "chorus", "verse", "chorus"}) {
            Section section;
            section.label = std::string(type) + std::to_string(s + 1);
            section.type = type;
            section.startBar = s * 8;
            section.bars = 8;
            c.sections.push_back(section);
            ++s;
        }
    }
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    c.tracks.push_back(lead);
    c.motifs.push_back({"HOOK", {0, 2, 1, 4, 3}, std::vector<Tick>(5, kQuarter), "test"});
    return c;
}

void play(Composition& c, int bar, const std::vector<int>& pitches, const std::string& tag = {}) {
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = bar * kBar + static_cast<Tick>(i) * kQuarter;
        n.duration = kQuarter;
        n.pitch = pitches[i];
        n.velocity = 90;
        n.motifId = tag;
        c.tracks[0].notes.push_back(n);
    }
}

const ReturnEntry* entry(const std::vector<ReturnEntry>& all, const std::string& kind) {
    for (const auto& e : all)
        if (e.kind == kind) return &e;
    return nullptr;
}

// A planted reader that trusts the tags: what the check must never accept.
bool labelSaysRealised(const Composition& c, const std::string& theme) {
    int tagged = 0;
    for (const auto& n : c.tracks[0].notes)
        if (n.motifId == theme && n.start >= 8 * kBar) ++tagged;
    return tagged > 0;
}

int located() {
    Composition c = song();
    play(c, 0, kTheme, "HOOK");
    play(c, 8, kOther);
    play(c, 16, kTheme, "HOOK");
    for (int pass = 0; pass < 2; ++pass) {
        const auto report = hookRecurrence(c);
        CHECK(report.hook.state == HookState::Measured);
        const auto returns = planReturns(c, report);
        const ReturnEntry* hook = entry(returns, "hook");
        const ReturnEntry* theme = entry(returns, "theme");
        CHECK(hook && theme && hook->name == "hook" && theme->name == "HOOK");
        CHECK(hook->found && hook->bars == std::vector<int>({17, 18}) && hook->summary == "found in bars 17-18");
        CHECK(theme->found && theme->summary == "found in bars 17-18");
        CHECK(hook->searched == std::vector<std::string>({"verse", "chorus"}));
        CHECK(hook->summary != "not found; searched verse, chorus");  // planted: the draft's failing entry
        // In the report JSON, after declared_hook; existing fields are still there.
        const Json j = hookRecurrenceJson(c, report);
        CHECK(j.contains("returns") && j["returns"].size() == 2);
        CHECK(j["returns"].asArray()[1]["summary"].asString() == "found in bars 17-18" && j["returns"].asArray()[1]["bars"].size() == 2);
        for (const char* key : {"schema", "sections", "themes", "declared_hook", "outcome"}) CHECK(j.contains(key));
        CHECK(j["schema"].asString() == kHookRecurrenceSchema);
        for (auto& n : c.tracks[0].notes) n.motifId.clear();  // second pass: tags removed
    }
    // Two returns: ranges kept apart.
    play(c, 24, kTheme);
    CHECK(entry(planReturns(c, hookRecurrence(c)), "hook")->summary == "found in bars 17-18, 25-26");
    return 0;
}

int notFound() {
    Composition c = song();
    play(c, 0, kTheme);
    play(c, 8, kOther);
    const auto returns = planReturns(c, hookRecurrence(c));
    const ReturnEntry* hook = entry(returns, "hook");
    CHECK(hook && !hook->found && hook->bars.empty());
    CHECK(hook->summary == "not found; searched verse, chorus");
    Composition bare = song(false);
    play(bare, 0, kTheme);
    CHECK(entry(planReturns(bare, hookRecurrence(bare)), "hook")->summary == "not found; searched the whole song");
    // No hook declared and no theme: no entries.
    Composition none = song();
    none.motifs.clear();
    play(none, 0, kTheme);
    CHECK(planReturns(none, hookRecurrence(none)).empty());
    // A one-note theme cannot be checked; said, not guessed.
    Composition one = song();
    one.motifs = {{"ONE", {0}, {kQuarter}, "test"}};
    play(one, 0, {60});
    const auto r = planReturns(one, hookRecurrence(one));
    CHECK(!r.empty() && r[0].kind == "theme" && !r[0].found && r[0].summary.rfind("not checked: ", 0) == 0);
    return 0;
}

int labelOnly() {
    Composition c = song();
    play(c, 0, kTheme, "HOOK");
    play(c, 16, kOther, "HOOK");  // tagged as the hook, other pitches
    CHECK(labelSaysRealised(c, "HOOK"));  // the planted label reader would call it realised
    const auto returns = planReturns(c, hookRecurrence(c));
    const ReturnEntry* hook = entry(returns, "hook");
    const ReturnEntry* theme = entry(returns, "theme");
    CHECK(hook && theme && !hook->found && !theme->found);
    CHECK(hook->summary == "not found; searched verse, chorus");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(hook_return_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac01") rc = located();
    else if (which == "ac02") rc = notFound();
    else if (which == "ac03") rc = labelOnly();
    else std::fprintf(stderr, "usage: hook_return_check ac01|ac02|ac03\n");
    if (rc == 0) std::printf("hook_return_check %s: OK\n", which.c_str());
    return rc;
}
