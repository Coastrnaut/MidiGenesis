// MG-1210: the Claude Code CLI tool bridge (per-loop stdio MCP server). A scripted MCP client stands in for the CLI; no
// real `claude` program runs. Contracts: specs/1210-mg-1210-bridge-mcp-server/contracts/{mcp-subset,pipe-protocol}.md.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QLocalServer>
#include <QLocalSocket>
#include <QProcess>
#include <QScopeGuard>
#include <QSemaphore>
#include <QThread>
#include <QUuid>
#include <QtTest>
#include <functional>
#include <map>
#include <memory>

#include "bridge_server.h"
#include "midigenesis/ai/toolloop.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::clibridge;

namespace {
ToolDefinition def(const std::string& name, const std::string& description) {
    ToolDefinition d;
    d.name = name;
    d.description = description;
    d.inputSchema = Json::parse(R"({"type":"object","properties":{"track":{"type":"string"}},"required":["track"],"additionalProperties":false})").value();
    return d;
}
std::vector<ClientTool> cellTools() {
    std::vector<ClientTool> v;
    for (const auto& [n, d] : std::vector<std::pair<std::string, std::string>>{
             {"read_track", "Read a track."}, {"score_summary", "Summarise the score."}, {"propose_change", "Stage a proposal."}}) {
        ClientTool t;
        t.definition = def(n, d);
        t.handler = [n](const Json& in) {
            if (in["track"].asString() == "locked") return ToolOutcome{false, "track is locked"};
            return ToolOutcome{true, n + ":" + in["track"].asString()};
        };
        v.push_back(t);
    }
    return v;
}
// The parent side as the pipe protocol defines it, answering in process (MG-1211 is the real host).
Json answerFor(const std::vector<ClientTool>& tools, const Json& msg, std::vector<Json>* seen) {
    if (seen) seen->push_back(msg);
    Json a = Json::object();
    const std::string op = msg["op"].asString();
    a["ok"] = true;
    if (op == "list") {
        Json list = Json::array();
        for (const auto& t : tools) list.push(toolDefinitionJson(t.definition));
        a["tools"] = list;
    } else if (op == "call") {
        for (const auto& t : tools)
            if (t.definition.name == msg["name"].asString()) {
                const auto out = t.handler(msg["input"]);
                a["content"] = out.content;
                a["isError"] = !out.ok;
            }
    }
    return a;
}
class FakeLink : public BridgeLink {
public:
    explicit FakeLink(std::vector<ClientTool> t) : tools(std::move(t)) {}
    std::optional<Json> request(const Json& m) override {
        if (broken) return std::nullopt;
        return answerFor(tools, m, &seen);
    }
    std::vector<ClientTool> tools;
    std::vector<Json> seen;
    bool broken = false;
};
Json rpc(const McpBridgeServer::Reply& r) { return r.line ? Json::parse(*r.line).value() : Json(); }
std::string call(int id, const std::string& name, const std::string& track) {
    return R"({"jsonrpc":"2.0","id":)" + std::to_string(id) + R"(,"method":"tools/call","params":{"name":")" + name +
           R"(","arguments":{"track":")" + track + R"("}}})";
}
}  // namespace

class CliBridgeServerTest : public QObject {
    Q_OBJECT
private slots:
    void listsExactlyTheParentTools() {
        FakeLink link(cellTools());
        McpBridgeServer s(link);
        QVERIFY(s.start());
        const Json r = rpc(s.handleLine(R"({"jsonrpc":"2.0","id":1,"method":"tools/list"})"));
        const Json& listed = r["result"]["tools"];
        QCOMPARE(listed.size(), link.tools.size());
        for (std::size_t i = 0; i < link.tools.size(); ++i)
            QCOMPARE(listed.asArray()[i].dump(), toolDefinitionJson(link.tools[i].definition).dump());  // byte for byte, same order
    }
    void initializeNamesMgcell() {
        FakeLink link(cellTools());
        McpBridgeServer s(link);
        QVERIFY(s.start());
        const Json r = rpc(s.handleLine(R"({"jsonrpc":"2.0","id":0,"method":"initialize","params":{"protocolVersion":"2025-03-26"}})"));
        QCOMPARE(r["result"]["serverInfo"]["name"].asString(), std::string("mgcell"));
        QCOMPARE(r["result"]["protocolVersion"].asString(), std::string("2025-03-26"));
        QVERIFY(r["result"]["capabilities"]["tools"].isObject());
        QVERIFY(!r["result"]["capabilities"].contains("resources"));
        const Json other = rpc(s.handleLine(R"({"jsonrpc":"2.0","id":2,"method":"initialize","params":{"protocolVersion":"1999-01-01"}})"));
        QCOMPARE(other["result"]["protocolVersion"].asString(), std::string(kDefaultProtocolVersion));
        QVERIFY(!s.handleLine(R"({"jsonrpc":"2.0","method":"notifications/initialized"})").line);  // never answered
        QVERIFY(rpc(s.handleLine(R"({"jsonrpc":"2.0","id":3,"method":"ping"})"))["result"].isObject());
    }
    void callRoundTripsLikeInProcess() {
        FakeLink link(cellTools());
        McpBridgeServer s(link);
        QVERIFY(s.start());
        const Json r = rpc(s.handleLine(call(5, "read_track", "bass")));
        const auto direct = link.tools[0].handler(Json::parse(R"({"track":"bass"})").value());
        QCOMPARE(r["result"]["content"].asArray()[0]["text"].asString(), direct.content);
        QCOMPARE(r["result"]["isError"].asBool(true), !direct.ok);
        QCOMPARE(r["id"].asInt(), std::int64_t(5));
        QCOMPARE(link.seen.back()["id"].asString(), std::string("mcp-1"));
        QCOMPARE(link.seen.back()["op"].asString(), std::string("call"));
    }
    void parentErrorRelayedAsIsError() {
        FakeLink link(cellTools());
        McpBridgeServer s(link);
        QVERIFY(s.start());
        const Json r = rpc(s.handleLine(call(6, "propose_change", "locked")));
        QCOMPARE(r["result"]["content"].asArray()[0]["text"].asString(), std::string("track is locked"));
        QVERIFY(r["result"]["isError"].asBool(false));
    }
    void unlistedToolRefusedNotForwarded() {
        FakeLink link(cellTools());
        McpBridgeServer s(link);
        QVERIFY(s.start());
        const Json r = rpc(s.handleLine(call(7, "Bash", "rm -rf /")));
        QCOMPARE(r["error"]["code"].asInt(), std::int64_t(-32602));
        QCOMPARE(r["error"]["message"].asString(), std::string("unknown tool"));
        QCOMPARE(link.seen.back()["op"].asString(), std::string("refused"));
        QCOMPARE(link.seen.back()["name"].asString(), std::string("Bash"));
        QVERIFY(!link.seen.back().contains("input"));  // the input never leaves the bridge
        QCOMPARE(s.forwardedCalls(), 0);
        const Json bad = rpc(s.handleLine(R"({"jsonrpc":"2.0","id":8,"method":"tools/call","params":{"name":"read_track","arguments":[1]}})"));
        QCOMPARE(bad["error"]["code"].asInt(), std::int64_t(-32602));
        QCOMPARE(s.forwardedCalls(), 0);
    }
    void otherMethodsNotFound() {
        FakeLink link(cellTools());
        McpBridgeServer s(link);
        QVERIFY(s.start());
        for (const char* m : {"resources/list", "prompts/list", "resources/read", "sampling/createMessage", "roots/list"}) {
            const Json r = rpc(s.handleLine(std::string(R"({"jsonrpc":"2.0","id":9,"method":")") + m + "\"}"));
            QCOMPARE(r["error"]["code"].asInt(), std::int64_t(-32601));
        }
    }
    void malformedLineParseError() {
        FakeLink link(cellTools());
        McpBridgeServer s(link);
        QVERIFY(s.start());
        const auto reply = s.handleLine("{not json");
        QCOMPARE(rpc(reply)["error"]["code"].asInt(), std::int64_t(-32700));
        QVERIFY(!reply.end);  // keeps serving
    }
    void oversizeLineRefused() {
        FakeLink link(cellTools());
        McpBridgeServer s(link);
        QVERIFY(s.start());
        const std::string big(kBridgeLineBound + 1, 'x');
        const auto reply = s.handleLine(big);
        QVERIFY(reply.end);
        QCOMPARE(rpc(reply)["error"]["code"].asInt(), std::int64_t(-32600));
    }
    void brokenPipeEndsBridge() {
        FakeLink link(cellTools());
        McpBridgeServer s(link);
        QVERIFY(s.start());
        link.broken = true;
        const auto reply = s.handleLine(call(10, "read_track", "bass"));
        QVERIFY(reply.end);
        QCOMPARE(rpc(reply)["error"]["code"].asInt(), std::int64_t(-32603));
        FakeLink dead(cellTools());
        dead.broken = true;
        McpBridgeServer s2(dead);
        QVERIFY(!s2.start());  // no list, no serving
    }
    // FR-006 over the real pipe: a host that stays silent, sends something that is no JSON, or never ends its line gives no answer; the
    // link is then closed and the request is not sent again. The host answers from a thread of its own; "answers" shows that the set-up
    // works. The wait is short here; the program's own wait is 120 seconds.
    void silentAndMalformedPipesEndTheLink() {
        QCOMPARE(kBridgeCallWaitMs, 120000);
        for (const QString& mode : {QStringLiteral("answers"), QStringLiteral("silent"), QStringLiteral("malformed"), QStringLiteral("endless")}) {
            const QString name = "mgcell-test-" + QUuid::createUuid().toString(QUuid::Id128).left(16);
            QSemaphore listening;
            bool ok = false;
            int requests = 0;
            std::unique_ptr<QThread> host(QThread::create([&] {
                QLocalServer server;
                ok = server.listen(name);
                listening.release();
                if (!ok || !server.waitForNewConnection(20000)) return;
                std::unique_ptr<QLocalSocket> peer(server.nextPendingConnection());
                QByteArray in;
                QElapsedTimer t;
                t.start();
                while (!in.contains('\n') && t.elapsed() < 20000) {
                    peer->waitForReadyRead(100);
                    in += peer->readAll();
                }
                if (mode == "answers") peer->write("{\"ok\":true}\n");
                if (mode == "malformed") peer->write("no json here\n");
                if (mode == "endless") peer->write(QByteArray(static_cast<qsizetype>(kBridgeLineBound) + 2, 'x'));
                while (peer->state() == QLocalSocket::ConnectedState && t.elapsed() < 30000) {
                    if (peer->bytesToWrite() > 0) peer->waitForBytesWritten(50);
                    peer->waitForReadyRead(50);
                    in += peer->readAll();
                }
                requests = static_cast<int>(in.count('\n'));
            }));
            host->start();
            const auto stop = qScopeGuard([&] { host->wait(); });
            QVERIFY(listening.tryAcquire(1, 20000));
            {
                auto link = connectLocalPipe(name.toStdString(), mode == "silent" ? 300 : 15000);
                QVERIFY(link);
                Json ask = Json::object();
                ask["op"] = "list";
                QElapsedTimer t;
                t.start();
                const auto answer = link->request(ask);
                if (mode == "answers") {
                    QVERIFY(answer && (*answer)["ok"].asBool(false));
                } else {
                    QVERIFY2(!answer, qPrintable(mode));
                    if (mode == "silent") QVERIFY(t.elapsed() >= 300);
                    else QVERIFY2(t.elapsed() < 15000, qPrintable(mode));  // refused for what came, not for the time
                    QVERIFY(!link->request(ask));                          // ended: not sent again
                }
            }
            host->wait();
            QVERIFY(ok);
            QCOMPARE(requests, 1);
        }
    }
    // End to end: the bridge as a child process over a real local pipe.
    void processBridgeOverLocalPipe() {
        const auto tools = cellTools();
        QLocalServer host;
#ifdef Q_OS_WIN
        const QString name = "mgcell-test-" + QUuid::createUuid().toString(QUuid::Id128);
#else
        // Short: off Windows the name is part of a socket path, which macOS limits to 103 characters.
        const QString name = "mgcell-test-" + QUuid::createUuid().toString(QUuid::Id128).left(16);
#endif
        QVERIFY(host.listen(name));
        QProcess bridge;
        bridge.start(QStringLiteral(MG_QT_TESTS_EXE), {"cli_bridge_server", "--pipe", name});
        QVERIFY(bridge.waitForStarted(10000));
        QLocalSocket* peer = nullptr;
        QByteArray inbox, out;
        std::vector<Json> seen;
        auto pump = [&](int ms) {
            if (!peer && host.waitForNewConnection(ms)) peer = host.nextPendingConnection();
            if (peer) {
                peer->waitForReadyRead(ms);
                inbox += peer->readAll();
                while (inbox.contains('\n')) {
                    const auto nl = inbox.indexOf('\n');
                    const auto msg = Json::parse(inbox.left(nl).toStdString()).value();
                    inbox.remove(0, nl + 1);
                    const std::string line = answerFor(tools, msg, &seen).dump() + "\n";
                    peer->write(line.data(), static_cast<qint64>(line.size()));
                    peer->waitForBytesWritten(1000);
                }
            }
            bridge.waitForReadyRead(ms);
            out += bridge.readAllStandardOutput();
        };
        auto exchange = [&](const std::string& line) -> Json {
            bridge.write((line + "\n").c_str());
            QElapsedTimer t;
            t.start();
            while (!out.contains('\n') && t.elapsed() < 20000) pump(20);
            const auto nl = out.indexOf('\n');
            if (nl < 0) return Json();
            const auto r = Json::parse(out.left(nl).toStdString());
            out.remove(0, nl + 1);
            return r ? r.value() : Json();
        };
        const Json init = exchange(R"({"jsonrpc":"2.0","id":0,"method":"initialize","params":{"protocolVersion":"2025-06-18"}})");
        QCOMPARE(init["result"]["serverInfo"]["name"].asString(), std::string("mgcell"));
        const Json list = exchange(R"({"jsonrpc":"2.0","id":1,"method":"tools/list"})");
        QCOMPARE(list["result"]["tools"].size(), tools.size());
        for (std::size_t i = 0; i < tools.size(); ++i) QCOMPARE(list["result"]["tools"].asArray()[i].dump(), toolDefinitionJson(tools[i].definition).dump());
        const Json r = exchange(call(2, "score_summary", "lead"));
        QCOMPARE(r["result"]["content"].asArray()[0]["text"].asString(), tools[1].handler(Json::parse(R"({"track":"lead"})").value()).content);
        QCOMPARE(seen.size(), std::size_t(2));  // one list, one call
        // The host goes away: the next call gets an error answer and the bridge ends on its own.
        peer->disconnectFromServer();
        host.close();
        const Json gone = exchange(call(3, "read_track", "bass"));
        QCOMPARE(gone["error"]["code"].asInt(), std::int64_t(-32603));
        QVERIFY(bridge.waitForFinished(10000));
        QCOMPARE(bridge.exitCode(), 3);
    }
};

MG_QTEST_GUILESS_MAIN(test_cli_bridge_server, CliBridgeServerTest)
#include "test_cli_bridge_server.moc"
