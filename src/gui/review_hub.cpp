// MG-600 Review hub widget. See review_hub.h.
#include "review_hub.h"

#include <QAbstractButton>
#include <QAction>
#include <QEvent>
#include <QGridLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QStackedWidget>
#include <QTabWidget>
#include <QVBoxLayout>

#include "approval_inbox_panel.h"
#include "composer_tabs.h"
#include "focus_recovery.h"
#include "midigenesis/shell/review_hub.h"

namespace mg::gui {

namespace rv = mg::shell::review;

namespace {
QString qs(std::string_view s) { return QString::fromUtf8(s.data(), int(s.size())); }
constexpr int kBarColumns = 4;
// Generated names of the hub families reviewPage_*, reviewActions_*, reviewAction_*, reviewViews_*, reviewView_*,
// reviewPlaceholder_* and reviewShowHere_* (`mg_repo_check ux-gui-inventory` dynamic families).
void nameObject(QObject* o, const QString& n) { o->setObjectName(n); }
QString whatOf(const rv::Action& a) {
    switch (a.kind) {
        case rv::ActionKind::Command: return QObject::tr("Runs the command %1, the same as its menu entry.").arg(qs(a.label));
        case rv::ActionKind::View: {
            const auto* v = rv::findView(a.target);
            return a.subview.empty() ? QObject::tr("Shows %1.").arg(qs(v->label)) : QObject::tr("Shows %1 in %2.").arg(qs(a.label), qs(v->label));
        }
        case rv::ActionKind::Inbox: return QObject::tr("%1 for the item chosen in the approval inbox.").arg(qs(a.label));
    }
    return {};
}
}  // namespace

struct ReviewHub::ViewSlot {
    QString id, section, item;
    QWidget* container = nullptr;
    QPointer<QWidget> widget;
    QWidget* placeholder = nullptr;
    QLabel* placeholderText = nullptr;
    QPushButton* showHere = nullptr;
};

struct ReviewHub::ActionSlot {
    const rv::Action* a = nullptr;
    QPushButton* button = nullptr;
    QString reason;
};

ReviewHub::ReviewHub(SettingsFactory prefs, QWidget* parent) : QWidget(parent), prefs_(std::move(prefs)) {
    setObjectName(QStringLiteral("reviewHub"));
    setAccessibleName(tr("Review"));
    setAccessibleDescription(tr("Decide: approvals, proposals, compare, alternatives, analysis, AI findings and history. "
                                "Alt+1 to Alt+7 choose a section; a letter runs an action of the section."));
    build();
    QString start = qs(rv::defaultSection());
    if (prefs_) {
        auto s = prefs_();
        if (s) start = qs(rv::sectionFromPreference(s->value(qs(rv::kReviewSectionKey)).toString().toStdString()));
    }
    syncing_ = true;
    stack_->setCurrentWidget(pages_.value(start));
    list_->setCurrentRow(rv::findSection(start.toStdString())->key - 1);
    syncing_ = false;
    refreshActions();
}

ReviewHub::~ReviewHub() = default;

void ReviewHub::build() {
    auto* root = new QHBoxLayout(this);
    list_ = new QListWidget(this);
    list_->setObjectName(QStringLiteral("reviewSections"));
    list_->setAccessibleName(tr("Review sections"));
    list_->setAccessibleDescription(tr("Things to decide, by kind. Alt+1 to Alt+7 choose a section from anywhere in Review."));
    list_->setMaximumWidth(240);
    stack_ = new QStackedWidget(this);
    stack_->setObjectName(QStringLiteral("reviewPages"));
    root->addWidget(list_);
    root->addWidget(stack_, 1);

    for (const auto& s : rv::sections()) {
        const QString id = qs(s.id);
        auto* item = new QListWidgetItem(tr("%1 (Alt+%2)").arg(qs(s.label)).arg(s.key), list_);
        item->setData(Qt::UserRole, id);
        item->setData(Qt::AccessibleDescriptionRole, qs(s.purpose));
        item->setToolTip(qs(s.purpose));

        auto* page = new QWidget(stack_);
        nameObject(page, QStringLiteral("reviewPage_%1").arg(id));
        page->setAccessibleName(tr("%1 section").arg(qs(s.label)));
        auto* lay = new QVBoxLayout(page);
        auto* title = new QLabel(qs(s.label), page);
        QFont f = title->font();
        f.setBold(true);
        title->setFont(f);
        auto* purpose = new QLabel(qs(s.purpose), page);
        purpose->setWordWrap(true);
        lay->addWidget(title);
        lay->addWidget(purpose);

        auto* bar = new QWidget(page);
        nameObject(bar, QStringLiteral("reviewActions_%1").arg(id));
        bar->setAccessibleName(tr("%1 actions").arg(qs(s.label)));
        bar->setAccessibleDescription(tr("Press the letter shown in brackets to run an action."));
        bar->setFocusPolicy(Qt::StrongFocus);
        bar->setProperty("mgSection", id);
        bar->installEventFilter(this);
        auto* grid = new QGridLayout(bar);
        grid->setContentsMargins(0, 0, 0, 0);
        int n = 0;
        for (const auto* a : rv::actionsOf(s.id)) {
            auto slot = std::make_shared<ActionSlot>();
            slot->a = a;
            auto* b = new QPushButton(qs(rv::actionText(*a)), bar);
            nameObject(b, QStringLiteral("reviewAction_%1").arg(qs(a->id)));
            b->setAutoDefault(false);
            b->setAccessibleName(qs(a->label));
            b->setProperty("mgSection", id);
            if (a->kind == rv::ActionKind::Command) b->setProperty("mgCommand", qs(a->target));
            b->installEventFilter(this);
            const QString actionId = qs(a->id);
            connect(b, &QPushButton::clicked, this, [this, actionId] { (void)trigger(actionId); });
            grid->addWidget(b, n / kBarColumns, n % kBarColumns);
            ++n;
            slot->button = b;
            actions_.insert(actionId, slot);
        }
        lay->addWidget(bar);

        auto* tabs = new QTabWidget(page);
        nameObject(tabs, QStringLiteral("reviewViews_%1").arg(id));
        tabs->setAccessibleName(tr("%1 views").arg(qs(s.label)));
        for (const auto* v : rv::viewsOf(s.id)) {
            auto slot = std::make_shared<ViewSlot>();
            slot->id = qs(v->id);
            slot->section = id;
            slot->item = qs(v->item);
            slot->container = new QWidget(tabs);
            nameObject(slot->container, QStringLiteral("reviewView_%1").arg(slot->id));
            slot->container->setAccessibleName(qs(v->label));
            auto* cl = new QVBoxLayout(slot->container);
            cl->setContentsMargins(0, 0, 0, 0);
            slot->placeholder = new QWidget(slot->container);
            nameObject(slot->placeholder, QStringLiteral("reviewPlaceholder_%1").arg(slot->id));
            auto* pl = new QVBoxLayout(slot->placeholder);
            slot->placeholderText = new QLabel(tr("%1 is not available in this window.").arg(qs(v->label)), slot->placeholder);
            slot->placeholderText->setWordWrap(true);
            slot->showHere = new QPushButton(tr("Show here"), slot->placeholder);
            nameObject(slot->showHere, QStringLiteral("reviewShowHere_%1").arg(slot->id));
            slot->showHere->setAccessibleName(tr("Show %1 here").arg(qs(v->label)));
            slot->showHere->setAccessibleDescription(tr("Brings the view back into Review; it keeps its state."));
            slot->showHere->hide();
            const QString viewId = slot->id;
            connect(slot->showHere, &QPushButton::clicked, this, [this, viewId] { (void)showView(viewId); });
            pl->addWidget(slot->placeholderText);
            pl->addWidget(slot->showHere);
            pl->addStretch(1);
            cl->addWidget(slot->placeholder);
            const int idx = tabs->addTab(slot->container, qs(v->label));
            tabs->setTabToolTip(idx, qs(v->label));
            views_.insert(slot->id, slot);
        }
        lay->addWidget(tabs, 1);
        stack_->addWidget(page);
        pages_.insert(id, page);
        bars_.insert(id, bar);
        tabs_.insert(id, tabs);

        auto* sc = new QShortcut(QKeySequence(Qt::ALT | Qt::Key(Qt::Key_0 + s.key)), this);
        sc->setContext(Qt::WidgetWithChildrenShortcut);
        connect(sc, &QShortcut::activated, this, [this, id] {
            if (showSection(id)) focusActionBar(id);
        });
    }
    for (auto& s : actions_) s->button->setProperty("mgWhat", whatOf(*s->a));
    connect(list_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (syncing_ || row < 0) return;
        (void)showSection(list_->item(row)->data(Qt::UserRole).toString());
    });
}

QWidget* ReviewHub::actionBar(const QString& section) const { return bars_.value(section); }
QTabWidget* ReviewHub::viewTabs(const QString& section) const { return tabs_.value(section); }

QString ReviewHub::currentSection() const {
    QWidget* p = stack_->currentWidget();
    for (auto it = pages_.begin(); it != pages_.end(); ++it)
        if (it.value() == p) return it.key();
    return {};
}

bool ReviewHub::showSection(const QString& id) {
    const rv::Section* s = rv::findSection(id.toStdString());
    if (!s) return false;
    if (!sectionVisible(id)) {
        revealed_.insert(id);
        applyLevel();
    }
    syncing_ = true;
    stack_->setCurrentWidget(pages_.value(id));
    list_->setCurrentRow(s->key - 1);
    syncing_ = false;
    storePreference(id);
    refreshActions();
    emit sectionChanged(id);
    return true;
}

bool ReviewHub::showHistory() { return showSection(qs(rv::historySection())); }

void ReviewHub::storePreference(const QString& id) const {
    if (!prefs_) return;
    if (auto s = prefs_()) s->setValue(qs(rv::kReviewSectionKey), id);
}

void ReviewHub::focusActionBar(const QString& section) {
    QWidget* bar = bars_.value(section);
    if (!bar) return;
    QWidget* target = bar;
    for (const auto* a : rv::actionsOf(section.toStdString())) {
        auto* b = actions_.value(qs(a->id))->button;
        if (b->isVisibleTo(bar) && b->isEnabled()) {
            target = b;
            break;
        }
    }
    target->setFocus(Qt::ShortcutFocusReason);
    // MG-1076: the section switch hid the control that had focus, so the shell's FocusRecovery has queued an automatic
    // recovery; naming this target as the explicit one replaces it (otherwise it moves focus off the action bar).
    if (auto* recovery = window()->findChild<FocusRecovery*>(QStringLiteral("focusRecovery")))
        recovery->recoverTo(target, QStringLiteral("review_section"));
}

bool ReviewHub::adoptView(const QString& viewId, QWidget* w) {
    auto slot = views_.value(viewId);
    if (!slot || !w) return false;
    if (slot->widget && slot->widget != w) slot->widget->removeEventFilter(this);
    slot->widget = w;
    slot->container->layout()->addWidget(w);  // reparents (a tab page leaves its tab widget)
    w->show();
    w->installEventFilter(this);
    updatePlaceholder(viewId);
    return true;
}

QWidget* ReviewHub::view(const QString& viewId) const {
    auto slot = views_.value(viewId);
    return slot ? slot->widget.data() : nullptr;
}

bool ReviewHub::viewHere(const QString& viewId) const {
    auto slot = views_.value(viewId);
    return slot && slot->widget && slot->widget->parentWidget() == slot->container;
}

void ReviewHub::updatePlaceholder(const QString& viewId) {
    auto slot = views_.value(viewId);
    if (!slot) return;
    const bool here = viewHere(viewId);
    slot->placeholder->setVisible(!here);
    if (!slot->widget) {
        slot->placeholderText->setText(tr("%1 is not available in this window.").arg(slot->container->accessibleName()));
        slot->showHere->hide();
    } else if (!here) {
        slot->placeholderText->setText(tr("%1 is shown in another place (for example the Panels tab). Show here brings it back.")
                                           .arg(slot->container->accessibleName()));
        slot->showHere->show();
    }
    slot->placeholderText->setAccessibleDescription(slot->placeholderText->text());
}

bool ReviewHub::showView(const QString& viewId) {
    auto slot = views_.value(viewId);
    if (!slot || !slot->widget) return false;
    if (!viewHere(viewId)) {
        slot->container->layout()->addWidget(slot->widget);
        slot->widget->show();
        updatePlaceholder(viewId);
    }
    if (currentSection() != slot->section) (void)showSection(slot->section);
    tabs_.value(slot->section)->setCurrentWidget(slot->container);
    return true;
}

QString ReviewHub::currentView(const QString& section) const {
    auto* tabs = tabs_.value(section);
    if (!tabs) return {};
    for (const auto& slot : views_)
        if (slot->container == tabs->currentWidget()) return slot->id;
    return {};
}

void ReviewHub::setInnerTabSelector(const QString& viewId, std::function<bool(const QString&)> select) {
    selectors_.insert(viewId, std::move(select));
}

bool ReviewHub::selectInner(const QString& viewId, const QString& subview) {
    if (auto sel = selectors_.value(viewId)) return sel(subview);
    QWidget* w = view(viewId);
    if (!w) return false;
    for (auto* tabs : w->findChildren<QTabWidget*>())
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->widget(i)->property("mgTab").toString() == subview || tabs->widget(i)->property("roleView").toString() == subview) {
                tabs->setCurrentIndex(i);
                return true;
            }
    return false;
}

void ReviewHub::bindCommand(const QString& objectName, QAction* a) {
    if (auto old = commands_.value(objectName)) disconnect(old, nullptr, this, nullptr);
    commands_.insert(objectName, a);
    if (a) connect(a, &QAction::changed, this, &ReviewHub::refreshActions);
    refreshActions();
}

ApprovalInboxPanel* ReviewHub::inbox() const {
    QWidget* w = view(QStringLiteral("approvals"));
    // MG-596 join: never create the inbox here (the hub refreshes its actions while the window is built, before a song
    // session exists); it is created when its view is shown, as in the AI composer.
    if (auto* host = qobject_cast<WorkspacePanelHost*>(w)) w = host->panel();
    return qobject_cast<ApprovalInboxPanel*>(w);
}

void ReviewHub::updateAction(ActionSlot& s) {
    const auto* a = s.a;
    bool enabled = false;
    QString reason;
    switch (a->kind) {
        case rv::ActionKind::Command: {
            QAction* act = commands_.value(qs(a->target)).data();
            if (!act) reason = tr("Not available in this window.");
            else if (!act->isEnabled()) reason = tr("Not available now: the command %1 is disabled.").arg(qs(a->label));
            else enabled = true;
            break;
        }
        case rv::ActionKind::View:
            enabled = view(qs(a->target)) != nullptr;
            if (!enabled) reason = tr("Not available in this window.");
            break;
        case rv::ActionKind::Inbox: {
            ApprovalInboxPanel* panel = inbox();
            if (!panel) {
                reason = tr("Open a song workspace first.");
                break;
            }
            if (a->target == "refresh") {
                enabled = true;
                break;
            }
            const char* name = a->target == "approve" ? "approvalInboxApprove" : a->target == "reject" ? "approvalInboxReject" : "approvalInboxCompare";
            auto* own = panel->findChild<QPushButton*>(QString::fromLatin1(name));
            if (own && !own->property("mgReviewWatched").toBool()) {
                own->setProperty("mgReviewWatched", true);
                own->installEventFilter(this);
            }
            enabled = own && own->isEnabled();
            if (!enabled) reason = tr("Choose an item in the inbox first.");
            break;
        }
    }
    s.reason = reason;
    s.button->setEnabled(enabled);
    const QString what = s.button->property("mgWhat").toString();
    const QString text = enabled ? what : reason + QLatin1Char(' ') + what;
    s.button->setAccessibleDescription(text);
    s.button->setToolTip(text);
}

void ReviewHub::refreshActions() {
    for (auto& s : actions_) updateAction(*s);
}

QAbstractButton* ReviewHub::actionButton(const QString& actionId) const {
    auto s = actions_.value(actionId);
    return s ? s->button : nullptr;
}

QString ReviewHub::actionReason(const QString& actionId) const {
    auto s = actions_.value(actionId);
    return s ? s->reason : QString();
}

bool ReviewHub::trigger(const QString& actionId) {
    auto s = actions_.value(actionId);
    if (!s) return false;
    updateAction(*s);
    if (!s->button->isEnabled()) return false;
    const auto* a = s->a;
    switch (a->kind) {
        case rv::ActionKind::Command: {
            QAction* act = commands_.value(qs(a->target)).data();
            act->trigger();
            return true;
        }
        case rv::ActionKind::View:
            if (!showView(qs(a->target))) return false;
            return a->subview.empty() || selectInner(qs(a->target), qs(a->subview));
        case rv::ActionKind::Inbox: {
            ApprovalInboxPanel* panel = inbox();
            if (!panel) return false;
            bool ok = false;
            if (a->target == "approve") ok = panel->approveSelected();
            else if (a->target == "reject") ok = panel->rejectSelected();
            else if (a->target == "compare") ok = panel->compareSelected();
            else {
                panel->refresh();
                ok = true;
            }
            (void)showView(QStringLiteral("approvals"));
            refreshActions();
            return ok;
        }
    }
    return false;
}

bool ReviewHub::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::KeyPress) {
        const QString section = watched->property("mgSection").toString();
        auto* ke = static_cast<QKeyEvent*>(event);
        const auto mods = ke->modifiers() & ~(Qt::ShiftModifier | Qt::KeypadModifier);
        if (!section.isEmpty() && mods == Qt::NoModifier && ke->key() >= Qt::Key_A && ke->key() <= Qt::Key_Z) {
            const char letter = char('A' + (ke->key() - Qt::Key_A));
            for (const auto* a : rv::actionsOf(section.toStdString()))
                if (a->letter == letter && actionVisible(qs(a->id))) {
                    (void)trigger(qs(a->id));
                    return true;
                }
        }
    } else if (event->type() == QEvent::ParentChange) {
        for (const auto& slot : views_)
            if (slot->widget == watched) updatePlaceholder(slot->id);
    } else if (event->type() == QEvent::EnabledChange) {
        if (watched->property("mgReviewWatched").toBool()) refreshActions();
    }
    return QWidget::eventFilter(watched, event);
}

// ---- MG-602 level filter (view only) ----

void ReviewHub::setSimpleItems(std::function<bool(const QString&)> isSimple) {
    isSimple_ = std::move(isSimple);
    applyLevel();
}

void ReviewHub::setLevel(mg::shell::Level l) {
    level_ = l;
    revealed_.clear();
    applyLevel();
}

bool ReviewHub::itemSimple(const QString& item) const {
    if (!isSimple_) return true;
    return !item.isEmpty() && isSimple_(item);
}

namespace {
QString actionItem(const rv::Action& a) {
    if (!a.item.empty()) return qs(a.item);
    if (a.kind == rv::ActionKind::View && a.subview.empty()) return qs(rv::findView(a.target)->item);
    if (a.kind == rv::ActionKind::Inbox) return qs(rv::findView("approvals")->item);
    return {};
}
}  // namespace

bool ReviewHub::actionVisible(const QString& id) const {
    auto s = actions_.value(id);
    if (!s) return false;
    if (level_ == mg::shell::Level::Professional || revealed_.contains(qs(s->a->section))) return true;
    return itemSimple(actionItem(*s->a));
}

bool ReviewHub::sectionSimple(const QString& id) const {
    for (const auto* v : rv::viewsOf(id.toStdString()))
        if (itemSimple(qs(v->item))) return true;
    for (const auto* a : rv::actionsOf(id.toStdString()))
        if (itemSimple(actionItem(*a))) return true;
    return false;
}

bool ReviewHub::sectionVisible(const QString& id) const {
    if (!rv::findSection(id.toStdString())) return false;
    return level_ == mg::shell::Level::Professional || revealed_.contains(id) || sectionSimple(id);
}

void ReviewHub::applyLevel() {
    for (int i = 0; i < list_->count(); ++i) list_->item(i)->setHidden(!sectionVisible(list_->item(i)->data(Qt::UserRole).toString()));
    for (auto& s : actions_) s->button->setVisible(actionVisible(qs(s->a->id)));
    for (const auto& slot : views_) {
        bool visible = level_ == mg::shell::Level::Professional || revealed_.contains(slot->section) || itemSimple(slot->item);
        for (const auto& a : rv::actions())
            if (a.kind == rv::ActionKind::View && qs(a.target) == slot->id && actionVisible(qs(a.id))) visible = true;
        auto* tabs = tabs_.value(slot->section);
        tabs->setTabVisible(tabs->indexOf(slot->container), visible);
    }
    const QString cur = currentSection();
    if (!sectionVisible(cur)) {
        for (const auto& s : rv::sections())
            if (sectionVisible(qs(s.id))) {
                syncing_ = true;  // view change only: the stored preference is kept
                stack_->setCurrentWidget(pages_.value(qs(s.id)));
                list_->setCurrentRow(s.key - 1);
                syncing_ = false;
                emit sectionChanged(qs(s.id));
                break;
            }
    }
}

}  // namespace mg::gui
