#pragma once
// MG-428 roll <-> transport bridge. Reads the MG-512 TransportService snapshot (song owner only) and shows it on a
// LayeredRollWidget as a PlayheadView (exact MG-513 tempo-map conversion through the song's time map); forwards the
// roll's seek and loop requests to the service in seconds. While playing it refreshes about 30 times per second from a
// display timer; when stopped it refreshes on transport state changes only. It reads the song (const) and never
// writes it: playhead updates are display-only at any rate. Refusals (nothing loaded, stale material, another owner)
// become the roll's status text.
#include <QObject>
#include <QTimer>

#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/playhead.h"
#include "midigenesis/qt/transport.h"

namespace mg::gui {

class LayeredRollWidget;

class RollTransportBridge : public QObject {
    Q_OBJECT
public:
    static constexpr int kRefreshMs = 33;
    // `service`, `roll` and `song` must outlive the bridge (or the bridge is destroyed first).
    RollTransportBridge(qt::TransportService* service, LayeredRollWidget* roll, const Composition* song, QObject* parent = nullptr);
    void setSong(const Composition* song) { song_ = song; refresh(); }
    void refresh();  // read the snapshot now and push it to the roll
    int seekRequests() const { return seeks_; }
    int loopRequests() const { return loops_; }
    QString lastRefusal() const { return refusal_; }
    bool timerActive() const { return timer_.isActive(); }

private:
    void onSeek(mg::Tick tick);
    void onLoop(mg::roll::TickRange range);
    void onLoopClear();
    bool songLoaded(QString* why);
    qt::TransportService* service_;
    LayeredRollWidget* roll_;
    const Composition* song_;
    QTimer timer_;
    mg::roll::PlayheadView last_;
    bool wasPlaying_ = false;
    int seeks_ = 0, loops_ = 0;
    QString refusal_;
};

}  // namespace mg::gui
