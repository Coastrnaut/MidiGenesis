#pragma once
// MG-470 task event strip: stored task activity and proposal markers drawn under the arrangement timeline, on the same
// bar axis (it follows the timeline's viewport and header width). One lane per role; a task bar spans its region's
// bars with its state symbol and word; a proposal marker (stored candidate) sits at the start bar of its task region.
// Clicking a bar or marker, or Enter on the focused one, selects exactly the task's region in the studio's shared
// selection (bars and scope tracks through the MG-435 range selection) and shows the task's details (MG-468 card).
// Left/Right move between events. Reads stored records only; writes, starts and sends nothing. Not docked yet (shell
// integration seam): a host places it under an ArrangementTimelineView.
#include <QString>
#include <QWidget>
#include <optional>
#include <vector>

#include "document.h"
#include "midigenesis/orchestration/task_timeline_events.h"
#include "midigenesis/timeline/selection.h"

namespace mg::gui {

class ArrangementTimelineView;

class TaskEventStrip : public QWidget {
    Q_OBJECT
public:
    TaskEventStrip(StudioDocument* doc, ArrangementTimelineView* view, tl::SharedSelection* selection, QWidget* parent = nullptr);
    void refresh();  // newest stored session (or the one set) re-read
    void setSession(const std::optional<ws::SessionId>& session);
    int eventCount() const;
    QString eventLabel(int i) const;
    QRect eventRect(int i) const;  // widget coordinates of the drawn bar or marker
    std::optional<int> focusedEvent() const { return focused_; }
    bool activateEvent(int i);     // as a click: focus, select the region, show details
    QString detailText() const { return detail_; }
    QString statusText() const { return status_; }
    const std::optional<tl::RangeScope>& lastScope() const { return lastScope_; }
    const orch::TaskTimeline& events() const { return timeline_; }
    QSize sizeHint() const override;

signals:
    void eventActivated(const QString& taskId, const QString& kind);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void keyPressEvent(QKeyEvent*) override;

private:
    std::vector<orch::EventRect> rects() const;
    void updateAccessibility();

    StudioDocument* doc_;
    ArrangementTimelineView* view_;
    tl::SharedSelection* selection_;
    std::optional<ws::SessionId> session_;
    orch::TaskTimeline timeline_;
    std::optional<int> focused_;
    std::optional<tl::RangeScope> lastScope_;
    QString detail_, status_;
};

}  // namespace mg::gui
