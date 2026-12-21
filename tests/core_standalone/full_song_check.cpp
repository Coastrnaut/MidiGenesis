// Qt-free full song workflow check (MG-375): links only mg_core, runs in every preset including core-only.
// Offline run of the five-minute seven-track study in durable stages (structure, sections, windows, main untouched,
// person's approval; a stale approval refused), the plan-only and curated tool-use variants with scripted mock
// providers (repair turns, calls, tool calls, tokens, illustrative cost, identical metrics), their comparison, a
// too-small shared budget, and the real-run gate label. No real provider is constructed. The reports and the
// comparison are printed as JSON (kept as evidence).
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <exception>
#include <map>
#include <memory>
#include <mutex>
#include <string>

#include "full_song_mocks.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;

static_assert(kStudyWindowBars == 8, "8-bar windows keep each answer within the MG-362 patch bound");

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
};

int checkPlanShape(const Composition& reference, const std::vector<StudyWindow>& windows) {
    CHECK(reference.tracks.size() == 7 && reference.totalBars() == 160);
    CHECK(windows.size() == 7u * 20u);
    std::size_t pianoFirst = 0;
    while (pianoFirst < windows.size() && windows[pianoFirst].kind == TaskKind::Harmony) ++pianoFirst;
    CHECK(pianoFirst == 20);
    for (const auto& w : windows) {
        const auto& s = reference.sections[static_cast<std::size_t>(w.section)];
        CHECK(w.fromBar >= s.startBar + 1 && w.toBar <= s.startBar + s.bars && w.toBar - w.fromBar == 7);
        const IngestScope sc = windowScope(reference, w);
        CHECK(sc.fromBar == w.fromBar && sc.toBar >= w.toBar && sc.toBar <= s.startBar + s.bars);
        CHECK(windowPatch(reference, w).add.size() <= kMaxPatchOps);
    }
    auto plan = studyPlan(windows);
    CHECK(plan.ok() && plan.value().tasks().size() == windows.size());
    CHECK(plan.value().dependsOn("bass@1-8", "piano@1-8") && plan.value().independent("bass@1-8", "drums@1-8"));
    CHECK(plan.value().independent("piano@1-8", "lead@1-8"));
    return 0;
}

int checkOffline(FullSongReport& out) {
    World w;
    w.svc.emplace(ws::WorkspaceService::create(w.store, "study").take());
    const auto mainBefore = w.svc->snapshot("main").take();
    FullSongOptions o;
    o.variant = WorkflowVariant::Offline;
    o.critiqueRounds = 1;
    auto r = runFullSongWorkflow(*w.svc, o);
    CHECK(r.ok());
    const auto& rep = r.value();
    std::printf("offline report: %s\n", rep.toJson().dump().c_str());
    CHECK(!rep.mock && rep.realRun == kRealRunStatus);
    CHECK(rep.tracks == 7 && rep.bars == 160 && std::abs(rep.seconds - 300.0) < 1.0);
    CHECK((rep.sectionBars == std::vector<int>{16, 32, 32, 16, 48, 16}));
    CHECK(rep.notesOutsideSection == 0 && rep.notes > 0);
    CHECK(rep.stages.size() == 5 && rep.stages[0].name == "plan" && rep.stages[4].name == "review" && !rep.critiqueStop.empty());
    for (std::size_t i = 1; i <= 3; ++i) {
        CHECK(rep.stages[i].jobs > 0 && rep.stages[i].merged > 0 && rep.stages[i].merged + rep.stages[i].analysis == rep.stages[i].jobs);  // analysis = window without notes
        CHECK(rep.stages[i].conflicts == 0 && rep.stages[i].quarantined == 0 && rep.stages[i].failed == 0);
    }
    CHECK(rep.calls == 0 && rep.tokens == 0 && rep.toolCalls == 0 && rep.repairTurns == 0);
    CHECK(!rep.metrics.empty());
    // MG-1237: every part reaches the composed draft complete, the lead included (it shares its bars with the harmony).
    {
        const Composition reference = offlineReference().take();
        std::map<std::string, std::size_t> expected;
        for (const auto& x : studyWindows(reference)) expected[x.track] += windowPatch(reference, x).add.size();
        const auto draft = w.svc->snapshot(rep.stages[3].draftBranch).take();
        bool leadSeen = false;
        for (const auto& t : draft.envelope.score.tracks) {
            CHECK(t.notes.size() == expected[t.name]);
            if (t.role == TrackRole::Lead) leadSeen = !t.notes.empty();
        }
        CHECK(leadSeen);
    }
    // Main untouched until the person approves.
    const auto mainNow = w.svc->snapshot("main").take();
    CHECK(mainNow.token.str() == mainBefore.token.str());
    auto rev = ws::RevisionId::parse(rep.finalRevision);
    CHECK(rev.ok());
    auto person = ws::DocumentBridge::attach(*w.svc).take();
    {
        // An approval prepared before a manual edit on main is refused as stale; main keeps the edit.
        const std::string staleToken = mainNow.token.str();
        Composition edited = mainNow.envelope.score;
        edited.title = "edited by the person";
        CHECK(person.edit(edited, "manual edit").ok());
        auto stale = ws::acceptStoredCandidate(person, rev.value(), rep.finalHash, staleToken, "approve study");
        CHECK(!stale.ok());
        CHECK(w.svc->snapshot("main").take().envelope.score.title == "edited by the person");
    }
    const std::string freshToken = w.svc->snapshot("main").take().token.str();
    auto approved = ws::acceptStoredCandidate(person, rev.value(), rep.finalHash, freshToken, "approve study");
    CHECK(approved.ok());
    CHECK(w.svc->snapshot("main").take().token.contentHash == rep.finalHash);
    out = rep;
    return 0;
}

int runMock(WorkflowVariant variant, const Composition& reference, const std::vector<StudyWindow>& windows, FullSongReport& out,
            SharedBudgetLimits limits = {}, const std::string& stubborn = {}) {
    World w;
    w.svc.emplace(ws::WorkspaceService::create(w.store, "study").take());
    FullSongOptions o;
    o.variant = variant;
    o.critiqueRounds = 0;
    o.budget = limits;
    o.providers = [&reference, &windows, variant, stubborn]() -> std::unique_ptr<ai::ModelProvider> {
        return std::make_unique<full_song_mocks::WindowMock>(reference, windows, variant == WorkflowVariant::ToolUse, stubborn);
    };
    auto r = runFullSongWorkflow(*w.svc, o);
    CHECK(r.ok());
    out = r.value();
    return 0;
}

// MG-1144 (D1, FR-003..FR-005): the shared issue formatter, its order, cut, unparsable line and frozen format hash.
int checkIssueFormatter() {
    const std::vector<IngestIssue> issues = {{"ingest.track", "/patch/add/1/track", "unknown track"},
                                             {"ingest.pitch", "/patch/add/0/pitch", "pitch outside 0..127"},
                                             {"ingest.pitch", "/patch/add/0/pitch", "a pitch outside the track range"}};
    const auto lines = formatIngestIssueLines(issues);
    CHECK(lines.size() == 3 && lines[0] == "ingest.pitch /patch/add/0/pitch: a pitch outside the track range" &&
          lines[1] == "ingest.pitch /patch/add/0/pitch: pitch outside 0..127" && lines[2] == "ingest.track /patch/add/1/track: unknown track");
    std::vector<IngestIssue> many;
    for (int i = 24; i >= 0; --i) many.push_back({"ingest.pitch", "/patch/add/" + std::to_string(100 + i) + "/pitch", "pitch outside 0..127"});
    const auto cut = formatIngestIssueLines(many);
    CHECK(cut.size() == kIssueLineLimit && kIssueLineLimit == 20 && std::is_sorted(cut.begin(), cut.end()));
    CHECK(formatUnparsableDraftLine() == "ingest.json: the draft is not valid JSON");
    CHECK(issueTextFormatSha256() == "f3e8ba12483a6b170b75f6e3168dacf2eac455d62be4ab7e68e24bb287aee37b");  // frozen
    CHECK(issueTextWithPositionsSha256() == "b0053d7eac830b6c59b158b35e689a64165ad6426d155cf914097f0d6ab9b396");  // MG-3820, frozen
    return 0;
}

int checkMockVariants(const FullSongReport& offline, const Composition& reference, const std::vector<StudyWindow>& windows) {
    FullSongReport plan, tools;
    if (runMock(WorkflowVariant::PlanOnly, reference, windows, plan) || runMock(WorkflowVariant::ToolUse, reference, windows, tools)) return 1;
    // MG-1144 (FR-001, FR-010): one validation call per draft in both arms; native windows 0/0.
    for (const FullSongReport* r : {&plan, &tools}) {
        CHECK(r->fsdWindows.size() == windows.size());
        std::int64_t drafts = 0;
        for (const auto& f : r->fsdWindows) {
            CHECK(f.drafts == f.validationCalls);
            drafts += f.drafts;
        }
        CHECK(drafts == static_cast<std::int64_t>(windows.size() + full_song_mocks::errorWindows(windows)));
    }
    const auto errors = static_cast<std::int64_t>(full_song_mocks::errorWindows(windows));
    const auto n = static_cast<std::int64_t>(windows.size());
    for (const FullSongReport* r : {&plan, &tools}) {
        CHECK(r->mock && r->realRun == kRealRunStatus);
        CHECK(r->tracks == 7 && r->bars == 160 && r->notesOutsideSection == 0);
        CHECK(r->repairTurns == errors);  // one re-ask per scripted error
        CHECK(r->metrics == offline.metrics);  // identical musical input (scripts answer from the same material)
        CHECK(r->finalHash == offline.finalHash);
        for (std::size_t i = 1; i <= 3; ++i) CHECK(r->stages[i].merged == offline.stages[i].merged && r->stages[i].quarantined == 0);
        const auto js = r->toJson().dump();
        CHECK(js.find(kMockStatement) != std::string::npos && js.find(kCostBasis) != std::string::npos);
    }
    CHECK(plan.calls == n + errors && plan.toolCalls == 0);
    CHECK(tools.toolCalls == n + errors && tools.calls == 2 * (n + errors));  // every tool turn is a counted call
    CHECK(plan.tokens == plan.calls * 1500 && tools.tokens == tools.calls * 1500 && plan.costEstimateMicros == plan.tokens);
    const Json cmp = compareReports(plan, tools);
    CHECK(cmp["mock"].asBool() && cmp["mock_statement"].asString() == kMockStatement && cmp["real_run"].asString() == kRealRunStatus);
    CHECK(cmp["metrics_compared"].asInt() == static_cast<std::int64_t>(plan.metrics.size()));
    for (const auto& [k, v] : cmp["metric_deltas"].asObject()) CHECK(v.asDouble() == 0.0);
    CHECK(cmp["calls_delta"].asInt() == tools.calls - plan.calls && cmp["tool_calls_delta"].asInt() == tools.toolCalls);
    CHECK(cmp["repair_turns_delta"].asInt() == 0 && cmp["final_hash_equal"].asBool());
    std::printf("plan-only report: %s\n", plan.toJson().dump().c_str());
    std::printf("tool-use report: %s\n", tools.toJson().dump().c_str());
    std::printf("comparison: %s\n", cmp.dump().c_str());
    return 0;
}

int checkStubbornWindow(const FullSongReport& offline, const Composition& reference, const std::vector<StudyWindow>& windows) {
    // One window stays invalid after both repairs: it is quarantined and reported, the rest of the song is unaffected.
    FullSongReport r;
    if (runMock(WorkflowVariant::PlanOnly, reference, windows, r, {}, "lead@1-8")) return 1;
    const auto errors = static_cast<std::int64_t>(full_song_mocks::errorWindows(windows));
    CHECK(r.stages[1].quarantined == 1 && r.stages[1].failed == 0);
    CHECK(r.stages[1].merged + r.stages[1].analysis + 1 == offline.stages[1].merged + offline.stages[1].analysis);
    CHECK(r.stages[2].merged == offline.stages[2].merged && r.stages[3].merged == offline.stages[3].merged);
    // lead@1-8 is window index 0 of its track (in the scripted error schedule): 2 repairs instead of 1.
    CHECK(r.repairTurns == errors + 1);
    return 0;
}

int checkProviderWindows(const FullSongReport& offline, const Composition& reference, const std::vector<StudyWindow>& windows) {
    // Reduced provider run: only the first window of every track goes to the provider; every other window is composed
    // by the native engine. The scripted error schedule hits every index-0 window, so each selected window repairs once.
    World w;
    w.svc.emplace(ws::WorkspaceService::create(w.store, "study").take());
    FullSongOptions o;
    o.variant = WorkflowVariant::PlanOnly;
    o.critiqueRounds = 0;
    o.providerWindows = [](const StudyWindow& x) { return x.section == 0 && x.index == 0; };
    std::size_t selected = 0;
    for (const auto& x : windows) selected += o.providerWindows(x) ? 1 : 0;
    CHECK(selected == 7);
    o.providers = [&reference, &windows]() -> std::unique_ptr<ai::ModelProvider> {
        return std::make_unique<full_song_mocks::WindowMock>(reference, windows, false);
    };
    auto r = runFullSongWorkflow(*w.svc, o);
    CHECK(r.ok());
    CHECK(r.value().calls == 14 && r.value().repairTurns == 7);  // 7 windows, one repair each; nothing else sent
    CHECK(r.value().finalHash == offline.finalHash);              // the scripts answer from the same material
    return 0;
}

// Records the largest tool set offered in any request (scripted mock underneath).
class ToolCountingMock final : public ai::ModelProvider {
public:
    ToolCountingMock(std::unique_ptr<ai::ModelProvider> inner, std::shared_ptr<std::size_t> maxTools) : inner_(std::move(inner)), maxTools_(std::move(maxTools)) {}
    std::string name() const override { return inner_->name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return inner_->capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        *maxTools_ = std::max(*maxTools_, req.tools.size());
        return inner_->send(req);
    }

private:
    std::unique_ptr<ai::ModelProvider> inner_;
    std::shared_ptr<std::size_t> maxTools_;
};

int checkExtraWindowTools(const FullSongReport& offline, const Composition& reference, const std::vector<StudyWindow>& windows) {
    // Tool-use jobs offer the extra per-window tools after the MG-374 evaluation tools; they are built per attempt from
    // the job's base snapshot, window and scope. Without the hook the behaviour is unchanged (checkMockVariants).
    World w;
    w.svc.emplace(ws::WorkspaceService::create(w.store, "study").take());
    FullSongOptions o;
    o.variant = WorkflowVariant::ToolUse;
    o.critiqueRounds = 0;
    o.providerWindows = [](const StudyWindow& x) { return x.section == 0 && x.index == 0; };
    auto built = std::make_shared<std::vector<std::string>>();
    o.extraWindowTools = [built](const ws::Snapshot& base, const StudyWindow& x, const IngestScope& scope) {
        built->push_back(x.key + "|" + std::to_string(scope.fromBar) + "|" + (base.envelope.score.tracks.empty() ? "empty" : "score"));
        ai::ClientTool t;
        t.definition.name = "window_probe";
        t.definition.description = "test tool (read only)";
        t.definition.inputSchema = Json::parse(R"({"type":"object","properties":{},"additionalProperties":false})").value();
        t.handler = [](const Json&) { return ai::ToolOutcome{true, "{}"}; };
        return std::vector<ai::ClientTool>{t};
    };
    auto maxTools = std::make_shared<std::size_t>(0);
    o.providers = [&reference, &windows, maxTools]() -> std::unique_ptr<ai::ModelProvider> {
        return std::make_unique<ToolCountingMock>(std::make_unique<full_song_mocks::WindowMock>(reference, windows, true), maxTools);
    };
    auto r = runFullSongWorkflow(*w.svc, o);
    CHECK(r.ok());
    CHECK(built->size() == 14);   // 7 windows, one repair attempt each: tools are built per attempt
    CHECK(*maxTools == 4);        // 3 MG-374 evaluation tools + 1 extra
    for (const auto& b : *built) CHECK(b.find("|score") != std::string::npos);
    CHECK(r.value().finalHash == offline.finalHash);
    return 0;
}

int checkLeadReadsMergedHarmony(const FullSongReport& offline, const Composition& reference, const std::vector<StudyWindow>& windows) {
    // MG-1237: a lead window is written on a draft that already holds the harmony of the same bars.
    World w;
    w.svc.emplace(ws::WorkspaceService::create(w.store, "study").take());
    FullSongOptions o;
    o.variant = WorkflowVariant::ToolUse;
    o.critiqueRounds = 0;
    o.providerWindows = [](const StudyWindow& x) { return x.kind == TaskKind::Motif; };
    std::mutex m;
    std::size_t withHarmony = 0, missing = 0;  // lead windows whose bars have harmony notes: read / not read
    o.extraWindowTools = [&](const ws::Snapshot& base, const StudyWindow& x, const IngestScope&) {
        for (const auto& h : windows) {
            if (h.kind != TaskKind::Harmony || h.fromBar != x.fromBar) continue;
            const std::size_t want = windowPatch(reference, h).add.size();
            if (want == 0) continue;
            const std::size_t have = windowPatch(base.envelope.score, h).add.size();
            std::lock_guard lock(m);
            ++(have == want ? withHarmony : missing);
        }
        return std::vector<ai::ClientTool>{};
    };
    o.providers = [&reference, &windows]() -> std::unique_ptr<ai::ModelProvider> {
        return std::make_unique<full_song_mocks::WindowMock>(reference, windows, true);
    };
    auto r = runFullSongWorkflow(*w.svc, o);
    CHECK(r.ok());
    CHECK(withHarmony > 0 && missing == 0);
    CHECK(r.value().stages[1].conflicts == 0 && r.value().finalHash == offline.finalHash);
    return 0;
}

int checkBudgetAndGate(const Composition& reference, const std::vector<StudyWindow>& windows) {
    FullSongReport small;
    if (runMock(WorkflowVariant::PlanOnly, reference, windows, small, SharedBudgetLimits{30, 0, 0})) return 1;
    CHECK(small.calls == 30);  // nothing more sent once the shared budget is used up
    std::size_t exhausted = 0;
    for (const auto& s : small.stages) exhausted += s.budgetExhausted;
    CHECK(exhausted > 0);
    World w;
    w.svc.emplace(ws::WorkspaceService::create(w.store, "study").take());
    FullSongOptions o;
    o.variant = WorkflowVariant::ToolUse;  // no factory: refused, nothing sent
    auto r = runFullSongWorkflow(*w.svc, o);
    CHECK(!r.ok() && r.error().code == "orch.fullsong.provider");
    o.variant = WorkflowVariant::Offline;
    o.maxRepairs = 9;
    CHECK(runFullSongWorkflow(*w.svc, o).error().code == "orch.fullsong.options");
    return 0;
}

}  // namespace

MG_TEST_MAIN(full_song_core_check) {
    try {
        auto ref = offlineReference();
        if (!ref.ok()) {
            std::fprintf(stderr, "reference failed\n");
            return 1;
        }
        const Composition reference = ref.value();
        const auto windows = studyWindows(reference);
        FullSongReport offline;
        if (checkIssueFormatter() || checkPlanShape(reference, windows) || checkOffline(offline) || checkMockVariants(offline, reference, windows) ||
            checkStubbornWindow(offline, reference, windows) || checkProviderWindows(offline, reference, windows) || checkExtraWindowTools(offline, reference, windows) ||
            checkLeadReadsMergedHarmony(offline, reference, windows) || checkBudgetAndGate(reference, windows))
            return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("full_song_check: OK\n");
    return 0;
}
