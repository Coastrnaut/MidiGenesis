#include "studio_shell.h"
#include "project_header_bar.h"
#include "context_inspector.h"
#include "notification_area.h"
#include "offline_fallback_panel.h"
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
    d->setWidget(content);
    d->setAccessibleName(title);
    w->addDockWidget(area, d);
    return d;
}
CommandSource triggerSource() {
    return qobject_cast<QMenu*>(QApplication::activePopupWidget()) ? CommandSource::Menu : CommandSource::Shortcut;
}
}  // namespace

StudioShell::StudioShell(MainWindow* window) : QObject(window), w_(window) {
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
    // MG-396: the one transport bar of every workspace (outside the pages, so view changes never touch it).
    transportBar_ = new GlobalTransportBar(w_, header_);
    connect(transportBar_, &GlobalTransportBar::playheadMoved, this, [this](qint64 tick) { (void)playhead_.setTick(static_cast<Tick>(tick)); });
    row->addWidget(transportBar_);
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
    // MG-395 (Professional level): the arrangement timeline above the roll, a second read-only view over the document
    // sharing the selection and playhead with the Arrange workspace.
    editTimeline_ = new ArrangementTimelineView(w_->document(), layered);
    editTimeline_->setObjectName(QStringLiteral("editTimeline"));
    editTimeline_->setSelectionModel(&selection_);
    editTimeline_->setPlayhead(&playhead_);
    editTimeline_->setMaximumHeight(180);
    editTimeline_->hide();
    col->addWidget(editTimeline_);
    auto* rollRow = new QHBoxLayout;
    rollRow->setSpacing(0);
    roll_ = new LayeredRollWidget(layered);
    roll_->setAccessibleName(tr("Layered piano roll"));
    keys_ = new PianoKeyboardWidget(layered);
    keys_->attachRoll(roll_);
    audition_ = std::make_unique<TransportAuditionOutput>(w_->keyAuditioner());
    keys_->setAuditionOutput(audition_.get());
    rollRow->addWidget(keys_);
    rollRow->addWidget(roll_, 1);
    col->addLayout(rollRow, 1);
    // MG-395 (Professional level): velocity and controller/expression lanes under the roll (MG-423/MG-424); they edit
    // through the roll's edit path (one undo step per gesture).
    velocity_ = new VelocityLaneWidget(layered);
    velocity_->attachRoll(roll_);
    velocity_->setAuditionOutput(audition_.get());
    velocity_->hide();
    col->addWidget(velocity_);
    expression_ = new ExpressionLaneWidget(layered);
    expression_->attachRoll(roll_);
    expression_->hide();
    col->addWidget(expression_);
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
    connect(manager, &TrackManagerPanel::layersChanged, this, [this] {
        if (rollEditor_) rollEditor_->setLayers(layers_);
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
    for (const char* name : {"dockTrackManager", "dockSectionEdit", "dockHarmonyLane", "dockMotifLane", "dockEnergyCurve", "dockInspector",
                             "dockNotifications"})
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
    // MG-462: offline continuation of failed provider work, offered in the AI composer and chosen only by the person.
    {
        auto* fallback = new OfflineFallbackPanel(
            [this]() -> ws::WorkspaceStore* {
                auto* svc = w_->document() ? w_->document()->workspaceService() : nullptr;
                return svc ? &svc->store() : nullptr;
            },
            composer);
        fallback->setProperty("mgTab", QStringLiteral("offline_fallback"));
        composer->addTab(fallback, tr("Offline fallback"));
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
    w_->setPanelRedirect([this](const QString& name) { return redirectPanel(name); });
}

bool StudioShell::redirectPanel(const QString& oldDock) {
    const auto r = shell::redirectFor(oldDock.toStdString());
    if (!r) return false;
    auto* merged = w_->findChild<QDockWidget*>(QString::fromUtf8(r->mergedDock.data(), int(r->mergedDock.size())));
    auto* tabs = merged ? qobject_cast<QTabWidget*>(merged->widget()) : nullptr;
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
    if (editTimeline_) editTimeline_->setVisible(pro);
    if (velocity_) velocity_->setVisible(pro);
    if (expression_) expression_->setVisible(pro);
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
    onViewState();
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

}  // namespace mg::gui
