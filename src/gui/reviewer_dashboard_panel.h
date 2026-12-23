#pragma once
// MG-480 reviewer dashboard panel: for the chosen branch head, the measurement basis sentence (always shown), the
// counts (each the size of the list below it), review coverage per section in words, the unresolved measured findings
// (metric, bars, track, measured and typical value, deviation, section) and the earlier findings no longer flagged,
// and the metrics that could not be measured. Read only; Refresh (Alt+U) measures again. No score, grade or taste
// wording. Shown in the Roles dock (Review coverage tab).
#include <QString>
#include <QStringList>
#include <QWidget>

#include "midigenesis/orchestration/reviewer_dashboard.h"

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QTreeWidget;

namespace mg::gui {

class ReviewerDashboardPanel : public QWidget {
    Q_OBJECT
public:
    ReviewerDashboardPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent = nullptr);

    void refresh();
    bool selectBranch(const QString& name);
    QString basisText() const;
    QString countsText() const;
    QStringList coverageTexts() const;
    QStringList findingTexts() const;
    QStringList notMeasuredTexts() const;
    const orch::ReviewerDashboard& dashboard() const { return dashboard_; }

private:
    ws::WorkspaceService* song_;
    orch::SessionService* sessions_;
    orch::ReviewerDashboard dashboard_;
    QComboBox* branch_ = nullptr;
    QLabel* basis_ = nullptr;
    QLabel* counts_ = nullptr;
    QTreeWidget* coverage_ = nullptr;
    QTreeWidget* findings_ = nullptr;
    QListWidget* notMeasured_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
