// MG-173 structured outputs: bounded JSON-Schema subset validation, provider-subset check, bounded reply parsing,
// semantic validation and bounded repair. No Qt, no network.
#include "midigenesis/ai/structured.h"

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget.h"  // MG-4051: failedBeforeSending
#include "midigenesis/ai/privacy.h"
#include "midigenesis/generators/math.h"  // MG-4802: every engine of the registry

#include <algorithm>
#include <cctype>
#include <cmath>
#include <set>

namespace mg::ai {

namespace {

std::string lowerAscii(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::size_t utf8Length(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++n;
    return n;
}

const Json* resolveRef(const Json& root, const std::string& ref) {
    for (const char* prefix : {"#/$defs/", "#/definitions/"}) {
        const std::string p(prefix);
        if (ref.rfind(p, 0) == 0) {
            const Json& defs = root[p.substr(2, p.size() - 3)];
            const std::string name = ref.substr(p.size());
            if (defs.isObject() && defs.contains(name)) return &defs[name];
        }
    }
    return nullptr;
}

bool typeMatches(const Json& v, const std::string& t) {
    if (t == "string") return v.isString();
    if (t == "boolean") return v.isBool();
    if (t == "null") return v.isNull();
    if (t == "object") return v.isObject();
    if (t == "array") return v.isArray();
    if (t == "number") return v.isNumber();
    if (t == "integer") {
        if (v.isInt()) return true;
        if (v.type() == Json::Type::Double) {
            const double d = v.asDouble();
            return std::isfinite(d) && std::floor(d) == d && std::fabs(d) < 9.0e15;
        }
    }
    return false;
}

std::string typeNameOf(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return "null";
        case Json::Type::Bool: return "boolean";
        case Json::Type::Int: return "integer";
        case Json::Type::Double: return "number";
        case Json::Type::String: return "string";
        case Json::Type::Array: return "array";
        case Json::Type::Object: return "object";
    }
    return "unknown";
}

struct Validator {
    const Json& root;
    const SchemaLimits& lim;
    std::size_t nodes = 0;

    std::optional<SchemaViolation> fail(const std::string& path, std::string msg) const { return SchemaViolation{path, std::move(msg)}; }

    std::optional<SchemaViolation> check(const Json& v, const Json& s, const std::string& path, int depth, int refDepth) {
        if (++nodes > lim.maxNodes) return fail(path, "value exceeds the node limit");
        if (depth > lim.maxDepth) return fail(path, "value nesting exceeds the depth limit");
        if (s.isBool()) return s.asBool() ? std::nullopt : fail(path, "no value is allowed here");
        if (!s.isObject()) return fail(path, "schema is not an object");
        if (s.contains("$ref")) {
            if (refDepth >= lim.maxRefDepth) return fail(path, "schema reference depth exceeded (recursive reference?)");
            const Json* target = resolveRef(root, s["$ref"].asString());
            if (!target) return fail(path, "unresolvable schema reference " + s["$ref"].asString());
            if (auto f = check(v, *target, path, depth, refDepth + 1)) return f;
        }
        if (s.contains("allOf"))
            for (const auto& sub : s["allOf"].asArray())
                if (auto f = check(v, sub, path, depth, refDepth)) return f;
        if (s.contains("anyOf")) {
            bool any = false;
            for (const auto& sub : s["anyOf"].asArray()) {
                if (!check(v, sub, path, depth, refDepth)) { any = true; break; }
            }
            if (!any) return fail(path, "value matches none of the allowed alternatives");
        }
        if (s.contains("const") && !(v == s["const"])) return fail(path, "value must be " + s["const"].dump());
        if (s.contains("enum")) {
            bool found = false;
            for (const auto& e : s["enum"].asArray())
                if (v == e) { found = true; break; }
            if (!found) return fail(path, "value " + v.dump().substr(0, 80) + " is not one of the allowed values");
        }
        if (s.contains("type")) {
            const Json& t = s["type"];
            bool ok = false;
            if (t.isString()) ok = typeMatches(v, t.asString());
            else
                for (const auto& x : t.asArray()) ok = ok || typeMatches(v, x.asString());
            if (!ok) return fail(path, "expected " + (t.isString() ? t.asString() : t.dump()) + ", got " + typeNameOf(v));
        }
        if (v.isString()) {
            const std::size_t n = utf8Length(v.asString());
            if (s.contains("minLength") && static_cast<std::int64_t>(n) < s["minLength"].asInt()) return fail(path, "string is shorter than " + s["minLength"].dump());
            if (s.contains("maxLength") && static_cast<std::int64_t>(n) > s["maxLength"].asInt()) return fail(path, "string is longer than " + s["maxLength"].dump());
        }
        if (v.isNumber()) {
            const double d = v.asDouble();
            if (s.contains("minimum") && d < s["minimum"].asDouble()) return fail(path, "number is below " + s["minimum"].dump());
            if (s.contains("maximum") && d > s["maximum"].asDouble()) return fail(path, "number is above " + s["maximum"].dump());
            if (s.contains("exclusiveMinimum") && d <= s["exclusiveMinimum"].asDouble()) return fail(path, "number must exceed " + s["exclusiveMinimum"].dump());
            if (s.contains("exclusiveMaximum") && d >= s["exclusiveMaximum"].asDouble()) return fail(path, "number must be below " + s["exclusiveMaximum"].dump());
        }
        if (v.isArray()) {
            const auto& a = v.asArray();
            if (s.contains("minItems") && static_cast<std::int64_t>(a.size()) < s["minItems"].asInt()) return fail(path, "array needs at least " + s["minItems"].dump() + " items");
            if (s.contains("maxItems") && static_cast<std::int64_t>(a.size()) > s["maxItems"].asInt()) return fail(path, "array allows at most " + s["maxItems"].dump() + " items");
            if (s.contains("items"))
                for (std::size_t i = 0; i < a.size(); ++i)
                    if (auto f = check(a[i], s["items"], path + "/" + std::to_string(i), depth + 1, refDepth)) return f;
        }
        if (v.isObject()) {
            const auto& o = v.asObject();
            for (const auto& r : s["required"].asArray())
                if (!v.contains(r.asString())) return fail(path, "missing required property '" + r.asString() + "'");
            const Json& props = s["properties"];
            for (const auto& [k, val] : o) {
                const std::string sub = path + "/" + k;
                if (props.isObject() && props.contains(k)) {
                    if (auto f = check(val, props[k], sub, depth + 1, refDepth)) return f;
                } else if (s.contains("additionalProperties")) {
                    const Json& ap = s["additionalProperties"];
                    if (ap.isBool() && !ap.asBool()) return fail(path, "property '" + k.substr(0, 64) + "' is not allowed");
                    if (ap.isObject())
                        if (auto f = check(val, ap, sub, depth + 1, refDepth)) return f;
                }
            }
        }
        return std::nullopt;
    }
};

Json normalise(const Json& v, const Json& s, const Json& root, int depth) {
    if (depth > 32 || !s.isObject()) return v;
    if (s.contains("$ref")) {
        if (const Json* t = resolveRef(root, s["$ref"].asString())) return normalise(v, *t, root, depth + 1);
        return v;
    }
    if (v.isString()) {
        std::vector<Json> allowed;
        if (s.contains("enum")) allowed = s["enum"].asArray();
        if (s.contains("const")) allowed.push_back(s["const"]);
        if (allowed.empty()) return v;
        for (const auto& a : allowed)
            if (a == v) return v;
        const std::string lv = lowerAscii(v.asString());
        const Json* match = nullptr;
        int count = 0;
        for (const auto& a : allowed)
            if (a.isString() && lowerAscii(a.asString()) == lv) { match = &a; ++count; }
        return count == 1 ? *match : v;
    }
    if (v.isArray() && s.contains("items")) {
        JsonArray out;
        for (const auto& e : v.asArray()) out.push_back(normalise(e, s["items"], root, depth + 1));
        return Json(std::move(out));
    }
    if (v.isObject() && s["properties"].isObject()) {
        JsonObject out;
        for (const auto& [k, val] : v.asObject()) out[k] = s["properties"].contains(k) ? normalise(val, s["properties"][k], root, depth + 1) : val;
        return Json(std::move(out));
    }
    return v;
}

struct SubsetChecker {
    const Json& root;
    ProviderSchemaReport& rep;
    std::set<std::string> refStack;

    void problem(const std::string& path, const std::string& why) {
        rep.ok = false;
        rep.problems.push_back((path.empty() ? std::string("/") : path) + ": " + why);
    }
    static bool isUnion(const Json& s) { return s.isObject() && (s.contains("anyOf") || s["type"].isArray()); }

    void walk(const Json& s, const std::string& path, int depth) {
        if (depth > 32) { problem(path, "schema nesting is too deep"); return; }
        if (!s.isObject()) { problem(path, "schema must be an object"); return; }
        for (const char* bad : {"oneOf", "not", "minimum", "maximum", "exclusiveMinimum", "exclusiveMaximum", "multipleOf", "minLength",
                                "maxLength", "maxItems", "patternProperties", "if", "then", "else"})
            if (s.contains(bad)) problem(path, std::string("'") + bad + "' is not supported by constrained decoding");
        if (s.contains("minItems") && s["minItems"].asInt() > 1) problem(path, "minItems above 1 is not supported");
        if (s.contains("enum"))
            for (const auto& e : s["enum"].asArray())
                if (e.isArray() || e.isObject()) problem(path, "enum values must be strings, numbers, booleans or null");
        if (s.contains("anyOf") && (s.contains("type") || s.contains("properties"))) problem(path, "anyOf cannot be combined with type or properties");
        if (s.contains("$ref")) {
            const std::string ref = s["$ref"].asString();
            if (ref.rfind("#/", 0) != 0) problem(path, "only local $ref is supported");
            else if (refStack.count(ref)) problem(path, "recursive schemas are not supported");
            else if (const Json* t = resolveRef(root, ref)) {
                refStack.insert(ref);
                walk(*t, path + "(" + ref + ")", depth + 1);
                refStack.erase(ref);
            } else problem(path, "unresolvable $ref " + ref);
        }
        const bool objectLike = s["type"].isString() ? s["type"].asString() == "object" : s.contains("properties");
        if (objectLike) {
            const Json& ap = s["additionalProperties"];
            if (!(ap.isBool() && !ap.asBool())) problem(path, "objects must set additionalProperties to false");
            std::set<std::string> required;
            for (const auto& r : s["required"].asArray()) required.insert(r.asString());
            if (s["properties"].isObject())
                for (const auto& [k, sub] : s["properties"].asObject()) {
                    if (!required.count(k)) ++rep.optionalParameters;
                    if (isUnion(sub)) ++rep.unionParameters;
                    walk(sub, path + "/" + k, depth + 1);
                }
        }
        if (s.contains("items")) walk(s["items"], path + "/items", depth + 1);
        for (const char* comb : {"anyOf", "allOf"})
            if (s.contains(comb)) {
                int i = 0;
                for (const auto& sub : s[comb].asArray()) walk(sub, path + "/" + comb + "/" + std::to_string(i++), depth + 1);
            }
        // $defs/definitions are checked where they are referenced (keeps recursion detection exact).
    }
};

std::optional<std::string> firstJsonObject(const std::string& s) {
    std::size_t start = s.find('{');
    while (start != std::string::npos) {
        int depth = 0;
        bool inStr = false, esc = false;
        for (std::size_t i = start; i < s.size(); ++i) {
            const char c = s[i];
            if (inStr) {
                if (esc) esc = false;
                else if (c == '\\') esc = true;
                else if (c == '"') inStr = false;
                continue;
            }
            if (c == '"') inStr = true;
            else if (c == '{') ++depth;
            else if (c == '}' && --depth == 0) return s.substr(start, i - start + 1);
        }
        start = s.find('{', start + 1);
    }
    return std::nullopt;
}

std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

std::string clipUtf8(const std::string& s, std::size_t n) {
    if (s.size() <= n) return s;
    std::size_t cut = n;
    while (cut > 0 && (static_cast<unsigned char>(s[cut]) & 0xC0) == 0x80) --cut;
    return s.substr(0, cut) + "...";
}

bool validUtf8(const std::string& s) {
    std::size_t i = 0;
    while (i < s.size()) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        int n = c < 0x80 ? 0 : (c >> 5) == 0x6 ? 1 : (c >> 4) == 0xE ? 2 : (c >> 3) == 0x1E ? 3 : -1;
        if (n < 0 || (n == 1 && c < 0xC2) || (n == 3 && c > 0xF4)) return false;
        if (i + static_cast<std::size_t>(n) >= s.size()) return false;  // truncated sequence
        for (int k = 1; k <= n; ++k)
            if ((static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]) & 0xC0) != 0x80) return false;
        i += static_cast<std::size_t>(n) + 1;
    }
    return true;
}

std::string codeOf(const std::string& reason) { return reason.substr(0, reason.find(':')); }

}  // namespace

std::optional<SchemaViolation> validateJsonSchema(const Json& value, const Json& schema, const SchemaLimits& limits) {
    Validator v{schema, limits};
    return v.check(value, schema, "", 0, 0);
}

Json normaliseEnumCase(const Json& value, const Json& schema) { return normalise(value, schema, schema, 0); }

ProviderSchemaReport checkProviderSchema(const Json& schema) {
    ProviderSchemaReport rep;
    SubsetChecker c{schema, rep, {}};
    c.walk(schema, "", 0);
    if (rep.optionalParameters > kMaxOptionalParameters)
        c.problem("", std::to_string(rep.optionalParameters) + " optional parameters exceed the limit of " + std::to_string(kMaxOptionalParameters));
    if (rep.unionParameters > kMaxUnionParameters)
        c.problem("", std::to_string(rep.unionParameters) + " union-typed parameters exceed the limit of " + std::to_string(kMaxUnionParameters));
    return rep;
}

Result<Json> parseStructuredReply(const std::string& text, bool constrained, const StructuredOptions& opts) {
    if (text.size() > opts.maxReplyBytes) return Result<Json>::fail("structured.too_large", "reply exceeds " + std::to_string(opts.maxReplyBytes) + " bytes");
    const std::string t = trim(text);
    if (t.empty()) return Result<Json>::fail("structured.no_json", "reply contains no JSON");
    if (!validUtf8(t)) return Result<Json>::fail(constrained ? "structured.parse" : "structured.no_json", "reply is not valid UTF-8");
    std::string candidate = t;
    if (!constrained) {
        auto obj = firstJsonObject(t);
        if (!obj) return Result<Json>::fail("structured.no_json", "reply contains no JSON object");
        candidate = *obj;
    }
    Json::Limits lim;
    lim.maxBytes = opts.maxReplyBytes;
    lim.maxDepth = opts.maxDepth;
    lim.maxElements = opts.maxNodes;
    auto j = Json::parse(candidate, lim);
    if (!j) return Result<Json>::fail(constrained ? "structured.parse" : "structured.no_json", "reply is not valid bounded JSON: " + j.error().message);
    return j.value();
}

namespace {
void applySchema(StructuredRequest& req, const Json& schema, bool constrained) {
    if (constrained) {
        req.outputSchema = schema;
        return;
    }
    req.outputSchema.reset();
    req.system += std::string(req.system.empty() ? "" : "\n\n") + "Reply with ONE JSON value only, no prose, that matches this JSON Schema: " + schema.dump();
}
}  // namespace

StructuredResult requestStructured(ModelProvider& provider, StructuredRequest req, const Json& schema, const SemanticValidator& semantic,
                                   const StructuredOptions& opts, const RepairHint& repairHint) {
    StructuredResult out;
    const int maxAttempts = std::clamp(opts.maxAttempts, 1, 4);
    out.constrained = provider.capabilities().structuredOutput;
    if (out.constrained) {
        const auto rep = checkProviderSchema(schema);
        if (!rep.ok) {  // refused locally: nothing is sent (no paid round trip ending in a 400)
            std::string all;
            for (const auto& p : rep.problems) all += (all.empty() ? "" : "; ") + p;
            out.failure = makeFailure(FailureKind::InvalidRequest, "structured.schema_unsupported", clipUtf8(all, 400));
            out.failures.push_back("structured.schema_unsupported: " + clipUtf8(all, 400));
            return out;
        }
    }
    applySchema(req, schema, out.constrained);
    SchemaLimits lim;
    lim.maxDepth = opts.maxDepth;
    lim.maxNodes = opts.maxNodes;
    for (int attempt = 1; attempt <= maxAttempts; ++attempt) {
        out.attempts = attempt;
        StructuredResponse r = provider.send(req);
        out.last = r;
        const bool mayAskAgain = !opts.received || opts.received(r);  // MG-4802
        auto stop = [&](FailureKind k, const std::string& code, const std::string& msg) {
            out.failure = makeFailure(k, code, msg);
            out.failures.push_back(code + ": " + msg);
            return out;
        };
        // MG-489: the shared response isolation denies malformed structured JSON (content dropped). That is the same
        // defect this loop repairs, so it stays repairable; every other provider failure is never repaired.
        const bool isolatedMalformed = !r.ok && r.failure.code == "response.malformed_json";
        // Never repaired: provider failures (offline, consent, timeout, refusal mapped by the adapter, ...).
        if (!r.ok && !isolatedMalformed) {
            out.failure = r.failure;
            out.failures.push_back(describeFailure(r.failure));
            return out;
        }
        if (r.stopReason == StopReason::Refusal) return stop(FailureKind::Refusal, "structured.refusal", "the model declined the request");
        if (r.stopReason == StopReason::MaxTokens || r.stopReason == StopReason::ContextWindowExceeded)
            return stop(FailureKind::MalformedResponse, "structured.truncated", "the reply was cut off (" + r.stopReasonRaw + "); it is not parsed");
        if (r.stopReason == StopReason::PauseTurn) return stop(FailureKind::MalformedResponse, "structured.incomplete", "the reply is incomplete (pause_turn)");
        std::string reason, hint;
        auto parsed = isolatedMalformed ? Result<Json>::fail("structured.parse", "the reply was not well-formed JSON (rejected by response isolation)")
                                        : parseStructuredReply(r.text, out.constrained, opts);
        if (!parsed) reason = parsed.error().code + ": " + parsed.error().message;
        else {
            Json v = normaliseEnumCase(parsed.value(), schema);
            if (auto viol = validateJsonSchema(v, schema, lim)) reason = "structured.schema: " + (viol->path.empty() ? std::string("/") : viol->path) + ": " + viol->message;
            else if (semantic) {
                if (auto bad = semantic(v)) reason = "structured.semantic: " + *bad;
            }
            if (reason.empty()) {
                out.ok = true;
                out.value = std::move(v);
                out.failure = {};
                return out;
            }
            if (repairHint) hint = clipUtf8(repairHint(v), 1600);
        }
        reason = clipUtf8(reason, 400);
        out.failures.push_back(reason);
        out.failure = makeFailure(FailureKind::MalformedResponse, codeOf(reason), reason);
        if (attempt == maxAttempts || !mayAskAgain) break;
        // Bounded repair: the rejected reply (excerpt) and the reason; the conversation ends with a user turn.
        req.turns.push_back({"assistant", r.text.empty() ? std::string("(empty reply)") : clipUtf8(r.text, opts.repairExcerptChars)});
        req.turns.push_back({"user", "Your previous reply was rejected (" + reason + ")." + (hint.empty() ? std::string() : " " + hint) +
                                         " Reply again with ONE JSON value only that matches the schema and fixes this; no prose."});
    }
    return out;
}

Json planOutputSchema(const std::string& prompt) {
    auto str = [] { Json j = Json::object(); j["type"] = "string"; return j; };
    auto num = [] { Json j = Json::object(); j["type"] = "number"; return j; };
    auto obj = [](JsonObject props, std::vector<std::string> required) {
        Json j = Json::object();
        j["type"] = "object";
        j["properties"] = Json(std::move(props));
        JsonArray req;
        for (auto& r : required) req.push_back(Json(r));
        j["required"] = Json(std::move(req));
        j["additionalProperties"] = false;
        return j;
    };
    auto arr = [](Json items) { Json j = Json::object(); j["type"] = "array"; j["items"] = std::move(items); return j; };
    JsonArray presets;
    for (const auto& p : gen::genrePresets()) presets.push_back(Json(p.id));
    Json genre = str();
    genre["enum"] = Json(std::move(presets));
    JsonArray tonics;
    for (int i = 0; i < 12; ++i) tonics.push_back(Json(i));
    Json tonic = Json::object();
    tonic["type"] = "integer";
    tonic["enum"] = Json(std::move(tonics));
    JsonArray roles;
    for (int i = 0; i <= static_cast<int>(TrackRole::Other); ++i) roles.push_back(Json(roleName(static_cast<TrackRole>(i))));
    Json role = str();
    role["enum"] = Json(std::move(roles));
    Json integer = Json::object();
    integer["type"] = "integer";
    Json section = obj({{"label", str()}, {"type", str()}, {"bars", integer}, {"energy", num()}, {"harmony", str()}}, {"label", "bars", "energy"});
    JsonArray engineIds;
    for (const auto& id : planEngineCatalog(prompt).allIds()) engineIds.push_back(Json(id));
    Json engine = str();
    engine["enum"] = Json(std::move(engineIds));
    Json track = obj({{"role", role}, {"engine", engine}, {"instrument", str()}, {"notes", str()}}, {"role", "engine"});
    Json key = obj({{"tonic", tonic}, {"scale", str()}}, {"tonic", "scale"});
    return obj({{"title", str()},
                {"genre", genre},
                {"tempo", num()},
                {"key", key},
                {"meter", arr(integer)},
                {"mood", str()},
                {"themes", arr(str())},
                {"sections", arr(section)},
                {"tracks", arr(track)},
                {"provenance", str()}},
               {"title", "genre", "tempo", "key", "sections", "tracks"});
}

namespace {
StructuredRequest basePlanRequest(const std::string& prompt, int cap) {
    StructuredRequest req;
    req.system = planSystemPrompt(prompt);
    req.turns = {{"user", prompt}};
    req.maxTokens = cap > 0 ? std::min(cap, 4096) : 4096;
    return req;
}
}  // namespace

StructuredRequest structuredPlanRequest(const std::string& prompt, int providerMaxOutputTokens, bool constrained) {
    StructuredRequest req = basePlanRequest(prompt, providerMaxOutputTokens);
    applySchema(req, planOutputSchema(prompt), constrained);
    return req;
}

Result<SongPlan> requestPlanStructured(ModelProvider& provider, const std::string& prompt, const StructuredOptions& opts, StructuredResult* report) {
    const EngineCatalog catalog = planEngineCatalog(prompt);
    StructuredRequest req = basePlanRequest(prompt, provider.capabilities().maxOutputTokens);
    req.content = opts.content;  // MG-4338
    SemanticValidator semantic = [](const Json& j) -> std::optional<std::string> {
        auto p = planFromJson(j);  // ranges, presets, engines, instruments, bar and track limits
        if (!p) return p.error().code + ": " + p.error().message;
        return std::nullopt;
    };
    RepairHint hint = [&catalog](const Json& j) { return engineRepairHint(j, catalog); };
    StructuredResult r = requestStructured(provider, std::move(req), planOutputSchema(prompt), semantic, opts, hint);
    if (report) *report = r;
    if (!r.ok) return Result<SongPlan>::fail(r.failure.code.empty() ? "structured.failed" : r.failure.code, r.failure.message);
    auto plan = planFromJson(r.value);
    if (!plan) return plan;
    SongPlan p = plan.value();
    p.provenance = "llm:" + provider.name() + (provider.isMock() ? " (mock)" : "") + " (nondeterministic)";
    return p;
}

Result<SongPlan> planFromKeptText(const std::string& text) {
    auto parsed = parseStructuredReply(text, false);
    if (!parsed) return parsed.error();
    // The brief is not stored with the text, and a request offers only some engines per role, by its brief: every engine counts.
    Json schema = planOutputSchema();
    JsonArray engines;
    for (const auto& e : gen::GeneratorRegistry::builtin().list()) engines.push_back(Json(e.id));
    schema["properties"]["tracks"]["items"]["properties"]["engine"]["enum"] = Json(std::move(engines));
    const Json v = normaliseEnumCase(parsed.value(), schema);
    if (const auto bad = validateJsonSchema(v, schema)) return Result<SongPlan>::fail("structured.schema", (bad->path.empty() ? std::string("/") : bad->path) + ": " + bad->message);
    return planFromJson(v);
}

Result<SongPlan> planWithStructuredFallback(ModelProvider* provider, const std::string& prompt, std::uint64_t seed, FallbackReport* report,
                                            const StructuredOptions& opts) {
    FallbackReport local;
    FallbackReport& rep = report ? *report : local;
    if (provider) {
        StructuredResult sr;
        auto p = requestPlanStructured(*provider, prompt, opts, &sr);
        rep.retries.attempts = sr.attempts;
        rep.retries.failures = sr.failures;
        // MG-4051: only a provider failure ends the attempts, so only the last one can have been refused before it left
        // the computer (a local budget, policy, consent or credential refusal); it is not counted as sent.
        rep.retries.sent = sr.attempts - (sr.attempts > 0 && sr.failure.kind != FailureKind::None && failedBeforeSending(sr.failure) ? 1 : 0);
        if (p) {
            rep.usedProvider = true;
            rep.note = "structured plan from " + p.value().provenance + " after " + std::to_string(sr.attempts) + " attempt(s)";
            return p;
        }
        if (endsPlanWithoutFallback(sr.failure.code)) return Result<SongPlan>::fail(sr.failure.code, sr.failure.message);  // MG-4338, MG-4883, MG-4707: nothing in its place
        if (sr.failure.kind == FailureKind::Cancelled) {  // MG-175: a cancelled request is not replaced by anything
            rep.note = "cancelled";
            return p;
        }
        // MG-4051: the note names the failure, how many requests were sent and that none was sent again.
        // MG-4314: a text that is too long: the note says what to do.
        // MG-4969: another model answered: the note names both.
        const bool said = sr.failure.code == kPrivacyTextTooLong || sr.failure.code == kPinMismatchCode || sr.failure.code == kPinNotReportedCode;
        rep.note = "provider plan rejected (" + p.error().code + ", " + failureKindName(sr.failure.kind) +
                   (said ? ": " + sr.failure.message : std::string()) + ") after " + std::to_string(rep.retries.sent) +
                   " request(s); algorithmic fallback; nothing was sent again";
    } else {
        rep.note = "no provider configured; algorithmic planner";
    }
    return planFromConstraints(compileNewPrompt(prompt), seed);  // offline only: never another remote provider; MG-3948: a new request
}

}  // namespace mg::ai
