#pragma once
// MG-522 take review: shows the pending take of the MidiRecorder with a quantize preview (grid and strength; the
// preview only changes this list, never the song) and Keep / Keep quantized / Discard. Keep commits exactly one
// document step through the recorder. Non-modal; it is shown by Stop and closes after Keep or Discard.
#include <QDialog>

#include "midi_recorder.h"

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class TakeReviewDialog : public QDialog {
    Q_OBJECT
public:
    explicit TakeReviewDialog(MidiRecorder* recorder, QWidget* parent = nullptr);
    void refresh();  // re-reads the pending take
    Tick grid() const;
    int strength() const;

private:
    void keep(bool quantized);
    void offerArmedTrack();
    MidiRecorder* recorder_;
    QComboBox* grid_;
    QSpinBox* strength_;
    QPlainTextEdit* preview_;
    QLabel* summary_;
    QPushButton* keep_;
    QPushButton* keepQuantized_;
    QPushButton* useArmed_;
    QPushButton* discard_;
};

}  // namespace mg::gui
