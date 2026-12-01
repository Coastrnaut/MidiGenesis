#pragma once
// Studio 2.0 global project header row (MG-397), shown by the StudioShell above the workspace tabs (`--shell=studio2`).
// A view only: refresh() reads the document's save tracker, checkpoint view and revision token, the routing table, the
// provider profiles, the Models panel's selected provider and the window's provider job count, and renders the Qt-free
// mg::shell::buildProjectHeader view. It owns and writes nothing, creates no provider or network object and never asks
// for consent. Retry save triggers the window's existing Edit > Retry save action.
#include <QWidget>

#include "midigenesis/shell/project_header.h"

class QLabel;
class QToolButton;

namespace mg::gui {

class MainWindow;

class ProjectHeaderBar : public QWidget {
    Q_OBJECT
public:
    explicit ProjectHeaderBar(MainWindow* window, QWidget* parent = nullptr);
    void refresh();
    const mg::shell::HeaderView& view() const { return view_; }
    mg::shell::HeaderInput currentInput() const;  // what refresh() renders (tests compare with the core function)

    QLabel* songLabel() const { return song_; }
    QLabel* branchLabel() const { return branch_; }
    QLabel* revisionLabel() const { return revision_; }
    QLabel* saveLabel() const { return save_; }
    QLabel* saveIconLabel() const { return saveIcon_; }
    QLabel* draftsLabel() const { return drafts_; }
    QLabel* providersLabel() const { return providers_; }
    QToolButton* retryButton() const { return retry_; }

private:
    MainWindow* w_;
    QLabel* song_ = nullptr;
    QLabel* branch_ = nullptr;
    QLabel* revision_ = nullptr;
    QLabel* save_ = nullptr;
    QLabel* saveIcon_ = nullptr;  // MG-403
    QLabel* drafts_ = nullptr;
    QLabel* providers_ = nullptr;
    QToolButton* retry_ = nullptr;
    mg::shell::HeaderView view_;
};

}  // namespace mg::gui
