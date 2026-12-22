#pragma once
// A/B playback plan (MG-500). Contract: specs/500-mg-500-a-b-playback/contracts/ab-playback.md.
// Prepares the two render copies of an A/B audition so that only the music differs: B (the candidate) gets, for every
// track it shares with A (the original, by stable track ID), A's channel, program, mute and solo flags and A's tick-0
// MIDI volume (CC7) and pan (CC10); the same preview mix (MG-516 trims and preview mutes) is then applied to both. Every
// setting B had that differed is reported (so an instrument change made by the candidate is never hidden silently).
// Also the switching rule: a switch keeps the musical position (the same tick through each side's own tempo map, so a
// candidate with another tempo map continues at the same bar and beat) and plays again only when it was playing. The
// content keys name the exact material (record hash or revision token plus the mix key), so audio of anything else is
// never reused. Pure: no Qt, no audio device, no network; part of mg_core.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/mixer.h"
#include "midigenesis/export/render_cache.h"

namespace mg::exporter {

enum class AbSide { A, B };
const char* abSideName(AbSide s);  // "A" | "B"

struct AbPair {
    Composition a, b;               // the render copies (inputs are never modified)
    std::string keyA, keyB;         // content keys: "ab|A|<idA>|<mix>" and "ab|B|<idB>|<mix>"
    std::vector<std::string> aligned;  // one line per setting of B replaced by A's, e.g. "Bass: program 33 -> 32 (A's)"
    std::vector<std::string> onlyInB;  // tracks only in the candidate: played with their own settings
};
// `idA`/`idB` identify the material (e.g. the base revision token and the candidate record hash).
AbPair prepareAbPair(const Composition& original, const Composition& candidate, const PreviewMix& mix, const std::string& idA,
                     const std::string& idB);
// MG-1389: the two label lines of the A/B player: A is the raw render (the original with its own settings), B the
// aligned render with the count of its settings changed to A's ("no setting changed" when none).
std::vector<std::string> abRenderLabels(const AbPair& pair);

struct AbSwitch {
    double toSeconds = 0.0;  // where the other side starts
    bool resume = false;     // play after loading (only when it was playing)
    std::string text;        // e.g. "Switched to B at bar 5 beat 1 (playing)"
};
// Same tick: tick = from.timeMap.secondsToTick(position), toSeconds = to.timeMap.tickToSeconds(tick), clamped to the
// end of `to` (seconds of its last note end).
AbSwitch planAbSwitch(const Composition& from, const Composition& to, double positionSeconds, bool playing, AbSide target);

// MG-1381: what a switch keeps. BarBeat is planAbSwitch above; ElapsedTime continues at the same second of the song.
enum class AbAlignment { BarBeat, ElapsedTime };
const char* abAlignmentName(AbAlignment a);  // "same bar and beat" | "same elapsed time"
// The elapsed-time switch into `to`: positionSeconds, moved to the end of the last note when `to` is shorter, to
// originSeconds (the start bar) when it is earlier, and to loopStart when a loop is on (loopEnd > loopStart) and the
// landing is outside it. The text names the seconds, the bar, the beat and the limit that moved the landing.
AbSwitch planElapsedSwitch(const Composition& to, double positionSeconds, bool playing, AbSide target, double originSeconds = 0.0,
                           double loopStart = 0.0, double loopEnd = 0.0);

// MG-1072 aligned audition of 2..8 variants (contract: specs/1072-mg-1072-variant-distinctness-reject-all-aligned/
// contracts/aligned-audition.md). Every variant starts at the selected bar's first beat through its own tempo map; a
// switch keeps the musical position (planAbSwitch rule, never before the target's origin) and releases every note of
// the source sounding there; stop and cancel release every sounding note, list all-notes-off for every channel of every
// variant and clear the preview. Notes that start before the origin are never started. Pure.
inline constexpr int kMaxAlignedVariants = 8;
struct AlignedAudition {
    int bar = 1;                       // 1-based selected bar
    std::vector<Tick> originTick;      // per variant: timeMap.barToTick(bar - 1)
    std::vector<double> originSeconds; // per variant
};
// Errors: ab.align.count (not 2..8 or a null variant), ab.align.bar (bar < 1 or the origin at/after the end of a
// variant's last note).
Result<AlignedAudition> planAlignedAudition(const std::vector<const Composition*>& variants, int bar);

struct NoteRelease {
    int variant = 0, channel = 0, pitch = 0;
    bool operator==(const NoteRelease&) const = default;
};
struct AlignedSwitch {
    double toSeconds = 0.0;
    bool resume = false;
    std::string text;
    std::vector<NoteRelease> release;  // sorted (channel, pitch), unique
};
// Errors: ab.align.index (from/to out of range or the plan does not match the variants).
Result<AlignedSwitch> planAlignedSwitch(const AlignedAudition& plan, const std::vector<const Composition*>& variants, int from, int to,
                                        double positionSeconds, bool playing);

struct AlignedStop {
    std::vector<NoteRelease> release;  // sounding notes of `current`, sorted (channel, pitch), unique
    std::vector<int> allNotesOff;      // every channel of every variant, ascending
    bool cleared = true;
    double resetSeconds = 0.0;         // the current variant's origin
};
// Errors: ab.align.index.
Result<AlignedStop> planAlignedStop(const AlignedAudition& plan, const std::vector<const Composition*>& variants, int current,
                                    double positionSeconds);

// MG-1287 passage audition (contract: specs/1287-mg-1287-privacy-provider-a-b-player-musician-interact/contracts/
// passage-audition.md). Bars fromBar..toBar (1-based, inclusive) of one side, through that side's own tempo map, are
// rendered on this computer with the original synthesizer (audio::renderRegion: equal sample for sample to the same
// frames of a whole render). The passage audio size is compared with the rendered-audio memory limit (MG-548) BEFORE
// rendering; a larger passage is refused and nothing is rendered. With a render cache the passage is kept under scope
// "audition:A" / "audition:B" and a repeat of exactly that passage is reused. The report names the passage bytes and the
// program's peak and steady memory (platform seam; "not known" when the platform reports none). Nothing is sent and the
// pair is never changed.
struct PassageAudition {
    AbSide side = AbSide::A;
    int fromBar = 0, toBar = 0;
    double startSeconds = 0.0, endSeconds = 0.0;
    std::size_t firstFrame = 0, frames = 0;
    std::uint64_t passageBytes = 0, limitBytes = 0;
    bool memoryKnown = false;
    std::uint64_t peakMemoryBytes = 0, steadyMemoryBytes = 0;  // process figures after the render (0 when unknown)
    std::uint64_t keptBytes = 0;  // render cache bytes after the audition (0 without a cache)
    bool reused = false;          // the cache held exactly this passage: nothing was rendered
    AudioPtr audio;               // the passage (null only in a default-constructed report)
    std::string text;             // one sentence with the facts
};
// Errors: ab.audition.bars (fromBar < 1, toBar < fromBar, or the first bar starts at/after the end of the side's
// render), ab.audition.budget (passage bytes above limitBytes), audio.* (render errors).
Result<PassageAudition> auditionPassage(const AbPair& pair, AbSide side, int fromBar, int toBar, std::uint64_t limitBytes,
                                        const audio::RenderOptions& opt = {}, RenderCache* cache = nullptr);

}  // namespace mg::exporter
