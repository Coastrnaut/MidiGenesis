#include "studio_shell.h"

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

#include "accessible_naming.h"
#include "mainwindow.h"
#include "midigenesis/shell/switcher.h"
#include "pianoroll_edit.h"
#include "pianoroll_keyboard.h"
#include "pianoroll_raster.h"
#include "roll_audition_bridge.h"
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
    auto* compose = new QWidget(pages_);  // MG-394 replaces the placeholder with the Simple compose page
    {
        compose->setObjectName(QStringLiteral("composePage"));
        auto* lay = new QVBoxLayout(compose);
        auto* hint = new QLabel(tr("Describe a song and create it with Generate > Compose (Ctrl+G)."), compose);
        lay->addWidget(hint);
        lay->addStretch(1);
    }
    pageWidgets_[0] = compose;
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
    if (arrangeTimeline_) {
        arrangeTimeline_->setSelectionModel(nullptr);
        arrangeTimeline_->setPlayhead(nullptr);
    }
    if (keys_) keys_->setAuditionOutput(nullptr);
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
    auto* row = new QHBoxLayout(header_);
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

void StudioShell::registerCommands() {
    auto& disp = w_->presentation()->dispatcher();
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
    onViewState();
}

void StudioShell::restoreState() {
    auto s = settings();
    restored_ = true;
    const auto saved = shell::restoreWorkspace(s->value(QString::fromUtf8(shell::kWorkspaceSettingKey.data())).toString().toStdString());
    (void)w_->presentation()->dispatch(wsAction(saved.workspace), CommandSource::Script);
    onViewState();
    if (saved.invalid) w_->statusBar()->showMessage(tr("The saved workspace was not recognised; showing Compose."));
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
