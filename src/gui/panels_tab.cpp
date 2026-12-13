// Round 4 Panels tab (MG-597). See panels_tab.h.
#include "panels_tab.h"

#include <QDockWidget>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "keymap.h"
#include "mainwindow.h"
#include "midigenesis/shell/ia_catalogue.h"
#include "midigenesis/shell/pages.h"
#include "panel_help.h"
#include "review_hub.h"
#include "studio_shell.h"

#include "mac_enter_activates.h"  // MAC-RUN-011

namespace mg::gui {

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }
constexpr int kIdRole = Qt::UserRole + 1;
// The page that shows a dock by default (for "Show on its page"), in words.
}  // namespace

PanelsTab::PanelsTab(MainWindow* window, QWidget* parent) : QWidget(parent), w_(window) {
    setObjectName(QStringLiteral("panelsTab"));
    setAccessibleName(tr("Panels"));
    addCatalogueAnchors();
    buildUi();
    rebuildTree();
    showAnchorText(nullptr);
}

PanelsTab::~PanelsTab() { returnAll(); }

void PanelsTab::addCatalogueAnchors() {
    const auto& cat = shell::iaCatalogue();
    for (const auto& g : cat.panelsGroups)
        for (const shell::IaItem* it : cat.panelsIn(g.id)) {
            auto ref = shell::panelRefForItem(it->id);
            QString dock = ref ? qs(ref->dock) : QString(), tab = ref ? qs(ref->tab) : QString();
            // MG-600: the docks and composer tabs whose content the Review hub adopts, and the hub's own timeline panel.
            QString hubView = StudioShell::reviewViewFor(dock, tab);
            if (it->id == "panel:TimelineComparePanel") hubView = QStringLiteral("timeline");
            if (dock.isEmpty() && hubView.isEmpty()) continue;  // shell_pages_check proves every catalogued panel resolves
            anchors_.push_back({qs(it->id), qs(g.id), qs(it->name), qs(it->purpose), qs(it->help), dock, tab, hubView});
        }
}

void PanelsTab::buildUi() {
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    auto* split = new QSplitter(Qt::Horizontal, this);
    split->setObjectName(QStringLiteral("panelsSplitter"));
    split->setChildrenCollapsible(false);
    row->addWidget(split);
    tree_ = new QTreeWidget(split);
    tree_->setObjectName(QStringLiteral("panelsTree"));
    tree_->setAccessibleName(tr("Panels by task"));
    tree_->setAccessibleDescription(tr("Every panel of the studio grouped by task; Enter opens the panel here"));
    tree_->setHeaderHidden(true);
    tree_->setColumnCount(1);
    tree_->setUniformRowHeights(true);
    tree_->setMinimumWidth(240);
    split->addWidget(tree_);
    auto* right = new QWidget(split);
    auto* col = new QVBoxLayout(right);
    topCol_ = col;
    col->setContentsMargins(8, 4, 8, 4);
    title_ = new QLabel(right);
    title_->setObjectName(QStringLiteral("panelsTitle"));
    title_->setTextFormat(Qt::PlainText);
    QFont f = title_->font();
    f.setBold(true);
    title_->setFont(f);
    col->addWidget(title_);
    purpose_ = new QLabel(right);
    purpose_->setObjectName(QStringLiteral("panelsPurpose"));
    purpose_->setWordWrap(true);
    purpose_->setTextFormat(Qt::PlainText);
    purpose_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    col->addWidget(purpose_);
    help_ = new QLabel(right);
    help_->setObjectName(QStringLiteral("panelsIntro"));
    help_->setWordWrap(true);
    help_->setTextFormat(Qt::PlainText);
    help_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    col->addWidget(help_);
    auto* actions = new QHBoxLayout;
    showOnPage_ = new QPushButton(tr("Show on its page"), right);
    showOnPage_->setObjectName(QStringLiteral("panelsShowOnPage"));
    showOnPage_->setToolTip(tr("Put this panel back on its Studio page and go there; the panel keeps what it shows"));
    actions->addWidget(showOnPage_);
    actions->addStretch(1);
    col->addLayout(actions);
    stack_ = new QStackedWidget(right);
    stack_->setObjectName(QStringLiteral("panelsStack"));
    empty_ = new QLabel(tr("Pick a panel on the left. It moves here with everything it shows, and goes back to its Studio "
                           "page when you open it there. Opening a panel sends nothing."), stack_);
    static_cast<QLabel*>(empty_)->setWordWrap(true);
    static_cast<QLabel*>(empty_)->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    empty_->setObjectName(QStringLiteral("panelsEmpty"));
    hostArea_ = new QWidget(stack_);
    hostArea_->setObjectName(QStringLiteral("panelsHost"));
    hostArea_->setAccessibleName(tr("Open panel"));
    auto* hostLay = new QVBoxLayout(hostArea_);
    hostLay->setContentsMargins(0, 0, 0, 0);
    stack_->addWidget(empty_);
    stack_->addWidget(hostArea_);
    col->addWidget(stack_, 1);
    split->addWidget(right);
    split->setStretchFactor(1, 1);
    exposeLabelTextTree(right);

    connect(tree_, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* cur, QTreeWidgetItem*) {
        if (selecting_ || !cur) return;
        const QString id = cur->data(0, kIdRole).toString();
        if (id.isEmpty()) {  // a group row: show its purpose, open nothing
            showAnchorText(nullptr);
            return;
        }
        (void)open(id);
    });
#ifdef Q_OS_MACOS
    enterActivates(tree_);  // MAC-RUN-011
#endif
    connect(tree_, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* it, int) {
        const QString id = it ? it->data(0, kIdRole).toString() : QString();
        if (!id.isEmpty() && open(id) && held_) focusFirstIn(held_);
    });
    connect(showOnPage_, &QPushButton::clicked, this, [this] {
        const QString dock = heldDock();
        if (dock.isEmpty()) return;
        emit showOnPageRequested(dock);
    });
}

void PanelsTab::rebuildTree() {
    selecting_ = true;
    tree_->clear();
    const auto& cat = shell::iaCatalogue();
    for (const auto& g : cat.panelsGroups) {
        auto* gi = new QTreeWidgetItem(tree_, {qs(g.name)});
        gi->setToolTip(0, qs(g.purpose));
        gi->setData(0, Qt::AccessibleDescriptionRole, qs(g.purpose));
        gi->setData(0, kIdRole, QString());
        gi->setData(0, Qt::UserRole + 2, qs(g.id));
        QFont f = gi->font(0);
        f.setBold(true);
        gi->setFont(0, f);
        for (const auto& a : anchors_) {
            if (a.group != qs(g.id)) continue;
            auto* pi = new QTreeWidgetItem(gi, {a.name});
            pi->setData(0, kIdRole, a.id);
            pi->setToolTip(0, a.purpose);
            pi->setData(0, Qt::AccessibleDescriptionRole, a.purpose);
        }
        gi->setExpanded(true);
    }
    selecting_ = false;
}

const PanelsTab::Anchor* PanelsTab::findAnchor(const QString& panelId) const {
    for (const auto& a : anchors_)
        if (a.id == panelId) return &a;
    return nullptr;
}

QStringList PanelsTab::groupIds() const {
    QStringList out;
    for (const auto& g : shell::iaCatalogue().panelsGroups) out << qs(g.id);
    return out;
}

bool PanelsTab::anchor(const QString& panelId, const QString& group, const QString& dockName, const QString& tabId) {
    if (panelId.isEmpty() || dockName.isEmpty() || !groupIds().contains(group)) {
        message_ = tr("Not anchored: a panel needs an id, a dock and a known group");
        return false;
    }
    Anchor a{panelId, group, panelId, {}, {}, dockName, tabId};
    if (const shell::IaItem* it = shell::iaCatalogue().find(panelId.toStdString())) {
        a.name = qs(it->name);
        a.purpose = qs(it->purpose);
        a.help = qs(it->help);
    }
    bool replaced = false;
    for (auto& x : anchors_)
        if (x.id == panelId) {
            x = a;
            replaced = true;
        }
    if (!replaced) anchors_.push_back(a);
    rebuildTree();
    if (!current_.isEmpty())
        if (auto* it = itemFor(current_)) {
            selecting_ = true;
            tree_->setCurrentItem(it);
            selecting_ = false;
        }
    return true;
}

QTreeWidgetItem* PanelsTab::itemFor(const QString& panelId) const {
    for (int g = 0; g < tree_->topLevelItemCount(); ++g) {
        QTreeWidgetItem* gi = tree_->topLevelItem(g);
        for (int i = 0; i < gi->childCount(); ++i)
            if (gi->child(i)->data(0, kIdRole).toString() == panelId) return gi->child(i);
    }
    return nullptr;
}

QWidget* PanelsTab::host() const { return hostArea_; }

PanelHelpHeader* PanelsTab::helpHeader() const {
    if (!held_) return nullptr;
    if (ownHeader_) return ownHeader_.data();
    return held_->findChild<PanelHelpHeader*>();
}

QString PanelsTab::heldDock() const {
    if (!held_ || held_->parentWidget() != hostArea_) return {};  // taken back by its owner meanwhile
    if (!heldHubView_.isEmpty()) return QStringLiteral("review:") + heldHubView_;
    return heldFrom_ ? heldFrom_->objectName() : QString();
}

bool PanelsTab::holds(const QString& dockName) const {
    const QString key = heldDock();
    if (dockName.isEmpty() || key.isEmpty()) return false;
    if (key == dockName) return true;
    return !heldHubView_.isEmpty() && StudioShell::reviewViewFor(dockName) == heldHubView_;
}

void PanelsTab::clearHeld() {
    if (ownHeader_) ownHeader_->deleteLater();
    ownHeader_ = nullptr;
    heldFrom_ = nullptr;
    held_ = nullptr;
    placeholder_ = nullptr;
    heldHubView_.clear();
    current_.clear();
    selecting_ = true;
    tree_->setCurrentItem(nullptr);
    selecting_ = false;
    showAnchorText(nullptr);
}

void PanelsTab::syncHeld() {
    if (held_ && held_->parentWidget() != hostArea_) clearHeld();  // e.g. "Show here" in the Review hub
}

void PanelsTab::showAnchorText(const Anchor* a) {
    if (!a) {
        title_->setText(tr("Panels"));
        purpose_->setText(tr("Every panel of the studio, grouped by task."));
        help_->setText(tr("Pick a panel to open it here. Ctrl+Tab goes back to the Studio pages."));
        help_->show();
        showOnPage_->setEnabled(false);
        stack_->setCurrentWidget(empty_);
        return;
    }
    title_->setText(a->name);
    purpose_->setText(tr("What it is for: %1").arg(a->purpose));
    help_->hide();  // the panel's own help line (MG-599 header) is on top of its content
    showOnPage_->setEnabled(held_ != nullptr);
}

void PanelsTab::selectTab(QWidget* content, const QString& tab) {
    if (tab.isEmpty() || !content) return;
    // A dock tab: the page of a tab widget inside the dock's content whose mgTab (composer, providers, compare) or
    // roleView (Roles) property names it.
    for (QTabWidget* tw : content->findChildren<QTabWidget*>()) {
        for (int i = 0; i < tw->count(); ++i) {
            QWidget* p = tw->widget(i);
            if (p->property("mgTab").toString() == tab || p->property("roleView").toString() == tab) {
                tw->setCurrentIndex(i);
                return;
            }
        }
    }
}

bool PanelsTab::open(const QString& panelId) {
    const Anchor* a = findAnchor(panelId);
    if (!a) {
        message_ = tr("Unknown panel %1").arg(panelId);
        return false;
    }
    syncHeld();
    if (hub_ && !a->hubView.isEmpty() && hub_->view(a->hubView)) {
        if (heldHubView_ != a->hubView) {
            returnAll();  // one panel here at a time
            QWidget* content = hub_->view(a->hubView);
            hostArea_->layout()->addWidget(content);  // the hub sees it leave and shows "Show here"
            content->show();
            held_ = content;
            heldHubView_ = a->hubView;
        }
    } else if (auto* dock = w_->findChild<QDockWidget*>(a->dock); !dock) {
        message_ = tr("%1 is not available in this session.").arg(a->name);
        showAnchorText(a);
        title_->setText(a->name);
        stack_->setCurrentWidget(empty_);
        static_cast<QLabel*>(empty_)->setText(message_);
        return false;
    } else if (heldFrom_ != dock) {
        // One panel here at a time: the previous one goes back to its page first.
        returnAll();
        QWidget* content = dock->widget();
        if (!content) {
            message_ = tr("%1 has nothing to show.").arg(a->name);
            return false;
        }
        auto* ph = new QWidget(dock);
        ph->setObjectName(QStringLiteral("panelsPlaceholder"));
        auto* pl = new QVBoxLayout(ph);
        auto* text = new QLabel(tr("%1 is open in the Panels tab.").arg(dock->windowTitle()), ph);
        text->setWordWrap(true);
        pl->addWidget(text);
        auto* back = new QPushButton(tr("Show here"), ph);
        back->setObjectName(QStringLiteral("panelsShowHere"));
        back->setAccessibleName(tr("Show %1 here").arg(dock->windowTitle()));
        const QString dockName = dock->objectName();
        connect(back, &QPushButton::clicked, this, [this, dockName] {
            if (returnToPage(dockName)) emit showOnPageRequested(dockName);
        });
        pl->addWidget(back);
        pl->addStretch(1);
        dock->setWidget(ph);  // the dock keeps its place on its page; the content moves (not copied)
        content->setParent(hostArea_);
        hostArea_->layout()->addWidget(content);
        content->show();
        heldFrom_ = dock;
        held_ = content;
        placeholder_ = ph;
    }
    // MG-599 reuse: the dock's help header came along with its content; a content without one gets a header for the
    // anchor here (never a second copy of the text).
    if (ownHeader_) ownHeader_->deleteLater();
    ownHeader_ = nullptr;
    if (held_ && !held_->findChild<PanelHelpHeader*>()) {
        ownHeader_ = new PanelHelpHeader(a->id, this);
        ownHeader_->setObjectName(QStringLiteral("panelsHelpHeader"));
        topCol_->insertWidget(topCol_->indexOf(stack_), ownHeader_);
    }
    selectTab(held_, a->tab);
    current_ = panelId;
    message_.clear();
    stack_->setCurrentWidget(hostArea_);
    showAnchorText(a);
    if (auto* it = itemFor(panelId); it && tree_->currentItem() != it) {
        selecting_ = true;
        tree_->setCurrentItem(it);
        selecting_ = false;
    }
    emit panelOpened(panelId);
    return true;
}

bool PanelsTab::returnToPage(const QString& dockName) {
    syncHeld();
    if (!holds(dockName)) return false;
    const QString key = heldDock();
    QWidget* content = held_;
    hostArea_->layout()->removeWidget(content);
    if (!heldHubView_.isEmpty()) {
        if (hub_) (void)hub_->adoptView(heldHubView_, content);  // back into its Review hub view, same object and state
    } else {
        QWidget* ph = placeholder_;
        heldFrom_->setWidget(content);  // back into its dock, same object and state
        content->show();
        if (ph) ph->deleteLater();
    }
    clearHeld();
    emit panelReturned(key);
    return true;
}

void PanelsTab::returnAll() {
    const QString key = heldDock();
    if (!key.isEmpty()) (void)returnToPage(key);
    else if (held_) clearHeld();
}

}  // namespace mg::gui

namespace mg::gui {
void PanelsTab::setReviewHub(ReviewHub* hub) { hub_ = hub; }
}  // namespace mg::gui
