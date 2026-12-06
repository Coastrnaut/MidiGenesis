#pragma once
// Decision log and promotion guard (MG-762, R6-093). Contract:
// specs/762-mg-762-decision-log-and-promotion-guard/contracts/decision-log.md (copied to
// docs/lab/engineering/rounds/round6/contracts/autonomy-decision-log.md).
// Every MG-758 loop step is appended as one mg.auto.decision/1 record to the song workspace (an event of kind
// auto.decision whose subject is the autonomous session), each in its own store transaction (MG-340 journal style), so a
// killed run keeps every record it wrote. Records are hash-chained per session: `prev` is the previous record's hash
// (64 zeros for the first), `hash` is sha256 over the record without `hash` (sorted keys). The body holds codes, check
// values and revision hashes only, never reply text, prompts, transcripts or credentials, and no time or event id, so
// same-input runs give the same content. Replay lists the staged revisions and compares them with the draft branch.
// Offline, part of mg_core: no Qt, no network.
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/autonomy_loop.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

inline constexpr const char* kDecisionSchema = "mg.auto.decision/1";
inline constexpr const char* kDecisionEventKind = "auto.decision";
inline constexpr const char* kPromotionRefusedCode = "orch.auto.promotion_refused";
inline constexpr std::size_t kMaxDecisionBytes = 16384;  // the workspace event payload limit (inside 64 KiB)

struct DecisionRecord {
    int run = 0;  // 1-based run number within the session's log
    int seq = 0;  // 0-based, contiguous over the session's log
    Json step;    // the LoopStep JSON (check results reduced to id, family, satisfied, distance)
    std::string provider;           // offline | mock | replay
    Json budget;                    // {evaluations, provider_requests, cost_micros}
    std::string workspaceRevision;  // stage records: the draft revision written (or kept)
    std::string prev, hash;
    Json body() const;    // the hashed content (everything but `hash`)
    Json toJson() const;  // body plus `hash`
    std::string computeHash() const;
};
Result<DecisionRecord> decisionRecordFromJson(const Json& j);  // orch.auto.log.parse

class DecisionLog {
public:
    using Clock = std::function<ws::UtcTime()>;
    DecisionLog(ws::WorkspaceStore& store, ws::IdGenerator& ids, Clock clock);
    // Reads the session's log and returns the next run number; caches the chain tail.
    Result<int> beginRun(const ws::SessionId& session);
    // One record in one store transaction. Errors: orch.auto.log.too_large (nothing written), orch.auto.log.not_begun,
    // ws.store.*.
    Status append(const ws::SessionId& session, int run, const LoopStep& step, std::string provider, Json budget,
                  std::string workspaceRevision = {});
    // The session's records ordered by seq. Errors: orch.auto.log.parse, ws.store.*.
    Result<std::vector<DecisionRecord>> read(const ws::SessionId& session);

private:
    ws::WorkspaceStore* store_;
    ws::IdGenerator* ids_;
    Clock clock_;
    std::string session_;
    int nextSeq_ = 0;
    std::string lastHash_;
};

struct ChainCheck {
    bool intact = true;
    int firstBad = -1;  // the first position whose seq, prev or hash is wrong
    int checked = 0;
    std::string reason;
};
ChainCheck verifyDecisionChain(const std::vector<DecisionRecord>& records);

// The song revisions of the run's stage records, in log order.
std::vector<std::string> replayStaged(const std::vector<DecisionRecord>& records, int run);
// Every stage record of `run` names a revision of `branch` (in history order) whose stored song revision equals the
// logged one; for the newest run in `records`, the last stage record also names the branch head (a draft write without
// its record is reported as "the draft head has no stage record"). intact = false with firstBad = the seq of the first
// record that does not match.
Result<ChainCheck> checkReplay(ws::WorkspaceService& song, std::string_view branch, const std::vector<DecisionRecord>& records, int run);

}  // namespace mg::orch
