#pragma once
// MG-356: the persistence fingerprint compared before a crash (what the process had acknowledged) and after restart or an
// archive round trip. It holds the canonical state a person relies on: every branch head, the main head's revision id
// and token, the undo/redo state, every session (status, brief), every task (status), every attempt (dispatch state),
// every proposal (status), the decision count and the stored role candidates of every task (record hashes). Events are
// left out on purpose: opening a store may append a durability event and an import appends restore events. Test-only;
// Qt-free (used by the child process and the Qt test alike).
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

namespace mg::test {

inline Result<Json> persistenceFingerprint(ws::WorkspaceStore& store) {
    using R = Result<Json>;
    auto svc = ws::WorkspaceService::open(store);
    if (!svc.ok()) return svc.error();
    Json j = Json::object();
    auto branches = svc->branches();
    if (!branches.ok()) return branches.error();
    Json heads = Json::object();
    for (const auto& b : branches.value()) heads[b.name] = Json(b.head ? b.head->str() : std::string());
    j["heads"] = heads;
    auto main = svc->snapshot("main");
    if (!main.ok()) return main.error();
    j["mainRevision"] = Json(main->revision.id.str());
    j["mainToken"] = Json(main->token.str());
    auto undo = svc->undoState("main");
    if (!undo.ok()) return undo.error();
    j["undoDepth"] = Json(static_cast<std::uint64_t>(undo->undoDepth));
    j["redoDepth"] = Json(static_cast<std::uint64_t>(undo->redoDepth));
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto sessions = rd.value()->sessions();
    if (!sessions.ok()) return sessions.error();
    Json ss = Json::array();
    Json ts = Json::array();
    Json as = Json::array();
    std::vector<ws::TaskId> taskIds;
    for (const auto& s : sessions.value()) {
        Json o = Json::object();
        o["id"] = Json(s.id.str());
        o["status"] = Json(std::string(ws::sessionStatusName(s.status)));
        o["brief"] = Json(s.briefHash.value_or(""));
        ss.push(o);
        auto tasks = rd.value()->tasks(s.id);
        if (!tasks.ok()) return tasks.error();
        for (const auto& t : tasks.value()) {
            Json to = Json::object();
            to["id"] = Json(t.id.str());
            to["status"] = Json(std::string(ws::taskStatusName(t.status)));
            ts.push(to);
            taskIds.push_back(t.id);
        }
        auto attempts = rd.value()->attemptsForSession(s.id);
        if (!attempts.ok()) return attempts.error();
        for (const auto& a : attempts.value()) {
            Json ao = Json::object();
            ao["id"] = Json(a.id.str());
            ao["state"] = Json(std::string(ws::dispatchStateName(a.state)));
            as.push(ao);
        }
    }
    j["sessions"] = ss;
    j["tasks"] = ts;
    j["attempts"] = as;
    auto proposals = rd.value()->proposals(std::nullopt, 100000);
    if (!proposals.ok()) return proposals.error();
    Json ps = Json::array();
    for (const auto& p : proposals.value()) {
        Json o = Json::object();
        o["id"] = Json(p.id.str());
        o["status"] = Json(std::string(ws::proposalStatusName(p.status)));
        ps.push(o);
    }
    j["proposals"] = ps;
    auto decisions = rd.value()->decisions(100000);
    if (!decisions.ok()) return decisions.error();
    j["decisions"] = Json(static_cast<std::uint64_t>(decisions->size()));
    rd.value().reset();
    Json cs = Json::array();
    for (const auto& t : taskIds) {
        auto list = orch::listCandidates(svc.value(), t);
        if (!list.ok()) return list.error();
        for (const auto& c : list.value()) cs.push(Json(c.recordHash));
    }
    j["candidates"] = cs;
    return R(std::move(j));
}

// MG-2462: what waits for the person or for the program, without ids and times, so that two runs of one song's life can be
// compared: "proposal <role> <scope> pending", "request <role> <scope> <outcome>: <choices>", "task <role> <scope> <status>"
// (every task), each group in the store's order.
inline Result<std::vector<std::string>> pendingQueues(ws::WorkspaceStore& store) {
    std::vector<std::string> out;
    const auto name = [](const ws::TaskRecord& t) { return t.role + " " + t.scope + " "; };
    auto decisions = ws::RequestJournal(store).pendingDecisions(1000);
    if (!decisions.ok()) return decisions.error();
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto waiting = rd.value()->proposals(ws::ProposalStatus::Pending, 1000);
    if (!waiting.ok()) return waiting.error();
    for (const auto& p : waiting.value()) {
        auto c = rd.value()->candidate(p.candidate);
        if (!c.ok()) return c.error();
        if (!c.value()) return Error{"test.queue", "a proposal names a candidate that is not stored"};
        auto t = rd.value()->task(c.value()->task);
        if (!t.ok()) return t.error();
        if (!t.value()) return Error{"test.queue", "a candidate names a task that is not stored"};
        out.push_back("proposal " + name(*t.value()) + std::string(ws::proposalStatusName(p.status)));
    }
    for (const auto& d : decisions.value()) {
        auto t = rd.value()->task(d.attempt.task);
        if (!t.ok()) return t.error();
        if (!t.value()) return Error{"test.queue", "a request names a task that is not stored"};
        std::string line = "request " + name(*t.value()) + std::string(ws::outcomeName(d.outcome)) + ":";
        for (const auto choice : d.choices) line += " " + std::string(ws::resolutionName(choice));
        out.push_back(line);
    }
    auto sessions = rd.value()->sessions();
    if (!sessions.ok()) return sessions.error();
    for (const auto& s : sessions.value()) {
        auto tasks = rd.value()->tasks(s.id);
        if (!tasks.ok()) return tasks.error();
        for (const auto& t : tasks.value()) out.push_back("task " + name(t) + std::string(ws::taskStatusName(t.status)));
    }
    return out;
}

}  // namespace mg::test
