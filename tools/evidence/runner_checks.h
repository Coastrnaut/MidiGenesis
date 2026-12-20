// Runner checks of scripts/experiments/run_experiment.py (MG-915): the preflight steps (Run.check_freeze
// .. Run.check_methods, in that order, first failure ends the preflight), the cluster-count gate, validate() and the
// MG-708 wording guard. Step details, refusal codes and reasons are run_experiment.py's texts.
#pragma once
#include "files.h"
#include "midigenesis/core/json.h"
#include <optional>
#include <string>
#include <vector>

namespace mgevidence {

inline constexpr const char* kPreflightSchema = "mg.evidence.preflight/1";
inline constexpr const char* kResultCheckSchema = "mg.evidence.result_check/1";
inline constexpr const char* kWordingSchema = "mg.evidence.wording/1";
inline constexpr const char* kValidatedMethodsFile = "scripts/experiments/validated_methods.json";
inline constexpr const char* kResultsFolder = "docs/lab/engineering/rounds/round6/results";

struct PreflightOptions {
    std::string entry;  // as given (upper-cased like run_experiment.py)
    std::optional<fs::path> binRoot, devBin;
    // MG-769 amendment 001 (research ruling (b)): E26 arm B's clean-room record (evidence.py cleanroom.json), given by
    // the parent E26 run through argv; a registered run then accepts that record's bin-root instead of the
    // evidence-build record's, under the record's checks
    std::optional<fs::path> cleanroomRecord;
    // MG-1743 (CAP-0272 AC-3): --evidence-record FILE, the evidence-build record of a future freeze kept outside the root;
    // read instead of the root's record (checkEvidenceRecord validated it and gave --bin-root from it)
    std::optional<fs::path> evidenceRecord;
    bool dryRun = false, mock = false, useFallback = false;
    // The driving tree as `git rev-parse HEAD` / `git status --porcelain` gave it before the caller wrote anything
    // (mg_evidence run reads it before creating the output folder, as run_experiment.py did); unset: read here.
    struct Tree {
        int headRc = 0, statusRc = 0;
        std::string headOut, statusOut;
        // MG-769 amendment 001 (FZ-02 safeguard 2), registered runs only: ignoredTreeStatus() before anything is written
        int ignoredRc = 0;
        std::string ignoredOut;
    };
    std::optional<Tree> tree;
};

// MG-769 amendment 001 (FZ-02 safeguard 2): `git status --porcelain --untracked-files=all --ignored -- <paths>` over
// the code-enforced input-class paths (kInputClassPaths). A registered run refuses dirty_tree unless it prints nothing,
// so an ignored leftover such as a __pycache__ under scripts/ is refused, never ignored.
inline constexpr const char* kInputClassPaths[] = {"scripts", "tests/fixtures"};
struct IgnoredStatus {
    int rc = 0;
    std::string out;
};
IgnoredStatus ignoredTreeStatus(const fs::path& root);  // rc -2 and the reason when --root is not its own repository
// nullopt when `git rev-parse --show-toplevel` in root names root itself; else the reason ("not a git tree ...")
std::optional<std::string> notOwnGitTree(const fs::path& root);
// The reason when TEMP, TMP or TMPDIR lies under root or inside a git repository (`git rev-parse --show-toplevel` in
// it succeeds); nullopt when every one set lies outside (safeguard 5, registered runs)
std::optional<std::string> tempInsideRepository(const fs::path& root);
// A registered run's driving tree: HEAD, status and the safeguard 2 listing, read only when root is its own
// repository (otherwise no git command runs: rc -1 / -2 and the reason, refused as dirty_tree)
PreflightOptions::Tree readRegisteredTree(const fs::path& root);
// A dry run's driving tree: HEAD and status, read only when root is its own repository (MG-769 amendment 001, research
// certificate B: E90's clean value never comes from an enclosing checkout); otherwise rc -1 for both and no other git
// command, so the tree reads "not a git tree" with no commit
PreflightOptions::Tree readDryTree(const fs::path& root);

// The preflight report (schema mg.evidence.preflight/1); exit 0 pass, 7 refused. Usage errors and an unreadable
// experiments file throw EvidenceError (2, 3).
struct Preflight {
    int exit = 0;
    mg::Json report;
};
Preflight runPreflight(const fs::path& root, const PreflightOptions& o);

// MG-1743: the checks of --evidence-record FILE, in order: FILE outside the root (evidence_record_inside_root), FILE a
// JSON object with a non-empty bin_root and source_commit (wrong_build), --bin-root (when given) the record's bin_root
// (wrong_build; a relative bin_root is read against FILE's folder), HEAD of the root the record's source_commit
// (not_freeze_head). Reads only; writes nothing. code empty: passed, binRoot is the record's folder.
struct EvidenceRecordCheck {
    std::string code, reason;
    fs::path binRoot;
};
EvidenceRecordCheck checkEvidenceRecord(const fs::path& root, const fs::path& file, const std::optional<fs::path>& binRoot);

// run_experiment.validate(res, entry, reg): problems of an analysis result (empty means valid).
std::vector<std::string> validateResult(const mg::Json& res, const std::string& entryId, bool confirmatory,
                                        const mg::Json& registry);
// Run.check_cluster_counts with the counts an analysis drew: the refusal reason or nullopt (passed / no step).
std::optional<std::string> clusterCountReason(const fs::path& root, bool confirmatory, const std::vector<long long>& counts);

struct WordingRow {
    int line = 0;
    std::string rule, text;
};
std::vector<WordingRow> wordingProblems(const std::string& text);  // run_experiment.wording_problems

// run_experiment.check_evidence_build without the provenance: "ok" or the wrong_build reason (MG-916 configurations).
std::string evidenceBuildReason(const mg::Json& record, const fs::path& binRoot, const std::vector<std::string>& configs);

}  // namespace mgevidence
