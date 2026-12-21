// MG-1057 (the refactor plan F13-b) findings repair check: a hanging-note repair is refused inside protected scope (note, track,
// section, region and malformed region locks, chord locks on a caller copy), an edit outside the finding is caught,
// and the refusal codes come in their order; the input song's hash never changes. The event diff below is written in
// the test, independently of the product's scope check. Qt-free, offline.
// MG-3779: case audition checks planFindingAudition: the repaired copy, the 1-based start and last bar (a span ending on a
// bar line keeps its bar), song-wide and locked refusals, and the input song unchanged (core.finding_audition_plan).
// Usage: findings_repair_check [locked|scope|codes|audition] (no argument: all).
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/shell/findings_repair.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;
using namespace mg::shell;

Note note(StableId id, Tick start, Tick duration, int pitch) {
    Note n;
    n.id = id;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    return n;
}

Composition base() {
    Composition c;
    c.timeMap = TimeMap(480);
    Track lead;
    lead.id = 1;
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.notes = {note(17, 0, 3840, 60), note(18, 1920, 480, 64)};
    Track keys;
    keys.id = 2;
    keys.name = "Keys";
    keys.role = TrackRole::Piano;
    keys.channel = 1;
    keys.notes = {note(20, 0, 480, 48)};
    c.tracks = {lead, keys};
    ChordEvent ch;
    ch.start = 0;
    ch.duration = 1920;
    ch.symbol = "C";
    ch.root = 0;
    ch.pitchClasses = {0, 4, 7};
    c.chords = {ch};
    c.sections = {Section{"A", "verse", 0, 2}};
    c.nextId = 30;
    return c;
}

Finding hanging(StableId id = 17, Tick end = 1440, bool withPreview = true) {
    Finding f;
    f.code = "note.hanging";
    f.severity = FindingSeverity::Advisory;
    f.location.track = 0;
    f.location.noteIds = {17};
    if (withPreview) f.extra["repair"] = Json(JsonObject{{"kind", Json("set_end")}, {"note_id", Json(static_cast<std::int64_t>(id))},
                                                         {"end_tick", Json(static_cast<std::int64_t>(end))}, {"text", Json("end at the next onset")}});
    return f;
}

// Independent event diff: (note id, field) pairs that differ, plus any other difference as "other".
std::vector<std::string> changes(const Composition& a, const Composition& b) {
    std::vector<std::string> out;
    if (toJson(a).dump() == toJson(b).dump()) return out;
    if (a.tracks.size() != b.tracks.size() || !(a.chords == b.chords) || !(a.sections == b.sections) || a.metadata != b.metadata) out.push_back("other");
    for (std::size_t t = 0; t < a.tracks.size() && t < b.tracks.size(); ++t) {
        if (a.tracks[t].notes.size() != b.tracks[t].notes.size()) {
            out.push_back("other");
            continue;
        }
        for (std::size_t i = 0; i < a.tracks[t].notes.size(); ++i) {
            const Note &x = a.tracks[t].notes[i], &y = b.tracks[t].notes[i];
            const std::string id = std::to_string(x.id);
            if (x.id != y.id) out.push_back(id + ":id");
            if (x.start != y.start) out.push_back(id + ":start");
            if (x.duration != y.duration) out.push_back(id + ":duration");
            if (x.pitch != y.pitch) out.push_back(id + ":pitch");
            if (x.velocity != y.velocity) out.push_back(id + ":velocity");
        }
    }
    return out;
}

bool refusedLocked(const Composition& song, const std::vector<std::string>& keys) {
    const std::string before = songHash(song);
    const RepairResult r = requestRepair(song, hanging());
    const bool ok = r.status == "refused" && r.code == "repair.locked" && r.violatedLocks == keys && !r.scopeChange.empty() && !r.repaired &&
                    r.originalHash == before && songHash(song) == before && r.repairedHash.empty();
    if (!ok) {
        std::fprintf(stderr, "locked refusal: status %s code %s locks", r.status.c_str(), r.code.c_str());
        for (const auto& k : r.violatedLocks) std::fprintf(stderr, " %s", k.c_str());
        std::fprintf(stderr, "\n");
    }
    return ok;
}

int caseLocked() {
    // Unlocked: repaired copy, only the note's end changed, input unchanged.
    const Composition song = base();
    const std::string h0 = songHash(song);
    CHECK(h0.size() == 64 && h0.find_first_not_of("0123456789abcdef") == std::string::npos);
    const RepairResult ok = requestRepair(song, hanging());
    CHECK(ok.status == "repaired" && ok.code.empty() && ok.diff == "note 17: end 3840 -> 1440" && ok.repaired);
    CHECK(ok.originalHash == h0 && songHash(song) == h0 && ok.repairedHash == songHash(*ok.repaired) && ok.repairedHash != h0);
    CHECK(changes(song, *ok.repaired) == std::vector<std::string>{"17:duration"});
    // The note itself locked.
    Composition n = base();
    n.tracks[0].notes[0].locked = true;
    CHECK(refusedLocked(n, {"note:17"}));
    // Its track locked.
    Composition t = base();
    t.tracks[0].locked = true;
    CHECK(refusedLocked(t, {"track:Lead"}));
    // A locked section over its bars.
    Composition s = base();
    s.sections[0].locked = true;
    CHECK(refusedLocked(s, {"section:A"}));
    // A region lock covering it.
    Composition r = base();
    RegionLock rl;
    rl.id = "rl1";
    rl.start = 0;
    rl.end = 1920;
    rl.reason = "approved melody";
    CHECK(setRegionLocks(r, {rl}).ok());
    CHECK(refusedLocked(r, {"region:rl1"}));
    const RepairResult rr = requestRepair(r, hanging());
    CHECK(rr.scopeChange.find("region:rl1") != std::string::npos && rr.scopeChange.find("note 17") != std::string::npos);
    CHECK(rr.message.find("approved melody") != std::string::npos);
    // A region lock on the other track only: the repair goes through.
    Composition other = base();
    RegionLock keysOnly = rl;
    keysOnly.tracks = {2};
    CHECK(setRegionLocks(other, {keysOnly}).ok());
    CHECK(requestRepair(other, hanging()).status == "repaired");
    // Unreadable region locks: fail closed.
    Composition bad = base();
    bad.metadata[kRegionLocksKey] = "not a lock list";
    CHECK(refusedLocked(bad, {"region:malformed"}));
    // A chord lock: the note repair leaves the chord alone (repaired); a caller copy that changes the chord is refused.
    Composition ch = base();
    ch.chords[0].locked = true;
    CHECK(requestRepair(ch, hanging()).status == "repaired");
    Composition chCopy = ch;
    chCopy.chords[0].symbol = "Cmaj7";
    chCopy.chords[0].pitchClasses = {0, 4, 7, 11};
    const RepairResult cr = checkRepairScope(ch, chCopy, hanging());
    CHECK(cr.code == "repair.locked" && cr.violatedLocks == std::vector<std::string>{"chord:0"});
    return 0;
}

int caseScope() {
    const Composition song = base();
    const std::string h0 = songHash(song);
    // In scope: only note 17's duration.
    Composition good = song;
    good.tracks[0].notes[0].duration = 1440;
    const RepairResult a = checkRepairScope(song, good, hanging());
    CHECK(a.status == "repaired" && a.diff == "note 17: end 3840 -> 1440");
    // Plus an unrelated note moved one tick: refused naming it.
    Composition moved = good;
    moved.tracks[0].notes[1].start += 1;
    const RepairResult b = checkRepairScope(song, moved, hanging());
    CHECK(b.status == "refused" && b.code == "repair.outside_scope" && b.message.find("note:18 start") != std::string::npos && !b.repaired);
    // A change on another track.
    Composition otherTrack = good;
    otherTrack.tracks[1].notes[0].pitch = 50;
    const RepairResult c = checkRepairScope(song, otherTrack, hanging());
    CHECK(c.code == "repair.outside_scope" && c.message.find("note:20 pitch") != std::string::npos);
    // A track field, a song field, an added note.
    Composition renamed = good;
    renamed.tracks[1].name = "Piano";
    CHECK(checkRepairScope(song, renamed, hanging()).message.find("track:1 name") != std::string::npos);
    Composition titled = good;
    titled.title = "Other";
    CHECK(checkRepairScope(song, titled, hanging()).message.find("song:title") != std::string::npos);
    Composition added = good;
    added.tracks[1].notes.push_back(note(25, 960, 240, 50));
    CHECK(checkRepairScope(song, added, hanging()).message.find("note:25 added") != std::string::npos);
    // With the preview, only the duration of the finding's note may change.
    Composition pitched = good;
    pitched.tracks[0].notes[0].pitch = 62;
    CHECK(checkRepairScope(song, pitched, hanging()).message.find("note:17 pitch") != std::string::npos);
    // Without a preview, any field of the finding's notes may change.
    CHECK(checkRepairScope(song, pitched, hanging(17, 1440, false)).status == "repaired");
    CHECK(songHash(song) == h0);
    return 0;
}

int caseCodes() {
    const Composition song = base();
    const std::string h0 = songHash(song);
    const RepairResult u = requestRepair(song, hanging(17, 1440, false));
    CHECK(u.code == "repair.unavailable" && u.originalHash == h0 && u.status == "refused");
    const RepairResult t = requestRepair(song, hanging(99));
    CHECK(t.code == "repair.no_target" && t.originalHash == h0);
    Finding wide = hanging();
    wide.location.noteIds.clear();
    CHECK(requestRepair(song, wide).code == "repair.no_target");
    const RepairResult same = requestRepair(song, hanging(17, 3840));
    CHECK(same.code == "repair.no_change" && same.originalHash == h0);
    CHECK(checkRepairScope(song, song, hanging()).code == "repair.no_change");
    // The order: a locked note with no preview is unavailable, not locked.
    Composition locked = base();
    locked.tracks[0].notes[0].locked = true;
    CHECK(requestRepair(locked, hanging(17, 1440, false)).code == "repair.unavailable");
    CHECK(requestRepair(locked, hanging(17, 3840)).code == "repair.no_change");
    // JSON.
    const Json j = toJson(requestRepair(locked, hanging()));
    CHECK(j["status"].asString() == "refused" && j["code"].asString() == "repair.locked" && j["violated_locks"].size() == 1);
    CHECK(j["original_hash"].asString() == songHash(locked) && j["repaired_hash"].asString().empty() && j.contains("scope_change") && j.contains("diff"));
    const Json k = toJson(requestRepair(song, hanging()));
    CHECK(k["status"].asString() == "repaired" && k["diff"].asString() == "note 17: end 3840 -> 1440" && k["repaired_hash"].asString().size() == 64);
    CHECK(toJson(requestRepair(song, hanging())).dump() == k.dump());
    return 0;
}


int caseAudition() {
    const Composition song = base();
    const std::string before = songHash(song);
    Finding f = hanging();
    f.location.startTick = 0;
    f.location.endTick = 3840;  // bars 1-2
    FindingAudition a = planFindingAudition(song, f);
    CHECK(a.status == "planned" && a.code.empty() && a.repaired && a.startBar == 1 && a.lastBar == 2);
    CHECK(changes(song, *a.repaired) == std::vector<std::string>{"17:duration"});
    CHECK(!a.diff.empty() && a.text.find("bars 1-2") != std::string::npos && a.text.find("note.hanging") != std::string::npos);
    // A span that ends on a bar line keeps its own bar only.
    f.location.endTick = 1920;
    a = planFindingAudition(song, f);
    CHECK(a.status == "planned" && a.startBar == 1 && a.lastBar == 1);
    // A span in bar 2 only.
    f.location.startTick = 1920;
    f.location.endTick = 2400;
    a = planFindingAudition(song, f);
    CHECK(a.startBar == 2 && a.lastBar == 2);
    // No tick span (song-wide): refused before any repair.
    Finding wide = hanging();
    a = planFindingAudition(song, wide);
    CHECK(a.status == "refused" && a.code == "finding.no_location" && !a.repaired && a.text.find("Nothing was loaded") != std::string::npos);
    // A locked note: the repair's refusal, no copy.
    Composition locked = song;
    locked.tracks[0].notes[0].locked = true;
    f.location.startTick = 0;
    f.location.endTick = 3840;
    a = planFindingAudition(locked, f);
    CHECK(a.status == "refused" && a.code == "repair.locked" && !a.repaired);
    // No preview: repair.unavailable.
    Finding bare = hanging(17, 1440, false);
    bare.location = f.location;
    a = planFindingAudition(song, bare);
    CHECK(a.status == "refused" && a.code == "repair.unavailable");
    CHECK(songHash(song) == before);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(findings_repair_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    struct Case { const char* name; int (*fn)(); };
    const Case cases[] = {{"locked", caseLocked}, {"scope", caseScope}, {"codes", caseCodes}, {"audition", caseAudition}};
    bool any = false;
    for (const auto& c : cases) {
        if (!which.empty() && which != c.name) continue;
        any = true;
        if (int rc = c.fn()) {
            std::fprintf(stderr, "findings_repair_check: case %s failed\n", c.name);
            return rc;
        }
    }
    if (!any) {
        std::fprintf(stderr, "findings_repair_check: unknown case '%s'\n", which.c_str());
        return 2;
    }
    std::printf("findings_repair_check: OK\n");
    return 0;
}
