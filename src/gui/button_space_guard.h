#pragma once
// MG-541 Space presses the focused button. The studio binds Space to Play/Pause as a window shortcut (MG-527), and a
// window shortcut is offered every key before the focused widget, so a focused push, tool, check or radio button never
// saw Space (found by MG-539's keyboard-only test). The guard, installed on the application while a studio window
// exists, accepts the Space shortcut override for an enabled button that has keyboard focus, so the key reaches the
// button (Windows convention: Space and Enter activate the focused control). Space with any modifier, other keys and
// non-button focus are untouched: Play/Pause still runs from the roll, the timeline, lists and the window. GUI only.
#include <QObject>

namespace mg::gui {

class ButtonSpaceGuard : public QObject {
    Q_OBJECT
public:
    explicit ButtonSpaceGuard(QObject* parent = nullptr);
    ~ButtonSpaceGuard() override;
    // True when `receiver` is an enabled button with keyboard focus and the key is Space (or Select) without modifiers.
    static bool wantsSpace(QObject* receiver, int key, Qt::KeyboardModifiers modifiers);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
};

}  // namespace mg::gui
