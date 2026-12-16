// MG-3472: new notes for bars that are fully locked are refused with the reason, and the report of a regeneration says only
// what happened; wrong reports are planted and found. The song is made up for this test.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/generators/edit.h"

using namespace mg;

#define RI_CHECK(x) do { if (!(x)) { std::printf("regen_impossible_scope_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBar = 1920;

Composition madeUpSong() {
    Composition c;
    c.title = "Made up";
    c.sections = {{"verse", "verse", 0, 4, 0.5, 0.5, false}, {"chorus", "chorus", 4, 4, 0.5, 0.5, false}};
    for (int i = 0; i < 2; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = i == 0 ? "Bass" : "Lead";
        t.role = i == 0 ? TrackRole::Bass : TrackRole::Lead;
        t.channel = i;
        t.engine = i == 0 ? "bass_root_fifth" : "contour_arch";
        for (int beat = 0; beat < 32; ++beat) {
            Note n;
            n.id = c.allocateId();
            n.start = beat * (kBar / 4);
            n.duration = 400;
            n.pitch = i == 0 ? 40 : 72;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

edit::RegenSpec request(const Composition& c, int startBar, int endBar) {
    edit::RegenSpec s;
    s.tracks = {c.tracks[0].id};
    s.startBar = startBar;
    s.endBar = endBar;
    s.seed = 3;
    return s;
}

RegionLock lockOf(const std::string& id, int startBar, int endBar, StableId track) {
    RegionLock lock;
    lock.id = id;
    lock.start = startBar * kBar;
    lock.end = endBar * kBar;
    lock.tracks = {track};
    lock.kinds = kRegionNotes;
    lock.reason = "approved";
    return lock;
}

// The refusal names the track, the bars and the locks, and changes nothing. "" when all of that holds.
std::string refusalProblem(Composition song, const edit::RegenSpec& spec, const std::string& lockName) {
    const std::string before = projectText(song);
    const auto done = edit::regenerateRegion(song, spec);
    if (done.ok()) return "it was not refused";
    if (done.error().code != "regen.locked") return "code " + done.error().code;
    for (const std::string& word : {std::string("Bass"), "bars " + std::to_string(spec.startBar + 1) + "-" + std::to_string(spec.endBar), lockName})
        if (done.error().message.find(word) == std::string::npos) return "the message does not name " + word + ": " + done.error().message;
    return projectText(song) == before ? "" : "the song changed";
}

int fullyLockedBarsAreRefused() {
    Composition song = madeUpSong();
    song.sections[0].locked = true;
    std::string problem = refusalProblem(song, request(song, 0, 4), "verse");
    if (problem.empty()) problem = refusalProblem(song, request(song, 1, 2), "verse");
    if (!problem.empty()) std::printf("%s\n", problem.c_str());
    RI_CHECK(problem.empty());

    // Two locks together; with a free bar between them, or for the other track only, the request can be met.
    const Composition open = madeUpSong();
    const StableId bass = open.tracks[0].id, lead = open.tracks[1].id;
    Composition both = open, gap = open, other = open;
    RI_CHECK(setRegionLocks(both, {lockOf("rl1", 0, 2, bass), lockOf("rl2", 2, 4, bass)}).ok());
    RI_CHECK(setRegionLocks(gap, {lockOf("rl1", 0, 2, bass), lockOf("rl2", 3, 4, bass)}).ok());
    RI_CHECK(setRegionLocks(other, {lockOf("rl1", 0, 4, lead)}).ok());
    RI_CHECK(refusalProblem(both, request(both, 0, 4), "rl2").empty());
    RI_CHECK(edit::regenerateRegion(gap, request(gap, 0, 4)).ok());
    RI_CHECK(edit::regenerateRegion(other, request(other, 0, 4)).ok());

    // One of two tracks is locked there: the whole request is refused.
    other = open;
    RI_CHECK(setRegionLocks(other, {lockOf("rl1", 0, 4, bass)}).ok());
    auto two = request(other, 0, 4);
    two.tracks.push_back(lead);
    RI_CHECK(refusalProblem(other, two, "rl1").empty());
    // The same with a lock of the track itself; alone it has no others to name.
    other = open;
    other.tracks[0].locked = true;
    const auto refused = edit::regenerateRegion(other, two);
    const auto alone = edit::regenerateRegion(other, request(other, 0, 4));
    RI_CHECK(!refused.ok() && refused.error().code == "regen.locked" && refused.error().message.find("leave this track out") != std::string::npos);
    RI_CHECK(!alone.ok() && alone.error().message.find("leave this track out") == std::string::npos);
    return 0;
}

int theReportIsTrue() {
    const Composition before = madeUpSong();
    Composition after = before;
    auto spec = request(before, 2, 6);
    spec.tracks = {before.tracks[0].id, before.tracks[1].id, before.tracks[0].id};  // one track twice: one entry
    const auto done = edit::regenerateRegion(after, spec);
    RI_CHECK(done.ok());
    const edit::RegenReport& report = done.value();
    RI_CHECK(report.tracks.size() == 2 && report.log.size() == 2 && report.tracks[0].changed() && report.tracks[0].removed == 16);
    RI_CHECK(report.log[0].rfind("regenerated Bass bars 3-6 with ", 0) == 0);
    RI_CHECK(edit::checkRegenReport(before, after, report).ok());

    // Planted faults: each is found, and the message names the track.
    const auto found = [&](const edit::RegenReport& planted) {
        const auto st = edit::checkRegenReport(before, after, planted);
        return !st.ok() && st.error().code == "regen.report_wrong";
    };
    edit::RegenReport planted = report;
    planted.tracks[0].removed += 1;
    RI_CHECK(found(planted) && edit::checkRegenReport(before, after, planted).error().message.find("Bass") != std::string::npos);
    planted = report;
    planted.tracks[1].added -= 1;
    RI_CHECK(found(planted));
    planted = report;
    planted.tracks.pop_back();
    RI_CHECK(found(planted));
    planted = report;
    planted.log[1] = "unchanged Lead bars 3-6: no note was removed or written";
    RI_CHECK(found(planted));
    planted = report;
    planted.notesAdded += 1;
    RI_CHECK(found(planted));
    planted = report;  // a regeneration that did nothing but says it did
    for (auto& t : planted.tracks) t.removed = t.added = 0;
    planted.notesRemoved = planted.notesAdded = 0;
    const auto nothing = edit::checkRegenReport(before, before, planted);
    RI_CHECK(!nothing.ok() && nothing.error().message.find("did not change") != std::string::npos);
    return 0;
}

int partlyLockedBars() {
    Composition before = madeUpSong();
    before.sections[0].locked = true;
    Composition after = before;
    const auto done = edit::regenerateRegion(after, request(before, 2, 6));
    RI_CHECK(done.ok());
    RI_CHECK(done->tracks[0].removed == 8 && done->tracks[0].leftOutForLocks == done->leftOutProtected && done->leftOutProtected > 0);
    RI_CHECK(edit::checkRegenReport(before, after, done.value()).ok());
    return 0;
}

}  // namespace

MG_TEST_MAIN(regen_impossible_scope_check) {
    if (fullyLockedBarsAreRefused() != 0 || theReportIsTrue() != 0 || partlyLockedBars() != 0) return 1;
    std::printf("regen_impossible_scope_check: OK\n");
    return 0;
}
