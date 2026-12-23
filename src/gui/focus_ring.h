#pragma once
// MG-2557 AC-2 (specs/2557-mg-2557-extends-mg-533-contrast-validation): the capture report found the Fusion style's
// keyboard focus cue on push buttons (light theme), lists and tab bars (every theme) below 3:1 against the unfocused
// state. A focus ring for keyboard navigation: while a window of the studio has seen keyboard navigation, the focused
// control carries a 2 px frame in its palette's highlight role (the `focus` token, MG-533). Presentation only; the ring
// takes no focus, no mouse input and has no accessible presence of its own: it is a QFocusFrame, which Qt leaves out of
// every widget's accessible children, so a screen reader never meets a nameless child inside the focused control.
#include <QFocusFrame>
#include <QPointer>
#include <QWidget>

namespace mg::gui {

class FocusRing final : public QFocusFrame {
public:
    static constexpr int kWidth = 2;
    // Follows the keyboard focus inside `root` and the windows it owns (its dialogs and floating panels).
    static void install(QWidget* root);

protected:
    void paintEvent(QPaintEvent*) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    explicit FocusRing(QWidget* target);
    void follow(QWidget* target);
    QPointer<QWidget> target_;
};

}  // namespace mg::gui
