// MG-872 gui.r6_keys_panel: the keys panel offscreen over a scratch ledger with a scripted MG-871 rollover, a fake
// in-memory vault and a fake clipboard (the person's clipboard and credentials are never touched). Checks rows,
// amounts, the active key marked by text, the rollover log, keyboard shortcuts and accessible names of every action,
// and that adding from the clipboard never shows the clipboard text.
//   test_r6_keys_panel <scratch dir>
#include "mg_test_main.h"

#include <QAbstractButton>
#include <QApplication>
#include <QDir>
#include <QLabel>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QFile>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QScopeGuard>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <thread>

#include "../../../support/key_ring_writer.h"
#include "keys_panel.h"
#include "midigenesis/ai/key_ring.h"

namespace ai = mg::ai;

namespace {
QString g_dir;

class FakeVault : public ai::KeyVault {
public:
    mg::Status put(const std::string& label, const std::string& secret) override {
        auto v = ai::validateKeySecret(secret);
        if (!v.ok()) return v.error();
        keys[label] = v.value();
        return mg::okStatus();
    }
    mg::Result<bool> remove(const std::string& label) override { return keys.erase(label) > 0; }
    bool has(const std::string& label) const override { return keys.count(label) > 0; }
    std::optional<bool> holdsMarked(const std::string& label, const std::string& mark) const override {
        const auto it = keys.find(label);
        return it == keys.end() ? std::nullopt : std::optional<bool>(ai::keyHasMark(it->second, mark));
    }
    std::map<std::string, std::string> keys;
};

int rowOf(QTableWidget* t, const QString& label) {
    for (int r = 0; r < t->rowCount(); ++r)
        if (t->item(r, 0)->text() == label) return r;
    return -1;
}

QString allText(QWidget* root) {
    QString s;
    for (auto* w : root->findChildren<QWidget*>()) {
        if (auto* l = qobject_cast<QLabel*>(w)) s += l->text() + "\n";
        if (auto* e = qobject_cast<QLineEdit*>(w)) s += e->text() + "\n";
        if (auto* lw = qobject_cast<QListWidget*>(w))
            for (int i = 0; i < lw->count(); ++i) s += lw->item(i)->text() + "\n";
        if (auto* t = qobject_cast<QTableWidget*>(w))
            for (int r = 0; r < t->rowCount(); ++r)
                for (int c = 0; c < t->columnCount(); ++c)
                    if (t->item(r, c)) s += t->item(r, c)->text() + "\n";
    }
    return s;
}
}  // namespace

class TestKeysPanel : public QObject {
    Q_OBJECT
private slots:
    void withoutARecordNothingIsTouched();
    void rolloverAmountsAndKeyboard();
    void whileAnotherProgramHoldsTheFile();
    void deleteAsksAndEnterKeepsTheKey();
    void anotherProgramChangesTheRing();
};

// MG-4741: a test run has no default key-ring record, so the window gets an empty path. Each action says so before it reads the
// clipboard, stores a key or writes a file. The working folder is a planted one: an unnamed record would be written there.
void TestKeysPanel::withoutARecordNothingIsTouched() {
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const QString before = QDir::currentPath();
    const auto back = qScopeGuard([&] { QDir::setCurrent(before); });
    QVERIFY(QDir::setCurrent(folder.path()));
    auto vault = std::make_shared<FakeVault>();
    int clipboardReads = 0;
    using Panel = mg::gui::KeysPanel;
    for (const auto action : {&Panel::addFromClipboard, &Panel::removeSelected, &Panel::setCapSelected}) {
        Panel panel(vault, QString(), [&] {
            ++clipboardReads;
            return QString("sk-ant-api03-FAKE-pretend-key-k1-000000");
        });
        panel.findChild<QLineEdit*>("keysLabel")->setText("k1");
        (panel.*action)();
        QVERIFY2(panel.statusText().contains("no key-ring record") && panel.statusText().contains("nothing was changed"),
                 qPrintable(panel.statusText()));
    }
    QCOMPARE(clipboardReads, 0);
    QVERIFY(vault->keys.empty());
    QVERIFY(QDir(folder.path()).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot).isEmpty());
}

// MG-5239 (FR-006, FR-008, FR-010, FR-011): each action changes the file as it is now, not as the panel last showed it. While another
// program holds the file, an action changes nothing, leaves no secret behind and says so; the list can still be shown.
void TestKeysPanel::whileAnotherProgramHoldsTheFile() {
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const std::string ledger = folder.filePath("ring.json").toStdString();
    auto vault = std::make_shared<FakeVault>();
    ai::KeyRingLedger l;
    for (const char* label : {"k1", "k2"}) {
        QVERIFY(vault->put(label, std::string("sk-ant-FAKE-panel-000000000000000-") + label).ok());
        QVERIFY(ai::addKey(l, label).ok());
    }
    QVERIFY(ai::saveKeyRingLedger(ledger, l).ok());
    mg::gui::KeysPanel panel(vault, QString::fromStdString(ledger), [] { return QString("sk-ant-FAKE-clipboard-secret-0123456789"); });
    panel.setConfirm([](const QString&) { return true; });
    auto* t = panel.table();
    const auto bytes = [&] {
        QFile f(QString::fromStdString(ledger));
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    };
    {
        const auto held = ai::holdKeyRing(ledger);
        QVERIFY(held.ok());
        const QByteArray before = bytes();
        QElapsedTimer shown;
        shown.start();
        panel.refresh();
        QVERIFY(shown.elapsed() < 1500);
        QCOMPARE(t->rowCount(), 2);
        panel.findChild<QLineEdit*>("keysLabel")->setText("k3");
        for (const auto action : {&mg::gui::KeysPanel::addFromClipboard, &mg::gui::KeysPanel::removeSelected, &mg::gui::KeysPanel::setCapSelected}) {
            t->selectRow(rowOf(t, "k2"));
            (panel.*action)();
            QCOMPARE(panel.statusText(), QString("another program is using the key list; nothing was changed. Try again"));
            QCOMPARE(bytes(), before);
            QCOMPARE(vault->keys.size(), std::size_t{2});
        }
    }
    // Another program books an amount and adds a key while the panel shows the old list.
    QVERIFY(ai::addKey(l, "k4").ok());
    l.find("k1")->spentMicros = 777;
    QVERIFY(ai::saveKeyRingLedger(ledger, l).ok());
    t->selectRow(rowOf(t, "k2"));
    panel.findChild<QDoubleSpinBox*>("keysCap")->setValue(10.0);
    panel.setCapSelected();
    t->selectRow(rowOf(t, "k2"));
    panel.removeSelected();
    panel.addFromClipboard();
    const auto after = ai::loadKeyRingLedger(ledger);
    QVERIFY(after.ok());
    QCOMPARE(after.value().keys.size(), std::size_t{4});
    QCOMPARE(after.value().find("k1")->spentMicros, std::int64_t{777});
    QVERIFY(after.value().find("k2")->removed && after.value().find("k2")->capMicros == 10'000'000);
    QVERIFY(after.value().find("k3") != nullptr && vault->has("k3") && !vault->has("k2"));
}

void TestKeysPanel::rolloverAmountsAndKeyboard() {
    std::error_code ec;
    std::filesystem::remove_all(g_dir.toStdString(), ec);
    std::filesystem::create_directories(g_dir.toStdString(), ec);
    const std::string ledger = (g_dir + "/keyring-ledger.json").toStdString();
    auto vault = std::make_shared<FakeVault>();
    QVERIFY(vault->put("k1", "sk-ant-FAKE-panel-0000000000000001").ok());
    QVERIFY(vault->put("k2", "sk-ant-FAKE-panel-0000000000000002").ok());
    {
        ai::KeyRingLedger l;
        QVERIFY(ai::addKey(l, "k1", 2'000).ok());
        QVERIFY(ai::addKey(l, "k2").ok());
        for (auto& k : l.keys) k.terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-01T00:00:00.000Z"};  // MG-3528
        ai::KeyRingSession s(l, [&](const ai::KeyRingLedger& x) { return ai::saveKeyRingLedger(ledger, x); }, {}, {},
                             [] { return std::string("2026-12-06T10:00:00.000Z"); });
        s.setCredentialCheck([&](const std::string& lb) { return vault->has(lb); });
        auto p = s.preflight(1'500);
        QVERIFY(p.ok());
        QVERIFY(s.settle("k1", 1'500, 1'500, false, false).ok());
        QVERIFY(s.preflight(1'500).ok());  // k1 cannot cover it: rollover k1 -> k2 (key_cap_reached)
        QCOMPARE(s.activeLabel(), std::string("k2"));
    }
    QString clip = "sk-ant-FAKE-clipboard-secret-0123456789";
    mg::gui::KeysPanel panel(vault, QString::fromStdString(ledger), [&] { return clip; });
    panel.resize(700, 500);
    panel.show();

    auto* t = panel.table();
    QCOMPARE(t->rowCount(), 2);
    const int r1 = rowOf(t, "k1"), r2 = rowOf(t, "k2");
    QVERIFY(r1 >= 0 && r2 >= 0);
    QCOMPARE(t->item(r2, 1)->text(), QString("active"));
    QVERIFY(t->item(r1, 1)->text().isEmpty());
    QCOMPARE(t->item(r1, 2)->text(), QString("0.001500 USD"));
    QCOMPARE(t->item(r1, 4)->text(), QString("0.002000 USD"));
    QCOMPARE(t->item(r2, 4)->text(), QString("200.000000 USD"));
    QVERIFY(t->item(r2, 0)->data(Qt::AccessibleTextRole).toString().contains("active"));
    QVERIFY(panel.findChild<QLabel*>("keysCombined")->text().contains("1000.000000 USD"));  // chore C32: owner 2026-12-07
    QVERIFY(panel.findChild<QLabel*>("keysCombined")->text().contains("2026-12-12 23:59 EST"));
    QCOMPARE(panel.rolloverLog()->count(), 1);
    QVERIFY(panel.rolloverLog()->item(0)->text().contains("k1") && panel.rolloverLog()->item(0)->text().contains("k2"));
    QVERIFY(panel.rolloverLog()->item(0)->text().contains("2026-12-06T10:00:00.000Z"));

    // Every action: a shortcut and an accessible name.
    const std::map<QString, QKeySequence> shortcuts{{"keysRefresh", QKeySequence(Qt::Key_F5)},
                                                    {"keysAdd", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V)},
                                                    {"keysRemove", QKeySequence(Qt::Key_Delete)},
                                                    {"keysSetCap", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C)}};
    for (const auto& [name, seq] : shortcuts) {
        auto* b = panel.findChild<QPushButton*>(name);
        QVERIFY2(b, qPrintable(name));
        QCOMPARE(b->shortcut(), seq);
        QVERIFY(!b->accessibleName().isEmpty());
    }
    for (auto* w : panel.findChildren<QWidget*>())
        if (w->focusPolicy() != Qt::NoFocus && !w->objectName().isEmpty() && w->objectName().startsWith("keys"))
            QVERIFY2(!w->accessibleName().isEmpty(), qPrintable(w->objectName()));

    // Add from the clipboard (keyboard path): the clipboard text is stored, never shown.
    panel.findChild<QLineEdit*>("keysLabel")->setText("k3");
    panel.findChild<QDoubleSpinBox*>("keysCap")->setValue(25.0);
    panel.activateWindow();
    panel.findChild<QPushButton*>("keysAdd")->animateClick();
    QTRY_VERIFY(vault->has("k3"));
    QCOMPARE(QString::fromStdString(vault->keys["k3"]), clip);
    QVERIFY(!allText(&panel).contains("clipboard-secret"));
    QVERIFY(!panel.statusText().contains("sk-ant"));
    QCOMPARE(t->item(rowOf(t, "k3"), 4)->text(), QString("25.000000 USD"));

    // Set cap on the selected key, then remove it.
    t->selectRow(rowOf(t, "k3"));
    panel.findChild<QDoubleSpinBox*>("keysCap")->setValue(10.0);
    panel.setCapSelected();
    QCOMPARE(t->item(rowOf(t, "k3"), 4)->text(), QString("10.000000 USD"));
    t->selectRow(rowOf(t, "k3"));
    panel.setConfirm([](const QString&) { return true; });  // MG-4864: the question itself is in test_safe_questions
    panel.removeSelected();
    QVERIFY(!vault->has("k3"));
    QVERIFY(t->item(rowOf(t, "k3"), 5)->text().contains("removed"));

    // A malformed clipboard is refused without echoing it.
    clip = "not a key";
    panel.findChild<QLineEdit*>("keysLabel")->setText("k4");
    panel.addFromClipboard();
    QVERIFY(!vault->has("k4"));
    QVERIFY(!panel.statusText().contains("not a key"));
}

// MG-4683: Delete never removes a key at once. The window's own question names the label, and Enter keeps the key.
void TestKeysPanel::deleteAsksAndEnterKeepsTheKey() {
    const std::string record = (g_dir + "/asks/ring.json").toStdString();
    std::error_code ec;
    std::filesystem::remove_all((g_dir + "/asks").toStdString(), ec);
    auto vault = std::make_shared<mgtest::MemoryVault>();
    for (const char* label : {"k1", "k2"}) QVERIFY(ai::addKeyToRing(record, *vault, label, std::string("sk-ant-api03-FAKE-pretend-key-") + label + "-000000").ok());
    mg::gui::KeysPanel panel(vault, QString::fromStdString(record), [] { return QString(); });
    panel.show();
    panel.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&panel));
    enum Way { Enter, Esc, Close, Yes } way = Enter;
    int asked = 0;
    bool keepIsDefault = false;
    QString question;
    QTimer answer;
    connect(&answer, &QTimer::timeout, &panel, [&] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!box || !box->isVisible()) return;
        answer.stop();  // once for each question: on macOS Escape animates the button (100 ms), and each new Escape starts that again
        ++asked;
        question = box->text();
        keepIsDefault = box->defaultButton() && box->defaultButton()->text() == "Keep the key";
        if (way == Yes) {
            for (auto* b : box->buttons())
                if (b->text() == "Remove the key") b->click();
        }
        else if (way == Close) box->close();
        else QTest::keyClick(box, way == Esc ? Qt::Key_Escape : Qt::Key_Enter);
    });
    const auto pressDelete = [&] {
        answer.start(20);
        panel.activateWindow();  // the question took the focus
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        panel.table()->selectRow(rowOf(panel.table(), "k1"));
        QTest::keyClick(&panel, Qt::Key_Delete);
    };
    int before = 0;
    for (const Way no : {Enter, Esc, Close}) {
        way = no;
        panel.setCapSelected();  // another status text, so that the next one is new
        QVERIFY(panel.statusText() != "Key k1 was not removed.");
        pressDelete();
        QTRY_COMPARE(panel.statusText(), QString("Key k1 was not removed."));
        QVERIFY2(asked == ++before && keepIsDefault && question.contains("k1") && question.contains("can't be brought back"), qPrintable(question));
        QVERIFY(vault->has("k1") && !ai::loadKeyRingLedger(record).value().find("k1")->removed);
    }
    // Yes removes this key and no other.
    way = Yes;
    pressDelete();
    QTRY_VERIFY(!vault->has("k1"));
    QVERIFY(asked == 4 && ai::loadKeyRingLedger(record).value().find("k1")->removed && vault->has("k2"));
}

// MG-4756: the panel is open while another program changes the ring. Both changes stay and the table shows what is on disk.
void TestKeysPanel::anotherProgramChangesTheRing() {
    const std::string record = (g_dir + "/shared/ring.json").toStdString();
    std::error_code ec;
    std::filesystem::remove_all((g_dir + "/shared").toStdString(), ec);
    auto vault = std::make_shared<mgtest::MemoryVault>();
    for (const char* label : {"k1", "k2"}) QVERIFY(ai::addKeyToRing(record, *vault, label, std::string("sk-ant-api03-FAKE-pretend-key-") + label + "-000000").ok());
    const auto capTo = [](std::string label, std::int64_t cap) {
        ai::KeyRingChange c;
        c.apply = [=](ai::KeyRingLedger& l) { return ai::setCap(l, label, cap); };
        return c;
    };
    const auto now = [&] { return ai::loadKeyRingLedger(record).value(); };
    std::function<void()> meanwhile;
    mg::gui::KeysPanel panel(vault, QString::fromStdString(record), [&] {
        if (meanwhile) meanwhile();
        return QString("sk-ant-api03-FAKE-pretend-key-k9-000000");
    });
    panel.setConfirm([](const QString&) { return true; });
    auto* t = panel.table();
    auto* cap = panel.findChild<QDoubleSpinBox*>("keysCap");
    auto* label = panel.findChild<QLineEdit*>("keysLabel");

    // Add: another program saves between the panel's first look and its change, then while it changes.
    meanwhile = [&] { QVERIFY(ai::updateKeyRingLedger(record, capTo("k1", 50'000'000)).ok()); };
    label->setText("k3");
    panel.addFromClipboard();
    meanwhile = nullptr;
    QCOMPARE(now().find("k1")->capMicros, std::int64_t{50'000'000});
    QCOMPARE(t->item(rowOf(t, "k1"), 4)->text(), QString("50.000000 USD"));
    QVERIFY(rowOf(t, "k3") >= 0 && vault->has("k3"));
    label->setText("k4");
    QVERIFY(mgtest::whileAnotherProgramChanges(record, capTo("k1", 40'000'000), [&] { panel.addFromClipboard(); }));
    QVERIFY(now().find("k4") && now().find("k1")->capMicros == 40'000'000);
    QVERIFY(rowOf(t, "k4") >= 0);
    QCOMPARE(t->item(rowOf(t, "k1"), 4)->text(), QString("40.000000 USD"));

    // Set the cap and remove, each while another program changes k1.
    t->selectRow(rowOf(t, "k2"));
    cap->setValue(12.0);
    QVERIFY(mgtest::whileAnotherProgramChanges(record, capTo("k1", 30'000'000), [&] { panel.setCapSelected(); }));
    QVERIFY(now().find("k2")->capMicros == 12'000'000 && now().find("k1")->capMicros == 30'000'000);
    QCOMPARE(t->item(rowOf(t, "k1"), 4)->text(), QString("30.000000 USD"));
    t->selectRow(rowOf(t, "k4"));
    QVERIFY(mgtest::whileAnotherProgramChanges(record, capTo("k1", 20'000'000), [&] { panel.removeSelected(); }));
    QVERIFY(now().find("k4")->removed && !vault->has("k4") && now().find("k1")->capMicros == 20'000'000);
    QVERIFY(t->item(rowOf(t, "k4"), 5)->text().contains("removed"));
    QCOMPARE(t->item(rowOf(t, "k1"), 4)->text(), QString("20.000000 USD"));

    // The table still offers a key that another program removed: refused with the reason, and the table is fresh.
    t->selectRow(rowOf(t, "k2"));
    {
        ai::KeyRingSession other(now(), ai::keyRingStore(record));
        QVERIFY(other.removeKey("k2", *vault).ok());
    }
    QVERIFY(!t->item(rowOf(t, "k2"), 5)->text().contains("removed"));
    panel.setCapSelected();
    QVERIFY2(panel.statusText().startsWith("The cap was not changed: "), qPrintable(panel.statusText()));
    QVERIFY(t->item(rowOf(t, "k2"), 5)->text().contains("removed"));

    // A label that was taken while the clipboard was read: the first one keeps its credential.
    meanwhile = [&] { QVERIFY(ai::addKeyToRing(record, *vault, "k5", "sk-ant-api03-FAKE-pretend-key-k5-000000").ok()); };
    label->setText("k5");
    panel.addFromClipboard();
    QVERIFY2(panel.statusText().startsWith("The key was not added: "), qPrintable(panel.statusText()));
    QCOMPARE(vault->text("k5"), std::string("sk-ant-api03-FAKE-pretend-key-k5-000000"));
    QVERIFY(rowOf(t, "k5") >= 0);
    // Taken before the click: refused at the first look, and the table is fresh too.
    meanwhile = nullptr;
    QVERIFY(ai::addKeyToRing(record, *vault, "k6", "sk-ant-api03-FAKE-pretend-key-k6-000000").ok());
    QVERIFY(rowOf(t, "k6") < 0);
    label->setText("k6");
    panel.addFromClipboard();
    QVERIFY(rowOf(t, "k6") >= 0);
    QVERIFY(vault->labels() == mgtest::liveLabels(record));

    // MG-4683: a key is stored under a label this ring does not know. Another key is refused; the same key is used.
    vault->place("k7", "sk-ant-api03-FAKE-pretend-key-k7-000000");
    label->setText("k7");
    panel.addFromClipboard();
    QVERIFY2(panel.statusText().contains("another key is already stored under \"k7\""), qPrintable(panel.statusText()));
    QVERIFY(vault->text("k7") == "sk-ant-api03-FAKE-pretend-key-k7-000000" && !now().find("k7"));
    vault->place("k7", "sk-ant-api03-FAKE-pretend-key-k9-000000");
    panel.addFromClipboard();
    QVERIFY2(now().find("k7") && panel.statusText().contains("was already stored under"), qPrintable(panel.statusText()));
    // Something is still stored under a removed entry, a damaged value included.
    QVERIFY(now().find("k2")->removed);
    vault->place("k2", "damaged");
    panel.refresh();
    QCOMPARE(t->item(rowOf(t, "k2"), 5)->text(), QString("removed, key still stored"));
    // The key under k7 is replaced by another ring's: the table says so, and removing the entry keeps that key.
    vault->place("k7", "sk-ant-api03-FAKE-pretend-key-k7-000000");
    panel.refresh();
    QVERIFY(t->item(rowOf(t, "k7"), 5)->text().contains("another program's key is stored under this label"));
    t->selectRow(rowOf(t, "k7"));
    panel.removeSelected();
    QVERIFY2(panel.statusText().contains("was kept"), qPrintable(panel.statusText()));
    QVERIFY(vault->text("k7") == "sk-ant-api03-FAKE-pretend-key-k7-000000" && now().find("k7")->removed);
    // An entry from an older version: the panel says that the key is deleted for every ring, and keeping it changes nothing.
    {
        auto l = now();
        l.find("k3")->mark.clear();
        QVERIFY(ai::saveKeyRingLedger(record, l).ok());
    }
    QString question;
    bool yes = false;
    panel.setConfirm([&](const QString& q) { question = q; return yes; });
    panel.refresh();
    t->selectRow(rowOf(t, "k3"));
    panel.removeSelected();
    QVERIFY2(question.contains("also for any other key ring that uses it") && question.contains("k3"), qPrintable(question));
    QVERIFY(vault->has("k3") && !now().find("k3")->removed && panel.statusText() == "Key k3 was not removed.");
    yes = true;
    t->selectRow(rowOf(t, "k3"));
    panel.removeSelected();
    QVERIFY(!vault->has("k3") && now().find("k3")->removed);
    // Only the short question is asked while "K8A" shares the key of "k8a". Another program removes "K8A" while the panel waits for the lock:
    // the panel asks again then, with the ring unlocked, and keeping the key changes nothing.
    label->setText("k8a");
    panel.addFromClipboard();
    {
        auto l = now();
        QVERIFY(l.find("k8a"));
        l.find("k8a")->mark.clear();
        ai::RingKey twin;
        twin.label = "K8A";
        l.keys.push_back(twin);
        QVERIFY(ai::saveKeyRingLedger(record, l).ok());
    }
    QVERIFY(ai::removalQuestion(now(), "k8a").empty());
    question.clear();
    bool unlocked = false;
    panel.setConfirm([&](const QString& q) {
        if (!q.contains("comes from an older version")) return true;  // the question that every removal asks
        question = q;
        std::thread([&] { unlocked = ai::updateKeyRingLedger(record, capTo("k1", 21'000'000)).ok(); }).join();
        return false;
    });
    panel.refresh();
    t->selectRow(rowOf(t, "k8a"));
    ai::KeyRingChange twinGone;
    twinGone.apply = [](ai::KeyRingLedger& l) {
        l.find("K8A")->removed = true;
        return mg::okStatus();
    };
    QVERIFY(mgtest::whileAnotherProgramChanges(record, twinGone, [&] { panel.removeSelected(); }));
    QVERIFY2(question.contains("also for any other key ring that uses it") && unlocked, qPrintable(question));
    QVERIFY(vault->has("k8a") && !now().find("k8a")->removed && panel.statusText() == "Key k8a was not removed.");
    // The disk does not confirm the record: the panel still says that the key is deleted, and does not say "not removed".
    label->setText("k8");
    panel.addFromClipboard();
    QVERIFY(vault->has("k8") && rowOf(t, "k8") >= 0);
    ai::KeyRingUpdateOptions unconfirmed;
    unconfirmed.save.failAt = mg::platform::SaveStep::FolderFlush;
    panel.setRemovalSave(unconfirmed);
    t->selectRow(rowOf(t, "k8"));
    panel.removeSelected();
    panel.setRemovalSave({});
    QVERIFY(!vault->has("k8") && now().find("k8")->removed);
    QVERIFY2(panel.statusText().contains("is deleted for every ring on this computer") && !panel.statusText().contains("was not removed"), qPrintable(panel.statusText()));
    // The store cannot say: the table does not pretend that the key is missing.
    vault->silent = true;
    panel.refresh();
    QVERIFY(t->item(rowOf(t, "k1"), 5)->text().contains("could not say") && !t->item(rowOf(t, "k1"), 5)->text().contains("missing"));
    vault->silent = false;
}

MG_TEST_MAIN_ARGS(test_r6_keys_panel, int argc, char** argv) {
    QApplication app(argc, argv);
    g_dir = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QDir::tempPath() + "/mg872-panel";
    TestKeysPanel t;
    char* qargv[] = {argv[0]};
    return QTest::qExec(&t, 1, qargv);
}
#include "test_keys_panel.moc"
