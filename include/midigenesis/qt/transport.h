#pragma once
// MG-512 transport service: the one playback owner of the studio. It owns the single PreviewPlayer and mirrors every
// operation into the Qt-free transport::TransportState, so the song transport, the instrument preview and candidate
// auditions never hold competing player state. Offline render + logical playback in tests; useDevice=true streams to
// the default output (real speaker checks are owner-pending, never claimed by tests).
#include <QObject>
#include <QString>

#include "midigenesis/core/transport.h"
#include "midigenesis/qt/playback.h"

namespace mg::qt {

class TransportService : public QObject {
    Q_OBJECT
public:
    explicit TransportService(bool useDevice = false, QObject* parent = nullptr);
    PreviewPlayer* player() { return player_; }
    const PreviewPlayer* player() const { return player_; }
    bool useDevice() const { return useDevice_; }

    // Same owner + same key + fresh material: no re-render. Otherwise stops, renders and loads. Errors:
    // transport.bad_owner, transport.empty (no audible note; the previous owner keeps the transport), any render
    // error (the transport is then released: nothing stale can be resumed).
    Status claimAndLoad(transport::TransportOwner owner, const QString& label, const QString& contentKey, const Composition& c,
                        const audio::RenderOptions& opt = {}, const exporter::SynthBackend* backend = nullptr);
    Status play();
    void pause();
    void stop();
    void seek(double seconds);
    void setLoop(double startSeconds, double endSeconds);
    void invalidate(transport::TransportOwner owner);
    void invalidateAll();
    void release(transport::TransportOwner owner);
    transport::TransportSnapshot snapshot();  // synced with the player first
    bool isOwner(transport::TransportOwner owner) const { return owner != transport::TransportOwner::None && state_.snapshot().owner == owner; }
    bool isPlaying();
    int renderCount() const { return renders_; }
    const std::vector<transport::TransportEvent>& events() const { return state_.events(); }
    // MG-513: the playhead as bar/beat/tick of the loaded material's tempo and meter map (not the live document).
    MusicalPosition musicalPosition();
    // A short human description, e.g. "Playing: song at 3.1.0" or "Paused: candidate audition (p2) at 1.2.0".
    QString describe();

signals:
    void preempted(int previousOwner);  // transport::TransportOwner; emitted before ownerChanged
    void ownerChanged(int owner);
    void stateChanged();

private:
    void changeOwner(transport::TransportOwner previous);
    PreviewPlayer* player_;
    transport::TransportState state_;
    TimeMap map_{480};  // tempo/meter map of the loaded material (MG-513)
    bool useDevice_;
    int renders_ = 0;
};

// True when at least one track that the render would include (mute/solo respected) has notes.
bool hasAudibleNotes(const Composition& c);

}  // namespace mg::qt
