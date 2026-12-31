// MG-5403: the offline composer keeps the first note of a section whole. Humanizing starts a note up to 20 ticks early, so the first
// note of a section can start in the bar before; it still belongs to its own section. Offline, no Qt, nothing sent.
// Cases: rule, parts, check, draft, missing, provider, again (the case is the first argument).
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "full_song_mocks.h"
#include "midigenesis/analysis/seam_onset_window.h"
#include "midigenesis/core/early_note.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/orchestration/full_song_workflow.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;

constexpr Tick kLine = 15360;  // the first tick of bar 9 in 4/4

// ---------------- the shared rule ----------------
int rule() {
    CHECK(startsEarlyFor(15340, 15361, kLine));   // 20 ticks early, sounds past the line
    CHECK(!startsEarlyFor(15339, 19000, kLine));  // 21 ticks early
    CHECK(!startsEarlyFor(15359, 15360, kLine));  // ends on the line
    CHECK(!startsEarlyFor(15360, 19000, kLine));  // on the line
    CHECK(startsEarlyFor(15330, 19000, kLine, 30) && !startsEarlyFor(15330, 19000, kLine));  // a looser lane gives its own reach
    // One number: humanizing and the album's onset window take theirs from here.
    CHECK(kMaxEarlyTicks == 20 && gen::HumanizeOptions{}.maxOffsetTicks == kMaxEarlyTicks && analysis::kOnsetWindowDefault == kMaxEarlyTicks);
    return 0;
}

// ---------------- the parts of a small song made by hand ----------------
// Section A has 16 bars (two parts), section B has 8.
constexpr Tick kInside = 15360, kB = 30720, kEnd = 46080;

Composition smallSong(const std::vector<Note>& notes) {
    Composition c;
    c.title = "parts";
    Section a, b;
    a.label = "A";
    a.bars = 16;
    b.label = "B";
    b.startBar = 16;
    b.bars = 8;
    c.sections = {a, b};
    Track t;
    t.id = c.allocateId();
    t.name = "pad";
    t.role = TrackRole::Pad;
    for (Note n : notes) {
        n.id = c.allocateId();
        t.notes.push_back(n);
    }
    t.sortEvents();
    c.tracks.push_back(t);
    return c;
}
Note note(Tick start, Tick duration, int pitch, int velocity = 80) {
    Note n;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    n.velocity = velocity;
    return n;
}
using Line = std::tuple<Tick, Tick, int, int>;  // start, length, pitch, loudness
std::vector<Line> linesOf(const NotePatch& p) {
    std::vector<Line> out;
    for (const auto& a : p.add) out.push_back({a.start, a.duration, a.pitch, a.velocity});
    std::sort(out.begin(), out.end());
    return out;
}

int parts() {
    const Composition song = smallSong({
        note(kInside - 5, 900, 50),  // early at the part boundary inside section A
        note(kB - 480, 700, 51),     // sounds over the end of A
        note(kB - 21, 700, 52),      // too early to be B's
        note(kB - 10, 10, 53),       // a grace note of A
        note(kB - 20, 700, 54),      // B's first note
        note(kB - 7, 7, 55, 40),     // the same start and pitch as the next one, but short
        note(kB - 7, 700, 55, 90),   // B's
        note(kB - 1, 16000, 56),     // B's, and it sounds over the end of B
        note(kB, 480, 57),
        note(kEnd - 3, 480, 58),     // early for a section that is not there
    });
    const auto windows = studyWindows(song);
    CHECK(windows.size() == 3);
    int clippedA = 0, clippedB = 0;
    CHECK((linesOf(windowPatch(song, windows[0])) == std::vector<Line>{{kInside - 5, 900, 50, 80}}));  // as before the change
    CHECK((linesOf(windowPatch(song, windows[1], &clippedA)) ==
           std::vector<Line>{{kB - 480, 480, 51, 80}, {kB - 21, 21, 52, 80}, {kB - 10, 10, 53, 80}}));
    CHECK(clippedA == 2);
    CHECK((linesOf(windowPatch(song, windows[2], &clippedB)) ==
           std::vector<Line>{{kB - 20, 700, 54, 80}, {kB - 7, 700, 55, 90}, {kB - 1, kEnd - kB + 1, 56, 80}, {kB, 480, 57, 80}, {kEnd - 3, 3, 58, 80}}));
    CHECK(clippedB == 2);
    // Only the first part of a section after the first one may start early.
    CHECK(windowScope(song, windows[0]).earlyTicks == 0 && windowScope(song, windows[1]).earlyTicks == 0);
    CHECK(windowScope(song, windows[2]).earlyTicks == kMaxEarlyTicks && windowScope(song, windows[2]).fromBar == 17);
    return 0;
}

// ---------------- the check of a part ----------------
int check() {
    const Composition song = smallSong({});
    const auto add = [](Tick start, Tick duration) {
        NotePatch p;
        p.add.push_back(NoteAdd{"pad", 60, start, duration, 80});
        return p;
    };
    const IngestScope plain = IngestScope::bars("pad", 17, 24, {"pad"});
    IngestScope scope = plain;
    scope.earlyTicks = kMaxEarlyTicks;
    const IngestResult ok = checkNotePatch(song, scope, add(kB - 20, 700));
    CHECK(ok.outcome == IngestOutcome::Accepted);
    // Two parts are in conflict when notes of both start in one bar. This note counts in bar 17, where it belongs, not in bar 16.
    CHECK((ok.footprint.cells == std::set<std::pair<std::string, int>>{std::pair<std::string, int>{"pad", 17}}));
    for (const NotePatch& wrong : {add(kB - 21, 700), add(kB - 20, 20), add(kB - 480, 700)}) {
        const IngestResult r = checkNotePatch(song, scope, wrong);
        CHECK(r.outcome == IngestOutcome::Quarantined && !r.issues.empty() && r.issues.front().code == "ingest.scope");
    }
    CHECK(checkNotePatch(song, plain, add(kB - 20, 700)).outcome == IngestOutcome::Quarantined);  // every other caller, as before
    CHECK(checkNotePatch(song, plain, add(kB, 700)).outcome == IngestOutcome::Accepted);
    // A locked section before it keeps the note out.
    Composition locked = song;
    locked.sections[0].locked = true;
    CHECK(checkNotePatch(locked, scope, add(kB - 20, 700)).outcome == IngestOutcome::Quarantined);
    return 0;
}

// ---------------- whole songs: synthwave, two sections of eight bars, seed 7 ----------------
gen::ComposeRequest request() {
    gen::ComposeRequest q;
    q.title = "Early";
    q.preset = "synthwave";
    q.form = "A:8,B:8";
    q.seed = 7;
    return q;
}
FullSongOptions options() {
    FullSongOptions o;
    o.variant = WorkflowVariant::Offline;
    o.workers = 1;
    o.critiqueRounds = 0;
    o.request = request();
    return o;
}
struct Song {
    ws::MemoryWorkspaceStore store;
    ws::WorkspaceService service = ws::WorkspaceService::create(store, "song").take();
    std::optional<FullSongReport> run(const FullSongOptions& o) {
        auto r = runFullSongWorkflow(service, o);
        if (!r.ok()) std::fprintf(stderr, "compose: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
        return r.ok() ? std::optional<FullSongReport>(r.value()) : std::nullopt;
    }
    Composition draft(const FullSongReport& r) { return service.snapshot(r.finalBranch).take().envelope.score; }
};
using Named = std::pair<std::string, Line>;  // track, note
std::vector<Named> earlyNotes(const Composition& c, const std::string& track = {}) {
    std::vector<Named> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if ((track.empty() || t.name == track) && startsEarlyFor(n.start, n.end(), kLine)) out.push_back({t.name, {n.start, n.duration, n.pitch, n.velocity}});
    std::sort(out.begin(), out.end());
    return out;
}
bool holdsPadNote(const std::vector<Named>& notes) {  // the note the fault was found with: 3883 ticks, not 1
    return std::count_if(notes.begin(), notes.end(), [](const Named& n) {
               return n.first == "pad" && std::get<0>(n.second) == 15359 && std::get<1>(n.second) == 3883 && std::get<2>(n.second) == 52;
           }) == 1;
}

int draft() {
    const Composition made = gen::composeSong(request()).take();
    const auto want = earlyNotes(made);
    CHECK(want.size() == 6 && holdsPadNote(want));
    Song song;
    const auto r = song.run(options());
    CHECK(r && r->missing.empty() && r->leftEmpty.empty());
    for (const auto& s : r->stages) CHECK(s.conflicts == 0 && s.quarantined == 0 && s.failed == 0);
    const Composition got = song.draft(*r);
    CHECK(earlyNotes(got) == want);
    std::size_t notes = 0;
    for (const auto& t : got.tracks) {
        notes += t.notes.size();
        for (const auto& n : t.notes) {
            CHECK(n.start >= kLine || n.end() <= kLine || startsEarlyFor(n.start, n.end(), kLine));  // A still ends with A
            CHECK(std::count_if(t.notes.begin(), t.notes.end(), [&](const Note& m) { return m.start == n.start && m.pitch == n.pitch; }) == 1);
        }
    }
    CHECK(notes == 955);  // as before the change
    CHECK(r->clippedNotes == 5 && r->notesOutsideSection == 0);  // 11 before: six of them were first notes of B
    return 0;
}

// The pad's section A comes from a provider that never gives a valid answer, so it is not written.
int missingPart() {
    const Composition made = gen::composeSong(request()).take();
    const auto windows = studyWindows(made);
    Song song;
    FullSongOptions o = options();
    o.variant = WorkflowVariant::PlanOnly;
    o.providersAreMocks = true;
    o.providerWindows = [](const StudyWindow& w) { return w.key == "pad@1-8"; };
    o.providers = [&]() -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<full_song_mocks::WindowMock>(made, windows, false, "pad@1-8"); };
    const auto r = song.run(o);
    CHECK(r && r->missing.size() == 1 && r->missing[0].key == "pad@1-8");
    const Composition got = song.draft(*r);
    CHECK(earlyNotes(got, "pad") == earlyNotes(made, "pad") && holdsPadNote(earlyNotes(got, "pad")));
    for (const auto& t : got.tracks)
        if (t.name == "pad")
            for (const auto& n : t.notes) CHECK(n.start >= kLine - kMaxEarlyTicks);  // nothing of section A
    return 0;
}

// All parts from scripted answers: the same song as the offline one, so every first note is there once and accepted by the check.
int provider() {
    const Composition made = gen::composeSong(request()).take();
    const auto windows = studyWindows(made);
    Song offline, asked;
    const auto want = offline.run(options());
    FullSongOptions o = options();
    o.variant = WorkflowVariant::PlanOnly;
    o.providersAreMocks = true;
    o.providers = [&]() -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<full_song_mocks::WindowMock>(made, windows, false); };
    const auto got = asked.run(o);
    CHECK(want && got && got->missing.empty());
    CHECK(earlyNotes(asked.draft(*got)) == earlyNotes(made));
    CHECK(got->finalHash == want->finalHash);
    return 0;
}

// A compose that stopped halfway, then a whole one in the same song: the second starts from the request, not from the first.
int again() {
    Song fresh, used;
    const auto want = fresh.run(options());
    FullSongOptions stopped = options();
    stopped.budget.maxWallMs = 6;  // the clock below moves one step with each reading, so only the first parts are written
    auto steps = std::make_shared<std::int64_t>(0);
    stopped.clock = [steps] { return ++*steps; };
    const auto half = used.run(stopped);
    CHECK(want && half && half->timeStop && half->finalHash != want->finalHash);
    const auto whole = used.run(options());
    CHECK(whole && whole->finalHash == want->finalHash);
    CHECK(used.service.snapshot(half->finalBranch).take().revision.envelopeHash == half->finalHash);  // the old draft is as it was
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(early_note_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    const std::vector<std::pair<std::string, int (*)()>> cases{{"rule", rule},       {"parts", parts},       {"check", check}, {"draft", draft},
                                                               {"missing", missingPart}, {"provider", provider}, {"again", again}};
    for (const auto& [id, run] : cases) {
        if (id != name) continue;
        if (run()) return 1;
        std::printf("early_note_check %s: OK\n", name.c_str());
        return 0;
    }
    std::fprintf(stderr, "early_note_check: unknown case '%s'\n", name.c_str());
    return 2;
}
