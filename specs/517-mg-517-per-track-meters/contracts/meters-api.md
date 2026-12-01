# Contract: meters API (MG-517)

## Core (`midigenesis/export/meters.h`, namespace `mg::exporter`)

```cpp
inline constexpr double kMeterFloorDbfs = -120.0;
inline constexpr double kClipThreshold = 0.999;
struct MeterWindow { float peakDbfs; float rmsDbfs; bool clipped; bool silent() const; };
std::vector<MeterWindow> measureWindows(const audio::Buffer& b, int windowFrames);
std::vector<MeterWindow> measurePcm16(const std::int16_t* pcm, std::size_t frames, int channels, int windowFrames);
enum class MeterState { Active, Inactive, NotMeasured };
const char* meterStateName(MeterState);  // active, inactive, not_measured
struct TrackMeter { ... };
struct MeterTimeline { ...; std::size_t bytes() const; };
// Errors: meters.bad_window (windowSeconds <= 0 or windowFrames < 1). Stem failures are per track (NotMeasured).
Result<MeterTimeline> measureTrackMeters(const Composition& song, const PreviewMix& mix, const audio::RenderOptions& opt,
                                         const SynthBackend* backend, double windowSeconds = 0.05);
enum class MeterMode { Device, Logical };
const char* meterModeLabel(MeterMode);
class MeterFollower { MeterReading read(const MeterTimeline&, const std::vector<MeterWindow>& master, double seconds, MeterMode); void resetClips(); };
```

## Qt support (`midigenesis/qt/meters.h`, namespace `mg::qt`)

```cpp
class MeterService : public QObject {
    explicit MeterService(TransportService* transport, QObject* parent = nullptr);
    // Errors: meters.not_song (transport owner is not Song), meters.stale (loaded audio stale), meters.bad_window.
    Status measure(const Composition& song, const exporter::PreviewMix& mix, const audio::RenderOptions& opt = {},
                   const exporter::SynthBackend* backend = nullptr);
    exporter::MeterReading reading();   // invalid when owner/key/staleness changed since measure
    bool measured() const;              // a timeline exists for the current transport content
    exporter::MeterMode mode() const;   // Logical when the transport has no device output
    void resetClips();
    const exporter::MeterTimeline* timeline() const;
};
```

## GUI (TrackMixerPanel)

Column `Meter` (text), label `mixerMeterMode`, button `mixerMeterReset`; `meterText(StableId)` for tests; `setMeterService(MeterService*)`.
