// MG-3563: a merge brings the tempo, key and motifs that only the other version changed, and names every song-wide part of the other
// version that it does not bring (metre, region locks, parts changed on both sides, parts outside the merged part of the song, parts that
// would change locked music, lost engine records). Contract: specs/3563-mg-3563-merge-brings-other-version-parts/contracts/merge-song-parts.md.
// Qt-free: links only mg_core. Planted versions only.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/engine_record.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/selective_merge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::StableId;

Composition song() {
    Composition c;
    c.title = "Parts";
    for (int k = 0; k < 2; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Bass" : "Lead";
        t.channel = k;
        for (int i = 0; i < 8; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 960;
            n.duration = 240;
            n.pitch = 40 + 12 * k + i % 7;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    mg::MotifDef m;
    m.id = "hook";
    m.degrees = {0, 2, 4};
    m.durations = {480, 480, 960};
    m.provenance = "test";
    c.motifs.push_back(m);
    return c;
}
RevisionEnvelope env(const Composition& c) { return envelopeFromScore(c).take(); }

std::string reasonOf(const StagedMerge& s, const std::string& part) {
    for (const auto& l : s.leftOut)
        if (l.part == part) return l.reason;
    return "";
}
bool taken(const StagedMerge& s, const std::string& part) { return std::find(s.applied.begin(), s.applied.end(), part) != s.applied.end(); }

// Tempo, key and motifs come along; metre and a new region lock are named; the report and its order.
int checkTakenAndNamed() {
    const Composition base = song();
    Composition cur = base, inc = base;
    cur.tracks[0].notes[0].pitch = 45;  // the current version has its own edit
    inc.timeMap.setTempo(0, 140);
    inc.key.tonic = 7;
    inc.keyChanges.push_back({2, mg::KeySignature{9, "minor"}});
    inc.motifs[0].degrees = {0, 4, 7};
    mg::MotifDef added;
    added.id = "answer";
    added.degrees = {7, 4};
    added.durations = {960, 960};
    inc.motifs.push_back(added);
    inc.timeMap.setMeter(2, 3, 4);
    mg::RegionLock lock;
    lock.id = "rl1";
    lock.start = 0;
    lock.end = 1920;
    lock.reason = "approved bass";
    CHECK(mg::setRegionLocks(inc, {lock}).ok());

    const RevisionEnvelope b = env(base);
    const auto s = mergeEnvelopes(&b, env(cur), env(inc), {});
    CHECK(s.ok() && s->conflicts.empty());
    const Composition& merged = s->proposed.score;
    CHECK(merged.timeMap.tempos().size() == 1 && merged.timeMap.tempos()[0].microsPerQuarter == inc.timeMap.tempos()[0].microsPerQuarter);
    CHECK(merged.key == inc.key && merged.keyChanges == inc.keyChanges);
    CHECK(merged.motifs.size() == 2);
    for (const auto& m : inc.motifs) CHECK(std::find(merged.motifs.begin(), merged.motifs.end(), m) != merged.motifs.end());
    CHECK(taken(s.value(), "tempo") && taken(s.value(), "key") && taken(s.value(), "motif:hook") && taken(s.value(), "motif:answer"));
    CHECK(merged.timeMap.meters().size() == 1 && merged.timeMap.meters()[0].numerator == 4);  // the metre stays
    CHECK(merged.metadata.count(mg::kRegionLocksKey) == 0);                                    // no lock is changed by a merge
    CHECK(merged.tracks[0].notes[0].pitch == 45);                                              // the current edit stays
    CHECK(s->leftOut.size() == 2);
    CHECK(s->leftOut[0].part == "metre" && s->leftOut[0].reason == "metre_not_merged");
    CHECK(s->leftOut[1].part == "region_lock:rl1" && s->leftOut[1].reason == "lock_not_merged");

    // The report names them too.
    const mg::Json report = mergeActionReport(s.value(), nullptr, false);
    const auto& left = report["left_out"].asArray();
    CHECK(left.size() == 2 && left[0]["part"].asString() == "metre" && left[1]["reason"].asString() == "lock_not_merged");

    // A merge of one track or of some bars does not take the song-wide tempo and key, but still the motifs.
    MergeScope bass;
    bass.tracks = {base.tracks[0].id};
    const auto part = mergeEnvelopes(&b, env(cur), env(inc), bass);
    CHECK(part.ok());
    CHECK(reasonOf(part.value(), "tempo") == "outside_scope" && reasonOf(part.value(), "key") == "outside_scope");
    CHECK(part->proposed.score.key == cur.key && !taken(part.value(), "tempo"));
    CHECK(taken(part.value(), "motif:answer"));
    // A removed motif is a change too.
    Composition gone = base;
    gone.motifs.clear();
    const auto removed = mergeEnvelopes(&b, env(cur), env(gone), {});
    CHECK(removed.ok() && removed->proposed.score.motifs.empty() && taken(removed.value(), "motif:hook") && removed->leftOut.empty());

    // MG-4159 FR-003: a constraint of the other version that the merge doesn't take is named, in a merge of the whole song and
    // of one track; a merge that takes constraints takes it, and then nothing is left out.
    mg::orch::IntentConstraint calm;
    calm.id = "calm";
    calm.value = "keep the dynamics calm";
    const auto asked = withConstraints(b, {calm});
    CHECK(asked.ok());
    for (const MergeScope& scope : {MergeScope{}, bass}) {
        const auto s2 = mergeEnvelopes(&b, b, asked.value(), scope);
        CHECK(s2.ok() && s2->proposed.constraints.empty());
        CHECK(s2->leftOut.size() == 1 && reasonOf(s2.value(), "constraint:calm") == "outside_scope");
    }
    MergeScope all;
    all.constraints = true;
    const auto with = mergeEnvelopes(&b, b, asked.value(), all);
    CHECK(with.ok() && with->proposed.constraints.size() == 1 && with->proposed.constraints[0].id == "calm" && with->leftOut.empty());
    return 0;
}

// Both sides changed; locked music; nothing changed.
int checkBothLockedAndNothing() {
    const Composition base = song();
    const RevisionEnvelope b = env(base);
    Composition cur = base, inc = base;
    cur.timeMap.setTempo(0, 100);
    inc.timeMap.setTempo(0, 140);
    cur.motifs[0].degrees = {1};
    inc.motifs[0].degrees = {2};
    const auto both = mergeEnvelopes(&b, env(cur), env(inc), {});
    CHECK(both.ok());
    CHECK(reasonOf(both.value(), "tempo") == "both_changed" && reasonOf(both.value(), "motif:hook") == "both_changed");
    CHECK(both->proposed.score.timeMap.tempos()[0].microsPerQuarter == cur.timeMap.tempos()[0].microsPerQuarter);
    CHECK(both->proposed.score.motifs[0] == cur.motifs[0]);
    // Both made the same change: nothing to do, nothing named.
    Composition same = base;
    same.timeMap.setTempo(0, 100);
    const auto equal = mergeEnvelopes(&b, env(cur), env(same), {});
    CHECK(equal.ok() && reasonOf(equal.value(), "tempo").empty() && !taken(equal.value(), "tempo"));

    // The current version has a locked section: another key would change how it sounds.
    Composition locked = base;
    mg::Section verse;
    verse.label = "Verse";
    verse.type = "verse";
    verse.startBar = 0;
    verse.bars = 2;
    locked.sections.push_back(verse);
    Composition lockedBase = locked;
    locked.sections[0].locked = true;
    Composition other = lockedBase;
    other.key.tonic = 2;
    const RevisionEnvelope lb = env(lockedBase);
    const auto keep = mergeEnvelopes(&lb, env(locked), env(other), {});
    CHECK(keep.ok());
    CHECK(reasonOf(keep.value(), "key") == "locked" && keep->proposed.score.key == locked.key);

    // Only notes changed: the list is empty and nothing new is taken.
    Composition notes = base;
    notes.tracks[1].notes[2].pitch = 70;
    const auto plain = mergeEnvelopes(&b, env(base), env(notes), {});
    CHECK(plain.ok() && plain->leftOut.empty());
    CHECK(plain->applied.size() == 1 && plain->applied[0].rfind("note:", 0) == 0);
    CHECK(mergeActionReport(plain.value(), nullptr, false)["left_out"].asArray().empty());
    return 0;
}

// An engine record of a track that comes from the other version is in the merged song or named.
int checkEngineRecord() {
    const Composition base = song();
    Composition inc = base;
    mg::Track added = base.tracks[1];
    added.id = inc.allocateId();
    added.name = "New";
    for (mg::Note& n : added.notes) n.id = inc.allocateId();
    inc.tracks.push_back(added);
    inc.metadata[mg::engineRecordKey(added.id)] = "1-4=chord_pad";
    const RevisionEnvelope b = env(base);
    const auto s = mergeEnvelopes(&b, env(base), env(inc), {});
    CHECK(s.ok());
    StableId there = 0;
    for (const auto& t : s->proposed.score.tracks)
        if (t.name == "New") there = t.id;
    CHECK(there != 0);
    const bool kept = s->proposed.score.metadata.count(mg::engineRecordKey(there)) != 0;
    const bool named = reasonOf(s.value(), "engine_record:" + std::to_string(there)) == "engine_record_lost";
    CHECK(kept != named);
    std::printf("engine record of a new track: %s\n", kept ? "kept" : "named as lost");
    return 0;
}

}  // namespace

MG_TEST_MAIN(merge_song_parts_check) {
    if (checkTakenAndNamed()) return 1;
    if (checkBothLockedAndNothing()) return 1;
    if (checkEngineRecord()) return 1;
    std::printf("merge_song_parts_check: OK\n");
    return 0;
}
