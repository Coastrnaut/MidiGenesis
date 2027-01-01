#pragma once
// MG-1063 (Round 8 F18-a): the opt-in cross-role rhythm seam. A RhythmGuide is an immutable value copy of the actual
// kick onsets (GM 35/36) over a half-open absolute tick span [spanStart, spanEnd); the guided bass operation
// bi_kick_guided version 1 reads only that guide and the normal strategy input (chords, key, register, span). It
// places a chord-root bass note on every accented kick, keeps other kicks as shared onsets with probability
// (1 - space) and adds round(energy x free) complementary notes per bar on off-beat eighths with no kick. swingNotes
// delays the off-beat eighth of each pair to beat start + round(beat x ratio). Pure C++20, deterministic, Qt-free.
// Contract: specs/1063-mg-1063-rhythm-guide-swing-accents/contracts/rhythm_guide.md.
//
// Provenance: general groove concepts (kick-bass lock, swing ratio); original rules, no transcribed part.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen {

inline constexpr const char* kGuidedBassId = "bi_kick_guided";
inline constexpr int kGuidedBassVersion = 1;
inline constexpr int kGuideAccentVelocity = 100;  // an onset at or above this velocity is an accent

struct GuideOnset {
    Tick tick = 0;
    int velocity = 0;
    bool accent = false;  // on a beat of the time map, or velocity >= kGuideAccentVelocity
};

struct RhythmGuide {
    std::string role = "kick";
    Tick spanStart = 0, spanEnd = 0;  // half-open
    std::vector<GuideOnset> onsets;   // sorted, unique ticks (a duplicate tick keeps the loudest velocity)
};

// Refusals: rhythm_guide.bad_span (end <= start or start < 0), rhythm_guide.bad_tick (a note with a negative start),
// rhythm_guide.empty (no kick note starting inside the span).
Result<RhythmGuide> makeRhythmGuide(const std::vector<Note>& notes, const TimeMap& tm, Tick spanStart, Tick spanEnd);

struct GuidedBassControls {
    double energy = 0.5;  // 0..1: complementary density and velocity
    double space = 0.25;  // 0..1: share of non-accented kicks left without a bass note
    int maxNotes = 0;     // MG-3496: note budget over the span (0 = none, the output of version 1 unchanged)
};

// MG-3496 AC-2: what a note budget took out. Complementary notes go first (latest first), then bass notes on
// non-accented kicks, then on accented kicks (latest first); every dropped kick-shared note is named by its kick.
struct DroppedKick {
    Tick tick = 0;
    bool accent = false;
};
struct GuidedBassReport {
    int budget = 0;
    int droppedComplementary = 0;
    std::vector<DroppedKick> droppedKicks;  // in tick order
};

// bi_kick_guided/1. Refusals: rhythm_guide.bad_control (energy or space outside 0..1, maxNotes < 0),
// rhythm_guide.span_mismatch (guide span != input span), bass_interaction.infeasible (fewer than 2 bars or a register
// under 15 semitones). The budget is applied after every random draw, so the kept notes are those without a budget.
Result<std::vector<Note>> guidedBass(const RhythmGuide& guide, const StrategyInput& in, const GuidedBassControls& controls,
                                     RandomStream& rng, GuidedBassReport* report = nullptr);

// Swing of eighth pairs: an onset exactly half a beat after a beat start moves to beat start + round(beat x ratio);
// a moved note keeps its end when that end is after the new start, else keeps its duration. ratio in [0.5, 0.75].
// Refusals: rhythm.swing_ratio, rhythm.bad_tick (negative start).
Result<std::vector<Note>> swingNotes(const std::vector<Note>& notes, const TimeMap& tm, double ratio);

// ---------------- MG-1064 (F18-b): dynamics curve and articulation ----------------
// Copy-on-success: each returns a new composition; a refusal leaves the caller's composition untouched.
// Contract: specs/1064-mg-1064-dynamics-curve-articulation/contracts/expression.md.
struct VelocityCurvePoint {
    Tick tick = 0;
    double factor = 1.0;  // 0.25..2.0
};
struct VelocityCurve {
    std::vector<VelocityCurvePoint> points;  // strictly increasing ticks; linear between, held before/after
    Tick spanEnd = 0;                        // notes starting in [points.front().tick, spanEnd) are edited
    std::vector<int> tracks;                 // indices of the target tracks (must be unlocked)
};
struct ExpressionReport {
    int edited = 0;
    int clamped = 0;
    int lockedSkipped = 0;
};
// New velocity = clamp(round(old x factor(start)), 1, 127) for every unlocked note of the targets in the span.
// Refusals: dynamics.bad_curve, dynamics.bad_track, dynamics.locked_track, dynamics.zero_velocity.
Result<Composition> applyVelocityCurve(const Composition& c, const VelocityCurve& curve, ExpressionReport* report = nullptr);
// The factor the curve gives at tick t.
double velocityCurveFactor(const VelocityCurve& curve, Tick t);

enum class ArticulationKind { Staccato, Legato };
struct ArticulationRequest {
    int track = -1;
    Tick spanStart = 0, spanEnd = 0;  // notes starting in [spanStart, spanEnd) are edited
    ArticulationKind kind = ArticulationKind::Staccato;
    double ratio = 0.5;  // staccato: duration x ratio, (0, 1]
    Tick overlap = 0;    // legato: ticks past the next onset, 0..60; never into the next same-pitch onset or past spanEnd
};
// Starts and pitches never change. Refusals: articulation.bad_track, articulation.locked_track, articulation.bad_span,
// articulation.bad_ratio, articulation.bad_overlap.
Result<Composition> applyArticulation(const Composition& c, const ArticulationRequest& r, ExpressionReport* report = nullptr);

// ---------------- MG-1065 (F18-c): additive drum pattern unit and additive accents ----------------
// Contract: specs/1065-mg-1065-seven-eight-additive-meter/contracts/additive.md. Deterministic; no random stream.
struct AdditiveDrumSpec {
    std::vector<int> groups{2, 2, 3};  // positive integers; group starts via additiveMeter
    Tick unit = 240;                   // ticks > 0; sum(groups) x unit must equal every requested bar's length
    int startBar = 0;                  // >= 0
    int bars = 1;                      // >= 1
    // MG-3497: closed hats per unit (1..4, default 1 = the pattern as before). The unit (the fineness of the beat) and
    // the hats' density are set apart: more hats never move a kick or snare. unit must divide by it (rhythm.bad_hats).
    int hatsPerUnit = 1;
};
// Kick 36 on every group start (110 on the bar start, 96 others), snare 38 (100) on the last group start of each bar,
// closed hat 42 on every unit (84 on group starts, 66 others; with hatsPerUnit k, k - 1 more hats of 58 evenly inside
// each unit); each hit lasts min(60, unit / k); sorted by start, then pitch.
// Refusals (no output, no 4/4 fallback): gen.bad_meter (empty or non-positive groups, unit <= 0), rhythm.bad_span,
// rhythm.meter_mismatch (names the first mismatching bar).
Result<std::vector<Note>> additiveDrumPattern(const AdditiveDrumSpec& spec, const TimeMap& tm);
// Adds `accent` (0..64) to every note starting exactly on a group start of its bar, clamped to 1..127; other notes,
// onsets and durations unchanged; same meter check on every bar holding a note. Refusals: gen.bad_meter,
// rhythm.meter_mismatch, rhythm.bad_accent, rhythm.bad_tick (a note before tick 0).
Result<std::vector<Note>> applyAdditiveAccents(const std::vector<Note>& notes, const std::vector<int>& groups, Tick unit, const TimeMap& tm,
                                               int accent = 24);

// MG-3497 AC-2: counts read from the notes (never from the request): kicks (35/36), kicks on a group start, snares
// (38/40), hats (42/44/46) and hats on a group start, over the bars the notes touch. Same refusals as the accents.
struct AdditiveHitCount {
    int kicks = 0, kickAccents = 0, snares = 0, hats = 0, hatAccents = 0;
};
Result<AdditiveHitCount> countAdditiveHits(const std::vector<Note>& notes, const std::vector<int>& groups, Tick unit, const TimeMap& tm);

// MG-3497 AC-3: the unlocked hats (42/44/46) of `drums` in the spec's bars are replaced by the spec's closed hats;
// every other note (kicks, snares, toms, locked hats, anything outside the span) is kept exactly, so writing the hats
// again never moves a kick, and no new hat is put on a tick that holds a locked hat. The function sees only the drum
// part; other tracks (bass) are not passed in and cannot change. Same refusals as additiveDrumPattern.
struct AdditiveHatRewrite {
    int replaced = 0;       // unlocked hats removed
    int openReplaced = 0;   // of them open hats (46)
    int pedalReplaced = 0;  // of them pedal hats (44)
    int keptLocked = 0;     // locked hats kept in the span
    int added = 0;          // closed hats written
};
Result<std::vector<Note>> rewriteAdditiveHats(const std::vector<Note>& drums, const AdditiveDrumSpec& spec, const TimeMap& tm,
                                              AdditiveHatRewrite* report = nullptr);

// MG-3497 AC-1: one request (`base`: unit, span, hats per unit, plus optional other parts) under two groupings. Per
// grouping and role (kick, snare, hats, and each named part accented with applyAdditiveAccents) the report gives the
// stated places (offsets in the bar: group starts; the last group start for the snare) and the places read from the
// notes (kick and snare onsets, the louder hats, the onsets whose velocity the accent raised), and whether they agree.
// `differ` names the roles whose places differ between the two groupings.
struct AdditiveRolePlaces {
    std::string role;
    std::vector<Tick> stated, placed;
    bool atStatedPlaces = false;
};
struct AdditiveGroupingComparison {
    std::vector<int> groupsA, groupsB;
    std::vector<AdditiveRolePlaces> a, b;
    AdditiveHitCount countA, countB;
    std::vector<std::string> differ;
};
Result<AdditiveGroupingComparison> compareAdditiveGroupings(const AdditiveDrumSpec& base, const std::vector<int>& groupsA,
                                                            const std::vector<int>& groupsB, const TimeMap& tm,
                                                            const std::vector<std::pair<std::string, std::vector<Note>>>& parts = {});

// ---------------- MG-3496: clauses of MG-1063 (beat delay, kick budget, scoped merge, swing by region, lag) ----------
// AC-1/AC-4: a delay on chosen beats and the swing of the small beats, kept apart. A note starting exactly on one of
// `delayBeats` (1-based beat of its bar; 1 = the downbeat) moves later by delayMs, converted at its own place in the
// tempo map; a note starting exactly half a beat after a beat start is swung as by swingNotes (ratio 0.5 = none).
// A note is in at most one of the two sets; every other note is unchanged. A moved note keeps its end when that end
// is after the new start, else keeps its duration. Locked notes never move. Refusals: rhythm.delay_ms (outside
// 0..60), rhythm.bad_beat (a beat < 1), rhythm.swing_ratio, rhythm.delay_too_long (a delay reaching the next half
// beat), rhythm.bad_tick (negative start).
struct BeatFeelSpec {
    std::vector<int> delayBeats;  // e.g. {1} for the downbeat, {2} for beat 2
    double delayMs = 0.0;
    double swingRatio = 0.5;
};
struct BeatFeelReport {
    int delayed = 0;
    int swung = 0;
    int unchanged = 0;
    int lockedKept = 0;
    std::vector<Tick> delayedFrom;  // original starts of the delayed notes, in note order
};
Result<std::vector<Note>> applyBeatFeel(const std::vector<Note>& notes, const TimeMap& tm, const BeatFeelSpec& spec,
                                        BeatFeelReport* report = nullptr);

// AC-3: a scoped merge. Notes of `part` starting in [spanStart, spanEnd) are replaced by `incoming` (only incoming
// notes starting in the span are taken); locked part notes in the span stay, and an incoming note on the tick of a
// locked note is left out. Every incoming note outside [low, high] is moved by octaves into the range, so the merged
// part keeps its stated range. Refusals: rhythm_guide.bad_span, rhythm_guide.bad_range (0 <= low, high <= 127,
// high - low >= 11 so every pitch class fits).
struct ScopedMergeReport {
    int removed = 0;
    int inserted = 0;
    int folded = 0;          // incoming notes moved by octaves into the range
    int lockedKept = 0;
    int skippedOnLocked = 0;
};
Result<std::vector<Note>> mergeScoped(const std::vector<Note>& part, const std::vector<Note>& incoming, Tick spanStart, Tick spanEnd,
                                      int low, int high, ScopedMergeReport* report = nullptr);

// AC-5: regions with their own swing. Each region [start, end) swings the off-beat eighths of the notes starting in
// it (swingNotes rule). Each region is marked done (moved >= 1) or not done with a reason: "bad ratio", "empty span",
// "overlaps region N" (1-based, an earlier region wins), "every off-beat eighth is locked", "nothing to swing". A region not done leaves its notes as
// they were; the others still apply. Refusal: rhythm.bad_tick (a note with a negative start).
struct SwingRegion {
    Tick start = 0, end = 0;
    double ratio = 0.5;
};
struct SwingRegionResult {
    SwingRegion region;
    bool done = false;
    int moved = 0;
    int lockedLeft = 0;  // locked off-beat eighths that stayed where they were
    std::string reason;  // empty when done
};
Result<std::vector<Note>> swingRegions(const std::vector<Note>& notes, const TimeMap& tm, const std::vector<SwingRegion>& regions,
                                       std::vector<SwingRegionResult>* results);

// AC-6: how late the bass plays against the kick. A bass note is matched to the latest kick (35/36) at or before its
// start within `window` ticks (0 = a quarter of the beat there). The lag is constant when at least two notes match, they are at
// least half of the bass notes or stand at at least half of the kicks, the median is > 0, and every matched distance is within
// 1 tick of the median (sameTicks) or, in milliseconds, within the length of 1 tick of the median. With sameTicks lagTicks is the
// median and lagMs that amount at the first matched kick; else lagMs is the middle of minMs and maxMs.
struct BassLagReport {
    int bassNotes = 0;
    int matched = 0;
    int kicks = 0;                // different kick ticks
    int kicksMatched = 0;
    int kicksWithBassBefore = 0;  // no bass note in the window after the kick, one within less than the window before it
    bool constant = false;
    bool sameTicks = false;
    bool tempoChanges = false;    // between matched notes
    Tick lagTicks = 0;
    double lagMs = 0.0;
    Tick minOffset = 0, maxOffset = 0;
    double minMs = 0.0, maxMs = 0.0;
};
Result<BassLagReport> measureBassLag(const std::vector<Note>& bass, const std::vector<Note>& drums, const TimeMap& tm, Tick window = 0);

// MG-3762: the kick/bass lock as an edit on an existing song that never drops a note. For each kick onset (a drum note
// whose pitch is in kickPitches, de-duplicated), the bass note whose onset is nearest within the window and not already
// on a kick moves its onset onto the kick (ties: the earlier note); a note claimed by two kicks goes to the nearer kick
// (ties: the earlier kick). A move keeps the bass onset order (the new onset lies strictly between the neighbouring
// onsets of the other bass notes, else the note stays) and keeps the note's end (at least one tick long), else its
// length. No note is added, deleted, re-pitched or re-velocitied; only the bass track changes.
// Refusals: kick_lock.bad_window (window outside 1..ppq ticks), kick_lock.bad_pitch (an empty kick pitch list or a
// pitch outside 0..127), kick_lock.no_kicks (no kick note on the drum track).
struct KickLockOptions {
    Tick window = -1;                       // -1: a 32nd note (ppq / 8)
    std::vector<int> kickPitches{35, 36};
};
struct KickLockMove {
    std::size_t index = 0;  // in the bass track's note order
    Tick from = 0, to = 0;
};
struct KickLockReport {
    Tick window = 0;
    int bassNotes = 0;
    int onKickBefore = 0, onKickAfter = 0;
    std::vector<KickLockMove> moved;  // in note order
};
Result<KickLockReport> lockBassToKick(Track& bass, const Track& drums, int ppq, const KickLockOptions& options = {});

}  // namespace mg::gen
