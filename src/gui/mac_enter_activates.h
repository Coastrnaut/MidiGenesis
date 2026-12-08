#pragma once
// MAC-RUN-011 (docs/lab/macos.md): on macOS, QAbstractItemView::keyPressEvent treats Return/Enter as the edit key and
// never emits activated() (on Windows and Linux it does), so a keyboard-only person could not open the current item of
// a list, table or tree. enterActivates(view) installs a small filter that turns Return/Enter outside an open editor
// into activated(currentIndex()), the signal the views already handle (QListWidget::itemActivated and its siblings
// follow it). Darwin only: every call site sits inside #ifdef Q_OS_MACOS, so Windows and Linux compile unchanged.
#include <QtGlobal>

#ifdef Q_OS_MACOS
#include <QAbstractItemView>
#include <QApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QObject>

namespace mg::gui {

class EnterActivatesFilter : public QObject {
public:
    explicit EnterActivatesFilter(QAbstractItemView* view) : QObject(view), view_(view) {}
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (watched == view_ && event->type() == QEvent::KeyPress) {
            const auto* k = static_cast<QKeyEvent*>(event);
            const bool enter = k->key() == Qt::Key_Return || k->key() == Qt::Key_Enter;
            // An open cell editor lives inside the view and holds the focus; a Return it passes on stays an edit.
            const QWidget* f = QApplication::focusWidget();
            const bool editorFocused = f && f != view_ && view_->isAncestorOf(f);
            if (enter && (k->modifiers() & ~Qt::KeypadModifier) == Qt::NoModifier && !editorFocused && view_->currentIndex().isValid()) {
                emit view_->activated(view_->currentIndex());
                return true;
            }
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QAbstractItemView* view_;
};

inline void enterActivates(QAbstractItemView* view) { view->installEventFilter(new EnterActivatesFilter(view)); }

}  // namespace mg::gui
#endif
