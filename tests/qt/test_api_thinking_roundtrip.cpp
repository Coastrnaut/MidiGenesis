// MG-1214: the shared tool loop keeps the model's thinking blocks (with signatures) between tool turns, and the Claude
// request builder sends a preserved assistant turn back unchanged. Synthetic recorded fixtures in tests/fixtures/mg1214
// (shapes from the Messages API documentation; no real request, no real model). Contract:
// specs/1214-mg-1214-api-thinking-roundtrip/contracts/preserved-blocks.md.
#include "mg_test_main.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/stream.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/qt/claude.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {
const char* kPlanted = "PLANTED-THINKING-7f3a";

QByteArray fixture(const char* name) {
    QFile f(QStringLiteral(MG_FIXTURE_DIR "/mg1214/") + QString::fromLatin1(name));
    if (!f.open(QIODevice::ReadOnly)) return {};
    return f.readAll();
}
QJsonArray contentOf(const QByteArray& message) { return QJsonDocument::fromJson(message).object()["content"].toArray(); }

// Scripted provider that records every request (the MG-174 loop sends one per iteration).
class RecordingScript : public ModelProvider {
public:
    explicit RecordingScript(std::vector<StructuredResponse> script) : script_(std::move(script)) {}
    std::string name() const override { return "mg1214-script"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return claudeCapabilities(); }
    StructuredResponse send(const StructuredRequest& req) override {
        requests.push_back(req);
        StructuredResponse r = script_[std::min(next_, script_.size() - 1)];
        ++next_;
        r.providerName = name();
        r.providerKind = ProviderKind::Mock;
        r.isMock = true;
        return r;
    }
    std::vector<StructuredRequest> requests;

private:
    std::vector<StructuredResponse> script_;
    std::size_t next_ = 0;
};

ClientTool readTrack() {
    ClientTool t;
    t.definition.name = "read_track";
    t.definition.description = "Read a track.";
    t.definition.inputSchema = Json::parse(R"({"type":"object","properties":{"track":{"type":"string"}},"required":["track"],"additionalProperties":false})").value();
    t.handler = [](const Json& in) { return ToolOutcome{true, in["track"].asString() == "bass" ? "C2 E2 G2" : "kick snare"}; };
    return t;
}
StructuredRequest startRequest() {
    StructuredRequest r;
    r.model = "m";
    r.system = "sys";
    r.maxTokens = 100;
    r.turns = {{"user", "Read the bass."}};
    return r;
}
QJsonArray assistantContent(const StructuredRequest& req, int message) {
    const auto body = QJsonDocument::fromJson(buildMessagesBody(req, "m")).object();
    return body["messages"].toArray().at(message).toObject()["content"].toArray();
}
}  // namespace

class ApiThinkingRoundtripTest : public QObject {
    Q_OBJECT
private slots:
    // US1 scenario 1 / SC-001: thinking + text + tool_use come back in the next request, same order, same values.
    void replayKeepsBlocks() {
        const QByteArray first = fixture("message_thinking_tool_use.json");
        QVERIFY(!first.isEmpty());
        const auto r1 = parseMessagesResponse(first);
        QVERIFY(r1.ok);
        QCOMPARE(r1.contentBlocks.size(), std::size_t(3));
        RecordingScript p({r1, parseMessagesResponse(fixture("message_end.json"))});
        const auto out = runToolLoop(p, startRequest(), {readTrack()});
        QVERIFY2(out.ok, out.failure.message.c_str());
        QCOMPARE(p.requests.size(), std::size_t(2));
        QCOMPARE(assistantContent(p.requests[1], 1), contentOf(first));
        // the thinking value and signature are byte-identical to the recorded ones
        const auto thinking = assistantContent(p.requests[1], 1).at(0).toObject();
        const auto recorded = contentOf(first).at(0).toObject();
        QCOMPARE(thinking["thinking"].toString().toUtf8(), recorded["thinking"].toString().toUtf8());
        QCOMPARE(thinking["signature"].toString().toUtf8(), recorded["signature"].toString().toUtf8());
        // the end-of-loop transcript turn carries its blocks too (FR-003)
        QVERIFY(!out.transcript.back().contentBlocks.empty());
    }
    // US1 scenario 2: redacted_thinking keeps its data and position.
    void redactedKept() {
        const QByteArray first = fixture("message_redacted.json");
        RecordingScript p({parseMessagesResponse(first), parseMessagesResponse(fixture("message_end.json"))});
        StructuredRequest req = startRequest();
        req.turns = {{"user", "Read the drums."}};
        const auto out = runToolLoop(p, req, {readTrack()});
        QVERIFY2(out.ok, out.failure.message.c_str());
        QCOMPARE(assistantContent(p.requests[1], 1), contentOf(first));
        QCOMPARE(assistantContent(p.requests[1], 1).at(0).toObject()["type"].toString(), QStringLiteral("redacted_thinking"));
    }
    // US1 scenario 3: a pause_turn answer with thinking goes back unchanged.
    void pauseTurnKeepsThinking() {
        auto msg = QJsonDocument::fromJson(fixture("message_thinking_tool_use.json")).object();
        QJsonArray content = msg["content"].toArray();
        content.removeLast();  // no client tool call in a pause_turn answer
        msg["content"] = content;
        msg["stop_reason"] = "pause_turn";
        const QByteArray paused = QJsonDocument(msg).toJson(QJsonDocument::Compact);
        RecordingScript p({parseMessagesResponse(paused), parseMessagesResponse(fixture("message_end.json"))});
        const auto out = runToolLoop(p, startRequest(), {readTrack()});
        QVERIFY2(out.ok, out.failure.message.c_str());
        QCOMPARE(assistantContent(p.requests[1], 1), content);
    }
    // US1 scenario 4: the MG-1101 final request without tools keeps earlier thinking unchanged.
    void finalTurnKeepsThinking() {
        const QByteArray first = fixture("message_thinking_tool_use.json");
        RecordingScript p({parseMessagesResponse(first), parseMessagesResponse(fixture("message_end.json"))});
        ToolLoopOptions o;
        o.maxIterations = 1;
        o.finalTurnWithoutTools = true;
        const auto out = runToolLoop(p, startRequest(), {readTrack()}, o);
        QVERIFY2(out.ok, out.failure.message.c_str());
        QCOMPARE(out.finalTurn, FinalTurn::Answered);
        QCOMPARE(p.requests.size(), std::size_t(2));
        QVERIFY(p.requests[1].tools.empty());
        QCOMPARE(assistantContent(p.requests[1], 1), contentOf(first));
    }
    // FR-005: a turn changed after parsing (e.g. the privacy layer restored names) sends thinking first, then the rest.
    void inconsistentTurnPutsThinkingFirst() {
        const QByteArray first = fixture("message_thinking_tool_use.json");
        const auto r1 = parseMessagesResponse(first);
        StructuredRequest req = startRequest();
        ChatTurn a{"assistant", "Let me look at the Bass Guitar.", r1.toolCalls, {}};
        a.contentBlocks = r1.contentBlocks;
        req.turns.push_back(a);
        req.turns.push_back(ChatTurn{"user", "", {}, {{"toolu_s1", "C2 E2 G2", false}}});
        const auto content = assistantContent(req, 1);
        QCOMPARE(content.size(), 3);
        QCOMPARE(content.at(0).toObject(), contentOf(first).at(0).toObject());
        QCOMPARE(content.at(1).toObject()["text"].toString(), QStringLiteral("Let me look at the Bass Guitar."));
        QCOMPARE(content.at(2).toObject()["type"].toString(), QStringLiteral("tool_use"));
    }
    // US2 / SC-002: a conversation without thinking gives the pre-MG-1214 bytes.
    void noThinkingBodiesByteIdentical() {
        StructuredRequest req = startRequest();
        req.turns.push_back(ChatTurn{"assistant", "Let me look.", {{"toolu_a", "read_track", Json::parse(R"({"track":"bass"})").value()}}, {}});
        req.turns.push_back(ChatTurn{"user", "", {}, {{"toolu_a", "C2 E2 G2", false}}});
        req.tools = {readTrack().definition};
        const QByteArray expected = fixture("body_no_thinking.json");
        QVERIFY(!expected.isEmpty());
        QCOMPARE(buildMessagesBody(req, "m"), expected);
    }
    void noThinkingParseKeepsNoBlocks() {
        auto msg = QJsonDocument::fromJson(fixture("message_thinking_tool_use.json")).object();
        QJsonArray content = msg["content"].toArray();
        content.removeFirst();
        msg["content"] = content;
        const auto r = parseMessagesResponse(QJsonDocument(msg).toJson(QJsonDocument::Compact));
        QVERIFY(r.ok);
        QVERIFY(r.contentBlocks.empty());
        QCOMPARE(r.toolCalls.size(), std::size_t(1));
        QCOMPARE(r.text, std::string("Let me look at the bass."));
        // a refusal keeps nothing either
        msg["stop_reason"] = "refusal";
        msg["content"] = contentOf(fixture("message_end.json"));
        const auto refused = parseMessagesResponse(QJsonDocument(msg).toJson(QJsonDocument::Compact));
        QVERIFY(!refused.ok);
        QVERIFY(refused.contentBlocks.empty());
    }
    // US3 / SC-003: the streamed answer keeps the same blocks as the non-streamed one.
    void streamMatchesMessage() {
        SseDecoder dec;
        std::vector<SseEvent> events;
        QVERIFY(dec.feed(fixture("stream_thinking_tool_use.sse.txt").toStdString(), events));
        MessageStreamAccumulator acc;
        for (const auto& e : events) QVERIFY(acc.onEvent(e));
        QVERIFY(acc.complete());
        const auto streamed = acc.result();
        QVERIFY(streamed.ok);
        const auto whole = parseMessagesResponse(fixture("message_thinking_tool_use.json"));
        QCOMPARE(streamed.contentBlocks.size(), whole.contentBlocks.size());
        for (std::size_t i = 0; i < whole.contentBlocks.size(); ++i) QCOMPARE(streamed.contentBlocks[i].dump(), whole.contentBlocks[i].dump());
        QCOMPARE(streamed.text, whole.text);
        // thinking is never part of the user-visible (preview) text
        QVERIFY(acc.partialText().find(kPlanted) == std::string::npos);
    }
    // FR-009: streamed thinking counts against the text bound.
    void streamThinkingBound() {
        SseDecoder dec;
        std::vector<SseEvent> events;
        QVERIFY(dec.feed(fixture("stream_thinking_tool_use.sse.txt").toStdString(), events));
        StreamLimits lim;
        lim.maxTextBytes = 16;
        MessageStreamAccumulator acc(lim);
        for (const auto& e : events)
            if (!acc.onEvent(e)) break;
        const auto r = acc.result();
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.code, std::string("stream.too_large"));
        QVERIFY(r.contentBlocks.empty());
    }
    // US4 / SC-004: the planted thinking string never surfaces, and record hashes ignore the blocks.
    void plantedThinkingNeverSurfaces() {
        RecordingScript p({parseMessagesResponse(fixture("message_thinking_tool_use.json")), parseMessagesResponse(fixture("message_end.json"))});
        const auto out = runToolLoop(p, startRequest(), {readTrack()});
        QVERIFY(out.ok);
        QVERIFY(out.text.find(kPlanted) == std::string::npos);
        QVERIFY(out.failure.message.find(kPlanted) == std::string::npos);
        for (const auto& ev : out.log) QVERIFY(ev.note.find(kPlanted) == std::string::npos);
        for (const auto& t : out.transcript) QVERIFY(t.text.find(kPlanted) == std::string::npos);
        StructuredRequest stripped = p.requests[1];
        for (auto& t : stripped.turns) t.contentBlocks.clear();
        QCOMPARE(requestHash(p.requests[1]), requestHash(stripped));
    }
    // MG-5240: the estimate of the next step holds the earlier answer as the service counted it. That number stays in memory: the
    // body, the fingerprint and the audit record are the same without it.
    void answerTokensOnlyForTheEstimate() {
        auto first = parseMessagesResponse(fixture("message_thinking_tool_use.json"));
        first.usage.outputTokens = 34567;
        const auto last = parseMessagesResponse(fixture("message_end.json"));
        RecordingScript p({first, last});
        QVERIFY(runToolLoop(p, startRequest(), {readTrack()}).ok);
        const StructuredRequest& next = p.requests[1];
        QVERIFY(estimateInputTokensUpperBound(next) >= 34567);
        StructuredRequest with = next, without = next;
        with.turns[1].answerTokens = 34567;
        without.turns[1].answerTokens = 0;
        QCOMPARE(buildMessagesBody(with, "m"), buildMessagesBody(without, "m"));
        for (const int version : {1, 2}) QCOMPARE(requestHash(with, version), requestHash(without, version));
        QStringList records;
        for (const StructuredRequest* r : {&with, &without}) {
            RecordingScript inner({last});
            SessionAudit audit;
            RecordingProvider recorded(inner, audit, true, PrivacyPolicy{});  // with the transcript
            QVERIFY(recorded.send(*r).ok);
            QCOMPARE(audit.records.size(), std::size_t(1));
            records << QString::fromStdString(audit.records.front().requestHash + audit.records.front().requestHashV1);
            const std::string file = auditToJson(audit).dump();
            QVERIFY2(file.find("34567") == std::string::npos, file.c_str());
        }
        QCOMPARE(records[0], records[1]);
    }
};

MG_QTEST_GUILESS_MAIN(test_api_thinking_roundtrip, ApiThinkingRoundtripTest)
#include "test_api_thinking_roundtrip.moc"
