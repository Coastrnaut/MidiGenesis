#pragma once
// MG-284 blind listening protocol tooling (no study is run here). Builds a blinded, randomized trial package that
// follows the frozen MG-145 preregistration (docs/lab/engineering/protocol/preregistration-v1.json): every stimulus is rendered by
// the same offline renderer and instrument set, trimmed to the same length and RMS loudness-matched; stimuli get
// random codes from a seeded draw and the code-to-arm key is written separately (opened only after ratings are
// locked); stimulus order is randomized independently per rater with no two consecutive stimuli sharing a prompt;
// rating forms carry the preregistered 7-point scales R1 and R2. Filled forms are imported and joined with the key
// into a long-format data export. The tool never creates participants or ratings: the manifest lists rater slots
// only, and imported data carry their provenance ("owner-run" or "synthetic-test"); only owner-run data are
// eligible as human evidence, and nothing here writes docs/lab/engineering/protocol/human-evidence.json. Pure C++20, no Qt.
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"

namespace mg::blind {

inline constexpr const char* kManifestSchema = "midigenesis.blind-listening-manifest";
inline constexpr const char* kKeySchema = "midigenesis.blind-listening-key";
inline constexpr const char* kDataSchema = "midigenesis.blind-listening-data";
inline constexpr int kProtocolVersion = 1;
inline constexpr int kPreregistrationVersion = 1;   // docs/lab/engineering/protocol/preregistration-v1.json
inline constexpr int kRatingLevels = 7;
inline constexpr std::size_t kMaxStimuli = 2000;
inline constexpr int kMaxRaters = 500;

struct Prompt { std::string id; std::string text; };   // original prompts (ids like P031); supplied by the caller
struct RatingScale { std::string id; std::string question; int levels = kRatingLevels; };
// R1 and R2 exactly as worded in preregistration v1.
const std::vector<RatingScale>& preregisteredScales();

enum class OrderMode { Independent, ReversePairs };    // Independent = preregistered; ReversePairs = optional position counterbalancing
std::string orderModeName(OrderMode m);

struct StudyDesign {
    std::string studyId = "blind-listening";
    std::vector<Prompt> prompts;           // 1..200
    std::vector<std::string> arms;         // 2..8 arm ids (e.g. A0, A1)
    std::vector<std::uint64_t> seeds;      // 1..10 generation seeds per (arm, prompt)
    int raters = 0;                        // planned rater slots (1..500); no participant data
    double trimSeconds = 20.0;             // every stimulus is trimmed to exactly this length (1..600)
    double targetRmsDbfs = -23.0;          // RMS loudness target (-60..-6)
    double peakCeilingDbfs = -1.0;         // gain is reduced so the peak stays below this (-20..0)
    double fadeOutSeconds = 0.5;           // linear fade at the trim point (0..5)
    std::uint64_t randomizationSeed = 20261130;
    OrderMode order = OrderMode::Independent;
};
Status validateDesign(const StudyDesign& d);   // blind.bad_design

struct StimulusSource { std::string arm; std::string promptId; std::uint64_t seed = 0; Composition composition; };

struct PreparedStimulus {
    std::string code;                      // random blinding code, e.g. "KX7T4M"
    std::string arm, promptId;
    std::uint64_t seed = 0;
    audio::Buffer audio;                   // trimmed, faded, loudness-matched
    double rmsBeforeDbfs = -120, rmsAfterDbfs = -120, gainDb = 0, peakAfterDbfs = -120;
    bool peakLimited = false;              // target RMS not reached because of the peak ceiling
    bool silent = false;                   // rendered silence: cannot be matched (blind.silent_stimulus)
    double seconds = 0;
    std::string instrumentSet;
    std::string wavSha256;
};

// Renders, trims, fades and loudness-matches one stimulus (no code assigned yet). Errors: blind.render_failed,
// blind.silent_stimulus.
Result<PreparedStimulus> prepareStimulus(const StimulusSource& src, const StudyDesign& d);
// RMS (dBFS) of an interleaved buffer; -120 for silence.
double rmsDbfs(const audio::Buffer& b);

// MG-1140 (b5 section 4, FR-009/FR-010): one listening excerpt cut from a whole-song render. A separate function, so
// prepareStimulus and every MG-284/MG-632 output stay byte-identical. Fixed step order: cut frames
// [round(start * rate), + round(length * rate)) padding with digital silence past the buffer end (padSeconds), linear
// fade-in (round(fadeInSeconds * rate) frames, gain i / N, frame 0 exactly 0), linear fade-out over the last
// round(fadeOutSeconds * rate) frames (last frame 0, as MG-284), RMS gain to targetRmsDbfs with the peak ceiling
// (peakLimited). RMS at or below silenceDbfs keeps the excerpt as silence with gain 0 (silent). A sample beyond full
// scale after the gain fails with listen.clipping; bad options listen.bad_excerpt.
struct ExcerptOptions {
    double startSeconds = 0.0;
    double lengthSeconds = 45.0;
    double fadeInSeconds = 0.015;   // O8 item 1; 662 frames at 44.1 kHz
    double fadeOutSeconds = 1.0;
    double targetRmsDbfs = -23.0;
    double peakCeilingDbfs = -1.0;
    double silenceDbfs = -119.0;
};
struct ExcerptAudio {
    audio::Buffer audio;
    std::size_t startFrame = 0, fadeInFrames = 0, fadeOutFrames = 0, padFrames = 0;
    double padSeconds = 0;
    double rmsBeforeDbfs = -120, gainDb = 0, rmsAfterDbfs = -120, peakAfterDbfs = -120;
    bool peakLimited = false, silent = false;
};
Result<ExcerptAudio> cutExcerpt(const audio::Buffer& whole, const ExcerptOptions& o = {});

struct TrialEntry { int position = 0; std::string code; std::string promptId; std::string promptText; };
struct RaterSchedule { std::string rater; std::vector<TrialEntry> trials; };  // rater = slot id "R001"

struct StudyPackage {
    StudyDesign design;
    std::vector<PreparedStimulus> stimuli;         // sorted by code
    std::vector<RaterSchedule> schedules;          // one per rater slot
    std::map<std::string, double> meanPositionByArm;  // counterbalancing diagnostic (0-based positions)
    double maxArmPositionImbalance = 0;            // max |mean position - (n-1)/2| over arms
};

// Checks the complete (arm x prompt x seed) set, one instrument set, equal lengths; assigns unique codes from the
// randomization seed and builds the rater schedules. Errors: blind.bad_design, blind.incomplete_set,
// blind.mixed_instruments, blind.unequal_length, blind.order_infeasible.
Result<StudyPackage> buildStudy(const StudyDesign& d, std::vector<PreparedStimulus> stimuli);

Json manifestJson(const StudyPackage& p);            // codes, files, durations, schedules, scales; no arm, seed or key
Json keyJson(const StudyPackage& p);                 // code -> arm, prompt, seed; sealed until ratings are locked
std::string ratingFormCsv(const StudyPackage& p, const std::string& rater);  // blank form for one rater slot
// Writes dir/manifest.json, dir/stimuli/<code>.wav, dir/forms/<rater>.csv and dir/sealed/key.json.
Status writeStudyPackage(const StudyPackage& p, const std::string& dir);

struct Rating { std::string rater; std::string code; int position = 0; std::map<std::string, int> scores; };  // scale id -> 1..7
struct ResponseSet {
    std::string provenance;                // "owner-run" | "synthetic-test"
    std::vector<Rating> ratings;
};
// Parses one filled form (the CSV produced by ratingFormCsv with the rating cells filled and the provenance line
// set). Errors: blind.bad_form (wrong rater, unknown or missing code, rating outside 1..7, empty cell, bad provenance).
Result<ResponseSet> parseFilledForm(const StudyPackage& p, const std::string& rater, const std::string& csv);

struct DataExport {
    std::string provenance;                // owner-run | synthetic-test | mixed
    bool humanEvidenceEligible = false;    // true only when every rating is owner-run
    int raters = 0, ratings = 0;
    std::string csv;                       // long format: rater,position,code,arm,prompt,seed,R1,R2
    Json json;
};
// Joins locked responses with the key. Errors: blind.not_locked (some rater slot has no complete form),
// blind.duplicate_rater.
Result<DataExport> exportData(const StudyPackage& p, const std::vector<ResponseSet>& responses);

}  // namespace mg::blind
