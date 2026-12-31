// MG-175 streaming (core, Qt-free code under a QtTest harness): SSE decoding of arbitrarily fragmented input and
// the Claude Messages stream accumulator. Event bodies are hand-written in the documented shapes (official
// streaming page, fetched 2026-11-30). No network.
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/stream.h"

using namespace mg;
using namespace mg::ai;

namespace {
// Documented text stream (message_start, content_block_start, ping, text deltas, stop, message_delta, message_stop).
std::string textStream(const std::string& nl = "\n") {
    const char* events[][2] = {
        {"message_start", R"({"type":"message_start","message":{"id":"msg_1","type":"message","role":"assistant","content":[],"model":"test-model","stop_reason":null,"stop_sequence":null,"usage":{"input_tokens":25,"output_tokens":1}}})"},
        {"content_block_start", R"({"type":"content_block_start","index":0,"content_block":{"type":"text","text":""}})"},
        {"ping", R"({"type": "ping"})"},
        {"content_block_delta", R"({"type":"content_block_delta","index":0,"delta":{"type":"text_delta","text":"Hello"}})"},
        {"content_block_delta", R"({"type":"content_block_delta","index":0,"delta":{"type":"text_delta","text":" wörld ♫"}})"},
        {"content_block_stop", R"({"type":"content_block_stop","index":0})"},
        {"message_delta", R"({"type":"message_delta","delta":{"stop_reason":"end_turn","stop_sequence":null},"usage":{"output_tokens":15}})"},
        {"message_stop", R"({"type":"message_stop"})"},
    };
    std::string s;
    for (const auto& e : events) s += std::string("event: ") + e[0] + nl + "data: " + e[1] + nl + nl;
    return s;
}
// Documented tool-use stream with input_json_delta fragments.
std::string toolStream() {
    return "event: message_start\ndata: {\"type\":\"message_start\",\"message\":{\"id\":\"msg_2\",\"type\":\"message\",\"role\":\"assistant\",\"model\":\"m\",\"content\":[],\"stop_reason\":null,\"usage\":{\"input_tokens\":472,\"output_tokens\":2}}}\n\n"
           "event: content_block_start\ndata: {\"type\":\"content_block_start\",\"index\":0,\"content_block\":{\"type\":\"text\",\"text\":\"\"}}\n\n"
           "event: content_block_delta\ndata: {\"type\":\"content_block_delta\",\"index\":0,\"delta\":{\"type\":\"text_delta\",\"text\":\"Checking.\"}}\n\n"
           "event: content_block_stop\ndata: {\"type\":\"content_block_stop\",\"index\":0}\n\n"
           "event: content_block_start\ndata: {\"type\":\"content_block_start\",\"index\":1,\"content_block\":{\"type\":\"tool_use\",\"id\":\"toolu_1\",\"name\":\"suggest_chord\",\"input\":{}}}\n\n"
           "event: content_block_delta\ndata: {\"type\":\"content_block_delta\",\"index\":1,\"delta\":{\"type\":\"input_json_delta\",\"partial_json\":\"\"}}\n\n"
           "event: content_block_delta\ndata: {\"type\":\"content_block_delta\",\"index\":1,\"delta\":{\"type\":\"input_json_delta\",\"partial_json\":\"{\\\"bar\\\":\"}}\n\n"
           "event: content_block_delta\ndata: {\"type\":\"content_block_delta\",\"index\":1,\"delta\":{\"type\":\"input_json_delta\",\"partial_json\":\" 3}\"}}\n\n"
           "event: content_block_stop\ndata: {\"type\":\"content_block_stop\",\"index\":1}\n\n"
           "event: message_delta\ndata: {\"type\":\"message_delta\",\"delta\":{\"stop_reason\":\"tool_use\",\"stop_sequence\":null},\"usage\":{\"output_tokens\":89}}\n\n"
           "event: message_stop\ndata: {\"type\":\"message_stop\"}\n\n";
}
StructuredResponse runAll(const std::string& bytes, std::size_t piece, MessageStreamAccumulator* accOut = nullptr) {
    SseDecoder dec;
    MessageStreamAccumulator acc;
    std::vector<SseEvent> evs;
    for (std::size_t i = 0; i < bytes.size(); i += piece) {
        evs.clear();
        if (!dec.feed(std::string_view(bytes).substr(i, piece), evs)) break;
        for (const auto& e : evs) acc.onEvent(e);
    }
    if (accOut) *accOut = acc;
    return acc.result();
}
}  // namespace

class TestStream : public QObject {
    Q_OBJECT
private slots:
    void decoderBasics();
    void fragmentedStreamsGiveIdenticalResults();
    void lineEndingVariants();
    void toolInputJsonIsParsedAtBlockStop();
    void usageIsCumulative();
    void usageNeedsBothCounts();
    void aRefusedAnswerKeepsItsCounts();
    void incompleteStreamHasNoResult();
    void errorEventEndsStream();
    void unknownEventsAndDeltasAreIgnored();
    void protocolViolations();
    void boundsAreEnforced();
    void refusalInStream();
};

void TestStream::decoderBasics() {
    SseDecoder d;
    std::vector<SseEvent> ev;
    QVERIFY(d.feed(": comment\nid: 7\nretry: 10\nevent: a\ndata: x\ndata:y\n\n", ev));
    QCOMPARE(int(ev.size()), 1);
    QCOMPARE(ev[0].event, std::string("a"));
    QCOMPARE(ev[0].data, std::string("x\ny"));  // one leading space removed; multi-line data joined
    ev.clear();
    QVERIFY(d.feed("data: no-terminator", ev));
    QVERIFY(ev.empty());  // incomplete events are not dispatched
    QVERIFY(d.feed("\n\n", ev));
    QCOMPARE(int(ev.size()), 1);
    QCOMPARE(ev[0].event, std::string(""));
    ev.clear();
    SseDecoder bom;
    QVERIFY(bom.feed("\xEF\xBB\xBF" "data: b\n\n", ev));
    QCOMPARE(ev[0].data, std::string("b"));
}

void TestStream::fragmentedStreamsGiveIdenticalResults() {
    const std::string s = textStream();
    const auto whole = runAll(s, s.size());
    QVERIFY2(whole.ok, whole.failure.message.c_str());
    QCOMPARE(whole.text, std::string("Hello w\xC3\xB6rld \xE2\x99\xAB"));
    for (std::size_t piece : {1u, 2u, 3u, 5u, 7u, 13u, 64u}) {
        const auto r = runAll(s, piece);  // splits lines, CRLF pairs and multi-byte UTF-8 sequences
        QVERIFY2(r.ok, (std::to_string(piece) + ": " + r.failure.message).c_str());
        QCOMPARE(r.text, whole.text);
        QCOMPARE(r.stopReason, StopReason::EndTurn);
    }
}

void TestStream::lineEndingVariants() {
    for (const std::string& nl : {std::string("\r\n"), std::string("\r"), std::string("\n")}) {
        const std::string s = textStream(nl);
        for (std::size_t piece : {std::size_t(1), std::size_t(4), s.size()}) {
            const auto r = runAll(s, piece);
            QVERIFY2(r.ok, r.failure.message.c_str());
            QCOMPARE(r.text, std::string("Hello w\xC3\xB6rld \xE2\x99\xAB"));
        }
    }
}

void TestStream::toolInputJsonIsParsedAtBlockStop() {
    const auto r = runAll(toolStream(), 3);
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(r.text, std::string("Checking."));
    QCOMPARE(int(r.toolCalls.size()), 1);
    QCOMPARE(r.toolCalls[0].id, std::string("toolu_1"));
    QCOMPARE(r.toolCalls[0].name, std::string("suggest_chord"));
    QCOMPARE(r.toolCalls[0].input["bar"].asInt(), std::int64_t(3));
    QCOMPARE(r.stopReason, StopReason::ToolUse);
    // Broken partial JSON fails the stream (no tool call is returned).
    std::string broken = toolStream();
    broken.replace(broken.find(" 3}"), 3, " 3,");
    const auto b = runAll(broken, broken.size());
    QVERIFY(!b.ok);
    QVERIFY(b.toolCalls.empty());
    QCOMPARE(b.failure.code, std::string("stream.malformed"));
}

void TestStream::usageIsCumulative() {
    std::string s = textStream();
    // a second message_delta carries the cumulative count: replace, never add
    const std::string extra = "event: message_delta\ndata: {\"type\":\"message_delta\",\"delta\":{},\"usage\":{\"output_tokens\":20}}\n\n";
    s.insert(s.find("event: message_stop"), extra);
    const auto r = runAll(s, 9);
    QVERIFY(r.ok);
    QCOMPARE(r.usage.inputTokens, std::int64_t(25));
    QCOMPARE(r.usage.outputTokens, std::int64_t(20));
    QVERIFY(r.usage.reported);
}

void TestStream::incompleteStreamHasNoResult() {
    const std::string s = textStream();
    for (const char* cut : {"event: content_block_stop", "event: message_delta", "event: message_stop"}) {
        MessageStreamAccumulator acc;
        const auto r = runAll(s.substr(0, s.find(cut)), 5, &acc);
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.code, std::string("stream.incomplete"));
        QVERIFY(r.text.empty());              // partial text is never a result
        QVERIFY(!acc.partialText().empty());  // ... it was only a preview
        QCOMPARE(r.refusedText, acc.partialText());  // MG-4260 FR-033: kept apart, for the person who paid for it
    }
}

void TestStream::errorEventEndsStream() {
    std::string s = textStream();
    s.insert(s.find("event: content_block_stop"),
             "event: error\ndata: {\"type\": \"error\", \"error\": {\"type\": \"overloaded_error\", \"message\": \"Overloaded\"}}\n\n");
    MessageStreamAccumulator acc;
    const auto r = runAll(s, 11, &acc);
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::Overloaded);
    QVERIFY(r.failure.retryable);
    QVERIFY(acc.partialText().empty() && r.text.empty());  // no preview and no result survives a failure
    QVERIFY(!r.refusedText.empty());                       // MG-4260 FR-033
    QCOMPARE(acc.state(), MessageStreamAccumulator::State::Failed);
    QCOMPARE(r.failure.httpStatus, 0);  // the retry rule reads it: unchanged
    // The answer had started, so an invalid request named there is not one that was never sent.
    s = textStream();
    s.insert(s.find("event: content_block_stop"),
             "event: error\ndata: {\"type\": \"error\", \"error\": {\"type\": \"invalid_request_error\", \"message\": \"planted\"}}\n\n");
    const auto invalid = runAll(s, 11);
    QCOMPARE(invalid.failure.kind, FailureKind::InvalidRequest);
    QCOMPARE(invalid.failure.httpStatus, 200);
    QVERIFY(!failedBeforeSending(invalid.failure));
}

// MG-1134 FR-027: usage counts as reported only with both counts as integers of 0 or more.
void TestStream::usageNeedsBothCounts() {
    struct Case {
        const char *start, *delta;
        bool reported;
    };
    const Case cases[] = {{"{\"input_tokens\":25,\"output_tokens\":1}", "{\"output_tokens\":15}", true},
                          {"{}", "{\"input_tokens\":25,\"output_tokens\":15}", true},
                          {"{}", "{}", false},
                          {"{}", "{\"output_tokens\":15}", false},
                          {"{\"input_tokens\":25}", "{}", false},
                          {"{\"input_tokens\":\"25\",\"output_tokens\":1}", "{\"output_tokens\":15}", false},
                          {"{\"input_tokens\":25,\"output_tokens\":1}", "{\"output_tokens\":null}", false},
                          {"{\"input_tokens\":-25,\"output_tokens\":1}", "{\"output_tokens\":15}", false},
                          // the output count of the opening message is a first value, never the final one
                          {"{\"input_tokens\":25,\"output_tokens\":1}", "{}", false},
                          // a cache count left out or null is 0; one that is there but unusable is not
                          {"{\"input_tokens\":25,\"cache_read_input_tokens\":null,\"cache_creation\":null}", "{\"output_tokens\":15}", true},
                          {"{\"input_tokens\":25,\"cache_creation_input_tokens\":\"3\"}", "{\"output_tokens\":15}", false},
                          {"{\"input_tokens\":25,\"cache_read_input_tokens\":-4}", "{\"output_tokens\":15}", false},
                          {"{\"input_tokens\":25,\"cache_creation\":{\"ephemeral_1h_input_tokens\":1.5}}", "{\"output_tokens\":15}", false},
                          {"{\"input_tokens\":25,\"cache_creation\":7}", "{\"output_tokens\":15}", false},
                          {"{\"input_tokens\":25}", "{\"output_tokens\":15,\"cache_read_input_tokens\":\"4\"}", false},
                          // MG-5240: a question has at least one input token, new or from the cache; without one the usage isn't given
                          {"{\"input_tokens\":0,\"output_tokens\":0}", "{\"output_tokens\":0}", false},
                          {"{\"input_tokens\":0,\"cache_read_input_tokens\":0}", "{\"output_tokens\":15}", false},
                          {"{\"input_tokens\":0,\"cache_read_input_tokens\":25}", "{\"output_tokens\":15}", true},
                          {"{\"input_tokens\":0,\"cache_creation_input_tokens\":25}", "{\"output_tokens\":15}", true}};
    for (const auto& c : cases) {
        std::string s = textStream();
        const auto swap = [&s](const std::string& from, const std::string& to) {
            const auto at = s.find(from);
            if (at != std::string::npos) s.replace(at, from.size(), to);
            return at != std::string::npos;
        };
        QVERIFY(swap("{\"input_tokens\":25,\"output_tokens\":1}", c.start));
        QVERIFY(swap("{\"output_tokens\":15}", c.delta));
        const auto r = runAll(s, 11);
        QVERIFY2(r.ok, r.failure.message.c_str());
        QVERIFY2(r.usage.reported == c.reported, (std::string(c.start) + " " + c.delta).c_str());
        if (c.reported)
            QVERIFY(r.usage.inputTokens + r.usage.cacheReadInputTokens + r.usage.cacheCreationInputTokens == 25 && r.usage.outputTokens == 15);
    }
}

// MG-5240 FR-015: a whole answer that this program refuses still says what it cost. Its counts are kept for the limits, but not as
// a given usage, so that the higher of them and the worst case is booked. An answer that broke off names none.
void TestStream::aRefusedAnswerKeepsItsCounts() {
    std::string broken = toolStream();
    broken.replace(broken.find(" 3}"), 3, " 3,");
    std::string nameless = toolStream();
    nameless.replace(nameless.find("suggest_chord"), 13, "");
    const auto whole = runAll(toolStream(), 64);
    QVERIFY(whole.ok && !whole.model.empty());
    for (const std::string& s : {broken, nameless}) {
        const auto r = runAll(s, s.size());
        QVERIFY(!r.ok && r.toolCalls.empty() && r.failure.kind == FailureKind::MalformedResponse);
        QVERIFY2(!r.usage.reported && r.usage.inputTokens == 472 && r.usage.outputTokens == 89, r.failure.code.c_str());
        QCOMPARE(r.model, whole.model);  // MG-5239 FR-030: paid at the price of the model that it names
    }
    const auto cut = runAll(broken.substr(0, broken.find("event: message_stop")), 64);
    QVERIFY(!cut.ok && !cut.usage.reported && cut.usage.inputTokens == 0 && cut.usage.outputTokens == 0);
    // MG-5239 FR-030: the name came with the first event, so every end after it keeps it; before it there is none.
    QCOMPARE(cut.model, whole.model);
    const auto stopped = runAll(textStream().substr(0, textStream().find("event: message_delta")) + "event: error\ndata: {\"type\":\"error\",\"error\":{\"type\":\"api_error\",\"message\":\"no\"}}\n\n", 64);
    QVERIFY(!stopped.ok && !stopped.model.empty());
    QVERIFY(runAll("event: ping\ndata: {\"type\": \"ping\"}\n\n", 64).model.empty());
}

void TestStream::unknownEventsAndDeltasAreIgnored() {
    std::string s = textStream();
    s.insert(s.find("event: content_block_stop"),
             "event: future_event\ndata: {\"type\":\"future_event\",\"x\":1}\n\n"
             "event: content_block_delta\ndata: {\"type\":\"content_block_delta\",\"index\":0,\"delta\":{\"type\":\"citations_delta\",\"citation\":{}}}\n\n");
    // a thinking block with thinking and signature deltas is never user-visible text
    s.insert(s.find("event: message_delta"),
             "event: content_block_start\ndata: {\"type\":\"content_block_start\",\"index\":1,\"content_block\":{\"type\":\"thinking\",\"thinking\":\"\"}}\n\n"
             "event: content_block_delta\ndata: {\"type\":\"content_block_delta\",\"index\":1,\"delta\":{\"type\":\"thinking_delta\",\"thinking\":\"secret plan\"}}\n\n"
             "event: content_block_delta\ndata: {\"type\":\"content_block_delta\",\"index\":1,\"delta\":{\"type\":\"signature_delta\",\"signature\":\"abc\"}}\n\n"
             "event: content_block_stop\ndata: {\"type\":\"content_block_stop\",\"index\":1}\n\n");
    MessageStreamAccumulator acc;
    const auto r = runAll(s, 17, &acc);
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(r.text, std::string("Hello w\xC3\xB6rld \xE2\x99\xAB"));
    QCOMPARE(acc.pings(), 1);
}

void TestStream::protocolViolations() {
    const std::string s = textStream();
    struct Case { std::string bytes; const char* code; };
    std::string beforeStart = s.substr(s.find("event: content_block_start"));
    std::string badIndex = s;
    badIndex.replace(badIndex.find("\"index\":0,\"content_block\""), 9, "\"index\":4");
    std::string nameMismatch = s;
    nameMismatch.replace(nameMismatch.find("event: ping"), 11, "event: pong");
    std::string notJson = "event: message_start\ndata: {not json\n\n";
    std::string openAtStop = s;
    openAtStop.erase(openAtStop.find("event: content_block_stop"), std::string("event: content_block_stop\ndata: {\"type\":\"content_block_stop\",\"index\":0}\n\n").size());
    const std::vector<Case> cases = {{beforeStart, "stream.protocol"}, {badIndex, "stream.protocol"}, {nameMismatch, "stream.malformed"},
                                     {notJson, "stream.malformed"}, {openAtStop, "stream.protocol"}};
    for (const auto& c : cases) {
        const auto r = runAll(c.bytes, 6);
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.code, std::string(c.code));
    }
}

void TestStream::boundsAreEnforced() {
    SseDecoder small(64);
    std::vector<SseEvent> ev;
    QVERIFY(!small.feed("data: " + std::string(100, 'x'), ev));  // no terminator, over the bound
    QVERIFY(small.failed());
    QVERIFY(!small.feed("\n\n", ev));  // stays failed
    StreamLimits lim;
    lim.maxTextBytes = 8;
    MessageStreamAccumulator acc(lim);
    SseDecoder d;
    const std::string s = textStream();
    d.feed(s, ev);
    bool ok = true;
    for (const auto& e : ev) ok = acc.onEvent(e) && ok;
    QVERIFY(!ok);
    QCOMPARE(acc.result().failure.code, std::string("stream.too_large"));
}

void TestStream::refusalInStream() {
    std::string s = textStream();
    s.replace(s.find("\"stop_reason\":\"end_turn\""), 24, "\"stop_reason\":\"refusal\"");
    const auto r = runAll(s, 8);
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::Refusal);
    QVERIFY(r.text.empty());
}

MG_QTEST_GUILESS_MAIN(test_stream, TestStream)
#include "test_stream.moc"
