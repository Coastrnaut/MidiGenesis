#pragma once
// MG-452 plan editor panel: edits a plan draft before any session exists - the structured brief (prompt, genre, mood,
// key, tempo, metre, target duration, instruments, constraints), the ordered sections (name, bars; add, remove, move)
// and which kinds of work run song-wide and per section. Typing only changes the in-memory draft: nothing is stored,
// started or sent until the person presses Save, Reject, Create alternative or Start. Preview shows the section bar
// ranges, the estimate and the exact task list a start would create, with problems listed as text by field. Plans are
// durable through orch::PlanEditor in the workspace store. Not docked yet (the studio shell hosts it later).
#include <QString>
#include <QStringList>
#include <QWidget>

#include <memory>

#include "midigenesis/orchestration/plan_editing.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;
class QTreeWidget;

namespace mg::gui {

class PlanEditorPanel : public QWidget {
    Q_OBJECT
public:
    // `sessions` may be null (Start then reports that no session service is available).
    PlanEditorPanel(ws::WorkspaceService& song, orch::SessionService* sessions, QWidget* parent = nullptr);

    orch::PlanDraft draft() const;          // the form as a draft
    void setDraft(const orch::PlanDraft& d);  // fills the form (no write)
    QString currentPlanId() const { return planId_; }
    QString headHash() const { return head_; }
    QString previewText() const;
    QString statusText() const;
    QStringList planLines() const;  // the plan selector entries

    bool preview();                       // validate and show; false when invalid
    bool save();
    bool reject(const QString& reason);
    bool createAlternative(const QString& name);
    bool start(ws::SessionMode mode, const QString& branch);
    bool openPlan(const QString& planId);  // load a stored plan into the form
    void newPlan();                        // default draft, not stored
    // MG-466 follow-up: a new unsaved plan filled with `d` (from the brief or the plan card); `source` names it in the
    // status ("the brief", "the plan card"). Nothing is stored until the person saves.
    void openDraft(const orch::PlanDraft& d, const QString& source);

private:
    void refreshPlans();
    void addSection();
    void removeSection();
    void moveSection(int delta);
    void showResult(const QString& text, bool ok);
    void markEdited();

    ws::WorkspaceService* song_;
    orch::SessionService* sessions_;
    std::unique_ptr<orch::PlanEditor> editor_;
    QString planId_, head_;
    bool loading_ = false;

    QComboBox* plans_ = nullptr;
    QLineEdit* name_ = nullptr;
    QPlainTextEdit* prompt_ = nullptr;
    QLineEdit* genre_ = nullptr;
    QLineEdit* mood_ = nullptr;
    QLineEdit* key_ = nullptr;
    QSpinBox* tempo_ = nullptr;
    QSpinBox* meterNum_ = nullptr;
    QComboBox* meterDen_ = nullptr;
    QSpinBox* target_ = nullptr;
    QLineEdit* instruments_ = nullptr;
    QPlainTextEdit* constraints_ = nullptr;
    QTableWidget* sections_ = nullptr;
    QPushButton* addSection_ = nullptr;
    QPushButton* removeSection_ = nullptr;
    QPushButton* upSection_ = nullptr;
    QPushButton* downSection_ = nullptr;
    QCheckBox* kinds_[8] = {};
    QPushButton* previewButton_ = nullptr;
    QTreeWidget* taskTree_ = nullptr;
    QPlainTextEdit* previewText_ = nullptr;
    QLineEdit* reason_ = nullptr;
    QLineEdit* altName_ = nullptr;
    QComboBox* mode_ = nullptr;
    QLineEdit* branch_ = nullptr;
    QPushButton* saveButton_ = nullptr;
    QPushButton* rejectButton_ = nullptr;
    QPushButton* altButton_ = nullptr;
    QPushButton* startButton_ = nullptr;
    QPushButton* newButton_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
