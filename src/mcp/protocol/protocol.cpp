// MG-182 MCP protocol pin. Rules: docs/lab/reference/mcp/protocol.md and specs/182-mg-182-mcp-protocol-research/contracts/protocol.md.
#include "midigenesis/mcp/protocol.h"

namespace mg::mcp {

const std::vector<std::string>& supportedRevisions() {
    static const std::vector<std::string> v{kModernRevision, kLegacyRevision};
    return v;
}

bool isModernRevision(std::string_view revision) { return revision == kModernRevision; }

bool isAllowedErrorCode(int c) {
    return c == code::ParseError || c == code::InvalidRequest || c == code::MethodNotFound || c == code::InvalidParams ||
           c == code::InternalError || c == code::UnsupportedProtocolVersion;
}

namespace {

Json supportedJson() {
    JsonArray a;
    for (const auto& r : supportedRevisions()) a.emplace_back(r);
    return Json(std::move(a));
}

// MCP: request ids are strings or integers and never null (fractional numbers, booleans, arrays and objects are refused).
bool validId(const Json& id) { return id.isString() || id.isInt(); }

Envelope invalid(int c, std::string message, Json id = Json(), bool respond = true) {
    Envelope e;
    e.error = ProtocolError{c, std::move(message), Json()};
    e.id = std::move(id);
    e.respond = respond;
    return e;
}

}  // namespace

Envelope classifyMessage(const Json& value) {
    if (value.isArray()) return invalid(code::InvalidRequest, "Batch requests are not supported");
    if (!value.isObject()) return invalid(code::InvalidRequest, "Invalid Request: message must be a JSON object");
    const bool hasId = value.contains("id");
    Json id;
    if (hasId) {
        if (!validId(value["id"])) return invalid(code::InvalidRequest, "Invalid Request: id must be a string or integer");
        id = value["id"];
    }
    if (value["jsonrpc"].asString() != "2.0" || !value["jsonrpc"].isString())
        return invalid(code::InvalidRequest, "Invalid Request: jsonrpc must be \"2.0\"", id, hasId);
    if (!value.contains("method")) {
        if (value.contains("result") || value.contains("error"))
            return invalid(code::InvalidRequest, "Invalid Request: this server sends no requests, responses are not accepted", id, hasId);
        return invalid(code::InvalidRequest, "Invalid Request: method missing", id, hasId);
    }
    if (!value["method"].isString() || value["method"].asString().empty())
        return invalid(code::InvalidRequest, "Invalid Request: method must be a non-empty string", id, hasId);
    if (value.contains("params") && !value["params"].isObject()) {
        if (!hasId) return invalid(code::InvalidRequest, "Invalid notification params", Json(), false);
        return invalid(code::InvalidParams, "Invalid params: params must be an object", id);
    }
    Envelope e;
    Message m;
    m.kind = hasId ? MessageKind::Request : MessageKind::Notification;
    m.id = id;
    m.method = value["method"].asString();
    if (value.contains("params")) m.params = value["params"];
    e.message = std::move(m);
    e.id = id;
    return e;
}

Envelope parseMessageLine(std::string_view line) {
    if (line.size() > kMaxMessageBytes) return invalid(code::ParseError, "Parse error: message exceeds 1 MiB");
    Json::Limits limits;
    limits.maxBytes = kMaxMessageBytes;
    limits.maxDepth = kMaxMessageDepth;
    limits.maxElements = 200'000;
    auto parsed = Json::parse(line, limits);
    if (!parsed.ok()) return invalid(code::ParseError, "Parse error");
    return classifyMessage(parsed.value());
}

ProtocolError unsupportedRevisionError(const Json& requested) {
    ProtocolError e{code::UnsupportedProtocolVersion, "Unsupported protocol version", Json::object()};
    e.data["supported"] = supportedJson();
    if (requested.isString()) {
        std::string r = requested.asString();
        if (r.size() > kMaxEchoedRevisionBytes) r.resize(kMaxEchoedRevisionBytes);
        e.data["requested"] = Json(std::move(r));
    } else {
        e.data["requested"] = Json();
    }
    return e;
}

ProtocolError missingMetadataError(std::string_view what) {
    ProtocolError e{code::InvalidParams, "Invalid params: " + std::string(what), Json::object()};
    e.data["supported"] = supportedJson();
    return e;
}

VersionDecision selectModernVersion(const Json& params) {
    VersionDecision d;
    if (!params.isObject() || !params["_meta"].isObject() || !params["_meta"].contains(kMetaProtocolVersion)) return d;  // NoMeta
    const Json& meta = params["_meta"];
    const Json& requested = meta[kMetaProtocolVersion];
    if (!requested.isString() || !isModernRevision(requested.asString())) {
        d.kind = VersionDecision::Kind::Error;
        d.error = unsupportedRevisionError(requested);
        return d;
    }
    if (!meta[kMetaClientCapabilities].isObject()) {
        d.kind = VersionDecision::Kind::Error;
        d.error = missingMetadataError(std::string("_meta[\"") + kMetaClientCapabilities + "\"] must be an object");
        return d;
    }
    d.kind = VersionDecision::Kind::Modern;
    d.revision = requested.asString();
    return d;
}

LegacyDecision negotiateLegacyVersion(const Json& initializeParams) {
    LegacyDecision d;
    if (!initializeParams.isObject() || !initializeParams["protocolVersion"].isString()) {
        d.error = ProtocolError{code::InvalidParams, "Invalid params: initialize requires a string protocolVersion", Json::object()};
        d.error->data["supported"] = supportedJson();
        return d;
    }
    // Same revision when supported, otherwise the newest supported legacy revision (2025-11-25 lifecycle, version negotiation).
    d.revision = kLegacyRevision;
    return d;
}

Json errorResponse(const Json& id, const ProtocolError& e) {
    Json err = Json::object();
    err["code"] = Json(e.code);
    err["message"] = Json(e.message);
    if (!e.data.isNull()) err["data"] = e.data;
    Json r = Json::object();
    r["jsonrpc"] = Json("2.0");
    r["id"] = id;
    r["error"] = std::move(err);
    return r;
}

Json resultResponse(const Json& id, Json result) {
    Json r = Json::object();
    r["jsonrpc"] = Json("2.0");
    r["id"] = id;
    r["result"] = std::move(result);
    return r;
}

}  // namespace mg::mcp
