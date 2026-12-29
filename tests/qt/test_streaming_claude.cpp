// MG-175: streamed Claude Messages responses through the single guarded transport against a 127.0.0.1 mock server
// that writes hand-written documented SSE events in fragments, with delays, stalls and early closes. Fake key; no
// real network call; a real Claude call is MG-181.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
QByteArray ev(const char* name, const QByteArray& data) { return QByteArray("event: ") + name + "\n" + "data: " + data + "\n\n"; }
QByteArray start() {
    return ev("message_start", R"({"type":"message_start","message":{"id":"msg_s","type":"message","role":"assistant","content":[],"model":"test-model","stop_reason":null,"stop_sequence":null,"usage":{"input_tokens":12,"output_tokens":1}}})");
}
QByteArray blockStart() { return ev("content_block_start", R"({"type":"content_block_start","index":0,"content_block":{"type":"text","text":""}})"); }
QByteArray delta(const QByteArray& text) {
    return ev("content_block_delta", R"({"type":"content_block_delta","index":0,"delta":{"type":"text_delta","text":")" + text + R"("}})");
}
QByteArray finish(const char* stop = "end_turn") {
    return ev("content_block_stop", R"({"type":"content_block_stop","index":0})") +
           ev("message_delta", QByteArray(R"({"type":"message_delta","delta":{"stop_reason":")") + stop + R"(","stop_sequence":null},"usage":{"output_tokens":9}})") +
           ev("message_stop", R"({"type":"message_stop"})");
}
QList<QByteArray> fragments(const QByteArray& all, int size) {
    QList<QByteArray> out;
    for (int i = 0; i < all.size(); i += size) out << all.mid(i, size);
    return out;
}
ClaudeConfig cfgFor(const MockHttpServer& s) {
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(s.port());
    c.model = "test-model";
    c.timeoutMs = 10000;
    c.network.mode = NetworkMode::LocalOnly;
    c.credential = [] { return std::optional<QString>("test-key-not-real-0000"); };
    c.consent = [] { return true; };
    c.stream = true;
    c.streamIdleTimeoutMs = 2000;
    return c;
}
StructuredRequest req() {
    StructuredRequest r;
    r.turns = {{"user", "Say hello."}};
    r.maxTokens = 64;
    return r;
}
}  // namespace

class TestStreamingClaude : public QObject {
    Q_OBJECT
private slots:
    void fragmentedStreamIsAssembled();
    void idleTimeoutDiscardsPartialOutput();
    void cancellationMidStream();
    void providerCancelWhileStalled();
    void errorEventInStream();
    void earlyCloseIsIncomplete();
    void httpErrorBeforeStreaming();
    void structuredPlanOverStream();
    void bytesAfterMessageStopAreIgnored();
    void budgetChargesFinalCumulativeUsage();
    void budgetChargesWorstCaseForUnfinishedStream();
    void cutOffStreamKeepsWorstCaseInTheWorkspaceBudget();
    void errorAfterMessageStartIsChargedAndNotResent();
    void streamedStopReasonsAreNormalized();
    // MG-4260 FR-007 (lead, 2026-12-23): with streaming off, an answer that breaks off, stalls, is too large or can't be
    // read is handed over as far as it came (refusedText), marked as not complete, and never used.
    void unstreamedBrokenAnswerIsHandedOver();
    void unstreamedTimeoutKeepsWhatCame();
    void unstreamedUnreadableAnswerIsHandedOver();
    void unstreamedTooLargeAnswerIsHandedOverAsFarAsRead();
    // MG-5293 FR-007a: a refused or broken answer hands its words over, the tool calls too; the code and the counts stay.
    void declinedAnswerHandsItsWordsOver();
    void cutToolCallHandsItsWordsOver();
    void invalidToolCallHandsItsWordsOver();
    void brokenStreamHandsItsToolCallsOver();
};

namespace {
const QByteArray kHalfMessage = R"({"id":"msg_h","type":"message","role":"assistant","content":[{"type":"text","text":"MG4260-HALF and then)";
ClaudeConfig unstreamed(const MockHttpServer& s) {
    auto c = cfgFor(s);
    c.stream = false;
    return c;
}
}  // namespace

// [planted: refusedText only from the stream accumulator (src/qt/claude.cpp) -> empty]
void TestStreamingClaude::unstreamedBrokenAnswerIsHandedOver() {
    MockHttpServer srv;
    srv.chunks = {kHalfMessage};  // a declared length that never comes: the connection breaks in the middle
    srv.extraHeaders = "Content-Length: 4096\r\n";
    srv.chunkIntervalMs = 5;
    ClaudeMessagesProvider p(unstreamed(srv));
    const auto r = p.send(req());
    QVERIFY(!r.ok);
    QVERIFY(r.text.empty());
    QCOMPARE(r.refusedText, std::string(kHalfMessage.constData()));
    QVERIFY(r.refusedRaw);  // MG-5293: a server's body, never stored
    QVERIFY2(r.failure.message.find("not complete") != std::string::npos || r.failure.message.find("could not be read") != std::string::npos,
             r.failure.message.c_str());
}

// [planted: guardedPostJson aborts without keepArrived -> the bytes that came are dropped]
void TestStreamingClaude::unstreamedTimeoutKeepsWhatCame() {
    MockHttpServer srv;
    srv.chunks = {kHalfMessage};
    srv.extraHeaders = "Content-Length: 4096\r\n";
    srv.chunkIntervalMs = 5;
    srv.holdOpenAfterChunks = true;  // then silence until the deadline
    auto c = unstreamed(srv);
    c.timeoutMs = 800;
    ClaudeMessagesProvider p(c);
    const auto r = p.send(req());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.code, std::string("provider.timeout"));
    QVERIFY(r.text.empty());
    QCOMPARE(r.refusedText, std::string(kHalfMessage.constData()));
    QVERIFY2(r.failure.message.find("as far as it came") != std::string::npos, r.failure.message.c_str());
}

// [planted: no refusedText for response.malformed (src/qt/claude.cpp)]
void TestStreamingClaude::unstreamedUnreadableAnswerIsHandedOver() {
    MockHttpServer srv;
    srv.body = kHalfMessage;  // whole as sent, but not JSON
    ClaudeMessagesProvider p(unstreamed(srv));
    const auto r = p.send(req());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.code, std::string("response.malformed"));
    QVERIFY(r.text.empty());
    QCOMPARE(r.refusedText, std::string(kHalfMessage.constData()));
    QVERIFY(r.refusedRaw);
    QVERIFY2(r.failure.message.find("could not be read") != std::string::npos, r.failure.message.c_str());
}

// [planted: the body cleared when it is too large (src/qt/llm.cpp) -> nothing shown]
void TestStreamingClaude::unstreamedTooLargeAnswerIsHandedOverAsFarAsRead() {
    MockHttpServer srv;
    srv.body = kHalfMessage + QByteArray(5 * 1024 * 1024, 'x');  // over the 4 MiB bound
    ClaudeMessagesProvider p(unstreamed(srv));
    const auto r = p.send(req());
    QVERIFY(!r.ok);
    QVERIFY(r.text.empty());
    QVERIFY(!r.refusedText.empty() && r.refusedText.size() <= std::size_t(4 * 1024 * 1024));
    QVERIFY(r.refusedText.rfind(kHalfMessage.constData(), 0) == 0);  // it starts with what came first
    QVERIFY2(r.failure.message.find("the rest was not read") != std::string::npos, r.failure.message.c_str());
}

void TestStreamingClaude::fragmentedStreamIsAssembled() {
    MockHttpServer srv;
    const QByteArray all = start() + blockStart() + ev("ping", R"({"type": "ping"})") + delta("Hel") + delta("lo \xc3\xb6") + finish();
    srv.chunks = fragments(all, 7);  // splits event names, JSON and the two-byte UTF-8 sequence
    srv.chunkIntervalMs = 2;
    auto c = cfgFor(srv);
    QStringList previews;
    c.onPartialText = [&](const std::string& t) { previews << QString::fromStdString(t); };
    ClaudeMessagesProvider p(c);
    QVERIFY(p.capabilities().streaming);
    const auto r = p.send(req());
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(r.text, std::string("Hello \xc3\xb6"));
    QCOMPARE(r.stopReason, StopReason::EndTurn);
    QCOMPARE(r.usage.outputTokens, std::int64_t(9));
    QVERIFY(previews.size() >= 2);
    QCOMPARE(previews.last(), QString::fromUtf8("Hello \xc3\xb6"));
    QCOMPARE(QJsonDocument::fromJson(srv.lastBody()).object()["stream"].toBool(false), true);
    QCOMPARE(srv.lastHeader("accept"), QByteArray("text/event-stream"));
}

void TestStreamingClaude::idleTimeoutDiscardsPartialOutput() {
    MockHttpServer srv;
    srv.chunks = {start(), blockStart() + delta("partial")};
    srv.chunkIntervalMs = 10;
    srv.holdOpenAfterChunks = true;  // then silence
    auto c = cfgFor(srv);
    c.streamIdleTimeoutMs = 300;
    QString preview;
    c.onPartialText = [&](const std::string& t) { preview = QString::fromStdString(t); };
    ClaudeMessagesProvider p(c);
    QElapsedTimer t;
    t.start();
    const auto r = p.send(req());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::Timeout);
    QCOMPARE(r.failure.code, std::string("provider.stream_idle"));
    QCOMPARE(r.model, std::string("test-model"));  // MG-5239 FR-030: it came with the first event
    QVERIFY(r.text.empty());
    QCOMPARE(preview, QString("partial"));  // it was only ever a preview
    QCOMPARE(r.refusedText, std::string("partial"));  // MG-4260 FR-033: shown to the person, never used
    QVERIFY2(t.elapsed() < 3000, qPrintable(QString::number(t.elapsed())));
}

void TestStreamingClaude::cancellationMidStream() {
    MockHttpServer srv;
    QList<QByteArray> chunks{start(), blockStart()};
    for (int i = 0; i < 100; ++i) chunks << delta("x");
    chunks << finish();
    srv.chunks = chunks;
    srv.chunkIntervalMs = 20;  // about 2 s for the whole stream
    auto c = cfgFor(srv);
    std::atomic<bool> cancel{false};
    c.onPartialText = [&](const std::string& t) { if (t.size() >= 3) cancel = true; };
    c.cancelRequested = [&] { return cancel.load(); };
    ClaudeMessagesProvider p(c);
    QElapsedTimer t;
    t.start();
    const auto r = p.send(req());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::Cancelled);
    QVERIFY(r.text.empty());
    QVERIFY(r.refusedText.rfind("xxx", 0) == 0);
    QCOMPARE(r.model, std::string("test-model"));  // MG-5239 FR-030: it came with the first event
    QVERIFY2(t.elapsed() < 1500, qPrintable(QString::number(t.elapsed())));
    QVERIFY(srv.chunksWritten < 100);
}

void TestStreamingClaude::providerCancelWhileStalled() {
    MockHttpServer srv;
    srv.chunks = {start(), blockStart() + delta("waiting")};
    srv.holdOpenAfterChunks = true;
    auto c = cfgFor(srv);
    c.streamIdleTimeoutMs = 20000;
    ClaudeMessagesProvider p(c);
    QTimer::singleShot(200, [&] { p.cancel(); });
    QElapsedTimer t;
    t.start();
    const auto r = p.send(req());
    QCOMPARE(r.failure.kind, FailureKind::Cancelled);
    QVERIFY(r.text.empty());
    QVERIFY(t.elapsed() < 2000);
}

void TestStreamingClaude::errorEventInStream() {
    MockHttpServer srv;
    srv.chunks = {start() + blockStart() + delta("Hel"),
                  ev("error", R"({"type": "error", "error": {"type": "overloaded_error", "message": "Overloaded"}})")};
    srv.chunkIntervalMs = 5;
    ClaudeMessagesProvider p(cfgFor(srv));
    const auto r = p.send(req());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::Overloaded);
    QVERIFY(r.failure.retryable);
    QVERIFY(r.text.empty());
    QCOMPARE(r.refusedText, std::string("Hel"));
}

void TestStreamingClaude::earlyCloseIsIncomplete() {
    MockHttpServer srv;
    srv.chunks = {start(), blockStart() + delta("cut off")};  // then the server closes
    srv.chunkIntervalMs = 5;
    ClaudeMessagesProvider p(cfgFor(srv));
    const auto r = p.send(req());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.code, std::string("stream.incomplete"));
    QVERIFY(r.text.empty());
    QCOMPARE(r.refusedText, std::string("cut off"));
    QVERIFY(!r.refusedRaw);  // MG-5293: the model's own words
}

void TestStreamingClaude::httpErrorBeforeStreaming() {
    MockHttpServer srv;
    srv.status = 529;
    srv.reason = "Overloaded";
    srv.body = R"({"type":"error","error":{"type":"overloaded_error","message":"Overloaded"},"request_id":"req_1"})";
    ClaudeMessagesProvider p(cfgFor(srv));
    const auto r = p.send(req());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::Overloaded);
    QCOMPARE(r.failure.httpStatus, 529);
}

void TestStreamingClaude::structuredPlanOverStream() {
    MockHttpServer srv;
    const QByteArray plan = R"({\"title\":\"S\",\"genre\":\"synthwave\",\"tempo\":100,\"key\":{\"tonic\":4,\"scale\":\"minor\"},\"sections\":[{\"label\":\"a\",\"bars\":8,\"energy\":0.5}],\"tracks\":[{\"role\":\"lead\",\"engine\":\"contour_wave\"}]})";
    srv.chunks = fragments(start() + blockStart() + delta(plan) + finish(), 11);
    ClaudeMessagesProvider p(cfgFor(srv));
    StructuredResult rep;
    auto r = requestPlanStructured(p, "plan", {}, &rep);
    QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
    QCOMPARE(r.value().tempo, 100.0);
    QCOMPARE(QJsonDocument::fromJson(srv.lastBody()).object()["output_config"].toObject()["format"].toObject()["type"].toString(), QString("json_schema"));
}

void TestStreamingClaude::bytesAfterMessageStopAreIgnored() {
    MockHttpServer srv;
    srv.chunks = {start() + blockStart() + delta("done") + finish(), ev("ping", R"({"type": "ping"})") + "garbage that is not SSE\n\n"};
    srv.holdOpenAfterChunks = true;  // the server never closes; the reader must stop by itself at message_stop
    auto c = cfgFor(srv);
    c.streamIdleTimeoutMs = 5000;
    ClaudeMessagesProvider p(c);
    QElapsedTimer t;
    t.start();
    const auto r = p.send(req());
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(r.text, std::string("done"));
    QVERIFY2(t.elapsed() < 3000, qPrintable(QString::number(t.elapsed())));  // did not wait for the idle timeout
}

// MG-175 x MG-176: the budget wraps a streamed request like any other; the final cumulative usage of
// message_delta replaces the message_start value (12 in / 9 out, never 1 + 9).
void TestStreamingClaude::budgetChargesFinalCumulativeUsage() {
    MockHttpServer srv;
    srv.chunks = {start(), blockStart() + delta("Hello"), finish()};
    ClaudeMessagesProvider p(cfgFor(srv));
    BudgetedProvider b(p, {}, {});
    const auto r = b.send(req());
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(r.text, std::string("Hello"));
    QCOMPARE(b.ledger().totals().attempts, 1);
    QCOMPARE(b.ledger().totals().inputTokens, std::int64_t(12));
    QCOMPARE(b.ledger().totals().outputTokens, std::int64_t(9));
    QVERIFY(b.ledger().attempts().front().usageReported);
}

// An early close (or a cancel) leaves only a lower bound of the usage: the budget charges the worst case.
void TestStreamingClaude::budgetChargesWorstCaseForUnfinishedStream() {
    MockHttpServer srv;
    srv.chunks = {start(), blockStart() + delta("cut off")};  // then the server closes
    ClaudeMessagesProvider p(cfgFor(srv));
    BudgetedProvider b(p, {}, {});
    const auto r = b.send(req());
    QVERIFY(!r.ok);
    QVERIFY(r.text.empty());
    QVERIFY(b.ledger().totals().attempts >= 1);
    const auto& a = b.ledger().attempts().front();
    QVERIFY(a.sent);
    QVERIFY(!a.usageReported);
    QCOMPARE(a.chargedOutput, std::int64_t(64));  // the request's output limit
}

// MG-1134 FR-026: from the cut-off stream to the workspace budget: sent, usage not reported, worst case booked.
void TestStreamingClaude::cutOffStreamKeepsWorstCaseInTheWorkspaceBudget() {
    MockHttpServer srv;
    srv.chunks = {start(), blockStart() + delta("cut off")};  // then the server closes
    srv.chunkIntervalMs = 5;
    ClaudeMessagesProvider p(cfgFor(srv));
    ws::MemoryWorkspaceStore store;
    ws::ProviderBudgetLedger ledger(store);
    QVERIFY(ledger.openSession("cut-off", {}).ok());
    ws::DirectBudgetPort port(store);
    PriceTable prices;
    QVERIFY(prices.set(ModelPrice{"test-model", 3.0, 15.0, std::nullopt, std::nullopt, "USD"}).ok());
    ws::PersistentBudgetProvider b(p, port, ws::BudgetBinding{"cut-off", "melody", "prof_test", "test-model"}, prices);
    const auto r = b.send(req());
    QVERIFY(!r.ok && !r.usage.reported);
    QCOMPARE(r.failure.kind, FailureKind::MalformedResponse);
    QCOMPARE(r.failure.code, std::string("stream.incomplete"));
    QCOMPARE(r.model, std::string("test-model"));  // MG-5239 FR-030: it came with the first event
    QCOMPARE(srv.requests.size(), qsizetype(1));
    const auto rows = ledger.attempts("cut-off");
    QVERIFY(rows.ok() && rows->size() == 1);
    QVERIFY(rows->front().state == ws::AttemptState::FailedSent && !rows->front().usageKnown);
    const auto used = ledger.usage("cut-off");
    QVERIFY(used.ok() && rows->front().reservedCostMicros);
    QCOMPARE(used->outputTokens, std::int64_t(64));
    QCOMPARE(used->knownCostMicros, *rows->front().reservedCostMicros);
    QVERIFY(!b.unsettledAttempt());
}

// MG-1134 FR-026: an error event after message_start, also one that names an invalid request, is charged at the worst
// case and the request is not sent again.
void TestStreamingClaude::errorAfterMessageStartIsChargedAndNotResent() {
    for (const QByteArray type : {"invalid_request_error", "rate_limit_error", "billing_error", "overloaded_error"}) {
        MockHttpServer srv;
        srv.chunks = {start() + blockStart() + delta("Hel"),
                      ev("error", R"({"type":"error","error":{"type":")" + type + R"(","message":"planted"}})")};
        srv.chunkIntervalMs = 5;
        ClaudeMessagesProvider p(cfgFor(srv));
        BudgetedProvider b(p, {}, {});
        const auto r = b.send(req());
        QVERIFY(!r.ok && !r.usage.reported);
        QCOMPARE(srv.requests.size(), qsizetype(1));
        QCOMPARE(b.ledger().totals().attempts, 1);
        const auto& a = b.ledger().attempts().front();
        QVERIFY2(a.sent, type.constData());
        QCOMPARE(a.chargedOutput, std::int64_t(64));  // the request's output limit
    }
}

// MG-177/178 normalization applies to streamed results: a context-window stop and an empty max_tokens answer
// are typed failures, not answers.
namespace {
QByteArray stopBlock(int i) { return ev("content_block_stop", QByteArray(R"({"type":"content_block_stop","index":)") + QByteArray::number(i) + "}"); }
QByteArray toolStart(int i, const QByteArray& name, const QByteArray& id = "t1") {
    return ev("content_block_start", QByteArray(R"({"type":"content_block_start","index":)") + QByteArray::number(i) +
                                         R"(,"content_block":{"type":"tool_use","id":")" + id + R"(","name":")" + name + R"(","input":{}}})");
}
QByteArray toolInput(int i, const QByteArray& escaped) {
    return ev("content_block_delta", QByteArray(R"({"type":"content_block_delta","index":)") + QByteArray::number(i) +
                                         R"(,"delta":{"type":"input_json_delta","partial_json":")" + escaped + R"("}})");
}
// A reasoning block, then the text "The first bars": the reasoning's marker word must be in nothing that is handed over.
QByteArray reasoningAndText() {
    return ev("content_block_start", R"({"type":"content_block_start","index":0,"content_block":{"type":"thinking","thinking":"","signature":""}})") +
           ev("content_block_delta", R"({"type":"content_block_delta","index":0,"delta":{"type":"thinking_delta","thinking":"PRIVATEWORD"}})") + stopBlock(0) +
           ev("content_block_start", R"({"type":"content_block_start","index":1,"content_block":{"type":"text","text":""}})") +
           ev("content_block_delta", R"({"type":"content_block_delta","index":1,"delta":{"type":"text_delta","text":"The first bars"}})") + stopBlock(1);
}
QByteArray stop(const char* reason) {
    return ev("message_delta", QByteArray(R"({"type":"message_delta","delta":{"stop_reason":")") + reason + R"(","stop_sequence":null},"usage":{"output_tokens":9}})") +
           ev("message_stop", R"({"type":"message_stop"})");
}
StructuredResponse streamed(const QList<QByteArray>& chunks) {
    MockHttpServer srv;
    srv.chunks = chunks;
    srv.chunkIntervalMs = 5;
    return ClaudeMessagesProvider(cfgFor(srv)).send(req());
}
StructuredResponse whole(const char* stopReason, const QByteArray& more) {
    MockHttpServer srv;
    srv.body = QByteArray(R"({"id":"msg_w","type":"message","role":"assistant","model":"test-model","stop_reason":")") + stopReason +
               R"(","usage":{"input_tokens":12,"output_tokens":9},"content":[{"type":"thinking","thinking":"PRIVATEWORD","signature":"s"},{"type":"text","text":"The first bars"})" +
               more + "]}";
    return ClaudeMessagesProvider(unstreamed(srv)).send(req());
}
}  // namespace

void TestStreamingClaude::streamedStopReasonsAreNormalized() {
    {
        MockHttpServer srv;
        srv.chunks = {start(), blockStart() + delta("partial"), finish("model_context_window_exceeded")};
        ClaudeMessagesProvider p(cfgFor(srv));
        const auto r = p.send(req());
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.kind, FailureKind::ContextExhausted);
        QVERIFY(r.text.empty());
        QCOMPARE(r.refusedText, std::string("partial"));
    }
    {
        MockHttpServer srv;
        srv.chunks = {start(), blockStart(), finish("max_tokens")};
        ClaudeMessagesProvider p(cfgFor(srv));
        const auto r = p.send(req());
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.code, std::string("response.truncated"));
        QVERIFY(r.usage.reported);  // a completed stream keeps its usage for the budget ledger
    }
    {  // the context is full after a tool call: its words are handed over too (MG-5293)
        const auto r = streamed({start(), reasoningAndText() + toolStart(2, "set_tempo") + toolInput(2, R"({\"bpm\":90})") + stopBlock(2), stop("model_context_window_exceeded")});
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.kind, FailureKind::ContextExhausted);
        QVERIFY(r.text.empty() && r.toolCalls.empty());
        QCOMPARE(r.refusedText, std::string("The first bars\n\nset_tempo\n{\"bpm\":90}"));
    }
}

void TestStreamingClaude::declinedAnswerHandsItsWordsOver() {
    const QByteArray call = toolStart(2, "set_tempo") + toolInput(2, R"({\"bpm\": 90})") + stopBlock(2);
    for (const auto& r : {streamed({start(), reasoningAndText() + call, stop("refusal")}),
                          whole("refusal", R"(,{"type":"tool_use","id":"t1","name":"set_tempo","input":{"bpm":90}})")}) {
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.code, std::string("claude.refusal"));
        QVERIFY(r.text.empty() && r.toolCalls.empty() && r.contentBlocks.empty());
        QCOMPARE(r.usage.outputTokens, std::int64_t(9));
        QCOMPARE(r.refusedText, std::string("The first bars\n\nset_tempo\n{\"bpm\":90}"));
    }
    QVERIFY(streamed({start(), stop("refusal")}).refusedText.empty());  // no words: nothing to hand over
}

void TestStreamingClaude::cutToolCallHandsItsWordsOver() {
    const auto r = streamed({start(), reasoningAndText() + toolStart(2, "set_tempo") + toolInput(2, R"({\"bpm\": 9)") + stopBlock(2), stop("max_tokens")});
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.code, std::string("tool.arguments_truncated"));
    QVERIFY(r.usage.reported);
    QCOMPARE(r.refusedText, std::string("The first bars\n\nset_tempo\n{\"bpm\": 9"));  // as far as it came
    // Not streamed: the input that came is no object. The answer could be read, so its words are handed over, not the server's body.
    const auto u = whole("max_tokens", R"(,{"type":"tool_use","id":"t1","name":"set_tempo","input":"{\"bpm\": 9"})");
    QVERIFY(!u.ok);
    QCOMPARE(u.failure.code, std::string("response.malformed"));
    QVERIFY2(u.refusedText.rfind("The first bars\n\nset_tempo\n", 0) == 0, u.refusedText.c_str());
    QVERIFY(u.refusedText.find("PRIVATEWORD") == std::string::npos && !u.refusedRaw);
}

void TestStreamingClaude::invalidToolCallHandsItsWordsOver() {  // two calls with one id
    const QByteArray calls = toolStart(2, "set_tempo") + toolInput(2, R"({\"bpm\":90})") + stopBlock(2) + toolStart(3, "set_key") + stopBlock(3);
    for (const auto& r : {streamed({start(), reasoningAndText() + calls, stop("tool_use")}),
                          whole("tool_use", R"(,{"type":"tool_use","id":"t1","name":"set_tempo","input":{"bpm":90}},{"type":"tool_use","id":"t1","name":"set_key","input":{}})")}) {
        QVERIFY(!r.ok);
        QVERIFY(r.text.empty() && r.toolCalls.empty() && r.contentBlocks.empty());
        QCOMPARE(r.refusedText, std::string("The first bars\n\nset_tempo\n{\"bpm\":90}\n\nset_key\n{}"));
    }
}

void TestStreamingClaude::brokenStreamHandsItsToolCallsOver() {
    // the connection closes inside a tool call
    const auto inside = streamed({start(), reasoningAndText() + toolStart(2, "set_tempo") + toolInput(2, R"({\"bpm\": 9)")});
    QCOMPARE(inside.failure.code, std::string("stream.incomplete"));
    QCOMPARE(inside.refusedText, std::string("The first bars\n\nset_tempo\n{\"bpm\": 9"));
    // an error event after a whole tool call
    const auto after = streamed({start(), reasoningAndText() + toolStart(2, "set_tempo") + toolInput(2, R"({\"bpm\":90})") + stopBlock(2),
                                 ev("error", R"({"type":"error","error":{"type":"overloaded_error","message":"Overloaded"}})")});
    QCOMPARE(after.failure.kind, FailureKind::Overloaded);
    QCOMPARE(after.refusedText, std::string("The first bars\n\nset_tempo\n{\"bpm\":90}"));
    // silence after a whole tool call, until the idle limit
    MockHttpServer srv;
    srv.chunks = {start(), reasoningAndText() + toolStart(2, "set_tempo") + toolInput(2, R"({\"bpm\":90})") + stopBlock(2)};
    srv.chunkIntervalMs = 5;
    srv.holdOpenAfterChunks = true;
    auto c = cfgFor(srv);
    c.streamIdleTimeoutMs = 600;
    const auto silent = ClaudeMessagesProvider(c).send(req());
    QVERIFY(!silent.ok && silent.toolCalls.empty());
    QCOMPARE(silent.refusedText, std::string("The first bars\n\nset_tempo\n{\"bpm\":90}"));
}

MG_QTEST_GUILESS_MAIN(test_streaming_claude, TestStreamingClaude)
#include "test_streaming_claude.moc"
