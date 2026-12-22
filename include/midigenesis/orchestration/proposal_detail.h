#pragma once
// Proposal detail (MG-455). Contract: specs/455-mg-455-proposal-detail/contracts/proposal-detail.md.
// Everything the person needs to judge one stored candidate (MG-363), built only from durable records: the role (and
// its profile title), the provider profile and model label exactly as recorded, whether the result came from a scripted
// mock, the native algorithms or a provider, the base and candidate versions, the stated summary and bar-linked findings
// that came with the result (recorded separately as a candidate.rationale record; absent = "no summary was recorded"),
// every changed note (added, removed, modified with before -> after, track, bar and beat), the exact changed region
// (ticks, bars, tracks, coordinator footprint), base vs candidate symbolic metrics with unknowns kept unknown, and the
// provider audit rows linked to the result hash. The stated summary is labelled as what the result said about itself,
// never as the model's reasoning; no raw provider text or transcript is read. Recording a rationale validates and
// stores the cleaned summary (blob + event, idempotent); reading never writes. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kCandidateRationaleSchema = "mg.candidate.rationale/1";
inline constexpr const char* kCandidateRationaleEvent = "candidate.rationale";
inline constexpr const char* kRationaleHeading = "Summary supplied with the result";
inline constexpr const char* kRationaleDisclaimer =
    "This is the result's own stated summary, kept as structured output. It is not the model's internal reasoning and "
    "may not explain how the result was produced.";

enum class RationaleSource { Result, NativeEngine };
std::string_view rationaleSourceName(RationaleSource s);  // result | native_engine

struct CandidateRationale {
    std::string candidate;  // MG-363 record hash
    RationaleSource source = RationaleSource::Result;
    std::string summary;            // <= kMaxSummaryBytes, cleaned
    std::vector<Finding> findings;  // <= kMaxFindings
    bool operator==(const CandidateRationale&) const = default;
};
// Stores the summary and findings of an accepted or summarized result for a stored candidate (one blob of kind
// candidate + one candidate.rationale event, subject = the candidate's task). Idempotent for identical content; a
// different second rationale for the same candidate is refused (orch.rationale.exists). Errors: orch.rationale.text,
// cand.*, ws.service.read_only, ws.store.*.
Result<CandidateRationale> recordCandidateRationale(ws::WorkspaceService& song, ws::IdGenerator& ids, const CandidateRationale& rationale,
                                                    ws::UtcTime at);
// The rationale of a candidate, if one was recorded.
Result<std::optional<CandidateRationale>> candidateRationale(ws::WorkspaceService& song, std::string_view candidateRecordHash);

// MG-466 follow-up: the provider result ingestion path. After a validated result is stored as a candidate, records
// its stated summary and findings as the MG-455 rationale (when it has any; `source` says whether a provider result or
// the native engines produced it) and links the provider audit row of the request (when `auditSeq` is given) to the
// candidate record hash and the candidate version, so proposalDetail shows both. Domain refusals (a different
// rationale already recorded, an unknown or already linked audit row) are reported in `notes` and never undo the
// stored candidate; storage and service errors (ws.store.*, ws.service.read_only) are returned.
struct ProviderResultTrace {
    std::optional<CandidateRationale> rationale;  // recorded (or identical one already present)
    bool auditLinked = false;
    std::optional<std::int64_t> auditSeq;  // linked row
    std::vector<std::string> notes;        // refusals, one line each (codes, no model text)
};
Result<ProviderResultTrace> traceStoredResult(ws::WorkspaceService& song, ws::IdGenerator& ids, const StoredCandidate& stored,
                                              const IngestResult& result, RationaleSource source, std::optional<std::int64_t> auditSeq,
                                              ws::UtcTime at);

enum class ChangeKindOfNote { Added, Removed, Modified };
std::string_view changeKindOfNoteName(ChangeKindOfNote k);  // added | removed | modified

struct NoteChange {
    ChangeKindOfNote kind = ChangeKindOfNote::Added;
    std::optional<StableId> id;  // removed and modified
    std::string track;
    std::optional<Note> before, after;
    int bar = 1;   // 1-based bar of the onset (after for added/modified, before for removed)
    int beat = 1;  // 1-based beat in that bar
    std::string text;  // e.g. "modified Bass note 12: E2 -> F#2, bar 5 beat 1"
};

struct MetricRow {
    std::string id;
    std::optional<double> base, candidate;  // nullopt = unknown
    std::string text() const;               // "id: 0.42 -> 0.47 (+0.05)" or "id: unknown -> 0.47"
};

// MG-2516 (contract specs/2516-mg-2516-extends-mg-455-proposal-detail/contracts/summary-check.md): each finding of the
// stated summary checked against the notes that changed. Supported when a changed note (added, removed or modified,
// before or after) sounds in the finding's bar, on its track when it names one. This compares the summary with the
// notes; it does not judge the music.
struct SummaryCheck {
    std::size_t finding = 0;  // index into rationale->findings
    bool supported = true;
    std::string reason;  // "" when supported; "no note changed in bar N" | "no note changed on track T in bar N"
};

struct ProposalDetail {
    std::string candidate;
    ws::TaskId task;
    std::string role, roleTitle;
    std::string providerProfile, model;
    bool mock = false;
    std::string source;  // plain words: scripted test result (mock) | native algorithms (offline) | provider ...
    ws::RevisionId baseRevision, candidateRevision;
    std::string baseToken, candidateBranch;
    ws::UtcTime createdAt;
    bool stale = false;  // the base is no longer the head of the branch the candidate was prepared for (or main)
    bool hashesVerified = false;
    std::optional<CandidateRationale> rationale;
    std::vector<NoteChange> changes;
    bool changedRegion = false;  // false when no note changed
    Tick fromTick = 0, toTick = 0;
    int fromBar = 0, toBar = 0;
    std::vector<std::string> tracks;
    std::vector<std::string> footprint;
    bool metricsAvailable = false;
    std::vector<MetricRow> metrics;
    std::vector<std::string> audit;  // linked provider audit rows, one line each (no request text)
    // MG-471: the same linked rows as records (sequence order), so provenance badges reuse this lookup.
    std::vector<ws::ProviderAuditRecord> auditRecords;
    // MG-2516: one check per rationale finding (same order); summarySupported is false only when a summary or findings
    // were recorded and no note changed. text() marks only unsupported items, so a fully supported detail reads as before.
    std::vector<SummaryCheck> summaryChecks;
    bool summarySupported = true;
    std::size_t unsupportedFindings = 0;
    std::string text() const;        // full readable detail
};
// Errors: cand.*, ws.blob.*, ws.service.*, ws.store.*.
Result<ProposalDetail> proposalDetail(ws::WorkspaceService& song, std::string_view candidateRecordHash);

}  // namespace mg::orch
