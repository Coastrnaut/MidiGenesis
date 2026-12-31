// MG-3020: every window outcome of a full-song record says whether the window was accepted, attempted or never attempted,
// why a never-attempted window was not sent, and which recorded response an accepted or attempted provider window came
// from; the batch summary counts the three states per cell and says "not_recorded" for records written before them.
//   states   seven planted windows (accepted after one repair, refused twice, provider failure after sending, never sent
//            for the budget, never sent for the time stop, uncertain, offline), a sent request whose repair the budget
//            refused, and planted request records;
//   planted  an oracle over the outcomes rejects a never-sent window read as attempted and an accepted window without its
//            response, and accepts the real outcomes;
//   summary  planted cell folders: one with the states, one from before them, one of a run that ended with an error.
//   workflow a compose whose first request is declined: that window was attempted, every other one never was, and each is
//            named as the AI service's part, not as one of the offline engine.
// Offline, a planted provider that sends nothing. Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/orchestration/fullsong_records.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;
namespace fs = std::filesystem;

namespace {

WindowReport window(const std::string& key, bool provider, JobOutcome outcome) {
    WindowReport w;
    w.window.key = key;
    w.window.track = key.substr(0, key.find('@'));
    w.provider = provider;
    w.outcome = outcome;
    return w;
}

WindowAttempt attempt(const std::string& text, bool passed, ai::FailureKind kind = ai::FailureKind::None, const std::string& code = "") {
    WindowAttempt a;
    a.text = text;
    a.passed = passed;
    a.failureKind = kind;
    a.failureCode = code;
    return a;
}

RequestRecord request(const std::string& window, const std::string& id, const std::string& sha, bool ok) {
    RequestRecord r;
    r.window = window;
    r.requestId = id;
    r.textSha256 = sha;
    r.stopReason = ok ? "end_turn" : "refusal";
    r.failureCode = ok ? "" : "provider.refusal";
    r.success = ok;
    return r;
}

struct Planted {
    std::vector<WindowReport> windows;
    std::vector<RequestRecord> requests;
    TimeStop stop;
    std::map<std::string, std::string> truth;    // window -> state
    std::map<std::string, std::string> reasons;  // never-attempted window -> reason
};

Planted planted() {
    Planted p;
    auto accepted = window("Bass@1-4", true, JobOutcome::Merged);
    accepted.attempts = {attempt("{}", false), attempt("{\"add\":[]}", true)};
    auto refused = window("Keys@1-4", true, JobOutcome::Failed);
    refused.attempts = {attempt("no", false, ai::FailureKind::Refusal, "provider.refusal"), attempt("no", false, ai::FailureKind::Refusal, "provider.refusal")};
    auto failed = window("Lead@1-4", true, JobOutcome::Failed);
    failed.attempts = {attempt("", false, ai::FailureKind::ServerError, "provider.server_error")};
    auto budget = window("Pad@1-4", true, JobOutcome::BudgetExhausted);
    auto timed = window("Drums@5-8", true, JobOutcome::Failed);
    timed.errorCode = "ingest.json";  // the time stop's list alone says why
    auto uncertain = window("Strings@5-8", true, JobOutcome::Failed);
    uncertain.errorCode = "real.uncertain";
    auto offline = window("Bass@5-8", false, JobOutcome::Merged);
    // Research's case: request 1 brings a draft that fails the check, the budget refuses request 2 of the same attempt.
    auto refusedRepair = window("Choir@1-4", true, JobOutcome::BudgetExhausted);
    refusedRepair.errorCode = kSharedBudgetExhausted;
    refusedRepair.attempts = {attempt("", false, ai::FailureKind::LimitExceeded, kSharedBudgetExhausted)};
    refusedRepair.attempts.back().beforeSending = true;
    p.windows = {accepted, refused, failed, budget, timed, uncertain, offline, refusedRepair};
    p.requests = {request("Bass@1-4", "req_1", "aa", false), request("Keys@1-4", "req_2", "bb", false), request("Bass@1-4", "req_3", "cc", true),
                  request("Keys@1-4", "req_4", "dd", false), request("Choir@1-4", "req_5", "ee", true)};
    p.requests[0].textSha256 = sha256Hex("{}");
    p.requests[2].textSha256 = sha256Hex("{\"add\":[]}");
    RemainingWindow rw;
    rw.key = "Drums@5-8";
    rw.track = "Drums";
    rw.section = 1;
    rw.fromBar = 5;
    rw.toBar = 8;
    p.stop.message = "the time limit was reached";
    p.stop.remaining = {rw};
    p.truth = {{"Bass@1-4", "accepted"},         {"Keys@1-4", "attempted"},  {"Lead@1-4", "attempted"}, {"Pad@1-4", "never_attempted"},
               {"Drums@5-8", "never_attempted"}, {"Strings@5-8", "attempted"}, {"Bass@5-8", "accepted"},
               {"Choir@1-4", "attempted"}};
    p.reasons = {{"Pad@1-4", "budget"}, {"Drums@5-8", "time_stop"}};
    return p;
}

const Json* entry(const Json& outcomes, const std::string& key) {
    for (const auto& e : outcomes.asArray())
        if (e["window"].asString() == key) return &e;
    return nullptr;
}

// The oracle: each state matches the truth, never-attempted entries carry their reason and no response, accepted and
// attempted provider entries carry a provider response, offline entries say so.
bool statesHold(const Json& outcomes, const Planted& p) {
    for (const auto& [key, state] : p.truth) {
        const Json* e = entry(outcomes, key);
        if (!e || (*e)["attempt_state"].asString() != state) return false;
        const bool provider = (*e)["route"].asString() == "provider";
        if (state == "never_attempted") {
            const auto r = p.reasons.find(key);
            if (r == p.reasons.end() || (*e)["not_sent_reason"].asString() != r->second || e->contains("source_response")) return false;
            continue;
        }
        if (e->contains("not_sent_reason") || !e->contains("source_response")) return false;
        if ((*e)["source_response"]["source"].asString() != (provider ? "provider" : "offline_engine")) return false;
    }
    return true;
}

int states() {
    const Planted p = planted();
    const Json out = windowOutcomesJson(p.windows, p.requests, &p.stop);
    CHECK(out.asArray().size() == p.windows.size());
    CHECK(statesHold(out, p));
    // The accepted window names its last request in send order; the refused one too; a provider window without a request
    // record says so; the offline one names the engine.
    const Json& bass = *entry(out, "Bass@1-4");
    CHECK(bass["source_response"]["recorded"].asBool(false) && bass["source_response"]["request_id"].asString() == "req_3");
    CHECK(bass["source_response"]["text_sha256"].asString() == sha256Hex("{\"add\":[]}") && bass["source_response"]["stop_reason"].asString() == "end_turn");
    CHECK((*entry(out, "Keys@1-4"))["source_response"]["request_id"].asString() == "req_4");
    CHECK((*entry(out, "Choir@1-4"))["class"].asString() == "stopped_after_sending");  // a sent request never reads as not sent
    CHECK((*entry(out, "Choir@1-4"))["source_response"]["request_id"].asString() == "req_5" && !entry(out, "Choir@1-4")->contains("not_sent_reason"));
    {  // Without the request log a sent request still shows: by its answer, by a tool call, by the count of the attempt. When
       // nothing tells whether an earlier request of the attempt went out, the state is unknown, never "never attempted".
        auto w = p.windows.back();
        CHECK(windowAttemptState(w).state == WindowAttemptState::Unknown && windowClass(w) == "unknown");
        w.attempts.back().requestsSent = 0;
        CHECK(windowAttemptState(w).state == WindowAttemptState::NeverAttempted && windowAttemptState(w).notSentReason == "budget");
        CHECK(windowClass(w) == "not_sent");
        w.attempts.back().requestsSent = 1;
        CHECK(windowAttemptState(w).state == WindowAttemptState::Attempted && windowClass(w) == "stopped_after_sending");
        w.attempts.back().requestsSent.reset();
        FullSongReport rep;
        rep.windows = {w};
        const auto lines = windowStateLines(rep);
        CHECK(lines.size() == 2 && lines[0] == "parts: 0 accepted, 0 attempted, 0 never attempted, 1 unknown");
        CHECK(lines[1] == "unknown: Choir, bars 1-1: it isn't recorded whether a request was sent (" + std::string(kSharedBudgetExhausted) + ")");
        Json shown = Json::object();
        addComposeStop(shown, rep);
        CHECK(shown["windows"].asArray()[0]["attempt_state"].asString() == "unknown" && shown["windows"].asArray()[0]["class"].asString() == "unknown");
        {   // a tool loop has no count: with a log that lost its line, a failure from after the start still says that it was sent
            const std::vector<RequestRecord> emptyLog;
            CHECK(windowAttemptState(w, emptyLog).state == WindowAttemptState::NeverAttempted);
            auto ran = w;
            ran.outcome = JobOutcome::Failed;
            ran.errorCode = ran.attempts.back().failureCode = "cli.model_swap";
            ran.attempts.back().beforeSending = false;
            CHECK(windowAttemptState(ran, emptyLog).state == WindowAttemptState::Attempted);
        }
        w.attempts.back().toolCalls = 1;
        CHECK(windowAttemptState(w).state == WindowAttemptState::Attempted);
        w.attempts.back().toolCalls = 0;
        w.attempts.insert(w.attempts.begin(), attempt("{}", false));
        CHECK(windowAttemptState(w).state == WindowAttemptState::Attempted);
        CHECK(windowAttemptState(w, {request("Choir@5-8", "req_9", "ff", true)}).state == WindowAttemptState::Attempted);
        w.attempts.erase(w.attempts.begin());  // the request of another window says nothing about this one
        CHECK(windowAttemptState(w, {request("Choir@5-8", "req_9", "ff", true)}).state == WindowAttemptState::NeverAttempted);
    }
    CHECK((*entry(out, "Keys@1-4"))["source_response"]["failure_code"].asString() == "provider.refusal");
    CHECK((*entry(out, "Lead@1-4"))["source_response"]["recorded"].asBool(true) == false);
    CHECK((*entry(out, "Bass@5-8"))["source_response"]["source"].asString() == "offline_engine");
    // The existing fields keep their values.
    CHECK(bass["status"].asString() == "complete" && bass["class"].asString() == "accepted" && bass["attempts"].asInt() == 2);
    CHECK((*entry(out, "Pad@1-4"))["class"].asString() == "not_sent" && (*entry(out, "Pad@1-4"))["status"].asString() == "missing");
    // Called with the windows only: no response is made up, and the offline engine is still named.
    const Json bare = windowOutcomesJson(p.windows);
    for (const auto& e : bare.asArray()) {
        const std::string state = e["attempt_state"].asString();
        CHECK(e.contains("source_response") == (state != "never_attempted" && state != "unknown"));
        CHECK((state == "unknown") == (e["window"].asString() == "Choir@1-4"));
        if (e.contains("source_response"))
            CHECK(e["source_response"]["source"].asString() == "offline_engine" || !e["source_response"]["recorded"].asBool(true));
    }
    CHECK((*entry(bare, "Bass@5-8"))["source_response"]["source"].asString() == "offline_engine");
    CHECK((*entry(bare, "Drums@5-8"))["attempt_state"].asString() == "never_attempted");
    CHECK((*entry(bare, "Drums@5-8"))["not_sent_reason"].asString() == "before_sending");  // no time stop given
    // The reasons in their order: a cancel, a halt, and before sending.
    auto cancelled = window("Keys@5-8", true, JobOutcome::Cancelled);
    CHECK(windowAttemptState(cancelled).notSentReason == "cancel");
    auto halted = window("Keys@9-12", true, JobOutcome::Failed);
    // Every stop of a real run that is refused before sending, and a window whose turn never came (no code).
    for (const char* code : {"real.halted", "real.song_cap", "real.other_model", "real.record_write", "real.spend_lock", "real.prompt_over_price_limit",
                             "real.paused", "budget.over_share", "budget.over_combined", "budget.credit_gate", "budget.over_allowance",
                             "budget.clock_unavailable", ""}) {
        halted.errorCode = code;
        CHECK(windowAttemptState(halted).state == WindowAttemptState::NeverAttempted && windowAttemptState(halted).notSentReason == "halt");
    }
    auto stopped = window("Keys@9-12", true, JobOutcome::Cancelled);  // the AI service declined another window: no cancel
    stopped.errorCode = kSongStoppedCode;
    stopped.attempts = {attempt("", false, ai::FailureKind::Cancelled, kSongStoppedCode)};
    stopped.attempts.back().requestsSent = 0;
    CHECK(windowAttemptState(stopped).state == WindowAttemptState::NeverAttempted && windowAttemptState(stopped).notSentReason == "halt");
    auto late = window("Keys@9-12", true, JobOutcome::BudgetExhausted);
    late.errorCode = "orch.parallel.budget_time";
    CHECK(windowAttemptState(late).notSentReason == "time_stop");
    auto local = window("Keys@13-16", true, JobOutcome::Failed);
    local.attempts = {attempt("", false, ai::FailureKind::CredentialMissing, "provider.credential")};
    local.attempts.back().beforeSending = true;
    local.attempts.back().requestsSent = 0;
    CHECK(windowAttemptState(local).state == WindowAttemptState::NeverAttempted && windowAttemptState(local).notSentReason == "before_sending");
    CHECK(windowAttemptStateName(WindowAttemptState::NeverAttempted) == "never_attempted");
    std::printf("window_state_check: OK states\n");
    return 0;
}

int plantedMode() {
    const Planted p = planted();
    const Json out = windowOutcomesJson(p.windows, p.requests, &p.stop);
    CHECK(statesHold(out, p));
    Json unsentAttempted = out;
    for (auto& e : unsentAttempted.mutArray())
        if (e["window"].asString() == "Pad@1-4") e["attempt_state"] = "attempted";
    CHECK(!statesHold(unsentAttempted, p));
    Json noResponse = out;
    for (auto& e : noResponse.mutArray())
        if (e["window"].asString() == "Bass@1-4") e.mutObject().erase("source_response");
    CHECK(!statesHold(noResponse, p));
    std::printf("window_state_check: planted outcomes rejected 2 of 2\n");
    std::printf("window_state_check: OK planted\n");
    return 0;
}

// Declines every request, as an AI service does.
class Declining : public ai::ModelProvider {
public:
    std::string name() const override { return "declining-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return {}; }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Refusal, "provider.refusal", "declined"));
    }
};

// Answers the first request with a draft that no check accepts; the shared budget refuses the next one.
class Unusable final : public Declining {
public:
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ai::StructuredResponse r;
        r.ok = r.isMock = true;
        r.text = "not a draft";
        return r;
    }
};

// The workflow itself counts what left, so its report needs no request log: a part whose second request the budget refused was
// attempted, and the parts after it, whose first request was refused, never were.
int counted() {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "counted").take();
    FullSongOptions o;
    o.variant = WorkflowVariant::PlanFeedback;
    o.workers = 1;
    o.critiqueRounds = 0;
    o.maxRepairs = 0;
    o.budget.maxCalls = 1;
    o.providers = [] { return std::make_unique<Unusable>(); };
    const auto r = runFullSongWorkflow(svc, o);
    CHECK(r.ok());
    Json shown = Json::object();
    addComposeStop(shown, r.value());
    std::size_t after = 0, never = 0;
    for (const auto& e : shown["windows"].asArray()) {
        const std::string state = e["attempt_state"].asString(), cls = e["class"].asString();
        if (state == "attempted") {
            CHECK(cls != "not_sent" && cls != "unknown");
            ++after;
        } else {
            CHECK(state == "never_attempted" && cls == "not_sent" && e["not_sent_reason"].asString() == "budget");
            ++never;
        }
    }
    CHECK(after == 1 && never + 1 == r.value().windows.size());
    std::printf("window_state_check: OK counted\n");
    return 0;
}

int workflow() {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "declined").take();
    FullSongOptions o;
    o.variant = WorkflowVariant::PlanOnly;
    o.workers = 1;
    o.critiqueRounds = 0;
    o.providers = [] { return std::make_unique<Declining>(); };
    const auto rep = runFullSongWorkflow(svc, o);
    CHECK(rep.ok() && rep.value().stop);
    const Json out = windowOutcomesJson(rep.value().windows);
    std::size_t attempted = 0, never = 0;
    for (const auto& e : out.asArray()) {
        CHECK(e["route"].asString() == "provider");
        if (e["attempt_state"].asString() == "attempted") {
            ++attempted;
            CHECK(e["window"].asString() == rep.value().stop->key);
            continue;
        }
        CHECK(e["attempt_state"].asString() == "never_attempted" && e["not_sent_reason"].asString() == "halt");
        CHECK(e["class"].asString() == "not_sent");
        ++never;
    }
    CHECK(attempted == 1 && never + 1 == rep.value().windows.size() && never > 0);
    std::printf("window_state_check: OK workflow\n");
    return 0;
}

// What a person reads of an offline compose that its time limit stops: the parts that never had their turn are never
// attempted, in the list and in the lines, and both agree with the time stop's own list.
int shown() {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "shown").take();
    FullSongOptions o;
    o.variant = WorkflowVariant::Offline;
    o.workers = 1;
    o.critiqueRounds = 0;
    o.budget.maxWallMs = 4;
    auto ticks = std::make_shared<std::int64_t>(0);
    o.clock = [ticks] { return ++*ticks; };  // one millisecond per look
    const auto r = runFullSongWorkflow(svc, o);
    CHECK(r.ok() && r.value().timeStop && !r.value().timeStop->remaining.empty());
    const FullSongReport& rep = r.value();
    std::set<std::string> left;
    for (const auto& p : rep.timeStop->remaining) left.insert(p.key);
    const Json list = windowOutcomesJson(rep.windows, {}, &*rep.timeStop);
    std::size_t accepted = 0, never = 0, nothing = 0;
    for (const auto& e : list.asArray()) {
        const std::string state = e["attempt_state"].asString();
        const bool stopped = left.count(e["window"].asString()) > 0;
        CHECK((state == "never_attempted") == stopped);
        if (stopped) CHECK(e["not_sent_reason"].asString() == "time_stop" && !e.contains("source_response"));
        else CHECK(e["source_response"]["source"].asString() == "offline_engine");
        if (e.contains("nothing_planned")) ++nothing;
        else if (state == "accepted") ++accepted;
        never += stopped ? 1 : 0;
    }
    CHECK(accepted > 0 && never == left.size());
    const auto lines = windowStateLines(rep);
    std::printf("%s\n%s\n", lines.front().c_str(), lines.back().c_str());
    CHECK(lines.front() == "parts: " + std::to_string(accepted) + " accepted, 0 attempted, " + std::to_string(never) + " never attempted" +
                               (nothing ? ", " + std::to_string(nothing) + " with nothing to write" : ""));
    CHECK(lines.size() == never + 1);
    for (std::size_t i = 1; i < lines.size(); ++i)
        CHECK(lines[i].rfind("never attempted: ", 0) == 0 && lines[i].find(": the time limit was reached") != std::string::npos);
    std::printf("window_state_check: OK shown\n");
    return 0;
}

bool writeCell(const fs::path& dir, const Json& outcomes) {
    fs::create_directories(dir);
    Json r = Json::object();
    Json g = Json::object();
    g["status"] = "completed";
    r["generation"] = g;
    Json fin = Json::object();
    fin["song_kept"] = true;
    r["final"] = fin;
    r["window_outcomes"] = outcomes;
    std::ofstream f(dir / "result.json", std::ios::binary);
    f << r.dump();
    return bool(f);
}

int summary() {
    const Planted p = planted();
    const fs::path root = fs::temp_directory_path() / ("mg3020_" + std::to_string(std::random_device{}()));
    const Json withStates = windowOutcomesJson(p.windows, p.requests, &p.stop);
    Json old = withStates;
    for (auto& e : old.mutArray()) {
        e.mutObject().erase("attempt_state");
        e.mutObject().erase("not_sent_reason");
        e.mutObject().erase("source_response");
    }
    CHECK(writeCell(root / "new", withStates) && writeCell(root / "old", old) && writeCell(root / "error", Json::array()));
    const Json s = fullsongSummary({{"new", "api", root / "new"}, {"old", "api", root / "old"}, {"error", "api", root / "error"}}, std::nullopt);
    const Json* rowNew = nullptr;
    const Json* rowOld = nullptr;
    const Json* rowError = nullptr;
    for (const auto& r : s["cells"].asArray()) (r["cell"].asString() == "new" ? rowNew : r["cell"].asString() == "old" ? rowOld : rowError) = &r;
    std::error_code ec;
    fs::remove_all(root, ec);
    CHECK(rowNew && rowOld && rowError);
    CHECK((*rowError)["attempt_states"].asString() == "not_recorded");  // no zeros: something may have been sent
    const Json& st = (*rowNew)["attempt_states"];
    CHECK(st["accepted"].asInt() == 2 && st["attempted"].asInt() == 4 && st["never_attempted"].asInt() == 2);
    CHECK(st["accepted"].asInt() + st["attempted"].asInt() + st["never_attempted"].asInt() == static_cast<std::int64_t>(p.windows.size()));
    CHECK((*rowNew)["windows"]["complete"].asInt() == 2 && (*rowNew)["windows"]["missing"].asInt() == 6);
    CHECK((*rowOld)["attempt_states"].asString() == "not_recorded");
    CHECK((*rowOld)["windows"]["complete"].asInt() == 2 && (*rowOld)["windows"]["missing"].asInt() == 6);
    std::printf("window_state_check: OK summary\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(window_state_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "states") return states();
    if (mode == "planted") return plantedMode();
    if (mode == "summary") return summary();
    if (mode == "workflow") return workflow();
    if (mode == "counted") return counted();
    if (mode == "shown") return shown();
    std::fprintf(stderr, "usage: window_state_check states|planted|summary|workflow|counted|shown\n");
    return 2;
}
