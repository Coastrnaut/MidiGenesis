#pragma once
// Composer session record (MG-330). Contract: specs/330-mg-330-composer-session-bridge/contracts/session-record.md;
// decision: docs/lab/engineering/rounds/round3/adr/0001-workspace.md ownership table (composer session: candidates and decisions persisted by
// the workspace; approval is a commit request validated against the current revision).
// The durable part of a composer session, independent of any panel: start parameters, the role order and task
// statuses, and every staged proposal with its status, the revision token it was prepared against and the stored
// candidate (draft-branch revision and envelope hash, MG-329 saveCandidate). It is kept in the workspace checkpoint
// draft bundle (MG-328, key "composer.session") so it survives closing the studio; coordinator internals are not
// serialized, so after reopening, unfinished work is reported as interrupted and nothing is sent anywhere. JSON
// "mg.composer.session/1" with bounded sizes; unknown schemas and malformed records are refused, never guessed. Part of
// mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/ids.h"

namespace mg::ws {

inline constexpr const char* kSessionRecordSchema = "mg.composer.session/1";
inline constexpr const char* kSessionDraftKey = "composer.session";
// JSON "proposals" holds at most this many, those that wait for a decision first. The others follow in "more_proposals" (MG-4399), written
// only when there are more: programs before it skip that key, and refuse a record whose first list is longer. Only the size of a stored
// draft bounds the second list; a record that is too big is not written, and the write says so.
inline constexpr std::size_t kMaxSessionProposals = 64;
inline constexpr std::size_t kMaxSessionTasks = 64;
inline constexpr std::size_t kMaxSessionText = 2000;

struct SessionTask {
    std::string role;    // role profile id
    std::string status;  // queued | running | waiting_review | approved | failed | interrupted | skipped | done
    std::string reason;  // MG-3013: step_budget | not_started | answer_cut_off; empty (not written) for a finished role
};

// MG-4704: who made a proposal, kept so a reopened session announces the same author on approval. kind is offline_engine,
// provider or person (<= 64 bytes); provider and model <= 128 bytes each.
struct SessionAuthor {
    std::string kind, provider, model;
    bool mock = false;
    bool operator==(const SessionAuthor&) const = default;
};

struct SessionProposalRecord {
    std::string id;          // coordinator proposal id
    std::string role;
    std::string summary;     // <= 2000 bytes
    std::string status;      // staged | restaged | approved | rejected | withdrawn | interrupted | unavailable
    std::string baseToken;   // workspace revision token the session was prepared against
    std::optional<RevisionId> candidateRevision;
    std::string candidateHash;
    std::string candidateBranch;
    std::optional<SessionAuthor> author;  // MG-4704: absent in records saved before it (announced as before)
    bool offlineByLimit = false;  // MG-4735: its role worked offline because a limit stopped the request. JSON "offline_by_limit" only when true
};

// MG-4735: a role that went on offline because a limit stopped its request, with the limit's sentence.
struct SessionOfflineRole {
    std::string role, reason;
    std::vector<std::string> reviews;  // MG-1375: the role's reviews that went on offline, when they have names of their own
    bool otherReasons = false;         // MG-1375: another part of the role had another reason; the log has each
};

struct SessionRecord {
    std::string origin;            // brief | plan
    std::string genre;
    int durationSeconds = 0;
    std::uint64_t seed = 1;
    int maxSteps = 0;
    int providerCalls = 0;
    std::string providerMode;      // "offline" or the provider label used (never credentials)
    std::string status;            // coordinator status name at the last save, or "interrupted" after reopening
    std::string baseToken;         // document revision token at session start
    std::vector<SessionTask> tasks;
    std::vector<SessionProposalRecord> proposals;
    std::string note;              // last decision outcome
    // MG-4558: the model change lines shown at Start (orch::announceRoleModelChanges, one per role, in role order), recorded
    // before the first request. JSON "model_changes" only when not empty, so earlier records are unchanged.
    std::vector<std::string> modelChanges;
    std::vector<SessionOfflineRole> offlineRoles;  // MG-4735: JSON "offline_roles" only when not empty
};

Json sessionRecordToJson(const SessionRecord& r);
// Errors: ws.session.schema (not a session record / unknown schema), ws.session.limit, ws.session.field.
Result<SessionRecord> sessionRecordFromJson(const Json& j);
Result<SessionRecord> parseSessionRecord(std::string_view text);
// A record restored after reopening: running/queued tasks and the session become "interrupted"; proposals keep their
// statuses (staged proposals stay approvable through their stored candidates).
SessionRecord markInterrupted(SessionRecord r);

}  // namespace mg::ws
