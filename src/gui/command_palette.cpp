// Command palette (MG-401). See command_palette.h.
#include "command_palette.h"

#include <QAction>
#include <QApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QListWidget>
#include <QVBoxLayout>

#include "document.h"
#include "keymap.h"
#include "mainwindow.h"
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

CommandPalette::CommandPalette(MainWindow* window) : QFrame(window, Qt::Popup), w_(window) {
    setObjectName(QStringLiteral("commandPalette"));
    setAccessibleName(tr("Command palette"));
    setFrameShape(QFrame::StyledPanel);
    auto* root = new QVBoxLayout(this);
    query_ = new QLineEdit(this);
    query_->setObjectName(QStringLiteral("commandPaletteQuery"));
    query_->setAccessibleName(tr("Search commands"));
    query_->setPlaceholderText(tr("Type a command or a music term, e.g. loop, bounce, regen"));
    root->addWidget(query_);
    list_ = new QListWidget(this);
    list_->setObjectName(QStringLiteral("commandPaletteResults"));
    list_->setAccessibleName(tr("Matching commands"));
    list_->setFocusPolicy(Qt::NoFocus);  // the query keeps focus; arrows move the selection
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
    resize(560, 380);
}

void CommandPalette::open() {
    returnFocus_ = QApplication::focusWidget();
    actions_.clear();
    entries_ = paletteEntries(*w_, &actions_);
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
    matches_ = mg::shell::searchPalette(entries_, query_->text().toStdString());
    list_->clear();
    for (const auto& m : matches_) {
        const auto& e = entries_[m.index];
        QString line = QString::fromStdString(e.label) + QStringLiteral("  -  ") + QString::fromStdString(e.menuPath);
        if (!e.keyPath.empty()) line += QStringLiteral("  -  ") + QString::fromStdString(e.keyPath);
        QString spoken = QString::fromStdString(e.label) + QStringLiteral(", ") + QString::fromStdString(e.menuPath);
        if (!e.keyPath.empty()) spoken += tr(", keys %1").arg(QString::fromStdString(e.keyPath));
        if (!e.available) {
            line += tr("  -  Unavailable: %1").arg(QString::fromStdString(e.reason));
            spoken += tr(", unavailable: %1").arg(QString::fromStdString(e.reason));
        }
        auto* item = new QListWidgetItem(line, list_);
        item->setData(Qt::AccessibleTextRole, spoken);
        if (!e.available) item->setForeground(list_->palette().color(QPalette::Disabled, QPalette::Text));
    }
    if (matches_.empty()) {
        status_->setText(tr("No command matches '%1'").arg(query_->text()));
    } else {
        list_->setCurrentRow(0);
        status_->setText(tr("%n command(s)", "", static_cast<int>(matches_.size())));
    }
}

bool CommandPalette::runSelected() {
    const int row = list_->currentRow();
    if (row < 0 || row >= static_cast<int>(matches_.size())) return false;
    const auto& e = entries_[matches_[static_cast<std::size_t>(row)].index];
    QAction* a = actions_[matches_[static_cast<std::size_t>(row)].index];
    if (!e.available || !a || !a->isEnabled()) {
        status_->setText(tr("%1 is unavailable: %2").arg(QString::fromStdString(e.label), QString::fromStdString(e.reason)));
        return false;
    }
    closePalette();
    auto& disp = w_->presentation()->dispatcher();
    if (disp.has(e.id)) (void)w_->presentation()->dispatch(QString::fromStdString(e.id), mg::shell::CommandSource::Search);
    else a->trigger();
    return true;
}

void CommandPalette::closePalette() {
    hide();
    if (returnFocus_) {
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
