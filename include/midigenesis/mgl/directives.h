#pragma once
// MGL plan directive realization (MG-637, research EP-16). Contract:
// specs/637-mg-637-plan-directive-realization/contracts/directives.md.
// ENERGY a TO b, VARIATION, DEVELOPMENT, section TENSION and harmony CADENCE are realized by the compiler with the
// functions below; VOICING, and every case where a realized directive cannot act, are reported by one analysis shared by compile, preview
// (mgl validate, the studio MGL editor, MCP validate) and the plan lint, so every surface shows the same warning.
// Part of mg_core: no Qt, no I/O, deterministic.
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/tension.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {

inline constexpr const char* kNoEffectCode = "mgl.compile.no_effect";

// Linear energy ramp over [s0, s1): e = e0 + (e1 - e0) * (start - s0) / (s1 - s0), clamped to 0..1; every velocity is
// scaled by (0.6 + 0.4 e) / (0.6 + 0.4 e0), rounded and clamped to 1..127. No-op when e0 == e1 or s1 <= s0.
void applyEnergyRamp(std::vector<Note>& notes, Tick s0, Tick s1, double e0, double e1);
// MG-1404: gives the notes that start in the bar [b0, b1) its intensity (the velocity factor of ENERGY, 0.5 changes nothing) and
// polyphony (not for drums): at most that many of them sound together. A held note ends where a new one needs its place; of notes
// that start together the inner ones go first, then the lower one. Other notes are neither counted nor changed.
void applyBarLevel(std::vector<Note>& notes, Tick b0, Tick b1, const BarLevel& level, bool drums);
// MG-1404: what the tracks promise, checked on the finished song: every note is in the DRUM_MAP (mgl.compile.drum_map) and the top line
// makes no step above MAX_LEAP (mgl.compile.max_leap). One warning with the bar for each break, at most 20 of a kind in a track,
// then their total.
std::vector<Diagnostic> trackPromiseDiagnostics(const Document& doc, const Composition& c, const MusicalTimeline& tl);
// MG-1465: the events of a controller over the section [s0, s1): the start value at s0, the end value before s1, on a straight line
// with at most eight events per quarter note and no two equal values in a row. A section without room for two events gets the end value.
std::vector<ControlEvent> controllerCurve(const ControllerCurve& curve, Tick s0, Tick s1, int ppq);
// MG-1519: moves the velocities of each bar so that their mean is the value of the line from `from` in the first bar of the section
// to `to` in its last bar. Louder notes stay louder; where the accents would pass 1..127 they are made smaller until all fit. Notes
// before the section (an upbeat) are a bar of their own with the start value. Starts, lengths and pitches stay.
void applyVelocityCurve(std::vector<Note>& notes, const MusicalTimeline& tl, int startBar, int bars, int from, int to);
// MG-894 section ENERGY velocity factor (docs/mgl/grammar.md, SECTION): every note of a section with `ENERGY a [TO b]`
// gets v' = clamp(lround(v x (0.6 + 0.4 e) / 0.8), 1, 127), e = clamp(a + (b - a) t, 0, 1),
// t = clamp((start - s0) / (s1 - s0), 0, 1) (t = 0 when s1 <= s0). Energy 0.5 is neutral (factor 1): exact no-op when
// a == b == 0.5; a ramp from 0.5 gives the same values as applyEnergyRamp from 0.5.
void applySectionEnergy(std::vector<Note>& notes, Tick s0, Tick s1, double a, double b);
// MG-3759 ENDING HIT on one cell of the last section (no-op on a cell without notes): notes starting at or after `hit` are removed, notes
// sounding over it end at it; then one hit from `hit` to `end` at the loudest velocity of the cell's notes in [barStart, hit) (100 when
// none): drums and percussion kick 36 and crash 49; bass the root of the chord at `hit`; piano, pad, strings, guitar, chords and brass
// every chord tone; the other roles the chord tone nearest their last pitch. Chord tones go to the octave nearest the middle of
// low..high (the nearest to the last pitch for single lines); a tone with no octave in low..high is left out. Without a chord the last
// pitch is held. Returns true when the cell had notes.
bool applyEndingHit(std::vector<Note>& notes, Tick barStart, Tick hit, Tick end, TrackRole role, const std::vector<ChordEvent>& chords, int low, int high);
// MG-3759 ENDING FADE: every note starting in [from, end) gets v' = clamp(lround(v (1 - 0.8 t)), 1, 127), t = (start - from) / (end - from).
void applyEndingFade(std::vector<Note>& notes, Tick from, Tick end);

// VARIATION `amount` (0..1) on one engine cell. Percussive: each velocity moves by rng.range(-r, r), r = round(20 * amount),
// clamped 1..127. Pitched: round(0.5 * amount * n) notes (seeded choice) move to the nearest other pitch within 7
// semitones and [low, high] that is a chord tone of the chord sounding at the note start (a tone of `key`'s scale when no
// chord sounds), preferring a seeded direction; no candidate, or a pitch already starting at the same tick: unchanged.
// Starts, durations and order are kept. No-op when amount <= 0.
void applyVariation(std::vector<Note>& notes, double amount, bool percussive, const std::vector<ChordEvent>& chords, const KeySignature& key,
                    int low, int high, RandomStream rng);

// One statement of a tiled theme: (pitch or rest, length in ticks).
using ThemeItem = std::pair<std::optional<int>, Tick>;

// Statement `statement` (0-based, within one section) of a theme with DEVELOPMENT `development`. Odd statements use the
// developed form: inversion (diatonic mirror around the first pitch), retrograde, retrograde_inversion, augmentation
// (lengths x2), diminution (lengths / 2, at least 1 tick), fragmentation (first ceil(n/2) items). sequential moves every
// statement by (statement mod 3) scale steps. none and unknown values: unchanged. Pitches are folded into 0..127.
std::vector<ThemeItem> developStatement(const std::vector<ThemeItem>& items, std::string_view development, int statement, const KeySignature& key);
// MG-1071: the same, counting into `*folded` (when not null) the pitches that were moved by octaves into 0..127.
std::vector<ThemeItem> developStatement(const std::vector<ThemeItem>& items, std::string_view development, int statement,
                                        const KeySignature& key, int* folded);

// MG-1400: a THEME with its own METER played where the bars have another length. Each written bar of the theme becomes one
// bar of the section: the bar's first item (note or rest) starts on beat 1 and no item sounds past the bar line.
struct ThemeBars {
    Tick written = 0;             // length of one written bar
    std::vector<Tick> barStarts;  // bar starts of the section, then its end
};
// The meter of a theme, its own or the nearest FROM source's; null for phrases and themes without METER.
const MeterStmt* themeMeter(const Document& doc, const std::string& theme);
// Set when `theme` has a METER and at least one bar of the section has another length; otherwise the theme is placed as
// written. A written bar that is not a whole number of ticks also gives nullopt.
std::optional<ThemeBars> themeBars(const Document& doc, const std::string& theme, const MusicalTimeline& tl, int startBar, int bars);
// One statement of a theme starting at the bar start `at`, with new lengths. A bar that is too long is shortened at its
// longest items, the last of equal ones first: by the excess when at least half of the item remains, else by half. A bar
// that is too short gets a longer last item. Items keep their order; none is added or dropped.
std::vector<ThemeItem> regroupBars(const std::vector<ThemeItem>& items, const ThemeBars& bars, Tick at);
// The length (whole notes) a theme of `length` takes in bars of `bar`: one bar for every started written bar.
Rational placedThemeLength(const Document& doc, const std::string& theme, const Rational& length, const Rational& bar);

// Section TENSION (research mismatch item 14): the shared song-engine helper gen::applyTension (generators/tension.h);
// the MGL compiler applies it to ENGINE cells of sections with TENSION, composeSong to sections with a declared tension.
using gen::applyTension;

// One realized CADENCE goal: the last chord span of the goal's harmony bar (every time a section plays that bar) and
// the chord span right before it in the same section (prevStart < 0 when none).
struct CadencePoint {
    std::string type;  // authentic, half, plagal, deceptive
    std::string harmony;
    Tick prevStart = -1;
    Tick start = 0;
    Tick end = 0;
    int root = 0;      // pitch class of the cadence chord's root
    int prevRoot = -1;
    std::vector<int> pitchClasses;  // cadence chord
};
std::vector<CadencePoint> cadencePoints(const Document& doc, const std::vector<ChordSpan>& spans);

// CADENCE on one engine cell's notes. Target pitch classes from the cadence chords: authentic and plagal: the final
// chord's root (the tonic); half: the dominant's root or fifth (scale degrees 5 and 2); deceptive: the tonic (the
// dominant's root + 5), else the final chord's root when the tonic is no tone of it. Lead, Winds and Brass (the line):
// the last note starting in the cadence chord moves to the nearest target pitch in [low, high] and is held to the chord
// end; for authentic and deceptive the note before it (inside the previous chord or the cadence chord) moves to the
// leading tone or scale degree 2 next to the arrival (the one closer to it). Bass: the first note in the cadence chord,
// and for authentic, plagal and deceptive the first note in the previous chord, move to the nearest root pitch.
// Other pitched roles: the notes starting at the cadence chord's onset put the target on top and the root at the
// bottom (two or more notes). Drums and Percussion: unchanged. A pitch already starting at the same tick: unchanged.
void applyCadence(std::vector<Note>& notes, const CadencePoint& cp, TrackRole role, int low, int high);

// MG-4839: what STACCATO, LEGATO, ACCENT, TENUTO and MARCATO in a PATCH are. One text for the compile note, the coverage page and
// the grammar export; docs/mgl/grammar.md says the same.
extern const char* const kMarkOnlyCode;  // "mgl.compile.mark_only", defined in src/mgl/directives.cpp
inline constexpr const char* kMarkOnlyText =
    "a mark for the score and for instruments with key switches; it doesn't change length or velocity. For a short note write a shorter "
    "LENGTH, for an accent a higher VELOCITY.";
// MG-4837: what compile says about a CADENCE that no track realises; the lint picks these warnings out of a compile by it.
inline constexpr const char* kCadenceNotRealised = " is declared but not realised";

// MG-1518: HARMONY VOICING is heard since this feature. The compiler says so in one note and marks the song; a song without the mark
// whose plan has a heard voicing was made before and has other chords.
extern const char* const kVoicingHeardCode;  // "mgl.compile.voicing_heard", defined in src/mgl/directives.cpp beside its emitter
inline constexpr const char* kVoicingHeardText = "VOICING now shapes the chords; songs made before this version sound different";
inline constexpr const char* kVoicingMetadataKey = "mgl.voicing";  // "heard", or absent
// Whether a track of this role plays chords that follow it.
bool followsVoicing(TrackRole role);
// Moves the voices of every chord (notes with the same start and three or more pitch classes) into the named shape. A
// voice is the highest note of a pitch class; lower doubles stay. The shape is built on the close position below the
// highest voice: close; open (second voice from the bottom up an octave); drop2 and drop3 (second or third voice from
// the top down an octave, three voices: the second and the third, MG-2035); spread (lowest voice down an octave). It is tried as it is, an
// octave higher and an octave lower; a chord that then leaves [low, high] or falls on a note that still sounds stays.
// Starts, lengths, velocities and the order of `notes` are unchanged. Returns the number of chords in the named shape.
std::size_t applyVoicing(std::vector<Note>& notes, const std::string& voicing, int low, int high);

// MG-673 (R6-013): target pitch classes of a cadence point (as applyCadence uses them).
std::vector<int> cadenceTargets(const CadencePoint& cp);
// MG-673: whether one pitched cell's notes meet a cadence point after realisation. Lead, Winds, Brass: the last note
// starting in the cadence chord has a target pitch class and lasts to the chord end (or the cell's end); Bass: the
// first note in the cadence chord is the root; other pitched roles: the highest note starting at the chord onset (or
// the first onset in the chord) has a target pitch class. NoNote: no note starts in the cadence chord.
enum class CadenceCheck { Met, Missed, NoNote };
CadenceCheck cadenceMet(const std::vector<Note>& notes, const CadencePoint& cp, TrackRole role, Tick cellEnd);
// MG-2639: the note cadenceMet judges (Lead, Winds, Brass: the last note starting in the cadence chord, the higher on a
// tie; Bass: the first, the lower on a tie; other pitched roles: the highest note of the first onset in the chord). Null
// when no note starts in the cadence chord, the role is not pitched or the chord is empty.
const Note* cadenceDecidingNote(const std::vector<Note>& notes, const CadencePoint& cp, TrackRole role);

// MG-673: kNoEffectCode warnings for declared section TENSION (finite, != 0.5) that the arrangement cannot realise:
// no unmuted ENGINE cell in the section (declared but not realised), or only Drums/Percussion ENGINE cells (realised as
// dynamics only). Path /sections/<i>/tension.
std::vector<Diagnostic> tensionRealisationDiagnostics(const Document& doc, const Arrangement& a);

// Warnings kNoEffectCode, plan order: ENERGY a TO a; VARIATION 0, or VARIATION whose cells play no engine material (theme
// cells, muted or absent sections); DEVELOPMENT NONE, or DEVELOPMENT of a theme no engine-less active cell plays, or whose
// every playing section holds only one statement; HARMONY VOICING that no chord track plays (the compiler also warns when no chord could be voiced); every HARMONY with CADENCE goals.
std::vector<Diagnostic> directiveNoEffectDiagnostics(const Document& doc, const Arrangement& a, const MotifResolution& motifs, const MusicalTimeline& tl);

}  // namespace mg::mgl
