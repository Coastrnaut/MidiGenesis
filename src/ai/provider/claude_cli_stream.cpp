// MG-1207: Claude Code stream-json parser (Qt-free; reads nothing, prints nothing). Applies research amendment v2's
// init-event void rule (owner Q8), the auth-source rule (MG-1209 tie-in) and the model rule, then maps the result event
// to the provider response. Failure precedence follows spec 1207 FR-013.
#include <algorithm>
#include <cctype>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/core/project.h"

namespace mg::ai {

namespace {

bool contains(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

std::string lower(std::string_view s) {
    std::string out(s);
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

bool has(const std::string& text, std::string_view words) { return text.find(words) != std::string::npos; }

// a model name with "fable" in it gives fable; "" when the name has no such word.
std::string modelFamily(std::string_view model) {
    const std::string m = lower(model);
    std::string word;
    for (std::size_t i = 0; i <= m.size(); ++i) {
        if (i < m.size() && m[i] >= 'a' && m[i] <= 'z') {
            word += m[i];
            continue;
        }
        if (!word.empty() && word != "claude") return word;
        word.clear();
    }
    return {};
}

// "opus limit", "fable 5 limit reached", "fable 5.1 now requires usage credits": the limit is that model's own.
bool limitOfFamily(const std::string& t, const std::string& family) {
    for (std::size_t at = t.find(family); !family.empty() && at != std::string::npos; at = t.find(family, at + 1)) {
        const std::size_t next = t.find_first_not_of(" .0123456789", at + family.size());
        if (next == std::string::npos) return false;
        for (const char* w : {"limit", "now uses usage credits", "now requires usage credits"})
            if (t.compare(next, std::string_view(w).size(), w) == 0) return true;
    }
    return false;
}

// The words after "resets", up to the next separator; "" when there are none or they are too long to be a time.
std::string resetWords(std::string_view text, const std::string& t) {
    const std::size_t at = t.find("resets ");
    if (at == std::string::npos) return {};
    std::string_view s = text.substr(at + 7);
    for (const char* end : {"\n", "\r", "\xC2\xB7", ")"}) s = s.substr(0, s.find(end));
    if (lower(s.substr(0, 3)) == "on ") s.remove_prefix(3);
    while (!s.empty() && (s.back() == ' ' || s.back() == '.')) s.remove_suffix(1);
    return s.size() > 40 ? std::string() : std::string(s);
}

// The older form "usage limit reached|1765500000" carries the reset time in seconds.
std::int64_t resetSeconds(const std::string& t) {
    const std::size_t bar = t.find('|');
    if (bar == std::string::npos) return 0;
    std::int64_t v = 0;
    int digits = 0;
    for (std::size_t i = bar + 1; i < t.size() && t[i] >= '0' && t[i] <= '9' && digits < 11; ++i, ++digits) v = v * 10 + (t[i] - '0');
    return digits == 10 ? v : 0;
}

std::vector<std::string> names(const Json& arr) {
    std::vector<std::string> out;
    if (!arr.isArray()) return out;
    for (const auto& e : arr.asArray()) {
        if (e.isString()) out.push_back(e.asString());
        else if (e.isObject()) out.push_back(e["name"].asString());
    }
    return out;
}

TokenUsage usageFromSnake(const Json& u) {
    TokenUsage t;
    if (!u.isObject()) return t;
    t.inputTokens = u["input_tokens"].asInt();
    t.outputTokens = u["output_tokens"].asInt();
    t.cacheCreationInputTokens = u["cache_creation_input_tokens"].asInt();
    t.cacheReadInputTokens = u["cache_read_input_tokens"].asInt();
    t.reported = u.contains("input_tokens") || u.contains("output_tokens");
    return t;
}

TokenUsage usageFromCamel(const Json& u) {
    TokenUsage t;
    t.inputTokens = u["inputTokens"].asInt();
    t.outputTokens = u["outputTokens"].asInt();
    t.cacheCreationInputTokens = u["cacheCreationInputTokens"].asInt();
    t.cacheReadInputTokens = u["cacheReadInputTokens"].asInt();
    t.reported = u.contains("inputTokens") || u.contains("outputTokens");
    return t;
}

bool isHookEvent(const std::string& type, const std::string& subtype) {
    return type.rfind("hook", 0) == 0 || (type == "system" && subtype.rfind("hook", 0) == 0);
}

}  // namespace

bool cliServerThrottle(std::string_view errorText) {
    const std::string t = lower(errorText);
    return has(t, "not your usage limit") || has(t, "request rejected (429)");
}

bool cliLoginEnded(std::string_view errorText) {
    const std::string t = lower(errorText);
    for (const char* w : {"not logged in", "please run /login", "failed to authenticate", "login expired", "login reached its time limit",
                          "authentication required", "oauth token revoked", "account is on hold", "disabled claude subscription access"})
        if (has(t, w)) return true;
    return false;
}

bool cliOverloaded(std::string_view errorText) {
    const std::string t = lower(errorText);
    return has(t, "529 overloaded") || has(t, "experiencing high load");
}

std::string cliErrorKey(std::string_view errorText) {
    std::string kept, word;
    bool digit = false;
    for (const char c : lower(errorText) + " ") {
        if (c != ' ' && c != '\n' && c != '\r' && c != '\t') {
            word += c;
            digit = digit || (c >= '0' && c <= '9');
            continue;
        }
        if (!word.empty() && !digit) kept += word + " ";
        word.clear();
        digit = false;
    }
    return sha256Hex(kept);
}

CliLimit cliLimitFromText(std::string_view errorText, std::string_view pinnedModel) {
    struct Words {
        const char* words;
        const char* kind;
    };
    // The order matters: a spend limit's message may also name the session limit that ran out before it.
    static const Words kWords[] = {
        {"spend limit", "credit"},        {"shared budget", "credit"},         {"exceeds your group", "credit"},
        {"usage credits", "credit"},      {"credit balance", "credit"},        {"usage is paused for your organization", "credit"},
        {"monthly usage limit", "credit"}, {"individual usage limit", "credit"}, {"session limit", "session"},
        {"weekly limit", "weekly"},       {"usage limit", "unknown"},          {"hit your limit", "unknown"},
        {"limit reached", "unknown"},
    };
    CliLimit limit;
    const std::string t = lower(errorText);
    // Limits on the size of one request or reply are no usage limits.
    if (cliServerThrottle(errorText) || has(t, "output token maximum") || has(t, "context limit reached")) return limit;
    for (const std::string& family : {std::string("opus"), std::string("sonnet"), modelFamily(pinnedModel)})
        if (limit.kind.empty() && limitOfFamily(t, family)) {
            limit.kind = "model";
            limit.words = family + " limit";
            limit.model = family;
        }
    for (const Words& w : kWords)
        if (limit.kind.empty() && has(t, w.words)) {
            limit.kind = w.kind;
            limit.words = w.words;
        }
    if (const std::size_t at = t.find("hit your "); limit.kind.empty() && at != std::string::npos && t.find(" limit", at) != std::string::npos) {
        limit.kind = "unknown";  // a limit with a name that the page did not list when this was written
        limit.words = "hit your ... limit";
    }
    if (limit.kind.empty()) return limit;
    limit.source = "text";
    limit.resetText = resetWords(errorText, t);
    limit.resetsAt = resetSeconds(t);
    return limit;
}

CliLimit cliLimitFromEvent(const std::string& type, std::int64_t resetsAt, const CliLimit& words) {
    static const std::string kWeekOf = "seven_day_";  // seven_day_opus, seven_day_sonnet: one model family
    CliLimit limit = words;
    limit.source = "event";
    if (type == "five_hour") limit.kind = "session";
    else if (type == "seven_day") limit.kind = "weekly";
    else if (type == "overage") limit.kind = "credit";
    else if (type == kWeekOf + "opus" || type == kWeekOf + "sonnet") limit.kind = "model";
    else if (words.kind.empty()) limit.kind = "unknown";
    if (limit.kind != "model") limit.model.clear();
    else if (type.rfind(kWeekOf, 0) == 0) limit.model = type.substr(kWeekOf.size());
    if (resetsAt > 0) limit.resetsAt = resetsAt;
    return limit;
}

std::string cliLimitName(const CliLimit& l) {
    if (l.kind == "session" || l.kind == "weekly") return "the " + l.kind + " usage limit";
    if (l.kind == "credit") return "a spend or credit limit";
    if (l.kind == "model") return l.model.empty() ? "the usage limit of this model" : "the usage limit of the model family " + l.model;
    return "the usage limit";
}

ProviderFailure cliLimitFailure(const CliLimit& l) {
    const std::string& k = l.kind;
    const std::string what = k == "session"  ? "the session limit of the login was reached"
                             : k == "weekly" ? "the weekly limit of the login was reached"
                             : k == "credit" ? "a spend or credit limit was reached"
                             : k == "model"  ? "the limit for the model family " + l.model + " was reached"
                                             : "the subscription usage limit was reached";
    ProviderFailure f = makeFailure(FailureKind::SpendLimit, k == "unknown" ? "cli.usage_limit" : "cli." + k + "_limit",
                                    what + (l.resetText.empty() ? std::string() : "; Claude Code wrote: resets " + l.resetText));
    f.retryable = false;
    return f;
}

CliLimit cliLimitFromJson(const Json& j) {
    CliLimit l;
    if (!j.isObject()) return l;
    l.kind = j["kind"].asString();
    l.source = j["source"].asString();
    l.words = j["words"].asString();
    l.model = j["model"].asString();
    l.resetText = j["reset_text"].asString();
    if (j["resets_at"].isNumber()) l.resetsAt = j["resets_at"].asInt();
    return l;
}

Json cliLimitJson(const CliLimit& l) {
    return Json(JsonObject{{"kind", Json(l.kind)}, {"source", Json(l.source)}, {"words", Json(l.words)}, {"model", Json(l.model)},
                           {"reset_text", Json(l.resetText)}, {"resets_at", l.resetsAt > 0 ? Json(l.resetsAt) : Json()}});
}

namespace {
// 0: not a synthetic user line; 1: a synthetic user line; 2: Claude Code's retry after a safety stop (MG-4119).
int syntheticUserKind(std::string_view line) {
    if (line.find("\"isSynthetic\"") == std::string_view::npos) return 0;  // most lines: not parsed
    auto ev = Json::parse(line);
    if (!ev.ok() || !ev.value().isObject() || ev.value()["type"].asString() != "user" || !ev.value()["isSynthetic"].asBool(false)) return 0;
    return ev.value()["refusal_retry"].asBool(false) ? 2 : 1;
}
}  // namespace

bool cliSyntheticUserLine(std::string_view line) { return syntheticUserKind(line) == 1; }
bool cliRefusalRetryLine(std::string_view line) { return syntheticUserKind(line) == 2; }

CliLimit cliLimitOfReply(std::string_view stream) {
    const CliStreamRecord first = parseCliStream(stream, CliExpectations{}, false);
    if (first.sawResult && !first.isError && first.resultSubtype.rfind("error", 0) != 0) return {};  // MG-4745: without a result line too
    CliExpectations offered;
    offered.allowedTools = first.initTools;
    offered.allowedMcpServers = first.mcpServers;
    return parseCliStream(stream, offered, false).limit;
}

// Judges the lines that can be read. goesOn: the output goes on after `stream`. malformedLine: the first line that is no JSON object, or 0.
static CliStreamRecord judgeReadableLines(std::string_view stream, const CliExpectations& expect, bool mock, bool goesOn, int& malformedLine) {
    CliStreamRecord rec;
    rec.mock = mock;
    StructuredResponse& resp = rec.response;
    resp.providerName = "claude-code-cli";
    resp.providerKind = ProviderKind::Claude;
    resp.isMock = mock;

    auto fail = [&](FailureKind kind, std::string code, std::string message) {
        resp.ok = false;
        resp.failure = makeFailure(kind, std::move(code), std::move(message));
        return rec;
    };
    // Pass 1: read every line; collect facts. Only the first malformed line number is kept (never its text).
    bool assistantBeforeInit = false;
    std::string modelSwapSeen;
    std::string lastAssistantText;
    std::string modelText, ownText;  // MG-4047: the last text of the model, and of Claude Code itself
    // MG-4745: only what follows the last model output says that the request was refused; an answer after it was served.
    std::size_t afterModel = 0;                 // the first byte after the last line of the model
    std::string ownAfterModel, ownBeforeModel;  // Claude Code's own last text after it, and before it
    bool unreadAfterModel = goesOn;             // something after it can't be read
    std::vector<ToolCall> lastToolCalls;
    std::string lastAssistantStop;
    TokenUsage assistantSum;
    bool ownErrorMark = false, errorStatusSeen = false;  // MG-4369: the structure of a network fault (FR-009 A)
    Json result;
    std::size_t pos = 0;
    int lineNo = 0;
    while (pos <= stream.size()) {
        std::size_t nl = stream.find('\n', pos);
        if (nl == std::string_view::npos) nl = stream.size();
        std::string_view line = stream.substr(pos, nl - pos);
        pos = nl + 1;
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (line.find_first_not_of(" \t") == std::string_view::npos) {
            if (nl == stream.size()) break;
            continue;
        }
        ++rec.lines;
        auto parsed = Json::parse(line);
        if (!parsed.ok() || !parsed.value().isObject()) {
            if (malformedLine == 0) malformedLine = lineNo;
            unreadAfterModel = true;
            if (nl == stream.size()) break;
            continue;
        }
        const Json& ev = parsed.value();
        const std::string type = ev["type"].asString();
        const std::string subtype = ev["subtype"].asString();
        if (isHookEvent(type, subtype)) {
            ++rec.hookEvents;
        } else if (type == "system" && subtype == "init") {
            if (!rec.sawInit) {
                rec.sawInit = true;
                rec.sessionId = ev["session_id"].asString();
                rec.initModel = ev["model"].asString();
                rec.authSource = ev["apiKeySource"].asString();
                rec.cliVersion = ev["claude_code_version"].asString();
                rec.initTools = names(ev["tools"]);
                rec.mcpServers = names(ev["mcp_servers"]);
                rec.plugins = names(ev["plugins"]);
            }
        } else if (type == "system" && subtype == "api_retry") {  // MG-4369: Claude Code repeated the request by itself
            CliRepeatLine r;
            r.attempt = ev["attempt"].asInt();
            r.error = ev["error"].asString();
            if (ev["error_status"].isNumber()) r.status = ev["error_status"].asInt();
            rec.repeatLines.push_back(std::move(r));
        } else if (type == "assistant") {
            if (!rec.sawInit) assistantBeforeInit = true;
            const Json& msg = ev["message"];
            std::string m = msg["model"].asString();
            const bool own = m == kCliSyntheticModel;
            // MG-4369: Claude Code's error mark on its own message with the error class "unknown" (the class it gives when no
            // HTTP answer came; another class, e.g. max_output_tokens, is a known ending), and any HTTP status it names
            if (own && ev["error"].asString() == "unknown") ownErrorMark = true;
            if (own && ev["error"].isString() && rec.otherErrorClass.empty()) {
                const std::string cls = ev["error"].asString();
                bool known = cls.empty() || cls == "unknown";
                for (const char* k : {"max_output_tokens", "rate_limit", "invalid_request"}) known = known || cls == k;
                if (!known) rec.otherErrorClass = cls;
            }
            if (ev["api_error_status"].isNumber()) errorStatusSeen = true;
            if (own) m.clear();  // MG-3912: Claude Code's own message; no model served it
            if (!m.empty() && !contains(rec.servedModels, m)) rec.servedModels.push_back(m);
            if (!expect.model.empty() && !m.empty() && m != expect.model && modelSwapSeen.empty()) modelSwapSeen = m;
            std::string text;
            std::vector<ToolCall> calls;
            if (msg["content"].isArray()) {
                for (const auto& b : msg["content"].asArray()) {
                    const std::string bt = b["type"].asString();
                    if (bt == "text") text += b["text"].asString();
                    else if (bt == "tool_use")
                        calls.push_back(ToolCall{b["id"].asString(), b["name"].asString(),
                                                 b["input"].isObject() ? b["input"] : Json::object()});
                    // thinking / redacted_thinking blocks are ignored (never returned or stored)
                }
            }
            if (!text.empty()) (own ? ownText : modelText) = text;
            if (own && !text.empty()) ownAfterModel = text;
            if (!own) {
                afterModel = std::min(pos, stream.size());
                if (!ownAfterModel.empty()) ownBeforeModel = std::move(ownAfterModel);
                ownAfterModel.clear();
                unreadAfterModel = goesOn;
            }
            if (!own && !text.empty()) rec.modelTextSeen = true;
            lastAssistantText = std::move(text);
            lastToolCalls = std::move(calls);
            lastAssistantStop = msg["stop_reason"].asString();
            const TokenUsage u = usageFromSnake(msg["usage"]);
            if (u.reported && !own) rec.modelUsageSeen = true;
            if (u.reported) {
                assistantSum.inputTokens += u.inputTokens;
                assistantSum.outputTokens += u.outputTokens;
                assistantSum.cacheCreationInputTokens += u.cacheCreationInputTokens;
                assistantSum.cacheReadInputTokens += u.cacheReadInputTokens;
                assistantSum.reported = true;
            }
        } else if (type == "user") {
            if (ev["isSynthetic"].asBool(false) && ev["refusal_retry"].asBool(false)) ++rec.refusalRetries;  // MG-4119
        } else if (type == "system" && subtype == "model_refusal_no_fallback") {  // MG-4119: Claude's safety check, last try
            if (rec.safetyCategory.empty()) rec.safetyCategory = ev["api_refusal_category"].asString();
        } else if (type == "result") {
            if (!rec.sawResult) {
                rec.sawResult = true;
                result = ev;
            } else {
                ++rec.extraResults;
            }
        } else {
            ++rec.unknownEvents;
        }
        if (nl == stream.size()) break;
    }
    if (rec.sawInit && rec.sessionId.empty() && rec.sawResult) rec.sessionId = result["session_id"].asString();
    resp.requestId = rec.sessionId;
    resp.model = rec.initModel.empty() ? (rec.servedModels.empty() ? std::string{} : rec.servedModels.front()) : rec.initModel;

    // Result facts (recorded even when a rule below refuses the cell).
    if (rec.sawResult) {
        if (result["api_error_status"].isNumber()) errorStatusSeen = true;  // MG-4369
        if (result["is_error"].asBool() && result["stop_reason"].asString() == "refusal") {  // MG-4119
            rec.safetyStop = true;
            if (rec.safetyCategory.empty()) rec.safetyCategory = "unknown";
            rec.safetyStopReason = "refusal";
            rec.safetyTerminalReason = result["terminal_reason"].asString();
        }
        if (result["safety_stops"].isNumber()) rec.safetyStops = result["safety_stops"].asInt();
        rec.resultSubtype = result["subtype"].asString();
        rec.isError = result["is_error"].asBool();
        rec.numTurns = static_cast<int>(result["num_turns"].asInt());
        if (result["permission_denials"].isArray()) rec.permissionDenials = static_cast<int>(result["permission_denials"].size());
        if (result["total_cost_usd"].isNumber()) rec.costEstimateUsd = result["total_cost_usd"].asDouble();
        if (rec.sessionId.empty()) rec.sessionId = result["session_id"].asString();
        resp.requestId = rec.sessionId;
    }
    // Usage preference (FR-009): modelUsage of the pinned model, else result.usage, else the assistant sum.
    const std::string pinned = expect.model.empty() ? rec.initModel : expect.model;
    bool usageSet = false;
    if (rec.sawResult && result["modelUsage"].isObject()) {
        for (const auto& [k, v] : result["modelUsage"].asObject()) {
            if (k == pinned) {
                resp.usage = usageFromCamel(v);
                usageSet = resp.usage.reported;
            } else if (!contains(rec.auxModels, k)) {
                rec.auxModels.push_back(k);
            }
        }
    }
    if (!usageSet && rec.sawResult && result["usage"].isObject()) {
        resp.usage = usageFromSnake(result["usage"]);
        usageSet = resp.usage.reported;
    }
    if (!usageSet && assistantSum.reported) resp.usage = assistantSum;

    // Precedence (FR-013).
    auto voidCell = [&](const char* rule, const std::string& what) {
        rec.voidRule = rule;
        return fail(FailureKind::PolicyRefused, "cli.isolation_void", std::string("the cell is void (rule ") + rule + "): " + what);
    };
    if (!rec.sawInit || assistantBeforeInit) {
        if (rec.lines == 0) {
            rec.errorKey = cliErrorKey("the cli wrote nothing");  // MG-5006 FR-011
            return fail(FailureKind::MalformedResponse, "cli.uncertain", "the CLI wrote nothing; the outcome is unknown");
        }
        return voidCell("no_init", malformedLine > 0 ? "the line that names the session and its login could not be read"
                                                     : "no init event before the first assistant message");
    }
    for (const auto& t : rec.initTools)
        if (!contains(expect.allowedTools, t)) return voidCell("tools", "the session offered a tool outside the cell's tool set");
    if (!rec.plugins.empty()) return voidCell("plugins", "the session loaded a plugin");
    for (const auto& s : rec.mcpServers)
        if (!contains(expect.allowedMcpServers, s)) return voidCell("mcp_servers", "the session connected an MCP server that was not allowed");
    if (rec.hookEvents > 0) return voidCell("hook_event", "a hook ran during the session");
    if (rec.authSource != "none")
        return fail(FailureKind::PolicyRefused, "cli.api_key_source", "the CLI authenticated with an API key source, not the subscription");
    if (!expect.model.empty() && ((!rec.initModel.empty() && rec.initModel != expect.model) || !modelSwapSeen.empty()))
        return fail(FailureKind::PolicyRefused, "cli.model_swap", "the CLI served a model other than the pinned one");
    if (expect.model.empty() && !expect.modelAlias.empty()) {  // MG-3909: an alias arm
        const std::string family = "claude-" + expect.modelAlias + "-";
        if (!rec.initModel.empty() && rec.initModel.rfind(family, 0) != 0)
            return fail(FailureKind::PolicyRefused, "cli.model_swap",
                        "the CLI resolved the alias " + expect.modelAlias + " to " + rec.initModel + ", outside its family");
        const std::string first = rec.initModel.empty() ? (rec.servedModels.empty() ? std::string() : rec.servedModels.front()) : rec.initModel;
        for (const auto& m : rec.servedModels)
            if (m != first || m.rfind(family, 0) != 0)
                return fail(FailureKind::PolicyRefused, "cli.model_swap", "the CLI served more than one model in one cell");
    }

    // MG-4745: the usage limit that Claude Code's words or a rejected rate-limit event of `part` name.
    auto limitIn = [&](const std::string& words, std::string_view part, bool resultLine) {
        CliLimit found = cliLimitFromText(words, pinned);
        const std::string t = lower(words);
        if (has(t, "output token maximum") || has(t, "context limit reached")) return found;  // a limit of one request: the event is another matter
        const auto event = readingFromStream(part);
        // Without a result line a rejected window with extra usage proves nothing: the request may have gone on and be charged.
        if (event && event->rejected && (resultLine || !event->usingOverage)) return cliLimitFromEvent(event->rejectedType, event->rejectedResetsAt, found);
        if (!found.kind.empty() && found.resetsAt == 0)  // an earlier event may still give the reset time of the same limit
            if (const auto any = readingFromStream(stream); any && any->rejected)
                if (const CliLimit e = cliLimitFromEvent(any->rejectedType, any->rejectedResetsAt, found); e.kind == found.kind) return e;
        return found;
    };
    if (!rec.sawResult) {
        // A line that can't be read may hold an answer that followed the sign: then nothing is certain.
        if (!unreadAfterModel) rec.limit = limitIn(ownAfterModel, stream.substr(afterModel), false);
        if (!rec.limit.kind.empty()) {
            resp.ok = false;
            resp.failure = cliLimitFailure(rec.limit);
            return rec;
        }
        if (const CliLimit before = limitIn(ownBeforeModel, stream.substr(0, afterModel), true); !before.kind.empty())
            rec.limitBefore = "; " + cliLimitName(before) + " was named before the last answer";
        rec.errorKey = cliErrorKey("the cli output ended without a result event");  // MG-5006 FR-011
        return fail(FailureKind::MalformedResponse, "cli.uncertain",
                    "the CLI output ended without a result event; the outcome is unknown" + rec.limitBefore);
    }

    const std::string resultText = result["result"].asString();
    if (rec.resultSubtype == "error_max_turns")
        return fail(FailureKind::LimitExceeded, "cli.max_turns", "the CLI stopped at its turn limit");
    if (rec.resultSubtype == "error_max_budget_usd")
        return fail(FailureKind::LimitExceeded, "cli.max_budget", "the CLI stopped at a dollar budget");
    if (rec.isError || rec.resultSubtype.rfind("error", 0) == 0) {
        // MG-4047: only Claude Code's own words name a limit. A result that repeats the model's text is an answer.
        const bool resultWords = !resultText.empty() && resultText != modelText;
        const std::string& words = resultWords ? resultText : ownText;
        // MG-4745: a sign that an answer of the model follows is no refusal of this request.
        rec.limit = limitIn(resultWords ? resultText : ownAfterModel, stream.substr(afterModel), true);
        if (!rec.limit.kind.empty()) {
            resp.ok = false;
            resp.failure = cliLimitFailure(rec.limit);
            return rec;
        }
        if (rec.safetyStop) {  // MG-4119: after the limits, before every rule that leads to a rerun
            fail(FailureKind::Refusal, "cli.safety_stop", kCliSafetyStopWords);
            resp.failure.retryable = false;
            return rec;
        }
        if (rec.resultSubtype == "error_during_execution") {
            std::string said = "execution_error " + words;  // MG-5006 FR-011: the same error twice in a row stops a batch
            if (result["errors"].isArray())
                for (const auto& e : result["errors"].asArray()) said += " " + e.asString();
            rec.errorKey = cliErrorKey(said);
            return fail(FailureKind::ServerError, "cli.execution_error", "the CLI reported an error during execution");
        }
        if (cliServerThrottle(words)) {
            fail(FailureKind::RateLimited, "cli.rate_limited", "the server is limiting requests for now; the login's own limit was not reached");
            resp.failure.retryable = false;  // nothing is sent again by itself
            return rec;
        }
        if (cliLoginEnded(words)) return fail(FailureKind::Authentication, "cli.login", "the login of Claude Code has ended or is refused");
        if (cliOverloaded(words)) {
            fail(FailureKind::Overloaded, "cli.overload", "the servers have no room for this request now");
            resp.failure.retryable = false;
            return rec;
        }
        // MG-4369 FR-009 (A): Claude Code's error mark without any HTTP status: no answer of the server came, the connection
        // broke. Decided by structure only; the words are never read here. Whether the request was processed is unknown,
        // so nothing marks it for a repeat.
        if (ownErrorMark && !errorStatusSeen) {
            rec.network = CliNetworkFault{rec.modelTextSeen ? "text" : rec.modelUsageSeen ? "usage" : "nothing", "error_mark"};
            fail(FailureKind::Network, "cli.network", cliNetworkWords(*rec.network));
            resp.failure.retryable = false;
            return rec;
        }
        rec.errorKey = cliErrorKey(words);
        // MG-4369 (research ruling 262): an error class we do not know, without an HTTP status, is neither a network fault
        // nor a server error by a guess: the outcome is unknown, and nothing marks it for a repeat.
        if (!rec.otherErrorClass.empty() && !errorStatusSeen) {
            rec.unknownErrorClass = rec.otherErrorClass;
            fail(FailureKind::MalformedResponse, "cli.uncertain",
                 "the CLI ended with an error of a kind not known here ('" + rec.otherErrorClass + "'); the outcome is unknown");
            resp.failure.retryable = false;
            return rec;
        }
        return fail(FailureKind::ServerError, "cli.error_result", "the CLI reported an error result");
    }

    resp.ok = true;
    resp.failure = ProviderFailure{};
    resp.text = rec.resultSubtype == "success" && result.contains("result") ? resultText : lastAssistantText;
    resp.toolCalls = lastToolCalls;
    std::string stop = result["stop_reason"].asString();
    if (stop.empty()) stop = lastAssistantStop;
    // MG-4619 FR-001: no stop reported stays "" (StopReason::None), marked as not reported; it is never taken for end_turn.
    if (stop.empty()) rec.stopReasonInferred = true;
    resp.stopReasonRaw = stop;
    resp.stopReason = parseStopReason(stop);
    // MG-4619 FR-002: no text and no tool call is an empty reply, unless the reply was cut at a limit (FR-003: the caller decides).
    const bool cut = resp.stopReason == StopReason::MaxTokens || resp.stopReason == StopReason::ContextWindowExceeded;
    if (!cut && resp.toolCalls.empty() && resp.text.find_first_not_of(" \t\r\n") == std::string::npos) {
        const TokenUsage kept = resp.usage;
        fail(FailureKind::MalformedResponse, "cli.empty_reply", "the CLI result held no text");
        resp.failure.retryable = false;
        resp.usage = kept;
    }
    return rec;
}

CliStreamRecord parseCliStream(std::string_view stream, const CliExpectations& expect, bool mock) {
    int malformedLine = 0;
    const bool tooLarge = stream.size() > kCliMaxStreamBytes;
    CliStreamRecord rec = judgeReadableLines(tooLarge ? stream.substr(0, stream.rfind('\n', kCliMaxStreamBytes - 1) + 1) : stream, expect, mock, tooLarge, malformedLine);
    if (malformedLine == 0 && !tooLarge) return rec;
    const std::string where = tooLarge ? std::string("is larger than 64 MiB") : "line " + std::to_string(malformedLine) + " is not a JSON object";
    StructuredResponse& resp = rec.response;
    // MG-5006: a stray line never hides an API key, an open session, another model, a limit or an ended login that the other
    // lines show. Over every milder ending the unreadable line wins, as before.
    const std::string code = resp.failure.code;
    const bool milder = resp.ok || (code == "cli.uncertain" && rec.unknownErrorClass.empty()) || code == "cli.error_result" ||
                        code == "cli.execution_error" || code == "cli.max_turns" || code == "cli.empty_reply";
    if (!milder) {
        resp.failure.message += "; also, the CLI output " + where;
        return rec;
    }
    resp.ok = false;
    resp.text.clear();
    resp.toolCalls.clear();
    resp.stopReasonRaw.clear();
    resp.stopReason = StructuredResponse{}.stopReason;
    rec.stopReasonInferred = false;
    // MG-5006: the same key whatever the line's number, so that the second such song in a row stops a batch.
    rec.errorKey = cliErrorKey(tooLarge ? "the cli output is too large" : "the cli output has a line that is not a json object");
    resp.failure = makeFailure(FailureKind::MalformedResponse, "cli.malformed", "the CLI output " + where);
    return rec;
}

namespace {
Json streamFactsJson(const CliStreamRecord& rec) {
    auto arr = [](const std::vector<std::string>& v) {
        JsonArray a;
        for (const auto& s : v) a.push_back(Json(s));
        return Json(std::move(a));
    };
    const TokenUsage& u = rec.response.usage;
    return Json(JsonObject{
        {"schema", "mg.claude_cli.stream_record/1"},
        {"backend", "cli"},
        {"mock", rec.mock},
        {"ok", rec.response.ok},
        {"failure_code", rec.response.failure.code},
        {"failure_kind", failureKindName(rec.response.failure.kind)},
        {"void_rule", rec.voidRule},
        {"session_id", rec.sessionId},
        {"cli_version", rec.cliVersion},
        {"init_model", rec.initModel},
        {"served_models", arr(rec.servedModels)},
        {"aux_models", arr(rec.auxModels)},
        {"auth_source", rec.authSource},
        {"init_tools", arr(rec.initTools)},
        {"mcp_servers", arr(rec.mcpServers)},
        {"plugins", arr(rec.plugins)},
        {"hook_events", rec.hookEvents},
        {"unknown_events", rec.unknownEvents},
        {"extra_results", rec.extraResults},
        {"lines", rec.lines},
        {"num_turns", rec.numTurns},
        {"permission_denials", rec.permissionDenials},
        {"result_subtype", rec.resultSubtype},
        {"stop_reason", rec.response.stopReasonRaw},
        {"stop_reason_inferred", rec.stopReasonInferred},
        {"usage", Json(JsonObject{{"input_tokens", u.inputTokens},
                                  {"output_tokens", u.outputTokens},
                                  {"cache_read_input_tokens", u.cacheReadInputTokens},
                                  {"cache_creation_input_tokens", u.cacheCreationInputTokens},
                                  {"reported", u.reported}})},
        {"cost_estimate_usd", rec.costEstimateUsd ? Json(*rec.costEstimateUsd) : Json()},
        {"cost_basis", "estimate_subscription"},
    });
}
}  // namespace

Json cliSafetyStopJson(const CliStreamRecord& rec) {
    return Json(JsonObject{{"stopped", Json(rec.safetyStop)},
                           {"category", Json(rec.safetyCategory.empty() ? std::string(rec.safetyStop ? "unknown" : "") : rec.safetyCategory)},
                           {"stop_reason", Json(rec.safetyStopReason)},
                           {"terminal_reason", Json(rec.safetyTerminalReason)},
                           {"safety_stops", rec.safetyStops ? Json(*rec.safetyStops) : Json()},
                           {"retries", Json(static_cast<std::int64_t>(rec.refusalRetries))}});
}

Json streamRecordJson(const CliStreamRecord& rec) {
    Json j = streamFactsJson(rec);
    if (!rec.errorKey.empty()) j["error_key"] = Json(rec.errorKey);
    if (!rec.unknownErrorClass.empty()) j["unknown_error_class"] = Json(rec.unknownErrorClass);  // MG-5006
    if (!rec.limit.kind.empty()) j["limit"] = cliLimitJson(rec.limit);  // MG-4047: only then, other records keep their bytes
    if (rec.refusalRetries > 0) j["refusal_retries"] = Json(static_cast<std::int64_t>(rec.refusalRetries));  // MG-4119
    if (rec.safetyStop || rec.refusalRetries > 0) j["safety_stop"] = cliSafetyStopJson(rec);
    JsonObject repeats{{"count", Json(static_cast<std::int64_t>(rec.repeatLines.size()))}};  // MG-4369: measured, so always
    repeats["lines"] = cliRepeatsJson(rec.repeatLines, {})["lines"];
    j["repeats"] = Json(std::move(repeats));
    if (rec.network) j["network"] = cliNetworkJson(*rec.network);
    return j;
}

Json cliRepeatsJson(const std::vector<CliRepeatLine>& lines, const std::vector<std::string>& notPassed) {
    JsonArray ls;
    for (const auto& l : lines)
        ls.push_back(Json(JsonObject{{"attempt", Json(l.attempt)}, {"error", Json(l.error)}, {"status", l.status ? Json(*l.status) : Json()}}));
    JsonArray np;
    for (const auto& n : notPassed) np.push_back(Json(n));
    return Json(JsonObject{{"limit_requested", Json(std::int64_t(0))},
                           {"limit_confirmed", Json(false)},
                           {"count", Json(static_cast<std::int64_t>(lines.size()))},
                           {"lines", Json(std::move(ls))},
                           {"not_passed", Json(std::move(np))}});
}

Json cliRepeatsPlanJson() {
    return Json(JsonObject{{"limit_requested", Json(std::int64_t(0))}, {"limit_confirmed", Json(false)}});
}

std::vector<CliRepeatLine> cliRepeatLinesFromJson(const Json& repeats) {
    std::vector<CliRepeatLine> out;
    if (!repeats.isObject() || !repeats["lines"].isArray()) return out;
    for (const auto& l : repeats["lines"].asArray()) {
        CliRepeatLine r;
        r.attempt = l["attempt"].asInt();
        r.error = l["error"].asString();
        if (l["status"].isNumber()) r.status = l["status"].asInt();
        out.push_back(std::move(r));
    }
    return out;
}

std::string cliRepeatsSentence(const std::vector<CliRepeatLine>& lines) {
    if (lines.empty()) return {};
    std::string what;
    for (const auto& l : lines) {
        if (!what.empty()) what += ", ";
        what += l.error.empty() ? std::string("unknown") : l.error;
        if (l.status) what += " " + std::to_string(*l.status);
    }
    const std::size_t n = lines.size();
    return "Claude Code repeated the request " + std::to_string(n) + (n == 1 ? " time" : " times") +
           " by itself although no repeat was asked for (" + what + "); each repeat can use allowance.";
}

bool cliMarkNoResultBreak(CliStreamRecord& rec, int exitCode, bool endedByItself) {
    if (!endedByItself || exitCode == 0 || !rec.sawInit || rec.sawResult || rec.response.ok) return false;
    if (rec.response.failure.code != "cli.uncertain") return false;  // only the "ended without a result" outcome
    if (!rec.otherErrorClass.empty()) return false;  // research ruling 262: an error class not known here stays uncertain
    rec.errorKey.clear();
    rec.network = CliNetworkFault{rec.modelTextSeen ? "text" : rec.modelUsageSeen ? "usage" : "nothing", "no_result"};
    rec.response.failure = makeFailure(FailureKind::Network, "cli.network", cliNetworkWords(*rec.network) + rec.limitBefore);
    rec.response.failure.retryable = false;
    return true;
}

std::string cliNetworkWords(const CliNetworkFault& n) {
    const std::string back = n.cameBack == "text"    ? "part of the reply had come back"
                             : n.cameBack == "usage" ? "only usage figures had come back, no text"
                                                     : "nothing had come back";
    return "the connection to Claude broke during the send (" + back +
           "); whether the request was processed is not known, so it is not sent again by itself";
}

Json cliNetworkJson(const CliNetworkFault& n) {
    return Json(JsonObject{{"came_back", Json(n.cameBack)}, {"shape", Json(n.shape)}, {"processed", Json(std::string("unknown"))}});
}

}  // namespace mg::ai
