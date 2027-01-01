// MG-470 task event strip.
#include "task_event_strip.h"

#include <QAccessible>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include "agent_viz_style.h"
#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_catalog_view.h"
#include "timeline_view.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

TaskEventStrip::TaskEventStrip(StudioDocument* doc, ArrangementTimelineView* view, tl::SharedSelection* selection, QWidget* parent)
    : QWidget(parent), doc_(doc), view_(view), selection_(selection) {
    setObjectName("taskEventStrip");
    setAccessibleName(tr("Task activity and proposals on the arrangement"));
    setFocusPolicy(Qt::StrongFocus);
    setMinimumHeight(orch::kEventLaneHeight);
    if (doc_) connect(doc_, &StudioDocument::changed, this, &TaskEventStrip::refresh);
    if (view_) connect(view_, &ArrangementTimelineView::viewportChanged, this, qOverload<>(&QWidget::update));
    refresh();
}

void TaskEventStrip::setSession(const std::optional<ws::SessionId>& session) {
    session_ = session;
    refresh();
}

void TaskEventStrip::refresh() {
    timeline_ = {};
    status_.clear();
    auto* svc = doc_ ? doc_->workspaceService() : nullptr;
    if (!svc) {
        status_ = tr("Task activity is recorded only in a song workspace.");
    } else {
        std::optional<ws::SessionId> sid = session_;
        if (!sid) {
            auto sources = orch::roleCatalogSources(*svc);
            if (sources.ok())
                for (const auto& s : sources.value())
                    if (s.kind == orch::RoleCatalogSourceKind::Session && s.session) {
                        sid = s.session;  // newest first
                        break;
                    }
        }
        if (!sid) {
            status_ = tr("No stored orchestration session yet.");
        } else {
            auto t = orch::taskTimelineFor(*svc, *sid);
            if (t.ok()) {
                timeline_ = std::move(t).value();
                status_ = tr("%1 event(s) from session %2.").arg(timeline_.events.size()).arg(q(sid->str()));
            } else {
                status_ = tr("The session could not be read (%1): %2.").arg(q(t.error().code), q(t.error().message));
            }
        }
    }
    if (focused_ && *focused_ >= static_cast<int>(timeline_.events.size())) focused_.reset();
    updateGeometry();
    updateAccessibility();
    update();
}

std::vector<orch::EventRect> TaskEventStrip::rects() const {
    if (!view_ || !view_->timeline()) return {};
    const auto& layout = view_->layout();
    return orch::taskEventRects(timeline_, *view_->timeline(), layout.canvasViewport(view_->viewport()), layout.headerWidth);
}

QSize TaskEventStrip::sizeHint() const {
    const int lanes = std::max<int>(1, static_cast<int>(timeline_.laneRoles.size()));
    return {900, lanes * orch::kEventLaneHeight};
}

int TaskEventStrip::eventCount() const { return static_cast<int>(timeline_.events.size()); }

QString TaskEventStrip::eventLabel(int i) const {
    if (i < 0 || i >= eventCount()) return {};
    return q(timeline_.events[static_cast<std::size_t>(i)].label());
}

QRect TaskEventStrip::eventRect(int i) const {
    for (const auto& r : rects())
        if (static_cast<int>(r.event) == i) return QRect(int(r.x), int(r.y), int(r.w), int(r.h));
    return {};
}

bool TaskEventStrip::activateEvent(int i) {
    if (i < 0 || i >= eventCount()) return false;
    focused_ = i;
    const auto& e = timeline_.events[static_cast<std::size_t>(i)];
    detail_ = q(timeline_.details(static_cast<std::size_t>(i)));
    lastScope_.reset();
    if (view_ && view_->timeline() && doc_) {
        auto scope = orch::taskEventScope(e, *view_->timeline(), doc_->comp());
        if (scope.ok()) {
            lastScope_ = scope.value();
            if (selection_) selection_->chooseRange(scope.value());
            status_ = tr("Selected %1: %2").arg(q(e.key), q(tl::scopeText(scope.value(), *view_->timeline())));
        } else {
            status_ = tr("The region of %1 cannot be selected (%2): %3").arg(q(e.key), q(scope.error().code), q(scope.error().message));
        }
    }
    updateAccessibility();
    update();
    emit eventActivated(q(e.taskId), q(std::string(orch::taskEventKindName(e.kind))));
    return true;
}

void TaskEventStrip::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), palette().color(QPalette::Base));
    const QColor text = palette().color(QPalette::Text);
    const int header = view_ ? view_->layout().headerWidth : 0;
    // Lane labels in the header column (the role title).
    p.setPen(text);
    for (std::size_t l = 0; l < timeline_.laneRoles.size(); ++l) {
        const auto* prof = orch::findRoleProfile(timeline_.laneRoles[l]);
        const QString name = prof ? q(prof->title) : q(timeline_.laneRoles[l]);
        p.drawText(QRect(4, int(l) * orch::kEventLaneHeight, header - 8, orch::kEventLaneHeight), Qt::AlignVCenter | Qt::AlignLeft,
                   p.fontMetrics().elidedText(name, Qt::ElideRight, std::max(1, header - 8)));
    }
    p.save();
    p.setClipRect(QRect(header, 0, width() - header, height()));
    for (const auto& r : rects()) {
        const auto& e = timeline_.events[r.event];
        const QRect box(int(r.x), int(r.y), int(r.w), int(r.h));
        if (e.kind == orch::TaskEventKind::Task) {
            const auto cue = orch::vizCue(orch::taskStateName(e.state));
            const QColor c = agentVizColor(this, cue.colorToken);
            QColor fill = c;
            fill.setAlpha(40);
            p.fillRect(box, fill);
            p.setPen(QPen(c, 1));
            p.drawRect(box.adjusted(0, 0, -1, -1));
            p.setPen(text);
            p.drawText(box.adjusted(4, 0, -2, 0), Qt::AlignVCenter | Qt::AlignLeft,
                       p.fontMetrics().elidedText(q(e.label()), Qt::ElideRight, std::max(1, box.width() - 6)));
        } else {
            const QColor c = agentVizColor(this, "statusProposal");
            QPainterPath diamond;
            const QPointF m = QRectF(box).center();
            diamond.moveTo(m.x(), box.top());
            diamond.lineTo(box.right(), m.y());
            diamond.lineTo(m.x(), box.bottom());
            diamond.lineTo(box.left(), m.y());
            diamond.closeSubpath();
            p.fillPath(diamond, palette().color(QPalette::Base));
            p.setPen(QPen(c, 2));
            p.drawPath(diamond);
            p.drawText(box, Qt::AlignCenter, QStringLiteral("P"));  // letter cue, not colour alone
        }
        if (focused_ && static_cast<int>(r.event) == *focused_) {
            p.setPen(QPen(palette().color(QPalette::Highlight), 2, Qt::DashLine));
            p.drawRect(box.adjusted(-2, -2, 1, 1));
        }
    }
    p.restore();
    if (timeline_.events.empty()) {
        p.setPen(text);
        p.drawText(rect().adjusted(header + 4, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, status_);
    }
}

void TaskEventStrip::mousePressEvent(QMouseEvent* ev) {
    setFocus(Qt::MouseFocusReason);
    const auto hit = orch::hitTaskEvent(rects(), ev->position().toPoint().x(), ev->position().toPoint().y());
    if (hit) activateEvent(static_cast<int>(*hit));
    ev->accept();
}

void TaskEventStrip::keyPressEvent(QKeyEvent* ev) {
    const int n = eventCount();
    if (n == 0) return QWidget::keyPressEvent(ev);
    switch (ev->key()) {
        case Qt::Key_Right:
        case Qt::Key_Left: {
            const int step = ev->key() == Qt::Key_Right ? 1 : -1;
            focused_ = focused_ ? std::clamp(*focused_ + step, 0, n - 1) : 0;
            detail_ = q(timeline_.details(static_cast<std::size_t>(*focused_)));
            updateAccessibility();
            update();
            ev->accept();
            return;
        }
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Space:
            activateEvent(focused_ ? *focused_ : 0);
            ev->accept();
            return;
        default: break;
    }
    QWidget::keyPressEvent(ev);
}

void TaskEventStrip::updateAccessibility() {
    QString desc = q(timeline_.text());
    if (focused_) desc = eventLabel(*focused_) + QStringLiteral(". ") + desc;
    setAccessibleDescription(desc);
    if (QAccessible::isActive()) {
        QAccessibleEvent e(this, QAccessible::DescriptionChanged);
        QAccessible::updateAccessibility(&e);
    }
}

}  // namespace mg::gui
