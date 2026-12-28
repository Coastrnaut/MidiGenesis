// MG-173 structured outputs (core, Qt-free code under a QtTest harness). Every provider here is a scripted mock:
// these tests prove protocol handling (schema validation, semantic validation, bounded repair, stop reasons),
// never model quality. Real-provider behaviour is MG-181.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>

#include "midigenesis/ai/structured.h"
#include "midigenesis/generators/math.h"

using namespace mg;
using namespace mg::ai;

namespace {
Json parse(const std::string& s) {
    auto j = Json::parse(s);
    if (!j) qFatal("fixture JSON invalid: %s", j.error().message.c_str());
    return j.value();
}

const char* kGoodPlan = R"({"title":"Night Drive","genre":"synthwave","tempo":100,"key":{"tonic":4,"scale":"minor"},"meter":[4,4],
 "sections":[{"label":"intro","bars":8,"energy":0.3},{"label":"chorus","bars":16,"energy":0.8}],
 "tracks":[{"role":"drums","engine":"drums_rock"},{"role":"bass","engine":"bass_octave"},{"role":"lead","engine":"contour_wave"}]})";

std::string withField(const std::string& base, const std::string& from, const std::string& to) {
    std::string s = base;
    const auto i = s.find(from);
    if (i == std::string::npos) qFatal("fixture edit not found: %s", from.c_str());
    return s.replace(i, from.size(), to);
}

StructuredResponse reply(const std::string& text, StopReason stop = StopReason::EndTurn, const std::string& raw = "end_turn") {
    StructuredResponse r;
    r.text = text;
    r.stopReason = stop;
    r.stopReasonRaw = raw;
    return r;
}
StructuredResponse failure(FailureKind k) {
    StructuredResponse r;
    r.failure = makeFailure(k, "mock." + failureKindName(k), "scripted failure");
    return r;
}
ProviderCapabilities constrainedCaps() { return claudeCapabilities(); }
ProviderCapabilities unconstrainedCaps() {
    auto c = localCompatibleCapabilities(false);
    c.structuredOutput = false;
    return c;
}
// One track more than allowed: schema-valid (the provider subset has no maxItems), semantically invalid (1..32 tracks, MG-3538).
std::string tooManyTracks() {
    std::string tracks;
    for (int i = 0; i < 33; ++i) tracks += std::string(i ? "," : "") + R"({"role":"lead","engine":"contour_wave"})";
    return withField(kGoodPlan, R"([{"role":"drums","engine":"drums_rock"},{"role":"bass","engine":"bass_octave"},{"role":"lead","engine":"contour_wave"}])",
                     "[" + tracks + "]");
}
}  // namespace

class TestStructured : public QObject {
    Q_OBJECT
private slots:
    void schemaValidatorTable();
    void enumCaseNormalisation();
    void providerSubsetAcceptsPlanSchema();
    void providerSubsetRefusals();
    void unsupportedSchemaSendsNothing();
    void boundedParsing();
    void schemaValidSemanticallyInvalidPlansFail();
    void repairThenSuccess();
    void schemaViolationRepairNamesPath();
    void stopReasonsAreNotRepaired();
    void providerFailuresAreNotRepaired();
    void constrainedVersusUnconstrainedRequests();
    void fallbackIsOfflineOnly();
    void answersAreHandedOnFirst();
    void attemptBoundIsClamped();
    void hostileRepliesAreRejected();
    void engineCatalogIsValidBoundedAndDeterministic();
    void planSchemaConstrainsEngineIds();
    void inventedEngineIsRepairedWithRoleList();
    void alwaysInventedEngineFallsBackOffline();
    void engineRepairHintIsBounded();
};

void TestStructured::schemaValidatorTable() {
    const Json schema = parse(R"({"type":"object","additionalProperties":false,"required":["n","s"],
        "$defs":{"pos":{"type":"integer","minimum":1}},
        "properties":{"n":{"$ref":"#/$defs/pos"},"s":{"type":"string","minLength":2,"maxLength":4},
                      "e":{"enum":["a","b"]},"c":{"const":3},"t":{"type":["string","null"]},
                      "a":{"type":"array","items":{"type":"number","maximum":10},"minItems":1,"maxItems":2},
                      "u":{"anyOf":[{"type":"boolean"},{"type":"integer"}]},
                      "o":{"type":"object","additionalProperties":{"type":"integer"}}}})");
    struct Row { const char* value; bool ok; const char* path; };
    const Row rows[] = {
        {R"({"n":1,"s":"ab"})", true, ""},
        {R"({"n":2.0,"s":"abcd"})", true, ""},               // integral double is an integer
        {R"({"n":0,"s":"ab"})", false, "/n"},                // $ref minimum
        {R"({"n":1.5,"s":"ab"})", false, "/n"},
        {R"({"s":"ab"})", false, ""},                        // missing required (reported at the object)
        {R"({"n":1,"s":"a"})", false, "/s"},
        {R"({"n":1,"s":"abcde"})", false, "/s"},
        {R"({"n":1,"s":"ab","x":1})", false, ""},            // additionalProperties false
        {R"({"n":1,"s":"ab","e":"c"})", false, "/e"},
        {R"({"n":1,"s":"ab","c":4})", false, "/c"},
        {R"({"n":1,"s":"ab","t":null})", true, ""},
        {R"({"n":1,"s":"ab","t":5})", false, "/t"},
        {R"({"n":1,"s":"ab","a":[]})", false, "/a"},
        {R"({"n":1,"s":"ab","a":[1,2,3]})", false, "/a"},
        {R"({"n":1,"s":"ab","a":[11]})", false, "/a/0"},
        {R"({"n":1,"s":"ab","u":true})", true, ""},
        {R"({"n":1,"s":"ab","u":"x"})", false, "/u"},
        {R"({"n":1,"s":"ab","o":{"k":1}})", true, ""},
        {R"({"n":1,"s":"ab","o":{"k":"v"}})", false, "/o/k"},
        {R"([1])", false, ""},
    };
    for (const auto& r : rows) {
        const auto v = validateJsonSchema(parse(r.value), schema);
        QVERIFY2(v.has_value() != r.ok, r.value);
        if (v) QVERIFY2(v->path == r.path, (std::string(r.value) + " -> " + v->path + " " + v->message).c_str());
    }
    // Recursive references are stopped by the reference-depth bound; deep values by the depth bound.
    const Json rec = parse(R"({"$defs":{"n":{"type":"object","properties":{"c":{"$ref":"#/$defs/n"}}}},"$ref":"#/$defs/n"})");
    std::string deep = "{}";
    for (int i = 0; i < 20; ++i) deep = R"({"c":)" + deep + "}";
    QVERIFY(validateJsonSchema(parse(deep), rec).has_value());
    const Json nested = parse(R"({"properties":{"x":{"properties":{"x":{"properties":{"x":{}}}}}}})");
    QVERIFY(validateJsonSchema(parse(R"({"x":{"x":{"x":1}}})"), nested, SchemaLimits{2, 1000, 16}).has_value());
    QVERIFY(!validateJsonSchema(parse(R"({"x":{"x":{"x":1}}})"), nested).has_value());
    QVERIFY(validateJsonSchema(parse(R"({"x":1})"), parse(R"({"$ref":"#/$defs/missing"})")).has_value());
}

void TestStructured::enumCaseNormalisation() {
    const Json schema = parse(R"({"type":"object","properties":{"e":{"enum":["Topic One","topic two"]},"f":{"enum":["Ab","AB"]}}})");
    const Json fixed = normaliseEnumCase(parse(R"({"e":"topic one","f":"ab"})"), schema);
    QCOMPARE(fixed["e"].asString(), std::string("Topic One"));
    QCOMPARE(fixed["f"].asString(), std::string("ab"));  // ambiguous: left unchanged, validation rejects it
    QVERIFY(!validateJsonSchema(fixed, parse(R"({"properties":{"e":{"enum":["Topic One"]}}})")).has_value());
    QVERIFY(validateJsonSchema(fixed, schema).has_value());
}

void TestStructured::providerSubsetAcceptsPlanSchema() {
    const auto rep = checkProviderSchema(planOutputSchema());
    QVERIFY2(rep.ok, rep.problems.empty() ? "" : rep.problems.front().c_str());
    QCOMPARE(rep.optionalParameters, 8);
    QCOMPARE(rep.unionParameters, 0);
    QVERIFY(!validateJsonSchema(parse(kGoodPlan), planOutputSchema()).has_value());
}

void TestStructured::providerSubsetRefusals() {
    const char* bad[] = {
        R"({"type":"object","properties":{"a":{"type":"string"}},"additionalProperties":true})",
        R"({"type":"object","properties":{"a":{"type":"string"}}})",
        R"({"type":"object","additionalProperties":false,"properties":{"a":{"oneOf":[{"type":"string"},{"type":"integer"}]}}})",
        R"({"type":"object","additionalProperties":false,"properties":{"a":{"not":{"type":"string"}}}})",
        R"({"type":"object","additionalProperties":false,"properties":{"a":{"$ref":"http://example.org/s.json"}}})",
        R"({"type":"object","additionalProperties":false,"properties":{"a":{"type":"integer","minimum":1}}})",
        R"({"type":"object","additionalProperties":false,"properties":{"a":{"type":"string","minLength":1}}})",
        R"({"type":"object","additionalProperties":false,"properties":{"a":{"type":"array","items":{"type":"string"},"minItems":2}}})",
        R"({"$defs":{"n":{"type":"object","additionalProperties":false,"properties":{"c":{"$ref":"#/$defs/n"}}}},"$ref":"#/$defs/n"})",
        R"({"type":"object","additionalProperties":false,"properties":{"a":{"anyOf":[{"type":"string"}],"type":"string"}}})",
    };
    for (const char* s : bad) QVERIFY2(!checkProviderSchema(parse(s)).ok, s);
    // Complexity limits: 25 optional parameters, 17 union-typed parameters.
    JsonObject props25, props17;
    for (int i = 0; i < 25; ++i) props25["p" + std::to_string(i)] = parse(R"({"type":"string"})");
    for (int i = 0; i < 17; ++i) props17["p" + std::to_string(i)] = parse(R"({"type":["string","null"]})");
    Json s25 = Json::object();
    s25["type"] = "object";
    s25["additionalProperties"] = false;
    s25["properties"] = Json(props25);
    const auto r25 = checkProviderSchema(s25);
    QVERIFY(!r25.ok);
    QCOMPARE(r25.optionalParameters, 25);
    Json s17 = Json::object();
    s17["type"] = "object";
    s17["additionalProperties"] = false;
    s17["properties"] = Json(props17);
    JsonArray req;
    for (int i = 0; i < 17; ++i) req.push_back(Json("p" + std::to_string(i)));
    s17["required"] = Json(req);
    const auto r17 = checkProviderSchema(s17);
    QVERIFY(!r17.ok);
    QCOMPARE(r17.unionParameters, 17);
    QCOMPARE(r17.optionalParameters, 0);
}

void TestStructured::unsupportedSchemaSendsNothing() {
    ScriptedModelProvider p("claude-mock", constrainedCaps(), {reply(kGoodPlan)});
    StructuredRequest req;
    req.turns = {{"user", "plan"}};
    const auto r = requestStructured(p, req, parse(R"({"type":"object","properties":{"a":{"type":"integer","maximum":3}}})"), {});
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.code, std::string("structured.schema_unsupported"));
    QCOMPARE(r.failure.kind, FailureKind::InvalidRequest);
    QCOMPARE(p.calls(), 0);
}

void TestStructured::boundedParsing() {
    QVERIFY(parseStructuredReply(std::string("Here you go:\n```json\n") + kGoodPlan + "\n```", false).ok());
    QCOMPARE(parseStructuredReply(std::string("Here you go: ") + kGoodPlan, true).error().code, std::string("structured.parse"));
    QVERIFY(parseStructuredReply(std::string("  ") + kGoodPlan + "\n", true).ok());
    QCOMPARE(parseStructuredReply("", true).error().code, std::string("structured.no_json"));
    QCOMPARE(parseStructuredReply("no json at all", false).error().code, std::string("structured.no_json"));
    StructuredOptions small;
    small.maxReplyBytes = 64;
    QCOMPARE(parseStructuredReply(kGoodPlan, true, small).error().code, std::string("structured.too_large"));
    QVERIFY(!parseStructuredReply(std::string(300 * 1024, ' ') + "{}", true).ok());
    std::string deep = "1";
    for (int i = 0; i < 40; ++i) deep = "[" + deep + "]";
    QVERIFY(!parseStructuredReply(deep, true).ok());
}

void TestStructured::schemaValidSemanticallyInvalidPlansFail() {
    struct Fault { std::string json; const char* code; };
    const std::vector<Fault> faults = {
        {withField(kGoodPlan, R"("tempo":100)", R"("tempo":999)"), "plan.tempo"},
        {withField(kGoodPlan, R"("bars":8)", R"("bars":0)"), "plan.section"},
        {withField(kGoodPlan, R"({"role":"drums","engine":"drums_rock"})", R"({"role":"drums","engine":"drums_rock","instrument":"kazoo-9000"})"), "plan.instrument"},
        {tooManyTracks(), "plan.tracks"},
    };
    for (const auto& f : faults) {
        // Independent precondition: the reply is valid against the published schema.
        QVERIFY2(!validateJsonSchema(parse(f.json), planOutputSchema()).has_value(), f.code);
        ScriptedModelProvider p("claude-mock", constrainedCaps(), {reply(f.json)});
        StructuredResult rep;
        auto plan = requestPlanStructured(p, "a plan please", {}, &rep);
        QVERIFY2(!plan.ok(), f.code);
        QCOMPARE(plan.error().code, std::string("structured.semantic"));
        QVERIFY2(rep.failure.message.find(f.code) != std::string::npos, rep.failure.message.c_str());
        QCOMPARE(p.calls(), 2);  // bounded: the default attempt limit
        QCOMPARE(rep.attempts, 2);
        QCOMPARE(int(rep.failures.size()), 2);
        QVERIFY(rep.constrained);
    }
}

void TestStructured::repairThenSuccess() {
    const std::string bad = withField(kGoodPlan, R"("tempo":100)", R"("tempo":999)");
    ScriptedModelProvider p("claude-mock", constrainedCaps(), {reply(bad), reply(kGoodPlan)});
    StructuredResult rep;
    auto plan = requestPlanStructured(p, "a plan please", {}, &rep);
    QVERIFY2(plan.ok(), plan.ok() ? "" : plan.error().message.c_str());
    QCOMPARE(plan.value().tempo, 100.0);
    QCOMPARE(rep.attempts, 2);
    QCOMPARE(int(rep.failures.size()), 1);
    QVERIFY(plan.value().provenance.find("nondeterministic") != std::string::npos);
    const auto& turns = p.lastRequest().turns;
    QCOMPARE(int(turns.size()), 3);
    QCOMPARE(turns[1].role, std::string("assistant"));
    QVERIFY(turns[1].text.size() <= 2003);
    QCOMPARE(turns[2].role, std::string("user"));  // never ends with an assistant turn (no prefill)
    QVERIFY(turns[2].text.find("plan.tempo") != std::string::npos);
}

void TestStructured::schemaViolationRepairNamesPath() {
    const std::string extra = withField(kGoodPlan, R"("title":"Night Drive")", R"("title":"Night Drive","secret_field":1)");
    std::string longReply(5000, 'x');
    ScriptedModelProvider p("claude-mock", constrainedCaps(), {reply(extra), reply(longReply)});
    StructuredResult rep;
    auto plan = requestPlanStructured(p, "plan", {}, &rep);
    QVERIFY(!plan.ok());
    QCOMPARE(int(rep.failures.size()), 2);
    QVERIFY2(rep.failures[0].rfind("structured.schema: /:", 0) == 0, rep.failures[0].c_str());
    QVERIFY(rep.failures[0].find("secret_field") != std::string::npos);
    QCOMPARE(rep.failure.code, std::string("structured.parse"));
    // Missing required field names the object; wrong type names the field path.
    ScriptedModelProvider q("claude-mock", constrainedCaps(), {reply(withField(kGoodPlan, R"("tempo":100)", R"("tempo":"fast")"))});
    StructuredOptions one;
    one.maxAttempts = 1;
    StructuredResult r2;
    QVERIFY(!requestPlanStructured(q, "plan", one, &r2).ok());
    QVERIFY2(r2.failure.message.find("/tempo") != std::string::npos, r2.failure.message.c_str());
    QCOMPARE(q.calls(), 1);
}

void TestStructured::stopReasonsAreNotRepaired() {
    struct Case { StructuredResponse r; const char* code; FailureKind kind; };
    const std::vector<Case> cases = {
        {reply("{\"title\":", StopReason::MaxTokens, "max_tokens"), "structured.truncated", FailureKind::MalformedResponse},
        {reply("{\"title\":", StopReason::ContextWindowExceeded, "model_context_window_exceeded"), "structured.truncated", FailureKind::MalformedResponse},
        {reply("", StopReason::PauseTurn, "pause_turn"), "structured.incomplete", FailureKind::MalformedResponse},
        {reply("I can't help with that.", StopReason::Refusal, "refusal"), "structured.refusal", FailureKind::Refusal},
    };
    for (const auto& c : cases) {
        ScriptedModelProvider p("claude-mock", constrainedCaps(), {c.r, reply(kGoodPlan)});
        StructuredResult rep;
        QVERIFY(!requestPlanStructured(p, "plan", {}, &rep).ok());
        QCOMPARE(rep.failure.code, std::string(c.code));
        QCOMPARE(rep.failure.kind, c.kind);
        QCOMPARE(p.calls(), 1);
    }
}

void TestStructured::providerFailuresAreNotRepaired() {
    for (FailureKind k : {FailureKind::Offline, FailureKind::ConsentRequired, FailureKind::Timeout, FailureKind::Refusal}) {
        ScriptedModelProvider p("claude-mock", constrainedCaps(), {failure(k), reply(kGoodPlan)});
        StructuredResult rep;
        QVERIFY(!requestPlanStructured(p, "plan", {}, &rep).ok());
        QCOMPARE(rep.failure.kind, k);
        QCOMPARE(p.calls(), 1);
    }
}

void TestStructured::constrainedVersusUnconstrainedRequests() {
    ScriptedModelProvider c("claude-mock", constrainedCaps(), {reply(kGoodPlan)});
    StructuredResult rc;
    QVERIFY(requestPlanStructured(c, "plan", {}, &rc).ok());
    QVERIFY(rc.constrained);
    QVERIFY(c.lastRequest().outputSchema.has_value());
    QVERIFY(*c.lastRequest().outputSchema == planOutputSchema());
    ScriptedModelProvider u("local-mock", unconstrainedCaps(), {reply(std::string("Sure:\n") + kGoodPlan + "\nEnjoy!")});
    StructuredResult ru;
    auto plan = requestPlanStructured(u, "plan", {}, &ru);
    QVERIFY2(plan.ok(), plan.ok() ? "" : plan.error().message.c_str());
    QVERIFY(!ru.constrained);
    QVERIFY(!u.lastRequest().outputSchema.has_value());
    QVERIFY(u.lastRequest().system.find("JSON Schema") != std::string::npos);
    QVERIFY(u.lastRequest().system.find("additionalProperties") != std::string::npos);
    QVERIFY(ru.last.ok);
}

void TestStructured::fallbackIsOfflineOnly() {
    const std::string bad = withField(kGoodPlan, R"("tempo":100)", R"("tempo":999)");
    ScriptedModelProvider p("claude-mock", constrainedCaps(), {reply(bad)});
    FallbackReport rep;
    auto plan = planWithStructuredFallback(&p, "ambient at 70 bpm", 7, &rep);
    QVERIFY(plan.ok());
    QVERIFY(!rep.usedProvider);
    QVERIFY(rep.note.find("structured.semantic") != std::string::npos);
    QVERIFY(rep.note.find("algorithmic") != std::string::npos);
    QCOMPARE(p.calls(), 2);
    QCOMPARE(rep.retries.attempts, 2);
    ScriptedModelProvider good("claude-mock", constrainedCaps(), {reply(kGoodPlan)});
    FallbackReport rep2;
    auto p2 = planWithStructuredFallback(&good, "x", 7, &rep2);
    QVERIFY(p2.ok());
    QVERIFY(rep2.usedProvider);
    QCOMPARE(p2.value().title, std::string("Night Drive"));
    FallbackReport rep3;
    QVERIFY(planWithStructuredFallback(nullptr, "x", 7, &rep3).ok());
    QVERIFY(!rep3.usedProvider);
}

// MG-4802: each answer is handed on before it is checked, the requests stay as they are, and "not stored" ends the asking.
void TestStructured::answersAreHandedOnFirst() {
    const std::string bad = withField(kGoodPlan, R"("tempo":100)", R"("tempo":999)");
    ScriptedModelProvider plain("claude-mock", constrainedCaps(), {reply(bad), reply(kGoodPlan)});
    QVERIFY(requestPlanStructured(plain, "plan", {}).ok());
    ScriptedModelProvider p("claude-mock", constrainedCaps(), {reply(bad), reply(kGoodPlan)});
    std::vector<std::string> got;
    StructuredOptions o;
    o.received = [&](const StructuredResponse& r) {
        got.push_back(r.text);
        return true;
    };
    QVERIFY(requestPlanStructured(p, "plan", o).ok());
    QCOMPARE(got, (std::vector<std::string>{bad, kGoodPlan}));
    QCOMPARE(p.calls(), 2);
    QCOMPARE(p.lastRequest().system, plain.lastRequest().system);
    QCOMPARE(p.lastRequest().turns.size(), plain.lastRequest().turns.size());
    for (std::size_t i = 0; i < p.lastRequest().turns.size(); ++i) QCOMPARE(p.lastRequest().turns[i].text, plain.lastRequest().turns[i].text);
    ScriptedModelProvider full("claude-mock", constrainedCaps(), {reply(bad), reply(kGoodPlan)});
    o.received = [](const StructuredResponse&) { return false; };
    QVERIFY(!requestPlanStructured(full, "plan", o).ok());
    QCOMPARE(full.calls(), 1);
    QCOMPARE(planFromKeptText(kGoodPlan).value().title, std::string("Night Drive"));
    QVERIFY(!planFromKeptText(bad).ok());
    QVERIFY(!planFromKeptText("Sure! Lovely.").ok());
}

void TestStructured::attemptBoundIsClamped() {
    const std::string bad = withField(kGoodPlan, R"("tempo":100)", R"("tempo":999)");
    ScriptedModelProvider p("claude-mock", constrainedCaps(), {reply(bad)});
    StructuredOptions many;
    many.maxAttempts = 50;
    StructuredResult rep;
    QVERIFY(!requestPlanStructured(p, "plan", many, &rep).ok());
    QCOMPARE(p.calls(), 4);
    ScriptedModelProvider q("claude-mock", constrainedCaps(), {reply(bad)});
    StructuredOptions none;
    none.maxAttempts = 0;
    QVERIFY(!requestPlanStructured(q, "plan", none, &rep).ok());
    QCOMPARE(q.calls(), 1);
}

void TestStructured::hostileRepliesAreRejected() {
    auto code = [](const Result<Json>& r) { return r.ok() ? std::string("OK") : r.error().code; };
    QCOMPARE(code(parseStructuredReply(R"({"a":1,"a":2})", true)), std::string("structured.parse"));         // duplicate key
    QCOMPARE(code(parseStructuredReply("{\"a\":\"\xC3\x28\"}", true)), std::string("structured.parse"));     // invalid UTF-8
    QCOMPARE(code(parseStructuredReply("{\"a\":\"\xE2\x82\"}", true)), std::string("structured.parse"));     // truncated sequence
    QCOMPARE(code(parseStructuredReply("{\"a\":\"\xC3\xA9\xE2\x82\xAC\xF0\x9F\x8E\xB5\"}", true)), std::string("OK"));  // valid multi-byte
    QCOMPARE(code(parseStructuredReply(R"({"a":1e999999})", true)), std::string("structured.parse"));        // out of range
    QCOMPARE(code(parseStructuredReply("prose \xFF {\"a\":1}", false)), std::string("structured.no_json"));
}

// MG-173 amendment (engine catalogue): the model is told which engine ids exist; every listed id is valid.
void TestStructured::engineCatalogIsValidBoundedAndDeterministic() {
    const auto& reg = gen::GeneratorRegistry::builtin();
    for (const char* prompt : {"", "plan", "energetic synthwave track, 128 bpm", "melancholic ambient piece in A minor", "calm piano piece in D major"}) {
        const EngineCatalog cat = planEngineCatalog(prompt);
        QCOMPARE(int(cat.roles.size()), int(TrackRole::Other) + 1);
        for (const auto& [role, ids] : cat.roles) {
            QVERIFY2(!ids.empty(), roleName(role).c_str());
            QVERIFY(ids.size() <= kMaxEngineIdsPerRole);
            for (const auto& id : ids) {
                QVERIFY2(reg.contains(id) && reg.enabled(id), id.c_str());
                QCOMPARE(std::count(ids.begin(), ids.end(), id), std::ptrdiff_t(1));
            }
        }
        const std::string sys = planSystemPrompt(prompt);
        QCOMPARE(sys, planSystemPrompt(prompt));  // deterministic
        // Every id listed after the catalogue header is a registry member, one line per role.
        const auto at = sys.find("Allowed engine ids by role:");
        QVERIFY(at != std::string::npos);
        const std::string list = sys.substr(at, sys.find("\nNever") - at);
        int lines = 0;
        std::size_t pos = list.find('\n');
        while (pos != std::string::npos) {
            const auto next = list.find('\n', pos + 1);
            const std::string line = list.substr(pos + 1, next == std::string::npos ? std::string::npos : next - pos - 1);
            const auto colon = line.find(": ");
            QVERIFY2(colon != std::string::npos, line.c_str());
            QVERIFY(roleFromName(line.substr(0, colon)).ok());
            const std::string rest = line.substr(colon + 2) + ", ";
            for (std::size_t b = 0, e = rest.find(", "); e != std::string::npos; b = e + 2, e = rest.find(", ", b))
                QVERIFY2(reg.contains(rest.substr(b, e - b)), line.c_str());
            ++lines;
            pos = next;
        }
        QCOMPARE(lines, int(TrackRole::Other) + 1);
    }
    QCOMPARE(planSystemPrompt(), planSystemPrompt(""));
    // The requested genre's own strategy comes first for its roles.
    const EngineCatalog synth = planEngineCatalog("energetic synthwave track, 128 bpm");
    QCOMPARE(synth.genre, std::string("synthwave"));
    QCOMPARE(synth.forRole(TrackRole::Drums).front(), std::string("drums_rock"));
    QCOMPARE(synth.forRole(TrackRole::Lead).front(), std::string("contour_wave"));
    const EngineCatalog amb = planEngineCatalog("melancholic ambient piece in A minor");
    QCOMPARE(amb.genre, std::string("ambient"));
    QCOMPARE(amb.forRole(TrackRole::Pad).front(), std::string("ambient_texture"));
    QVERIFY(planEngineCatalog("calm piano piece").genre.empty());
}

void TestStructured::planSchemaConstrainsEngineIds() {
    for (const char* prompt : {"", "energetic synthwave track, 128 bpm"}) {
        const Json schema = planOutputSchema(prompt);
        const auto rep = checkProviderSchema(schema);
        QVERIFY2(rep.ok, rep.problems.empty() ? "" : rep.problems.front().c_str());
        QCOMPARE(rep.optionalParameters, 8);  // unchanged by the amendment
        QCOMPARE(rep.unionParameters, 0);
        const Json& engine = schema["properties"]["tracks"]["items"]["properties"]["engine"];
        QCOMPARE(engine["type"].asString(), std::string("string"));
        QVERIFY(engine["enum"].isArray());
        std::vector<std::string> ids;
        for (const auto& e : engine["enum"].asArray()) ids.push_back(e.asString());
        QVERIFY(std::is_sorted(ids.begin(), ids.end()));
        QVERIFY(ids == planEngineCatalog(prompt).allIds());
        QVERIFY(ids.size() <= kMaxEngineIdsPerRole * (std::size_t(TrackRole::Other) + 1));
        QVERIFY(schema.dump().size() < 8192);
        QVERIFY(schema == planOutputSchema(prompt));  // deterministic
    }
    // Invented ids are now schema violations naming the field; the semantic check stays strict on its own.
    const Json invented = parse(withField(kGoodPlan, R"("engine":"bass_octave")", R"("engine":"no_such_engine")"));
    const auto viol = validateJsonSchema(invented, planOutputSchema());
    QVERIFY(viol.has_value());
    QCOMPARE(viol->path, std::string("/tracks/1/engine"));
    auto semantic = planFromJson(invented);
    QVERIFY(!semantic.ok());
    QCOMPARE(semantic.error().code, std::string("plan.engine"));
    QVERIFY(!validateJsonSchema(parse(kGoodPlan), planOutputSchema()).has_value());
}

void TestStructured::inventedEngineIsRepairedWithRoleList() {
    const std::string invented = withField(kGoodPlan, R"({"role":"drums","engine":"drums_rock"})", R"({"role":"drums","engine":"synthwave_pulse_kick"})");
    const std::string prompt = "energetic synthwave track, 128 bpm";
    for (const auto& caps : {constrainedCaps(), unconstrainedCaps()}) {
        ScriptedModelProvider p("mock", caps, {reply(invented), reply(kGoodPlan)});
        StructuredResult rep;
        auto plan = requestPlanStructured(p, prompt, {}, &rep);
        QVERIFY2(plan.ok(), plan.ok() ? "" : plan.error().message.c_str());
        QCOMPARE(rep.attempts, 2);
        QCOMPARE(int(rep.failures.size()), 1);
        QVERIFY2(rep.failures[0].find("/tracks/0/engine") != std::string::npos, rep.failures[0].c_str());
        QVERIFY(p.lastRequest().system.find("Allowed engine ids by role:") != std::string::npos);
        const std::string& repair = p.lastRequest().turns.back().text;
        QVERIFY2(repair.find("Track 0 (drums): engine 'synthwave_pulse_kick' is not a valid engine id") != std::string::npos, repair.c_str());
        std::string drums;
        const EngineCatalog cat = planEngineCatalog(prompt);
        for (const auto& id : cat.forRole(TrackRole::Drums)) drums += (drums.empty() ? "" : ", ") + id;
        QVERIFY2(repair.find("use exactly one of: " + drums + ".") != std::string::npos, repair.c_str());
        QVERIFY(repair.find("Track 1") == std::string::npos);  // valid tracks are not named
        QVERIFY(repair.size() < 3000);
    }
}

void TestStructured::alwaysInventedEngineFallsBackOffline() {
    const std::string invented = withField(kGoodPlan, R"({"role":"lead","engine":"contour_wave"})", R"({"role":"lead","engine":"gentle_piano"})");
    const std::string prompt = "calm piano piece in D major, 2 minutes";
    ScriptedModelProvider p("local-mock", unconstrainedCaps(), {reply(invented)});
    FallbackReport rep;
    auto plan = planWithStructuredFallback(&p, prompt, 7, &rep);
    QVERIFY(plan.ok());
    QVERIFY(!rep.usedProvider);
    QCOMPARE(p.calls(), 2);
    QVERIFY(rep.note.find("algorithmic fallback") != std::string::npos);
    QCOMPARE(plan.value().provenance, std::string("algorithmic"));
    QVERIFY(p.lastRequest().turns.back().text.find("'gentle_piano' is not a valid engine id") != std::string::npos);
    FallbackReport offline;  // the fallback is exactly the offline planner
    QVERIFY(planToJson(plan.value()) == planToJson(planWithStructuredFallback(nullptr, prompt, 7, &offline).value()));
}

void TestStructured::engineRepairHintIsBounded() {
    const EngineCatalog cat = planEngineCatalog("plan");
    const std::string hint = engineRepairHint(parse(withField(kGoodPlan, R"("engine":"bass_octave")", R"("engine":"neural:old")")), cat);
    QVERIFY2(hint.find("Track 1 (bass): engine 'neural:old' is not a valid engine id") != std::string::npos, hint.c_str());
    QVERIFY(engineRepairHint(parse(kGoodPlan), cat).empty());
    QVERIFY(engineRepairHint(parse("{}"), cat).empty());
    // Hostile ids are clipped and sanitised; at most four tracks are named.
    std::string tracks;
    for (int i = 0; i < 6; ++i) tracks += std::string(i ? "," : "") + R"({"role":"lead","engine":"bad\" id )" + std::string(200, 'z') + R"("})";
    const std::string many = withField(kGoodPlan, R"([{"role":"drums","engine":"drums_rock"},{"role":"bass","engine":"bass_octave"},{"role":"lead","engine":"contour_wave"}])",
                                       "[" + tracks + "]");
    const std::string h = engineRepairHint(parse(many), cat);
    QVERIFY(h.find("Track 3") != std::string::npos);
    QVERIFY(h.find("Track 4") == std::string::npos);
    QVERIFY(h.find('"') == std::string::npos);
    QVERIFY(h.find(std::string(65, 'z')) == std::string::npos);
}

MG_QTEST_GUILESS_MAIN(test_structured, TestStructured)
#include "test_structured.moc"
