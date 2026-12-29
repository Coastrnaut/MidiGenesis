// MG-1212 test program `cli_bridge_fake_claude`: a stand-in for the Claude Code CLI (mock; never a real model). It takes
// the CLI's print-mode arguments, reads the MCP configuration, starts the real tool bridge (MG-1210) as its MCP server,
// and replays a scripted session (MG_FAKE_CLAUDE_SCRIPT, synthetic fixtures in tests/fixtures/mg1212) as stream-json
// events, calling the bridge for every scripted tool call. Honours --max-turns (error_max_turns) and --resume (one final
// answer without tools). It reports the names of key variables present in its environment in the init event
// (`env_key_variables`, names only) so the runner's allow-list can be tested.
// MG-4433: MG_FAKE_CLAUDE_CALL_FIRST=<ms> (a positive whole number) forces the bad order: during the scripted turns the
// stream lines are kept back, each tool call is sent on the bridge first, its answer is awaited for <ms>, and only then are
// the kept-back lines written (then the answer is awaited as usual). Unset, empty or not positive: the order of before.
// Script keys for the order tests: a call with `"bridge": false` is a tool use of Claude Code's own that never reaches the
// bridge (written as its bare name, answered "permission denied"); `"exit_after_call": true` ends the program right after
// the kept-back lines of its first call are written, without waiting for the answer.
#include "mg_test_main.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QProcess>
#include <QProcessEnvironment>
#include <algorithm>
#include <memory>
#include <optional>
#include <cstdio>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include "bridge_protocol.h"
#include "claude_stand_in.h"

using namespace mg;
using namespace mg::clibridge;

namespace {
void writeEvent(const Json& e) {
    const std::string s = e.dump() + "\n";
    std::fwrite(s.data(), 1, s.size(), stdout);
    std::fflush(stdout);
}
// MG-4433: the lines kept back while the call goes first (empty unless MG_FAKE_CLAUDE_CALL_FIRST is set).
int callFirstMs = 0;
std::vector<Json> keptBack;
void flushKeptBack() {
    for (const auto& e : keptBack) writeEvent(e);
    keptBack.clear();
}
void emitEvent(const Json& e) {
    flushKeptBack();
    writeEvent(e);
}
void emitTurnEvent(const Json& e) {
    if (callFirstMs > 0) keptBack.push_back(e);
    else writeEvent(e);
}
Json readJsonFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto p = Json::parse(f.readAll().toStdString());
    return p.ok() ? p.value() : Json();
}

class McpClient {
public:
    bool start(const Json& server) {
        QStringList args;
        for (const auto& a : server["args"].asArray()) args << QString::fromStdString(a.asString());
        proc_.start(QString::fromStdString(server["command"].asString()), args);
        if (!proc_.waitForStarted(10000)) return false;
        Json p = Json::object();
        p["protocolVersion"] = kDefaultProtocolVersion;
        if (!request("initialize", p)) return false;
        const std::string note = R"({"jsonrpc":"2.0","method":"notifications/initialized"})" "\n";
        proc_.write(note.data(), static_cast<qint64>(note.size()));
        return true;
    }
    std::optional<Json> request(const std::string& method, const Json& params) { return await(send(method, params), 150000); }
    // Writes one request and returns its id (MG-4433: the call can go out before the lines are written).
    int send(const std::string& method, const Json& params) {
        Json m = Json::object();
        m["jsonrpc"] = "2.0";
        m["id"] = ++id_;
        m["method"] = method;
        m["params"] = params;
        const std::string line = m.dump() + "\n";
        proc_.write(line.data(), static_cast<qint64>(line.size()));
        proc_.waitForBytesWritten(1000);
        return id_;
    }
    // Reads until the answer with `id` has come or `ms` have passed (nullopt: no answer yet, or the bridge closed).
    std::optional<Json> await(int id, int ms) {
        QElapsedTimer t;
        t.start();
        while (true) {
            const int nl = buf_.indexOf('\n');
            if (nl >= 0) {
                const QByteArray l = buf_.left(nl);
                buf_.remove(0, nl + 1);
                auto parsed = Json::parse(l.toStdString());
                if (parsed.ok() && parsed.value()["id"].asInt(-1) == id) return parsed.value();
                continue;
            }
            const qint64 left = ms - t.elapsed();
            if (left <= 0 || !proc_.waitForReadyRead(static_cast<int>(left))) return std::nullopt;
            buf_ += proc_.readAllStandardOutput();
        }
    }
    void stop() {
        proc_.closeWriteChannel();
        if (!proc_.waitForFinished(10000)) proc_.kill();
    }

private:
    QProcess proc_;
    QByteArray buf_;
    int id_ = 0;
};

std::string argAfter(int argc, char** argv, const char* name) {
    for (int i = 1; i + 1 < argc; ++i)
        if (std::string(argv[i]) == name) return argv[i + 1];
    return {};
}
Json resultEvent(const std::string& subtype, bool isError, const std::string& text, int turns, const std::string& session) {
    Json r = Json::object();
    r["type"] = "result";
    r["subtype"] = subtype;
    r["is_error"] = isError;
    r["result"] = text;
    r["num_turns"] = turns;
    r["session_id"] = session;
    r["total_cost_usd"] = 0.0;
    Json u = Json::object();
    u["input_tokens"] = 100 * turns;
    u["output_tokens"] = 20 * turns;
    r["usage"] = u;
    return r;
}
}  // namespace

MG_TEST_MAIN_ARGS(cli_bridge_fake_claude, int argc, char** argv) {
    if (mg::clibridge::printsStandInMark(argc, argv)) return 0;
    std::unique_ptr<QCoreApplication> app;
    if (!QCoreApplication::instance()) app = std::make_unique<QCoreApplication>(argc, argv);
    const Json script = readJsonFile(QProcessEnvironment::systemEnvironment().value(QStringLiteral("MG_FAKE_CLAUDE_SCRIPT")));
    if (!script.isObject()) return 2;
    // MG-1217 FR-005: MG_FAKE_CLAUDE_CAP_LOG=<file> gets one line per start, the output cap this program was started with.
    if (QFile caps(QProcessEnvironment::systemEnvironment().value(QStringLiteral("MG_FAKE_CLAUDE_CAP_LOG")));
        !caps.fileName().isEmpty() && caps.open(QIODevice::WriteOnly | QIODevice::Append))
        caps.write(QProcessEnvironment::systemEnvironment().value(QStringLiteral("CLAUDE_CODE_MAX_OUTPUT_TOKENS"), QStringLiteral("none")).toUtf8() + "\n");
    callFirstMs = std::max(0, QProcessEnvironment::systemEnvironment().value(QStringLiteral("MG_FAKE_CLAUDE_CALL_FIRST")).toInt());
    std::string stdinText((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());
    const std::string pinned = argAfter(argc, argv, "--model");
    const std::string model = script.contains("model") ? script["model"].asString() : pinned;
    const int maxTurns = std::stoi(argAfter(argc, argv, "--max-turns").empty() ? "99" : argAfter(argc, argv, "--max-turns"));
    const std::string session = script.contains("session") ? script["session"].asString() : "fake-session";
    for (int i = 1; i < argc; ++i)
        if (std::string(argv[i]) == "--bare") return 9;  // the runner must never pass it

    Json init = Json::object();
    init["type"] = "system";
    init["subtype"] = "init";
    init["session_id"] = session;
    init["model"] = model;
    init["claude_code_version"] = "fake-0";
    Json keys = Json::array();
    for (const auto& k : QProcessEnvironment::systemEnvironment().keys())
        if (k.startsWith(QStringLiteral("ANTHROPIC_"))) keys.push(k.toStdString());
    init["env_key_variables"] = keys;

    const std::string resume = argAfter(argc, argv, "--resume");
    if (!resume.empty()) {  // final turn without tools
        init["tools"] = Json::array();
        emitEvent(init);
        Json a = Json::object();
        a["type"] = "assistant";
        Json m = Json::object();
        m["id"] = "msg_final";
        m["model"] = model;
        Json c = Json::array();
        Json t = Json::object();
        t["type"] = "text";
        t["text"] = script["resume_final"].asString();
        c.push(t);
        m["content"] = c;
        a["message"] = m;
        emitEvent(a);
        emitEvent(resultEvent("success", false, script["resume_final"].asString(), 1, session));
        return 0;
    }

    const Json cfg = readJsonFile(QString::fromStdString(argAfter(argc, argv, "--mcp-config")));
    McpClient mcp;
    if (!cfg.isObject() || !mcp.start(cfg["mcpServers"][kBridgeServerName])) return 3;
    const auto listed = mcp.request("tools/list", Json::object());
    Json tools = Json::array();
    if (listed)
        for (const auto& t : (*listed)["result"]["tools"].asArray()) tools.push(cliToolName(t["name"].asString()));
    for (const auto& extra : script["init_extra_tools"].asArray()) tools.push(extra);
    init["tools"] = tools;
    emitEvent(init);
    for (const auto& line : script["repeats"].asArray()) emitEvent(line);  // MG-4369: Claude Code's own repeat lines, as given

    const auto& turns = script["turns"].asArray();
    int turn = 0, callNo = 0;
    for (const auto& st : turns) {
        if (turn >= maxTurns) {
            mcp.stop();
            emitEvent(resultEvent("error_max_turns", true, "", turn, session));
            return 0;
        }
        ++turn;
        Json a = Json::object();
        a["type"] = "assistant";
        Json m = Json::object();
        m["id"] = "msg_" + std::to_string(turn);
        m["model"] = model;
        m["stop_reason"] = "tool_use";
        Json c = Json::array();
        if (st.contains("text")) {
            Json t = Json::object();
            t["type"] = "text";
            t["text"] = st["text"];
            c.push(t);
        }
        std::vector<std::pair<std::string, Json>> calls;
        for (const auto& call : st["calls"].asArray()) {
            Json u = Json::object();
            u["type"] = "tool_use";
            const std::string id = "toolu_" + std::to_string(++callNo);
            u["id"] = id;
            u["name"] = call["bridge"].asBool(true) ? cliToolName(call["name"].asString()) : call["name"].asString();
            u["input"] = call["input"];
            c.push(u);
            calls.emplace_back(id, call);
        }
        m["content"] = c;
        a["message"] = m;
        emitTurnEvent(a);
        Json userContent = Json::array();
        for (const auto& [id, call] : calls) {
            if (!call["bridge"].asBool(true)) {  // Claude Code's own tool, refused by its own permission rule: no bridge call
                Json tr = Json::object();
                tr["type"] = "tool_result";
                tr["tool_use_id"] = id;
                tr["content"] = "permission denied";
                tr["is_error"] = true;
                userContent.push(tr);
                continue;
            }
            Json params = Json::object();
            params["name"] = call["name"];
            params["arguments"] = call["input"];
            std::optional<Json> ans;
            if (callFirstMs > 0) {  // MG-4433: the call before the lines that come before it
                const int rpc = mcp.send("tools/call", params);
                ans = mcp.await(rpc, callFirstMs);
                flushKeptBack();
                if (script["exit_after_call"].asBool(false)) return 0;  // ends while its call waits for an answer
                if (!ans) ans = mcp.await(rpc, 150000);
            } else {
                ans = mcp.request("tools/call", params);
            }
            Json tr = Json::object();
            tr["type"] = "tool_result";
            tr["tool_use_id"] = id;
            if (ans && (*ans).contains("result")) {
                tr["content"] = (*ans)["result"]["content"];
                tr["is_error"] = (*ans)["result"]["isError"].asBool(false);
            } else {
                tr["content"] = ans ? (*ans)["error"]["message"].asString() : std::string("bridge closed");
                tr["is_error"] = true;
            }
            userContent.push(tr);
        }
        Json ue = Json::object();
        ue["type"] = "user";
        Json um = Json::object();
        um["content"] = userContent;
        ue["message"] = um;
        emitTurnEvent(ue);
    }
    if (turn >= maxTurns) {
        mcp.stop();
        emitEvent(resultEvent("error_max_turns", true, "", turn, session));
        return 0;
    }
    mcp.stop();
    flushKeptBack();
    if (script["no_result"].asBool(false)) return 0;
    ++turn;
    Json a = Json::object();
    a["type"] = "assistant";
    Json m = Json::object();
    m["id"] = "msg_" + std::to_string(turn);
    m["model"] = model;
    m["stop_reason"] = "end_turn";
    Json c = Json::array();
    Json t = Json::object();
    t["type"] = "text";
    t["text"] = script["final"].asString();
    c.push(t);
    m["content"] = c;
    a["message"] = m;
    emitEvent(a);
    emitEvent(resultEvent("success", false, script["final"].asString(), turn, session));
    (void)stdinText;
    return 0;
}
