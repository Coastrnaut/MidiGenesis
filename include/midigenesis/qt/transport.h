#pragma once
// MG-512 transport service: the one playback owner of the studio. It owns the single PreviewPlayer and mirrors every
// operation into the Qt-free transport::TransportState, so the song transport, the instrument preview and candidate
// auditions never hold competing player state. Offline render + logical playback in tests; useDevice=true streams to
// the default output (real speaker checks are owner-pending, never claimed by tests).
#include <QObject>
#include <QString>
#include <memory>

#include "midigenesis/core/transport.h"
#include "midigenesis/export/render_cache.h"
#include "midigenesis/qt/playback.h"

namespace mg::qt {

class TransportService : public QObject {
    Q_OBJECT
public:
    explicit TransportService(bool useDevice = false, QObject* parent = nullptr);
    PreviewPlayer* player() { return player_; }
    const PreviewPlayer* player() const { return player_; }
    bool useDevice() const { return useDevice_; }

    // Same owner + same key + fresh material: no re-render. Otherwise stops and loads: from the MG-518 render cache
    // when the rendered audio of exactly this content, instrument and settings is held under the owner's scope
    // (song, preview, candidate:<label>), else it renders and stores the result. Errors:
    // transport.bad_owner, transport.empty (no audible note; the previous owner keeps the transport), any render
    // error (the transport is then released: nothing stale can be resumed).
    Status claimAndLoad(transport::TransportOwner owner, const QString& label, const QString& contentKey, const Composition& c,
                        const audio::RenderOptions& opt = {}, const exporter::SynthBackend* backend = nullptr);
    Status play();
    void pause();
    void stop();
    void seek(double seconds);
    void setLoop(double startSeconds, double endSeconds);
    // MG-1425: while `owner` holds the transport with a loop set, renders (or takes from the render cache) the changed
    // version `c` and queues it to start at the next loop start without stopping playback; the previous pass finishes as
    // it was. After the swap a claimAndLoad of `contentKey` by the same owner is a no-op (no re-render). A newer queue
    // replaces an older one. Errors: transport.not_owner, transport.no_loop, transport.swap_unsupported (streamed
    // material or a different sample format), transport.empty, render errors.
    Status queueAtNextLoopStart(transport::TransportOwner owner, const QString& contentKey, const Composition& c,
                                const audio::RenderOptions& opt = {}, const exporter::SynthBackend* backend = nullptr);
    void invalidate(transport::TransportOwner owner);
    void invalidateAll();
    void release(transport::TransportOwner owner);
    transport::TransportSnapshot snapshot();  // synced with the player first
    bool isOwner(transport::TransportOwner owner) const { return owner != transport::TransportOwner::None && state_.snapshot().owner == owner; }
    bool isPlaying();
    int renderCount() const { return renders_; }  // actual renders (cache hits excluded)
    int loadCount() const { return loads_; }      // every load, hit or render (a new audio generation)
    int cacheHits() const { return cacheHits_; }
    // MG-518: the shared cache of immutable rendered audio (also used by MG-517 meter stems).
    std::shared_ptr<exporter::RenderCache> renderCache() const { return cache_; }
    static std::string cacheScope(transport::TransportOwner owner, const QString& label);
    // MG-519: oscillator songs longer than the threshold stream from a worker (no whole render on the calling
    // thread); 0 disables streaming. Default 60 s.
    void setStreamingThreshold(double seconds) { streamThreshold_ = seconds; }
    double streamingThreshold() const { return streamThreshold_; }
    bool isStreaming() const { return player_->source()->streaming(); }
    exporter::StreamStats streamStats() const;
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
    int renders_ = 0, loads_ = 0, cacheHits_ = 0;
    QString queuedKey_, swappedKey_;  // MG-1425
    int swapsSeen_ = 0;
    TimeMap queuedMap_{480};
    transport::TransportOwner swappedOwner_ = transport::TransportOwner::None;
    void noteSwap();
    double streamThreshold_ = 60.0;
    std::shared_ptr<exporter::RenderCache> cache_ = std::make_shared<exporter::RenderCache>();
};

// True when at least one track that the render would include (mute/solo respected) has notes.
bool hasAudibleNotes(const Composition& c);
// MG-2549: the end (seconds, through the song's tempo map) of the last note of the tracks the render would include
// (mute/solo respected); 0 when there is none. Everything after it in the render is the release tail.
double contentEndSeconds(const Composition& c);

}  // namespace mg::qt
