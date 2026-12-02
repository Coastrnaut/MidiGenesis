#pragma once
// MG-525 transport status: a permanent status-bar label that states, in plain words, the shared transport's state,
// position (bar and beat), the song's total bars and the active track, e.g.
// "Playing · bar 3, beat 1 of 8 · track Keys".
// It is a status message (S608):
//   - It never takes focus, and no refresh moves the focus.
//   - Its text is its accessible name (MG-529 label policy), and its description is "Transport status".
//   - A change is announced with a NameChanged accessibility event (S609), only when the text changed.
//   - A state change is announced at once; otherwise at most once per second while the state stays the same.
// A 250 ms timer refreshes the text. The clock can be replaced for tests, and announcements are counted, so the
// rule is testable without a running screen reader.
#include <QElapsedTimer>
#include <QLabel>
#include <QTimer>
#include <functional>

#include "document.h"
#include "midigenesis/qt/transport.h"

namespace mg::gui {

class TransportStatusLabel : public QLabel {
    Q_OBJECT
public:
    static constexpr int kRefreshMs = 250;
    static constexpr int kMinAnnounceIntervalMs = 1000;
    using TrackFn = std::function<StableId()>;
    TransportStatusLabel(qt::TransportService* transport, StudioDocument* doc, TrackFn activeTrack, QWidget* parent = nullptr);
    // Recomputes the text and announces it per the rule above.
    void refresh();
    // Announce position: one announcement of the current text, whatever the throttle says.
    void announceNow();
    int announcements() const { return announcements_; }
    void setClock(std::function<qint64()> ms) { clock_ = std::move(ms); }
    QString compose();  // the status text for the current transport, song and track

private:
    qint64 now() const { return clock_ ? clock_() : mono_.elapsed(); }
    void announce();
    void showStatus(const QString& full);
    QString full_;  // the whole status (the label may show the compact form)
    qt::TransportService* transport_;
    StudioDocument* doc_;
    TrackFn activeTrack_;
    std::function<qint64()> clock_;
    QElapsedTimer mono_;
    QTimer timer_;
    QString lastAnnounced_;
    int lastState_ = -1;
    qint64 lastAnnounceMs_ = 0;
    int announcements_ = 0;
};

}  // namespace mg::gui
