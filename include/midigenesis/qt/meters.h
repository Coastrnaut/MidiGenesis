#pragma once
// MG-517 meter service: measures per-track stems and the exact played PCM of the song audio that the MG-512
// TransportService has loaded, and answers meter readings at the transport playhead. Readings become invalid as soon
// as the transport no longer holds that song audio (edit/invalidation, release, another owner), so no stale level is
// ever shown. Without an audio device the mode is logical and labelled so. Session view state only.
#include <QObject>
#include <QString>
#include <optional>

#include "midigenesis/export/meters.h"
#include "midigenesis/qt/transport.h"

namespace mg::qt {

class MeterService : public QObject {
    Q_OBJECT
public:
    explicit MeterService(TransportService* transport, QObject* parent = nullptr);
    // Errors: meters.not_song (the transport does not hold song audio), meters.stale (the loaded audio is stale),
    // meters.bad_window, meters.no_audio (the player holds no PCM).
    Status measure(const Composition& song, const exporter::PreviewMix& mix, const audio::RenderOptions& opt = {},
                   const exporter::SynthBackend* backend = nullptr, double windowSeconds = exporter::kDefaultMeterWindowSeconds);
    // Levels at the transport playhead; levels only while Playing (stopped or paused: valid, every level silent).
    exporter::MeterReading reading();
    bool measured();  // a timeline exists for the audio the transport currently holds
    exporter::MeterMode mode() const;
    QString modeLabel() const;
    void resetClips();
    void clear();
    const exporter::MeterTimeline* timeline() const { return timeline_ ? &*timeline_ : nullptr; }
    const std::vector<exporter::MeterWindow>& masterWindows() const { return master_; }
    int measureCount() const { return measures_; }

signals:
    void measuredChanged();

private:
    TransportService* transport_;
    std::optional<exporter::MeterTimeline> timeline_;
    std::vector<exporter::MeterWindow> master_;
    std::string key_;
    int renderGeneration_ = -1;  // transport render count at measure time (same key, new render = new audio)
    exporter::MeterFollower follower_;
    int measures_ = 0;
};

}  // namespace mg::qt
