#pragma once
// MG-3054: what the person has after opening a song again: which version, whether it is the last saved one, and what is kept beside it.
// Contract: specs/3054-mg-3054-cap-workspace-locks-workspace-recovery-report-eng/contracts/recovery-report.md. The report is computed from
// a recovery scan (startup_recovery.h) and the store. It reads the version again, so damage after the scan is an error and
// never a "matches". It writes, sends, resumes and deletes nothing. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/startup_recovery.h"

namespace mg::ws {

struct RecoveryReportInput {
    bool recovered = false;              // the person used Recover (recoverSession)
    std::vector<std::string> keptEdits;  // names of edits that were not saved and are kept (keptEditNames, MG-4370), one per file
};

struct SongRecoveryReport {
    SessionCondition condition = SessionCondition::Clean;
    std::vector<std::string> reasons;  // of the scan
    bool recovered = false, readOnly = false;
    std::string branchName, branchId;
    std::string revision;        // the version the song resumes from
    std::uint64_t sequence = 0;  // its number
    UtcTime savedAt;
    // "head_not_branch_head", "content_differs"; in this order, only those that failed. Empty: the song equals that saved version.
    std::vector<std::string> failedChecks;
    // Read-only open: another program stored this newer version since. That is no damage and no failed check.
    std::optional<std::uint64_t> newerVersion;
    bool matches() const { return failedChecks.empty(); }

    // Kept, but not part of the song. A list that the scan cut at kRecoveryListLimit has the size kRecoveryListLimit ("at least 200").
    std::vector<std::string> drafts;  // keys only, never the text
    bool draftUnreadable = false;     // the last checkpoint holds something that is no draft bundle
    std::vector<std::string> interruptedTasks;  // ids; interrupted or uncertain
    std::vector<std::string> activeTasks;       // ids; still marked running
    std::size_t pendingDecisions = 0, pendingProposals = 0;
    std::vector<std::string> keptEdits;
    std::vector<std::string> unreadableSessions;  // error codes
};

// Errors: those of the reads (ws.service.*, ws.store.*, ws.blob.*, ws.envelope.*); then there is no report.
Result<SongRecoveryReport> recoveryReport(WorkspaceService& service, const RecoveryScan& scan, const RecoveryReportInput& input = {});
std::string recoveryReportText(const SongRecoveryReport& report);  // for the person
Json recoveryReportJson(const SongRecoveryReport& report);         // "schema": "mg.ws.recovery_report/1"
// Ok when `report` says what a new report on `scan` says about the version and its match; else ws.recovery_report.mismatch.
Status checkRecoveryReport(const SongRecoveryReport& report, WorkspaceService& service, const RecoveryScan& scan);

}  // namespace mg::ws
