// MG-2557: keyboard focus ring (see focus_ring.h).
#include "focus_ring.h"

#include <memory>

#include <QAbstractScrollArea>
#include <QApplication>
#include <QEvent>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>

namespace mg::gui {

namespace {
bool owns(QWidget* root, QWidget* w) {
    for (QWidget* p = w; p; p = p->parentWidget())
        if (p == root) return true;
    return false;
}
// Controls that draw a focus cue the ring must not cover or that are not controls (menus draw their own highlight).
bool ringable(QWidget* w) {
    return w && !qobject_cast<QMenu*>(w) && !qobject_cast<QMenuBar*>(w) && !w->isWindow() && w->width() > 2 * FocusRing::kWidth &&
           w->height() > 2 * FocusRing::kWidth;
}
}  // namespace

FocusRing::FocusRing(QWidget* target) : QFocusFrame(target) {
    setObjectName(QStringLiteral("mgFocusRing"));
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    setFocusPolicy(Qt::NoFocus);
    setAccessibleName(QString());
    follow(target);
}

void FocusRing::install(QWidget* root) {
    if (!root) return;
    // The handle lives as long as the connection: it is released with the slot object when `root`, the context, goes.
    // A handle deleted on root's destroyed() was still read by focus changes sent while root's children were deleted
    // (a child dialog that hides moves the focus; macOS crashed in 13 tests). `root` is only compared, never used.
    auto ring = std::make_shared<QPointer<FocusRing>>();
    QObject::connect(qApp, &QApplication::focusChanged, root, [root, ring](QWidget*, QWidget* now) {
        const bool keyboard = now && now->window()->testAttribute(Qt::WA_KeyboardFocusChange);
        if (!keyboard || !owns(root, now) || !ringable(now)) {
            if (*ring) (*ring)->hide();
            return;
        }
        if (*ring) (*ring)->follow(now);
        else *ring = new FocusRing(now);
    });
}

void FocusRing::follow(QWidget* target) {
    if (target_) target_->removeEventFilter(this);
    target_ = target;
    setParent(target);
    target->installEventFilter(this);
    setGeometry(target->rect());
    raise();
    show();
}

bool FocusRing::eventFilter(QObject* watched, QEvent* event) {
    if (watched == target_ && (event->type() == QEvent::Resize || event->type() == QEvent::ChildAdded)) {
        setGeometry(target_->rect());
        raise();
    }
    return QFocusFrame::eventFilter(watched, event);
}

void FocusRing::paintEvent(QPaintEvent*) {
    if (!target_) return;
    QPainter p(this);
    const QColor c = target_->palette().color(QPalette::Active, QPalette::Highlight);
    const QRect r = rect();
    p.fillRect(QRect(r.left(), r.top(), r.width(), kWidth), c);
    p.fillRect(QRect(r.left(), r.bottom() - kWidth + 1, r.width(), kWidth), c);
    p.fillRect(QRect(r.left(), r.top(), kWidth, r.height()), c);
    p.fillRect(QRect(r.right() - kWidth + 1, r.top(), kWidth, r.height()), c);
}

}  // namespace mg::gui
