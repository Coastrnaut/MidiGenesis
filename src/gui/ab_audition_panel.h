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
// MG-1381: "Keep when switching" (Alt+Z) chooses what a switch keeps: the same bar and beat, or the same elapsed time.
// MG-1382: four shortcuts work while the focus is in this panel, each listed and changeable in the keyboard action map:
// switch (Ctrl+T), play or pause (Ctrl+P), stop (Ctrl+.) and accept the candidate (Ctrl+Shift+A). One line names the
// current keys. The panel only asks its host to accept (setAcceptHandler) and states the outcome in words.
#include <QString>
#include <QWidget>
#include <functional>
#include <optional>

#include "ab_audition_controller.h"
#include "midigenesis/orchestration/pairwise_judge.h"

class QComboBox;
class QKeyEvent;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QShortcut;
class QSpinBox;

namespace mg::gui {

class AbAuditionPanel : public QWidget {
    Q_OBJECT
public:
    explicit AbAuditionPanel(AbAuditionController* controller, QWidget* parent = nullptr);
    AbAuditionController* controller() const { return ab_; }
    QString stateText() const;
    QString alignedText() const;
    // MG-1389: the two-order judge reading of the loaded pair, handed in by the host (recorded or mock; the panel never
    // asks a judge). `pairId` is the loaded pair's id: a reading for another pair shows no verdict. Loading another pair
    // clears it. judgeText() is the line in words; alignedText() starts with the raw/aligned render labels.
    void setJudgeDecision(std::optional<orch::PairDecision> decision, const QString& pairId);
    QString judgeText() const;
    void refresh();
    // MG-1382: the host decides whether side B can be accepted (`why` says what to do first when it can't) and does the
    // work; the handler returns the outcome sentence. A new accept state clears the last outcome.
    void setAcceptHandler(std::function<QString()> accept) { accept_ = std::move(accept); }
    void setAcceptState(bool available, const QString& why);
    void requestAccept();
    // MG-3794: for a host whose side B is only heard: no accept button and key, `nameA` and `nameB` in the side buttons,
    // and the panel's keys listed under `idPrefix` ("<prefix>.abPlay") with the label `where` and the scope `scope`.
    void listenOnly(const QString& idPrefix, const QString& where, const QString& scope, const QString& nameA, const QString& nameB);
    QString outcomeText() const;
    QString keysText() const;

protected:
    void keyPressEvent(QKeyEvent* event) override;  // Escape cancels the preview (MG-1073)
    void changeEvent(QEvent* event) override;       // the window is active again: a key may have been changed (MG-1382)
    void showEvent(QShowEvent* event) override;

private:
    AbAuditionController* ab_;
    QPushButton* play_ = nullptr;
    QPushButton* hearA_ = nullptr;
    QPushButton* hearB_ = nullptr;
    QPushButton* toggle_ = nullptr;
    QLabel* state_ = nullptr;
    QLabel* judge_ = nullptr;  // MG-1389
    std::optional<orch::PairDecision> judgeDecision_;
    QString judgePair_;
    QString judgeKey_;  // keyB of the pair the reading was given for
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
    // MG-1382 keyboard accept.
    QShortcut* addKey(const char* id, const QString& label, const QKeySequence& key, std::function<void()> run);
    void showKeys();
    void setOutcome(const QString& text);
    QShortcut* toggleKey_ = nullptr;
    QShortcut* playKey_ = nullptr;
    QShortcut* stopKey_ = nullptr;
    QShortcut* acceptKey_ = nullptr;
    QPushButton* acceptButton_ = nullptr;
    QLabel* keys_ = nullptr;
    QLabel* outcome_ = nullptr;
    std::function<QString()> accept_;
    bool acceptAvailable_ = false;
    QString acceptWhy_;
    QString refusal_;  // the last refused start bar, shown until the next state change
};

}  // namespace mg::gui
