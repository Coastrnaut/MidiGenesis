#pragma once
// MG-2470 take-history fixtures, shared by the memory-store check (backlog.r8_197.ac01, core.take_history_standalone)
// and the command line check on a real song folder (cli.ws_take_history). Requests go through the shipped MG-372 policy
// and MG-339 receipts with the scripted mock of retry_policy_scenario.h; nothing is sent anywhere.
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/workspace/take_history.h"
#include "retry_policy_scenario.h"

namespace take_scenario {

using namespace mg::ws;
namespace rs = retry_scenario;

inline RevisionEnvelope part(int top) {
    mg::Composition c;
    c.title = "Takes";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    mg::Note n;
    n.id = c.allocateId();
    n.duration = 480;
    n.pitch = top;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return envelopeFromScore(c).take();
}

struct Made {
    rs::Task task;
    std::vector<AttemptId> attempts;
    std::optional<Receipt> receipt;
    std::string error;  // empty: built as asked
};

// The result of the last take is stored as the candidate, as the caller of the policy does.
inline void receive(WorkspaceStore& store, Made& m, int top) {
    RequestJournal journal(store);
    ReceiptInput in;
    in.attempt = m.attempts.back();
    in.proposed = part(top);
    in.provenance = "{\"role\":\"bass\"}";
    in.usage = Usage{true, 10, 20, 640};
    auto r = journal.recordReceipt(in);
    if (r.ok()) m.receipt = r.value();
    else m.error = r.error().code;
}
// Dispatches a recorded retry that fails (or, without a failure, stays in flight for receive()).
inline void dispatchRetry(WorkspaceStore& store, RetryPolicy& policy, Made& m, const std::optional<rs::ai::ProviderFailure>& failure) {
    RequestJournal journal(store);
    auto sent = journal.dispatch(m.attempts.back(), [](DispatchPermit permit) { return permit.consume(); });
    if (!sent.ok()) m.error = sent.error().code;
    if (sent.ok() && failure)
        if (auto s = policy.onFailure(m.attempts.back(), *failure, Usage{}, rs::nextOf()); !s.ok()) m.error = s.error().code;
}

// One request of `takes` takes that ends in a candidate. 1: at once. 2: a server error, retried by the person. 3: two
// unsent tries retried automatically. 6: automatic retries exhausted after three, then the person retries three times.
inline Made request(WorkspaceStore& store, const std::string& role, int takes, int top) {
    Made m;
    m.task = rs::newTask(store, role);
    RequestJournal journal(store);
    RetryPolicy policy(journal);
    std::vector<rs::ai::ProviderFailure> script;
    if (takes == 2) script = {rs::http(503)};
    else script.assign(takes == 6 ? 3 : static_cast<std::size_t>(takes - 1), rs::dns());
    rs::ScriptedProvider provider(script, true);
    auto run = runWithRetryPolicy(policy, provider, rs::request(), rs::intentFor(m.task));
    if (!run.ok()) {
        m.error = run.error().code;
        return m;
    }
    m.attempts = run->attempts;
    while (static_cast<int>(m.attempts.size()) < takes && m.error.empty()) {
        auto next = policy.explicitRetry(m.attempts.back(), Actor::user(), rs::nextOf(), true);
        if (!next.ok()) {
            m.error = next.error().code;
            return m;
        }
        m.attempts.push_back(next.value());
        const bool last = static_cast<int>(m.attempts.size()) == takes;
        dispatchRetry(store, policy, m, last ? std::nullopt : std::optional<rs::ai::ProviderFailure>(rs::dns()));
    }
    if (m.error.empty()) receive(store, m, top);
    return m;
}

inline std::map<std::string, std::string> heads(WorkspaceStore& store) {
    std::map<std::string, std::string> out;
    for (const auto& b : store.read().value()->branches().value()) out[b.name] = b.head ? b.head->str() : "";
    return out;
}
inline std::size_t eventCount(WorkspaceStore& store) { return store.read().value()->events(1000000).value().size(); }

// The person accepts the candidate: the existing approval, one version with the decision in the same transaction.
inline std::string approve(WorkspaceStore& store, const Made& m, int top) {
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) return svc.error().code;
    auto head = svc->snapshot("main");
    if (!head.ok()) return head.error().code;
    ChangeRequest r{"main", head->token.str(), part(top), ChangeKind::Approval, "accept the bass"};
    r.decision = DecisionInput{DecisionKind::Approve, m.receipt->proposal, "accepted"};
    auto c = svc->commit(r, Actor::user());
    return c.ok() ? std::string() : c.error().code + ": " + c.error().message;
}

}  // namespace take_scenario
