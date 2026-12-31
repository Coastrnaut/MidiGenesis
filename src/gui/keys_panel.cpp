// MG-872 Claude keys panel (see keys_panel.h).
#include "keys_panel.h"

#include <QAbstractItemView>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

#include "midigenesis/core/record_append.h"

namespace mg::gui {

namespace {
template <class W>
W* accessible(W* w, const QString& name) {
    w->setAccessibleName(name);
    return w;
}

QString usd(std::int64_t micros) { return QString::fromStdString(mg::ai::formatMicrosUsd(micros)); }

void wipe(std::string& s) {
    std::fill(s.begin(), s.end(), 'x');
    s.clear();
}

// `start` says what did not happen. A busy file and a lock that can't be made have their own sentence (MG-5239), and a change that is
// in place but not confirmed by the disk is told as it is.
QString notDone(const QString& start, const mg::Error& e) {
    const QString why = QString::fromStdString(e.message);
    const bool alone = e.code == "keyring.ledger_busy" || e.code == "keyring.lock_failed" || e.code == "keyring.ledger_unconfirmed";
    return alone ? why : start.arg(why);
}
mg::ai::KeyRingUpdateOptions windowWait() {
    mg::ai::KeyRingUpdateOptions o;
    o.lockWait = mg::kWindowRecordWait;  // the window stands still meanwhile
    return o;
}
}  // namespace

KeysPanel::KeysPanel(std::shared_ptr<mg::ai::KeyVault> vault, QString ledgerPath, std::function<QString()> clipboard, QWidget* parent,
                     std::function<QDateTime()> now)
    : QWidget(parent), vault_(std::move(vault)), ledgerPath_(std::move(ledgerPath)), clipboard_(std::move(clipboard)),
      now_(now ? std::move(now) : std::function<QDateTime()>([] { return QDateTime::currentDateTimeUtc(); })) {
    setObjectName("keysPanel");
    setAccessibleName(tr("Claude keys"));
    auto* root = new QVBoxLayout(this);
    table_ = accessible(new QTableWidget(0, 6, this), tr("Claude keys: label, active, spent, remaining, cap and state"));
    table_->setObjectName("keysTable");
    table_->setHorizontalHeaderLabels({tr("Label"), tr("Active"), tr("Spent"), tr("Remaining"), tr("Cap"), tr("State")});
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->horizontalHeader()->setStretchLastSection(true);
    root->addWidget(table_, 1);
    combined_ = accessible(new QLabel(this), tr("Combined cap and spend"));
    combined_->setObjectName("keysCombined");
    combined_->setWordWrap(true);
    root->addWidget(combined_);
    auto* form = new QFormLayout();
    label_ = accessible(new QLineEdit(this), tr("Label of the key to add"));
    label_->setObjectName("keysLabel");
    label_->setPlaceholderText(tr("Label, for example key1 (never the key itself)"));
    label_->setMaxLength(32);
    form->addRow(tr("&Label"), label_);
    cap_ = accessible(new QDoubleSpinBox(this), tr("Per-key cap in US dollars"));
    cap_->setObjectName("keysCap");
    cap_->setRange(0.000001, 200.0);
    cap_->setDecimals(6);
    cap_->setValue(200.0);
    cap_->setSuffix(tr(" USD"));
    form->addRow(tr("&Cap"), cap_);
    root->addLayout(form);
    auto* buttons = new QHBoxLayout();
    refresh_ = accessible(new QPushButton(tr("Refresh"), this), tr("Refresh the key list (F5)"));
    refresh_->setObjectName("keysRefresh");
    refresh_->setShortcut(QKeySequence(Qt::Key_F5));
    add_ = accessible(new QPushButton(tr("Add from clipboard"), this), tr("Add a key from the clipboard under the label (Ctrl+Shift+V)"));
    add_->setObjectName("keysAdd");
    add_->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V));
    remove_ = accessible(new QPushButton(tr("Remove"), this), tr("Remove the selected key (Delete)"));
    remove_->setObjectName("keysRemove");
    remove_->setShortcut(QKeySequence(Qt::Key_Delete));
    setCap_ = accessible(new QPushButton(tr("Set cap"), this), tr("Set the cap of the selected key (Ctrl+Shift+C)"));
    setCap_->setObjectName("keysSetCap");
    setCap_->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C));
    for (auto* b : {refresh_, add_, remove_, setCap_}) buttons->addWidget(b);
    root->addLayout(buttons);
    root->addWidget(new QLabel(tr("Rollover log"), this));
    log_ = accessible(new QListWidget(this), tr("Rollover log: time, from, to, reason and spent per key"));
    log_->setObjectName("keysRolloverLog");
    root->addWidget(log_, 1);
    status_ = accessible(new QLabel(this), tr("Keys status"));
    status_->setObjectName("keysStatus");
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(refresh_, &QPushButton::clicked, this, &KeysPanel::refresh);
    connect(add_, &QPushButton::clicked, this, &KeysPanel::addFromClipboard);
    connect(remove_, &QPushButton::clicked, this, &KeysPanel::removeSelected);
    connect(setCap_, &QPushButton::clicked, this, &KeysPanel::setCapSelected);
    refresh();
}

QString KeysPanel::statusText() const { return status_->text(); }
QString KeysPanel::summaryText() const { return combined_->text(); }
void KeysPanel::setStatus(const QString& text) { status_->setText(text); }

QString KeysPanel::selectedLabel() const {
    const auto rows = table_->selectionModel() ? table_->selectionModel()->selectedRows() : QModelIndexList{};
    if (rows.isEmpty()) return {};
    auto* item = table_->item(rows.first().row(), 0);
    return item ? item->text() : QString();
}

void KeysPanel::refresh() {
    auto l = mg::ai::loadKeyRingLedger(ledgerPath_.toStdString());
    table_->setRowCount(0);
    log_->clear();
    const QString studio = QLatin1Char(' ') +
                           tr("The studio's own sends use the Claude account key and the budget in %1.").arg(tr("Provider studio > Cost and budget"));
    if (!l.ok()) {
        combined_->setText(tr("The key-ring ledger cannot be read (%1); nothing was changed.").arg(QString::fromStdString(l.error().code)) + studio);
        return;
    }
    const auto& led = l.value();
    for (const auto& k : led.keys) {
        const int r = table_->rowCount();
        table_->insertRow(r);
        const bool active = !k.removed && k.label == led.active;
        QString state = k.removed ? tr("removed") : k.exhausted ? tr("credit exhausted") : tr("usable");
        if (vault_) {
            const auto there = vault_->stored(k.label);
            const bool shared = std::any_of(led.keys.begin(), led.keys.end(), [&](const auto& o) {  // "K1" may use the key stored as "k1"
                return !o.removed && QString::fromStdString(o.label).compare(QString::fromStdString(k.label), Qt::CaseInsensitive) == 0;
            });
            if (!there.ok()) state += tr(", the key store could not say whether its key is stored");
            else if (k.removed && there.value() && !shared) state += tr(", key still stored");
            else if (!k.removed && !vault_->has(k.label)) state += tr(", credential missing");
            else if (!k.removed && !k.mark.empty() && vault_->holdsMarked(k.label, k.mark) == std::optional<bool>(false)) state += tr(", another program's key is stored under this label");
        }
        const QStringList cells{QString::fromStdString(k.label), active ? tr("active") : QString(), usd(k.spentMicros),
                                usd(std::max<std::int64_t>(0, k.remainingMicros())), usd(k.capMicros), state};
        for (int c = 0; c < cells.size(); ++c) {
            auto* item = new QTableWidgetItem(cells[c]);
            if (c == 0) item->setData(Qt::AccessibleTextRole, active ? tr("%1, active key").arg(cells[0]) : cells[0]);
            table_->setItem(r, c, item);
        }
    }
    const std::int64_t spent = led.combinedSpentMicros(), reserved = led.combinedReservedMicros();
    // Chore C32 (owner 2026-12-07): the combined cap counts the key ring only. MG-4535: the ring governs only the lanes that take
    // their keys from it; the studio's own sends use the Claude account key and the studio's budget, and a past stop is said as past.
    const auto g = mg::ai::keyRingGovernanceFacts(led, now_().toUTC().toString(QStringLiteral("yyyy-MM-ddTHH:mm:ss.zzzZ")).toStdString());
    const QString stop = QString::fromStdString(g.stopText);
    const QString ring = g.empty ? tr("The key ring is empty and governs no sends.")
                                 : tr("Key ring (for the lanes that use it): combined cap %1, spent %2, reserved %3, remaining %4. Active key: %5. %6")
                                       .arg(usd(led.combinedCapMicros), usd(spent), usd(reserved),
                                            usd(std::max<std::int64_t>(0, led.combinedCapMicros - spent - reserved)),
                                            led.active.empty() ? tr("none") : QString::fromStdString(led.active),
                                            g.stopped ? tr("Paid dispatch through the ring stopped since %1.").arg(stop)
                                                      : tr("Paid dispatch through the ring stops at %1.").arg(stop));
    combined_->setText(ring + studio);
    for (const auto& r : led.rollovers) log_->addItem(QString::fromStdString(r.at + "  " + mg::ai::rolloverNoticeText(r)));
}

bool KeysPanel::recordNamed() {
    if (!ledgerPath_.isEmpty()) return true;
    setStatus(tr("There is no key-ring record to change (a test run gets none); nothing was changed."));
    return false;
}

void KeysPanel::addFromClipboard() {
    if (!recordNamed()) return;
    const std::string label = label_->text().trimmed().toStdString();
    if (auto s = mg::ai::validateKeyLabel(label); !s.ok()) return setStatus(QString::fromStdString(s.error().message));
    if (!vault_) return setStatus(tr("No secure key store is available."));
    auto l = mg::ai::loadKeyRingLedger(ledgerPath_.toStdString());
    if (!l.ok()) return setStatus(tr("The key-ring ledger cannot be read (%1).").arg(QString::fromStdString(l.error().code)));
    auto next = l.value();  // a first look; addKeyToRing decides on the file as it is then
    const auto cap = static_cast<std::int64_t>(std::llround(cap_->value() * 1e6));
    if (auto s = mg::ai::addKey(next, label, cap); !s.ok()) {
        refresh();
        return setStatus(QString::fromStdString(s.error().message));
    }
    std::string secret = clipboard_ ? clipboard_().toStdString() : std::string();
    const auto saved = mg::ai::addKeyToRing(ledgerPath_.toStdString(), *vault_, label, secret, cap, false, windowWait());
    wipe(secret);
    refresh();  // MG-4756: what is on disk now, also after a refusal
    if (!saved.ok()) return setStatus(notDone(tr("The key was not added: %1"), saved.error()));
    label_->clear();
    QString text = tr("Key %1 added with a cap of %2.").arg(QString::fromStdString(label), usd(cap));
    if (saved.value().alreadyStored) text += " " + QString::fromStdString(mg::ai::alreadyStoredNotice(label));
    setStatus(text);
}

// MG-4864: the Delete key alone never removes a key and its stored secret. MG-4683 adds what happens to the stored key: `why` for an
// entry that can't tell whose key it is (removalQuestion), else the usual sentence.
bool KeysPanel::askRemove(const QString& label, const std::string& why) {
    const QString text = QString::fromStdString(why);
    const QString stored = text.isEmpty() ? tr("This deletes the stored key from this computer, also for any other key ring that uses it, and it can't be "
                                               "brought back. The stored key is kept if this ring didn't add it or if another entry uses it.")
                                          : text.left(1).toUpper() + text.mid(1) + QLatin1Char('.');
    const QString question = tr("Remove key %1 and its stored secret? Its spend stays in the ledger.").arg(label) + QStringLiteral("\n\n") + stored;
    if (confirm_) return confirm_(question);
    QMessageBox box(QMessageBox::Warning, tr("Remove key"), question, QMessageBox::NoButton, this);
    box.setObjectName(QStringLiteral("keysRemoveBox"));
    box.setAccessibleName(tr("Remove key"));
    QPushButton* remove = box.addButton(tr("Remove the key"), QMessageBox::DestructiveRole);
    QPushButton* keep = box.addButton(tr("Keep the key"), QMessageBox::RejectRole);
    box.setDefaultButton(keep);
    box.setEscapeButton(keep);
    box.exec();
    return box.clickedButton() == remove;
}

void KeysPanel::removeSelected() {
    if (!recordNamed()) return;
    const QString label = selectedLabel();
    if (label.isEmpty()) return setStatus(tr("Select a key to remove."));
    if (!vault_) return setStatus(tr("No secure key store is available."));
    auto l = mg::ai::loadKeyRingLedger(ledgerPath_.toStdString());
    if (!l.ok()) return setStatus(tr("The key-ring ledger cannot be read (%1).").arg(QString::fromStdString(l.error().code)));
    auto options = removalSave_;
    options.lockWait = mg::kWindowRecordWait;  // the window stands still meanwhile; nothing is locked while the question is open
    mg::ai::KeyRingSession session(l.value(), mg::ai::keyRingStore(ledgerPath_.toStdString(), options));
    auto vault = vault_;
    session.setCredentialCheck([vault](const std::string& s) { return vault->has(s); });
    std::string told;  // MG-4683: whether the stored key was deleted or kept
    const auto kept = [&] {
        refresh();
        setStatus(tr("Key %1 was not removed.").arg(label));
    };
    // A deleted key can't be brought back, so every removal asks first.
    const mg::ai::RingKey* entry = l.value().find(label.toStdString());
    const std::string why = mg::ai::removalQuestion(l.value(), label.toStdString());
    if (entry && !entry->removed && !askRemove(label, why)) return kept();
    auto removed = session.removeKey(label.toStdString(), *vault_, &told, !why.empty());
    if (!removed.ok() && removed.error().code == "keyring.confirm_delete") {  // the ring changed meanwhile: now the key would go for every ring
        if (!askRemove(label, removed.error().message)) return kept();
        removed = session.removeKey(label.toStdString(), *vault_, &told, true);
    }
    refresh();
    if (!removed.ok()) return setStatus(notDone(tr("The key was not removed: %1"), removed.error()));
    QString text = tr("Key %1 removed; its spend stays in the ledger.").arg(label);
    if (!told.empty()) text += QStringLiteral(" ") + QString::fromStdString(told) + QLatin1Char('.');
    for (const auto& n : session.notices()) text += " " + QString::fromStdString(n.text);
    setStatus(text);
}

void KeysPanel::setCapSelected() {
    if (!recordNamed()) return;
    const QString label = selectedLabel();
    if (label.isEmpty()) return setStatus(tr("Select a key to set its cap."));
    const auto cap = static_cast<std::int64_t>(std::llround(cap_->value() * 1e6));
    mg::ai::KeyRingChange change;
    change.apply = [&](mg::ai::KeyRingLedger& l) { return mg::ai::setCap(l, label.toStdString(), cap); };
    const auto saved = mg::ai::updateKeyRingLedger(ledgerPath_.toStdString(), change, windowWait());
    refresh();
    if (!saved.ok()) return setStatus(notDone(tr("The cap was not changed: %1"), saved.error()));
    setStatus(tr("Key %1 cap set to %2.").arg(label, usd(cap)));
}

}  // namespace mg::gui
