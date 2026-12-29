#pragma once
// Refused plan view (MG-624). Contract: specs/624-mg-624-refused-plan-retention/contracts/refused-plan.md.
// Shows the refused MGL plan the song keeps beside its refusal reasons (code, line:column, message as plain text, never
// colour alone), lets the person edit it and "Check again": the edit is checked locally and saved in the song before the
// result is shown (AiSongFlow::saveRepair); a valid plan moves the AI song flow to plan review. Nothing is sent to any
// model from here.
#include <QDialog>

class QLabel;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

class AiSongFlow;

class RefusedPlanDialog : public QDialog {
    Q_OBJECT
public:
    RefusedPlanDialog(AiSongFlow* flow, QWidget* parent = nullptr);
    QPlainTextEdit* editor() const { return editor_; }
    QLabel* reasonsLabel() const { return reasons_; }
    QLabel* resultLabel() const { return result_; }
    QPushButton* checkButton() const { return check_; }
    // Re-reads the newest refused attempt (its kept text and reasons).
    void reload();
    // Saves and checks the edited text locally; true when it is now a valid plan (the dialog then closes).
    bool checkAgain();

private:
    AiSongFlow* flow_;
    QLabel* intro_;
    QLabel* reasons_;
    QPlainTextEdit* editor_;
    QLabel* result_;
    QPushButton* check_;
};

}  // namespace mg::gui
