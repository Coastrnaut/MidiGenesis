#pragma once
// MG-282 staged campaigns: an extension of the MG-129 campaign (which stays unchanged) with per-job resource
// budgets, resumable stages, a hash-chained checkpoint lineage and export of finalists. Each job runs the stages
// evolve -> critique -> refine -> finalize; after every stage its artifact is written atomically and the
// checkpoint gains one lineage entry whose hash covers the previous entry, so an interrupted campaign resumes at
// the next stage and reproduces the uninterrupted result exactly (all stages are deterministic; the optional
// per-job wall-clock budget is the documented exception). The critique stage is the offline metric critic
// (MG-281); no provider is called. Pure C++20, no Qt, no network.
#include <atomic>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/evolution/evolution.h"

namespace mg::evo {

inline constexpr const char* kStagedCampaignSchema = "midigenesis.staged-campaign";
inline constexpr const char* kStagedCheckpointSchema = "midigenesis.staged-checkpoint";
inline constexpr const char* kFinalistsSchema = "midigenesis.campaign-finalists";
inline constexpr int kStagedCampaignVersion = 1;

enum class CampaignStage { Evolve, Critique, Refine, Finalize };
std::string campaignStageName(CampaignStage s);  // "evolve", "critique", "refine", "finalize"
const std::vector<CampaignStage>& campaignStages();

struct JobBudget {
    int population = 0;              // 0 = campaign default; else 2..256
    int generations = 0;             // 0 = campaign default; else 1..1000
    int refineProposals = 40;        // critic-guided proposals in the refine stage (0 = skip refinement, 0..100 000)
    std::size_t maxNotes = 200000;   // best composition note cap (1..50 000 000); larger -> job fails "job_over_budget"
    double wallSeconds = 0;          // 0 = unlimited; > 0 makes the evolve stage machine-speed dependent
};

struct StagedJob {
    std::string id;                  // directory-safe, unique
    gen::ComposeRequest request;
    std::uint64_t seed = 1;          // evolution and refinement seed
    std::string weightProfile;       // empty = request.preset
    JobBudget budget;
    std::optional<double> recurrenceCeiling;  // MG-671 job theme (overrides the campaign's); 0..1
};

struct StagedCampaignConfig {
    std::string name = "staged campaign";
    std::vector<StagedJob> jobs;     // 1..256
    EvolutionConfig evolution;       // defaults for jobs; seed replaced per job
    std::optional<int> earlyNotes = kEarlyNotesRule;  // MG-5404: as in CampaignConfig; for the evolve and refine stages
    int finalists = 3;               // exported finalists (1..64)
    // MG-671: campaign guard on the evolve and refine stages (default on; "guard": false = off) and the plan's
    // recurrence ceiling ("theme": {"recurrenceCeiling": 0..1}); printed only when set. A job whose final result is
    // still flagged with the guard on ends "failed" with failure "guard_rejected".
    bool guard = true;
    std::optional<double> recurrenceCeiling;
};

Json stagedCampaignToJson(const StagedCampaignConfig& cfg);
Result<StagedCampaignConfig> stagedCampaignFromJson(const Json& j);
Status validateStagedCampaign(const StagedCampaignConfig& cfg);
std::string stagedCampaignSha256(const StagedCampaignConfig& cfg);

struct LineageEntry {
    int seq = 0;                     // 1, 2, ...
    std::string job;
    std::string stage;               // stage name, or "job_failed"
    std::string artifact;            // relative path of the stage artifact
    std::string artifactSha256;
    std::string parentSha256;        // entrySha256 of the previous entry ("" for seq 1)
    std::string entrySha256;         // sha256 of the canonical entry without this field
};

struct StagedJobResult {
    std::string id;
    std::string status;              // "complete" | "failed"
    std::string failure;             // failure code when failed
    double evolveScore = 0, finalScore = 0;
    int generationsRun = 0, refineAccepted = 0, critiqueFindings = 0;
    std::string bestMidiSha256;
};

struct StagedCheckpoint {
    std::string configSha256;
    std::string operatorsVersion;        // kMutationCatalogVersion of the run; empty in checkpoints from before MG-1507
    std::vector<LineageEntry> lineage;
    std::vector<StagedJobResult> jobs;   // finished jobs in completion order
    int sessions = 0;
};
// Verifies schema, version, integrity hash and the lineage hash chain. Errors: campaign.no_checkpoint,
// campaign.checkpoint_corrupt, campaign.lineage_broken. Any operatorsVersion loads, so that finished songs can be exported;
// runStagedCampaign and resumeStagedCampaign refuse another one than today's with campaign.operators_version.
Result<StagedCheckpoint> loadStagedCheckpoint(const std::string& dir);

struct StagedOptions {
    const std::atomic<bool>* cancel = nullptr;  // checked before every stage
    int maxStages = -1;                         // stages to run in this session (-1 = all)
    std::function<void(const LineageEntry&)> onStage;  // after each persisted stage
};

struct Finalist { int rank = 0; std::string job; double score = 0; std::string midi; std::string midiSha256; int lineageSeq = 0; };
struct FinalistManifest { std::string configSha256; std::vector<Finalist> finalists; std::string note; };

struct StagedReport {
    std::string status;              // "complete" | "interrupted"
    std::string stopReason;          // "complete" | "max_stages" | "cancelled"
    bool resumed = false;
    int stagesRunThisSession = 0;
    std::vector<StagedJobResult> jobs;   // config order
    std::vector<LineageEntry> lineage;
    FinalistManifest finalists;      // empty until complete
};

// Writes dir/campaign.json, dir/jobs/<id>/{evolve.mgproj,critique.json,refine.mgproj,best.mid,result.json},
// dir/checkpoint.json after every stage, and on completion dir/finalists/{finalists.json,<rank>-<id>.mid}.
// Errors: campaign.config_invalid, campaign.config_mismatch, campaign.checkpoint_corrupt, campaign.lineage_broken,
// campaign.artifact_mismatch (a stage artifact on disk differs from its lineage hash), I/O errors.
Result<StagedReport> runStagedCampaign(const StagedCampaignConfig& cfg, const std::string& dir, const StagedOptions& opt = {});
Result<StagedReport> resumeStagedCampaign(const std::string& dir, const StagedOptions& opt = {});
// Ranks complete jobs by final score (desc, then id) and writes the top `k` to dir/finalists. Errors:
// campaign.no_checkpoint, campaign.bad_config (k outside 1..64), campaign.no_finalists.
Result<FinalistManifest> exportFinalists(const std::string& dir, int k);
Json finalistsToJson(const FinalistManifest& m);

}  // namespace mg::evo
