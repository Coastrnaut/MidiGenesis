// MG-4967 Qt-free check core.mg4967.*: which bars have another section now (rule); an older proposal and a part prepared again are refused
// for it, and a rename or an ordinary edit is accepted as before (refused); the inbox and the task routes name it (carry).
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "../../core_standalone/moved_section_song.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/moved_section.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/stale_edit.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

// What the rule says about bars 9-12, in words.
std::string said(const Composition& older, const Composition& newer) {
    std::string out;
    for (const auto& m : ws::movedSections(older, newer, {8, 9, 10, 11})) out += (out.empty() ? "" : "; ") + ws::describeMovedSection(m);
    return out;
}

int rule() {
    const Composition base = moved_song::song();
    CHECK(said(base, base).empty());
    Composition head = base;
    moved_song::swapSections(head, 1, 2);
    CHECK(said(base, head) == moved_song::kSwapped);
    head = base;  // one that lies after the bars
    moved_song::swapSections(head, 0, 3);
    CHECK(said(base, head).empty());

    head = base;  // a section of four bars in front
    head.sections.insert(head.sections.begin(), Section{"Intro", "intro", 0, 4, 0.5, 0.5, false});
    for (std::size_t i = 1; i < head.sections.size(); ++i) head.sections[i].startBar += 4;
    CHECK(said(base, head) == moved_song::kSwapped);
    head = base;  // B two bars longer
    head.sections[1].bars = 6;
    head.sections[2].startBar = 10;
    CHECK(said(base, head) == "sections bars 9-10: was C, is B");
    head = base;  // C now stands where D was, and nothing in its old place
    head.sections.pop_back();
    head.sections[2].startBar = 12;
    CHECK(said(base, head) == "sections bars 9-12: was C, is none");

    head = base;  // only another name; a removed section
    head.sections[2].label = "Refrain";
    CHECK(said(base, head).empty());
    head.sections.erase(head.sections.begin() + 2);
    CHECK(said(base, head).empty());
    Composition twice = base;  // two sections called B, one of them gets another name
    twice.sections[2].label = "B";
    head = twice;
    head.sections[2].label = "Refrain";
    CHECK(said(twice, head).empty());
    Composition unnamed = base;  // without names the types count
    unnamed.sections[1].label = unnamed.sections[2].label = "";
    unnamed.sections[2].type = "chorus";
    head = unnamed;
    moved_song::swapSections(head, 1, 2);
    CHECK(said(unnamed, head) == "sections bars 9-12: was chorus, is verse");

    const Composition plain = moved_song::song(false);  // no sections: moved music counts, an edit does not
    head = plain;
    moved_song::swapSections(head, 1, 2);
    CHECK(said(plain, head) == moved_song::kSwappedMusic);
    head = plain;
    head.tracks[0].notes[9].pitch += 2;
    head.tracks[0].notes.erase(head.tracks[0].notes.begin() + 10);
    CHECK(said(plain, head).empty());
    return 0;
}

Status accepted(const Composition& base, const Composition& candidate, const Composition& head) {
    const auto from = ws::envelopeFromScore(base).value();
    auto merged = ws::mergeEnvelopes(&from, ws::envelopeFromScore(head).value(), ws::envelopeFromScore(candidate).value(), ws::MergeScope{});
    if (!merged.ok()) return merged.error();
    if (!merged->clean()) return Error{"test.conflict", merged->conflicts.front().identity};
    return ws::checkStaleCandidate(base, candidate, head, merged->proposed.score);
}

// The bass as the Develop panel prepares it, on a song that has changed since.
Result<ws::Reapplication> preparedAgain(const Composition& score, const Composition& head) {
    Composition result = score;
    moved_song::addBass(result);
    Composition base = score;
    Track empty = result.tracks[1];
    empty.notes.clear();
    base.tracks.push_back(empty);
    base.nextId = result.nextId;
    const edit::RegenScope scope{{empty.id}, base.timeMap.barToTick(8), base.timeMap.barToTick(12)};
    const auto part = edit::makeScopedProposal(base, "then", result, scope);
    if (!part) return part.error();
    return ws::prepareReapplication(part.value(), {empty.id}, {}, head, "now");
}

int refused() {
    for (const bool sections : {true, false}) {
        const Composition base = moved_song::song(sections);
        Composition candidate = base;
        moved_song::addBass(candidate);
        const std::string words = sections ? moved_song::kSwapped : moved_song::kSwappedMusic;
        Composition head = base;
        moved_song::swapSections(head, 1, 2);
        const Status older = accepted(base, candidate, head);
        CHECK(!older.ok() && older.error().code == "ws.proposal.context_stale" && older.error().message.ends_with("changed: " + words));
        const auto again = preparedAgain(base, head);
        CHECK(!again.ok() && again.error().code == "ws.proposal.context_stale" && again.error().message.ends_with("changed: " + words));

        head = base;  // an ordinary edit of the lead in the part's bars, and another name
        head.tracks[0].notes[9].velocity = 50;
        head.tracks[0].notes[13].pitch += 2;
        if (sections) head.sections[2].label = "Refrain";
        CHECK(accepted(base, candidate, head).ok());
        CHECK(preparedAgain(base, head).ok());
    }
    const Composition base = moved_song::song();  // moved borders keep their words, the move follows
    Composition candidate = base, head = base;
    moved_song::addBass(candidate);
    head.sections[1].bars = 6;
    head.sections[2].startBar = 10;
    head.sections[2].bars = 2;
    const Status s = accepted(base, candidate, head);
    CHECK(!s.ok() && s.error().message.ends_with("changed: sections bars 9, 11; sections bars 9-10: was C, is B"));
    return 0;
}

int carry() {
    const auto base = ws::envelopeFromScore(moved_song::song()).value();
    auto candidate = base, head = base, renamed = base;
    Note n = base.score.tracks[0].notes[8];
    n.id = candidate.score.allocateId();
    n.start += 960;
    candidate.score.tracks[0].notes.push_back(n);  // one more note in bar 9
    for (std::size_t i : {1u, 2u}) head.score.sections[i].label = i == 1 ? "C" : "B";
    renamed.score.sections[2].label = "Refrain";
    const auto reasons = orch::conflictsBetween(base, candidate, {}, head);
    CHECK(reasons.size() == 1 && reasons[0].kind == "section" && reasons[0].detail == "sections bar 9: was C, is B");
    CHECK(orch::conflictsBetween(base, candidate, {}, renamed).empty());
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(moved_section_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const int failed = mode == "rule" ? rule() : mode == "refused" ? refused() : mode == "carry" ? carry() : 2;
    if (failed) return failed;
    std::printf("moved_section_check: OK %s\n", mode.c_str());
    return 0;
}
