#pragma once
// MG-500 A/B audition panel: Play/Pause, "Hear A (original)", "Hear B (candidate)" and "Switch A/B" (Ctrl+T while the
// panel has focus) over the AbAuditionController, the current side and position in words, and the settings of the
// candidate that were replaced by the original's so that only the notes differ. Every control is a labelled button with
// a keyboard mnemonic; the active side is stated in text and on the checked button, never by colour alone. Not docked.
#include <QString>
#include <QWidget>

#include "ab_audition_controller.h"

class QLabel;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

class AbAuditionPanel : public QWidget {
    Q_OBJECT
public:
    explicit AbAuditionPanel(AbAuditionController* controller, QWidget* parent = nullptr);
    AbAuditionController* controller() const { return ab_; }
    QString stateText() const;
    QString alignedText() const;
    void refresh();

private:
    AbAuditionController* ab_;
    QPushButton* play_ = nullptr;
    QPushButton* hearA_ = nullptr;
    QPushButton* hearB_ = nullptr;
    QPushButton* toggle_ = nullptr;
    QLabel* state_ = nullptr;
    QPlainTextEdit* aligned_ = nullptr;
};

}  // namespace mg::gui
