#pragma once
// Panel help and guided empty states (MG-599). Every panel of both shells shows, at its top, "<panel name>: <help>"
// from the MG-584 catalogue (embedded in mg_core, mg::shell::embeddedIaCatalogue; no help text in code), a help button,
// the help of the current tab for tabbed panels, and a guided empty state (why it is empty, at most one primary
// action running an existing command) when the panel has nothing to show.
// Contract: specs/599-mg-599-panel-help-and-empty-states/contracts/panel-help-contract.md.
//
// PanelHelpHeader is the shared component: MG-596/597 (Studio pages, Panels tab anchors) and MG-605 (panel reference)
// create it with a catalogue id ("dock:dockTracks", "tab:dockComposer/approvals") and never copy text.
#include <QFrame>
#include <QPointer>
#include <QScrollArea>
#include <QStringList>
#include <string_view>
#include <vector>

class QDockWidget;
class QLabel;
class QPushButton;
class QToolButton;

namespace mg::gui {

class MainWindow;

class PanelHelpHeader : public QFrame {
    Q_OBJECT
public:
    explicit PanelHelpHeader(const QString& catalogueId, QWidget* parent = nullptr);
    QString catalogueId() const { return id_; }
    bool known() const { return known_; }  // the id is in the catalogue
    QString panelName() const { return name_; }
    QString helpText() const { return help_; }
    // The current tab of a tabbed panel ("" clears the tab line).
    void setTabId(const QString& tabCatalogueId);
    QString tabId() const { return tabId_; }
    QString tabHelpText() const { return tabHelp_; }
    // Guided empty state: why the panel is empty and at most one primary action (an existing window command; empty
    // actionId = no button). The button mirrors the command's availability; it runs the command as its menu item does.
    struct EmptyState {
        QString reason;
        QString actionLabel;
        QString actionId;
    };
    void setEmptyState(const EmptyState& state, MainWindow* window);
    void clearEmptyState();
    bool emptyStateShown() const { return emptyShown_; }
    QString emptyReason() const { return emptyReason_; }
    QPushButton* primaryButton() const { return primary_; }
    QToolButton* helpButton() const { return helpButton_; }
    QLabel* textLabel() const { return text_; }
    QLabel* tabLabel() const { return tabText_; }
    // MG-2585: the lines of the help view for a catalogue id: panel, help, home, Panels group and keys; "not listed" for a
    // missing field.
    static QStringList helpLines(const QString& catalogueId);
    // The help view of this header (a popup; null before its first use). One view is open at a time.
    QFrame* helpView() const { return helpView_; }

signals:
    // The help button was pressed: the catalogue id of the current tab when one is shown, else of the panel (seam for
    // the MG-605 panel reference).
    void helpRequested(const QString& catalogueId);

private:
    QString id_, name_, help_, tabId_, tabHelp_, emptyReason_;
    bool known_ = false;
    bool emptyShown_ = false;
    QLabel* text_ = nullptr;
    QLabel* tabText_ = nullptr;
    QToolButton* helpButton_ = nullptr;
    QFrame* empty_ = nullptr;
    QLabel* emptyText_ = nullptr;
    QPushButton* primary_ = nullptr;
    QPointer<QFrame> helpView_;
    QString actionId_;
    QPointer<MainWindow> window_;
    void showHelp();
    void syncPrimary();
};

// The scroll area every dock holds (MG-402/MG-534): still a QScrollArea whose widget() is the panel; a header set here
// sits in a strip above the scrolled panel and stays visible while the panel scrolls.
class PanelScrollArea : public QScrollArea {
    Q_OBJECT
public:
    explicit PanelScrollArea(QWidget* parent = nullptr);
    void setHeader(QWidget* header);
    QWidget* header() const { return header_; }
    // MG-2787 (reading order on panels): Tab reads the panel top down, the header first. Runs once the events queued now
    // are handled, so controls a panel adds later (table cells, rebuilt rows) are placed too. Idempotent.
    void scheduleReadingOrder();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QPointer<QWidget> header_;
    void layoutHeader();
    bool orderPending_ = false;
    void orderHeaderFirst();
};

// Empty-state classification of every catalogued panel.
// NoSectionNotes (MG-2585): as NoNotes, and the section chosen in the panel has none while the song has some.
// NoSession (MG-2585): no composer session, live or restored; a reason without a button.
enum class EmptyKind { Never, NoWorkspace, NoNotes, NoLibrarySongs, NoSectionNotes, NoSession };
struct EmptyRule {
    const char* panelId;  // catalogue id
    EmptyKind kind;
    const char* never;    // why it is never empty (EmptyKind::Never only)
};
const std::vector<EmptyRule>& emptyRules();
const EmptyRule* emptyRuleFor(std::string_view panelId);

// Attaches a header to every dock of the window whose catalogue owner is known (idempotent), follows tabs and
// evaluates empty states on document changes. Studio 2.0 consolidated placeholder docks are skipped.
void installPanelHelp(MainWindow& w);
// The header of a dock (null when none).
PanelHelpHeader* panelHelpHeader(QDockWidget* dock);

}  // namespace mg::gui
