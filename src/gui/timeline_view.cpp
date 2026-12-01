// Arrangement timeline view (MG-433..MG-436). See timeline_view.h.
#include "timeline_view.h"

#include <QAccessible>
#include <QEvent>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>

#include "document.h"
#include "midigenesis/pianoroll/palette.h"
#include "pianoroll_raster.h"

namespace mg::gui {

ArrangementTimelineView::ArrangementTimelineView(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("arrangementTimelineView");
    setAccessibleName(tr("Arrangement timeline"));
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(false);
    theme_ = mg::tl::timelineTheme(mg::roll::TrackPalette::builtin(), mg::roll::Theme::Light);
    vp_.zoom = {1, 32};
    vp_.scrollX = 0;
    layout_.width = width();
    layout_.height = height();
    if (doc_) connect(doc_, &StudioDocument::changed, this, &ArrangementTimelineView::rebuild);
    rebuild();
}

void ArrangementTimelineView::setViewport(const mg::roll::Viewport& vp) {
    vp_ = vp;
    update();
}

void ArrangementTimelineView::rebuild() {
    // The read model is rebuilt from the current document snapshot; a failed build shows the error, never a stale model.
    // The focused marker is re-derived by its section key (never by index), or cleared when the section is gone.
    const std::string focusedKey = focused_ && *focused_ < markers_.size() ? markers_[*focused_].key : std::string();
    focused_.reset();
    timeline_.reset();
    markers_.clear();
    modelError_.clear();
    if (doc_) {
        auto t = mg::tl::Timeline::build(doc_->comp());
        if (t.ok()) {
            timeline_ = std::make_unique<mg::tl::Timeline>(std::move(t).take());
            auto m = mg::tl::buildMarkers(*timeline_);
            if (m.ok()) markers_ = std::move(m).take();
            else modelError_ = QString::fromStdString(m.error().message);
        } else {
            modelError_ = QString::fromStdString(t.error().message);
        }
    }
    if (!focusedKey.empty())
        for (std::size_t i = 0; i < markers_.size(); ++i)
            if (markers_[i].key == focusedKey) focused_ = i;
    updateAccessibility();
    update();
}

mg::roll::DrawList ArrangementTimelineView::currentDrawList() const {
    mg::tl::TimelineFrame f;
    f.timeline = timeline_.get();
    f.markers = &markers_;
    f.focusedMarker = focused_;
    return mg::tl::buildTimelineDrawList(f, layout_, vp_, theme_);
}

QString ArrangementTimelineView::statusText() const {
    if (!modelError_.isEmpty()) return tr("Timeline unavailable: %1").arg(modelError_);
    if (markers_.empty()) return tr("No sections");
    if (focused_) return QString::fromStdString(markers_[*focused_].description);
    return tr("%n section(s)", nullptr, int(markers_.size()));
}

void ArrangementTimelineView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    paintDrawList(p, currentDrawList());
}

void ArrangementTimelineView::resizeEvent(QResizeEvent* e) {
    layout_.width = std::max(1, width());
    layout_.height = std::max(1, height());
    QWidget::resizeEvent(e);
}

void ArrangementTimelineView::focusMarker(std::optional<std::size_t> m, bool emitSignal) {
    focused_ = m;
    updateAccessibility();
    update();
    if (emitSignal && m) {
        const auto& mk = markers_[*m];
        emit sectionActivated(int(mk.section), qint64(mk.begin), qint64(mk.end));
    }
}

void ArrangementTimelineView::mousePressEvent(QMouseEvent* e) {
    const QPoint pt = e->position().toPoint();
    const int my = layout_.markerRowY();
    if (e->button() == Qt::LeftButton && pt.y() >= my && pt.y() < my + layout_.markerRowHeight && pt.x() >= layout_.headerWidth) {
        const auto cv = layout_.canvasViewport(vp_);
        if (auto hit = mg::tl::markerAt(markers_, cv, pt.x() - layout_.headerWidth)) focusMarker(hit->section, true);
    }
    setFocus(Qt::MouseFocusReason);
    QWidget::mousePressEvent(e);
}

void ArrangementTimelineView::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Right || e->key() == Qt::Key_Left) {
        if (auto next = mg::tl::adjacentMarker(markers_, focused_, e->key() == Qt::Key_Right ? 1 : -1)) {
            focusMarker(next, true);
            e->accept();
            return;
        }
    }
    QWidget::keyPressEvent(e);
}

bool ArrangementTimelineView::event(QEvent* e) {
    if (e->type() == QEvent::ToolTip) {
        auto* he = static_cast<QHelpEvent*>(e);
        const int my = layout_.markerRowY();
        if (he->pos().y() >= my && he->pos().y() < my + layout_.markerRowHeight && he->pos().x() >= layout_.headerWidth) {
            const auto cv = layout_.canvasViewport(vp_);
            if (auto hit = mg::tl::markerAt(markers_, cv, he->pos().x() - layout_.headerWidth)) {
                QToolTip::showText(he->globalPos(), QString::fromStdString(markers_[hit->section].description), this);
                return true;
            }
        }
        QToolTip::hideText();
        e->ignore();
        return true;
    }
    return QWidget::event(e);
}

void ArrangementTimelineView::updateAccessibility() {
    setAccessibleDescription(statusText());
    if (QAccessible::isActive()) {
        QAccessibleEvent ev(this, QAccessible::DescriptionChanged);
        QAccessible::updateAccessibility(&ev);
    }
}

}  // namespace mg::gui
