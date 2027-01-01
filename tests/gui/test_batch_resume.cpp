// MG-3802 (CAP-0044): batches of a song after a restart, in the provider window against a stand-in server on 127.0.0.1. The
// key is planted and kept in memory; nothing here reaches a provider.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <map>

#include "../core_standalone/batch_send_cases.h"
#include "../support/mock_http_server.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/workspace/batch_store.h"
#include "panels.h"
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

const char* kKey = "test-key-not-real-0000-batch-resume";
const char* kSessionKey = "test-key-not-real-0000-session-account";
const char* kFileKey = "test-key-not-real-0000-file-account";
const char* kFileAccount = "ana@example.com";
const QByteArray kReply =
    R"({"id":"m","type":"message","role":"assistant","model":"test-model","content":[{"type":"text","text":"OK"}],"stop_reason":"end_turn","usage":{"input_tokens":1000,"output_tokens":100}})";
const QByteArray kAccepted = R"({"id":"msgbatch_R1","type":"message_batch","processing_status":"in_progress","results_url":null})";
const QByteArray kCanceling = R"({"id":"msgbatch_R1","type":"message_batch","processing_status":"canceling","results_url":null})";

// One start of the program: a new window, with or without a song.
struct Session {
    MockHttpServer& server;
    QTemporaryDir settings;
    std::unique_ptr<MainWindow> window;
    ProviderStudio* studio = nullptr;

    // With `store`: a later start of the same computer, with its settings file and its key store.
    Session(MockHttpServer& s, const QString& song, std::shared_ptr<MemoryStore> store = {}, const QString& settingsFile = {}) : server(s) {
        MainWindow::Options o;
        o.settingsFile = store ? settingsFile : settings.filePath("settings.ini");
        o.journalPath = settings.filePath("recovery.mgj");
        o.libraryPath = settings.filePath("library.sqlite");
        o.workspaceDir = song;
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = store ? store : std::make_shared<MemoryStore>();
        o.credentialTarget = store ? qt::kClaudeCredentialTarget : "MidiGenesis/test-mg3802-memory";
        window = std::make_unique<MainWindow>(o);
        studio = window->providerStudio();
        studio->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    }
    // Claude at the stand-in with consent from one status check (1000 + 100 tokens at the given input price and 15 USD).
    void choose() {
        auto* m = window->models();
        m->setProvider(qt::ProviderChoice::Claude);
        QVERIFY(m->setProviderModel("test-model"));
        m->setProviderEndpoint(QString("http://127.0.0.1:%1").arg(server.port()));
        m->setNetworkMode(qt::NetworkMode::LocalOnly);
    }
    void ready(const QString& inputPrice = "3", bool enterKey = true) {
        auto* m = window->models();
        choose();
        if (enterKey) QVERIFY(m->saveApiKey(kKey));
        QVERIFY(studio->setPrices("test-model", inputPrice, "15", "USD"));
        server.script.clear();
        server.body = kReply;
        QCOMPARE(studio->checkStatus(), ProviderStudio::Outcome::Done);
        m->setBatchOptIn(true);
        studio->refresh();
        server.requests.clear();
        server.body = kAccepted;
    }
    QPushButton* button(const char* name) const { return studio->findChild<QPushButton*>(name); }
    bool canCollect() const { return button("studioBatchCollect")->isEnabled(); }
    QString note() const { return studio->findChild<QLabel*>("studioBatchNote")->text(); }
    QString press(const char* name) const {
        button(name)->click();
        return note();
    }
    QString send() const {
        press("studioBatchOffer");
        return press("studioBatchSend");
    }
    // The part of the cost line about open batches.
    QString openCost() const {
        const QString text = studio->costText();
        const auto at = text.indexOf(" An open batch");
        return at < 0 ? QString() : text.mid(at, text.indexOf("booked.", at) - at);
    }
};

void endBatch(MockHttpServer& server) {
    server.script = {{200, "OK",
                      R"({"id":"msgbatch_R1","type":"message_batch","processing_status":"ended","results_url":"http://127.0.0.1:)" + QByteArray::number(server.port()) +
                          R"(/v1/messages/batches/msgbatch_R1/results"})",
                      {}},
                     {200, "OK", R"({"custom_id":"status-check","result":{"type":"succeeded","message":)" + kReply + "}}\n", {}}};
}
int posts(const MockHttpServer& s) {
    int n = 0;
    for (const auto& r : s.requests) n += r.startsWith("POST");
    return n;
}

// A key file with one account, chosen in Models.
bool chooseFileAccount(Session& s, const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly) || f.write(QByteArray(kFileAccount) + "\n" + kFileKey + "\n") < 0) return false;
    f.close();
    return s.window->models()->loadKeyFile(path) && s.window->models()->switchAccount(kFileAccount);
}

QDir batchFolder(const QString& song) { return QDir(song + "/batches"); }
QByteArray bytesOf(const QString& file) {
    QFile f(file);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
// The text of the only record of a song.
QByteArray onlyRecord(const QString& song) {
    const QStringList files = batchFolder(song).entryList({"*.json"}, QDir::Files);
    return files.size() == 1 ? bytesOf(batchFolder(song).filePath(files.front())) : QByteArray();
}
QByteArray stateText(const char* state) { return QByteArray("\"state\":\"") + state + "\""; }

ai::BatchRecord plantedRecord(ai::BatchState state, char digit) {
    ai::BatchRecord r;
    r.key = std::string(32, digit);
    r.created = "2026-12-21T10:00:00Z";
    r.state = state;
    r.destination = "http://127.0.0.1:9";
    r.model = "test-model";
    ai::BatchRequestRecord q;
    q.name = "status-check";
    q.fingerprint = std::string(64, 'a');
    q.inputTokens = 200;
    q.outputTokens = 8;
    q.cost = {true, 0.00072, "USD", {}};
    q.uncached = q.cost;
    r.requests = {q};
    return r;
}
ws::BatchStore storeOf(const QString& song, bool writable = true) { return ws::BatchStore(std::filesystem::path(song.toStdU16String()), writable); }
}  // namespace

// One start in which one batch, or two, leave with a key that is kept for this session only.
void sendWithASessionKey(MockHttpServer& server, const QString& song, const std::shared_ptr<MemoryStore>& store, const QString& settings, bool two = false) {
    Session s(server, song, store, settings);
    QVERIFY(store->sessionKey()->keep("test-key-not-real-0000-session-account").ok());
    s.ready("3", false);
    QVERIFY2(s.send().contains("Sent once"), qPrintable(s.note()));
    if (two) {
        server.body = QByteArray(kAccepted).replace("msgbatch_R1", "msgbatch_R2");
        QVERIFY2(s.send().contains("Sent once"), qPrintable(s.note()));
    }
    QVERIFY(bytesOf(settings).contains("sessionKeyBatches"));
    store->sessionKey()->forget();  // the program ends here
    server.requests.clear();
}

class TestBatchResume : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    // US1 scenarios 1 to 5; SC-001, SC-002, SC-004.
    void submittedBatchIsCollected() {
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace");
        MockHttpServer server;
        QString counted;
        {
            Session first(server, song);
            first.ready();
            QVERIFY2(first.send().contains("Sent once"), qPrintable(first.note()));
            counted = first.openCost();
            QVERIFY(!counted.isEmpty());
        }
        QCOMPARE(posts(server), 1);
        const QByteArray record = onlyRecord(song);
        QVERIFY2(record.contains(stateText("submitted")) && record.contains("msgbatch_R1"), record.constData());
        for (const char* text : {"connectivity check", "single word", kKey}) QVERIFY2(!record.contains(text), text);

        server.requests.clear();
        const int before = server.connections;
        {
            Session second(server, song);
            QCOMPARE(server.connections, before);  // opening contacts nothing
            QVERIFY2(second.note().contains("A batch is with the provider"), qPrintable(second.note()));
            QVERIFY(second.canCollect());
            QCOMPARE(second.openCost(), counted);
            second.ready("30");  // ten times the price: the batch still counts what it did when it was sent
            QCOMPARE(second.openCost(), counted);
            // 1 request used, 1 open: with a limit of 2 neither a batch nor a normal request goes out.
            QVERIFY(second.studio->setBudget(2, 0, 0));
            QVERIFY2(second.press("studioBatchOffer").contains("your request limit"), qPrintable(second.note()));
            QCOMPARE(second.studio->checkStatus(), ProviderStudio::Outcome::Failed);
            QCOMPARE(server.requests.size(), 0);
            // Another address: neither is contacted.
            auto* m = second.window->models();
            MockHttpServer other;
            m->setProviderEndpoint(QString("http://127.0.0.1:%1").arg(other.port()));
            second.press("studioBatchCollect");
            QCOMPARE(server.requests.size() + other.connections, 0);
            QVERIFY(second.canCollect());
            m->setProviderEndpoint(QString("http://127.0.0.1:%1").arg(server.port()));
            // The provider does not know it: it stays open, and the record's file is named.
            server.script = {{404, "Not Found", R"({"type":"error","error":{"type":"not_found_error","message":"no such batch"}})", {}}};
            const QString lost = second.press("studioBatchCollect");
            QVERIFY2(lost.contains("still open") && lost.contains(batchFolder(song).entryList({"*.json"}, QDir::Files).front()), qPrintable(lost));

            endBatch(server);
            const QString done = second.press("studioBatchCollect");
            QVERIFY2(done.contains("finished") && done.contains("\"OK\""), qPrintable(done));
            QVERIFY(second.openCost().isEmpty() && !second.canCollect());
            // Its own check (1000 x 30 + 100 x 15) and the batch, booked once with the same use: 0.0315 each.
            QVERIFY2(second.studio->costText().contains("known cost 0.063000 USD"), qPrintable(second.studio->costText()));
        }
        QCOMPARE(posts(server), 0);  // one submission in all, from the first session
        QVERIFY(onlyRecord(song).contains(stateText("finished")));
        Session third(server, song);
        QVERIFY(!third.canCollect() && third.openCost().isEmpty());
        QVERIFY2(third.note().contains("Nothing is sent until"), qPrintable(third.note()));
    }

    // SC-003: the amounts are the same to the last digit. An answer that calls a tool is not used without the request.
    void amountsAndChecksWithoutTheText() {
        using namespace test::batch;
        const ai::PriceTable odd = prices();
        const std::vector<ai::BatchItem> items{item("a", "one"), item("b", "three words more"), item("c", "x")};
        const auto conditions = [](const std::string&) { return test::batch::ready(); };
        MockRoute route;
        ai::BudgetLedger firstLedger, laterLedger;
        ai::BatchRecord kept;
        ai::BatchSender first(route, conditions, odd, ai::PrivacyPolicy{},
                              [&](const ai::BatchRecord& r) {
                                  kept = r;
                                  return okStatus();
                              },
                              firstLedger);
        const auto offer = first.offer(items);
        QVERIFY(first.accept(offer.id) && first.send(offer.id, items).ok);
        const auto text = Json::parse(kept.toJson().dump());
        QVERIFY(text.ok());
        auto read = ai::BatchRecord::fromJson(text.value());
        QVERIFY2(read.ok(), read.ok() ? "" : read.error().message.c_str());
        QCOMPARE(read.value().toJson().dump(), kept.toJson().dump());
        ai::BatchSender later(route, conditions, ai::PriceTable{}, ai::PrivacyPolicy{}, [](const ai::BatchRecord&) { return okStatus(); }, laterLedger);
        QVERIFY(later.resume(read.value()) == ai::BatchState::Submitted);
        QVERIFY(later.resume(read.value()) == ai::BatchState::Submitted);  // known: counted once
        const auto a = first.openWorst(), b = later.openWorst();
        QCOMPARE(b.requestsSent, 3);
        QVERIFY(a.knownCost == b.knownCost && a.knownCost > 0);  // exact on purpose
        QCOMPARE(b.inputTokens, a.inputTokens);
        QCOMPARE(b.outputTokens, a.outputTokens);
        QCOMPARE(route.submissions, 1);

        class Calls : public ai::BatchRoute {
        public:
            std::string where;
            std::string destination() const override { return where; }
            ai::BatchSubmitReply submit(const std::vector<ai::BatchItem>&) override { return {}; }
            ai::BatchResultsReply results(const std::string&) override {
                ai::BatchResultsReply r;
                r.ok = r.finished = true;
                for (const char* n : {"a", "b"}) {
                    ai::BatchResult one;
                    one.name = n;
                    one.response.ok = true;
                    one.response.text = "fine";
                    r.results.push_back(one);
                }
                ai::ToolCall call;
                call.id = "t1";
                call.name = "anything";
                call.input = Json::object();
                r.results[1].response.toolCalls = {call};
                return r;
            }
            ai::BatchStopReply cancel(const std::string&) override { return {}; }
        } calls;
        calls.where = kept.destination;
        ai::BudgetLedger ledger;
        ai::BatchSender third(calls, conditions, ai::PriceTable{}, ai::PrivacyPolicy{}, [](const ai::BatchRecord&) { return okStatus(); }, ledger);
        third.resume(read.value());
        const auto c = third.collect(kept.batchId);
        QVERIFY2(c.ok && c.items.size() == 3, c.message.c_str());
        QVERIFY(c.items[0].response.ok);
        QCOMPARE(c.items[1].response.failure.code, std::string("response.unexpected_tool"));
        QVERIFY(c.items[2].missing);
        QVERIFY(ledger.totals().knownCost > 0 && ledger.totals().requestsSent == 3);  // the kept amounts, without any price
    }

    // US1 scenario 6 and the same song opened twice. A document attaches to one song only, so the window is told directly.
    void recordsStayWithTheirSong() {
        QTemporaryDir dir;
        const QString one = dir.filePath("one.mgworkspace"), two = dir.filePath("two.mgworkspace");
        MockHttpServer server;
        Session s(server, one);
        s.ready();
        QVERIFY(s.send().contains("Sent once"));
        const QString counted = s.openCost();
        s.studio->setSongFolder(two, false);
        QCOMPARE(s.openCost(), counted);
        s.studio->setSongFolder(one, false);
        QCOMPARE(s.openCost(), counted);  // not twice
        s.studio->setSongFolder(two, false);
        endBatch(server);
        QVERIFY2(s.press("studioBatchCollect").contains("finished"), qPrintable(s.note()));
        QVERIFY(onlyRecord(one).contains(stateText("finished")));
        QVERIFY(!batchFolder(two).exists());
    }

    // MG-4707, rulings 369 and 513: a new request at Claude waits while the open song has no folder. A batch that an earlier program sent is no
    // new request: after a restart the person opens the batch's own song and collects or stops it, with nothing checked or sent first ("in its
    // song"). The other rows are a guard, no way of a person (the window never gives up a song's folder): the folder rule doesn't stop either button.
    void batchSentBeforeIsReachedWithoutAFolder_data() {
        QTest::addColumn<bool>("stop");
        QTest::addColumn<bool>("folder");
        for (const bool stop : {false, true})
            for (const bool folder : {false, true})
                QTest::addRow("%s, %s", stop ? "stop" : "collect", folder ? "in its song" : "the open song has no folder") << stop << folder;
    }
    void batchSentBeforeIsReachedWithoutAFolder() {
        QFETCH(bool, stop);
        QFETCH(bool, folder);
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace");
        MockHttpServer server;
        auto record = plantedRecord(ai::BatchState::Submitted, 'd');
        record.batchId = "msgbatch_R1";
        record.destination = "http://127.0.0.1:" + std::to_string(server.port());
        QVERIFY(storeOf(song).add(record).ok());
        Session s(server, folder ? song : QString());
        auto* m = s.window->models();
        m->setProvider(qt::ProviderChoice::Claude);
        QVERIFY(m->setProviderModel("test-model"));
        m->setProviderEndpoint(QString("http://127.0.0.1:%1").arg(server.port()));
        m->setNetworkMode(qt::NetworkMode::LocalOnly);
        QVERIFY(m->saveApiKey(kKey));
        if (!folder) {
            s.studio->setSongFolder(song, false);  // read from its folder, and shown on while a song without one is open
            s.studio->setSongFolder({}, false);
            QVERIFY(s.window->document()->workspaceFolder().isEmpty());
            QCOMPARE(s.studio->checkStatus(), ProviderStudio::Outcome::Failed);  // the pause is on
        }
        QCOMPARE(int(server.connections), 0);
        QVERIFY(s.canCollect() && s.button("studioBatchStop")->isEnabled());
        endBatch(server);
        if (stop) server.script.insert(server.script.begin(), {200, "OK", kCanceling, {}});  // the stop is accepted, then the state
        const QString said = s.press(stop ? "studioBatchStop" : "studioBatchCollect");
        QVERIFY2(said.contains(stop ? "Answered: status-check" : "Claude answered \"OK\""), qPrintable(said));
        QVERIFY(onlyRecord(song).contains(stateText(stop ? "cancelled" : "finished")));
        QCOMPARE(posts(server), stop ? 1 : 0);  // only the stop itself
    }

    // MG-1302 amendment 001: a batch that was sent with a key kept for one session only. After a restart no other key is used for it by
    // itself, be it stored, in a key file or kept for the new session: the window says so and asks. The keys are planted, the store is memory.
    void sessionKeyBatchAsksForItsAccount_data() {
        QTest::addColumn<bool>("stop");
        QTest::newRow("stop") << true;
        QTest::newRow("collect") << false;
    }
    void sessionKeyBatchAsksForItsAccount() {
        QFETCH(bool, stop);
        const char* own = "test-key-not-real-0000-session-account";
        const char* other = "test-key-not-real-0000-other-account";
        const char* button = stop ? "studioBatchStop" : "studioBatchCollect";
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace"), settings = dir.filePath("settings.ini");
        MockHttpServer server;
        const auto uses = [&server](const char* key) {
            return std::count_if(server.requests.begin(), server.requests.end(), [key](const QByteArray& r) { return r.contains(key); });
        };
        const auto store = std::make_shared<MemoryStore>();
        store->items[qt::kClaudeCredentialTarget] = other;
        int asked = 0;
        bool answer = false;
        QString question;
        const auto ask = [&](const QString& text) {
            ++asked;
            question = text;
            return answer;
        };
        {
            Session first(server, song, store, settings);
            first.studio->setSameAccountQuestion(ask);
            QVERIFY(store->sessionKey() && store->sessionKey()->setRecord(true).ok() && store->sessionKey()->keep(own).ok());  // as the connect window does it
            first.ready("3", false);
            QVERIFY2(first.send().contains("Sent once"), qPrintable(first.note()));
            QCOMPARE(uses(own), 1);
            QVERIFY2(first.press("studioBatchCollect").contains("still open"), qPrintable(first.note()));
            QCOMPARE(asked, 0);  // the same key: nothing to ask
            QCOMPARE(uses(own), 2);
            // Another key for this session is another key, in the same window too.
            QVERIFY(store->sessionKey()->keep("test-key-not-real-0000-second-session").ok());
            const qsizetype before = server.requests.size();
            QVERIFY2(first.press(button).contains("kept for one session only"), qPrintable(first.note()));
            QVERIFY(asked == 1 && server.requests.size() == before);
        }
        for (const char* key : {own, other}) QVERIFY(!bytesOf(settings).contains(key));  // the note holds no part of a key
        QVERIFY(!onlyRecord(song).contains("session"));

        server.requests.clear();
        asked = 0;
        Session second(server, song, store, settings);
        second.studio->setSameAccountQuestion(ask);
        second.choose();
        // The stored key waits for the person's yes: nothing can be asked, and the reason names what this batch needs.
        const QString locked = second.press(button);
        QVERIFY2(locked.contains("kept for one session only") && locked.contains("Enter the key of the account that sent it"), qPrintable(locked));
        QVERIFY(asked == 0 && server.requests.isEmpty());
        // The person uses the stored key again. That yes says nothing about the account of this batch.
        QVERIFY(store->sessionKey()->confirmStoredKey().ok());
        const QString no = second.press(button);
        QCOMPARE(asked, 1);
        QVERIFY2(question.contains("msgbatch_R1") && question.contains("kept for one session only") && question.contains("the stored key"), qPrintable(question));
        QVERIFY2(no.contains("Enter the key of the account that sent it") && no.contains("stays open"), qPrintable(no));
        QVERIFY(server.requests.isEmpty() && second.canCollect() && onlyRecord(song).contains(stateText("submitted")));
        // A yes to the wrong account: the provider doesn't know the batch, no stop is sent and it stays open.
        answer = true;
        server.script = {{404, "Not Found", R"({"type":"error","error":{"type":"not_found_error","message":"no such batch"}})", {}}};
        second.press(button);
        QCOMPARE(posts(server), 0);
        QVERIFY2(second.canCollect() && onlyRecord(song).contains(stateText("submitted")), qPrintable(second.note()));
        // The key of its own account, entered again.
        server.requests.clear();
        QVERIFY(second.window->models()->saveApiKey(own));
        endBatch(server);
        if (stop) {
            const auto state = server.script.front();
            server.script.insert(server.script.begin(), 2, state);  // asked first, then the stop, then the state
            server.script[0].body = kAccepted;
            server.script[1].body = kCanceling;
        }
        const QString done = second.press(button);
        QVERIFY2(done.contains(stop ? "was stopped" : "finished"), qPrintable(done));
        QCOMPARE(asked, 3);
        QCOMPARE(uses(other), 0);
        QCOMPARE(uses(own), server.requests.size());
        QVERIFY(onlyRecord(song).contains(stateText(stop ? "cancelled" : "finished")));
        QVERIFY(!bytesOf(settings).contains("sessionKeyBatches"));  // the note goes with the batch
    }

    // The settings file is torn after the batch left, and its note is gone: the window says so and asks before another key is used.
    void lostNoteIsAskedAbout_data() { sessionKeyBatchAsksForItsAccount_data(); }
    void lostNoteIsAskedAbout() {
        QFETCH(bool, stop);
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace"), settings = dir.filePath("settings.ini");
        MockHttpServer server;
        const auto store = std::make_shared<MemoryStore>();
        store->items[qt::kClaudeCredentialTarget] = "test-key-not-real-0000-other-account";
        sendWithASessionKey(server, song, store, settings);
        const QByteArray text = bytesOf(settings);
        const auto at = text.indexOf("[sessionKeyBatches]");
        QVERIFY(at >= 0);
        QFile torn(settings);
        QVERIFY(torn.open(QIODevice::WriteOnly | QIODevice::Truncate) && torn.write(text.left(at + 6)) == at + 6);
        torn.close();
        Session s(server, song, store, settings);
        QStringList asked;
        s.studio->setSameAccountQuestion([&asked](const QString& q) { return asked << q, false; });
        s.choose();
        QVERIFY(store->sessionKey()->confirmStoredKey().ok());
        const QString said = s.press(stop ? "studioBatchStop" : "studioBatchCollect");
        QCOMPARE(asked.size(), 1);
        QVERIFY2(asked.front().contains("The note about the key of batch msgbatch_R1 is lost") && asked.front().contains("the stored key"), qPrintable(asked.front()));
        QVERIFY2(said.contains("Enter the key of the account that sent it") && said.contains("stays open"), qPrintable(said));
        QVERIFY(server.requests.isEmpty() && s.canCollect() && onlyRecord(song).contains(stateText("submitted")));
    }

    // A key-file account is another key too.
    void sessionKeyBatchIsNotAskedWithAKeyFile() {
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace"), settings = dir.filePath("settings.ini"), keys = dir.filePath("keys.txt");
        MockHttpServer server;
        const auto store = std::make_shared<MemoryStore>();
        sendWithASessionKey(server, song, store, settings);
        QFile f(keys);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("ana@example.com\n" + QByteArray(kKey) + "\n") > 0);
        f.close();
        Session s(server, song, store, settings);
        QString question;
        s.studio->setSameAccountQuestion([&question](const QString& q) { return question = q, false; });
        s.choose();
        QVERIFY(s.window->models()->loadKeyFile(keys) && s.window->models()->switchAccount("ana@example.com"));
        for (const char* button : {"studioBatchStop", "studioBatchCollect"}) {
            question.clear();
            s.press(button);
            QVERIFY2(question.contains("the key of ana@example.com"), qPrintable(question + s.note()));
        }
        QVERIFY(server.requests.isEmpty() && s.canCollect());
    }

    // Two open batches, a yes for one and a No for the other: only the first is asked about.
    void eachBatchHasItsOwnAnswer() {
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace"), settings = dir.filePath("settings.ini");
        MockHttpServer server;
        const auto store = std::make_shared<MemoryStore>();
        store->items[qt::kClaudeCredentialTarget] = "test-key-not-real-0000-other-account";
        sendWithASessionKey(server, song, store, settings, true);
        Session s(server, song, store, settings);
        int asked = 0;
        s.studio->setSameAccountQuestion([&asked](const QString& q) { return ++asked, q.contains("msgbatch_R1"); });
        s.choose();
        QVERIFY(store->sessionKey()->confirmStoredKey().ok());
        endBatch(server);
        const QString said = s.press("studioBatchCollect");
        QCOMPARE(asked, 2);
        QVERIFY2(said.contains("Batch msgbatch_R1 is finished") && said.contains("Batch msgbatch_R2 was sent with"), qPrintable(said));
        QVERIFY(std::none_of(server.requests.begin(), server.requests.end(), [](const QByteArray& r) { return r.contains("msgbatch_R2"); }));
        QVERIFY(s.canCollect());
    }

    // The provider refuses the batch: its note goes with it. And a key that changes between the note and the request isn't used.
    void refusedBatchLeavesNoNote() {
        QTemporaryDir dir;
        const QString settings = dir.filePath("settings.ini");
        MockHttpServer server;
        const auto store = std::make_shared<MemoryStore>();
        Session s(server, dir.filePath("song.mgworkspace"), store, settings);
        QVERIFY(store->sessionKey()->keep("test-key-not-real-0000-session-account").ok());
        s.ready("3", false);
        server.script = {{400, "Bad Request", R"({"type":"error","error":{"type":"invalid_request_error","message":"no"}})", {}}};
        s.send();
        QCOMPARE(posts(server), 1);
        QVERIFY2(!bytesOf(settings).contains("sessionKeyBatches"), qPrintable(s.note()));

        auto* m = s.window->models();
        const auto source = m->onlyWithKey(m->heldSessionKeyNumber(), [] { return std::optional<QString>("planted"); });
        QVERIFY(source() == QString("planted"));
        QVERIFY(store->sessionKey()->keep("test-key-not-real-0000-second-session").ok());
        QVERIFY(!source());
    }

    // The other way round: a batch sent with the stored key is not asked about with a key that is kept for this session only.
    void storedKeyBatchIsNotAskedWithASessionKey() {
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace");
        MockHttpServer server;
        const auto store = std::make_shared<MemoryStore>();
        Session s(server, song, store, dir.filePath("settings.ini"));
        QString question;
        s.studio->setSameAccountQuestion([&question](const QString& text) {
            question = text;
            return false;
        });
        s.ready();
        QVERIFY2(s.send().contains("Sent once"), qPrintable(s.note()));
        s.press("studioBatchCollect");
        QVERIFY(question.isEmpty());
        server.requests.clear();
        QVERIFY(store->sessionKey()->keep("test-key-not-real-0000-session-account").ok());
        for (const char* button : {"studioBatchStop", "studioBatchCollect"}) {
            question.clear();
            const QString said = s.press(button);
            QVERIFY2(question.contains("the key kept for this session") && said.contains("Enter the key of the account that sent it"), qPrintable(question + said));
        }
        QVERIFY(server.requests.isEmpty() && s.canCollect());
    }

    // A batch has one note, that of the key that carried it: a session's key is no stored account, and an account's key is no session key.
    void eachBatchHasOneNote_data() {
        QTest::addColumn<QString>("with");
        for (const char* with : {"session key", "stored key", "key file"}) QTest::newRow(with) << QString(with);
    }
    void eachBatchHasOneNote() {
        QFETCH(QString, with);
        const bool session = with == "session key", file = with == "key file";
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace"), settings = dir.filePath("settings.ini");
        MockHttpServer server;
        const auto store = std::make_shared<MemoryStore>();
        Session s(server, song, store, settings);
        int asked = 0;
        s.studio->setSameAccountQuestion([&asked](const QString&) { return ++asked < 0; });
        s.ready();
        if (!with.startsWith("stored")) QVERIFY(store->sessionKey()->keep(kSessionKey).ok());
        if (file) QVERIFY(chooseFileAccount(s, dir.filePath("keys.txt")));
        QVERIFY2(s.send().contains("Sent once"), qPrintable(s.note()));
        const QString record = QFileInfo(batchFolder(song).entryList({"*.json"}, QDir::Files).value(0)).completeBaseName();
        QSettings kept(settings, QSettings::IniFormat);
        QCOMPARE(qt::batchAccount(kept, record), session ? QString() : file ? QString(kFileAccount) : QString::fromLatin1(ai::kCredentialManagerAccount));
        QVERIFY(store->sessionKey()->batchKey(record) == (session ? qt::SessionOnlyKey::BatchKey::Session : qt::SessionOnlyKey::BatchKey::None));
        const char* key = session ? kSessionKey : file ? kFileKey : kKey;
        // Its own key is used without a question, whatever is chosen meanwhile.
        if (session) QVERIFY(chooseFileAccount(s, dir.filePath("keys.txt")));
        if (file) QVERIFY(s.window->models()->switchAccount(QString::fromLatin1(ai::kCredentialManagerAccount)));
        s.press("studioBatchCollect");
        QCOMPARE(asked, 0);
        QCOMPARE(int(server.requests.size()), 2);
        for (const QByteArray& r : server.requests) QVERIFY(r.contains(key));
        endBatch(server);
        QVERIFY2(s.press("studioBatchCollect").contains("finished"), qPrintable(s.note()));
        kept.sync();
        QVERIFY(qt::batchAccount(kept, record).isEmpty() && store->sessionKey()->batchKey(record) == qt::SessionOnlyKey::BatchKey::None);  // the note goes with the batch
    }

    // The session's key hides the stored one also while an account of the key file is chosen, so the question comes then too.
    void storedKeyBatchAsksWhateverIsChosen() {
        QTemporaryDir dir;
        MockHttpServer server;
        const auto store = std::make_shared<MemoryStore>();
        Session s(server, dir.filePath("song.mgworkspace"), store, dir.filePath("settings.ini"));
        QString question;
        s.studio->setSameAccountQuestion([&question](const QString& text) {
            question = text;
            return false;
        });
        s.ready();
        QVERIFY2(s.send().contains("Sent once"), qPrintable(s.note()));
        server.requests.clear();
        QVERIFY(store->sessionKey()->keep(kSessionKey).ok());
        QVERIFY(chooseFileAccount(s, dir.filePath("keys.txt")));
        for (const char* button : {"studioBatchStop", "studioBatchCollect"}) {
            question.clear();
            const QString said = s.press(button);
            QVERIFY2(question.contains("the key kept for this session") && said.contains("stays open"), qPrintable(question + said));  // the key that would be used
        }
        QVERIFY(server.requests.isEmpty() && s.canCollect());
    }

    // Another key is entered while the batch is on its way out: it leaves with the key of its note, or not at all.
    void batchLeavesOnlyWithTheKeyOfItsNote_data() {
        QTest::addColumn<bool>("session");
        QTest::newRow("noted for the stored key, a session key comes") << false;
        QTest::newRow("noted for a session key, another one comes") << true;
    }
    void batchLeavesOnlyWithTheKeyOfItsNote() {
        QFETCH(bool, session);
        QTemporaryDir dir;
        MockHttpServer server;
        const auto store = std::make_shared<MemoryStore>();
        Session s(server, dir.filePath("song.mgworkspace"), store, dir.filePath("settings.ini"));
        s.ready();
        if (session) QVERIFY(store->sessionKey()->keep(kSessionKey).ok());
        bool entered = false;
        s.studio->setBatchSave([&](const ai::BatchRecord& r) {
            if (r.state == ai::BatchState::Saved) entered = store->sessionKey()->keep("test-key-not-real-0000-second-session").ok();
            return okStatus();
        });
        const QString said = s.send();
        QVERIFY(entered);
        QVERIFY2(!said.contains("Sent once"), qPrintable(said));
        QVERIFY(server.requests.isEmpty());
    }

    // Two batches of lost session keys: each has its own question, and a No leaves only that one alone.
    void eachOpenBatchIsAskedAbout_data() {
        QTest::addColumn<bool>("consent");
        QTest::newRow("yes to one, no to the other") << true;
        QTest::newRow("yes to one, but contacting Claude is not allowed") << false;
    }
    void eachOpenBatchIsAskedAbout() {
        QFETCH(bool, consent);
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace"), settings = dir.filePath("settings.ini");
        MockHttpServer server;
        const auto store = std::make_shared<MemoryStore>();
        store->items[qt::kClaudeCredentialTarget] = kKey;
        for (const char digit : {'c', 'd'}) {
            auto record = plantedRecord(ai::BatchState::Submitted, digit);
            record.batchId = digit == 'c' ? "msgbatch_R1" : "msgbatch_R2";
            record.destination = "http://127.0.0.1:" + std::to_string(server.port());
            QVERIFY(storeOf(song).add(record).ok());
            QVERIFY(qt::SessionOnlyKey(settings).noteBatch(QString(32, QLatin1Char(digit)), qt::SessionOnlyKey::BatchKey::Session).ok());
        }
        Session s(server, song, store, settings);
        int asked = 0;
        s.studio->setSameAccountQuestion([&asked](const QString& text) { return ++asked, text.contains("msgbatch_R1"); });
        if (!consent) s.studio->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::None; });
        s.choose();
        server.script = {{200, "OK", kAccepted, {}}, {200, "OK", kCanceling, {}}, {200, "OK", kCanceling, {}}};  // asked first, then the stop, then the state
        const QString said = s.press("studioBatchStop");
        QCOMPARE(asked, 2);
        QVERIFY2(said.contains("Nobody was asked about this batch"), qPrintable(said));
        for (const QByteArray& r : server.requests) QVERIFY(r.contains("msgbatch_R1") && !r.contains("msgbatch_R2"));
        QCOMPARE(int(server.requests.size()), consent ? 3 : 0);
        QCOMPARE(posts(server), consent ? 1 : 0);
        if (!consent) QVERIFY2(said.contains("you did not allow it"), qPrintable(said));
        QVERIFY(s.canCollect());
    }

    // Two open batches in one press, one of the stored key and one of a key-file account: each request carries the key of its own batch.
    void eachBatchUsesItsOwnKey_data() {
        QTest::addColumn<bool>("stop");
        QTest::addColumn<bool>("fileChosen");
        for (const bool stop : {false, true})
            for (const bool file : {false, true}) QTest::addRow("%s, %s chosen", stop ? "Stop" : "Get results", file ? "key file" : "stored key") << stop << file;
    }
    void eachBatchUsesItsOwnKey() {
        QFETCH(bool, stop);
        QFETCH(bool, fileChosen);
        QTemporaryDir dir;
        MockHttpServer server;
        Session s(server, dir.filePath("song.mgworkspace"), std::make_shared<MemoryStore>(), dir.filePath("settings.ini"));
        int asked = 0;
        s.studio->setSameAccountQuestion([&asked](const QString&) { return ++asked < 0; });
        const auto as2 = [](const QByteArray& body) { return QByteArray(body).replace("msgbatch_R1", "msgbatch_R2"); };
        s.ready();
        QVERIFY2(s.send().contains("Sent once"), qPrintable(s.note()));
        QVERIFY(chooseFileAccount(s, dir.filePath("keys.txt")));
        server.body = as2(kAccepted);
        QVERIFY2(s.send().contains("Sent once"), qPrintable(s.note()));
        QVERIFY(server.requests.size() == 2 && server.requests[0].contains(kKey) && server.requests[1].contains(kFileKey));
        if (!fileChosen) QVERIFY(s.window->models()->switchAccount(QString::fromLatin1(ai::kCredentialManagerAccount)));
        server.requests.clear();
        for (const QByteArray& body : {kCanceling, as2(kCanceling)})
            for (int n = 0; n < (stop ? 2 : 1); ++n) server.script << MockHttpServer::Reply{200, "OK", body, {}};  // the stop and the state, or the state
        s.press(stop ? "studioBatchStop" : "studioBatchCollect");
        QCOMPARE(asked, 0);
        QCOMPARE(int(server.requests.size()), stop ? 4 : 2);
        int first = 0;
        for (const QByteArray& r : server.requests) {
            const bool one = r.contains("msgbatch_R1");
            first += one;
            QVERIFY(one != r.contains("msgbatch_R2"));
            QVERIFY(r.contains(one ? kKey : kFileKey) && !r.contains(one ? kFileKey : kKey));
        }
        QCOMPARE(first, stop ? 2 : 1);
        QVERIFY(s.canCollect());
    }

    // While a question is open, another key comes into use: the yes was about the key before it, so nobody is contacted.
    void anotherKeyDuringAQuestion_data() {
        QTest::addColumn<QString>("change");
        QTest::addColumn<bool>("stop");
        for (const bool stop : {false, true})
            for (const char* change : {"session key, same account asked", "other account, same account asked", "session key, contact asked"})
                QTest::addRow("%s: %s", stop ? "Stop" : "Get results", change) << QString(change) << stop;
    }
    void anotherKeyDuringAQuestion() {
        QFETCH(QString, change);
        QFETCH(bool, stop);
        const bool contact = change.endsWith("contact asked");
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace"), settings = dir.filePath("settings.ini"), key(32, QLatin1Char('c'));
        MockHttpServer server;
        const auto store = std::make_shared<MemoryStore>();
        store->items[qt::kClaudeCredentialTarget] = kKey;
        auto record = plantedRecord(ai::BatchState::Submitted, 'c');
        record.batchId = "msgbatch_R1";
        record.destination = "http://127.0.0.1:" + std::to_string(server.port());
        QVERIFY(storeOf(song).add(record).ok());
        if (contact) {
            QSettings kept(settings, QSettings::IniFormat);
            QVERIFY(qt::rememberBatchAccount(kept, key, QString::fromStdString(record.created), QString::fromLatin1(ai::kCredentialManagerAccount)));
        } else {
            QVERIFY(qt::SessionOnlyKey(settings).noteBatch(key, qt::SessionOnlyKey::BatchKey::Session).ok());
        }
        Session s(server, song, store, settings);
        int changed = 0;
        const auto another = [&] {
            changed += change.startsWith("other account") ? chooseFileAccount(s, dir.filePath("keys.txt")) : store->sessionKey()->keep(kSessionKey).ok();
        };
        int asked = 0;
        s.studio->setSameAccountQuestion([&](const QString&) {
            ++asked;
            another();
            return true;
        });
        if (contact)
            s.studio->setConsentPrompter([&](const qt::ConsentRequest&) {
                another();
                return qt::ConsentScope::Session;
            });
        s.choose();
        server.body = kCanceling;
        const QString said = s.press(stop ? "studioBatchStop" : "studioBatchCollect");
        QCOMPARE(changed, 1);
        QCOMPARE(asked, contact ? 0 : 1);
        QVERIFY2(said.contains("another Claude key is in use now") && said.contains("stays open"), qPrintable(said));
        QVERIFY(server.requests.isEmpty() && s.canCollect() && onlyRecord(song).contains(stateText("submitted")));
    }

    // The settings file is torn after a batch left with the stored key. The noted account is still there: no question, its key. It is gone, or
    // only a part of a name is left that no account has: the lost note is told, and the chosen key is used only after a yes.
    void storedKeyBatchAfterDamagedSettings_data() {
        QTest::addColumn<QString>("account");
        for (const char* account : {"kept", "gone", "cut"}) QTest::newRow(account) << QString(account);
    }
    void storedKeyBatchAfterDamagedSettings() {
        QFETCH(QString, account);
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace"), settings = dir.filePath("settings.ini");
        MockHttpServer server;
        const auto store = std::make_shared<MemoryStore>();
        {
            Session s(server, song, store, settings);
            s.ready();
            QVERIFY2(s.send().contains("Sent once"), qPrintable(s.note()));
        }
        const QString record = QFileInfo(batchFolder(song).entryList({"*.json"}, QDir::Files).value(0)).completeBaseName();
        {
            QSettings kept(settings, QSettings::IniFormat);
            QCOMPARE(qt::batchAccount(kept, record), QString::fromLatin1(ai::kCredentialManagerAccount));
            if (account == "gone") qt::forgetBatchAccount(kept, record);
            if (account == "cut") QVERIFY(qt::rememberBatchAccount(kept, record, "2026-12-21T10:00:00Z", "ana@example.co"));
        }
        QFile torn(settings);
        QVERIFY(torn.open(QIODevice::WriteOnly | QIODevice::Append) && torn.write("[sess") == 5);
        torn.close();
        Session s(server, song, store, settings);
        QString question;
        bool answer = false;
        s.studio->setSameAccountQuestion([&](const QString& q) { return question = q, answer; });
        s.choose();
        server.body = kCanceling;
        for (const char* button : {"studioBatchStop", "studioBatchCollect"}) {
            server.requests.clear();
            question.clear();
            const QString said = s.press(button);
            if (account == "kept") {
                QVERIFY2(question.isEmpty() && !server.requests.isEmpty(), qPrintable(question + said));
            } else {
                QVERIFY2(question.contains("The note about the key of batch msgbatch_R1 is lost") && question.contains("the stored key"), qPrintable(question + said));
                QVERIFY2(server.requests.isEmpty() && said.contains("stays open"), qPrintable(said));
            }
            for (const QByteArray& r : server.requests) QVERIFY(r.contains(kKey));
        }
        if (account != "kept") {  // the way out: a yes reaches the batch
            answer = true;
            const QString said = s.press("studioBatchCollect");
            QVERIFY2(server.requests.size() == 1 && server.requests[0].contains(kKey) && said.contains("It is not known which account sent this batch"), qPrintable(said));
        }
        QVERIFY(s.canCollect() && onlyRecord(song).contains(stateText("submitted")));
    }

    // MG-4316 amendment 001: another key was stored under the name of the account that sent the batch.
    void replacedKeyMayBeAnotherAccount() {
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace"), settings = dir.filePath("settings.ini");
        const char* other = "test-key-not-real-0000-other-account";
        MockHttpServer server;
        Session s(server, song, std::make_shared<MemoryStore>(), settings);
        s.ready();
        QVERIFY2(s.send().contains("Sent once"), qPrintable(s.note()));
        QVERIFY(s.window->models()->saveApiKey(other));
        const MockHttpServer::Reply unknown{404, "Not Found", R"({"type":"error","error":{"type":"not_found_error","message":"no such batch"}})", {}};
        for (const char* button : {"studioBatchStop", "studioBatchCollect"}) {
            server.script = {unknown, unknown};
            const QString said = s.press(button);
            QVERIFY2(said.contains("may be another one than the key that sent it, so the batch may belong to another account"), qPrintable(said));
            QVERIFY(!said.contains(other) && s.canCollect() && onlyRecord(song).contains(stateText("submitted")));
            // While the provider knows the batch, there is no such sign.
            server.script = {{200, "OK", kCanceling, {}}, {200, "OK", kCanceling, {}}};
            QVERIFY2(!s.press(button).contains("another account"), qPrintable(s.note()));
        }
        for (const char* key : {kKey, other}) QVERIFY(!bytesOf(settings).contains(key));
    }

    // MG-4316: the account can't be noted, so the batch does not leave.
    void batchWithoutItsAccountIsNotSent() {
        QTemporaryDir dir;
        const QString settings = dir.filePath("settings.ini");
        MockHttpServer server;
        Session s(server, dir.filePath("song.mgworkspace"), std::make_shared<MemoryStore>(), settings);
        s.ready();
        s.press("studioBatchOffer");
        QVERIFY(QFile::setPermissions(settings, QFileDevice::ReadOwner));
        const QString said = s.press("studioBatchSend");
        QVERIFY(QFile::setPermissions(settings, QFileDevice::ReadOwner | QFileDevice::WriteOwner));
        QVERIFY2(said.contains("the batch record could not be saved; nothing was sent"), qPrintable(said));
        QCOMPARE(posts(server), 0);
    }

    // The note can't be written: the batch does not leave.
    void sessionKeyBatchWithoutANoteIsNotSent() {
        QTemporaryDir dir;
        const auto store = std::make_shared<MemoryStore>();
        const QString settings = dir.filePath("settings.ini");
        MockHttpServer server;
        Session s(server, dir.filePath("song.mgworkspace"), store, settings);
        QVERIFY(store->sessionKey()->keep("test-key-not-real-0000-session-account").ok());
        s.ready("3", false);
        s.press("studioBatchOffer");
        QVERIFY(QFile::setPermissions(settings, QFileDevice::ReadOwner));
        const QString said = s.press("studioBatchSend");
        QVERIFY(QFile::setPermissions(settings, QFileDevice::ReadOwner | QFileDevice::WriteOwner));
        QVERIFY2(said.contains("the batch record could not be saved; nothing was sent"), qPrintable(said));
        QCOMPARE(posts(server), 0);
    }

    // FR-011.
    void recordsStayOnThisComputer() {
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace"), archive = dir.filePath("song.mgarchive");
        MockHttpServer server;
        Session s(server, song);
        s.ready();
        QVERIFY(s.send().contains("Sent once"));
        const auto made = s.window->document()->exportArchive(archive);
        QVERIFY2(made.ok(), made.ok() ? "" : made.error().message.c_str());
        const QByteArray bytes = bytesOf(archive);
        QVERIFY(bytes.contains("mgarchive.json"));
        QVERIFY(!bytes.contains("msgbatch_R1") && !bytes.contains(ai::kBatchRecordSchema));
    }

    // US2; the planted record is what a stop between saving and the answer leaves behind.
    void savedOnlyIsUncertain() {
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace");
        QVERIFY(storeOf(song).add(plantedRecord(ai::BatchState::Saved, 'a')).ok());
        MockHttpServer server;
        {
            Session s(server, song);
            QVERIFY2(s.note().contains("not known whether the provider took 1") && s.note().contains("not sent again"), qPrintable(s.note()));
            QVERIFY(!s.canCollect() && !s.button("studioBatchSend")->isEnabled());
            QVERIFY(s.studio->collectBatches().contains("no open batch"));
            QVERIFY(s.studio->sendBatch().contains("Nothing was sent"));
            QCOMPARE(server.connections, 0);
            QVERIFY2(s.studio->costText().contains("known cost 0.000720"), qPrintable(s.studio->costText()));
            QVERIFY(onlyRecord(song).contains(stateText("uncertain")));
        }
        Session again(server, song);
        QVERIFY(again.note().contains("not known whether the provider took 1"));
        QVERIFY2(!again.studio->costText().contains("0.000720"), qPrintable(again.studio->costText()));  // booked by the session before
        QCOMPARE(server.connections, 0);

        // Read-only: shown and counted, the file unchanged, and nothing can be sent from it.
        const QString locked = dir.filePath("locked.mgworkspace");
        QVERIFY(storeOf(locked).add(plantedRecord(ai::BatchState::Saved, 'b')).ok());
        const QByteArray before = onlyRecord(locked);
        Session reader(server, dir.filePath("reader.mgworkspace"));  // a check at Claude needs a song folder (MG-4707, ruling 369)
        reader.ready();
        const int connections = server.connections;
        reader.studio->setSongFolder(locked, true);
        QVERIFY(reader.note().contains("not known whether the provider took 1"));
        QVERIFY2(reader.send().contains("no place to keep the batch record"), qPrintable(reader.note()));
        QCOMPARE(onlyRecord(locked), before);
        QCOMPARE(server.connections, connections);
    }

    // The same with a route that would take a batch: the window above starts offline, which alone could hide a send.
    void savedOnlyIsNeverSubmitted() {
        test::batch::MockRoute route;
        ai::BudgetLedger ledger;
        std::vector<ai::BatchRecord> saved;
        ai::BatchSender sender(route, [](const std::string&) { return test::batch::ready(); }, test::batch::prices(), ai::PrivacyPolicy{},
                               [&saved](const ai::BatchRecord& r) {
                                   saved.push_back(r);
                                   return okStatus();
                               },
                               ledger);
        const auto record = plantedRecord(ai::BatchState::Saved, 'e');
        QVERIFY(sender.resume(record) == ai::BatchState::Uncertain);
        QCOMPARE(route.submissions, 0);
        QVERIFY(saved.size() == 1 && saved[0].state == ai::BatchState::Uncertain);
        QCOMPARE(ledger.totals().requestsSent, 1);
        QCOMPARE(ledger.totals().knownCost, 0.00072);
        QVERIFY(sender.openBatches().empty());
    }

    // MG-4948, with real files: a folder in the place of the record's file makes every write fail.
    void recordFileOfAStoppedBatch() {
        const QByteArray canceled = R"({"custom_id":"status-check","result":{"type":"canceled"}})";
        const auto scriptStop = [&](MockHttpServer& server) {
            endBatch(server);
            server.script.back().body = canceled + "\n";
            server.script.prepend({200, "OK", R"({"id":"msgbatch_R1","type":"message_batch","processing_status":"canceling","results_url":null})", {}});
        };
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace");
        MockHttpServer server;
        QByteArray submitted;
        QString file;
        {
            Session s(server, song);
            s.ready();
            QVERIFY2(s.send().contains("Sent once"), qPrintable(s.note()));
            submitted = onlyRecord(song);
            const QString name = batchFolder(song).entryList({"*.json"}, QDir::Files).front();
            file = batchFolder(song).filePath(name);
            QVERIFY(QFile::remove(file) && QDir().mkpath(file + "/x"));
            scriptStop(server);
            const QString said = s.press("studioBatchStop");
            QVERIFY2(said.contains("was stopped") && said.contains("could not be saved: batches/" + name), qPrintable(said));
            s.studio->setSongFolder(song, false);  // still failing: still named, the folder untouched
            QVERIFY(QDir(file + "/x").exists());
        }
        // Closed before the record could be saved; the file as it was: open again, nothing is sent.
        QVERIFY(QDir(file).removeRecursively());
        {
            QFile f(file);
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write(submitted) == submitted.size());
        }
        server.requests.clear();
        {
            Session s(server, song);
            QVERIFY2(s.canCollect() && s.note().contains("A batch is with the provider"), qPrintable(s.note()));
            QCOMPARE(posts(server), 0);
            s.ready();
            // The write fails once, then works: the next change of the song writes the record.
            QVERIFY(QFile::remove(file) && QDir().mkpath(file + "/x"));
            scriptStop(server);
            QVERIFY2(s.press("studioBatchStop").contains("could not be saved"), qPrintable(s.note()));
            QVERIFY(QDir(file).removeRecursively());
            s.studio->setSongFolder(song, false);
            QVERIFY2(onlyRecord(song).contains(stateText("cancelled")), onlyRecord(song).constData());
            const auto kept = storeOf(song).load();
            QVERIFY(kept.damaged.empty() && kept.records.size() == 1);
            QCOMPARE(onlyRecord(song), QByteArray::fromStdString(kept.records[0].toJson().dump()) + "\n");

            // A deleted file is written as a new one.
            server.body = kAccepted;
            QVERIFY(QFile::remove(file));
            QVERIFY2(s.send().contains("Sent once"), qPrintable(s.note()));
            const QString next = batchFolder(song).filePath(batchFolder(song).entryList({"*.json"}, QDir::Files).front());
            QVERIFY(QFile::remove(next));
            scriptStop(server);
            QVERIFY2(!s.press("studioBatchStop").contains("could not be saved"), qPrintable(s.note()));
            QVERIFY(onlyRecord(song).contains(stateText("cancelled")));

            // A song folder that is gone is not made again.
            const QString gone = dir.filePath("gone.mgworkspace");
            QVERIFY(QDir().mkpath(gone));
            s.studio->setSongFolder(gone, false);
            QVERIFY2(s.send().contains("Sent once"), qPrintable(s.note()));
            QVERIFY(QDir(gone).removeRecursively());
            scriptStop(server);
            QVERIFY2(s.press("studioBatchStop").contains("could not be saved"), qPrintable(s.note()));
            QVERIFY(!QDir(gone).exists());
        }
        QVERIFY(!QDir(dir.filePath("gone.mgworkspace")).exists());

        // Closing the window is the last try.
        const QString late = dir.filePath("late.mgworkspace");
        QVERIFY(QDir().mkpath(late));
        {
            // MG-4707 ruling 369: a Claude request waits while the window's song has no folder, so the window has a song of its own.
            Session s(server, dir.filePath("window.mgworkspace"));
            s.ready();
            s.studio->setSongFolder(late, false);
            QVERIFY2(s.send().contains("Sent once"), qPrintable(s.note()));
            const QString record = batchFolder(late).filePath(batchFolder(late).entryList({"*.json"}, QDir::Files).front());
            QVERIFY(QFile::remove(record) && QDir().mkpath(record + "/x"));
            scriptStop(server);
            QVERIFY2(s.press("studioBatchStop").contains("could not be saved"), qPrintable(s.note()));
            QVERIFY(QDir(record).removeRecursively() && onlyRecord(late).isEmpty());
        }
        QVERIFY(onlyRecord(late).contains(stateText("cancelled")));
    }

    // MG-4948 FR-010: a "submitted" that was written late does not replace the "finished" of another window.
    void aLateStateDoesNotReopenAClosedBatch() {
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace");
        QVERIFY(QDir().mkpath(song));
        const auto store = storeOf(song);
        const auto record = [](ai::BatchState state, char digit) {
            auto r = plantedRecord(state, digit);
            if (state != ai::BatchState::Saved) r.batchId = "msgbatch_R1";
            return r;
        };
        for (const auto closed : {ai::BatchState::Finished, ai::BatchState::Cancelled, ai::BatchState::Refused}) {
            const char digit = closed == ai::BatchState::Finished ? 'a' : closed == ai::BatchState::Cancelled ? 'b' : 'c';
            QVERIFY(store.add(record(closed, digit)).ok());
            for (const auto open : {ai::BatchState::Saved, ai::BatchState::Submitted, ai::BatchState::Uncertain})
                QVERIFY(store.update(record(open, digit)).ok());
            const auto kept = store.load();
            QVERIFY(kept.damaged.empty() && kept.records.size() == 1);
            QVERIFY(kept.records[0].state == closed);
            QVERIFY(QDir(batchFolder(song)).removeRecursively());
        }
        QVERIFY(store.add(record(ai::BatchState::Submitted, 'd')).ok());  // the usual way stays
        QVERIFY(store.update(record(ai::BatchState::Finished, 'd')).ok());
        QVERIFY(store.load().records.front().state == ai::BatchState::Finished);
    }

    // US3, and the store's own refusals (FR-009).
    void damagedRecordIsNamed() {
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace");
        const auto store = storeOf(song);
        auto good = plantedRecord(ai::BatchState::Submitted, 'c');
        good.batchId = "msgbatch_R1";
        QVERIFY(store.add(good).ok());
        QCOMPARE(store.add(good).error().code, std::string("ws.batch.exists"));
        QCOMPARE(store.update(plantedRecord(ai::BatchState::Saved, 'd')).error().code, std::string("ws.batch.missing"));
        QCOMPARE(storeOf(song, false).update(good).error().code, std::string("ws.batch.read_only"));
        auto nameless = good;
        nameless.batchId.clear();
        QCOMPARE(store.update(nameless).error().code, std::string("ws.batch.invalid"));
        QCOMPARE(store.load().records.size(), std::size_t(1));

        const QByteArray half = onlyRecord(song).left(60);
        const QString broken = batchFolder(song).filePath("broken.json"), leftover = batchFolder(song).filePath(".x.json.1-2.tmp");
        for (const QString& name : {broken, leftover}) {
            QFile f(name);
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write(half) == half.size());
        }
        MockHttpServer server;
        Session s(server, song);
        QVERIFY2(s.note().contains("broken.json") && !s.note().contains(".x.json") && s.note().contains("A batch is with the provider"), qPrintable(s.note()));
        QVERIFY(s.canCollect());
        QCOMPARE(server.connections, 0);
        s.ready();
        QVERIFY2(s.press("studioBatchOffer").contains("broken.json"), qPrintable(s.note()));
        QVERIFY(!s.button("studioBatchSend")->isEnabled());
        QCOMPARE(posts(server), 0);
        QCOMPARE(bytesOf(broken), half);
    }
};

MG_QTEST_MAIN(test_batch_resume, TestBatchResume)
#include "test_batch_resume.moc"
