// MG-520 piano key audition through the shared transport, with a keyboard strip beside the piano roll.
#include "key_audition.h"

#include <QAccessible>
#include <QApplication>
#include <QKeyEvent>
#include <QResizeEvent>
#include <QMouseEvent>
#include <QPainter>

#include <cmath>

#include "midigenesis/export/instrument_browser.h"
#include "midigenesis/export/production_midi.h"

namespace mg::gui {

using transport::TransportOwner;

KeyAuditioner::KeyAuditioner(StudioDocument* doc, qt::TransportService* transport, BackendFn backend, TrackFn activeTrack, QObject* parent)
    : QObject(parent), doc_(doc), transport_(transport), backend_(std::move(backend)), activeTrack_(std::move(activeTrack)) {
    // Another owner took the transport: the audition is over (nothing of it keeps sounding, MG-512).
    connect(transport_, &qt::TransportService::preempted, this, [this](int previous) {
        if (active_ && previous == int(TransportOwner::InstrumentPreview)) finish(QStringLiteral("preempted"), false);
    });
    // Application deactivation (another program in front, lock screen) stops a held key.
    if (qApp) qApp->installEventFilter(this);
}

KeyAuditioner::~KeyAuditioner() {
    if (qApp) qApp->removeEventFilter(this);
    if (active_ && owns()) {
        transport_->stop();
        transport_->release(TransportOwner::InstrumentPreview);
    }
}

Composition KeyAuditioner::noteComposition(const Composition& song, StableId track, int pitch, int velocity) {
    exporter::PitchPreviewRequest r;
    r.pitch = std::clamp(pitch, 0, 127);
    r.velocity = std::clamp(velocity, 1, 127);
    r.lengthTicks = static_cast<Tick>(kMaxHoldSeconds * 2 * 480);  // 120 BPM: 2 beats per second
    for (const Track& t : song.tracks)
        if (t.id == track) {
            r.program = t.program;
            r.channel = t.channel;
        }
    auto c = exporter::makePitchPreview(r);
    return c ? c.value() : Composition{};
}

bool KeyAuditioner::owns() const {
    return transport_->isOwner(TransportOwner::InstrumentPreview) && transport_->snapshot().label == kLabel;
}

bool KeyAuditioner::press(int pitch, QString* error, int velocity, std::optional<StableId> asked) {
    if (pitch < 0 || pitch > 127) return false;  // outside the keyboard range: ignored
    velocity = std::clamp(velocity, 1, 127);
    const StableId track = asked ? *asked : (activeTrack_ ? activeTrack_() : 0);  // MG-4489
    if (active_ && pitch == pitch_ && velocity == velocity_ && track == track_) return true;
    if (active_) finish(QStringLiteral("retrigger"), true);
    const Composition c = noteComposition(doc_->comp(), track, pitch, velocity);
    const exporter::SynthBackend* backend = backend_ ? backend_() : nullptr;
    const Track& t = c.tracks.front();
    const QString key = QString("key:program:%1/channel:%2/pitch:%3/velocity:%4/backend:%5")
                            .arg(t.program).arg(t.channel).arg(pitch).arg(velocity)
                            .arg(backend ? QString::fromStdString(backend->name()) : QString("oscillator"));
    auto st = transport_->claimAndLoad(TransportOwner::InstrumentPreview, QString::fromLatin1(kLabel), key, c, {}, backend);
    if (st.ok()) st = transport_->play();
    if (!st.ok()) {
        status_ = QString::fromStdString(st.error().message);
        if (error) *error = status_;
        return false;
    }
    active_ = true;
    pitch_ = pitch;
    velocity_ = velocity;
    track_ = track;
    status_ = tr("Auditioning %1 (program %2)").arg(QString::fromStdString(exporter::keyName(pitch, 4))).arg(t.program + 1);
    emit started(pitch);
    return true;
}

void KeyAuditioner::release() { finish(QStringLiteral("release"), true); }
void KeyAuditioner::cancel(const QString& reason) { finish(reason, true); }

void KeyAuditioner::finish(const QString& reason, bool stopTransport) {
    if (!active_) return;
    active_ = false;
    if (stopTransport && owns()) {
        transport_->stop();  // silence at once (the equivalent of All Sound Off for the preview, S151)
        transport_->release(TransportOwner::InstrumentPreview);
    }
    lastStop_ = reason;
    status_ = tr("Audition stopped (%1).").arg(reason);
    emit stopped(reason);
}

bool KeyAuditioner::eventFilter(QObject* watched, QEvent* event) {
    if (active_ && watched == qApp && event->type() == QEvent::ApplicationStateChange &&
        static_cast<QApplicationStateChangeEvent*>(event)->applicationState() != Qt::ApplicationActive)
        finish(QStringLiteral("app_inactive"), true);
    return QObject::eventFilter(watched, event);
}

// ---------------- keyboard strip ----------------

KeyAuditionStrip::KeyAuditionStrip(KeyAuditioner* auditioner, QWidget* parent) : QWidget(parent), auditioner_(auditioner) {
    setObjectName("pianoKeyboard");
    setAccessibleName(tr("Piano keyboard (audition)"));
    setFocusPolicy(Qt::StrongFocus);
    // Never takes the roll's room: it shrinks first when the centre is narrow (the roll keeps the stretch).
    setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    if (parentWidget()) parentWidget()->installEventFilter(this);
    setToolTip(tr("Press a key to hear it through the active track's instrument. Keyboard: Up/Down choose a key, Space or Enter plays it while held, Escape stops."));
    updateAccessible();
}

void KeyAuditionStrip::setRowMapping(int topPitch, int rowHeight) {
    viewport_.reset();
    topPitch_ = topPitch;
    rowHeight_ = std::max(1, rowHeight);
    update();
}

void KeyAuditionStrip::followViewport(const roll::Viewport& vp) {
    viewport_ = vp;
    update();
}

int KeyAuditionStrip::pitchAtY(int y) const {
    if (viewport_) return viewport_->pitchAtY(y);
    return topPitch_ - static_cast<int>(std::floor(double(y) / rowHeight_));
}

int KeyAuditionStrip::yOfPitch(int pitch) const {
    if (viewport_) return static_cast<int>(viewport_->yOfPitch(pitch));
    return (topPitch_ - pitch) * rowHeight_;
}

QString KeyAuditionStrip::keyName(int pitch) {
    return QStringLiteral("%1 (%2)").arg(QString::fromStdString(exporter::keyName(pitch, 4))).arg(pitch);
}

void KeyAuditionStrip::setFocusedPitch(int pitch) {
    focused_ = std::clamp(pitch, 0, 127);
    updateAccessible();
    update();
}

void KeyAuditionStrip::updateAccessible() {
    setAccessibleDescription(tr("Focused key %1. Up and Down choose a key; Space or Enter plays it while held; Escape stops.").arg(keyName(focused_)));
}

bool KeyAuditionStrip::eventFilter(QObject* watched, QEvent* event) {
    if (watched == parentWidget() && event->type() == QEvent::Resize) {
        const bool room = static_cast<QResizeEvent*>(event)->size().width() >= kAutoHideWidth;
        if (room == isHidden()) setVisible(room);
    }
    return QWidget::eventFilter(watched, event);
}

bool KeyAuditionStrip::event(QEvent* e) {
    if (e->type() == QEvent::ShortcutOverride) {
        switch (static_cast<QKeyEvent*>(e)->key()) {
            case Qt::Key_Space: case Qt::Key_Return: case Qt::Key_Enter: case Qt::Key_Escape: case Qt::Key_Up: case Qt::Key_Down:
                e->accept();  // the strip's own keys: keyPressEvent handles them, no window shortcut fires
                return true;
            default: break;
        }
    }
    return QWidget::event(e);
}

void KeyAuditionStrip::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), palette().base());
    const int rowH = viewport_ ? viewport_->rowHeight : rowHeight_;
    const int lo = std::max(0, std::min(pitchAtY(height()), pitchAtY(0)));
    const int hi = std::min(127, std::max(pitchAtY(height()), pitchAtY(0)));
    for (int pitch = lo; pitch <= hi; ++pitch) {
        const int y = yOfPitch(pitch);
        const int pc = pitch % 12;
        const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
        QRect r(0, y, width() - 1, rowH - 1);
        p.fillRect(r, black ? palette().text().color() : palette().base().color());
        p.setPen(palette().mid().color());
        p.drawRect(r);
        if (auditioner_ && auditioner_->active() && auditioner_->pitch() == pitch) p.fillRect(r.adjusted(2, 1, -2, -1), palette().highlight());
        if (pc == 0 && rowH >= 7) {  // C labels (text, not only colour)
            p.setPen(palette().text().color());
            p.drawText(r.adjusted(2, 0, -2, 0), Qt::AlignVCenter | Qt::AlignRight, QString::fromStdString(exporter::keyName(pitch, 4)));
        }
        if (hasFocus() && pitch == focused_) {
            p.setPen(QPen(palette().highlight().color(), 2, Qt::DashLine));  // focus outline in addition to the description
            p.drawRect(r.adjusted(1, 1, -1, -1));
        }
    }
}

void KeyAuditionStrip::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return QWidget::mousePressEvent(e);
    setFocus(Qt::MouseFocusReason);
    mouseDown_ = true;
    const int pitch = pitchAtY(int(e->position().y()));
    if (pitch >= 0 && pitch <= 127) setFocusedPitch(pitch);
    if (auditioner_) auditioner_->press(pitch);
    update();
}

void KeyAuditionStrip::mouseMoveEvent(QMouseEvent* e) {
    if (!mouseDown_ || !auditioner_) return;
    const int pitch = pitchAtY(int(e->position().y()));
    if (auditioner_->active() && pitch != auditioner_->pitch() && pitch >= 0 && pitch <= 127) {  // glide to another key
        setFocusedPitch(pitch);
        auditioner_->press(pitch);
        update();
    }
}

void KeyAuditionStrip::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return QWidget::mouseReleaseEvent(e);
    mouseDown_ = false;
    if (auditioner_) auditioner_->release();
    update();
}

void KeyAuditionStrip::keyPressEvent(QKeyEvent* e) {
    switch (e->key()) {
        case Qt::Key_Up: setFocusedPitch(focused_ + 1); return;
        case Qt::Key_Down: setFocusedPitch(focused_ - 1); return;
        case Qt::Key_Escape:
            keyDown_ = false;
            if (auditioner_) auditioner_->cancel(QStringLiteral("escape"));
            update();
            return;
        case Qt::Key_Space:
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (e->isAutoRepeat()) return;  // a held key never retriggers
            keyDown_ = true;
            if (auditioner_) auditioner_->press(focused_);
            update();
            return;
        default: break;
    }
    QWidget::keyPressEvent(e);
}

void KeyAuditionStrip::keyReleaseEvent(QKeyEvent* e) {
    if ((e->key() == Qt::Key_Space || e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) && !e->isAutoRepeat()) {
        keyDown_ = false;
        if (auditioner_) auditioner_->release();
        update();
        return;
    }
    QWidget::keyReleaseEvent(e);
}

void KeyAuditionStrip::focusOutEvent(QFocusEvent* e) {
    QWidget::focusOutEvent(e);
    mouseDown_ = keyDown_ = false;
    if (auditioner_) auditioner_->cancel(QStringLiteral("focus_lost"));
    update();
}

KeyAuditionStrip::~KeyAuditionStrip() {
    // QWidget's own destructor hides the strip after this class is gone, so hideEvent and focusOutEvent never run here.
    if ((keyDown_ || mouseDown_) && auditioner_) auditioner_->cancel(QStringLiteral("destroyed"));
}

void KeyAuditionStrip::hideEvent(QHideEvent* e) {
    QWidget::hideEvent(e);
    mouseDown_ = keyDown_ = false;
    if (auditioner_) auditioner_->cancel(QStringLiteral("hidden"));
}

}  // namespace mg::gui
