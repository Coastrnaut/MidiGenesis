// Take history (MG-2470): see the header. Read-only; Qt-free, network-free.
#include "midigenesis/workspace/take_history.h"

#include <limits>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/retry_policy.h"

namespace mg::ws {

namespace {

struct Row {
    AttemptRecord attempt;
    std::optional<JournalEntry> entry;
};

// Stored text is shown only when it is one of the policy's own words or an actor label, so a hand-edited project cannot
// put a prompt or a path into the history.
std::string knownClass(const std::string& s) {
    for (FailureClass c : {FailureClass::Transient, FailureClass::Ambiguous, FailureClass::Paused, FailureClass::Permanent, FailureClass::Cancelled})
        if (s == failureClassName(c)) return s;
    return kTakeNotRecorded;
}
std::string knownAction(const std::string& s) {
    for (RetryAction a : {RetryAction::RetryNow, RetryAction::AskPerson, RetryAction::Pause, RetryAction::Fail, RetryAction::Stop,
                          RetryAction::Exhausted, RetryAction::BudgetRefused})
        if (s == retryActionName(a)) return s;
    return kTakeNotRecorded;
}
std::string actorLabel(const std::string& s) {
    const bool label = !s.empty() && s.size() <= 32 &&
                       s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._:-") == std::string::npos;
    return label ? s : std::string(kTakeNotRecorded);
}

// What the MG-372 policy recorded about a take.
struct Recorded {
    std::string cls = kTakeNotRecorded;
    std::string decision = kTakeNotRecorded;
    std::string retriedBy;  // the person who asked for the next take, when an event says so
};
Result<Recorded> recordedFor(StoreReader& rd, const AttemptId& id) {
    auto events = rd.eventsFor(id.str());
    if (!events.ok()) return events.error();
    Recorded r;
    for (const auto& e : events.value()) {
        const auto p = Json::parse(e.payload);
        if (!p.ok()) continue;
        const Json& j = p.value();
        if (e.kind == "attempt.retry_decision") {
            r.cls = knownClass(j["class"].asString());
            r.decision = knownAction(j["action"].asString());
        } else if (e.kind == "attempt.retry_refused") {
            r.decision = std::string(retryActionName(RetryAction::BudgetRefused));
        } else if (e.kind == "attempt.retry_explicit" || e.kind == "attempt.retry_after_pause") {
            r.retriedBy = actorLabel(j["actor"].asString());
        }
    }
    return r;
}

// Who asked for the take after `before`.
std::string askedBy(const Recorded& r, const std::optional<JournalEntry>& before) {
    if (!r.retriedBy.empty()) return r.retriedBy;
    if (before && before->resolution == Resolution::Retry && before->resolvedBy) return actorLabel(*before->resolvedBy);
    if (r.decision == retryActionName(RetryAction::RetryNow)) return "automatic";
    return kTakeNotRecorded;
}

Result<std::optional<std::int64_t>> countedFor(StoreReader& rd, const Row& row) {
    using R = Result<std::optional<std::int64_t>>;
    if (!row.entry || !row.entry->providerAttempt) return R(std::optional<std::int64_t>(countedMicros(row.attempt, row.entry)));
    auto pa = rd.providerAttempt(*row.entry->providerAttempt);  // the ledger row holds the charge (counted once)
    if (!pa.ok()) return pa.error();
    if (!pa.value()) return R(std::optional<std::int64_t>());
    return R(attemptCharge(*pa.value()).costMicros);
}

bool failed(Outcome o) { return o != Outcome::Committed && o != Outcome::NeverSent && o != Outcome::InFlight; }

}  // namespace

Result<TakeHistory> readTakeHistory(WorkspaceStore& store, const TaskId& task) {
    using R = Result<TakeHistory>;
    auto reader = store.read();
    if (!reader.ok()) return reader.error();
    StoreReader& rd = *reader.value();
    auto t = rd.task(task);
    if (!t.ok()) return t.error();
    if (!t.value()) return R::fail("ws.take_history.not_found", "no task " + task.str() + " in this song");

    auto all = rd.attemptsForSession(t.value()->session);
    if (!all.ok()) return all.error();
    std::vector<Row> rows;  // oldest first
    std::map<AttemptId, std::size_t> at;
    for (const auto& a : all.value()) {
        if (a.task != task) continue;
        auto e = rd.journalEntry(a.id);
        if (!e.ok()) return e.error();
        at.emplace(a.id, rows.size());
        rows.push_back({a, e.value()});
    }
    std::map<std::size_t, std::vector<std::size_t>> next;  // take -> the takes that retry it
    std::vector<std::vector<std::size_t>> chains;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto& of = rows[i].entry ? rows[i].entry->retryOf : std::nullopt;
        const auto before = of ? at.find(*of) : at.end();
        if (before == at.end()) chains.push_back({i});  // the first take (or its predecessor is gone: checked below)
        else next[before->second].push_back(i);
    }
    std::set<std::size_t> seen;
    for (auto& chain : chains)
        for (std::size_t k = 0; k < chain.size(); ++k) {
            seen.insert(chain[k]);
            for (std::size_t n : next[chain[k]]) chain.push_back(n);
        }
    for (std::size_t i = 0; i < rows.size(); ++i) {  // links that never reach a first take run in a circle
        if (seen.count(i)) continue;
        std::vector<std::size_t> circle;
        for (std::size_t k = i; seen.insert(k).second; k = next[k].front()) {
            circle.push_back(k);
            if (next[k].empty()) break;
        }
        chains.push_back(std::move(circle));
    }

    std::map<CandidateId, ProposalStatus> proposals;
    auto stored = rd.proposals(std::nullopt, static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()));
    if (!stored.ok()) return stored.error();
    for (const auto& p : stored.value()) proposals[p.candidate] = p.status;

    TakeHistory h;
    h.task = task;
    h.role = t.value()->role;
    if (chains.size() > kMaxTakeChains) {
        h.truncated = chains.size() - kMaxTakeChains;
        chains.resize(kMaxTakeChains);
    }
    for (const auto& chain : chains) {
        TakeChain c;
        bool damaged = chain.size() > static_cast<std::size_t>(kMaxAttemptsLimit);
        std::vector<CandidateId> candidates;
        bool candidateOnUnfinishedTake = false;
        Recorded before;
        for (std::size_t k = 0; k < chain.size(); ++k) {
            const Row& row = rows[chain[k]];
            auto candidate = rd.candidateForAttempt(row.attempt.id);
            if (!candidate.ok()) return candidate.error();
            auto recorded = recordedFor(rd, row.attempt.id);
            if (!recorded.ok()) return recorded.error();
            auto counted = countedFor(rd, row);
            if (!counted.ok()) return counted.error();
            TakeRow take;
            take.take = static_cast<int>(k) + 1;
            take.attempt = row.attempt.id;
            take.outcome = classifyOutcome(row.attempt, row.entry, candidate.value().has_value());
            if (failed(take.outcome)) {
                take.failureClass = recorded->cls;
                take.decision = recorded->decision;
            }
            take.countedMicros = counted.value();
            if (row.entry) take.retryOf = row.entry->retryOf;
            const bool follows = k > 0 && take.retryOf && *take.retryOf == rows[chain[k - 1]].attempt.id;
            damaged = damaged || (k == 0 ? take.retryOf.has_value() : !follows);  // a gone predecessor, a circle or a fork
            if (take.retryOf) take.retriedBy = k == 0 ? kTakeNotRecorded : askedBy(before, rows[chain[k - 1]].entry);
            if (candidate.value()) {
                candidates.push_back(candidate.value()->id);
                candidateOnUnfinishedTake = candidateOnUnfinishedTake || take.outcome != Outcome::Committed;
            }
            before = recorded.value();
            c.takes.push_back(std::move(take));
        }
        if (damaged) c.problem = "ws.take_history.damaged_chain";
        else if (candidates.size() > 1 || candidateOnUnfinishedTake) c.problem = "ws.take_history.inconsistent";
        else if (!candidates.empty()) {
            c.candidate = candidates.front();
            if (auto p = proposals.find(candidates.front()); p != proposals.end()) c.proposal = p->second;
        }
        h.chains.push_back(std::move(c));
    }
    return h;
}

Json takeHistoryToJson(const TakeHistory& h) {
    auto textOrNull = [](const std::string& s) { return s.empty() ? Json() : Json(s); };
    JsonArray chains;
    for (const auto& c : h.chains) {
        JsonArray takes;
        for (const auto& t : c.takes)
            takes.push_back(Json(JsonObject{{"take", Json(t.take)},
                                            {"attempt", Json(t.attempt.str())},
                                            {"outcome", Json(std::string(outcomeName(t.outcome)))},
                                            {"class", textOrNull(t.failureClass)},
                                            {"decision", textOrNull(t.decision)},
                                            {"counted_micros", t.countedMicros ? Json(*t.countedMicros) : Json()},
                                            {"retry_of", t.retryOf ? Json(t.retryOf->str()) : Json()},
                                            {"retried_by", textOrNull(t.retriedBy)}}));
        chains.push_back(Json(JsonObject{{"takes", Json(std::move(takes))},
                                         {"candidate", c.candidate ? Json(c.candidate->str()) : Json()},
                                         {"proposal", !c.candidate ? Json()
                                                      : c.proposal ? Json(std::string(proposalStatusName(*c.proposal)))
                                                                   : Json(kTakeNotRecorded)},
                                         {"problem", textOrNull(c.problem)}}));
    }
    return Json(JsonObject{{"schema", Json(kTakeHistorySchema)},
                           {"task", Json(h.task.str())},
                           {"role", Json(h.role)},
                           {"chains", Json(std::move(chains))},
                           {"truncated", Json(static_cast<std::uint64_t>(h.truncated))}});
}

Result<std::vector<TaskTakes>> tasksWithTakes(WorkspaceStore& store) {
    auto reader = store.read();
    if (!reader.ok()) return reader.error();
    StoreReader& rd = *reader.value();
    auto sessions = rd.sessions();
    if (!sessions.ok()) return sessions.error();
    std::vector<TaskTakes> out;
    for (const auto& s : sessions.value()) {
        auto attempts = rd.attemptsForSession(s.id);
        if (!attempts.ok()) return attempts.error();
        std::map<TaskId, std::size_t> count;
        for (const auto& a : attempts.value()) ++count[a.task];
        if (count.empty()) continue;
        auto tasks = rd.tasks(s.id);
        if (!tasks.ok()) return tasks.error();
        for (const auto& t : tasks.value())
            if (auto it = count.find(t.id); it != count.end()) out.push_back({t.id, t.role, it->second});
    }
    return out;
}

}  // namespace mg::ws
