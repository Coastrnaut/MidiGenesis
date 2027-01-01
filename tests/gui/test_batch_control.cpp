// MG-3801 (CAP-0044, AC-5): the batch part of the provider window against a stand-in server on 127.0.0.1. The key is planted
// and kept in memory; nothing here reaches a provider.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>
#include <map>

#include "../support/mock_http_server.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/providersettings.h"
#include "provider_studio.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;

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

const QByteArray kReply =
    R"({"id":"m","type":"message","role":"assistant","model":"test-model","content":[{"type":"text","text":"OK"}],"stop_reason":"end_turn","usage":{"input_tokens":1000,"output_tokens":100}})";
const QByteArray kAccepted = R"({"id":"msgbatch_W1","type":"message_batch","processing_status":"in_progress","results_url":null})";

struct Bench {
    QTemporaryDir dir;
    MockHttpServer server;
    std::unique_ptr<MainWindow> window;
    ProviderStudio* studio = nullptr;
    std::vector<ai::BatchRecord> saved;
    bool attached = false;

    explicit Bench(bool withFolder = true) {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = std::make_shared<MemoryStore>();
        o.credentialTarget = "MidiGenesis/test-mg3801-memory";
        window = std::make_unique<MainWindow>(o);
        attached = withFolder && window->document()->attachWorkspace(dir.filePath("song"), "Song").ok();  // MG-4707 ruling 369: a Claude request needs a song with a folder
        studio = window->providerStudio();
        studio->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        studio->setBatchSave([this](const ai::BatchRecord& r) {
            saved.push_back(r);
            return okStatus();
        });
    }
    QString address() const { return QString("http://127.0.0.1:%1").arg(server.port()); }
    // Claude at the stand-in, priced, opted in, with consent from one status check (1000 + 100 tokens, 0.0045 USD).
    void ready() {
        QVERIFY(attached);
        auto* m = window->models();
        m->setProvider(qt::ProviderChoice::Claude);
        QVERIFY(m->setProviderModel("test-model"));
        m->setProviderEndpoint(address());
        m->setNetworkMode(qt::NetworkMode::LocalOnly);
        QVERIFY(m->saveApiKey("test-key-not-real-0000-batch-control"));
        QVERIFY(studio->setPrices("test-model", "3", "15", "USD"));
        server.body = kReply;
        QCOMPARE(studio->checkStatus(), ProviderStudio::Outcome::Done);
        m->setBatchOptIn(true);
        studio->refresh();
        server.requests.clear();
        server.connections = 0;
        server.body = kAccepted;
    }
    QPushButton* button(const char* name) { return studio->findChild<QPushButton*>(name); }
    bool canSend() { return button("studioBatchSend")->isEnabled(); }
    QString note() { return studio->findChild<QLabel*>("studioBatchNote")->text(); }
    QString press(const char* name) {
        button(name)->click();
        return note();
    }
    QByteArray ended() const {
        return R"({"id":"msgbatch_W1","type":"message_batch","processing_status":"ended","results_url":")" + address().toUtf8() +
               R"(/v1/messages/batches/msgbatch_W1/results"})";
    }
};
}  // namespace

class TestBatchControl : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    // MG-1291: the grant is recorded, but the last request went to another recipient: the batch shows the new one first.
    void aBatchAfterASwitchShowsTheRecipientFirst() {
        Bench b;
        b.ready();
        QVERIFY(b.studio->setBudget(3, 0, 1.0));
        qt::ConsentRequest elsewhere;
        elsewhere.providerName = "local";
        elsewhere.destination = "http://127.0.0.1:1";
        elsewhere.model = "other-model";
        b.window->consentStore().noteRecipient(elsewhere);
        QStringList shown;
        qt::ConsentScope answer = qt::ConsentScope::None;
        b.studio->setConsentPrompter([&](const qt::ConsentRequest& r) {
            shown = r.outboundFields;
            return answer;
        });
        (void)b.press("studioBatchOffer");
        QVERIFY(b.canSend());
        const QString refused = b.press("studioBatchSend");
        QVERIFY2(refused.contains("Nothing was sent") && refused.contains("test-model"), qPrintable(refused));
        QVERIFY2(shown.join('\n').contains("another AI") && shown.join('\n').contains("test-model"), qPrintable(shown.join('\n')));
        QCOMPARE(b.server.connections, 0);
        answer = qt::ConsentScope::Session;
        (void)b.press("studioBatchOffer");
        const QString sent = b.press("studioBatchSend");
        QVERIFY2(sent.contains("Sent once"), qPrintable(sent));
        QCOMPARE(b.server.requests.size(), 1);
    }

    // Scenarios 1 to 3 and 5.
    void acceptedOfferIsSentOnce() {
        Bench b;
        const auto saysUnavailable = [&b] { return b.note().contains("not available") || b.note().contains("cannot send"); };
        QVERIFY(!saysUnavailable());
        QVERIFY(!b.canSend() && !b.button("studioBatchCollect")->isEnabled());
        QVERIFY(b.press("studioBatchOffer").contains("only for Claude"));
        QVERIFY(!b.canSend());
        b.ready();
        // No offer on screen: neither the button nor the action sends.
        QVERIFY(!b.canSend());
        QVERIFY(b.studio->sendBatch().contains("Nothing was sent"));
        // A refused offer.
        QVERIFY(b.studio->setBudget(1, 0, 0));  // one request is already used
        QVERIFY2(b.press("studioBatchOffer").contains("your request limit"), qPrintable(b.note()));
        QVERIFY(!b.canSend() && b.studio->sendBatch().contains("Nothing was sent"));
        QCOMPARE(b.server.connections, 0);

        QVERIFY(b.studio->setBudget(3, 0, 1.0));
        const QString offer = b.press("studioBatchOffer");
        QVERIFY2(offer.contains("29 days") && offer.contains("checked 2026-12-21") && !saysUnavailable(), qPrintable(offer));
        QVERIFY(b.canSend());
        QCOMPARE(b.server.connections, 0);
        QVERIFY(b.saved.empty());

        const QString sent = b.press("studioBatchSend");
        QVERIFY2(sent.contains("Sent once") && sent.contains("msgbatch_W1"), qPrintable(sent));
        QCOMPARE(b.server.requests.size(), 1);
        QVERIFY(b.server.lastRequest.startsWith("POST /v1/messages/batches HTTP/1.1") && b.server.lastBody().contains("status-check"));
        QCOMPARE(b.saved.size(), std::size_t(2));
        QVERIFY(b.saved[0].state == ai::BatchState::Saved && b.saved[1].state == ai::BatchState::Submitted);
        QVERIFY(!b.canSend());
        QVERIFY(b.studio->sendBatch().contains("Nothing was sent"));
        QCOMPARE(b.server.requests.size(), 1);

        // The open batch counts for normal requests: with 1 used, 1 open and a limit of 2 no check goes out.
        QVERIFY2(b.studio->costText().contains("An open batch counts as up to 1 requests"), qPrintable(b.studio->costText()));
        QVERIFY(b.studio->setBudget(2, 0, 1.0));
        QCOMPARE(b.studio->checkStatus(), ProviderStudio::Outcome::Failed);
        QCOMPARE(b.server.requests.size(), 1);

        QVERIFY2(b.press("studioBatchCollect").contains("still working"), qPrintable(b.note()));
        QVERIFY(b.button("studioBatchCollect")->isEnabled());
        b.server.script = {{200, "OK", b.ended(), {}}, {200, "OK", R"({"custom_id":"status-check","result":{"type":"succeeded","message":)" + kReply + "}}\n", {}}};
        const QString done = b.press("studioBatchCollect");
        QVERIFY2(done.contains("finished") && done.contains("\"OK\""), qPrintable(done));
        QVERIFY(!b.button("studioBatchCollect")->isEnabled());
        const QString cost = b.studio->costText();
        QVERIFY2(cost.contains("known cost 0.009000 USD") && !cost.contains("An open batch"), qPrintable(cost));  // two times 0.0045
        int posts = 0;
        for (const auto& r : b.server.requests) posts += r.startsWith("POST");
        QCOMPARE(posts, 1);
        QVERIFY(b.saved.back().state == ai::BatchState::Finished);
    }

    // MG-1329 FR-012: the paid answer of another model is shown with both names, kept in the record, and sent once.
    void anAnswerOfAnotherModelIsKeptAndNamed() {
        const auto result = [](const QByteArray& model) {
            return R"({"custom_id":"status-check","result":{"type":"succeeded","message":)" + QByteArray(kReply).replace(R"("model":"test-model",)", model) + "}}\n";
        };
        const auto posts = [](const Bench& b) {
            int n = 0;
            for (const auto& r : b.server.requests) n += r.startsWith("POST /v1/messages/batches HTTP");
            return n;
        };
        Bench b;
        b.ready();
        (void)b.press("studioBatchOffer");
        QVERIFY2(b.press("studioBatchSend").contains("Sent once"), qPrintable(b.note()));
        b.server.script = {{200, "OK", b.ended(), {}}, {200, "OK", result(R"("model":"another-model",)"), {}}};
        const QString done = b.press("studioBatchCollect");
        QVERIFY2(done.contains("answered \"OK\"") && done.contains("'another-model' answered, not 'test-model'") && done.contains("it is kept"), qPrintable(done));
        QCOMPARE(posts(b), 1);
        QVERIFY(b.saved.back().state == ai::BatchState::Finished);
        QCOMPARE(b.saved.back().requests[0].servedModel.value_or("no note"), std::string("another-model"));

        // No model named: kept, and the model asked for is not given as the one that answered. The earlier answer stops nothing.
        b.server.body = kAccepted;
        (void)b.press("studioBatchOffer");
        QVERIFY2(b.press("studioBatchSend").contains("Sent once"), qPrintable(b.note()));
        b.server.script = {{200, "OK", b.ended(), {}}, {200, "OK", result(""), {}}};
        const QString unnamed = b.press("studioBatchCollect");
        QVERIFY2(unnamed.contains("answered \"OK\"") && unnamed.contains("does not say which model"), qPrintable(unnamed));
        QCOMPARE(b.saved.back().requests[0].servedModel.value_or("no note"), std::string());

        // The model asked for: no note.
        (void)b.press("studioBatchOffer");
        QVERIFY2(b.press("studioBatchSend").contains("Sent once"), qPrintable(b.note()));
        b.server.script = {{200, "OK", b.ended(), {}}, {200, "OK", result(R"("model":"test-model",)"), {}}};
        const QString same = b.press("studioBatchCollect");
        QVERIFY2(same.contains("answered \"OK\"") && !same.contains("asked for"), qPrintable(same));
        QVERIFY(!b.saved.back().requests[0].servedModel);

        // Stopped after another model had answered: named as well.
        (void)b.press("studioBatchOffer");
        QVERIFY2(b.press("studioBatchSend").contains("Sent once"), qPrintable(b.note()));
        b.server.script = {{200, "OK", b.ended(), {}}, {200, "OK", b.ended(), {}}, {200, "OK", result(R"("model":"another-model",)"), {}}};
        const QString stopped = b.press("studioBatchStop");
        QVERIFY2(stopped.contains("had ended before the stop") && stopped.contains("'another-model' answered"), qPrintable(stopped));  // MG-4316: the state says ended
        QCOMPARE(posts(b), 4);
    }

    // Scenario 4: every kind of change withdraws the offer.
    void changedSettingsWithdrawTheOffer() {
        Bench b;
        b.ready();
        auto* m = b.window->models();
        auto* optIn = b.studio->findChild<QCheckBox*>("studioBatchOptIn");
        const std::vector<std::pair<const char*, std::function<void()>>> changes = {
            {"limit", [&] { b.studio->setBudget(5, 0, 1.0); }},
            {"price", [&] { b.studio->setPrices("test-model", "4", "15", "USD"); }},
            {"opt-in", [&] { optIn->setChecked(false); }},
            {"opt-in back", [&] { optIn->setChecked(true); }},
            {"model", [&] { m->setProviderModel("test-model-2"); }},
            {"model back", [&] { m->setProviderModel("test-model"); }},
            {"address", [&] { m->setProviderEndpoint("http://127.0.0.1:9"); }},
            {"address back", [&] { m->setProviderEndpoint(b.address()); }},
            {"consent", [&] { b.studio->revokeConsent(); }},
            {"provider", [&] { b.studio->setMode(ProviderStudio::Mode::Offline); }},
        };
        int offered = 0;
        for (const auto& [what, change] : changes) {
            b.press("studioBatchOffer");
            offered += b.canSend();
            change();
            QVERIFY2(!b.canSend(), what);
            QVERIFY2(b.studio->sendBatch().contains("Nothing was sent"), what);
        }
        QVERIFY2(offered >= 5, qPrintable(QString::number(offered)));  // the others had no consent or no opt-in
        QCOMPARE(b.server.connections, 0);
        QVERIFY(b.saved.empty());
    }

    // Scenarios 6 and 7, and an uncertain answer in the window.
    void approvalPlaceAndUncertain() {
        Bench b;
        b.ready();
        b.studio->setInspectPayload(true);
        QByteArray shown;
        bool approve = false;
        b.studio->setPayloadInspector([&](const ProviderStudio::PayloadRenderer& render, bool title, bool names) {
            shown = render(title, names).body;
            return ProviderStudio::InspectorDecision{approve, title, names};
        });
        b.press("studioBatchOffer");
        QVERIFY2(b.press("studioBatchSend").contains("not approved"), qPrintable(b.note()));
        QCOMPARE(b.server.connections, 0);
        approve = true;
        b.press("studioBatchOffer");
        QVERIFY2(b.press("studioBatchSend").contains("Sent once"), qPrintable(b.note()));
        QCOMPARE(b.server.lastBody(), shown);
        b.studio->setInspectPayload(false);

        b.studio->setBatchSave({});
        b.studio->setSongFolder({}, false);  // no song folder to keep it in
        b.press("studioBatchOffer");
        QVERIFY2(b.press("studioBatchSend").contains("no place to keep the batch record"), qPrintable(b.note()));
        b.studio->setBatchSave([](const ai::BatchRecord&) { return Status::fail("test.disk", "disk full"); });
        b.press("studioBatchOffer");
        QVERIFY2(b.press("studioBatchSend").contains("could not be saved"), qPrintable(b.note()));
        QCOMPARE(b.server.requests.size(), 1);

        b.studio->setBatchSave([](const ai::BatchRecord&) { return okStatus(); });
        b.server.body = "not json";
        const QString before = b.studio->costText();
        b.press("studioBatchOffer");
        const QString text = b.press("studioBatchSend");
        QVERIFY2(text.startsWith("Uncertain") && text.contains("will not be sent again"), qPrintable(text));
        QVERIFY(b.studio->costText() != before);
        QVERIFY(b.studio->sendBatch().contains("Nothing was sent"));
        QCOMPARE(b.server.requests.size(), 2);
    }

    // MG-4707 FR-008 (T020): while saving the song fails, accepting the batch offer sends nothing and keeps no batch record;
    // after saving works again nothing is sent by itself, and the person's next acceptance sends the batch once.
    void batchSendWaitsWhileSavingFails() {
        Bench b;
        b.ready();
        QVERIFY(b.studio->setBudget(3, 0, 1.0));
        QVERIFY(b.window->document()->saveTracker());
        b.window->document()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
        (void)b.press("studioBatchOffer");
        const QString paused = b.studio->sendBatch();
        QVERIFY2(paused.contains("saving the song is failing"), qPrintable(paused));
        QCOMPARE(b.server.connections, 0);
        QVERIFY(b.saved.empty());
        b.window->document()->saveTracker()->clearFailure();
        QTest::qWait(50);
        QCOMPARE(b.server.connections, 0);  // nothing resent by itself
        (void)b.press("studioBatchOffer");
        const QString sent = b.press("studioBatchSend");
        QVERIFY2(sent.contains("Sent once"), qPrintable(sent));
        QCOMPARE(b.server.requests.size(), 1);
    }

    // MG-4707 FR-002, FR-008: saving starts to fail while the consent window of a batch is open: nothing is sent or recorded.
    void savingFailsDuringTheBatchConsent() {
        Bench b;
        b.ready();
        QVERIFY(b.studio->setBudget(3, 0, 1.0));
        qt::ConsentRequest elsewhere;  // another recipient was used last, so the batch asks
        elsewhere.providerName = "local";
        elsewhere.destination = "http://127.0.0.1:1";
        elsewhere.model = "other-model";
        b.window->consentStore().noteRecipient(elsewhere);
        int asked = 0;
        b.studio->setConsentPrompter([&](const qt::ConsentRequest&) {
            ++asked;
            b.window->document()->saveTracker()->failed(Error{"ws.store.io", "planted: fails while the window is open"});
            return qt::ConsentScope::Session;
        });
        (void)b.press("studioBatchOffer");
        const QString paused = b.press("studioBatchSend");
        QCOMPARE(asked, 1);
        QVERIFY2(paused.contains("saving the song is failing"), qPrintable(paused));
        QCOMPARE(b.server.connections, 0);
        QVERIFY(b.saved.empty());
        b.window->document()->saveTracker()->clearFailure();
        QTest::qWait(50);
        QCOMPARE(b.server.connections, 0);
    }

    // MG-4707 FR-010 (ruling 369): a batch of a song without a folder is never sent, although a place for its record is given here.
    void batchWithoutAFolderSendsNothing() {
        Bench b(false);
        auto* m = b.window->models();
        m->setProvider(qt::ProviderChoice::Claude);
        QVERIFY(m->setProviderModel("test-model"));
        m->setProviderEndpoint(b.address());
        m->setNetworkMode(qt::NetworkMode::LocalOnly);
        QVERIFY(m->saveApiKey("test-key-not-real-0000-batch-control"));
        QVERIFY(b.studio->setPrices("test-model", "3", "15", "USD"));
        QVERIFY(b.studio->setBudget(3, 0, 1.0));
        m->setBatchOptIn(true);
        b.studio->refresh();
        QVERIFY(!b.window->document()->attached());
        const QString offer = b.press("studioBatchOffer");
        const QString said = b.studio->sendBatch();
        qInfo("offer: %s | send: %s", qPrintable(offer), qPrintable(said));
        QVERIFY2(said.startsWith("Not sent: this song has no folder") || said.startsWith("Nothing was sent"), qPrintable(said));
        QVERIFY2(!b.canSend() || said.contains("has no folder"), qPrintable(said));
        QCOMPARE(b.server.connections, 0);
        QVERIFY(b.saved.empty());
    }
};

MG_QTEST_MAIN(test_batch_control, TestBatchControl)
#include "test_batch_control.moc"
