#pragma once
// MG-2218 sound cues of the layered piano roll: one short sound for a note, a rest and a locked place, played when the
// listening position or the note cursor moves. Off until the person switches them on; the choice is a per-user setting
// ("ui/rollSoundCues"). The cues have a player of their own (the class the studio plays previews with), so the shared
// transport keeps its song and its position, and a cue is left out while the transport plays.
#include <QObject>
#include <QString>
#include <optional>

#include "midigenesis/pianoroll/sound_cues.h"
#include "midigenesis/qt/transport.h"

class QTimer;

namespace mg::gui {

class LayeredRollWidget;

class RollSoundCues : public QObject {
    Q_OBJECT
public:
    // `transport` must outlive this object. Sound reaches a device only when the transport uses one.
    RollSoundCues(qt::TransportService* transport, QString settingsFile, QObject* parent = nullptr);
    void attach(LayeredRollWidget* roll);
    bool enabled() const { return enabled_; }
    void setEnabled(bool on);  // stores the choice
    void play(mg::roll::PlaceKind kind);
    int played() const { return played_; }
    std::optional<mg::roll::PlaceKind> last() const { return last_; }
    qt::PreviewPlayer* player() const { return player_; }

private:
    qt::TransportService* transport_;
    QString file_;
    qt::PreviewPlayer* player_;
    QTimer* end_;
    bool enabled_ = false;
    int played_ = 0;
    std::optional<mg::roll::PlaceKind> last_;
};

}  // namespace mg::gui
