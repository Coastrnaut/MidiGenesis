// MG-1211: the bridge host answers forwarded tool calls exactly as the API tool loop runs them in process: same
// results, events, invalid-input counting, clipping or byte bound, journal hooks and stop rules; the per-turn limit is a
// whole-loop cap. Side by side with ai::runToolLoop over a scripted provider (mock; no real model, no real CLI).
// Contract: specs/1211-mg-1211-bridge-host/contracts/host.md.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QLocalSocket>
#include <QProcess>
#include <QtTest>

#include "bridge_host.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::clibridge;

namespace {
Json parse(const char* s) { return Json::parse(s).value(); }

ClientTool readTrack() {
    ClientTool t;
    t.definition.name = "read_track";
    t.definition.description = "Read a track.";
    t.definition.inputSchema = parse(R"({"type":"object","properties":{"track":{"type":"string"}},"required":["track"],"additionalProperties":false})");
    t.handler = [](const Json& in) {
        const std::string tr = in["track"].asString();
        if (tr == "locked") return ToolOutcome{false, "refused: track is locked"};
        if (tr == "long") return ToolOutcome{true, std::string(300, 'x')};
        return ToolOutcome{true, tr == "bass" ? "C2 E2 G2" : "kick snare"};
    };
    return t;
}
std::vector<ClientTool> cellTools() { return {readTrack()}; }

StructuredResponse toolUse(std::vector<ToolCall> calls) {
    StructuredResponse r;
    r.ok = true;
    r.toolCalls = std::move(calls);
    r.stopReason = StopReason::ToolUse;
    r.stopReasonRaw = "tool_use";
    return r;
}
StructuredResponse endTurn() {
    StructuredResponse r;
    r.ok = true;
    r.text = "{}";
    r.stopReason = StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    return r;
}
StructuredRequest startRequest() {
    StructuredRequest r;
    r.model = "m";
    r.system = "sys";
    r.maxTokens = 100;
    r.turns = {{"user", "Go."}};
    return r;
}
Json callMsg(const ToolCall& c) {
    Json m = Json::object();
    m["op"] = "call";
    m["id"] = c.id;
    m["name"] = c.name;
    m["input"] = c.input;
    return m;
}
Json opMsg(const char* op) {
    Json m = Json::object();
    m["op"] = op;
    return m;
}
ToolCall call(const char* id, const char* track) {
    Json in = Json::object();
    in["track"] = track;
    return {id, "read_track", in};
}

struct Side {
    std::vector<ToolResult> results;
    std::vector<ToolLoopEvent> log;
    std::optional<ProviderFailure> failure;
};
// The API loop over `turns` (one tool_use answer per element, then end_turn).
Side viaLoop(const std::vector<std::vector<ToolCall>>& turns, std::vector<ClientTool> tools, ToolLoopOptions opts) {
    std::vector<StructuredResponse> script;
    for (const auto& t : turns) script.push_back(toolUse(t));
    script.push_back(endTurn());
    ScriptedModelProvider provider("mock-loop", claudeCapabilities(), script);
    opts.correlationId = "cmp";
    const auto r = runToolLoop(provider, startRequest(), tools, opts);
    Side s;
    for (const auto& turn : r.transcript)
        for (const auto& tr : turn.toolResults) s.results.push_back(tr);
    s.log = r.log;
    if (r.failure.kind != FailureKind::None) s.failure = r.failure;
    return s;
}
// The same calls through the host, one message each.
Side viaHost(const std::vector<std::vector<ToolCall>>& turns, std::vector<ClientTool> tools, ToolLoopOptions opts) {
    opts.correlationId = "cmp";
    BridgeHost host(std::move(tools), opts);
    Side s;
    for (const auto& t : turns)
        for (const auto& c : t) {
            const Json a = host.handle(callMsg(c));
            if (!a["ok"].asBool(false)) break;
            s.results.push_back({c.id, a["content"].asString(), a["isError"].asBool(false)});
        }
    s.log = host.log();
    s.failure = host.failure();
    return s;
}
void sameSides(const Side& a, const Side& b) {
    QCOMPARE(a.results.size(), b.results.size());
    for (std::size_t i = 0; i < a.results.size(); ++i) {
        QCOMPARE(a.results[i].toolUseId, b.results[i].toolUseId);
        QCOMPARE(a.results[i].content, b.results[i].content);
        QCOMPARE(a.results[i].isError, b.results[i].isError);
    }
    QCOMPARE(a.log.size(), b.log.size());
    for (std::size_t i = 0; i < a.log.size(); ++i) {
        QCOMPARE(a.log[i].toolUseId, b.log[i].toolUseId);
        QCOMPARE(a.log[i].tool, b.log[i].tool);
        QCOMPARE(a.log[i].executed, b.log[i].executed);
        QCOMPARE(a.log[i].isError, b.log[i].isError);
        QCOMPARE(a.log[i].note, b.log[i].note);
        QCOMPARE(a.log[i].correlationId, b.log[i].correlationId);
    }
    QCOMPARE(a.failure.has_value(), b.failure.has_value());
    if (a.failure) QCOMPARE(a.failure->code, b.failure->code);
}

const char* kPlan = "MGL 1\nCOMPOSITION \"Bridge host\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

class RecordingJournal : public ToolLoopJournal {
public:
    std::vector<std::string> hooks;
    std::optional<ToolOutcome> saved;
    bool refuseBefore = false;
    std::optional<StructuredResponse> savedResponse(int) override { return std::nullopt; }
    std::optional<ProviderFailure> beforeSend(int, const StructuredRequest&) override { return std::nullopt; }
    std::optional<ProviderFailure> afterResponse(int, const StructuredResponse&) override { return std::nullopt; }
    std::optional<ToolOutcome> savedToolResult(int, const ToolCall& c) override {
        hooks.push_back("saved:" + c.id);
        auto s = saved;
        saved.reset();
        return s;
    }
    std::optional<ProviderFailure> beforeTool(int, const ToolCall& c) override {
        hooks.push_back("before:" + c.id);
        if (refuseBefore) return makeFailure(FailureKind::Cancelled, "journal.refused", "stop");
        return std::nullopt;
    }
    std::optional<ProviderFailure> afterTool(int, const ToolCall& c, const ToolOutcome&) override {
        hooks.push_back("after:" + c.id);
        return std::nullopt;
    }
};
}  // namespace

class CliBridgeHostTest : public QObject {
    Q_OBJECT
private slots:
    // US1 / SC-001: identical results and events for valid calls, including a handler-reported error.
    void sameResultsAndEventsAsToolLoop() {
        const std::vector<std::vector<ToolCall>> turns{{call("c1", "bass"), call("c2", "drums")}, {call("c3", "locked")}};
        sameSides(viaLoop(turns, cellTools(), {}), viaHost(turns, cellTools(), {}));
    }
    // US1 scenario 2 / SC-004: the real MG-611 song tools on a snapshot with a locked BASS track refuse identically.
    void lockedTrackRefusedLikeInProcess() {
        mgl::Project p;
        p.plan = *mgl::parseText(kPlan).document;
        p.score = *mgl::compile(p.plan).composition;
        for (auto& t : p.score.tracks)
            if (t.name == "BASS") t.locked = true;
        auto created = orch::CompositionState::create(p);
        QVERIFY(created.ok());
        auto policy = std::make_shared<orch::RoleToolPolicy>();
        auto toolsFor = [&] { return std::make_shared<orch::RoleToolSession>("harmony_specialist", created.state->current(), policy); };
        auto s1 = toolsFor();
        auto s2 = toolsFor();
        Json in = Json::object();
        in["kind"] = "transaction";
        in["change"] = R"({"ops":[{"op":"adjust_track","track":"BASS","program":40}]})";
        in["reason"] = "warmer bass program";
        const std::vector<std::vector<ToolCall>> turns{{{"p1", "song_propose_change", in}}};
        const Side loop = viaLoop(turns, s1->clientTools(std::nullopt), {});
        const Side host = viaHost(turns, s2->clientTools(std::nullopt), {});
        sameSides(loop, host);
        QCOMPARE(host.results.size(), std::size_t{1});
        QVERIFY(host.results[0].isError);
        QVERIFY(host.results[0].content.find("lock") != std::string::npos);
        QVERIFY(s2->takeProposals().empty());
    }
    // US2 scenarios 1-2 / SC-002: same error text, counted, stop at maxInvalidInputs + 1.
    void invalidInputCountedAndStops() {
        Json bad = Json::object();
        bad["trak"] = "bass";
        const std::vector<std::vector<ToolCall>> turns{{{"i1", "read_track", bad}}, {{"i2", "read_track", bad}}, {{"i3", "read_track", bad}}};
        const Side loop = viaLoop(turns, cellTools(), {});
        const Side host = viaHost(turns, cellTools(), {});
        sameSides(loop, host);
        QVERIFY(host.failure && host.failure->code == "tool.invalid_input");
        BridgeHost h(cellTools(), {});
        for (const auto& t : turns) h.handle(callMsg(t[0]));
        QCOMPARE(h.invalidInputs(), 3);
        const Json after = h.handle(callMsg(call("x", "bass")));
        QCOMPARE(after["code"].asString(), std::string("bridge.stopped"));
        QCOMPARE(h.toolCallsExecuted(), 0);
    }
    // US2 scenario 3 / SC-003: whole-loop cap = clamp(maxIterations,1,32) x maxToolCallsPerTurn; nothing runs after.
    void callCapStops() {
        ToolLoopOptions o;
        o.maxIterations = 2;
        o.maxToolCallsPerTurn = 2;
        BridgeHost h(cellTools(), o);
        QCOMPARE(h.callCap(), 4);
        for (int i = 1; i <= 4; ++i) QVERIFY(h.handle(callMsg(call(bridgeCallId(i).c_str(), "bass")))["ok"].asBool(false));
        const Json a = h.handle(callMsg(call("mcp-5", "bass")));
        QCOMPARE(a["code"].asString(), std::string("bridge.stopped"));
        QCOMPARE(h.failure()->code, std::string("tool.too_many_calls"));
        QCOMPARE(h.toolCallsExecuted(), 4);
        o.maxIterations = 99;
        QCOMPARE(BridgeHost(cellTools(), o).callCap(), 64);
    }
    // FR-003: clipping and the byte bound match the loop.
    void resultBoundMatches() {
        const std::vector<std::vector<ToolCall>> turns{{call("l1", "long")}};
        ToolLoopOptions clip;
        clip.maxResultChars = 100;
        sameSides(viaLoop(turns, cellTools(), clip), viaHost(turns, cellTools(), clip));
        ToolLoopOptions bound;
        bound.resultBoundBytes = 200;
        const Side host = viaHost(turns, cellTools(), bound);
        sameSides(viaLoop(turns, cellTools(), bound), host);
        QVERIFY(host.results[0].content.rfind("gen.result_too_large: 300 bytes > bound 200", 0) == 0);
    }
    // US3 scenario 1: a refusal notice stops with tool.unknown; later calls run nothing.
    void refusalNoticeStopsUnknown() {
        BridgeHost h(cellTools(), {});
        Json n = opMsg("refused");
        n["name"] = "shell";
        QVERIFY(h.handle(n)["ok"].asBool(false));
        QCOMPARE(h.failure()->code, std::string("tool.unknown"));
        QCOMPARE(h.log().back().note, std::string("unknown tool refused"));
        QCOMPARE(h.handle(callMsg(call("mcp-1", "bass")))["code"].asString(), std::string("bridge.stopped"));
        QCOMPARE(h.toolCallsExecuted(), 0);
        // the host's own guard for an unlisted name in a call matches the loop
        const std::vector<std::vector<ToolCall>> turns{{{"u1", "shell", Json::object()}}};
        sameSides(viaLoop(turns, cellTools(), {}), viaHost(turns, cellTools(), {}));
    }
    // US3 scenario 2: hooks in order, a saved result is reused, a journal refusal stops the host.
    void journalHooksInOrder() {
        RecordingJournal j;
        ToolLoopOptions o;
        o.journal = &j;
        BridgeHost h(cellTools(), o);
        h.handle(callMsg(call("mcp-1", "bass")));
        j.saved = ToolOutcome{true, "saved text"};
        const Json a = h.handle(callMsg(call("mcp-2", "bass")));
        QCOMPARE(a["content"].asString(), std::string("saved text"));
        QCOMPARE(h.log().back().note, std::string("ok (saved)"));
        QCOMPARE(h.replayedToolResults(), 1);
        QCOMPARE(h.toolCallsExecuted(), 1);
        const std::vector<std::string> want{"saved:mcp-1", "before:mcp-1", "after:mcp-1", "saved:mcp-2"};
        QCOMPARE(j.hooks, want);
        j.refuseBefore = true;
        QCOMPARE(h.handle(callMsg(call("mcp-3", "bass")))["code"].asString(), std::string("bridge.stopped"));
        QCOMPARE(h.failure()->code, std::string("journal.refused"));
    }
    // Edge case: malformed messages are protocol errors, not invalid tool inputs.
    void malformedMessageIsProtocolError() {
        BridgeHost h(cellTools(), {});
        QCOMPARE(h.handle(Json("x"))["code"].asString(), std::string("bridge.protocol"));
        QCOMPARE(h.handle(opMsg("dance"))["code"].asString(), std::string("bridge.protocol"));
        Json noName = opMsg("call");
        noName["id"] = "mcp-1";
        QCOMPARE(h.handle(noName)["code"].asString(), std::string("bridge.protocol"));
        QCOMPARE(h.invalidInputs(), 0);
        QVERIFY(!h.stopped());
        const Json list = h.handle(opMsg("list"));
        QCOMPARE(list["tools"].asArray().size(), std::size_t{1});
        QCOMPARE(list["tools"].asArray()[0]["name"].asString(), std::string("read_track"));
    }
    // T008 / FR-009: the bridge process talks to BridgeHostServer; a second connection is closed.
    void bridgeProcessThroughHostServer() {
        BridgeHost host(cellTools(), {});
        BridgeHostServer server(host);
        QVERIFY(server.listen());
        QProcess bridge;
        bridge.start(QStringLiteral(MG_QT_TESTS_EXE), {QStringLiteral("cli_bridge_server"), QStringLiteral("--pipe"), QString::fromStdString(server.name())});
        QVERIFY(bridge.waitForStarted(10000));
        const QByteArray in = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-06-18\"}}\n"
                              "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/list\"}\n"
                              "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":{\"name\":\"read_track\",\"arguments\":{\"track\":\"bass\"}}}\n";
        bridge.write(in);
        QByteArray out;
        QElapsedTimer t;
        t.start();
        bool extraTried = false;
        while (t.elapsed() < 30000 && out.count('\n') < 3) {
            server.poll(50);
            if (server.connected() && !extraTried) {
                extraTried = true;
                QLocalSocket extra;
                extra.connectToServer(QString::fromStdString(server.name()));
                extra.waitForConnected(1000);
                server.poll(50);
            }
            bridge.waitForReadyRead(10);
            out += bridge.readAllStandardOutput();
        }
        bridge.closeWriteChannel();
        while (bridge.state() != QProcess::NotRunning && t.elapsed() < 40000) {
            server.poll(20);
            bridge.waitForFinished(20);
        }
        out += bridge.readAllStandardOutput();
        QCOMPARE(bridge.exitCode(), 0);
        const auto lines = out.split('\n');
        QVERIFY(lines.size() >= 3);
        const Json listed = Json::parse(lines[1].toStdString()).value();
        QCOMPARE(listed["result"]["tools"].asArray()[0]["name"].asString(), std::string("read_track"));
        const Json called = Json::parse(lines[2].toStdString()).value();
        QCOMPARE(called["result"]["content"].asArray()[0]["text"].asString(), std::string("C2 E2 G2"));
        QCOMPARE(host.log().size(), std::size_t{1});
        QCOMPARE(host.log()[0].toolUseId, std::string("mcp-1"));
        QCOMPARE(server.extraConnectionsRefused(), 1);
    }
    // MG-1210 FR-007, the parent's side: a line over 1 MiB is refused, whatever it holds, and no tool runs. The same call in a short line runs.
    void lineOverTheBoundIsRefused() {
        for (const bool tooLong : {false, true}) {
            BridgeHost host(cellTools(), {});
            BridgeHostServer server(host);
            QVERIFY(server.listen());
            QLocalSocket bridge;
            bridge.connectToServer(QString::fromStdString(server.name()));
            QVERIFY(bridge.waitForConnected(5000));
            QByteArray line = QByteArray::fromStdString(callMsg(call("mcp-1", "bass")).dump());
            if (tooLong) line += QByteArray(static_cast<qsizetype>(kBridgeLineBound), ' ');
            bridge.write(line + '\n');
            QByteArray answer;
            QElapsedTimer t;
            t.start();
            while (!answer.contains('\n') && t.elapsed() < 30000) {
                server.poll(20);
                bridge.waitForReadyRead(10);
                answer += bridge.readAll();
            }
            QVERIFY(answer.contains('\n'));
            const Json a = Json::parse(answer.left(answer.indexOf('\n')).toStdString()).value();
            QCOMPARE(a["ok"].asBool(!tooLong), !tooLong);
            if (tooLong) QCOMPARE(a["code"].asString(), std::string("bridge.protocol"));
            QCOMPARE(host.toolCallsExecuted(), tooLong ? 0 : 1);
        }
    }
    // MG-5342 (FR-007 of MG-1210, the parent's side): the refusal of such a line is the last answer, whether the line comes whole or in
    // pieces; then the parent ends the connection. A line of exactly 1 MiB is answered, and the bridge goes on.
    void lineOverTheBoundEndsTheBridge() {
        const QByteArray shortCall = QByteArray::fromStdString(callMsg(call("mcp-2", "bass")).dump()) + '\n';
        for (const QString& way : {QStringLiteral("whole"), QStringLiteral("pieces"), QStringLiteral("at the bound")}) {
            BridgeHost host(cellTools(), {});
            BridgeHostServer server(host);
            QVERIFY(server.listen());
            QLocalSocket bridge;
            bridge.connectToServer(QString::fromStdString(server.name()));
            QVERIFY(bridge.waitForConnected(5000));
            const bool fits = way == QStringLiteral("at the bound");
            QByteArray line = QByteArray::fromStdString(callMsg(call("mcp-1", "bass")).dump());
            line += QByteArray(static_cast<qsizetype>(kBridgeLineBound) + (fits ? 0 : 1) - line.size(), ' ');
            const QByteArray rest = (way == QStringLiteral("pieces") ? QByteArray(1000, ' ') : QByteArray()) + '\n' + shortCall;
            QByteArray answers;
            QElapsedTimer t;
            t.start();
            const auto pump = [&] {
                server.poll(20);
                if (bridge.state() == QLocalSocket::ConnectedState) bridge.waitForReadyRead(10);
                answers += bridge.readAll();
            };
            if (way == QStringLiteral("pieces")) {  // the rest is sent when the first piece has its answer
                bridge.write(line);
                while (!answers.contains('\n') && t.elapsed() < 30000) pump();
                bridge.write(rest);
            } else {
                bridge.write(line + rest);
            }
            if (fits) {
                while (answers.count('\n') < 2 && t.elapsed() < 30000) pump();
                QCOMPARE(answers.count('\n'), 2);
                QCOMPARE(host.toolCallsExecuted(), 2);
                QVERIFY(server.connected());
                continue;
            }
            while (!answers.contains('\n') && t.elapsed() < 30000) pump();
            t.restart();
            while ((server.connected() || bridge.state() == QLocalSocket::ConnectedState) && t.elapsed() < 10000) pump();
            const qint64 ended = t.elapsed();
            QVERIFY2(!server.connected(), qPrintable(way + QStringLiteral(": the parent keeps serving after the refusal")));
            QVERIFY2(ended < 1500, qPrintable(QStringLiteral("%1: the connection ended %2 ms after the refusal").arg(way).arg(ended)));  // FR-002
            QVERIFY(!server.poll(0));
            QVERIFY(bridge.state() != QLocalSocket::ConnectedState);
            QVERIFY2(answers.count('\n') == 1, qPrintable(QStringLiteral("%1: %2 answers").arg(way).arg(answers.count('\n'))));
            const Json a = Json::parse(answers.left(answers.indexOf('\n')).toStdString()).value();
            QCOMPARE(a["code"].asString(), std::string("bridge.protocol"));
            QCOMPARE(host.toolCallsExecuted(), 0);
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_cli_bridge_host, CliBridgeHostTest)
#include "test_cli_bridge_host.moc"
