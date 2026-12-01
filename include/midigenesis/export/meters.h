#pragma once
// MG-517 per-track meters (Qt-free). Levels are observed from rendered audio only: each audible track is rendered as a
// stem by the same synth backend and settings as the played song (every other track muted, stereo position kept,
// limiter off), and the master is measured from the exact played samples. Nothing is derived from note timing,
// velocity or animation; a window without signal reads silent. Session view state only: nothing is persisted.
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/mixer.h"

namespace mg::exporter {

class SynthBackend;
class RenderCache;

inline constexpr double kMeterFloorDbfs = -120.0;
inline constexpr double kClipThreshold = 0.999;  // full scale, the MG-100 descriptor convention
inline constexpr double kDefaultMeterWindowSeconds = 0.05;

struct MeterWindow {
    float peakDbfs = float(kMeterFloorDbfs);
    float rmsDbfs = float(kMeterFloorDbfs);
    bool clipped = false;
    bool silent() const { return peakDbfs <= float(kMeterFloorDbfs); }
};

// Peak and RMS (over all channels) per window of `windowFrames` frames; the last window may be shorter.
std::vector<MeterWindow> measureWindows(const audio::Buffer& b, int windowFrames);
std::vector<MeterWindow> measurePcm16(const std::int16_t* pcm, std::size_t frames, int channels, int windowFrames);
double toDbfs(double linear);  // floor kMeterFloorDbfs

enum class MeterState { Active, Inactive, NotMeasured };
const char* meterStateName(MeterState s);  // active, inactive, not_measured

struct TrackMeter {
    StableId track = 0;
    MeterState state = MeterState::Inactive;
    Audibility reason = Audibility::Empty;  // why it is inactive (Audible when active or not measured)
    std::string error;                      // error code when NotMeasured
    std::vector<MeterWindow> windows;       // empty unless Active
    float peakDbfs = float(kMeterFloorDbfs);
    std::size_t clippedSamples = 0;
};

struct MeterTimeline {
    int sampleRate = 44100;
    int windowFrames = 2205;
    std::string source = "observed_render";  // never "simulated"
    std::string instrument;                  // backend name of the stems
    std::vector<TrackMeter> tracks;
    double windowSeconds() const { return sampleRate ? double(windowFrames) / sampleRate : 0.0; }
    const TrackMeter* find(StableId id) const;
    std::size_t bytes() const;               // measurement memory (NFR-001)
};

// Stems of `song` (with the preview mix applied) rendered with `backend` (nullptr = original oscillator).
// Errors: meters.bad_window. A failed stem render marks only that track NotMeasured with the error code.
Result<MeterTimeline> measureTrackMeters(const Composition& song, const PreviewMix& mix, const audio::RenderOptions& opt,
                                         const SynthBackend* backend, double windowSeconds = kDefaultMeterWindowSeconds,
                                         RenderCache* cache = nullptr);  // MG-518: stems cached under scope "stem:<track id>"
// The stem render input for one track: preview mix applied, every other track muted, no solo. Exposed for oracles.
Composition stemComposition(const Composition& song, const PreviewMix& mix, StableId track);

enum class MeterMode { Device, Logical };
const char* meterModeName(MeterMode m);   // device, logical
const char* meterModeLabel(MeterMode m);  // the user-visible text

struct MeterLevel {
    bool sounding = false;  // a measured, non-silent window is under the playhead
    float peakDbfs = float(kMeterFloorDbfs);
    float rmsDbfs = float(kMeterFloorDbfs);
    bool clipLatched = false;
};
struct TrackLevel {
    StableId track = 0;
    MeterState state = MeterState::Inactive;
    Audibility reason = Audibility::Empty;
    std::string error;
    MeterLevel level;
};
struct MeterReading {
    bool valid = false;
    std::string invalidReason;  // e.g. "No song audio loaded"
    MeterMode mode = MeterMode::Logical;
    double position = 0.0;
    MeterLevel master;
    std::vector<TrackLevel> tracks;
    const TrackLevel* find(StableId id) const;
};

// Looks up the windows under the playhead and latches clip flags of every window passed since the previous read
// (forward motion only; after a backward seek only the new window counts). With advancing=false (transport stopped
// or paused) nothing latches: the playhead is not passing through the audio.
class MeterFollower {
public:
    MeterReading read(const MeterTimeline& t, const std::vector<MeterWindow>& master, double seconds, MeterMode mode,
                      bool advancing = true);
    void resetClips();

private:
    std::map<StableId, bool> clip_;
    bool masterClip_ = false;
    long long lastWindow_ = -1;
};

// "-12.3 dBFS peak, -18.0 dBFS RMS" / "silent" / "Inactive: muted" / "Not measured: <code>", plus " CLIP".
std::string meterText(const TrackLevel& l);
std::string meterText(const MeterLevel& l);

}  // namespace mg::exporter
