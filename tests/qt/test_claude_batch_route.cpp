// MG-3801 (CAP-0044, AC-1 to AC-3): the live batch route against stand-in servers on 127.0.0.1. Nothing here reaches a
// provider, and the key is planted.
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>
#include <memory>

#include "../core_standalone/batch_send_cases.h"
#include "../support/mock_http_server.h"
#include "midigenesis/qt/claude_batch.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using mgtest::MockHttpServer;
using ai::BatchState;
using test::batch::item;

namespace {
const char* kKey = "test-key-not-real-0000-batch-route";
const char* kBatch = "msgbatch_01A";
const QByteArray kAccepted = R"({"id":"msgbatch_01A","type":"message_batch","processing_status":"in_progress","results_url":null})";
const QString kResultsPath = "/v1/messages/batches/msgbatch_01A/results";

QString baseOf(const MockHttpServer& s) { return QString("http://127.0.0.1:%1").arg(s.port()); }
QByteArray ended(const QString& resultsUrl) {
    return R"({"id":"msgbatch_01A","type":"message_batch","processing_status":"ended","results_url":")" + resultsUrl.toUtf8() + "\"}";
}
QByteArray ownResults(const MockHttpServer& s) { return ended(baseOf(s) + kResultsPath); }
MockHttpServer::Reply ok(const QByteArray& body) { return {200, "OK", body, {}}; }

QByteArray line(const QByteArray& name, const QByteArray& result) { return "{\"custom_id\":\"" + name + "\",\"result\":" + result + "}\n"; }
QByteArray succeeded(const QByteArray& name, const QByteArray& text, int in = 40, int out = 20) {
    return line(name, R"({"type":"succeeded","message":{"id":"m","type":"message","role":"assistant","model":"m","content":[{"type":"text","text":")" + text +
                          R"("}],"stop_reason":"end_turn","usage":{"input_tokens":)" + QByteArray::number(in) + ",\"output_tokens\":" + QByteArray::number(out) + "}}}");
}

// Takes the whole submission and closes without an answer.
class ClosingServer : public QObject {
public:
    QTcpServer server;
    int received = 0;
    ClosingServer() {
        server.listen(QHostAddress::LocalHost, 0);
        ai::registerPlantedStandInPort(server.serverPort());
        connect(&server, &QTcpServer::newConnection, this, [this] {
            while (auto* s = server.nextPendingConnection()) {
                auto buf = std::make_shared<QByteArray>();
                connect(s, &QTcpSocket::readyRead, s, [this, s, buf] {
                    *buf += s->readAll();
                    if (!buf->endsWith("}]}")) return;  // not yet the end of the batch body
                    ++received;
                    s->disconnectFromHost();
                });
            }
        });
    }
};

// The sender with every condition met, the live route and one stand-in.
struct Bench {
    qt::ClaudeConfig cfg;
    qt::ClaudeBatchRoute route;
    ai::BudgetLedger ledger;
    std::vector<ai::BatchRecord> saved;
    ai::BatchSender sender;
    std::vector<ai::BatchItem> items{item("a", "first"), item("b", "second")};

    explicit Bench(const QString& base, qint64 maxResults = qt::kMaxBatchResultsBytes)
        : route({}, maxResults),
          sender(route, [](const std::string&) { return test::batch::ready(); }, test::batch::prices(), ai::PrivacyPolicy{},
                 [this](const ai::BatchRecord& r) {
                     saved.push_back(r);
                     return okStatus();
                 },
                 ledger) {
        cfg.baseUrl = base;
        cfg.model = "m";
        cfg.timeoutMs = 3000;
        cfg.network.mode = qt::NetworkMode::LocalOnly;
        cfg.credential = [] { return std::optional<QString>(kKey); };
        cfg.consent = [] { return true; };
        route.setConfig(cfg);
    }
    int accepted() {
        const auto o = sender.offer(items);
        return sender.accept(o.id) ? o.id : 0;
    }
    ai::BatchSendResult send() { return sender.send(accepted(), items); }
    ai::BatchCollected collect() { return sender.collect(kBatch); }
};

bool holdsKey(const std::string& s) { return s.find(kKey) != std::string::npos; }
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }
int posts(const MockHttpServer& s) {
    int n = 0;
    for (const auto& r : s.requests) n += r.startsWith("POST");
    return n;
}
}  // namespace

class TestClaudeBatchRoute : public QObject {
    Q_OBJECT
private slots:
    // US1 scenarios 1 and 2.
    void oneSubmission() {
        MockHttpServer server;
        server.body = kAccepted;
        Bench b(baseOf(server));
        const auto offer = b.sender.offer(b.items);
        QVERIFY(offer.allowed);
        QVERIFY(!b.sender.send(offer.id, b.items).ok);  // not accepted
        QCOMPARE(server.connections, 0);
        QVERIFY(b.sender.accept(offer.id));
        const auto r = b.sender.send(offer.id, b.items);
        QVERIFY2(r.ok, r.message.c_str());
        QCOMPARE(r.record.batchId, std::string(kBatch));
        QVERIFY(r.record.state == BatchState::Submitted);
        QCOMPARE(server.requests.size(), 1);
        QVERIFY(server.lastRequest.startsWith("POST /v1/messages/batches HTTP/1.1"));
        QCOMPARE(server.lastHeader("authorization"), QByteArray("Bearer ") + kKey);
        QCOMPARE(server.lastHeader("anthropic-version"), QByteArray(qt::kAnthropicApiVersion));
        const QJsonArray sent = QJsonDocument::fromJson(server.lastBody()).object()["requests"].toArray();
        QCOMPARE(sent.size(), 2);
        for (int i = 0; i < 2; ++i) {
            const auto& mine = b.items[static_cast<std::size_t>(i)];
            const QJsonObject o = sent[i].toObject();
            QCOMPARE(o["custom_id"].toString().toStdString(), mine.name);
            QCOMPARE(QJsonDocument(o["params"].toObject()).toJson(QJsonDocument::Compact), qt::buildMessagesBody(mine.request, "m"));
        }
        // The preview shows the bytes that were sent.
        const auto pv = qt::previewClaudeBatchPayload(b.cfg, b.items, ai::PrivacyPolicy{});
        QCOMPARE(pv.body, server.lastBody());
        QVERIFY(pv.url.endsWith("/v1/messages/batches") && pv.decision.allowed);
        for (int again = 0; again < 2; ++again) QCOMPARE(b.sender.send(offer.id, b.items).code, std::string(ai::kBatchOfferUsedCode));
        QCOMPARE(server.connections, 1);
        for (const auto& rec : b.saved) QVERIFY(!holdsKey(rec.toJson().dump()));
    }

    // US1 scenario 3.
    void redirectIsNotFollowed() {
        MockHttpServer first, second;
        second.body = kAccepted;
        first.status = 307;
        first.reason = "Temporary Redirect";
        first.extraHeaders = "Location: " + baseOf(second).toUtf8() + "/v1/messages/batches\r\n";
        Bench b(baseOf(first));
        QVERIFY(!b.send().ok);
        QCOMPARE(first.requests.size(), 1);
        QCOMPARE(second.connections, 0);
    }

    // US1 scenario 5: a refused permission is a definite no; the server's echo of the key is wiped. (Before MG-5240 a 400 from this
    // address was one too.)
    void requestErrorIsRefused() {
        MockHttpServer server;
        server.status = 403;
        server.reason = "Forbidden";
        server.body = QByteArray(R"({"type":"error","error":{"type":"permission_error","message":"bad )") + kKey + "\"}}";
        Bench b(baseOf(server));
        const auto r = b.send();
        QCOMPARE(r.code, std::string(ai::kBatchRefusedCode));
        QVERIFY2(has(r.message, "bad") && !holdsKey(r.message), r.message.c_str());
        QVERIFY(r.record.state == BatchState::Refused);
        QCOMPARE(b.ledger.totals().attempts, 0);
        QCOMPARE(server.requests.size(), 1);
        // The rest of the closed list (ruling 458): each says that no batch was made.
        for (const int status : {401, 402, 404, 413, 429}) {
            MockHttpServer other;
            other.status = status;
            other.body = R"({"type":"error","error":{"type":"invented_error","message":"no"}})";
            Bench c(baseOf(other));
            const auto no = c.send();
            const QByteArray label = QByteArray::number(status);
            QVERIFY2(no.code == ai::kBatchRefusedCode && no.record.state == BatchState::Refused, label.constData());
            QVERIFY2(c.ledger.totals().attempts == 0 && other.requests.size() == 1, label.constData());
        }
    }

    // US1 scenario 4: refused with the reason, and no connection.
    void refusedBeforeConnecting() {
        const std::vector<std::pair<std::string, std::function<void(qt::ClaudeConfig&)>>> cases = {
            {"net.offline", [](qt::ClaudeConfig& c) { c.network.mode = qt::NetworkMode::Offline; }},
            {"net.", [](qt::ClaudeConfig& c) { c.baseUrl = "https://not-allowed.example.invalid"; }},
            {"net.", [](qt::ClaudeConfig& c) { c.baseUrl = "http://api.anthropic.com"; }},
            {"consent.required", [](qt::ClaudeConfig& c) { c.consent = [] { return false; }; }},
            {"consent.required", [](qt::ClaudeConfig& c) { c.consent = {}; }},
            {"claude.credential_missing", [](qt::ClaudeConfig& c) { c.credential = [] { return std::optional<QString>(); }; }},
            {"claude.model_missing", [](qt::ClaudeConfig& c) { c.model = "another-model"; }},
            {"payload.not_approved", [](qt::ClaudeConfig& c) { c.payloadGate = qt::payloadGateFor(std::make_shared<qt::PayloadApproval>()); }},
        };
        for (const auto& [reason, change] : cases) {
            MockHttpServer server;
            server.body = kAccepted;
            Bench b(baseOf(server));
            change(b.cfg);
            b.route.setConfig(b.cfg);
            const auto r = b.send();
            QCOMPARE(r.code, std::string(ai::kBatchRefusedCode));
            QVERIFY2(has(r.message, reason), (reason + " in: " + r.message).c_str());
            QCOMPARE(server.connections, 0);
            QCOMPARE(b.ledger.totals().attempts, 0);
        }
        // Consent is asked before the key is read.
        MockHttpServer server;
        Bench b(baseOf(server));
        int keyReads = 0;
        b.cfg.consent = [] { return false; };
        b.cfg.credential = [&keyReads] {
            ++keyReads;
            return std::optional<QString>(kKey);
        };
        b.route.setConfig(b.cfg);
        QVERIFY(!b.send().ok);
        QCOMPARE(keyReads, 0);
    }

    // US2: every unclear end is uncertain, booked at the worst case, and never sent again.
    void uncertainIsNotResent() {
        const auto expectUncertain = [](Bench& b, const std::function<int()>& received, const char* what) {
            const int id = b.accepted();
            const auto r = b.sender.send(id, b.items);
            QVERIFY2(r.code == ai::kBatchUncertainCode && r.record.state == BatchState::Uncertain, (std::string(what) + ": " + r.message).c_str());
            QVERIFY2(!holdsKey(r.message), what);
            QCOMPARE(b.ledger.totals().requestsSent, 2);
            QVERIFY(b.ledger.totals().knownCost > 0);
            QCOMPARE(b.ledger.totals().outputTokens, std::int64_t(200));
            for (int again = 0; again < 2; ++again) QCOMPARE(b.sender.send(id, b.items).code, std::string(ai::kBatchUncertainCode));
            QTest::qWait(50);
            QVERIFY2(received() == 1, what);
        };
        {
            ClosingServer server;
            Bench b(QString("http://127.0.0.1:%1").arg(server.server.serverPort()));
            expectUncertain(b, [&] { return server.received; }, "closed without an answer");
        }
        {
            MockHttpServer server;
            server.silent = true;
            Bench b(baseOf(server));
            b.cfg.timeoutMs = 400;
            b.route.setConfig(b.cfg);
            expectUncertain(b, [&] { return static_cast<int>(server.requests.size()); }, "no answer");
        }
        struct Reply {
            int status;
            QByteArray body;
            const char* what;
        };
        const std::vector<Reply> replies = {{200, "not json", "unreadable"},
                                            {200, R"({"type":"message_batch"})", "no name"},
                                            {200, R"({"type":"message_batch","id":"../../v1/keys"})", "a name that is no name"},
                                            {200, kAccepted + QByteArray(int(qt::kMaxBatchStatusBytes), ' '), "too large"},
                                            {500, R"({"type":"error","error":{"type":"api_error","message":"x"}})", "server error"},
                                            {529, "", "overloaded"},
                                            {408, "", "time-out answer"},
                                            // MG-5240, ruling 458: these don't say that no batch was made.
                                            {400, R"({"type":"error","error":{"type":"invalid_request_error","message":"x"}})", "a plain 400 from this address"},
                                            {409, "", "conflict"},
                                            {422, "", "unprocessable"},
                                            {499, "", "client closed"},
                                            {520, "", "unknown status"},
                                            {302, "", "redirect"}};
        for (const auto& reply : replies) {
            MockHttpServer server;
            server.status = reply.status;
            server.body = reply.body;
            Bench b(baseOf(server));
            expectUncertain(b, [&] { return static_cast<int>(server.requests.size()); }, reply.what);
        }
    }

    // US3 scenarios 1, 2 and 6.
    void resultsByName() {
        MockHttpServer server;
        server.body = kAccepted;
        Bench b(baseOf(server));
        b.items = {item("a", "1"), item("b", "2"), item("c", "3"), item("d", "4"), item("e", "5")};
        QVERIFY(b.send().ok);
        auto c = b.collect();
        QVERIFY(c.pending && c.ok);
        QCOMPARE(b.ledger.totals().attempts, 0);
        QCOMPARE(b.sender.openWorst().requestsSent, 5);
        QCOMPARE(server.requests.size(), 2);
        QVERIFY(server.lastRequest.startsWith("GET /v1/messages/batches/msgbatch_01A HTTP/1.1"));

        server.script = {ok(ownResults(server)),
                         ok(succeeded("c", "third", 7, 3) +
                            line("b", R"({"type":"errored","error":{"type":"error","error":{"type":"invalid_request_error","message":"no such tool"}}})") +
                            line("d", R"({"type":"expired"})") + line("e", R"({"type":"canceled"})") +
                            succeeded("a", QByteArray("first of ") + kKey, 11, 5))};
        c = b.collect();
        QVERIFY2(c.ok && !c.pending, c.message.c_str());
        QVERIFY(server.lastRequest.startsWith("GET /v1/messages/batches/msgbatch_01A/results HTTP/1.1"));
        QCOMPARE(c.items.size(), std::size_t(5));
        QVERIFY(c.items[0].response.ok);
        QCOMPARE(c.items[0].response.text, std::string("first of [REDACTED]"));
        QVERIFY(!c.items[1].response.ok && has(c.items[1].response.failure.message, "no such tool"));
        QVERIFY(c.items[2].response.ok);
        QCOMPARE(c.items[2].response.text, std::string("third"));
        QCOMPARE(c.items[3].response.failure.code, std::string("batch.expired"));
        QCOMPARE(c.items[4].response.failure.code, std::string("batch.canceled"));
        const auto& booked = b.ledger.attempts();
        QCOMPARE(booked.size(), std::size_t(5));
        QCOMPARE(booked[0].chargedInput, std::int64_t(11));
        QCOMPARE(booked[1].chargedOutput, std::int64_t(100));  // MG-5240: only Claude's own address promises that it isn't billed
        QVERIFY(booked[1].cost.amount > 0);
        QCOMPARE(booked[2].chargedOutput, std::int64_t(3));
        QCOMPARE(booked[3].chargedOutput, std::int64_t(100));  // worst case
        QCOMPARE(b.sender.openWorst().requestsSent, 0);
        QCOMPARE(posts(server), 1);  // everything after the submission was a read
        // The route's stop request goes to the same address, and only for a usable name.
        (void)b.route.cancel(kBatch);
        QVERIFY(server.lastRequest.startsWith("POST /v1/messages/batches/msgbatch_01A/cancel HTTP/1.1"));
        const auto before = server.requests.size();
        QVERIFY(b.route.cancel("../../keys").outcome == ai::BatchStopReply::Outcome::NotSent);  // MG-4316
        QCOMPARE(server.requests.size(), before);
    }

    // MG-5240: Claude's own address is known by the address alone.
    void claudeAddress() {
        for (const char* url : {"https://api.anthropic.com", "https://api.anthropic.com/v1/messages", "https://api.anthropic.com:443", "https://API.Anthropic.COM", "https://api.anthropic.com./v1"})
            QVERIFY2(qt::isClaudeAddress(url), url);
        for (const char* url : {"http://api.anthropic.com", "https://api.anthropic.com:8443", "https://api.anthropic.com.example.invalid", "https://api.anthropic.com@example.invalid",
                                "https://user@api.anthropic.com", "https://example.invalid/api.anthropic.com", "https://127.0.0.1", "api.anthropic.com", ""})
            QVERIFY2(!qt::isClaudeAddress(url), url);
    }

    // MG-5240: which failures are marked as known to be free, for each address.
    void knownFreeMark() {
        const QString own = "https://api.anthropic.com/v1/messages", other = "https://example.invalid/v1/messages";
        const auto marked = [](int status, const char* message, const QString& url) {
            const QByteArray body = QByteArray(R"({"type":"error","error":{"type":"invalid_request_error","message":")") + message + "\"}}";
            auto f = qt::parseMessagesError(status, body, {}, {});
            qt::markKnownFree(f, url);
            return f.knownFree;
        };
        QVERIFY(marked(400, "messages: field required", own) && !marked(400, "messages: field required", other));
        QVERIFY(marked(400, "larger than the context window", other));
        for (const char* words : {"prompt is too long", "the request took too long"}) QVERIFY2(!marked(400, words, other), words);
        for (const int status : {409, 413, 422, 500, 529}) QVERIFY(!marked(status, "larger than the context window", own));
        // The results of a batch: a failed one is free at Claude's own address, whatever its error; a cancelled or expired one never.
        const auto item = [](const char* result, const QString& url) { return qt::batchItemResponse(QJsonDocument::fromJson(result).object(), url).failure; };
        const char* failedItem = R"({"type":"errored","error":{"type":"error","error":{"type":"api_error","message":"x"}}})";
        QVERIFY(item(failedItem, own).knownFree && !item(failedItem, other).knownFree);
        QCOMPARE(item(failedItem, own).httpStatus, 500);
        // FR-016: a failed request of a batch can name its usage too.
        const auto counted = qt::batchItemResponse(
            QJsonDocument::fromJson(R"({"type":"errored","error":{"type":"error","error":{"type":"api_error","message":"x"},"usage":{"input_tokens":5,"output_tokens":7}}})").object(), other);
        QVERIFY(!counted.ok && !counted.usage.reported && counted.usage.inputTokens == 5 && counted.usage.outputTokens == 7);
        for (const char* result : {R"({"type":"canceled"})", R"({"type":"expired"})", R"({"type":"new"})"}) QVERIFY2(!item(result, own).knownFree, result);
    }

    // MG-5240 SC-011, ruling 458: the table of MG-5240 for a submission that wasn't accepted, for both kinds of address.
    void submissionNotTaken() {
        for (const bool own : {true, false})
            for (const int status : {400, 401, 402, 403, 404, 408, 409, 413, 422, 424, 429, 498, 499, 500, 502, 503, 504, 520, 529}) {
                auto f = qt::parseMessagesError(status, {}, {}, {});
                qt::markKnownFree(f, own ? "https://api.anthropic.com/v1/messages/batches" : "https://example.invalid/v1/messages/batches");
                const bool free = status == 401 || status == 402 || status == 403 || status == 404 || status == 413 || status == 429 || (own && status == 400);
                QVERIFY2(qt::batchNotTaken(true, f) == free, qPrintable(QString::number(status) + (own ? " from Claude's own address" : " from another address")));
            }
        QVERIFY(qt::batchNotTaken(false, std::nullopt));  // nothing had left
        QVERIFY(!qt::batchNotTaken(true, std::nullopt));
        // An answer that was too large to read had an HTTP status of its own; nothing says that no batch was made.
        QVERIFY(!qt::batchNotTaken(true, ai::makeFailure(ai::FailureKind::LimitExceeded, "response.oversized", "too large")));
        QVERIFY(!qt::batchNotTaken(true, ai::makeFailure(ai::FailureKind::LimitExceeded, "net.other", "no status")));
    }

    // US3 scenarios 4 and 5: unusable results are left alone, and asking again later works.
    void damagedResults() {
        QByteArray many;
        for (int i = 0; i <= int(ai::kMaxBatchRequests); ++i) many += succeeded("n" + QByteArray::number(i), "x");
        const QByteArray good = succeeded("a", "one") + succeeded("b", "two");
        struct Case {
            QByteArray lines;
            const char* reason;
            qint64 limit;
        };
        const std::vector<Case> cases = {{good + QByteArray(4096, ' '), "too large", 4096},
                                         {line("a", "7"), "cannot be read", 4096},
                                         {succeeded("a", "one") + "{\"custom_id\":\"b\",\"resu", "cannot be read", 4096},
                                         {many, "more results", qt::kMaxBatchResultsBytes},
                                         {succeeded("x", "?"), "none of them is used", 4096},
                                         {succeeded("a", "1") + succeeded("a", "2"), "none of them is used", 4096}};
        for (const Case& bad : cases) {
            MockHttpServer server;
            Bench b(baseOf(server), bad.limit);
            server.script = {ok(kAccepted), ok(ownResults(server)), ok(bad.lines)};
            QVERIFY(b.send().ok);
            auto c = b.collect();
            QVERIFY2(!c.ok && c.items.empty() && has(c.message, bad.reason), (std::string(bad.reason) + " in: " + c.message).c_str());
            QVERIFY(b.ledger.attempts().empty());
            QCOMPARE(b.sender.openBatches().size(), std::size_t(1));
            server.script = {ok(ownResults(server)), ok(good)};
            c = b.collect();
            QVERIFY2(c.ok && !c.pending, c.message.c_str());
            QCOMPARE(c.items[1].response.text, std::string("two"));
            QCOMPARE(posts(server), 1);
        }
    }

    // US3 scenario 3: the address in the answer is compared, never contacted.
    void otherAddress() {
        MockHttpServer planted, server;
        planted.body = succeeded("a", "planted") + succeeded("b", "planted");
        const QString port = QString::number(server.port());
        const QStringList addresses = {baseOf(planted) + kResultsPath,
                                       QString("http://127.0.0.1:%1@127.0.0.1:%2").arg(port).arg(planted.port()) + kResultsPath,
                                       "http://user@127.0.0.1:" + port + kResultsPath,
                                       "https://127.0.0.1:" + port + kResultsPath,
                                       "http://localhost:" + port + kResultsPath,
                                       "https://results.example.invalid" + kResultsPath,
                                       kResultsPath,
                                       ""};
        for (const QString& address : addresses) {
            Bench b(baseOf(server));
            server.requests.clear();
            server.script = {ok(kAccepted), ok(ended(address))};
            QVERIFY(b.send().ok);
            const auto c = b.collect();
            QVERIFY2(!c.ok && c.pending && c.items.empty(), qPrintable(address));
            QVERIFY2(has(c.message, "batch.results_address"), c.message.c_str());
            QCOMPARE(server.requests.size(), 2);  // the submission and the status; no results were read
            QCOMPARE(b.sender.openBatches().size(), std::size_t(1));
            QVERIFY(b.ledger.attempts().empty());
        }
        // A status or results answer that redirects is not followed either.
        for (const bool atResults : {false, true}) {
            Bench b(baseOf(server));
            server.script = {ok(kAccepted)};
            if (atResults) server.script.append(ok(ownResults(server)));
            server.script.append({302, "Found", "", "Location: " + baseOf(planted).toUtf8() + "\r\n"});
            QVERIFY(b.send().ok);
            QVERIFY(b.collect().pending);
        }
        QCOMPARE(planted.connections, 0);
    }

    // MG-4316: only an answer that names a begun stop counts as accepted; a request error is a refusal; every other end is not known.
    void stopAnswers() {
        using Outcome = ai::BatchStopReply::Outcome;
        const QByteArray begun = R"("cancel_initiated_at":"2026-12-23T14:05:00Z")";
        const auto batch = [](const QByteArray& status, const QByteArray& more = {}) {
            // An ordinary string: with a raw one moc miscounts the braces here and finds no test class.
            return "{\"id\":\"msgbatch_01A\",\"type\":\"message_batch\",\"processing_status\":\"" + status + "\"" + (more.isEmpty() ? QByteArray() : "," + more) + "}";
        };
        struct Case {
            const char* what;
            int status;
            QByteArray body;
            Outcome outcome;
            const char* reason;
        };
        const std::vector<Case> cases = {
            {"stopping", 200, batch("canceling"), Outcome::Accepted, ""},
            {"ended after the stop", 200, batch("ended", begun), Outcome::Accepted, ""},
            {"had ended", 200, batch("ended", R"("cancel_initiated_at":null)"), Outcome::Refused, "already ended"},
            {"no word of a stop", 200, batch("in_progress"), Outcome::Unknown, "does not say"},
            {"another batch", 200, R"({"id":"msgbatch_01B","processing_status":"canceling"})", Outcome::Unknown, "this batch"},
            {"unreadable", 200, "not json", Outcome::Unknown, "batch.answer"},
            {"request error", 400, R"({"type":"error","error":{"type":"invalid_request_error","message":"cannot be canceled"}})", Outcome::Refused, "cannot be canceled"},
            {"not found", 404, R"({"type":"error","error":{"type":"not_found_error","message":"no such batch"}})", Outcome::Refused, "no such batch"},
            {"time-out answer", 408, "", Outcome::Unknown, ""},
            {"server error", 500, "", Outcome::Unknown, ""},
            {"overloaded", 529, "", Outcome::Unknown, ""},
        };
        for (const Case& c : cases) {
            MockHttpServer server;
            Bench b(baseOf(server));
            server.script = {{c.status, "Test", c.body, {}}};
            const auto r = b.route.cancel(kBatch);
            QVERIFY2(r.outcome == c.outcome && has(r.reason, c.reason), (std::string(c.what) + ": " + r.reason).c_str());
            QVERIFY2(r.reason.empty() == (r.outcome == Outcome::Accepted), c.what);
            QCOMPARE(server.requests.size(), 1);  // asked once, whatever the answer
            QVERIFY(server.lastRequest.startsWith("POST /v1/messages/batches/msgbatch_01A/cancel HTTP/1.1"));
        }
        {
            MockHttpServer server;
            server.silent = true;
            Bench b(baseOf(server));
            b.cfg.timeoutMs = 400;
            b.route.setConfig(b.cfg);
            QVERIFY(b.route.cancel(kBatch).outcome == Outcome::Unknown);
        }
        MockHttpServer server;
        Bench b(baseOf(server));
        b.cfg.network.mode = qt::NetworkMode::Offline;
        b.route.setConfig(b.cfg);
        const auto r = b.route.cancel(kBatch);
        QVERIFY2(r.outcome == Outcome::NotSent && has(r.reason, "net.offline"), r.reason.c_str());
        QCOMPARE(server.connections, 0);
        // The description of the batch says the same, and whether the provider knows it at all.
        b.cfg.network.mode = qt::NetworkMode::LocalOnly;
        b.route.setConfig(b.cfg);
        server.script = {ok(batch("canceling")), ok(batch("in_progress")), {404, "Not Found", "{}", {}}};
        QVERIFY(b.route.results(kBatch).stopBegun);
        const auto working = b.route.results(kBatch);
        QVERIFY(working.ok && !working.stopBegun && !working.notFound);
        QVERIFY(b.route.results(kBatch).notFound);
    }

    // MG-4316: the accounts of open batches in the person's settings: names only, at most 200, the oldest leaves first.
    void accountsOfBatches() {
        QTemporaryDir d;
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        const auto key = [](int i) { return QString("%1").arg(i, 32, 16, QLatin1Char('0')); };
        const auto time = [](int i) { return QString("2026-12-23T%1:%2:00Z").arg(i / 60, 2, 10, QLatin1Char('0')).arg(i % 60, 2, 10, QLatin1Char('0')); };
        for (int i = 0; i < qt::kMaxBatchAccounts; ++i) QVERIFY(qt::rememberBatchAccount(s, key(i), time(i), "ann@example.org"));
        QCOMPARE(qt::batchAccount(s, key(0)), QString("ann@example.org"));
        QVERIFY(qt::rememberBatchAccount(s, key(900), time(900), "bob@example.org"));
        QVERIFY(qt::batchAccount(s, key(0)).isEmpty());
        QCOMPARE(qt::batchAccount(s, key(1)), QString("ann@example.org"));
        QCOMPARE(qt::batchAccount(s, key(900)), QString("bob@example.org"));
        qt::forgetBatchAccount(s, key(900));
        QVERIFY(qt::batchAccount(s, key(900)).isEmpty());
        QVERIFY(!qt::rememberBatchAccount(s, "../providers", time(1), "ann@example.org"));
        QVERIFY(!qt::rememberBatchAccount(s, key(901), "today", "ann@example.org"));
        QVERIFY(!qt::rememberBatchAccount(s, key(901), time(1), QString()));
        QVERIFY(qt::batchAccount(s, "../providers").isEmpty());
    }

    // US3 scenario 7: the window's address changed after sending; neither address is contacted.
    void changedAddress() {
        MockHttpServer other, server;
        Bench b(baseOf(server));
        server.script = {ok(kAccepted)};
        QVERIFY(b.send().ok);
        b.cfg.baseUrl = baseOf(other);
        b.route.setConfig(b.cfg);
        QCOMPARE(b.collect().code, std::string(ai::kBatchOtherDestinationCode));
        QCOMPARE(b.sender.cancel(kBatch).code, std::string(ai::kBatchOtherDestinationCode));
        QCOMPARE(server.connections, 1);
        QCOMPARE(other.connections, 0);
        b.cfg.baseUrl = baseOf(server) + "/";  // the first address again
        b.route.setConfig(b.cfg);
        server.script = {ok(ownResults(server)), ok(succeeded("b", "two") + succeeded("a", "one"))};
        QVERIFY(b.collect().ok);
    }
};

MG_QTEST_MAIN(test_claude_batch_route, TestClaudeBatchRoute)
#include "test_claude_batch_route.moc"
