#pragma once
// MG-595 AI activity view: one place showing what the AI is doing now - tasks working now, each open song session with
// counted progress, approvals waiting, contextual actions needing attention and the recorded cost - built from durable
// records only (orch::buildAiActivity) and linked to the details (Enter or double-click on a row emits
// detailsRequested). AiActivityButton is a status-bar button with the short summary ("AI: 1 working, 2 to approve") that
// opens the view in one step. installAiActivity places both in a studio window (dock "dockAiActivity" plus a permanent
// status-bar button) in one call, so the MG-584 information architecture can move them. Nothing here writes or sends.
#include <QString>
#include <QToolButton>
#include <QWidget>

#include <functional>
#include <optional>

#include "midigenesis/orchestration/ai_activity.h"

class QLabel;
class QPushButton;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;

namespace mg::gui {

class MainWindow;

class AiActivityView : public QWidget {
    Q_OBJECT
public:
    using WorkspaceGetter = std::function<ws::WorkspaceService*()>;
    explicit AiActivityView(WorkspaceGetter workspace, QWidget* parent = nullptr);

    // Re-reads the durable records. False when there is no song workspace or the read failed (said in the summary).
    bool refresh();
    const std::optional<orch::AiActivity>& activity() const { return activity_; }
    QString summaryText() const;   // e.g. "AI: 1 working, 2 to approve" | "AI: idle" | "AI: no song workspace"
    QString detailText() const;    // every row as text, section by section
    QTreeWidget* tree() const { return tree_; }
    // Emits detailsRequested for the row (false when the row carries no link).
    bool activateRow(QTreeWidgetItem* item);

signals:
    void detailsRequested(const orch::ActivityLink& link);
    void refreshed(const QString& summary);

private:
    WorkspaceGetter workspace_;
    std::optional<orch::AiActivity> activity_;
    QString summary_;
    QLabel* summaryLabel_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QTreeWidget* tree_ = nullptr;
};

class AiActivityButton : public QToolButton {
    Q_OBJECT
public:
    explicit AiActivityButton(AiActivityView* view, QWidget* parent = nullptr);
    void sync();  // text and accessible description follow the view's summary

private:
    AiActivityView* view_;
};

// Dock "dockAiActivity" (right area, hidden until opened) and a permanent status-bar button "aiActivityButton" that
// shows and focuses it; a 5-second read-only refresh while the window is visible; details route to the Roles views
// (task, session), the AI composer's Approvals (approval, stored action) and Cost and tokens (cost) tabs.
AiActivityView* installAiActivity(MainWindow* window);

}  // namespace mg::gui
