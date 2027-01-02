// MG-3054: see recovery_report.h.
#include "midigenesis/workspace/recovery_report.h"

#include <utility>

#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace mg::ws {

Result<SongRecoveryReport> recoveryReport(WorkspaceService& service, const RecoveryScan& scan, const RecoveryReportInput& input) {
    SongRecoveryReport r;
    r.condition = scan.condition;
    r.reasons = scan.reasons;
    r.recovered = input.recovered;
    r.readOnly = service.readOnly();
    r.branchName = scan.head.branch.name;
    r.branchId = scan.head.branch.id.str();
    r.revision = scan.head.revision.id.str();
    r.sequence = scan.head.revision.sequence;
    r.savedAt = scan.head.revision.createdAt;

    // The branch and the version are read again: the scan may hold a copy that the open had in memory.
    auto newest = service.history(r.branchId, 1);
    if (!newest.ok()) return newest.error();
    if (newest->empty() || newest->front().record.id != scan.head.revision.id) {
        if (r.readOnly && !newest->empty() && newest->front().record.sequence > r.sequence) r.newerVersion = newest->front().record.sequence;
        else r.failedChecks.push_back("head_not_branch_head");
    }
    auto stored = service.snapshotAt(r.revision);
    if (!stored.ok()) return stored.error();
    const std::string readAgain = envelopeHash(stored->envelope);
    if (readAgain != stored->revision.envelopeHash || envelopeHash(scan.head.envelope) != readAgain) r.failedChecks.push_back("content_differs");

    if (scan.checkpoint && scan.checkpoint->draft) {
        auto bundle = DraftBundle::parse(*scan.checkpoint->draft);
        r.draftUnreadable = !bundle.ok();
        if (bundle.ok())
            for (const auto& [key, text] : bundle->all()) r.drafts.push_back(key);
    }
    for (const auto& t : scan.interruptedTasks) r.interruptedTasks.push_back(t.id.str());
    for (const auto& t : scan.activeTasks) r.activeTasks.push_back(t.id.str());
    r.pendingDecisions = scan.pendingDecisions.size();
    r.pendingProposals = scan.pendingProposals.size();
    r.keptEdits = input.keptEdits;
    r.unreadableSessions = scan.unreadableSessions;
    return r;
}

namespace {

std::string joined(const std::vector<std::string>& parts) {
    std::string out;
    for (const auto& p : parts) out += (out.empty() ? "" : ", ") + p;
    return out;
}

// "2 proposals wait for your review"; a list that was cut says "at least 200".
void add(std::vector<std::string>& to, std::size_t n, const char* one, const char* many, bool canBeCut = false) {
    if (n == 0) return;
    to.push_back((canBeCut && n >= kRecoveryListLimit ? "at least " : "") + std::to_string(n) + " " + (n == 1 ? one : many));
}

}  // namespace

std::string recoveryReportText(const SongRecoveryReport& r) {
    std::string out = std::string(r.recovered ? "Recovered" : "Opened") + " version " + std::to_string(r.sequence) + " of '" + r.branchName +
                      "', saved " + formatUtc(r.savedAt) + ". ";
    if (r.matches() && r.newerVersion)
        out += "It was read back and equals what was saved. A newer version was stored since (version " + std::to_string(*r.newerVersion) + ").";
    else if (r.matches())
        out += "It was read back and equals the last saved version.";
    for (const auto& check : r.failedChecks)
        out += check == "content_differs" ? "It differs from what was saved under that number. " : "It is not the last saved version of this branch. ";
    if (!r.matches()) out.pop_back();
    out += " Changes made after this version and not saved are not in it.";

    std::vector<std::string> kept;
    if (!r.drafts.empty()) {
        add(kept, r.drafts.size(), "draft", "drafts");
        kept.back() += " (" + joined(r.drafts) + ")";
    }
    if (r.draftUnreadable) kept.push_back("a draft that can't be read");
    add(kept, r.interruptedTasks.size(), "interrupted task", "interrupted tasks");
    add(kept, r.activeTasks.size(), "task still marked as running", "tasks still marked as running");
    add(kept, r.pendingDecisions, "request that needs your decision", "requests that need your decision", true);
    add(kept, r.pendingProposals, "proposal waiting for your review", "proposals waiting for your review", true);
    for (const auto& names : r.keptEdits) kept.push_back("edits that were not saved (" + names + ")");
    add(kept, r.unreadableSessions.size(), "session that can't be read", "sessions that can't be read");
    if (!kept.empty()) out += " Kept beside the song: " + joined(kept) + ".";
    return out;
}

Json recoveryReportJson(const SongRecoveryReport& r) {
    const auto list = [](const std::vector<std::string>& v) {
        Json a = Json::array();
        for (const auto& s : v) a.push(Json(s));
        return a;
    };
    const auto count = [](std::size_t n) {
        Json c = Json::object();
        c["count"] = Json(static_cast<std::int64_t>(n));
        c["at_least"] = Json(n >= kRecoveryListLimit);
        return c;
    };
    Json j = Json::object();
    j["schema"] = Json("mg.ws.recovery_report/1");
    j["condition"] = Json(std::string(sessionConditionName(r.condition)));
    j["reasons"] = list(r.reasons);
    j["recovered"] = Json(r.recovered);
    j["read_only"] = Json(r.readOnly);
    j["branch"] = Json(r.branchName);
    j["branch_id"] = Json(r.branchId);
    j["revision"] = Json(r.revision);
    j["sequence"] = Json(static_cast<std::int64_t>(r.sequence));
    j["saved_at"] = Json(formatUtc(r.savedAt));
    j["matches"] = Json(r.matches());
    j["failed_checks"] = list(r.failedChecks);
    j["newer_version"] = r.newerVersion ? Json(static_cast<std::int64_t>(*r.newerVersion)) : Json();
    Json kept = Json::object();
    kept["drafts"] = list(r.drafts);
    kept["draft_unreadable"] = Json(r.draftUnreadable);
    kept["interrupted_tasks"] = list(r.interruptedTasks);
    kept["active_tasks"] = list(r.activeTasks);
    kept["pending_decisions"] = count(r.pendingDecisions);
    kept["pending_proposals"] = count(r.pendingProposals);
    kept["unsaved_edits"] = list(r.keptEdits);
    kept["unreadable_sessions"] = list(r.unreadableSessions);
    j["kept_beside_the_song"] = std::move(kept);
    return j;
}

Status checkRecoveryReport(const SongRecoveryReport& report, WorkspaceService& service, const RecoveryScan& scan) {
    auto now = recoveryReport(service, scan);
    if (!now.ok()) return now.error();
    if (now->branchId != report.branchId || now->revision != report.revision || now->sequence != report.sequence ||
        now->failedChecks != report.failedChecks || now->newerVersion != report.newerVersion)
        return Status::fail("ws.recovery_report.mismatch", "the report does not say what the stored song says");
    return okStatus();
}

}  // namespace mg::ws
