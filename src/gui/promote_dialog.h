#pragma once
// MG-5379: the question how to promote a candidate, with its changed notes and its conflicts with the active branch above the choice.
#include <QDialog>
#include <QString>

#include "midigenesis/workspace/service.h"

namespace mg::gui {

// What the person reads, and the version of the branch that it was made for.
struct PromotionList {
    QString text;
    ws::RevisionId branchVersion;
};
// `branch` is the active branch's id, `branchName` its name as the window shows it. A list that can't be made says why.
PromotionList promotionList(ws::WorkspaceService& song, const QString& revision, const QString& hash, const QString& branch, const QString& branchName);

// Enter and Esc choose nothing: Cancel is the default button, and the other two take a click or Space.
class PromoteDialog : public QDialog {
    Q_OBJECT
public:
    // `whyAgain`: why this list follows another one; empty for the first.
    PromoteDialog(const QString& candidate, const QString& changes, const QString& whyAgain, QWidget* parent = nullptr);
    // "alternative", "stage" or empty (nothing chosen).
    const QString& choice() const { return choice_; }

private:
    QString choice_;
};

}  // namespace mg::gui
