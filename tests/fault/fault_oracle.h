#pragma once
// Fault-injection crash oracle (MG-558, reused by MG-559..MG-562). Test-only and Qt-free: used by the helper processes
// (what they had acknowledged before they were killed) and by the tests (what a reopened song holds).
// The crash fingerprint is the MG-356 persistence fingerprint (heads, main revision id and token, undo/redo depth,
// sessions, tasks, attempts with their dispatch state, proposals, decision count, stored candidates) plus the number of
// versions on main, the lock summary of the main head, the locked material itself, and - when a provider budget label
// and request session are given - the single accounted budget figure and the charged ledger requests.
// The violation functions return one plain sentence per broken rule (empty = the rule holds), so a sensitivity test can
// feed them a deliberately damaged outcome and require a report.
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"
#include "persistence_fingerprint.h"

namespace mg::fault {

// The canonical JSON of every locked note and every note of a locked track of `score`.
inline Json lockedMaterial(const Composition& score) {
    Json out = Json::array();
    for (const auto& t : score.tracks)
        for (const auto& n : t.notes)
            if (t.locked || n.locked) {
                Json o = Json::object();
                o["track"] = Json(t.name);
                o["id"] = Json(static_cast<std::uint64_t>(n.id));
                o["start"] = Json(static_cast<std::int64_t>(n.start));
                o["duration"] = Json(static_cast<std::int64_t>(n.duration));
                o["pitch"] = Json(static_cast<std::int64_t>(n.pitch));
                out.push(o);
            }
    return out;
}

// `session`/`label` empty: no budget fields.
inline Result<Json> crashFingerprint(ws::WorkspaceStore& store, const std::string& session = {}, const std::string& label = {}) {
    auto p = test::persistenceFingerprint(store);
    if (!p.ok()) return p.error();
    Json j = Json::object();
    j["persistence"] = p.value();
    auto svc = ws::WorkspaceService::open(store);
    if (!svc.ok()) return svc.error();
    auto history = svc->history("main", ws::kMaxHistoryLimit);
    if (!history.ok()) return history.error();
    j["versions"] = Json(static_cast<std::uint64_t>(history->size()));
    auto head = svc->snapshot("main");
    if (!head.ok()) return head.error();
    j["locks"] = orch::lockSummaryToJson(head->envelope.locks);
    j["lockedMaterial"] = lockedMaterial(head->envelope.score);
    j["envelopeHash"] = Json(head->revision.envelopeHash);
    j["scoreHash"] = Json(sha256Hex(toJson(head->envelope.score).dump()));  // compare with a score the helper computed
    if (!session.empty() && !label.empty()) {
        auto sid = ws::SessionId::parse(session);
        if (!sid.ok()) return sid.error();
        ws::RequestJournal journal(store);
        auto accounted = journal.accountedMicros(sid.value(), label);
        if (!accounted.ok()) return accounted.error();
        j["accountedMicros"] = Json(accounted.value());
        auto usage = ws::ProviderBudgetLedger(store).usage(label);
        if (!usage.ok()) return usage.error();
        j["ledgerRequests"] = Json(usage->requests);
    }
    return j;
}

// Canonical state: everything except the budget figures must be identical (nothing lost, nothing duplicated, locks and
// revision intact). `recoveryMayChange` names persistence fields that a documented recovery rule is allowed to move
// (e.g. "attempts" and "tasks" when dispatched attempts become uncertain); the caller checks their new values itself.
inline std::vector<std::string> canonicalViolations(const Json& acknowledged, const Json& reopened,
                                                    const std::vector<std::string>& recoveryMayChange = {}) {
    std::vector<std::string> v;
    const auto& a = acknowledged["persistence"];
    const auto& b = reopened["persistence"];
    for (const char* k : {"heads", "mainRevision", "mainToken", "undoDepth", "redoDepth", "sessions", "tasks", "attempts", "proposals",
                          "decisions", "candidates"}) {
        if (std::find(recoveryMayChange.begin(), recoveryMayChange.end(), k) != recoveryMayChange.end()) continue;
        if (a[k].dump() != b[k].dump()) v.push_back(std::string("canonical state changed: ") + k);
    }
    if (acknowledged["versions"].dump() != reopened["versions"].dump()) v.push_back("number of versions changed (lost or duplicated version)");
    if (acknowledged["locks"].dump() != reopened["locks"].dump()) v.push_back("lock summary changed");
    if (acknowledged["lockedMaterial"].dump() != reopened["lockedMaterial"].dump()) v.push_back("locked material changed");
    if (acknowledged["envelopeHash"].dump() != reopened["envelopeHash"].dump()) v.push_back("main head content changed");
    return v;
}

// The accounted budget figure must stay exactly as acknowledged: lower = an assumed refund, higher = an extra charge.
inline std::vector<std::string> budgetViolations(const Json& acknowledged, const Json& reopened) {
    std::vector<std::string> v;
    if (!acknowledged["accountedMicros"].isNumber() || !reopened["accountedMicros"].isNumber()) {
        v.push_back("budget figure missing");
        return v;
    }
    const auto a = acknowledged["accountedMicros"].asInt(), b = reopened["accountedMicros"].asInt();
    if (b < a) v.push_back("accounted budget decreased: a refund was assumed");
    if (b > a) v.push_back("accounted budget increased: something was charged again");
    if (acknowledged["ledgerRequests"].dump() != reopened["ledgerRequests"].dump()) v.push_back("charged request count changed");
    return v;
}

inline std::vector<std::string> transportViolations(int attemptsBefore, int attemptsAfter) {
    std::vector<std::string> v;
    if (attemptsAfter != attemptsBefore)
        v.push_back("transport attempts changed from " + std::to_string(attemptsBefore) + " to " + std::to_string(attemptsAfter) +
                    ": a request was sent without the person");
    return v;
}

}  // namespace mg::fault
