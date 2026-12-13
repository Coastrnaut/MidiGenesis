// Layered piano roll keyboard (MG-416): paints mg::roll::keyboardLayout and drives mg::roll::KeyAudition.
#include "pianoroll_keyboard.h"

#include <QAction>
#include <QActionGroup>
#include <QContextMenuEvent>
#include <QFocusEvent>
#include <QHideEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>
#include <algorithm>

#include "pianoroll_raster.h"

namespace mg::gui {

using namespace mg::roll;

namespace {
constexpr int kWheelRowsPerNotch = 3;
}

PianoKeyboardWidget::PianoKeyboardWidget(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("pianoKeyboard"));
    setAccessibleName(tr("Piano keyboard"));
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(false);
    setMinimumWidth(40);
    menu_ = new QMenu(tr("Middle C label"), this);
    menu_->setObjectName(QStringLiteral("pianoKeyboardMenu"));
    middleGroup_ = new QActionGroup(this);
    const struct { MiddleC mc; const char* text; } opts[] = {
        {MiddleC::C3, QT_TR_NOOP("Middle C label: C3")},
        {MiddleC::C4, QT_TR_NOOP("Middle C label: C4 (scientific)")},
        {MiddleC::C5, QT_TR_NOOP("Middle C label: C5")}};
    for (const auto& o : opts) {
        QAction* a = menu_->addAction(tr(o.text));
        a->setCheckable(true);
        a->setChecked(o.mc == middleC_);
        a->setData(int(o.mc));
        middleGroup_->addAction(a);
        const MiddleC mc = o.mc;
        connect(a, &QAction::triggered, this, [this, mc] { setMiddleC(mc); });
    }
    updateAccessibleText();
}

PianoKeyboardWidget::~PianoKeyboardWidget() {
    audition_.cancel();  // KeyAudition's destructor would too; explicit while the output is still attached
}

void PianoKeyboardWidget::attachRoll(LayeredRollWidget* roll) {
    if (rollConn_) disconnect(rollConn_);
    if (laneConn_) disconnect(laneConn_);
    roll_ = roll;
    if (roll_) {
        rollConn_ = connect(roll_, &LayeredRollWidget::viewportChanged, this, &PianoKeyboardWidget::onRollViewportChanged);
        laneConn_ = connect(roll_, &LayeredRollWidget::lanePresentationChanged, this,
                            [this] { setLanePresentation(roll_->lanePresentation()); });
        setLanePresentation(roll_->lanePresentation());
    } else {
        setLanePresentation({});
    }
    update();
}

void PianoKeyboardWidget::setLanePresentation(const LanePresentation& p) {
    lanes_ = p;
    setAccessibleName(drumLanes() ? tr("Drum lanes") : tr("Piano keyboard"));
    updateAccessibleText();
    update();
}

QString PianoKeyboardWidget::rowName(int pitch) const {
    return QString::fromStdString(drumLanes() ? laneLabel(pitch) : keyLabel(pitch, middleC_));
}

void PianoKeyboardWidget::setAuditionOutput(AuditionOutput* out) {
    audition_.setOutput(out);  // stops a sounding note on the old output
    source_ = Source::None;
    update();
}

void PianoKeyboardWidget::setMiddleC(MiddleC mc) {
    middleC_ = mc;  // labels only; a sounding note keeps sounding
    for (QAction* a : middleGroup_->actions()) a->setChecked(a->data().toInt() == int(mc));
    updateAccessibleText();
    update();
}

Viewport PianoKeyboardWidget::viewport() const {
    Viewport vp = roll_ ? roll_->viewport() : Viewport{};
    vp.width = std::max(1, width());
    vp.height = std::max(1, height());
    return vp;
}

void PianoKeyboardWidget::setStatus(const QString& s) {
    if (s == status_) return;
    status_ = s;
    emit statusChanged(s);
}

void PianoKeyboardWidget::updateAccessibleText() {
    QString d;
    if (drumLanes()) {
        d = tr("Shows the General MIDI drum sound of each roll row (percussion channel 10). Up and Down choose a lane, "
               "Page Up and Page Down move twelve lanes, hold Space to hear it.");
        d += QLatin1Char(' ') + QString::fromStdString(laneDescription(focused_));
    } else {
        d = tr("Shows the pitch of each roll row. Up and Down choose a key, Page Up and Page Down move an octave, "
               "hold Space to hear it.");
        d += QLatin1Char(' ') + QString::fromStdString(keyDescription(focused_, middleC_));
        if (!lanes_.noticeText.empty()) d += QLatin1Char(' ') + QString::fromStdString(lanes_.noticeText) + QLatin1Char('.');
    }
    if (audition_.sounding() >= 0) d += tr(", sounding");
    setAccessibleDescription(d);
}

void PianoKeyboardWidget::startAudition(int pitch, Source src) {
    Status s = audition_.press(pitch);
    if (!s.ok()) {
        source_ = Source::None;
        if (s.error().code == "pianoroll.audition_unavailable")
            setStatus(tr("Audition unavailable: no instrument output is connected."));
        update();
        return;
    }
    source_ = src;
    setStatus(tr("Playing %1").arg(rowName(pitch)));
    updateAccessibleText();
    update();
}

void PianoKeyboardWidget::stopAudition() {
    if (audition_.sounding() >= 0) setStatus(tr("Audition stopped"));
    audition_.cancel();
    source_ = Source::None;
    updateAccessibleText();
    update();
}

void PianoKeyboardWidget::scrollRollBy(std::int64_t dy) {
    if (!roll_ || dy == 0) return;
    Viewport vp = roll_->viewport();
    vp.scrollY += dy;
    vp.clampScroll();
    roll_->setViewport(vp);  // emits viewportChanged -> onRollViewportChanged
}

void PianoKeyboardWidget::onRollViewportChanged() {
    // A pointer note whose key scrolled away from under the pointer stops (no new note starts).
    if (source_ == Source::Pointer && audition_.sounding() >= 0 && keyAtY(viewport(), pointerY_) != audition_.sounding())
        stopAudition();
    update();
}

void PianoKeyboardWidget::setFocusedPitch(int pitch) {
    const bool up = pitch > focused_;
    focused_ = viewport().shownPitch(std::clamp(pitch, 0, kMaxPitch), up);  // MG-1503: over hidden rows
    if (source_ == Source::Key && audition_.sounding() >= 0) audition_.moveTo(focused_);
    const Viewport vp = viewport();
    const std::int64_t y = vp.yOfPitch(focused_);
    if (y < 0) scrollRollBy(y);
    else if (y + vp.rowHeight > vp.height) scrollRollBy(std::min(y, y + vp.rowHeight - vp.height));
    updateAccessibleText();
    update();
}

void PianoKeyboardWidget::paintDrumLanes(QPainter& p) {
    // MG-426: flat lanes (no black/white key pattern), alternating shade for readability, GM name per lane.
    const DrumLaneLayout l = currentLaneLayout();
    const int w = width();
    const QColor laneA(0xF5, 0xF5, 0xF2), laneB(0xE8, 0xE8, 0xE4), line(0x9A, 0x9A, 0x9A), ink(0x10, 0x10, 0x10),
        unnamedInk(0x60, 0x60, 0x60), sounding(0x5B, 0x8D, 0xEF);
    p.fillRect(rect(), palette().window());
    QFont f = font();
    f.setPixelSize(std::max(6, std::min(int(l.rows.empty() ? 11 : l.rows.front().h) - 2, 11)));
    p.setFont(f);
    for (const LaneRow& r : l.rows) {
        const QRect row(0, int(r.y), w, int(r.h));
        p.fillRect(row, r.pitch % 2 ? laneA : laneB);
        if (r.pitch == audition_.sounding()) {
            p.fillRect(row, sounding);
            p.setPen(QPen(ink, 1));
            p.drawRect(row.adjusted(0, 0, -1, -1));
        }
        p.setPen(QPen(line, 1));
        p.drawLine(0, int(r.y + r.h - 1), w, int(r.y + r.h - 1));
        if (r.labelled) {
            p.save();
            p.setClipRect(row);
            p.setPen(r.named ? ink : unnamedInk);
            p.drawText(row.adjusted(3, 0, -3, 0), Qt::AlignLeft | Qt::AlignVCenter, QString::fromStdString(r.label));
            p.restore();
        }
        if (hasFocus() && r.pitch == focused_) {
            p.setPen(QPen(palette().highlight().color(), 2, Qt::DashLine));
            p.drawRect(row.adjusted(1, 1, -2, -2));
        }
    }
    p.setPen(QPen(line, 1));
    p.drawLine(w - 1, 0, w - 1, height());
}

void PianoKeyboardWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    if (drumLanes()) {
        paintDrumLanes(p);
        return;
    }
    const KeyboardLayout l = currentLayout();
    const int w = width();
    const int blackW = std::max(1, w * 3 / 5);
    const QColor whiteFill(0xF5, 0xF5, 0xF2), blackFill(0x22, 0x22, 0x24), line(0x9A, 0x9A, 0x9A),
        octaveLine(0x40, 0x40, 0x40), sounding(0x5B, 0x8D, 0xEF), whiteInk(0x10, 0x10, 0x10), blackInk(0xF0, 0xF0, 0xF0);
    p.fillRect(rect(), palette().window());
    QFont f = font();
    f.setPixelSize(std::max(6, std::min(int(l.keys.empty() ? 11 : l.keys.front().h) - 2, 11)));
    p.setFont(f);
    for (const KeyRow& k : l.keys) {
        const QRect row(0, int(k.y), w, int(k.h));
        p.fillRect(row, whiteFill);
        if (k.black) p.fillRect(QRect(0, int(k.y), blackW, int(k.h)), blackFill);
        if (k.pitch == audition_.sounding()) {  // pressed key: colour plus an inset frame (not colour alone)
            p.fillRect(row.adjusted(k.black ? blackW : 0, 0, 0, 0), sounding);
            p.setPen(QPen(octaveLine, 1));
            p.drawRect(row.adjusted(0, 0, -1, -1));
        }
        // Row separator under white keys that touch another white key (B/C and E/F) and the octave boundary under C.
        const int pc = k.pitch % 12;
        if (k.octaveStart) {
            p.setPen(QPen(octaveLine, 1));
            p.drawLine(0, int(k.y + k.h - 1), w, int(k.y + k.h - 1));
        } else if (pc == 5) {
            p.setPen(QPen(line, 1));
            p.drawLine(0, int(k.y + k.h - 1), w, int(k.y + k.h - 1));
        }
        if (k.labelled) {
            p.save();
            p.setClipRect(row);
            p.setPen(k.black && k.pitch != audition_.sounding() ? blackInk : whiteInk);
            const QRect textRect = k.black ? QRect(2, int(k.y), blackW - 4, int(k.h)) : row.adjusted(2, 0, -3, 0);
            p.drawText(textRect, (k.black ? Qt::AlignLeft : Qt::AlignRight) | Qt::AlignVCenter,
                       QString::fromStdString(k.label));
            p.restore();
        }
        if (hasFocus() && k.pitch == focused_) {
            p.setPen(QPen(palette().highlight().color(), 2, Qt::DashLine));
            p.drawRect(row.adjusted(1, 1, -2, -2));
        }
    }
    p.setPen(QPen(line, 1));
    p.drawLine(w - 1, 0, w - 1, height());
}

void PianoKeyboardWidget::mousePressEvent(QMouseEvent* e) {
    pointerY_ = int(e->position().y());
    const int pitch = keyAtY(viewport(), pointerY_);
    if (e->button() != Qt::LeftButton || pitch < 0) {
        QWidget::mousePressEvent(e);
        return;
    }
    focused_ = pitch;
    startAudition(pitch, Source::Pointer);
    e->accept();
}

void PianoKeyboardWidget::mouseMoveEvent(QMouseEvent* e) {
    if (source_ != Source::Pointer) return;
    pointerY_ = int(e->position().y());
    const int x = int(e->position().x());
    // Leaving the strip or the 0..127 range stops the note; nothing new starts until the next press.
    const int pitch = (x < 0 || x >= width()) ? -1 : keyAtY(viewport(), pointerY_);
    audition_.moveTo(pitch);
    if (audition_.sounding() < 0) source_ = Source::None;
    else focused_ = audition_.sounding();
    updateAccessibleText();
    update();
}

void PianoKeyboardWidget::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton && source_ == Source::Pointer) {
        audition_.release();
        source_ = Source::None;
        updateAccessibleText();
        update();
    }
}

void PianoKeyboardWidget::wheelEvent(QWheelEvent* e) {
    const int dy = e->angleDelta().y();
    if (dy == 0 || !roll_) {
        e->ignore();
        return;
    }
    // One notch (120) scrolls three rows; partial deltas scroll proportionally.
    scrollRollBy(-std::int64_t(dy) * kWheelRowsPerNotch * viewport().rowHeight / 120);
    e->accept();
}

void PianoKeyboardWidget::keyPressEvent(QKeyEvent* e) {
    switch (e->key()) {
        case Qt::Key_Up: setFocusedPitch(focused_ + 1); break;
        case Qt::Key_Down: setFocusedPitch(focused_ - 1); break;
        case Qt::Key_PageUp: setFocusedPitch(focused_ + 12); break;
        case Qt::Key_PageDown: setFocusedPitch(focused_ - 12); break;
        case Qt::Key_Home: setFocusedPitch(kMaxPitch); break;
        case Qt::Key_End: setFocusedPitch(0); break;
        case Qt::Key_Space:
            if (!e->isAutoRepeat()) startAudition(focused_, Source::Key);  // auto-repeat never retriggers
            break;
        case Qt::Key_Escape: stopAudition(); break;
        default: QWidget::keyPressEvent(e); return;
    }
    e->accept();
}

void PianoKeyboardWidget::keyReleaseEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Space && !e->isAutoRepeat()) {
        if (source_ == Source::Key) {
            audition_.release();
            source_ = Source::None;
            updateAccessibleText();
            update();
        }
        e->accept();
        return;
    }
    QWidget::keyReleaseEvent(e);
}

void PianoKeyboardWidget::focusInEvent(QFocusEvent* e) {
    updateAccessibleText();
    update();
    QWidget::focusInEvent(e);
}

void PianoKeyboardWidget::focusOutEvent(QFocusEvent* e) {
    stopAudition();  // never a stuck note after focus loss
    QWidget::focusOutEvent(e);
}

void PianoKeyboardWidget::hideEvent(QHideEvent* e) {
    stopAudition();
    QWidget::hideEvent(e);
}

void PianoKeyboardWidget::contextMenuEvent(QContextMenuEvent* e) {
    stopAudition();
    menu_->popup(e->globalPos());
    e->accept();
}

}  // namespace mg::gui
