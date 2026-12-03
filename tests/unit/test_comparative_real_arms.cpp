// MG-286 real-model arm plumbing (owner, 2026-12-01: "Build + Qwen + Claude"). Scripted mock providers only: these
// tests prove the arm procedure (matched budgets, repair turns, the read-only MGL tools, failure handling, A4 from the
// claude-direct-mgl plan, report fields), never model quality. Mock cells are marked and never count as results; the
// real runs are made by the developer tool tests/tools/real_validation.cpp (bench) and are not part of CTest.
#include "mg_test_main.h"
#include <QtTest>

#include <set>

#include "midigenesis/ai/provider.h"
#include "midigenesis/evolution/comparative_benchmark.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::bench;

namespace {

const char* kPlan = R"(MGL 1
COMPOSITION "Mock plan"
KEY A_MINOR
TEMPO 96
METER 4/4
SECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }
SECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }
HARMONY main { Am | F | C | G }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO }
)";

StructuredResponse endTurn(const std::string& text) {
    StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    r.usage = {100, 40, 0, 0, true};
    r.model = "mock-model";
    return r;
}
StructuredResponse toolUse(const std::string& name, const Json& input) {
    StructuredResponse r;
    r.ok = true;
    r.toolCalls = {ToolCall{"toolu_1", name, input}};
    r.stopReason = StopReason::ToolUse;
    r.stopReasonRaw = "tool_use";
    r.usage = {120, 30, 0, 0, true};
    r.model = "mock-model";
    return r;
}

// Records every request it forwards (the mock keeps only the last one).
class Recorder : public ModelProvider {
public:
    explicit Recorder(ModelProvider& inner) : inner_(inner) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    StructuredResponse send(const StructuredRequest& req) override {
        requests.push_back(req);
        return inner_.send(req);
    }
    std::vector<StructuredRequest> requests;

private:
    ModelProvider& inner_;
};

Prompt prompt() {
    Prompt p;
    p.id = "Q001";
    p.text = "A calm test piece in A minor for bass and keys";
    p.tempoHint = 96;
    return p;
}

RealArmBudget mockBudget() {
    RealArmBudget b;
    b.allowMock = true;
    return b;
}

BenchConfig smallConfig() {
    BenchConfig c;
    c.seeds = {7};
    c.critiqueBudget = 4;
    c.resamples = 200;
    return c;
}

}  // namespace

class TestComparativeRealArms : public QObject {
    Q_OBJECT
private slots:
    void definitions() {
        QCOMPARE(realArms().size(), std::size_t(4));
        std::set<std::string> ids;
        for (const auto& a : realArms()) ids.insert(a.id);
        QVERIFY(ids.count("local-llm") && ids.count("local-llm-tools") && ids.count("claude-direct-mgl") && ids.count("claude-tools"));
        QVERIFY(findRealArm("A0") == nullptr);
        QCOMPARE(findRealArm("claude-tools")->mode, RealArmMode::ToolLoop);
        QCOMPARE(findRealArm("local-llm")->provider, std::string("local"));
        const auto tools = realArmTools(7);
        QCOMPARE(tools.size(), std::size_t(2));
        for (const auto& t : tools) {
            QVERIFY(t.definition.strict);
            QCOMPARE(t.definition.inputSchema["additionalProperties"].asBool(true), false);
        }
        RealArmBudget bad;
        bad.maxRepairs = 9;
        QCOMPARE(validateRealBudget(bad).error().code, std::string("bench.bad_config"));
        QVERIFY(realArmSystemPrompt().find("MGL 1 quick reference") != std::string::npos);
        QVERIFY(realArmSystemPrompt().find("bass_octave") != std::string::npos);
        QVERIFY(realArmSystemPrompt().size() < 9000);   // fits the local model's context with room for the answer
    }
    void extractsPlans() {
        QCOMPARE(extractMgl(kPlan), std::string(kPlan));
        QCOMPARE(extractMgl(std::string("Here it is:\n```mgl\n") + kPlan + "```\nDone."), std::string(kPlan));
        QCOMPARE(extractMgl("no plan here"), std::string());
        QCOMPARE(extractMgl("  {\"mgl_version\": 1}"), std::string("{\"mgl_version\": 1}"));
    }
    void mockRefusedByDefault() {
        ScriptedModelProvider p("claude-mock", claudeCapabilities(), {endTurn(kPlan)});
        Cell c;
        auto r = generateRealArm("claude-direct-mgl", prompt(), 7, smallConfig(), RealArmBudget{}, p, &c);
        QCOMPARE(r.error().code, std::string("bench.mock_refused"));
        QCOMPARE(p.calls(), 0);
        QCOMPARE(c.status, std::string("failed"));
        QVERIFY(c.mock);
    }
    void directArmAcceptsAPlan() {
        ScriptedModelProvider p("claude-mock", claudeCapabilities(), {endTurn(std::string("```\n") + kPlan + "```")});
        Cell c;
        std::string mgl;
        auto r = generateRealArm("claude-direct-mgl", prompt(), 7, smallConfig(), mockBudget(), p, &c, &mgl);
        QVERIFY2(r.ok(), c.error.c_str());
        QCOMPARE(c.status, std::string("ok"));
        QVERIFY(c.real && c.mock);
        QCOMPARE(c.requests, 1);
        QCOMPARE(c.repairs, 0);
        QCOMPARE(c.inputTokens, std::int64_t(100));
        QCOMPARE(c.outputTokens, std::int64_t(40));
        QCOMPARE(c.outcomes.size(), std::size_t(5));
        QCOMPARE(c.midiSha256.size(), std::size_t(64));
        QCOMPARE(mgl, std::string(kPlan));
        QCOMPARE(c.model, std::string("mock-model"));
        // same plan + seed => same MIDI (the compiler is deterministic)
        ScriptedModelProvider q("claude-mock", claudeCapabilities(), {endTurn(kPlan)});
        Cell d;
        QVERIFY(generateRealArm("claude-direct-mgl", prompt(), 7, smallConfig(), mockBudget(), q, &d).ok());
        QCOMPARE(d.midiSha256, c.midiSha256);
    }
    void repairTurnCarriesDiagnostics() {
        ScriptedModelProvider p("local-mock", claudeCapabilities(), {endTurn("MGL 1\nTRACK { broken"), endTurn(kPlan)});
        Recorder rec(p);
        Cell c;
        QVERIFY(generateRealArm("local-llm", prompt(), 7, smallConfig(), mockBudget(), rec, &c).ok());
        QCOMPARE(c.requests, 2);
        QCOMPARE(c.repairs, 1);
        QCOMPARE(rec.requests.size(), std::size_t(2));
        const auto& second = rec.requests[1];
        QCOMPARE(second.turns.size(), std::size_t(3));   // user, assistant (the broken answer), user (diagnostics)
        QCOMPARE(second.turns[1].role, std::string("assistant"));
        QVERIFY(second.turns[2].text.find("Diagnostics") != std::string::npos);
    }
    void invalidAfterRepairsFails() {
        ScriptedModelProvider p("local-mock", claudeCapabilities(), {endTurn("not a plan")});
        RealArmBudget b = mockBudget();
        b.maxRepairs = 1;
        Cell c;
        auto r = generateRealArm("local-llm", prompt(), 7, smallConfig(), b, p, &c);
        QCOMPARE(r.error().code, std::string("bench.real.invalid_plan"));
        QCOMPARE(c.requests, 2);
        QCOMPARE(c.status, std::string("failed"));
        QVERIFY(c.error.rfind("bench.real.invalid_plan", 0) == 0);
    }
    void providerFailureStopsTheCell() {
        StructuredResponse f;
        f.ok = false;
        f.failure = makeFailure(FailureKind::RateLimited, "http.429", "rate limited", 429);
        ScriptedModelProvider p("claude-mock", claudeCapabilities(), {f, endTurn(kPlan)});
        Cell c;
        auto r = generateRealArm("claude-direct-mgl", prompt(), 7, smallConfig(), mockBudget(), p, &c);
        QVERIFY(!r.ok());
        QCOMPARE(p.calls(), 1);   // never resent
        QCOMPARE(c.error, std::string("http.429"));
        QCOMPARE(c.status, std::string("failed"));
    }
    void toolArmUsesTheReadOnlyTools() {
        Json in = Json::object();
        in["mgl"] = kPlan;
        ScriptedModelProvider p("claude-mock", claudeCapabilities(), {toolUse("mgl_check", in), endTurn(kPlan)});
        Recorder rec(p);
        Cell c;
        auto r = generateRealArm("claude-tools", prompt(), 7, smallConfig(), mockBudget(), rec, &c);
        QVERIFY2(r.ok(), c.error.c_str());
        QCOMPARE(c.toolCalls, 1);
        QCOMPARE(c.requests, 2);
        QCOMPARE(rec.requests.front().tools.size(), std::size_t(2));
        // the tool result went back in the second request
        const auto& turns = rec.requests[1].turns;
        QVERIFY(!turns.back().toolResults.empty());
        QVERIFY(turns.back().toolResults.front().content.find("\"ok\":true") != std::string::npos);
    }
    void matchedBudgetsAcrossArms() {
        std::vector<StructuredRequest> firsts;
        for (const auto& arm : realArms()) {
            ScriptedModelProvider p("mock", claudeCapabilities(), {endTurn(kPlan)});
            Recorder rec(p);
            Cell c;
            QVERIFY(generateRealArm(arm.id, prompt(), 7, smallConfig(), mockBudget(), rec, &c).ok());
            firsts.push_back(rec.requests.front());
        }
        for (const auto& r : firsts) {
            QCOMPARE(r.system, firsts.front().system);
            QCOMPARE(r.turns.front().text, firsts.front().turns.front().text);
            QCOMPARE(r.maxTokens, firsts.front().maxTokens);
            QCOMPARE(r.maxTokens, 8192);
        }
        QVERIFY(firsts[0].tools.empty());        // local-llm
        QCOMPARE(firsts[1].tools.size(), std::size_t(2));  // local-llm-tools
    }
    void a4AndReport() {
        ScriptedModelProvider p("claude-mock", claudeCapabilities(), {endTurn(kPlan)});
        Cell src;
        auto comp = generateRealArm("claude-direct-mgl", prompt(), 7, smallConfig(), mockBudget(), p, &src);
        QVERIFY(comp.ok());
        Cell a4;
        refineToA4(comp.value(), prompt(), 7, smallConfig(), src, &a4);
        QCOMPARE(a4.arm, std::string("A4"));
        QCOMPARE(a4.status, std::string("ok"));
        QCOMPARE(a4.requests, 0);
        QVERIFY(a4.proposals == smallConfig().critiqueBudget || a4.note.find("skipped") != std::string::npos);
        QVERIFY(a4.mock);
        // report: real fields serialized and read back; mock cells never enter a comparison or the cost
        BenchReport r;
        r.config = smallConfig();
        r.promptSet = "tuning";
        Cell a1 = src;
        a1.arm = "A1";
        a1.real = false;
        a1.mock = false;
        r.cells = {a1, src, a4};
        computeComparisons(r);
        for (const auto& c : r.comparisons)
            if (c.comparison == "A4 vs A1" || c.comparison == "claude-direct-mgl vs A1") QVERIFY(!c.run);
        Json j = reportToJson(r);
        QCOMPARE(j["cost"]["usd"].asDouble(), 0.0);   // mock cells are not counted
        bool sawReal = false;
        for (const auto& c : j["cells"].asArray())
            if (c["real"].asBool()) { sawReal = true; QVERIFY(c["mock"].asBool()); QCOMPARE(c["requests"].isNumber(), true); }
        QVERIFY(sawReal);
        auto back = reportFromJson(j);
        QVERIFY2(back.ok(), back.ok() ? "" : back.error().message.c_str());
        QCOMPARE(reportToJson(back.value()).dump(), j.dump());
        // a non-real cell of an unknown arm is refused
        Json broken = j;
        JsonArray cells = broken["cells"].asArray();
        Json bad = cells.front();
        bad["arm"] = "claude-tools";
        cells.push_back(bad);
        broken["cells"] = Json(cells);
        QCOMPARE(reportFromJson(broken).error().code, std::string("bench.bad_report"));
    }
    void realCellsEnterTheExploratoryComparisons() {
        BenchReport r;
        r.config = smallConfig();
        for (int i = 0; i < 6; ++i)
            for (const char* arm : {"A1", "claude-direct-mgl"}) {
                Cell c;
                c.arm = arm;
                c.promptId = "Q" + std::to_string(i);
                c.seed = 7;
                c.status = "ok";
                c.real = std::string(arm) != "A1";
                c.usd = c.real ? 0.01 : 0.0;
                c.requests = c.real ? 1 : 0;
                for (const auto& o : outcomes()) c.outcomes[o.id] = (c.real ? 0.6 : 0.5) + 0.01 * i;
                r.cells.push_back(c);
            }
        computeComparisons(r);
        int found = 0;
        for (const auto& c : r.comparisons)
            if (c.comparison == "claude-direct-mgl vs A1") {
                ++found;
                QVERIFY(c.run);
                QVERIFY(!c.primary);   // exploratory: never in the Holm family
                QCOMPARE(c.pairs, 6);
            }
        QCOMPARE(found, 5);
        QCOMPARE(r.family.size(), std::size_t(12));
        Json j = reportToJson(r);
        QCOMPARE(j["cost"]["network_calls"].asInt(), std::int64_t(6));
        QVERIFY(std::abs(j["cost"]["usd"].asDouble() - 0.06) < 1e-9);
        bool run = false;
        for (const auto& b : j["blocked_arms"].asArray())
            if (b["id"].asString() == "claude-direct-mgl") run = b["status"].asString() == "run";
        QVERIFY(run);
    }
};

MG_QTEST_GUILESS_MAIN(test_comparative_real_arms, TestComparativeRealArms)
#include "test_comparative_real_arms.moc"
