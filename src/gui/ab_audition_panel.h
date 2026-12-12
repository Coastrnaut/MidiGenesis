#pragma once
// MG-500 A/B audition panel: Play/Pause, "Hear A (original)", "Hear B (candidate)" and "Switch A/B" (Ctrl+T while the
// panel has focus) and the MG-501 loop region controls (from bar, to bar, lead-in, lead-out, "Loop these bars",
// "Clear loop") over the AbAuditionController, the current side and position in words, and the settings of the
// candidate that were replaced by the original's so that only the notes differ. Every control is a labelled button with
// a keyboard mnemonic; the active side is stated in text and on the checked button, never by colour alone. Not docked.
// MG-1073: "Start at bar n&umber" (spin box, Alt+U), "&Stop" (Alt+S: releases every note, back to the start bar) and
// "&Quit preview" (the cancel, Alt+Q, or Escape while the panel has focus: stops and unloads the pair; Alt+T and Alt+N
// are the Tools and Transport menu-bar access keys, so they are not used here); the state text says
// "from bar N", the state word (playing, paused, stopped, cleared) and "released K notes" after a switch or stop.
// MG-1381: "&Keep when switching" (Alt+K) chooses what a switch keeps: the same bar and beat, or the same elapsed time.
#include <QString>
#include <QWidget>

#include "ab_audition_controller.h"

class QComboBox;
class QKeyEvent;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class AbAuditionPanel : public QWidget {
    Q_OBJECT
public:
    explicit AbAuditionPanel(AbAuditionController* controller, QWidget* parent = nullptr);
    AbAuditionController* controller() const { return ab_; }
    QString stateText() const;
    QString alignedText() const;
    void refresh();

protected:
    void keyPressEvent(QKeyEvent* event) override;  // Escape cancels the preview (MG-1073)

private:
    AbAuditionController* ab_;
    QPushButton* play_ = nullptr;
    QPushButton* hearA_ = nullptr;
    QPushButton* hearB_ = nullptr;
    QPushButton* toggle_ = nullptr;
    QLabel* state_ = nullptr;
    QComboBox* alignment_ = nullptr;  // MG-1381
    // MG-501 loop region: bars, lead-in/out, apply and clear.
    QSpinBox* loopFrom_ = nullptr;
    QSpinBox* loopTo_ = nullptr;
    QSpinBox* leadIn_ = nullptr;
    QSpinBox* leadOut_ = nullptr;
    QPushButton* loopApply_ = nullptr;
    QPushButton* loopClear_ = nullptr;
    QPlainTextEdit* aligned_ = nullptr;
    // MG-1073 aligned audition controls.
    QSpinBox* startBar_ = nullptr;
    QPushButton* stop_ = nullptr;
    QPushButton* cancel_ = nullptr;
    QString refusal_;  // the last refused start bar, shown until the next state change
};

}  // namespace mg::gui
