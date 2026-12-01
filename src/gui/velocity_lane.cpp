// Layered piano roll velocity lane (MG-423).
#include "velocity_lane.h"

#include <QFocusEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>
#include <tuple>

#include "pianoroll_raster.h"

namespace mg::gui {

using namespace mg::roll;

namespace {
QColor toQ(Rgba c) { return QColor(c.r, c.g, c.b, c.a); }
std::int64_t floorX(const QPointF& p) { return std::int64_t(std::floor(p.x())); }
std::int64_t floorY(const QPointF& p) { return std::int64_t(std::floor(p.y())); }
}  // namespace

VelocityLaneWidget::VelocityLaneWidget(QWidget* parent) : QWidget(parent) {
    setObjectName("velocityLane");
    setAccessibleName(tr("Velocity lane"));
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);
    updateAccessibleText();
}

VelocityLaneWidget::~VelocityLaneWidget() {
    gesture_.cancel();
    audition_.stop();  // explicit while the output is still attached
}

void VelocityLaneWidget::attachRoll(LayeredRollWidget* roll) {
    cancelGesture();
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
        // A song change ends a drag (no edit); the lane then shows the new values.
        conns_.push_back(connect(roll_, &LayeredRollWidget::sceneChanged, this, [this] {
            if (gesture_.mode() != VelocityLaneGesture::Mode::Idle) {
                gesture_.cancel();
                audition_.stop();
                preSelection_.reset();
            }
            updateAccessibleText();
            update();
        }));
        conns_.push_back(connect(roll_, &QObject::destroyed, this, [this] { roll_ = nullptr; }));
    }
    updateAccessibleText();
    update();
}

std::vector<VelocityBar> VelocityLaneWidget::bars() const {
    if (!roll_ || !roll_->scene()) return {};
    std::vector<StableId> sel = roll_->gesture().selectedIds();
    std::sort(sel.begin(), sel.end());
    return velocityBars(*roll_->scene(), roll_->layerOrder(), roll_->viewport(), roll_->gesture().scope(), sel);
}

std::vector<NoteTarget> VelocityLaneWidget::editableSelection() const {
    return roll_ ? roll_->gesture().selection() : std::vector<NoteTarget>{};  // the roll selects editable notes only
}

void VelocityLaneWidget::setStatus(const QString& s) {
    if (s == status_) return;
    status_ = s;
    emit statusChanged(s);
    updateAccessibleText();
}

void VelocityLaneWidget::updateAccessibleText() {
    const auto b = bars();
    int lo = 128, hi = 0, sel = 0;
    for (const auto& x : b)
        if (x.selected) {
            ++sel;
            lo = std::min(lo, x.velocity);
            hi = std::max(hi, x.velocity);
        }
    QString d = b.empty() ? tr("No notes in view.") : tr("%n note(s) in view", nullptr, int(b.size()));
    if (!b.empty()) {
        d += sel ? tr(", %1 selected with velocity %2 to %3.").arg(sel).arg(lo).arg(hi) : tr(", none selected.");
        d += tr(" Drag a bar or use Up and Down to change velocity; Shift-drag or R makes a ramp.");
    }
    if (!status_.isEmpty()) d += QLatin1Char(' ') + status_;
    setAccessibleDescription(d);
}

void VelocityLaneWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    const RenderTheme th = roll_ ? roll_->theme() : RenderTheme{};
    p.fillRect(rect(), toQ(th.background));
    p.setPen(toQ(th.gridBeat));
    p.drawLine(0, laneY(64, height()), width(), laneY(64, height()));  // middle reference
    const auto b = bars();
    // Preview values replace the drawn heights of the notes being edited (outline only: nothing is written yet).
    auto previewOf = [&](StableId id) -> int {
        for (const auto& v : gesture_.preview())
            if (v.noteId == id) return v.velocity;
        return -1;
    };
    for (const auto& bar : b) {
        const int y = laneY(bar.velocity, height());
        const QRect r(int(bar.x) - 1, y, 3, height() - y);
        QColor c = th.trackColor ? toQ(th.trackColor(bar.trackId)) : toQ(th.text);
        if (bar.editable) {
            p.fillRect(r, c);
        } else {
            c.setAlpha(110);
            p.fillRect(r, QBrush(c, Qt::BDiagPattern));
        }
        if (bar.selected) {
            p.setPen(QPen(toQ(th.selection), 2));
            p.drawRect(r.adjusted(-1, 0, 1, -1));
        }
        const int pv = previewOf(bar.noteId);
        if (pv >= 0) {
            const int py = laneY(pv, height());
            p.setPen(QPen(toQ(th.selection), 1, Qt::DashLine));
            p.drawRect(QRect(int(bar.x) - 2, py, 4, height() - py - 1));
        }
        if (bar.noteId == focus_ && hasFocus()) {
            p.setPen(QPen(toQ(th.text), 1, Qt::DotLine));
            p.drawRect(QRect(int(bar.x) - 3, 0, 6, height() - 1));
        }
    }
}

void VelocityLaneWidget::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton || !roll_ || !roll_->scene()) return;
    setFocus(Qt::MouseFocusReason);
    cancelGesture();
    const Scene& sc = *roll_->scene();
    const std::int64_t x = floorX(e->position()), y = floorY(e->position());
    const std::string token = roll_->gesture().scope().token();
    if (e->modifiers().testFlag(Qt::ShiftModifier)) {  // ramp line across the selection
        const auto sel = editableSelection();
        if (sel.empty()) {
            setStatus(tr("Select notes first to draw a velocity ramp."));
            return;
        }
        gesture_.beginRamp(sc, sel, roll_->viewport(), x, y, height(), token);
        setStatus(QString::fromStdString(gesture_.describe()));
        update();
        return;
    }
    const auto b = bars();
    const VelocityBar* hit = velocityBarAt(b, x);
    if (!hit) return;
    std::vector<NoteTarget> targets;
    if (hit->selected) {
        targets = editableSelection();
    } else {
        preSelection_ = roll_->gesture().selectedIds();
        roll_->adoptSelection({hit->noteId});
        targets = {{hit->noteId, hit->trackId}};
    }
    focus_ = hit->noteId;
    gesture_.beginDrag(sc, targets, hit->noteId, y, height(), token);
    gesture_.setPerNote(e->modifiers().testFlag(Qt::AltModifier));
    if (const NoteItem* n = sc.findNote(hit->noteId)) {
        pressPitch_ = n->pitch;
        audition_.play(pressPitch_, gesture_.pressValue());  // MG-423: hear the note at its (previewed) velocity
    }
    setStatus(QString::fromStdString(gesture_.describe()));
    update();
}

void VelocityLaneWidget::mouseMoveEvent(QMouseEvent* e) {
    if (gesture_.mode() == VelocityLaneGesture::Mode::Idle || !roll_ || !roll_->scene()) return;
    gesture_.setPerNote(e->modifiers().testFlag(Qt::AltModifier));
    if (gesture_.move(*roll_->scene(), roll_->viewport(), floorX(e->position()), floorY(e->position())) && pressPitch_ >= 0)
        audition_.play(pressPitch_, gesture_.pressValue());  // re-sounded at the new velocity
    setStatus(QString::fromStdString(gesture_.describe()));
    update();
}

void VelocityLaneWidget::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton || gesture_.mode() == VelocityLaneGesture::Mode::Idle || !roll_ || !roll_->scene()) return;
    gesture_.setPerNote(e->modifiers().testFlag(Qt::AltModifier));
    const auto edit = gesture_.release(*roll_->scene(), roll_->viewport(), floorX(e->position()), floorY(e->position()));
    audition_.stop();
    pressPitch_ = -1;
    preSelection_.reset();  // a completed gesture keeps the selection it made
    if (edit) submit(*edit);
    else setStatus(tr("Velocity unchanged."));
    update();
}

void VelocityLaneWidget::submit(const NoteEdit& edit) {
    if (!roll_) return;
    roll_->submitEdit(edit);  // the roll's single edit path (one undo step)
    setStatus(roll_->statusText());
    update();
}

void VelocityLaneWidget::cancelGesture() {
    const bool active = gesture_.mode() != VelocityLaneGesture::Mode::Idle;
    gesture_.cancel();
    audition_.stop();
    pressPitch_ = -1;
    if (active && preSelection_ && roll_) roll_->adoptSelection(*preSelection_);  // MG-421 rule: cancel restores
    preSelection_.reset();
    if (active) setStatus(tr("Velocity change cancelled."));
    update();
}

void VelocityLaneWidget::keyPressEvent(QKeyEvent* e) {
    if (!roll_ || !roll_->scene()) return QWidget::keyPressEvent(e);
    const Scene& sc = *roll_->scene();
    const std::string token = roll_->gesture().scope().token();
    switch (e->key()) {
        case Qt::Key_Escape:
            if (gesture_.mode() != VelocityLaneGesture::Mode::Idle) cancelGesture();
            return;
        case Qt::Key_Up:
        case Qt::Key_Down: {
            const auto sel = editableSelection();
            if (sel.empty()) {
                setStatus(tr("Nothing is selected."));
                return;
            }
            const int step = (e->modifiers().testFlag(Qt::ShiftModifier) ? 10 : 1) * (e->key() == Qt::Key_Up ? 1 : -1);
            const NoteEdit edit = velocityEdit(sc, sel, velocityDelta(sc, sel, step, false), token);
            if (edit.targets.empty()) setStatus(tr("Velocity is already at its limit."));
            else submit(edit);
            return;
        }
        case Qt::Key_R: {
            const auto sel = editableSelection();
            const NoteEdit edit = velocityEdit(sc, sel, rampSelection(sc, sel), token);
            if (edit.targets.empty()) setStatus(tr("The selection is already a straight ramp."));
            else submit(edit);
            return;
        }
        case Qt::Key_Home:
        case Qt::Key_End: {
            auto b = bars();
            std::erase_if(b, [](const VelocityBar& v) { return !v.editable; });
            if (b.empty()) return;
            std::sort(b.begin(), b.end(), [](const VelocityBar& a, const VelocityBar& c) { return std::tie(a.x, a.noteId) < std::tie(c.x, c.noteId); });
            auto it = std::find_if(b.begin(), b.end(), [&](const VelocityBar& v) { return v.noteId == focus_; });
            if (it == b.end()) it = e->key() == Qt::Key_Home ? b.end() - 1 : b.begin();
            else if (e->key() == Qt::Key_Home) it = it == b.begin() ? it : it - 1;
            else it = it + 1 == b.end() ? it : it + 1;
            focus_ = it->noteId;
            roll_->adoptSelection({focus_});
            setStatus(tr("Note %1, velocity %2.").arg(focus_).arg(it->velocity));
            update();
            return;
        }
        default: break;
    }
    QWidget::keyPressEvent(e);
}

void VelocityLaneWidget::focusOutEvent(QFocusEvent* e) {
    cancelGesture();  // a drag never survives focus loss; the audition stops
    QWidget::focusOutEvent(e);
}

void VelocityLaneWidget::hideEvent(QHideEvent* e) {
    cancelGesture();
    QWidget::hideEvent(e);
}

}  // namespace mg::gui
