#pragma once
// Two-order pairwise LLM judge (MG-631, Round 5; research EP-10, prompt kit K7). Contract:
// specs/631-mg-631-two-order-llm-judge/contracts/pairwise-judge.md.
// - Every pairwise A/B is asked twice: candidate A shown first, then candidate B shown first, each time with fresh
//   arbitrary labels (never "A"/"B"). Each reply is checked against the K7 verdict contract (mg.lab.judge/1); a reply
//   that does not match is "invalid" with a reason code and is never repaired by guessing.
// - Both orders picking the same candidate (or both answering tie) give that result. Any other valid combination is a
//   flip and becomes a tie (default) or an escalation that only names its target (the owner by default); nothing is
//   sent to the escalation target. An invalid reply makes the pair invalid (tie / escalation, not a flip).
// - Flip statistics per provider: flip rate = flips / pairs with two valid replies (unknown when none), first-position
//   win rate over decisive verdicts, and a usable flag (flip rate <= 0.3 by default, K7 guard 3). Mock judges are
//   labelled mock in every row and never reported as real model results; non-mock rows are marked nondeterministic.
// - PairwiseJudge records a write-ahead `judge.pair.request` event (attempt, pair, order, labels, SHA-256 of the exact
//   request, provider label) in its own store transaction before the request is handed to the provider, and one
//   `judge.pair.result` event before the decision is returned. Raw replies are never stored (only their hash and the
//   parsed verdict). A provider failure ends the pair without a second request; an attempt with requests but no
//   result is uncertain and is never resent automatically (run refuses the pair until the person abandons it). The
//   judge never changes the song (no revision, candidate or proposal).
// The judge receives a provider; it never constructs one. Real Claude / Qwen judges reach it only as an MG-482
// ProviderChain built for the `pairwise_judge` entry point (validation, audit, privacy, budget, consent). Part of
// mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kJudgeSetSchema = "mg.judge.set/1";
inline constexpr const char* kJudgeVerdictSchema = "mg.lab.judge/1";
inline constexpr const char* kJudgeVerdictsFileSchema = "mg.judge.verdicts/1";
inline constexpr const char* kJudgeFlipSchema = "mg.judge.flip/1";
inline constexpr const char* kJudgeEventSchema = "mg.judge.event/1";
inline constexpr const char* kJudgeRequestEvent = "judge.pair.request";
inline constexpr const char* kJudgeResultEvent = "judge.pair.result";
inline constexpr double kDefaultFlipThreshold = 0.3;
inline constexpr std::size_t kMaxJudgePairs = 500;
inline constexpr std::size_t kMaxJudgeFactsBytes = 8192;
inline constexpr std::size_t kMaxJudgeBriefBytes = 300;
inline constexpr std::size_t kMaxJudgeReplyBytes = 16384;
inline constexpr std::size_t kMaxJudgeStringBytes = 120;
inline constexpr std::size_t kMaxJudgeEvidenceItems = 5;
inline constexpr int kDefaultJudgeMaxTokens = 600;

// ---------------- fixed evaluation set (mg.judge.set/1) ----------------
struct JudgeCandidate {
    std::string id;     // 1..64 bytes
    std::string facts;  // 1..8192 bytes: precomputed facts (K7), never raw notes
};
struct JudgePair {
    std::string id;     // [A-Za-z0-9_.-]{1,64}, unique in a set
    std::string brief;  // 1..300 bytes
    JudgeCandidate a, b;
};
struct JudgeSet {
    std::string name;
    bool synthetic = false;
    std::vector<JudgePair> pairs;  // 1..500
};
// Errors: orch.judge.set.parse | schema | empty | too_many | field | duplicate_pair | same_candidate.
Result<JudgeSet> judgeSetFromJson(const Json& j);
Result<JudgeSet> parseJudgeSet(std::string_view text);

// ---------------- one order ----------------
enum class JudgeOrder { AFirst, BFirst };
std::string_view judgeOrderName(JudgeOrder o);  // a_first | b_first
std::optional<JudgeOrder> judgeOrderFromName(std::string_view s);

struct JudgeLabels {
    std::string first, second;  // as shown: [C-Z][1-9], first != second
    bool operator==(const JudgeLabels&) const = default;
};
// Deterministic fresh labels (FNV-1a of pair id, order, seed); the b_first labels never reuse an a_first label.
JudgeLabels judgeLabels(std::string_view pairId, JudgeOrder order, std::uint64_t seed = 0);

// The K7 request: system text (no listening claimed, labels and order arbitrary, judge order, band-equality rule,
// reply with the verdict JSON only) and one user turn (brief, the two versions' facts in the asked order).
ai::StructuredRequest judgeRequest(const JudgePair& pair, JudgeOrder order, const JudgeLabels& labels, std::string model = {},
                                   int maxTokens = kDefaultJudgeMaxTokens);

enum class JudgePick { A, B, Tie, Invalid };
std::string_view judgePickName(JudgePick p);  // a | b | tie | invalid

struct OrderVerdict {
    JudgeOrder order = JudgeOrder::AFirst;
    JudgeLabels labels;
    JudgePick pick = JudgePick::Invalid;
    bool pickedFirstShown = false;  // the picked candidate was shown first (false for tie / invalid)
    std::string confidence;         // low | medium | high; "" when invalid
    std::string decisiveFact;       // <= 120 bytes
    std::string invalidCode;        // orch.judge.reply.* when invalid
    std::string replyHash;          // SHA-256 hex of the raw reply
};
// Codes: orch.judge.reply.empty | too_large | not_json | schema | verdict | confidence | evidence | decisive_fact.
OrderVerdict checkJudgeReply(std::string_view reply, JudgeOrder order, const JudgeLabels& labels);

// ---------------- decision ----------------
enum class DisagreementPolicy { Tie, Escalate };
std::string_view disagreementPolicyName(DisagreementPolicy p);  // tie | escalate

struct JudgePolicy {
    DisagreementPolicy onDisagreement = DisagreementPolicy::Tie;
    std::string escalateTo = "owner";  // named target; never contacted by the judge
    std::uint64_t labelSeed = 0;
    std::string model;                 // "" = the provider's configured model
    int maxTokens = kDefaultJudgeMaxTokens;
};

enum class PairOutcome { WinnerA, WinnerB, Tie, Escalate, ProviderFailed, Uncertain, Abandoned };
std::string_view pairOutcomeName(PairOutcome o);  // winner_a | winner_b | tie | escalate | provider_failed | uncertain | abandoned
std::optional<PairOutcome> pairOutcomeFromName(std::string_view s);

struct PairDecision {
    std::string pair;
    std::string attempt;  // durable attempt id ("" outside PairwiseJudge)
    PairOutcome outcome = PairOutcome::Tie;
    bool consistent = false;  // two valid replies with the same pick
    bool flipped = false;     // two valid replies with different picks
    bool invalid = false;     // at least one reply invalid
    std::vector<OrderVerdict> verdicts;  // in the order asked (0..2)
    std::string escalateTo;              // when Escalate
    PlanProviderLabel who;
    std::string failureKind, failureCode;  // when ProviderFailed
    std::int64_t inputTokens = 0, outputTokens = 0;
    bool usageReported = false;  // false: unknown, never read as zero
    Json toJson() const;
};
// The decision table of data-model.md; `first`/`second` are the a_first / b_first verdicts (any order accepted).
PairDecision decidePair(std::string pairId, OrderVerdict first, OrderVerdict second, const JudgePolicy& policy);
// MG-1389: the A/B player's judge line for one decision, in words (contract:
// specs/1389-mg-1389-a-b-player-musician-present/contracts/ab-player-text.md). `decision` null = no reading;
// `loadedPair` non-empty and different from decision->pair = a reading for another pair (no verdict shown). Two valid
// replies with different picks always read "tie" with both orders and their picks, never a winner. Picks name the true
// sides (A = the original, B = the candidate), never the anonymous shown labels.
std::string judgeDecisionText(const PairDecision* decision, std::string_view loadedPair = {});

// ---------------- statistics (mg.judge.flip/1) ----------------
struct FlipStats {
    std::string provider;
    bool mock = false;
    int pairs = 0, valid = 0, consistent = 0, flips = 0, ties = 0, escalations = 0, winners = 0, invalid = 0;
    int providerFailed = 0, uncertain = 0;
    int decisiveVerdicts = 0, firstPositionWins = 0;
    std::optional<double> flipRate;           // flips / valid; nullopt when valid == 0
    std::optional<double> firstPositionRate;  // firstPositionWins / decisiveVerdicts; nullopt when none
    bool usable = false;                      // flipRate known and <= threshold
    Json toJson() const;
};
// One row per provider label, in first-appearance order.
std::vector<FlipStats> flipStatsByProvider(const std::vector<PairDecision>& decisions, double threshold = kDefaultFlipThreshold);
Json flipReportJson(const JudgeSet& set, const std::vector<FlipStats>& stats, const std::vector<PairDecision>& decisions, double threshold,
                    const JudgePolicy& policy);

// ---------------- recorded verdicts (mg.judge.verdicts/1, JSON lines) ----------------
struct RecordedVerdict {
    std::string provider;
    bool mock = false;
    std::string pair;
    JudgeOrder order = JudgeOrder::AFirst;
    JudgeLabels labels;
    std::string reply;
};
// Errors: orch.judge.verdicts.parse | schema | field | too_large (message names the line).
Result<std::vector<RecordedVerdict>> parseRecordedVerdicts(std::string_view jsonl);
// Errors: orch.judge.verdicts.unknown_pair | duplicate. A pair with only one recorded order is Uncertain.
Result<std::vector<PairDecision>> decisionsFromRecorded(const JudgeSet& set, const std::vector<RecordedVerdict>& records,
                                                        const JudgePolicy& policy);

// ---------------- deterministic mock judges (labelled mock) ----------------
enum class MockJudgeKind { Consistent, FirstPosition, SecondPosition, Mixed, Malformed };
std::string_view mockJudgeKindName(MockJudgeKind k);  // consistent | first_position | second_position | mixed | malformed
std::optional<MockJudgeKind> mockJudgeKindFromName(std::string_view s);
const std::vector<MockJudgeKind>& allMockJudgeKinds();
// consistent: picks the version whose facts hash higher (position independent); first_position / second_position:
// always the version shown first / second; mixed: first-position bias on even-numbered pairs (calls 1-2, 5-6, ...),
// consistent otherwise; malformed: replies with text that is not the verdict JSON. isMock() is always true.
std::unique_ptr<ai::ModelProvider> makeMockJudge(MockJudgeKind kind);

// ---------------- durable judge ----------------
struct JudgeAsk {
    std::string attempt;  // id of the attempt's first request event
    std::string pair;
    JudgeOrder order = JudgeOrder::AFirst;
    JudgeLabels labels;
    ai::StructuredRequest request;
    std::string digest;  // SHA-256 hex of the canonical request
};

struct JudgeAttemptView {
    std::string attempt;
    std::string pair;
    int requests = 0;
    std::optional<PairDecision> decision;  // nullopt: uncertain (requests without a result)
    PlanProviderLabel who;
    std::vector<std::string> requestDigests;
    ws::UtcTime at;
};

class PairwiseJudge {
public:
    using Clock = std::function<ws::UtcTime()>;
    // The service (and its store) must outlive the judge. One thread.
    explicit PairwiseJudge(ws::WorkspaceService& song, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // Records the request event (one transaction) and returns the request to send. Errors: ws.service.read_only,
    // ws.store.*. Nothing is sent here.
    Result<JudgeAsk> begin(const JudgePair& pair, JudgeOrder order, const PlanProviderLabel& who, const JudgePolicy& policy,
                           std::string attempt = {});
    // Both orders through `provider`, then the result event. Errors: orch.judge.uncertain (the pair has an attempt
    // without a result), begin's errors, ws.store.*. A provider failure is a stored ProviderFailed decision, not an error.
    Result<PairDecision> run(ai::ModelProvider& provider, const JudgePair& pair, const JudgePolicy& policy);
    // run for every pair in order; stops at the first error.
    Result<std::vector<PairDecision>> runSet(ai::ModelProvider& provider, const JudgeSet& set, const JudgePolicy& policy);
    Result<std::vector<JudgeAttemptView>> history();  // oldest first; read-only
    // The person's decision about an uncertain attempt: records an Abandoned result (nothing is sent). Errors:
    // orch.judge.unknown, orch.judge.not_uncertain, ws.service.read_only, ws.store.*.
    Status abandon(std::string_view attempt);

private:
    ws::UtcTime now() const;
    Result<PairDecision> storeResult(PairDecision d);
    Result<std::set<std::string>> uncertainPairs();
    Result<PairDecision> runChecked(ai::ModelProvider& provider, const JudgePair& pair, const JudgePolicy& policy, const std::set<std::string>& uncertain);
    ws::WorkspaceService* song_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
