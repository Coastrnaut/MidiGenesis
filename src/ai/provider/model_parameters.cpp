// MG-588 automatic provider parameters: pure derivation (see the header). No Qt, no network, no I/O.
#include "midigenesis/ai/model_parameters.h"

#include <algorithm>
#include <cstdio>

namespace mg::ai {

namespace {

const char* const kEffortOrder[] = {"low", "medium", "high", "xhigh", "max"};

bool isEffortLevel(std::string_view e) {
    return std::any_of(std::begin(kEffortOrder), std::end(kEffortOrder), [&](const char* l) { return e == l; });
}

bool capSupported(const Json& caps, std::string_view key) {
    const Json& c = caps[key];
    return c.isObject() && c["supported"].asBool(false);
}

std::string withThousands(std::int64_t v) {
    std::string s = std::to_string(v), out;
    int n = 0;
    for (auto it = s.rbegin(); it != s.rend(); ++it) {
        if (n && n % 3 == 0) out.insert(out.begin(), ',');
        out.insert(out.begin(), *it);
        ++n;
    }
    return out;
}

}  // namespace

std::string parameterSourceName(ParameterSource s) {
    switch (s) {
        case ParameterSource::ModelsApi: return "models_api";
        case ParameterSource::LocalServer: return "local_server";
        case ParameterSource::CapabilityTable: return "capability_table";
        case ParameterSource::Default: return "default";
        case ParameterSource::Override: return "override";
    }
    return "default";
}

std::string parameterSourceLabel(ParameterSource s) {
    switch (s) {
        case ParameterSource::ModelsApi: return "from the Claude model list";
        case ParameterSource::LocalServer: return "reported by the local server";
        case ParameterSource::CapabilityTable: return "from the documented model table";
        case ParameterSource::Default: return "MidiGenesis default";
        case ParameterSource::Override: return "your setting";
    }
    return "MidiGenesis default";
}

ModelMetadata metadataFromListedModel(const ListedClaudeModel& m) {
    ModelMetadata md;
    md.kind = ProviderKind::Claude;
    md.modelId = m.id;
    md.displayName = m.displayName;
    md.contextTokens = m.maxInputTokens;
    md.maxOutputTokens = m.maxTokens;
    const Json& caps = m.capabilities;
    if (caps.isObject()) {
        if (caps.contains("structured_outputs")) md.structuredOutput = capSupported(caps, "structured_outputs");
        const Json& effort = caps["effort"];
        if (effort.isObject()) {
            md.effortKnown = true;
            md.effortSupported = effort["supported"].asBool(false);
            if (md.effortSupported)
                for (const char* l : kEffortOrder)
                    if (capSupported(effort, l)) md.effortLevels.emplace_back(l);
        }
    }
    // Every current Claude model supports client tool use (S1032); the model list has no separate flag for it.
    md.toolUse = true;
    md.retiresOn = utcDateOf(m.retiresEpoch);  // MG-1362: empty when not stated or unreadable
    if (m.lifecycle == "deprecated" || m.lifecycle == "retired") md.lifecycle = m.lifecycle;
    return md;
}

std::string utcDateOf(std::int64_t epochSeconds) {
    if (epochSeconds <= 0) return std::string();
    // Days to civil date (proleptic Gregorian, UTC).
    std::int64_t z = epochSeconds / 86400 + 719468;
    const std::int64_t era = z / 146097;
    const std::int64_t doe = z - era * 146097;
    const std::int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const std::int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const std::int64_t mp = (5 * doy + 2) / 153;
    const std::int64_t d = doy - (153 * mp + 2) / 5 + 1;
    const std::int64_t m = mp < 10 ? mp + 3 : mp - 9;
    const std::int64_t y = yoe + era * 400 + (m <= 2 ? 1 : 0);
    char buf[64];  // room for any int64 year, so GCC sees no truncation (format-truncation)
    std::snprintf(buf, sizeof buf, "%04lld-%02lld-%02lld", static_cast<long long>(y), static_cast<long long>(m), static_cast<long long>(d));
    return buf;
}

ModelMetadata metadataFromLocalModel(std::string_view modelId, std::int64_t contextTokens, std::optional<bool> toolUse,
                                     std::optional<bool> structuredOutput, std::optional<bool> reasoning) {
    ModelMetadata md;
    md.kind = ProviderKind::LocalCompatible;
    md.modelId = std::string(modelId);
    md.contextTokens = std::max<std::int64_t>(0, contextTokens);
    md.toolUse = toolUse;
    md.structuredOutput = structuredOutput;
    md.reasoning = reasoning;
    md.effortKnown = true;  // OpenAI-compatible local servers take no Claude effort parameter
    md.effortSupported = false;
    return md;
}

const std::vector<CapabilityTableRow>& claudeCapabilityTable() {
    // Context window and max output (synchronous Messages API) per family, Claude models overview (S1032); effort and
    // xhigh availability, effort documentation (S1033). Read 2026-12-01. Longest family wins.
    static const std::vector<CapabilityTableRow> t = {
        {"Claude Fable 5", 1'000'000, 128'000, true, true},     {"Claude Mythos 5", 1'000'000, 128'000, true, true},
        {"Claude Opus 5", 1'000'000, 128'000, true, true},      {"Claude Sonnet 5", 1'000'000, 128'000, true, true},
        {"Claude Haiku 5", 1'000'000, 128'000, true, true},     {"Claude Opus 4.8", 1'000'000, 128'000, true, true},
        {"Claude Opus 4.7", 1'000'000, 128'000, true, true},    {"Claude Opus 4.6", 1'000'000, 128'000, true, false},
        {"Claude Sonnet 4.6", 1'000'000, 128'000, true, false}, {"Claude Opus 4.5", 200'000, 64'000, true, false},
        {"Claude Sonnet 4.5", 200'000, 64'000, false, false},   {"Claude Haiku 4.5", 200'000, 64'000, false, false},
        {"Claude Opus 4.1", 200'000, 32'000, false, false},     {"Claude Opus 4", 200'000, 32'000, false, false},
        {"Claude Sonnet 4", 200'000, 64'000, false, false},
    };
    return t;
}

const CapabilityTableRow* findCapabilityRow(std::string_view name) {
    const CapabilityTableRow* best = nullptr;
    std::size_t bestLen = 0;
    for (const auto& r : claudeCapabilityTable()) {
        const std::string_view p(r.family);
        if (name.size() < p.size() || name.substr(0, p.size()) != p) continue;
        if (name.size() > p.size() && name[p.size()] >= '0' && name[p.size()] <= '9') continue;  // "4" must not match "45"
        if (p.size() > bestLen) {
            best = &r;
            bestLen = p.size();
        }
    }
    return best;
}

bool ParameterOverrides::empty() const {
    return !contextTokens && !requestOutputTokens && !effort && !structuredOutput && !toolUse && !timeoutSeconds && !maxRequestsPerSession &&
           !sessionTokenBudget;
}

Json overridesToJson(const ParameterOverrides& o) {
    Json j = Json::object();
    j["version"] = 1;
    if (o.contextTokens) j["context_tokens"] = *o.contextTokens;
    if (o.requestOutputTokens) j["request_output_tokens"] = *o.requestOutputTokens;
    if (o.effort) j["effort"] = *o.effort;
    if (o.structuredOutput) j["structured_output"] = *o.structuredOutput;
    if (o.toolUse) j["tool_use"] = *o.toolUse;
    if (o.timeoutSeconds) j["timeout_seconds"] = *o.timeoutSeconds;
    if (o.maxRequestsPerSession) j["max_requests_per_session"] = *o.maxRequestsPerSession;
    if (o.sessionTokenBudget) j["session_token_budget"] = *o.sessionTokenBudget;
    return j;
}

Result<ParameterOverrides> overridesFromJson(const Json& j) {
    auto bad = [](const std::string& k) { return Result<ParameterOverrides>::fail("params.json", "override '" + k + "' has the wrong type"); };
    if (!j.isObject()) return Result<ParameterOverrides>::fail("params.json", "overrides must be an object");
    ParameterOverrides o;
    for (const char* k : {"context_tokens", "request_output_tokens", "timeout_seconds", "max_requests_per_session", "session_token_budget"}) {
        if (!j.contains(k)) continue;
        if (!j[k].isInt()) return bad(k);
    }
    for (const char* k : {"structured_output", "tool_use"})
        if (j.contains(k) && !j[k].isBool()) return bad(k);
    if (j.contains("effort") && !j["effort"].isString()) return bad("effort");
    if (j.contains("context_tokens")) o.contextTokens = j["context_tokens"].asInt();
    if (j.contains("request_output_tokens")) o.requestOutputTokens = static_cast<int>(std::clamp<std::int64_t>(j["request_output_tokens"].asInt(), -1, 1'000'000'000));
    if (j.contains("effort")) o.effort = j["effort"].asString();
    if (j.contains("structured_output")) o.structuredOutput = j["structured_output"].asBool();
    if (j.contains("tool_use")) o.toolUse = j["tool_use"].asBool();
    if (j.contains("timeout_seconds")) o.timeoutSeconds = static_cast<int>(std::clamp<std::int64_t>(j["timeout_seconds"].asInt(), -1, 1'000'000));
    if (j.contains("max_requests_per_session"))
        o.maxRequestsPerSession = static_cast<int>(std::clamp<std::int64_t>(j["max_requests_per_session"].asInt(), -1, 1'000'000));
    if (j.contains("session_token_budget")) o.sessionTokenBudget = j["session_token_budget"].asInt();
    return o;
}

Result<DerivedParameters> deriveParameters(const ModelMetadata& m, const ParameterOverrides& o) {
    DerivedParameters p;
    p.modelId = m.modelId;
    p.kind = m.kind;
    const bool claude = m.kind == ProviderKind::Claude;
    const ParameterSource reported = claude ? ParameterSource::ModelsApi : ParameterSource::LocalServer;
    const CapabilityTableRow* row = claude ? findCapabilityRow(m.displayName) : nullptr;
    const std::string rowNote = row ? std::string(kCapabilityTableCitation) + ", family " + row->family : std::string();

    // Context window.
    if (m.contextTokens > 0) p.contextTokens = {m.contextTokens, reported, {}};
    else if (row) p.contextTokens = {row->contextTokens, ParameterSource::CapabilityTable, rowNote};
    else if (claude) p.contextTokens = {kFallbackContextTokens, ParameterSource::Default, "unknown model family: the smallest current Claude window"};
    else p.contextTokens = {0, ParameterSource::Default, "unknown: no context check before sending"};

    // Model output ceiling.
    if (m.maxOutputTokens > 0) p.modelMaxOutputTokens = {m.maxOutputTokens, reported, {}};
    else if (row) p.modelMaxOutputTokens = {row->maxOutputTokens, ParameterSource::CapabilityTable, rowNote};
    else if (claude) p.modelMaxOutputTokens = {kFallbackMaxOutputTokens, ParameterSource::Default, "unknown model family: a conservative ceiling"};
    else if (p.contextTokens.value > 0)
        p.modelMaxOutputTokens = {p.contextTokens.value, reported, "a local server has no separate output ceiling: the loaded context length"};
    else p.modelMaxOutputTokens = {kLocalMaxRequestOutputTokens, ParameterSource::Default, "unknown"};

    // Per-request output cap, never above the model ceiling and leaving room for input in the context.
    if (claude) {
        // Claude: a modest 8192 (the model's own max_tokens is far higher; raise it in Advanced). MG-375 measured cut-off
        // answers at 4096, so the planning and contextual requests use this derived limit.
        std::int64_t cap = std::min<std::int64_t>(kClaudeDefaultRequestOutputTokens, p.modelMaxOutputTokens.value);
        if (p.contextTokens.value > 0) cap = std::min<std::int64_t>(cap, std::max<std::int64_t>(1, p.contextTokens.value / 4));
        cap = std::clamp<std::int64_t>(cap, 1, kMaxRequestOutputTokens);
        p.requestOutputTokens = {static_cast<int>(cap), ParameterSource::Default, "modest cap; raise it in Advanced if replies are cut off"};
    } else {
        // Local (owner follow-up 2026-12-02): from the loaded context; a reasoning model spends most of its output on
        // reasoning, so it gets twice the share. A quarter of the context (at least 1024 tokens) stays for the input.
        const bool reasons = m.reasoning.value_or(false);
        const std::int64_t ctx = p.contextTokens.value;
        std::int64_t cap = reasons ? kLocalReasoningRequestOutputTokens : kLocalDefaultRequestOutputTokens;
        std::string note = reasons ? "reasoning model, context unknown: raise it in Advanced if replies are cut off"
                                   : "context unknown: raise it in Advanced if replies are cut off";
        if (ctx > 0) {
            const std::int64_t share = reasons ? ctx / 2 : ctx / 4;
            cap = std::min<std::int64_t>(std::max<std::int64_t>(share, reasons ? kLocalReasoningRequestOutputTokens : kLocalDefaultRequestOutputTokens),
                                         kLocalMaxRequestOutputTokens);
            const std::int64_t room = ctx - std::max<std::int64_t>(kLocalMinInputReserveTokens, ctx / 4);
            cap = room >= 1 ? std::min(cap, room) : ctx / 2;
            note = std::string(reasons ? "reasoning model: half" : "a quarter") + " of the loaded context (at least " +
                   withThousands(reasons ? kLocalReasoningRequestOutputTokens : kLocalDefaultRequestOutputTokens) + ", at most " +
                   withThousands(kLocalMaxRequestOutputTokens) + "), leaving room for the input";
        }
        cap = std::clamp<std::int64_t>(cap, 1, kMaxRequestOutputTokens);
        p.requestOutputTokens = {static_cast<int>(cap), ParameterSource::Default, note};
    }

    // Effort.
    std::vector<std::string> levels;
    bool effortOk = false;
    ParameterSource effortSource = ParameterSource::Default;
    if (m.effortKnown) {
        effortOk = m.effortSupported;
        levels = m.effortLevels;
        if (effortOk && levels.empty()) levels = {"low", "medium", "high", "max"};  // the levels every effort model has (S1033)
        effortSource = reported;
    } else if (row) {
        effortOk = row->effort;
        if (effortOk) levels = row->xhighEffort ? std::vector<std::string>{"low", "medium", "high", "xhigh", "max"}
                                                : std::vector<std::string>{"low", "medium", "high", "max"};
        effortSource = ParameterSource::CapabilityTable;
    }
    if (effortOk && std::find(levels.begin(), levels.end(), kDefaultEffort) != levels.end())
        p.effort = {kDefaultEffort, effortSource, "medium: balanced cost and quality (the default of the newest Opus)"};
    else
        p.effort = {"", effortSource, effortOk ? "the model's own default" : "this model takes no effort setting"};
    p.effortLevels.push_back("");
    for (const auto& l : levels) p.effortLevels.push_back(l);

    // Structured output and tool use.
    if (m.structuredOutput) p.structuredOutput = {*m.structuredOutput, reported, {}};
    else p.structuredOutput = {true, ParameterSource::Default, claude ? "current Claude models support structured output" : "assumed; turn off if the server rejects schemas"};
    if (m.toolUse) p.toolUse = {*m.toolUse, claude ? ParameterSource::CapabilityTable : reported, claude ? std::string("all current Claude models support tool use (") + kCapabilityTableCitation + ")" : std::string()};
    else p.toolUse = {true, ParameterSource::Default, claude ? "" : "assumed; turn off if the server rejects tools"};

    // Budget defaults.
    if (claude) {
        p.timeoutSeconds = {kClaudeDefaultTimeoutSeconds, ParameterSource::Default, "per request"};
    } else {
        const int t = std::clamp(kLocalTimeoutBaseSeconds + p.requestOutputTokens.value / kLocalTimeoutTokensPerSecond, kLocalDefaultTimeoutSeconds,
                                 kLocalMaxDerivedTimeoutSeconds);
        p.timeoutSeconds = {t, ParameterSource::Default, "60 s plus the output limit at 40 tokens per second (300 to 900 s)"};
    }
    p.maxRequestsPerSession = {claude ? kClaudeDefaultMaxRequestsPerSession : 0, ParameterSource::Default,
                               claude ? "billed provider: a modest cap; counts this window and the open song since its count began" : "local: no limit"};
    p.sessionTokenBudget = {claude ? kClaudeDefaultSessionTokenBudget : 0, ParameterSource::Default,
                            claude ? "input plus output tokens; counts this window and the open song since its count began" : "local: no limit"};

    // Overrides (validated; an override always wins and is labelled as such).
    auto fail = [](const char* code, const std::string& msg) { return Result<DerivedParameters>::fail(code, msg); };
    if (o.contextTokens) {
        if (*o.contextTokens < 0 || *o.contextTokens > 16'000'000) return fail("params.context", "the context window must be 0 (unknown) to 16,000,000 tokens");
        p.contextTokens = {*o.contextTokens, ParameterSource::Override, {}};
    }
    if (o.requestOutputTokens) {
        if (*o.requestOutputTokens < 1 || *o.requestOutputTokens > kMaxRequestOutputTokens)
            return fail("params.output", "the output limit per request must be 1 to " + withThousands(kMaxRequestOutputTokens) + " tokens");
        if (p.modelMaxOutputTokens.value > 0 && *o.requestOutputTokens > p.modelMaxOutputTokens.value)
            return fail("params.output", "the output limit per request exceeds the model's maximum of " + withThousands(p.modelMaxOutputTokens.value));
        p.requestOutputTokens = {*o.requestOutputTokens, ParameterSource::Override, {}};
    }
    if (p.contextTokens.value > 0 && p.requestOutputTokens.value >= p.contextTokens.value)
        return fail("params.output", "the output limit per request must leave room for input within the context window");
    if (o.effort) {
        if (!o.effort->empty() && !isEffortLevel(*o.effort)) return fail("params.effort", "effort must be low, medium, high, xhigh, max or empty");
        if (!o.effort->empty() && std::find(p.effortLevels.begin(), p.effortLevels.end(), *o.effort) == p.effortLevels.end())
            return fail("params.effort", "this model does not support effort '" + *o.effort + "'");
        p.effort = {*o.effort, ParameterSource::Override, o.effort->empty() ? "the model's own default" : ""};
    }
    if (o.structuredOutput) p.structuredOutput = {*o.structuredOutput, ParameterSource::Override, {}};
    if (o.toolUse) p.toolUse = {*o.toolUse, ParameterSource::Override, {}};
    if (o.timeoutSeconds) {
        const int maxT = claude ? 600 : 900;
        if (*o.timeoutSeconds < 1 || *o.timeoutSeconds > maxT) return fail("params.timeout", "the timeout must be 1 to " + std::to_string(maxT) + " seconds");
        p.timeoutSeconds = {*o.timeoutSeconds, ParameterSource::Override, {}};
    }
    if (o.maxRequestsPerSession) {
        if (*o.maxRequestsPerSession < 0 || *o.maxRequestsPerSession > 10000) return fail("params.requests", "the request limit must be 0 (no limit) to 10,000");
        p.maxRequestsPerSession = {*o.maxRequestsPerSession, ParameterSource::Override, {}};
    }
    if (o.sessionTokenBudget) {
        if (*o.sessionTokenBudget < 0 || *o.sessionTokenBudget > 1'000'000'000) return fail("params.budget", "the token limit must be 0 (no limit) to 1,000,000,000");
        p.sessionTokenBudget = {*o.sessionTokenBudget, ParameterSource::Override, {}};
    }
    return p;
}

Json metadataToJson(const ModelMetadata& m) {
    Json j = Json::object();
    j["version"] = 1;
    j["kind"] = m.kind == ProviderKind::Claude ? "claude" : "local";
    j["model"] = m.modelId;
    if (!m.displayName.empty()) j["display_name"] = m.displayName;
    j["context_tokens"] = m.contextTokens;
    j["max_output_tokens"] = m.maxOutputTokens;
    if (m.structuredOutput) j["structured_output"] = *m.structuredOutput;
    if (m.toolUse) j["tool_use"] = *m.toolUse;
    if (m.reasoning) j["reasoning"] = *m.reasoning;
    j["effort_known"] = m.effortKnown;
    j["effort_supported"] = m.effortSupported;
    Json levels = Json::array();
    for (const auto& l : m.effortLevels) levels.push(l);
    j["effort_levels"] = levels;
    if (!m.retiresOn.empty()) j["retires_on"] = m.retiresOn;  // MG-1362: only when set
    if (!m.lifecycle.empty()) j["lifecycle"] = m.lifecycle;
    if (!m.previousRetiresOn.empty()) j["previous_retires_on"] = m.previousRetiresOn;
    return j;
}

Result<ModelMetadata> metadataFromJson(const Json& j) {
    auto bad = [] { return Result<ModelMetadata>::fail("params.json", "the saved model metadata is not in the expected shape"); };
    if (!j.isObject() || !j["model"].isString() || !j["kind"].isString()) return bad();
    ModelMetadata m;
    const std::string kind = j["kind"].asString();
    if (kind == "claude") m.kind = ProviderKind::Claude;
    else if (kind == "local") m.kind = ProviderKind::LocalCompatible;
    else return bad();
    m.modelId = j["model"].asString();
    if (j["display_name"].isString()) m.displayName = j["display_name"].asString();
    if (j.contains("context_tokens") && !j["context_tokens"].isInt()) return bad();
    if (j.contains("max_output_tokens") && !j["max_output_tokens"].isInt()) return bad();
    m.contextTokens = std::max<std::int64_t>(0, j["context_tokens"].asInt());
    m.maxOutputTokens = std::max<std::int64_t>(0, j["max_output_tokens"].asInt());
    if (j["structured_output"].isBool()) m.structuredOutput = j["structured_output"].asBool();
    if (j["tool_use"].isBool()) m.toolUse = j["tool_use"].asBool();
    if (j["reasoning"].isBool()) m.reasoning = j["reasoning"].asBool();
    m.effortKnown = j["effort_known"].asBool(false);
    m.effortSupported = j["effort_supported"].asBool(false);
    if (j["effort_levels"].isArray())
        for (const auto& l : j["effort_levels"].asArray())
            if (l.isString() && isEffortLevel(l.asString())) m.effortLevels.push_back(l.asString());
    // MG-1362: a value of another type or shape is ignored, never an error.
    const auto date = [&j](const char* key) {
        const Json& v = j[key];
        if (!v.isString()) return std::string();
        const std::string s = v.asString();
        const bool shape = s.size() == 10 && s[4] == '-' && s[7] == '-' &&
                           std::all_of(s.begin(), s.end(), [](char c) { return c == '-' || (c >= '0' && c <= '9'); });
        return shape ? s : std::string();
    };
    m.retiresOn = date("retires_on");
    m.previousRetiresOn = date("previous_retires_on");
    if (j["lifecycle"].isString() && (j["lifecycle"].asString() == "deprecated" || j["lifecycle"].asString() == "retired"))
        m.lifecycle = j["lifecycle"].asString();
    return m;
}

Json derivedToJson(const DerivedParameters& p) {
    Json j = Json::object();
    j["version"] = 1;
    j["model"] = p.modelId;
    auto put = [&j](const char* key, Json value, ParameterSource s, const std::string& note) {
        Json e = Json::object();
        e["value"] = std::move(value);
        e["source"] = parameterSourceName(s);
        if (!note.empty()) e["note"] = note;
        j[key] = e;
    };
    put("context_tokens", p.contextTokens.value, p.contextTokens.source, p.contextTokens.note);
    put("model_max_output_tokens", p.modelMaxOutputTokens.value, p.modelMaxOutputTokens.source, p.modelMaxOutputTokens.note);
    put("request_output_tokens", p.requestOutputTokens.value, p.requestOutputTokens.source, p.requestOutputTokens.note);
    put("effort", p.effort.value, p.effort.source, p.effort.note);
    put("structured_output", p.structuredOutput.value, p.structuredOutput.source, p.structuredOutput.note);
    put("tool_use", p.toolUse.value, p.toolUse.source, p.toolUse.note);
    put("timeout_seconds", p.timeoutSeconds.value, p.timeoutSeconds.source, p.timeoutSeconds.note);
    put("max_requests_per_session", p.maxRequestsPerSession.value, p.maxRequestsPerSession.source, p.maxRequestsPerSession.note);
    put("session_token_budget", p.sessionTokenBudget.value, p.sessionTokenBudget.source, p.sessionTokenBudget.note);
    return j;
}

BudgetLimits budgetLimitsFrom(const DerivedParameters& p) {
    BudgetLimits b;
    b.maxRequests = p.maxRequestsPerSession.value;
    b.maxTotalTokens = p.sessionTokenBudget.value;
    return b;
}

std::vector<ParameterRow> describeParameters(const DerivedParameters& p) {
    auto tokens = [](std::int64_t v) { return v > 0 ? withThousands(v) + " tokens" : std::string("unknown"); };
    auto yesNo = [](bool b) { return std::string(b ? "on" : "off"); };
    auto row = [](std::string key, std::string label, std::string value, ParameterSource s, std::string note, bool editable = true) {
        return ParameterRow{std::move(key), std::move(label), std::move(value), parameterSourceLabel(s), std::move(note), editable};
    };
    std::vector<ParameterRow> r;
    r.push_back(row("context_tokens", "Context window", tokens(p.contextTokens.value), p.contextTokens.source, p.contextTokens.note));
    r.push_back(row("model_max_output_tokens", "Model output maximum", tokens(p.modelMaxOutputTokens.value), p.modelMaxOutputTokens.source,
                    p.modelMaxOutputTokens.note, false));
    r.push_back(row("request_output_tokens", "Output limit per request", tokens(p.requestOutputTokens.value), p.requestOutputTokens.source,
                    p.requestOutputTokens.note));
    r.push_back(row("effort", "Effort", p.effort.value.empty() ? std::string("model default") : p.effort.value, p.effort.source, p.effort.note,
                    p.effortLevels.size() > 1));
    r.push_back(row("structured_output", "Structured output", yesNo(p.structuredOutput.value), p.structuredOutput.source, p.structuredOutput.note));
    r.push_back(row("tool_use", "Tool use", yesNo(p.toolUse.value), p.toolUse.source, p.toolUse.note));
    r.push_back(row("timeout_seconds", "Timeout per request", std::to_string(p.timeoutSeconds.value) + " s", p.timeoutSeconds.source, p.timeoutSeconds.note));
    r.push_back(row("max_requests_per_session", "Request limit (window and song)",
                    p.maxRequestsPerSession.value > 0 ? std::to_string(p.maxRequestsPerSession.value) : std::string("no limit"),
                    p.maxRequestsPerSession.source, p.maxRequestsPerSession.note));
    r.push_back(row("session_token_budget", "Token limit (window and song)",
                    p.sessionTokenBudget.value > 0 ? withThousands(p.sessionTokenBudget.value) + " tokens" : std::string("no limit"),
                    p.sessionTokenBudget.source, p.sessionTokenBudget.note));
    return r;
}

std::string capabilityProbeResult() { return kCapabilityProbeNotProbed; }

std::string contextFitStateName(ContextFitState s) {
    switch (s) {
        case ContextFitState::Fits: return "fits";
        case ContextFitState::TooSmall: return "too_small";
        case ContextFitState::Unknown: return "unknown";
    }
    return "unknown";
}

ContextFit contextFit(const DerivedParameters& p, std::int64_t plannedInputTokens) {
    ContextFit f;
    f.context = p.contextTokens.value;
    f.plannedInput = std::max<std::int64_t>(0, plannedInputTokens);
    f.outputLimit = p.requestOutputTokens.value;
    if (f.context <= 0) return f;
    if (f.plannedInput + f.outputLimit <= f.context) {
        f.state = ContextFitState::Fits;
        return f;
    }
    f.state = ContextFitState::TooSmall;
    f.message = "The loaded context (" + withThousands(f.context) + " tokens) is too small for one planned request: about " +
                withThousands(f.plannedInput) + " input tokens plus the output limit of " + withThousands(f.outputLimit) +
                " tokens. Load the model with a larger context or lower the output limit.";
    return f;
}

std::string limitAuthorityName(LimitAuthority a) {
    switch (a) {
        case LimitAuthority::Provider: return "provider";
        case LimitAuthority::YourSetting: return "your_setting";
        case LimitAuthority::Unknown: return "unknown";
    }
    return "unknown";
}

std::vector<LimitView> limitsView(const DerivedParameters& p) {
    auto one = [](std::string key, std::string label, const DerivedValue<std::int64_t>& v) {
        LimitView l;
        l.key = std::move(key);
        l.label = std::move(label);
        const bool stated = v.source == ParameterSource::ModelsApi || v.source == ParameterSource::LocalServer || v.source == ParameterSource::Override;
        if (stated && v.value > 0) {
            l.authority = v.source == ParameterSource::Override ? LimitAuthority::YourSetting : LimitAuthority::Provider;
            l.value = withThousands(v.value) + " tokens";
            l.source = parameterSourceLabel(v.source);
        } else {
            l.authority = LimitAuthority::Unknown;
            l.value = "unknown";
            l.assumption = v.value > 0 ? "working assumption " + withThousands(v.value) + " tokens (" + parameterSourceLabel(v.source) + ")" : "none";
        }
        return l;
    };
    return {one("context_tokens", "Context window", p.contextTokens),
            one("model_max_output_tokens", "Model output maximum", p.modelMaxOutputTokens)};
}

RetirementView retirementView(const ModelMetadata& m, std::string_view todayUtc) {
    RetirementView v;
    v.date = m.retiresOn;
    const std::string state = m.lifecycle.empty() ? std::string() : " (" + m.lifecycle + ")";
    if (m.lifecycle == "retired") {
        v.state = "retired";
        v.text = "Retired: requests to this model fail";
    } else if (m.retiresOn.empty()) {
        v.state = "not_stated";
        v.text = m.kind == ProviderKind::Claude ? "No retirement date stated by the provider" : "No retirement date stated by the local server";
    } else if (!m.previousRetiresOn.empty() && m.previousRetiresOn != m.retiresOn) {
        v.state = "changed";
        v.previous = m.previousRetiresOn;
        v.text = "Retires on " + m.retiresOn + ", changed from " + m.previousRetiresOn;
    } else if (m.retiresOn < todayUtc) {
        v.state = "overdue";
        v.text = "Retirement scheduled for " + m.retiresOn + " is overdue" + state;
    } else {
        v.state = "scheduled";
        v.text = "Retires on " + m.retiresOn + state;
    }
    return v;
}

}  // namespace mg::ai
