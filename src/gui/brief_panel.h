#pragma once
// MG-447 brief panel: the musician's natural-language brief (prompt plus optional genre, mood, tempo, meter, duration,
// instruments and constraints). Every edit only marks the workspace draft "composer.brief" dirty (the periodic
// checkpoint keeps it); nothing is sent or started while typing. "Plan song" stores the exact brief first
// (composer::saveForDispatch over the attached workspace) and emits planRequested(ticket) only after the stored draft
// was re-read and matched; otherwise the status says the brief was not saved and nothing was started. No provider
// handle lives here. Shown in the composer tabs (Brief) and in the quick-start wizard.
#include <QString>
#include <QWidget>

#include "document.h"
#include "midigenesis/composer/brief.h"

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class BriefPanel : public QWidget {
    Q_OBJECT
public:
    explicit BriefPanel(StudioDocument* doc, QWidget* parent = nullptr);

    composer::SongBrief brief() const;   // what the controls show
    void setBrief(const composer::SongBrief& b);  // fills the controls and marks the draft dirty
    // Reloads the controls from the document's current draft (after attaching or switching branch).
    void reload();
    // Before a switch of branch: a typed brief that is not in the draft of the branch shown goes there. A read-only song keeps nothing.
    Status storeTyped();
    void setLayers(int layers);  // MG-3538: 0 = not chosen
    // Plan song: returns true when a ticket was emitted.
    bool planSong();
    // While the host runs a dispatch the Plan song action is disabled (one dispatch per press).
    void setDispatchBusy(bool busy);
    // MG-448: hosts that start work themselves (the quick-start wizard) hide the Plan song action.
    void setPlanActionVisible(bool visible);
    QString statusText() const;
    int issueCount() const { return issueCount_; }

signals:
    void planRequested(const mg::composer::BriefTicket& ticket);
    void briefEdited();  // MG-4498: a field changed, by typing or setBrief

private:
    void edited();
    void followDraft();
    void noteStored();
    void showBrief(const composer::SongBrief& b);
    void updateIssues();

    StudioDocument* doc_;
    QPlainTextEdit* prompt_ = nullptr;
    QComboBox* genre_ = nullptr;
    QLineEdit* mood_ = nullptr;
    QDoubleSpinBox* tempo_ = nullptr;
    QSpinBox* meterNum_ = nullptr;
    QComboBox* meterDen_ = nullptr;
    QDoubleSpinBox* seconds_ = nullptr;
    QSpinBox* layers_ = nullptr;
    QComboBox* tuning_ = nullptr;
    QPlainTextEdit* instruments_ = nullptr;
    QPlainTextEdit* constraints_ = nullptr;
    QLabel* issues_ = nullptr;
    QPushButton* plan_ = nullptr;
    QLabel* status_ = nullptr;
    bool loading_ = false;
    bool busy_ = false;
    // MG-3948: the text as the widget showed it after setBrief, and the brief's reading mark then. An unchanged text keeps
    // the mark; a new or changed text is marked new (composer::markNewBrief).
    std::string loadedPrompt_;
    std::optional<int> loadedReading_;
    int issueCount_ = 0;
    // What the tab shows belongs to one branch of one song folder; `seen_` is the draft stored there when it was last looked at.
    QString folder_, branch_;
    std::optional<QString> seen_;
    bool unstored_ = false;  // typed, and in no draft
};

}  // namespace mg::gui
