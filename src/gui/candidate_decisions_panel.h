#pragma once
// Candidate decisions panel (MG-507..MG-510): the person's decisions on the assistants' saved candidates after comparing
// them. Every candidate version is a row described in words (branch, assistant role, provider and model label,
// status, content identity) so nothing depends on colour. MG-507: "Keep as alternative" (Alt+K) keeps the selected
// candidate as a named alternative under the suggested (editable) name; main is never changed and the origin of the new
// alternative is shown. Each action is a workspace call on the person's behalf; the list is re-read after each one.
#include <QString>
#include <QStringList>
#include <QWidget>

#include <vector>

#include "midigenesis/workspace/candidate_promotion.h"

class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTreeWidget;

namespace mg::gui {

class CandidateDecisionsPanel : public QWidget {
    Q_OBJECT
public:
    explicit CandidateDecisionsPanel(ws::WorkspaceService& song, QWidget* parent = nullptr);

    void refresh();
    int candidateCount() const;
    QStringList rowTexts() const;  // spoken text of every row, in order
    bool selectRow(int row);
    QString alternativeName() const;  // current (suggested or edited) name
    bool keepSelected();              // MG-507
    QString detailText() const;       // origin / preview / export details of the last action
    QString statusText() const;
    const std::vector<ws::CandidateVersion>& candidates() const { return candidates_; }

signals:
    void workspaceChanged();  // a branch or record was added (never main's music in MG-507)

private:
    const ws::CandidateVersion* selected() const;
    void onSelectionChanged();
    void updateButtons();

    ws::WorkspaceService* song_;
    std::vector<ws::CandidateVersion> candidates_;
    QTreeWidget* list_ = nullptr;
    QLineEdit* name_ = nullptr;
    QPushButton* keep_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QPlainTextEdit* detail_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
