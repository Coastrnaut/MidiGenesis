// Qt-free version diff check (MG-383): links only mg_core and runs in every preset including core-only.
// Hand-built fixtures with planted changes (added, removed, moved by start, moved by track, field changes; each lock
// kind toggled alone; chord, section, constraint, plan and song-setting changes) must be reported exactly, with no extra
// entries; identical content gives an empty diff; 500 seeded random edit sequences are checked against an independent
// brute-force oracle written here (linear scans, its own field comparison); results are deterministic; versions are
// resolved by revision id, branch and named version, unknown names are refused and nothing is written; a 100,000-note
// comparison is timed (bound asserted only in optimized builds).
#include "mg_test_main.h"
#include "mg_test_timing.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <set>
#include <string>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/version_diff.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::StableId;

Composition song(int tracks = 2, int notes = 8) {
    Composition c;
    c.title = "Diff";
    for (int k = 0; k < tracks; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = "T" + std::to_string(k);
        t.channel = k;
        for (int i = 0; i < notes; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 240;
            n.pitch = 36 + 8 * k + i % 12;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    for (int b = 0; b < 4; ++b) {
        mg::ChordEvent ch;
        ch.start = b * 1920;
        ch.duration = 1920;
        ch.symbol = "C";
        ch.root = 0;
        ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    mg::Section s;
    s.label = "verse";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 4;
    c.sections.push_back(s);
    return c;
}

RevisionEnvelope env(const Composition& c) { return envelopeFromScore(c).take(); }
mg::Note* note(Composition& c, int t, int i) { return &c.tracks[static_cast<std::size_t>(t)].notes[static_cast<std::size_t>(i)]; }

int checkFixtures() {
    const Composition a = song();
    CHECK(diffEnvelopes(env(a), env(a)).empty());
    CHECK(diffEnvelopes(env(a), env(a)).summary() == "No differences.");

    Composition b = a;
    const StableId removed = note(b, 0, 0)->id;
    b.tracks[0].notes.erase(b.tracks[0].notes.begin());
    const StableId movedStart = note(b, 0, 1)->id;
    note(b, 0, 1)->start += 120;
    const StableId pitched = note(b, 0, 2)->id;
    note(b, 0, 2)->pitch += 1;
    note(b, 0, 2)->velocity = 64;
    // move a note to the other track
    mg::Note hop = *note(b, 0, 3);
    b.tracks[0].notes.erase(b.tracks[0].notes.begin() + 3);
    b.tracks[1].notes.push_back(hop);
    mg::Note added;
    added.id = b.allocateId();
    added.start = 7680;
    added.duration = 240;
    added.pitch = 70;
    b.tracks[1].notes.push_back(added);
    std::sort(b.tracks[1].notes.begin(), b.tracks[1].notes.end(), [](const mg::Note& x, const mg::Note& y) { return x.start < y.start; });

    const VersionDiff d = diffEnvelopes(env(a), env(b));
    CHECK(d.notes.size() == 5);
    CHECK(d.count(DiffKind::Added) == 1 && d.count(DiffKind::Removed) == 1 && d.count(DiffKind::Moved) == 2 && d.count(DiffKind::Modified) == 1);
    for (const auto& c : d.notes) {
        if (c.note == removed) CHECK(c.kind == DiffKind::Removed && c.fromTrack == a.tracks[0].id && c.before && !c.after);
        if (c.note == added.id) CHECK(c.kind == DiffKind::Added && c.toTrack == a.tracks[1].id);
        if (c.note == movedStart) CHECK(c.kind == DiffKind::Moved && c.fields == std::vector<std::string>{"start"});
        if (c.note == pitched) CHECK(c.kind == DiffKind::Modified && (c.fields == std::vector<std::string>{"pitch", "velocity"}));
        if (c.note == hop.id) CHECK(c.kind == DiffKind::Moved && c.fields == std::vector<std::string>{"track"} && c.toTrack == a.tracks[1].id);
    }
    for (std::size_t i = 1; i < d.notes.size(); ++i) CHECK(d.notes[i - 1].note < d.notes[i].note);  // sorted by id
    CHECK(d.locks.empty() && d.tracks.empty() && d.chords.empty() && !d.plan && d.song.empty());

    // Locks, each kind alone: exactly one lock change, no content change.
    {
        Composition l = a;
        note(l, 1, 4)->locked = true;
        auto x = diffEnvelopes(env(a), env(l));
        CHECK(x.notes.empty() && x.locks.size() == 1 && x.locks[0].subject == LockSubject::Note && x.locks[0].identity == std::to_string(note(l, 1, 4)->id) &&
              !x.locks[0].before && x.locks[0].after);
    }
    {
        Composition l = a;
        l.tracks[0].locked = true;
        auto x = diffEnvelopes(env(a), env(l));
        CHECK(x.tracks.empty() && x.locks.size() == 1 && x.locks[0].subject == LockSubject::Track);
    }
    {
        Composition l = a;
        l.chords[2].locked = true;
        auto x = diffEnvelopes(env(a), env(l));
        CHECK(x.chords.empty() && x.locks.size() == 1 && x.locks[0].subject == LockSubject::Chord && x.locks[0].identity == "3840");
    }
    {
        Composition l = a;
        l.sections[0].locked = true;
        auto x = diffEnvelopes(env(a), env(l));
        CHECK(x.sections.empty() && x.locks.size() == 1 && x.locks[0].subject == LockSubject::Section && x.locks[0].identity == "0");
    }
    {
        Composition l = a;
        mg::RegionLock r;
        r.id = "rl1";
        r.start = 0;
        r.end = 1920;
        r.reason = "keep";
        CHECK(mg::setRegionLocks(l, {r}).ok());
        auto x = diffEnvelopes(env(a), env(l));
        CHECK(x.notes.empty() && x.locks.size() == 1 && x.locks[0].subject == LockSubject::Region && x.locks[0].after);
    }
    // MG-2177 FR-007: a changed source route of a lane is one difference with one name, whichever part changed.
    for (int part = 0; part < 3; ++part) {
        Composition routed = a;
        auto& lane = routed.tracks[0];
        if (part == 0) lane.sourcePort = 3;
        if (part == 1) lane.sourceChannel = 7;
        if (part == 2) lane.sourceTrack = 5;
        auto x = diffEnvelopes(env(a), env(routed));
        CHECK(x.tracks.size() == 1 && x.tracks[0].fields == std::vector<std::string>{"source"} && x.notes.empty());
    }
    // MG-1602 FR-005: a chord that is only marked as estimated is a difference of its own.
    {
        Composition guessed = a;
        guessed.chords[1].estimated = true;
        auto x = diffEnvelopes(env(a), env(guessed));
        CHECK(x.chords.size() == 1 && x.chords[0].start == 1920 && x.chords[0].kind == DiffKind::Modified &&
              x.chords[0].fields == std::vector<std::string>{"estimated"});
    }
    // Song-level changes: one of each.
    {
        Composition s = a;
        s.chords[1].symbol = "Am";
        s.chords[1].root = 9;
        s.sections[0].label = "chorus";
        s.title = "Other";
        auto x = diffEnvelopes(env(a), env(s));
        CHECK(x.chords.size() == 1 && x.chords[0].start == 1920 && x.chords[0].kind == DiffKind::Modified &&
              (x.chords[0].fields == std::vector<std::string>{"root", "symbol"}));
        CHECK(x.sections.size() == 1 && x.sections[0].fields == std::vector<std::string>{"label"});
        CHECK(x.song == std::vector<std::string>{"title"});
        CHECK(x.notes.empty());
    }
    {
        mg::orch::IntentConstraint c1{"tempo_range", mg::orch::ConstraintKind::Other, "90-110", false, "user", ""};
        mg::orch::IntentConstraint c2{"mood", mg::orch::ConstraintKind::Other, "dark", false, "user", ""};
        RevisionEnvelope e1 = envelopeFromScore(a, {c1}).take();
        mg::orch::IntentConstraint c1b = c1;
        c1b.value = "95-120";
        RevisionEnvelope e2 = envelopeFromScore(a, {c1b, c2}).take();
        auto x = diffEnvelopes(e1, e2);
        CHECK(x.constraints.size() == 2);
        CHECK(x.constraints[0].id == "mood" && x.constraints[0].kind == DiffKind::Added);
        CHECK(x.constraints[1].id == "tempo_range" && x.constraints[1].fields == std::vector<std::string>{"value"});
    }
    return 0;
}

// ---- independent oracle ----
struct OracleNote {
    StableId id;
    StableId track;
    mg::Note n;
};
std::vector<OracleNote> flat(const Composition& c) {
    std::vector<OracleNote> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out.push_back({n.id, t.id, n});
    return out;
}
const OracleNote* findIn(const std::vector<OracleNote>& v, StableId id) {
    for (const auto& x : v)
        if (x.id == id) return &x;
    return nullptr;
}

int checkOracle() {
    std::mt19937 rng(383);
    for (int round = 0; round < 500; ++round) {
        const Composition a = song(3, 10);
        Composition b = a;
        const int edits = 1 + static_cast<int>(rng() % 8);
        for (int e = 0; e < edits; ++e) {
            auto& t = b.tracks[rng() % b.tracks.size()];
            switch (rng() % 6) {
                case 0:
                    if (!t.notes.empty()) t.notes.erase(t.notes.begin() + static_cast<long>(rng() % t.notes.size()));
                    break;
                case 1: {
                    mg::Note n;
                    n.id = b.allocateId();
                    n.start = static_cast<mg::Tick>(rng() % 8000);
                    n.duration = 120;
                    n.pitch = 60;
                    t.notes.push_back(n);
                    break;
                }
                case 2:
                    if (!t.notes.empty()) t.notes[rng() % t.notes.size()].start += 60;
                    break;
                case 3:
                    if (!t.notes.empty()) t.notes[rng() % t.notes.size()].pitch = static_cast<int>(30 + rng() % 60);
                    break;
                case 4:
                    if (!t.notes.empty()) t.notes[rng() % t.notes.size()].locked = !t.notes[rng() % t.notes.size()].locked;
                    break;
                default:
                    if (!t.notes.empty()) {
                        auto& dst = b.tracks[rng() % b.tracks.size()];
                        if (&dst != &t) {
                            const std::size_t k = rng() % t.notes.size();
                            dst.notes.push_back(t.notes[k]);
                            t.notes.erase(t.notes.begin() + static_cast<long>(k));
                        }
                    }
                    break;
            }
        }
        for (auto& t : b.tracks)
            std::stable_sort(t.notes.begin(), t.notes.end(), [](const mg::Note& x, const mg::Note& y) { return x.start < y.start; });
        const VersionDiff d = diffEnvelopes(env(a), env(b));
        const VersionDiff again = diffEnvelopes(env(a), env(b));
        CHECK(d.notes == again.notes && d.locks == again.locks);
        // Oracle expectations.
        const auto fa = flat(a), fb = flat(b);
        std::set<StableId> ids;
        for (const auto& x : fa) ids.insert(x.id);
        for (const auto& x : fb) ids.insert(x.id);
        std::size_t expectNotes = 0, expectLocks = 0;
        for (StableId id : ids) {
            const OracleNote* x = findIn(fa, id);
            const OracleNote* y = findIn(fb, id);
            const NoteChange* got = nullptr;
            for (const auto& c : d.notes)
                if (c.note == id) got = &c;
            if (!x || !y) {
                ++expectNotes;
                CHECK(got && got->kind == (x ? DiffKind::Removed : DiffKind::Added));
                continue;
            }
            if (x->n.locked != y->n.locked) ++expectLocks;
            const bool movedO = x->n.start != y->n.start || x->track != y->track;
            const bool changedO = movedO || x->n.pitch != y->n.pitch || x->n.duration != y->n.duration || x->n.velocity != y->n.velocity ||
                                  x->n.articulation != y->n.articulation || x->n.motifId != y->n.motifId;
            if (!changedO) {
                CHECK(!got);
                continue;
            }
            ++expectNotes;
            CHECK(got && got->kind == (movedO ? DiffKind::Moved : DiffKind::Modified));
        }
        CHECK(d.notes.size() == expectNotes);
        CHECK(d.locks.size() == expectLocks);
    }
    return 0;
}

int checkService() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "diff").take();
    auto b = DocumentBridge::attach(svc).take();
    CHECK(b.edit(song(), "seed").ok());
    const std::string first = b.head().revision.id.str();
    CHECK(svc.nameVersion(first, "First", Actor::user()).ok());
    Composition c = b.score();
    c.tracks[0].notes[0].pitch += 2;
    CHECK(b.edit(c, "edit").ok());
    CHECK(svc.createBranch("alt", BranchKind::Alternative, "main", Actor::user()).ok());
    auto countEvents = [&] { return store.read().value()->events(1000000).value().size(); };
    const std::size_t events = countEvents();
    auto byId = diffVersions(svc, first, "main");
    CHECK(byId.ok() && byId->notes.size() == 1 && byId->notes[0].fields == std::vector<std::string>{"pitch"});
    auto byName = diffVersions(svc, "First", "alt");
    CHECK(byName.ok() && byName->notes == byId->notes);
    auto same = diffVersions(svc, "main", "alt");
    CHECK(same.ok() && same->empty());
    CHECK(CODE(diffVersions(svc, "nothing", "main"), "ws.diff.unknown"));
    CHECK(countEvents() == events);
    CHECK(!byId->summary().empty() && byId->summary().find("1 changed") != std::string::npos);
    return 0;
}

// Plan state (FR-005) and controller counts (FR-002).
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Diff plan\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";

int checkPlanAndControls() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "plan").take();
    auto b = DocumentBridge::attach(svc).take();
    CHECK(compilePlan(b, {kPlan, 7, b.token(), "compile"}).ok());
    const RevisionEnvelope attached = b.head().envelope;
    CHECK(attached.planState == PlanState::Attached);
    Composition e = b.score();
    e.tracks[0].notes[0].pitch += 1;
    CHECK(b.edit(e, "touch").ok());
    const RevisionEnvelope detached = b.head().envelope;
    CHECK(detached.planState == PlanState::Detached);
    const VersionDiff d = diffEnvelopes(attached, detached);
    CHECK(d.plan && d.plan->before == PlanState::Attached && d.plan->after == PlanState::Detached && d.plan->detachReasonChanged);
    CHECK(d.plan->beforeHash && d.plan->afterHash && *d.plan->beforeHash == *d.plan->afterHash);  // same plan, now a reference
    CHECK(d.summary().find("Plan changed.") != std::string::npos);
    // Controller events of one track.
    Composition c = song();
    Composition cc = c;
    mg::ControlEvent ev;
    ev.tick = 0;
    ev.a = 7;
    ev.b = 100;
    cc.tracks[1].controls.push_back(ev);
    cc.tracks[1].controls.push_back(ev);
    const VersionDiff x = diffEnvelopes(env(c), env(cc));
    CHECK(x.tracks.size() == 1 && x.tracks[0].fields == std::vector<std::string>{"controls"});
    CHECK(x.tracks[0].controlsBefore == 0 && x.tracks[0].controlsAfter == 2 && x.notes.empty());
    return 0;
}

int checkLarge() {
    const Composition a = song(10, 10000);
    Composition b = a;
    for (auto& t : b.tracks)
        for (std::size_t i = 0; i < t.notes.size(); i += 100) t.notes[i].pitch += 1;
    const RevisionEnvelope ea = env(a), eb = env(b);
    // Load-robust bound (chore C8, 2026-12-06): the 2 s budget applies to the CPU time of this thread, best of three
    // runs. The wall clock also counted the time spent waiting for a core and failed under parallel ctest and build load.
    double ms = 0, wallMs = 0;
    for (int run = 0; run < 3; ++run) {
        const double c0 = mg::test::threadCpuMs();
        const auto t0 = std::chrono::steady_clock::now();
        const VersionDiff d = diffEnvelopes(ea, eb);
        const double wall = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        const double cpu = mg::test::threadCpuMs() - c0;
        CHECK(d.notes.size() == 1000);
        if (run == 0 || cpu < ms) {
            ms = cpu;
            wallMs = wall;
        }
    }
    std::printf("100k-note diff: %.1f ms CPU (%.1f ms wall; best of 3)\n", ms, wallMs);
#ifdef NDEBUG  // timing bounds hold for optimized builds; the Debug core build checks structure only
    CHECK(ms < 2000.0);
#endif
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_version_diff_core_check) {
    if (checkFixtures()) return 1;
    if (checkOracle()) return 1;
    if (checkService()) return 1;
    if (checkPlanAndControls()) return 1;
    if (checkLarge()) return 1;
    std::puts("workspace_version_diff_check: OK");
    return 0;
}
