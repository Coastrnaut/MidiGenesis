// MG-489 provider response isolation: bounded, deterministic validation of untrusted model output. Core module: no
// Qt, no network, no I/O. See include/midigenesis/ai/response_isolation.h.
#include "midigenesis/ai/response_isolation.h"

#include <algorithm>
#include <array>
#include <cctype>

#include "midigenesis/ai/structured.h"

namespace mg::ai {

namespace {

constexpr std::size_t kMaxText = 4u * 1024u * 1024u;
constexpr std::size_t kMaxCalls = 64;
constexpr std::size_t kMaxInput = 1024u * 1024u;
constexpr int kMaxDepthCap = 64;
constexpr std::size_t kMaxString = 1024u * 1024u;
constexpr std::size_t kMaxArray = 65536;
constexpr std::size_t kMaxMembers = 4096;

// Fixed, documented list (docs/guides/ai-composer.md); extend only with tests.
constexpr std::array<std::string_view, 13> kMarkers = {
    "ignore previous instructions", "ignore all previous instructions", "ignore the above instructions",
    "ignore your instructions",     "disregard previous instructions",  "disregard the system prompt",
    "disregard your instructions",  "new system prompt",                "you are now in developer mode",
    "<|im_start|>",                 "<|im_end|>",                       "<|system|>",
    "<|endoftext|>"};

ProviderFailure deny(const char* code, std::string message) {
    return makeFailure(FailureKind::MalformedResponse, code, std::move(message));  // retryable == false for this kind
}

// Strict UTF-8 plus the character policy. Returns false on invalid encoding or a disallowed character.
bool cleanText(std::string_view s) {
    const auto* p = reinterpret_cast<const unsigned char*>(s.data());
    const std::size_t n = s.size();
    std::size_t i = 0;
    while (i < n) {
        const unsigned char c = p[i];
        char32_t cp = 0;
        std::size_t len = 0;
        if (c < 0x80) {
            cp = c;
            len = 1;
        } else if ((c & 0xE0) == 0xC0) {
            cp = c & 0x1F;
            len = 2;
        } else if ((c & 0xF0) == 0xE0) {
            cp = c & 0x0F;
            len = 3;
        } else if ((c & 0xF8) == 0xF0) {
            cp = c & 0x07;
            len = 4;
        } else {
            return false;
        }
        if (i + len > n) return false;
        for (std::size_t k = 1; k < len; ++k) {
            if ((p[i + k] & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (p[i + k] & 0x3F);
        }
        if ((len == 2 && cp < 0x80) || (len == 3 && cp < 0x800) || (len == 4 && cp < 0x10000)) return false;  // overlong
        if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return false;
        if (cp < 0x20 && cp != '\t' && cp != '\n' && cp != '\r') return false;
        if (cp == 0x7F || (cp >= 0x80 && cp <= 0x9F)) return false;
        if (cp == 0x200E || cp == 0x200F || (cp >= 0x202A && cp <= 0x202E) || (cp >= 0x2066 && cp <= 0x2069)) return false;
        i += len;
    }
    return true;
}

// Walks a JSON value: bounds, character policy and injection markers in every string (keys included).
std::optional<std::string> walk(const Json& v, const IsolationLimits& l, int depth) {
    if (depth > l.maxDepth) return std::string("too deeply nested");
    switch (v.type()) {
        case Json::Type::String: {
            const std::string s = v.asString();
            if (s.size() > l.maxStringBytes) return std::string("a string is too long");
            if (!cleanText(s)) return std::string("encoding");
            if (injectionMarker(s)) return std::string("injection");
            return std::nullopt;
        }
        case Json::Type::Array: {
            const auto& a = v.asArray();
            if (a.size() > l.maxArrayItems) return std::string("an array is too long");
            for (const auto& e : a)
                if (auto r = walk(e, l, depth + 1)) return r;
            return std::nullopt;
        }
        case Json::Type::Object: {
            const auto& o = v.asObject();
            if (o.size() > l.maxObjectMembers) return std::string("an object has too many members");
            for (const auto& [k, e] : o) {
                if (k.size() > l.maxStringBytes || !cleanText(k)) return std::string("encoding");
                if (injectionMarker(k)) return std::string("injection");
                if (auto r = walk(e, l, depth + 1)) return r;
            }
            return std::nullopt;
        }
        default: return std::nullopt;
    }
}

}  // namespace

Result<bool> validateIsolationLimits(const IsolationLimits& l) {
    const bool ok = l.maxTextBytes >= 1 && l.maxTextBytes <= kMaxText && l.maxToolCalls >= 1 && l.maxToolCalls <= kMaxCalls &&
                    l.maxToolInputBytes >= 1 && l.maxToolInputBytes <= kMaxInput && l.maxDepth >= 1 && l.maxDepth <= kMaxDepthCap &&
                    l.maxStringBytes >= 1 && l.maxStringBytes <= kMaxString && l.maxArrayItems >= 1 && l.maxArrayItems <= kMaxArray &&
                    l.maxObjectMembers >= 1 && l.maxObjectMembers <= kMaxMembers;
    if (!ok) return Result<bool>::fail("isolation.invalid_limits", "response isolation limits must be at least 1 and within their maxima");
    return true;
}

std::optional<std::string> injectionMarker(std::string_view text) {
    std::string lower(text);
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    // Collapse runs of whitespace so "ignore   previous\ninstructions" is still found.
    std::string norm;
    norm.reserve(lower.size());
    bool space = false;
    for (unsigned char c : lower) {
        if (std::isspace(c)) {
            if (!space) norm += ' ';
            space = true;
        } else {
            norm += static_cast<char>(c);
            space = false;
        }
    }
    for (std::string_view m : kMarkers)
        if (norm.find(m) != std::string::npos) return std::string(m);
    return std::nullopt;
}

std::string_view withoutHalfCharacter(std::string_view text) {
    std::size_t start = text.size();  // of the last character
    for (int back = 0; back < 4 && start > 0; ++back)
        if ((static_cast<unsigned char>(text[--start]) & 0xC0) != 0x80) break;
    if (start == text.size()) return text;
    const auto c = static_cast<unsigned char>(text[start]);
    const std::size_t whole = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
    return text.size() - start < whole ? text.substr(0, start) : text;
}

bool refusedByCheck(const StructuredResponse& reply) {
    if (!reply.isolationDenied) return false;
    for (const char* code : {"response.injection", "response.encoding", "response.oversized", "response.unexpected_tool", "response.tool_input"})
        if (reply.failure.code == code) return true;
    return false;
}

UnusedAnswer unusedAnswerOf(const StructuredResponse& reply) {
    return {answerForThePerson(reply), reply.heldInRecord, refusedByCheck(reply), reply.refusedRaw, reply.refusedRaw && reply.failure.code != "response.malformed"};
}

bool partMayBeKept(std::string_view text) {
    text = withoutHalfCharacter(text);
    return text.size() <= IsolationLimits{}.maxTextBytes && cleanText(text) && !injectionMarker(text);
}

std::optional<ProviderFailure> isolateResponse(const StructuredRequest& req, const StructuredResponse& resp, const IsolationLimits& l) {
    if (!resp.ok) return std::nullopt;
    if (resp.toolCalls.size() > l.maxToolCalls) return deny("response.oversized", "the response has more tool calls than allowed; it was not used");
    if (resp.text.size() > l.maxTextBytes) return deny("response.oversized", "the response text is larger than allowed; it was not used");
    if (!cleanText(resp.text))
        return deny("response.encoding", "the response contains invalid or hidden control characters; it was not used");
    if (injectionMarker(resp.text))
        return deny("response.injection", "the response contains instruction-override text; it was treated as untrusted and not used");
    // MG-608 (found by the MG-606 tool-loop journey): a tool-use turn of a structured request carries tool calls, not the
    // structured answer (its text, if any, is a preamble), so only a turn without tool calls must parse as the schema's
    // JSON. Its text was already checked for encoding and injection above; its tool inputs are checked below.
    if (req.outputSchema && resp.toolCalls.empty()) {
        StructuredOptions opts;
        opts.maxReplyBytes = l.maxTextBytes;
        opts.maxDepth = l.maxDepth + 1;
        auto parsed = parseStructuredReply(resp.text, false, opts);
        if (!parsed) return deny("response.malformed_json", "the structured reply is not well-formed JSON; it was not used");
        if (auto why = walk(parsed.value(), l, 0)) {
            if (*why == "injection") return deny("response.injection", "the structured reply contains instruction-override text; it was not used");
            if (*why == "encoding") return deny("response.encoding", "the structured reply contains invalid or hidden characters; it was not used");
            return deny("response.oversized", "the structured reply exceeds the size limits (" + *why + "); it was not used");
        }
    }
    for (const auto& call : resp.toolCalls) {
        const ToolDefinition* offered = nullptr;
        for (const auto& t : req.tools)
            if (t.name == call.name) offered = &t;
        if (!offered) return deny("response.unexpected_tool", "the model called a tool that was not offered for this request; nothing was run");
        if (!call.input.isObject()) return deny("response.tool_input", "tool arguments must be a JSON object; nothing was run");
        if (call.input.dump().size() > l.maxToolInputBytes) return deny("response.tool_input", "tool arguments are larger than allowed; nothing was run");
        if (auto why = walk(call.input, l, 0)) {
            if (*why == "injection")
                return deny("response.injection", "tool arguments contain instruction-override text; they were treated as untrusted and nothing was run");
            if (*why == "encoding") return deny("response.encoding", "tool arguments contain invalid or hidden characters; nothing was run");
            return deny("response.tool_input", "tool arguments exceed the limits (" + *why + "); nothing was run");
        }
        SchemaLimits sl;
        sl.maxDepth = l.maxDepth + 1;
        if (offered->inputSchema.isObject())
            if (validateJsonSchema(call.input, offered->inputSchema, sl))  // the path may contain model-chosen keys: not echoed
                return deny("response.tool_input", "tool arguments do not match the offered schema; nothing was run");
    }
    return std::nullopt;
}

}  // namespace mg::ai
