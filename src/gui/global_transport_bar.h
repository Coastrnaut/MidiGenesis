#pragma once
// Studio 2.0 global transport (MG-396): one transport bar in the shell header, shared by all five workspaces. It shows
// and drives the window's single TransportService (MG-512): Play/Pause, Stop, Return to start, Loop, a seek slider,
// the position (bar.beat.tick) and the tempo, key and meter of the song at the playhead. Every button runs the same
// dispatcher command as the Transport menu and its keys (Space, period, Ctrl+L). Workspace and level switches never
// touch it; playback only starts on an explicit Play.
#include <QWidget>

#include "midigenesis/shell/transport_bar.h"

class QLabel;
class QSlider;
class QTimer;
class QToolButton;

namespace mg::gui {

class MainWindow;

class GlobalTransportBar : public QWidget {
    Q_OBJECT
public:
    explicit GlobalTransportBar(MainWindow* window, QWidget* parent = nullptr);
    mg::shell::TransportReadout readout() const { return readout_; }
    QToolButton* playButton() const { return play_; }
    QToolButton* stopButton() const { return stop_; }
    QToolButton* startButton() const { return start_; }
    QToolButton* loopButton() const { return loop_; }
    QSlider* seekSlider() const { return seek_; }
    QLabel* positionLabel() const { return position_; }
    QLabel* tempoLabel() const { return tempo_; }
    QLabel* keyLabel() const { return key_; }
    QLabel* meterLabel() const { return meter_; }

public slots:
    void refresh();  // re-reads the transport snapshot and the song at the playhead

signals:
    void playheadMoved(qint64 tick);  // song tick of the playhead (for the timeline views' shared playhead)

private:
    MainWindow* w_;
    mg::shell::TransportReadout readout_;
    QToolButton *play_, *stop_, *start_, *loop_;
    QSlider* seek_;
    QLabel *position_, *tempo_, *key_, *meter_, *state_;
    QTimer* tick_;
    bool seeking_ = false;
};

}  // namespace mg::gui
