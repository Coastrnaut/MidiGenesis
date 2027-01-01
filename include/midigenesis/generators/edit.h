#pragma once
// Editing operations shared by the studio and CLI (MG-110..MG-113). Every operation honours locks.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/generators/steering.h"

namespace mg::edit {

Tick snapTick(Tick t, Tick grid);  // nearest grid line (grid <= 0 = no snap)

// ---------------- MG-110 note editing ----------------
Result<StableId> addNote(Composition& c, StableId track, Tick start, Tick duration, int pitch, int velocity);
Status moveNote(Composition& c, StableId track, StableId note, Tick deltaTicks, int deltaPitch, Tick snap = 0);
Status resizeNote(Composition& c, StableId track, StableId note, Tick newDuration, Tick snap = 0);
Status setVelocity(Composition& c, StableId track, StableId note, int velocity);
Status deleteNote(Composition& c, StableId track, StableId note);

// ---------------- MG-111 chords ----------------
struct Region { int startBar = 0; int endBar = 0; };  // [startBar, endBar)
// Replaces one chord's symbol (validated) keeping its timing; returns the only region authorised for regeneration.
Result<Region> setChordSymbol(Composition& c, std::size_t chordIndex, const std::string& symbol);

// ---------------- MG-112 track controls ----------------
std::vector<StableId> audibleTracks(const Composition& c);  // mute/solo semantics
Status setTrackProgram(Composition& c, StableId track, int program);
Status setTrackChannel(Composition& c, StableId track, int channel);  // drums stay on 9

// ---------------- MG-113 selective regeneration (MG-1059 scoped, lock-safe, atomic) ----------------
// MG-1496 infill controls (opt-in; unset: unchanged). Applied to each selected track's fresh notes after the context,
// motif and listening steps and before the collision rule, in the order range, busyness, density, polyphony. Invalid
// values are refused with regen.bad_controls before anything changes.
struct InfillControls {
    std::optional<int> low, high;    // pitch range, both or neither, 0 <= low <= high <= 127; pitched parts only
    std::optional<int> polyphony;    // >= 1: at most this many notes of the part sound at a new note's start
    std::vector<int> density;        // empty = off; one value for every bar or one per regenerated bar; each >= 0
    std::optional<double> busyness;  // 0..1: share of a bar's sixteenth positions that may hold new onsets
};

struct RegenSpec {
    std::vector<StableId> tracks;   // tracks to regenerate (locked tracks are refused)
    int startBar = 0, endBar = 4;   // [startBar, endBar)
    std::uint64_t seed = 1;
    std::string strategy;           // empty = the track's recorded engine (or a role default when none is recorded)
    bool contextAware = false;      // MG-1061 context arm (off: byte-identical to the basic arm)
    // MG-1062 (context arm only; regen.context_required otherwise): echo the hook of the bar before the region, and a
    // hard register 0 <= low <= high <= 127 (regen.bad_register) that is never relaxed (regen.context_conflict).
    bool motif = false;
    std::optional<int> registerLow, registerHigh;
    // MG-2208 (context arm only: regen.context_required): read this section of the song (1-based position in
    // Composition::sections) instead of the one bar on its side; a section ending at or before the region is the context
    // before, one starting at or after its end the context after. Outside the list, zero bars or overlapping the region:
    // regen.context_section. Unset: unchanged.
    std::optional<int> contextSection;
    // MG-3560 (opt-in; off: unchanged): fresh notes fit the other tracks (listen_context.h), and with songMotif every
    // section start of the region opens with the song's motif for the track (songMotif needs listen: regen.listen_required).
    bool listen = false;
    bool songMotif = false;
    std::optional<InfillControls> controls;  // MG-1496
    Steering steering;  // MG-2582: density, register and contour against the replaced notes (default: unchanged)
    // MG-1544 pad and bass guard on the fresh notes (heard with the notes that stay). Unset: the song's stored setting
    // (gen::padBassGuardOf), which is off for a song that never switched it on. A value is stored with the song.
    std::optional<bool> guardPadBass;
    std::vector<TrackRole> oneNoteRiff;  // with guardPadBass = true: roles whose one-note line is intended
    // MG-2719 (opt-in; off: unchanged): the engine gets the span's position in the form, and a span ending on a named
    // section boundary has its last bar shaped by the MG-766 boundary step (regen_form.h).
    bool formAware = false;
};

// MG-1059 FR-001: the regeneration scope, in the form the workspace's declared-scope check reads.
struct RegenScope {
    std::vector<StableId> tracks;   // selected tracks, ascending
    Tick begin = 0, end = 0;        // [begin, end): the start of the start bar to the start of the end bar
    bool operator==(const RegenScope&) const = default;
};
// "regen T<id,...> [begin,end)"
std::string regenScopeText(const RegenScope& s);

// MG-1059 FR-009: the one strategy resolution shared by every caller.
enum class StrategyOrigin { Explicit, Recorded, RoleDefault };
const char* strategyOriginName(StrategyOrigin o);  // explicit | recorded | role_default
struct ResolvedStrategy {
    std::string id;
    StrategyOrigin origin = StrategyOrigin::Explicit;
    std::string trackOrigin;  // RoleDefault only: the engine sentinel the track recorded ("import" or "pipeline"), or empty
    // "<id> (explicit)", "<id> (recorded engine)", "<id> (role default (no recorded engine))",
    // "<id> (role default (track origin: import))"
    std::string text() const;
};
// The engine sentinels that mark a track's origin, not an engine id (research rulings 2026-12-10 section 21, MG-1059
// FR-009): "import" (src/midi/smf.cpp, an imported SMF track) and "pipeline" (src/generators/pipeline.cpp). A track
// recording one of them counts as having no recorded engine.
bool isEngineSentinel(const std::string& engine);
// Explicit unknown -> regen.unknown_strategy; recorded but unknown engine -> regen.unknown_stored_strategy (names it);
// no recorded engine or an engine sentinel -> the role default (drums_rock, bass_root_fifth, contour_arch), with the
// sentinel reported as the track origin. Never substitutes silently.
Result<ResolvedStrategy> resolveStoredStrategy(const Track& t, const std::string& explicitStrategy,
                                               const gen::GeneratorRegistry& registry);

// MG-3472: what happened to one track. Notes are counted by their ids; a written note always has a new one.
struct RegenTrackReport {
    StableId track = 0;
    std::string name;
    int removed = 0, added = 0;
    int leftOutForLocks = 0;  // new notes that would sound in a locked section or bar
    // MG-1059 amendment 001 (CX014-0085): ids (ascending) of the notes that start before the scope and sound into it;
    // they are kept unchanged, so a caller can show them before the person accepts. MG-5404: an early first note of the scope is
    // listed only when a lock keeps it; else it is replaced.
    std::vector<StableId> crossingKept;
    bool changed() const { return removed > 0 || added > 0; }
};

struct RegenReport {
    int notesRemoved = 0;
    int notesAdded = 0;
    int shortenedForCollision = 0;  // FR-004: fresh note ended at a same-pitch onset (>= 30 ticks kept)
    int leftOutForCollision = 0;    // FR-004: fresh note left out (would overlap, < 30 ticks would remain)
    int leftOutProtected = 0;       // fresh note that would sound inside a locked region or section
    int clippedAtEnd = 0;           // fresh note shortened to the scope end
    // MG-1061 context arm (zero and false in the basic arm).
    int delayed = 0, dropped = 0, targetSkipped = 0;
    bool contextApplied = false;    // contextAware and at least one side available for some track
    bool contextUnavailable = false;  // contextAware and both sides unavailable for some track (declared fallback)
    // MG-2208: the chosen context section (1-based, 0 = none) and the window read on its side, [begin, end) in ticks.
    int contextSection = 0;
    Tick contextWindowBegin = 0, contextWindowEnd = 0;
    // MG-1062 motif and register (zero and empty unless requested).
    int motifPlaced = 0;
    std::string motifUnavailable;   // "" | no_hook | no_fresh_notes | song_start | empty_window
    int motifOctaveShift = 0;
    int registerFolded = 0;
    int leftOutRegister = 0;        // fresh notes left out by the motif span or the register
    int finalBeatRetargeted = 0;    // last fresh notes moved to a chord tone in the final beat (FR-005)
    // MG-3560 listening (zero unless requested).
    int listenMoved = 0, listenLeftOut = 0;      // fresh notes moved off a clash / left out (no pitch fits)
    int songMotifPlaced = 0, songMotifLeftOut = 0;  // section starts opened with the song's motif / where no shift fits
    // MG-1496 infill controls (zero unless requested): fresh notes moved by octaves into the range, and left out by each control.
    int controlsFolded = 0, controlsLeftOutRange = 0, controlsLeftOutBusyness = 0, controlsLeftOutDensity = 0, controlsLeftOutPolyphony = 0;
    std::vector<std::pair<StableId, ResolvedStrategy>> strategies;  // per selected track
    std::string eventHash;          // canonicalEventHash of the result over the selected tracks
    std::vector<gen::PadBassRepair> padBassRepairs;  // MG-1544: every repair (only with the guard); also one log line each
    RegenScope scope;
    // MG-2719 (empty unless formAware): the section the span starts in, the one starting at its end, and the boundary
    // reason ("shaped" | "not on a section boundary" | "no following section" | "no sections").
    std::string formSection, formNext, formBoundary;
    std::vector<RegenTrackReport> tracks;  // one entry for each selected track
    std::vector<std::string> log;          // one line for each entry: "regenerated ..." only when notes changed, else "unchanged ..."
};

// MG-1062 FR-007: what the motif step did, in one sentence for the person: "Motif of the bar before: 4 notes placed, moved up
// 12 semitones; ...". Counts of 0 are left out. Without a placed motif it gives the reason.
std::string motifReportText(const RegenReport& rep);

// MG-1059 FR-004: the collision and clip rule as a pure function. `retained` are the notes kept on the track (never
// changed), `fresh` the generator output in onset order. Returns the fresh notes kept (ids untouched) and counts into
// `rep` (shortened, leftOutForCollision, clippedAtEnd). Fresh notes with an onset outside [a, b) are dropped uncounted.
std::vector<Note> resolveFreshNotes(const std::vector<Note>& retained, std::vector<Note> fresh, Tick a, Tick b,
                                    RegenReport& rep);
inline constexpr Tick kMinCollisionRemainder = 30;

// The key that counts in a bar (from 0): that of the last change up to it, else the key of the song.
KeySignature keyInBar(const Composition& song, int bar);

// Only unlocked, unprotected notes that belong to the region (MG-5404, core/owned_bars.h) are replaced; new notes are clipped to the region
// end and follow the collision rule. Every event outside the region, every other track, chords, controls,
// metadata and every protected note stay byte-identical. MG-3472: regen.locked when locked sections and bars cover the whole
// region on a selected track, because then nothing could be done there. MG-1059 FR-005: validates everything first, builds the result
// on a copy, verifies it (checkScopedResult) and mutates `c` only on success; it never commits a version.
Result<RegenReport> regenerateRegion(Composition& c, const RegenSpec& spec);
// MG-1062b: the same rules with strategies resolved and run from `registry` (internal seam; tests use a local registry).
// The two-argument form above is this call with gen::GeneratorRegistry::builtin().
Result<RegenReport> regenerateRegion(Composition& c, const RegenSpec& spec, const gen::GeneratorRegistry& registry);

// MG-1059 FR-003/FR-011: verifies `after` against `before` for a regeneration of `scope`: note-locked notes, notes
// protected by a covering notes-kind region lock or a locked section, notes whose ids are in `extraProtected`, and
// everything outside the scope (other tracks, notes outside [begin, end) by the rule `earlyNotes`, song fields) are unchanged, and
// no new note sounds inside a protected range. regen.lock_violation / regen.outside_scope with the location of the first
// offending note ("T<track>:<bar.beat.tick> [<start>,<end>)").
Status checkScopedResult(const Composition& before, const Composition& after, const RegenScope& scope,
                         const std::vector<StableId>& extraProtected = {}, int earlyNotes = kEarlyNotesRule);

// MG-3472: counts removed and added notes again, from the two versions alone, and compares them with the report.
// regen.report_wrong names the first track whose entry is wrong, missing or not part of the scope.
Status checkRegenReport(const Composition& before, const Composition& after, const RegenReport& report);

// MG-1059 FR-007: lowercase SHA-256 of the canonical note list: per track in ascending id, "track <id>" then
// "<start> <duration> <pitch> <velocity>" per note sorted by those fields; note ids excluded. Empty = every track.
std::string canonicalEventHash(const Composition& c, const std::vector<StableId>& tracks = {});

// MG-1059 FR-006/FR-013: a proposal is a core value (no workspace types).
struct ScopedProposal {
    std::string baseToken;          // workspace revision token of `base`
    Composition base;
    Composition result;
    RegenScope scope;
    RegenReport report;
    std::vector<StableId> extraProtected;
    // MG-5404: the rule for early first notes it was made with (core/owned_bars.h). A proposal that names none goes by the start tick;
    // the two functions below name today's rule.
    int earlyNotes = 0;
};
Result<ScopedProposal> proposeRegeneration(const Composition& base, std::string baseToken, const RegenSpec& spec);
// Any result (MG-1070/1071 developments) checked with checkScopedResult; refusals as there.
Result<ScopedProposal> makeScopedProposal(const Composition& base, std::string baseToken, Composition result,
                                          RegenScope scope, std::vector<StableId> extraProtected = {},
                                          int earlyNotes = kEarlyNotesRule);
// FR-008: in-scope notes (start, duration, pitch, velocity per track) present in one proposal and not the other
// (symmetric multiset difference). 0 when the bases or scopes differ. No ranking.
std::size_t inScopeDifference(const ScopedProposal& a, const ScopedProposal& b);

// ---------------- MG-1060 proposal set (reject, accept, stale) ----------------
// A pure value: proposals are read for audition, rejected, or marked accepted after the workspace commit
// (ws::acceptFromSet). Nothing here writes to a workspace. Contract: specs/1060-.../contracts/proposal-set.md.
using ProposalId = std::uint32_t;  // 1-based, in order of add
enum class ProposalState { Pending, Rejected, Accepted, Stale };
const char* proposalStateName(ProposalState s);  // pending | rejected | accepted | stale

class ProposalSet {
public:
    ProposalId add(ScopedProposal proposal, std::uint64_t seed);
    const ScopedProposal* get(ProposalId id) const;            // nullptr when unknown
    std::optional<ProposalState> state(ProposalId id) const;   // nullopt when unknown
    std::optional<std::uint64_t> seed(ProposalId id) const;    // the seed given to add (FR-001)
    // Pending -> rejected. regen.proposal_unknown, regen.proposal_state (not pending).
    Status reject(ProposalId id);
    // Every pending member -> rejected; returns how many changed.
    std::size_t rejectAll();
    // Pending -> accepted, every other pending member -> stale. regen.proposal_unknown, regen.proposal_state.
    Status markAccepted(ProposalId id);
    std::size_t size() const { return members_.size(); }

private:
    struct Member {
        ScopedProposal proposal;
        std::uint64_t seed = 0;
        ProposalState state = ProposalState::Pending;
    };
    std::vector<Member> members_;
};

}  // namespace mg::edit
