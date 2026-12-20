// MG-1938 locality count: the number of notes outside an edit's declared tracks and bars that differ from the base,
// expected 0 and reported with the number of outside notes as the denominator, over fixture edits (a person's one-note
// edit, a batch of two parallel role jobs, a batch of one job), plus a planted out-of-scope change (exactly 1) and the
// measure's edge cases. A secondary by-construction measure, never a quality or user-outcome claim. Qt-free, memory
// reference store, mock work functions only; no provider and no network.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/locality.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;
constexpr Tick kBar = 1920;

// Four tracks, one note per bar for bars 1..8 on Lead, Keys and Pad (Bass starts empty).
Composition fixtureSong() {
    Composition c;
    c.title = "Locality";
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    for (const char* name : {"Lead", "Bass", "Keys", "Pad"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        c.tracks.push_back(t);
    }
    for (std::size_t t : {std::size_t{0}, std::size_t{2}, std::size_t{3}})
        for (int bar = 0; bar < 8; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * kBar;
            n.duration = 960;
            n.pitch = 60 + static_cast<int>(t) * 2 + (bar % 3);
            n.velocity = 80;
            c.tracks[t].notes.push_back(n);
        }
    return c;
}

orch::RoleJob job(const std::string& key, const std::string& role, const std::string& track, int from, int to, int pitch) {
    orch::RoleJob j;
    j.key = key;
    j.task = processIdGenerator().next<IdKind::Task>().take();
    j.role = role;
    j.kind = orch::JobKind::Generation;
    j.scope = orch::IngestScope::bars(role, from, to, {track});
    j.mock = true;
    j.work = [track, from, to, pitch](const Snapshot&, orch::SharedBudget&) -> Result<Json> {
        orch::NotePatch p;
        for (int b = from; b <= to; ++b) p.add.push_back(orch::NoteAdd{track, pitch, (b - 1) * kBar + 480, 480, 90});
        return orch::roleResultDocument("adds notes", {}, p);
    };
    return j;
}

void addPlan(orch::TaskGraph& g, const std::string& key, orch::TaskKind kind) {
    orch::PlannedTask t;
    t.key = key;
    t.kind = kind;
    t.region = orch::TaskRegion::wholeSong();
    t.role = std::string(orch::roleForTaskKind(kind));
    (void)g.addTask(t);
}

void report(const char* fixture, const orch::LocalityCount& c) {
    std::printf("%s: %s\n", fixture, orch::localityReportLine(c).c_str());
    for (const auto& e : c.examples) std::printf("  %s bar %d %s\n", e.track.c_str(), e.bar, e.what.c_str());
}

// Runs a batch of `jobs` on `base` and measures the merged draft against it with the jobs' declared scopes.
int batch(WorkspaceService& svc, const Snapshot& base, const char* fixture, std::vector<orch::RoleJob> jobs,
          const std::vector<std::pair<std::string, orch::TaskKind>>& planned) {
    orch::TaskGraph plan;
    for (const auto& [key, kind] : planned) addPlan(plan, key, kind);
    std::vector<orch::IngestScope> scopes;
    for (const auto& j : jobs) scopes.push_back(j.scope);
    orch::SharedBudget budget;
    auto r = orch::runParallelBatch(svc, processIdGenerator(), plan, base, std::move(jobs), budget);
    CHECK(r.ok());
    for (const auto& j : r->jobs) CHECK(j.outcome == orch::JobOutcome::Merged);
    CHECK(r->mergedRevision.has_value());
    auto merged = svc.snapshotAt(*r->mergedRevision);
    CHECK(merged.ok());
    const auto count = orch::measureLocality(base.envelope.score, merged->envelope.score, scopes);
    report(fixture, count);
    CHECK(count.changed == 0);
    CHECK(count.outside > 0);
    return 0;
}

int fixtures() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "locality").take();
    auto person = DocumentBridge::attach(svc).take();
    CHECK(person.edit(fixtureSong(), "seed").ok());

    // 1. A person's edit of one note (Lead, bar 3), declared as its track and bar.
    {
        const Snapshot base = svc.snapshot("main").take();
        Composition next = base.envelope.score;
        next.tracks[0].notes[2].pitch += 1;
        CHECK(person.edit(next, "one note").ok());
        const Snapshot after = svc.snapshot("main").take();
        const auto count = orch::measureLocality(base.envelope.score, after.envelope.score,
                                                 {orch::IngestScope::bars("person", 3, 3, {"Lead"})});
        report("person edit", count);
        CHECK(count.changed == 0 && count.outside == 23);  // 24 notes, one inside the scope
    }
    const Snapshot base = svc.snapshot("main").take();
    // 2. Two parallel jobs: bass (Bass, bars 1-2) and melody (Lead, bars 1-2).
    if (batch(svc, base, "two-job batch",
              {job("bass", "bass_specialist", "Bass", 1, 2, 43), job("melody", "melody_specialist", "Lead", 1, 2, 72)},
              {{"bass", orch::TaskKind::Bass}, {"melody", orch::TaskKind::Motif}}))
        return 1;
    // 3. One job: keys (Keys, bars 3-4).
    if (batch(svc, base, "one-job batch", {job("keys", "harmony_specialist", "Keys", 3, 4, 67)},
              {{"keys", orch::TaskKind::Harmony}}))
        return 1;
    return 0;
}

int planted() {
    const Composition base = fixtureSong();
    Composition result = base;
    result.tracks[0].notes[0].pitch += 2;  // inside the declared scope (Lead bar 1)
    result.tracks[3].notes[5].velocity = 99;  // outside: Pad bar 6
    const auto count = orch::measureLocality(base, result, {orch::IngestScope::bars("planted", 1, 2, {"Lead"})});
    report("planted", count);
    CHECK(count.changed == 1 && count.outside == 22);
    CHECK(count.examples.size() == 1 && count.examples[0].track == "Pad" && count.examples[0].bar == 6 &&
          count.examples[0].what == "changed");
    return 0;
}

int edges() {
    const Composition base = fixtureSong();
    // A note moved from inside the scope (Keys bar 2) to outside (bar 7) counts as inside.
    {
        Composition r = base;
        r.tracks[2].notes[1].start = 6 * kBar;
        const auto c = orch::measureLocality(base, r, {orch::IngestScope::bars("x", 2, 2, {"Keys"})});
        CHECK(c.changed == 0);
    }
    // Added and removed notes outside the scope count as changed.
    {
        Composition r = base;
        r.tracks[3].notes.erase(r.tracks[3].notes.begin());  // Pad bar 1 removed
        Note n;
        n.id = r.allocateId();
        n.start = 7 * kBar;
        n.duration = 240;
        n.pitch = 50;
        r.tracks[1].notes.push_back(n);  // Bass bar 8 added
        const auto c = orch::measureLocality(base, r, {orch::IngestScope::bars("x", 3, 4, {"Lead"})});
        CHECK(c.changed == 2);
        CHECK(c.outside == 24 - 2 + 1);  // 24 notes, Lead bars 3-4 inside, plus the added note
    }
    // An empty track list covers every track in its bars; a whole-song scope covers everything (0 of 0).
    {
        Composition r = base;
        for (auto& t : r.tracks)
            for (auto& n : t.notes)
                if (n.start < 2 * kBar) n.velocity = 100;
        const auto bars = orch::measureLocality(base, r, {orch::IngestScope::bars("x", 1, 2)});
        CHECK(bars.changed == 0 && bars.outside == 18);
        const auto whole = orch::measureLocality(base, r, {orch::IngestScope::song("x")});
        CHECK(whole.changed == 0 && whole.outside == 0);
        const auto none = orch::measureLocality(base, r, {});
        CHECK(none.changed == 6 && none.outside == 24);
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_locality_check) {
    if (fixtures() || planted() || edges()) return 1;
    std::puts("workspace_locality_check: OK");
    return 0;
}
