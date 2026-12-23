#pragma once
// Archive-open report (MG-2535 part 1, extends MG-490). Contract:
// specs/2535-mg-2535-extends-mg-490-audit-persistence-privacy-provider-consent-or/contracts/archive-open-report.md.
// After a portable archive or a backup is opened as a new song, says three separate things about its audited provider
// exchanges: how many lost their music (the linked result is not stored here), how many have no readable transcript
// here and why (excluded by the archive, protected and not openable here, never recorded), and which ones no candidate
// or approval followed. Only reads the store. Holds counts, reason names and sequence numbers only: no text, hashes,
// keys or paths. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/transcripts.h"

namespace mg::ws {

enum class ArchiveTranscriptPolicy { Excluded, Carried };
std::string_view archiveTranscriptPolicyName(ArchiveTranscriptPolicy p);  // excluded | carried

// Excluded when the manifest's excluded list names every table of workspaceExportExclusions(), otherwise carried.
ArchiveTranscriptPolicy archiveTranscriptPolicy(const BackupManifest& manifest);

inline constexpr std::size_t kArchiveOpenReportListed = 20;  // sequence numbers listed per statement

struct ArchiveOpenReport {
    ArchiveTranscriptPolicy policy = ArchiveTranscriptPolicy::Excluded;
    std::size_t exchanges = 0;
    std::vector<std::int64_t> musicLost;                 // linked result not stored here
    std::vector<std::int64_t> transcriptsExcluded;       // policy excluded and no transcript here
    std::vector<std::int64_t> transcriptsProtected;      // a transcript is stored but cannot be opened here
    std::vector<std::int64_t> transcriptsNeverRecorded;  // policy carried and no transcript
    std::vector<std::int64_t> noCandidateOrApproval;     // neither a candidate nor a version linked
    std::size_t candidateNoApproval = 0;                 // candidate linked, no version
    bool exchangeRecordsLeftOut = false;                 // MG-4207: the copy was made without the records of AI exchanges
    std::size_t transcriptsUnavailable() const {
        return transcriptsExcluded.size() + transcriptsProtected.size() + transcriptsNeverRecorded.size();
    }
};

// `cipher` (optional) is tried on each stored transcript; without one every stored transcript counts as not openable
// here. Errors: ws.store.*.
Result<ArchiveOpenReport> buildArchiveOpenReport(StoreReader& reader, ArchiveTranscriptPolicy policy,
                                                 TranscriptCipher* cipher = nullptr);

// MG-4207: the copy was made without the records of AI exchanges, so the report cannot speak of them.
bool exchangeRecordsLeftOut(const BackupManifest& manifest);

// Three lines, in this order: music lost, transcripts unavailable, no candidate or approval followed; a fourth when the
// records of AI exchanges were left out.
std::vector<std::string> archiveOpenReportLines(const ArchiveOpenReport& report);
// {"music_lost", "transcripts_unavailable", "no_candidate_or_approval", "transcript_policy", "exchanges"}, and
// "exchange_records": "excluded" when they were left out.
Json archiveOpenReportJson(const ArchiveOpenReport& report);

}  // namespace mg::ws
