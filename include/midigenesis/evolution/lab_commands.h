#pragma once
// MG-720 (R6-011): the lab command facade behind `midigenesis_ws studio lab <capability>` (src/cli/studio/studio_lab.cpp).
// Experimental research commands that make library-only capabilities reachable without a test binary: the MG-286
// offline arms A0-A3 and the X8 parser-only stand-ins P-text / P-hint (`arm`, plus the A0 replay of a recorded
// report), R6-018 planting (`plant`), the R6-019 all-voices motif finder and the R6-016 development detector
// (`detect`), the R6-010 rankers (`rank`), the MG-281 critic ablation (`criticAblation`), the critique iteration and the
// MG-281 A1 refinement (`critiqueLoop`), the quality-diversity search (`qd`) and the retry runner over the scripted
// fault-injection mock (`retry`). Every function calls the existing library and returns deterministic JSON: no wall
// time, no generated ids, no paths. Contract: specs/720-mg-720-lab-command-surface-for-library-only-capabilitie/
// contracts/lab-commands.md. Qt-free, offline (no provider except the in-process mock), no I/O. Error codes:
// lab.usage.* (an unknown name or a value out of range; exit 2 in the CLI), lab.arm, lab.report, lab.motif, lab.pool,
// lab.script, plus the library codes passed through.
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/evolution/comparative_benchmark.h"
#include "midigenesis/evolution/diversity_search.h"
#include "midigenesis/mgl/transaction.h"

namespace mg::labcmd {

inline constexpr std::uint64_t kDefaultCompileSeed = 20261203;  // the R6-004 freeze
inline constexpr int kDefaultArmBudget = 24;                     // MG-286 critiqueBudget

const std::vector<std::string>& armNames();  // A0, A1, A2, A3, P-text, P-hint

// ---- arm ----
struct ArmRequest {
    std::string arm;
    std::string prompt;
    std::string promptId = "cli";
    std::uint64_t seed = 0;
    std::optional<double> tempoHint;
    std::optional<std::string> genreHint;
    int budget = kDefaultArmBudget;  // A1 and A3 refinement proposals (1..10000)
    bool keyReport = false;          // MG-889: add key_report (opt-in; without it the result is unchanged)
    // MG-1405: "ranges" reads the prompt's tempo words as `midigenesis generate --prompt` does (the fixed ranges of
    // new briefs). Every newly created request carries it (this default), so P-text keeps equal to generate (MG-2603).
    // Missing (a stored request read back by armRequestFromManifest without the field) is the MG-2603 preset band, so
    // recorded requests replay byte-identically. Any other value is the usage error lab.usage.tempo_words.
    std::optional<std::string> tempoWords = std::string("ranges");
};
struct ArmOutput {
    Json result;      // arm, constraint_set, defaulted, midi_sha256, bars, tracks, notes, manifest [, key_report]
    std::string smf;  // the realised SMF V3 bytes
};
// Errors: lab.usage.arm, lab.usage.budget, lab.arm (generation failed; the library message is kept).
Result<ArmOutput> runArm(const ArmRequest& request);
// MG-1405: a stored arm manifest (result.manifest) read back as the request that made it: arm, prompt, prompt_id, seed,
// tempo_hint, genre_hint, critique_budget, tempo_words. A missing tempo_words stays missing (the MG-2603 reading).
// Error lab.request: not an object, or no arm, prompt or whole seed.
Result<ArmRequest> armRequestFromManifest(const Json& manifest);
// P-text / P-hint request exactly as `midigenesis generate --prompt --seed [--tempo] [--preset]` builds it.
Result<Composition> generateLikeCli(const std::string& prompt, std::uint64_t seed, std::optional<double> tempo,
                                    std::optional<std::string> preset, ai::TempoWordRoute route, gen::ComposeReport* made = nullptr);

// Every A0 cell (status ok) of an MG-286 report re-realised for its prompt and seed: match | drift | prompt_missing.
// Errors: lab.report (not a report with a cells array).
Result<Json> replayA0(const Json& report, const bench::PromptSet& prompts, int budget = kDefaultArmBudget);

// ---- plant ----
struct PlantOutput {
    Json result;  // transform, level, seed, output_sha256, labels [{type, track, bar, beat}], label
    Composition output;
};
// Every transform `plant` accepts, in order: the seven MG-675 motif transforms (analysis::plantTransforms()) and the chore
// C57 copy types (analysis::copyTransformNames(): exact, section_transplant). The `lab plant` catalog enum.
const std::vector<std::string>& plantTransformNames();
Result<PlantOutput> plant(const Composition& song, const std::string& songId, const std::string& transform, int level, std::uint64_t seed);

// ---- detect ----
struct MotifSource {
    std::optional<Json> label;  // a planted-label document: the motif is its source notes
    std::string track;          // or a track window: track name, 1-based bar, bar count
    int bar = 0;
    int bars = 0;
};
// Errors: lab.usage.detector, lab.motif, development.bad_motif, development.no_top_voice.
Result<Json> detect(const Composition& song, const std::string& detector, const MotifSource& motif);

// ---- rank ----
// objectives: empty = bench::fitnessMetrics() with sense more, weight 1; else "id[:more|less][:weight],...".
// Errors: lab.usage.ranker, lab.usage.objectives, lab.pool (no candidates), ranking.*.
Result<Json> rank(const std::vector<std::pair<std::string, Composition>>& candidates, const std::string& ranker, const std::string& objectives);
// MG-1551: weightProfile ranks with a genre weight profile's weights (sense more, weights > 0) and discloses it
// (weight_profile, summary); previousObjectives / previousProfile rank the same metric values under an earlier setting
// and add previous, current_order and rank_reversals. Errors as rank, plus lab.usage.weight_profile, lab.usage.previous.
inline constexpr const char* kWeightProfileLabel = "developer preference, not a quality score";
struct RankPresentation {
    std::string weightProfile;
    std::string previousObjectives;
    std::string previousProfile;
};
Result<Json> rank(const std::vector<std::pair<std::string, Composition>>& candidates, const std::string& ranker, const std::string& objectives,
                  const RankPresentation& presentation);

// MG-2138: checks the ranks of a saved rank answer (`saved`: the envelope or its result) against the pool as it is now
// (`members` and `excluded` as in the rank answer). One row per rank: {rank, id, state}, for a current rank also file,
// seed and sha256, for a stale one the reason: not_in_pool, does_not_compile, song_changed or seed_changed. Error
// lab.rank_result: not a rank answer, another ranker, a candidate or a rank twice, or a rank without a pool entry.
Result<Json> resolveRanks(const Json& saved, const std::string& ranker, const Json& members, const Json& excluded);

// ---- critic ablation, critique loop, QD ----
// Seeds seed, seed+1, ... (count 1..64); budget 1..100000. Errors: lab.usage.*, critic.*.
Result<Json> criticAblation(const Composition& song, std::uint64_t seed, int budget, int seeds);
// mode loop: the critique iteration (rounds 1..8, offline critic); mode a1: the MG-281 A1 refinement with the budget.
// Errors: lab.usage.mode, lab.usage.rounds, lab.usage.budget, orch.*, critic.*.
Result<Json> critiqueLoop(const mgl::Project& project, const std::string& mode, std::uint64_t seed, int rounds, int budget);
// MG-1551: a1 also reports changed_notes (added, removed, changed, total between the song and the refined song, by the
// MG-498 note diff) and summary lines; at total 0 a regenerate_offer naming the same song at the next compile seed.
struct RefineSource {
    std::string songPath;          // as given on the command line
    long long compileSeed = 0;     // the compile seed the song was realised with
};
Result<Json> critiqueLoop(const mgl::Project& project, const std::string& mode, std::uint64_t seed, int rounds, int budget,
                          const RefineSource& source);
// method quality_diversity | novelty | crowding; evaluations 1..100000. Errors: lab.usage.method, diversity.*.
// MG-1245: optional approved references and policy (see evo::CompositionSearchOptions); none = unchanged output.
Result<Json> qd(const Composition& song, const std::string& method, int evaluations, std::uint64_t seed,
                const std::vector<analysis::ScreenSource>& references = {},
                evo::ReferencePolicy policy = evo::ReferencePolicy::Flag);

// ---- retry ----
// script: the mg.mock_script v1 document (authored replies, optional fault schedule). Limits as ws::RetryLimits.
// Errors: lab.script, ws.retry.limits.
Result<Json> retry(const Json& script, int automaticAttempts, int maxAttempts);

// MG-3466: the top voice of a note list (highest note per onset, onset order, zero-length notes dropped); of notes with
// one onset and pitch the first in the input is kept. Pure.
std::vector<Note> labTopVoice(std::vector<Note> notes);

}  // namespace mg::labcmd
