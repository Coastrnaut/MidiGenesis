// MG-4768: two writing role tasks for the same bars of the same part are refused before any call on every route: side by side, in a whole
// song (a pair in its last stage), and in the realisation of a plan. Windows that meet only because a note rings on run one after the other,
// and the songs of every shipped style still compose. Counting mock providers only. Arguments: MGL plans that must not be refused.
#include "mg_test_main.h"

#include <atomic>
#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <utility>

#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/orchestration/concurrent_realisation.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;

std::atomic<int> gCalls{0};

template <class T>
bool refused(const Result<T>& r, std::initializer_list<const char*> named) {
    if (r.ok()) {
        std::fprintf(stderr, "not refused\n");
        return false;
    }
    bool all = r.error().code == "orch.schedule.overlap";
    for (const char* part : named) all = all && r.error().message.find(part) != std::string::npos;
    if (!all) std::fprintf(stderr, "%s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    return all;
}

class Counting final : public ai::ModelProvider {
public:
    std::string name() const override { return "counting-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++gCalls;
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        return r;
    }
};

RoleJob job(const std::string& key, const IngestScope& scope, JobKind kind = JobKind::Generation) {
    RoleJob j;
    j.key = key;
    j.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    j.role = scope.role;
    j.kind = kind;
    j.scope = scope;
    j.work = [](const ws::Snapshot&, SharedBudget&) -> Result<Json> {
        ++gCalls;
        return roleResultDocument("nothing", {}, {});
    };
    return j;
}

int sideBySide() {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "side by side").take();
    {
        Composition eight;
        eight.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
        CHECK(ws::DocumentBridge::attach(svc)->edit(eight, "eight bars").ok());
    }
    const auto base = svc.snapshot("main").take();
    TaskGraph plan;
    for (const char* key : {"one", "two"}) {
        PlannedTask t;
        t.key = key;
        t.kind = TaskKind::Orchestration;
        t.region = TaskRegion::wholeSong();
        t.role = "orchestrator";
        CHECK(plan.addTask(t).ok());
    }
    const auto run = [&](const RoleJob& a, const RoleJob& b) {
        gCalls = 0;
        SharedBudget budget;
        return runParallelBatch(svc, ws::processIdGenerator(), plan, base, {a, b}, budget);
    };
    const auto bars = [](const char* role, int from, int to, std::vector<std::string> tracks) { return IngestScope::bars(role, from, to, std::move(tracks)); };
    const auto lead = job("one", bars("melody_specialist", 5, 8, {"Lead"}));
    CHECK(refused(run(lead, job("two", bars("lead_composer", 8, 12, {"Lead"}))), {"melody_specialist (one)", "lead_composer (two)", "Lead", "bars 8-8"}));
    CHECK(gCalls == 0);
    CHECK(refused(run(lead, job("two", bars("orchestrator", 1, 16, {}))), {"Lead", "bars 5-8"}) && gCalls == 0);  // every part
    CHECK(refused(run(lead, job("two", IngestScope::song("orchestrator"))), {"Lead", "bars 5-8"}) && gCalls == 0);  // the whole song
    CHECK(refused(run(job("one", IngestScope::song("orchestrator")), job("two", IngestScope::song("orchestrator"))), {"all tracks", "bars 1-8"}) && gCalls == 0);
    // Not an overlap: other bars, another part, a task that only reads.
    CHECK(run(lead, job("two", bars("lead_composer", 9, 12, {"Lead"}))).ok() && gCalls == 2);
    CHECK(run(lead, job("two", bars("bass_specialist", 5, 8, {"Bass"}))).ok() && gCalls == 2);
    CHECK(run(lead, job("two", IngestScope::song("reviewer"), JobKind::Analysis)).ok() && gCalls == 2);
    // Bars below 1, or that end before they start, are refused for a single task, too.
    for (const auto& [from, to] : {std::pair{0, 4}, std::pair{6, 5}}) {
        gCalls = 0;
        SharedBudget budget;
        const auto alone = runParallelBatch(svc, ws::processIdGenerator(), plan, base, {job("one", bars("melody_specialist", from, to, {"Lead"}))}, budget);
        CHECK(!alone.ok() && alone.error().code == "orch.schedule.scope" && gCalls == 0);
    }
    // The refusals of before come first.
    const auto twice = run(lead, job("one", bars("lead_composer", 5, 8, {"Lead"})));
    CHECK(!twice.ok() && twice.error().code == "orch.parallel.duplicate");
    std::printf("side by side: refused with 0 calls; other bars, other part and a reading task run\n");
    return 0;
}

int realisation(const std::vector<std::string>& plans) {
    Counting mock;
    CHECK(!plans.empty());
    for (const auto& path : plans) {
        std::ifstream in(path, std::ios::binary);
        std::stringstream text;
        text << in.rdbuf();
        // Every task declares every part, as a program fault might. (The plan language refuses two parts of one name.)
        RealisationOptions planted;
        planted.declaredScope = [](const Track&, IngestScope scope) { scope.tracks.clear(); return scope; };
        gCalls = 0;
        CHECK(refused(runConcurrentRealisation(text.str(), mock, planted), {"all tracks", "bars 1-"}));
        CHECK(gCalls == 0);
        const auto r = runConcurrentRealisation(text.str(), mock);
        if (!r.ok()) std::fprintf(stderr, "%s: %s: %s\n", path.c_str(), r.error().code.c_str(), r.error().message.c_str());
        CHECK(r.ok());
    }
    std::printf("realisation: overlapping tasks refused with 0 calls; %zu plans run\n", plans.size());
    return 0;
}

struct Song {
    ws::MemoryWorkspaceStore store;
    ws::WorkspaceService svc = ws::WorkspaceService::create(store, "song").take();
};

// The planted window writes the last four bars of a window of the last stage: as another task of that stage, or as a bass task of an
// earlier stage, which a check of each stage by itself would miss.
int wholeSong(TaskKind plantedKind) {
    Song s;
    FullSongOptions o;
    o.variant = WorkflowVariant::PlanOnly;
    o.providers = [] { return std::make_unique<Counting>(); };
    o.planWindows = [plantedKind](const Composition& reference) {
        auto windows = studyWindows(reference);
        for (std::size_t i = windows.size(); i-- > 0;)
            if (windows[i].kind == TaskKind::Orchestration) {  // the last stage
                StudyWindow again = windows[i];
                again.key = "planted@1";
                again.kind = plantedKind;
                again.fromBar = again.toBar - 3;
                windows.push_back(again);
                break;
            }
        return windows;
    };
    gCalls = 0;
    const auto r = runFullSongWorkflow(s.svc, o);
    CHECK(refused(r, {"planted@1"}));
    CHECK(gCalls == 0);
    CHECK(s.svc.branches()->size() == 1);  // no draft
    std::printf("whole song: a pair %s refused with 0 requests and no draft\n", plantedKind == TaskKind::Bass ? "in two stages" : "in the last stage");
    return 0;
}

int ringing() {
    // Windows of one bar: the held chords of the reference song ring over whole windows of their own part.
    const auto oneBar = [](const Composition& reference) { return studyWindows(reference, 1); };
    int meeting = 0;
    Song s;
    FullSongOptions o;
    gen::ComposeRequest q;
    q.preset = "ambient";
    q.totalBars = 16;
    o.request = q;
    o.critiqueRounds = 0;
    o.planWindows = [&](const Composition& reference) {
        const auto windows = oneBar(reference);
        for (std::size_t a = 0; a < windows.size(); ++a)
            for (std::size_t b = a + 1; b < windows.size(); ++b)
                if (windows[a].track == windows[b].track && windows[a].index % 2 == windows[b].index % 2 &&
                    windowScope(reference, windows[a]).toBar >= windows[b].fromBar)
                    ++meeting;
        return windows;
    };
    const auto r = runFullSongWorkflow(s.svc, o);
    if (!r.ok()) std::fprintf(stderr, "%s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.ok());
    CHECK(meeting > 0);  // else the song shows nothing
    // A window in which no note starts writes nothing (its job ends as an analysis); every other window is in the song.
    for (const auto& stage : r->stages) {
        if (stage.jobs != stage.merged + stage.analysis)
            std::fprintf(stderr, "%s: %zu jobs, %zu merged, %zu without a note, %zu conflicts, %zu quarantined, %zu failed\n", stage.name.c_str(), static_cast<std::size_t>(stage.jobs),
                         static_cast<std::size_t>(stage.merged), static_cast<std::size_t>(stage.analysis), static_cast<std::size_t>(stage.conflicts),
                         static_cast<std::size_t>(stage.quarantined), static_cast<std::size_t>(stage.failed));
        CHECK(stage.jobs == stage.merged + stage.analysis);
    }
    std::printf("ringing notes: %d meeting pairs, every window merged\n", meeting);
    return 0;
}

int shippedStyles() {
    std::size_t songs = 0;
    for (const std::string& style : gen::genreProfileIds()) {
        Song s;
        FullSongOptions o;
        gen::ComposeRequest q;
        q.preset = style;
        o.request = q;
        o.critiqueRounds = 0;
        const auto r = runFullSongWorkflow(s.svc, o);
        if (!r.ok()) std::fprintf(stderr, "%s: %s: %s\n", style.c_str(), r.error().code.c_str(), r.error().message.c_str());
        CHECK(r.ok());
        ++songs;
    }
    CHECK(songs >= 10);
    std::printf("shipped styles: %zu songs composed, none refused\n", songs);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg4768_overlap_routes_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int bad = 1;
    if (which == "routes") bad = sideBySide() + wholeSong(TaskKind::Orchestration) + wholeSong(TaskKind::Bass) + realisation({argv + 2, argv + argc});
    if (which == "songs") bad = ringing() + shippedStyles();
    if (bad == 0) std::printf("mg4768_overlap_routes_check: OK\n");
    return bad == 0 ? 0 : 1;
}
