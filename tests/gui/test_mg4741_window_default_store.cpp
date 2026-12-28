// MG-4741: the studio window that names no credential store uses the platform's store. Here that is the Windows store over a
// counting stand-in that holds an invented key under the studio's own target. With MG_NO_LIVE_CALLS=1 the window opens
// as if no key were stored, "save" and "remove" are refused and say so, and nothing reaches the stand-in. The variable stays
// set for the whole program: the window never looks for a real model.
#include "mg_test_main.h"
#include <QLabel>
#include <QTemporaryDir>
#include <QtTest>

#include "../support/mg4741_counting_stores.h"
#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"
#include "panels.h"

using namespace mg;
using namespace mg::gui;

namespace {
const QString kKey = QStringLiteral("sk-ant-api03-FAKE-invented-0123456789abcdefghijklmnop");

MainWindow::Options opts(QTemporaryDir& d) {  // no credentialStore
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
QString keyStatus(MainWindow& w) {
    const auto* label = w.models()->findChild<QLabel*>("apiKeyStatus");
    return label ? label->text() : QString();
}
}  // namespace

class TestMg4741WindowDefaultStore : public QObject {
    Q_OBJECT
private slots:
    void init() {
        QCOMPARE(qgetenv("MG_NO_LIVE_CALLS"), QByteArray("1"));
        api_ = std::make_shared<mgtest::CountingWindowsApi>();
        api_->items[qt::kClaudeCredentialTarget] = kKey;
        qt::setPlatformCredentialStoreForTests([api = api_] { return std::make_shared<qt::WindowsCredentialStore>(api); });
    }
    void cleanup() { qt::setPlatformCredentialStoreForTests({}); }

    void theStudiosOwnKeyIsNeverTouched() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        QVERIFY(!w.models()->hasApiKey());
        QVERIFY(!w.models()->saveApiKey(kKey));
        QVERIFY2(keyStatus(w).contains("Key not saved") && keyStatus(w).contains("MG_NO_LIVE_CALLS=1"), qPrintable(keyStatus(w)));
        QVERIFY(!keyStatus(w).contains(kKey));
        w.models()->removeApiKey();
        QVERIFY2(keyStatus(w).contains("The key could not be removed") && keyStatus(w).contains("MG_NO_LIVE_CALLS=1"), qPrintable(keyStatus(w)));
        QCOMPARE(api_->calls(), 0);
        QCOMPARE(api_->items.size(), std::size_t(1));
    }

    // The same window with a test target does reach the stand-in, so the 0 above is not an unused store.
    void aTestTargetStillWorks() {
        QTemporaryDir d;
        auto o = opts(d);
        o.credentialTarget = "MidiGenesis/test/mg4741";
        MainWindow w(o);
        QVERIFY(!w.models()->hasApiKey());
        QVERIFY(w.models()->saveApiKey(kKey));
        QVERIFY(w.models()->hasApiKey());
        w.models()->removeApiKey();
        QVERIFY(!w.models()->hasApiKey());
        QVERIFY(api_->reads > 0 && api_->writes == 1 && api_->removes == 1);
        QCOMPARE(api_->items.size(), std::size_t(1));  // the studio's own entry is still there
    }

private:
    std::shared_ptr<mgtest::CountingWindowsApi> api_;
};

MG_QTEST_MAIN(test_mg4741_window_default_store, TestMg4741WindowDefaultStore)
#include "test_mg4741_window_default_store.moc"
