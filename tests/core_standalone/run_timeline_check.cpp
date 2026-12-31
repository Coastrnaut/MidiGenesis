// MG-3034 (backlog.mg_3034.ac01_*): the run timeline lists every part of a compose that was not accepted, in run order,
// marked rejected or stopped, and names the earliest cascading failure (a chain of at least two not-accepted parts with
// no accepted part after it). Planted false timelines are rejected by an oracle that recomputes from the windows.
// order: a compose whose every answer is rejected, with one worker: the timeline lists the parts in the order in which the
// workflow really checked them. Usage: run_timeline_check listed|cascade|planted|order. Qt-free; nothing is sent.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/fullsong_records.h"
#include "midigenesis/orchestration/run_timeline.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

enum class Kind { Accepted, Rejected, Stopped };

WindowReport window(int n, Kind kind, TaskKind task = TaskKind::Harmony, int index = 0) {
    WindowReport w;
    w.window.key = "part" + std::to_string(n);
    w.window.track = task == TaskKind::Bass ? "Bass" : "Piano";
    w.window.kind = task;
    w.window.index = index;
    w.window.section = (n - 1) / 4;
    w.window.fromBar = (n - 1) * 8 + 1;
    w.window.toBar = n * 8;
    if (kind == Kind::Accepted) {
        w.outcome = JobOutcome::Merged;
    } else if (kind == Kind::Rejected) {
        w.outcome = JobOutcome::Failed;
        w.errorCode = "orch.window.invalid_answer";
        WindowAttempt a;
        a.text = "{\"notes\":[]}";
        w.attempts.push_back(a);
    } else {
        w.outcome = JobOutcome::BudgetExhausted;
        w.errorCode = "budget.spend_refused";
    }
    return w;
}

// The planted 12-part run of US1: parts 1, 2, 4-6 accepted; part 3 rejected; parts 7-12 stopped by a spend refusal.
std::vector<WindowReport> planted12() {
    std::vector<WindowReport> w;
    for (int n = 1; n <= 12; ++n) w.push_back(window(n, n == 3 ? Kind::Rejected : n >= 7 ? Kind::Stopped : Kind::Accepted));
    return w;
}

// Oracle: recompute the not-accepted positions, marks and the cascade from the windows (all in one stage and batch here).
bool timelineHolds(const RunTimeline& t, const std::vector<WindowReport>& windows) {
    std::vector<int> want;
    std::vector<std::string> marks;
    int lastAccepted = 0;
    for (std::size_t i = 0; i < windows.size(); ++i) {
        if (windows[i].outcome == JobOutcome::Merged) {
            lastAccepted = static_cast<int>(i + 1);
            continue;
        }
        want.push_back(static_cast<int>(i + 1));
        marks.push_back(windows[i].outcome == JobOutcome::BudgetExhausted ? "stopped" : "rejected");
    }
    if (t.entries.size() != want.size()) return false;
    for (std::size_t i = 0; i < want.size(); ++i)
        if (t.entries[i].position != want[i] || t.entries[i].mark != marks[i]) return false;
    const int chain = static_cast<int>(windows.size()) - lastAccepted;
    if (chain >= 2) return t.cascade && t.cascade->entry.position == lastAccepted + 1 && static_cast<int>(t.cascade->chain) == chain;
    return !t.cascade;
}

void listed() {
    const auto w = planted12();
    const RunTimeline t = runTimeline(w);
    check(t.entries.size() == 7, "7 parts not accepted (" + std::to_string(t.entries.size()) + ")");
    const int want[] = {3, 7, 8, 9, 10, 11, 12};
    bool order = t.entries.size() == 7;
    for (std::size_t i = 0; order && i < 7; ++i) order = t.entries[i].position == want[i];
    check(order, "in run order: 3, 7-12");
    check(!t.entries.empty() && t.entries[0].mark == "rejected" && t.entries[0].kind == "rejected_answer", "part 3 rejected (rejected_answer)");
    bool stopped = t.entries.size() == 7;
    for (std::size_t i = 1; stopped && i < 7; ++i) stopped = t.entries[i].mark == "stopped" && t.entries[i].errorCode == "budget.spend_refused";
    check(stopped, "parts 7-12 stopped with the spend refusal code");
    check(t.rejected == 1 && t.stopped == 6, "counts 1 rejected, 6 stopped");
    // An engine window that wrote nothing and asked nobody (analysis, nothing planned) is not a part of the run.
    {
        auto withQuiet = planted12();
        WindowReport quiet = window(13, Kind::Accepted);
        quiet.outcome = JobOutcome::Analysis;
        withQuiet.push_back(quiet);
        const RunTimeline q = runTimeline(withQuiet);
        check(q.entries.size() == 7 && q.cascade && q.cascade->entry.position == 7, "a nothing-planned engine window is left out");
        WindowReport asked = window(14, Kind::Accepted);
        asked.outcome = JobOutcome::Analysis;
        asked.provider = true;
        asked.attempts.push_back(WindowAttempt{});
        withQuiet.push_back(asked);
        check(runTimeline(withQuiet).entries.size() == 8, "an analysis window that asked a provider is listed (not accepted)");
    }
    const RunTimeline empty = runTimeline({});
    check(empty.entries.empty() && !empty.cascade, "no windows: empty timeline, no cascade");
    // Run order across stages and batches: a rhythm part never comes before a foundation part; the even batch first.
    std::vector<WindowReport> mixed = {window(1, Kind::Stopped, TaskKind::Bass, 0), window(2, Kind::Stopped, TaskKind::Harmony, 1),
                                       window(3, Kind::Stopped, TaskKind::Harmony, 0)};
    const RunTimeline m = runTimeline(mixed);
    check(m.entries.size() == 3 && m.entries[0].key == "part3" && m.entries[1].key == "part2" && m.entries[2].key == "part1" &&
              m.entries[0].stage == "foundation" && m.entries[2].stage == "rhythm",
          "run order: stage, then even before odd batch, then plan order");
    const Json j = runTimelineJson(t);
    check(j["schema"].asString() == "mg.run_timeline/1" && j["entries"].asArray().size() == 7 && j["rejected"].asInt() == 1, "JSON schema and entries");
}

void cascade() {
    const RunTimeline t = runTimeline(planted12());
    check(t.cascade && t.cascade->entry.position == 7 && t.cascade->chain == 6 && t.cascade->after == 5, "cascade from part 7, chain 6, 5 after it");
    check(runTimelineLine(t) == "timeline: 1 rejected, 6 stopped; cascade from foundation Piano bars 49-56 (not_sent, budget.spend_refused), 5 parts after it",
          "the line: " + runTimelineLine(t));
    auto lastAccepted = planted12();
    lastAccepted.push_back(window(13, Kind::Accepted));
    const RunTimeline a = runTimeline(lastAccepted);
    check(!a.cascade && runTimelineLine(a) == "timeline: 1 rejected, 6 stopped; no cascading failure", "a run ending accepted: no cascade");
    std::vector<WindowReport> single = {window(1, Kind::Accepted), window(2, Kind::Rejected)};
    check(!runTimeline(single).cascade, "a single trailing failure: no cascade");
    std::vector<WindowReport> fromFirst = {window(1, Kind::Stopped), window(2, Kind::Stopped), window(3, Kind::Stopped)};
    const RunTimeline f = runTimeline(fromFirst);
    check(f.cascade && f.cascade->entry.position == 1 && f.cascade->chain == 3, "stopped from the first part: cascade from 1");
    std::vector<WindowReport> mixedChain = {window(1, Kind::Accepted), window(2, Kind::Rejected, TaskKind::Harmony),
                                            window(3, Kind::Stopped, TaskKind::Bass)};
    const RunTimeline mc = runTimeline(mixedChain);
    check(mc.cascade && mc.cascade->entry.key == "part2" && mc.cascade->entry.mark == "rejected" && mc.cascade->chain == 2,
          "a mixed chain across two stages starts at its first entry");
    check(runTimelineLine(mc).find("1 part after it") != std::string::npos, "one part, not \"1 parts\": " + runTimelineLine(mc));
    // The harmony of a batch is written before its lead, whatever the plan order is.
    const RunTimeline hl = runTimeline({window(1, Kind::Stopped, TaskKind::Motif), window(2, Kind::Stopped)});
    check(hl.entries.size() == 2 && hl.entries[0].key == "part2", "harmony before lead");
}

class EmptyAnswer : public ai::ModelProvider {
public:
    std::string name() const override { return "empty-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return {}; }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "no patch";
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }
};

void order() {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "order").take();
    FullSongOptions o;
    o.variant = WorkflowVariant::PlanOnly;
    o.workers = 1;
    o.maxRepairs = 0;
    o.critiqueRounds = 0;
    o.providers = [] { return std::make_unique<EmptyAnswer>(); };
    std::vector<std::string> ran;
    o.onDraftChecked = [&ran](const StudyWindow& w, const DraftCheck&) { ran.push_back(w.key); };
    const auto rep = runFullSongWorkflow(svc, o);
    check(rep.ok(), "the compose ends with a report");
    if (!rep.ok()) return;
    const RunTimeline t = runTimeline(rep.value().windows);
    std::vector<std::string> listed, plan;
    for (const auto& e : t.entries) listed.push_back(e.key);
    for (const auto& w : rep.value().windows) plan.push_back(w.window.key);
    check(ran.size() == rep.value().windows.size() && ran != plan, "every part ran once, and not in plan order (" + std::to_string(ran.size()) + ")");
    check(listed == ran, "the timeline has the order in which the parts ran");
    check(t.cascade && t.cascade->entry.key == ran.front() && t.cascade->after + 1 == ran.size(), "the chain starts at the part that ran first");
}

void planted() {
    const auto w = planted12();
    const RunTimeline real = runTimeline(w);
    check(timelineHolds(real, w), "the real timeline holds");
    if (!real.cascade || real.entries.size() < 3) {  // the planted timelines below change the real cascade and entries 1-3
        check(false, "the real timeline has a cascade and at least 3 entries");
        return;
    }
    RunTimeline p1 = real;
    p1.entries.erase(p1.entries.begin());
    check(!timelineHolds(p1, w), "planted: entry 3 removed is rejected");
    RunTimeline p2 = real;
    p2.entries[1].mark = "rejected";
    check(!timelineHolds(p2, w), "planted: entry 7 marked rejected is rejected");
    RunTimeline p3 = real;
    p3.cascade->entry = real.entries[0];
    check(!timelineHolds(p3, w), "planted: cascade at 3 is rejected");
    RunTimeline p4 = real;
    p4.cascade->entry = real.entries[2];
    check(!timelineHolds(p4, w), "planted: cascade at 8 is rejected");
}
}  // namespace

MG_TEST_MAIN_ARGS(run_timeline_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[argc - 1] : "listed";
    if (mode == "listed") listed();
    if (mode == "cascade") cascade();
    if (mode == "planted") planted();
    if (mode == "order") order();
    if (failures) {
        std::printf("run_timeline_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("run_timeline_check: OK %s\n", mode.c_str());
    return 0;
}
