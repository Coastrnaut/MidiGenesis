#pragma once
// MG-669 (R6-008): the near-literal originality screen as a product instrument. One report builder over the shipped
// MG-085 `screenOriginality` (unchanged; this is its product caller, claims-code item 8, RP-168), used by the studio
// command `studio screen`, the MCP tool `score.screen` and the bundle export (`originality_screen.json`). The report
// always names the detector and its version, the threshold with its calibration status, and every compared source with
// its label and declared provenance (stored here, since the engine corpus keeps fingerprints only), and states that it
// is a near-literal screen, not a judgement of overlap risk or merit. Read-only, deterministic, offline, Qt-free.
// Contract: specs/669-mg-669-originality-screen-as-a-product-command/contracts/screen.md.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/analysis/similarity_representations.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kScreenSchema = "midigenesis.originality_screen/1";
inline constexpr const char* kScreenReferencesSchema = "midigenesis.screen_references/1";
inline constexpr const char* kScreenDetectorName = "near_literal_ngram";
inline constexpr const char* kScreenDetectorVersion = "mg-085/1";  // bump with any change to the MG-085 fingerprint
inline constexpr int kScreenNgram = 6;
inline constexpr double kScreenDefaultThreshold = 0.35;
inline constexpr std::size_t kMaxScreenSources = 64;
// MG-1243 absolute shared-run rule: a run of exactly shared notes is flagged when it has at least this many notes and
// lasts at least this many quarter-note beats (two 4/4 bars), whatever share of the reference it is.
inline constexpr int kScreenRunMinNotes = 6;
inline constexpr int kScreenRunMinBeats = 8;
inline constexpr const char* kScreenRunVersion = "mg-1243/1";
// MG-2633: the all_voice mode locates copied voice runs (song track and voice, reference track and voice, both spans)
// and keeps at most this many located voice pairs (the rest are counted as dropped).
inline constexpr std::size_t kScreenMaxVoiceLocations = 64;
inline constexpr std::size_t kMaxScreenLabelBytes = 128;
inline constexpr const char* kScreenStatement =
    "Near-literal screen: it finds melodic n-grams that the song shares with the given reference sources only. It is "
    "not a judgement of overlap risk or merit.";

// One melodic line: the highest note at each onset of one pitched (not drum or percussion) track.
struct ScreenLine {
    std::string track;
    std::vector<Note> melody;
};

struct ScreenSource {
    std::string label;       // 1..128 bytes, unique within one screen
    std::string provenance;  // "original" or "approved:<note>" (anything else is refused by the engine corpus)
    Json identity;           // optional {file, sha256}; copied into the report when it is an object
    std::vector<ScreenLine> lines;
    // MG-1241: the whole reference song when it is known (the studio command keeps it); the all_voice mode screens
    // every voice of it. Without it the all_voice mode builds a song of one track per line above.
    std::optional<Composition> score;
    // MG-3807: what the person states about the reference, each one line of at most 128 bytes. Without a version the
    // report gives the sha256 of the screened notes; without an approver it says so.
    std::string version = {};
    std::string approvedBy = {};
    // MG-4009: ticks per quarter note of `lines`, 1..32767 (else error screen.ppq). Without it the grid of `score` counts, and without
    // a score 480 is assumed. Beside a score it must be the score's own. The report names it as `ppq` with `ppq_source`: stated, assumed,
    // or song. notesGiven: the notes came as a list, so a score built from them is not named as the source.
    std::optional<int> ppq = {};
    bool notesGiven = false;
};

// MG-4009: the grid that counts for this source (see ScreenSource::ppq).
int screenReferencePpq(const ScreenSource& s);

// MG-1241: screen mode. top (default) = the MG-669 top-line screen unchanged; all_voice = also the MG-743 interval
// and contour representations over every MG-687 voice line of candidate and reference, one entry per representation.
// Contract: specs/1241-mg-1241-all-voice-rhythm-invariant-screen-mode/contracts/screen-all-voice.md.
// MG-3806: combined = all tracks read together, a hit only when a passage reaches the stated minimum span
// (originality_spans.h). Contract: specs/3806-mg-3806-originality-screen-all-voices-and-spans/contracts/combined-screen.md.
// MG-3382: its report also says per reference whether a passage was found under the global threshold (local_summary).
enum class ScreenMode { Top, AllVoice, Combined };
const char* screenModeName(ScreenMode m);  // top | all_voice | combined
std::optional<ScreenMode> screenModeFromName(std::string_view name);

struct ScreenOptions {
    ScreenMode mode = ScreenMode::Top;
    // MG-1242: optional background corpus (same label and provenance rules as sources, at most 64 pieces). With it,
    // every match also carries weighted_overlap, n-gram weight 1 + ln((N + 1) / (df + 1)); without it the report's
    // weighting block says status absent. Contract:
    // specs/1242-mg-1242-commonness-weighted-overlap-in-the-screen-report/contracts/screen-weighting.md.
    // MG-3383: every match then also carries classification, which says whether its shared material is a common pattern of
    // the background or a near copy. Contract: specs/3383-mg-3383-full-review-group-draft-07d/contracts/classification.md.
    std::vector<ScreenSource> background;
    // MG-3806: add the piano-roll similarity `baseline` to the report (the bundle's originality_screen.json sets it; the
    // combined mode always has it).
    bool baseline = false;
    // MG-2304: screen only these candidate tracks (exact, case-sensitive, unique, 1..32 names of 1..128 bytes; the
    // references stay whole) and, in all_voice only, only these representations (unique). Either one adds
    // `restricted_to` {tracks, features} to the report; with both empty the report is unchanged. Errors: screen.tracks,
    // screen.unknown_track, screen.no_pitched_track, screen.features (duplicate), screen.features_mode.
    std::vector<std::string> tracks;
    std::vector<SimRepr> features;
    // MG-2417: add `reference_set` {count, sources [{label, provenance, version}] sorted by label, digest
    // "sha256:<hex>" over the lines "label TAB provenance TAB version LF" in that order, threshold, threshold_status};
    // the version is the stated one, else the sha256 of the screened notes. Off: the report is unchanged.
    bool recordReferenceSet = false;
    // MG-2634: screen only the notes whose onset lies in bars firstBar..lastBar (1-based, inclusive; 0..0 = the whole
    // song), together with `tracks` above. With a bar range the report adds `scope` {tracks [names, empty = all], bars
    // [first, last]}; a scope with no notes gives outcome not_screened and scope.reason. Error: screen.scope (a first bar
    // below 1 or after the last, or bars outside the song); nothing is screened.
    int firstBar = 0;
    int lastBar = 0;
    // MG-2634: the error_rates block adds the 95% Wilson interval of every published rate (originality_error_rates.h).
    bool uncertainty = false;
    // MG-2634: add `detector_comparison` (detector_comparison.h): every subsystem's own verdict per reference and the
    // conflicts. Off: the report is unchanged.
    bool compareDetectors = false;
};
inline constexpr std::size_t kMaxScreenTracks = 32;  // MG-2304

// The lines the screen compares: the top line of every pitched track, in track order (tracks without notes skipped).
std::vector<ScreenLine> screenLinesOf(const Composition& c);

// The outcome of a report, one of five (MG-5009, contract: specs/5009-mg-5009-originality-nothing-compared/contracts/outcomes.md):
//   hit               a rule of the mode found a shared passage
//   clear             no hit, and every reference was compared
//   not_all_compared  no hit, and at least one reference could not be compared
//   not_compared      references were given and none could be compared
//   not_screened      no reference, or no screened note starts in the chosen bars
// A reference is compared when a rule of the mode fits a line on both sides. The others stand in `left_out` [{source, reason, text}],
// in the given order; without any the key is absent.
//
// The report (schema kScreenSchema). `callerThreshold`: false = the default 0.35, status "uncalibrated"; true = a
// value given by the caller, status "caller_set". Errors: screen.threshold (not in (0, 1]), screen.sources (more than 64), screen.label (empty, longer
// than 128 bytes or duplicate), screen.provenance (not original/approved:..., from the engine corpus rule),
// screen.ppq (MG-4009), screen.reference_record (MG-3807: a version or approver that is not one line of at most 128 bytes). Every report
// names the measured error rates of its mode (originality_error_rates.h).
Result<Json> originalityScreenJson(const Composition& candidate, const std::vector<ScreenSource>& sources,
                                   double threshold = kScreenDefaultThreshold, bool callerThreshold = false);
// The same report with options (the overload above uses default options). Every report names its `mode`.
Result<Json> originalityScreenJson(const Composition& candidate, const std::vector<ScreenSource>& sources, double threshold,
                                   bool callerThreshold, const ScreenOptions& options);

}  // namespace mg::analysis
