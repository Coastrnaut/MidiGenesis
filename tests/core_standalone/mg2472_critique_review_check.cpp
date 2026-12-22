// MG-2472 (extends MG-374): read-only critique loop review.
//   ac01 backlog.r8_199.ac01 missing context: unmapped cadence points per section (and song end without sections).
//   ac02 backlog.r8_199.ac02 superseded constraints: later soft replacement chosen, hard earlier one kept as a conflict.
//   ac07 backlog.r8_199.ac07 rejected history: rolled-back rounds listed; one reopened as its stored transaction only.
//   ac10 backlog.r8_199.ac10 kept and unheard statuses survive the records' JSON round trip.
//   ac11 backlog.r8_199.ac11 false edits on intentional chromatic notes per round.
// Synthetic songs and records only; no provider, no workspace writes; Qt-free.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/critique_loop_review.h"
#include "midigenesis/workspace/content_hash.h"

using namespace mg;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                         \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", what, __FILE__, __LINE__); \
            ++g_failures;                                                          \
        }                                                                          \
    } while (0)

Composition twoSections(int chordBars) {
    Composition c;
    c.sections = {Section{"A", "verse", 0, 4}, Section{"B", "chorus", 4, 4}};
    const Tick bar = c.timeMap.ticksPerBar(0);
    if (chordBars > 0) c.chords.push_back(ChordEvent{0, bar * chordBars, "C", "I", 0, {0, 4, 7}});
    return c;
}

void ac01() {
    const auto m = orch::criticMissingContext(twoSections(6));
    EXPECT(m.size() == 1, "one unmapped cadence");
    if (!m.empty()) EXPECT(m[0].kind == "unmapped_cadence" && m[0].bar == 8 && m[0].section == "B", "bar 8 of section B");
    EXPECT(orch::criticMissingContext(twoSections(8)).empty(), "chords everywhere: none");
    EXPECT(orch::criticMissingContext(twoSections(0)).size() == 2, "no chords: every cadence unmapped");
    Composition plain;
    Track t;
    t.name = "LEAD";
    t.role = TrackRole::Lead;
    t.notes.push_back(Note{1, 0, plain.timeMap.ticksPerBar(0) * 3, 60});
    plain.tracks.push_back(t);
    const auto p = orch::criticMissingContext(plain);
    EXPECT(p.size() == 1 && p[0].bar == plain.totalBars() && p[0].section.empty(), "no sections: the song's last bar");
}

orch::IntentConstraint con(const std::string& id, orch::ConstraintKind k, const std::string& v, bool hard) {
    orch::IntentConstraint c;
    c.id = id;
    c.kind = k;
    c.value = v;
    c.hard = hard;
    return c;
}

void ac02() {
    using K = orch::ConstraintKind;
    auto r = orch::resolveIntentConstraints({con("t1", K::Tempo, "100", false), con("m1", K::Mood, "calm", false), con("t2", K::Tempo, "120", false)});
    EXPECT(r.chosen.size() == 2 && r.chosen[1].id == "t2" && r.chosen[0].id == "m1", "later tempo chosen");
    EXPECT(r.superseded.size() == 1 && r.superseded[0].constraint.id == "t1" && r.superseded[0].replacedBy == "t2", "earlier superseded");
    EXPECT(r.conflicts.empty(), "no conflict");
    r = orch::resolveIntentConstraints({con("k1", K::Key, "C", true), con("k2", K::Key, "D", false)});
    EXPECT(r.superseded.empty() && r.conflicts.size() == 1 && r.chosen.size() == 2, "hard earlier kept as a conflict");
    if (!r.conflicts.empty()) EXPECT(r.conflicts[0].earlier.id == "k1" && r.conflicts[0].later.id == "k2", "conflict pair");
    r = orch::resolveIntentConstraints({con("o1", K::Other, "a", false), con("o2", K::Other, "b", false)});
    EXPECT(r.chosen.size() == 2 && r.superseded.empty(), "kind Other never supersedes");
    EXPECT(orch::resolveIntentConstraints({}).chosen.empty(), "empty");
}

const char* kMgl =
    "MGL 1\nCOMPOSITION \"Review fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";

orch::CritiqueRoundRecord record(int round, bool kept, const std::string& patchHash) {
    orch::CritiqueRoundRecord r;
    r.loop = "loop-a";
    r.round = round;
    r.seed = 7;
    r.baseToken = "base-token";
    r.kept = kept;
    r.reason = kept ? "kept: load fell" : "rejected, rolled back: load did not fall";
    r.findingId = "melody.stepwise_ratio@bar" + std::to_string(round);
    r.citation.tool = "critic";
    r.citation.metric = "melody.stepwise_ratio";
    r.citation.kind = "bar";
    r.citation.bar = round;
    r.patchHash = patchHash;
    r.revisionAfter = "rev" + std::to_string(round);
    if (kept) {
        r.candidateBranch = "draft-" + std::to_string(round);
        r.candidateRevision = r.revisionAfter;
        r.candidateHash = "h" + std::to_string(round);
    }
    return r;
}

void ac07() {
    auto parsed = mgl::parseText(kMgl);
    EXPECT(parsed.ok(), "fixture parses");
    if (!parsed.ok()) return;
    mgl::Project p;
    p.plan = *parsed.document;
    auto c = mgl::compile(p.plan);
    EXPECT(c.ok(), "fixture compiles");
    if (!c.ok()) return;
    p.score = *c.composition;
    mgl::Transaction tx;
    tx.baseRevision = mgl::revisionOf(p);
    mgl::TxOp op;
    op.kind = mgl::TxOpKind::AdjustTrack;
    op.track = "LEAD";
    op.transpose = 2;
    tx.ops.push_back(op);
    const std::string bytes = mgl::transactionToJson(tx).dump();
    const std::string hash = ws::contentHash(ws::BlobKind::Patch, bytes);
    orch::CritiqueLoopState st;
    st.rounds = {record(1, true, "kept-hash"), record(2, false, hash), record(3, false, "other-hash")};
    const auto h = orch::rejectedRoundHistory(st);
    EXPECT(h.size() == 2 && h[0].round == 2 && h[1].round == 3, "rounds 2 and 3 listed in order");
    if (!h.empty()) EXPECT(h[0].patchHash == hash && h[0].finding == "melody.stepwise_ratio@bar2" && !h[0].reason.empty(), "fields");
    const std::string revBefore = mgl::revisionOf(p);
    auto re = orch::reopenRejectedRound(st, 2, bytes);
    EXPECT(re.ok(), "round 2 reopens");
    if (re.ok()) {
        EXPECT(re.value().baseToken == "base-token" && re.value().transaction.ops.size() == 1, "transaction and base token");
        EXPECT(mgl::transactionToJson(re.value().transaction).dump() == bytes, "same transaction");
    }
    EXPECT(mgl::revisionOf(p) == revBefore, "the song is not changed");
    auto bad = orch::reopenRejectedRound(st, 2, bytes + " ");
    EXPECT(!bad.ok() && bad.error().code == "orch.critique.review.patch", "other bytes refused");
    auto kept = orch::reopenRejectedRound(st, 1, bytes);
    EXPECT(!kept.ok() && kept.error().code == "orch.critique.review.kept", "kept round refused");
    auto none = orch::reopenRejectedRound(st, 9, bytes);
    EXPECT(!none.ok() && none.error().code == "orch.critique.review.round", "unknown round refused");
    EXPECT(orch::rejectedRoundHistory(orch::CritiqueLoopState{}).empty(), "empty history");
}

void ac10() {
    orch::CritiqueLoopState st;
    st.rounds = {record(1, true, "a"), record(2, false, "b"), record(3, true, "c")};
    const auto s = orch::critiqueRoundStatuses(st);
    const std::vector<orch::RoundStatus> want = {{1, "kept"}, {2, "unheard"}, {3, "kept"}};
    EXPECT(s == want, "kept, unheard, kept");
    orch::CritiqueLoopState back;
    for (const auto& r : st.rounds) {
        auto j = Json::parse(orch::critiqueRoundToJson(r).dump());
        EXPECT(j.ok(), "record JSON parses");
        if (!j.ok()) continue;
        auto rr = orch::critiqueRoundFromJson(j.value());
        EXPECT(rr.ok(), "record loads back");
        if (rr.ok()) back.rounds.push_back(rr.value());
    }
    EXPECT(orch::critiqueRoundStatuses(back) == want, "statuses survive the round trip");
    EXPECT(orch::critiqueRoundStatuses(orch::CritiqueLoopState{}).empty(), "no rounds: empty");
}

void ac11() {
    Composition before;  // C major
    Track lead;
    lead.name = "LEAD";
    lead.role = TrackRole::Lead;
    lead.notes = {Note{1, 0, 480, 66}, Note{2, 480, 480, 64}, Note{3, 960, 480, 70}};  // F#, E, Bb
    Track drums;
    drums.name = "DRUMS";
    drums.role = TrackRole::Drums;
    drums.channel = 9;
    drums.notes = {Note{10, 0, 120, 37}};
    before.tracks = {lead, drums};
    Composition after = before;
    after.tracks[0].notes[0].pitch = 67;  // F# -> G
    after.tracks[0].notes[1].pitch = 65;  // in-key E -> F
    after.tracks[0].notes.erase(after.tracks[0].notes.begin() + 2);  // Bb removed
    after.tracks[1].notes[0].pitch = 38;
    auto e = orch::falseChromaticEdits(before, after, {1}, "none");
    EXPECT(e.size() == 1 && e[0].note == 1 && e[0].pitchBefore == 66 && e[0].pitchAfter == 67 && e[0].track == "LEAD", "listed F# counted");
    e = orch::falseChromaticEdits(before, after, {}, "passing");
    EXPECT(e.size() == 2, "passing: every out-of-key note counts, drums ignored");
    if (e.size() == 2) EXPECT(e[1].note == 3 && e[1].pitchAfter == -1, "removed note");
    EXPECT(orch::falseChromaticEdits(before, after, {}, "none").empty(), "none: nothing counts");
    EXPECT(orch::falseChromaticEdits(before, before, {1, 3}, "passing").empty(), "unchanged round: none");
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2472_critique_review_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2472_critique_review_check <ac01|ac02|ac07|ac10|ac11>\n");
        return 2;
    }
    const std::string ac = argv[1];
    if (ac == "ac01") ac01();
    else if (ac == "ac02") ac02();
    else if (ac == "ac07") ac07();
    else if (ac == "ac10") ac10();
    else if (ac == "ac11") ac11();
    else {
        std::fprintf(stderr, "unknown case %s\n", ac.c_str());
        return 2;
    }
    if (g_failures) return 1;
    std::printf("mg2472_critique_review_check %s: OK\n", ac.c_str());
    return 0;
}
