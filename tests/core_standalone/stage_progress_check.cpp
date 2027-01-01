// MG-3019 backlog.cx016_0216.ac01_stage_progress_and_time: every stage of a whole-song compose reports its progress and its
// time, and parts that the time limit left are marked as deferred. The same judge reads three real composes (no limit, a
// stop in the last song stage, a stop in the first) and four planted reports, which it must reject: no time, no part count,
// deferred parts called done, a missing stage. The song is the same with and without the reports. Qt-free, offline.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/full_song_workflow.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;

struct Compose {
    FullSongReport report;
    std::vector<StageProgress> events;
    int clockReadings = 0;
};

// The clock advances one millisecond per reading, so a limit falls on a known reading and every stage takes time.
std::optional<Compose> compose(std::int64_t limitMs, int rounds, bool withProgress) {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "study").take();
    Compose out;
    FullSongOptions o;
    o.workers = 1;
    o.critiqueRounds = rounds;
    o.budget.maxWallMs = limitMs;
    auto ticks = std::make_shared<int>(0);
    o.clock = [ticks] { return static_cast<std::int64_t>(++*ticks); };
    if (withProgress) o.onStage = [&out](const StageProgress& p) { out.events.push_back(p); };
    auto r = runFullSongWorkflow(svc, o);
    if (!r.ok()) {
        std::fprintf(stderr, "compose failed: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
        return std::nullopt;
    }
    out.report = r.value();
    out.clockReadings = *ticks;
    return out;
}

std::string stageOf(TaskKind k) {
    if (k == TaskKind::Harmony || k == TaskKind::Motif) return "foundation";
    if (k == TaskKind::Bass || k == TaskKind::Rhythm) return "rhythm";
    return "orchestration";
}

// The acceptance: "" when every stage reports progress and time and deferred parts are marked, else what is wrong.
std::string judge(const std::vector<StageProgress>& events, const FullSongReport& report, const std::vector<StudyWindow>& windows, int rounds) {
    std::map<std::string, std::size_t> planned{{"plan", 1}, {"review", static_cast<std::size_t>(rounds)}}, left;
    for (const auto& w : windows) ++planned[stageOf(w.kind)];
    if (report.timeStop) {
        for (const auto& r : report.timeStop->remaining) ++left[r.stage];
        left["review"] = static_cast<std::size_t>(rounds);
    }
    std::vector<std::string> stages{"plan", "foundation", "rhythm", "orchestration"};
    if (rounds > 0) stages.push_back("review");
    std::size_t at = 0;
    for (std::size_t s = 0; s < stages.size(); ++s) {
        const std::string& name = stages[s];
        const std::size_t first = at;
        double before = -1;
        while (at < events.size() && events[at].name == name) {
            const StageProgress& p = events[at];
            if (p.index != static_cast<int>(s) + 1 || p.count != static_cast<int>(stages.size())) return name + ": wrong place";
            if (p.planned != planned[name]) return name + ": " + std::to_string(p.planned) + " parts planned, want " + std::to_string(planned[name]);
            if (p.seconds <= 0 || p.seconds <= before) return name + ": no running time";
            before = p.seconds;
            ++at;
        }
        if (at - first < 2) return name + ": no start and end";
        if (events[first].state != "running" || events[first].written != 0) return name + ": the first report is not a start";
        const StageProgress& end = events[at - 1];
        for (std::size_t i = first; i + 1 < at; ++i)
            if (events[i].state != "running") return name + ": ended before its last report";
        const std::size_t deferred = left[name];
        if (end.deferred != deferred) return name + ": " + std::to_string(end.deferred) + " parts deferred, want " + std::to_string(deferred);
        if (name != "review" && end.written + end.deferred + end.notAccepted != end.planned) return name + ": the counts do not add up";
        const std::string want = deferred == 0 ? "done" : deferred == end.planned ? "deferred" : "partly deferred";
        if (end.state != want) return name + ": marked " + end.state + ", want " + want;
        if (name == "orchestration" || name == "rhythm" || name == "foundation")
            for (const auto& st : report.stages)
                if (st.name == name && st.merged + st.analysis != end.written) return name + ": the written parts are not those of the song";
    }
    return at == events.size() ? "" : "reports after the last stage";
}

void print(const char* what, const std::vector<StageProgress>& events) {
    std::printf("%s\n", what);
    for (const auto& p : events)
        if (p.state != "running")
            std::printf("  [%d/%d] %s: %s, %zu of %zu, %zu deferred, %.3f s\n", p.index, p.count, p.name.c_str(), p.state.c_str(), p.written,
                        p.planned, p.deferred, p.seconds);
}

}  // namespace

MG_TEST_MAIN(stage_progress_check) {
    const Composition reference = offlineReference().take();
    const auto windows = studyWindows(reference);

    const auto all = compose(0, 1, true);
    CHECK(all);
    print("no limit", all->events);
    std::string why = judge(all->events, all->report, windows, 1);
    if (!why.empty()) std::fprintf(stderr, "%s\n", why.c_str());
    CHECK(why.empty());

    const auto noReview = compose(0, 0, true);
    CHECK(noReview && judge(noReview->events, noReview->report, windows, 0).empty());

    // A stop in the last song stage: it is partly deferred, the stages before it are done, the review is deferred.
    const auto late = compose(135, 1, true);
    CHECK(late && late->report.timeStop);
    print("stopped late", late->events);
    why = judge(late->events, late->report, windows, 1);
    if (!why.empty()) std::fprintf(stderr, "%s\n", why.c_str());
    CHECK(why.empty());
    const auto endOf = [](const Compose& c, const std::string& name) {
        StageProgress p;
        for (const auto& e : c.events)
            if (e.name == name) p = e;
        return p;
    };
    CHECK(endOf(*late, "rhythm").state == "done" && endOf(*late, "orchestration").state == "partly deferred" && endOf(*late, "review").state == "deferred");

    // A stop in the first song stage: every later song stage keeps deferred parts; the review is deferred with nothing written.
    // Ruling 618: where MG-3020's time stop meets passed MG-3028, MG-3028 stands: parts with nothing to write are never missing,
    // whichever stop reaches them, so a later stage may write those and is then "partly deferred" instead of "deferred".
    const auto early = compose(20, 1, true);
    CHECK(early && early->report.timeStop);
    print("stopped early", early->events);
    CHECK(judge(early->events, early->report, windows, 1).empty());
    CHECK(endOf(*early, "foundation").state == "partly deferred");
    for (const char* name : {"rhythm", "orchestration"}) {
        const StageProgress p = endOf(*early, name);
        CHECK((p.state == "deferred" || p.state == "partly deferred") && p.deferred > 0 && p.written < p.planned);
    }
    CHECK(endOf(*early, "review").state == "deferred" && endOf(*early, "review").written == 0);

    // Not asked for: no clock reading more than the budget's own, and the same song.
    const auto quiet = compose(0, 1, false);
    CHECK(quiet && quiet->events.empty());
    CHECK(quiet->report.finalHash == all->report.finalHash);
    CHECK(quiet->report.toJson()["stages"].dump() == all->report.toJson()["stages"].dump());
    CHECK(quiet->clockReadings < all->clockReadings);

    // Planted reports.
    struct Plant {
        const char* what;
        void (*change)(std::vector<StageProgress>&);
    };
    const Plant plants[] = {
        {"no time", [](std::vector<StageProgress>& e) { for (auto& p : e) p.seconds = 0; }},
        {"no part count", [](std::vector<StageProgress>& e) { for (auto& p : e) p.planned = 0; }},
        {"deferred parts called done", [](std::vector<StageProgress>& e) { for (auto& p : e) if (p.state != "running") p.state = "done"; }},
        {"a missing stage", [](std::vector<StageProgress>& e) { std::erase_if(e, [](const StageProgress& p) { return p.name == "rhythm"; }); }},
    };
    for (const auto& plant : plants) {
        auto events = late->events;
        plant.change(events);
        const std::string found = judge(events, late->report, windows, 1);
        std::printf("planted report (%s): %s\n", plant.what, found.empty() ? "ACCEPTED" : found.c_str());
        CHECK(!found.empty());
    }
    std::printf("stage_progress_check: OK\n");
    return 0;
}
