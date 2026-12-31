#pragma once
// Studio 2.0 shell (MG-393..MG-396), behind the migration flag `--shell=studio2` (MainWindow::Options::shell); the
// classic studio stays the default until the shell integration gate (autocreator.md section 7).
//
// The shell is a view layer over the window's existing objects: the one StudioDocument, the one TransportService, the
// existing docks and menu actions. It adds a header (workspace tabs; MG-396 transport bar; MG-395 level toggle) and a
// stack of five workspace pages. It owns no music: every page reads the song through the shared presentation model
// (MG-392) and every edit goes through the document (legacy) or the song workspace (attached, MG-327).
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "midigenesis/ai/connect_reopen.h"
#include "midigenesis/ai/factory_ask.h"
#include "midigenesis/ai/online_offer.h"
#include "midigenesis/pianoroll/layers.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/shell/commands.h"
#include "midigenesis/shell/pages.h"
#include "midigenesis/shell/presentation.h"
#include "midigenesis/shell/responsive.h"
#include "midigenesis/shell/view_history.h"
#include "midigenesis/shell/view_session.h"
#include "midigenesis/shell/aux_windows.h"
#include "midigenesis/timeline/navigation.h"
#include "midigenesis/timeline/selection.h"

class QLabel;
class QListWidget;
class QPushButton;
class QSettings;
class QSplitter;
class QStackedWidget;
class QTabBar;
class QTabWidget;
class QTimer;
class QToolButton;
class QWidget;
class QVBoxLayout;
class QDockWidget;

namespace mg::gui {

class MainWindow;
class LayeredRollWidget;
class LayeredRollEditor;
class ArrangementTimelineView;
class PianoKeyboardWidget;
class TransportAuditionOutput;
class SimpleComposePage;
class DevelopIdeaPanel;
class GlobalTransportBar;
class ProjectHeaderBar;
class ContextInspectorPanel;
class RoleViewsHost;
class TaskEventStrip;
class NotificationHub;
class NotificationBanner;
class VelocityLaneWidget;
class TrackManagerPanel;
class AuxWindow;
class ExpressionLaneWidget;
class CompareDock;
class AbAuditionController;
class FindingAuditionPanel;
class AiConnectionFlow;
class StudioAiConnection;
class StartScreenDialog;
class GuidedTourDialog;

class AiSongFlow;
class StudioPages;
class ReviewHub;
class FocusRecovery;
class PanelsTab;
class FactoryAskView;
class FactoryBatchStrip;
class AiNewSongWindow;

class StudioShell : public QObject {
    Q_OBJECT
public:
    // Builds the header and the workspace pages around the window's central editors. Call at the end of
    // MainWindow::build() (docks and transport exist), before the menus.
    explicit StudioShell(MainWindow* window);
    ~StudioShell() override;
    // Adds the shell commands to the window's menus (View > Workspaces). Call from buildMenus() before the keyboard
    // action map is created so the map lists them.
    void installMenus();
    // Applies the saved workspace (per-user setting) once the window is complete.
    void restoreState();

    // ---- MG-393 workspace switcher ----
    QTabBar* workspaceTabs() const { return tabs_; }
    QStackedWidget* pages() const { return pages_; }
    QWidget* page(mg::shell::Workspace w) const;
    mg::shell::Workspace workspace() const;
    // One interaction: dispatches actionWorkspace<Name> (same path as the tab, the menu and Ctrl+1..Ctrl+5).
    bool switchTo(mg::shell::Workspace w, mg::shell::CommandSource source = mg::shell::CommandSource::Script);
    QString workspaceStatus() const;  // e.g. "Workspace: Edit (2 of 5)"

    // ---- MG-395 presentation level and layouts ----
    mg::shell::Level level() const;
    // Makes `l` current (dispatches actionToggleLevel when it differs); true when `l` is current afterwards.
    bool setLevel(mg::shell::Level l, mg::shell::CommandSource source = mg::shell::CommandSource::Script);
    QToolButton* levelToggle() const { return levelToggle_; }
    ArrangementTimelineView* editTimeline() const;  // arrangement above the layered roll (Professional)
    VelocityLaneWidget* velocityLane() const { return velocity_; }
    ExpressionLaneWidget* expressionLane() const { return expression_; }
    // Stores the current dock arrangement for the current workspace and level (View > Save layout).
    void saveCurrentLayout();
    // Forgets the saved arrangement of the current workspace and level and applies the default (View > Reset layout).
    void resetLayout();

    // MG-396: the global transport bar in the header.
    GlobalTransportBar* transportBar() const { return transportBar_; }
    // MG-397: the global project header row (song, branch, revision, save state, drafts, providers).
    ProjectHeaderBar* projectHeader() const { return projectHeader_; }
    // MG-398: the context inspector (dock `dockInspector`).
    ContextInspectorPanel* inspector() const;
    // MG-400: notification center hub and the banner under the project header.
    NotificationHub* notifications() const { return notifications_; }
    NotificationBanner* banner() const { return banner_; }

    // ---- MG-402 responsive layout ----
    // Edit page splitter: arrangement strip (0), roll with its keyboard (1, never collapsible), velocity lane (2),
    // expression lane (3). Sizes are a per-level view preference.
    QSplitter* editSplitter() const { return editSplitter_; }
    static constexpr int editSplitterRollIndex() { return 1; }
    void saveEditSplitter();
    // Panel areas: folding hides the area's open docks and remembers them (and which were in front); unfolding shows
    // exactly those again. View preference per workspace and level; never changes the song or the transport.
    bool folded(mg::shell::PanelArea a) const { return fold_.folded(a); }
    const mg::shell::FoldState& foldState() const { return fold_; }
    void toggleFold(mg::shell::PanelArea a);
    void toggleFocusEditor();
    // View > Panels and showPanel(): a panel in a folded area unfolds that area first.
    void unfoldForPanel(const QString& dockName);
    // True while the automatic fit (60 ms after a layout, level, page or window size change) has not run yet. A caller
    // driving the window with events only (tests, the screenshot tool) waits for it, then lets the posted layout pass
    // run, before it reads dock or tab strip geometry.
    bool fitPending() const;
    // MG-1076: the focus guard of this window (FR-003/FR-004) and the current page's centre editor (prompt, layered roll,
    // arrangement timeline, or the page's first Tab control on the Review page).
    FocusRecovery* focusRecovery() const;
    QWidget* centreEditor() const;

    // MG-403: the token theme of the shell's canvases (layered roll with the track manager's colours, both arrangement
    // timelines, track manager). Called by MainWindow on every theme change.
    void applyTheme(mg::roll::Theme t);
    // MG-1558: the system high-contrast pairs for the layered roll (applied now and after every theme change).
    void setSystemContrast(const std::optional<mg::roll::SystemContrastPairs>& pairs);
    const std::optional<mg::roll::SystemContrastPairs>& systemContrast() const { return systemContrast_; }
    mg::roll::Theme theme() const { return theme_; }

    // ---- MG-404 session view restore ----
    // The view of the open song (workspace, level, roll zoom and scroll, hidden and active tracks, inspector) per project
    // and branch: song workspace -> its view preferences (scope "branch:<id>"); .mgproj file -> per-user settings keyed by
    // a hash of the path; untitled -> nothing. Saving or restoring never changes the song or its revision.
    mg::shell::ViewSession captureViewSession() const;
    bool viewResting() const;  // MG-2211: a view was shown and does not count for Alt+Left yet (the rest time runs)
    void applyViewSession(mg::shell::ViewSession v);
    // True when a saved view was applied. After a switch of branch the page, the level and the inspector shown stay.
    bool restoreViewSession(bool keepPage = false);
    bool saveViewSession();     // true when a view was stored (false: untitled, read-only or a refused write)
    QString lastViewMessage() const { return viewMessage_; }

    // ---- MG-405 auxiliary windows ----
    // Detached editor and analysis views of the one song (at most kMaxAuxPerKind each). Null when the limit is reached
    // (a status message says so). Closing one stops nothing but that view.
    AuxWindow* openAuxWindow(mg::shell::AuxKind kind);
    std::vector<AuxWindow*> auxWindows(mg::shell::AuxKind kind) const;

    // MG-394: the Simple mode page of the Compose workspace.
    SimpleComposePage* composePage() const { return composePage_; }
    // MG-3660: Create with an AI chosen and no song open opens this window (null until then); a new song made from the
    // AI's reply goes into newSongFolder(), the folder set in Settings (MG-5250; default Documents/MidiGenesis).
    AiNewSongWindow* newSongWindow() const;
    // MG-3665: a Create sentence asking for N songs of a known kind opens this view (null until then; one at a time).
    FactoryAskView* factoryAskView() const;
    void setNewSongFolder(const QString& folder);  // tests: the stored setting, also with a folder that can't be used
    QString newSongFolder() const;
    DevelopIdeaPanel* developIdeaPanel() const { return developIdea_; }  // MG-1075, under the Compose page

    // Hosted editors (one instance each; views over the document, never owners).
    LayeredRollWidget* layeredRoll() const;
    LayeredRollEditor* rollEditor() const { return rollEditor_.get(); }
    PianoKeyboardWidget* rollKeyboard() const;
    ArrangementTimelineView* arrangeTimeline() const;
    QTabWidget* editViews() const { return editViews_; }
    // MG-4986: the active track of the roll in front: the shown edit tab's roll, or for another tab the roll tab shown
    // last (the layered roll at start); 0 when that roll has none.
    mg::StableId frontRollTrack() const;
    mg::tl::SharedSelection& selection() { return selection_; }
    mg::tl::SharedPlayhead& playhead() { return playhead_; }
    QLabel* analyzeSummary() const { return analyzeSummary_; }
    QLabel* historyRevision() const { return historyRevision_; }
    QListWidget* historyList() const { return historyList_; }

    // Follow-ups of the MG-552..557 journeys.
    // View > Compare candidates: the Compare dock (MG-497..506 panels; A/B through the single transport).
    CompareDock* compareDock() const;
    FindingAuditionPanel* findingAudition() const;  // MG-3794
    void showCompare();
    // File > New song... (MG-448): the quick-start wizard on this window's document when no song is open; null (with a
    // status message) when a song is open.
    QWidget* openNewSongWizard();
    // F6: the studio document follows a version that another front end committed on the same workspace service.
    void followStoredSong();
    // MG-4132 FR-007: StudioDocument::storePendingEdits for the shell's tabs ("" when stored, none pending or no song).
    QString storePendingEdits();

    // ---- MG-586 start screen (MG-585 online-offer policy) ----
    // The online-offer policy of this window (built from the per-user stored choice; contact refused until accepted).
    mg::ai::OnlineOfferPolicy& onlineOffer() { return *offer_; }
    // The connection flow "Compose with AI" runs (MG-587/589 plug in here); default: not available (contacts nothing).
    void setConnectionFlow(std::unique_ptr<AiConnectionFlow> flow);
    AiConnectionFlow* connectionFlow() const { return flow_.get(); }
    // Round 4 integration: the window's AI connection (provider route, key check, connect dialog) and File > Connect
    // AI...: runs the connection flow outside the start screen (announced fallback on failure).
    StudioAiConnection* aiConnection() const;
    // MG-2576: `entry` says which button started it: File > Connect AI or the settings AI section.
    bool connectAi(mg::ai::ConnectEntry entry = mg::ai::ConnectEntry::FileConnectAi);
    // File > Start screen...: opens (or raises) the start screen.
    StartScreenDialog* openStartScreen();
    StartScreenDialog* startScreen() const;
    // On launch: opens the start screen when no song is open, "don't show again" is not set and this is no smoke run.
    // Returns the dialog or null.
    StartScreenDialog* showStartScreenOnLaunch(bool smoke);
    // MG-603: Help > Guided tour... opens the describe-only tour at step 1 (or raises the open one); the start screen
    // offers it once. The per-user tour state lives in the user settings.
    GuidedTourDialog* openGuidedTour();
    GuidedTourDialog* guidedTour() const;
    bool songOpen() const;
    QStringList recentSongs() const;  // locations, newest first
    // The composing state: Compose workspace current and the keyboard in the song description.
    void enterComposing();
    std::unique_ptr<QSettings> userSettings() const { return settings(); }

    // MG-592: the AI song creation flow ("Compose with AI"): shows the AI composer on its first tab and derives the
    // step from the saved work (no provider contact). The entry point for the start screen (MG-586), menus and palette.
    bool composeWithAi();
    AiSongFlow* aiSongFlow() const;
    bool showComposerTab(const char* id);  // a tab of the AI composer comes to the front, from the Panels tab too

    // ---- MG-596 Studio tab task pages (Create, Edit, Arrange, Review) ----
    StudioPages* studioPages() const { return studioPages_; }
    mg::shell::StudioPage currentPage() const;

    // ---- MG-597 top-level tabs Studio | Panels (Ctrl+Tab or one click) ----
    QTabBar* topTabs() const { return topTabs_; }  // objectName studioPanelsTabs
    PanelsTab* panelsTab() const { return panelsTab_; }
    mg::shell::TopTab topTab() const { return topTab_; }
    // View state only: never changes the song, revision, selection, locks or transport. Leaving the Studio tab hides
    // its docks and remembers them; coming back shows exactly those again.
    bool showTopTab(mg::shell::TopTab t, mg::shell::CommandSource source = mg::shell::CommandSource::Script);
    void toggleTopTab(mg::shell::CommandSource source = mg::shell::CommandSource::Script);
    // A panel is asked for from its page (MainWindow::showPanel, the View menu mirror, buttons): the Studio tab comes to
    // the front and a panel held in the Panels tab goes back into its dock first (owner decision 2026-12-02).
    void panelRequestedFromPage(const QString& dockName);
    // "Show on its page" / "Show here": back into its dock, the Studio tab and the page that shows it.
    void showPanelOnPage(const QString& dockName);
    // MG-598 palette route ("Open panel: ..."): a panel shown by a page opens on that page (its tab in front); a panel
    // anchored only in the Panels tab opens there. False for an id that is not a catalogued panel of this window.
    bool openCataloguePanel(const QString& catalogueId);
    // MG-600 join: the Review page's hub (null in tests that run without it), and showing a dock whose content the hub
    // adopted: the Review page with that view in front (false when the hub does not hold the dock's content).
    ReviewHub* reviewHub() const;
    bool showInReviewHub(const QString& dockName);
    static QString reviewViewFor(const QString& dock, const QString& tab = {});

signals:
    void workspaceChanged(int workspace);
    void topTabChanged(int tab);  // MG-597

private:
    friend class StudioPages;
    MainWindow* w_;
    StudioPages* studioPages_ = nullptr;           // MG-596
    PanelsTab* panelsTab_ = nullptr;               // MG-597
    QTabBar* topTabs_ = nullptr;                   // MG-597
    QStackedWidget* topStack_ = nullptr;           // MG-597: Studio pages | Panels tab
    mg::shell::TopTab topTab_ = mg::shell::TopTab::Studio;
    QStringList studioDocks_;                      // MG-597: docks open in the Studio tab when it was left
    bool syncingTop_ = false;                      // MG-597
    void applyTopTab(mg::shell::TopTab t);         // MG-597: the view change itself (command handler)
    std::unique_ptr<mg::ai::OnlineOfferPolicy> offer_;  // MG-585/586
    std::unique_ptr<AiConnectionFlow> flow_;            // MG-586 seam
    QPointer<StartScreenDialog> start_;                 // MG-586
    QPointer<GuidedTourDialog> tour_;                   // MG-603
    void recordRecentSong();                            // MG-586: on projectOpened
    void addRecentSong(const QString& location);
    void tellSongKept(const QString& folder, const QString& text);  // MG-4349: a new song that is stored but not opened
    QSplitter* central_ = nullptr;
    QWidget* header_ = nullptr;
    QTabBar* tabs_ = nullptr;
    QStackedWidget* pages_ = nullptr;
    std::vector<QWidget*> pageWidgets_;
    std::vector<mg::shell::PresentationModel::ViewId> views_;
    // Shared view state of the hosted editors; declared before the editors so it outlives them.
    mg::tl::SharedSelection selection_;
    mg::tl::SharedPlayhead playhead_;
    SimpleComposePage* composePage_ = nullptr;  // MG-394
    QPointer<AiNewSongWindow> newSong_;          // MG-3660
    QPointer<FactoryAskView> askView_;           // MG-3665
    QPointer<FactoryBatchStrip> batchStrip_;     // MG-4850: the status bar shows a batch whose window is hidden
    DevelopIdeaPanel* developIdea_ = nullptr;   // MG-1075
    GlobalTransportBar* transportBar_ = nullptr;  // MG-396
    ProjectHeaderBar* projectHeader_ = nullptr;   // MG-397
    QPointer<FocusRecovery> focusRecovery_;       // MG-1076
    QPointer<ContextInspectorPanel> inspector_;   // MG-398 (the dock may be destroyed before the shell)
    QPointer<RoleViewsHost> roleViews_;           // MG-481 Roles dock
    AbAuditionController* findingAb_ = nullptr;    // MG-3794
    QPointer<FindingAuditionPanel> findingAudition_;
    QPointer<CompareDock> compare_;                // journey follow-up: Compare dock
    QPointer<AiSongFlow> aiFlow_;                  // MG-592 AI song creation flow
    std::unique_ptr<QSettings> wizardSettings_;    // MG-448 wizard draft settings (alive while a wizard is open)
    std::function<void(const QString& briefText)> planFromBrief_;  // opens the plan editor on a brief
    QPointer<TaskEventStrip> taskStrip_;          // MG-481 MG-470 strip under the arrangement timeline
    NotificationHub* notifications_ = nullptr;    // MG-400
    NotificationBanner* banner_ = nullptr;        // MG-400
    // MG-395
    QToolButton* levelToggle_ = nullptr;
    QPointer<ArrangementTimelineView> editTimeline_;
    VelocityLaneWidget* velocity_ = nullptr;
    ExpressionLaneWidget* expression_ = nullptr;
    mg::roll::TrackLayerModel layers_;  // track manager colours (view preferences), mirrored into the roll editor
    int appliedWorkspace_ = -1, appliedLevel_ = -1;
    void buildShellDocks();
    void consolidateDocks();                     // MG-399
    bool redirectPanel(const QString& oldDock);  // MG-399
    void applyLayout(bool force = false);
    mg::roll::Theme theme_ = mg::roll::Theme::Light;  // MG-403
    std::optional<mg::roll::SystemContrastPairs> systemContrast_;  // MG-1558
    // MG-405
    mg::shell::AuxRegistry aux_;
    std::vector<QPointer<AuxWindow>> auxWins_;
    // MG-404
    QTimer* viewSave_ = nullptr;
    bool viewRestoring_ = false;
    bool viewReady_ = false;  // the project's view was restored (or there was none): from now on changes are saved
    QString viewMessage_;
    // MG-1620: the last view that was refused for its size; the message is shown once for the same view, not on every
    // periodic save. Kept in this window only.
    std::optional<mg::shell::ViewSession> refusedView_;
    // MG-1315: songs warned about for their place (synchronised folder, network share) in this session; never stored.
    void noticeSyncedLocation();
    void showViewNotSaved(const mg::shell::ViewSession& v, const std::string& code);
    void scheduleViewSave();
    // MG-2211: views the person rested on (0.6 s), for View > Go (Alt+Left, Alt+Right). Kept in this window only.
    mg::shell::ViewHistory viewHistory_;
    QTimer* viewRest_ = nullptr;
    mg::shell::ViewPlace shownPlace() const;
    void noteViewChange();
    void restartViewHistory();
    void stepView(bool back);
    // MG-4519: a roll's new active track becomes the shared selection's active track (selected tracks kept when it is
    // among them, else it alone); the Tracks panel's row follows. 0 or the active track again changes nothing.
    void followRollTrack(mg::StableId id);
    void showPlace(int track, mg::Tick tick, int pitch);  // MG-3113: a finding's bar in the roll; Alt+Left returns
    void showAllTracks();  // MG-1562
    QString legacyViewKey() const;
    QPointer<TrackManagerPanel> trackManager_;        // MG-403
    // MG-402
    QSplitter* editSplitter_ = nullptr;
    QTimer* splitterSave_ = nullptr;
    QTimer* fitTimer_ = nullptr;
    mg::shell::FoldState fold_;
    std::array<int, 3> foldExtent_{};  // last known extent of each area (for the automatic unfold check)
    std::array<bool, 3> pinned_{};     // areas the musician brought back after an automatic fold
    bool eventFilter(QObject* watched, QEvent* event) override;
    std::vector<QDockWidget*> openDocksIn(mg::shell::PanelArea a) const;
    int areaExtent(mg::shell::PanelArea a) const;
    void foldArea(mg::shell::PanelArea a, mg::shell::FoldMode mode);
    void unfoldArea(mg::shell::PanelArea a);
    void saveFoldState();
    void loadFoldState();
    void refreshFoldActions();
    void applyEditSplitter();
    void defaultEditSplitter();
    void fitToWindow();
    // Edit
    QTabWidget* editViews_ = nullptr;
    bool singleRollInFront_ = false;  // MG-4986: the roll tab shown last is the single-track roll
    QPointer<LayeredRollWidget> roll_;
    QPointer<PianoKeyboardWidget> keys_;
    std::unique_ptr<TransportAuditionOutput> audition_;
    std::unique_ptr<LayeredRollEditor> rollEditor_;
    // Arrange
    QPointer<ArrangementTimelineView> arrangeTimeline_;
    // Analyze / History
    QLabel* analyzeSummary_ = nullptr;
    QLabel* historyRevision_ = nullptr;
    QListWidget* historyList_ = nullptr;
    QPushButton* historyUndo_ = nullptr;
    QPushButton* historyRedo_ = nullptr;
    bool syncingTabs_ = false;
    bool restored_ = false;  // the saved workspace was applied; from then on every switch is saved

    std::unique_ptr<QSettings> settings() const;
    void buildHeader();
    void buildPages();
    QWidget* buildCreatePage();   // MG-596
    QWidget* buildReviewPage();   // MG-596
    void buildReviewHub();        // MG-596 x MG-600
    QPointer<ReviewHub> reviewHub_;
    QVBoxLayout* reviewLayout_ = nullptr;
    void refreshCreateCard();     // MG-596: connection words on the Create card
    QString openFactoryAsk(const mg::ai::BatchRequest& request);  // MG-3665: "" or the reason
    QLabel* createAiWords_ = nullptr;
    int lastPage_ = -1;           // MG-596: page shown last (pageChanged)
    QWidget* buildEditPage(QWidget* legacyEditors);
    QWidget* buildArrangePage();
    QWidget* buildAnalyzePage();
    QWidget* buildHistoryPage();
    void registerCommands();
    void onViewState();
    void onSongPublished();
    void refreshAnalyze();
    void refreshHistory();
};

}  // namespace mg::gui
