// Panel help and guided empty states (MG-599). See panel_help.h.
#include "panel_help.h"

#include <algorithm>
#include <initializer_list>

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDockWidget>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QScrollBar>
#include <QTabWidget>
#include <QTimer>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>

#include "composer_session.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/shell/a11y_rules.h"
#include "midigenesis/shell/consolidation.h"
#include "midigenesis/shell/ia_catalogue.h"
#include "midigenesis/shell/song_content.h"
#include "palette_routes.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }

const mg::shell::IaItem* catalogueItem(const QString& id) {
    const auto& cat = mg::shell::embeddedIaCatalogue();
    return cat.ok() ? cat.value().find(id.toStdString()) : nullptr;
}

// Labels are read by their own text (no fixed accessible name hiding it, MG-530) and take no keyboard focus, so the
// Tab order of every panel is unchanged; the help button is the keyboard stop.
QLabel* makeTextLabel(QWidget* parent) {
    auto* l = new QLabel(parent);
    l->setTextFormat(Qt::PlainText);
    l->setWordWrap(true);
    l->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return l;
}

// Where a panel lives: the catalogue's placement text without its feature ids, else its home type in words.
QString homeText(const mg::shell::IaItem& item) {
    static const QRegularExpression ids(QStringLiteral("\\s*\\(MG-\\d+(, MG-\\d+)*\\)"));
    if (const QString now = q(item.current).remove(ids).trimmed(); !now.isEmpty()) return now;
    if (item.homeType == "studio") return QObject::tr("a Studio page");
    if (item.homeType == "contextual") return QObject::tr("shown where it is needed");
    if (item.homeType == "panels") return QObject::tr("the Panels tab");
    if (item.homeType == "palette") return QObject::tr("the command palette");
    if (item.homeType != "settings") return {};
    for (const auto& s : mg::shell::embeddedIaCatalogue().value().settingsSections)
        if (s.id == item.homeTarget) return QObject::tr("Settings: %1").arg(q(s.name));
    return QObject::tr("Settings: %1").arg(q(item.homeTarget));
}

// MG-2585: the help view, a small popup beside the help button. It takes the keyboard while it is open; Escape closes it
// and gives the focus back to the widget that had it. A click elsewhere closes it, as for every popup.
class PanelHelpView : public QFrame {
public:
    explicit PanelHelpView(QWidget* parent) : QFrame(parent, Qt::Popup) {
        setObjectName(QStringLiteral("panelHelpView"));
        setFrameShape(QFrame::StyledPanel);
        setFocusPolicy(Qt::StrongFocus);
        rows_ = new QVBoxLayout(this);
        rows_->setContentsMargins(8, 6, 8, 6);
        rows_->setSpacing(4);
    }

    void open(const QString& name, const QStringList& lines, QPoint at) {
        static QPointer<PanelHelpView> shown;
        if (shown && shown != this) shown->close();
        shown = this;
        if (!isVisible()) before_ = QApplication::focusWidget();
        setAccessibleName(name);
        setAccessibleDescription(lines.join(QLatin1Char('\n')));
        while (QLayoutItem* old = rows_->takeAt(0)) {
            delete old->widget();
            delete old;
        }
        for (const QString& line : lines) {
            auto* l = makeTextLabel(this);
            l->setObjectName(QStringLiteral("panelHelpLine"));
            l->setText(line);
            l->setMinimumWidth(360);
            rows_->addWidget(l);
        }
        adjustSize();
        move(at);
        show();
        setFocus(Qt::PopupFocusReason);
    }

protected:
    void keyPressEvent(QKeyEvent* event) override {
        if (event->key() != Qt::Key_Escape) return QFrame::keyPressEvent(event);
        event->accept();
        close();
        if (!before_) return;
        before_->activateWindow();  // always: the popup's own activation can still be on its way and would win
        before_->setFocus(Qt::PopupFocusReason);
    }

private:
    QVBoxLayout* rows_;
    QPointer<QWidget> before_;
};
}  // namespace

// ---- PanelHelpHeader ----

PanelHelpHeader::PanelHelpHeader(const QString& catalogueId, QWidget* parent) : QFrame(parent), id_(catalogueId) {
    setObjectName(QStringLiteral("panelHelpHeader"));
    setFrameShape(QFrame::NoFrame);
    if (const auto* item = catalogueItem(id_)) {
        known_ = true;
        name_ = q(item->name);
        help_ = q(item->help);
    }
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(4, 2, 4, 2);
    root->setSpacing(2);
    auto* row = new QHBoxLayout();
    row->setSpacing(4);
    text_ = makeTextLabel(this);
    text_->setObjectName(QStringLiteral("panelHelpText"));
    if (known_) text_->setText(name_ + QStringLiteral(": ") + help_);
    row->addWidget(text_, 1);
    helpButton_ = new QToolButton(this);
    helpButton_->setObjectName(QStringLiteral("panelHelpButton"));
    helpButton_->setText(QStringLiteral("?"));
    helpButton_->setFocusPolicy(Qt::StrongFocus);
    helpButton_->setAccessibleName(tr("Help: %1").arg(known_ ? name_ : id_));
    helpButton_->setToolTip(tr("Help: %1").arg(known_ ? name_ : id_));
    helpButton_->setEnabled(known_);
    row->addWidget(helpButton_, 0, Qt::AlignTop);
    root->addLayout(row);
    tabText_ = makeTextLabel(this);
    tabText_->setObjectName(QStringLiteral("panelHelpTabText"));
    tabText_->hide();
    root->addWidget(tabText_);
    empty_ = new QFrame(this);
    empty_->setObjectName(QStringLiteral("panelHelpEmpty"));
    empty_->setFrameShape(QFrame::StyledPanel);
    auto* er = new QVBoxLayout(empty_);
    er->setContentsMargins(6, 4, 6, 4);
    emptyText_ = makeTextLabel(empty_);
    emptyText_->setObjectName(QStringLiteral("panelHelpEmptyReason"));
    er->addWidget(emptyText_);
    primary_ = new QPushButton(empty_);
    primary_->setObjectName(QStringLiteral("panelHelpPrimary"));
    primary_->hide();
    er->addWidget(primary_, 0, Qt::AlignLeft);
    empty_->hide();
    root->addWidget(empty_);
    connect(helpButton_, &QToolButton::clicked, this, [this] { showHelp(); });
    connect(primary_, &QPushButton::clicked, this, [this] {
        if (window_ && !actionId_.isEmpty()) (void)runWindowCommand(*window_, actionId_);
    });
}

void PanelHelpHeader::setTabId(const QString& tabCatalogueId) {
    const auto* item = tabCatalogueId.isEmpty() ? nullptr : catalogueItem(tabCatalogueId);
    tabId_ = item ? tabCatalogueId : QString();
    tabHelp_ = item ? q(item->help) : QString();
    if (item) {
        tabText_->setText(q(item->name) + QStringLiteral(": ") + tabHelp_);
        tabText_->show();
    } else {
        tabText_->clear();
        tabText_->hide();
    }
}

void PanelHelpHeader::setEmptyState(const EmptyState& state, MainWindow* window) {
    window_ = window;
    actionId_ = state.actionId;
    emptyReason_ = state.reason;
    emptyText_->setText(state.reason);
    primary_->setText(state.actionLabel);
    primary_->setAccessibleDescription(state.reason);
    primary_->setVisible(!state.actionId.isEmpty() && !state.actionLabel.isEmpty());
    syncPrimary();
    empty_->show();
    emptyShown_ = true;
}

void PanelHelpHeader::clearEmptyState() {
    emptyShown_ = false;
    emptyReason_.clear();
    actionId_.clear();
    empty_->hide();
}

void PanelHelpHeader::syncPrimary() {
    QAction* a = (window_ && !actionId_.isEmpty()) ? window_->findChild<QAction*>(actionId_) : nullptr;
    const bool enabled = a && a->isEnabled();
    primary_->setEnabled(enabled);
    if (!enabled && a) {
        const QString why = a->statusTip().isEmpty() ? tr("Not available now") : a->statusTip();
        primary_->setToolTip(why);
        primary_->setAccessibleDescription(emptyReason_ + QStringLiteral(" ") + tr("Unavailable: %1").arg(why));
    } else {
        primary_->setToolTip(QString());
    }
}

void PanelHelpHeader::showHelp() {
    const QString id = tabId_.isEmpty() ? id_ : tabId_;
    QStringList lines = helpLines(id_);
    if (!tabId_.isEmpty())
        for (const QString& line : helpLines(tabId_)) lines << tr("Tab %1").arg(line);
    if (!helpView_) helpView_ = new PanelHelpView(this);
    static_cast<PanelHelpView*>(helpView_.data())
        ->open(tr("Help: %1").arg(name_), lines, helpButton_->mapToGlobal(QPoint(0, helpButton_->height())));
    emit helpRequested(id);
}

QStringList PanelHelpHeader::helpLines(const QString& catalogueId) {
    const auto* item = catalogueItem(catalogueId);
    const auto* group = item ? mg::shell::embeddedIaCatalogue().value().group(item->panelsGroup) : nullptr;
    const auto said = [](const QString& text) { return text.isEmpty() ? tr("not listed") : text; };
    return {tr("Panel: %1").arg(item ? said(q(item->name)) : catalogueId), tr("Help: %1").arg(said(item ? q(item->help) : QString())),
            tr("Home: %1").arg(said(item ? homeText(*item) : QString())), tr("Panels group: %1").arg(said(group ? q(group->name) : QString())),
            tr("Keys: %1").arg(said(item ? q(item->keys) : QString()))};
}

// ---- PanelScrollArea ----

PanelScrollArea::PanelScrollArea(QWidget* parent) : QScrollArea(parent) {}

void PanelScrollArea::setHeader(QWidget* header) {
    if (header_) header_->removeEventFilter(this);
    header_ = header;
    if (header_) {
        header_->setParent(this);
        header_->installEventFilter(this);
        header_->show();
    }
    layoutHeader();
    scheduleReadingOrder();
}

void PanelScrollArea::showEvent(QShowEvent* event) {
    QScrollArea::showEvent(event);
    scheduleReadingOrder();
}

void PanelScrollArea::scheduleReadingOrder() {
    if (orderPending_) return;
    orderPending_ = true;
    QTimer::singleShot(0, this, [this] {
        orderPending_ = false;
        orderHeaderFirst();
    });
}

void PanelScrollArea::orderHeaderFirst() {
    // MG-2787: the MG-608 reading-order rule applied to panels. The panel's Tab stops, in Tab order, may move upward at
    // most once (the wrap back to the top); otherwise the header comes first and the content's outermost controls follow
    // from top to bottom (then left to right). Only the order inside this panel changes; a panel that already reads top
    // down is left alone.
    if (!header_ || !isVisible()) return;
    QList<QWidget*> stops;
    QWidget* start = this;
    QWidget* c = start->nextInFocusChain();
    for (int guard = 0; c && c != start && guard < 20000; ++guard, c = c->nextInFocusChain())
        if (isAncestorOf(c) && (c->focusPolicy() & Qt::TabFocus) && !c->focusProxy() && c->isVisibleTo(this) && c->isEnabled())
            stops << c;
    auto topLeft = [this](QWidget* w) { return w->mapTo(this, QPoint(0, 0)); };
    std::vector<mg::shell::TabStop> cycle;
    for (QWidget* w : stops) cycle.push_back({topLeft(w).x(), topLeft(w).y()});
    if (stops.size() < 2 || mg::shell::readingOrderUpMoves(cycle) <= 1) return;
    // Qt moves a compound widget together with its focus children, so only the outermost stops are reordered: a nested
    // table keeps its cell controls right after it.
    QList<QWidget*> head, outer;
    for (QWidget* w : stops) {
        bool nested = false;
        for (QWidget* o : stops) nested = nested || (o != w && o->isAncestorOf(w) && header_->isAncestorOf(o) == header_->isAncestorOf(w));
        if (nested) continue;
        (header_->isAncestorOf(w) ? head : outer) << w;
    }
    std::stable_sort(outer.begin(), outer.end(), [&](QWidget* a, QWidget* b) {
        const QPoint pa = topLeft(a), pb = topLeft(b);
        return pa.y() != pb.y() ? pa.y() < pb.y() : pa.x() < pb.x();
    });
    const QList<QWidget*> order = head + outer;
    for (int i = 0; i + 1 < order.size(); ++i) QWidget::setTabOrder(order[i], order[i + 1]);
}

void PanelScrollArea::layoutHeader() {
    if (!header_) {
        setViewportMargins(0, 0, 0, 0);
        return;
    }
    const int fw = frameWidth();
    const int w = std::max(0, width() - 2 * fw);
    const int h = header_->hasHeightForWidth() ? header_->heightForWidth(w) : header_->sizeHint().height();
    header_->setGeometry(fw, fw, w, h);
    setViewportMargins(0, h, 0, 0);
}

void PanelScrollArea::resizeEvent(QResizeEvent* event) {
    QScrollArea::resizeEvent(event);
    layoutHeader();
}

bool PanelScrollArea::eventFilter(QObject* watched, QEvent* event) {
    if (watched == header_ && (event->type() == QEvent::LayoutRequest || event->type() == QEvent::Show || event->type() == QEvent::Hide))
        layoutHeader();
    return QScrollArea::eventFilter(watched, event);
}

// ---- empty-state rules ----

const std::vector<EmptyRule>& emptyRules() {
    using K = EmptyKind;
    static const char* kContainer = "a container: its tabs carry the empty states";
    static const char* kSetup = "setup and status of providers are always shown";
    static const char* kStatus = "a status list; an empty list is its normal state and needs no action";
    static const char* kCatalogue = "lists built-in content that is always present";
    static const char* kEditor = "an editor or form that is usable before a song exists";
    static const std::vector<EmptyRule> k{
        {"dock:dockTracks", K::NoNotes, nullptr},
        {"dock:dockChords", K::NoNotes, nullptr},
        {"dock:dockQuality", K::NoNotes, nullptr},
        {"dock:dockVariations", K::NoNotes, nullptr},
        {"dock:dockEvaluation", K::NoNotes, nullptr},
        {"dock:dockMgl", K::Never, kEditor},
        {"dock:dockGenerators", K::Never, kCatalogue},
        {"dock:instrumentPreviewDock", K::Never, kCatalogue},
        {"dock:instrumentBrowserDock", K::Never, kCatalogue},
        {"dock:trackMixerDock", K::NoNotes, nullptr},
        {"dock:dockJobs", K::Never, kStatus},
        {"dock:dockAiActivity", K::NoWorkspace, nullptr},
        {"dock:dockLibrary", K::NoLibrarySongs, nullptr},
        {"dock:dockCompare", K::NoWorkspace, nullptr},
        {"dock:dockComposer", K::Never, kContainer},
        {"dock:dockEnergyCurve", K::NoNotes, nullptr},
        {"dock:dockHarmonyLane", K::NoNotes, nullptr},
        {"dock:dockMotifLane", K::NoNotes, nullptr},
        {"dock:dockAlbum", K::NoWorkspace, nullptr},  // MG-1414
        {"dock:dockBoundaryCadences", K::NoNotes, nullptr},  // MG-3030
        {"dock:dockPunchJoins", K::NoNotes, nullptr},        // MG-3030 (the no-range case is the panel's own sentence)
        {"dock:dockInspector", K::NoNotes, nullptr},
        {"dock:dockFindingAudition", K::NoNotes, nullptr},  // MG-3794
        {"dock:dockNotifications", K::Never, kStatus},
        {"dock:dockProviders", K::Never, kSetup},
        {"dock:dockRoles", K::NoWorkspace, nullptr},
        {"dock:dockSectionEdit", K::NoSectionNotes, nullptr},
        {"dock:dockTrackManager", K::NoNotes, nullptr},
        {"tab:dockProviders/setup", K::Never, kSetup},
        {"tab:dockProviders/providerStudio", K::Never, kSetup},
        {"tab:dockComposer/session", K::NoSession, nullptr},
        {"tab:dockComposer/workbench", K::Never, kEditor},
        {"tab:dockComposer/brief", K::Never, kEditor},
        {"tab:dockComposer/ai_song", K::Never, "guided steps that state their own progress and what is missing"},
        {"tab:dockComposer/templates", K::Never, kCatalogue},
        {"tab:dockComposer/history", K::NoWorkspace, nullptr},
        {"tab:dockComposer/plan_card", K::Never, kEditor},
        {"tab:dockComposer/plan_editor", K::NoWorkspace, nullptr},
        {"tab:dockComposer/regions", K::NoWorkspace, nullptr},
        {"tab:dockComposer/approvals", K::NoWorkspace, nullptr},
        {"tab:dockComposer/proposal", K::NoWorkspace, nullptr},
        {"tab:dockComposer/correction", K::NoWorkspace, nullptr},
        {"tab:dockComposer/variants", K::NoWorkspace, nullptr},
        {"tab:dockComposer/run_policy", K::NoWorkspace, nullptr},
        {"tab:dockComposer/run_controls", K::NoWorkspace, nullptr},
        {"tab:dockComposer/next_step", K::NoWorkspace, nullptr},
        {"tab:dockComposer/offline_fallback", K::NoWorkspace, nullptr},
        {"tab:dockComposer/cost_tokens", K::NoWorkspace, nullptr},
        {"tab:dockComposer/ai_verbs", K::NoWorkspace, nullptr},
        {"tab:dockComposer/kept_candidates", K::NoWorkspace, nullptr},
        {"tab:dockComposer/song_factory", K::NoWorkspace, nullptr},
        {"tab:dockCompare/browser", K::NoWorkspace, nullptr},
        {"tab:dockCompare/diff", K::NoWorkspace, nullptr},
        {"tab:dockCompare/side_by_side", K::NoWorkspace, nullptr},
        {"tab:dockCompare/ab", K::NoWorkspace, nullptr},
        {"tab:dockCompare/metrics", K::NoWorkspace, nullptr},
        {"tab:dockCompare/notes", K::NoWorkspace, nullptr},
        {"tab:dockCompare/preferences", K::NoWorkspace, nullptr},
        {"tab:dockCompare/revision", K::NoWorkspace, nullptr},
        {"tab:dockCompare/ranking", K::NoWorkspace, nullptr},
        {"tab:dockRoles/catalog", K::Never, kCatalogue},
        {"tab:dockRoles/cards", K::NoWorkspace, nullptr},
        {"tab:dockRoles/progress", K::NoWorkspace, nullptr},
        {"tab:dockRoles/filters", K::NoWorkspace, nullptr},
        {"tab:dockRoles/settings", K::NoWorkspace, nullptr},
        {"tab:dockRoles/coverage", K::NoWorkspace, nullptr},
        {"tab:dockRoles/queue", K::NoWorkspace, nullptr},
        {"tab:dockRoles/findings", K::NoWorkspace, nullptr},
        {"tab:dockRoles/handoffs", K::NoWorkspace, nullptr},
        {"tab:dockRoles/conflicts", K::NoWorkspace, nullptr},
        {"tab:dockRoles/results", K::NoWorkspace, nullptr},
        {"tab:dockRoles/stages", K::NoWorkspace, nullptr},
        {"tab:dockRoles/album_loop", K::NoWorkspace, nullptr},  // MG-1596
        {"panel:RegionLockPanel", K::NoNotes, nullptr},
        {"panel:ArrangementTemplatePanel", K::Never, kCatalogue},
        {"panel:TimelineComparePanel", K::NoWorkspace, nullptr},
        {"panel:AgentOverlayPanel", K::NoWorkspace, nullptr},
    };
    return k;
}

const EmptyRule* emptyRuleFor(std::string_view panelId) {
    for (const auto& r : emptyRules())
        if (panelId == r.panelId) return &r;
    return nullptr;
}

// ---- installer ----

namespace {

// MG-3782: a song with chords and no notes (a chord sketch) is not an empty song.
bool songHasNotes(MainWindow& w) { return w.document() && mg::shell::songHasContent(w.document()->comp()); }

QString firstAction(MainWindow& w, std::initializer_list<const char*> ids) {
    for (const char* id : ids)
        if (w.findChild<QAction*>(QString::fromLatin1(id))) return QString::fromLatin1(id);
    return {};
}

QString pageKey(QWidget* page) {
    if (!page) return {};
    const QString t = page->property("mgTab").toString();
    return t.isEmpty() ? page->property("roleView").toString() : t;
}

// Keeps one dock's header in step with its current tab and its empty condition.
class DockHelp : public QObject {
public:
    DockHelp(MainWindow& w, QDockWidget* dock, PanelHelpHeader* header) : QObject(header), w_(w), dock_(dock), header_(header) {
        dock->installEventFilter(this);
        if (w.document()) {
            connect(w.document(), &StudioDocument::changed, this, [this] { refresh(); }, Qt::QueuedConnection);
            connect(w.document(), &StudioDocument::projectOpened, this, [this] { refresh(); }, Qt::QueuedConnection);
        }
        // MG-2585: what the section and session rules read
        if (QWidget* panel = dock->widget()) section_ = panel->findChild<QComboBox*>(QStringLiteral("sectionEditSection"));
        if (section_) connect(section_, &QComboBox::currentIndexChanged, this, [this] { refresh(); }, Qt::QueuedConnection);
        if (w.composerSession()) session_ = w.composerSession()->service();
        if (session_) connect(session_, &ComposerSessionService::updated, this, [this] { refresh(); }, Qt::QueuedConnection);
        attachTabs();
        refresh();
    }

    void refresh() {
        attachTabs();
        QString tab;
        if (tabs_) {
            const QString key = pageKey(tabs_->currentWidget());
            if (!key.isEmpty()) tab = QStringLiteral("tab:%1/%2").arg(dock_->objectName(), key);
        }
        header_->setTabId(tab);
        const QString target = header_->tabId().isEmpty() ? header_->catalogueId() : header_->tabId();
        const EmptyRule* rule = emptyRuleFor(target.toStdString());
        if (!rule && !header_->tabId().isEmpty()) rule = emptyRuleFor(header_->catalogueId().toStdString());
        PanelHelpHeader::EmptyState s;
        bool empty = false;
        if (rule) {
            switch (rule->kind) {
                case EmptyKind::Never: break;
                case EmptyKind::NoWorkspace:
                    empty = !w_.document() || !w_.document()->workspaceService();
                    s.reason = QObject::tr("No song workspace is open, so there is nothing to show yet.");
                    s.actionId = firstAction(w_, {"actionNewSong", "actionOpen"});
                    s.actionLabel = s.actionId == QLatin1String("actionNewSong") ? QObject::tr("New song...") : QObject::tr("Open...");
                    break;
                case EmptyKind::NoNotes:
                    empty = !songHasNotes(w_);
                    s.reason = QObject::tr("The song has no notes yet.");
                    s.actionId = firstAction(w_, {"actionCompose"});
                    s.actionLabel = QObject::tr("Compose...");
                    break;
                case EmptyKind::NoSectionNotes: {
                    const int index = section_ ? section_->currentIndex() : -1;
                    empty = !w_.document() || !mg::shell::sectionHasContent(w_.document()->comp(), index);
                    s.reason = QObject::tr("The song has no notes yet.");
                    if (empty && songHasNotes(w_)) {
                        const QString label = q(w_.document()->comp().sections[static_cast<std::size_t>(index)].label);
                        s.reason = label.isEmpty() ? QObject::tr("Section %1 has no notes yet; other sections do.").arg(index + 1)
                                                   : QObject::tr("Section %1 has no notes yet; other sections do.").arg(label);
                    }
                    s.actionId = firstAction(w_, {"actionCompose"});
                    s.actionLabel = QObject::tr("Compose...");
                    break;
                }
                case EmptyKind::NoSession:
                    empty = !session_ || !session_->hasSession();
                    s.reason = QObject::tr(
                        "No composer session has run in this song yet. Start one from a brief or from the MGL plan with the buttons below.");
                    break;
                case EmptyKind::NoLibrarySongs: {
                    auto* table = dock_->findChild<QTableWidget*>();
                    empty = table && table->rowCount() == 0;
                    s.reason = QObject::tr("No songs are stored on this computer yet.");
                    s.actionId = firstAction(w_, {"actionNewSong", "actionNew"});
                    s.actionLabel = QObject::tr("New song...");
                    break;
                }
            }
        }
        if (empty) header_->setEmptyState(s, &w_);
        else header_->clearEmptyState();
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (watched == dock_ && event->type() == QEvent::Show) refresh();
        return QObject::eventFilter(watched, event);
    }

private:
    MainWindow& w_;
    QDockWidget* dock_;
    PanelHelpHeader* header_;
    QPointer<QTabWidget> tabs_;
    QPointer<QComboBox> section_;
    QPointer<ComposerSessionService> session_;

    // The first tab widget of the panel whose pages carry a tab key (tabs may be rebuilt, e.g. Roles).
    void attachTabs() {
        if (tabs_) return;
        auto* sa = qobject_cast<QScrollArea*>(dock_->widget());
        QWidget* content = sa ? sa->widget() : dock_->widget();
        if (!content) return;
        QList<QTabWidget*> candidates = content->findChildren<QTabWidget*>();
        if (auto* self = qobject_cast<QTabWidget*>(content)) candidates.prepend(self);
        for (QTabWidget* t : candidates) {
            bool keyed = t->property("mgHelpTabs").toBool();
            for (int i = 0; i < t->count() && !keyed; ++i) keyed = !pageKey(t->widget(i)).isEmpty();
            // Roles views are rebuilt per song; their tab widget is known by name even while empty.
            if (!keyed && t->objectName() != QLatin1String("roleViewsTabs")) continue;
            tabs_ = t;
            // Queued: tab widgets emit currentChanged while the window is being destroyed (pages removed); a queued
            // refresh is dropped with this object instead of reading half-destroyed panels.
            connect(t, &QTabWidget::currentChanged, this, [this] { refresh(); }, Qt::QueuedConnection);
            break;
        }
    }
};

}  // namespace

PanelHelpHeader* panelHelpHeader(QDockWidget* dock) {
    auto* sa = dock ? qobject_cast<PanelScrollArea*>(dock->widget()) : nullptr;
    return sa ? qobject_cast<PanelHelpHeader*>(sa->header()) : nullptr;
}

void installPanelHelp(MainWindow& w) {
    const auto& cat = mg::shell::embeddedIaCatalogue();
    if (!cat.ok()) return;  // no invented text; test_panel_help fails
    const std::string shell = w.shellName().toStdString();
    for (QDockWidget* dock : w.findChildren<QDockWidget*>()) {
        auto* sa = qobject_cast<PanelScrollArea*>(dock->widget());
        if (!sa || sa->header()) continue;
        const std::string name = dock->objectName().toStdString();
        if (shell == "studio2" && mg::shell::isConsolidatedDock(name)) continue;  // "moved to" placeholder (MG-399)
        const auto* owner = cat.value().owner("dock:" + name, shell);
        if (!owner) continue;
        auto* header = new PanelHelpHeader(q(owner->id), sa);
        sa->setHeader(header);
        new DockHelp(w, dock, header);
    }
}

}  // namespace mg::gui
