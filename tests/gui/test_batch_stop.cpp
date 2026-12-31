// MG-3847: Stop for an open batch in the provider window (specs/3847-mg-3847-provider-batch-stop-button), against a
// stand-in server on 127.0.0.1. The key is planted and kept in memory; nothing here reaches a provider.
//   stopCancelsQueued: one cancel, no submission after Stop, record cancelled with outcome cancelled; then nothing sends;
//   stopKeepsAnswered: an answer that arrived before the cancel is kept and marked answered; a finished batch has no mark;
//   plantedResendIsCaught: the resend check reports one extra submission after the Stop, and 0 for the real traffic;
//   unsavedRecordIsNamedAndSavedLater: MG-4948, a record that can't be written is named and written at the next change;
//   keyboardAndName: Alt+W stops the batch, does nothing with no batch, the name is unique and W is no menu access key; no other control in the studio uses Alt+W.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLabel>
#include <QMenuBar>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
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
const QByteArray kAccepted = R"({"id":"msgbatch_S1","type":"message_batch","processing_status":"in_progress","results_url":null})";
const QByteArray kCanceling = R"({"id":"msgbatch_S1","type":"message_batch","processing_status":"canceling","results_url":null})";

bool isSubmission(const QByteArray& request) { return request.startsWith("POST /v1/messages/batches HTTP/1.1"); }
bool isCancel(const QByteArray& request) { return request.startsWith("POST /v1/messages/batches/msgbatch_S1/cancel HTTP/1.1"); }

// The resend check: batch submissions in `requests` after the first `from` requests (the traffic before the Stop).
int resends(const QList<QByteArray>& requests, qsizetype from) {
    int n = 0;
    for (qsizetype i = from; i < requests.size(); ++i) n += isSubmission(requests[i]);
    return n;
}

struct Bench {
    QTemporaryDir dir;
    MockHttpServer server;
    std::unique_ptr<MainWindow> window;
    ProviderStudio* studio = nullptr;
    std::vector<ai::BatchRecord> saved;
    bool attached = false;
    bool saveWorks = true;  // MG-4948

    Bench() {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = std::make_shared<MemoryStore>();
        o.credentialTarget = "MidiGenesis/test-mg3847-memory";
        window = std::make_unique<MainWindow>(o);
        attached = window->document()->attachWorkspace(dir.filePath("song"), "Song").ok();  // MG-4707 ruling 369: a Claude request needs a song with a folder
        studio = window->providerStudio();
        studio->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        studio->setBatchSave([this](const ai::BatchRecord& r) {
            if (!saveWorks) return Status::fail("io.write", "disk full");
            saved.push_back(r);
            return okStatus();
        });
    }
    QString address() const { return QString("http://127.0.0.1:%1").arg(server.port()); }
    QByteArray ended() const {
        return R"({"id":"msgbatch_S1","type":"message_batch","processing_status":"ended","results_url":")" + address().toUtf8() +
               R"(/v1/messages/batches/msgbatch_S1/results"})";
    }
    QPushButton* button(const char* name) { return studio->findChild<QPushButton*>(name); }
    QString note() { return studio->findChild<QLabel*>("studioBatchNote")->text(); }
    QString press(const char* name) {
        button(name)->click();
        return note();
    }
    // Claude at the stand-in, priced, opted in, with consent, and one batch sent and open.
    bool openBatch() {
        if (!attached) return false;
        auto* m = window->models();
        m->setProvider(qt::ProviderChoice::Claude);
        if (!m->setProviderModel("test-model")) return false;
        m->setProviderEndpoint(address());
        m->setNetworkMode(qt::NetworkMode::LocalOnly);
        if (!m->saveApiKey("test-key-not-real-0000-batch-stop")) return false;
        if (!studio->setPrices("test-model", "3", "15", "USD")) return false;
        server.body = kReply;
        if (studio->checkStatus() != ProviderStudio::Outcome::Done) return false;
        m->setBatchOptIn(true);
        studio->refresh();
        if (!studio->setBudget(5, 0, 1.0)) return false;
        server.requests.clear();
        server.body = kAccepted;
        press("studioBatchOffer");
        return press("studioBatchSend").contains("Sent once") && button("studioBatchStop")->isEnabled();
    }
    // The cancel answer, the status read and the results line the stand-in gives after Stop.
    void scriptStop(const QByteArray& resultLine) {
        server.script = {{200, "OK", kCanceling, {}}, {200, "OK", ended(), {}}, {200, "OK", resultLine + "\n", {}}};
    }
    const ai::BatchRecord& last() const { return saved.back(); }
};

const QByteArray kExpiredLine = R"({"custom_id":"status-check","result":{"type":"expired"}})";
const QByteArray kCanceledLine = R"({"custom_id":"status-check","result":{"type":"canceled"}})";
QByteArray answeredLine() { return R"({"custom_id":"status-check","result":{"type":"succeeded","message":)" + kReply + "}}"; }
}  // namespace

class TestBatchStop : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void stopCancelsQueued() {
        Bench b;
        QVERIFY(!b.button("studioBatchStop")->isEnabled());
        QVERIFY(b.studio->stopBatches().contains("no open batch"));
        QVERIFY(b.openBatch());
        const qsizetype before = b.server.requests.size();
        QCOMPARE(before, qsizetype(1));
        b.scriptStop(kCanceledLine);
        const QString said = b.press("studioBatchStop");
        QVERIFY2(said.contains("was stopped") && said.contains("Answered: none") && said.contains("Cancelled: status-check") &&
                     said.contains("Nothing was sent again"), qPrintable(said));
        int cancels = 0;
        for (const auto& r : b.server.requests) cancels += isCancel(r);
        QCOMPARE(cancels, 1);
        QCOMPARE(resends(b.server.requests, before), 0);
        QVERIFY(b.last().state == ai::BatchState::Cancelled);
        QCOMPARE(b.last().requests.size(), std::size_t(1));
        QVERIFY(b.last().requests[0].outcome == std::optional<std::string>("cancelled"));
        QVERIFY(b.last().toJson().dump().find("\"outcome\":\"cancelled\"") != std::string::npos);
        auto back = ai::BatchRecord::fromJson(b.last().toJson());
        QVERIFY(back.ok() && back.value().requests[0].outcome == b.last().requests[0].outcome);
        // Nothing sends afterwards.
        const qsizetype after = b.server.requests.size();
        QVERIFY(!b.button("studioBatchStop")->isEnabled() && !b.button("studioBatchCollect")->isEnabled() && !b.button("studioBatchSend")->isEnabled());
        QVERIFY(b.studio->stopBatches().contains("no open batch"));
        QVERIFY(b.studio->sendBatch().contains("Nothing was sent"));
        QCOMPARE(b.server.requests.size(), after);
    }

    // MG-2354 FR-008: a request that expired before Claude processed it is no answer.
    void stopNamesExpired() {
        Bench b;
        QVERIFY(b.openBatch());
        const qsizetype before = b.server.requests.size();
        b.scriptStop(kExpiredLine);
        const QString said = b.press("studioBatchStop");
        QVERIFY2(said.contains("Answered: none") && said.contains("Cancelled: status-check") && said.contains("The request failed: the batch expired before this request was processed"),
                 qPrintable(said));
        QCOMPARE(resends(b.server.requests, before), 0);
        QVERIFY(b.last().state == ai::BatchState::Cancelled && b.last().requests[0].outcome == std::optional<std::string>("cancelled"));
    }

    void stopKeepsAnswered() {
        Bench b;
        QVERIFY(b.openBatch());
        const qsizetype before = b.server.requests.size();
        b.scriptStop(answeredLine());
        const QString said = b.press("studioBatchStop");
        QVERIFY2(said.contains("Answered: status-check") && said.contains("Cancelled: none"), qPrintable(said));
        QCOMPARE(resends(b.server.requests, before), 0);
        QVERIFY(b.last().state == ai::BatchState::Cancelled && b.last().requests[0].outcome == std::optional<std::string>("answered"));
        QVERIFY2(b.studio->costText().contains("known cost 0.009000 USD"), qPrintable(b.studio->costText()));  // booked as answered

        // A finished batch keeps a record without the mark.
        Bench f;
        QVERIFY(f.openBatch());
        f.server.script = {{200, "OK", f.ended(), {}}, {200, "OK", answeredLine() + "\n", {}}};
        QVERIFY2(f.press("studioBatchCollect").contains("finished"), qPrintable(f.note()));
        QVERIFY(f.last().state == ai::BatchState::Finished && !f.last().requests[0].outcome);
        QVERIFY(f.last().toJson().dump().find("outcome") == std::string::npos);
        // A mark other than answered or cancelled is refused.
        Json j = f.last().toJson();
        JsonObject req = j["requests"].asArray()[0].asObject();
        req["outcome"] = Json(std::string("resent"));
        JsonObject top = j.asObject();
        top["requests"] = Json(JsonArray{Json(req)});
        QVERIFY(!ai::BatchRecord::fromJson(Json(top)).ok());
    }

    void plantedResendIsCaught() {
        Bench b;
        QVERIFY(b.openBatch());
        const qsizetype before = b.server.requests.size();
        b.scriptStop(kCanceledLine);
        b.press("studioBatchStop");
        QCOMPARE(resends(b.server.requests, before), 0);
        QList<QByteArray> planted = b.server.requests;
        planted << b.server.requests.first();  // the batch submitted once more after the Stop
        QCOMPARE(resends(planted, before), 1);
    }

    // MG-4948 (planted: a failing record write): the text says that the batch was stopped and that its record is missing;
    // no new batch is offered; the next change of the song writes the record. The same after reading the results.
    void unsavedRecordIsNamedAndSavedLater() {
        for (const bool stop : {true, false}) {
            Bench b;
            QVERIFY(b.openBatch());
            const QString file = QString("batches/%1.json").arg(QString::fromStdString(b.last().key));
            const qsizetype before = b.server.requests.size();
            if (stop) b.scriptStop(kCanceledLine);
            else b.server.script = {{200, "OK", b.ended(), {}}, {200, "OK", answeredLine() + "\n", {}}};
            b.saveWorks = false;
            const QString said = b.press(stop ? "studioBatchStop" : "studioBatchCollect");
            QVERIFY2(said.contains(stop ? "was stopped" : "is finished") && said.contains("could not be saved: " + file), qPrintable(said));
            QCOMPARE(resends(b.server.requests, before), 0);
            QVERIFY(b.last().state == ai::BatchState::Submitted);

            const qsizetype after = b.server.requests.size();
            const QString refused = b.press("studioBatchOffer");
            QVERIFY2(refused.contains("not saved yet") && refused.contains("nothing was sent"), qPrintable(refused));
            QVERIFY(!b.button("studioBatchSend")->isEnabled());
            b.studio->refresh();
            QVERIFY2(b.note().contains("not saved yet: " + file), qPrintable(b.note()));

            b.saveWorks = true;
            emit b.window->document()->changed();  // the song changed or was saved
            QVERIFY(b.last().state == (stop ? ai::BatchState::Cancelled : ai::BatchState::Finished));
            QVERIFY2(!b.note().contains("not saved yet"), qPrintable(b.note()));
            QCOMPARE(b.server.requests.size(), after);  // writing it contacted nobody
            b.press("studioBatchOffer");
            QVERIFY2(b.button("studioBatchSend")->isEnabled(), qPrintable(b.note()));
        }
    }

    void keyboardAndName() {
        Bench b;
        QPushButton* stop = b.button("studioBatchStop");
        QCOMPARE(stop->accessibleName(), QString("Stop the open batch; nothing is sent again"));
        QVERIFY(stop->accessibleDescription().contains("W"));
        for (QWidget* w : b.studio->findChildren<QWidget*>())
            if (w != stop) QVERIFY2(w->accessibleName() != stop->accessibleName(), qPrintable(w->objectName()));
        for (QAction* a : b.window->menuBar()->actions()) {
            const QString t = a->text();
            const qsizetype amp = t.indexOf('&');
            QVERIFY2(amp < 0 || amp + 1 >= t.size() || t[amp + 1].toUpper() != QChar('W'), qPrintable(t));
        }
        b.window->show();
        b.studio->show();
        b.window->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(b.window.get()));
        // No open batch: nothing is contacted.
        b.button("studioBatchOffer")->setFocus();
        const int connections = b.server.connections;
        QTest::keyClick(b.button("studioBatchOffer"), Qt::Key_W, Qt::AltModifier);
        QCOMPARE(b.server.connections, connections);
        QVERIFY(b.openBatch());
        const qsizetype before = b.server.requests.size();
        b.scriptStop(kCanceledLine);
        b.button("studioBatchOffer")->setFocus();
        QTest::keyClick(b.button("studioBatchOffer"), Qt::Key_W, Qt::AltModifier);
        QTRY_VERIFY_WITH_TIMEOUT(b.note().contains("was stopped"), 10000);
        QCOMPARE(resends(b.server.requests, before), 0);
        QVERIFY(b.last().state == ai::BatchState::Cancelled);
    }
};

MG_QTEST_MAIN(test_batch_stop, TestBatchStop)
#include "test_batch_stop.moc"
