#include "keymap.h"

#include <QAbstractButton>
#include <QAction>
#include <QDialogButtonBox>
#include <QDockWidget>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <map>

#include "shortcut_help.h"

namespace mg::gui {

namespace {

QString cleanText(QString s) {
    s.replace(QStringLiteral("&&"), QStringLiteral("\x01"));
    s.remove(QLatin1Char('&'));
    s.replace(QStringLiteral("\x01"), QStringLiteral("&"));
    return s.simplified();
}

QString accessKeyOf(const QString& s) {
    for (int i = 0; i + 1 < s.size(); ++i) {
        if (s[i] != QLatin1Char('&')) continue;
        if (s[i + 1] == QLatin1Char('&')) { ++i; continue; }
        return s[i + 1].toUpper();
    }
    return {};
}

QString portable(const QKeySequence& k) { return k.toString(QKeySequence::PortableText); }

QKeySequence altKey(const QString& letter) { return QKeySequence::fromString(QStringLiteral("Alt+") + letter, QKeySequence::PortableText); }

QKeySequence keyOf(const QObject* o) {
    if (auto* a = qobject_cast<const QAction*>(o)) return a->shortcut();
    if (auto* s = qobject_cast<const QShortcut*>(o)) return s->key();
    return {};
}

void setKeyOf(QObject* o, const QKeySequence& k) {
    if (auto* a = qobject_cast<QAction*>(o)) a->setShortcut(k);
    else if (auto* s = qobject_cast<QShortcut*>(o)) s->setKey(k);
}

QString scopeText(const QString& scope) {
    return scope == QStringLiteral("window") ? QObject::tr("Whole window") : QObject::tr("Panel %1").arg(scope.mid(6));
}

}  // namespace

QString conflictKindName(ConflictKind k) {
    switch (k) {
        case ConflictKind::DuplicateKey: return QStringLiteral("duplicate-key");
        case ConflictKind::ShadowsMenuAccessKey: return QStringLiteral("shadows-menu-access-key");
        case ConflictKind::DuplicateMenuBarAccessKey: return QStringLiteral("duplicate-menubar-access-key");
        case ConflictKind::DuplicateMenuAccessKey: return QStringLiteral("duplicate-menu-access-key");
    }
    return {};
}

bool scopesOverlap(const QString& a, const QString& b) {
    return a == QStringLiteral("window") || b == QStringLiteral("window") || a == b;
}

bool isReservedKey(const QKeySequence& k) {
    if (k.isEmpty()) return false;
    static const QList<QKeySequence> reserved = [] {
        QList<QKeySequence> r;
        for (const char* s : {"Tab", "Shift+Tab", "Backtab", "Shift+Backtab", "Esc", "F6", "Shift+F6", "F10", "Alt+F4", "Ctrl+Tab",
                              "Ctrl+Shift+Tab", "Ctrl+Backtab", "Ctrl+Shift+Backtab"})
            r << QKeySequence::fromString(QString::fromLatin1(s), QKeySequence::PortableText);
        return r;
    }();
    return reserved.contains(k);
}

QList<KeyConflict> findConflicts(const QList<KeyBinding>& bindings, const QList<AccessKey>& accessKeys) {
    QList<KeyConflict> out;
    for (int i = 0; i < bindings.size(); ++i) {
        const auto& a = bindings[i];
        if (a.key.isEmpty()) continue;
        for (int j = i + 1; j < bindings.size(); ++j) {
            const auto& b = bindings[j];
            if (b.key == a.key && scopesOverlap(a.scope, b.scope))
                out.append({ConflictKind::DuplicateKey, portable(a.key), {a.id, b.id},
                            QObject::tr("%1 is bound to both %2 (%3) and %4 (%5)").arg(portable(a.key), a.label, a.scope, b.label, b.scope)});
        }
        for (const auto& m : accessKeys)
            if (m.scope == QStringLiteral("menubar") && !m.key.isEmpty() && a.key == altKey(m.key))
                out.append({ConflictKind::ShadowsMenuAccessKey, portable(a.key), {a.id, m.id},
                            QObject::tr("%1 (%2) hides the access key of %3").arg(portable(a.key), a.label, m.id.mid(5))});
    }
    std::map<std::pair<QString, QString>, QStringList> groups;
    for (const auto& m : accessKeys)
        if (!m.key.isEmpty()) groups[{m.scope, m.key}].append(m.id);
    for (const auto& [k, ids] : groups) {
        if (ids.size() < 2) continue;
        const bool bar = k.first == QStringLiteral("menubar");
        out.append({bar ? ConflictKind::DuplicateMenuBarAccessKey : ConflictKind::DuplicateMenuAccessKey, QStringLiteral("Alt+") + k.second, ids,
                    QObject::tr("Access key %1 is used by %2 in %3").arg(k.second, ids.join(QStringLiteral(", ")), k.first)});
    }
    std::stable_sort(out.begin(), out.end(), [](const KeyConflict& x, const KeyConflict& y) {
        return x.key != y.key ? x.key < y.key : x.ids.join(QLatin1Char(',')) < y.ids.join(QLatin1Char(','));
    });
    return out;
}

bool focusFirstIn(QWidget* container, Qt::FocusReason reason) {
    if (!container) return false;
    QWidget* w = container;
    for (int guard = 0; guard < 10000; ++guard) {
        w = w->nextInFocusChain();
        if (!w || w == container) break;
        if (!container->isAncestorOf(w)) continue;
        if (w->isVisible() && w->isEnabled() && (w->focusPolicy() & Qt::TabFocus) == Qt::TabFocus) {
            w->setFocus(reason);
            return true;
        }
    }
    container->setFocus(reason);
    return false;
}

// ------------------------------------------------------------------------------------------------ KeyActionMap
KeyActionMap::KeyActionMap(QMainWindow* window) : QObject(window), window_(window) { discover(); }

void KeyActionMap::discover() {
    std::function<void(QMenu*, const QString&, const QString&)> walk = [&](QMenu* menu, const QString& path, const QString& prefix) {
        for (QAction* a : menu->actions()) {
            if (a->isSeparator()) continue;
            const QString ak = accessKeyOf(a->text());
            const QString chain = prefix.isEmpty() || ak.isEmpty() ? QString() : prefix + QStringLiteral(", ") + ak;
            if (a->menu()) {
                const QString sub = path + QLatin1Char('/') + cleanText(a->text());
                access_.append({path, QStringLiteral("menu:") + sub, ak});
                walk(a->menu(), sub, chain);
                continue;
            }
            if (a->objectName().isEmpty()) continue;
            access_.append({path, QStringLiteral("action:") + a->objectName(), ak});
            KeyBinding b;
            b.id = a->objectName();
            b.label = cleanText(a->text());
            b.scope = QStringLiteral("window");
            b.defaultKey = b.key = a->shortcut();
            b.critical = true;
            b.accessPath = chain;
            b.target = a;
            bindings_.append(b);
        }
    };
    for (QAction* top : window_->menuBar()->actions()) {
        if (!top->menu()) continue;
        const QString title = cleanText(top->menu()->title());
        const QString ak = accessKeyOf(top->menu()->title());
        access_.append({QStringLiteral("menubar"), QStringLiteral("menu:") + title, ak});
        walk(top->menu(), title, ak.isEmpty() ? QString() : QStringLiteral("Alt+") + ak);
    }
    for (auto* dock : window_->findChildren<QDockWidget*>()) {
        QList<QObject*> objs;
        for (auto* s : dock->findChildren<QShortcut*>()) objs << s;
        for (auto* a : dock->findChildren<QAction*>())
            if (!a->shortcut().isEmpty()) objs << a;
        for (QObject* o : objs) {
            KeyBinding b;
            b.defaultKey = b.key = keyOf(o);
            b.id = o->property("mgKeyId").toString();
            if (b.id.isEmpty()) b.id = dock->objectName() + QLatin1Char('/') + portable(b.key);
            b.label = o->property("mgKeyLabel").toString();
            if (b.label.isEmpty()) b.label = b.id;
            b.scope = QStringLiteral("panel:") + dock->objectName();
            b.target = o;
            bindings_.append(b);
        }
    }
    // MG-596 x MG-600: a panel that moved out of its dock (into the Review page's hub) keeps its panel shortcut and scope:
    // its shortcuts carry "mgKeyScope" ("panel:<dock>").
    for (auto* s : window_->findChildren<QShortcut*>()) {
        const QString scope = s->property("mgKeyScope").toString();
        if (scope.isEmpty() || find(s->property("mgKeyId").toString())) continue;
        KeyBinding b;
        b.defaultKey = b.key = keyOf(s);
        b.id = s->property("mgKeyId").toString();
        if (b.id.isEmpty()) continue;
        b.label = s->property("mgKeyLabel").toString();
        if (b.label.isEmpty()) b.label = b.id;
        b.scope = scope;
        b.target = s;
        bindings_.append(b);
    }
}

const KeyBinding* KeyActionMap::find(const QString& id) const {
    for (const auto& b : bindings_)
        if (b.id == id) return &b;
    return nullptr;
}

QStringList KeyActionMap::unreachableCritical() const {
    QStringList out;
    for (const auto& b : bindings_)
        if (b.critical && b.key.isEmpty() && b.accessPath.isEmpty()) out << b.id;
    return out;
}

QString KeyActionMap::keyboardPath(const QString& id) const {
    const KeyBinding* b = find(id);
    if (!b) return {};
    QStringList parts;
    if (!b->key.isEmpty()) parts << portable(b->key);
    if (!b->accessPath.isEmpty()) parts << b->accessPath;
    return parts.join(QStringLiteral(" or "));
}

KeyActionMap::Outcome KeyActionMap::check(int index, const QKeySequence& key) const {
    if (key.isEmpty()) return {true, {}};
    const KeyBinding& me = bindings_[index];
    // MG-528: a reserved key may go back to the command it belongs to by default (F6/Shift+F6 pane commands).
    if (isReservedKey(key) && key != me.defaultKey) return {false, tr("%1 is a reserved key (focus movement, menu or window control)").arg(portable(key))};
    for (const auto& m : access_)
        if (m.scope == QStringLiteral("menubar") && !m.key.isEmpty() && key == altKey(m.key))
            return {false, tr("%1 opens the %2 menu").arg(portable(key), m.id.mid(5))};
    for (int i = 0; i < bindings_.size(); ++i) {
        if (i == index) continue;
        const auto& o = bindings_[i];
        if (o.key == key && scopesOverlap(me.scope, o.scope))
            return {false, tr("%1 is already used by %2 (%3); clear it there first").arg(portable(key), o.label, scopeText(o.scope))};
    }
    return {true, {}};
}

void KeyActionMap::apply(int index, const QKeySequence& key) {
    auto& b = bindings_[index];
    b.key = key;
    if (!b.target) return;
    setKeyOf(b.target, key);
    // Panel shortcuts that press a button keep the button's visible text and description in step with the key.
    if (auto* btn = qobject_cast<QAbstractButton*>(b.target->property("mgKeyButton").value<QObject*>())) {
        const QString native = key.toString(QKeySequence::NativeText);
        btn->setText(key.isEmpty() ? b.label : QStringLiteral("%1 (%2)").arg(b.label, native));
        btn->setAccessibleDescription(key.isEmpty() ? QString() : tr("Shortcut %1").arg(native));
    }
}

KeyActionMap::Outcome KeyActionMap::assign(const QString& id, const QKeySequence& key) {
    int idx = -1;
    for (int i = 0; i < bindings_.size(); ++i)
        if (bindings_[i].id == id) idx = i;
    if (idx < 0) return {false, tr("unknown command %1").arg(id)};
    Outcome o = check(idx, key);
    if (!o.ok) return o;
    if (bindings_[idx].key != key) {
        apply(idx, key);
        emit bindingsChanged();
    }
    return {true, {}};
}

KeyActionMap::Outcome KeyActionMap::clear(const QString& id) { return assign(id, QKeySequence()); }

void KeyActionMap::resetAll() {
    bool changed = false;
    for (int i = 0; i < bindings_.size(); ++i)
        if (bindings_[i].key != bindings_[i].defaultKey) { apply(i, bindings_[i].defaultKey); changed = true; }
    if (changed) emit bindingsChanged();
}

QStringList KeyActionMap::load(QSettings& s) {
    skipped_.clear();
    s.beginGroup(QStringLiteral("keymap"));
    std::vector<std::pair<QString, QString>> entries;
    for (const QString& k : s.childKeys()) entries.emplace_back(k, s.value(k).toString());
    s.endGroup();
    const QSignalBlocker block(this);  // loading is not a user change; nothing is written back
    for (const auto& [id, text] : entries) {
        if (!find(id)) { skipped_ << tr("%1: unknown command").arg(id); continue; }
        QKeySequence key;
        if (!text.isEmpty()) {
            key = QKeySequence::fromString(text, QKeySequence::PortableText);
            if (key.isEmpty() || key[0].key() == Qt::Key_unknown || portable(key).isEmpty()) {
                skipped_ << tr("%1: unreadable key").arg(id);
                continue;
            }
        }
        const Outcome o = assign(id, key);
        if (!o.ok) skipped_ << tr("%1: %2").arg(id, o.reason);
    }
    return skipped_;
}

void KeyActionMap::save(QSettings& s) const {
    s.beginGroup(QStringLiteral("keymap"));
    s.remove(QString());
    for (const auto& b : bindings_)
        if (b.key != b.defaultKey) s.setValue(b.id, portable(b.key));
    s.endGroup();
}

// ------------------------------------------------------------------------------------------------ dialog
KeyboardShortcutsDialog::KeyboardShortcutsDialog(KeyActionMap* map, QWidget* parent) : QDialog(parent), map_(map) {
    setObjectName(QStringLiteral("keyboardShortcutsDialog"));
    setWindowTitle(tr("Keyboard shortcuts"));
    setAccessibleName(tr("Keyboard shortcuts"));
    auto* root = new QVBoxLayout(this);
    auto* intro = new QLabel(tr("Select a command, press the new key in the field and choose Assign. Conflicting or reserved keys are "
                                "refused. Every menu command also keeps its Alt access-key path."), this);
    intro->setWordWrap(true);
    root->addWidget(intro);
    table_ = new QTableWidget(this);
    table_->setObjectName(QStringLiteral("keymapTable"));
    table_->setAccessibleName(tr("Commands and their shortcuts"));
    table_->setColumnCount(4);
    table_->setHorizontalHeaderLabels({tr("Command"), tr("Scope"), tr("Shortcut"), tr("Keyboard path")});
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->setTabKeyNavigation(false);  // Tab leaves the table (no keyboard trap)
    for (auto* b : table_->findChildren<QAbstractButton*>()) b->setAccessibleName(tr("Select all commands"));  // corner button
    root->addWidget(table_);
    auto* row = new QHBoxLayout;
    auto* keyLabel = new QLabel(tr("New &key:"), this);
    edit_ = new QKeySequenceEdit(this);
    edit_->setObjectName(QStringLiteral("keymapEditor"));
    edit_->setAccessibleName(tr("New shortcut key"));
    keyLabel->setBuddy(edit_);
    // MG-529: the editor's internal line edit is what receives text; it carries the same spoken name.
    for (QLineEdit* le : edit_->findChildren<QLineEdit*>()) le->setAccessibleName(edit_->accessibleName());
    edit_->installEventFilter(this);
    for (QWidget* c : edit_->findChildren<QWidget*>()) c->installEventFilter(this);
    assign_ = new QPushButton(tr("&Assign"), this);
    assign_->setObjectName(QStringLiteral("keymapAssign"));
    assign_->setAccessibleName(tr("Assign the new key to the selected command"));
    clear_ = new QPushButton(tr("C&lear"), this);
    clear_->setObjectName(QStringLiteral("keymapClear"));
    clear_->setAccessibleName(tr("Remove the shortcut of the selected command"));
    reset_ = new QPushButton(tr("&Reset all"), this);
    reset_->setObjectName(QStringLiteral("keymapReset"));
    reset_->setAccessibleName(tr("Reset every shortcut to its default"));
    row->addWidget(keyLabel);
    row->addWidget(edit_, 1);
    row->addWidget(assign_);
    row->addWidget(clear_);
    row->addWidget(reset_);
    root->addLayout(row);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("keymapStatus"));
    status_->setAccessibleName(tr("Shortcut status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    auto* box = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(box);
    // MG-1819: a fixed key has no binding behind it, so there is nothing to change.
    auto fixedKey = [this] {
        const bool fixed = table_->currentRow() >= map_->bindings().size();
        if (fixed) status_->setText(tr("Not changed: the keys of the piano roll and for focus are fixed."));
        return fixed;
    };
    connect(assign_, &QPushButton::clicked, this, [this, fixedKey] {
        if (fixedKey()) return;
        const QString id = currentId();
        if (id.isEmpty()) { status_->setText(tr("Select a command first.")); return; }
        report(map_->assign(id, edit_->keySequence()), tr("Assigned."));
    });
    connect(clear_, &QPushButton::clicked, this, [this, fixedKey] {
        if (fixedKey()) return;
        const QString id = currentId();
        if (id.isEmpty()) { status_->setText(tr("Select a command first.")); return; }
        report(map_->clear(id), tr("Shortcut removed; the command stays reachable from its menu."));
    });
    connect(reset_, &QPushButton::clicked, this, [this] {
        map_->resetAll();
        report({true, {}}, tr("All shortcuts reset to their defaults."));
    });
    connect(table_, &QTableWidget::currentCellChanged, this, [this](int r) {
        if (r < 0) return;
        const KeyBinding* b = map_->find(currentId());
        edit_->setKeySequence(b ? b->key : QKeySequence());
    });
    refresh();
    QStringList skipped = map_->lastSkipped();
    if (!skipped.isEmpty()) status_->setText(tr("Ignored saved shortcuts: %1").arg(skipped.join(QStringLiteral("; "))));
    resize(720, 480);
}

bool KeyboardShortcutsDialog::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::KeyPress && watched->isWidgetType() && (watched == edit_ || edit_->isAncestorOf(static_cast<QWidget*>(watched)))) {
        const auto* k = static_cast<QKeyEvent*>(event);
        const bool ctrlAlt = k->modifiers() & (Qt::ControlModifier | Qt::AltModifier);
        if (!ctrlAlt && (k->key() == Qt::Key_Tab || k->key() == Qt::Key_Backtab)) {
            const bool back = k->key() == Qt::Key_Backtab || (k->modifiers() & Qt::ShiftModifier);
            focusNextPrevChild(!back);
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

QString KeyboardShortcutsDialog::currentId() const {
    const int r = table_->currentRow();
    return r >= 0 && table_->item(r, 0) ? table_->item(r, 0)->data(Qt::UserRole).toString() : QString();
}

void KeyboardShortcutsDialog::report(const KeyActionMap::Outcome& o, const QString& done) {
    status_->setText(o.ok ? done : tr("Not changed: %1").arg(o.reason));
    refresh();
}

void KeyboardShortcutsDialog::refresh() {
    const int keep = table_->currentRow();
    const auto& bs = map_->bindings();
    const QList<KeyReferenceRow> fixed = fixedKeyRows();
    table_->setRowCount(static_cast<int>(bs.size() + fixed.size()));
    for (int i = 0; i < bs.size(); ++i) {
        const auto& b = bs[i];
        auto* cmd = new QTableWidgetItem(b.label);
        cmd->setData(Qt::UserRole, b.id);
        table_->setItem(i, 0, cmd);
        table_->setItem(i, 1, new QTableWidgetItem(scopeText(b.scope)));
        table_->setItem(i, 2, new QTableWidgetItem(b.key.isEmpty() ? tr("none") : b.key.toString(QKeySequence::NativeText)));
        table_->setItem(i, 3, new QTableWidgetItem(map_->keyboardPath(b.id)));
    }
    for (int i = 0; i < fixed.size(); ++i) {  // MG-1819
        const int row = static_cast<int>(bs.size()) + i;
        const QString cells[4] = {fixed[i].command, tr("%1 (fixed key)").arg(fixed[i].section), fixed[i].keys, fixed[i].keys};
        for (int c = 0; c < 4; ++c) table_->setItem(row, c, new QTableWidgetItem(cells[c]));
    }
    if (keep >= 0 && keep < table_->rowCount()) table_->setCurrentCell(keep, 0);
}

}  // namespace mg::gui
