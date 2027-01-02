#pragma once
// Album layer (MG-629). Contract: specs/629-mg-629-album-layer/contracts/album-core.md; research EP-8
// (docs/lab/engineering-plan.md), production strategy section 4 and pilot P0 (docs/lab/ep-pilot/REPORT.md).
// An album = a bible (motifs, harmonic signature, palette, tempo band, key set) and an ordered track list with arc
// slots. Strict schema "mg.album/1" with one canonical byte form; per-track readings (bar-weighted plan ENERGY, notes
// per second, mean velocity and their combined energy); the "classic-v1" arc template check with an energy margin;
// deterministic sequencing (fewest template violations, then key flow, then input order); and the export bundle (one
// .mid and one .mgl per track plus manifest.json) as bytes. Readings and checks are guards, not quality judgements.
// Persistence is ws::AlbumService (workspace/album_store.h). Part of mg_core: no Qt, no network, no file I/O.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/analysis/reprise_mark.h"
#include "midigenesis/composer/autonomous_album_plan.h"
#include "midigenesis/core/daw_layout.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/midi/smf.h"

namespace mg::album {

inline constexpr const char* kAlbumSchema = "mg.album/1";
inline constexpr const char* kExportSchema = "mg.album.export/1";
inline constexpr const char* kArcTemplateClassic = "classic-v1";
// MG-695 order profiles (lower score is better): classic-v1, rise-v1, arch-v1 (see orderProfiles()).
inline constexpr const char* kOrderProfileRise = "rise-v1";
inline constexpr const char* kOrderProfileArch = "arch-v1";
inline constexpr double kDefaultMargin = 0.05;
inline constexpr double kMaxMargin = 0.25;
inline constexpr std::size_t kMaxTracks = 16;
inline constexpr std::size_t kMaxMotifs = 8;
inline constexpr std::size_t kMaxPalette = 32;  // MG-3538: as many as a song may have layers
inline constexpr std::size_t kMaxKeys = 6;
inline constexpr std::size_t kMaxTitleBytes = 128;
inline constexpr std::size_t kMaxConceptBytes = 2000;
inline constexpr std::size_t kMaxMotifBytes = 400;
inline constexpr std::size_t kMaxSignatureBytes = 64;
inline constexpr std::size_t kMaxAlbumBytes = 12288;  // canonical bytes (the revision event payload is <= 16 KiB)
inline constexpr std::size_t kExhaustiveLimit = 8;    // exhaustive sequencing up to 8 tracks (40320 orders)
inline constexpr double kNotesPerSecondFull = 32.0;   // notes per second that count as full density (P0 max 22.6)
inline constexpr int kMinTempo = 20;
inline constexpr int kMaxTempo = 300;

struct Motif {
    std::string name;  // [A-Z][A-Z0-9_]{0,31}, unique
    std::string mgl;   // MGL THEME body, e.g. "MOTIF A4 D5; RHYTHM 1/4 1/4"; 1..400 printable ASCII, must parse
    bool operator==(const Motif&) const = default;
};

struct PaletteEntry {
    std::string part;  // [a-z0-9_-]{1,32}, unique
    int program = 0;   // General MIDI 0..127
    bool operator==(const PaletteEntry&) const = default;
};

inline constexpr std::size_t kMaxRepriseMarks = 16;       // MG-3338
inline constexpr std::size_t kMaxRepriseNoteBytes = 200;  // MG-3338
inline constexpr int kMaxRepriseBar = 2048;              // MG-3338

struct TempoBand {
    int minBpm = 60;
    int maxBpm = 180;
    bool operator==(const TempoBand&) const = default;
};

struct Bible {
    std::vector<Motif> motifs;           // 0..8
    std::string harmonicSignature;       // "" or '-'-separated roman numerals, <= 64 bytes
    std::vector<PaletteEntry> palette;   // 0..16
    TempoBand tempoBand;                 // 20..300, min <= max
    std::vector<std::string> keys;       // 1..6 album keys ("D major"), unique
    bool operator==(const Bible&) const = default;
};

// Arc slots: opener | up | down | closer | unassigned.
// MG-4154: the song's own values, read when add-track stored the song (JSON "song", written only when known, so albums
// stored before keep their canonical bytes). Contract: specs/4154-mg-4154-album-keeps-planned-values/contracts.
struct SongValues {
    std::string key;       // album key: the song's KEY line (or its declared key)
    int tempo = 120;       // 20..300: its first TEMPO line (or its tempo at the start)
    double energy = 0.5;   // 0..1: plan energy estimate
    std::string revision;  // "rev_..." of the song version the values were read from
    bool operator==(const SongValues&) const = default;
};

struct Track {
    std::string id;     // [a-z0-9][a-z0-9-]{0,31}, unique
    std::string title;  // 1..128 bytes
    std::string key;    // album key
    int tempo = 120;    // planned, 20..300
    double energy = 0.5;  // planned, 0..1
    std::string slot = "unassigned";
    std::optional<std::string> branch;  // "brn_..." id of the song branch holding the music
    // MG-3826: what the slot wants of its song beside key, tempo and energy. Written only when stated, so albums without
    // them keep their canonical bytes. Values and check: midigenesis/composer/album_slots.h.
    std::optional<std::string> brightness;    // dark | middle | bright
    std::optional<std::string> metre;         // "4/4"
    std::optional<std::string> formTemplate;  // JSON "form_template": id of a form template
    std::optional<int> bars;                  // 1..2048
    std::optional<std::string> motif;         // name of a bible motif
    std::optional<std::string> transform;     // form of that motif: prime, inversion, ...
    // MG-4154: key, tempo and energy above stay the plan; the song's values are kept here (only with a branch).
    std::optional<SongValues> song;
    bool operator==(const Track&) const = default;
};

struct Album {
    std::string title;
    std::string albumConcept;  // JSON "concept"
    Bible bible;
    std::string arcTemplate = kArcTemplateClassic;  // any order profile name (MG-695); selects the arc check rules
    double margin = kDefaultMargin;
    std::vector<Track> tracks;  // album order, 0..16
    // MG-695: the order profile chosen for the arc baseline; absent = no profile chosen (JSON "order_profile", written
    // only when set, so albums without it keep their canonical bytes). Never filled in by default.
    std::optional<std::string> orderProfile;
    // MG-759: the song-to-song relation plan (mg.album.relations/1, JSON "relations", written only when set, so albums
    // without it keep their canonical bytes). validateAlbum checks its shape; the pair count is checked when the
    // relations are measured (so adding a track never makes a stored album invalid).
    std::optional<RelationPlan> relations;
    // MG-3542: the DAW lane layout of every song (JSON "lane_layout", a full mg.daw_layout document, so a later change of the
    // file it came from does not reach the album). Written only when set: albums without it keep their canonical bytes.
    std::optional<exporter::LaneLayout> laneLayout;
    // MG-3338: passages that return in a later song on purpose (JSON "reprise_marks", written only when there is one, so
    // albums without marks keep their canonical bytes). At most kMaxRepriseMarks; a program without them refuses the album.
    std::vector<analysis::RepriseMark> repriseMarks;
    bool operator==(const Album&) const = default;
};

// ---------------- schema ----------------
// Errors: ws.album.schema, ws.album.field (unknown or missing field, wrong type, arc_template not an order profile),
// ws.album.text, ws.album.track, ws.album.bible, ws.album.key, ws.album.size, ws.album.order_profile (MG-695:
// order_profile not an order profile), ws.album.relations.* (MG-759: the relation plan, see autonomous_album_plan.h),
// ws.album.lane_layout (MG-3542: the stored layout is not valid), ws.album.reprise.{count,field,duplicate} (MG-3338).
Status validateAlbum(const Album& a);
Result<Album> albumFromJson(const Json& j);
Json albumToJson(const Album& a);
Json repriseMarkToJson(const analysis::RepriseMark& m);  // MG-3338
std::string canonicalAlbum(const Album& a);  // albumToJson(a).dump()
std::string albumHash(const Album& a);       // SHA-256 hex of the canonical bytes
bool isArcSlot(std::string_view slot);

// ---------------- keys ----------------
struct AlbumKey {
    int tonic = 0;     // pitch class 0..11
    std::string mode;  // lowercase mode name
    int fifths = 0;    // position of the relative major on the circle of fifths, -5..6
};
// "<tonic> <mode>": tonic A-G with optional '#' or 'b'; mode major|minor|ionian|dorian|phrygian|lydian|mixolydian|
// aeolian|locrian. Errors: ws.album.key.
Result<AlbumKey> parseAlbumKey(std::string_view text);
std::string albumKeyName(const mgl::KeySpec& key);  // MGL KEY D_MAJOR -> "D major"
int keyFlowDistance(const AlbumKey& a, const AlbumKey& b);  // shortest steps around the circle of fifths, 0..6

// ---------------- readings ----------------
struct TrackReadings {
    std::string trackId;
    bool measured = false;                  // false: planned values only (no song version)
    std::optional<double> planEnergy;       // bar-weighted plan ENERGY (sections without ENERGY count 0.5)
    std::optional<double> notesPerSecond;   // every note of every track over the song length
    std::optional<double> meanVelocity;
    double energy = 0.5;                    // combined (see combinedEnergy)
    int tempo = 120;
    std::string key;
    std::string form;                       // section types joined by '-'
    bool keyPlanned = false;                // MG-4154: a measured track whose key is only the planned one (JSON key_source)
    double seconds = 0.0;
    std::size_t notes = 0;
};
std::optional<double> planEnergyOf(const mgl::Document& plan);
// Mean of the available components among planEnergy, min(notesPerSecond / 32, 1) and meanVelocity / 127.
double combinedEnergy(const TrackReadings& r);
// Measured readings of a produced track: score notes/time; plan (attached or detached reference) for plan ENERGY,
// tempo, key and form, falling back to the score and then to the track's planned values. MG-4154: without a plan the
// key is the score's declared key, then the stored song key, then the track's key, marked keyPlanned when a plan is there
// (then the track's key is the plan's; on an older track from a song file it is the song's own).
TrackReadings measuredReadings(const Track& t, const Composition& score, const mgl::Document* plan);
TrackReadings plannedReadings(const Track& t);  // energy = planned energy

// MG-4154: planned values beside the song's values of one track. `planned` is absent ("unknown") for a track that has a
// song but no stored song values: before MG-4154 add-track wrote the song's values over the plan, so the stored values
// are the song's. `differs` names "key" (not the same album key) and "tempo" (other whole BPM); energy is never named.
struct PlannedValues {
    std::string key;
    int tempo = 120;
    double energy = 0.5;
};
struct PlanEntry {
    std::string trackId;
    std::optional<PlannedValues> planned;  // absent = unknown
    std::optional<PlannedValues> song;     // absent = no song yet
    std::optional<std::string> songVersion;  // the version the song values were read from; absent = unknown
    std::vector<std::string> differs;
    // MG-4154 (third reading): why a track that has a song shows no song values ("the song declares no key", "the song
    // could not be read"); set by AlbumService::planEntries. JSON song_note, only when set.
    std::optional<std::string> songNote;
};
PlanEntry planEntry(const Track& t);
Json planEntryToJson(const PlanEntry& e);  // {track, planned|"unknown", song?, song_version?, differs}
std::string planEntryLine(const PlanEntry& e);  // "plan two: planned G major 110 0.60 | song G major 114 0.60 (rev_...) | differs: tempo"
// MG-4154 (reading b): a song's own key, tempo and energy, read as `studio album add-track` reads them: the plan's KEY, its
// first TEMPO (else 120) and its energy estimate (else 0.5); without a plan the score's declared key and its tempo at the
// start (energy 0.5). Nothing when neither declares a key. The values are read as they are, never rounded to what an album
// can hold (see albumCannotHold).
std::optional<SongValues> songValuesOf(const Composition& score, const mgl::Document* plan, std::string revision);
// MG-4154 (research reading 2): why an album cannot store these song values (a key outside the album's keys, a tempo
// outside 20..300), or empty when it can. A run that stores song values leaves them out for such a track and says so.
std::string albumCannotHold(const SongValues& v);
// The plan entry of a track stored before MG-4154 (a song, no stored song values) whose song was read now: the song's
// values from `now`, the plan unknown (such an album may hold either); when its song cannot be read, the stored values
// as planned and no song values. A track whose song values the album cannot hold (albumCannotHold) was stored with the
// plan only, so its stored values are the plan and `now` the song. Other tracks: planEntry(t). For lists in the window,
// `midigenesis_ws album` and `studio album stage`.
PlanEntry planEntryWith(const Track& t, const std::optional<SongValues>& now);
// The values part of an album list line: "song G major, 114 BPM; planned G major, 110 BPM (tempo differs)", "song G major,
// 110 BPM, as planned", "song G major, 114 BPM, plan unknown" or "planned G major, 110 BPM". A plan is never shown as the
// song's value.
std::string trackValuesText(const PlanEntry& e);
Json readingsToJson(const TrackReadings& r);

// ---------------- order profiles (MG-695) ----------------
struct OrderProfile {
    std::string name;
    std::string rule;  // the written scoring rule
};
// classic-v1: failures of the six order-dependent classic rules; rise-v1: steps whose energy falls by more than the
// margin; arch-v1: with p the first highest-energy position, falls (> margin) before p and rises (> margin) after p,
// plus 1 when p is the first or last position of an album of 3 or more tracks.
const std::vector<OrderProfile>& orderProfiles();
bool isOrderProfile(std::string_view name);
// Score (lower is better) of `readings` in the given order; nullopt for an unknown profile name.
std::optional<std::size_t> orderProfileScore(std::string_view name, const std::vector<TrackReadings>& readings, double margin);
// MG-1421: the failure sites of `readings` in the given order: each names the rule and the adjacent pair of positions
// (to = from + 1) where it is judged. Pair rules name their own pair (alternates: the pair after the middle song);
// opener and tempo_peak name the first two songs, closer_calmer and closer_not_weakest the last two, arch_peak_at_end
// the pair that ends on the peak (the first two when the peak opens). The number of sites equals orderProfileScore.
// nullopt for an unknown profile name.
struct OrderFailureSite {
    std::string rule;  // opener | alternates | tempo_peak | closer_calmer | closer_not_weakest | neighbours |
                       // rise_fall | arch_fall_before_peak | arch_rise_after_peak | arch_peak_at_end
    std::size_t from = 0;
    std::size_t to = 0;
};
std::optional<std::vector<OrderFailureSite>> orderFailureSites(std::string_view name, const std::vector<TrackReadings>& readings,
                                                               double margin);

// ---------------- user order profile (MG-1418 AC-3) ----------------
// A musician's own order profile, read from a JSON file:
//   {"schema": "mg.album.order_profile/1", "name": "my-profile",
//    "bands": {"energy_step": [-0.2, 0.3], "tempo_ratio": [0.9, 1.25], "key_distance": [0, 2]}}
// Each band (all optional, at least one) bounds every adjacent pair of an order: energy_step = energy(next) -
// energy(this) (combined energy, 0..1), tempo_ratio = tempo(next) / tempo(this), key_distance = steps around the circle
// of fifths (a pair whose key cannot be read is not checked for that band). Bounds inclusive, low <= high.
// Errors: ws.album.order_profile_file (schema, name, bands).
inline constexpr const char* kUserOrderProfileSchema = "mg.album.order_profile/1";
struct UserOrderProfile {
    std::string name;
    std::optional<std::pair<double, double>> energyStep, tempoRatio, keyDistance;
};
Result<UserOrderProfile> parseUserOrderProfile(const Json& j);
Json userOrderProfileJson(const UserOrderProfile& p);
// Positions p (0-based, pair p..p+1) of `ordered` that break a band; empty when every adjacent pair meets the profile.
std::vector<std::size_t> userOrderProfileBreaks(const UserOrderProfile& p, const std::vector<TrackReadings>& ordered);

// ---------------- arc template ----------------
// MG-4798: NotCounted = an order rule that ran and is shown, and that doesn't fail the album (checkArcForPerson).
enum class Outcome { Pass, Fail, NotApplicable, NotCounted };
std::string_view outcomeName(Outcome o);  // pass | fail | not_applicable | not_counted

struct RuleResult {
    std::string id;
    Outcome outcome = Outcome::Pass;
    bool orderDependent = true;  // false: album findings (tempo_in_band, key_in_set)
    std::size_t failures = 0;    // energy_alternates counts each failing step
    std::string detail;          // the numbers that decided it
};

struct ArcReport {
    std::string arcTemplate;
    double margin = kDefaultMargin;
    std::vector<std::string> order;           // track ids
    std::vector<std::string> slots;           // template slots by position
    std::vector<TrackReadings> readings;      // album order
    std::vector<RuleResult> rules;
    std::size_t violations = 0;               // order-dependent failures
    std::size_t findings = 0;                 // order-independent failures
    int keyFlow = 0;
    bool pass = true;                         // violations == 0 && findings == 0
    std::string orderNote;                    // MG-4798: why the order doesn't count, or that no order passes; empty from checkArc
};

std::vector<std::string> templateSlots(std::size_t n);  // opener, down, up, down, ..., closer
// `readings` in album order (same size as a.tracks). Rules: opener_strongest, energy_alternates,
// tempo_peak_interior, closer_calmer, closer_not_weakest, neighbours_distinct, tempo_in_band, key_in_set. For an
// arc_template other than classic-v1 (MG-695) the six order-dependent rules are replaced by one rule
// "<profile>_order" whose failures are the profile score.
ArcReport checkArc(const Album& a, const std::vector<TrackReadings>& readings);
inline constexpr const char* kOrderNotCountedText =
    "the order isn't counted: classic-v1 is shown for information and never fails an album";
// MG-4798: the profile that the person chose (order_profile), else the arc_template.
const std::string& orderProfileInForce(const Album& a);
// The report of the two `album check` commands: checkArc under orderProfileInForce. classic-v1 (the default, or named)
// never fails an album: its order rules are not_counted. When the order fails and no other order would pass, it says so.
ArcReport checkArcForPerson(const Album& a, const std::vector<TrackReadings>& readings);
Json arcReportToJson(const ArcReport& r);

struct SequenceResult {
    std::vector<std::size_t> order;  // indices into the album's tracks, in the chosen order
    std::string method;              // exhaustive | local_search
    std::size_t evaluated = 0;       // orders evaluated
    ArcReport report;                // of the chosen order
};
// Deterministic: fewest order-dependent violations (the score of orderProfileInForce, MG-4798), then smallest key flow, then the earliest order in input-index
// lexicographic order. Exhaustive for <= 8 tracks; above, best-improvement pairwise swaps from a constructive order.
SequenceResult sequenceAlbum(const Album& a, const std::vector<TrackReadings>& readings);
Album applySequence(const Album& a, const SequenceResult& s);  // reordered, slots assigned by position
Json sequenceToJson(const Album& a, const SequenceResult& s);

// ---------------- export ----------------
struct ExportTrackInput {
    std::optional<Composition> score;     // the track's song version (absent: ws.album.export_track)
    std::optional<mgl::Document> plan;    // attached plan or detached reference (absent: ws.album.export_plan)
    std::string revision;                 // "rev_..." of the exported song version
};
struct ExportFile {
    std::string name;   // NN-slug.mid | NN-slug.mgl | manifest.json
    std::string bytes;
    std::string sha256;
    midi::SmfExportReport midiReport;  // MG-830: rewrites and approximated keys of a .mid file (empty for .mgl and manifest)
};
std::string trackFileStem(std::size_t position, const Track& t);  // position 1-based, "01-ignition"
// One .mid and one .mgl per track in album order, then manifest.json. `inputs` parallel to a.tracks. Errors:
// ws.album.export_track, ws.album.export_plan, ws.album.export (MGL formatting failed), ws.album.size (no tracks).
Result<std::vector<ExportFile>> exportBundle(const Album& a, std::string_view revisionToken,
                                             const std::vector<ExportTrackInput>& inputs, const ArcReport& report);

}  // namespace mg::album
