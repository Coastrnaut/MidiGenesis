#include "studio_shell.h"

#include "midigenesis/shell/synced_open_notice.h"

#include "marked_tabs.h"
#include "ai_verb_panel.h"
#include "brief_editor.h"
#include "candidate_flow_panel.h"
#include "ai_connection.h"
#include "consentdialog.h"
#include "ai_connection_flow.h"
#include "online_offer_store.h"
#include "guided_tour.h"
#include "panel_help.h"
#include "start_screen.h"
#include "midigenesis/shell/start_screen.h"
#include "midigenesis/shell/word_glossary.h"
#include <QPlainTextEdit>
#include "role_views_host.h"
#include "studio_pages.h"
#include "panels_tab.h"
#include "review_hub.h"
#include "review_hub_wiring.h"
#include "roll_resize_bar.h"
#include "level_presenter.h"
#include "settings_window.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/shell/review_hub.h"
#include "midigenesis/shell/settings_catalog.h"
#include "command_palette.h"
#include "palette_routes.h"
#include <QTreeWidget>
#include "region_lock_panel.h"
#include "arrangement_template_panel.h"
#include "agent_overlay_panel.h"
#include "timeline_compare_panel.h"
#include <QFrame>
#include "task_event_strip.h"
#include "aux_window.h"
#include "project_header_bar.h"
#include "context_inspector.h"
#include "focus_recovery.h"
#include "notification_area.h"
#include "offline_fallback_panel.h"
#include "provider_handoff_dialog.h"
#include "cost_token_panel.h"
#include "factory_panel.h"
#include "factory_run_page.h"
#include "midigenesis/qt/factory_cli_route.h"
#include "accessible_alerts.h"
#include "ai_connection_wiring.h"

#include "ai_song_flow.h"
#include "composer_session.h"
#include <QDir>
#include <QPointer>
#include <QThread>
#include <optional>
#include "approval_inbox_panel.h"
#include "compare_dock.h"
#include "quick_start_wizard.h"
#include "new_song_folder.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "brief_panel.h"
#include "composer_tabs.h"
#include "inline_correction_panel.h"
#include "next_action_card.h"
#include "plan_card_panel.h"
#include "plan_editor_panel.h"
#include "prompt_history_panel.h"
#include "promotion_notice.h"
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
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>

#include <QDockWidget>
#include <QEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <QScrollArea>
#include <QTimer>
#include <QToolButton>
#include "keymap.h"
#include <algorithm>
#include <memory>
#include <utility>

#include "accessible_naming.h"
#include "editors.h"
#include "energy_curve_panel.h"
#include "energy_candidate_box.h"  // MG-1679
#include "instrument_preview.h"  // MG-1658
#include "audio_level_view.h"  // MG-1658
#include "global_transport_bar.h"
#include "midigenesis/shell/transport_bar.h"
#include "expression_lane.h"
#include "harmony_lane_panel.h"
#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/consolidation.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"
#include <QCryptographicHash>
#include <QFileInfo>
#include "motif_lane_panel.h"
#include "album_panel.h"  // MG-1414
#include "boundary_cadence_panel.h"  // MG-3030
#include "punch_join_panel.h"        // MG-3030
#include "ab_audition_controller.h"
#include "finding_audition_panel.h"  // MG-3794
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
#include "ai_new_song_window.h"
#include "factory_ask_view.h"
#include "factory_batch_close.h"
#include "factory_batch_notice.h"
#include "factory_batch_strip.h"
#include "midigenesis/workspace/approval_author.h"
#include "develop_idea_panel.h"
#include "timeline_view.h"
#include "midigenesis/qt/usersettings.h"
#include "midigenesis/qt/studio_profile.h"

namespace mg::gui {

using shell::CommandSource;
using shell::Workspace;

namespace {
// MG-1076 FR-005: a scroll area whose minimum height is one row of its content (the given control plus the
// content's margins), so a focused control in it can always be scrolled fully into view at any text size.
class RowScrollArea : public QScrollArea {
public:
    RowScrollArea(QWidget* row, QWidget* parent) : QScrollArea(parent), row_(row) {}
    QSize minimumSizeHint() const override {
        QSize m = QScrollArea::minimumSizeHint();
        if (!row_) return m;
        int margins = 0;
        if (widget() && widget()->layout()) {
            const QMargins cm = widget()->layout()->contentsMargins();
            margins = cm.top() + cm.bottom();
        }
        m.setHeight(row_->sizeHint().height() + margins + 2 * frameWidth());
        return m;
    }

private:
    QPointer<QWidget> row_;
};
[[maybe_unused]] QString wsLabel(Workspace w) { return QString::fromUtf8(shell::workspaceLabel(w).data(), int(shell::workspaceLabel(w).size())); }
QString wsAction(Workspace w) { return QString::fromStdString(shell::workspaceActionId(w)); }
QString pgLabel(shell::StudioPage p) { return QString::fromUtf8(shell::pageLabel(p).data(), int(shell::pageLabel(p).size())); }
QString pgId(shell::StudioPage p) { return QString::fromUtf8(shell::pageId(p).data(), int(shell::pageId(p).size())); }
QMenu* menuTitled(QMainWindow* w, const QString& title) {
    for (QAction* a : w->menuBar()->actions())
        if (a->menu() && a->menu()->title().remove(QLatin1Char('&')) == title) return a->menu();
    return nullptr;
}
// Named menu command of the shell (`mg_repo_check ux-gui-inventory` reads the literal name argument).
QAction* shellAction(QMenu* menu, const char* name, const QString& text) {
    QAction* a = menu->addAction(text);
    a->setObjectName(QString::fromLatin1(name));
    return a;
}
// Named dock of the shell (`mg_repo_check ux-gui-inventory` reads the literal name argument).
// MG-3030: whether a QMainWindow::saveState() names a dock (QDataStream writes object names as UTF-16, big endian).
bool stateNamesDock(const QByteArray& state, const QString& name) {
    QByteArray utf16;
    for (QChar c : name) {
        utf16.append(char(c.unicode() >> 8));
        utf16.append(char(c.unicode() & 0xff));
    }
    return state.contains(utf16);
}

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
// The editor tabs are at least as tall as the tools in their corner need (MG-2495 FR-004: the tools stand in the tab row).
// The style puts a corner widget just above the pane, whose frame overlaps the tab row, so the row grows by that overlap too.
// The row grows with the text size instead of the tools being cut to the row (MG-534 clip scan: at 150 % the tools need
// 25 px and a row-high cap left them 22 px).
class CornerFitTabBar final : public QTabBar {
public:
    using QTabBar::QTabBar;
    QSize tabSizeHint(int index) const override {
        QSize s = QTabBar::tabSizeHint(index);
        auto* tabs = qobject_cast<QTabWidget*>(parentWidget());
        if (QWidget* corner = tabs ? tabs->cornerWidget(Qt::TopRightCorner) : nullptr) {
            const int overlap = style()->pixelMetric(QStyle::PM_TabBarBaseOverlap, nullptr, tabs);
            s.setHeight(std::max(s.height(), corner->sizeHint().height() + overlap));
        }
        return s;
    }
    void setAtLeast(int h) {
        if (h <= atLeast_) return;
        atLeast_ = h;
        updateGeometry();
    }
    QSize sizeHint() const override {
        QSize s = QTabBar::sizeHint();
        s.setHeight(std::max(s.height(), atLeast_));
        return s;
    }
    QSize minimumSizeHint() const override {
        QSize s = QTabBar::minimumSizeHint();
        s.setHeight(std::max(s.height(), atLeast_));
        return s;
    }

private:
    int atLeast_ = 0;
};

class EditTabs final : public QTabWidget {
public:
    explicit EditTabs(QWidget* parent) : QTabWidget(parent), bar_(new CornerFitTabBar(this)) {
        bar_->setObjectName(QStringLiteral("editViewsTabBar"));
        bar_->setDrawBase(false);  // as QTabWidget sets up its own tab bar
        setTabBar(bar_);
    }

protected:
    bool event(QEvent* e) override {
        const bool done = QTabWidget::event(e);
        if (e->type() == QEvent::LayoutRequest) fitCorner();
        return done;
    }
    void resizeEvent(QResizeEvent* e) override {
        QTabWidget::resizeEvent(e);
        fitCorner();
    }
    void showEvent(QShowEvent* e) override {
        QTabWidget::showEvent(e);
        fitCorner();
    }

private:
    // The macOS style can position the corner above the tab row after a layout.
    void fitCorner() {
        QWidget* corner = cornerWidget(Qt::TopRightCorner);
        if (!corner || !corner->isVisible()) return;
        const int missing = corner->minimumSizeHint().height() - corner->height();
        if (missing > 0) bar_->setAtLeast(bar_->height() + missing);
        if (corner->y() < 0) corner->move(corner->x(), 0);
    }

    CornerFitTabBar* bar_;
};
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
    studioPages_ = new StudioPages(this);  // MG-596 page seam (before the pages so the Review sections register)
    buildHeader();
    pages_ = new QStackedWidget(central_);
    pages_->setObjectName(QStringLiteral("workspacePages"));
    pages_->setAccessibleName(tr("Studio page"));
    // MG-596: four task pages over the five workspaces; Analyze and History are sections of the one Review page.
    pageWidgets_.resize(shell::kWorkspaces.size(), nullptr);
    composePage_ = new SimpleComposePage(w_, nullptr);  // MG-394 offline first-song flow, beside the AI card on Create
    developIdea_ = new DevelopIdeaPanel(w_, nullptr);   // MG-1075 develop an imported idea, under the Compose page
    pageWidgets_[0] = buildCreatePage();
    pageWidgets_[1] = buildEditPage(legacy);
    pageWidgets_[2] = buildArrangePage();
    pageWidgets_[3] = pageWidgets_[4] = buildReviewPage();
    for (shell::StudioPage p : shell::kStudioPages) {
        QWidget* pw = pageWidgets_[static_cast<std::size_t>(shell::workspaceForPage(p))];
        pw->setAccessibleName(tr("%1 page").arg(pgLabel(p)));
        pages_->addWidget(pw);
    }
    // MG-597: the top-level stack holds the Studio pages and the Panels tab; switching changes the view only.
    topStack_ = new QStackedWidget(central_);
    topStack_->setObjectName(QStringLiteral("topLevelStack"));
    topStack_->setAccessibleName(tr("Studio or Panels"));
    topStack_->addWidget(pages_);
    panelsTab_ = new PanelsTab(w_, topStack_);
    topStack_->addWidget(panelsTab_);
    topStack_->setCurrentWidget(pages_);
    connect(panelsTab_, &PanelsTab::showOnPageRequested, this, [this](const QString& dock) { showPanelOnPage(dock); });
    central_->addWidget(header_);
    central_->addWidget(topStack_);
    central_->setStretchFactor(1, 1);
    w_->setCentralWidget(central_);
    buildShellDocks();  // MG-395
    consolidateDocks();  // MG-399
    buildReviewHub();    // MG-596 x MG-600: the Review page's content (adopts the review docks' contents and pages)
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
    {
        setConnectionFlow(makeStudioConnectionFlow(ai));
        // MG-2576 (T015): the settings AI section starts the same connect flow as File > Connect AI.
        if (auto* wiring = w_->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly))
            wiring->setConnectAi([self = QPointer<StudioShell>(this)] {
                if (self) (void)self->connectAi(mg::ai::ConnectEntry::SettingsAiSection);
            });
    }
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
    connect(viewSave_, &QTimer::timeout, this, [this] {
        if (w_->document()->heldWhileClosing()) viewSave_->start();  // MG-5402: later
        else (void)saveViewSession();
    });
    connect(w_->document(), &StudioDocument::projectOpened, this, [this] {
        recordRecentSong();  // MG-586: the start screen's recent songs
        viewReady_ = false;
        showAllTracks();  // the project's own saved view follows
        if (restored_) (void)restoreViewSession();  // later opens; the first one runs after restoreState()
    });
    connect(w_->document(), &StudioDocument::songLoaded, this, &StudioShell::showAllTracks);
    // MG-2211: a view counts for Alt+Left once the person has rested on it.
    viewRest_ = new QTimer(this);
    viewRest_->setSingleShot(true);
    viewRest_->setInterval(600);
    connect(viewRest_, &QTimer::timeout, this, [this] { viewHistory_.visit(shownPlace()); });
    connect(w_->document(), &StudioDocument::projectOpened, this, &StudioShell::restartViewHistory);
    connect(w_->document(), &StudioDocument::songLoaded, this, &StudioShell::restartViewHistory);
    if (rollEditor_) connect(rollEditor_.get(), &LayeredRollEditor::activeTrackShown, this, &StudioShell::noteViewChange);
    restartViewHistory();
    if (roll_) connect(roll_, &LayeredRollWidget::viewportChanged, this, [this] {
        scheduleViewSave();
        if (!roll_->followScrolling()) noteViewChange();
    });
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
    // MG-1076: focus is never left null or on a hidden control of this window (contracts/focus-recovery.md).
    focusRecovery_ = new FocusRecovery(
        w_, [this]() -> QWidget* { return topStack_ && topStack_->currentWidget() == pages_ ? pages_->currentWidget() : nullptr; },
        [this] { return centreEditor(); });
    new FactoryBatchNotice(w_, [self = QPointer<StudioShell>(this)] { return self ? self->userSettings() : nullptr; });  // MG-4850
}

FocusRecovery* StudioShell::focusRecovery() const { return focusRecovery_.data(); }

QWidget* StudioShell::centreEditor() const {
    QWidget* c = nullptr;
    switch (workspace()) {
        case Workspace::Compose: c = composePage_ ? composePage_->promptEdit() : nullptr; break;
        case Workspace::Edit: c = roll_.data(); break;
        case Workspace::Arrange: c = arrangeTimeline_.data(); break;
        default: break;
    }
    return FocusRecovery::usable(c) ? c : FocusRecovery::firstTabControl(page(workspace()));
}

StudioShell::~StudioShell() {
    delete focusRecovery_.data();  // MG-1076: its page lookups use this shell
    if (panelsTab_) panelsTab_->returnAll();  // MG-597: a panel in the Panels tab goes back before the window closes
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
    if (roll_) roll_->setAuditionOutput(nullptr);
    if (inspector_) inspector_->detachSelection();  // MG-398: the dock may outlive the shell's shared selection
    if (velocity_) velocity_->setAuditionOutput(nullptr);
    rollEditor_.reset();
    if (w_ && w_->presentation())
        for (auto id : views_) w_->presentation()->model().detachView(id);
}

std::unique_ptr<QSettings> StudioShell::settings() const {
    const QString f = w_->opt_.settingsFile;
    return qt::openUserSettings(f);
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
    // MG-1315: a song kept in a synchronised folder or on a network share is warned about once per session; the first
    // song may have been opened before this window part existed.
    connect(w_->document(), &StudioDocument::projectOpened, this, &StudioShell::noticeSyncedLocation);
    noticeSyncedLocation();
    banner_ = new NotificationBanner(notifications_, header_);
    column->addWidget(banner_);
    auto* rowHost = new QWidget(header_);
    column->addWidget(rowHost);
    auto* row = new QHBoxLayout(rowHost);
    row->setContentsMargins(6, 4, 6, 0);
    // MG-597: the top-level tabs Studio | Panels (Ctrl+Tab or one click), left of the page tabs.
    topTabs_ = new QTabBar(header_);
    topTabs_->setObjectName(QStringLiteral("studioPanelsTabs"));
    topTabs_->setAccessibleName(tr("Studio and Panels"));
    topTabs_->setAccessibleDescription(tr("Ctrl+Tab switches between the Studio pages and the Panels tab"));
    topTabs_->setExpanding(false);
    topTabs_->setDrawBase(true);
    topTabs_->addTab(tr("Studio"));
    topTabs_->addTab(tr("Panels"));
    // MG-1707: each main label's tooltip begins with its studio glossary definition; the shortcut hint follows.
    topTabs_->setTabToolTip(0, QString::fromStdString(shell::glossaryTooltip("Studio", "(Ctrl+Tab switches)")));
    topTabs_->setTabToolTip(1, QString::fromStdString(shell::glossaryTooltip("Panels", "(Ctrl+Tab switches)")));
    topTabs_->setAccessibleTabName(0, tr("Studio tab"));
    topTabs_->setAccessibleTabName(1, tr("Panels tab"));
    connect(topTabs_, &QTabBar::currentChanged, this, [this](int i) {
        if (syncingTop_ || i < 0) return;
        (void)showTopTab(i == 1 ? shell::TopTab::Panels : shell::TopTab::Studio, CommandSource::Button);
    });
    row->addWidget(topTabs_);
    row->addSpacing(4);
    tabs_ = new QTabBar(header_);
    // MG-596: the page tabs (stable object name from MG-393): Create, Edit, Arrange, Review.
    tabs_->setObjectName(QStringLiteral("workspaceTabs"));
    tabs_->setAccessibleName(tr("Studio pages"));
    tabs_->setExpanding(false);
    tabs_->setUsesScrollButtons(true);  // MG-597: with the Studio / Panels tabs beside them the row still fits 1280 px
    tabs_->setDrawBase(true);
    for (shell::StudioPage p : shell::kStudioPages) {
        const int i = tabs_->addTab(pgLabel(p));
        tabs_->setTabData(i, pgId(p));
        const QString hint = p == shell::StudioPage::Review ? tr("(Ctrl+4; Ctrl+5 opens Review > History)")
                                                            : tr("(Ctrl+%1)").arg(shell::pageDigit(p));
        tabs_->setTabToolTip(i, QString::fromStdString(shell::glossaryTooltip(shell::pageLabel(p), hint.toStdString())));  // MG-1707
        tabs_->setAccessibleTabName(i, tr("%1 page").arg(pgLabel(p)));
    }
    connect(tabs_, &QTabBar::currentChanged, this, [this](int i) {
        if (syncingTabs_ || i < 0) return;
        const auto p = shell::kStudioPages[static_cast<std::size_t>(i)];
        if (shell::pageForWorkspace(workspace()) == p) return;
        switchTo(shell::workspaceForPage(p), CommandSource::Button);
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
    levelToggle_->setToolTip(QString::fromStdString(shell::glossaryTooltip("Professional", "(Ctrl+Shift+L); the song stays as it is")));  // MG-1707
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
    editViews_ = new EditTabs(page);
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
    roll_->setPresentPrivateMarks([w = w_] { return w->document() ? w->document()->presentPrivateMarks() : PrivateMarks{}; },
                                  [w = w_] { return w->document() ? w->document()->openedSongNumber() : 0; });  // MG-4303
    roll_->setAccessibleName(tr("Layered piano roll"));
    keys_ = new PianoKeyboardWidget(rollHost);
    keys_->attachRoll(roll_);
    // MG-4489: the layered roll's keys sound with its own active track, not the single-track roll's.
    audition_ = std::make_unique<TransportAuditionOutput>(w_->keyAuditioner(), [this] { return rollEditor_ ? rollEditor_->layers().active() : StableId{0}; });
    keys_->setAuditionOutput(audition_.get());
    roll_->setAuditionOutput(audition_.get());  // MG-1560: heard only when switched on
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
        (void)selection_.selectTrack(id);  // MG-1076 FR-006: the activated track is the one the inspector edits
    });
    // MG-4519: Alt+Up/Down in either roll of this window moves the inspector, the timeline and the Tracks row with it.
    connect(roll_, &LayeredRollWidget::activeTrackChanged, this, &StudioShell::followRollTrack);
    if (auto* single = w_->pianoRoll()) connect(single, &PianoRollWidget::activeTrackChanged, this, &StudioShell::followRollTrack);
    // MG-2495: resize with clicks only. In the tab row, so the roll keeps its height; only for the layered roll. Set before
    // the tabs are added, so the tab bar sizes its tabs to it (EditTabBar).
    auto* resizeBar = new RollResizeBar(roll_, editViews_);
    editViews_->setCornerWidget(resizeBar, Qt::TopRightCorner);
    resizeBar->setVisible(false);
    connect(editViews_, &QTabWidget::currentChanged, resizeBar, [this, resizeBar, layered] {
        resizeBar->setVisible(editViews_->currentWidget() == layered);
    });
    editViews_->addTab(layered, tr("Layered roll"));
    if (legacyEditors) {
        legacyEditors->setParent(editViews_);
        editViews_->addTab(legacyEditors, tr("Single-track roll"));
    }
    resizeBar->setVisible(editViews_->currentWidget() == layered);
    // MG-4986: remember which roll tab was shown last; another tab keeps it.
    connect(editViews_, &QTabWidget::currentChanged, this, [this, layered, legacyEditors] {
        QWidget* now = editViews_->currentWidget();
        if (now == layered) singleRollInFront_ = false;
        else if (legacyEditors && now == legacyEditors) singleRollInFront_ = true;
    });
    // MG-2161 FR-008: a refusal of the roll (a lock, a changed active track) is also readable without a screen reader.
    connect(roll_, &LayeredRollWidget::editRefused, this, [this](const QString&, const QString& message) {
        if (w_->statusBar()) w_->statusBar()->showMessage(message);
    });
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

QWidget* StudioShell::buildCreatePage() {
    // MG-596: Create puts the AI song flow first (the MG-592 Compose with AI flow, the same entry the MG-586 start screen
    // uses): a compact card on top, the offline form under it. The card adds no width to the page (docks beside the
    // page keep their room at 1280x720). Showing the card contacts nothing; the flow asks before any request.
    auto* page = new QWidget(pages_);
    page->setObjectName(QStringLiteral("createPage"));
    auto* column = new QVBoxLayout(page);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    auto* card = new QFrame(page);
    card->setObjectName(QStringLiteral("createAiCard"));
    card->setAccessibleName(tr("Compose with AI"));
    card->setAccessibleDescription(tr("Describe the song, review the plan the AI proposes, then approve what it writes. Nothing "
                                      "is sent until you connect and agree. The form below composes offline."));
    card->setFrameShape(QFrame::StyledPanel);
    card->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Maximum);  // never widens the page
    auto* row = new QHBoxLayout(card);
    auto* texts = new QVBoxLayout;
    auto* title = new QLabel(tr("<b>Compose with AI</b> (recommended): describe the song, review the AI's plan, approve what it "
                                "writes. Or use the offline form below."), card);
    title->setObjectName(QStringLiteral("createAiTitle"));
    title->setWordWrap(true);
    title->setMinimumWidth(1);
    texts->addWidget(title);
    createAiWords_ = new QLabel(card);
    createAiWords_->setObjectName(QStringLiteral("createAiConnection"));
    createAiWords_->setWordWrap(true);
    createAiWords_->setMinimumWidth(1);
    createAiWords_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    texts->addWidget(createAiWords_);
    row->addLayout(texts, 1);
    auto* go = new QPushButton(tr("Compose with AI"), card);
    go->setObjectName(QStringLiteral("createComposeWithAi"));
    go->setAccessibleName(tr("Compose with AI (recommended)"));
    go->setToolTip(tr("Opens the AI composer on its first step; nothing is sent until you agree"));
    connect(go, &QPushButton::clicked, this, [this] { (void)composeWithAi(); });
    row->addWidget(go, 0, Qt::AlignVCenter);
    column->addWidget(card);
    composePage_->setParent(page);
    column->addWidget(composePage_, 1);
    // MG-1075: the panel sits in a scroll area so the Compose page keeps its minimum size (1280x720, 150/200% scale).
    // MG-1076 FR-005: its minimum is one row of its buttons, so a focused control can be scrolled fully into view
    // (with a one-pixel minimum the area was squeezed to one pixel under the form).
    auto* developScroll = new RowScrollArea(developIdea_->importButton(), page);
    developScroll->setObjectName(QStringLiteral("developScroll"));
    developScroll->setWidgetResizable(true);
    developScroll->setFrameShape(QFrame::NoFrame);
    developScroll->setWidget(developIdea_);
    column->addWidget(developScroll);
    QWidget::setTabOrder(go, composePage_->promptEdit());
    exposeLabelTextTree(card);
    refreshCreateCard();
    return page;
}

void StudioShell::refreshCreateCard() {
    if (!createAiWords_) return;
    const auto& p = *offer_;
    const auto& a = p.announcements();
    const std::string provider = p.target() ? p.target()->name : std::string();
    createAiWords_->setText(QString::fromStdString(shell::connectionStateText(p.mode(), provider, false, a.empty() ? std::string() : a.back().message)));
}

QWidget* StudioShell::buildReviewPage() {
    // MG-596 (owner decision 2026-12-02): one Review page. Its content is the MG-600 Review hub (built in the constructor
    // once the docks it adopts exist); the Round 3 Analyze and History pages become the hub's Summary and Versions views
    // (adoptPages), so Analyze is the hub's non-History sections and History its History section (Ctrl+5).
    auto* page = new QWidget(pages_);
    page->setObjectName(QStringLiteral("reviewPage"));
    reviewLayout_ = new QVBoxLayout(page);
    reviewLayout_->setContentsMargins(0, 0, 0, 0);
    QWidget* analyze = buildAnalyzePage();
    QWidget* history = buildHistoryPage();
    for (QWidget* w : {analyze, history}) {
        w->setParent(page);
        w->hide();  // adopted by the hub right after the docks exist
    }
    return page;
}

void StudioShell::buildReviewHub() {
    // The window does not know this shell yet (constructor): hand the hub the shell's settings so the chosen section
    // (ui/review/section) is stored and restored (MG-600 follow-up 2026-12-02).
    ReviewHubWiringOptions options;
    options.adoptPages = true;
    options.prefs = [self = QPointer<StudioShell>(this)]() -> std::unique_ptr<QSettings> { return self ? self->settings() : nullptr; };
    auto* hub = mg::gui::buildReviewHub(w_, pageWidgets_[static_cast<std::size_t>(Workspace::Analyze)], std::move(options));
    reviewHub_ = hub;
    // The hub sits in a frameless scroll area (as the docks, MG-402/MG-534): its sections never force the window past
    // 1280x720; it scrolls instead.
    auto* scroll = new QScrollArea(pageWidgets_[static_cast<std::size_t>(Workspace::Analyze)]);
    scroll->setObjectName(QStringLiteral("reviewScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setFocusPolicy(Qt::NoFocus);
    scroll->setWidget(hub);
    reviewLayout_->addWidget(scroll);
    studioPages_->setReviewHub(hub);
    if (panelsTab_) panelsTab_->setReviewHub(hub);
    // The approval inbox reads the stored decisions when its section is chosen (in the AI composer it was created
    // when its tab was first shown; the hub may have shown it before anything was stored).
    connect(hub, &ReviewHub::sectionChanged, this, [this](const QString& id) {
        if (id != QLatin1String("approvals") || !reviewHub_) return;
        if (QWidget* v = reviewHub_->view(id)) {
            if (auto* host = qobject_cast<WorkspacePanelHost*>(v)) (void)host->ensurePanel();  // the open song's services
            if (auto* inbox = v->findChild<ApprovalInboxPanel*>()) inbox->refresh();
        }
    });
}

bool StudioShell::showInReviewHub(const QString& dockName) {
    if (!reviewHub_) return false;
    QString name = dockName, tab;
    if (const auto r = shell::redirectFor(dockName.toStdString())) {
        name = QString::fromUtf8(r->mergedDock.data(), int(r->mergedDock.size()));
        tab = QString::fromUtf8(r->tab.data(), int(r->tab.size()));
    }
    const QString view = reviewViewFor(name, tab);
    if (view.isEmpty() || !reviewHub_->view(view)) return false;
    if (panelsTab_) (void)panelsTab_->returnToPage(name);  // a view held in the Panels tab comes back first
    if (topTab_ != shell::TopTab::Studio) applyTopTab(shell::TopTab::Studio);
    const auto* v = shell::review::findView(view.toStdString());
    const Workspace ws = v && v->section == shell::review::historySection() ? Workspace::History : Workspace::Analyze;
    if (workspace() != ws) (void)switchTo(ws, CommandSource::Button);
    return reviewHub_->showView(view);
}

QString StudioShell::reviewViewFor(const QString& dock, const QString& tab) {
    // The docks and composer tabs whose content the MG-600 hub adopted (review_hub_wiring.cpp).
    if (dock == QLatin1String("dockComposer")) {
        for (const char* t : {"approvals", "workbench", "proposal", "variants"})
            if (tab == QLatin1String(t)) return tab;
        return {};
    }
    static const std::pair<const char*, const char*> k[] = {
        {"dockCompare", "compare"}, {"dockVariations", "variations"}, {"dockQuality", "quality"}, {"dockEvaluation", "evaluation"}, {"dockRoles", "roles"}};
    for (const auto& [d, v] : k)
        if (dock == QLatin1String(d)) return QString::fromLatin1(v);
    return {};
}

shell::StudioPage StudioShell::currentPage() const { return shell::pageForWorkspace(workspace()); }

// ---- MG-597 top-level tabs ----
bool StudioShell::showTopTab(shell::TopTab t, CommandSource source) {
    if (t == topTab_) return true;
    (void)w_->presentation()->dispatch(QString::fromUtf8(shell::kTopTabActionId.data(), int(shell::kTopTabActionId.size())), source);
    return topTab_ == t;
}

void StudioShell::toggleTopTab(CommandSource source) {
    (void)w_->presentation()->dispatch(QString::fromUtf8(shell::kTopTabActionId.data(), int(shell::kTopTabActionId.size())), source);
}

void StudioShell::applyTopTab(shell::TopTab t) {
    if (t == topTab_ || !topStack_) return;
    if (t == shell::TopTab::Panels) {
        // The Studio docks step aside (remembered by name) so the Panels tab shows one panel in one place.
        studioDocks_.clear();
        for (QDockWidget* d : w_->findChildren<QDockWidget*>())
            if (!d->isHidden() && !d->objectName().isEmpty()) studioDocks_ << d->objectName();
        for (const QString& name : studioDocks_)
            if (auto* d = w_->findChild<QDockWidget*>(name)) d->hide();
        topTab_ = t;
        if (tabs_) tabs_->hide();
        if (panelsTab_) panelsTab_->syncHeld();  // the hub may have taken a view back ("Show here")
        topStack_->setCurrentWidget(panelsTab_);
        if (panelsTab_ && panelsTab_->tree()) panelsTab_->tree()->setFocus(Qt::ShortcutFocusReason);
    } else {
        topTab_ = t;
        topStack_->setCurrentWidget(pages_);
        if (tabs_) tabs_->show();
        for (const QString& name : studioDocks_)
            if (auto* d = w_->findChild<QDockWidget*>(name)) d->show();
        studioDocks_.clear();
        applyLayout();  // a level or page change made meanwhile applies now
        if (fitTimer_) fitTimer_->start();
    }
    syncingTop_ = true;
    if (topTabs_) topTabs_->setCurrentIndex(t == shell::TopTab::Panels ? 1 : 0);
    syncingTop_ = false;
    if (auto* a = w_->findChild<QAction*>(QString::fromUtf8(shell::kTopTabActionId.data(), int(shell::kTopTabActionId.size()))))
        a->setChecked(t == shell::TopTab::Panels);
    if (w_->statusBar())
        w_->statusBar()->showMessage(t == shell::TopTab::Panels ? tr("Panels tab: every panel by task; Ctrl+Tab goes back to the Studio pages.")
                                                                : workspaceStatus());
    emit topTabChanged(static_cast<int>(t));
}

void StudioShell::panelRequestedFromPage(const QString& dockName) {
    QString name = dockName;
    if (const auto r = shell::redirectFor(dockName.toStdString())) name = QString::fromUtf8(r->mergedDock.data(), int(r->mergedDock.size()));
    if (topTab_ != shell::TopTab::Studio) applyTopTab(shell::TopTab::Studio);
    if (panelsTab_) (void)panelsTab_->returnToPage(name);
}

bool StudioShell::openCataloguePanel(const QString& catalogueId) {
    const shell::IaItem* item = shell::iaCatalogue().find(catalogueId.toStdString());
    const auto ref = shell::panelRefForItem(catalogueId.toStdString());
    // An item the Review hub serves opens there (its section, view and inner tab).
    if (reviewHub_) {
        if (const auto route = shell::review::routeFor(catalogueId.toStdString())) {
            const auto* sec = shell::review::findSection(route->section);
            const Workspace ws = route->section == shell::review::historySection() ? Workspace::History : Workspace::Analyze;
            if (panelsTab_ && ref) (void)panelsTab_->returnToPage(QString::fromStdString(ref->dock));
            if (topTab_ != shell::TopTab::Studio) applyTopTab(shell::TopTab::Studio);
            if (workspace() != ws) (void)switchTo(ws, CommandSource::Search);
            if (!route->action.empty()) return reviewHub_->trigger(QString::fromUtf8(route->action.data(), int(route->action.size())));
            if (!route->view.empty()) return reviewHub_->showView(QString::fromUtf8(route->view.data(), int(route->view.size())));
            return sec && reviewHub_->showSection(QString::fromUtf8(sec->id.data(), int(sec->id.size())));
        }
    }
    if (!item || !ref || !w_->findChild<QDockWidget*>(QString::fromStdString(ref->dock))) return item ? openPanelDefault(*w_, *item) : false;
    if (shell::panelsTabOnlyDock(ref->dock)) {
        if (!showTopTab(shell::TopTab::Panels, CommandSource::Search)) return false;
        return panelsTab_ && panelsTab_->open(catalogueId);
    }
    showPanelOnPage(QString::fromStdString(ref->dock));  // its page, the Studio tab in front, the dock shown
    (void)openPanelDefault(*w_, *item);                  // and the tab of a tab anchor in front
    return true;
}

void StudioShell::showPanelOnPage(const QString& dockName) {
    if (panelsTab_) (void)panelsTab_->returnToPage(dockName);
    if (dockName.startsWith(QLatin1String("review:")) && reviewHub_) {  // a Review hub view (MG-600)
        const QString view = dockName.mid(7);
        if (topTab_ != shell::TopTab::Studio) applyTopTab(shell::TopTab::Studio);
        const auto* v = shell::review::findView(view.toStdString());
        const Workspace ws = v && v->section == shell::review::historySection() ? Workspace::History : Workspace::Analyze;
        if (workspace() != ws) (void)switchTo(ws, CommandSource::Button);
        (void)reviewHub_->showView(view);
        return;
    }
    if (topTab_ != shell::TopTab::Studio) applyTopTab(shell::TopTab::Studio);
    // The page that shows the panel at the current level (else at the professional level); the current page if none.
    const std::string dock = dockName.toStdString();
    auto listed = [&](Workspace ws, shell::Level l) {
        const auto d = shell::defaultPanels(ws, l);
        return std::find(d.begin(), d.end(), dock) != d.end();
    };
    if (!listed(workspace(), level())) {
        bool moved = false;
        for (shell::Level l : {level(), shell::Level::Professional})
            for (Workspace ws : shell::kWorkspaces)
                if (!moved && listed(ws, l)) {
                    (void)switchTo(ws, CommandSource::Button);
                    moved = true;
                }
    }
    w_->showPanel(dockName);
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
        if (rollEditor_) {
            // MG-4126: the Track manager hands over colours, visibility and order; the active track stays the person's. Its
            // setActive is refused when that track was deleted or is hidden, and the model's own next track stands then.
            if (const StableId active = rollEditor_->layers().active(); active != 0) (void)layers_.setActive(active);
            rollEditor_->setLayers(layers_);
        }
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
    auto* sectionEdit = new SectionEditPanel(w_->document(), w_);
    // MG-3834: the section activated on a timeline is the inspector's section, and its fill preview is drawn (read only)
    // over the piano roll.
    for (ArrangementTimelineView* tl : {arrangeTimeline_.data(), editTimeline_.data()})
        if (tl) connect(tl, &ArrangementTimelineView::sectionActivated, sectionEdit, [sectionEdit](int s) { sectionEdit->setSection(s); });
    connect(sectionEdit, &SectionEditPanel::fillPreviewChanged, this, [this, sectionEdit] {
        if (!roll_) return;
        roll_->clearProposalPreview();
        const arrange::SectionFillPreview* fill = sectionEdit->fillPreview();
        if (!fill) return;
        const Composition& song = w_->document()->comp();
        if (auto diff = roll::diffProposal(song, fill->result); diff.ok()) {
            QStringList lines;
            for (const std::string& line : roll::proposalLines(diff.value(), song)) lines << QString::fromStdString(line);
            (void)roll_->setProposalPreview(diff.value(), lines);
        }
    });
    d = shellDock(w_, sectionEdit, tr("Section inspector"), "dockSectionEdit", Qt::RightDockWidgetArea);
    if (chords) w_->splitDockWidget(chords, d, Qt::Vertical);
    // MG-3030: the punch join view on the Edit page beside the Section inspector, over the shared selection: a range on
    // one track is its scope; anything else shows the panel's no-range sentence. Read only.
    {
        QDockWidget* sectionDock = d;
        auto* punch = new PunchJoinPanel(w_->document(), w_);
        d = shellDock(w_, punch, tr("Punch joins"), "dockPunchJoins", Qt::RightDockWidgetArea);
        w_->tabifyDockWidget(sectionDock, d);
        sectionDock->raise();
        QPointer<PunchJoinPanel> view(punch);
        auto follow = [view](const tl::SharedSelection& s) {
            if (!view) return;
            const auto& r = s.range();
            if (r && r->tracks.size() == 1 && r->end > r->begin) view->setScope(r->tracks.front(), r->begin, r->end);
            else view->setScope(0, 0, 0);
        };
        (void)selection_.subscribe(follow);
        follow(selection_);
    }
    for (QDockWidget* b : {shellDock(w_, new HarmonyLanePanel(w_->document(), w_), tr("Harmony lane"), "dockHarmonyLane", Qt::BottomDockWidgetArea),
                           shellDock(w_, new MotifLanePanel(w_->document(), w_), tr("Motif lane"), "dockMotifLane", Qt::BottomDockWidgetArea),
                           shellDock(w_, new EnergyCurvePanel(w_->document(), w_), tr("Energy curve"), "dockEnergyCurve", Qt::BottomDockWidgetArea),
                           // MG-1414: the album panel (studio album commands on the open song workspace); MG-3946: it
                           // plays a selected boundary range through the window's one transport.
                           shellDock(w_, [this] {
                               auto* album = new AlbumPanel(w_->document(), QString(), w_);
                               album->setTransport(w_->transport());
                               return album;
                           }(), tr("Album"), "dockAlbum", Qt::BottomDockWidgetArea)})
        if (quality) w_->tabifyDockWidget(quality, b);
    // MG-3030: the boundary cadence list on the Arrange page, tabbed beside the Harmony lane; choosing a boundary moves
    // the song position to its bar (the panel's bars are 1-based, as goToBar's). Read only.
    if (auto* harmony = w_->findChild<QDockWidget*>(QStringLiteral("dockHarmonyLane"))) {
        auto* cadences = new BoundaryCadencePanel(w_->document(), w_);
        QDockWidget* bd = shellDock(w_, cadences, tr("Boundary cadences"), "dockBoundaryCadences", Qt::BottomDockWidgetArea);
        w_->tabifyDockWidget(harmony, bd);
        harmony->raise();
        connect(cadences, &BoundaryCadencePanel::barRequested, this, [this](int bar) { (void)w_->goToBar(bar); });
    }
    // MG-2967: an occurrence chosen in the motif lane becomes the active track and the shared range (view state only).
    if (auto* motifs = w_->findChild<MotifLanePanel*>()) {
        connect(motifs, &MotifLanePanel::occurrenceActivated, this, [this](quint64 track, qint64 begin, qint64 end) {
            const Composition& song = w_->document()->comp();
            auto timeline = tl::Timeline::build(song);
            if (!timeline) return;
            auto range = tl::selectTicks(timeline.value(), song, Tick(begin), Tick(end), {StableId(track)});
            if (!range) return;
            if (rollEditor_) (void)rollEditor_->setActiveTrack(StableId(track));
            (void)selection_.selectTrack(StableId(track));
            (void)selection_.chooseRange(std::move(range.value()));
        });
    }
    // MG-1679: the Energy curve panel's "Request generation" opens the Energy candidate box (offline candidate).
    if (auto* energy = w_->findChild<EnergyCurvePanel*>()) {
        QObject::connect(energy, &EnergyCurvePanel::generationRequested, w_, [this](const arrange::EnergyGenerationRequest& r) {
            auto* box = w_->findChild<EnergyCandidateBox*>(QStringLiteral("energyCandidateBox"));
            if (!box) box = new EnergyCandidateBox(w_->document(), w_);
            box->request(r);
            box->show();
            box->raise();
        });
    }
    // MG-1658: the audio level of the offline FluidSynth render, drawn beside (never replacing) the Energy curve's MIDI
    // proxies in the same dock.
    // The splitter goes inside the dock's scroll area, so the dock keeps its small minimum size (MG-402).
    auto* energyDock = w_->findChild<QDockWidget*>(QStringLiteral("dockEnergyCurve"));
    if (auto* scroll = energyDock ? qobject_cast<QScrollArea*>(energyDock->widget()) : nullptr; scroll && scroll->widget()) {
        QWidget* panel = scroll->takeWidget();
        auto* split = new QSplitter(Qt::Horizontal);
        split->setObjectName(QStringLiteral("energyCurveAudioSplit"));
        split->setChildrenCollapsible(false);
        split->addWidget(panel);
        split->addWidget(new AudioLevelView(w_->document(), [w = w_]() -> std::shared_ptr<const exporter::SynthBackend> {
            auto* preview = w->instrumentPreview();
            return preview ? preview->backend() : nullptr;
        }, split));
        scroll->setWidget(split);
    }
    // MG-398: the context inspector over the window's single shared selection (edits through the document).
    inspector_ = new ContextInspectorPanel(w_->document(), &selection_, w_);
    d = shellDock(w_, inspector_, tr("Inspector"), "dockInspector", Qt::RightDockWidgetArea);
    if (chords) w_->tabifyDockWidget(chords, d);
    // MG-3794: a finding heard before and after its repair (MG-3779), on the song shown now. Its own A/B controller; the
    // Compare dock's is cancelled before it loads and the other way round (consolidateDocks), so one pair exists at a time.
    findingAb_ = new AbAuditionController(w_->transport(), w_->midiOutput(), this);
    findingAudition_ = new FindingAuditionPanel(findingAb_, w_);
    findingAudition_->followDocument(w_->document());
    connect(findingAudition_, &FindingAuditionPanel::openRequested, this, &StudioShell::showPlace);  // MG-3113
    d = shellDock(w_, findingAudition_, tr("Finding audition"), "dockFindingAudition", Qt::RightDockWidgetArea);
    if (chords) w_->tabifyDockWidget(chords, d);
    // MG-400: notification history, details and actual job counts, tabbed with the Jobs panel.
    d = shellDock(w_, new NotificationsPanel(notifications_, w_, w_), tr("Notifications"), "dockNotifications", Qt::BottomDockWidgetArea);
    if (auto* jobs = w_->findChild<QDockWidget*>(QStringLiteral("dockJobs"))) w_->tabifyDockWidget(jobs, d);
    // MG-481: the Roles dock (role views of the open song workspace), opened from View > Roles.
    roleViews_ = new RoleViewsHost(w_->document(), w_->providerProfiles(), w_);
    roleViews_->setProfileSource([w = w_] { return w->providerProfiles(); });  // MG-2523
    d = shellDock(w_, roleViews_, tr("Roles"), "dockRoles", Qt::RightDockWidgetArea);
    if (chords) w_->tabifyDockWidget(chords, d);
    // MG-596: the four built panels that no menu reached are hosted on their catalogue pages (Edit: region locks;
    // Arrange: arrangement templates and the AI work overlay; Review > History: timeline comparison). Views over the
    // document; their own commands keep their MG-442..MG-445 rules (locks only by the person, alternatives as new songs).
    d = shellDock(w_, new RegionLockPanel(w_->document(), w_), tr("Region locks"), "dockRegionLocks", Qt::RightDockWidgetArea);
    if (chords) w_->tabifyDockWidget(chords, d);
    auto* section = w_->findChild<QDockWidget*>(QStringLiteral("dockSectionEdit"));
    d = shellDock(w_, new ArrangementTemplatePanel(w_->document(), w_), tr("Arrangement templates"), "dockArrangementTemplates", Qt::RightDockWidgetArea);
    if (section) w_->tabifyDockWidget(section, d);
    d = shellDock(w_, new AgentOverlayPanel(w_->document(), w_), tr("AI work overlay"), "dockAgentOverlay", Qt::BottomDockWidgetArea);
    if (quality) w_->tabifyDockWidget(quality, d);
    // (Timeline comparison: its one instance lives in Review > History, created by the MG-600 hub.)
    for (const char* name : {"dockTrackManager", "dockSectionEdit", "dockHarmonyLane", "dockMotifLane", "dockEnergyCurve", "dockInspector", "dockFindingAudition",
                             "dockNotifications", "dockRoles", "dockRegionLocks", "dockArrangementTemplates", "dockAgentOverlay",
                             "dockBoundaryCadences", "dockPunchJoins"})
        if (auto* x = w_->findChild<QDockWidget*>(QString::fromLatin1(name))) x->hide();
}

namespace {
// The studio's Claude Code route, looked up on the window's thread (nullptr: none).
std::shared_ptr<qt::CliStudioRoute> studioCliRoute(const QPointer<QWidget>& win) {
    std::shared_ptr<qt::CliStudioRoute> route;
    auto read = [&] {
        auto* wiring = win ? win->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly) : nullptr;
        route = wiring ? wiring->cliRoute() : nullptr;
    };
    if (!win || QThread::currentThread() == win->thread()) read();
    else QMetaObject::invokeMethod(win, read, Qt::BlockingQueuedConnection);
    return route;
}

// MG-3661: the Song factory Run page's route resolver. The scripted mock (never a real model), or Claude Code through
// MG-3665's shared route (mg::qt::makeCheckedFactoryCliRoute) with the program of the studio's connected route, whose version
// must equal the arm's and whose help must confirm the flags every call needs (MG-4116). Any other route is refused; nothing
// is sent and nothing falls back. The runner may call this on its worker thread, so the connected route is read on the
// window's thread.
ai::factory::RouteResolver factoryPanelRoutes(QWidget* window) {
    QPointer<QWidget> win(window);
    return [win](const ai::factory::Arm& arm, const std::filesystem::path&) -> Result<std::unique_ptr<ai::factory::Route>> {
        using R = Result<std::unique_ptr<ai::factory::Route>>;
        if (arm.route == "mock") return ai::factory::makeMockRoute(arm);
        if (arm.route != "cli")
            return R::fail("factory.route_unavailable", "the " + arm.route + " route is not in the studio yet; nothing was sent");
        std::optional<qt::CliProgram> program;
        std::optional<Error> offline;
        qt::NetworkCheck offlineCheck;  // MG-4227: asked again before every send of the run
        auto read = [&] {
            auto* wiring = win ? win->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly) : nullptr;
            auto route = wiring ? wiring->cliRoute() : nullptr;
            if (route) offline = qt::offlineRefusal(route->offlineCheck());  // MG-4104
            if (route) offlineCheck = route->offlineCheck();
            if (route && route->connected() && route->program()) program = *route->program();
        };
        if (!win || QThread::currentThread() == win->thread()) read();
        else QMetaObject::invokeMethod(win, read, Qt::BlockingQueuedConnection);
        if (offline) return R::fail(offline->code, offline->message);  // MG-4104: no program starts
        if (!program) return R::fail("factory.cli_missing", "Claude Code is not connected in the studio; connect it first. Nothing was sent");
        qt::FactoryCliRouteFacts f;
        f.program = *program;
        f.model = arm.model;
        f.effort = arm.effort;
        f.maxTokens = arm.maxTokens;
        f.allowContinuation = arm.allowContinuation;
        f.timeoutMs = arm.wallLimitS * 1000;
        f.offline = offlineCheck;  // MG-4227: a later Offline refuses the run's next send
        f.usageHold = [win]() -> std::optional<Error> {  // MG-4462: the Run page's hold, asked again right before each start
            auto route = studioCliRoute(win);
            return route ? route->storedUsageHold() : std::nullopt;
        };
        f.usageStart = [win]() -> std::optional<Error> {  // MG-4858
            auto route = studioCliRoute(win);
            if (!route) return Error{ai::kUsageStateUnreadableCode, "the studio window was closed, so the usage hold could not be checked; nothing was started"};
            return route->recordStart();
        };
        return qt::makeCheckedFactoryCliRoute(std::move(f), arm.cliVersion);  // MG-4116: before consent and any send
    };
}
}  // namespace

void StudioShell::consolidateDocks() {
    // MG-399: one AI providers dock (Models setup + Provider studio) and one AI composer dock (Composer session +
    // workbench) holding the existing widgets; the old docks keep a placeholder and are never shown in this shell.
    // MG-2557: both docks' bars mark the current tab (the composer bar showed none selected in the light theme).
    auto* providers = new MarkedTabWidget(w_);
    providers->setObjectName(QStringLiteral("providersTabs"));
    providers->setAccessibleName(tr("AI providers"));
    auto* composer = new MarkedTabWidget(w_);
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
        provider->setSaveTrackerSource([this]() -> const ws::SaveTracker* { return w_->document() ? w_->document()->saveTracker() : nullptr; });  // MG-4707
        auto addTab = [composer](QWidget* page, const char* id, const QString& label) {
            page->setProperty("mgTab", QString::fromLatin1(id));
            composer->addTab(page, label);
        };
        auto host = [provider, composer](const QString& what, WorkspacePanelHost::Factory f) {
            return new WorkspacePanelHost(what, std::move(f), provider, composer);
        };
        // MG-4958: a tab that works on the branch in front gets it when it is built and after every switch. A tab of the song
        // before never gets a branch of the song that is open now.
        auto followBranch = [this](ws::WorkspaceService& song, QObject* tab, std::function<void(const StudioDocument&)> setBranch) {
            StudioDocument* doc = w_->document();
            const auto tell = [doc, of = &song, set = std::move(setBranch)] {
                if (doc->workspaceService() == of) set(*doc);
            };
            tell();
            connect(doc, &StudioDocument::changed, tab, tell);
        };
        // MG-592: the AI song creation flow's step tab comes first among the composer tabs; it guides through the
        // existing panels below (Brief, Plan card, Plan editor, Session, Approvals) and owns no musical state.
        ComposerSessionService* composerService = w_->composerSession() ? w_->composerSession()->service() : nullptr;
        auto* flow = new AiSongFlow(w_->document(), composerService, w_);
        flow->setObjectName(QStringLiteral("aiSongFlow"));
        flow->setSettingsFile(w_->opt_.settingsFile);  // MG-4149: the name list lies beside it
        aiFlow_ = flow;
        auto* flowPanel = new AiSongFlowPanel(flow, composer);
        addTab(flowPanel, "ai_song", tr("Compose with AI"));
        // MG-5292: before the question about an answer that only the window holds, its tab comes to the front.
        connect(flowPanel->answerBox(), &AiAnswerBox::aboutToAsk, this, [this] { showComposerTab("ai_song"); });
        if (w_->composerSession())
            connect(w_->composerSession()->answerBox(), &AiAnswerBox::aboutToAsk, this, [this] { showComposerTab("session"); });
        auto* brief = new BriefPanel(w_->document(), composer);
        brief->setUnreadableKeeper([this](const QString& text) { return w_->keepUnreadableBrief(text); });  // MG-4942
        connect(brief, &BriefPanel::typedGaveWay, w_, [this](const QString& text) { w_->textGaveWay(QString::fromLatin1(composer::kBriefDraftKey), text); });
        addTab(brief, "brief", tr("Brief"));
        addTab(new TemplatePanel(brief, composer), "templates", tr("Templates"));
        addTab(new PromptHistoryPanel(w_->document(), brief, composer), "history", tr("History"));
        auto* planCard = new PlanCardPanel(w_->document(), brief, composer);
        addTab(planCard, "plan_card", tr("Plan card"));
        // MG-466 follow-up: a new plan editor starts from the brief written in the Brief tab (MG-447 -> MG-452 field
        // mapping; the brief stays the saved source and the plan is not stored until the person saves it).
        auto* planHost = host(tr("the plan editor"), [brief, flow, followBranch](ComposerServices& s, QWidget* p) -> QWidget* {
            auto* editor = new PlanEditorPanel(s.song, &s.sessions, p);
            followBranch(s.song, editor, [editor](const StudioDocument& d) { editor->setBranch(d.activeBranch()); });
            const composer::SongBrief b = brief->brief();
            if (!composer::briefIsEmpty(b)) editor->openDraft(composer::planDraftFromBrief(b), tr("the brief"));
            // MG-3985: an editor that is made while an AI plan is in review shows that plan, and the page's line follows it.
            connect(editor, &PlanEditorPanel::contentChanged, flow, &AiSongFlow::reviewChanged);
            connect(editor, &PlanEditorPanel::valueEdited, flow, &AiSongFlow::planValueEdited);  // MG-3988
            connect(editor, &PlanEditorPanel::planOpened, flow, &AiSongFlow::takeEditorValues);
            if (flow->step() == composer::AiFlowStep::Review && flow->proposal()) {
                editor->openAiPlan(flow->attempt(), flow->proposal()->draft);
                QTimer::singleShot(0, flow, [flow] { flow->takeEditorValues(); });  // when the flow can reach this editor
            }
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
                [openInPlanEditor, planCard, planHost, composer, flow](const orch::PlanDraft& d) {
                    // MG-3985: the card of the AI plan in review opens that plan itself, never one rebuilt from the card.
                    if (!planCard->showsProposedPlan() || flow->step() != composer::AiFlowStep::Review || !flow->proposal())
                        return openInPlanEditor(d, tr("the plan card"));
                    if (auto* editor = qobject_cast<PlanEditorPanel*>(planHost->ensurePanel())) {
                        editor->openAiDraft(flow->attempt(), flow->proposal()->draft);
                        composer->setCurrentWidget(planHost);
                    }
                });
        // MG-448 follow-up: "Start planning now" in the New song wizard opens the plan editor on the new song's brief.
        planFromBrief_ = [openInPlanEditor](const QString& text) {
            auto b = composer::parseBrief(text.toStdString());
            if (b.ok()) openInPlanEditor(composer::planDraftFromBrief(b.value()), tr("the new song's brief"));
        };
        // MG-592 wiring: the flow reads the Brief tab, plans through the studio's AI connection (Round 4 integration of
        // MG-587..MG-590), adopts through the composer services' session service and reviews
        // the plan editor's form. A stored proposal is shown in the plan card and opened in the plan editor.
        flow->setBriefSource([brief] { return brief->brief(); });
        flow->setLayersControl([brief](int layers) { brief->setLayers(layers); },
                               [w = w_](int layers, const ai::StructuredRequest& request) {
                                   const StudioAiConnection* c = findStudioAiConnection(w);
                                   return c ? c->planLimitsText(layers, request) : QString();
                               });
        flow->setProviderSource([w = w_]() -> AiSongFlow::Connection {
            // Round 4 integration: the studio's connection (the configured Claude or local profile through the MG-482
            // chain with consent, budget and audit, gated by the MG-585 online offer), not the composer session default.
            if (StudioAiConnection* c = findStudioAiConnection(w)) return c->songConnection();
            return AiSongFlow::Connection{nullptr, QObject::tr("no AI connection is set up"), {}};
        });
        flow->setConnectedSource([w = w_] {  // MG-5313: reads the settings only (ruling 620); asks nothing and counts nothing
            StudioAiConnection* c = findStudioAiConnection(w);
            return c && c->describe().unavailable.isEmpty();
        });
        flow->setNamedAiSource([w = w_] {  // MG-4844
            StudioAiConnection* c = findStudioAiConnection(w);
            return c ? c->namedNow() : AiSongFlow::NamedAi{{}, {}, QObject::tr("no AI connection is set up"), {}};
        });
        flow->setSessionsSource([provider]() -> orch::SessionService* {
            auto* s = provider->services();
            return s ? &s->sessions : nullptr;
        });
        flow->setReviewSource([planHost, flow]() -> std::optional<ReviewedPlan> {
            auto* editor = qobject_cast<PlanEditorPanel*>(planHost->panel());
            if (!editor || !flow->proposal()) return std::nullopt;
            return editor->reviewFor(flow->attempt());  // MG-3985
        });
        auto selectTab = [composer](const char* id) {
            for (int i = 0; i < composer->count(); ++i)
                if (composer->widget(i)->property("mgTab").toString() == QLatin1String(id)) composer->setCurrentIndex(i);
        };
        connect(flow, &AiSongFlow::planReady, this,
                [planCard, planHost, flow, selectTab](const orch::PlanDraft& d, const QString& mglText, const QString& source) {
                    (void)planCard->showProposedPlan(mglText, source);
                    // MG-3985: keeps what the editor holds of this AI plan, or shows the plan saved last for it.
                    if (auto* editor = qobject_cast<PlanEditorPanel*>(planHost->ensurePanel())) editor->openAiPlan(flow->attempt(), d);
                    flow->takeEditorValues();  // MG-3988; the line follows
                    selectTab("plan_card");
                });
        // MG-3775: on (re)open at generate or approve, the plan card shows the approved plan instead of staying empty.
        connect(flow, &AiSongFlow::adoptedPlanReady, this,
                [planCard](const QString& mglText, const QString& source) { (void)planCard->showApprovedPlan(mglText, source); });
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
                        inbox->setBeforeWrite([this] { return storePendingEdits(); });  // MG-4132 FR-007
                        // F6: an approval commits through the workspace service; the studio shows the new version at once.
                        connect(inbox, &ApprovalInboxPanel::decided, this, [this](bool) { followStoredSong(); });
                        // MG-2522: a refused decision is announced (focus stays in the inbox).
                        connect(inbox, &ApprovalInboxPanel::refused, this, [this](const QString& text) {
                            if (auto* alerts = w_->alertCenter()) alerts->post(AlertKind::Approval, AlertLevel::Assertive, text);
                        });
                        return inbox;
                    }),
               "approvals", tr("Approvals"));
        addTab(host(tr("proposal details"), [](ComposerServices& s, QWidget* p) -> QWidget* { return new ProposalDetailPanel(s.song, p); }),
               "proposal", tr("Proposal"));
        // MG-3589/MG-3590: the AI verbs over the song's chart and the kept candidates they and other tools leave; every
        // write is the person's Apply. The backend is the one chosen in the AI settings (none: nothing can be sent).
        auto* verbsHost = host(tr("the AI verbs"),
                    [this, followBranch](ComposerServices& s, QWidget* p) -> QWidget* {
                        // A scroll area keeps the dock's minimum width small at large text sizes (the edit views keep
                        // their room, test_access_task_paths layoutCells).
                        auto* scroll = new QScrollArea(p);
                        scroll->setWidgetResizable(true);
                        scroll->setFrameShape(QFrame::NoFrame);
                        auto* verbs = new AiVerbPanel(s.song, w_->document()->activeBranchId().toStdString(), scroll);
                        followBranch(s.song, verbs, [verbs](const StudioDocument& d) { verbs->setBranch(d.activeBranchId().toStdString()); });
                        verbs->setBeforeWrite([this] { return storePendingEdits(); });  // MG-4132 FR-007
                        verbs->setRightsRecorder([w = w_](ws::WorkspaceService& song, const std::string& origin, bool yes) {
                            return w->consentStore().recordRightsAnswer(song, origin, yes);  // MG-1290
                        });
                        connect(verbs, &AiVerbPanel::songChanged, this, [this] { followStoredSong(); });
                        connect(verbs, &AiVerbPanel::createApplied, this, [this] { followStoredSong(); });
                        connect(w_->presentation(), &ShellPresentation::songPublished, verbs, [verbs] { verbs->refreshSong(); });  // MG-3781
                        connect(verbs, &AiVerbPanel::barRequested, this, [this](int bar) { (void)w_->goToBar(bar); });
                        scroll->setWidget(verbs);
                        return scroll;
                    });
        addTab(verbsHost, "ai_verbs", tr("AI verbs"));
        // MG-3589 T010: with Claude Code as the chosen AI, Create on the simple page goes to the AI verbs panel (Create
        // verb, the typed description as the sentence, prepared for its preview); the local path is unchanged.
        if (composePage_) {
            composePage_->setAiCreateHandler([this, composer, verbsHost](const QString& sentence) -> QString {
                // MG-3665: "make 12 funk songs ..." -> the batch view (plan, one approval, pilot, Release); any other
                // sentence keeps MG-3660's routing below.
                auto batch = ai::parseBatchRequest(sentence.toStdString());
                if (!batch.ok())
                    return tr("[%1] %2").arg(QString::fromStdString(batch.error().code), QString::fromStdString(batch.error().message));
                if (batch.value()) return openFactoryAsk(*batch.value());
                // MG-3660: no song open -> the new-song window (an in-memory song until the AI's reply is applied).
                if (!w_->document()->workspaceService()) {
                    if (!newSong_) {
                        w_->showNewSongAnswersNotKept();  // MG-4803: before this window's own first call
                        // MG-5284 (N4); T030: never asks a studio window that has closed since
                        AiNewSongWindow::setRecentSongsSource([self = QPointer<StudioShell>(this)] { return self ? self->recentSongs() : QStringList(); });
                        newSong_ = new AiNewSongWindow(w_->document(), [this] { return newSongFolder(); }, w_);
                        // Forget the window at once when it finishes, so a Create right after Close opens a fresh one
                        // instead of reusing a window whose deletion is already queued.
                        AiNewSongWindow* made = newSong_;
                        connect(made, &QDialog::finished, this, [this, made](int) {
                            if (newSong_ == made) newSong_ = nullptr;
                            made->deleteLater();
                        });
                        connect(newSong_, &AiNewSongWindow::songStored, this, [this](const QString&) { followStoredSong(); });
                        connect(newSong_, &AiNewSongWindow::songKept, this, &StudioShell::tellSongKept);  // MG-4349
                    }
                    newSong_->prepareCreate(sentence);
                    return newSong_->panel()->busy() ? AiVerbPanel::busyText() : QString();  // MG-4260 FR-030
                }
                QWidget* host = verbsHost->ensurePanel();
                auto* verbs = host ? host->findChild<AiVerbPanel*>() : nullptr;
                if (!verbs) return tr("Open or start a song first: the AI verbs need a song workspace.");
                if (auto* dock = qobject_cast<QDockWidget*>(composer->parentWidget() ? composer->parentWidget()->parentWidget() : nullptr)) dock->show();
                composer->setCurrentWidget(verbsHost);
                if (verbs->busy()) return AiVerbPanel::busyText();  // MG-4260 FR-030: the running request stays as it is
                if (verbs->holdsBroughtBack()) {  // MG-5284 (reader's finding 1): the offered answer stays; the sentence waits
                    verbs->setVerb(ai::verbs::Verb::Create);  // reader's M2: never under "Ask"; the offer stays (M3)
                    verbs->setSentence(sentence);
                    return QString();
                }
                verbs->setVerb(ai::verbs::Verb::Create);
                verbs->setSentence(sentence);
                (void)verbs->prepare();
                return QString();
            });
            // MG-3660: the named reason a chosen AI cannot be used now (shown with ai.backend.unavailable).
            composePage_->setAiUnavailableReason([this](const std::string& route) -> QString {
                if (route == "api") {
                    if (StudioAiConnection* c = findStudioAiConnection(w_)) {
                        if (!c->verbApiUnavailable().isEmpty()) return c->verbApiUnavailable();
                    }
                    return tr("no Claude API key or spending cap is set up");
                }
                if (const auto cli = studioCliRoute(w_); cli && cli->settingsProblem())  // MG-4793
                    return QString::fromStdString(cli->settingsProblem()->message);
                return tr("its program was not found or it is not connected");
            });
            // MG-3603 (proof E): Brief and Write show the brief editor in the AI verbs panel; Write prepares its preview
            // (or, with no AI connected, the announced offline song). Nothing is sent from here.
            composePage_->setProofEHandler([this, composer, verbsHost](const QString& sentence, bool write) -> QString {
                QWidget* host = verbsHost->ensurePanel();
                auto* verbs = host ? host->findChild<AiVerbPanel*>() : nullptr;
                if (!verbs || !verbs->proofE()) return tr("Open or start a song first: the brief needs a song workspace.");
                if (auto* dock = qobject_cast<QDockWidget*>(composer->parentWidget() ? composer->parentWidget()->parentWidget() : nullptr)) dock->show();
                composer->setCurrentWidget(verbsHost);
                auto* pe = verbs->proofE();
                pe->setPadBassGuard([this] { return w_->document()->newSongGuard(); });  // MG-1544
                pe->setSentence(sentence);
                if (!pe->editor()->hasBrief() || !write) (void)pe->localBrief();
                if (write) (void)pe->write();
                return QString();
            });
        }
        addTab(host(tr("the kept candidates"),
                    [this, followBranch](ComposerServices& s, QWidget* p) -> QWidget* {
                        auto* scroll = new QScrollArea(p);
                        scroll->setWidgetResizable(true);
                        scroll->setFrameShape(QFrame::NoFrame);
                        auto* kept = new CandidateFlowPanel(s.song, w_->document()->activeBranchId().toStdString(), scroll);
                        followBranch(s.song, kept, [kept](const StudioDocument& d) { kept->setBranch(d.activeBranchId().toStdString()); });
                        // MG-4132: pending edits are stored before Apply or Undo writes the song (as the compare dock)
                        kept->setBeforeWrite([this] { return storePendingEdits(); });
                        connect(kept, &CandidateFlowPanel::songChanged, this, [this] { followStoredSong(); });
                        scroll->setWidget(kept);
                        return scroll;
                    }),
               "kept_candidates", tr("Kept candidates"));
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
                    [this, composerService](ComposerServices& s, QWidget* p) -> QWidget* {
                        auto* b = new SessionControlsBar(s.controls, p);
                        if (auto sid = s.latestOpenSession()) b->setSession(*sid);
                        // MG-4749: the buttons reach the composer's run. Once another song is open, `s` is of the song before.
                        auto here = std::make_shared<bool>(true);
                        const auto same = [this, song = &s.song] { return w_->document()->workspaceService() == song; };
                        connect(w_->document(), &StudioDocument::projectOpened, b, [here, same, b] {
                            *here = *here && same();
                            if (!*here) b->refresh();
                        });
                        b->setRun(composerService, [here, same] { return *here && same(); });
                        b->openedAgain();  // the tab is built once per opened song
                        // MG-3940: Resume first shows what it will continue, read from the saved session when it opens.
                        b->setResumeItemsSource([&s](const ws::SessionId& sid) -> Result<std::vector<ResumeItem>> {
                            auto view = s.sessions.load(sid);
                            if (!view.ok()) return view.error();
                            return resumableItems(view.value());
                        });
                        // MG-4387: the record of a pause holds what is stored, so what was typed last is stored first.
                        b->setTypedTextKeeper([this]() -> QString {
                            const auto kept = w_->document()->keepDraftsNow();
                            if (kept.ok()) return {};
                            return tr("What you typed is not kept yet (%1). The studio tries again every %2 seconds.")
                                .arg(QString::fromStdString(kept.error().message))
                                .arg(w_->document()->checkpointInterval() / 1000);
                        });
                        // MG-4405: Save & close closes this window as its own close does; only that records a normal close.
                        connect(b, &SessionControlsBar::closeRequested, w_, [this, bar = QPointer<SessionControlsBar>(b)] {
                            if (w_->isVisible() && !w_->close() && bar && !w_->closesWhenRunEnds()) bar->closeRefused();  // not visible: a second press
                        }, Qt::QueuedConnection);
                        // MG-369 follow-up: the person's explicit promotion of the session's draft (autonomous or
                        // collaborative) into main, through the mode authority (one merge version, decision recorded).
                        auto shown = std::make_shared<std::optional<orch::PromotionShown>>();  // MG-4737: what the question was about
                        b->setPromoter([this, &s, b, shown](const ws::SessionId& sid) -> Result<QString> {
                            // MG-4132 FR-007: the merge writes main, so an edit made just before is stored first
                            if (const QString why = storePendingEdits(); !why.isEmpty())
                                return Error{"ws.edits.unsaved", why.toStdString() + " Nothing was promoted."};
                            auto view = s.sessions.load(sid);
                            if (!view.ok()) return view.error();
                            const auto mode = view.value().record.mode;
                            if (mode != ws::SessionMode::Autonomous && mode != ws::SessionMode::Collaborative)
                                return Error{"orch.session.mode", "only autonomous and collaborative sessions work on a draft to promote"};
                            auto mainPerson = ws::DocumentBridge::attach(s.song, "main");
                            if (!mainPerson.ok()) return mainPerson.error();
                            // MG-5308: a main with other content than the window last showed is named and asked before anything is stored.
                            auto* doc = w_->document();
                            std::optional<ws::RevisionId> seen = doc->mainSeen();
                            // MG-4737: the yes counts for the draft and the main that the question was about.
                            std::optional<orch::PromotionShown> asked = std::exchange(*shown, std::nullopt);
                            if (!asked) return Error{"ws.service.stale", "nothing was shown for this promotion"};
                            if (seen && *seen == mainPerson->head().revision.id) seen = asked->main;  // the window followed main while it asked
                            const auto takesMain = [&]() -> bool {
                                const ws::Snapshot& now = mainPerson->head();
                                if (s.song.readOnly() || (seen && *seen == now.revision.id)) return true;
                                QStringList places;
                                if (const auto before = seen ? s.song.snapshotAt(seen->str()) : Result<ws::Snapshot>(Error{"ws.diff.unknown", "not known"}); before.ok()) {
                                    for (const auto& t : ws::changedPlaces(before->envelope, now.envelope)) places << QString::fromStdString(t);
                                    if (places.isEmpty()) {  // a new version with the same content
                                        seen = now.revision.id;
                                        return true;
                                    }
                                }
                                if (!b->askMainChanged(places)) return false;
                                seen = now.revision.id;
                                return true;
                            };
                            const auto keptMain = [&]() -> Error {
                                followStoredSong();
                                const bool shows = doc->bridge() && doc->bridge()->head().revision.id == mainPerson->head().revision.id;
                                return Error{SessionControlsBar::kMainChanged,
                                             (shows ? tr("you said no because main changed. Nothing was promoted. The window shows the new main now.")
                                                    : tr("you said no because main changed. Nothing was promoted."))
                                                 .toStdString()};
                            };
                            const std::string why = "promoted by the person in Run controls";
                            Result<orch::ModeDecision> r = Error{"orch.session.mode", "not promoted"};
                            orch::PromotionSummary merged;  // MG-834: the draft is merged into main (three-way)
                            // `about`: null once the person said yes to findings, which name the draft version themselves.
                            const auto promote = [&](const orch::AcceptedFindings& accepted, const orch::PromotionShown* about) -> Result<orch::ModeDecision> {
                                if (mode == ws::SessionMode::Autonomous)
                                    return orch::AutonomousMode(s.song, s.sessions, s.journal)
                                        .promote(sid, mainPerson.value(), orch::TaskActor::user(), why, &merged, accepted, about);
                                return orch::CollaborativeMode(s.song, s.sessions)
                                    .promote(sid, mainPerson.value(), orch::TaskActor::user(), why, &merged, accepted, about);
                            };
                            for (;;) {
                                if (!takesMain()) return keptMain();
                                asked->main = mainPerson->head().revision.id;  // MG-5308: a newer main was asked about just now
                                r = promote({}, &*asked);
                                // MG-4704 FR-011: musical findings hold the draft until the person says yes to exactly these, in this version of the draft.
                                if (!r.ok() && r.error().code == "ws.merge.semantic") {
                                    const auto findings = merged.held;
                                    QStringList found;
                                    for (const auto& t : merged.findingTexts) found << QString::fromStdString(t);
                                    if (!b->askFindings(found))
                                        return Error{r.error().code, "you kept main as it is because of the places that may sound wrong"};
                                    r = promote(findings, nullptr);
                                    if (!r.ok() && r.error().code == "ws.merge.semantic")
                                        return Error{r.error().code, "the draft changed meanwhile, so your yes does not count for it; promote again to see its places now"};
                                }
                                if (r.ok() || r.error().code != "ws.service.stale") break;
                                // MG-5308: main moved after it was read here, so nothing was stored: the newer main is asked in its turn.
                                const ws::RevisionId tried = mainPerson->head().revision.id;
                                if (const auto moved = mainPerson->refresh(); !moved.ok() || mainPerson->head().revision.id == tried) break;
                            }
                            if (!r.ok()) return r.error();
                            doc->sawMain(mainPerson->head().revision.id);
                            followStoredSong();
                            auto draft = s.song.snapshot(view.value().record.branch.str());
                            const QString name = QString::fromStdString(draft.ok() ? draft.value().branch.name : view.value().record.branch.str());
                            const QString changed = changedSinceDraftBelow(merged.changed);  // MG-4737
                            if (merged.fastForward) return tr("main has one new version equal to draft %1; the draft is kept.").arg(name) + changed;
                            if (!merged.leftOut.empty()) {  // MG-4704 (owner wording, draft): name every part not taken
                                QStringList left;
                                for (const auto& l : merged.leftOut) left << QString::fromStdString(l);
                                return tr("main has one new version: draft %1 merged (%2 change(s) taken; main edits kept; left out: %3); the draft is kept.")
                                           .arg(name)
                                           .arg(static_cast<qulonglong>(merged.taken))
                                           .arg(left.join(QStringLiteral("; "))) +
                                       changed;
                            }
                            return tr("main has one new version: draft %1 merged (%2 change(s) taken; main edits kept); the draft is kept.")
                                       .arg(name)
                                       .arg(static_cast<qulonglong>(merged.taken)) +
                                   changed;
                        });
                        b->setPromotionNotes([this, &s, shown](const ws::SessionId& sid) -> Result<SessionControlsBar::Notes> {
                            const auto* openSong = w_->document();
                            const QString storedBefore = openSong ? openSong->committedRevisionToken() : QString();
                            // The person's own waiting edits are part of the song they are asked about.
                            if (const QString why = storePendingEdits(); !why.isEmpty())
                                return Error{"ws.edits.unsaved", why.toStdString() + " Nothing was promoted."};
                            const bool waiting = openSong && openSong->committedRevisionToken() != storedBefore;  // a version was stored for the question
                            // MG-4931: after the save, a refusal says what stays; the bar adds "Main is unchanged" only to the others.
                            const auto refused = [waiting](const Error& e) {
                                return waiting ? Error{"ws.edits.saved", e.message + ". " + savedEditsStay().toStdString()} : e;
                            };
                            auto view = s.sessions.load(sid);
                            if (!view.ok()) return refused(view.error());
                            auto found = orch::draftChanges(s.song, view.value());
                            if (!found.ok()) return refused(found.error());
                            *shown = found.value().shown;
                            return SessionControlsBar::Notes{changedSinceDraftBelow(found.value().changed) + (waiting ? editsSavedForQuestion() : QString()), waiting};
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
        // MG-1289: the notice reaches the MG-461 handoff (offline first) for the failed work's session.
        fallback->setHandoffOpener([provider, fallback](const ws::SessionId& session, const QString&) {
            auto* s = provider->services();
            if (!s) return false;
            openOfflineHandoff(s->song, s->sessions, session, fallback);
            return true;
        });
        addTab(fallback, "offline_fallback", tr("Offline fallback"));
        // MG-463: read-only cost and token view of the song's durable provider ledger.
        auto* costs = new CostTokenPanel(storeOf, {}, composer);
        costs->setWindowPeriod(w_->spendPeriod());
        addTab(costs, "cost_tokens", tr("Cost and tokens"));
        // MG-465: outcomes reach assistive technology through the MG-537 alert center without moving focus.
        auto post = [this](const QString& text, bool assertive) {
            if (auto* alerts = w_->alertCenter()) alerts->post(AlertKind::Provider, assertive ? AlertLevel::Assertive : AlertLevel::Polite, text);
        };
        connect(fallback, &OfflineFallbackPanel::statusPosted, this, post);
        connect(costs, &CostTokenPanel::statusPosted, this, post);
        // MG-3661: the song factory (pools, prompt sheets, songs; the batch runner's page when it is in the build).
        auto* factoryPanel = new FactoryPanel(composer);
        // The Run page runs the same runner as `midigenesis_ws factory` on MG-3665's shared Claude Code route
        // (mg::qt::makeFactoryCliRoute), through the studio's connected route (no second path, no program started here).
        auto* runPage = new FactoryRunPage(factoryPanelRoutes(w_), factoryPanel);
        // MG-3929 amendment 001: the Run page shares each reply with the login and honours its stored hold, as the
        // ask view does, although its figures are typed in.
        QPointer<QWidget> win(w_);
        runPage->setConsentPlace([win]() -> std::filesystem::path {  // MG-4365
            auto route = studioCliRoute(win);
            return route ? route->consentPlace() : std::filesystem::path();
        });
        runPage->setUsageShare(
            [win](const std::string& raw) -> std::optional<ai::UsageReading> {
                auto route = studioCliRoute(win);
                if (!route) return std::nullopt;
                auto u = route->shareReplyReading(raw);
                if (u) u->source = u->shared ? "shared-" + u->source : u->source;
                return u;
            },
            [win]() -> std::optional<Error> {
                auto route = studioCliRoute(win);
                return route ? route->storedUsageHold() : std::nullopt;
            });
        // MG-4850, MG-4852 FR-013: a batch of the batch window is made here with the same reading before every send as there.
        const auto readBatchUsage = [win](std::optional<std::int64_t> notBefore) -> std::optional<ai::UsageReading> {
            auto route = studioCliRoute(win);
            if (!route) return std::nullopt;
            auto r = notBefore ? route->readUsageFull(*notBefore) : route->readUsage();
            if (!r.ok()) return std::nullopt;  // the runner holds the send
            return r.value();
        };
        runPage->setBatchUsage([readBatchUsage] { return readBatchUsage(std::nullopt); },
                               [readBatchUsage](std::int64_t notBefore) { return readBatchUsage(notBefore); });
        factoryPanel->setRunPage(runPage);
        // MG-4850 (ruling 319): a run of the Run page stays in sight and in reach when its page is not shown.
        auto* runStrip = new FactoryBatchStrip(w_->statusBar(), QStringLiteral("RunPageBatchButton"));
        runStrip->follow(runPage, {[runPage] { return runPage->inSight(); }, [] { return false; }, [runPage] { return runPage->running(); },
                                   [runPage] { return runPage->stopAsked(); }, [runPage] { return runPage->left(); },
                                   [this, runPage] {
                                       (void)openCataloguePanel(QStringLiteral("tab:dockComposer/song_factory"));
                                       runPage->bringForward();
                                   },
                                   [runPage] { (void)runPage->stop(); }, [runPage] { return runPage->askedNote(); },
                                   [runPage] { return runPage->runStateText(); }, [] { return QString(); }});
        connect(runPage, &FactoryRunPage::batchChanged, runStrip, &FactoryBatchStrip::refresh);
        connect(runPage, &FactoryRunPage::finished, runStrip, &FactoryBatchStrip::runEnded);
        addTab(factoryPanel, "song_factory", tr("Song factory"));
        connect(factoryPanel, &FactoryPanel::statusPosted, this, post);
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
        cmp->servicesProvider()->setSaveTrackerSource(  // MG-4707 FR-003 (converge T018)
            [this]() -> const ws::SaveTracker* { return w_->document() ? w_->document()->saveTracker() : nullptr; });
        compare_ = cmp;
        cmp->setWorkerStore([this]() -> CompareDock::WorkerStore {  // MG-4956
            return w_->document() ? w_->document()->workerStoreFactory() : StudioDocument::WorkerStoreFactory{};
        });
        if (findingAb_) {  // MG-3794
            cmp->abController()->setBeforeLoad([other = QPointer<AbAuditionController>(findingAb_)] { if (other && other->loaded()) other->cancel(); });
            findingAb_->setBeforeLoad([other = QPointer<AbAuditionController>(cmp->abController())] { if (other && other->loaded()) other->cancel(); });
        }
        QDockWidget* compareDock = shellDock(w_, cmp, tr("Compare candidates"), "dockCompare", Qt::RightDockWidgetArea);
        w_->tabifyDockWidget(cd, compareDock);
        compareDock->hide();
        connect(cmp, &CompareDock::decisionsRequested, this, [this] { (void)w_->openCandidateDecisions(); });
        // MG-3853: "Open as draft" in the candidate browser switches the studio to the member's own draft branch.
        connect(cmp, &CompareDock::draftOpenRequested, this, [this](const QString& branch) { (void)w_->switchBranchInteractive(branch); });
        // MG-1382: accepting side B writes through the person's branch; unsaved edits are stored first.
        cmp->setPersonBridge([this]() -> ws::DocumentBridge* {
            auto* doc = w_->document();
            return doc && doc->attached() ? doc->bridge() : nullptr;
        });
        cmp->setBeforeWrite([this] { return storePendingEdits(); });
        connect(cmp, &CompareDock::workspaceChanged, this, &StudioShell::followStoredSong);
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
    if (topTab_ == shell::TopTab::Panels) return;  // MG-597: the Studio docks are put back when the Studio tab returns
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
    // MG-596 page seam: docks later features placed on a page (StudioPages::addToPage) follow the same rule.
    if (studioPages_) {
        const QStringList here = studioPages_->addedPanels(shell::pageForWorkspace(ws), lv);
        for (const QString& name : studioPages_->addedPanels())
            if (auto* dock = w_->findChild<QDockWidget*>(name)) {
                dock->setVisible(here.contains(name));
                if (here.contains(name)) dock->raise();
            }
    }
    auto s = settings();
    const QByteArray saved = s->value(QString::fromStdString(shell::layoutSettingKey(ws, lv))).toByteArray();
    if (!saved.isEmpty()) {
        (void)w_->restoreState(saved, shell::kLayoutVersion);
        w_->dropRetiredDockTabBars();  // every tab group was rebuilt; the old strips must not stay on the page
        // MG-3030 FR-007: a layout saved before these docks existed does not name them; Qt leaves such a dock as the
        // defaults set it, so it is hidden here until the person shows it (the saved arrangement stays as it was).
        for (const char* name : {"dockBoundaryCadences", "dockPunchJoins"})
            if (auto* dock = w_->findChild<QDockWidget*>(QString::fromLatin1(name)); dock && !stateNamesDock(saved, dock->objectName()))
                dock->hide();
    }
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
    w_->statusBar()->showMessage(tr("Layout saved for the %1 page (%2 level).").arg(pgLabel(currentPage()), level() == shell::Level::Simple ? tr("Simple") : tr("Professional")));
}

void StudioShell::resetLayout() {
    // MG-597: every panel moved to the Panels tab goes back to its dock; the Studio tab comes to the front.
    if (panelsTab_) panelsTab_->returnAll();
    if (topTab_ != shell::TopTab::Studio) applyTopTab(shell::TopTab::Studio);
    auto s = settings();
    s->remove(QString::fromStdString(shell::layoutSettingKey(workspace(), level())));
    s->remove(QString::fromStdString(shell::foldSettingKey(workspace(), level())));      // MG-402
    if (workspace() == Workspace::Edit)  // MG-1660: the split sizes belong to the Edit page; other pages' resets keep them
        s->remove(QString::fromStdString(shell::editSplitterSettingKey(level())));      // MG-402
    s->sync();
    applyLayout(true);
    w_->statusBar()->showMessage(tr("Default layout restored for the %1 page.").arg(pgLabel(currentPage())));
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
    // MG-597: Studio | Panels (view state only).
    (void)disp.add({std::string(shell::kTopTabActionId), "Studio or Panels tab", false, false}, [this](const shell::CommandContext&) {
        applyTopTab(topTab_ == shell::TopTab::Studio ? shell::TopTab::Panels : shell::TopTab::Studio);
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
                           if (topTab_ != shell::TopTab::Studio) applyTopTab(shell::TopTab::Studio);  // MG-597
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
    // MG-596: the page commands keep their MG-393 object names and keys; Analyze is the Review page (overview) and
    // History is Review > History (Ctrl+5). A mirror of the page tabs, never the only way to a page.
    QAction* actions[] = {shellAction(menu, "actionWorkspaceCompose", tr("&Create")), shellAction(menu, "actionWorkspaceEdit", tr("&Edit")),
                          shellAction(menu, "actionWorkspaceArrange", tr("&Arrange")), shellAction(menu, "actionWorkspaceAnalyze", tr("&Review")),
                          shellAction(menu, "actionWorkspaceHistory", tr("Review > &History"))};
    for (Workspace ws : shell::kWorkspaces) {
        QAction* a = actions[static_cast<int>(ws)];
        Q_ASSERT(a->objectName() == wsAction(ws));
        a->setCheckable(true);
        a->setShortcut(QKeySequence(Qt::CTRL | static_cast<Qt::Key>(Qt::Key_0 + shell::workspaceDigit(ws))));
        a->setStatusTip(tr("Show %1; the song, selection and transport stay as they are").arg(a->text().remove(QLatin1Char('&'))));
        group->addAction(a);
        connect(a, &QAction::triggered, this, [this, ws] {
            // MG-1076 FR-004: a switch by key or menu puts focus on the new page's first Tab control.
            if (switchTo(ws, triggerSource()) && focusRecovery_)
                focusRecovery_->recoverTo(FocusRecovery::firstTabControl(page(ws)), QStringLiteral("workspace_switch"));
        });
    }
    // MG-396: transport commands in the Transport menu (Play/Pause and Stop already there). MG-596: the shell's second
    // "Return to start" entry is retired (the classic Return to start, Ctrl+Home, stays); the command id stays for the
    // header's To start button and scripts.
    if (QMenu* transportMenu = menuTitled(w_, QStringLiteral("Transport"))) {
        QAction* loop = shellAction(transportMenu, "actionTransportLoop", tr("&Loop"));
        loop->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_L));
        loop->setStatusTip(tr("Loop the selected bars, or the whole song; again to turn the loop off"));
        connect(loop, &QAction::triggered, this, [this] {
            if (!w_->presentation()->dispatch(QStringLiteral("actionTransportLoop"), triggerSource()))
                w_->statusBar()->showMessage(w_->presentation()->lastRefusal());
        });
    }
    // MG-597: Studio / Panels (owner decision 2026-12-02: Ctrl+Tab, tab-style). Window scope, so it works wherever the
    // focus is in this window; F6 keeps moving between regions.
    QAction* topTab = shellAction(view, "actionSwitchStudioPanels", tr("Studio or Panels tab"));
    topTab->setCheckable(true);
    topTab->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Tab));
    topTab->setShortcutContext(Qt::WindowShortcut);
    topTab->setStatusTip(tr("Switch between the Studio pages and the Panels tab; the song, selection and transport stay as they are"));
    connect(topTab, &QAction::triggered, this, [this] { toggleTopTab(triggerSource()); });
    // MG-598 seam: "Open panel: ..." in the command palette goes to the panel's page or its Panels-tab anchor.
    w_->commandPalette()->setPanelRoute([this](const QString& id) { return openCataloguePanel(id); });
    // MG-601 seam: "Settings: ..." opens the one Settings window at the entry that serves the item (or its section).
    w_->commandPalette()->setSettingsRoute([this](const QString& section, const QString& id) {
        SettingsWindow* s = settingsWindowFor(w_);
        if (!s) return false;
        const auto* e = shell::settings::entryForItem(id.toStdString());
        if (!e) return s->openSection(section);
        if (!s->openEntry(QString::fromUtf8(e->id.data(), int(e->id.size())))) return false;
        if (!id.startsWith(QLatin1String("tab:"))) return true;
        const QString tab = id.section(QLatin1Char('/'), 1);  // MG-2422: the entry holds several tabs; the one that was named comes to the front
        for (auto* tabs : s->findChildren<QTabWidget*>())
            for (int i = 0; i < tabs->count(); ++i)
                if (tabs->widget(i)->property("mgTab").toString() == tab) {
                    tabs->setCurrentIndex(i);
                    (void)focusFirstIn(tabs->widget(i));
                }
        return true;
    });
    // MG-602 join: the Review hub follows the Simple / Professional level (the presenter is installed before the menus).
    if (auto* lp = installLevelPresenter(w_); lp && reviewHub_) lp->addReviewHub(reviewHub_);
    // MG-395: level and layout commands.
    view->addSeparator();
    QAction* levelAction = shellAction(view, "actionToggleLevel", tr("Profession&al level"));
    levelAction->setCheckable(true);
    levelAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_L));
    levelAction->setStatusTip(tr("Show or hide the professional panels; the song stays as it is"));
    connect(levelAction, &QAction::triggered, this, [this] {
        (void)w_->presentation()->dispatch(QStringLiteral("actionToggleLevel"), triggerSource());
    });
    auto* reset = shellAction(view, "actionResetLayout", tr("Rese&t layout"));
    reset->setStatusTip(tr("Forget the saved layout of this workspace and level and show the default panels"));
    connect(reset, &QAction::triggered, this, [this] { resetLayout(); });
    // MG-2211: back and forward through the views of the piano roll (track, bars and zoom).
    auto* go = new QMenu(tr("&Go"), view);
    go->setObjectName(QStringLiteral("menuViewGo"));
    view->addMenu(go);
    QAction* earlier = shellAction(go, "actionViewBack", tr("&Previous view"));
    earlier->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Left));
    earlier->setStatusTip(tr("Show the earlier view of the piano roll: the same track, bars and zoom; the song stays as it is"));
    connect(earlier, &QAction::triggered, this, [this] { stepView(true); });
    QAction* later = shellAction(go, "actionViewForward", tr("&Next view"));
    later->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Right));
    later->setStatusTip(tr("Show the later view of the piano roll again; the song stays as it is"));
    connect(later, &QAction::triggered, this, [this] { stepView(false); });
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
        connect(shellAction(panels, "actionShowAlbum", tr("Al&bum")), &QAction::triggered, this,
                [this] { w_->showPanel(QStringLiteral("dockAlbum")); });  // MG-1414
        connect(shellAction(panels, "actionShowBoundaryCadences", tr("Boundary ca&dences")), &QAction::triggered, this,
                [this] { w_->showPanel(QStringLiteral("dockBoundaryCadences")); });  // MG-3030
        connect(shellAction(panels, "actionShowPunchJoins", tr("P&unch joins")), &QAction::triggered, this,
                [this] { w_->showPanel(QStringLiteral("dockPunchJoins")); });  // MG-3030
        connect(shellAction(panels, "actionShowInspector", tr("Conte&xt inspector")), &QAction::triggered, this,
                [this] { w_->showPanel(QStringLiteral("dockInspector")); });  // MG-398
        QAction* findingAction = shellAction(panels, "actionShowFindingAudition", tr("Finding &audition"));  // MG-3794
        findingAction->setShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_F));
        findingAction->setStatusTip(tr("Hear a finding of the song before and after its repair; the song is not changed"));
        connect(findingAction, &QAction::triggered, this, [this] { w_->showPanel(QStringLiteral("dockFindingAudition")); });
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
FindingAuditionPanel* StudioShell::findingAudition() const { return findingAudition_.data(); }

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

bool StudioShell::showComposerTab(const char* id) {
    auto* dock = w_->findChild<QDockWidget*>(QStringLiteral("dockComposer"));
    if (!dock) return false;
    panelRequestedFromPage(dock->objectName());  // MG-597: from the Panels tab, back on its page first
    dock->show();
    dock->raise();
    if (auto* tabs = dock->findChild<QTabWidget*>(QStringLiteral("composerTabs")))
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) tabs->setCurrentIndex(i);
    return true;
}

bool StudioShell::composeWithAi() {
    if (!aiFlow_ || !showComposerTab("ai_song")) return false;
    const bool ok = aiFlow_->begin();
    // The Brief step selects the Brief tab; every other step keeps the step tab in front.
    return ok;
}

QString StudioShell::storePendingEdits() {
    auto* doc = w_->document();
    return doc ? doc->storePendingEdits() : QString();
}

void StudioShell::followStoredSong() {
    QString why;
    if (!w_->document() || w_->document()->followCommittedHead(&why)) return;
    // MG-4132: edits that could not be saved stay in the window, whatever was decided meanwhile.
    w_->statusBar()->showMessage(w_->document()->hasPendingEdits()
                                     ? why
                                     : tr("The new version is stored, but the studio could not show it yet: %1").arg(why));
}

// ---- MG-586 start screen ----
StartScreenDialog* StudioShell::startScreen() const { return start_.data(); }
void StudioShell::setConnectionFlow(std::unique_ptr<AiConnectionFlow> flow) {
    flow_ = flow ? std::move(flow) : makeUnavailableConnectionFlow();
}

StudioAiConnection* StudioShell::aiConnection() const { return findStudioAiConnection(w_); }

AiNewSongWindow* StudioShell::newSongWindow() const { return newSong_; }
FactoryAskView* StudioShell::factoryAskView() const { return askView_; }

QString StudioShell::openFactoryAsk(const mg::ai::BatchRequest& request) {
    const auto showBatch = [this] {
        askView_->renew();  // also when it is visible already
        askView_->show();
        askView_->raise();
        askView_->activateWindow();
    };
    if (askView_ && askView_->running()) {  // MG-4850: its window may be hidden, so the way back comes first
        showBatch();
        return tr("A batch is already being made; its window is open. Wait for it, or press Pause or Stop there, before asking for another.");
    }
    if (askView_ && askView_->waitsForPerson()) {
        showBatch();  // MG-4850 (rulings 326, 347): a paid pilot is not lost to a new request; Stop is the person's word that it may go
        return tr("An earlier batch still waits for you; its window is open. Go on there, or press Stop there to ask for another.");
    }
    auto env = FactoryAskView::envFor(w_);
    if (!env) return tr("No AI is set up for a batch of songs; nothing was planned or sent.");
    // MG-4146: a delivered song is opened as the work of the arm that made it (its route and model, kept by the view from
    // the plan), never as the person's import and never as the arm chosen when Open is clicked.
    env->openSong = [this](const QString& title, const std::string& chartText, chart::Dialect dialect, const mg::ai::factory::Arm& a) -> QString {
        const ws::ProviderRef model{!a.route.empty() ? "factory." + a.route : std::string("factory"), ws::modelLabel(a.model)};
        auto stored = AiNewSongWindow::storeChartSong(w_->document(), newSongFolder(), title, chartText, dialect, "claude", model);
        if (!stored.ok()) return QString::fromStdString(stored.error().message);
        if (!stored->notOpened.isEmpty()) {
            tellSongKept(stored->folder, stored->notOpened);
            return stored->notOpened;
        }
        followStoredSong();
        return QString();
    };
    QString earlier;  // MG-4850: the only window that names its folder goes
    if (askView_) {  // a new request plans again in a new view (the old plan is discarded; it sent nothing more)
        if (askView_->hasStarted()) earlier = askView_->runDir();
        const QPointer<FactoryAskView> old = askView_;  // closing a finished batch clears askView_ (MG-4850)
        old->close();
        if (old) old->deleteLater();
    }
    askView_ = new FactoryAskView(std::move(*env), w_);
    FactoryAskView* made = askView_;
    connect(made, &QDialog::finished, this, [this, made](int) {
        if (made->unfinished()) return;  // MG-4850: kept while its runner works or it waits for the person; the status bar shows it
        if (askView_ == made) askView_ = nullptr;
        if (made->hasStarted()) w_->statusBar()->showMessage(songsStayText(QDir::toNativeSeparators(made->runDir())));
        made->deleteLater();
    });
    if (!batchStrip_) batchStrip_ = new FactoryBatchStrip(w_->statusBar(), QStringLiteral("BatchButton"));
    batchStrip_->follow(made, {[made] { return made->isVisible(); }, [made] { return !made->runState().isEmpty() && made->runState() != QLatin1String("planned"); },
                               [made] { return made->running(); }, [made] { return made->stopAsked(); }, [made] { return made->left(); },
                               [made] {
                                   made->show();
                                   made->raise();
                                   made->activateWindow();
                               },
                               [made] { (void)made->stop(); }, [made] { return made->askedNote(); }, [made] { return made->statusText(); },
                               [made] { return made->stateWords(); }, [made] { return made->unfinished(); }});
    connect(made, &FactoryAskView::batchChanged, batchStrip_, &FactoryBatchStrip::refresh);
    connect(made, &FactoryAskView::runFinished, batchStrip_, &FactoryBatchStrip::runEnded);
    (void)made->plan(request);  // a refusal is shown in the view, with its code
    made->show();
    made->raise();
    if (!earlier.isEmpty()) w_->statusBar()->showMessage(tr("The songs of the earlier batch stay in %1.").arg(QDir::toNativeSeparators(earlier)));
    return QString();
}

void StudioShell::setNewSongFolder(const QString& folder) { settings()->setValue(QLatin1String(kNewSongFolderKey), folder); }

QString StudioShell::newSongFolder() const {
    return mg::gui::newSongFolder(*settings()).path;
}

bool StudioShell::connectAi(mg::ai::ConnectEntry entry) {
    if (!flow_) return false;
    const bool refused = flow_->running();  // MG-2576: the running flow keeps the name of the button that started it
    if (StudioAiConnection* ai = aiConnection(); ai && !refused) ai->setConnectEntry(entry);
    QPointer<StudioShell> self(this);
    flow_->start(w_, *offer_, [self, refused](const ConnectionOutcome& o) {
        if (!self) return;
        if (StudioAiConnection* ai = self->aiConnection(); ai && !refused) ai->setConnectEntry(mg::ai::ConnectEntry::FileConnectAi);  // for the start screen
        auto& p = *self->offer_;
        auto post = [self](const QString& text, bool assertive) {
            self->w_->statusBar()->showMessage(text);
            if (auto* alerts = self->w_->alertCenter()) alerts->post(AlertKind::Provider, assertive ? AlertLevel::Assertive : AlertLevel::Polite, text);
        };
        switch (o.kind) {
            case ConnectionOutcome::Kind::Cancelled: {
                if (!o.offlineChosen) return;  // the flow restored the session as it was before (MG-828)
                // MG-828: "Compose offline" chosen inside the flow: offline, stored and announced (never silent).
                const auto a = p.chooseOffline();
                if (auto s = self->userSettings()) saveOfferChoice(*s, mg::ai::OfferChoice::Offline);
                const auto& all = p.announcements();
                if (a) post(QString::fromStdString(a->message), false);
                else if (!all.empty()) post(QString::fromStdString(all.back().message), false);
                return;
            }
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
    if (!loc.isEmpty()) addRecentSong(loc);
}

void StudioShell::tellSongKept(const QString& folder, const QString& text) {
    addRecentSong(folder);
    if (notifications_) notifications_->center().post(shell::statusNotice(text.toStdString()));
    w_->statusBar()->showMessage(text);
}

void StudioShell::addRecentSong(const QString& loc) {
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
    // MG-600 join: the hub was built before the menus; bind its command buttons to the window's actions now.
    if (reviewHub_) {
        for (const auto& a : shell::review::actions())
            if (a.kind == shell::review::ActionKind::Command) {
                const QString id = QString::fromUtf8(a.target.data(), int(a.target.size()));
                if (auto* act = w_->findChild<QAction*>(id)) reviewHub_->bindCommand(id, act);
            }
        reviewHub_->refreshActions();
    }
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
StableId StudioShell::frontRollTrack() const {
    if (singleRollInFront_) return w_->pianoRoll() ? StableId(w_->pianoRoll()->track()) : StableId{0};
    return rollEditor_ ? rollEditor_->layers().active() : StableId{0};
}
ArrangementTimelineView* StudioShell::arrangeTimeline() const { return arrangeTimeline_.data(); }
Workspace StudioShell::workspace() const { return w_->presentation()->model().workspace(); }

bool StudioShell::switchTo(Workspace ws, CommandSource source) {
    return w_->presentation()->dispatch(wsAction(ws), source);
}

QString StudioShell::workspaceStatus() const {
    const Workspace ws = workspace();
    const shell::StudioPage p = shell::pageForWorkspace(ws);
    if (ws == Workspace::History) return tr("Page: Review > History (4 of 4)");
    return tr("Page: %1 (%2 of 4)").arg(pgLabel(p)).arg(shell::pageDigit(p));
}

void StudioShell::onViewState() {
    const Workspace ws = workspace();
    const int i = static_cast<int>(ws);
    const shell::StudioPage page = shell::pageForWorkspace(ws);
    const int pi = static_cast<int>(page);
    syncingTabs_ = true;
    if (tabs_ && tabs_->currentIndex() != pi) tabs_->setCurrentIndex(pi);
    syncingTabs_ = false;
    if (pages_ && pages_->currentWidget() != pageWidgets_[static_cast<std::size_t>(i)]) pages_->setCurrentWidget(pageWidgets_[static_cast<std::size_t>(i)]);
    // MG-596: the Review section follows the workspace (History -> History; Analyze -> the overview when History was in
    // front, otherwise the section the person chose stays).
    QString sectionChanged;
    if (studioPages_ && reviewHub_) {
        const QString current = reviewHub_->currentSection();
        const QString historyId = QString::fromUtf8(shell::kReviewHistorySection.data());
        studioPages_->syncing_ = true;
        if (ws == Workspace::History && current != historyId) {
            (void)reviewHub_->showHistory();  // Ctrl+5 -> Review > History (MG-600 seam)
            sectionChanged = historyId;
        } else if (ws == Workspace::Analyze && (current.isEmpty() || current == historyId)) {
            const QString overview = QString::fromUtf8(shell::kReviewOverviewSection.data());
            (void)reviewHub_->showSection(overview);  // Ctrl+4 from History: the hub's default section
            sectionChanged = overview;
        }
        studioPages_->syncing_ = false;
    }
    if (page == shell::StudioPage::Create) refreshCreateCard();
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
    if (studioPages_) {
        if (lastPage_ != pi) {
            lastPage_ = pi;
            emit studioPages_->pageChanged(pi);
        }
        if (!sectionChanged.isEmpty()) emit studioPages_->reviewSectionChanged(sectionChanged);
    }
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

// MG-1562: another song is shown. Tracks are numbered anew in every song, so the layers start again: all tracks visible,
// the first one active, no colours of the last song.
void StudioShell::showAllTracks() {
    auto fresh = roll::TrackLayerModel::fromSong(w_->document()->comp());
    layers_ = fresh.ok() ? std::move(fresh).take() : roll::TrackLayerModel{};
    if (trackManager_) trackManager_->refresh();  // passes the layers on to the piano roll and the timelines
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
        const roll::Viewport vp = roll_->unfoldedViewport();  // MG-1503: the folded rows are not stored
        v.zoomNum = vp.zoom.num;
        v.zoomDen = vp.zoom.den;
        v.rowHeight = vp.rowHeight;
        v.scrollX = vp.scrollX;
        v.scrollY = vp.scrollY;
    }
    if (auto* insp = w_->findChild<QDockWidget*>(QStringLiteral("dockInspector")))
        v.inspectorVisible = topTab_ == shell::TopTab::Panels ? studioDocks_.contains(insp->objectName()) : !insp->isHidden();  // MG-597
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
        roll::Viewport vp = roll_->unfoldedViewport();
        vp.zoom = roll::Zoom{v.zoomNum, v.zoomDen};
        vp.rowHeight = v.rowHeight;
        vp.scrollX = v.scrollX;
        vp.scrollY = v.scrollY;
        vp.clampScroll();
        if (vp.validate().ok()) roll_->restoreUnfoldedViewport(vp);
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

// ---- MG-2211 back and forward view history ----

shell::ViewPlace StudioShell::shownPlace() const {
    const shell::ViewSession v = captureViewSession();
    return {v.activeTrack, v.zoomNum, v.zoomDen, v.rowHeight, v.scrollX, v.scrollY};
}

void StudioShell::noteViewChange() {
    if (viewRest_ && !viewRestoring_) viewRest_->start();
}

bool StudioShell::viewResting() const { return viewRest_ && viewRest_->isActive(); }

void StudioShell::restartViewHistory() {
    viewHistory_.clear();
    if (viewRest_) viewRest_->start();  // the view the song opens with is the first place
}

void StudioShell::stepView(bool back) {
    if (!roll_ || !rollEditor_ || !viewRest_) return;
    if (viewRest_->isActive()) {  // no need to wait for the rest time
        viewRest_->stop();
        viewHistory_.visit(shownPlace());
    }
    const std::vector<StableId> broughtBack = viewHistory_.keptHere();  // MG-4127: selected by the step to this place
    const auto to = back ? viewHistory_.back(shownPlace()) : viewHistory_.forward();
    if (!to) {
        w_->statusBar()->showMessage(back ? tr("There is no earlier view.") : tr("There is no later view."));
        return;
    }
    const std::vector<StableId> held = roll_->gesture().selectedIds();  // MG-4127: before the scope changes back
    viewRestoring_ = true;
    if (rollEditor_->setActiveTrack(to->activeTrack).ok()) followRollTrack(rollEditor_->layers().active());  // a deleted track is refused: the active one stays
    roll::Viewport vp = roll_->unfoldedViewport();
    vp.zoom = roll::Zoom{to->zoomNum, to->zoomDen};
    vp.rowHeight = to->rowHeight;
    vp.scrollX = to->scrollX;
    vp.scrollY = to->scrollY;
    vp.clampScroll();
    roll_->manualHorizontalNavigation();  // while playing, the view stays where the person went
    if (vp.validate().ok()) roll_->restoreUnfoldedViewport(vp);
    // MG-4127: back at a place a finding was opened from, its notes are selected again, unless the person chose
    // something else meanwhile (a held note that is not among them, nor among those an earlier step brought back). Notes
    // deleted or not editable here are left out.
    if (!to->keptNotes.empty()) {
        const auto among = [](const std::vector<StableId>& ids, StableId n) { return std::find(ids.begin(), ids.end(), n) != ids.end(); };
        const bool chosenElse = std::any_of(held.begin(), held.end(), [&](StableId n) { return !among(to->keptNotes, n) && !among(broughtBack, n); });
        if (!chosenElse) roll_->adoptSelection(to->keptNotes);
    }
    viewRestoring_ = false;
    viewHistory_.settle(shownPlace());
    scheduleViewSave();
    w_->statusBar()->showMessage(back ? tr("Previous view.") : tr("Next view."));
}

// MG-4519 (data-model.md): 0 or the active track again: unchanged; a selected track: it becomes the active one, the
// others stay; an unselected track: it alone. The Tracks panel's row follows without activating anything.
void StudioShell::followRollTrack(StableId id) {
    if (id == 0 || selection_.activeTrack() == id) return;
    if (selection_.isSelected(id)) (void)selection_.setActiveTrack(id);
    else (void)selection_.selectTrack(id);
    const auto& ts = w_->document()->comp().tracks;
    for (int i = 0; i < int(ts.size()); ++i)
        if (ts[std::size_t(i)].id == id && w_->trackPanel()) w_->trackPanel()->setCurrentCell(i, TrackPanel::Name);
}

// MG-3113: the view shown now is recorded first, however short the person rested on it; then the bar is at the left edge.
void StudioShell::showPlace(int track, Tick tick, int pitch) {
    if (!roll_ || !rollEditor_ || !viewRest_) return;
    viewRest_->stop();
    shell::ViewPlace here = shownPlace();
    here.keptNotes = roll_->gesture().selectedIds();  // MG-4127: the notes come back with this place
    viewHistory_.visit(here, true);  // MG-4127 (reader W): nothing selected now means no notes come back here
    (void)showTopTab(shell::TopTab::Studio);
    if (workspace() != Workspace::Edit) (void)switchTo(Workspace::Edit, CommandSource::Button);
    const Composition& c = w_->document()->comp();
    if (track >= 0 && static_cast<std::size_t>(track) < c.tracks.size() && rollEditor_->setActiveTrack(c.tracks[static_cast<std::size_t>(track)].id).ok())
        followRollTrack(rollEditor_->layers().active());  // MG-4519
    const int bar = c.timeMap.positionAt(tick).bar;
    roll::Viewport vp = roll_->unfoldedViewport();
    vp.scrollX = vp.absX(c.timeMap.barToTick(bar));
    if (pitch >= 0) vp.scrollY = std::max<std::int64_t>(0, std::int64_t(roll::kMaxPitch - pitch) * vp.rowHeight - vp.height / 2);
    vp.clampScroll();
    roll_->manualHorizontalNavigation();  // while playing, the view stays where the person went
    if (vp.validate().ok()) roll_->restoreUnfoldedViewport(vp);
    w_->statusBar()->showMessage(tr("Finding at bar %1.").arg(bar + 1));
}

bool StudioShell::restoreViewSession(bool keepPage) {
    viewReady_ = false;
    viewMessage_.clear();
    refusedView_.reset();  // MG-1620: a newly opened song shows its own refusal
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
            if (keepPage) {
                const shell::ViewSession now = captureViewSession();
                view->workspace = now.workspace;
                view->level = now.level;
                view->inspectorVisible = now.inspectorVisible;
            }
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

namespace {
// MG-1315: the songs warned about in this studio session (this process, every window); kept in memory only, never stored.
mg::shell::SyncedOpenNotices& syncedOpenThisSession() {
    static mg::shell::SyncedOpenNotices warned;
    return warned;
}
}  // namespace

void StudioShell::noticeSyncedLocation() {
    StudioDocument* doc = w_->document();
    if (!notifications_ || !doc) return;
    const bool folder = doc->attached();  // a classic .mgproj file is never warned about
    const QString place = folder ? doc->workspaceFolder() : doc->path();
    if (auto n = syncedOpenThisSession().onOpened(place.toStdString(), folder)) notifications_->center().post(std::move(*n));
}

void StudioShell::showViewNotSaved(const shell::ViewSession& v, const std::string& code) {
    if (refusedView_ && *refusedView_ == v) return;  // MG-1620: once for the same oversized view
    refusedView_ = v;
    // The same words as shell::viewNotSavedMessage (MG-1620), translatable here.
    viewMessage_ = tr("The view of this song was not saved (%1); the song itself is not affected.").arg(QString::fromStdString(code));
    w_->statusBar()->showMessage(viewMessage_);
}

bool StudioShell::saveViewSession() {
    if (!viewReady_) return false;
    StudioDocument* doc = w_->document();
    const shell::ViewSession captured = captureViewSession();
    const auto text = shell::encodeViewSession(captured);
    if (!text.ok()) {  // MG-1620: more than 256 hidden tracks is refused with the view message, never dropped silently
        if (text.error().code == "shell.view.too_large") showViewNotSaved(captured, text.error().code);
        return false;
    }
    if (doc->attached()) {
        if (doc->workspaceReadOnly()) return false;  // another window owns the song: never written
        ws::WorkspaceService* svc = doc->workspaceService();
        ws::DocumentBridge* bridge = doc->bridge();
        if (!svc || !bridge) return false;
        const Status st = svc->setViewPreference(shell::viewScopeForBranch(bridge->head().branch.id.str()), std::string(shell::kViewSessionKey), text.value());
        if (!st.ok()) {
            showViewNotSaved(captured, st.error().code);
            return false;
        }
        refusedView_.reset();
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
    if (roll_ && rollEditor_) {
        roll_->setSystemContrast(systemContrast_);  // MG-1558
        roll_->setTrackPalette(roll::TrackPalette::builtin(), t, &rollEditor_->layers());
    }
    for (ArrangementTimelineView* tl : {arrangeTimeline_.data(), editTimeline_.data()})
        if (tl) tl->setTheme(t);
}

void StudioShell::setSystemContrast(const std::optional<roll::SystemContrastPairs>& pairs) {
    systemContrast_ = pairs;
    if (roll_) roll_->setSystemContrast(pairs);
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
    // MG-1076 FR-004: folding the area that holds focus moves focus to the page's centre editor.
    QWidget* f = QApplication::focusWidget();
    bool holdsFocus = false;
    if (!fold_.folded(a) && f)
        for (QDockWidget* d : openDocksIn(a)) holdsFocus = holdsFocus || d->isAncestorOf(f);
    if (holdsFocus && focusRecovery_) focusRecovery_->recoverTo(centreEditor(), QStringLiteral("area_folded"));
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
    if (!w_->isVisible() || topTab_ != shell::TopTab::Studio) return;  // MG-597: no automatic folds behind the Panels tab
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

namespace mg::gui {
ReviewHub* StudioShell::reviewHub() const { return reviewHub_.data(); }
}  // namespace mg::gui

namespace mg::gui {
bool StudioShell::fitPending() const { return fitTimer_ && fitTimer_->isActive(); }
}  // namespace mg::gui
