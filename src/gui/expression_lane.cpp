// Layered piano roll expression lane (MG-424).
#include "expression_lane.h"

#include <QFocusEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>

#include "midigenesis/pianoroll/snap.h"
#include "pianoroll_raster.h"

namespace mg::gui {

using namespace mg::roll;

namespace {
QColor toQ(Rgba c) { return QColor(c.r, c.g, c.b, c.a); }
const char* articulationShort(Articulation a) {
    switch (a) {
        case Articulation::Normal: return "nor";
        case Articulation::Staccato: return "stc";
        case Articulation::Legato: return "leg";
        case Articulation::Accent: return "acc";
        case Articulation::Tenuto: return "ten";
        case Articulation::Marcato: return "mar";
    }
    return "?";
}
}  // namespace

ExpressionLaneWidget::ExpressionLaneWidget(QWidget* parent) : QWidget(parent) {
    setObjectName("expressionLane");
    setAccessibleName(tr("Expression lane"));
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);
    updateAccessibleText();
}

std::vector<ExpressionLane> ExpressionLaneWidget::standardLanes() {
    return {sustainLane(), controllerLane(1), controllerLane(11), pitchBendLane(), pressureLane(), articulationLane()};
}

void ExpressionLaneWidget::attachRoll(LayeredRollWidget* roll) {
    cancelDrag();
    for (auto& c : conns_) disconnect(c);
    conns_.clear();
    roll_ = roll;
    if (roll_) {
        auto refresh = [this] {
            updateAccessibleText();
            update();
        };
        conns_.push_back(connect(roll_, &LayeredRollWidget::viewportChanged, this, refresh));
        conns_.push_back(connect(roll_, &LayeredRollWidget::selectionChanged, this, refresh));
        conns_.push_back(connect(roll_, &LayeredRollWidget::sceneChanged, this, [this] {
            if (drag_) cancelDrag();  // a song change ends a drawing gesture without an edit
            updateAccessibleText();
            update();
        }));
        conns_.push_back(connect(roll_, &QObject::destroyed, this, [this] { roll_ = nullptr; }));
    }
    updateAccessibleText();
    update();
}

Status ExpressionLaneWidget::setLane(const ExpressionLane& lane) {
    if (Status s = checkLane(lane); !s.ok()) {
        setStatus(QString::fromStdString(s.error().message));
        return s;
    }
    cancelDrag();
    lane_ = lane;
    setStatus(tr("%1 lane.").arg(QString::fromStdString(lane_.name())));
    update();
    return okStatus();
}

StableId ExpressionLaneWidget::track() const { return roll_ ? roll_->gesture().activeTrack() : 0; }

std::vector<LaneValue> ExpressionLaneWidget::values() const {
    if (!roll_ || !roll_->song()) return {};
    for (const auto& t : roll_->song()->tracks)
        if (t.id == track()) return laneValues(t, lane_);
    return {};
}

void ExpressionLaneWidget::setStatus(const QString& s) {
    if (s == status_) return;
    status_ = s;
    emit statusChanged(s);
    updateAccessibleText();
}

void ExpressionLaneWidget::updateAccessibleText() {
    QString d = tr("%1 lane of track %2").arg(QString::fromStdString(lane_.name())).arg(track());
    if (lane_.kind == LaneKind::Articulation) d += tr(". Keys 1 to 6 set the selected notes' articulation.");
    else d += tr(", range %1 to %2, %3 point(s). Drag to draw, Shift-drag to draw a ramp, Alt-drag to erase.").arg(lane_.minValue()).arg(lane_.maxValue()).arg(values().size());
    d += tr(" [ and ] switch lanes.");
    if (!status_.isEmpty()) d += QLatin1Char(' ') + status_;
    setAccessibleDescription(d);
}

Tick ExpressionLaneWidget::tickAt(std::int64_t x) const {
    if (!roll_) return 0;
    return std::clamp<Tick>(roll_->viewport().firstTickAtX(x), 0, kMaxTick - 1);
}

std::function<Tick(Tick)> ExpressionLaneWidget::gridNext() const {
    const TimeMap* tm = roll_ ? roll_->timeMap() : nullptr;
    const SnapSettings s = roll_ ? roll_->snapSettings() : SnapSettings{};
    if (tm && snapActive(s, false)) {
        const GridDivision div = s.division;
        return [tm, div](Tick t) { return roll::gridNext(t, div, *tm); };
    }
    const Tick beat = tm ? Tick(tm->ppq()) : Tick(480);
    return [beat](Tick t) { return (t / beat + 1) * beat; };
}

void ExpressionLaneWidget::updatePreview() {
    preview_.clear();
    if (!drag_ || drag_->erase) return;
    // MG-1533: Shift-drag draws a ramp (an event at every grid step); a plain drag draws the line without repeats.
    preview_ = drag_->ramp ? rampLine(lane_, drag_->t0, drag_->v0, drag_->t1, drag_->v1, gridNext())
                           : drawLine(lane_, drag_->t0, drag_->v0, drag_->t1, drag_->v1, gridNext());
}

void ExpressionLaneWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    const RenderTheme th = roll_ ? roll_->theme() : RenderTheme{};
    p.fillRect(rect(), toQ(th.background));
    if (!roll_) return;
    const Viewport vp = roll_->viewport();
    const int h = height();
    if (lane_.kind == LaneKind::Articulation) {
        p.setPen(toQ(th.text));
        if (const Composition* song = roll_->song())
            for (const auto& t : song->tracks)
                if (t.id == track())
                    for (const auto& n : t.notes) {
                        const std::int64_t x = vp.xOfTick(n.start);
                        if (x >= 0 && x < width()) p.drawText(QPoint(int(x), h / 2), QString::fromLatin1(articulationShort(n.articulation)));
                    }
        return;
    }
    if (lane_.kind == LaneKind::PitchBend) {
        p.setPen(toQ(th.gridBeat));
        p.drawLine(0, expressionY(lane_, 0, h), width(), expressionY(lane_, 0, h));
    }
    const auto drawSteps = [&](const std::vector<LaneValue>& pts, QPen pen) {
        p.setPen(pen);
        for (std::size_t i = 0; i < pts.size(); ++i) {
            const int x = int(vp.xOfTick(pts[i].tick));
            const int y = expressionY(lane_, pts[i].value, h);
            const int xn = i + 1 < pts.size() ? int(vp.xOfTick(pts[i + 1].tick)) : width();
            p.drawLine(x, y, xn, y);
            p.drawRect(QRect(x - 2, y - 2, 4, 4));  // square marker: shape, not colour alone
        }
    };
    const QColor c = th.trackColor ? toQ(th.trackColor(track())) : toQ(th.text);
    drawSteps(values(), QPen(c, 2));
    if (drag_ && drag_->erase) {
        const int x0 = int(vp.xOfTick(std::min(drag_->t0, drag_->t1))), x1 = int(vp.xOfTick(std::max(drag_->t0, drag_->t1)));
        p.fillRect(QRect(x0, 0, std::max(1, x1 - x0), h), QBrush(toQ(th.selection), Qt::BDiagPattern));
    }
    if (!preview_.empty()) drawSteps(preview_, QPen(toQ(th.selection), 1, Qt::DashLine));
}

void ExpressionLaneWidget::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton || !roll_ || lane_.kind == LaneKind::Articulation) return;
    setFocus(Qt::MouseFocusReason);
    const std::int64_t x = std::int64_t(std::floor(e->position().x())), y = std::int64_t(std::floor(e->position().y()));
    Drag d;
    d.t0 = d.t1 = tickAt(x);
    d.v0 = d.v1 = expressionValueAt(lane_, y, height());
    d.erase = e->modifiers().testFlag(Qt::AltModifier);
    d.ramp = !d.erase && e->modifiers().testFlag(Qt::ShiftModifier);  // MG-1533
    drag_ = d;
    updatePreview();
    setStatus(d.erase ? tr("Erasing %1.").arg(QString::fromStdString(lane_.name())) : tr("Drawing %1.").arg(QString::fromStdString(lane_.name())));
    update();
}

void ExpressionLaneWidget::mouseMoveEvent(QMouseEvent* e) {
    if (!drag_) return;
    drag_->t1 = tickAt(std::int64_t(std::floor(e->position().x())));
    drag_->v1 = expressionValueAt(lane_, std::int64_t(std::floor(e->position().y())), height());
    updatePreview();  // preview only
    update();
}

void ExpressionLaneWidget::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton || !drag_ || !roll_) return;
    mouseMoveEvent(e);
    const Drag d = *drag_;
    const auto points = preview_;
    drag_.reset();
    preview_.clear();
    const std::string token = roll_->gesture().scope().token();
    const ExpressionEdit edit = d.erase ? eraseEdit(track(), lane_, std::min(d.t0, d.t1), std::max(d.t0, d.t1) + 1, token)
                                        : drawEdit(track(), lane_, points, token);
    roll_->submitExpression(edit);  // one edit through the roll's edit path
    setStatus(roll_->statusText());
    update();
}

void ExpressionLaneWidget::cancelDrag() {
    if (!drag_) return;
    drag_.reset();
    preview_.clear();
    setStatus(tr("Drawing cancelled."));
    update();
}

void ExpressionLaneWidget::keyPressEvent(QKeyEvent* e) {
    const int k = e->key();
    if (k == Qt::Key_Escape) {
        cancelDrag();
        return;
    }
    if (k == Qt::Key_BracketLeft || k == Qt::Key_BracketRight) {
        const auto lanes = standardLanes();
        auto it = std::find(lanes.begin(), lanes.end(), lane_);
        std::size_t i = it == lanes.end() ? 0 : std::size_t(it - lanes.begin());
        i = k == Qt::Key_BracketRight ? (i + 1) % lanes.size() : (i + lanes.size() - 1) % lanes.size();
        (void)setLane(lanes[i]);
        return;
    }
    if (lane_.kind == LaneKind::Articulation && k >= Qt::Key_1 && k <= Qt::Key_6 && roll_) {
        NoteEdit edit;
        edit.kind = EditKind::ArticulationSet;
        edit.targets = roll_->gesture().selection();
        edit.articulation = Articulation(k - Qt::Key_1);
        edit.scopeToken = roll_->gesture().scope().token();
        if (edit.targets.empty()) {
            setStatus(tr("Nothing is selected."));
            return;
        }
        roll_->submitEdit(edit);
        setStatus(roll_->statusText());
        update();
        return;
    }
    QWidget::keyPressEvent(e);
}

void ExpressionLaneWidget::focusOutEvent(QFocusEvent* e) {
    cancelDrag();
    QWidget::focusOutEvent(e);
}

void ExpressionLaneWidget::hideEvent(QHideEvent* e) {
    cancelDrag();
    QWidget::hideEvent(e);
}

}  // namespace mg::gui
