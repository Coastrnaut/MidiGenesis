// MG-168 Claude Messages API adapter: request building, response and error parsing. The HTTP exchange goes
// through guardedPostJson() in llm.cpp; this file creates no network objects.
#include "midigenesis/qt/claude.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrl>

#include <chrono>
#include <cstdint>

#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/ai/stream.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/llm.h"

namespace mg::qt {

using mg::ai::FailureKind;
using mg::ai::makeFailure;

namespace {
QJsonValue toQJson(const Json& j) {
    const auto doc = QJsonDocument::fromJson(QByteArray::fromStdString("[" + j.dump() + "]"));
    return doc.array().isEmpty() ? QJsonValue() : doc.array().at(0);
}
Result<Json> objectToJson(const QJsonObject& o) { return Json::parse(QJsonDocument(o).toJson(QJsonDocument::Compact).toStdString()); }
std::string clip(const QString& s, int n = 300) { return (s.size() > n ? s.left(n) + "..." : s).toStdString(); }
bool isThinkingType(const std::string& type) { return type == "thinking" || type == "redacted_thinking"; }
// MG-1214: a preserved assistant turn is sent back verbatim only while it still matches its text and tool calls (a
// decorator such as the privacy layer may have changed them after parsing).
bool preservedBlocksMatch(const mg::ai::ChatTurn& t) {
    std::string text;
    std::size_t call = 0;
    for (const auto& b : t.contentBlocks) {
        const std::string type = b["type"].asString();
        if (type == "text") text += b["text"].asString();
        else if (type == "tool_use") {
            if (call >= t.toolCalls.size()) return false;
            const auto& c = t.toolCalls[call++];
            if (b["id"].asString() != c.id || b["name"].asString() != c.name || !(b["input"] == c.input)) return false;
        } else if (!isThinkingType(type)) return false;
    }
    return call == t.toolCalls.size() && text == t.text;
}
}  // namespace

Result<QString> validateWorkspaceId(const QString& id) {
    const QString t = id.trimmed();
    static const QRegularExpression re(QStringLiteral(R"(\Awrkspc_[A-Za-z0-9]{1,64}\z)"));
    if (!re.match(t).hasMatch()) return Result<QString>::fail("workspace.invalid", "workspace ids look like wrkspc_ followed by letters and digits");
    return t;
}

Result<QString> validateEffort(const QString& effort) {
    for (const char* v : {"low", "medium", "high", "xhigh", "max"})
        if (effort == QLatin1String(v)) return effort;
    return Result<QString>::fail("claude.effort_invalid", "effort must be one of low, medium, high, xhigh, max");
}

ClaudeMessagesProvider::ClaudeMessagesProvider(ClaudeConfig cfg) : cfg_(std::move(cfg)) {}

std::string ClaudeMessagesProvider::name() const { return "claude@" + hostAndPort(cfg_.baseUrl).toStdString(); }

mg::ai::ProviderCapabilities ClaudeMessagesProvider::capabilities() const {
    auto c = mg::ai::claudeCapabilities();
    c.maxOutputTokens = cfg_.maxTokens > 0 ? cfg_.maxTokens : 0;
    c.streaming = cfg_.stream;
    return c;
}

QByteArray buildMessagesBody(const mg::ai::StructuredRequest& req, const QString& model, bool stream, const QString& effort) {
    QJsonArray messages;
    for (const auto& t : req.turns) {
        QJsonArray content;
        // MG-1214: an assistant turn with preserved blocks (it had thinking) is sent back as those blocks, unchanged and
        // in order; if its text or tool calls changed since, its thinking blocks go first and the rest is built below.
        // A turn without preserved blocks takes exactly the pre-MG-1214 path.
        if (t.role == "assistant" && !t.contentBlocks.empty()) {
            if (preservedBlocksMatch(t)) {
                for (const auto& b : t.contentBlocks) content.append(toQJson(b));
                messages.append(QJsonObject{{"role", QString::fromStdString(t.role)}, {"content", content}});
                continue;
            }
            for (const auto& b : t.contentBlocks)
                if (isThinkingType(b["type"].asString())) content.append(toQJson(b));
        }
        // MG-174: tool_result blocks come first in a user turn; the assistant turn is sent back unchanged.
        for (const auto& r : t.toolResults) {
            QJsonObject b{{"type", "tool_result"}, {"tool_use_id", QString::fromStdString(r.toolUseId)}, {"content", QString::fromStdString(r.content)}};
            if (r.isError) b["is_error"] = true;
            content.append(b);
        }
        if (!t.text.empty() || (t.toolCalls.empty() && t.toolResults.empty() && content.isEmpty()))
            content.append(QJsonObject{{"type", "text"}, {"text", QString::fromStdString(t.text)}});
        for (const auto& c : t.toolCalls)
            content.append(QJsonObject{{"type", "tool_use"}, {"id", QString::fromStdString(c.id)}, {"name", QString::fromStdString(c.name)},
                                       {"input", toQJson(c.input)}});
        messages.append(QJsonObject{{"role", QString::fromStdString(t.role)}, {"content", content}});
    }
    // MG-1368: with caching on and a declared song-context turn, that turn's last block is a cache breakpoint too (a text,
    // tool_result or tool_use block; a thinking block is never marked). No later turn is marked.
    if (req.cachePrefix && req.stableContextTurn && *req.stableContextTurn < static_cast<std::size_t>(messages.size())) {
        const auto n = static_cast<qsizetype>(*req.stableContextTurn);
        QJsonObject msg = messages[n].toObject();
        QJsonArray content = msg["content"].toArray();
        if (!content.isEmpty()) {
            QJsonObject last = content.last().toObject();
            const QString type = last["type"].toString();
            if (type == "text" || type == "tool_result" || type == "tool_use") {
                last["cache_control"] = QJsonObject{{"type", "ephemeral"}};
                content[content.size() - 1] = last;
                msg["content"] = content;
                messages[n] = msg;
            }
        }
    }
    QJsonObject body{{"model", model}, {"max_tokens", req.maxTokens}, {"messages", messages}};
    // MG-1330: with cachePrefix the stable prefix (system, tools) carries an ephemeral cache breakpoint; without it the
    // body keeps its earlier bytes.
    const QJsonObject cacheMark{{"type", "ephemeral"}};
    if (!req.system.empty()) {
        if (req.cachePrefix)
            body["system"] = QJsonArray{QJsonObject{{"type", "text"}, {"text", QString::fromStdString(req.system)}, {"cache_control", cacheMark}}};
        else
            body["system"] = QString::fromStdString(req.system);
    }
    if (!req.tools.empty()) {
        QJsonArray tools;
        for (std::size_t i = 0; i < req.tools.size(); ++i) {
            const auto& t = req.tools[i];
            QJsonObject o{{"name", QString::fromStdString(t.name)},
                          {"description", QString::fromStdString(t.description)},
                          {"input_schema", toQJson(t.inputSchema)},
                          {"strict", t.strict}};
            if (req.cachePrefix && i + 1 == req.tools.size()) o["cache_control"] = cacheMark;
            tools.append(o);
        }
        body["tools"] = tools;
    }
    QJsonObject outputConfig;
    if (req.outputSchema) outputConfig["format"] = QJsonObject{{"type", "json_schema"}, {"schema", toQJson(*req.outputSchema)}};
    if (!effort.isEmpty()) outputConfig["effort"] = effort;  // MG-181: optional reasoning effort
    if (!outputConfig.isEmpty()) body["output_config"] = outputConfig;
    // API version 2026-10-21 rejects temperature/top_p/top_k: they are never sent. MG-175: optional SSE streaming.
    if (stream) body["stream"] = true;
    return QJsonDocument(body).toJson(QJsonDocument::Compact);
}

namespace {
// The counts of an answer or of an error (MG-5240). Reported only when every count is an integer of 0 or more and the question has
// a token, new or from the cache; otherwise the cost is unknown (MG-1134 FR-027, as in the streamed answer). A cache count left out
// or null is 0: nothing was cached.
mg::ai::TokenUsage usageOf(const QJsonObject& root) {
    mg::ai::TokenUsage usage;
    if (!root["usage"].isObject()) return usage;
    const auto u = root["usage"].toObject();
    bool whole = true;
    const auto count = [&whole](const QJsonValue& value, bool cache) -> std::int64_t {
        if (cache && (value.isUndefined() || value.isNull())) return 0;
        const std::int64_t n = value.toInteger(-1);
        if (n < 0) whole = false;
        return std::max<std::int64_t>(0, n);
    };
    usage.inputTokens = count(u["input_tokens"], false);
    usage.outputTokens = count(u["output_tokens"], false);
    usage.cacheCreationInputTokens = count(u["cache_creation_input_tokens"], true);
    usage.cacheReadInputTokens = count(u["cache_read_input_tokens"], true);
    const QJsonValue detail = u["cache_creation"];
    usage.cacheCreation1hInputTokens = count(detail.isObject() ? detail.toObject()["ephemeral_1h_input_tokens"] : detail, true);
    usage.serviceTier = mg::ai::knownServiceTier(u["service_tier"].toString().toStdString());
    usage.reported = whole && (usage.inputTokens > 0 || usage.cacheCreationInputTokens > 0 || usage.cacheReadInputTokens > 0);
    return usage;
}
}  // namespace

// MG-5293 FR-007a: the words of a message that isn't used, as far as they can be read: its text, then its tool calls. Private
// reasoning is left out.
static std::string wordsOf(const QJsonArray& content) {
    std::string out;
    for (const auto& v : content)
        if (v.toObject()["type"].toString() == "text") out += v.toObject()["text"].toString().toStdString();
    for (const auto& v : content) {
        const auto b = v.toObject();
        if (b["type"].toString() != "tool_use") continue;
        std::string input = b["input"].toString().toStdString();  // an input that is no object is a text at most
        if (b["input"].isObject())
            if (const auto read = objectToJson(b["input"].toObject())) input = read.value().dump();
        mg::ai::addToolCallWords(out, b["name"].toString().toStdString(), input);
    }
    return out;
}

mg::ai::StructuredResponse parseMessagesResponse(const QByteArray& data) {
    mg::ai::StructuredResponse out;
    std::string words;
    auto malformed = [&](const std::string& m) {
        out.ok = false;
        out.text.clear();
        out.toolCalls.clear();
        out.contentBlocks.clear();
        out.usage.reported = false;  // MG-5240: its counts stay: the higher of them and the worst case is booked
        out.failure = makeFailure(FailureKind::MalformedResponse, "response.malformed", m, 200);
        out.refusedText = words;
        return out;
    };
    QJsonParseError pe;
    const auto doc = QJsonDocument::fromJson(data, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) return malformed("invalid JSON response");
    const auto root = doc.object();
    out.usage = usageOf(root);
    out.model = root["model"].toString().toStdString();  // MG-5239 FR-030: before the checks; a refused answer costs its model's price too
    if (root["type"].toString() != "message" || !root["content"].isArray()) return malformed("response is not a message with content");
    words = wordsOf(root["content"].toArray());
    std::string text;
    std::vector<Json> blocks;  // MG-1214: thinking, redacted_thinking, text and tool_use blocks in order
    bool thinking = false;
    for (const auto& v : root["content"].toArray()) {
        const auto b = v.toObject();
        const QString type = b["type"].toString();
        const bool keep = type == "text" || type == "tool_use" || type == "thinking" || type == "redacted_thinking";
        if (type == "text") text += b["text"].toString().toStdString();
        else if (type == "tool_use") {
            if (!b["input"].isObject()) return malformed("tool_use input is not an object");
            auto input = objectToJson(b["input"].toObject());
            if (!input) return malformed("tool_use input could not be read");
            out.toolCalls.push_back({b["id"].toString().toStdString(), b["name"].toString().toStdString(), input.value()});
        } else if (type == "thinking" || type == "redacted_thinking") thinking = true;
        // other block types (server tools, future types) are not user-visible text: ignored and not sent back. Thinking
        // is never user-visible text either; it is only kept (opaque) so the next request can send it back (MG-1214).
        if (keep) {
            auto block = objectToJson(b);
            if (!block) return malformed("a content block could not be read");
            blocks.push_back(std::move(block.value()));
        }
    }
    if (thinking) out.contentBlocks = std::move(blocks);
    if (auto f = mg::ai::validateToolCalls(out.toolCalls)) return malformed(f->message);
    out.text = text;
    out.stopReasonRaw = root["stop_reason"].toString().toStdString();
    out.stopReason = mg::ai::parseStopReason(out.stopReasonRaw);
    out.requestId = root["request_id"].toString().toStdString();
    if (out.stopReason == mg::ai::StopReason::Refusal) {
        const auto d = root["stop_details"].toObject();
        const QString cat = d["category"].toString();
        out.text.clear();
        out.toolCalls.clear();
        out.contentBlocks.clear();
        out.ok = false;
        out.refusedText = words;
        out.failure = makeFailure(FailureKind::Refusal, "claude.refusal",
                                  cat.isEmpty() ? std::string("the model declined the request") : "the model declined the request (category: " + clip(cat, 64) + ")");
        return out;
    }
    out.ok = true;
    return out;
}

mg::ai::ProviderFailure parseMessagesError(int status, const QByteArray& body, const QByteArray& retryAfter, const QByteArray& shouldRetry,
                                           std::string* requestId) {
    FailureKind kind = mg::ai::failureKindForHttpStatus(status);
    std::string message = "HTTP " + std::to_string(status);
    std::string code = "http." + std::to_string(status);
    const auto doc = QJsonDocument::fromJson(body);
    if (doc.isObject()) {
        const auto root = doc.object();
        const auto err = root["error"].toObject();
        const QString type = err["type"].toString();
        const QString detail = err["details"].toObject()["error_code"].toString();
        if (type == "overloaded_error") kind = FailureKind::Overloaded;
        else if (type == "timeout_error") kind = FailureKind::Timeout;
        else if (type == "billing_error") kind = FailureKind::SpendLimit;
        else if (type == "rate_limit_error") kind = FailureKind::RateLimited;
        if (detail.contains("spend_limit")) kind = FailureKind::SpendLimit;  // e.g. enforced_spend_limit_reached
        // MG-177: a user-set spend limit answers 400 "You have reached your specified ... API usage limits"; a request
        // too long for the context window is a typed context_exhausted failure (keyword heuristic, see research R1).
        const QString errMessage = err["message"].toString();
        if (status == 400 || status == 413) {
            if (errMessage.trimmed().startsWith("You have reached your specified", Qt::CaseInsensitive)) kind = FailureKind::SpendLimit;
            else if (mg::ai::looksLikeContextExhaustion(errMessage.toStdString())) kind = FailureKind::ContextExhausted;
        }
        if (!type.isEmpty()) {
            code = "claude." + type.toStdString();
            message = "HTTP " + std::to_string(status) + " " + clip(type, 64) + ": " + clip(err["message"].toString());
            if (!detail.isEmpty()) message += " (" + clip(detail, 64) + ")";
        }
        if (requestId) *requestId = root["request_id"].toString().toStdString();
    }
    int retryMs = -1;
    bool ok = false;
    const int secs = retryAfter.trimmed().toInt(&ok);
    if (ok && secs >= 0 && secs <= 3600) retryMs = secs * 1000;
    auto f = makeFailure(kind, code, message, status, kind == FailureKind::SpendLimit ? -1 : retryMs);
    const QByteArray sr = shouldRetry.trimmed().toLower();
    if (kind != FailureKind::SpendLimit && kind != FailureKind::ContextExhausted) {
        if (sr == "false") f.retryable = false;
        else if (sr == "true") f.retryable = true;
    }
    // MG-5240: Claude's own errors name no usage; another address can. It never lowers what is booked, so it doesn't count as given.
    f.usage = usageOf(doc.object());
    f.usage.reported = false;
    return f;
}

bool isClaudeAddress(const QString& url) {
    const QUrl u(url.trimmed(), QUrl::StrictMode);
    return u.isValid() && u.scheme() == "https" && u.userInfo().isEmpty() && u.port(443) == 443 &&
           mg::ai::classifyHttpRoute(u.host().toStdString()) == mg::ai::LiveRoute::ClaudeApi;
}

void markKnownFree(mg::ai::ProviderFailure& failure, const QString& url) {
    failure.knownFree = failure.httpStatus == 400 && (isClaudeAddress(url) || mg::ai::namesContextLimit(failure.message));
}

mg::ai::StructuredResponse ClaudeMessagesProvider::send(const mg::ai::StructuredRequest& req) {
    using namespace mg::ai;
    QString base = cfg_.baseUrl;
    while (base.endsWith('/')) base.chop(1);
    const QString url = base + "/v1/messages";
    // MG-139: the networking policy is evaluated before any network object exists.
    const auto decision = evaluateEndpoint(url, cfg_.network);
    if (!decision.allowed)
        return failedResponse(*this, makeFailure(decision.code == "net.offline" ? FailureKind::Offline : FailureKind::PolicyRefused,
                                                 decision.code.toStdString(), decision.reason.toStdString()));
    const QString model = cfg_.model.trimmed();
    if (model.isEmpty()) return failedResponse(*this, makeFailure(FailureKind::InvalidRequest, "claude.model_missing", "no Claude model is selected"));
    QByteArray workspace;  // MG-172: optional; an invalid configured value refuses before anything is sent
    if (!cfg_.workspaceId.trimmed().isEmpty()) {
        auto w = validateWorkspaceId(cfg_.workspaceId);
        if (!w) return failedResponse(*this, makeFailure(FailureKind::InvalidRequest, "claude.workspace_invalid", w.error().message));
        workspace = w.value().toLatin1();
    }
    if (!cfg_.effort.isEmpty())
        if (auto e = validateEffort(cfg_.effort); !e)
            return failedResponse(*this, makeFailure(FailureKind::InvalidRequest, "claude.effort_invalid", e.error().message));
    if (auto f = validateRequest(req, capabilities())) return failedResponse(*this, *f);
    // MG-171: no request (and no credential read) without the user's affirmative consent.
    if (!cfg_.consent || !cfg_.consent())
        return failedResponse(*this, makeFailure(FailureKind::ConsentRequired, "consent.required", "allow network use for this destination and model first; nothing was sent"));
    // MG-1356: the key lookup is timed so the latency timers outside the adapter can leave it out.
    const auto keyReadStart = std::chrono::steady_clock::now();
    std::optional<QString> key = cfg_.credential ? cfg_.credential() : std::nullopt;
    const std::int64_t keyReadMs =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - keyReadStart).count();
    auto afterKeyRead = [keyReadMs](StructuredResponse r) {
        r.credentialReadMs = keyReadMs;
        return r;
    };
    if (!key || key->trimmed().isEmpty())
        return afterKeyRead(
            failedResponse(*this, makeFailure(FailureKind::CredentialMissing, "claude.credential_missing", "no Claude API key is available")));
    if (auto f = refusedKey(req, key->trimmed().toStdString())) return afterKeyRead(failedResponse(*this, *f));  // MG-5429
    if (cancelled_ || (cfg_.cancelRequested && cfg_.cancelRequested()))
        return afterKeyRead(failedResponse(*this, makeFailure(FailureKind::Cancelled, "provider.cancelled", "cancelled before request")));
    GuardedHttpRequest hr;
    hr.url = url;
    hr.network = cfg_.network;
    hr.liveNetwork = cfg_.liveNetwork;  // MG-2335
    hr.resolver = cfg_.resolver;  // MG-2876: empty = system lookup
    hr.timeoutMs = cfg_.timeoutMs;
    hr.headers = {{"anthropic-version", cfg_.apiVersion.toUtf8()},
                  {"authorization", "Bearer " + key->trimmed().toUtf8()},
                  {"content-type", "application/json"}};
    if (!workspace.isEmpty()) hr.headers.push_back({"anthropic-workspace-id", workspace});
    hr.body = buildMessagesBody(req, model, cfg_.stream, cfg_.effort);
    hr.shouldCancel = cfg_.cancelRequested;
    // MG-175: streamed responses are decoded incrementally; only a completed message becomes a result.
    SseDecoder decoder;
    MessageStreamAccumulator accumulator;
    bool streamBroken = false;
    if (cfg_.stream) {
        hr.headers.push_back({"accept", "text/event-stream"});
        hr.idleTimeoutMs = cfg_.streamIdleTimeoutMs;
        hr.onChunk = [&](const QByteArray& chunk) {
            std::vector<SseEvent> events;
            if (!decoder.feed(std::string_view(chunk.constData(), static_cast<std::size_t>(chunk.size())), events)) {
                streamBroken = true;
                return false;
            }
            for (const auto& e : events)
                if (!accumulator.onEvent(e)) {
                    streamBroken = true;
                    return false;
                }
            if (cfg_.onPartialText && !accumulator.partialText().empty()) cfg_.onPartialText(accumulator.partialText());
            return !accumulator.complete();  // stop reading once message_stop arrived
        };
    }
    // FR-008: whatever a server echoes back, the key never leaves this function inside a failure or request id.
    const std::string secret = key->trimmed().toStdString();
    key.reset();
    bool handedOver = false;
    std::optional<std::int64_t> connectMs, firstByteMs;  // MG-1357: the transport's timing, once it ran
    std::optional<RateLimitReading> rateLimit;  // MG-1369: of the answer's headers, also of a refused or an unreadable one
    auto scrub = [&secret, &afterKeyRead, &handedOver, &connectMs, &firstByteMs, &rateLimit, this](StructuredResponse r) {
        r.rateLimit = rateLimit;
        r = afterKeyRead(std::move(r));  // MG-1356: every result after the key read carries the lookup time
        r.transportConnectMs = connectMs;  // MG-1357
        r.transportFirstByteMs = firstByteMs;
        r.sentEffort = handedOver ? cfg_.effort.toStdString() : std::string();  // MG-2620
        auto wipe = [&secret](std::string& s) {  // MG-169: explicit key plus key-like tokens and auth header forms
            s = redactSecrets(QString::fromStdString(s), {QString::fromStdString(secret)}).toStdString();
        };
        r.failure.message = scrubFailureMessage(r.failure.message, {QString::fromStdString(secret)});  // MG-1080: then the privacy redaction
        wipe(r.failure.code);
        wipe(r.requestId);
        return r;
    };
    // MG-487: exact payload binding, the last check before transmission (no connection on refusal).
    if (cfg_.payloadGate)
        if (auto f = cfg_.payloadGate(hr.body, hr.url)) {
            hr.headers.clear();
            return scrub(failedResponse(*this, *f));
        }
    const auto res = guardedPostJson(hr, cancelled_);
    hr.headers.clear();
    connectMs = res.connectMs;  // MG-1357
    firstByteMs = res.firstByteMs;
    rateLimit = rateLimitFrom(res, cfg_.baseUrl, QString::fromStdString(secret), model);  // MG-1369
    handedOver = true;  // MG-2620: from here every result reports the effort the body carried
    std::string headerRequestId;
    if (auto it = res.headers.find("request-id"); it != res.headers.end()) headerRequestId = it->second.toStdString();
    if (cfg_.stream && res.status >= 200 && res.status < 300 && (streamBroken || accumulator.complete())) {
        // the reader stopped: either the message is complete or the stream was invalid (decoder bound, protocol
        // violation or an error event); both are decided by the accumulator, never by partial text.
        auto out = accumulator.result();
        if (streamBroken && decoder.failed()) out.failure = makeFailure(FailureKind::MalformedResponse, "stream.too_large", decoder.error());
        out.ok = out.failure.kind == FailureKind::None;
        out = normalizeResponse(std::move(out), !req.tools.empty());  // MG-177/178: context-window stop or empty truncation -> typed failure
        // MG-176: the cumulative usage of an unfinished stream is a lower bound, never a final count; the budget
        // charges the worst case for it instead (a completed stream's final cumulative usage is charged as reported).
        if (!accumulator.complete()) out.usage.reported = false;
        out.requestId = headerRequestId;
        out.providerName = name();
        out.providerKind = ProviderKind::Claude;
        out.isMock = false;
        return scrub(std::move(out));
    }
    if (auto f = transportFailure(res)) {
        auto r = failedResponse(*this, *f);
        r.requestId = headerRequestId;
        r.model = accumulator.model();  // MG-5239 FR-030: a stream names it first; empty otherwise
        r.refusedText = accumulator.arrivedText();  // MG-4260 FR-033: a stream that broke, stalled or was stopped
        // MG-4260 FR-007 (lead, 2026-12-23): without streaming, the body as far as it came (a broken connection, a
        // timeout, a cancel, a body over the size limit) is handed over to be shown, marked as not complete; it is never
        // used or stored by itself. An error status is not an answer.
        if (!cfg_.stream && !res.body.isEmpty() && (res.status == 0 || (res.status >= 200 && res.status < 300))) {
            r.refusedText = std::string(res.body.constData(), static_cast<std::size_t>(res.body.size()));
            r.refusedRaw = true;
            r.failure.message += res.tooLarge ? "; the answer is shown as far as it was read (" + std::to_string(res.body.size()) +
                                                    " bytes); the rest was not read, and it is not complete"
                                              : "; the answer is shown as far as it came, and it is not complete";
        }
        return scrub(std::move(r));
    }
    auto header = [&](const char* n) { auto it = res.headers.find(n); return it == res.headers.end() ? QByteArray() : it->second; };
    if (res.status >= 400) {
        std::string bodyRequestId;
        auto r = failedResponse(*this, parseMessagesError(res.status, res.body, header("retry-after"), header("x-should-retry"), &bodyRequestId));
        markKnownFree(r.failure, url);
        r.requestId = headerRequestId.empty() ? bodyRequestId : headerRequestId;
        return scrub(std::move(r));
    }
    // MG-175 stream (incomplete -> failure) or MG-177 normalization: context-window stop / empty truncation -> typed failure.
    auto out = mg::ai::normalizeResponse(cfg_.stream ? accumulator.result() : parseMessagesResponse(res.body), !req.tools.empty());
    // MG-4260 FR-007 (lead, 2026-12-23): a body that can't be read as a message is handed over as it came, to be shown
    // and marked as not complete, never used.
    if (!cfg_.stream && !out.ok && out.text.empty() && out.refusedText.empty() && out.failure.code == "response.malformed" && !res.body.isEmpty()) {
        out.refusedText = std::string(res.body.constData(), static_cast<std::size_t>(res.body.size()));
        out.refusedRaw = true;
        out.failure.message += "; the answer is shown as it came, and it could not be read";
    }
    if (cfg_.stream && !accumulator.complete()) out.usage.reported = false;  // MG-176: partial stream usage is not final
    if (!headerRequestId.empty()) out.requestId = headerRequestId;
    out.providerName = name();
    out.providerKind = ProviderKind::Claude;
    out.isMock = false;
    return scrub(std::move(out));
}

}  // namespace mg::qt
