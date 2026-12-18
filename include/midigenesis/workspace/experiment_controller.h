#pragma once
// MG-3629 (F20): the experiment lifecycle controller. Part of mg_core: Qt-free, network-free, never starts a DAW and
// never resends. Spec: specs/3629-mg-3629-mgchart-experiment-lifecycle/spec.md (FR-1..FR-16, SC-1..SC-8).
//
// A declared plan (mg.experiment.controller/1) names one title, its question, the parent pair and a graph of steps.
// Each step has ordered parent edges with an expected predicate and polarity, a required flag, a control or rankable
// role, an optional linked group and the digest of its immutable input. The plan is validated before dispatch (unique
// ids, no dangling edge, no cycle, known predicates).
//
// One workspace folder holds one run:
//   plan.json       the declared plan (write once)
//   run.json        the run record: state (queued, running, paused, completed, retained, failed), per-step state and
//                   reason, stop reason, lease generation, 9A route; rewritten atomically at every step boundary
//   receipts/<step>.json  one immutable receipt per evaluated step (mg.experiment.receipt/1) with its own digest
//   cancel          a cancel request (any content); honoured at the next step boundary
//   result.json     the decision record (mg.experiment.controller.result/1): no timestamps, no timings, so serial and
//                   parallel runs of one plan give byte-identical files
//   proposal.json   only when a candidate is proposed; never a pointer change
//   credit.json     written once, only from a strict_pass verdict of the independent acceptance (F19)
//   metrics-<n>.json  one per process: wall and CPU seconds, per-step seconds, cache use, scratch, first eligible time
//
// Predicates follow the Decision trace table of MGCHART-TAKEOVER.md: verified true activates a child, verified false
// skips it with the supporting result, unknown (a parent that is pending, failed, timed out, cancelled or malformed)
// leaves it unresolved. A failure is never a measured loss; only a verified guard refusal satisfies `refused`.
#include <atomic>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/experiment_schedule.h"

namespace mg::exper {

// The predicates a completed step can show (the set of scripts/experiments/review/experiment.py `observed`).
const std::set<std::string>& knownPredicates();

struct Edge {
    std::string parent;
    std::string predicate;
    bool polarity = true;  // false: the child runs when the parent verifiably does NOT show the predicate
};

struct Node {
    std::string id;
    std::vector<Edge> when;
    bool required = true;
    bool control = false;
    std::string expect;       // a control's declared expectation (a predicate); empty for rankable steps
    std::string group;        // linked group (passes as a whole); empty = none
    std::string inputDigest;  // SHA-256 of the immutable step input; equal digests share one evaluation (alias)
    bool audio = false;       // needs the exclusive DAW lease
};

struct DigestPair {
    std::string source, midi;
    bool operator==(const DigestPair& o) const { return source == o.source && midi == o.midi; }
};

struct Plan {
    std::string title;     // three-digit catalogue id
    std::string question;
    DigestPair parent;     // the comparison parent
    std::optional<DigestPair> original;  // the trusted original O when the parent is a private step S (10A)
    std::string evidence;  // optional documented new input digest (reopens a 9A route)
    bool followUp = false;
    std::vector<Node> nodes;  // declared order
    Json raw;                 // the validated request
    std::string digest;       // SHA-256 of the canonical request
};

// Validates an mg.experiment.controller/1 request. Codes: experiment.plan (shape), experiment.cycle,
// experiment.dangling, experiment.predicate, experiment.duplicate.
Result<Plan> parsePlan(const Json& request);

// What one evaluation observed. state: completed, failed, timeout, refused (a verified guard refusal), invalid.
struct Observation {
    std::string state = "completed";
    std::set<std::string> predicates;
    double chart = 0, midi = 0;            // native 0..1 scores of the candidate (completed + scored only)
    double chartDelta = 0, midiDelta = 0;  // against the plan's parent
    bool scored = false, eligible = false, strict = false;
    std::string sourceSha, midiSha;
    std::string cause;
    double seconds = 0;
    std::int64_t peakBytes = 0;
    std::int64_t scratchBytes = 0;
    bool cached = false;
    bool measurementExcluded = false;  // a completed comparison the measurement contract excludes (not comparable)
    // Owner decision 144 (reporting only): the edit size of this step against its parent, with the field names of
    // accept.py's edit_size (notes_changed, pitch, onset, length, velocity, lanes_touched). Kept in the receipt and
    // result for the report; never read by admission, ranking, the proposal or a verdict. Null when not supplied.
    Json editSize;
    Json detail;  // executor detail kept in the receipt
    // MG-3629 amendment 001 (FR-3): the MG-3627 guard's audibility record of this step, when the guard ran. A
    // completed step whose record is not "ok" is refused (audibilityRefusal). Null when not supplied.
    Json audibility;
};

Json observationJson(const Observation& o);
Observation observationFrom(const Json& j);
// MG-3629 amendment 001 (FR-3): refuses a completed step that relies on a velocity cell without a passing MG-3627
// guard. The record is the observation's `audibility`, else `detail.audibility`; outcome other than "ok" makes the step
// refused, not eligible, with cause "experiment.audibility: ..." naming the first cell. No record: unchanged.
void audibilityRefusal(Observation& o);

class Executor {
public:
    virtual ~Executor() = default;
    // Evaluates one step. Must not throw; failures are an Observation with state failed or timeout and a cause.
    virtual Observation evaluate(const Plan& plan, const Node& node) = 0;
};

// Monotonic seconds; tests inject a fake one.
using Clock = std::function<double()>;

struct RunOptions {
    std::filesystem::path catalogueRoot;  // shared folder of title leases (one writer per title); empty = no lease
    std::string runId;                    // lease holder; default: "run-" + first 16 hex of the plan digest + workspace
    std::filesystem::path memoryRoot;     // MG-3609 title memory; empty = no 9A bookkeeping
    Limits limits;
    ResourceProbe* probe = nullptr;       // null: FixedProbe with plenty of headroom and no QUIET
    Clock clock;                          // null: steady_clock
    std::string rulesStamp;               // the rules stamp written on result and proposal; empty = kRulesStamp
    double budgetSeconds = 0;             // 0 = no budget; otherwise stop dispatch at budget - reserve
    double reserveSeconds = 0;
    // Fault injection (tests and drills): stop dispatch after this many evaluations in this process (0 = never) and
    // record the stop as "interrupted" (as if the process died at a step boundary; receipts already written stay).
    int stopAfterEvaluations = 0;
    // Lease time-to-live in seconds of the clock; a lease not renewed for this long may be taken (next generation).
    double leaseTtlSeconds = 3600;
};

struct NodeStatus {
    std::string id;
    std::string state;   // pending, running, completed, failed, timeout, refused, skipped, alias, invalid
    std::string reason;
    std::string alias;   // the step whose evaluation this one shares
    bool reused = false; // completed from an existing receipt in this process
};

struct RunSummary {
    std::string state;   // queued, running, paused, completed, retained, failed
    std::string stop;    // why the run stopped (empty while running)
    std::string decision;  // retain, propose
    int evaluated = 0;   // evaluations in this process
    int reused = 0;      // receipts reused in this process
    int maxConcurrent = 0;
    int maxConcurrentAudio = 0;
    std::vector<NodeStatus> nodes;  // declared order
    Json result;          // result.json
};

class Controller {
public:
    Controller(std::filesystem::path workspace, Executor& executor, RunOptions options = {});

    // Plans (writes plan.json and a queued run.json) without running. Refuses a stale plan (experiment.stale_plan) or
    // parent (experiment.stale_parent) when the workspace already holds a different one.
    Status plan(const Plan& p);
    // Runs or resumes the plan to its next stop. Receipts are reused; pending steps run once.
    Result<RunSummary> run(const Plan& p);

    std::atomic<bool> cancelRequested{false};  // in-process cancel (the cancel file is the cross-process one)

private:
    std::filesystem::path ws_;
    Executor& exec_;
    RunOptions opt_;
};

// ---- read-only operations on a workspace ----------------------------------------------------------------------------
Result<Json> status(const std::filesystem::path& workspace);   // run.json
Status cancel(const std::filesystem::path& workspace);          // writes the cancel request
// Per-title inspection from the records alone (never from an exit code): {title, state, complete, pending[],
// unresolved[], failed[], stop}. complete is true only when every required step is resolved and the run state is
// completed or retained.
Result<Json> inspect(const std::filesystem::path& workspace);

// ---- the title lease ----------------------------------------------------------------------------------------------
struct Lease {
    std::string title, holder;
    std::int64_t generation = 0;
    double renewed = 0;  // clock seconds
    bool released = false;
};
// Takes or renews the lease of `title` in `catalogueRoot/leases`. Refused with experiment.lease_held while another
// holder's lease is live (not released and renewed within ttl). A new holder gets generation + 1.
Result<Lease> takeLease(const std::filesystem::path& catalogueRoot, const std::string& title, const std::string& holder,
                        double now, double ttl);
Status releaseLease(const std::filesystem::path& catalogueRoot, const std::string& title, const std::string& holder);
Result<std::optional<Lease>> readLease(const std::filesystem::path& catalogueRoot, const std::string& title);

// ---- the F19 verdict (MG-3628, scripts/experiments/review/accept.py) ---------------------------------------------
// mg.accept.verdict/1: {schema, title, verdict "strict pass"|"retained reference"|"inconclusive"|"pending"|"error",
// causes[], hashes {final {source, midi}, ...}, records [{reference parent|original, delta {chart, midi}}],
// sound {decision pending|not_required}, rules_stamp}. Verdict names are kept with underscores (strict_pass).
// Owner decision 147 (relayed by the lead 2026-12-16): every verdict the experiment records carry records the rules it
// was judged under. The current stamp is decisions 128-142 plus RG7 (each non-drum lane within O's [min-7, max+7], its
// median within 7 semitones). result.json, proposal.json and credit.json carry it; credit refuses a verdict whose
// rules_stamp differs (experiment.rules_stamp).
// The required stamp is configuration (default kRulesStamp). A verdict passes when its stamp contains every '+'-separated
// component of the required one, so a superset (128-142+RG7+HD1) passes and a subset (128-142) is refused.
inline constexpr const char* kRulesStamp = "128-142+RG7";
bool stampCovers(const std::string& verdictStamp, const std::string& requiredStamp);

struct Verdict {
    std::string title, verdict, sound;
    std::string rulesStamp;  // mg.accept.verdict/1 "rules_stamp"
    std::vector<std::string> causes;
    DigestPair pair;
};
Result<Verdict> parseVerdict(const Json& j);
// Writes credit.json once for a strict_pass verdict whose pair equals the proposal's. A second call with the same
// verdict returns the existing credit ({"already": true}); any other verdict, pair or title is refused
// (experiment.no_credit). Never moves a pointer.
Result<Json> credit(const std::filesystem::path& workspace, const Verdict& v, const std::string& requiredStamp = kRulesStamp);

}  // namespace mg::exper
