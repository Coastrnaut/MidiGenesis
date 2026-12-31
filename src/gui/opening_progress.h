#pragma once
// The window "Opening song workspace" (MG-550, MG-4049). It comes up by itself half a second after a slow open began, so the person may still
// be typing: Enter and Space press nothing in it, because Cancel has the focus only after Tab or a click, and Escape counts only once the
// window has been there for a second. Cancel itself, its close button and a later Escape end the open as before.
#include <QElapsedTimer>
#include <QKeyEvent>
#include <QProgressDialog>
#include <QPushButton>

namespace mg::gui {

class OpeningProgress : public QProgressDialog {
public:
    explicit OpeningProgress(QWidget* parent) : QProgressDialog(parent) {
        setFocusPolicy(Qt::StrongFocus);
        setFocus();
        pressNothingOnEnter();  // before the window is shown: Qt chooses its preset button then
    }
    // Empty: no Cancel.
    void offerCancel(const QString& text) {
        setCancelButtonText(text);
        pressNothingOnEnter();
    }
    int escapeWaitsMs = 1000;

protected:
    void showEvent(QShowEvent* e) override {
        shown_.start();
        QProgressDialog::showEvent(e);
    }
    // Qt asks with ShortcutOverride first; accepted there, the key comes back as a key press and not as the window's shortcut.
    bool event(QEvent* e) override {
        const bool press = e->type() == QEvent::KeyPress;
        if ((press || e->type() == QEvent::ShortcutOverride) && static_cast<QKeyEvent*>(e)->key() == Qt::Key_Escape) {
            const bool stray = !shown_.isValid() || shown_.elapsed() < escapeWaitsMs;
            if (press && !stray) cancel();
            if (press || stray) {
                e->accept();
                return true;
            }
        }
        return QProgressDialog::event(e);
    }

private:
    void pressNothingOnEnter() {
        for (auto* b : findChildren<QPushButton*>()) b->setAutoDefault(false);
    }
    QElapsedTimer shown_;
};

}  // namespace mg::gui
