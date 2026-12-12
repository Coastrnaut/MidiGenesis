// mg_ledger commands that write the ledger or judge a change to it (MG-838, R6-262): ports of cmd_record, cmd_set,
// cmd_wording, cmd_lint (with premerge_check.frozen_findings) and cmd_extend of scripts/ledger.py. Each returns the
// process exit code after printing what ledger.py prints; where ledger.py raises, PythonError is thrown (main prints
// the reason on stderr and exits 1; nothing is saved).
#pragma once

#include "ledger.h"

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace mgledger {

struct RecordArgs {
    std::string id, manifest;
    std::optional<std::string> tests;
    bool replace = false;
};
int cmdRecord(const Paths& paths, const RecordArgs& a);

struct SetArgs {
    std::string id, state;
    std::optional<std::string> blocker, next, divergence, note, reopenOwner;
};
int cmdSet(const Paths& paths, const SetArgs& a);
// chore ledger-batch-amend: `note --from-tsv` (rows: id, note); see backlog.h
int cmdNoteBatch(const Paths& paths, const std::vector<std::pair<std::string, std::string>>& rows, bool apply);

struct WordingArgs {
    std::string id, note;
};
int cmdWording(const Paths& paths, const WordingArgs& a);

struct LintArgs {
    std::optional<std::string> before;
    std::string base = "HEAD";
    long long from = 644;  // ROUND6_FIRST
    bool noFrozen = false;
};
int cmdLint(const Paths& paths, const LintArgs& a);

struct ExtendArgs {
    long long round = 0;
    bool dryRun = false;
    std::string baselineRev = "HEAD";
    std::optional<std::string> manifest;
    bool writeManifest = false, checkManifest = false;
};
int cmdExtend(const Paths& paths, const ExtendArgs& a);

// MG-870: ports of ledger.py current, real and summary (the last ledger.py commands with a caller).
int cmdCurrent(const Paths& paths, const std::string& id);
struct RealArgs {
    std::string id, state;
    std::optional<std::string> note, evidence;
    std::string kind = "real-audio-device";
};
int cmdReal(const Paths& paths, const RealArgs& a);
int cmdSummary(const Paths& paths);

// MG-840 (R6-264): the extend machinery shared with `mg_ledger round bootstrap dry-run` (round6_bootstrap.round6_cfg)
// and `amend-round6`. RoundCfg is the shape of ledger.py ROUND4/ROUND5/ROUND6.
struct RoundCfg {
    long long round, first, last, baseline;
    std::string plan, historicalPlan, manifest, ownerPlan, format, requiresRound, audit, scopeNote, idMap;
    std::vector<std::string> amendments;  // cfg["amendments"] keys, in order (unique)
};
// round_records(plan, prior_ids, cfg)
std::pair<std::vector<Value>, std::vector<std::string>> extendRoundRecords(const std::vector<PlanFeature>& plan,
                                                                           const std::vector<Value>& priorIds,
                                                                           const RoundCfg& cfg, const Paths& P);
// CR-19: roundCfg(round) (nullopt for an unsupported round)
std::optional<RoundCfg> extendRoundCfg(long long round, const Paths& P);
// build_manifest(records, cfg)
Value extendBuildManifest(const std::vector<Value>& records, const RoundCfg& cfg);
// plan_extend(d, plan, manifest, baseline_rev, cfg)
std::pair<std::optional<Value>, std::vector<std::string>> extendPlan(const Value& d, const std::vector<PlanFeature>& plan,
                                                                     const Value& manifest,
                                                                     const std::string& baselineRev,
                                                                     const RoundCfg& cfg, const Paths& P);
// build_record(e)
Value buildPlanRecord(const PlanFeature& e);
// id_map_notes(cfg, ids)
std::pair<std::map<std::string, std::vector<std::string>>, std::vector<std::string>>
roundIdMapNotes(const RoundCfg& cfg, const std::vector<std::string>& ids, const Paths& P);
// read_text(encoding="utf-8") + json.loads; nullopt plus Python's error text (OSError/ValueError)
std::optional<Value> readJsonFile(const fs::path& p, const std::string& shown, std::string& err);

// MG-1001: the number of a canonical MG id (mgid.h), -1 for anything else (leading zero, five digits, no digits).
long long ledgerIdNumber(const std::string& id);
// MG-1001: the later-id ordering predecessors named in a plan entry's scope text, in order: the ids after
// "Later-id ordering (kept out of the Dependency line):" (Round 8 plan entries whose draft predecessor has a later id).
std::vector<std::string> laterIdOrdering(const std::string& scope);
// MG-1001: true when the scope marks that predecessor soft ("MG-NNNN (soft: ...)" among the draft predecessors).
bool laterIdSoft(const std::string& scope, const std::string& pred);
// MG-1001: every later-id ordering edge of the ledger's features. A soft edge whose predecessor already waits on the
// feature (through predecessors or hard ordering) is not enforced; every other edge is.
struct LaterIdEdge {
    std::string from, to;
    bool soft = false, enforced = true;
};
std::vector<LaterIdEdge> laterIdEdges(const Value& features);
// MG-1001: true when the enforced edge from -> to closes a cycle (to already waits on from).
bool laterIdCycle(const Value& features, const std::string& from, const std::string& to);

}  // namespace mgledger
