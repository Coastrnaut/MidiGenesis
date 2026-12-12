// MG-1210 tool bridge: MCP stdio subset over a pipe link to the parent's bridge host. See bridge_server.h.
#include "bridge_server.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QLocalSocket>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <set>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace mg::clibridge {

namespace {
Json rpcBase(const Json& id) {
    Json o = Json::object();
    o["jsonrpc"] = "2.0";
    o["id"] = id;
    return o;
}
std::string clip64(const std::string& s) { return s.size() <= 64 ? s : s.substr(0, 64); }
}  // namespace

bool McpBridgeServer::start() {
    Json ask = Json::object();
    ask["op"] = "list";
    const auto reply = link_.request(ask);
    if (!reply) return false;
    const Json& answer = *reply;
    if (!answer["ok"].asBool(false) || !answer["tools"].isArray()) return false;
    std::set<std::string> names;
    std::vector<Json> tools;
    for (const Json& t : answer["tools"].asArray()) {
        if (!t.isObject() || !t["name"].isString() || !t["inputSchema"].isObject()) return false;
        if (!names.insert(t["name"].asString()).second) return false;  // duplicate names: refuse to serve
        tools.push_back(t);
    }
    tools_ = std::move(tools);
    return true;
}

McpBridgeServer::Reply McpBridgeServer::result(const Json& id, Json result) const {
    Json o = rpcBase(id);
    o["result"] = std::move(result);
    return {o.dump(), false};
}

McpBridgeServer::Reply McpBridgeServer::error(const Json& id, int code, const std::string& message, bool end) const {
    Json o = rpcBase(id);
    Json e = Json::object();
    e["code"] = code;
    e["message"] = message;
    o["error"] = std::move(e);
    return {o.dump(), end};
}

McpBridgeServer::Reply McpBridgeServer::handleLine(std::string_view line) {
    if (ended_) return error(Json(), -32603, "bridge ended", true);
    if (line.size() > kBridgeLineBound) {
        ended_ = true;
        return error(Json(), -32600, "message exceeds the 1 MiB bound", true);
    }
    auto parsed = Json::parse(std::string(line));
    if (!parsed || !parsed.value().isObject()) return error(Json(), -32700, "parse error");
    const Json& msg = parsed.value();
    const std::string method = msg["method"].asString();
    if (!msg.contains("id")) return {};  // a notification (e.g. notifications/initialized): never answered
    const Json& id = msg["id"];
    const Json& params = msg["params"];
    if (method == "initialize") {
        const std::string asked = params["protocolVersion"].asString();
        Json r = Json::object();
        r["protocolVersion"] = acceptedProtocolVersion(asked) ? asked : std::string(kDefaultProtocolVersion);
        Json caps = Json::object();
        Json toolsCap = Json::object();
        toolsCap["listChanged"] = false;
        caps["tools"] = std::move(toolsCap);
        r["capabilities"] = std::move(caps);
        Json info = Json::object();
        info["name"] = kBridgeServerName;
        info["version"] = "1";
        r["serverInfo"] = std::move(info);
        return result(id, std::move(r));
    }
    if (method == "ping") return result(id, Json::object());
    if (method == "tools/list") {
        Json list = Json::array();
        for (const auto& t : tools_) list.push(t);
        Json r = Json::object();
        r["tools"] = std::move(list);
        return result(id, std::move(r));
    }
    if (method == "tools/call") {
        const std::string name = params["name"].asString();
        bool listed = false;
        for (const auto& t : tools_) listed = listed || t["name"].asString() == name;
        if (!listed) {
            // Refused here: the input is never forwarded; the host only learns the (clipped) name.
            Json notice = Json::object();
            notice["op"] = "refused";
            notice["name"] = clip64(name);
            if (!link_.request(notice)) {
                ended_ = true;
                return error(id, -32603, "bridge pipe closed", true);
            }
            return error(id, -32602, "unknown tool");
        }
        const Json& args = params.contains("arguments") ? params["arguments"] : Json::object();
        if (!args.isObject() && !args.isNull()) return error(id, -32602, "arguments must be an object");
        Json call = Json::object();
        call["op"] = "call";
        call["id"] = bridgeCallId(++calls_);
        call["name"] = name;
        call["input"] = args.isNull() ? Json::object() : args;
        const auto reply = link_.request(call);
        if (!reply || !reply->isObject()) {
            ended_ = true;
            return error(id, -32603, "bridge pipe closed or malformed; nothing is retried", true);
        }
        const Json& answer = *reply;
        std::string text;
        bool isError = false;
        if (answer["ok"].asBool(false)) {
            text = answer["content"].asString();
            isError = answer["isError"].asBool(false);
        } else {
            text = answer["code"].asString() + ": " + answer["message"].asString();
            isError = true;
        }
        Json item = Json::object();
        item["type"] = "text";
        item["text"] = text;
        Json content = Json::array();
        content.push(std::move(item));
        Json r = Json::object();
        r["content"] = std::move(content);
        r["isError"] = isError;
        return result(id, std::move(r));
    }
    return error(id, -32601, "method not found");
}

namespace {
class LocalSocketLink : public BridgeLink {
public:
    LocalSocketLink(const std::string& name, int waitMs) : waitMs_(waitMs) {
        socket_.connectToServer(QString::fromStdString(name));
        ok_ = socket_.waitForConnected(5000);
    }
    bool connected() const { return ok_; }
    std::optional<Json> request(const Json& message) override {
        if (!ok_) return std::nullopt;
        const std::string line = message.dump() + "\n";
        socket_.write(line.data(), static_cast<qint64>(line.size()));
        if (!socket_.waitForBytesWritten(5000) && socket_.bytesToWrite() > 0) return fail();
        QElapsedTimer t;
        t.start();
        while (!buffer_.contains('\n')) {
            if (buffer_.size() > static_cast<qsizetype>(kBridgeLineBound)) return fail();
            const qint64 left = waitMs_ - t.elapsed();
            if (left <= 0) return fail();
            if (!socket_.bytesAvailable() && !socket_.waitForReadyRead(static_cast<int>(std::min<qint64>(left, 1000)))) {
                if (socket_.state() != QLocalSocket::ConnectedState) return fail();
                continue;
            }
            buffer_ += socket_.readAll();
        }
        const auto nl = buffer_.indexOf('\n');
        const QByteArray one = buffer_.left(nl);
        buffer_.remove(0, nl + 1);
        auto parsed = Json::parse(one.toStdString());
        if (!parsed || !parsed.value().isObject()) return fail();
        return parsed.value();
    }

private:
    std::optional<Json> fail() {
        ok_ = false;
        socket_.abort();
        return std::nullopt;
    }
    QLocalSocket socket_;
    QByteArray buffer_;
    int waitMs_;
    bool ok_ = false;
};
}  // namespace

std::unique_ptr<BridgeLink> connectLocalPipe(const std::string& pipeName, int waitMs) {
    auto link = std::make_unique<LocalSocketLink>(pipeName, waitMs);
    if (!link->connected()) return nullptr;
    return link;
}

int runToolBridge(BridgeLink& link, std::istream& in, std::ostream& out) {
    McpBridgeServer server(link);
    if (!server.start()) {
        // Without a tool list the bridge serves nothing; the CLI sees the server fail to start.
        return 3;
    }
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const auto reply = server.handleLine(line);
        if (reply.line) {
            out << *reply.line << '\n';
            out.flush();
        }
        if (reply.end) return 3;
    }
    return 0;
}

int toolBridgeMain(int argc, char** argv) {
    std::string pipe;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--pipe") == 0 && i + 1 < argc) pipe = argv[++i];
        else {
            std::fprintf(stderr, "tool-bridge: usage: --pipe NAME\n");
            return 2;
        }
    }
    if (pipe.empty()) {
        std::fprintf(stderr, "tool-bridge: usage: --pipe NAME\n");
        return 2;
    }
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);  // LF line ends exactly as the MCP stdio transport expects
#endif
    std::unique_ptr<QCoreApplication> app;
    if (!QCoreApplication::instance()) {
        static int qargc = 1;
        static char name[] = "tool-bridge";
        static char* qargv[] = {name, nullptr};
        app = std::make_unique<QCoreApplication>(qargc, qargv);
    }
    auto link = connectLocalPipe(pipe);
    if (!link) {
        std::fprintf(stderr, "tool-bridge: cannot connect to the bridge pipe\n");
        return 3;
    }
    return runToolBridge(*link, std::cin, std::cout);
}

}  // namespace mg::clibridge
