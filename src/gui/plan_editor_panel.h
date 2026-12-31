#pragma once
// MG-452 plan editor panel: edits a plan draft before any session exists - the structured brief (prompt, genre, mood,
// key, tempo, metre, target duration, instruments, constraints), the ordered sections (name, bars; add, remove, move)
// and which kinds of work run song-wide and per section. Typing only changes the in-memory draft: nothing is stored,
// started or sent until the person presses Save, Reject, Create alternative or Start. Preview shows the section bar
// ranges, the estimate and the exact task list a start would create, with problems listed as text by field. Plans are
// durable through orch::PlanEditor in the workspace store. Shown in the composer tabs (Plan editor).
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

// MG-3985: what approving the AI plan in review uses, told before the press. `refusal` is empty when approval may go on;
// otherwise it names the plan, the reason and a way on, and `draft` isn't used.
struct ReviewedPlan {
    orch::PlanDraft draft;
    QString line;
    QString refusal;
    QString unused;  // MG-3987: names the changed fields that this song will not use; empty when there are none
};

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
    void setBranch(const QString& name);   // MG-4958: the branch in front, for the Branch field that the person has not edited
    bool openPlan(const QString& planId);  // load a stored plan into the form
    void newPlan();                        // default draft, not stored
    // MG-466 follow-up: a new unsaved plan filled with `d` (from the brief or the plan card); `source` names it in the
    // status ("the brief", "the plan card"). Nothing is stored until the person saves.
    void openDraft(const orch::PlanDraft& d, const QString& source);

    // MG-3985: the AI plan `aiPlan` (planning attempt id) is in review and `d` is its stored draft. Keeps the form when it
    // holds a usable plan of it; otherwise shows the plan saved last for it, or `d` when none was saved.
    void openAiPlan(const QString& aiPlan, const orch::PlanDraft& d);
    // Edit plan: the same, but a saved plan that can't be used gives way to `d`.
    void openAiDraft(const QString& aiPlan, const orch::PlanDraft& d);
    // What approving `aiPlan` uses. Reads the form only, never the store.
    ReviewedPlan reviewFor(const QString& aiPlan) const;

signals:
    void contentChanged();  // MG-3985: the form or the plan that it belongs to changed
    void valueEdited(const QString& field);  // MG-3988: tempo, meter or key changed, and not by filling the form
    void planOpened();                       // MG-3988: a stored plan is in the form

private:
    void refreshPlans();
    void addSection();
    void removeSection();
    void moveSection(int delta);
    void showResult(const QString& text, bool ok);
    void markEdited();
    void changed();
    bool holdsUsable(const QString& aiPlan) const;
    void rememberAiForm(const QString& aiPlan, const orch::PlanDraft& d);
    QString unusedChanges(const orch::PlanDraft& now) const;
    void fillFromAiPlan(const QString& aiPlan, const orch::PlanDraft& d);

    ws::WorkspaceService* song_;
    orch::SessionService* sessions_;
    std::unique_ptr<orch::PlanEditor> editor_;
    QString planId_, head_;
    bool loading_ = false;
    // MG-3985: the AI plan that the content comes from (empty: another plan), the form right after it was filled, opened or
    // saved, the stored plan's status, and why the plan saved for the AI plan can't be read.
    QString aiPlan_, unreadable_;
    orch::PlanDraft asFilled_;
    // MG-3987: what the form returns when it is filled from the AI plan `aiFormOf_`; Save and opening a plan don't change it.
    orch::PlanDraft aiForm_;
    QString aiFormOf_;
    orch::PlanStatus stored_ = orch::PlanStatus::Draft;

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
