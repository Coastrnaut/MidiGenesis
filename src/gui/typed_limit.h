#pragma once
// MG-4396: a limit that is typed counts when the typing is finished: Enter, Tab, or another field or button of the studio. Key by
// key, "0.25" would be 0 for a moment, and 0 means "no limit".
#include <QEvent>
#include <QFocusEvent>
#include <QObject>

namespace mg::gui {

// Another program, a message box or an opened list in front of the field does not finish the number; the typing goes on after it.
class TypingGoesOn : public QObject {
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject*, QEvent* e) override {
        if (e->type() != QEvent::FocusOut) return false;
        const auto why = static_cast<QFocusEvent*>(e)->reason();
        return why == Qt::ActiveWindowFocusReason || why == Qt::PopupFocusReason;
    }
};

// `box`: a QSpinBox or QDoubleSpinBox. Its valueChanged then comes once for a typed number, and at once for each step.
template <class Box>
void storeWhenTyped(Box* box) {
    box->setKeyboardTracking(false);
    box->installEventFilter(new TypingGoesOn(box));
}

}  // namespace mg::gui
