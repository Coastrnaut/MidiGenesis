// MG-1631 (CAP-0228 AC-2, backlog.cap_0228.ac02_time_stop_keeps_last_section): when a time limit stops the whole-song
// compose, every part written before the stop stays on the composed draft, the complete sections and the last complete
// one are reported, and the parts not written are listed apart from the limit message; the review stage is skipped
// and main is unchanged. Without a limit (or with one never reached) nothing changes. A counting clock and one worker
// make the stop fall on a known part. The provider variants stop the same way: scripted mock providers, whose clock counts
// the calls. Qt-free, offline, nothing sent.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <memory>
#include <exception>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "full_song_mocks.h"
#include "midigenesis/orchestration/full_song_workflow.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;

struct Run {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::string mainBefore;
    std::optional<FullSongReport> report;
};

// The clock advances one millisecond per reading: the budget's start is reading 1, the check of the i-th window
// (plan order, one worker) is reading i + 1, so a limit of L ms lets windows 1..L-1 start and refuses the rest.
int compose(Run& run, std::int64_t limitMs, int rounds = 1) {
    run.svc.emplace(ws::WorkspaceService::create(run.store, "study").take());
    run.mainBefore = run.svc->snapshot("main").take().token.str();
    FullSongOptions o;
    o.variant = WorkflowVariant::Offline;
    o.workers = 1;
    o.critiqueRounds = rounds;
    o.budget.maxWallMs = limitMs;
    auto ticks = std::make_shared<std::int64_t>(0);
    o.clock = [ticks] { return ++*ticks; };
    auto r = runFullSongWorkflow(*run.svc, o);
    if (!r.ok()) std::fprintf(stderr, "compose failed: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.ok());
    run.report = r.value();
    CHECK(run.svc->snapshot("main").take().token.str() == run.mainBefore);  // main never changes
    return 0;
}

// The order the windows start in: stage by stage (foundation: harmony, then motif; rhythm: bass and drums together;
// orchestration), even windows before odd ones within a stage, plan order within a batch.
std::vector<StudyWindow> startOrder(const std::vector<StudyWindow>& windows) {
    const std::vector<std::vector<std::vector<TaskKind>>> stages{{{TaskKind::Harmony}, {TaskKind::Motif}},
                                                                 {{TaskKind::Bass, TaskKind::Rhythm}},
                                                                 {{TaskKind::Orchestration}}};
    std::vector<StudyWindow> out;
    for (const auto& stage : stages)
        for (int parity = 0; parity < 2; ++parity)
            for (const auto& kinds : stage)
                for (const auto& w : windows)
                    if (w.index % 2 == parity && std::find(kinds.begin(), kinds.end(), w.kind) != kinds.end()) out.push_back(w);
    return out;
}

bool mentionsAPart(const std::string& message, const std::vector<StudyWindow>& windows) {
    for (const auto& w : windows)
        if (message.find(w.track) != std::string::npos || message.find(w.key) != std::string::npos) return true;
    return message.find("bars") != std::string::npos;
}

// The report and the draft of a run that stopped before the parts `remaining` started.
int checkStopped(const Composition& reference, const std::vector<StudyWindow>& windows, Run& run, const std::set<std::string>& remaining, bool expectComplete) {
    const FullSongReport& rep = *run.report;
    CHECK(rep.timeStop.has_value());
    const TimeStop& ts = *rep.timeStop;
    // The remaining parts are exactly the windows that did not start, listed in plan order with their bars and stage.
    CHECK(ts.remaining.size() == remaining.size());
    std::size_t at = 0;
    for (const auto& w : windows) {
        if (!remaining.count(w.key)) continue;
        const RemainingWindow& r = ts.remaining[at++];
        CHECK(r.key == w.key && r.track == w.track && r.section == w.section && r.fromBar == w.fromBar && r.toBar == w.toBar);
        const std::string stage = (w.kind == TaskKind::Harmony || w.kind == TaskKind::Motif) ? "foundation"
                                  : (w.kind == TaskKind::Bass || w.kind == TaskKind::Rhythm)  ? "rhythm"
                                                                                              : "orchestration";
        CHECK(r.stage == stage);
    }
    CHECK(!mentionsAPart(ts.message, windows) && ts.message.find("time limit") != std::string::npos);  // apart from the message
    // Every written part is on the composed draft: per track, the draft holds exactly the notes of its written windows.
    std::map<std::string, std::size_t> expected;
    std::map<int, bool> complete;
    for (const auto& w : windows) {
        const bool written = remaining.count(w.key) == 0;
        if (written) expected[w.track] += windowPatch(reference, w).add.size();
        auto [it, fresh] = complete.emplace(w.section, true);
        (void)fresh;
        if (!written) it->second = false;
    }
    const auto draft = run.svc->snapshot(rep.finalBranch).take();
    std::size_t kept = 0;
    for (const auto& t : draft.envelope.score.tracks) {
        CHECK(t.notes.size() == expected[t.name]);
        kept += t.notes.size();
    }
    CHECK(kept > 0);
    std::vector<int> wantComplete;
    for (const auto& [s, done] : complete)
        if (done) wantComplete.push_back(s);
    CHECK(ts.completeSections == wantComplete);
    CHECK(expectComplete ? !wantComplete.empty() : wantComplete.empty());
    CHECK(ts.lastCompleteSection == (wantComplete.empty() ? std::optional<int>() : std::optional<int>(wantComplete.back())));
    // No review after a time stop, and the report says why.
    CHECK(rep.critiqueStop == kTimeStopCritique && rep.critiqueDetail.find("time limit") != std::string::npos);
    for (const auto& st : rep.stages) CHECK(st.name != "review");
    const Json j = rep.toJson()["time_stop"];
    CHECK(j["message"].asString() == ts.message && j["remaining"].asArray().size() == ts.remaining.size());
    CHECK(j["complete_sections"].asArray().size() == ts.completeSections.size());
    return 0;
}

int checkStop(const Composition& reference, const std::vector<StudyWindow>& windows, std::int64_t limitMs, bool expectComplete) {
    Run run;
    if (compose(run, limitMs)) return 1;
    std::printf("time stop at %lld ms: %s\n", static_cast<long long>(limitMs), run.report->toJson()["time_stop"].dump().c_str());
    const auto order = startOrder(windows);
    CHECK(order.size() == windows.size());
    std::set<std::string> remaining;
    for (std::size_t i = static_cast<std::size_t>(limitMs - 1); i < order.size(); ++i)
        if (!windowPatch(reference, order[i]).add.empty()) remaining.insert(order[i].key);  // MG-3020: a part with nothing to write is never missing
    return checkStopped(reference, windows, run, remaining, expectComplete);
}

// FR-001, the provider variants. A scripted mock provider notes the part of each call.
class CountingMock final : public ai::ModelProvider {
public:
    CountingMock(const Composition& reference, const std::vector<StudyWindow>& windows, bool toolUse, std::vector<std::string>& calls)
        : reference_(reference), windows_(windows), toolUse_(toolUse), inner_(reference, windows, toolUse), calls_(calls) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        auto parsed = Json::parse(req.turns.front().text);
        Json request = parsed.ok() ? std::move(parsed).take() : Json::object();
        const StudyWindow* w = windowOfSentTask(reference_, windows_, request["task"].asString());
        calls_.push_back(w ? w->key : std::string("unknown"));
        if (toolUse_ || req.turns.size() == 1) return inner_.send(req);
        request["repair"] = true;  // plan_feedback asks again in the same conversation; the mock mends its answer when it reads "repair"
        ai::StructuredRequest again = req;
        again.turns.front().text = request.dump();
        return inner_.send(again);
    }

private:
    const Composition& reference_;
    const std::vector<StudyWindow>& windows_;
    bool toolUse_;
    full_song_mocks::WindowMock inner_;
    std::vector<std::string>& calls_;
};

// The study with three sections of 8 bars: every variant is composed twice.
gen::ComposeRequest shortStudy() {
    gen::ComposeRequest q = referenceStudyRequest();
    q.form = "intro:8,verse:8,outro:8";
    return q;
}

int composeByProvider(Run& run, std::vector<std::string>& calls, WorkflowVariant variant, const Composition& reference, const std::vector<StudyWindow>& windows,
                      std::int64_t limitMs) {
    run.svc.emplace(ws::WorkspaceService::create(run.store, "study").take());
    run.mainBefore = run.svc->snapshot("main").take().token.str();
    FullSongOptions o;
    o.request = shortStudy();
    o.variant = variant;
    o.workers = 1;
    o.critiqueRounds = limitMs > 0 ? 1 : 0;
    o.budget.maxWallMs = limitMs;
    o.clock = [&calls] { return static_cast<std::int64_t>(calls.size()); };  // each call takes one millisecond
    o.providers = [&reference, &windows, &calls, variant]() -> std::unique_ptr<ai::ModelProvider> {
        return std::make_unique<CountingMock>(reference, windows, variant == WorkflowVariant::ToolUse, calls);
    };
    auto r = runFullSongWorkflow(*run.svc, o);
    if (!r.ok()) std::fprintf(stderr, "compose failed: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.ok());
    run.report = r.value();
    CHECK(run.svc->snapshot("main").take().token.str() == run.mainBefore);
    return 0;
}

// A run without a limit tells which part each call belongs to. With the limit at the last call of the `parts`-th part (or
// of the first part after it that has notes: some parts of the song are silent), the same calls are made and not one more: the next part does not start, and no review asks anything.
int checkProviderStop(WorkflowVariant variant, const Composition& reference, const std::vector<StudyWindow>& windows, std::size_t parts, bool expectComplete) {
    Run whole, stopped;
    std::vector<std::string> all, made;
    if (composeByProvider(whole, all, variant, reference, windows, 0)) return 1;
    CHECK(!whole.report->timeStop);
    std::set<std::string> asked;
    std::size_t calls = 0;
    const auto sounds = [&] {
        return std::any_of(windows.begin(), windows.end(), [&](const StudyWindow& w) { return asked.count(w.key) && !windowPatch(reference, w).add.empty(); });
    };
    while (calls < all.size() && (asked.size() < parts || !sounds() || asked.count(all[calls]))) asked.insert(all[calls++]);
    CHECK(asked.size() >= parts && calls < all.size() && !asked.count("unknown"));
    if (composeByProvider(stopped, made, variant, reference, windows, static_cast<std::int64_t>(calls))) return 1;
    std::printf("%s: time stop after %zu calls for %zu parts, %zu calls without a limit\n", std::string(workflowVariantName(variant)).c_str(), made.size(), asked.size(), all.size());
    CHECK(made == std::vector<std::string>(all.begin(), all.begin() + static_cast<std::ptrdiff_t>(calls)));
    std::set<std::string> remaining;
    for (const auto& w : windows)
        if (!asked.count(w.key)) remaining.insert(w.key);
    return checkStopped(reference, windows, stopped, remaining, expectComplete);
}

int checkNoLimitUnchanged() {
    Run none, unreached;
    if (compose(none, 0) || compose(unreached, 1000000)) return 1;
    const FullSongReport& a = *none.report;
    const FullSongReport& b = *unreached.report;
    CHECK(!a.timeStop && !b.timeStop);
    CHECK(!a.toJson().contains("time_stop") && !b.toJson().contains("time_stop"));
    CHECK(a.finalHash == b.finalHash && a.critiqueStop == b.critiqueStop && a.roundsRun == b.roundsRun);
    CHECK(a.metrics == b.metrics && a.notes == b.notes && a.stages.size() == b.stages.size() && a.stages.back().name == "review");
    for (std::size_t i = 0; i < a.stages.size(); ++i) CHECK(a.stages[i].draftHash == b.stages[i].draftHash && a.stages[i].merged == b.stages[i].merged);
    return 0;
}

}  // namespace

MG_TEST_MAIN(time_stop_check) {
    try {
        const Composition reference = offlineReference().take();
        const auto windows = studyWindows(reference);
        CHECK(windows.size() == 140);
        // Stop in the last stage: the last few orchestration windows are left, some sections are complete.
        // Stop in the first stage: no section is complete, the written foundation parts are kept.
        if (checkNoLimitUnchanged() || checkStop(reference, windows, 135, true) || checkStop(reference, windows, 30, false)) return 1;
        const Composition small = gen::composeSong(shortStudy()).take();
        const auto parts = studyWindows(small);
        CHECK(parts.size() > 8);
        for (const auto variant : {WorkflowVariant::PlanOnly, WorkflowVariant::ToolUse, WorkflowVariant::PlanFeedback})
            if (checkProviderStop(variant, small, parts, parts.size() - 1, true) || checkProviderStop(variant, small, parts, 2, false)) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("time_stop_check: OK\n");
    return 0;
}
