# Contract: distinctness key and reject-all (mg_core, namespace `mg::orch`)

## candidate_store.h additions

```cpp
enum class TrackKeying { StableId, Order };
// Canonical event lines, sorted bytewise, '\n'-joined (no trailing newline):
//   n|<track>|<channel>|<start>|<duration>|<pitch>|<velocity>   one per note
//   t|<tick>|<micros per quarter>                              one per tempo change
//   m|<bar>|<numerator>/<denominator>                          one per meter change
// <track> = stable track id (StableId) or 0-based track position (Order). With a scope: only the scope's tracks (by
// name; all when the list is empty) and, unless wholeSong, notes whose onset lies in bars fromBar..toBar (1-based,
// inclusive); tempo and meter lines always whole. Ignores names, colours, note ids, programs, controls, metadata.
std::string canonicalEventLines(const Composition& c, const std::optional<IngestScope>& scope = std::nullopt,
                                TrackKeying keying = TrackKeying::StableId);
inline constexpr const char* kDistinctKeyPrefix = "ev1:";
std::string distinctKey(const Composition& c, const std::optional<IngestScope>& scope = std::nullopt,
                        TrackKeying keying = TrackKeying::StableId);  // "ev1:" + sha256Hex(lines)

// One write transaction: one MG-509 candidate.rejected event (schema mg.rejection/1) per selection, one commit. All or
// none. Errors: ws.service.read_only, ws.service.not_permitted, cand.reject.text, cand.reject.already (re-read inside
// the transaction), ws.store.*.
// Implement note: targets are RejectionTarget {candidate version, candidate hash, record hash}, not MG-507's
// CandidateSelection, because candidate_branch.h includes candidate_store.h (no include cycle).
struct RejectionTarget { ws::RevisionId candidate; std::string candidateHash; std::string recordHash; };
Status rejectCandidatesAtomically(ws::WorkspaceService& service, ws::IdGenerator& ids,
                                  const std::vector<RejectionTarget>& targets, const std::string& rationale,
                                  const ws::Actor& caller, ws::UtcTime at);
```

## variant_jobs.h additions

```cpp
struct VariantResult { ...; std::optional<std::string> distinctKey; std::optional<int> distinctAs; };
struct DistinctGroup { std::string key; std::vector<int> members; };
struct VariantJobView { ...; std::vector<DistinctGroup> distinctGroups() const; int distinctCount() const; int unknownKeys() const; };

struct RejectAllSkip { std::string candidate; std::string reason; };  // approved | revise | rejected | already_rejected
struct RejectAllResult { std::vector<std::string> rejected; std::vector<RejectAllSkip> skipped; bool nothingToReject() const; };
// The person's reject-all: the undecided (undecided or stale, not rejected) candidates of `job` (when given) or of the
// task, rejected in one transaction. Never writes a version, branch, name, lock or head. Errors as
// rejectCandidatesAtomically, orch.variant.unknown_job, ws.store.*.
Result<RejectAllResult> VariantJobService::rejectAll(const ws::TaskId& task, const std::optional<ws::EventId>& job,
                                                     const std::string& rationale, const ws::Actor& caller);

// MG-1073 input (added before implement, 2026-12-10): the factual difference of one stored variant against its base,
// from stored data only: counts from the record's evaluation (added, removed, modified) and the first and last bar
// (1-based) touched by the stored patch (added and modified notes by their position in the candidate version, removed
// notes by their position in the base version). Errors: orch.variant.not_stored, cand.*, ws.*.
struct VariantDifference { std::size_t added = 0, removed = 0, modified = 0; int fromBar = 0, toBar = 0; };
Result<VariantDifference> VariantJobService::difference(const VariantResult& stored);
```

Rules: `finish()` sets `distinctKey` (work scope, StableId) and `distinctAs` for stored outcomes; `resultToJson` writes
`distinct` / `distinctAs` only when set; `load()` derives a missing key for the view only. `sameAs` is unchanged.

Tests: `core.variant_distinct` (AC02), `core.variant_jobs` cases `reject_all`, `reject_all_skips`,
`reject_all_commit_fails`, `preview_crash`, `reject_all_read_only` (AC04).
