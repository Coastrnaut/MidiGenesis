#pragma once
// Round 4 Panels tab (MG-597): the second top-level tab beside Studio (Ctrl+Tab or one click switches). Every panel of
// docs/lab/engineering/rounds/round4/ux/ia-catalogue.json with a Panels group is anchored here, in its group, with its catalogue name,
// purpose and help line on top.
//
// Move semantics (owner decision 2026-12-02): opening a panel here MOVES its content (the dock's widget, the same
// object with the same state) into the Panels tab; its dock on the Studio page shows a short placeholder with "Show
// here". The panel stays here across tab switches until another panel is opened here, it is opened from its page
// (MainWindow::showPanel, the View > Panels mirror, the placeholder button, "Show on its page") or the layout is reset.
// A tab anchor ("tab:<dock>/<tab>") moves the dock's content and selects that tab. Opening a panel sends nothing.
//
// Seam for later features (MG-598 palette, MG-599 help, MG-600..602): anchor() adds or re-points an anchor; open(),
// returnToPage(), showOnPage(), currentPanel(), anchors() and the panelOpened / panelReturned signals.
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QWidget>
#include <vector>

class QDockWidget;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;
class QVBoxLayout;

namespace mg::gui {

class MainWindow;
class PanelHelpHeader;
class ReviewHub;

class PanelsTab : public QWidget {
    Q_OBJECT
public:
    struct Anchor {
        QString id;       // catalogue item id (e.g. "dock:dockMgl", "tab:dockRoles/findings", "panel:RegionLockPanel")
        QString group;    // Panels group id
        QString name;     // catalogue name
        QString purpose;  // catalogue purpose ("What it is for")
        QString help;     // catalogue help line
        QString dock;     // dock object name
        QString tab;      // tab id inside the dock, empty for the whole dock
        QString hubView;  // MG-600: the Review hub view that holds this panel's content (empty when a dock holds it)
    };

    explicit PanelsTab(MainWindow* window, QWidget* parent = nullptr);
    ~PanelsTab() override;

    // Adds an anchor (or re-points an existing id) for a panel of a later feature. The group must be a catalogue group;
    // name, purpose and help come from the catalogue item when it exists. False when the group or dock is unknown.
    bool anchor(const QString& panelId, const QString& group, const QString& dockName, const QString& tabId = {});
    const std::vector<Anchor>& anchors() const { return anchors_; }
    const Anchor* findAnchor(const QString& panelId) const;
    QStringList groupIds() const;

    // Opens a panel here (moves its dock's content; selects the tab of a tab anchor). False with lastMessage() when the
    // id is unknown or the dock does not exist in this window (e.g. the Library without its database).
    bool open(const QString& panelId);
    // Moves the content of `dockName` back into its dock when it is held here; true when it was held.
    bool returnToPage(const QString& dockName);
    // Returns every held panel to its page (Reset layout, closing the window).
    void returnAll();
    QString currentPanel() const { return current_; }  // anchor id of the open panel, empty when none
    // Key of what is here: the dock name, or "review:<view>" for a Review hub view; empty when none.
    QString heldDock() const;
    // True when `dockName` (or "review:<view>") is here; a dock whose content the hub adopted matches its hub view.
    bool holds(const QString& dockName) const;
    // MG-600 join: panels whose content the Review hub holds are taken from the hub (it shows "Show here") and given
    // back to it. Call syncHeld() when the hub may have taken a view back by itself.
    void setReviewHub(ReviewHub* hub);
    void syncHeld();
    QString lastMessage() const { return message_; }

    QTreeWidget* tree() const { return tree_; }
    QLabel* titleLabel() const { return title_; }
    QLabel* purposeLabel() const { return purpose_; }
    QLabel* introLabel() const { return help_; }  // how the tab works; shown while no panel is open
    // The catalogue help line of the open panel (MG-599 PanelHelpHeader): the dock's own header, which moves here with
    // the panel's content (installPanelHelp), or one made for the anchor when the content has none. Null when no panel
    // is open. A tab anchor's tab help follows the tab in front.
    PanelHelpHeader* helpHeader() const;
    QPushButton* showOnPageButton() const { return showOnPage_; }
    QWidget* host() const;  // the area that holds the open panel's content

signals:
    void panelOpened(const QString& panelId);
    void panelReturned(const QString& dockName);
    // "Show on its page": the shell switches to the Studio tab and the panel's page, then shows the dock.
    void showOnPageRequested(const QString& dockName);

private:
    MainWindow* w_;
    std::vector<Anchor> anchors_;
    QTreeWidget* tree_ = nullptr;
    QLabel* title_ = nullptr;
    QLabel* purpose_ = nullptr;
    QLabel* help_ = nullptr;
    QVBoxLayout* topCol_ = nullptr;
    QPointer<PanelHelpHeader> ownHeader_;  // made for an anchor whose content has no header of its own
    QPushButton* showOnPage_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    QWidget* empty_ = nullptr;
    QWidget* hostArea_ = nullptr;
    QString current_;
    QString message_;
    QPointer<QDockWidget> heldFrom_;  // the dock whose content is here
    QPointer<QWidget> held_;          // that content
    QPointer<QWidget> placeholder_;   // what the dock shows meanwhile
    QString heldHubView_;             // MG-600: the hub view here (heldFrom_ is null then)
    QPointer<ReviewHub> hub_;
    void clearHeld();
    bool selecting_ = false;
    void buildUi();
    void addCatalogueAnchors();
    void rebuildTree();
    void showAnchorText(const Anchor* a);
    QTreeWidgetItem* itemFor(const QString& panelId) const;
    void selectTab(QWidget* content, const QString& tab);
};

}  // namespace mg::gui
