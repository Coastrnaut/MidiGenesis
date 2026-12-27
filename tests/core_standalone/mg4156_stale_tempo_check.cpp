// MG-4156: a whole-song proposal made on an older version is not stale because the song's tempo changed since (notes are kept in
// ticks and a tempo change moves none of them); a tempo both versions changed differently is a conflict that names both tempos; a
// metre change is still judged by its own rule. The rule (checkStaleCandidate) and the proposals check (checkProposal, the verdict
// of `studio proposals check`) through a service. Contract: specs/4156-mg-4156-stale-merge-after-tempo-change/contracts/stale-tempo.md.
// Qt-free: links only mg_core. Planted songs only.
// Planted fault PF-1 ("today's refusal"): today's rule compares the head with its own tempo; it must give a meter finding for a tempo
// change at the first bar and inside the proposal's bars.
// Planted (spec-handover planted-4156-later-tempos.patch, stale_edit.cpp): the number of later changes instead of the changes, and
// the earlier advice; checkTempoClash and `backlog.cap_0534.ac02_stale_proposal_merged_when_asked` fail.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/stale_edit.h"
#include "midigenesis/workspace/stale_parts.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::Tick;

mg::ChordEvent chord(const Composition& c, int bar) {
    mg::ChordEvent e;
    e.start = c.timeMap.barToTick(bar);
    e.duration = c.timeMap.ticksPerBar(bar);
    e.symbol = "C";
    e.root = 0;
    e.pitchClasses = {0, 4, 7};
    return e;
}

// Four bars of C at 120 bpm with a lead and a bass.
Composition song() {
    Composition c;
    c.title = "Tempo";
    c.timeMap = mg::TimeMap(480);
    c.timeMap.setTempo(0, 120);
    for (int b = 0; b < 4; ++b) c.chords.push_back(chord(c, b));
    const std::vector<std::vector<int>> pitches{{72, 74, 76, 77}, {48, 48, 48, 48}};
    for (std::size_t k = 0; k < pitches.size(); ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Lead" : "Bass";
        t.role = k == 0 ? mg::TrackRole::Lead : mg::TrackRole::Bass;
        t.channel = static_cast<int>(k);
        for (std::size_t b = 0; b < pitches[k].size(); ++b)
            t.notes.push_back(mg::Note{c.allocateId(), c.timeMap.barToTick(static_cast<int>(b)), 960, pitches[k][b], 90});
        c.tracks.push_back(t);
    }
    return c;
}
Composition proposal(const Composition& base) {
    Composition c = base;
    c.tracks[0].notes[1].pitch = 79;  // the lead in bar 2
    return c;
}

struct Outcome {
    mg::Status status;
    std::optional<Composition> merged;
};
// The check on the merge the product makes (a conflicting merge never reaches it).
Outcome check(const Composition& base, const Composition& candidate, const Composition& head) {
    const auto from = envelopeFromScore(base).value();
    auto merged = mergeEnvelopes(&from, envelopeFromScore(head).value(), envelopeFromScore(candidate).value(), MergeScope{});
    if (!merged.ok()) return {merged.error(), std::nullopt};
    if (!merged->clean()) return {mg::Error{"test.conflict", merged->conflicts.front().identity}, std::nullopt};
    return {checkStaleCandidate(base, candidate, head, merged->proposed.score), merged->proposed.score};
}
bool refused(const Outcome& o, const char* code, const std::string& text) {
    if (o.status.ok() || o.status.error().code != code || o.status.error().message.find(text) == std::string::npos) {
        std::fprintf(stderr, "expected %s (%s), got %s\n", code, text.c_str(),
                     o.status.ok() ? "ok" : (o.status.error().code + ": " + o.status.error().message).c_str());
        return false;
    }
    return true;
}
bool sameTempoList(const Composition& a, const Composition& b) {
    const auto &x = a.timeMap.tempos(), &y = b.timeMap.tempos();
    return std::equal(x.begin(), x.end(), y.begin(), y.end(), [](const mg::TempoChange& p, const mg::TempoChange& q) {
        return p.tick == q.tick && p.microsPerQuarter == q.microsPerQuarter;
    });
}
// Today's rule (PF-1): the context of the proposal's changed notes compared with the head as it is, tempo included.
bool todaysRuleRefuses(const Composition& base, const Composition& candidate, const Composition& head) {
    ProposalContext read;
    const auto range = changedRange(base, candidate);
    if (!range) return false;
    read.begin = range->first;
    read.end = range->second;
    read.scopeTracks = {candidate.tracks[0].id};
    const auto found = contextFindings(base, head, read);
    return std::any_of(found.begin(), found.end(), [](const ContextFinding& f) { return f.kind == ContextKind::Meter; });
}

// AC-1 / US1: three positions of a tempo change on main, the planted fault, the declared flag.
int checkTempoOfTheSong() {
    const Composition base = song();
    const Composition cand = proposal(base);
    struct Place {
        const char* name;
        Tick tick;
        bool todayRefuses;
    };
    const Composition probe = base;
    const std::vector<Place> places{{"the first bar", 0, true},
                                    {"inside the proposal's bars", probe.timeMap.barToTick(1) + 480, true},
                                    {"after the proposal", probe.timeMap.barToTick(3), false}};
    int caught = 0;
    for (const auto& p : places) {
        Composition head = base;
        head.timeMap.setTempo(p.tick, 100);
        head.tempoDeclared = true;
        const Outcome o = check(base, cand, head);
        if (!o.status.ok()) std::fprintf(stderr, "%s: %s %s\n", p.name, o.status.error().code.c_str(), o.status.error().message.c_str());
        CHECK(o.status.ok() && o.merged.has_value());
        CHECK(sameTempoList(*o.merged, head));                       // the song keeps its new tempo
        CHECK(o.merged->tracks[0].notes[1].pitch == 79);              // and gets the proposal's note
        CHECK(todaysRuleRefuses(base, cand, head) == p.todayRefuses);  // PF-1
        if (p.todayRefuses) {
            ++caught;
            std::printf("PF-1 today's rule: a tempo change at %s is refused as meter (caught)\n", p.name);
        }
    }
    CHECK(caught == 2);
    // Only the declared flag changed: never a reason either.
    Composition declared = base;
    declared.tempoDeclared = !base.tempoDeclared;
    CHECK(check(base, cand, declared).status.ok());
    std::printf("AC-1: 3 of 3 tempo positions merged with the new tempo; the declared flag alone merges too\n");
    return 0;
}

// AC-2 / US2: both changed the tempo.
int checkTempoClash() {
    const Composition base = song();
    Composition cand = proposal(base);
    cand.timeMap.setTempo(0, 90);
    Composition head = base;
    head.timeMap.setTempo(0, 100);
    const Outcome clash = check(base, cand, head);
    CHECK(refused(clash, "ws.merge.conflicts", "both changed the tempo"));
    CHECK(refused(clash, "ws.merge.conflicts", "the song 100 bpm, the proposal 90 bpm"));
    // The reader's point (2026-12-22): the message names what a person can do; the merge window has no tempo choice.
    CHECK(refused(clash, "ws.merge.conflicts", "to keep the song's tempo, accept the proposal on the newest version of the song"));
    CHECK(refused(clash, "ws.merge.conflicts", "to take the proposal's, accept it the same way and then change the song's tempo to it"));
    CHECK(clash.status.error().message.find("accept again") == std::string::npos);
    CHECK(clash.status.error().message.find("choose in the studio") == std::string::npos);
    // The reader's point (2026-12-22): the tempo is shown with the digits it takes to type it in exactly. 92.25 reads 92.25 (it was
    // 92.3, and setting 92.3 was refused again); setting the shown value then merges. 92.3 reads 92.3, and the two read apart.
    {
        Composition quarter = proposal(base);
        quarter.timeMap.setTempo(0, 92.25);
        CHECK(refused(check(base, quarter, head), "ws.merge.conflicts", "the song 100 bpm, the proposal 92.25 bpm"));
        Composition typed = base;
        typed.timeMap.setTempo(0, std::strtod("92.25", nullptr));  // what the person types from the message
        CHECK(check(base, quarter, typed).status.ok());
        Composition tenth = proposal(base);
        tenth.timeMap.setTempo(0, 92.3);
        CHECK(refused(check(base, tenth, head), "ws.merge.conflicts", "the song 100 bpm, the proposal 92.3 bpm"));
        Composition songQuarter = base;
        songQuarter.timeMap.setTempo(0, 92.25);
        CHECK(refused(check(base, tenth, songQuarter), "ws.merge.conflicts", "the song 92.25 bpm, the proposal 92.3 bpm"));
    }
    Composition later = head;
    later.timeMap.setTempo(later.timeMap.barToTick(2), 92.5);
    CHECK(refused(check(base, cand, later), "ws.merge.conflicts", "(the song 100 bpm with 92.5 bpm from bar 3, the proposal 90 bpm)"));
    // The same value on both sides: nothing to choose.
    Composition same = base;
    same.timeMap.setTempo(0, 90);
    const Outcome agreed = check(base, cand, same);
    CHECK(agreed.status.ok() && std::lround(agreed.merged->timeMap.bpmAt(0)) == 90);
    // Only the proposal changed it: the merge takes it (MG-3563). The song moved by a track name only (not part of the read set; a
    // proposal that changes the tempo was made around the whole song).
    Composition notes = base;
    notes.tracks[1].name = "Low";
    const Outcome only = check(base, cand, notes);
    CHECK(only.status.ok() && std::lround(only.merged->timeMap.bpmAt(0)) == 90);
    std::printf("AC-2: a tempo both changed asks which one counts and names both; same value and proposal-only merge\n");
    return 0;
}

// Reader II (2026-12-23): a tempo that changes later in the song is written out with its places, two different lists never read the
// same, and the way the message names to the proposal's tempo works.
Composition withTempos(Composition c, const std::vector<std::pair<Tick, double>>& tempos) {
    for (const auto& [tick, bpm] : tempos) c.timeMap.setTempo(tick, bpm);
    return c;
}
int checkLaterTempos() {
    const Composition base = song();
    const auto bar = [&](int n) { return base.timeMap.barToTick(n - 1); };
    const Composition cand = withTempos(proposal(base), {{0, 90}, {bar(3), 80}});
    const Composition head = withTempos(base, {{0, 100}});
    CHECK(refused(check(base, cand, head), "ws.merge.conflicts", "(the song 100 bpm, the proposal 90 bpm with 80 bpm from bar 3)"));
    // The earlier advice, "set the song to that tempo first": the start tempo alone does not make the two lists equal.
    CHECK(refused(check(base, cand, withTempos(base, {{0, 90}})), "ws.merge.conflicts", "both changed the tempo"));
    // The way the message names: the merge onto the newest version has the proposal's note and the song's tempo; the tempo is then set.
    const auto from = envelopeFromScore(base).value();
    auto merged = mergeEnvelopes(&from, envelopeFromScore(head).value(), envelopeFromScore(cand).value(), MergeScope{});
    CHECK(merged.ok() && merged->clean());
    CHECK(merged->proposed.score.tracks[0].notes[1].pitch == 79 && sameTempoList(merged->proposed.score, head));
    CHECK(sameTempoList(withTempos(merged->proposed.score, {{0, 90}, {bar(3), 80}}), cand));

    // The same start and the same number of changes: apart by the place, by the value and inside a bar.
    const Composition songLater = withTempos(base, {{0, 90}, {bar(2), 80}});
    CHECK(refused(check(base, cand, songLater), "ws.merge.conflicts",
                  "(the song 90 bpm with 80 bpm from bar 2, the proposal 90 bpm with 80 bpm from bar 3)"));
    CHECK(refused(check(base, cand, withTempos(base, {{0, 90}, {bar(3), 81}})), "ws.merge.conflicts",
                  "(the song 90 bpm with 81 bpm from bar 3, the proposal 90 bpm with 80 bpm from bar 3)"));
    CHECK(refused(check(base, cand, withTempos(base, {{0, 90}, {bar(3), 80}, {bar(4) + 540, 70}})), "ws.merge.conflicts",
                  "(the song 90 bpm with 80 bpm from bar 3 and 70 bpm from bar 4 beat 2 tick 60, the proposal 90 bpm with 80 bpm from bar 3)"));
    // The place is written in the song's bars, also when only the proposal changed the metre.
    Composition waltz = cand;
    waltz.timeMap.setMeter(0, 3, 4);
    CHECK(refused(check(base, waltz, head), "ws.merge.conflicts", "the proposal 90 bpm with 80 bpm from bar 3)"));

    // A slow-down with a change in every bar: eight are written out, the first difference is named.
    std::vector<std::pair<Tick, double>> slowing;
    for (int k = 0; k < 13; ++k) slowing.push_back({bar(k + 1), 120.0 - k * 2 - 1});
    auto other = slowing;
    other[10].second = 60;
    const auto slow = check(base, withTempos(proposal(base), slowing), withTempos(base, other));
    CHECK(refused(slow, "ws.merge.conflicts", "103 bpm from bar 9 and 4 more changes, the proposal 119 bpm with"));
    CHECK(refused(slow, "ws.merge.conflicts", "; they first differ at bar 11: the song 60 bpm, the proposal 99 bpm)"));
    other = slowing;
    other.pop_back();
    CHECK(refused(check(base, withTempos(proposal(base), slowing), withTempos(base, other)), "ws.merge.conflicts",
                  "; they first differ at bar 13: the song no change, the proposal 95 bpm)"));

    // Under 8 bpm the lists show two different tempos alike (6 decimals): the place is named, with the decimals that tell them apart.
    Composition slowSong = base, slowProposal = proposal(base);
    slowSong.timeMap.setTempoMicros(0, 15'000'000);
    slowProposal.timeMap.setTempoMicros(0, 15'000'001);
    CHECK(refused(check(base, slowProposal, slowSong), "ws.merge.conflicts",
                  "(the song 4 bpm, the proposal 4.000000 bpm; they first differ at bar 1: the song 4 bpm, the proposal 3.9999997 bpm)"));
    slowSong.timeMap.setTempoMicros(0, 500'000);
    slowSong.timeMap.setTempoMicros(bar(3), 15'000'002);
    slowProposal.timeMap.setTempoMicros(0, 500'000);
    slowProposal.timeMap.setTempoMicros(bar(3), 15'000'001);
    CHECK(refused(check(base, slowProposal, slowSong), "ws.merge.conflicts",
                  "4.000000 bpm from bar 3; they first differ at bar 3: the song 3.9999995 bpm, the proposal 3.9999997 bpm)"));

    // Equal lists, and a proposal that only declares the tempo it was made on: nothing to choose, the song keeps its tempo.
    Composition declared = withTempos(proposal(base), {{0, 100}});
    declared.tempoDeclared = !base.tempoDeclared;
    CHECK(check(base, declared, head).status.ok());
    declared = proposal(base);
    declared.tempoDeclared = !base.tempoDeclared;
    const Outcome kept = check(base, declared, head);
    CHECK(kept.status.ok() && sameTempoList(*kept.merged, head));
    std::printf("AC-2: later tempo changes are written out with their places; the named way takes the proposal's tempo\n");
    return 0;
}

// AC-3 / US3: a metre change is still refused, and named as the metre.
int checkMetre() {
    const Composition base = song();
    const Composition cand = proposal(base);
    Composition head = base;
    head.timeMap.setMeter(1, 3, 4);
    CHECK(refused(check(base, cand, head), "ws.proposal.context_stale", "meter"));
    head.timeMap.setTempo(0, 100);
    const Outcome both = check(base, cand, head);
    CHECK(refused(both, "ws.proposal.context_stale", "meter"));
    CHECK(both.status.error().message.find("tempo") == std::string::npos);
    std::printf("AC-3: a metre change is refused as meter, with or without a tempo change beside it\n");
    return 0;
}

bool commitOn(WorkspaceService& svc, const Composition& c) {
    auto head = svc.snapshot("main");
    if (!head.ok()) return false;
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(c).value();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "fixture";
    return svc.commit(r, Actor::user()).ok();
}

// FR-005 / SC-004: the proposals check gives the same verdict as the accept.
int checkProposalsCheck() {
    struct Case {
        const char* name;
        std::function<void(Composition&)> proposalChange, songChange;
        const char* state;
        const char* code;
    };
    const std::vector<Case> cases{
        {"tempo of the song", [](Composition&) {}, [](Composition& c) { c.timeMap.setTempo(0, 100); }, "fits", ""},
        {"tempo of both", [](Composition& c) { c.timeMap.setTempo(0, 90); }, [](Composition& c) { c.timeMap.setTempo(0, 100); }, "conflict",
         "ws.merge.conflicts"},
        {"metre", [](Composition&) {}, [](Composition& c) { c.timeMap.setMeter(1, 3, 4); }, "stale", "ws.proposal.context_stale"},
    };
    for (const auto& k : cases) {
        MemoryWorkspaceStore store;
        auto svc = WorkspaceService::create(store, "check").take();
        CHECK(commitOn(svc, song()));
        const auto head = svc.snapshot("main").take();
        Composition cand = proposal(head.envelope.score);
        k.proposalChange(cand);
        auto saved = saveCandidate(svc, head, "assistant/tempo", envelopeFromScore(cand).value(), "assistant", "proposal");
        CHECK(saved.ok());
        Composition edited = svc.snapshot("main").take().envelope.score;
        k.songChange(edited);
        CHECK(commitOn(svc, edited));
        const ProposalCheck got = checkProposal(svc, saved->revision.str(), saved->hash);
        if (got.state != k.state || got.code != k.code)
            std::fprintf(stderr, "%s: got %s %s (%s)\n", k.name, got.state.c_str(), got.code.c_str(), got.detail.c_str());
        CHECK(got.state == k.state && got.code == k.code);
    }
    std::printf("FR-005: the proposals check says fits, conflict and stale for the three cases\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg4156_stale_tempo_check) {
    if (checkTempoOfTheSong()) return 1;
    if (checkTempoClash()) return 1;
    if (checkLaterTempos()) return 1;
    if (checkMetre()) return 1;
    if (checkProposalsCheck()) return 1;
    std::printf("mg4156_stale_tempo_check: OK\n");
    return 0;
}
