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
#include "midigenesis/timeline/lanes.h"
#include "midigenesis/timeline/range.h"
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

void ArrangementTimelineView::setTheme(mg::roll::Theme t) {
    rollTheme_ = t;
    theme_ = mg::tl::timelineTheme(mg::roll::TrackPalette::builtin(), t);
    update();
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
    scene_.reset();
    markers_.clear();
    modelError_.clear();
    if (doc_) {
        auto t = mg::tl::Timeline::build(doc_->comp());
        if (t.ok()) {
            timeline_ = std::make_unique<mg::tl::Timeline>(std::move(t).take());
            auto sc = mg::roll::Scene::build(doc_->comp());
            if (sc.ok()) scene_ = std::make_unique<mg::roll::Scene>(std::move(sc).take());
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
    if (selection_ && timeline_) selection_->reconcile(*timeline_);
    if (selection_ && selection_->range()) {  // re-derive the live scope on the new snapshot, or drop it
        if (!timeline_) {
            selection_->clearRange();
        } else {
            auto r = mg::tl::remapScope(*selection_->range(), *timeline_, doc_->comp());
            if (r.ok()) selection_->setRange(std::move(r).take());
            else selection_->clearRange();
        }
    }
    if (!laneStatus_.isEmpty()) {  // refresh the lane description from the new snapshot, or drop it
        const mg::tl::TrackLane* lane = (timeline_ && selection_) ? timeline_->lane(selection_->activeTrack()) : nullptr;
        laneStatus_ = lane ? QString::fromStdString(mg::tl::laneCues(*lane, mg::tl::anySolo(*timeline_)).description) : QString();
    }
    updateAccessibility();
    update();
}

mg::roll::DrawList ArrangementTimelineView::currentDrawList() const {
    mg::tl::TimelineFrame f;
    f.timeline = timeline_.get();
    f.markers = &markers_;
    f.focusedMarker = focused_;
    f.scene = scene_.get();
    f.palette = &mg::roll::TrackPalette::builtin();
    f.theme = rollTheme_;
    f.layers = layers_;
    std::optional<mg::tl::RangeScope> range;
    if (selection_) {
        f.activeTrack = selection_->activeTrack();
        f.selectedTracks = selection_->tracks();
        range = selection_->range();
    }
    if (range && timeline_) {
        f.range = &*range;
        f.rangeText = mg::tl::scopeText(*range, *timeline_);
    }
    return mg::tl::buildTimelineDrawList(f, layout_, vp_, theme_);
}

QString ArrangementTimelineView::statusText() const {
    if (!modelError_.isEmpty()) return tr("Timeline unavailable: %1").arg(modelError_);
    QString primary;
    if (!laneStatus_.isEmpty()) primary = syncMessage_.isEmpty() ? laneStatus_ : laneStatus_ + "; " + syncMessage_;
    else if (!syncMessage_.isEmpty()) primary = syncMessage_;
    else if (markers_.empty()) primary = tr("No sections");
    else if (focused_) primary = QString::fromStdString(markers_[*focused_].description);
    else primary = tr("%n section(s)", nullptr, int(markers_.size()));
    // MG-435 visible scope: the exact selected range, also read by screen readers.
    if (selection_ && selection_->range() && timeline_)
        primary += tr("; selected: %1").arg(QString::fromStdString(mg::tl::scopeText(*selection_->range(), *timeline_)));
    return primary;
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
    laneStatus_.clear();
    syncMessage_.clear();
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
        if (auto hit = mg::tl::markerAt(markers_, cv, pt.x() - layout_.headerWidth)) {
            focusMarker(hit->section, true);
            anchorBar_ = focusBar_ = -1;
            if (timeline_ && doc_) setScope(mg::tl::selectSectionRange(*timeline_, doc_->comp(), hit->section));  // all tracks
        }
    } else if (e->button() == Qt::LeftButton && timeline_) {
        if (auto lane = mg::tl::laneAt(layout_, pt.y(), timeline_->lanes().size())) {
            const bool additive = (e->modifiers() & Qt::ControlModifier) != 0;
            selectLane(*lane, additive);
            if (pt.x() >= layout_.headerWidth && doc_) {  // canvas: bar scope on this lane; shift-click extends
                const int bar = mg::tl::barAtColumn(*timeline_, layout_.canvasViewport(vp_), pt.x() - layout_.headerWidth);
                const bool extend = (e->modifiers() & Qt::ShiftModifier) && anchorBar_ >= 0;
                if (!extend) anchorBar_ = bar;
                focusBar_ = bar;
                // The lane's track, or every selected track when several are selected (Ctrl+click adds lanes).
                scopeTracks_ = {timeline_->lanes()[*lane].trackId};
                if (selection_ && selection_->tracks().size() > 1 && selection_->isSelected(scopeTracks_.front()))
                    scopeTracks_ = selection_->tracks();
                const auto br = mg::tl::extendBars(anchorBar_, focusBar_);
                setScope(mg::tl::selectBars(*timeline_, doc_->comp(), br.first, br.end, scopeTracks_));
            }
        }
    }
    setFocus(Qt::MouseFocusReason);
    QWidget::mousePressEvent(e);
}

void ArrangementTimelineView::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape && selection_ && selection_->range()) {
        selection_->clearRange();
        anchorBar_ = focusBar_ = -1;
        e->accept();
        return;
    }
    if ((e->key() == Qt::Key_Right || e->key() == Qt::Key_Left) && (e->modifiers() & Qt::ShiftModifier) && anchorBar_ >= 0 &&
        timeline_ && doc_) {
        // Shift+Left/Right extend the bar range from the anchor (keyboard equivalent of shift-click).
        focusBar_ = std::max(0, focusBar_ + (e->key() == Qt::Key_Right ? 1 : -1));
        const auto br = mg::tl::extendBars(anchorBar_, focusBar_);
        setScope(mg::tl::selectBars(*timeline_, doc_->comp(), br.first, br.end, scopeTracks_));
        e->accept();
        return;
    }
    if (e->key() == Qt::Key_Right || e->key() == Qt::Key_Left) {
        if (auto next = mg::tl::adjacentMarker(markers_, focused_, e->key() == Qt::Key_Right ? 1 : -1)) {
            focusMarker(next, true);
            e->accept();
            return;
        }
    }
    if ((e->key() == Qt::Key_Down || e->key() == Qt::Key_Up) && timeline_ && !timeline_->lanes().empty()) {
        // Up/Down move the active lane over all lanes, including lanes below the visible height.
        const auto& lanes = timeline_->lanes();
        std::size_t cur = lanes.size();
        if (selection_)
            for (std::size_t i = 0; i < lanes.size(); ++i)
                if (lanes[i].trackId == selection_->activeTrack()) cur = i;
        std::size_t next = 0;
        if (cur == lanes.size()) next = e->key() == Qt::Key_Down ? 0 : lanes.size() - 1;
        else if (e->key() == Qt::Key_Down) next = std::min(cur + 1, lanes.size() - 1);
        else next = cur == 0 ? 0 : cur - 1;
        selectLane(next);
        e->accept();
        return;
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

ArrangementTimelineView::~ArrangementTimelineView() {
    if (selection_) selection_->unsubscribe(selectionToken_);
}

void ArrangementTimelineView::setSelectionModel(mg::tl::SharedSelection* sel) {
    if (selection_) selection_->unsubscribe(selectionToken_);
    selection_ = sel;
    selectionToken_ = 0;
    if (selection_) {
        selectionToken_ = selection_->subscribe([this](const mg::tl::SharedSelection&) {
            updateAccessibility();
            update();
        });
        if (timeline_) selection_->reconcile(*timeline_);
    }
    update();
}

void ArrangementTimelineView::setLayerModel(mg::roll::TrackLayerModel* layers) {
    layers_ = layers;
    update();
}

void ArrangementTimelineView::selectLane(std::size_t lane, bool additive) {
    if (!timeline_ || lane >= timeline_->lanes().size()) return;
    const StableId id = timeline_->lanes()[lane].trackId;
    syncMessage_.clear();
    laneStatus_ = QString::fromStdString(mg::tl::laneCues(timeline_->lanes()[lane], mg::tl::anySolo(*timeline_)).description);
    if (selection_) {
        selection_->selectTrack(id, additive);
        if (layers_) {
            const Status st = mg::tl::syncActiveLayer(*selection_, *layers_);
            if (!st.ok())
                syncMessage_ = st.error().code == "pianoroll.layer_hidden"
                                   ? tr("Track selected; its piano-roll layer is hidden, so the roll's active track is unchanged")
                                   : tr("Track selected; the piano roll has no layer for it (%1)").arg(QString::fromStdString(st.error().code));
        }
    }
    updateAccessibility();
    update();
    emit trackActivated(quint64(id));
}

void ArrangementTimelineView::setScope(mg::Result<mg::tl::RangeScope> r) {
    if (!r.ok()) {
        syncMessage_ = tr("Range not selected: %1").arg(QString::fromStdString(r.error().message));
        updateAccessibility();
        return;
    }
    const auto begin = r.value().begin, end = r.value().end;
    if (selection_) selection_->setRange(std::move(r).take());
    updateAccessibility();
    update();
    emit rangeSelected(qint64(begin), qint64(end));
}

void ArrangementTimelineView::updateAccessibility() {
    setAccessibleDescription(statusText());
    if (QAccessible::isActive()) {
        QAccessibleEvent ev(this, QAccessible::DescriptionChanged);
        QAccessible::updateAccessibility(&ev);
    }
}

}  // namespace mg::gui
