#pragma once
// Composer workbench (MG-293): MGL plan view, offline role proposals, compare (semantic diff + critic summaries),
// audition, revise and approve, plus a read-only musical tool browser and the role profiles. All decisions are made by
// the Qt-free core (midigenesis/orchestration/workbench.h). The document changes only through loadPlanText and
// approveSelected, each exactly one StudioDocument undo step; generate, select, compare, audition and revise never
// change it. No provider is consulted and no network object exists: proposals are offline algorithmic.
// Contract: specs/293-mg-293-composer-workbench/contracts/workbench.md.
#include <QString>
#include <QWidget>
#include <cstdint>
#include <optional>

#include "midigenesis/workspace/workbench_bridge.h"
#include <vector>

#include "document.h"
#include "midigenesis/orchestration/workbench.h"

class QComboBox;
class QLabel;
class QTimer;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTabWidget;
class QTableWidget;
class QTreeWidget;

namespace mg::qt { class TransportService; }

namespace mg::gui {

class ComposerWorkbench : public QWidget {
    Q_OBJECT
public:
    // `transport` is the studio's single transport (MG-512); null = the panel owns a private logical one.
    ComposerWorkbench(StudioDocument* doc, qt::TransportService* transport, QWidget* parent = nullptr);

    // Plan tab
    bool loadPlanText(const QString& text, std::uint64_t seed);  // one undo step; diagnostics and no change on failure
    QPlainTextEdit* planView() const { return planView_; }
    QTreeWidget* outline() const { return outline_; }
    QString diagnosticsText() const;

    // Proposals tab
    bool generateProposals();
    void selectProposal(int row);
    bool compareSelected();
    bool reviseSelected(const orch::wb::OpRevision& r);
    bool approveSelected();
    // MG-568 follow-up (KJ-F3/F4): the person rejects the selected proposal. It leaves the list and the song is
    // unchanged (no undo step). In workspace mode a compared, stored candidate gets an MG-509 rejection record: its
    // music is kept and the rejection can be withdrawn in Candidate decisions.
    bool rejectSelected();
    bool auditionCandidate();
    bool auditionCurrent();
    const std::vector<orch::wb::Proposal>& proposals() const { return proposals_; }
    const std::optional<orch::wb::Preview>& currentPreview() const { return preview_; }
    // MG-329 (workspace mode): the saved candidate behind the current preview (hash, branch, revision).
    const std::optional<ws::WorkbenchPreview>& workspacePreview() const { return wsPreview_; }
    QListWidget* proposalList() const { return proposalList_; }
    QPlainTextEdit* compareView() const { return compareView_; }
    QPushButton* generateButton() const { return generateBtn_; }
    QPushButton* compareButton() const { return compareBtn_; }
    QPushButton* approveButton() const { return approveBtn_; }
    QPushButton* rejectButton() const { return rejectBtn_; }
    QPushButton* reviseButton() const { return reviseBtn_; }
    QSpinBox* reviseOpBox() const { return reviseOp_; }
    QLineEdit* reviseChordsEdit() const { return reviseChords_; }
    QSpinBox* reviseBarBox() const { return reviseBar_; }
    QSpinBox* reviseVelocityBox() const { return reviseVelocity_; }
    QSpinBox* reviseTransposeBox() const { return reviseTranspose_; }
    QSpinBox* reviseProgramBox() const { return reviseProgram_; }
    QSpinBox* reviseSeedBox() const { return reviseSeed_; }
    QComboBox* reviseMuteBox() const { return reviseMute_; }  // 0 unchanged, 1 on, 2 off

    // Tools and roles tabs
    QTableWidget* toolTable() const { return toolTable_; }
    QLineEdit* toolFilter() const { return toolFilter_; }
    int visibleToolCount() const;
    QListWidget* roleList() const { return roleList_; }

    QTabWidget* tabs() const { return tabs_; }
    QString statusText() const;
    QString lastError() const { return lastError_; }  // stable code of the last refusal ("" after a success)

signals:
    void approved();
    void auditionLoaded();

private:
    StudioDocument* doc_;
    qt::TransportService* transport_;
    QTabWidget* tabs_;
    QPlainTextEdit *planView_, *planInput_, *diagnostics_, *compareView_;
    QTreeWidget* outline_;
    QPushButton *loadBtn_, *generateBtn_, *compareBtn_, *approveBtn_, *rejectBtn_, *auditionCandBtn_, *auditionCurBtn_, *reviseBtn_, *removeOpBtn_;
    QSpinBox *seed_, *reviseOp_, *reviseBar_, *reviseVelocity_, *reviseTranspose_, *reviseProgram_, *reviseSeed_;
    QLineEdit *reviseChords_, *toolFilter_;
    QComboBox* reviseMute_;
    QListWidget *proposalList_, *roleList_;
    QPlainTextEdit* opsView_;
    QTableWidget* toolTable_;
    QLabel* status_;
    QLabel* renamedParts_;   // MG-5374: the line under the plan field, hidden when there is nothing to say
    QTimer* renamedTimer_;
    std::vector<orch::wb::Proposal> proposals_;
    std::optional<orch::wb::Preview> preview_;
    std::optional<ws::WorkbenchPreview> wsPreview_;  // MG-329
    int selected_ = -1;
    QString lastError_;
    bool detachedShown_ = false;  // MG-4053: the status says the plan is detached (cleared when the plan is back)

    void refreshPlan();
    void refreshRenamedParts();  // MG-5374
    void refreshButtons();
    void dropCandidateAudio();  // MG-518: candidate audio leaves the render cache when proposals change
    void refreshOps();
    void showPreview();
    void populateTools();
    void populateRoles();
    void filterTools(const QString& text);
    void reviseFromForm();
    void removeSelectedOp();
    void refuse(const QString& code, const QString& message);
    void setStatus(const QString& s);
};

}  // namespace mg::gui
