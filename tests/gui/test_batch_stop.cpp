// MG-3847: Stop for an open batch in the provider window (specs/3847-mg-3847-provider-batch-stop-button), against a
// stand-in server on 127.0.0.1. The key is planted and kept in memory; nothing here reaches a provider.
//   stopCancelsQueued: one cancel, no submission after Stop, record cancelled with outcome cancelled; then nothing sends;
//   stopKeepsAnswered: an answer that arrived before the cancel is kept and marked answered; a finished batch has no mark;
//   plantedResendIsCaught: the resend check reports one extra submission after the Stop, and 0 for the real traffic;
//   unsavedRecordIsNamedAndSavedLater: MG-4948, a record that can't be written is named and written at the next change;
//   unsavedStopIsNamedAndSavedLater, unsavedRecordIsSavedWhileClosing: the same for a stop of an open batch, and at closing;
//   MG-4316 (specs/4316-mg-4316-stop-batch-tells-the-truth): "was stopped" is said, and the batch closed, only when the provider
//   has ended it: refused, unreachable, timed out, accepted but still working (also after a restart), ended before the stop, and
//   a stop that is found later; every answer is shown and nothing is ever sent again;
//   keyboardAndName: Alt+W stops the batch, does nothing with no batch, the name is unique and W is no menu access key; no other control in the studio uses Alt+W.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QMenuBar>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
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
    std::shared_ptr<MemoryStore> keys = std::make_shared<MemoryStore>();
    std::unique_ptr<MainWindow> window;
    ProviderStudio* studio = nullptr;
    std::vector<ai::BatchRecord> saved;
    bool attached = false;
    bool saveWorks = true;  // MG-4948

    // With a song the records are kept in its folder; else in `saved`. A time limit of 0 keeps the usual one.
    explicit Bench(bool withSong = false, int timeoutSeconds = 0) : song(withSong ? dir.filePath("song.mgworkspace") : QString()) {
        if (timeoutSeconds > 0) QSettings(dir.filePath("settings.ini"), QSettings::IniFormat).setValue("providers/limits/timeoutSeconds", timeoutSeconds);
        start();
    }
    QString song;
    void start() {  // the program starts, or starts again
        window.reset();
        MainWindow::Options o;
        o.workspaceDir = song;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = keys;
        o.credentialTarget = "MidiGenesis/test-mg3847-memory";
        window = std::make_unique<MainWindow>(o);
        attached = !song.isEmpty() ? !window->document()->workspaceFolder().isEmpty()
                                   : window->document()->attachWorkspace(dir.filePath("song"), "Song").ok();  // MG-4707 ruling 369: a Claude request needs a song with a folder
        studio = window->providerStudio();
        studio->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        if (!song.isEmpty()) return;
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
    // Claude at the stand-in, priced, opted in, with consent.
    bool ready() {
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
        return true;
    }
    // ... and one batch sent and open.
    bool openBatch() {
        if (!ready()) return false;
        press("studioBatchOffer");
        return press("studioBatchSend").contains("Sent once") && button("studioBatchStop")->isEnabled();
    }
    // The cancel answer, the status read and the results line the stand-in gives after Stop.
    void scriptStop(const QByteArray& resultLine) {
        server.script = {{200, "OK", kCanceling, {}}, {200, "OK", ended(), {}}, {200, "OK", resultLine + "\n", {}}};
    }
    const ai::BatchRecord& last() const { return saved.back(); }
    // The next request gets no answer (its time limit passes); the ones after it do.
    void leaveNextUnanswered() {
        server.silent = true;
        auto* t = new QTimer(&server);
        QObject::connect(t, &QTimer::timeout, &server, [this, t, n = server.requests.size()] {
            if (server.requests.size() == n) return;
            server.silent = false;
            t->deleteLater();
        });
        t->start(10);
    }
    // The only record in the song's folder.
    QByteArray recordFile() const {
        const QDir folder(song + "/batches");
        const QStringList files = folder.entryList({"*.json"}, QDir::Files);
        QFile f(folder.filePath(files.value(0)));
        return files.size() == 1 && f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    // The batch is still open: it counts, it can be asked for and stopped, and its record is as it was sent.
    bool stillOpen() {
        return button("studioBatchStop")->isEnabled() && button("studioBatchCollect")->isEnabled() && studio->costText().contains("An open batch") &&
               (!song.isEmpty() || (last().state == ai::BatchState::Submitted && !last().requests[0].outcome));
    }
};

const QByteArray kRefused = R"({"type":"error","error":{"type":"invalid_request_error","message":"this batch cannot be canceled"}})";
MockHttpServer::Reply refused() { return {400, "Bad Request", kRefused, {}}; }
MockHttpServer::Reply answer(const QByteArray& body) { return {200, "OK", body, {}}; }
// The provider names the time at which a stop was begun, also in the description of an ended batch.
QByteArray stopBegun(QByteArray description) { return description.replace("\"type\":\"message_batch\"", "\"type\":\"message_batch\",\"cancel_initiated_at\":\"2026-12-23T14:05:00Z\""); }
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
                     said.contains("Cancelled: status-check. The highest possible cost of the cancelled requests stays booked. Nothing was sent again."), qPrintable(said));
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
        QVERIFY2(said.contains("Answered: none") && said.contains("Cancelled: status-check") && said.contains("The highest possible cost of the cancelled requests stays booked.") &&
                     said.contains("The request status-check failed: the batch expired before this request was processed. Its highest possible cost stays booked."),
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
        QVERIFY2(said.contains("Answered: status-check") && said.contains("Cancelled: none. Nothing was sent again.") && !said.contains("stays booked"), qPrintable(said));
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

    // MG-4316, FR-001 to FR-004.
    void refusedStopIsNotStopped() {
        Bench b;
        QVERIFY(b.openBatch());
        b.server.script = {refused(), answer(kAccepted)};
        const QString said = b.press("studioBatchStop");
        QVERIFY2(said.contains("was not stopped: the provider refused it") && said.contains("this batch cannot be canceled") &&
                     said.contains("may go on and be charged") && said.contains("stays open") && !said.contains("was stopped"), qPrintable(said));
        QVERIFY(b.stillOpen());
    }

    void unreachableStopIsNotStopped() {
        Bench b;
        QVERIFY(b.openBatch());
        b.window->models()->setNetworkMode(qt::NetworkMode::Offline);  // the person's own switch: nothing may leave
        const int connections = b.server.connections;
        QString said = b.press("studioBatchStop");
        QVERIFY2(said.contains("was not stopped: nothing was sent") && said.contains("stays open") && !said.contains("was stopped"), qPrintable(said));
        QCOMPARE(b.server.connections, connections);
        QVERIFY(b.stillOpen());
        b.window->models()->setNetworkMode(qt::NetworkMode::LocalOnly);
        b.server.server.close();  // nobody listens at the address any more
        said = b.press("studioBatchStop");
        QVERIFY2(said.contains("was not stopped: nothing was sent") && said.contains("stays open") && !said.contains("was stopped"), qPrintable(said));
        QVERIFY(b.stillOpen());
    }

    void timedOutStopSaysNotKnown() {
        Bench b(false, 2);
        QVERIFY(b.openBatch());
        b.leaveNextUnanswered();
        const QString said = b.press("studioBatchStop");
        QVERIFY2(said.contains("it is not known whether the stop arrived") && said.contains("you can press Stop again") && !said.contains("was stopped") &&
                     !said.contains("was not stopped"), qPrintable(said));
        QVERIFY(b.stillOpen());
    }

    // FR-005: accepted, but the provider still works on it. The page, the record and a later start say so.
    void acceptedStopStaysOpen() {
        Bench b(true);
        QVERIFY(b.openBatch());
        QVERIFY(!b.recordFile().contains("stop_accepted"));
        b.server.script = {answer(kCanceling), answer(kCanceling)};
        QString said = b.press("studioBatchStop");
        const auto saysAccepted = [](const QString& t) {
            return t.contains("the provider accepted the stop and is finishing the requests it had already begun") && t.contains("may be charged") &&
                   t.contains("Get the batch results") && !t.contains("was stopped") && !t.contains("was not stopped");
        };
        QVERIFY2(saysAccepted(said), qPrintable(said));
        QVERIFY(b.stillOpen());
        QVERIFY2(b.recordFile().contains("stop_accepted") && b.recordFile().contains("\"state\":\"submitted\""), b.recordFile().constData());
        // Pressed again and refused, because it is stopping already: the accepted stop still holds.
        b.server.script = {refused(), answer(kCanceling)};
        said = b.press("studioBatchStop");
        QVERIFY2(saysAccepted(said), qPrintable(said));
        b.start();
        QVERIFY2(b.note().contains("A stop was accepted on 20") && b.stillOpen(), qPrintable(b.note()));
        QVERIFY(b.ready());
        b.server.script = {answer(b.ended()), answer(kCanceledLine + "\n")};
        said = b.press("studioBatchCollect");
        QVERIFY2(said.contains("was stopped") && said.contains("Cancelled: status-check"), qPrintable(said));
        QVERIFY2(b.recordFile().contains("\"state\":\"cancelled\"") && !b.recordFile().contains("stop_accepted"), b.recordFile().constData());
    }

    // FR-006: a request that was finished while the provider stopped is answered, shown and charged as answered.
    void answersAfterTheStopAreKept() {
        Bench b;
        QVERIFY(b.openBatch());
        b.server.script = {answer(kCanceling), answer(kCanceling)};
        b.press("studioBatchStop");
        b.server.script = {answer(stopBegun(b.ended())), answer(answeredLine() + "\n")};
        const QString said = b.press("studioBatchCollect");
        QVERIFY2(said.contains("Answered: status-check") && said.contains("Claude answered status-check: \"OK\""), qPrintable(said));
        QVERIFY(b.last().state == ai::BatchState::Cancelled && b.last().requests[0].outcome == std::optional<std::string>("answered"));
        QVERIFY2(b.studio->costText().contains("known cost 0.009000 USD"), qPrintable(b.studio->costText()));
    }

    // FR-007: the batch had ended before the stop, so it is a finished batch.
    void endedBeforeTheStopIsFinished() {
        Bench b;
        QVERIFY(b.openBatch());
        b.server.script = {refused(), answer(b.ended()), answer(answeredLine() + "\n")};
        const QString said = b.press("studioBatchStop");
        QVERIFY2(said.contains("had ended before the stop") && said.contains("is finished. Claude answered \"OK\"") && !said.contains("was stopped"), qPrintable(said));
        QVERIFY(b.last().state == ai::BatchState::Finished && !b.last().requests[0].outcome);
        QVERIFY(!b.button("studioBatchStop")->isEnabled());
    }

    // FR-007: the stop arrived although no answer came back. The provider's description of the batch says so later.
    void lateStopIsFoundInTheResults() {
        Bench b(false, 2);
        QVERIFY(b.openBatch());
        b.leaveNextUnanswered();
        QVERIFY(b.press("studioBatchStop").contains("it is not known whether"));
        b.server.script = {answer(stopBegun(b.ended())), answer(kCanceledLine + "\n")};
        const QString said = b.press("studioBatchCollect");
        QVERIFY2(said.contains("was stopped") && said.contains("Cancelled: status-check"), qPrintable(said));
        QVERIFY(b.last().state == ai::BatchState::Cancelled && b.last().requests[0].outcome == std::optional<std::string>("cancelled"));
    }

    // FR-012: whatever becomes of the stop, the batch is submitted once, and one press asks for one stop.
    void noBatchIsSentAgain() {
        const QByteArray unreadable = "not json";
        for (const QList<MockHttpServer::Reply>& script : {QList<MockHttpServer::Reply>{refused(), answer(kAccepted)}, {answer(kCanceling), answer(kCanceling)},
                                                          {answer(unreadable), answer(unreadable)}, {{500, "Error", "", {}}, {500, "Error", "", {}}}}) {
            Bench b;
            QVERIFY(b.openBatch());
            const qsizetype before = b.server.requests.size();
            b.server.script = script;
            b.press("studioBatchStop");
            QCOMPARE(resends(b.server.requests, before), 0);
            int cancels = 0;
            for (const auto& r : b.server.requests) cancels += isCancel(r);
            QCOMPARE(cancels, 1);
            QCOMPARE(b.server.requests.size(), before + 2);  // the stop and one question for the state
        }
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

    // MG-4948 with MG-4316: the stop is accepted, the batch still open, and that can't be recorded: the same words, and written later.
    void unsavedStopIsNamedAndSavedLater() {
        Bench b;
        QVERIFY(b.openBatch());
        const QString file = QString("batches/%1.json").arg(QString::fromStdString(b.last().key));
        b.server.script = {answer(kCanceling), answer(kCanceling)};
        b.saveWorks = false;
        const QString said = b.press("studioBatchStop");
        QVERIFY2(said.contains("the provider accepted the stop") && said.contains("could not be saved: " + file) && !said.contains("after a restart"), qPrintable(said));
        QVERIFY(b.last().stopAccepted.empty() && b.button("studioBatchStop")->isEnabled());
        const qsizetype after = b.server.requests.size();
        b.saveWorks = true;
        emit b.window->document()->changed();
        QVERIFY(b.last().state == ai::BatchState::Submitted && !b.last().stopAccepted.empty());
        QCOMPARE(b.server.requests.size(), after);
    }

    // The last try, while the window closes and its Models panel may be gone.
    void unsavedRecordIsSavedWhileClosing() {
        Bench b;
        QVERIFY(b.openBatch());
        b.scriptStop(kCanceledLine);
        b.saveWorks = false;
        QVERIFY(b.press("studioBatchStop").contains("was stopped"));
        QVERIFY(b.last().state == ai::BatchState::Submitted);
        b.saveWorks = true;
        b.window.reset();
        QVERIFY(b.last().state == ai::BatchState::Cancelled);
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
