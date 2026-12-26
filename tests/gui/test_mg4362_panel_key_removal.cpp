// MG-4362 US3: "Remove key" in the Models panel says why when the key could not be deleted, instead of nothing. Offscreen, with
// an invented key in a store of this test; no key store of the computer is used.
#include "mg_test_main.h"
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <map>
#include <memory>

#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"
#include "panels.h"

using namespace mg;
using namespace mg::gui;

namespace {
const QString kKey = QStringLiteral("sk-ant-api03-FAKEFAKEFAKE-panelremovalaaaaaaaaa-PR62");
const QString kTarget = QStringLiteral("MidiGenesis/test/mg4362");

class FaultyStore : public qt::CredentialStore {
public:
    enum class Fault { None, RefusesDelete, OnlyClaimsDelete };
    Fault fault = Fault::None;
    bool readable = true;
    std::map<QString, QString> items;

    std::optional<QString> read(const QString& t) const override {
        const auto it = items.find(t);
        return readable && it != items.end() ? std::optional<QString>(it->second) : std::nullopt;
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override {
        if (fault == Fault::RefusesDelete) return Result<bool>::fail("cred.delete_failed", "the test store is locked (error 5)");
        if (fault == Fault::OnlyClaimsDelete) return true;
        return items.erase(t) > 0;
    }
    QString backendName() const override { return "the test store"; }
};

struct Panel {
    QTemporaryDir d;
    std::shared_ptr<FaultyStore> store = std::make_shared<FaultyStore>();
    std::unique_ptr<MainWindow> w;
    Panel() {
        store->items[kTarget] = kKey;
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = store;
        o.credentialTarget = kTarget;
        w = std::make_unique<MainWindow>(o);
    }
    QPushButton* removeButton() const { return w->models()->findChild<QPushButton*>("removeApiKey"); }
    QString status() const { return w->models()->findChild<QLabel*>("apiKeyStatus")->text(); }
};
}  // namespace

class TestMg4362PanelKeyRemoval : public QObject {
    Q_OBJECT
private slots:
    void failedDeleteSaysWhy();
    void unreadableStoreSaysWhy();
    void claimedDeleteIsNotBelieved();
    void aDeletedKeyAsBefore();
    void enterAndEscapeDeleteNothing();
};

// Planted fault: 4362-panel-drops-the-result.
void TestMg4362PanelKeyRemoval::failedDeleteSaysWhy() {
    Panel p;
    p.store->fault = FaultyStore::Fault::RefusesDelete;
    p.removeButton()->click();
    QCOMPARE(p.status(), QString("The key could not be removed: the test store is locked (error 5). It is still stored in the test store."));
    QVERIFY(p.w->models()->hasApiKey());
}

// The store neither shows the key nor deletes it: the panel doesn't say that no key is stored. Planted fault: 4362-panel-drops-the-result.
void TestMg4362PanelKeyRemoval::unreadableStoreSaysWhy() {
    Panel p;
    p.store->fault = FaultyStore::Fault::RefusesDelete;
    p.store->readable = false;
    p.removeButton()->click();
    QCOMPARE(p.status(), QString("The key could not be removed: the test store is locked (error 5)."));
}

// Planted fault: 4362-panel-believes-the-claim.
void TestMg4362PanelKeyRemoval::claimedDeleteIsNotBelieved() {
    Panel p;
    p.store->fault = FaultyStore::Fault::OnlyClaimsDelete;
    p.removeButton()->click();
    QVERIFY2(p.status().startsWith("The key could not be removed: the stored key is still present"), qPrintable(p.status()));
    QVERIFY(!p.status().contains(kKey));
}

void TestMg4362PanelKeyRemoval::aDeletedKeyAsBefore() {
    Panel p;
    p.removeButton()->click();
    QVERIFY(p.store->items.empty());
    QCOMPARE(p.status(), QString("No API key stored"));
    p.removeButton()->click();  // nothing is stored any more
    QCOMPARE(p.status(), QString("No API key stored"));
}

void TestMg4362PanelKeyRemoval::enterAndEscapeDeleteNothing() {
    Panel p;
    auto* field = p.w->models()->findChild<QLineEdit*>("apiKeyField");
    QVERIFY(field);
    for (QWidget* target : {static_cast<QWidget*>(field), static_cast<QWidget*>(p.removeButton())})
        for (const auto key : {Qt::Key_Return, Qt::Key_Enter, Qt::Key_Escape}) QTest::keyClick(target, key);
    QCOMPARE(int(p.store->items.size()), 1);
}

MG_QTEST_MAIN(test_mg4362_panel_key_removal, TestMg4362PanelKeyRemoval)
#include "test_mg4362_panel_key_removal.moc"
