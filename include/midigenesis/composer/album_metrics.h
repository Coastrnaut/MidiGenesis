#pragma once
// Cross-track album metrics (MG-630). Contract: specs/630-mg-630-cross-track-album-metrics/contracts/album-metrics.md;
// research EP-9 (docs/lab/engineering-plan.md), production strategy 4.4 and the P0 interval-sequence search
// (docs/lab/ep-pilot/build.py find_motif).
// Motif recurrence: every bible motif becomes an interval shape and is searched in every non-drum track of every
// produced album track (top note per onset) in four forms - prime, inversion, retrograde, retrograde inversion - at any
// transposition. Pitch matching is exact in semitone intervals (MGL TRANSPOSE and INVERT are chromatic); rhythm never
// decides a hit and is only labelled: exact (same inter-onset ticks), scaled (one common factor, e.g. AUGMENT 2) or free.
// Each hit carries the MG-615 played-theme id of its first note. Curves: energy, plan energy, tempo and density (notes
// per second) over the album order from the MG-629 readings, with differences, direction string, peak, trough, range
// and direction changes. All values are guards or descriptors, never quality scores. Part of mg_core: no Qt, no
// network, no file I/O; read-only and deterministic.
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"

namespace mg::album {

inline constexpr const char* kAlbumMetricsSchema = "mg.album.metrics/1";
inline constexpr std::size_t kMinMotifNotes = 3;   // pitched notes needed to search a motif (2 intervals)
inline constexpr std::size_t kMaxExampleHits = 8;  // hits kept as examples per motif and track
inline constexpr double kFlatEpsilon = 1e-9;       // |difference| <= this is a flat step "="

enum class MotifForm { Prime, Inversion, Retrograde, RetrogradeInversion };
enum class RhythmMatch { Exact, Scaled, Free };
inline constexpr std::size_t kMotifFormCount = 4;
inline constexpr std::size_t kRhythmMatchCount = 3;
std::string_view motifFormName(MotifForm f);      // prime | inversion | retrograde | retrograde_inversion
std::string_view rhythmMatchName(RhythmMatch r);  // exact | scaled | free

struct MotifShape {
    std::string name;
    std::vector<int> pitches;        // MIDI pitches of the pitched notes, rests removed
    std::vector<Rational> onsets;    // whole-note offsets of the pitched notes (rests lengthen the gaps)
    std::vector<int> intervals;      // pitches[i+1] - pitches[i]
    bool searchable() const { return pitches.size() >= kMinMotifNotes; }
};
// Resolves the bible motif's MGL THEME body. Errors: ws.album.bible.
Result<MotifShape> motifShape(const Motif& m);
// The motif as notes at `ppq`: each note lasts until the next pitched onset, the last one a quarter note.
std::vector<Note> motifNotes(const MotifShape& shape, int ppq);

struct MotifHit {
    std::size_t trackIndex = 0;  // album position, 0-based
    std::string scoreTrack;      // name of the song's track holding the hit
    Tick start = 0;
    MotifForm form = MotifForm::Prime;
    int transposition = 0;       // semitones: hit first pitch - first pitch of the form anchored on the motif's first pitch
    RhythmMatch rhythm = RhythmMatch::Free;
    std::string tag;             // MG-615 played theme/phrase id of the first note ("" if untagged)
};

// One searched line per non-drum track (role Drums or channel 9 excluded): the highest note per onset, onset order.
struct SearchLine {
    std::string track;
    std::vector<const Note*> notes;
};
std::vector<SearchLine> searchLines(const Composition& score);
// Every start position of every form in every line (empty if the shape is not searchable).
std::vector<MotifHit> findMotif(const MotifShape& shape, const Composition& score, std::size_t trackIndex);

struct MotifTrackResult {
    std::string trackId;
    bool searched = false;                            // false: no song version
    std::size_t hits = 0;
    std::array<std::size_t, kMotifFormCount> byForm{};
    std::array<std::size_t, kRhythmMatchCount> byRhythm{};
    std::vector<std::string> tags;                    // sorted unique played-theme ids of the hits
    std::vector<MotifHit> examples;                   // first kMaxExampleHits hits
};

struct MotifRecurrence {
    std::string name;
    std::size_t notes = 0;                // pitched notes of the motif
    std::string status;                   // searched | too_short
    std::vector<MotifTrackResult> tracks; // album order
    std::size_t tracksWith = 0;           // tracks with at least one hit
    bool recurring = false;               // tracksWith >= 2
};

struct AlbumCurve {
    std::string id;     // energy | plan_energy | tempo | density
    std::string units;
    std::vector<std::optional<double>> values;       // album order; absent stays absent
    std::vector<std::optional<double>> differences;  // values[i+1] - values[i]; absent if either side is absent
    std::string directions;                          // per step: u (rise), d (fall), = (|diff| <= 1e-9), ? (absent)
    std::optional<std::size_t> peak;                 // 0-based position of the first maximum
    std::optional<std::size_t> trough;               // 0-based position of the first minimum
    std::optional<double> range;                     // max - min over present values
    std::size_t directionChanges = 0;                // sign changes between consecutive u/d steps (= and ? skipped)
};
AlbumCurve albumCurve(std::string id, std::string units, std::vector<std::optional<double>> values);

struct AlbumMetricValue {
    std::string id;
    std::optional<double> value;  // absent: not enough input
    std::string kind;             // guard | descriptor
    std::string detail;
};

struct AlbumMetrics {
    std::string schema = kAlbumMetricsSchema;
    std::vector<std::string> order;  // track ids, album order
    std::vector<MotifRecurrence> motifs;
    std::vector<AlbumCurve> curves;  // energy, plan_energy, tempo, density
    std::vector<AlbumMetricValue> summary;
};

// `readings` and `scores` parallel to a.tracks (nullptr score = no song version). Errors: ws.album.metrics (sizes),
// ws.album.bible (a motif body that does not resolve).
Result<AlbumMetrics> measureAlbum(const Album& a, const std::vector<TrackReadings>& readings,
                                  const std::vector<const Composition*>& scores);
Json albumMetricsToJson(const AlbumMetrics& m);

// MG-2599: the album motif rule. The bible holds 2 or 3 motifs, and every song states at least one of them, in any of
// the searched forms. A song without a version is `not_measured`, never a pass. A hit shows that the interval pattern
// is there; a very short motif can also match by chance (compare with the chance baseline of the motif map).
struct MotifRuleTrack {
    std::string track;
    std::string outcome;              // pass | fail | not_measured
    std::vector<std::string> motifs;  // bible motifs the song states, bible order
};
struct MotifRule {
    std::string outcome;       // pass | fail | not_applicable (no motif in the bible) | not_measured
    std::string motifCount;    // pass (2 or 3 motifs) | fail
    std::size_t motifs = 0;
    std::vector<MotifRuleTrack> tracks;  // album order
};
MotifRule checkMotifRule(const AlbumMetrics& m);
Json motifRuleToJson(const MotifRule& r);

struct AlbumMetricSpec {
    std::string id;         // "album.motif_spread.*" stands for one value per bible motif
    std::string kind;       // guard | descriptor
    std::string formula;
    std::string units;
    std::string direction;  // what a higher value means (never "better")
};
const std::vector<AlbumMetricSpec>& albumMetricSpecs();

// ---------------- MG-695 album checks ----------------
// Contract: specs/695-mg-695-album-checks-palette-signature-arc-baseline-and/contracts/album-checks.md. Every declared
// constraint is checked on the realised tracks: palette and harmonic signature here, tempo band and key set by checkArc,
// motifs by measureAlbum. Guards and descriptions, never quality scores.
inline constexpr std::uint64_t kArcBaselineSeed = 20261203;
inline constexpr std::size_t kArcBaselineSamples = 10000;  // sampled orders above kExhaustiveLimit tracks
inline constexpr double kDupThresholdDefault = 0.5;        // provisional, uncalibrated

// Arc baseline: the album order's score under a chosen order profile against every order (exhaustive up to 8
// tracks) or 10,000 seeded Fisher-Yates shuffles. Percentile = 100 x (orders scoring worse + half the orders scoring
// equal, the observed order included) / orders compared, so a high percentile means few orders beat the album order.
struct ArcBaseline {
    bool scored = false;       // false: no profile chosen ("no profile chosen", no arc test)
    std::string profile;
    std::string rule;
    std::size_t observedScore = 0;
    std::size_t orders = 0;
    std::string method;        // exhaustive | sampled
    std::uint64_t seed = kArcBaselineSeed;
    std::map<std::size_t, std::size_t> distribution;  // score -> orders
    double percentile = 0.0;
    std::size_t bestScore = 0;
    std::size_t worstScore = 0;
    // MG-2673: album positions (0-based) of the first compared order reaching bestScore (exhaustive: lexicographic
    // from the album order; sampled: seed order); empty when no order was compared. Not part of arcBaselineToJson.
    std::vector<std::size_t> bestOrder;
    // MG-1419: competition rank of the album order among the compared orders (1 + orders with a strictly lower score)
    // and the tie count (compared orders with exactly the observed score, minus the album order itself when the
    // comparison is exhaustive). Both read only the distribution, so they never depend on input order. 0 when no order
    // was compared.
    std::size_t rank = 0;
    std::size_t ties = 0;
};
// Profile = `orderProfile`, else a.orderProfile, else no profile. `readings` in album order (size = a.tracks).
// Errors: ws.album.order_profile (unknown name), ws.album.metrics (sizes).
Result<ArcBaseline> arcBaseline(const Album& a, const std::vector<TrackReadings>& readings,
                                const std::optional<std::string>& orderProfile = std::nullopt, std::uint64_t seed = kArcBaselineSeed);
Json arcBaselineToJson(const ArcBaseline& b);

// MG-1421: what separates the chosen order from the next best one, over the same compared orders as arcBaseline.
// Chosen = the album order when its score is at most the best compared score, else ArcBaseline::bestOrder. Next best =
// the first compared order (walk order of arcBaseline) whose score is the lowest compared score above the chosen
// score. The deciding site is the first failure site of the next best order whose (rule, from track, to track) occurs
// more often among its sites than among the chosen order's sites. Advisory and read-only.
struct ArcDecidingPair {
    bool scored = false;   // false: no profile chosen or no order compared
    bool found = false;    // false: no compared order scores above the chosen order
    std::vector<std::size_t> chosen;  // album positions (0-based)
    std::size_t chosenScore = 0;
    bool chosenIsAlbum = false;
    std::vector<std::size_t> next;
    std::size_t nextScore = 0;
    std::string rule;
    std::size_t fromPos = 0;  // album positions of the deciding pair's tracks
    std::size_t toPos = 0;
};
Result<ArcDecidingPair> arcDecidingPair(const Album& a, const std::vector<TrackReadings>& readings,
                                        const std::optional<std::string>& orderProfile = std::nullopt,
                                        std::uint64_t seed = kArcBaselineSeed);
// {chosen_order, chosen_score, chosen_is_album, next_order, next_score, rule, pair{from,to}, statement}; the next-order
// members are null when found is false.
Json arcDecidingPairToJson(const Album& a, const ArcDecidingPair& d);

// Outcomes: pass | fail | not_applicable (nothing declared) | not_measured (no song version).
struct TrackCheck {
    std::string track;
    std::string outcome;
    std::optional<int> bar;  // signature: 1-based bar of the first chord of the match
};
struct PaletteViolation {
    std::string track;  // album track id
    std::string part;   // song track name
    int program = 0;
};
struct AlbumChecks {
    std::string paletteOutcome;
    std::vector<int> programs;  // sorted unique palette programs
    std::vector<TrackCheck> paletteTracks;
    std::vector<PaletteViolation> violations;
    std::string signatureOutcome;
    std::string signature;
    std::vector<TrackCheck> signatureTracks;
};
// Palette: every pitched part (role not Drums/Percussion, channel != 9) of a produced track whose program is not a
// palette program is a violation. Signature: the '-'-separated numerals must occur contiguously in the track's chord
// sequence (time order, each roman reduced to its numeral, consecutive repeats merged). `scores` parallel to a.tracks
// (nullptr = no song version). Errors: ws.album.metrics (sizes).
Result<AlbumChecks> checkAlbumConstraints(const Album& a, const std::vector<const Composition*>& scores);
Json albumChecksToJson(const AlbumChecks& c);
std::string romanNumeral(std::string_view roman);  // "bVII7" -> "bVII", "ii6/5" -> "ii", "viio7" -> "viio"
// The realised chord sequence (roman, onset) in time order: romans read by the theory song adapter from each chord's
// root and quality against the key at its onset, else the stored roman.
std::vector<std::pair<std::string, Tick>> realisedRomans(const Composition& score);

// Duplication screen: every pair of produced tracks in the MG-743 `interval` representation (n 6, voices all) of the
// whole song; flagged when resemblance >= threshold.
struct DuplicatePair {
    std::string a, b;
    bool known = false;
    double resemblance = 0.0, containmentAinB = 0.0, containmentBinA = 0.0;
    bool flagged = false;
};
struct DuplicationScreen {
    std::string outcome;  // clear | flagged | not_applicable (fewer than 2 produced tracks)
    double threshold = kDupThresholdDefault;
    std::string thresholdStatus;  // provisional | caller_set
    std::vector<DuplicatePair> pairs;
    std::vector<std::string> notMeasured;  // tracks without a song version
};
// Errors: ws.album.dup_threshold (threshold outside (0, 1]), ws.album.metrics (sizes).
Result<DuplicationScreen> duplicationScreen(const Album& a, const std::vector<const Composition*>& scores,
                                           std::optional<double> threshold = std::nullopt);
Json duplicationScreenToJson(const DuplicationScreen& d);

// MG-2667 graded timbre consistency (contract: specs/2667-mg-2667-extends-mg-695-album-checks-palette-signature-arc-baseline-a/
// contracts/studio-album-timbre.md). Pitched part = role not Drums/Percussion, channel != 9, at least one note. exact =
// parts whose program is a palette program / parts; family = parts whose GM family (program / 8) is a palette family /
// parts; distance = 1 - exact. A descriptor of the declared palette, never a quality judgement; it changes no check.
struct TrackTimbre {
    std::string track;
    bool measured = false;      // false: no song version
    std::size_t parts = 0;
    std::vector<int> programs;  // sorted unique
    std::optional<double> exact, family, distance;  // absent when parts == 0 or not measured
};
struct AlbumTimbre {
    std::string status;  // measured | not_measured | not_applicable
    std::string reason;
    std::vector<int> palettePrograms, paletteFamilies;
    std::vector<TrackTimbre> tracks;
    std::size_t measured = 0;  // tracks with parts > 0
    std::optional<double> meanExact, meanFamily, minExact, maxExact;
    std::vector<std::string> notMeasured;  // tracks without a song version
};
// `scores` parallel to a.tracks (nullptr = no song version). Errors: ws.album.metrics (sizes).
Result<AlbumTimbre> timbreConsistency(const Album& a, const std::vector<const Composition*>& scores);
Json timbreToJson(const AlbumTimbre& t);  // values rounded to 6 decimals

// MG-1417 album links (contract: specs/1417-mg-1417-album-musician-guard/contracts/album-links.md). The figures, the
// hold-out of declared motifs and the link count are MG-1234's (mg::analysis::albumLinks, lead decision 2026-12-12):
// six notes of one voice line, four steps of interval and timing class. MG-1417 adds the undeclared figures with their
// songs, the linked song pairs and the MG-630 declared-motif recurrence count. A descriptor: nothing here changes the
// album check outcome, the MG-695 results or the autonomous album items.
inline constexpr std::size_t kLinkFigureNotes = 6;
inline constexpr std::size_t kMaxLinkFigures = 8;  // undeclared figures listed; the count covers all of them
struct LinkStep {
    int interval = 0;  // semitones, -12..12
    int rhythm = 0;    // timing class, -6..6
    bool operator==(const LinkStep&) const = default;
};
struct LinkFigure {
    std::vector<LinkStep> steps;      // MG-1234 steps
    std::vector<std::string> tracks;  // album track ids holding the figure, album order
};
struct AlbumLinks {
    std::string status;  // measured | not_applicable (MG-1234 measured nothing)
    std::string reason;  // empty when measured
    std::size_t figureNotes = kLinkFigureNotes;
    std::size_t declared = 0;    // searchable declared motifs found in 2 or more songs (MG-630 recurrence)
    std::size_t undeclared = 0;  // MG-1234 link count: different undeclared figures in 2 or more songs
    std::vector<std::pair<std::string, std::string>> pairs;  // songs sharing a listed figure: earlier first, album order
    bool pairsComplete = true;  // false when MG-1234 lists fewer figures than it counts
    std::vector<LinkFigure> figures;       // first kMaxLinkFigures of MG-1234's order
    std::vector<std::string> notMeasured;  // tracks without a song version
};
// `scores` parallel to a.tracks (nullptr = no song version). Errors: ws.album.metrics (sizes), ws.album.bible (a motif
// that does not resolve).
Result<AlbumLinks> albumLinks(const Album& a, const std::vector<const Composition*>& scores);
Json albumLinksToJson(const AlbumLinks& l);

}  // namespace mg::album
