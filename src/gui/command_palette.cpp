// Command palette (MG-401, catalogue entries MG-598). See command_palette.h.
#include "command_palette.h"

#include <QAction>
#include <QApplication>
#include <QSet>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QSettings>
#include <memory>
#include <QListWidget>
#include <QVBoxLayout>

#include "document.h"
#include "focus_recovery.h"
#include "keymap.h"
#include "mainwindow.h"
#include "palette_routes.h"
#include "shell_presentation.h"

namespace mg::gui {

namespace {
QString reasonFor(MainWindow& w, const QAction* a) {
    const QString id = a->objectName();
    if (id == QLatin1String("actionUndo")) return QObject::tr("Nothing to undo");
    if (id == QLatin1String("actionRedo")) return QObject::tr("Nothing to redo");
    if (id == QLatin1String("actionRetrySave")) return QObject::tr("No failed save to retry");
    if (w.document()->workspaceReadOnly()) return QObject::tr("The song is open read-only in this window");
    if (!a->statusTip().isEmpty()) return a->statusTip();
    return QObject::tr("Not available now");
}

QString q(const std::string& s) { return QString::fromStdString(s); }

// Menu titles from the top level down to the titled menu holding `a` (via the menus it is added to; untitled context
// menus are skipped).
QStringList menuChain(const QAction* a) {
    QStringList path;
    const QMenu* menu = nullptr;
    for (QObject* o : a->associatedObjects()) {
        auto* m = qobject_cast<const QMenu*>(o);
        if (m && !m->title().isEmpty()) {
            menu = m;
            break;
        }
    }
    int guard = 0;
    while (menu && guard++ < 8) {
        path.prepend(QString::fromStdString(mg::shell::cleanMenuText(menu->title().toStdString())));
        const QMenu* parent = nullptr;
        if (QAction* ma = menu->menuAction())
            for (QObject* o : ma->associatedObjects())
                if ((parent = qobject_cast<const QMenu*>(o))) break;
        menu = parent;
    }
    return path;
}

// MG-2789: the window's per-user settings (the same store as the keyboard overrides).
std::unique_ptr<QSettings> windowSettings(MainWindow& w) {
    const QString file = w.settingsFile();
    return std::unique_ptr<QSettings>(file.isEmpty() ? new QSettings() : new QSettings(file, QSettings::IniFormat));
}
constexpr const char* kHistoryKey = "palette/history";

// MG-2789: keyboard focus into an opened panel: its first focusable descendant, else the panel itself.
void focusInto(QWidget* panel) {
    if (!panel) return;
    QWidget* target = nullptr;
    if (panel->focusPolicy() != Qt::NoFocus && panel->isEnabled()) target = panel;
    if (!target)
        for (QWidget* c : panel->findChildren<QWidget*>())
            if (c->isVisibleTo(panel) && c->isEnabled() && (c->focusPolicy() & Qt::TabFocus)) {
                target = c;
                break;
            }
    if (!target) target = panel;
    if (!target->isVisible()) return;  // a hidden panel takes no focus; the main window keeps it
    target->window()->activateWindow();
    target->setFocus(Qt::OtherFocusReason);
    // studio2: opening the panel may have hidden the control that had focus (a Review hub section switch), and the
    // shell's queued focus recovery would move focus off the panel; naming the target replaces that recovery.
    if (auto* recovery = target->window()->findChild<FocusRecovery*>(QStringLiteral("focusRecovery")))
        recovery->recoverTo(target, QStringLiteral("palette_panel"));
}

bool inMenu(const QAction* a) {
    for (QObject* o : a->associatedObjects())
        if (qobject_cast<const QMenu*>(o)) return true;
    return false;
}
}  // namespace

std::vector<mg::shell::PaletteEntry> paletteEntries(MainWindow& w, std::vector<QAction*>* actions) {
    std::vector<mg::shell::PaletteEntry> out;
    KeyActionMap* map = w.keyActionMap();
    if (!map) return out;
    auto& disp = w.presentation()->dispatcher();
    std::size_t order = 0;
    for (const KeyBinding& b : map->bindings()) {
        if (b.scope != QLatin1String("window")) continue;
        auto* a = qobject_cast<QAction*>(b.target.data());
        if (!a || b.id == QLatin1String("actionCommandPalette")) continue;  // never lists itself
        mg::shell::PaletteEntry e;
        e.id = b.id.toStdString();
        e.label = b.label.toStdString();
        // Menu path from the action's menus (top level first).
        QStringList path;
        path << b.label;
        for (QObject* p = a->parent(); p; p = p->parent()) {
            if (auto* m = qobject_cast<QMenu*>(p)) path.prepend(QString::fromStdString(mg::shell::cleanMenuText(m->title().toStdString())));
        }
        e.menuPath = path.join(QStringLiteral(" > ")).toStdString();
        e.keyPath = map->keyboardPath(b.id).toStdString();
        e.aliases = mg::shell::aliasesFor(e.id);
        bool available = a->isEnabled() && a->isVisible();
        if (available && disp.has(e.id)) available = disp.isEnabled(e.id);
        e.available = available;
        if (!available) e.reason = reasonFor(w, a).toStdString();
        e.order = order++;
        out.push_back(std::move(e));
        if (actions) actions->push_back(a);
    }
    return out;
}

std::vector<mg::shell::LiveCommand> liveCommands(MainWindow& w) {
    std::vector<mg::shell::LiveCommand> out;
    QSet<QString> seen;
    std::vector<QAction*> actions;
    const auto mapped = paletteEntries(w, &actions);
    for (std::size_t i = 0; i < mapped.size(); ++i) {
        const auto& e = mapped[i];
        mg::shell::LiveCommand c;
        c.id = e.id;
        c.label = e.label;
        c.menuPath = e.menuPath;
        const QStringList path = q(e.menuPath).split(QStringLiteral(" > "));
        QStringList chain = path.size() > 1 ? path : menuChain(actions[i]);
        c.topMenu = chain.value(0).toStdString();
        c.keyPath = e.keyPath;
        c.available = e.available;
        c.reason = e.reason;
        seen.insert(q(e.id));
        out.push_back(std::move(c));
    }
    // Menu commands outside the key map (for example View > Roles views and View > Text size), in creation order.
    auto& disp = w.presentation()->dispatcher();
    for (QAction* a : w.findChildren<QAction*>()) {
        const QString id = a->objectName();
        if (!id.startsWith(QLatin1String("action")) || id == QLatin1String("actionCommandPalette") || seen.contains(id) || !inMenu(a)) continue;
        seen.insert(id);
        mg::shell::LiveCommand c;
        c.id = id.toStdString();
        c.label = mg::shell::cleanMenuText(a->text().toStdString());
        const QStringList chain = menuChain(a);
        c.menuPath = (chain + QStringList{q(c.label)}).join(QStringLiteral(" > ")).toStdString();
        c.topMenu = chain.value(0).toStdString();
        if (w.keyActionMap()) c.keyPath = w.keyActionMap()->keyboardPath(id).toStdString();
        if (c.keyPath.empty() && !a->shortcut().isEmpty()) c.keyPath = a->shortcut().toString(QKeySequence::NativeText).toStdString();
        bool available = a->isEnabled() && a->isVisible();
        if (available && disp.has(c.id)) available = disp.isEnabled(c.id);
        c.available = available;
        if (!available) c.reason = reasonFor(w, a).toStdString();
        out.push_back(std::move(c));
    }
    return out;
}

mg::shell::CataloguePalette cataloguePalette(MainWindow& w) {
    static const mg::shell::IaCatalogue kEmpty;
    const auto& cat = mg::shell::embeddedIaCatalogue();
    const mg::shell::IaCatalogue& c = cat.ok() ? cat.value() : kEmpty;
    auto built = mg::shell::buildCataloguePalette(c, w.shellName().toStdString(), liveCommands(w),
                                                  [&w](const mg::shell::IaItem& item) { return panelUnavailableReason(w, item).toStdString(); });
    // The palette never lists itself (it is open, reached by Ctrl+K and Tools > Command palette).
    std::erase(built.missing, std::string("actionCommandPalette"));
    return built;
}

CommandPalette::CommandPalette(MainWindow* window) : QFrame(window, Qt::Popup), w_(window) {
    setObjectName(QStringLiteral("commandPalette"));
    setAccessibleName(tr("Command palette"));
    setFrameShape(QFrame::StyledPanel);
    auto* root = new QVBoxLayout(this);
    query_ = new QLineEdit(this);
    query_->setObjectName(QStringLiteral("commandPaletteQuery"));
    query_->setAccessibleName(tr("Search commands, panels and settings"));
    query_->setPlaceholderText(tr("Type a command, panel, setting or music term, e.g. loop, approvals, theme"));
    // MG-608: the palette has one field, so Tab stays in it; say how to leave (Escape returns to where you were).
    query_->setAccessibleDescription(tr("Up and Down choose a result, Enter runs it, Escape closes the palette and returns to where you were."));
    root->addWidget(query_);
    list_ = new QListWidget(this);
    list_->setObjectName(QStringLiteral("commandPaletteResults"));
    list_->setAccessibleName(tr("Matching commands, panels and settings"));
    list_->setFocusPolicy(Qt::NoFocus);  // the query keeps focus; arrows move the selection
    list_->setWordWrap(true);
    root->addWidget(list_, 1);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("commandPaletteStatus"));
    status_->setAccessibleDescription(tr("Command palette status"));
    status_->setTextFormat(Qt::PlainText);
    status_->setWordWrap(true);
    root->addWidget(status_);
    query_->installEventFilter(this);
    connect(query_, &QLineEdit::textChanged, this, [this] { filter(); });
    connect(list_, &QListWidget::itemActivated, this, [this] { (void)runSelected(); });
    // MG-1650: every selection change names the selected entry's exact target in the spoken status line.
    connect(list_, &QListWidget::currentRowChanged, this, [this](int) { showSelection(); });
    resize(720, 420);
}

void CommandPalette::setPanelRoute(PanelRoute route) { panelRoute_ = std::move(route); }
void CommandPalette::setSettingsRoute(SettingsRoute route) { settingsRoute_ = std::move(route); }
void CommandPalette::resetRoutes() {
    panelRoute_ = nullptr;
    settingsRoute_ = nullptr;
}

void CommandPalette::open() {
    returnFocus_ = QApplication::focusWidget();
    auto built = cataloguePalette(*w_);
    entries_ = std::move(built.entries);
    builtAt_ = currentRevision();
    catalogueOk_ = mg::shell::embeddedIaCatalogue().ok();
    loadHistory();
    query_->clear();
    filter();
    const QRect g = w_->geometry();
    move(g.x() + (g.width() - width()) / 2, g.y() + 80);
    show();
    raise();
    activateWindow();
    query_->setFocus(Qt::PopupFocusReason);
}

void CommandPalette::filter() {
    matches_ = mg::shell::searchPalette(entries_, query_->text().toStdString(), history_);
    list_->clear();
    for (const auto& m : matches_) {
        const auto& e = entries_[m.index];
        const QString head = (e.category.empty() ? QString() : q(e.category) + QStringLiteral(": ")) + q(e.label);
        QString line = head;
        QString spoken = head;
        if (!e.description.empty()) {
            line += QStringLiteral("  -  ") + q(e.description);
            spoken += QStringLiteral(", ") + q(e.description);
        }
        if (!e.keyPath.empty()) {
            line += QStringLiteral("  -  ") + q(e.keyPath);
            spoken += tr(", keys %1").arg(q(e.keyPath));
        }
        if (!e.available) {
            line += tr("  -  Unavailable: %1").arg(q(e.reason));
            spoken += tr(", unavailable: %1").arg(q(e.reason));
        }
        auto* item = new QListWidgetItem(line, list_);
        item->setData(Qt::AccessibleTextRole, spoken);
        item->setToolTip(q(e.menuPath));
        if (!e.available) item->setForeground(list_->palette().color(QPalette::Disabled, QPalette::Text));
    }
    QString note = catalogueOk_ ? QString() : tr(" Descriptions are unavailable (the panel catalogue could not be read).");
    if (matches_.empty()) {
        status_->setText(tr("No command matches '%1'").arg(query_->text()) + note);
    } else {
        list_->setCurrentRow(0);
        showSelection();
    }
}

void CommandPalette::showSelection() {
    const int row = list_->currentRow();
    if (row < 0 || row >= static_cast<int>(matches_.size())) return;
    const QString note = catalogueOk_ ? QString() : tr(" Descriptions are unavailable (the panel catalogue could not be read).");
    const auto& e = entries_[matches_[static_cast<std::size_t>(row)].index];
    status_->setText(tr("%n result(s).", "", static_cast<int>(matches_.size())) + tr(" Selected: %1").arg(q(mg::shell::paletteTargetText(e))) + note);
}

QString CommandPalette::currentRevision() const {
    ShellPresentation* p = w_->presentation();
    return p ? p->revision() : QString();
}

bool CommandPalette::runSelected() {
    const int row = list_->currentRow();
    if (row < 0 || row >= static_cast<int>(matches_.size())) return false;
    // MG-2469: a list built before the song changed is refused as a whole; rebuild it and keep the query.
    if (auto stale = mg::shell::paletteRunCheck(builtAt_.toStdString(), currentRevision().toStdString())) {
        entries_ = cataloguePalette(*w_).entries;
        builtAt_ = currentRevision();
        filter();
        status_->setText(q(stale->reason));
        return false;
    }
    const mg::shell::PaletteEntry e = entries_[matches_[static_cast<std::size_t>(row)].index];
    // docs/lab/macos.md MAC-RUN-012: only Command entries run a window action. Panel and Setting entries go to their own
    // route even when they carry commandIds (for example "AI setup (Models)" and "Provider studio"), so no QAction
    // named after the setting id is looked up for them.
    const bool commandEntry = e.kind == mg::shell::PaletteKind::Command && !e.commandIds.empty();
    QAction* a = commandEntry ? w_->findChild<QAction*>(q(e.id)) : nullptr;
    if (!e.available || (commandEntry && (!a || !a->isEnabled()))) {
        status_->setText(tr("%1 is unavailable: %2").arg(q(e.label), q(e.reason.empty() ? std::string("not available now") : e.reason)));
        return false;
    }
    // MG-2789: a panel entry moves focus into the opened panel, so the previous focus is restored only for the others
    // (and when the panel did not open).
    const bool panel = e.kind == mg::shell::PaletteKind::Panel;
    closePalette(!panel);
    bool done = false;
    switch (e.kind) {
        case mg::shell::PaletteKind::Command: done = runWindowCommand(*w_, q(e.id)); break;
        case mg::shell::PaletteKind::Panel: {
            const mg::shell::IaItem* item = nullptr;
            if (const auto& cat = mg::shell::embeddedIaCatalogue(); cat.ok()) item = cat.value().find(e.catalogueId);
            if (panelRoute_) done = panelRoute_(q(e.catalogueId));
            else if (item) done = openPanelDefault(*w_, *item);
            if (done && item) focusInto(panelWidget(*w_, *item));
            else if (!done && returnFocus_) returnFocus_->setFocus(Qt::PopupFocusReason);
            break;
        }
        case mg::shell::PaletteKind::Setting:
            done = settingsRoute_ ? settingsRoute_(q(e.section), q(e.catalogueId)) : openSettingDefault(*w_, e);
            break;
    }
    if (done) recordRun(e.id);
    return done;
}

void CommandPalette::loadHistory() {
    auto st = windowSettings(*w_);
    history_ = mg::shell::decodePaletteHistory(st->value(QString::fromLatin1(kHistoryKey)).toString().toStdString());
}

void CommandPalette::recordRun(const std::string& id) {
    // Re-read first, so two windows sharing one settings file do not drop each other's uses.
    loadHistory();
    mg::shell::recordPaletteUse(history_, id);
    auto st = windowSettings(*w_);
    st->setValue(QString::fromLatin1(kHistoryKey), QString::fromStdString(mg::shell::encodePaletteHistory(history_)));
    st->sync();
}

void CommandPalette::closePalette(bool restoreFocus) {
    hide();
    w_->activateWindow();  // MG-2789: the hidden palette never stays the active window
    if (restoreFocus && returnFocus_) {
        returnFocus_->window()->activateWindow();
        returnFocus_->setFocus(Qt::PopupFocusReason);
    }
}

bool CommandPalette::eventFilter(QObject* watched, QEvent* event) {
    if (watched == query_ && event->type() == QEvent::KeyPress) {
        auto* k = static_cast<QKeyEvent*>(event);
        const int rows = list_->count();
        int row = list_->currentRow();
        switch (k->key()) {
            case Qt::Key_Escape: closePalette(); return true;
            case Qt::Key_Return:
            case Qt::Key_Enter: (void)runSelected(); return true;
            case Qt::Key_Down: row = std::min(rows - 1, row + 1); break;
            case Qt::Key_Up: row = std::max(0, row - 1); break;
            case Qt::Key_PageDown: row = std::min(rows - 1, row + 8); break;
            case Qt::Key_PageUp: row = std::max(0, row - 8); break;
            default:
                // Home/End move the list when the query is empty (or with Ctrl); otherwise they edit the query text.
                if ((k->key() == Qt::Key_Home || k->key() == Qt::Key_End) &&
                    ((k->modifiers() & Qt::ControlModifier) || query_->text().isEmpty())) {
                    row = k->key() == Qt::Key_Home ? 0 : rows - 1;
                    break;
                }
                return QFrame::eventFilter(watched, event);
        }
        if (rows > 0) list_->setCurrentRow(row);
        return true;
    }
    return QFrame::eventFilter(watched, event);
}

}  // namespace mg::gui
