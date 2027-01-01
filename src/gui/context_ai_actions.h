#pragma once
// MG-594 contextual AI actions in the editors. The host attaches the layered roll, the classic roll and the arrangement
// timelines; an event filter catches QEvent::ContextMenu (right click, the Menu key, Shift+F10), so the editors' own
// paint and input code is untouched. The menu offers Regenerate, Vary and Revise for the selection, the section and the
// track; entries that cannot run are disabled and say why. The "AI actions" toolbar (Regenerate Ctrl+Alt+G, Vary
// Ctrl+Alt+Y, Revise Ctrl+Alt+E) acts on the most specific target of the editor used last. Every action opens the
// preview dialog; candidates are created only by the person and wait for approval. The provider route goes through the
// seam the host sets (provider factory chain, MG-590 fallback); without one it is reported unavailable and the offline
// engine is offered. installContextAiActions wires a studio window in one call so the toolbar is easy to move (MG-584).
#include <QObject>
#include <QPointer>
#include <QString>

#include <functional>
#include <vector>

#include "context_action_dialog.h"
#include "midigenesis/orchestration/contextual_actions.h"

class QAction;
#include <QMenu>
class QToolBar;
class QWidget;

namespace mg::gui {

class MainWindow;

class ContextAiActions : public QObject {
    Q_OBJECT
public:
    using WorkspaceGetter = std::function<ws::WorkspaceService*()>;
    using ContextReader = std::function<orch::EditorContext()>;

    ContextAiActions(WorkspaceGetter workspace, QWidget* dialogParent, QObject* parent = nullptr);

    void setBranchGetter(std::function<QString()> branch);
    void setBeforeRead(std::function<void()> flush);  // e.g. store the document's pending edits first
    void attach(QWidget* editor, orch::ContextSurface surface, ContextReader reader);
    std::vector<QWidget*> editors() const;

    // A new menu for `editor` (owned by the dialog parent, deleted when closed). Null when the editor is not attached.
    QMenu* buildMenu(QWidget* editor);
    QMenu* lastMenu() const { return lastMenu_; }
    QToolBar* toolbar() const { return toolbar_; }
    QAction* toolbarAction(orch::ContextActionKind kind) const;
    // Opens the preview dialog (non-modal) for `editor`; null with statusText() set when the target is not available.
    ContextActionDialog* openAction(QWidget* editor, orch::ContextActionKind action, orch::ContextTargetKind target);
    // The toolbar path: the most specific available target of the editor used last.
    ContextActionDialog* runFromToolbar(orch::ContextActionKind action);
    ContextActionDialog* lastDialog() const { return lastDialog_; }

    // MG-4165: `unavailable` is shown in the action window when there is no seam.
    void setProviderSeam(orch::ContextProviderSeam seam, QString profile, QString model, bool mock, QString unavailable = {});
    // MG-4844: what the window says about the route, and how to bind to the settings as they are stored now. The next setProviderSeam
    // drops both.
    void setRouteWords(QString goesTo, QString note, std::function<void()> bindAgain, std::shared_ptr<AccountInUse> account = {},
                       std::function<bool()> mockNow = {}) {
        provider_.mockNow = std::move(mockNow);
        provider_.account = std::move(account);
        provider_.goesTo = std::move(goesTo);
        provider_.note = std::move(note);
        bindAgain_ = std::move(bindAgain);
    }
    // Ruling 621: what the studio's connection was last told, without reading the settings again.
    const ContextProviderInfo& boundProvider() const { return provider_; }
    // The model of now: read from the stored settings when the studio's connection is bound.
    const ContextProviderInfo& provider() {
        if (const auto bind = bindAgain_) bind();
        return provider_;
    }
    bool providerAvailable() const { return static_cast<bool>(provider_.seam); }
    QString statusText() const { return status_; }

signals:
    void actionCreated(const QString& actionId);
    void approvalsRequested();
    void statusPosted(const QString& text);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct Attached {
        QPointer<QWidget> widget;
        orch::ContextSurface surface;
        ContextReader reader;
    };
    const Attached* find(QWidget* w) const;
    void post(const QString& text);

    WorkspaceGetter workspace_;
    std::function<QString()> branch_;
    std::function<void()> flush_;
    QPointer<QWidget> dialogParent_;
    std::vector<Attached> editors_;
    QPointer<QWidget> lastEditor_;
    QPointer<QMenu> lastMenu_;
    QPointer<ContextActionDialog> lastDialog_;
    QToolBar* toolbar_ = nullptr;
    QAction* regenerate_ = nullptr;
    QAction* vary_ = nullptr;
    QAction* revise_ = nullptr;
    ContextProviderInfo provider_;
    std::function<void()> bindAgain_;  // MG-4844
    QString status_;
};

// Attaches the studio window's editors (classic roll; with the Studio 2.0 shell also the layered roll and both
// arrangement timelines), adds the "AI actions" toolbar and connects "Open approvals" to the AI composer's Approvals
// tab. Returns the object (child of the window, objectName "contextAiActions").
ContextAiActions* installContextAiActions(MainWindow* window);

}  // namespace mg::gui
