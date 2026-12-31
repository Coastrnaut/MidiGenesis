#pragma once
// Long unattended composition campaigns (MG-129): a list of compose+evolve jobs run one after another with an
// atomic checkpoint after every job, resumable after interruption, with measured wall and process CPU time.
// Pure C++20 (no Qt). Jobs are deterministic (no per-job time budget), so an interrupted-then-resumed campaign
// produces the same best candidates as an uninterrupted one.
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

inline constexpr const char* kCampaignSchema = "midigenesis.campaign";
inline constexpr const char* kCheckpointSchema = "midigenesis.campaign-checkpoint";
inline constexpr const char* kCampaignReportSchema = "midigenesis.campaign-report";
inline constexpr int kCampaignVersion = 1;

struct CampaignJob {
    std::string id;                 // directory-safe, unique within the campaign
    gen::ComposeRequest request;
    std::uint64_t evolutionSeed = 1;
    std::string weightProfile;      // analysis weight profile; empty = request.preset
    std::optional<double> recurrenceCeiling;  // MG-671 job theme (overrides the campaign's); 0..1
};

struct CampaignConfig {
    std::string name = "campaign";
    std::vector<CampaignJob> jobs;
    EvolutionConfig evolution;      // shared by all jobs; seed is replaced by each job's evolutionSeed
    // MG-5404: the rule for early first notes (core/owned_bars.h), "earlyNotes" of "evolution"; it replaces evolution.earlyNotes.
    // Unset = the file names none: a new campaign then gets today's number and stores it, a stored one goes on with rule 0. A
    // configuration built in the program names this number; in a folder of another rule it is refused (campaign.config_mismatch).
    std::optional<int> earlyNotes = kEarlyNotesRule;
    double timeBudgetSeconds = 0;   // 0 = unlimited; checked before each job (the first job of a session always runs)
    // MG-671: campaign guard (default on; off = the unguarded arm, stored as "guard": false) and the plan's recurrence
    // ceiling ("theme": {"recurrenceCeiling": 0..1}). Both are printed only when set, so older configs keep their hash.
    bool guard = true;
    std::optional<double> recurrenceCeiling;
    // MG-4138: the file's version, 1 (absent = 1) or 2. A job's seed has no effect (the evolution reseeds every candidate
    // from evolutionSeed): version 1 accepts it and names it in seedNotes; version 2 refuses it (campaign.seed_ignored)
    // and is written without request seeds. seedNotes is never written to campaign.json, so it is not in the config hash.
    int version = kCampaignVersion;
    std::vector<std::string> seedNotes;
};

Json campaignToJson(const CampaignConfig& cfg);
Result<CampaignConfig> campaignFromJson(const Json& j);
Status validateCampaign(const CampaignConfig& cfg);
std::string campaignConfigSha256(const CampaignConfig& cfg);  // sha256 of the canonical JSON
// MG-5404: the refusal of a run in a folder whose campaign.json can't be read; also for the staged campaign.
Error unreadCampaign(const std::string& dir, const Error& why);

struct JobResult {
    std::string id;
    std::string bestMidiSha256;     // sha256 of the exported best.mid bytes
    double bestScore = 0.0;         // composite score under the job's weight profile
    int generationsRun = 0;
    std::string stopReason;
    double wallSeconds = 0.0;
    std::string guard = "on";       // MG-671 guard state of the job ("on" | "off")
    int flagged = 0;                // MG-671 flagged evaluations (rejected when on, recorded when off)
    // MG-4180: "done" (a best song was written) or "rejected" (the guard rejected the selected candidate: no song,
    // bestMidiSha256 empty, `codes` its guard codes). Both are final; a resume skips them. Written only when rejected.
    std::string status = "done";
    std::vector<std::string> codes;
};

// Measured process times from the platform seam (GetProcessTimes on Windows, getrusage on POSIX; MG-986).
struct ProcessTimes { double userSeconds = 0.0; double kernelSeconds = 0.0; std::string source; };
ProcessTimes sampleProcessTimes();

struct SessionUsage {
    std::string startedUtc;
    double wallSeconds = 0.0;
    double cpuUserSeconds = 0.0;
    double cpuKernelSeconds = 0.0;
    std::string cpuTimeSource;
    int jobsRun = 0;
    std::string stopReason;         // "complete", "max_jobs", "cancelled", "budget", "running"
};

struct CampaignCheckpoint {
    int version = kCampaignVersion;
    std::string configSha256;
    std::vector<JobResult> completed;   // in completion order
    std::vector<SessionUsage> sessions;
};
// Reads and verifies dir/checkpoint.json (schema, version, integrity hash). Errors: campaign.no_checkpoint,
// campaign.checkpoint_corrupt.
Result<CampaignCheckpoint> loadCheckpoint(const std::string& dir);

struct CampaignOptions {
    const std::atomic<bool>* cancel = nullptr;  // checked before each job and inside evolution
    int maxJobs = -1;                           // jobs to run in this session (-1 = all remaining)
    // Called after each completed or rejected job (after its checkpoint was written; MG-4180: r.status says which).
    std::function<void(const JobResult&, int completed, int total)> onJobDone;
};

struct CampaignReport {
    std::string name;
    std::string status;             // "complete" or "interrupted"
    std::string stopReason;         // "complete", "max_jobs", "cancelled", "budget"
    int jobsTotal = 0, jobsCompleted = 0, jobsRunThisSession = 0;  // jobsCompleted: jobs with a song (MG-4180)
    int jobsRejected = 0;           // MG-4180: jobs the guard rejected; listed in `rejected` (job order)
    std::vector<JobResult> rejected;
    bool resumed = false;
    SessionUsage session;           // this invocation
    std::vector<SessionUsage> sessions;  // all sessions including this one
    double totalWallSeconds = 0.0, totalCpuUserSeconds = 0.0, totalCpuKernelSeconds = 0.0;
    std::vector<JobResult> jobs;    // all completed jobs
    std::string configSha256;
    std::vector<std::string> notes;  // MG-4138: the config's seed notes; written as "notes" only when not empty
};
Json reportToJson(const CampaignReport& r);

// Starts (or continues, when dir holds a checkpoint for the same config) a campaign in dir. Writes
// dir/campaign.json, dir/jobs/<id>/{best.mid,result.json}, dir/checkpoint.json after every job and
// dir/campaign_report.json at the end of the session. A checkpoint for a different config is refused
// (campaign.config_mismatch).
Result<CampaignReport> runCampaign(const CampaignConfig& cfg, const std::string& dir, const CampaignOptions& opt = {});
// Resumes from dir/campaign.json + dir/checkpoint.json. Errors: campaign.no_campaign, campaign.config_invalid,
// campaign.config_mismatch, campaign.checkpoint_corrupt.
Result<CampaignReport> resumeCampaign(const std::string& dir, const CampaignOptions& opt = {});

}  // namespace mg::evo
