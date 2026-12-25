#pragma once
// Song engine and genre presets (MG-060): prompt-free deterministic arrangement of a complete multitrack song.
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/math.h"

namespace mg::gen {

struct RoleSpec {
    TrackRole role;
    std::string strategy;     // catalog strategy id
    std::string instrument;   // theory::instruments() name; empty = role default
    double minEnergy = 0.0;   // section energy below which the role rests
    std::string name;         // optional track name
    // MG-1068: declared pitch range (recipes). -1 = unchanged (instrument range narrowed by the role's lane).
    int low = -1, high = -1;
};

struct GenrePreset {
    std::string id;
    std::string name;
    std::string description;   // style targets in genre terms only (no artists, no songs)
    double tempoMin, tempoMax, tempoDefault;
    KeySignature defaultKey;
    std::string form;          // form template id
    std::string grammar;       // harmonic grammar genre
    int barsPerChord = 2;
    std::vector<RoleSpec> roles;
    std::string groove = "straight";
    double grooveAmount = 0.0;
    HumanizeOptions humanize;
    std::vector<std::string> styleTargets;  // human-readable documented targets
};
const std::vector<GenrePreset>& genrePresets();
Result<GenrePreset> findPreset(const std::string& id);

// Soft style ranges (research mismatch item 5). Preset ranges (tempo, harmonic rhythm) are conventions, never hard
// limits: a value outside a range is graded by its relative distance from the nearest bound, never rejected.
// rangeDeviation: 0 inside [low, high]; (low - v) / low below; (v - high) / high above (absolute distance when the
// bound is <= 0). softRangePenalty: min(1, deviation / kSoftRangeFullDeviation), so 25% outside costs a full target.
// Checks report a note up to kSoftRangeWarnDeviation (10%, the AI constraint parser's band) and a warning beyond.
inline constexpr double kSoftRangeWarnDeviation = 0.10;
inline constexpr double kSoftRangeFullDeviation = 0.25;
double rangeDeviation(double value, double low, double high);
double softRangePenalty(double deviation);
double tempoRangeDeviation(const GenrePreset& preset, double bpm);

struct ComposeRequest {
    std::string title = "Untitled";
    std::string preset = "progressive_trance";
    std::optional<double> tempo;
    // MG-2550: accelerando end tempo (40..200, else song.bad_tempo): one tempo event at every bar start, rising linearly
    // from tempo at the first bar to tempoEnd at the last. Unset or equal to tempo = one steady tempo (unchanged).
    std::optional<double> tempoEnd;
    std::optional<KeySignature> key;
    int meterNumerator = 4, meterDenominator = 4;
    std::string form;                        // template id or "label:bars,..."; empty = preset form
    std::vector<FormSection> sections;       // explicit sections (override form) e.g. from an AI plan
    // MG-1395: exact length of the song in bars. The sections of the form keep their order and, as closely as groups of
    // 4, 2 or 1 bars allow, their share; each has at least one bar. Outside that range: song.bad_length.
    std::optional<int> totalBars;
    std::vector<TrackRole> roles;            // empty = all preset roles; roles outside the preset need a strategyOverride
    std::map<TrackRole, std::string> strategyOverride;
    // MG-3321: instrument per role (a theory::instruments() name) for the preset roles path; empty = as before.
    std::map<TrackRole, std::string> instrumentOverride;
    // MG-621 amendment 2026-12-03 (second): engine parameter values per role, set by AI-authored requests (the one-step
    // plan sets chord_snap = 1 on the lead). A value is passed only when the role's engine declares that parameter.
    std::map<TrackRole, std::map<std::string, double>> roleParams;
    std::uint64_t seed = 1;
    bool humanize = true;
    std::string velocityArc;  // MG-2116: "" or "phrase" = the four-bar arc (today); "section" = each section softest in its first bar
    // MG-1063 (F18-a): opt-in coordinated route: Drums generated before Bass, each section's bass guided by that
    // section's actual kick (bi_kick_guided/1), bass timing humanization off. false = the exact existing route.
    bool coordinatedKickBass = false;
    // MG-3496 AC-2: on the coordinated route, the most bass notes per section (0 = no budget, the route unchanged); a
    // report note names every kick whose bass note the budget dropped.
    int kickBassBudget = 0;
    // MG-1543 theme reuse (opt-in; false = the exact existing route): on the theme track, every later section with an
    // earlier section's type and bar count restates that section's final notes, moved to its start, with strong-beat
    // notes re-fitted to the chords now under them (MG-621 snap). One report note per restated section.
    bool reuseTheme = false;
    // MG-2024 label material reuse (opt-in; false = the exact existing route): a later section of the same type (label
    // without its trailing number: chorus1, chorus2 -> chorus), bar count, energy, declared tension and template part list
    // as an earlier one takes that section's chords and, in every track, its notes (after groove and humanization, before
    // the lyric and the final-chorus lift). One report note per shared section and per same-type section not shared.
    bool shareLabelMaterial = false;
    // MG-1544 pad and bass guard (opt-in; false = the exact existing route; lead 2026-12-12 21:23): each section of a
    // Pad or Bass track is passed through guardPadBassLine unless the engine that really played it (after any
    // fallback) is declared sustained (StrategyInfo::sustained) or the role is in oneNoteRiff; a Pad is judged by its
    // whole chord. Every repair is listed in ComposeReport::padBassRepairs.
    bool guardPadBass = false;
    // MG-1544: roles whose one-note line is intended (a metal or techno riff); the guard leaves them alone. Stored in
    // packages only when non-empty.
    std::vector<TrackRole> oneNoteRiff;
    // MG-1543 independent bass (opt-in; false = the exact existing route): each Bass section is passed through
    // bassint::independentBassLine (same rhythm, own chord tones); reported per section.
    bool independentBass = false;
    // MG-2073 drums follow the bass (opt-in; false = the exact existing route): after every track is built, each
    // section's kicks are moved to the bass onsets on the eighth-note grid (kicksFollowBass); reported per section.
    bool drumsFollowBass = false;
    // MG-2073 drums follow the parts (opt-in; false = the exact existing route; includes drumsFollowBass): kicks follow
    // the bass, or the chord changes where the bass rests, and the closing fill fits the other parts (drumsFollowParts).
    bool drumsFollowParts = false;
    // MG-1645 (opt-in; false = the exact existing route): in 6/8, 9/8 and 12/8 the pattern engines count dotted beats
    // (Context::compoundBeats). `generate --beats dotted` switches it on; the song keeps it (kBeatsMetadata).
    bool compoundBeats = false;
    // MG-1613 lyric prosody (opt-in; empty = the exact existing route): a lyric with hyphen-split syllables and
    // apostrophe stress marks (lyric_prosody.h). After the song is built, the first lead track gets one note per syllable
    // from the first verse section, stressed syllables on strong beats; report notes say how many were set.
    std::string lyrics;
    // MG-1068 opt-in recipe seam: explicit roles (strategy, instrument, declared range, minimum energy, track name).
    // Empty = the preset roles path, unchanged. Non-empty: exactly these roles (`roles` must be empty, else
    // song.bad_roles); a role with low/high >= 0 passes that range to its engine and, after arrangement, pitched notes
    // outside it are moved by octaves into it (counted in ComposeReport::rangeMoves).
    std::vector<RoleSpec> roleSpecs;
    // MG-1463 final-chorus key lift (semitones, -11..11; 0 = the exact existing route). The last section of type "chorus"
    // and everything after it are lifted: pitched notes starting there (not Drums/Percussion, not channel 10) move by the
    // lift (octave-folded into 0..127), chords starting there are rebuilt from their roman numeral in the lifted key, and
    // one KeyChange is recorded at that section's bar. Errors: song.bad_lift, song.no_final_chorus.
    int finalChorusLift = 0;
    // MG-1530 boundary-aware melody endings (opt-in; false = the exact existing route): after the lyric step, in every
    // section each Lead track's last note moves to the nearest chord tone and is held to the section end (removed and
    // retried on the previous note while it is not longer than the section's median note). The song records
    // metadata melody_endings=boundary; one report note per changed section.
    bool boundaryMelody = false;
    // MG-3844: false (default for a request built in code, so a new song) = the theme track holds no note in a theme
    // section whose energy is below the track's minimum energy (one report note per such section). true = the earlier
    // route, where the theme recurrence also sounded there. New songs only: a stored request records false as
    // "themeEntryEnergy": true, and a stored request without that key (written before MG-3844) reads back as true.
    bool themeBelowEntryEnergy = false;
};

// MG-1544: what the pad and bass guard did in one section (every route that runs the guard reports these).
struct PadBassRepair {
    std::string track, section, engine;  // engine: the one that really played the section
    int startBar = 0, bars = 0;           // 0-based first bar and length of the section (or of the written bars)
    std::vector<std::string> reasons;     // finding codes with their bar and pitch, e.g. "pad_bass.long_run bar 5 pitch 38"
    std::vector<std::string> left;        // findings no repair could remove (locked notes, a range of one pitch); empty = none
};
// "pad_bass_repair: section=verse track=Bass bars=1-8 engine=... reasons=...; ..." (the line `generate` prints)
std::string padBassRepairText(const PadBassRepair& r);
// [{track, section, engine, start_bar (from 1), bars, reasons, left (only when not empty)}]
Json padBassRepairsJson(const std::vector<PadBassRepair>& repairs);

// MG-1544: the guard setting of a song. It is stored with the song (metadata pad_bass_guard = "on", and
// pad_bass_one_note_riff = "Bass,Pad" when named), only when it is on, so a later regenerate, plan compile, pipeline or
// candidate of the same song keeps it without being told again.
inline constexpr const char* kPadBassGuardMetadata = "pad_bass_guard";
inline constexpr const char* kPadBassRiffMetadata = "pad_bass_one_note_riff";
struct PadBassGuard {
    bool on = false;
    std::vector<TrackRole> oneNoteRiff;  // roles whose one-note line is intended
    bool covers(TrackRole role) const;   // on, Pad or Bass, and not named in oneNoteRiff
};
PadBassGuard padBassGuardOf(const Composition& c);
void storePadBassGuard(Composition& c, const PadBassGuard& g);  // off: both keys are removed
// A route's own switch wins; without one the song's stored setting holds.
PadBassGuard padBassGuardFor(const Composition* song, const std::optional<bool>& asked, const std::vector<TrackRole>& oneNoteRiff);
// MG-1544 amendment 005: the switch of a step that may make a new song. `asked` wins; a song that has no note and no stored
// setting (or no song at all) is new and gets `newSongs`; for any other song it is unset, so its stored setting holds.
std::optional<bool> newSongGuard(const Composition* song, const std::optional<bool>& asked, bool newSongs = true);

struct ComposeReport {
    std::vector<std::string> notes;          // human-readable decisions
    // Track name -> the engine that played (MG-4274): the requested one, or, when another one wrote a section, every engine that wrote
    // the track in the order of the sections, joined with ", " (empty: the track is silent). The song's own metadata
    // engine.<track> keeps the requested engine.
    std::map<std::string, std::string> engines;
    // MG-636: sections written by a fallback engine (or left silent) because the requested engine failed there.
    struct Fallback { std::string track, section; EngineFallback detail; int startBar = 0, bars = 0; };  // startBar from 0
    std::vector<Fallback> fallbacks;
    std::map<std::string, int> rangeMoves;  // MG-1068: track name -> notes moved into the declared range (roleSpecs only)
    // MG-1544: one entry per section whose pad or bass line the guard repaired (guardPadBass only).
    using PadBassRepair = gen::PadBassRepair;
    std::vector<PadBassRepair> padBassRepairs;
};

Result<Composition> composeSong(const ComposeRequest& req, ComposeReport* report = nullptr);

// MG-1544 pad and bass degeneracy (contract: specs/1544-mg-1544-generation-engines-musician-guard/contracts/
// pad-bass-guard.md). pad_bass.long_run: a run of equal pitches (start order, ties by pitch) spanning more than the 4
// bars from its start bar. pad_bass.single_pitch_window: an 8-bar window starting at a bar of [startBar, startBar + bars
// - 8] with at least two note starts, all one pitch.
// MG-1543 theme reuse step: the notes of `notes` starting in [fromStart, fromStart + length) moved to toStart, sorted by
// start, with every strong-beat note re-fitted to the chord sounding at its new onset (snapStrongBeatsToChordTones
// inside [low, high]); off-beat notes keep their pitches. `refitted` (optional) counts the moved pitches.
std::vector<Note> restateSection(const std::vector<Note>& notes, const Context& ctx, Tick fromStart, Tick toStart, Tick length, int low, int high,
                                 int* refitted = nullptr);

struct PadBassFinding {
    std::string code;
    int bar = 0;     // absolute bar where the run or window starts
    int pitch = 0;   // the repeated pitch
    int endBar = 0;  // lead 2026-12-12 21:36: the bar after the run's last sounding bar, or the window's end bar
    Tick from = 0, to = 0;  // the run's first start and last end, or the window
};
// wholeChord (pads, lead 2026-12-12): a run is not stuck while other pitches sound with it for at least 3/4 of its
// span (a held chord), and an 8-bar window counts every pitch sounding in it, not only the new starts.
std::vector<PadBassFinding> padBassFindings(const std::vector<Note>& notes, const TimeMap& tm, int startBar, int bars, bool wholeChord = false);
std::string padBassReason(const PadBassFinding& f);  // "<code> bar <1-based bar> pitch <pitch>"
// Returns `notes` unchanged when there is no finding. Otherwise, only in the bars of the findings ([bar, endBar) of each;
// lead 2026-12-12: notes starting elsewhere stay exactly as they were, so a good held chord is not struck again), splits
// notes longer than 2 bars at 2-bar steps, gives a note that continues a same-pitch run already 2 bars old the nearest
// other chord tone (else scale pitch) inside [low, high], then re-pitches the last start of each found single-pitch
// window still left single-pitch, counting held notes as the check does (wholeChord). A new pitch is never the pitch of
// the note that follows it, and the check runs again after each repair so no stuck line is left or
// made beside the repaired bars (MG-1544 follow-up, lead 2026-12-13). Starts, durations and velocities kept.
// Amendment 004: a locked note is never changed, and a finding without an unlocked note of its pitch is not the guard's;
// the check repeats until nothing is found or nothing more can be changed.
std::vector<Note> guardPadBassLine(std::vector<Note> notes, const Context& ctx, int startBar, int bars, int low, int high,
                                   bool wholeChord = false);
// MG-1544 amendment 004: the guard over a whole track, so a line that is only stuck across a section boundary is found
// too. `open` are the notes the engines wrote, `fixed` every other note of the track (kept, locked or authored; read,
// never changed or returned). `spans` say which engine wrote which bars: notes in a span of a sustained engine, or in no
// span, are left alone. Returns `open` repaired; one PadBassRepair is added to `out` for each span that changed or in
// which a finding could not be removed.
struct PadBassSpan {
    std::string section, engine;
    int startBar = 0, bars = 0;
};
struct PadBassTrack {
    std::string name;
    TrackRole role = TrackRole::Bass;
    int low = 0, high = 127;
    std::vector<PadBassSpan> spans;
};
std::vector<Note> guardPadBassTrack(std::vector<Note> open, const std::vector<Note>& fixed, const Context& ctx, const PadBassTrack& track,
                                    const GeneratorRegistry& reg, std::vector<PadBassRepair>& out);
// MG-2073: the kicks (GM 35/36) of `drums` in bars [startBar, startBar + bars) follow `bass`: in a bar where the bass
// has onsets on the eighth-note grid, every such onset gets a kick and a kick elsewhere goes, except the bar's
// downbeat. A bar without such bass onsets and every non-kick note (hats, snares, the closing fill's toms) are
// unchanged. A new kick takes the median velocity of the bar's kicks (100 if none) and duration 60. `changed` counts
// kicks added plus removed.
std::vector<Note> kicksFollowBass(std::vector<Note> drums, const std::vector<Note>& bass, const TimeMap& tm, int startBar, int bars,
                                  int* changed = nullptr);
// MG-2073: what the drums of one section change to follow the parts written before them.
struct DrumFollowCounts {
    int kicks = 0;       // kicks added or removed
    int fillHits = 0;    // fill hits added or removed
    int fillOnsets = 0;  // onsets of the other parts under the fill, all met by a hit afterwards (0 = no fill or no onset)
    int metBefore = 0;   // of those, met by the fill as it was
};
// The drums of bars [startBar, startBar + bars) follow the parts that exist. Bars without a drum note stay silent.
// Kicks: in a bar with bass onsets on the eighth-note grid as kicksFollowBass; in a bar without, every chord that starts
// on that grid gets a kick and the other kicks stay. Fill (only when `closing`, a section followed by another): the toms
// and snares of the last bar from its first tom on. A hit off the eighth-note grid under which no part starts a note is
// removed, every sixteenth-note position where a part starts a note gets a hit, and hits together with a part are 8
// louder. `parts` = the notes of every part that is not drums or percussion. Locked notes are kept as they are.
std::vector<Note> drumsFollowParts(std::vector<Note> drums, const std::vector<Note>& bass, const std::vector<Note>& parts,
                                   const std::vector<ChordEvent>& chords, const TimeMap& tm, int startBar, int bars, bool closing,
                                   DrumFollowCounts* counts = nullptr);
// Notes per bar for a track inside a section (used by tests and analysis).
double sectionDensity(const Composition& c, const Track& t, const Section& s);

// MG-1066: the song engine's role runner steps, shared with arrange::songFromSource (one composer). composeSong calls
// them in the same order as before, so its output bytes are unchanged (MG-1063 parity pins).
struct RoleLane {
    int low = 0, high = 127;  // instrument range narrowed by the orchestration lane when that leaves >= 12 semitones
    int program = 0;          // GM program (0 for drums)
};
RoleLane roleLane(const RoleSpec& rs);
// The strategy input of one role in one section: span, lane, and the engine's declared energy / energy_velocity /
// density parameters from the section energy, then the role parameters (clamped to the engine's ranges).
StrategyInput roleSectionInput(const RoleSpec& rs, const StrategyInfo& info, const Context& ctx, const Section& s, const RoleLane& lane,
                               const std::map<TrackRole, std::map<std::string, double>>& roleParams);
// Section energy velocity scaling: clamp(round(v x (0.75 + 0.35 x energy)), 1, 127).
std::vector<Note> scaleSectionVelocity(const std::vector<Note>& notes, double energy);

}  // namespace mg::gen
