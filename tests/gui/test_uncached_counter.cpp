// MG-1330 (CAP-0044, AC-1 to AC-3): the provider window's uncached-equivalent counter, its allowance and its batch part.
// The provider is a loopback stand-in with planted usage; the batch part has no route and must never open a connection.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <map>

#include "../core_standalone/batch_send_cases.h"
#include "../support/mock_http_server.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/providersettings.h"
#include "provider_studio.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;
using Outcome = ProviderStudio::Outcome;

namespace {
class MemoryStore : public qt::CredentialStore {  // never the machine's credential store
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override { return items[t] = s, true; }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory"; }
};

const QByteArray kCachedUsage = R"("usage":{"input_tokens":100,"cache_creation_input_tokens":1000,"cache_read_input_tokens":2000,"output_tokens":50})";

QByteArray reply(const QByteArray& usage) {
    return R"({"id":"m","type":"message","role":"assistant","model":"test-model","content":[{"type":"text","text":"OK"}],"stop_reason":"end_turn")" +
           (usage.isEmpty() ? QByteArray() : "," + usage) + "}";
}

// A window with Claude pointed at the stand-in, prices 3 and 15 per million, cache prices 3.75 and 0.30.
struct Bench {
    QTemporaryDir dir;
    MockHttpServer server;
    std::unique_ptr<MainWindow> window;
    ProviderStudio* studio = nullptr;

    Bench() { open(); }
    void open() {
        window.reset();
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = std::make_shared<MemoryStore>();
        o.credentialTarget = "MidiGenesis/test-mg1330-memory";
        window = std::make_unique<MainWindow>(o);
        QVERIFY(window->document()->attachWorkspace(dir.filePath("song"), "Song").ok());  // MG-4707 ruling 369: a Claude request needs a song with a folder
        studio = window->providerStudio();
        studio->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    }
    void connectClaude() {
        auto* m = window->models();
        m->setProvider(qt::ProviderChoice::Claude);
        QVERIFY(m->setProviderModel("test-model"));
        m->setProviderEndpoint(QString("http://127.0.0.1:%1").arg(server.port()));
        m->setNetworkMode(qt::NetworkMode::LocalOnly);
        QVERIFY(m->saveApiKey("test-key-not-real-0000-uncached-counter"));
        QVERIFY(studio->setPrices("test-model", "3", "15", "USD"));
        QVERIFY(studio->setCachePrices("3.75", "0.30"));
    }
    QString offer() {
        studio->findChild<QPushButton*>("studioBatchOffer")->click();
        return studio->findChild<QLabel*>("studioBatchNote")->text();
    }
};
}  // namespace

class TestUncachedCounter : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    // US3 scenarios 1 to 3.
    void counter() {
        {
            Bench b;
            b.connectClaude();
            b.server.body = reply(kCachedUsage);
            QCOMPARE(b.studio->checkStatus(), Outcome::Done);
            const QString text = b.studio->costText();
            QVERIFY2(text.contains("Counted as if nothing were cached: 0.010050 USD"), qPrintable(text));
            QVERIFY2(text.contains("known cost 0.005400 USD"), qPrintable(text));  // what the cached request cost
        }
        {  // No reported usage: the worst case the budget charged. Both figures use the same prices, so they agree.
            Bench b;
            b.connectClaude();
            b.server.body = reply({});
            QCOMPARE(b.studio->checkStatus(), Outcome::Done);
            const QString text = b.studio->costText();
            const auto known = QRegularExpression("known cost ([0-9.]+)").match(text).captured(1);
            QVERIFY2(known.toDouble() > 0, qPrintable(text));
            QVERIFY2(text.contains("Counted as if nothing were cached: " + known), qPrintable(text));
        }
        {  // No price for the model: counted apart.
            Bench b;
            b.connectClaude();
            QVERIFY(b.studio->setPrices("another-model", "3", "15", "USD"));
            b.server.body = reply(kCachedUsage);
            QCOMPARE(b.studio->checkStatus(), Outcome::Done);
            const QString text = b.studio->costText();
            QVERIFY2(text.contains("(1 requests not counted: no price)"), qPrintable(text));
        }
    }

    // US3 scenarios 4 to 6.
    void allowance() {
        Bench b;
        b.connectClaude();
        QVERIFY(b.studio->setBudget(0, 0, 0.0103));
        b.window->models()->setBatchOptIn(true);
        b.studio->refresh();
        b.server.body = reply(kCachedUsage);
        QCOMPARE(b.studio->checkStatus(), Outcome::Done);
        const QString text = b.studio->costText();
        QVERIFY2(text.contains("Counted as if nothing were cached: 0.010050 USD of 0.0103 USD allowed"), qPrintable(text));
        // The cost itself (0.0054) leaves room; the counter does not.
        const QString refused = b.offer();
        QVERIFY2(refused.contains("counted as if nothing were cached, it could go past your cost limit of") && refused.contains("nothing was sent"), qPrintable(refused));
        QVERIFY(b.studio->setBudget(0, 0, 1.0));
        const QString fits = b.offer();
        QVERIFY2(fits.contains("1 request in one batch") && fits.contains("Counted as if nothing were cached: 0.000"), qPrintable(fits));

        // The same rule by its code, with a mock batch route.
        mg::test::batch::MockRoute route;
        ai::BudgetLedger ledger;
        auto now = mg::test::batch::ready();
        now.spent.knownCost = 0.1;
        now.uncached.amount = 0.9999;
        ai::BatchSender sender(route, [&](const std::string&) { return now; }, mg::test::batch::prices(), ai::PrivacyPolicy{},
                               [](const ai::BatchRecord&) { return okStatus(); }, ledger);
        QCOMPARE(sender.offer({mg::test::batch::item("a", "x")}).code, std::string(ai::kBatchOverAllowanceCode));
        now.uncached.amount = 0.5;
        const auto o = sender.offer({mg::test::batch::item("a", "x")});
        QVERIFY(o.allowed && o.checked.uncachedAdds.known && o.checked.uncachedAdds.amount > 0);
        QVERIFY(o.text().find("Counted as if nothing were cached") != std::string::npos);
        QCOMPARE(route.submissions, 0);
    }

    // US2 scenarios 12 and 13: the control is there, off, kept, and an offer sends nothing (the send is MG-3801).
    void batchOfferControl() {
        Bench b;
        auto* box = b.studio->findChild<QCheckBox*>("studioBatchOptIn");
        QVERIFY(box && !box->isChecked() && !box->accessibleName().isEmpty());
        QVERIFY(b.studio->findChild<QLabel*>("studioBatchNote")->text().contains("Nothing is sent"));
        QVERIFY(b.offer().contains("only for Claude"));
        b.connectClaude();
        QString said = b.offer();
        QVERIFY2(said.contains("opt-in") && said.contains("nothing was sent"), qPrintable(said));
        box->setChecked(true);
        said = b.offer();
        QVERIFY2(said.contains("consent") && said.contains("nothing was sent"), qPrintable(said));
        QCOMPARE(b.studio->consentPrompts(), 0);  // the offer asks nothing
        QCOMPARE(b.server.connections, 0);
        b.server.body = reply(kCachedUsage);
        QCOMPARE(b.studio->checkStatus(), Outcome::Done);  // the person consents here
        const int before = b.server.connections;
        said = b.offer();
        QVERIFY2(said.contains("1 request in one batch: at most") && said.contains("24 hours") && said.contains("Nothing is sent until"), qPrintable(said));
        QCOMPARE(b.server.connections, before);
        QCOMPARE(b.server.requests.size(), 1);
        b.open();  // restart
        QVERIFY(b.studio->findChild<QCheckBox*>("studioBatchOptIn")->isChecked());
    }

    // US1 scenario 8: the two cache prices are entered in the window, kept, and unknown when blank.
    void cachePrices() {
        Bench b;
        auto field = [&](const char* name) { return b.studio->findChild<QLineEdit*>(name); };
        QVERIFY(!b.studio->prefs().cacheWritePerMTok && !b.studio->prefs().cacheReadPerMTok);  // no built-in price
        field("studioPriceModel")->setText("test-model");
        field("studioInputPrice")->setText("3");
        field("studioOutputPrice")->setText("15");
        field("studioCacheWritePrice")->setText("3.75");
        field("studioCacheReadPrice")->setText("0.30");
        b.studio->findChild<QPushButton*>("studioApplyPrices")->click();
        QCOMPARE(b.studio->prefs().cacheWritePerMTok.value_or(-1), 3.75);
        QVERIFY(!b.studio->setCachePrices("-1", "0.30"));
        b.open();
        QCOMPARE(b.studio->prefs().cacheWritePerMTok.value_or(-1), 3.75);
        QCOMPARE(b.studio->prefs().cacheReadPerMTok.value_or(-1), 0.30);
        // Caching on, a cost limit and a blank cache price: refused before anything is sent.
        b.connectClaude();
        b.window->models()->setCachePrompts(true);
        QVERIFY(b.studio->setBudget(0, 0, 1.0));
        QVERIFY(b.studio->setCachePrices("", ""));
        QCOMPARE(b.studio->checkStatus(), Outcome::Failed);
        QCOMPARE(b.server.requests.size(), 0);
        QVERIFY(b.studio->setCachePrices("3.75", "0.30"));
        b.server.body = reply(kCachedUsage);
        QCOMPARE(b.studio->checkStatus(), Outcome::Done);
        QVERIFY(b.server.lastRequest.contains("cache_control"));
        b.window->models()->setCachePrompts(false);
        QCOMPARE(b.studio->checkStatus(), Outcome::Done);
        QVERIFY(!b.server.lastRequest.contains("cache_control"));
    }
};

MG_QTEST_MAIN(test_uncached_counter, TestUncachedCounter)
#include "test_uncached_counter.moc"
