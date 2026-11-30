// MG-184 MCP stdio server core (see header and docs/mcp/protocol.md "Version selection").
#include "midigenesis/mcp/server.h"

#include <utility>

namespace mg::mcp {

namespace {

std::string clip(std::string s, std::size_t n) {
    if (s.size() > n) s.resize(n);
    return s;
}

Json serverInfo() {
    Json i = Json::object();
    i["name"] = Json(kServerName);
    i["title"] = Json(kServerTitle);
    i["version"] = Json(serverVersion());
    return i;
}

Json toolsCapability() {
    Json c = Json::object();
    Json t = Json::object();
    t["listChanged"] = Json(false);
    c["tools"] = std::move(t);
    return c;
}

const char* kInstructions =
    "MidiGenesis exposes typed musical tools only (MGL validation and formatting, workspace sessions over opaque project ids). "
    "There are no shell, file-system or network tools; projects are addressed by ids returned from workspace tools, never by "
    "paths.";

ProtocolError err(int code, std::string message) { return ProtocolError{code, std::move(message), Json()}; }

}  // namespace

std::string serverVersion() {
#ifdef MIDIGENESIS_VERSION
    return MIDIGENESIS_VERSION;
#else
    return "0.0.0";
#endif
}

McpServer::McpServer(ToolRegistry registry, ServerOptions options) : registry_(std::move(registry)), options_(std::move(options)) {}

void McpServer::log(LogLevel level, const std::string& text) const {
    if (options_.log && static_cast<int>(level) <= static_cast<int>(options_.logLevel)) options_.log(level, text);
}

std::optional<std::string> McpServer::handleLine(std::string_view line) {
    if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
    if (line.size() > kMaxMessageBytes) {
        log(LogLevel::Warning, "refused message larger than 1 MiB");
        return errorResponse(Json(), err(code::ParseError, "Parse error: message exceeds 1 MiB")).dump();
    }
    Json::Limits limits;
    limits.maxBytes = kMaxMessageBytes;
    limits.maxDepth = kMaxMessageDepth;
    limits.maxElements = 200'000;
    auto parsed = Json::parse(line, limits);
    if (!parsed.ok()) {
        log(LogLevel::Warning, "refused unparseable message (" + std::to_string(line.size()) + " bytes)");
        return errorResponse(Json(), err(code::ParseError, "Parse error")).dump();
    }
    auto out = handle(parsed.value());
    if (!out) return std::nullopt;
    return out->dump();
}

std::optional<Json> McpServer::handle(const Json& value) {
    Envelope env = classifyMessage(value);
    if (env.error) {
        log(LogLevel::Warning, "refused message: " + env.error->message);
        if (!env.respond) return std::nullopt;
        return errorResponse(env.id, *env.error);
    }
    const Message& m = *env.message;
    const bool isRequest = m.kind == MessageKind::Request;
    if (isRequest) ++handled_;
    log(LogLevel::Debug, std::string(isRequest ? "request " : "notification ") + clip(m.method, 64));

    if (!isRequest) {
        if (m.method == "notifications/initialized") {
            if (legacyRevision_) legacyReady_ = true;
        } else if (m.method != "notifications/cancelled") {
            log(LogLevel::Info, "ignored notification " + clip(m.method, 64));
        }
        return std::nullopt;  // notifications never get a response
    }

    std::optional<ProtocolError> error;
    Json result;
    if (m.method == "initialize") {
        if (legacyRevision_) {
            error = err(code::InvalidRequest, "Invalid Request: already initialized");
        } else {
            LegacyDecision d = negotiateLegacyVersion(m.params);
            if (d.error) error = d.error;
            else {
                legacyRevision_ = d.revision;
                log(LogLevel::Info, "legacy session initialized at " + d.revision);
                result = initializeResult(d.revision);
            }
        }
    } else {
        VersionDecision v = selectModernVersion(m.params);
        if (v.kind == VersionDecision::Kind::Error) {
            error = v.error;
        } else if (v.kind == VersionDecision::Kind::Modern) {
            result = dispatch(m, v.revision, true, error);
        } else if (legacyRevision_) {
            result = dispatch(m, *legacyRevision_, false, error);
        } else if (m.method == "ping") {
            result = Json::object();
        } else {
            error = missingMetadataError(std::string("request lacks _meta[\"") + kMetaProtocolVersion +
                                         "\"]; send it on every request (2026-07-28) or call initialize first (2025-11-25)");
        }
    }
    if (error) {
        log(LogLevel::Info, "error " + std::to_string(error->code) + " for " + clip(m.method, 64));
        return errorResponse(m.id, *error);
    }
    return resultResponse(m.id, std::move(result));
}

Json McpServer::dispatch(const Message& m, const std::string& revision, bool modern, std::optional<ProtocolError>& error) {
    Json result = Json::object();
    if (m.method == "ping") {
        // empty result
    } else if (m.method == "server/discover") {
        if (!modern) {
            error = err(code::MethodNotFound, "Method not found: server/discover requires revision 2026-07-28");
            return Json();
        }
        result = discoverResult();
    } else if (m.method == "tools/list") {
        const Json& cursor = m.params["cursor"];
        if (!cursor.isNull() && !(cursor.isString() && cursor.asString().empty())) {
            error = err(code::InvalidParams, "Invalid params: unknown cursor");
            return Json();
        }
        result["tools"] = registry_.toolList();
    } else if (m.method == "tools/call") {
        result = toolsCall(m.params, error);
        if (error) return Json();
    } else {
        error = err(code::MethodNotFound, "Method not found: " + clip(m.method, 64));
        return Json();
    }
    (void)revision;
    if (modern) {
        result["resultType"] = Json("complete");
        Json meta = Json::object();
        meta[kMetaServerInfo] = serverInfo();
        result["_meta"] = std::move(meta);
    }
    return result;
}

Json McpServer::discoverResult() const {
    Json r = Json::object();
    JsonArray versions;
    for (const auto& v : supportedRevisions()) versions.emplace_back(v);
    r["supportedVersions"] = Json(std::move(versions));
    r["capabilities"] = toolsCapability();
    r["instructions"] = Json(kInstructions);
    return r;
}

Json McpServer::initializeResult(const std::string& revision) const {
    Json r = Json::object();
    r["protocolVersion"] = Json(revision);
    r["capabilities"] = toolsCapability();
    r["serverInfo"] = serverInfo();
    r["instructions"] = Json(kInstructions);
    return r;
}

Json McpServer::toolsCall(const Json& params, std::optional<ProtocolError>& error) {
    if (!params.isObject() || !params["name"].isString()) {
        error = err(code::InvalidParams, "Invalid params: tools/call requires a string name");
        return Json();
    }
    const std::string name = params["name"].asString();
    Json args = params.contains("arguments") ? params["arguments"] : Json::object();
    if (!args.isObject()) {
        error = err(code::InvalidParams, "Invalid params: arguments must be an object");
        return Json();
    }
    ToolContext ctx;
    ctx.deadline = std::chrono::steady_clock::now() + options_.toolBudget;
    ctx.workspace = options_.workspace;
    ctx.exportAllowed = options_.grantExport;
    const auto started = std::chrono::steady_clock::now();
    auto outcome = registry_.call(name, args, ctx);
    if (!outcome) {
        error = err(code::InvalidParams, "Unknown tool: " + clip(name, 64));
        return Json();
    }
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count();
    log(outcome->isError ? LogLevel::Info : LogLevel::Debug,
        "tool " + clip(name, 64) + (outcome->isError ? " returned an error" : " ok") + " in " + std::to_string(ms) + " ms");
    Json result = Json::object();
    JsonArray content;
    Json text = Json::object();
    text["type"] = Json("text");
    text["text"] = Json(outcome->text.empty() ? outcome->structured.dump() : outcome->text);
    content.push_back(std::move(text));
    result["content"] = Json(std::move(content));
    // Error results carry their issues as text only: structuredContent must conform to the tool's outputSchema.
    if (!outcome->isError) result["structuredContent"] = outcome->structured;
    result["isError"] = Json(outcome->isError);
    return result;
}

}  // namespace mg::mcp
