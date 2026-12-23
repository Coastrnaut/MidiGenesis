#pragma once
// MG-504 preference feedback panel: the person picks two candidates of a task, says which one they prefer (or no
// preference) with an optional reason, sees their recorded choices and a summary (counts and the local estimate with
// its provisional label - their stated preference, not quality), and can reset the task's choices after a confirmation
// that names what stays (every candidate and the music) and that earlier choices remain in the song's history.
// Choices stay on this computer. Shown in the Compare candidates dock (Preferences tab).
#include <functional>

#include <QString>
#include <QStringList>
#include <QWidget>

#include "midigenesis/orchestration/preference_feedback.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace mg::gui {

class PreferenceFeedbackPanel : public QWidget {
    Q_OBJECT
public:
    explicit PreferenceFeedbackPanel(ws::WorkspaceService& song, QWidget* parent = nullptr);
    // Loads the candidates of the task this candidate belongs to.
    bool setTaskOf(const QString& candidateRecordHash);
    // The confirmation asked before a reset (default: a message box). Returns true to reset.
    void setResetConfirmation(std::function<bool(const QString& question)> confirm);
    void setPair(int first, int second);  // indices into the task's candidates
    void setReason(const QString& text);
    bool choose(orch::PreferenceChoice choice);
    bool reset();
    int candidateCount() const;
    QStringList choiceLines() const;
    QString summaryText() const;
    QString statusText() const;

private:
    void refresh();

    ws::WorkspaceService* song_;
    ws::TaskId task_;
    bool have_ = false;
    int realChoices_ = 0;    // MG-4175: choice lines in the list (the damaged line is not a choice)
    int damagedCount_ = 0;   // MG-4175: damaged entries named in the list
    QStringList candidates_;
    std::function<bool(const QString&)> confirm_;
    QComboBox* first_ = nullptr;
    QComboBox* second_ = nullptr;
    QLineEdit* reason_ = nullptr;
    QPushButton* preferFirst_ = nullptr;
    QPushButton* preferSecond_ = nullptr;
    QPushButton* noPreference_ = nullptr;
    QPushButton* reset_ = nullptr;
    QListWidget* choices_ = nullptr;
    QLabel* summary_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
