// MG-1316 backlog.cap_0030.ac01_retry_rate_limited_stage_only_reques (Qt-free): after a rate-limited plan request the
// person's retry sends the same request once, under a new attempt that names the failed one, with the same brief hash; it
// writes nothing else (the failed attempt's events, other events and the request bytes stay as they were). A retry of a
// non-rate-limited failure, of an older attempt, or with another provider label is refused before anything is recorded.
// Planted faults (spec-handover/planted-1316-*.patch): the retry rebuilt from a changed base, the retry allowed for any
// provider failure, and the retry not recorded before it is returned.
#include "mg_test_main.h"
#include <cstdint>
#include <cstdio>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() { ms += 1000; return ws::UtcTime{ms}; }
};
std::string validMgl() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}
ai::StructuredResponse reply(std::string text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(text);
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.inputTokens = 900;
    r.usage.outputTokens = 120;
    r.usage.reported = true;
    r.model = "scripted-model";
    return r;
}
ai::StructuredResponse failure(ai::FailureKind k, std::string code, int status) {
    ai::StructuredResponse r;
    r.failure = ai::makeFailure(k, std::move(code), "scripted failure", status, status == 429 ? 30000 : -1);
    return r;
}
std::vector<std::string> payloads(ws::WorkspaceStore& store) {
    auto rd = std::move(store.read()).take();
    std::vector<std::string> out;
    for (const auto& e : rd->events(100000).value()) out.push_back(e.kind + "|" + e.payload);
    return out;
}
PlanDraft baseDraft() {
    PlanDraft d = defaultPlanDraft();
    d.name = "Retry song";
    d.brief.prompt = "A bright pop song with a clean guitar.";
    d.brief.mood = "bright";
    return d;
}
// Sends ask once through the provider and records the reply (the person's single press).
Result<PlanStep> sendOnce(SongSessionPlanner& planner, ai::ModelProvider& p, PlanAsk& ask) { return planner.receive(ask, p.send(ask.request)); }

// The person's retry as the product does it, and three planted flows that must not pass (part 10).
enum class Flow { Right, EditedBrief, SendWithoutPress, TwoSendsPerPress };
// Plays a rate-limited request and one press in a song of its own. Returns the first assertion that fails, or "" when all hold.
std::string firstFailed(Flow flow, const std::string& mglText) {
#define HOLDS(x) do { if (!(x)) return #x; } while (0)
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "plan-retry-flow", ids).take();
    composer::SongBrief brief;
    brief.prompt = "A bright pop song with a clean guitar.";
    const auto ticket = composer::saveForDispatch(song, "main", brief);
    HOLDS(ticket.ok());
    const auto storedBrief = [&]() -> std::string {
        auto drafts = ws::latestDrafts(song, "main");
        return drafts.ok() ? drafts.value().get(composer::kBriefDraftKey).value_or("") : "unreadable";
    };
    const std::string briefBefore = storedBrief();
    ai::ScriptedModelProvider p("scripted-planner", ai::claudeCapabilities(),
                                {failure(ai::FailureKind::RateLimited, "provider.rate_limited", 429), reply(mglText), reply(mglText)});
    const PlanProviderLabel who = labelOf(p, "scripted-model");
    SongSessionPlanner planner(song, ids, StepClock{});
    auto ask = planner.begin(composer::planDraftFromBrief(brief), ticket.value().hash, who);
    HOLDS(ask.ok());
    HOLDS(sendOnce(planner, p, ask.value()).ok());

    const auto retryAndSend = [&]() -> Result<PlanAsk> {
        std::string hash = ticket.value().hash;
        if (flow == Flow::EditedBrief) {  // planted: the edited brief is saved again and a new request is begun from it
            brief.prompt = "A dark song with a heavy bass.";
            auto again = composer::saveForDispatch(song, "main", brief);
            if (!again.ok()) return again.error();
            hash = again.value().hash;
        }
        auto retry = flow == Flow::EditedBrief ? planner.begin(composer::planDraftFromBrief(brief), hash, who)
                                               : planner.retryRateLimited(ask.value().attempt, composer::planDraftFromBrief(brief), who);
        if (!retry.ok()) return retry;
        if (flow == Flow::TwoSendsPerPress) (void)p.send(retry.value().request);  // planted: one press sends twice
        if (auto step = sendOnce(planner, p, retry.value()); !step.ok()) return step.error();
        return retry;
    };
    std::optional<Result<PlanAsk>> retry;
    if (flow == Flow::SendWithoutPress) retry = retryAndSend();  // planted: sent when the request fails, before any press
    HOLDS(p.calls() == 1);
    if (!retry) retry = retryAndSend();  // the one press
    HOLDS(retry->ok());
    HOLDS(p.calls() == 2);
    HOLDS(retry->value().digest == ask.value().digest);
    HOLDS(retry->value().briefHash == ticket.value().hash);
    HOLDS(!briefBefore.empty() && storedBrief() == briefBefore);
    const auto h = planner.history();
    HOLDS(h.ok() && h.value().size() == 2);
    HOLDS(h.value()[1].retryOf == ask.value().attempt);
    return {};
#undef HOLDS
}
}  // namespace

MG_TEST_MAIN(plan_retry_check) {
    const std::string mglText = validMgl();
    CHECK(!mglText.empty());
    const PlanDraft base = baseDraft();

    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "plan-retry", ids).take();
    SongSessionPlanner planner(song, ids, StepClock{});

    // 1. The first request ends rate limited: one call, provider_failed/rate_limited.
    ai::ScriptedModelProvider p("scripted-planner", ai::claudeCapabilities(),
                                {failure(ai::FailureKind::RateLimited, "provider.rate_limited", 429), reply(mglText)});
    const PlanProviderLabel who = labelOf(p, "scripted-model");
    auto ask = planner.begin(base, "brief-hash-r", who);
    CHECK(ask.ok());
    auto first = sendOnce(planner, p, ask.value());
    CHECK(first.ok() && first.value().outcome && first.value().outcome->status == LlmPlanStatus::ProviderFailed);
    CHECK(first.value().outcome->failureKind == "rate_limited");
    CHECK(p.calls() == 1);
    const std::string failedId = ask.value().attempt;
    const std::string firstDigest = ask.value().digest;

    // 2. Nothing is sent by waiting or reading: history twice, still one call.
    CHECK(planner.history().ok() && planner.history().ok());
    CHECK(p.calls() == 1);
    const auto before = payloads(store);

    // 3. Another provider label is refused, naming both; nothing recorded.
    PlanProviderLabel other = who;
    other.provider = "another-provider";
    auto wrong = planner.retryRateLimited(failedId, base, other);
    CHECK(!wrong.ok() && wrong.error().code == "orch.llmplan.retry_provider");
    CHECK(wrong.error().message.find("another-provider") != std::string::npos && wrong.error().message.find("scripted-planner") != std::string::npos);
    // A changed base gives another request: refused as changed.
    PlanDraft changed = base;
    changed.brief.prompt = "A dark song with a heavy bass.";
    auto diff = planner.retryRateLimited(failedId, changed, who);
    CHECK(!diff.ok() && diff.error().code == "orch.llmplan.retry_changed");
    CHECK(payloads(store) == before);

    // 4. The retry: recorded before return (one new request event, nothing else changed), same digest, same brief hash.
    auto retry = planner.retryRateLimited(failedId, base, who);
    CHECK(retry.ok());
    CHECK(p.calls() == 1);  // recorded, not sent
    const auto afterRecord = payloads(store);
    CHECK(afterRecord.size() == before.size() + 1);
    // events() is newest first: the one new event is the retry request, every older event is unchanged.
    for (std::size_t i = 0; i < before.size(); ++i) CHECK(afterRecord[i + 1] == before[i]);
    CHECK(afterRecord.front().rfind(std::string(kLlmPlanRequestEvent) + "|", 0) == 0);
    CHECK(afterRecord.front().find("\"retry\"") != std::string::npos);
    CHECK(afterRecord.front().find("retryOf") != std::string::npos && afterRecord.front().find(failedId) != std::string::npos);
    CHECK(retry.value().digest == firstDigest);
    CHECK(retry.value().briefHash == "brief-hash-r");
    CHECK(retry.value().attempt != failedId);

    // 5. The single press sends once; the new attempt is proposed and names the failed one; the failed one is unchanged.
    auto second = sendOnce(planner, p, retry.value());
    CHECK(second.ok() && second.value().outcome && second.value().outcome->status == LlmPlanStatus::Proposed);
    CHECK(p.calls() == 2);
    auto h = planner.history();
    CHECK(h.ok() && h.value().size() == 2);
    CHECK(h.value()[0].attempt == failedId && h.value()[0].status == LlmPlanStatus::ProviderFailed && h.value()[0].retryOf.empty());
    CHECK(h.value()[1].retryOf == failedId && h.value()[1].requests == 1);
    CHECK(h.value()[1].provenance.requestDigests.size() == 1 && h.value()[1].provenance.requestDigests[0] == firstDigest);
    // The finished retry cannot be retried again (newest attempt is not rate limited).
    auto again = planner.retryRateLimited(retry.value().attempt, base, who);
    CHECK(!again.ok() && again.error().code == "orch.llmplan.not_rate_limited");
    // The older failed attempt is no longer the newest: refused.
    auto older = planner.retryRateLimited(failedId, base, who);
    CHECK(!older.ok() && older.error().code == "orch.llmplan.not_rate_limited");

    // 6. A failure that is not a rate limit (server error) is refused.
    ai::ScriptedModelProvider q("scripted-planner", ai::claudeCapabilities(), {failure(ai::FailureKind::ServerError, "provider.server", 500)});
    auto ask2 = planner.begin(base, "brief-hash-r", who);
    CHECK(ask2.ok());
    auto out2 = sendOnce(planner, q, ask2.value());
    CHECK(out2.ok() && out2.value().outcome && out2.value().outcome->status == LlmPlanStatus::ProviderFailed);
    const auto beforeServer = payloads(store);
    auto noRetry = planner.retryRateLimited(ask2.value().attempt, base, who);
    CHECK(!noRetry.ok() && noRetry.error().code == "orch.llmplan.not_rate_limited");
    CHECK(payloads(store) == beforeServer && q.calls() == 1);

    // 7. A song that can't be written records nothing and sends nothing (read-only: part 9).
    store.failNextCommitForTest();
    ai::ScriptedModelProvider r("scripted-planner", ai::claudeCapabilities(), {failure(ai::FailureKind::RateLimited, "provider.rate_limited", 429)});
    auto ask3 = planner.begin(base, "brief-hash-r", who);
    CHECK(!ask3.ok() && r.calls() == 0);

    // 8. The song opened again: a second planner on the same song, with the brief read back from the song, retries with the same
    //    request and stores no brief. Once another brief is saved the retry is refused and nothing is recorded.
    {
        ws::MemoryWorkspaceStore store2;
        auto song2 = ws::WorkspaceService::create(store2, "plan-retry-again", ids).take();
        composer::SongBrief brief;
        brief.prompt = "A bright pop song with a clean guitar.";
        auto ticket = composer::saveForDispatch(song2, "main", brief);
        CHECK(ticket.ok());
        const auto rebuilt = [&]() {
            auto stored = composer::loadBriefDraft(song2, "main");
            return composer::planDraftFromBrief(stored.ok() && stored.value() ? *stored.value() : composer::SongBrief{});
        };
        const auto storedBrief = [&]() -> std::string {
            auto drafts = ws::latestDrafts(song2, "main");
            if (!drafts.ok()) return "unreadable";
            return drafts.value().get(composer::kBriefDraftKey).value_or("");
        };
        const std::string briefBefore = storedBrief();
        ai::ScriptedModelProvider s("scripted-planner", ai::claudeCapabilities(),
                                    {failure(ai::FailureKind::RateLimited, "provider.rate_limited", 429), reply(mglText)});
        SongSessionPlanner sent(song2, ids, StepClock{});
        auto askA = sent.begin(rebuilt(), ticket.value().hash, who);
        CHECK(askA.ok());
        CHECK(sendOnce(sent, s, askA.value()).ok() && s.calls() == 1);
        SongSessionPlanner reopened(song2, ids, StepClock{});
        CHECK(reopened.history().ok() && s.calls() == 1);  // opening sends nothing
        auto askB = reopened.retryRateLimited(askA.value().attempt, rebuilt(), who);
        CHECK(askB.ok() && askB.value().digest == askA.value().digest && askB.value().briefHash == ticket.value().hash);
        // The stand-in is rate limited again, so that the newest attempt can be retried once more.
        ai::ScriptedModelProvider busy("scripted-planner", ai::claudeCapabilities(), {failure(ai::FailureKind::RateLimited, "provider.rate_limited", 429)});
        CHECK(sendOnce(reopened, busy, askB.value()).ok() && busy.calls() == 1);
        CHECK(!briefBefore.empty() && storedBrief() == briefBefore);
        brief.prompt = "A dark song with a heavy bass.";
        CHECK(composer::saveForDispatch(song2, "main", brief).ok());
        const auto beforeChanged = payloads(store2);
        auto askC = reopened.retryRateLimited(askB.value().attempt, rebuilt(), who);
        CHECK(!askC.ok() && askC.error().code == "orch.llmplan.retry_changed");
        CHECK(payloads(store2) == beforeChanged && s.calls() + busy.calls() == 2);

        // 9. The same song opened for reading only: with the brief that was sent the retry is refused because of that, and nothing is
        //    recorded or sent. Once the song can be written again, the same retry is recorded.
        brief.prompt = "A bright pop song with a clean guitar.";
        CHECK(composer::saveForDispatch(song2, "main", brief).ok());
        const auto beforeReadOnly = payloads(store2);
        store2.setReadOnly(true);
        auto askD = reopened.retryRateLimited(askB.value().attempt, rebuilt(), who);
        CHECK(!askD.ok() && askD.error().code == "ws.service.read_only");
        CHECK(payloads(store2) == beforeReadOnly && s.calls() + busy.calls() == 2);
        store2.setReadOnly(false);
        auto askE = reopened.retryRateLimited(askB.value().attempt, rebuilt(), who);
        CHECK(askE.ok() && askE.value().digest == askA.value().digest && s.calls() + busy.calls() == 2);
    }

    // 10. The same assertions on the right flow and on three planted flows; each planted one is rejected by the assertion it breaks.
    CHECK(firstFailed(Flow::Right, mglText).empty());
    const struct { Flow flow; const char* name; const char* breaks; } planted[] = {
        {Flow::EditedBrief, "a retry begun from an edited brief", "retry->value().digest == ask.value().digest"},
        {Flow::SendWithoutPress, "a send without a press", "p.calls() == 1"},
        {Flow::TwoSendsPerPress, "two sends for one press", "p.calls() == 2"}};
    for (const auto& f : planted) {
        const std::string broken = firstFailed(f.flow, mglText);
        std::printf("planted flow, %s: %s\n", f.name, broken.empty() ? "NOT rejected" : ("rejected by " + broken).c_str());
        CHECK(broken == f.breaks);
    }

    std::printf("plan_retry_check: OK (rate limited -> one retry, same digest %s..., 2 calls in all; every refusal records nothing)\n",
                firstDigest.substr(0, 12).c_str());
    return 0;
}
