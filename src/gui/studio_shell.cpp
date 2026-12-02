#include "studio_shell.h"
#include "ai_connection.h"
#include "consentdialog.h"
#include "ai_connection_flow.h"
#include "online_offer_store.h"
#include "guided_tour.h"
#include "panel_help.h"
#include "start_screen.h"
#include "midigenesis/shell/start_screen.h"
#include <QPlainTextEdit>
#include "role_views_host.h"
#include "task_event_strip.h"
#include "aux_window.h"
#include "project_header_bar.h"
#include "context_inspector.h"
#include "notification_area.h"
#include "offline_fallback_panel.h"
#include "cost_token_panel.h"
#include "accessible_alerts.h"
#include "ai_connection_wiring.h"

#include "ai_song_flow.h"
#include "composer_session.h"
#include <QDir>
#include "approval_inbox_panel.h"
#include "compare_dock.h"
#include "quick_start_wizard.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "brief_panel.h"
#include "composer_tabs.h"
#include "inline_correction_panel.h"
#include "next_action_card.h"
#include "plan_card_panel.h"
#include "plan_editor_panel.h"
#include "prompt_history_panel.h"
#include "proposal_detail_panel.h"
#include "region_instruction_panel.h"
#include "run_policy_panel.h"
#include "session_controls_bar.h"
#include "template_panel.h"
#include "variant_generation_panel.h"
#include "document.h"
#include "midigenesis/workspace/service.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QSettings>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>

#include <QDockWidget>
#include <QEvent>
#include <QScrollArea>
#include <QTimer>
#include <QToolButton>
#include "keymap.h"
#include <algorithm>

#include "accessible_naming.h"
#include "editors.h"
#include "energy_curve_panel.h"
#include "global_transport_bar.h"
#include "midigenesis/shell/transport_bar.h"
#include "expression_lane.h"
#include "harmony_lane_panel.h"
#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/consolidation.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include <QCryptographicHash>
#include <QFileInfo>
#include "motif_lane_panel.h"
#include "section_edit_panel.h"
#include "track_manager_panel.h"
#include "velocity_lane.h"
#include "mainwindow.h"
#include "midigenesis/shell/switcher.h"
#include "pianoroll_edit.h"
#include "pianoroll_keyboard.h"
#include "pianoroll_raster.h"
#include "roll_audition_bridge.h"
#include "simple_compose_page.h"
#include "timeline_view.h"

namespace mg::gui {

using shell::CommandSource;
using shell::Workspace;

namespace {
QString wsLabel(Workspace w) { return QString::fromUtf8(shell::workspaceLabel(w).data(), int(shell::workspaceLabel(w).size())); }
QString wsAction(Workspace w) { return QString::fromStdString(shell::workspaceActionId(w)); }
QMenu* menuTitled(QMainWindow* w, const QString& title) {
    for (QAction* a : w->menuBar()->actions())
        if (a->menu() && a->menu()->title().remove(QLatin1Char('&')) == title) return a->menu();
    return nullptr;
}
// Named menu command of the shell (scripts/ux_gui_inventory.py reads the literal name argument).
QAction* shellAction(QMenu* menu, const char* name, const QString& text) {
    QAction* a = menu->addAction(text);
    a->setObjectName(QString::fromLatin1(name));
    return a;
}
// Named dock of the shell (scripts/ux_gui_inventory.py reads the literal name argument).
QDockWidget* shellDock(QMainWindow* w, QWidget* content, const QString& title, const char* name, Qt::DockWidgetArea area) {
    auto* d = new QDockWidget(title, w);
    d->setObjectName(QString::fromLatin1(name));
    // MG-402 (as MG-534 for the classic docks): the panel sits in a frameless scroll area, so a wide or tall panel
    // scrolls inside its dock instead of forcing the window past 1280x720; it never shrinks below its minimum size.
    auto* scroll = new PanelScrollArea(d);  // MG-599: a QScrollArea with a strip for the panel's help line
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setFocusPolicy(Qt::NoFocus);
    scroll->setWidget(content);
    d->setWidget(scroll);
    d->setAccessibleName(title);
    w->addDockWidget(area, d);
    return d;
}
CommandSource triggerSource() {
    return qobject_cast<QMenu*>(QApplication::activePopupWidget()) ? CommandSource::Menu : CommandSource::Shortcut;
}
}  // namespace

StudioShell::StudioShell(MainWindow* window) : QObject(window), w_(window) {
    // MG-585/586: the online-offer policy starts from the per-user stored choice (contact refused until accepted).
    offer_ = std::make_unique<mg::ai::OnlineOfferPolicy>(loadOfferChoice(*settings()));
    flow_ = makeUnavailableConnectionFlow();
    QWidget* legacy = w_->takeCentralWidget();  // the classic timeline + single-track roll split (kept, hosted in Edit)
    central_ = new QSplitter(Qt::Vertical, w_);
    central_->setObjectName(QStringLiteral("studioShell"));
    central_->setChildrenCollapsible(false);
    central_->setHandleWidth(1);
    buildHeader();
    pages_ = new QStackedWidget(central_);
    pages_->setObjectName(QStringLiteral("workspacePages"));
    pages_->setAccessibleName(tr("Workspace"));
    pageWidgets_.resize(shell::kWorkspaces.size(), nullptr);
    composePage_ = new SimpleComposePage(w_, pages_);  // MG-394: AI-first first-song flow
    pageWidgets_[0] = composePage_;
    pageWidgets_[1] = buildEditPage(legacy);
    pageWidgets_[2] = buildArrangePage();
    pageWidgets_[3] = buildAnalyzePage();
    pageWidgets_[4] = buildHistoryPage();
    for (std::size_t i = 0; i < pageWidgets_.size(); ++i) {
        pageWidgets_[i]->setAccessibleName(tr("%1 workspace").arg(wsLabel(shell::kWorkspaces[i])));
        pages_->addWidget(pageWidgets_[i]);
    }
    central_->addWidget(header_);
    central_->addWidget(pages_);
    central_->setStretchFactor(1, 1);
    w_->setCentralWidget(central_);
    buildShellDocks();  // MG-395
    consolidateDocks();  // MG-399
    installAiConnectionStatus(w_, w_->opt_.settingsFile);  // MG-590: persistent AI connection status with Retry
    // Round 4 integration: the real AI connection behind Compose with AI (MG-586 flow: online offer first, loopback model
    // offer, Connect Claude), the provider route of the AI song flow and the AI actions, and the MG-587 key check.
    if (StudioAiConnection* ai = installStudioAiConnection(w_, offer_.get(), w_->opt_.settingsFile, w_->opt_.credentialStore,
                                                            [w = w_](const qt::ConsentRequest& r) {
                                                                if (w->consentPrompter_) return w->consentPrompter_(r);
                                                                ConsentDialog dlg(r, w);
                                                                dlg.exec();
                                                                return dlg.chosenScope();
                                                            }))
        setConnectionFlow(makeStudioConnectionFlow(ai));
    // MG-402: automatic folding follows the window size (debounced: one check after a resize settles).
    fitTimer_ = new QTimer(this);
    fitTimer_->setSingleShot(true);
    fitTimer_->setInterval(60);
    connect(fitTimer_, &QTimer::timeout, this, [this] { fitToWindow(); });
    w_->installEventFilter(this);
    // MG-404: the song's view is stored about a second after the last view change (never per mouse event).
    viewSave_ = new QTimer(this);
    viewSave_->setSingleShot(true);
    viewSave_->setInterval(1000);
    connect(viewSave_, &QTimer::timeout, this, [this] { (void)saveViewSession(); });
    connect(w_->document(), &StudioDocument::projectOpened, this, [this] {
        recordRecentSong();  // MG-586: the start screen's recent songs
        viewReady_ = false;
        if (restored_) (void)restoreViewSession();  // later opens; the first one runs after restoreState()
    });
    if (roll_) connect(roll_, &LayeredRollWidget::viewportChanged, this, [this] { scheduleViewSave(); });
    if (auto* insp = w_->findChild<QDockWidget*>(QStringLiteral("dockInspector")))
        connect(insp, &QDockWidget::visibilityChanged, this, [this] { scheduleViewSave(); });

    // One view per workspace page on the shared model: every page reads every published revision (MG-392).
    auto& model = w_->presentation()->model();
    for (Workspace ws : shell::kWorkspaces) views_.push_back(model.attachView(ws, std::string(shell::workspaceId(ws)) + "Page"));
    registerCommands();
    connect(w_->presentation(), &ShellPresentation::songPublished, this, [this] { onSongPublished(); });
    connect(w_->presentation(), &ShellPresentation::viewStateChanged, this, [this] { onViewState(); });
    onSongPublished();
    onViewState();
}

StudioShell::~StudioShell() {
    // Round 4 integration: the AI connection's cached chain holds a consent gate registered on the window's consent
    // store; drop it (and the connection flow's dialogs) while that store still exists.
    flow_.reset();
    delete findStudioAiConnection(w_);
    // MG-405: auxiliary windows are views of this song; they close with the main window (placement saved).
    const auto wins = auxWins_;
    auxWins_.clear();
    for (const auto& a : wins)
        if (a) {
            disconnect(a.data(), nullptr, this, nullptr);
            a->close();
            delete a.data();
        }
    // Detach the hosted views from the shared selection/playhead and the audition output before they go away.
    for (ArrangementTimelineView* tl : {arrangeTimeline_.data(), editTimeline_.data()}) {
        if (!tl) continue;
        tl->setSelectionModel(nullptr);
        tl->setPlayhead(nullptr);
        tl->setLayerModel(nullptr);
    }
    if (keys_) keys_->setAuditionOutput(nullptr);
    if (inspector_) inspector_->detachSelection();  // MG-398: the dock may outlive the shell's shared selection
    if (velocity_) velocity_->setAuditionOutput(nullptr);
    rollEditor_.reset();
    if (w_ && w_->presentation())
        for (auto id : views_) w_->presentation()->model().detachView(id);
}

std::unique_ptr<QSettings> StudioShell::settings() const {
    const QString f = w_->opt_.settingsFile;
    return std::unique_ptr<QSettings>(f.isEmpty() ? new QSettings() : new QSettings(f, QSettings::IniFormat));
}

void StudioShell::buildHeader() {
    header_ = new QWidget(central_);
    header_->setObjectName(QStringLiteral("shellHeader"));
    header_->setAccessibleName(tr("Studio header"));
    auto* column = new QVBoxLayout(header_);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    // MG-397: song, branch, revision, save state, drafts and providers above the workspace tabs.
    projectHeader_ = new ProjectHeaderBar(w_, header_);
    column->addWidget(projectHeader_);
    // MG-400: nonmodal notifications - the banner under the project header shows the most severe unresolved notice.
    notifications_ = new NotificationHub(w_);
    banner_ = new NotificationBanner(notifications_, header_);
    column->addWidget(banner_);
    auto* rowHost = new QWidget(header_);
    column->addWidget(rowHost);
    auto* row = new QHBoxLayout(rowHost);
    row->setContentsMargins(6, 4, 6, 0);
    tabs_ = new QTabBar(header_);
    tabs_->setObjectName(QStringLiteral("workspaceTabs"));
    tabs_->setAccessibleName(tr("Workspaces"));
    tabs_->setExpanding(false);
    tabs_->setDrawBase(true);
    for (Workspace ws : shell::kWorkspaces) {
        const int i = tabs_->addTab(wsLabel(ws));
        tabs_->setTabData(i, QString::fromUtf8(shell::workspaceId(ws).data()));
        tabs_->setTabToolTip(i, tr("%1 workspace (Ctrl+%2)").arg(wsLabel(ws)).arg(shell::workspaceDigit(ws)));
        tabs_->setAccessibleTabName(i, tr("%1 workspace").arg(wsLabel(ws)));
    }
    connect(tabs_, &QTabBar::currentChanged, this, [this](int i) {
        if (syncingTabs_ || i < 0) return;
        switchTo(shell::kWorkspaces[static_cast<std::size_t>(i)], CommandSource::Button);
    });
    row->addWidget(tabs_);
    row->addStretch(1);
    // MG-396: the one transport bar of every workspace (outside the pages, so view changes never touch it). MG-402: on
    // its own row under the tabs, so the header fits a 1280x720 window with panels open.
    transportBar_ = new GlobalTransportBar(w_, header_);
    connect(transportBar_, &GlobalTransportBar::playheadMoved, this, [this](qint64 tick) { (void)playhead_.setTick(static_cast<Tick>(tick)); });
    auto* transportHost = new QWidget(header_);
    transportHost->setObjectName(QStringLiteral("transportRow"));
    auto* transportRow = new QHBoxLayout(transportHost);
    transportRow->setContentsMargins(6, 2, 6, 2);
    transportRow->addWidget(transportBar_, 1);
    column->addWidget(transportHost);
    // MG-395: presentation level (Simple / Professional); changes panels only.
    levelToggle_ = new QToolButton(header_);
    levelToggle_->setObjectName(QStringLiteral("levelToggle"));
    levelToggle_->setText(tr("Professional"));
    levelToggle_->setAccessibleName(tr("Professional level"));
    levelToggle_->setToolTip(tr("Show the professional panels (Ctrl+Shift+L); the song stays as it is"));
    levelToggle_->setCheckable(true);
    levelToggle_->setFocusPolicy(Qt::TabFocus);
    connect(levelToggle_, &QToolButton::clicked, this, [this] {
        (void)w_->presentation()->dispatch(QStringLiteral("actionToggleLevel"), CommandSource::Button);
    });
    row->addWidget(levelToggle_);
}

QWidget* StudioShell::buildEditPage(QWidget* legacyEditors) {
    auto* page = new QWidget(pages_);
    page->setObjectName(QStringLiteral("editPage"));
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    editViews_ = new QTabWidget(page);
    editViews_->setObjectName(QStringLiteral("editViews"));
    editViews_->setAccessibleName(tr("Editors"));
    // Layered roll (MG-407..MG-425) with its piano keyboard; one view over the document, edits as one undo step each.
    auto* layered = new QWidget(editViews_);
    layered->setObjectName(QStringLiteral("layeredRollArea"));
    auto* col = new QVBoxLayout(layered);
    col->setContentsMargins(0, 0, 0, 0);
    col->setSpacing(0);
    // MG-402: strip, roll and lanes share one vertical splitter; the roll is never collapsible.
    editSplitter_ = new QSplitter(Qt::Vertical, layered);
    editSplitter_->setObjectName(QStringLiteral("editSplitter"));
    editSplitter_->setAccessibleName(tr("Editor parts"));
    editSplitter_->setChildrenCollapsible(true);
    col->addWidget(editSplitter_, 1);
    // MG-395 (Professional level): the arrangement timeline above the roll, a second read-only view over the document
    // sharing the selection and playhead with the Arrange workspace.
    editTimeline_ = new ArrangementTimelineView(w_->document(), editSplitter_);
    editTimeline_->setObjectName(QStringLiteral("editTimeline"));
    editTimeline_->setSelectionModel(&selection_);
    editTimeline_->setPlayhead(&playhead_);
    editTimeline_->hide();
    editSplitter_->addWidget(editTimeline_);
    auto* rollHost = new QWidget(editSplitter_);
    rollHost->setObjectName(QStringLiteral("rollRow"));
    auto* rollRow = new QHBoxLayout(rollHost);
    rollRow->setContentsMargins(0, 0, 0, 0);
    rollRow->setSpacing(0);
    roll_ = new LayeredRollWidget(rollHost);
    roll_->setAccessibleName(tr("Layered piano roll"));
    keys_ = new PianoKeyboardWidget(rollHost);
    keys_->attachRoll(roll_);
    audition_ = std::make_unique<TransportAuditionOutput>(w_->keyAuditioner());
    keys_->setAuditionOutput(audition_.get());
    rollRow->addWidget(keys_);
    rollRow->addWidget(roll_, 1);
    editSplitter_->addWidget(rollHost);
    // MG-395 (Professional level): velocity and controller/expression lanes under the roll (MG-423/MG-424); they edit
    // through the roll's edit path (one undo step per gesture).
    velocity_ = new VelocityLaneWidget(editSplitter_);
    velocity_->attachRoll(roll_);
    velocity_->setAuditionOutput(audition_.get());
    velocity_->hide();
    editSplitter_->addWidget(velocity_);
    expression_ = new ExpressionLaneWidget(editSplitter_);
    expression_->attachRoll(roll_);
    expression_->hide();
    editSplitter_->addWidget(expression_);
    editSplitter_->setCollapsible(editSplitterRollIndex(), false);
    editSplitter_->setStretchFactor(editSplitterRollIndex(), 1);
    defaultEditSplitter();
    splitterSave_ = new QTimer(this);
    splitterSave_->setSingleShot(true);
    splitterSave_->setInterval(400);  // one settings write after a drag, never one per mouse move
    connect(splitterSave_, &QTimer::timeout, this, [this] { saveEditSplitter(); });
    connect(editSplitter_, &QSplitter::splitterMoved, this, [this] { splitterSave_->start(); });
    rollEditor_ = std::make_unique<LayeredRollEditor>(w_->document(), roll_);
    rollEditor_->setSharedSelection(&selection_);
    auto ensureActive = [this] {
        const auto& tracks = w_->document()->comp().tracks;
        if (rollEditor_ && rollEditor_->layers().active() == 0 && !tracks.empty()) (void)rollEditor_->setActiveTrack(tracks.front().id);
    };
    connect(w_->document(), &StudioDocument::changed, this, ensureActive);
    ensureActive();
    connect(w_->trackPanel(), &TrackPanel::trackActivated, this, [this](StableId id) {
        if (rollEditor_) (void)rollEditor_->setActiveTrack(id);
    });
    editViews_->addTab(layered, tr("Layered roll"));
    if (legacyEditors) {
        legacyEditors->setParent(editViews_);
        editViews_->addTab(legacyEditors, tr("Single-track roll"));
    }
    lay->addWidget(editViews_);
    return page;
}

QWidget* StudioShell::buildArrangePage() {
    auto* page = new QWidget(pages_);
    page->setObjectName(QStringLiteral("arrangePage"));
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    arrangeTimeline_ = new ArrangementTimelineView(w_->document(), page);
    arrangeTimeline_->setSelectionModel(&selection_);
    arrangeTimeline_->setPlayhead(&playhead_);
    connect(arrangeTimeline_, &ArrangementTimelineView::trackActivated, this, [this](quint64 id) {
        if (rollEditor_) (void)rollEditor_->setActiveTrack(static_cast<StableId>(id));
    });
    connect(editTimeline_, &ArrangementTimelineView::trackActivated, this, [this](quint64 id) {
        if (rollEditor_) (void)rollEditor_->setActiveTrack(static_cast<StableId>(id));
    });
    lay->addWidget(arrangeTimeline_, 1);
    // MG-481: the MG-470 task event strip under the arrangement timeline, on its bar axis and shared selection.
    taskStrip_ = new TaskEventStrip(w_->document(), arrangeTimeline_, &selection_, page);
    lay->addWidget(taskStrip_);
    connect(w_->document(), &StudioDocument::projectOpened, taskStrip_, [this] {
        if (taskStrip_) taskStrip_->refresh();
    });
    return page;
}

QWidget* StudioShell::buildAnalyzePage() {
    auto* page = new QWidget(pages_);
    page->setObjectName(QStringLiteral("analyzePage"));
    auto* lay = new QVBoxLayout(page);
    analyzeSummary_ = new QLabel(page);
    analyzeSummary_->setObjectName(QStringLiteral("analyzeSummary"));
    analyzeSummary_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    analyzeSummary_->setWordWrap(true);
    lay->addWidget(analyzeSummary_);
    auto* note = new QLabel(tr("Symbolic metrics are estimates computed from the notes; they are not a judgement of taste "
                               "and no listening was done. Open the Quality and Evaluation panels for details."), page);
    note->setWordWrap(true);
    lay->addWidget(note);
    auto* row = new QHBoxLayout;
    auto* q = new QPushButton(tr("Show quality"), page);
    q->setObjectName(QStringLiteral("analyzeShowQuality"));
    connect(q, &QPushButton::clicked, this, [this] { w_->showPanel(QStringLiteral("dockQuality")); });
    auto* e = new QPushButton(tr("Show evaluation"), page);
    e->setObjectName(QStringLiteral("analyzeShowEvaluation"));
    connect(e, &QPushButton::clicked, this, [this] { w_->showPanel(QStringLiteral("dockEvaluation")); });
    row->addWidget(q);
    row->addWidget(e);
    row->addStretch(1);
    lay->addLayout(row);
    lay->addStretch(1);
    exposeLabelTextTree(page);
    return page;
}

QWidget* StudioShell::buildHistoryPage() {
    auto* page = new QWidget(pages_);
    page->setObjectName(QStringLiteral("historyPage"));
    auto* lay = new QVBoxLayout(page);
    historyRevision_ = new QLabel(page);
    historyRevision_->setObjectName(QStringLiteral("historyRevision"));
    historyRevision_->setWordWrap(true);
    historyRevision_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    lay->addWidget(historyRevision_);
    auto* row = new QHBoxLayout;
    historyUndo_ = new QPushButton(tr("Undo"), page);
    historyUndo_->setObjectName(QStringLiteral("historyUndo"));
    historyUndo_->setAccessibleName(tr("Undo last change"));
    connect(historyUndo_, &QPushButton::clicked, this, [this] { w_->presentation()->dispatch(QStringLiteral("actionUndo"), CommandSource::Button); });
    historyRedo_ = new QPushButton(tr("Redo"), page);
    historyRedo_->setObjectName(QStringLiteral("historyRedo"));
    historyRedo_->setAccessibleName(tr("Redo change"));
    connect(historyRedo_, &QPushButton::clicked, this, [this] { w_->presentation()->dispatch(QStringLiteral("actionRedo"), CommandSource::Button); });
    row->addWidget(historyUndo_);
    row->addWidget(historyRedo_);
    row->addStretch(1);
    lay->addLayout(row);
    auto* caption = new QLabel(tr("Revisions shown in this session (newest first)"), page);
    lay->addWidget(caption);
    historyList_ = new QListWidget(page);
    historyList_->setObjectName(QStringLiteral("historyList"));
    historyList_->setAccessibleName(tr("Revisions this session"));
    lay->addWidget(historyList_, 1);
    exposeLabelTextTree(page);
    return page;
}

void StudioShell::buildShellDocks() {
    // MG-395: the merged arrangement panels (MG-437..MG-441) docked in the Studio 2.0 shell only; hidden until a layout
    // shows them. Views over the document; every change is one document step (one undo step).
    layers_.reconcile(w_->document()->comp());
    auto* manager = new TrackManagerPanel(w_->document(), &layers_, w_);
    trackManager_ = manager;
    connect(manager, &TrackManagerPanel::layersChanged, this, [this] {
        if (rollEditor_) rollEditor_->setLayers(layers_);
        applyTheme(theme_);  // MG-403: custom track colours reach the roll palette too
        scheduleViewSave();  // MG-404: track visibility is part of the song's view
        for (ArrangementTimelineView* tl : {arrangeTimeline_.data(), editTimeline_.data()})
            if (tl) tl->update();
    });
    for (ArrangementTimelineView* tl : {arrangeTimeline_.data(), editTimeline_.data()})
        if (tl) tl->setLayerModel(&layers_);
    auto* tracks = w_->findChild<QDockWidget*>(QStringLiteral("dockTracks"));
    auto* chords = w_->findChild<QDockWidget*>(QStringLiteral("dockChords"));
    auto* quality = w_->findChild<QDockWidget*>(QStringLiteral("dockQuality"));
    QDockWidget* d = shellDock(w_, manager, tr("Track manager"), "dockTrackManager", Qt::LeftDockWidgetArea);
    if (tracks) w_->splitDockWidget(tracks, d, Qt::Vertical);
    d = shellDock(w_, new SectionEditPanel(w_->document(), w_), tr("Section inspector"), "dockSectionEdit", Qt::RightDockWidgetArea);
    if (chords) w_->splitDockWidget(chords, d, Qt::Vertical);
    for (QDockWidget* b : {shellDock(w_, new HarmonyLanePanel(w_->document(), w_), tr("Harmony lane"), "dockHarmonyLane", Qt::BottomDockWidgetArea),
                           shellDock(w_, new MotifLanePanel(w_->document(), w_), tr("Motif lane"), "dockMotifLane", Qt::BottomDockWidgetArea),
                           shellDock(w_, new EnergyCurvePanel(w_->document(), w_), tr("Energy curve"), "dockEnergyCurve", Qt::BottomDockWidgetArea)})
        if (quality) w_->tabifyDockWidget(quality, b);
    // MG-398: the context inspector over the window's single shared selection (edits through the document).
    inspector_ = new ContextInspectorPanel(w_->document(), &selection_, w_);
    d = shellDock(w_, inspector_, tr("Inspector"), "dockInspector", Qt::RightDockWidgetArea);
    if (chords) w_->tabifyDockWidget(chords, d);
    // MG-400: notification history, details and actual job counts, tabbed with the Jobs panel.
    d = shellDock(w_, new NotificationsPanel(notifications_, w_, w_), tr("Notifications"), "dockNotifications", Qt::BottomDockWidgetArea);
    if (auto* jobs = w_->findChild<QDockWidget*>(QStringLiteral("dockJobs"))) w_->tabifyDockWidget(jobs, d);
    // MG-481: the Roles dock (role views of the open song workspace), opened from View > Roles.
    roleViews_ = new RoleViewsHost(w_->document(), w_->providerProfiles(), w_);
    d = shellDock(w_, roleViews_, tr("Roles"), "dockRoles", Qt::RightDockWidgetArea);
    if (chords) w_->tabifyDockWidget(chords, d);
    for (const char* name : {"dockTrackManager", "dockSectionEdit", "dockHarmonyLane", "dockMotifLane", "dockEnergyCurve", "dockInspector",
                             "dockNotifications", "dockRoles"})
        if (auto* x = w_->findChild<QDockWidget*>(QString::fromLatin1(name))) x->hide();
}

void StudioShell::consolidateDocks() {
    // MG-399: one AI providers dock (Models setup + Provider studio) and one AI composer dock (Composer session +
    // workbench) holding the existing widgets; the old docks keep a placeholder and are never shown in this shell.
    auto* providers = new QTabWidget(w_);
    providers->setObjectName(QStringLiteral("providersTabs"));
    providers->setAccessibleName(tr("AI providers"));
    auto* composer = new QTabWidget(w_);
    composer->setObjectName(QStringLiteral("composerTabs"));
    composer->setAccessibleName(tr("AI composer"));
    for (const auto& panel : shell::mergedPanels()) {
        QTabWidget* tabs = panel.dock == "dockProviders" ? providers : composer;
        const QString panelLabel = QString::fromUtf8(panel.label.data(), int(panel.label.size()));
        for (const auto& tab : panel.tabs) {
            for (const auto& c : shell::consolidatedDocks()) {
                if (c.mergedDock != panel.dock || c.tab != tab.id) continue;
                auto* old = w_->findChild<QDockWidget*>(QString::fromUtf8(c.oldDock.data(), int(c.oldDock.size())));
                if (!old || !old->widget()) continue;
                QWidget* content = old->widget();
                const QString tabLabel = QString::fromUtf8(tab.label.data(), int(tab.label.size()));
                auto* placeholder = new QLabel(tr("Moved to %1 > %2").arg(panelLabel, tabLabel), old);
                placeholder->setAccessibleDescription(placeholder->text());
                old->setWidget(placeholder);
                content->setProperty("mgTab", QString::fromUtf8(tab.id.data(), int(tab.id.size())));
                tabs->addTab(content, tabLabel);
                old->hide();
            }
        }
    }
    // MG-465: the composer panels of MG-447..MG-463 as AI composer tabs (catalogue order of
    // midigenesis/shell/composer_access.h). Panels that take a song workspace are created when their tab is shown with
    // a workspace open (WorkspacePanelHost); session panels follow the latest open song session.
    {
        auto workspace = [this]() -> ws::WorkspaceService* { return w_->document() ? w_->document()->workspaceService() : nullptr; };
        auto* provider = new ComposerServicesProvider(workspace, composer);
        auto addTab = [composer](QWidget* page, const char* id, const QString& label) {
            page->setProperty("mgTab", QString::fromLatin1(id));
            composer->addTab(page, label);
        };
        auto host = [provider, composer](const QString& what, WorkspacePanelHost::Factory f) {
            return new WorkspacePanelHost(what, std::move(f), provider, composer);
        };
        // MG-592: the AI song creation flow's step tab comes first among the composer tabs; it guides through the
        // existing panels below (Brief, Plan card, Plan editor, Session, Approvals) and owns no musical state.
        ComposerSessionService* composerService = w_->composerSession() ? w_->composerSession()->service() : nullptr;
        auto* flow = new AiSongFlow(w_->document(), composerService, w_);
        flow->setObjectName(QStringLiteral("aiSongFlow"));
        aiFlow_ = flow;
        auto* flowPanel = new AiSongFlowPanel(flow, composer);
        addTab(flowPanel, "ai_song", tr("Compose with AI"));
        auto* brief = new BriefPanel(w_->document(), composer);
        addTab(brief, "brief", tr("Brief"));
        addTab(new TemplatePanel(brief, composer), "templates", tr("Templates"));
        addTab(new PromptHistoryPanel(w_->document(), brief, composer), "history", tr("History"));
        auto* planCard = new PlanCardPanel(w_->document(), brief, composer);
        addTab(planCard, "plan_card", tr("Plan card"));
        // MG-466 follow-up: a new plan editor starts from the brief written in the Brief tab (MG-447 -> MG-452 field
        // mapping; the brief stays the saved source and the plan is not stored until the person saves it).
        auto* planHost = host(tr("the plan editor"), [brief](ComposerServices& s, QWidget* p) -> QWidget* {
            auto* editor = new PlanEditorPanel(s.song, &s.sessions, p);
            const composer::SongBrief b = brief->brief();
            if (!composer::briefIsEmpty(b)) editor->openDraft(composer::planDraftFromBrief(b), tr("the brief"));
            return editor;
        });
        addTab(planHost, "plan_editor", tr("Plan editor"));
        auto openInPlanEditor = [composer, planHost](const orch::PlanDraft& d, const QString& source) {
            auto* editor = qobject_cast<PlanEditorPanel*>(planHost->ensurePanel());
            if (!editor) return;
            editor->openDraft(d, source);
            composer->setCurrentWidget(planHost);
        };
        // "Plan song" in the Brief tab (the brief is stored before the ticket is issued) and "Edit plan" on the plan
        // card (MG-451) both open the plan editor on that plan.
        connect(brief, &BriefPanel::planRequested, this, [openInPlanEditor](const composer::BriefTicket& t) {
            auto b = composer::parseBrief(t.text);
            if (b.ok()) openInPlanEditor(composer::planDraftFromBrief(b.value()), tr("the brief"));
        });
        connect(planCard, &PlanCardPanel::editPlanRequested, this,
                [openInPlanEditor](const orch::PlanDraft& d) { openInPlanEditor(d, tr("the plan card")); });
        // MG-448 follow-up: "Start planning now" in the New song wizard opens the plan editor on the new song's brief.
        planFromBrief_ = [openInPlanEditor](const QString& text) {
            auto b = composer::parseBrief(text.toStdString());
            if (b.ok()) openInPlanEditor(composer::planDraftFromBrief(b.value()), tr("the new song's brief"));
        };
        // MG-592 wiring: the flow reads the Brief tab, plans through the studio's AI connection (Round 4 integration of
        // MG-587..MG-590), adopts through the composer services' session service and reviews
        // the plan editor's form. A stored proposal is shown in the plan card and opened in the plan editor.
        flow->setBriefSource([brief] { return brief->brief(); });
        flow->setProviderSource([w = w_]() -> AiSongFlow::Connection {
            // Round 4 integration: the studio's connection (the configured Claude or local profile through the MG-482
            // chain with consent, budget and audit, gated by the MG-585 online offer), not the composer session default.
            if (StudioAiConnection* c = findStudioAiConnection(w)) return c->songConnection();
            return AiSongFlow::Connection{nullptr, QObject::tr("no AI connection is set up"), {}};
        });
        flow->setSessionsSource([provider]() -> orch::SessionService* {
            auto* s = provider->services();
            return s ? &s->sessions : nullptr;
        });
        flow->setReviewSource([planHost, flow]() -> std::optional<orch::PlanDraft> {
            auto* editor = qobject_cast<PlanEditorPanel*>(planHost->panel());
            if (!editor || !editor->currentPlanId().isEmpty()) return std::nullopt;  // an unrelated stored plan is open
            if (!flow->proposal()) return std::nullopt;
            return editor->draft();
        });
        auto selectTab = [composer](const char* id) {
            for (int i = 0; i < composer->count(); ++i)
                if (composer->widget(i)->property("mgTab").toString() == QLatin1String(id)) composer->setCurrentIndex(i);
        };
        connect(flow, &AiSongFlow::planReady, this,
                [planCard, openInPlanEditor, selectTab](const orch::PlanDraft& d, const QString& mglText, const QString& source) {
                    (void)planCard->showProposedPlan(mglText, source);
                    openInPlanEditor(d, tr("the AI plan"));
                    selectTab("plan_card");
                });
        connect(flow, &AiSongFlow::stepChanged, this, [selectTab](composer::AiFlowStep s) {
            if (s == composer::AiFlowStep::Brief) selectTab("brief");
            else if (s == composer::AiFlowStep::Approve) selectTab("session");
        });
        connect(flow, &AiSongFlow::fallbackRequired, this, [this, selectTab](const QString& reason) {
            selectTab("ai_song");  // the step tab's status line is the visible announcement
            if (auto* alerts = w_->alertCenter())
                alerts->post(AlertKind::Provider, AlertLevel::Assertive, tr("AI planning is not available: %1. Continue offline is offered.").arg(reason));
        });
        addTab(host(tr("region instructions"), [](ComposerServices& s, QWidget* p) -> QWidget* { return new RegionInstructionPanel(s.song, QStringLiteral("main"), p); }),
               "regions", tr("Regions"));
        addTab(host(tr("the approval inbox"),
                    [this](ComposerServices& s, QWidget* p) -> QWidget* {
                        auto* inbox = new ApprovalInboxPanel(s.song, s.sessions, p);
                        // F6: an approval commits through the workspace service; the studio shows the new version at once.
                        connect(inbox, &ApprovalInboxPanel::decided, this, [this](bool) { followStoredSong(); });
                        return inbox;
                    }),
               "approvals", tr("Approvals"));
        addTab(host(tr("proposal details"), [](ComposerServices& s, QWidget* p) -> QWidget* { return new ProposalDetailPanel(s.song, p); }),
               "proposal", tr("Proposal"));
        addTab(host(tr("inline corrections"), [](ComposerServices& s, QWidget* p) -> QWidget* { return new InlineCorrectionPanel(s.song, p); }),
               "correction", tr("Correction"));
        addTab(host(tr("variant generation"),
                    [](ComposerServices& s, QWidget* p) -> QWidget* {
                        auto* v = new VariantGenerationPanel(s.variants, p);
                        if (auto sid = s.latestOpenSession()) {
                            auto view = s.sessions.load(*sid);
                            if (view.ok())
                                for (const auto& t : view.value().tasks)
                                    if (t.state != orch::TaskState::Succeeded && t.state != orch::TaskState::Cancelled) {
                                        v->setTask(t.record.id, QString::fromStdString(t.record.role + " " + t.key), {});
                                        break;
                                    }
                        }
                        return v;
                    }),
               "variants", tr("Variants"));
        addTab(host(tr("the run policy"),
                    [](ComposerServices& s, QWidget* p) -> QWidget* {
                        auto* r = new RunPolicyPanel(s.policy, p);
                        if (auto sid = s.latestOpenSession()) {
                            auto view = s.sessions.load(*sid);
                            if (view.ok()) r->setSession(*sid, view.value().graph);
                        }
                        return r;
                    }),
               "run_policy", tr("Run policy"));
        addTab(host(tr("the run controls"),
                    [this](ComposerServices& s, QWidget* p) -> QWidget* {
                        auto* b = new SessionControlsBar(s.controls, p);
                        if (auto sid = s.latestOpenSession()) b->setSession(*sid);
                        // MG-369 follow-up: the person's explicit promotion of the session's draft (autonomous or
                        // collaborative) into main, through the mode authority (one merge version, decision recorded).
                        b->setPromoter([this, &s](const ws::SessionId& sid) -> Result<QString> {
                            auto view = s.sessions.load(sid);
                            if (!view.ok()) return view.error();
                            const auto mode = view.value().record.mode;
                            if (mode != ws::SessionMode::Autonomous && mode != ws::SessionMode::Collaborative)
                                return Error{"orch.session.mode", "only autonomous and collaborative sessions work on a draft to promote"};
                            auto mainPerson = ws::DocumentBridge::attach(s.song, "main");
                            if (!mainPerson.ok()) return mainPerson.error();
                            const std::string why = "promoted by the person in Run controls";
                            Result<orch::ModeDecision> r = Error{"orch.session.mode", "not promoted"};
                            if (mode == ws::SessionMode::Autonomous) {
                                orch::AutonomousMode autonomy(s.song, s.sessions, s.journal);
                                r = autonomy.promote(sid, mainPerson.value(), orch::TaskActor::user(), why);
                            } else {
                                orch::CollaborativeMode collaborative(s.song, s.sessions);
                                r = collaborative.promote(sid, mainPerson.value(), orch::TaskActor::user(), why);
                            }
                            if (!r.ok()) return r.error();
                            followStoredSong();
                            auto draft = s.song.snapshot(view.value().record.branch.str());
                            const std::string name = draft.ok() ? draft.value().branch.name : view.value().record.branch.str();
                            return tr("main has one new version equal to draft %1; the draft is kept.").arg(QString::fromStdString(name));
                        });
                        return b;
                    }),
               "run_controls", tr("Run controls"));
        addTab(host(tr("the next step"),
                    [](ComposerServices& s, QWidget* p) -> QWidget* {
                        auto* c = new NextActionCard(s.song, s.sessions, s.journal, p);
                        if (auto sid = s.latestOpenSession()) c->setSession(*sid);
                        return c;
                    }),
               "next_step", tr("Next step"));

        // MG-462: offline continuation of failed provider work, offered in the AI composer and chosen only by the person.
        auto storeOf = [workspace]() -> ws::WorkspaceStore* {
            auto* svc = workspace();
            return svc ? &svc->store() : nullptr;
        };
        auto* fallback = new OfflineFallbackPanel(storeOf, composer);
        addTab(fallback, "offline_fallback", tr("Offline fallback"));
        // MG-463: read-only cost and token view of the song's durable provider ledger.
        auto* costs = new CostTokenPanel(storeOf, {}, composer);
        addTab(costs, "cost_tokens", tr("Cost and tokens"));
        // MG-465: outcomes reach assistive technology through the MG-537 alert center without moving focus.
        auto post = [this](const QString& text, bool assertive) {
            if (auto* alerts = w_->alertCenter()) alerts->post(AlertKind::Provider, assertive ? AlertLevel::Assertive : AlertLevel::Polite, text);
        };
        connect(fallback, &OfflineFallbackPanel::statusPosted, this, post);
        connect(costs, &CostTokenPanel::statusPosted, this, post);
    }
    // The four Models controls proven identical to Provider studio controls (parity tests) are hidden here only.
    // Look-alike pairs with different meaning stay visible; the Setup one says where it belongs.
    for (const auto& pair : shell::duplicatePairs()) {
        auto* x = w_->findChild<QWidget*>(QString::fromUtf8(pair.twin.data(), int(pair.twin.size())));
        if (!x) continue;
        if (pair.hidden) x->hide();
        else x->setAccessibleDescription(tr("Setup tab (Models): %1").arg(QString::fromUtf8(pair.evidence.data(), int(pair.evidence.size()))));
    }
    QDockWidget* pd = shellDock(w_, providers, tr("AI providers"), "dockProviders", Qt::RightDockWidgetArea);
    QDockWidget* cd = shellDock(w_, composer, tr("AI composer"), "dockComposer", Qt::RightDockWidgetArea);
    w_->tabifyDockWidget(pd, cd);
    pd->hide();
    cd->hide();
    // Follow-up of MG-511 (MG-552..557 journeys): the candidate comparison panels in the Compare dock, tabbed with the
    // AI composer; A/B goes through the studio's single transport (MG-500/MG-512).
    {
        auto workspace = [this]() -> ws::WorkspaceService* { return w_->document() ? w_->document()->workspaceService() : nullptr; };
        auto* cmp = new CompareDock(workspace, w_->transport(), w_->midiOutput(), w_);
        compare_ = cmp;
        QDockWidget* compareDock = shellDock(w_, cmp, tr("Compare candidates"), "dockCompare", Qt::RightDockWidgetArea);
        w_->tabifyDockWidget(cd, compareDock);
        compareDock->hide();
        connect(cmp, &CompareDock::decisionsRequested, this, [this] { (void)w_->openCandidateDecisions(); });
    }
    w_->setPanelRedirect([this](const QString& name) { return redirectPanel(name); });
}

bool StudioShell::redirectPanel(const QString& oldDock) {
    const auto r = shell::redirectFor(oldDock.toStdString());
    if (!r) return false;
    auto* merged = w_->findChild<QDockWidget*>(QString::fromUtf8(r->mergedDock.data(), int(r->mergedDock.size())));
    QWidget* content = merged ? merged->widget() : nullptr;
    if (auto* sa = qobject_cast<QScrollArea*>(content)) content = sa->widget();  // MG-402: docks sit in scroll areas
    auto* tabs = qobject_cast<QTabWidget*>(content);
    if (!tabs) return false;
    const QString tab = QString::fromUtf8(r->tab.data(), int(r->tab.size()));
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == tab) tabs->setCurrentIndex(i);
    merged->show();
    merged->raise();
    focusFirstIn(tabs->currentWidget());
    return true;
}

shell::Level StudioShell::level() const { return w_->presentation()->model().level(); }

bool StudioShell::setLevel(shell::Level l, CommandSource source) {
    if (level() != l) (void)w_->presentation()->dispatch(QStringLiteral("actionToggleLevel"), source);
    return level() == l;
}

ArrangementTimelineView* StudioShell::editTimeline() const { return editTimeline_.data(); }
ContextInspectorPanel* StudioShell::inspector() const { return inspector_.data(); }

void StudioShell::applyLayout(bool force) {
    const Workspace ws = workspace();
    const shell::Level lv = level();
    if (!force && appliedWorkspace_ == static_cast<int>(ws) && appliedLevel_ == static_cast<int>(lv)) return;
    appliedWorkspace_ = static_cast<int>(ws);
    appliedLevel_ = static_cast<int>(lv);
    // Default visibility first, then the musician's saved arrangement for this workspace and level (if its version
    // matches; otherwise the default stays).
    const auto defaults = shell::defaultPanels(ws, lv);
    for (const auto& p : shell::panelCatalog()) {
        auto* dock = w_->findChild<QDockWidget*>(QString::fromUtf8(p.dock.data(), int(p.dock.size())));
        if (!dock) continue;  // e.g. the Library when its database is unavailable
        const bool show = std::find(defaults.begin(), defaults.end(), p.dock) != defaults.end();
        dock->setVisible(show);
        if (show) dock->raise();
    }
    auto s = settings();
    const QByteArray saved = s->value(QString::fromStdString(shell::layoutSettingKey(ws, lv))).toByteArray();
    if (!saved.isEmpty()) (void)w_->restoreState(saved, shell::kLayoutVersion);
    // MG-399: the consolidated docks are never shown in this shell (a saved arrangement cannot bring them back).
    for (const auto& c : shell::consolidatedDocks())
        if (auto* old = w_->findChild<QDockWidget*>(QString::fromUtf8(c.oldDock.data(), int(c.oldDock.size())))) old->hide();
    const bool pro = shell::showsProfessionalParts(lv);
    applyEditSplitter();  // MG-402: sizes of this level (before the parts are shown or hidden)
    if (editTimeline_) editTimeline_->setVisible(pro);
    if (velocity_) velocity_->setVisible(pro);
    if (expression_) expression_->setVisible(pro);
    loadFoldState();  // MG-402: folds of this workspace and level
    if (fitTimer_) fitTimer_->start();
}

void StudioShell::saveCurrentLayout() {
    auto s = settings();
    s->setValue(QString::fromStdString(shell::layoutSettingKey(workspace(), level())), w_->saveState(shell::kLayoutVersion));
    s->sync();
    w_->statusBar()->showMessage(tr("Layout saved for the %1 workspace (%2 level).").arg(wsLabel(workspace()), level() == shell::Level::Simple ? tr("Simple") : tr("Professional")));
}

void StudioShell::resetLayout() {
    auto s = settings();
    s->remove(QString::fromStdString(shell::layoutSettingKey(workspace(), level())));
    s->remove(QString::fromStdString(shell::foldSettingKey(workspace(), level())));      // MG-402
    s->remove(QString::fromStdString(shell::editSplitterSettingKey(level())));          // MG-402
    s->sync();
    applyLayout(true);
    w_->statusBar()->showMessage(tr("Default layout restored for the %1 workspace.").arg(wsLabel(workspace())));
}

void StudioShell::registerCommands() {
    auto& disp = w_->presentation()->dispatcher();
    // MG-396: transport commands of the shell (the single transport; song material only).
    (void)disp.add({"actionTransportToStart", "Return to start"}, [this](const shell::CommandContext&) {
        if (w_->transport()->isOwner(transport::TransportOwner::Song)) w_->transport()->seek(0.0);
        if (transportBar_) transportBar_->refresh();
        return okStatus();
    });
    (void)disp.add({"actionTransportLoop", "Loop"}, [this](const shell::CommandContext&) -> Status {
        auto* t = w_->transport();
        if (!t->isOwner(transport::TransportOwner::Song))
            return Status::fail("shell.transport.not_loaded", "Play the song first, then turn on the loop");
        const auto snap = t->snapshot();
        if (snap.loopEnd > snap.loopStart) {
            t->setLoop(0.0, 0.0);  // off
        } else {
            std::optional<std::pair<Tick, Tick>> sel;
            if (TimelineWidget* tl = w_->timeline(); tl && tl->selectionEnd() > tl->selectionStart())
                sel = std::make_pair(tl->selectionStart(), tl->selectionEnd());
            auto range = shell::loopRange(w_->document()->comp(), sel);
            if (!range) return Status(range.error());
            // The loaded audio ends with the last sound; a bar-rounded end past it is clamped to the loaded duration.
            t->setLoop(range->start, std::min(range->end, snap.duration));
        }
        if (transportBar_) transportBar_->refresh();
        return okStatus();
    });
    // MG-405: auxiliary windows (views only).
    for (shell::AuxKind k : shell::kAuxKinds) {
        (void)disp.add({std::string(shell::auxActionId(k)), "Open " + std::string(shell::auxKindLabel(k)) + " window", false, false},
                       [this, k](const shell::CommandContext&) -> Status {
                           if (!openAuxWindow(k)) return Status::fail("shell.aux.limit", "window limit reached");
                           return okStatus();
                       });
    }
    // MG-402: panel area folds (view state only).
    for (const auto& c : shell::foldCommands()) {
        const auto area = c.area;
        (void)disp.add({std::string(c.id), std::string(c.label), false, false}, [this, area](const shell::CommandContext&) {
            if (area) toggleFold(*area);
            else toggleFocusEditor();
            return okStatus();
        });
    }
    // MG-395: presentation level (view state only).
    (void)disp.add({"actionToggleLevel", "Professional level", false, false}, [this](const shell::CommandContext&) {
        auto& m = w_->presentation()->model();
        (void)m.setLevel(m.level() == shell::Level::Simple ? shell::Level::Professional : shell::Level::Simple);
        return okStatus();
    });
    for (Workspace ws : shell::kWorkspaces) {
        (void)disp.add({shell::workspaceActionId(ws), std::string(shell::workspaceLabel(ws)) + " workspace", false, false},
                       [this, ws](const shell::CommandContext&) {
                           (void)w_->presentation()->model().setWorkspace(ws);  // view state only
                           return okStatus();
                       });
    }
}

void StudioShell::installMenus() {
    QMenu* view = menuTitled(w_, QStringLiteral("View"));
    if (!view) return;
    auto* menu = new QMenu(tr("W&orkspaces"), view);
    view->insertMenu(view->actions().value(0), menu);
    auto* group = new QActionGroup(menu);
    group->setExclusive(true);
    QAction* actions[] = {shellAction(menu, "actionWorkspaceCompose", tr("&Compose")), shellAction(menu, "actionWorkspaceEdit", tr("&Edit")),
                          shellAction(menu, "actionWorkspaceArrange", tr("&Arrange")), shellAction(menu, "actionWorkspaceAnalyze", tr("A&nalyze")),
                          shellAction(menu, "actionWorkspaceHistory", tr("&History"))};
    for (Workspace ws : shell::kWorkspaces) {
        QAction* a = actions[static_cast<int>(ws)];
        Q_ASSERT(a->objectName() == wsAction(ws));
        a->setCheckable(true);
        a->setShortcut(QKeySequence(Qt::CTRL | static_cast<Qt::Key>(Qt::Key_0 + shell::workspaceDigit(ws))));
        a->setStatusTip(tr("Show the %1 workspace; the song, selection and transport stay as they are").arg(wsLabel(ws)));
        group->addAction(a);
        connect(a, &QAction::triggered, this, [this, ws] { switchTo(ws, triggerSource()); });
    }
    // MG-396: transport commands in the Transport menu (Play/Pause and Stop already there).
    if (QMenu* transportMenu = menuTitled(w_, QStringLiteral("Transport"))) {
        QAction* toStart = shellAction(transportMenu, "actionTransportToStart", tr("Return to s&tart"));
        toStart->setStatusTip(tr("Move the playhead to the start of the song"));
        connect(toStart, &QAction::triggered, this, [this] {
            (void)w_->presentation()->dispatch(QStringLiteral("actionTransportToStart"), triggerSource());
        });
        QAction* loop = shellAction(transportMenu, "actionTransportLoop", tr("&Loop"));
        loop->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_L));
        loop->setStatusTip(tr("Loop the selected bars, or the whole song; again to turn the loop off"));
        connect(loop, &QAction::triggered, this, [this] {
            if (!w_->presentation()->dispatch(QStringLiteral("actionTransportLoop"), triggerSource()))
                w_->statusBar()->showMessage(w_->presentation()->lastRefusal());
        });
    }
    // MG-395: level and layout commands.
    view->addSeparator();
    QAction* levelAction = shellAction(view, "actionToggleLevel", tr("Profession&al level"));
    levelAction->setCheckable(true);
    levelAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_L));
    levelAction->setStatusTip(tr("Show or hide the professional panels; the song stays as it is"));
    connect(levelAction, &QAction::triggered, this, [this] {
        (void)w_->presentation()->dispatch(QStringLiteral("actionToggleLevel"), triggerSource());
    });
    auto* reset = shellAction(view, "actionResetLayout", tr("R&eset layout"));
    reset->setStatusTip(tr("Forget the saved layout of this workspace and level and show the default panels"));
    connect(reset, &QAction::triggered, this, [this] { resetLayout(); });
    // MG-405: detached editor and analysis windows (View > Undocked views).
    auto* undocked = new QMenu(tr("&Undocked views"), view);
    undocked->setObjectName(QStringLiteral("menuUndockedViews"));
    view->addMenu(undocked);
    QAction* auxActions[] = {shellAction(undocked, "actionOpenEditorWindow", tr("&Editor window")),
                             shellAction(undocked, "actionOpenAnalysisWindow", tr("&Analysis window"))};
    for (QAction* a : auxActions) {
        a->setStatusTip(tr("Open another view of this song in its own window (for a second monitor); closing it stops nothing"));
        const QString id = a->objectName();
        connect(a, &QAction::triggered, this, [this, id] { (void)w_->presentation()->dispatch(id, triggerSource()); });
    }
    // MG-402: fold and unfold panel areas (keys from the core table; checked while folded).
    auto* areas = new QMenu(tr("Pa&nel areas"), view);
    areas->setObjectName(QStringLiteral("menuPanelAreas"));
    view->addMenu(areas);
    QAction* foldActions[] = {shellAction(areas, "actionFoldLeft", tr("Fold &left panels")),
                              shellAction(areas, "actionFoldRight", tr("Fold &right panels")),
                              shellAction(areas, "actionFoldBottom", tr("Fold &bottom panels")),
                              shellAction(areas, "actionFocusEditor", tr("&Focus on editor"))};
    for (QAction* a : foldActions) {
        const auto& cmds = shell::foldCommands();
        const auto it = std::find_if(cmds.begin(), cmds.end(), [a](const shell::FoldCommand& c) { return a->objectName() == QLatin1String(c.id.data(), qsizetype(c.id.size())); });
        if (it == cmds.end()) continue;
        a->setCheckable(true);
        a->setShortcut(QKeySequence(QString::fromLatin1(it->keys.data(), qsizetype(it->keys.size()))));
        a->setStatusTip(it->area ? tr("Fold this panel area away, or bring back the same panels; the song stays as it is")
                                 : tr("Fold every panel area to give the editor the window, or bring the panels back"));
        const QString id = a->objectName();
        connect(a, &QAction::triggered, this, [this, id] {
            (void)w_->presentation()->dispatch(id, triggerSource());
            refreshFoldActions();
        });
    }
    QMenu* panels = nullptr;
    for (QAction* a : view->actions())
        if (a->menu() && a->menu()->title().remove(QLatin1Char('&')) == QStringLiteral("Panels")) panels = a->menu();
    if (panels) {
        connect(shellAction(panels, "actionShowTrackManager", tr("T&rack manager")), &QAction::triggered, this,
                [this] { w_->showPanel(QStringLiteral("dockTrackManager")); });
        connect(shellAction(panels, "actionShowSectionEdit", tr("Sect&ion inspector")), &QAction::triggered, this,
                [this] { w_->showPanel(QStringLiteral("dockSectionEdit")); });
        connect(shellAction(panels, "actionShowHarmonyLane", tr("&Harmony lane")), &QAction::triggered, this,
                [this] { w_->showPanel(QStringLiteral("dockHarmonyLane")); });
        connect(shellAction(panels, "actionShowMotifLane", tr("M&otif lane")), &QAction::triggered, this,
                [this] { w_->showPanel(QStringLiteral("dockMotifLane")); });
        connect(shellAction(panels, "actionShowEnergyCurve", tr("Energ&y curve")), &QAction::triggered, this,
                [this] { w_->showPanel(QStringLiteral("dockEnergyCurve")); });
        connect(shellAction(panels, "actionShowInspector", tr("Conte&xt inspector")), &QAction::triggered, this,
                [this] { w_->showPanel(QStringLiteral("dockInspector")); });  // MG-398
        connect(shellAction(panels, "actionShowNotifications", tr("Noti&fications")), &QAction::triggered, this,
                [this] { w_->showPanel(QStringLiteral("dockNotifications")); });  // MG-400
    }
    // Follow-up of MG-511: View > Compare candidates opens the Compare dock.
    QAction* compareAction = shellAction(view, "actionShowCompare", tr("&Compare candidates"));
    compareAction->setStatusTip(tr("Compare stored candidates with their base version: differences, side by side, A/B, metrics and more"));
    connect(compareAction, &QAction::triggered, this, [this] { showCompare(); });
    // Follow-up of MG-448: File > New song... opens the quick-start wizard (after File > New).
    // MG-603: Help > Guided tour... restarts the describe-only tour at step 1 in any state.
    if (QMenu* help = menuTitled(w_, QStringLiteral("Help"))) {
        QAction* tour = shellAction(help, "actionGuidedTour", tr("&Guided tour..."));
        tour->setStatusTip(tr("A short tour of the start screen, AI composing, editing, the Panels tab and Review; changes nothing"));
        const QList<QAction*> helpActions = help->actions();
        if (!helpActions.isEmpty() && helpActions.first() != tour) {
            help->removeAction(tour);
            help->insertAction(helpActions.first(), tour);
        }
        connect(tour, &QAction::triggered, this, [this] { (void)openGuidedTour(); });
    }
    if (QMenu* file = menuTitled(w_, QStringLiteral("File"))) {
        QAction* newSong = shellAction(file, "actionNewSong", tr("Ne&w song..."));
        newSong->setStatusTip(tr("Create a song workspace in a few steps (offline by default); it is saved before anything is generated"));
        const QList<QAction*> fileActions = file->actions();
        for (int i = 0; i + 1 < fileActions.size(); ++i)
            if (fileActions[i]->objectName() == QLatin1String("actionNew")) {
                file->removeAction(newSong);
                file->insertAction(fileActions[i + 1], newSong);
                break;
            }
        connect(newSong, &QAction::triggered, this, [this] { (void)openNewSongWizard(); });
        // MG-586: File > Start screen... (also shown on launch when no song is open).
        QAction* startScreenAction = shellAction(file, "actionStartScreen", tr("Sta&rt screen..."));
        startScreenAction->setStatusTip(tr("Compose with AI (recommended), compose offline or open a recent song"));
        file->removeAction(startScreenAction);
        file->insertAction(newSong, startScreenAction);
        connect(startScreenAction, &QAction::triggered, this, [this] { (void)openStartScreen(); });
        // Round 4 integration: Compose with AI (MG-592) and Connect AI... (MG-586 flow) as commands for menus and palette.
        QAction* composeAiAction = shellAction(file, "actionComposeWithAi", tr("Com&pose with AI"));
        composeAiAction->setStatusTip(tr("Open the AI composer: brief, AI plan, review, generation through the roles, approval"));
        file->removeAction(composeAiAction);
        file->insertAction(newSong, composeAiAction);
        connect(composeAiAction, &QAction::triggered, this, [this] { (void)composeWithAi(); });
        QAction* connectAiAction = shellAction(file, "actionConnectAi", tr("Conn&ect AI..."));
        connectAiAction->setStatusTip(tr("Connect Claude with your API key or use a model running on this computer; nothing is sent until you agree"));
        file->removeAction(connectAiAction);
        file->insertAction(newSong, connectAiAction);
        connect(connectAiAction, &QAction::triggered, this, [this] { (void)connectAi(); });
    }
    // MG-481: View > Roles opens the Roles dock at one role view (literal names for the UX inventory).
    auto* roles = new QMenu(tr("&Roles"), view);
    roles->setObjectName(QStringLiteral("menuRoles"));
    view->addMenu(roles);
    auto openRoleView = [this](const char* view) {
        w_->showPanel(QStringLiteral("dockRoles"));
        if (roleViews_) (void)roleViews_->showView(QString::fromLatin1(view));
    };
    connect(shellAction(roles, "actionShowRoleCatalog", tr("C&atalog")), &QAction::triggered, this, [openRoleView] { openRoleView("catalog"); });
    connect(shellAction(roles, "actionShowRoleTaskCards", tr("Task car&ds")), &QAction::triggered, this, [openRoleView] { openRoleView("cards"); });
    connect(shellAction(roles, "actionShowProgressMap", tr("&Progress map")), &QAction::triggered, this, [openRoleView] { openRoleView("progress"); });
    connect(shellAction(roles, "actionShowRoleFilters", tr("&Filters")), &QAction::triggered, this, [openRoleView] { openRoleView("filters"); });
    connect(shellAction(roles, "actionShowRoleQueue", tr("&Queue")), &QAction::triggered, this, [openRoleView] { openRoleView("queue"); });
    connect(shellAction(roles, "actionShowRoleSettings", tr("Role &settings")), &QAction::triggered, this, [openRoleView] { openRoleView("settings"); });
    connect(shellAction(roles, "actionShowReviewCoverage", tr("Review &coverage")), &QAction::triggered, this, [openRoleView] { openRoleView("coverage"); });
    connect(shellAction(roles, "actionShowRoleFindings", tr("Fi&ndings")), &QAction::triggered, this, [openRoleView] { openRoleView("findings"); });
    connect(shellAction(roles, "actionShowRoleHandoffs", tr("&Hand-offs")), &QAction::triggered, this, [openRoleView] { openRoleView("handoffs"); });
    connect(shellAction(roles, "actionShowRoleConflicts", tr("C&onflicts")), &QAction::triggered, this, [openRoleView] { openRoleView("conflicts"); });
    connect(shellAction(roles, "actionShowRoleResults", tr("&Results")), &QAction::triggered, this, [openRoleView] { openRoleView("results"); });
    connect(shellAction(roles, "actionShowStageHistory", tr("Stage his&tory")), &QAction::triggered, this, [openRoleView] { openRoleView("stages"); });
    onViewState();
}

CompareDock* StudioShell::compareDock() const { return compare_.data(); }

void StudioShell::showCompare() {
    if (!compare_) return;
    w_->showPanel(QStringLiteral("dockCompare"));
    compare_->refreshCandidates();
}

QWidget* StudioShell::openNewSongWizard() {
    StudioDocument* doc = w_->document();
    if (!doc || doc->attached()) {
        w_->statusBar()->showMessage(tr("A song is already open in this window; New song starts from a window without an open song. Nothing was changed."));
        return nullptr;
    }
    wizardSettings_ = settings();
    auto* wizard = new QuickStartWizard(doc, *wizardSettings_, w_->providerProfiles(), w_);
    wizard->setAttribute(Qt::WA_DeleteOnClose);
    connect(wizard, &QuickStartWizard::songCreated, this, [this](const QString& dir) {
        w_->statusBar()->showMessage(tr("Song workspace created and saved in %1; every edit is saved as a version.").arg(QDir::toNativeSeparators(dir)));
    });
    connect(wizard, &QuickStartWizard::planRequested, this, [this](const composer::BriefTicket& t) {
        if (planFromBrief_) planFromBrief_(QString::fromStdString(t.text));
    });
    wizard->open();
    return wizard;
}

AiSongFlow* StudioShell::aiSongFlow() const { return aiFlow_.data(); }

bool StudioShell::composeWithAi() {
    if (!aiFlow_) return false;
    auto* dock = w_->findChild<QDockWidget*>(QStringLiteral("dockComposer"));
    if (!dock) return false;
    dock->show();
    dock->raise();
    if (auto* tabs = dock->findChild<QTabWidget*>(QStringLiteral("composerTabs")))
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("ai_song")) tabs->setCurrentIndex(i);
    const bool ok = aiFlow_->begin();
    // The Brief step selects the Brief tab; every other step keeps the step tab in front.
    return ok;
}

void StudioShell::followStoredSong() {
    QString why;
    if (w_->document() && !w_->document()->followCommittedHead(&why))
        w_->statusBar()->showMessage(tr("The new version is stored, but the studio could not show it yet: %1").arg(why));
}

// ---- MG-586 start screen ----
StartScreenDialog* StudioShell::startScreen() const { return start_.data(); }
void StudioShell::setConnectionFlow(std::unique_ptr<AiConnectionFlow> flow) {
    flow_ = flow ? std::move(flow) : makeUnavailableConnectionFlow();
}

StudioAiConnection* StudioShell::aiConnection() const { return findStudioAiConnection(w_); }

bool StudioShell::connectAi() {
    if (!flow_) return false;
    QPointer<StudioShell> self(this);
    flow_->start(w_, *offer_, [self](const ConnectionOutcome& o) {
        if (!self) return;
        auto& p = *self->offer_;
        auto post = [self](const QString& text, bool assertive) {
            self->w_->statusBar()->showMessage(text);
            if (auto* alerts = self->w_->alertCenter()) alerts->post(AlertKind::Provider, assertive ? AlertLevel::Assertive : AlertLevel::Polite, text);
        };
        switch (o.kind) {
            case ConnectionOutcome::Kind::Cancelled: return;
            case ConnectionOutcome::Kind::Failed: {
                // Announced, never silent (MG-585); the studio composes offline.
                const auto a = p.fallback(o.reason);
                const auto& all = p.announcements();
                if (a) post(QString::fromStdString(a->message + " " + a->retryHint), true);
                else if (!all.empty()) post(QString::fromStdString(all.back().message), true);
                return;
            }
            case ConnectionOutcome::Kind::Connected:
                if (!p.target() || !mg::ai::sameTarget(*p.target(), o.target)) (void)p.accept(o.target);
                (void)p.connected();
                if (auto s = self->userSettings()) saveOfferChoice(*s, mg::ai::OfferChoice::Ai);
                post(QString::fromStdString(shell::connectionStateText(p.mode(), o.target.name, o.isMock, {})), false);
                return;
        }
    });
    return true;
}

StartScreenDialog* StudioShell::openStartScreen() {
    if (start_ && start_->isVisible()) {
        start_->raise();
        start_->activateWindow();
        return start_.data();
    }
    if (start_) start_->deleteLater();  // a closed screen is rebuilt so the recent list and state are current
    auto* d = new StartScreenDialog(w_, this);
    start_ = d;
    d->open();
    return d;
}

bool StudioShell::songOpen() const {
    const StudioDocument* doc = w_->document();
    return doc && (doc->attached() || !doc->path().isEmpty());
}

GuidedTourDialog* StudioShell::guidedTour() const { return tour_.data(); }

GuidedTourDialog* StudioShell::openGuidedTour() {
    if (tour_ && tour_->isVisible()) {
        tour_->raise();
        tour_->activateWindow();
        return tour_.data();
    }
    if (tour_) tour_->deleteLater();  // a finished tour is rebuilt so it starts at step 1
    auto* t = new GuidedTourDialog(w_, [this](shell::TourState state) {
        if (auto s = settings()) s->setValue(QString::fromUtf8(shell::kTourStateKey.data(), int(shell::kTourStateKey.size())),
                                             QString::fromUtf8(shell::tourStateText(state).data(), int(shell::tourStateText(state).size())));
    });
    tour_ = t;
    t->show();
    t->raise();
    t->activateWindow();
    return t;
}

StartScreenDialog* StudioShell::showStartScreenOnLaunch(bool smoke) {
    auto s = settings();
    const bool dontShow = shell::parseDontShow(s->value(QString::fromUtf8(shell::kStartDontShowKey.data(), int(shell::kStartDontShowKey.size()))).toString().toStdString());
    if (!shell::shouldShowStartScreen({songOpen(), dontShow, smoke})) return nullptr;
    return openStartScreen();
}

namespace {
// MG-586 recent songs live in their own per-user store, never in the view-preference settings: MG-404 keeps every song
// location (file paths included) out of the user settings. Next to an explicit settings file: <name>.recent.ini; else
// the per-user "<application>-recent" INI. A list an older build wrote into the user settings is moved over once.
std::unique_ptr<QSettings> recentStore(const QString& settingsFile) {
    if (!settingsFile.isEmpty()) {
        const QFileInfo fi(settingsFile);
        return std::make_unique<QSettings>(fi.absoluteDir().filePath(fi.completeBaseName() + QStringLiteral(".recent.ini")), QSettings::IniFormat);
    }
    return std::make_unique<QSettings>(QSettings::IniFormat, QSettings::UserScope, QCoreApplication::organizationName(),
                                       QCoreApplication::applicationName() + QStringLiteral("-recent"));
}
QString recentKey() { return QString::fromUtf8(shell::kStartRecentKey.data(), int(shell::kStartRecentKey.size())); }
std::unique_ptr<QSettings> migratedRecentStore(const QString& settingsFile, QSettings& user) {
    auto store = recentStore(settingsFile);
    if (user.contains(recentKey())) {
        auto r = shell::RecentSongs::decode(store->value(recentKey()).toString().toStdString());
        const auto old = shell::RecentSongs::decode(user.value(recentKey()).toString().toStdString());
        const auto entries = old.entries();
        for (auto it = entries.rbegin(); it != entries.rend(); ++it) (void)r.add(it->location);  // oldest first keeps the order
        store->setValue(recentKey(), QString::fromStdString(r.encode()));
        user.remove(recentKey());
    }
    return store;
}
}  // namespace

QStringList StudioShell::recentSongs() const {
    auto user = settings();
    auto s = migratedRecentStore(w_->opt_.settingsFile, *user);
    const auto r = shell::RecentSongs::decode(s->value(recentKey()).toString().toStdString());
    QStringList out;
    for (const auto& e : r.entries()) out << QString::fromStdString(e.location);
    return out;
}

void StudioShell::recordRecentSong() {
    const StudioDocument* doc = w_->document();
    if (!doc) return;
    const QString loc = doc->attached() ? doc->workspaceFolder() : doc->path();
    if (loc.isEmpty()) return;
    auto user = settings();
    auto s = migratedRecentStore(w_->opt_.settingsFile, *user);
    auto r = shell::RecentSongs::decode(s->value(recentKey()).toString().toStdString());
    if (r.add(QDir::toNativeSeparators(loc).toStdString())) s->setValue(recentKey(), QString::fromStdString(r.encode()));
}

void StudioShell::enterComposing() {
    (void)switchTo(Workspace::Compose);
    // The start screen has just closed: bring the studio window back to the front and put the keyboard in the song
    // description (the composing state).
    w_->raise();
    w_->activateWindow();
    if (composePage_) composePage_->promptEdit()->setFocus(Qt::OtherFocusReason);
}

void StudioShell::restoreState() {
    auto s = settings();
    // Read both saved values before applying either: applying one saves the current state of the other.
    const auto savedLevel = shell::restoreLevel(s->value(QString::fromUtf8(shell::kLevelSettingKey.data())).toString().toStdString());
    const std::string storedWorkspace = s->value(QString::fromUtf8(shell::kWorkspaceSettingKey.data())).toString().toStdString();
    const auto saved = shell::restoreWorkspace(storedWorkspace);
    (void)setLevel(savedLevel.level);
    restored_ = true;
    (void)w_->presentation()->dispatch(wsAction(saved.workspace), CommandSource::Script);
    onViewState();
    if (saved.invalid) w_->statusBar()->showMessage(tr("The saved workspace was not recognised; showing Compose."));
    if (composePage_) composePage_->refreshGuide();  // MG-539: the key map exists now
    // MG-539: on a first run (no stored choice) the keyboard starts in the song description.
    if (shell::isFirstRun(storedWorkspace) && composePage_ && workspace() == Workspace::Compose) composePage_->focusDescriptionOnShow();
}

QWidget* StudioShell::page(Workspace w) const { return pageWidgets_[static_cast<std::size_t>(w)]; }
LayeredRollWidget* StudioShell::layeredRoll() const { return roll_.data(); }
PianoKeyboardWidget* StudioShell::rollKeyboard() const { return keys_.data(); }
ArrangementTimelineView* StudioShell::arrangeTimeline() const { return arrangeTimeline_.data(); }
Workspace StudioShell::workspace() const { return w_->presentation()->model().workspace(); }

bool StudioShell::switchTo(Workspace ws, CommandSource source) {
    return w_->presentation()->dispatch(wsAction(ws), source);
}

QString StudioShell::workspaceStatus() const {
    const Workspace ws = workspace();
    return tr("Workspace: %1 (%2 of 5)").arg(wsLabel(ws)).arg(shell::workspaceDigit(ws));
}

void StudioShell::onViewState() {
    const Workspace ws = workspace();
    const int i = static_cast<int>(ws);
    syncingTabs_ = true;
    if (tabs_ && tabs_->currentIndex() != i) tabs_->setCurrentIndex(i);
    syncingTabs_ = false;
    if (pages_ && pages_->currentWidget() != pageWidgets_[static_cast<std::size_t>(i)]) pages_->setCurrentWidget(pageWidgets_[static_cast<std::size_t>(i)]);
    if (auto* a = w_->findChild<QAction*>(wsAction(ws)); a && !a->isChecked()) a->setChecked(true);
    auto s = settings();
    const QString key = QString::fromUtf8(shell::kWorkspaceSettingKey.data());
    const QString id = QString::fromUtf8(shell::workspaceId(ws).data());
    if (restored_ && s->value(key).toString() != id) {  // never overwrite the saved choice before it was restored
        s->setValue(key, id);
        s->sync();
    }
    // MG-395: level widgets follow the model; the level is saved like the workspace; panels follow the layout.
    const bool pro = level() == shell::Level::Professional;
    if (levelToggle_) levelToggle_->setChecked(pro);
    if (auto* a = w_->findChild<QAction*>(QStringLiteral("actionToggleLevel"))) a->setChecked(pro);
    const QString levelKey = QString::fromUtf8(shell::kLevelSettingKey.data());
    const QString levelId = QString::fromUtf8(shell::levelId(level()).data());
    if (restored_ && s->value(levelKey).toString() != levelId) {
        s->setValue(levelKey, levelId);
        s->sync();
    }
    applyLayout();
    if (w_->statusBar()) w_->statusBar()->showMessage(workspaceStatus());
    scheduleViewSave();  // MG-404
    emit workspaceChanged(i);
}

void StudioShell::onSongPublished() {
    auto& model = w_->presentation()->model();
    for (auto id : views_) (void)model.read(id);  // every workspace page reads the published revision
    refreshAnalyze();
    refreshHistory();
}

void StudioShell::refreshAnalyze() {
    if (!analyzeSummary_) return;
    const auto& v = w_->presentation()->model().current();
    if (!v.song) return;
    const Composition& c = *v.song;
    int notes = 0;
    for (const auto& t : c.tracks) notes += static_cast<int>(t.notes.size());
    const auto m = c.timeMap.meterAtBar(0);
    analyzeSummary_->setText(tr("%1: %2 tracks, %3 notes, %4 bars; %5 BPM at the start, meter %6/%7. Revision %8.")
                                 .arg(QString::fromStdString(c.title))
                                 .arg(c.tracks.size())
                                 .arg(notes)
                                 .arg(c.totalBars())
                                 .arg(c.timeMap.bpmAt(0), 0, 'f', 0)
                                 .arg(m.numerator)
                                 .arg(m.denominator)
                                 .arg(QString::fromStdString(v.revision)));
}

void StudioShell::refreshHistory() {
    if (!historyRevision_) return;
    const auto& v = w_->presentation()->model().current();
    StudioDocument* doc = w_->document();
    const QString rev = QString::fromStdString(v.revision);
    const QString where = doc->attached() ? (doc->workspaceReadOnly() ? tr("open read-only: another window is editing this song")
                                                                     : tr("saved as a version in the song workspace"))
                                          : (doc->dirty() ? tr("not saved to a file yet; use File > Save") : tr("matches the saved file"));
    historyRevision_->setText(tr("Current revision %1 (%2).").arg(rev, where));
    if (historyList_ && (historyList_->count() == 0 || historyList_->item(0)->data(Qt::UserRole).toString() != rev)) {
        auto* item = new QListWidgetItem(tr("Revision %1").arg(rev));
        item->setData(Qt::UserRole, rev);
        historyList_->insertItem(0, item);
        while (historyList_->count() > 200) delete historyList_->takeItem(historyList_->count() - 1);
    }
    if (historyUndo_) historyUndo_->setEnabled(doc->canUndo());
    if (historyRedo_) historyRedo_->setEnabled(doc->canRedo());
}

// ---- MG-405 auxiliary windows ----

AuxWindow* StudioShell::openAuxWindow(shell::AuxKind kind) {
    const auto slot = aux_.open(kind);
    if (!slot.ok()) {
        w_->statusBar()->showMessage(tr("At most %1 %2 windows can be open at once.").arg(shell::kMaxAuxPerKind)
                                         .arg(QString::fromUtf8(shell::auxKindId(kind).data(), int(shell::auxKindId(kind).size()))));
        return nullptr;
    }
    auto* win = new AuxWindow(w_, this, kind, slot.value(), w_->opt_.settingsFile);
    auxWins_.push_back(win);
    connect(win, &AuxWindow::closed, this, [this](int k, int s) {
        (void)aux_.close(static_cast<shell::AuxKind>(k), s);
        auxWins_.erase(std::remove_if(auxWins_.begin(), auxWins_.end(),
                                      [k, s](const QPointer<AuxWindow>& a) { return !a || (int(a->kind()) == k && a->slot() == s); }),
                       auxWins_.end());
    });
    win->show();
    return win;
}

std::vector<AuxWindow*> StudioShell::auxWindows(shell::AuxKind kind) const {
    std::vector<AuxWindow*> out;
    for (const auto& a : auxWins_)
        if (a && a->kind() == kind) out.push_back(a.data());
    return out;
}

// ---- MG-404 session view restore ----

void StudioShell::scheduleViewSave() {
    if (viewReady_ && !viewRestoring_ && viewSave_) viewSave_->start();
}

QString StudioShell::legacyViewKey() const {
    const QString path = w_->document()->path();
    if (path.isEmpty()) return {};
    // A hash of the absolute path: the settings never hold the path itself.
    const QByteArray digest = QCryptographicHash::hash(QFileInfo(path).absoluteFilePath().toUtf8(), QCryptographicHash::Sha256).toHex();
    return QStringLiteral("viewSession/") + QString::fromLatin1(digest.left(16));
}

shell::ViewSession StudioShell::captureViewSession() const {
    shell::ViewSession v;
    v.workspace = workspace();
    v.level = level();
    if (roll_) {
        const roll::Viewport& vp = roll_->viewport();
        v.zoomNum = vp.zoom.num;
        v.zoomDen = vp.zoom.den;
        v.rowHeight = vp.rowHeight;
        v.scrollX = vp.scrollX;
        v.scrollY = vp.scrollY;
    }
    if (auto* insp = w_->findChild<QDockWidget*>(QStringLiteral("dockInspector"))) v.inspectorVisible = !insp->isHidden();
    if (rollEditor_) {
        for (const auto& l : rollEditor_->layers().layers())
            if (!l.visible) v.hiddenTracks.push_back(l.trackId);
        v.activeTrack = rollEditor_->layers().active();
    }
    return v;
}

void StudioShell::applyViewSession(shell::ViewSession v) {
    viewRestoring_ = true;
    std::vector<StableId> ids;
    for (const auto& t : w_->document()->comp().tracks) ids.push_back(t.id);
    (void)shell::reconcileViewSession(v, ids);  // never invents tracks, never hides them all
    (void)setLevel(v.level);
    (void)switchTo(v.workspace);
    if (rollEditor_) {
        roll::TrackLayerModel layers = rollEditor_->layers();
        for (StableId id : ids) {
            const bool hide = std::find(v.hiddenTracks.begin(), v.hiddenTracks.end(), id) != v.hiddenTracks.end();
            (void)layers.setVisible(id, !hide);
            (void)layers_.setVisible(id, !hide);
        }
        if (v.activeTrack != 0) (void)layers.setActive(v.activeTrack);
        rollEditor_->setLayers(layers);
    }
    if (roll_) {
        roll::Viewport vp = roll_->viewport();
        vp.zoom = roll::Zoom{v.zoomNum, v.zoomDen};
        vp.rowHeight = v.rowHeight;
        vp.scrollX = v.scrollX;
        vp.scrollY = v.scrollY;
        vp.clampScroll();
        if (vp.validate().ok()) roll_->setViewport(vp);
    }
    if (auto* insp = w_->findChild<QDockWidget*>(QStringLiteral("dockInspector"))) {
        if (v.inspectorVisible) {
            unfoldForPanel(insp->objectName());
            insp->show();
            insp->raise();
        } else {
            insp->hide();
        }
    }
    viewRestoring_ = false;
}

bool StudioShell::restoreViewSession() {
    viewReady_ = false;
    viewMessage_.clear();
    StudioDocument* doc = w_->document();
    std::optional<std::string> text;
    if (doc->attached()) {
        ws::WorkspaceService* svc = doc->workspaceService();
        ws::DocumentBridge* bridge = doc->bridge();
        if (svc && bridge) {
            auto stored = svc->viewPreference(shell::viewScopeForBranch(bridge->head().branch.id.str()), std::string(shell::kViewSessionKey));
            if (stored.ok()) text = stored.value();
        }
    } else if (const QString key = legacyViewKey(); !key.isEmpty()) {
        auto s = settings();
        if (s->contains(key)) text = s->value(key).toString().toStdString();
    }
    bool applied = false;
    if (text) {
        auto view = shell::decodeViewSession(*text);
        if (view.ok()) {
            applyViewSession(view.value());
            applied = true;
            viewMessage_ = tr("The view of this song was restored.");
        } else {
            viewMessage_ = tr("The saved view of this song could not be read (%1); the current view is kept.").arg(QString::fromStdString(view.error().code));
            w_->statusBar()->showMessage(viewMessage_);
        }
    }
    viewReady_ = true;
    return applied;
}

bool StudioShell::saveViewSession() {
    if (!viewReady_) return false;
    StudioDocument* doc = w_->document();
    const auto text = shell::encodeViewSession(captureViewSession());
    if (!text.ok()) return false;
    if (doc->attached()) {
        if (doc->workspaceReadOnly()) return false;  // another window owns the song: never written
        ws::WorkspaceService* svc = doc->workspaceService();
        ws::DocumentBridge* bridge = doc->bridge();
        if (!svc || !bridge) return false;
        const Status st = svc->setViewPreference(shell::viewScopeForBranch(bridge->head().branch.id.str()), std::string(shell::kViewSessionKey), text.value());
        if (!st.ok()) {
            viewMessage_ = tr("The view of this song was not saved (%1); the song itself is not affected.").arg(QString::fromStdString(st.error().code));
            w_->statusBar()->showMessage(viewMessage_);
            return false;
        }
        return true;
    }
    const QString key = legacyViewKey();
    if (key.isEmpty()) return false;  // untitled: nothing to remember the view by
    auto s = settings();
    s->setValue(key, QString::fromStdString(text.value()));
    s->sync();
    return true;
}

// ---- MG-403 theme ----

void StudioShell::applyTheme(roll::Theme t) {
    theme_ = t;
    if (trackManager_) trackManager_->setTheme(t);
    if (roll_ && rollEditor_) roll_->setTrackPalette(roll::TrackPalette::builtin(), t, &rollEditor_->layers());
    for (ArrangementTimelineView* tl : {arrangeTimeline_.data(), editTimeline_.data()})
        if (tl) tl->setTheme(t);
}

// ---- MG-402 responsive layout ----

namespace {
Qt::DockWidgetArea qtArea(shell::PanelArea a) {
    switch (a) {
        case shell::PanelArea::Left: return Qt::LeftDockWidgetArea;
        case shell::PanelArea::Right: return Qt::RightDockWidgetArea;
        case shell::PanelArea::Bottom: return Qt::BottomDockWidgetArea;
    }
    return Qt::LeftDockWidgetArea;
}
QString areaWord(shell::PanelArea a) {
    switch (a) {
        case shell::PanelArea::Left: return QObject::tr("left");
        case shell::PanelArea::Right: return QObject::tr("right");
        case shell::PanelArea::Bottom: return QObject::tr("bottom");
    }
    return {};
}
QString joinAreas(const std::vector<shell::PanelArea>& as) {
    QStringList words;
    for (auto a : as) words << areaWord(a);
    return words.join(QStringLiteral(", "));
}
}  // namespace

std::vector<QDockWidget*> StudioShell::openDocksIn(shell::PanelArea a) const {
    // Catalog docks only (the MG-399 consolidated docks are never shown in this shell); floating docks are not in an area.
    std::vector<QDockWidget*> out;
    for (const auto& p : shell::panelCatalog()) {
        auto* d = w_->findChild<QDockWidget*>(QString::fromUtf8(p.dock.data(), int(p.dock.size())));
        if (d && !d->isHidden() && !d->isFloating() && w_->dockWidgetArea(d) == qtArea(a)) out.push_back(d);
    }
    return out;
}

int StudioShell::areaExtent(shell::PanelArea a) const {
    QRect r;
    // Only docks actually laid out in the window (tabbed-behind and not yet shown docks keep stale geometry).
    for (QDockWidget* d : openDocksIn(a))
        if (d->isVisible() && !d->visibleRegion().isEmpty()) r = r.united(d->geometry().intersected(w_->rect()));
    if (r.isNull()) return foldExtent_[static_cast<std::size_t>(a)];
    return a == shell::PanelArea::Bottom ? r.height() : r.width();
}

void StudioShell::foldArea(shell::PanelArea a, shell::FoldMode mode) {
    const auto docks = openDocksIn(a);
    shell::AreaFold f;
    f.mode = mode;
    if (!docks.empty()) foldExtent_[static_cast<std::size_t>(a)] = areaExtent(a);
    for (QDockWidget* d : docks) {
        f.panels.push_back(d->objectName().toStdString());
        if (d->isVisible() && !d->visibleRegion().isEmpty()) f.front.push_back(d->objectName().toStdString());
    }
    for (QDockWidget* d : docks) d->hide();
    fold_.at(a) = std::move(f);
    saveFoldState();
    refreshFoldActions();
}

void StudioShell::unfoldArea(shell::PanelArea a) {
    const shell::AreaFold f = fold_.at(a);
    fold_.at(a) = {};
    std::vector<QDockWidget*> shown;
    for (const auto& name : f.panels)
        if (auto* d = w_->findChild<QDockWidget*>(QString::fromStdString(name))) {
            d->show();
            shown.push_back(d);
        }
    for (const auto& name : f.front)
        if (auto* d = w_->findChild<QDockWidget*>(QString::fromStdString(name))) d->raise();
    saveFoldState();
    refreshFoldActions();
}

void StudioShell::toggleFold(shell::PanelArea a) {
    if (fold_.folded(a)) {
        // The musician brings back an automatically folded area: it stays until the window has room for every area.
        if (fold_.at(a).mode == shell::FoldMode::Automatic) pinned_[static_cast<std::size_t>(a)] = true;
        unfoldArea(a);
    } else {
        foldArea(a, shell::FoldMode::User);
    }
}

void StudioShell::toggleFocusEditor() {
    bool anyOpen = false;
    for (auto a : shell::kPanelAreas) anyOpen = anyOpen || (!fold_.folded(a) && !openDocksIn(a).empty());
    if (anyOpen) {
        for (auto a : shell::kPanelAreas)
            if (!fold_.folded(a) && !openDocksIn(a).empty()) foldArea(a, shell::FoldMode::User);
    } else {
        for (auto a : shell::kPanelAreas)
            if (fold_.at(a).mode == shell::FoldMode::User) unfoldArea(a);  // automatic folds follow the window size
    }
}

void StudioShell::unfoldForPanel(const QString& dockName) {
    QString name = dockName;
    if (const auto r = shell::redirectFor(dockName.toStdString())) name = QString::fromUtf8(r->mergedDock.data(), int(r->mergedDock.size()));
    for (auto a : shell::kPanelAreas) {
        const auto& f = fold_.at(a);
        auto* d = w_->findChild<QDockWidget*>(name);
        if (f.mode == shell::FoldMode::None) {
            // MG-406: an open area holding a panel the person asked for is never folded away by a pending automatic fit.
            if (d && !d->isFloating() && w_->dockWidgetArea(d) == qtArea(a)) pinned_[static_cast<std::size_t>(a)] = true;
            continue;
        }
        const bool listed = std::find(f.panels.begin(), f.panels.end(), name.toStdString()) != f.panels.end();
        if (listed || (d && !d->isFloating() && w_->dockWidgetArea(d) == qtArea(a))) {
            if (f.mode == shell::FoldMode::Automatic) pinned_[static_cast<std::size_t>(a)] = true;
            unfoldArea(a);
        }
    }
}

void StudioShell::saveFoldState() {
    auto s = settings();
    const QString key = QString::fromStdString(shell::foldSettingKey(workspace(), level()));
    if (fold_.anyFolded()) s->setValue(key, QString::fromStdString(shell::encodeFoldState(fold_)));
    else s->remove(key);
    s->sync();
}

void StudioShell::loadFoldState() {
    auto s = settings();
    const QString text = s->value(QString::fromStdString(shell::foldSettingKey(workspace(), level()))).toString();
    const auto saved = text.isEmpty() ? std::optional<shell::FoldState>{} : shell::decodeFoldState(text.toStdString());
    fold_ = {};
    if (saved) {
        for (auto a : shell::kPanelAreas) {
            const shell::AreaFold f = saved->at(a);
            if (f.mode == shell::FoldMode::None) continue;
            const auto docks = openDocksIn(a);
            for (QDockWidget* d : docks) d->hide();
            fold_.at(a) = f;
            if (fold_.at(a).panels.empty())  // nothing remembered: bring back what the layout showed
                for (QDockWidget* d : docks) fold_.at(a).panels.push_back(d->objectName().toStdString());
        }
    }
    refreshFoldActions();
}

void StudioShell::refreshFoldActions() {
    for (const auto& c : shell::foldCommands()) {
        auto* a = w_->findChild<QAction*>(QString::fromLatin1(c.id.data(), qsizetype(c.id.size())));
        if (!a) continue;
        bool on = false;
        if (c.area) {
            on = fold_.folded(*c.area);
        } else {
            on = fold_.anyFolded();
            for (auto area : shell::kPanelAreas) on = on && (fold_.folded(area) || openDocksIn(area).empty());
        }
        a->setChecked(on);
    }
}

void StudioShell::defaultEditSplitter() {
    if (editSplitter_) editSplitter_->setSizes({140, 10000, 90, 90});
}

void StudioShell::applyEditSplitter() {
    if (!editSplitter_) return;
    auto s = settings();
    const QByteArray saved = s->value(QString::fromStdString(shell::editSplitterSettingKey(level()))).toByteArray();
    if (saved.isEmpty() || !editSplitter_->restoreState(saved)) defaultEditSplitter();
    editSplitter_->setCollapsible(editSplitterRollIndex(), false);  // a restored state never makes the roll collapsible
}

void StudioShell::saveEditSplitter() {
    if (!editSplitter_) return;
    auto s = settings();
    s->setValue(QString::fromStdString(shell::editSplitterSettingKey(level())), editSplitter_->saveState());
    s->sync();
}

bool StudioShell::eventFilter(QObject* watched, QEvent* event) {
    if (watched == w_ && (event->type() == QEvent::Resize || event->type() == QEvent::Show) && fitTimer_) fitTimer_->start();
    return QObject::eventFilter(watched, event);
}

void StudioShell::fitToWindow() {
    if (!w_->isVisible()) return;
    shell::FitInput in;
    in.windowWidth = w_->width();
    in.windowHeight = w_->height();
    in.chromeHeight = (w_->menuBar() ? w_->menuBar()->height() : 0) + (header_ ? header_->height() : 0) +
                      (w_->statusBar() && w_->statusBar()->isVisible() ? w_->statusBar()->height() : 0);
    for (auto a : shell::kPanelAreas) {
        const std::size_t i = static_cast<std::size_t>(a);
        const bool open = fold_.folded(a) || !openDocksIn(a).empty();
        in.areas[i] = shell::AreaExtent{open, areaExtent(a), pinned_[i]};
    }
    // Room for every area again: automatic folding may act on all areas from now on.
    if (shell::centreFits(in, {in.areas[0].visible, in.areas[1].visible, in.areas[2].visible})) pinned_ = {};
    const auto toFold = shell::autoFoldPlan(in, fold_);
    for (auto a : toFold) foldArea(a, shell::FoldMode::Automatic);
    if (!toFold.empty()) {
        w_->statusBar()->showMessage(tr("Panels folded to keep the editor usable in this window size: %1. View > Panel areas brings them back.")
                                         .arg(joinAreas(toFold)));
        return;
    }
    const auto toUnfold = shell::autoUnfoldPlan(in, fold_);
    for (auto a : toUnfold) unfoldArea(a);
    if (!toUnfold.empty()) w_->statusBar()->showMessage(tr("Panels unfolded now that the window has room: %1.").arg(joinAreas(toUnfold)));
}

}  // namespace mg::gui
