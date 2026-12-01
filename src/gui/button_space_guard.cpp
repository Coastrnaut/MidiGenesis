#include "button_space_guard.h"

#include <QAbstractButton>
#include <QApplication>
#include <QKeyEvent>

namespace mg::gui {

ButtonSpaceGuard::ButtonSpaceGuard(QObject* parent) : QObject(parent) {
    if (qApp) qApp->installEventFilter(this);
}

ButtonSpaceGuard::~ButtonSpaceGuard() {
    if (qApp) qApp->removeEventFilter(this);
}

bool ButtonSpaceGuard::wantsSpace(QObject* receiver, int key, Qt::KeyboardModifiers modifiers) {
    if ((key != Qt::Key_Space && key != Qt::Key_Select) || (modifiers & ~Qt::KeypadModifier) != Qt::NoModifier) return false;
    auto* b = qobject_cast<QAbstractButton*>(receiver);
    return b && b->isEnabled() && b->isVisible() && b->hasFocus();
}

bool ButtonSpaceGuard::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::ShortcutOverride) {
        auto* k = static_cast<QKeyEvent*>(event);
        if (wantsSpace(watched, k->key(), k->modifiers())) {
            event->accept();  // the focused button gets Space; the Play/Pause shortcut does not fire
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}

}  // namespace mg::gui
