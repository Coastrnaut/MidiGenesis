#pragma once
// MG-670 (R6-009): replay of a recorded MGL plan. The deterministic path from a plan and a seed to its SMF is the one of
// `midigenesis mgl compile --out`: loadPlanSource, compile with the seed, SMF export version 3 (compositionToSmf +
// writeSmf). replayPlan runs exactly those steps on the caller's buffer and hashes the file and each MTrk chunk, so a
// recorded SMF (or its sha256) can be checked per track on any later build. Contract:
// specs/670-mg-670-plan-replay-and-reproduce-for-mgl-songs/contracts/replay.md. Part of mg_core: no Qt, no network, no
// file I/O (the caller reads files).
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/transform_trace.h"

namespace mg::mgl {

struct ReplayTrack {
    std::size_t index = 0;  // 0-based MTrk chunk of the SMF
    std::string name;       // the chunk's first track-name meta event (empty when none)
    std::string sha256;     // of the whole chunk ("MTrk", length, events)
    std::size_t bytes = 0;  // chunk size including its 8-byte header
    bool operator==(const ReplayTrack&) const = default;
};

struct Replay {
    std::vector<Diagnostic> diagnostics;  // load and compile diagnostics
    std::string planSha256;               // of the source bytes as given
    std::uint64_t seed = 1;
    std::vector<std::uint8_t> smf;        // empty when the plan did not compile
    std::string smfSha256;
    std::vector<ReplayTrack> tracks;
    FamilyCounts familyCounts;  // MG-897
    bool voicingHeard = false;  // MG-1518: a chord follows VOICING (the mark mgl.voicing of the song)
    TransformTrace trace;       // MG-3832: what was done to the material of the plan
    bool soundRules2 = false;   // MG-3487: a rule of sound rules 2 or 3 was at work (the mark kSoundRulesMetadata of the song)
    bool ok() const { return !smf.empty(); }
};

// Load (MGL text or JSON), compile with `seed`, export SMF version 3; the bytes `midigenesis mgl compile --seed S --out`
// writes for the same plan on the same build. MG-760: `engineMode` is the `--engine-mode` of both commands.
// MG-897: `engineFamily` is the `--engine-family` of studio reproduce (Declared: unchanged output).
// followChords (MG-1539) and drumFeelPercent (MG-2072): the compile options of the same names (off by default).
Replay replayPlan(std::string_view source, std::uint64_t seed, gen::EngineMode engineMode = gen::EngineMode::Default,
                  gen::EngineFamily engineFamily = gen::EngineFamily::Declared, bool followChords = false,
                  int drumFeelPercent = 0, bool songTheme = false,   // MG-1474: songTheme
                  int soundRules = 2,                                // MG-3487
                  const gen::PadBassGuard& guard = {});  // MG-1544: the pad and bass guard stored with the song (default off)

// MG-5322: the sound rules a song was made with, from its mark kSoundRulesMetadata: 3 for "3", 2 for any other mark, and 1
// without a mark (MG-3487: such a song sounds the same under rules 1).
int soundRulesOfSong(const std::map<std::string, std::string>& songMetadata);

// The compile switches that the compiler stored with a song (metadata mgl.*), to replay it as it was made. MG-2609: read
// here once for studio reproduce and for the replay of a history.
struct StoredCompile {
    std::optional<std::uint64_t> seed;  // empty when the song has none or it is not a number
    gen::EngineMode engineMode = gen::EngineMode::Default;
    bool followChords = false;
    int drumFeelPercent = 0;
    bool songTheme = false;
    int soundRules = 1;  // soundRulesOfSong
};
StoredCompile storedCompile(const std::map<std::string, std::string>& songMetadata);

// Per-track hashes of SMF bytes (one entry per MTrk chunk, in file order). Empty when `smf` is not a well-formed SMF
// (header MThd of length >= 6 followed by complete chunks).
std::vector<ReplayTrack> smfTrackHashes(const std::vector<std::uint8_t>& smf);

struct TrackMismatch {
    std::size_t index = 0;
    std::string name;
    std::string recorded, replayed;  // sha256; empty on the side where the track is absent
    std::string kind;                // differs | missing (recorded only) | extra (replayed only)
    bool operator==(const TrackMismatch&) const = default;
};

// Tracks compared by index; the name is the recorded one when present, else the replayed one.
std::vector<TrackMismatch> compareTracks(const std::vector<ReplayTrack>& recorded, const std::vector<ReplayTrack>& replayed);

// MG-2609: the first event at which two SMFs part: the lowest track that differs, and in it the first event. A side whose
// track has ended has no event. track -1: the files differ in the ticks per beat, which both sides then name.
struct EventDifference {
    int track = -1;
    std::string trackName;
    std::size_t event = 0;  // 0-based within the track
    struct Side {
        Tick tick = 0;
        std::string text;  // such as "note on, channel 1, pitch 60, velocity 90"
        std::optional<int> pitch = {};  // MG-4748: of a note on or a note off
    };
    std::optional<Side> recorded, replayed;
};
// nullopt when every event is equal, or when one of the two cannot be read.
std::optional<EventDifference> firstEventDifference(const std::vector<std::uint8_t>& recorded, const std::vector<std::uint8_t>& replayed);

// "same" when compiler, /fp mode, build type and engine version of the recording equal `now`'s; "unknown" when any
// recorded value is empty or "unknown"; "different" otherwise. MG-1518: `otherSound` (the recording was made before VOICING was heard)
// turns "same" into "different": the version text of both builds may be equal. The source commit is compared apart from these values
// (MG-4748, compareSourceCommit): "same" alone does not say that one build made both.
std::string buildMatch(std::string_view compiler, std::string_view fpMode, std::string_view buildType, std::string_view engineVersion,
                       const BuildProvenance& now, bool otherSound = false);

}  // namespace mg::mgl
