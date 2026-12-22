#include "shortcut_help.h"

#include <QAction>
#include <QApplication>
#include <QDialogButtonBox>
#include <QKeyEvent>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QTableWidget>
#include <QVBoxLayout>

#include "keymap.h"

namespace mg::gui {

QList<KeyReferenceRow> fixedKeyRows() {
    const QString roll = QObject::tr("Piano roll");
    const QString focus = QObject::tr("Focus");
    // Same operations and keys as the "Layered piano roll (MG-530)" table in tools/repo_check/data/ux/keyboard.md.
    static const char* const kRoll[][2] = {
        {"Move the note cursor (selects it)", "Ctrl+Right, Ctrl+Left; Ctrl+Up, Ctrl+Down within a chord"},
        {"Step through the active track: says note, rest or locked (sound cues: View menu)", "N, Shift+N"},  // MG-2218
        {"Extend or toggle the selection", "Ctrl+Shift+arrows, Ctrl+Shift+Home, Ctrl+Shift+End, Ctrl+Space; Ctrl+A selects all"},
        {"Clear the selection, cancel a gesture", "Esc"},
        {"Isolate the tracks or the bars of the selection, end it", "I, Shift+I, Esc"},  // MG-1562
        {"Create a note after the cursor", "Ctrl+Enter (B toggles the draw tool for the pointer)"},
        {"Move pitch", "Up, Down (Shift: one octave)"},
        {"Move in time", "Right, Left (one grid step with snap, else one beat)"},
        {"Resize the end edge, the start edge", "Alt+Shift+Right or Left; Alt+Ctrl+Right or Left"},
        {"Velocity", "+ or =, - (8 steps)"},
        {"Delete", "Delete, Backspace"},
        {"Copy, paste, duplicate", "Ctrl+C, Ctrl+V, Ctrl+Shift+V (into the active track), Ctrl+D"},
        {"Paste mode: merge, replace, insert (cycles)", "Ctrl+Alt+V"},  // MG-3777
        {"Note context menu on the cursor note (focus returns to the roll)", "Shift+F10, Menu"},  // MG-1565
        {"Select the two notes of a voice-leading finding (in the findings list after the roll)", "Tab, Enter"},
        {"Undo the last change to the active track, or to its selected bars", "Ctrl+Alt+Z"},  // MG-1576
        {"Switch the active track", "Alt+Down next, Alt+Up previous visible, editable track (wraps)"},
        {"Zoom, scroll, fit", "Ctrl+= / Ctrl+-, Ctrl+Shift+= / Ctrl+Shift+-, Page Up/Down, Ctrl+Page Up/Down, Z, X"},
        {"Follow the playback: resume, off, on", "F"},  // MG-1819 amendment 001
        {"Move the playback position to the note cursor", "G"},
        {"Scale guide on or off", "K"},  // MG-1819
        {"Chord guide on or off", "J"},
        {"Pitch view or drum lanes for percussion tracks", "Ctrl+Shift+D"},
        {"Make the time range longer or shorter by one grid step", "Ctrl+Alt+Shift+Right, Ctrl+Alt+Shift+Left"},  // MG-1560
        {"Loop the time range or the selection, clear the loop", "L, Shift+L"},
        {"Back one zoom step", "U"},  // MG-1566
        {"Earlier selection", "Shift+U"},  // MG-1575
        {"Velocity lane: straight ramp by time, by the order of the notes", "R, Shift+R"},
        {"Velocity lane: show that ramp first, apply it, drop it", "E, Shift+E, Enter, Esc"},  // MG-1556
    };
    QList<KeyReferenceRow> rows;
    for (const auto& r : kRoll) rows.push_back({roll, QObject::tr(r[0]), QString::fromLatin1(r[1]), {}, {}});
    rows.push_back({focus, QObject::tr("Next or previous control"), QStringLiteral("Tab, Shift+Tab"), {}, {}});
    rows.push_back({focus, QObject::tr("Activate the menu bar"), QStringLiteral("F10, Alt"), {}, {}});
    rows.push_back({focus, QObject::tr("Close the window"), QStringLiteral("Alt+F4"), {}, {}});
    return rows;
}

QList<KeyReferenceRow> keyReferenceRows(const KeyActionMap& map) {
    QList<KeyReferenceRow> rows;
    for (const KeyBinding& b : map.bindings()) {
        KeyReferenceRow r;
        r.section = b.scope == QLatin1String("window") ? QObject::tr("Commands") : QObject::tr("Panel");
        r.command = b.label;
        r.keys = b.key.toString(QKeySequence::NativeText);  // platform names, translated with the application locale
        r.path = b.accessPath;
        r.id = b.id;
        rows.push_back(r);
    }
    rows += fixedKeyRows();
    return rows;
}

bool matchesQuery(const KeyReferenceRow& row, const QString& query) {
    const QString hay = (row.section + QLatin1Char(' ') + row.command + QLatin1Char(' ') + row.keys + QLatin1Char(' ') + row.path)
                            .toCaseFolded();
    for (const QString& word : query.split(QLatin1Char(' '), Qt::SkipEmptyParts))
        if (!hay.contains(word.toCaseFolded())) return false;
    return true;
}

void applyShortcutHints(const KeyActionMap& map) {
    for (const KeyBinding& b : map.bindings()) {
        auto* a = qobject_cast<QAction*>(b.target.data());
        if (!a) continue;
        // Only tooltips that are the default (the text) or a hint set here are touched; custom tooltips stay.
        const QString plain = QString(a->text()).remove(QLatin1Char('&'));
        const QString previousHint = a->property("mgShortcutHint").toString();
        if (a->toolTip() != plain && a->toolTip() != previousHint) continue;
        const QString hint = b.key.isEmpty() ? plain : QStringLiteral("%1 (%2)").arg(plain, b.key.toString(QKeySequence::NativeText));
        a->setToolTip(hint);
        a->setProperty("mgShortcutHint", hint);
    }
}

KeyboardReferenceDialog::KeyboardReferenceDialog(KeyActionMap* map, QWidget* parent) : QDialog(parent), map_(map) {
    setObjectName(QStringLiteral("keyboardReferenceDialog"));
    setWindowTitle(tr("Keyboard reference"));
    setAccessibleName(tr("Keyboard reference"));
    auto* lay = new QVBoxLayout(this);
    auto* label = new QLabel(tr("&Search commands and keys:"), this);
    search_ = new QLineEdit(this);
    search_->setObjectName(QStringLiteral("keyboardReferenceSearch"));
    search_->setAccessibleName(tr("Search commands and keys"));
    search_->setClearButtonEnabled(true);
    label->setBuddy(search_);
    table_ = new QTableWidget(0, 4, this);
    table_->setObjectName(QStringLiteral("keyboardReferenceTable"));
    table_->setAccessibleName(tr("Keyboard reference"));
    table_->setHorizontalHeaderLabels({tr("Section"), tr("Command"), tr("Keys"), tr("Menu path")});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->verticalHeader()->setVisible(false);
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->setTabKeyNavigation(false);  // Tab leaves the table (MG-528)
    count_ = new QLabel(this);
    count_->setObjectName(QStringLiteral("keyboardReferenceCount"));
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    lay->addWidget(label);
    lay->addWidget(search_);
    lay->addWidget(table_, 1);
    lay->addWidget(count_);
    lay->addWidget(buttons);
    connect(search_, &QLineEdit::textChanged, this, [this] { applyFilter(); });
    search_->installEventFilter(this);  // MG-568 follow-up (KJ-F5/F6): Down moves to the results
    if (map_) connect(map_, &KeyActionMap::bindingsChanged, this, &KeyboardReferenceDialog::refresh);
    resize(760, 520);
    refresh();
}

void KeyboardReferenceDialog::refresh() {
    rows_ = map_ ? keyReferenceRows(*map_) : fixedKeyRows();
    table_->setRowCount(int(rows_.size()));
    for (int i = 0; i < rows_.size(); ++i) {
        const auto& r = rows_[i];
        const QString cells[4] = {r.section, r.command, r.keys.isEmpty() ? tr("none") : r.keys, r.path};
        for (int c = 0; c < 4; ++c) {
            auto* item = new QTableWidgetItem(cells[c]);
            if (c == 1) item->setData(Qt::UserRole, r.id);
            table_->setItem(i, c, item);
        }
    }
    table_->resizeColumnsToContents();
    applyFilter();
}

void KeyboardReferenceDialog::setQuery(const QString& q) { search_->setText(q); }

void KeyboardReferenceDialog::applyFilter() {
    const QString q = search_->text();
    for (int i = 0; i < rows_.size(); ++i) table_->setRowHidden(i, !matchesQuery(rows_[i], q));
    count_->setText(countText());
}

bool KeyboardReferenceDialog::focusFirstShownRow() {
    for (int i = 0; i < table_->rowCount(); ++i) {
        if (table_->isRowHidden(i)) continue;
        table_->setCurrentCell(i, 1);
        table_->setFocus(Qt::TabFocusReason);
        return true;
    }
    return false;
}

bool KeyboardReferenceDialog::eventFilter(QObject* watched, QEvent* event) {
    // MG-540 NR5 step 2: Down (or Page Down) in the search field moves into the results table, onto the first row the
    // filter shows (the current row when it is still shown). With no row shown, focus stays in the field.
    if (watched == search_ && event->type() == QEvent::KeyPress) {
        const auto* k = static_cast<QKeyEvent*>(event);
        if ((k->key() == Qt::Key_Down || k->key() == Qt::Key_PageDown) && k->modifiers() == Qt::NoModifier) {
            const int cur = table_->currentRow();
            if (cur >= 0 && !table_->isRowHidden(cur)) {
                table_->setFocus(Qt::TabFocusReason);
                return true;
            }
            return focusFirstShownRow();
        }
    }
    return QDialog::eventFilter(watched, event);
}

void KeyboardReferenceDialog::setReturnFocusWidget(QWidget* w) {
    if (!w || w->window() == this) return;  // opened again from inside the reference: keep the original control
    returnFocus_ = w;
}

void KeyboardReferenceDialog::done(int r) {
    QDialog::done(r);
    // MG-540 NR5 step 3: focus goes back to the control that had it before the reference was opened. When that
    // window is not active yet, Qt gives the control focus as soon as the window is activated again.
    if (QWidget* back = returnFocus_.data(); back && back->isVisible() && back->isEnabled()) {
        back->window()->activateWindow();
        back->setFocus(Qt::OtherFocusReason);
    }
    returnFocus_.clear();
}

int KeyboardReferenceDialog::visibleRows() const {
    int n = 0;
    for (int i = 0; i < table_->rowCount(); ++i) n += table_->isRowHidden(i) ? 0 : 1;
    return n;
}

int KeyboardReferenceDialog::totalRows() const { return table_->rowCount(); }

QString KeyboardReferenceDialog::countText() const {
    return tr("%1 of %2 commands shown").arg(visibleRows()).arg(totalRows());
}

}  // namespace mg::gui
