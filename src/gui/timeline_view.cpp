// Arrangement timeline view (MG-433..MG-436). See timeline_view.h.
#include "timeline_view.h"

#include <QAccessible>
#include <climits>
#include <QEvent>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QWheelEvent>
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
    layout_.minimapHeight = 14;  // MG-436 overview strip
    scrollBar_ = new QScrollBar(Qt::Horizontal, this);
    scrollBar_->setObjectName("timelineScrollBar");
    scrollBar_->setAccessibleName(tr("Timeline horizontal scroll"));
    connect(scrollBar_, &QScrollBar::valueChanged, this, [this](int v) {
        if (syncingBar_) return;
        mg::roll::Viewport c = layout_.canvasViewport(vp_);
        c.scrollX = v;
        setView(c, true);
    });
    layout_.width = std::max(1, width());
    layout_.height = std::max(1, height() - scrollBar_->sizeHint().height());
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
    autoFit_ = false;  // MG-445: an explicitly set viewport is kept on resize and rebuild (clamped only)
    syncScrollBar();  // MG-445: a linked view's scroll bar follows programmatic viewport changes too
    updateAccessibility();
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
    timeTimeline_.reset();
    timeScene_.reset();
    timeMarkers_.clear();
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
        if (timeline_ && axis_ == Axis::Time) buildTimeCopies();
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
            if (r.ok()) selection_->setRange(std::move(r).take(), mg::tl::SelectionCause::Derived);  // MG-4079: no new choice
            else selection_->clearRange();
        }
    }
    if (!laneStatus_.isEmpty()) {  // refresh the lane description from the new snapshot, or drop it
        const mg::tl::TrackLane* lane = (timeline_ && selection_) ? timeline_->lane(selection_->activeTrack()) : nullptr;
        laneStatus_ = lane ? QString::fromStdString(mg::tl::laneCues(*lane, mg::tl::anySolo(*timeline_)).description) : QString();
    }
    if (timeline_ && autoFit_) {
        vp_ = mg::tl::fitSong(layout_.canvasViewport(vp_), drawn()).vp;  // overview first (S512)
    } else if (timeline_) {
        vp_ = mg::tl::clampToSong(layout_.canvasViewport(vp_), drawn());
    }
    syncScrollBar();
    updateAccessibility();
    update();
}

// MG-1386: what is drawn on the time axis. A song that doesn't fit the axis is reported, never drawn on the other one.
void ArrangementTimelineView::buildTimeCopies() {
    auto timeline = mg::tl::timeCopy(*timeline_);
    auto notes = mg::tl::timeCopy(doc_->comp());
    if (!timeline.ok() || !notes.ok()) {
        modelError_ = QString::fromStdString((timeline.ok() ? notes.error() : timeline.error()).message);
        timeline_.reset();
        scene_.reset();
        markers_.clear();
        return;
    }
    timeTimeline_ = std::make_unique<mg::tl::Timeline>(std::move(timeline).take());
    if (auto scene = mg::roll::Scene::build(notes.value()); scene.ok()) timeScene_ = std::make_unique<mg::roll::Scene>(std::move(scene).take());
    timeMarkers_ = markers_;
    for (auto& m : timeMarkers_) {
        const Tick begin = axisPlace(m.begin);
        m.end = std::max(begin + 1, axisPlace(m.end));
        m.begin = begin;
    }
}

void ArrangementTimelineView::setAxis(Axis axis) {
    if (axis_ == axis) return;
    axis_ = axis;
    rebuild();
}

Tick ArrangementTimelineView::axisPlace(Tick tick) const {
    if (axis_ == Axis::Beats || !timeline_) return tick;
    const auto place = mg::tl::placeOfTick(timeline_->timeMap(), std::max<Tick>(0, tick));
    return place.ok() ? place.value() : mg::roll::kMaxTick;
}

Tick ArrangementTimelineView::axisEnd() const { return timeline_ ? drawn().endTick() : 0; }

int ArrangementTimelineView::barAt(std::int64_t canvasX) const {
    const auto cv = layout_.canvasViewport(vp_);
    if (axis_ == Axis::Beats) return mg::tl::barAtColumn(*timeline_, cv, canvasX);
    const Tick tick = mg::tl::tickAtPlace(timeline_->timeMap(), cv.firstTickAtX(std::max<std::int64_t>(canvasX, 0)));
    return timeline_->timeMap().tickToBar(std::min(tick, mg::roll::kMaxTick)).bar;
}

mg::roll::DrawList ArrangementTimelineView::currentDrawList() const {
    mg::tl::TimelineFrame f;
    f.timeline = timeline_ ? &drawn() : nullptr;
    f.markers = &drawnMarkers();
    f.focusedMarker = focused_;
    f.scene = timeTimeline_ ? timeScene_.get() : scene_.get();
    f.palette = &mg::roll::TrackPalette::builtin();
    f.theme = rollTheme_;
    f.layers = layers_;
    std::optional<mg::tl::RangeScope> range;
    if (selection_) {
        f.activeTrack = selection_->activeTrack();
        f.selectedTracks = selection_->tracks();
        range = selection_->range();
    }
    if (playhead_) f.playhead = axisPlace(playhead_->tick());
    if (range && timeline_) {
        f.rangeText = mg::tl::scopeText(*range, *timeline_);
        range->begin = axisPlace(range->begin);  // only the band moves; the text keeps the bars
        range->end = axisPlace(range->end);
        f.range = &*range;
    }
    return mg::tl::buildTimelineDrawList(f, layout_, vp_, theme_);
}

QString ArrangementTimelineView::statusText() const {
    if (!modelError_.isEmpty()) return tr("Timeline unavailable: %1").arg(modelError_);
    if (listing_ && timeline_) return listingText();  // MG-531 Ctrl+L, until the next key or click
    QString primary;
    if (!laneStatus_.isEmpty()) primary = syncMessage_.isEmpty() ? laneStatus_ : laneStatus_ + "; " + syncMessage_;
    else if (!syncMessage_.isEmpty()) primary = syncMessage_;
    else if (markers_.empty()) primary = tr("No sections");
    else if (focused_) primary = QString::fromStdString(markers_[*focused_].description);
    else primary = tr("%n section(s)", nullptr, int(markers_.size()));
    // MG-435 visible scope: the exact selected range, also read by screen readers.
    if (selection_ && selection_->range() && timeline_)
        primary += tr("; selected: %1").arg(QString::fromStdString(mg::tl::scopeText(*selection_->range(), *timeline_)));
    if (selection_ && selection_->range() && timeline_ && selection_->newest() == mg::tl::SelectionPart::Notes)  // MG-4079
        primary += tr("; these bars are not in use, because notes were chosen later");
    // MG-531: the active track x section cell with the recorded AI work (stored statuses only).
    const QString cell = cellStatus();
    if (!cell.isEmpty()) primary += "; " + cell;
    return primary;
}

void ArrangementTimelineView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    paintDrawListFramed(p, currentDrawList(), frame_);
}

void ArrangementTimelineView::resizeEvent(QResizeEvent* e) {
    const int bh = scrollBar_ ? scrollBar_->sizeHint().height() : 0;
    layout_.width = std::max(1, width());
    layout_.height = std::max(1, height() - bh);
    if (scrollBar_) scrollBar_->setGeometry(layout_.headerWidth, layout_.height, std::max(1, width() - layout_.headerWidth), bh);
    if (timeline_) {
        vp_ = autoFit_ ? mg::tl::fitSong(layout_.canvasViewport(vp_), drawn()).vp
                       : mg::tl::clampToSong(layout_.canvasViewport(vp_), drawn());
    }
    syncScrollBar();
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
    listing_ = false;
    const QPoint pt = e->position().toPoint();
    const int my = layout_.markerRowY();
    if (e->button() == Qt::LeftButton && timeline_ && pt.y() < layout_.minimapHeight && pt.x() >= layout_.headerWidth) {
        // MG-436 overview strip: centre the view on the clicked tick (a manual navigation: suspends follow)
        const auto cv = layout_.canvasViewport(vp_);
        const auto ov = mg::tl::overview(drawn(), cv, layout_.canvasWidth(), layout_.minimapHeight);
        setView(mg::tl::overviewJump(ov, cv, drawn(), pt.x() - layout_.headerWidth), true);
        setFocus(Qt::MouseFocusReason);
        e->accept();
        return;
    }
    if (e->button() == Qt::LeftButton && pt.y() >= my && pt.y() < my + layout_.markerRowHeight && pt.x() >= layout_.headerWidth) {
        const auto cv = layout_.canvasViewport(vp_);
        if (auto hit = mg::tl::markerAt(drawnMarkers(), cv, pt.x() - layout_.headerWidth)) {
            focusMarker(hit->section, true);
            anchorBar_ = focusBar_ = -1;
            if (timeline_ && doc_) setScope(mg::tl::selectSectionRange(*timeline_, doc_->comp(), hit->section));  // all tracks
        }
    } else if (e->button() == Qt::LeftButton && timeline_) {
        if (auto lane = mg::tl::laneAt(layout_, pt.y(), timeline_->lanes().size())) {
            const bool additive = (e->modifiers() & Qt::ControlModifier) != 0;
            selectLane(*lane, additive);
            if (pt.x() >= layout_.headerWidth && doc_) {  // canvas: bar scope on this lane; shift-click extends
                const int bar = barAt(pt.x() - layout_.headerWidth);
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
    const auto mods = e->modifiers() & (Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
    // MG-531 Ctrl+L: the whole arrangement as spoken text until the next key or click.
    if (e->key() == Qt::Key_L && mods == Qt::ControlModifier) {
        listing_ = timeline_ != nullptr;
        updateAccessibility();
        e->accept();
        return;
    }
    if (listing_ && e->key() != Qt::Key_Control && e->key() != Qt::Key_Shift && e->key() != Qt::Key_Alt) {
        listing_ = false;
        updateAccessibility();
    }
    // MG-531 Enter/Space on the focused section: its whole range over all tracks, as a click on its marker.
    if ((e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter || e->key() == Qt::Key_Space) && mods == Qt::NoModifier && focused_ &&
        timeline_ && doc_) {
        anchorBar_ = focusBar_ = -1;
        setScope(mg::tl::selectSectionRange(*timeline_, doc_->comp(), markers_[*focused_].section));
        e->accept();
        return;
    }
    // MG-531 bar cursor: Ctrl+Left/Right = a click on a bar of the active lane; Shift+Left/Right extends from the anchor
    // (also when no click set one).
    if ((e->key() == Qt::Key_Right || e->key() == Qt::Key_Left) && (mods == Qt::ControlModifier || mods == Qt::ShiftModifier) && timeline_ &&
        doc_ && !timeline_->lanes().empty()) {
        moveBarCursor(e->key() == Qt::Key_Right ? 1 : -1, mods == Qt::ShiftModifier);
        e->accept();
        return;
    }
    if (e->key() == Qt::Key_Escape && selection_ && selection_->range()) {
        selection_->clearRange();
        anchorBar_ = focusBar_ = -1;
        e->accept();
        return;
    }
    if (timeline_) {  // MG-436 navigation keys
        const auto cv = layout_.canvasViewport(vp_);
        const auto [lo, hi] = mg::tl::scrollExtent(cv, drawn());
        std::int64_t anchor = cv.width / 2;
        if (playhead_)
            if (auto x = mg::tl::playheadX(cv, axisPlace(playhead_->tick()))) anchor = *x;
        switch (e->key()) {
            case Qt::Key_Plus:
            case Qt::Key_Equal: zoomBy(1, anchor); e->accept(); return;
            case Qt::Key_Minus: zoomBy(-1, anchor); e->accept(); return;
            case Qt::Key_F:
                if (e->modifiers() & Qt::ShiftModifier) {
                    mg::roll::Viewport v = cv;
                    if (selection_ && selection_->range()) v = mg::tl::fitRange(cv, axisPlace(selection_->range()->begin), axisPlace(selection_->range()->end)).vp;
                    else if (focused_) v = mg::tl::fitSection(cv, drawn(), markers_[*focused_].section).vp;
                    else v = mg::tl::fitSong(cv, drawn()).vp;
                    autoFit_ = false;
                    followSuspended_ = false;
                    setView(v, false);
                } else {
                    fitSong();
                }
                e->accept();
                return;
            case Qt::Key_Home: { auto v = cv; v.scrollX = lo; setView(v, true); e->accept(); return; }
            case Qt::Key_End: { auto v = cv; v.scrollX = hi; setView(v, true); e->accept(); return; }
            case Qt::Key_PageDown: setView(mg::tl::scrollBy(cv, drawn(), cv.width), true); e->accept(); return;
            case Qt::Key_PageUp: setView(mg::tl::scrollBy(cv, drawn(), -cv.width), true); e->accept(); return;
            default: break;
        }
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
        selectLane(next, mods == Qt::ControlModifier);  // MG-531 Ctrl+Up/Down = Ctrl+click on a lane header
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
            if (auto hit = mg::tl::markerAt(drawnMarkers(), cv, he->pos().x() - layout_.headerWidth)) {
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
    if (playhead_) playhead_->unsubscribe(playheadToken_);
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
    if (selection_) selection_->chooseRange(std::move(r).take());
    updateAccessibility();
    update();
    emit rangeSelected(qint64(begin), qint64(end));
}

void ArrangementTimelineView::setPlayhead(mg::tl::SharedPlayhead* ph) {
    if (playhead_) playhead_->unsubscribe(playheadToken_);
    playhead_ = ph;
    playheadToken_ = 0;
    if (playhead_) {
        lastFollow_ = playhead_->follow();
        playheadToken_ = playhead_->subscribe([this](const mg::tl::SharedPlayhead& p) {
            if (p.follow() && !lastFollow_) followSuspended_ = false;  // re-enabling follow resumes it in every view
            lastFollow_ = p.follow();
            if (timeline_ && p.follow() && !followSuspended_) {
                const auto cv = layout_.canvasViewport(vp_);
                const auto v = mg::tl::followPlayhead(cv, drawn(), axisPlace(p.tick()));
                if (v.scrollX != cv.scrollX) {
                    autoFit_ = false;
                    setView(v, false);  // paging by follow is not a manual scroll
                }
            }
            update();
        });
    }
    update();
}

void ArrangementTimelineView::fitSong() {
    autoFit_ = true;
    followSuspended_ = false;
    if (!timeline_) return;
    const auto f = mg::tl::fitSong(layout_.canvasViewport(vp_), drawn());
    syncMessage_ = f.fits ? QString() : tr("The whole song does not fit at the smallest zoom; showing its start");
    setView(f.vp, false);
}

void ArrangementTimelineView::wheelEvent(QWheelEvent* e) {
    if (!timeline_) return QWidget::wheelEvent(e);
    const int dy = e->angleDelta().y();
    const auto cv = layout_.canvasViewport(vp_);
    if (e->modifiers() & Qt::ControlModifier) {
        const std::int64_t ax = std::clamp<std::int64_t>(std::int64_t(e->position().x()) - layout_.headerWidth, 0, cv.width - 1);
        zoomBy(dy > 0 ? 1 : (dy < 0 ? -1 : 0), ax);
    } else if (dy != 0) {
        setView(mg::tl::scrollBy(cv, drawn(), dy > 0 ? -cv.width / 8 : cv.width / 8), true);
    }
    e->accept();
}

void ArrangementTimelineView::zoomBy(int steps, std::int64_t anchorX) {
    if (!timeline_ || steps == 0) return;
    const auto z = mg::tl::zoomStep(layout_.canvasViewport(vp_), steps, anchorX);
    autoFit_ = false;
    syncMessage_ = z.atLimit ? tr("Zoom limit reached") : QString();
    setView(z.vp, false);
}

void ArrangementTimelineView::setView(const mg::roll::Viewport& canvasVp, bool manualScroll) {
    if (manualScroll) {
        followSuspended_ = true;  // Follow yields to manual navigation until fit or re-enable (S510)
        autoFit_ = false;
    }
    vp_ = timeline_ ? mg::tl::clampToSong(canvasVp, drawn()) : canvasVp;
    syncScrollBar();
    updateAccessibility();
    update();
    emit viewportChanged();  // MG-445
}

void ArrangementTimelineView::syncScrollBar() {
    if (!scrollBar_) return;
    // The model owns the integer viewport; the scroll bar mirrors it (S514). Pixel extents stay far below INT_MAX.
    syncingBar_ = true;
    if (timeline_) {
        const auto cv = layout_.canvasViewport(vp_);
        const auto [lo, hi] = mg::tl::scrollExtent(cv, drawn());
        scrollBar_->setRange(int(lo), int(std::min<std::int64_t>(hi, INT_MAX / 2)));
        scrollBar_->setPageStep(std::max(1, cv.width));
        scrollBar_->setSingleStep(std::max(1, cv.width / 8));
        scrollBar_->setValue(int(std::clamp<std::int64_t>(vp_.scrollX, lo, std::min<std::int64_t>(hi, INT_MAX / 2))));
    } else {
        scrollBar_->setRange(0, 0);
    }
    syncingBar_ = false;
}

void ArrangementTimelineView::setAgentOverlay(const mg::arrange::AgentOverlay* overlay) {
    overlay_ = overlay;
    updateAccessibility();
}

QString ArrangementTimelineView::listingText() const {
    if (!timeline_ || !doc_) return modelError_.isEmpty() ? tr("No arrangement") : tr("Timeline unavailable: %1").arg(modelError_);
    return QString::fromStdString(mg::arrange::arrangementListing(doc_->comp(), *timeline_, overlay_));
}

std::vector<StableId> ArrangementTimelineView::laneScopeTracks() const {
    if (!timeline_ || timeline_->lanes().empty()) return {};
    if (!selection_ || !timeline_->lane(selection_->activeTrack())) return {timeline_->lanes().front().trackId};
    std::vector<StableId> t{selection_->activeTrack()};
    // As a click: every selected track when several are selected and the active one is among them.
    if (selection_->tracks().size() > 1 && selection_->isSelected(t.front())) t = selection_->tracks();
    return t;
}

void ArrangementTimelineView::moveBarCursor(int delta, bool extend) {
    if (!timeline_ || !doc_ || timeline_->lanes().empty()) return;
    if (selection_ && !timeline_->lane(selection_->activeTrack())) selectLane(0);  // a bar click selects its lane too
    const int last = std::max(0, timeline_->endBar() - 1);
    if (anchorBar_ < 0 || focusBar_ < 0) {
        std::optional<std::size_t> sec;
        if (focused_ && *focused_ < markers_.size() && markers_[*focused_].section < timeline_->sections().size())
            sec = timeline_->sections()[markers_[*focused_].section].index;
        const int visible = barAt(0);
        anchorBar_ = focusBar_ = mg::arrange::keyboardStartBar(*timeline_, sec, visible);
        if (extend) focusBar_ = std::clamp(focusBar_ + delta, 0, last);
        scopeTracks_ = laneScopeTracks();
    } else {
        focusBar_ = std::clamp(focusBar_ + delta, 0, last);
        anchorBar_ = std::clamp(anchorBar_, 0, last);
        if (!extend) {
            anchorBar_ = focusBar_;
            scopeTracks_ = laneScopeTracks();
        }
    }
    const auto br = mg::tl::extendBars(anchorBar_, focusBar_);
    setScope(mg::tl::selectBars(*timeline_, doc_->comp(), br.first, br.end, scopeTracks_));
}

QString ArrangementTimelineView::cellStatus() const {
    if (!timeline_ || !doc_ || !selection_) return {};
    const StableId active = selection_->activeTrack();
    if (active == 0 || !timeline_->lane(active)) return {};
    std::size_t sec = mg::tl::kNoSection;
    if (focusBar_ >= 0) {
        for (const auto& s : timeline_->sections())
            if (focusBar_ >= s.startBar && focusBar_ < s.startBar + s.bars) sec = s.index;
    } else if (focused_ && *focused_ < markers_.size() && markers_[*focused_].section < timeline_->sections().size()) {
        sec = timeline_->sections()[markers_[*focused_].section].index;
    }
    return QString::fromStdString(mg::arrange::cellStatusText(doc_->comp(), *timeline_, active, sec, overlay_));
}

void ArrangementTimelineView::updateAccessibility() {
    setAccessibleDescription(statusText());
    if (QAccessible::isActive()) {
        QAccessibleEvent ev(this, QAccessible::DescriptionChanged);
        QAccessible::updateAccessibility(&ev);
    }
}

}  // namespace mg::gui
