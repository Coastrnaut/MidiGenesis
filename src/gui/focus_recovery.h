#pragma once
// MG-1076 focus recovery for the Studio 2.0 shell (contracts/focus-recovery.md): keyboard focus is never left null, on
// a hidden widget or on a disabled one while the window is active. GUI layer only; nothing is persisted.
// - A focused control hidden or disabled by a state change: focus moves (queued, after the change finished) to the
//   current page's visible enabled default button nearest the lost control, else the next visible enabled Tab control
//   after it in the page's focus chain, else the page's centre editor.
// - Explicit targets from the shell (workspace switch: the new page's first Tab control; fold of the area holding
//   focus: the centre editor) go through recoverTo().
// - Never while a modal dialog or a popup is open: recovery waits until it closes. A finished job moves nothing.
// - A control that gets focus inside a scroll area is scrolled fully into view.
#include <QObject>
#include <QPointer>
#include <QString>
#include <functional>

class QMainWindow;
class QWidget;

namespace mg::gui {

class FocusRecovery : public QObject {
    Q_OBJECT
public:
    using WidgetFn = std::function<QWidget*()>;
    // currentPage: the page in front (nullptr when none); centreEditor: that page's centre editor.
    FocusRecovery(QMainWindow* window, WidgetFn currentPage, WidgetFn centreEditor);
    ~FocusRecovery() override;

    // "<case>: <from> -> <to>" of the last recovery (object names); for tests, never persisted.
    QString lastRecovery() const { return last_; }
    // Moves focus to `target` once no modal dialog or popup is open (queued); replaces a pending automatic recovery.
    void recoverTo(QWidget* target, const QString& caseId);
    // The FR-003 target after `lost` left focus, on the current page; nullptr when the page has no usable control.
    QWidget* targetAfterLoss(QWidget* lost) const;
    // First visible enabled Tab-focusable control of `page` in focus-chain order (FocusNavigator order within a region).
    static QWidget* firstTabControl(QWidget* page);
    static bool usable(const QWidget* w);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void onFocusChanged(QWidget* old, QWidget* now);
    void lose(QWidget* lost, const QString& caseId);
    void schedule();
    void run();
    void watch(QWidget* w);
    bool inWindow(const QWidget* w) const;

    QMainWindow* window_;
    WidgetFn page_, centre_;
    QPointer<QWidget> watched_, lost_, explicit_;
    QString lostName_, case_, last_;
    bool pending_ = false, scheduled_ = false;
};

}  // namespace mg::gui
