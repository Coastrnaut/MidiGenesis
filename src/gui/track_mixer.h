#pragma once
// MG-516 studio "Track mixer" panel. One row per track:
//  score values (saved with the project, one undo step each): Mute, Solo (playback flags), MIDI volume (CC7) and
//  MIDI pan (CC10) at the start of the track (written into exported MIDI);
//  preview-only values (never saved in the score, never exported): trim (dB) and preview mute.
// A state column states in words why a track is or is not heard (solo elsewhere, muted, preview muted, empty), so the
// solo logic never relies on colour. Score edits go through StudioDocument::apply (workspace bridge seam, MG-327).
#include <QWidget>
#include <functional>

#include "document.h"
#include "midigenesis/export/mixer.h"

class QLabel;
class QPushButton;
class QTableWidget;
class QTimer;

namespace mg::qt { class MeterService; }

namespace mg::gui {

class TrackMixerPanel : public QWidget {
    Q_OBJECT
public:
    explicit TrackMixerPanel(StudioDocument* doc, QWidget* parent = nullptr);
    enum Column { Name, Mute, Solo, State, Volume, Pan, Trim, PreviewMute, Meter, ColumnCount };  // Meter: MG-517

    // Score edits (one undo step each; false with a reason on refusal).
    bool setMute(StableId track, bool muted, QString* error = nullptr);
    bool setSolo(StableId track, bool solo, QString* error = nullptr);
    // MG-1659: solo only `track` (every other solo cleared) as one undo step "Solo only this track". Refusals:
    // mixer.no_track, mixer.no_change (already the only soloed track; no undo step).
    bool setExclusiveSolo(StableId track, QString* error = nullptr);
    bool setMidiVolume(StableId track, int value, QString* error = nullptr);  // -1 removes
    bool setMidiPan(StableId track, int value, QString* error = nullptr);     // -1 removes
    // Preview-only edits (no document change).
    void setPreviewTrim(StableId track, double db);
    void setPreviewMute(StableId track, bool muted);
    void resetPreview();
    const exporter::PreviewMix& previewMix() const { return mix_; }
    QString stateText(StableId track) const;
    QTableWidget* table() const { return table_; }
    QString statusText() const;
    // MG-517: measured levels (peak/RMS dBFS of the rendered audio at the transport playhead, never simulated).
    void setMeterService(qt::MeterService* meters);
    void refreshMeters();              // a lookup only (no rendering); runs every 100 ms while shown
    QString meterText(StableId track) const;
    QString masterMeterText() const;
    QString meterModeText() const;

signals:
    void previewMixChanged();  // preview renders must be redone; the score did not change

private:
    void refresh();
    void scheduleRefresh();
    bool applyScore(const QString& label, const std::function<Status(Composition&)>& op, QString* error);

    StudioDocument* doc_;
    QTableWidget* table_;
    QLabel *legend_, *status_;
    QPushButton* reset_;
    QPushButton* exclusiveSolo_ = nullptr;  // MG-1659: acts on the current row
    void exclusiveSoloCurrentRow();
    exporter::PreviewMix mix_;
    bool updating_ = false;
    qt::MeterService* meters_ = nullptr;
    QLabel *meterMode_ = nullptr, *masterMeter_ = nullptr;
    QPushButton* meterReset_ = nullptr;
    QTimer* meterTimer_ = nullptr;

protected:
    void showEvent(QShowEvent* e) override;
    void hideEvent(QHideEvent* e) override;
};

}  // namespace mg::gui
