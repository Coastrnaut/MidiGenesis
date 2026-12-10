// Qt-free develop-idea check (MG-1075): links only mg_core.
// - hookBars: locked tracks with notes set the range; else the first track with notes; whole bars; empty song refused;
// - ensureAccompanimentTracks: adds only missing Bass and Drums (Drums on channel 9) and returns the added ids;
// - scopeDisplay / undoScopeText: the research R4 lines for a real scoped proposal over a locked 4-bar hook, with a
//   second unlocked track listed as not protected;
// - staleMessage: nothing when the versions are equal; otherwise cause (both versions), "Nothing was changed" and the
//   action.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/shell/develop_idea.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;

namespace {
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

// A 4-bar lead hook (16 quarter notes, 4/4, 480 ppq) starting at bar `firstBar` (0-based).
Composition hookSong(int firstBar = 0) {
    Composition c;
    c.title = "hook";
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    const int pitches[16] = {60, 62, 64, 67, 65, 64, 62, 60, 64, 65, 67, 69, 67, 65, 64, 62};
    for (int i = 0; i < 16; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = c.timeMap.barToTick(firstBar) + i * 480;
        n.duration = 400;
        n.pitch = pitches[i];
        n.velocity = 90;
        lead.notes.push_back(n);
    }
    c.tracks.push_back(lead);
    return c;
}

int hook() {
    Composition empty;
    CHECK(!hookBars(empty).ok() && hookBars(empty).error().code == "shell.develop.no_hook");
    Composition c = hookSong(2);
    auto h = hookBars(c);
    CHECK(h.ok() && h.value().startBar == 2 && h.value().endBar == 6 && h.value().sourceTracks.size() == 1);
    // a second track: unlocked -> the first track with notes; locked -> the locked one
    Track pad;
    pad.id = c.allocateId();
    pad.name = "Pad";
    Note n;
    n.id = c.allocateId();
    n.start = 0;
    n.duration = 480 * 4 * 8;
    pad.notes.push_back(n);
    c.tracks.push_back(pad);
    CHECK(hookBars(c).value().startBar == 2 && hookBars(c).value().endBar == 6);
    c.tracks[1].locked = true;
    CHECK(hookBars(c).value().startBar == 0 && hookBars(c).value().endBar == 8);
    return 0;
}

int accompaniment() {
    Composition c = hookSong();
    const auto added = ensureAccompanimentTracks(c);
    CHECK(added.size() == 2 && c.tracks.size() == 3);
    CHECK(c.tracks[1].name == "Bass" && c.tracks[1].role == TrackRole::Bass && c.tracks[1].id == added[0]);
    CHECK(c.tracks[2].name == "Drums" && c.tracks[2].role == TrackRole::Drums && c.tracks[2].channel == 9 && c.tracks[2].id == added[1]);
    CHECK(ensureAccompanimentTracks(c).empty());  // both present: nothing added
    Composition b = hookSong();
    Track bass;
    bass.id = b.allocateId();
    bass.name = "My bass";
    bass.role = TrackRole::Bass;
    b.tracks.push_back(bass);
    const auto onlyDrums = ensureAccompanimentTracks(b);
    CHECK(onlyDrums.size() == 1 && b.tracks.back().role == TrackRole::Drums);
    return 0;
}

int scope() {
    Composition c = hookSong();
    c.tracks[0].locked = true;
    Track counter;  // an unlocked melodic track outside the scope
    counter.id = c.allocateId();
    counter.name = "Counter";
    Note n;
    n.id = c.allocateId();
    n.start = 0;
    n.duration = 480;
    n.pitch = 72;
    counter.notes.push_back(n);
    c.tracks.push_back(counter);
    Composition base = c;
    const auto added = ensureAccompanimentTracks(base);
    const auto h = hookBars(base);
    CHECK(h.ok());
    edit::RegenSpec spec;
    spec.tracks = added;
    spec.startBar = h.value().startBar;
    spec.endBar = h.value().endBar;
    spec.seed = 7;
    auto p = edit::proposeRegeneration(base, "r1", spec);
    if (!p) std::fprintf(stderr, "%s\n", p.error().message.c_str());
    CHECK(p.ok());
    const auto lines = scopeDisplay(p.value(), base);
    for (const auto& l : lines) std::printf("  %s\n", l.c_str());
    CHECK(lines.size() == 4);
    CHECK(lines[0] == "Changes: Bass and Drums in bars 1-4.");
    CHECK(lines[1] == "Protected: Lead (locked, 16 notes unchanged).");
    CHECK(lines[2] == "Not protected: Counter (not locked).");
    CHECK(has(lines[3], "Strategies: Bass bass_root_fifth (role default (no recorded engine))") && has(lines[3], "Drums drums_rock"));
    CHECK(undoScopeText(p.value(), base) == "Undo takes back: Bass and Drums in bars 1-4.");
    // the hook is unchanged in the proposal's result
    CHECK(edit::canonicalEventHash(p.value().result, {c.tracks[0].id}) == edit::canonicalEventHash(c, {c.tracks[0].id}));
    return 0;
}

int stale() {
    CHECK(!staleMessage("r3", "r3").has_value());
    const auto m = staleMessage("r3", "r5");
    CHECK(m && has(*m, "version r3") && has(*m, "now at r5") && has(*m, "Nothing was changed") &&
          has(*m, "Make a new proposal on the current version"));
    return 0;
}
}  // namespace

MG_TEST_MAIN(develop_idea_check) {
    if (hook()) return 1;
    if (accompaniment()) return 1;
    if (scope()) return 1;
    if (stale()) return 1;
    std::printf("develop_idea_check: OK\n");
    return 0;
}
