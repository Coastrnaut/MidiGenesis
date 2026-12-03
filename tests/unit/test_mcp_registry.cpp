// MG-183 MCP tool registry: every tool is a typed contract (stable name, title, description, version, bounded input schema,
// output schema, closed capability set, one side-effect class). The export validates against docs/mcp/tool-registry.schema.json;
// duplicate (also letter-case) names, bad names, unknown or shell/file/network capabilities, inconsistent side effects and
// unbounded or unsupported schemas are refused with the registry unchanged (oracle tests/fixtures/mcp/registry_cases.json);
// arguments are validated before a handler runs and outputs after it.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <string>

#include "../support/mcp_test_support.h"
#include "midigenesis/mcp/schema_validator.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/register_plan.h"

using namespace mg;
namespace mcp = mg::mcp;

namespace {

Json loadJson(const std::string& path) {
    auto j = Json::parse(mgtest::readText(path));
    if (!j.ok()) throw std::runtime_error("cannot parse " + path);
    return j.value();
}

Json fixture() { return loadJson(std::string(MG_FIXTURE_DIR) + "/mcp/registry_cases.json"); }

mcp::SideEffect sideEffectOf(const std::string& s) {
    if (s == "candidate_write") return mcp::SideEffect::CandidateWrite;
    if (s == "project_mutation") return mcp::SideEffect::ProjectMutation;
    return mcp::SideEffect::ReadOnly;
}

mcp::ToolSpec specFrom(const Json& j, int* calls = nullptr) {
    mcp::ToolSpec s;
    s.name = j["name"].asString();
    s.title = j["title"].asString();
    s.description = j["description"].asString();
    s.version = static_cast<int>(j["version"].asInt());
    for (const auto& c : j["capabilities"].asArray()) s.capabilities.push_back(c.asString());
    s.sideEffect = sideEffectOf(j["sideEffect"].asString());
    s.inputSchema = j["inputSchema"];
    s.outputSchema = j["outputSchema"];
    s.handler = [calls](const Json& args, mcp::ToolContext&) {
        if (calls) ++*calls;
        mcp::ToolOutcome o;
        o.structured = Json::object();
        o.structured["bar"] = args["bar"];
        return o;
    };
    return s;
}

Json merged(const Json& base, const Json& set) {
    Json out = base;
    for (const auto& [k, v] : set.asObject()) out[k] = v;
    return out;
}

std::string issuesText(const std::vector<mcp::ValidationIssue>& is) {
    std::string s;
    for (const auto& i : is) s += i.path + ": " + i.message + "\n";
    return s;
}

}  // namespace

class TestMcpRegistry : public QObject {
    Q_OBJECT
private slots:
    void registrySchemaExportValidates();
    void duplicateNamesRefused();
    void registrationFixtureCases();
    void forbiddenCapabilitiesRefused();
    void noShellFileOrNetworkTools();
    void argumentFixtureCases();
    void argumentsValidatedBeforeExecution();
    void outputAndHandlerFailuresBecomeErrors();
    void annotationsAndOrder();
    void mglToolsEndToEnd();
    void mglLintTool();  // MG-619
    void mglRegistersTool();  // MG-638
};

void TestMcpRegistry::registrySchemaExportValidates() {
    const Json schema = loadJson(std::string(MG_DOCS_DIR) + "/mcp/tool-registry.schema.json");
    const auto schemaIssues = mcp::checkSchema(schema, mcp::SchemaRules{false, true});
    QVERIFY2(schemaIssues.empty(), issuesText(schemaIssues).c_str());
    const auto reg = mcp::builtinRegistry();
    QVERIFY(reg.size() >= 2);
    const auto issues = mcp::validate(schema, reg.exportDocument());
    QVERIFY2(issues.empty(), issuesText(issues).c_str());
    // A registry with a test tool also validates; an export with a broken field does not.
    mcp::ToolRegistry r;
    QVERIFY(r.add(specFrom(fixture()["base"])).ok());
    QVERIFY(mcp::validate(schema, r.exportDocument()).empty());
    Json broken = r.exportDocument();
    broken["tools"].mutArray()[0]["sideEffect"] = Json("writes_files");
    QVERIFY(!mcp::validate(schema, broken).empty());
    // Empty registry exports an empty list that still validates.
    QVERIFY(mcp::validate(schema, mcp::ToolRegistry{}.exportDocument()).empty());
}

void TestMcpRegistry::duplicateNamesRefused() {
    const Json fx = fixture();
    mcp::ToolRegistry r;
    QVERIFY(r.add(specFrom(fx["base"])).ok());
    const Json before = r.exportDocument();
    for (const char* n : {"test.echo_bar", "Test.Echo_Bar", "TEST.ECHO_BAR"}) {
        Json j = fx["base"];
        j["name"] = Json(n);
        j["title"] = Json("Another title");
        auto st = r.add(specFrom(j));
        QVERIFY(!st.ok());
        QCOMPARE(QString::fromStdString(st.error().code), QString("mcp.registry.duplicate_name"));
    }
    QVERIFY(r.exportDocument() == before);
    QCOMPARE(QString::fromStdString(r.find("test.echo_bar")->title), QString("Echo a bar"));
}

void TestMcpRegistry::registrationFixtureCases() {
    const Json fx = fixture();
    int checked = 0;
    for (const auto& c : fx["registrations"].asArray()) {
        mcp::ToolRegistry r;
        QVERIFY(r.add(specFrom(fx["base"])).ok());
        const Json before = r.exportDocument();
        auto st = r.add(specFrom(merged(fx["base"], c["set"])));
        const std::string msg = c["name"].asString() + " expected " + c["code"].asString() + " got " + (st.ok() ? std::string("ok") : st.error().code);
        QVERIFY2(!st.ok() && st.error().code == c["code"].asString(), msg.c_str());
        QVERIFY(r.exportDocument() == before);
        ++checked;
    }
    QVERIFY(checked >= 35);
    mcp::ToolSpec noHandler = specFrom(merged(fx["base"], Json::parse(R"({"name":"t.z"})").value()));
    noHandler.handler = nullptr;
    mcp::ToolRegistry r;
    QCOMPARE(QString::fromStdString(r.add(std::move(noHandler)).error().code), QString("mcp.registry.no_handler"));
}

void TestMcpRegistry::forbiddenCapabilitiesRefused() {
    const Json base = fixture()["base"];
    for (const char* cap : {"shell", "shell.exec", "process.spawn", "file.write", "fs.read", "path.resolve", "net.connect",
                            "http.get", "url.fetch", "socket.open", "download.model", "cmd.run", "dir.list"}) {
        mcp::ToolRegistry r;
        Json j = base;
        JsonArray caps{Json(cap)};
        j["capabilities"] = Json(caps);
        auto st = r.add(specFrom(j));
        QVERIFY2(!st.ok() && st.error().code == "mcp.registry.forbidden_capability", cap);
        QCOMPARE(r.size(), std::size_t{0});
    }
    QVERIFY(mcp::containsForbiddenToken("Run_Shell"));
    QVERIFY(mcp::containsForbiddenToken("read-file"));
    QVERIFY(!mcp::containsForbiddenToken("profile.read"));  // whole segments only
    QVERIFY(!mcp::containsForbiddenToken("score.read"));
}

void TestMcpRegistry::noShellFileOrNetworkTools() {
    const auto reg = mcp::builtinRegistry();
    for (const auto* t : reg.tools()) {
        QVERIFY2(!mcp::containsForbiddenToken(t->name), t->name.c_str());
        for (const auto& c : t->capabilities) {
            QVERIFY(!mcp::containsForbiddenToken(c));
            QVERIFY(std::find(mcp::capabilitySet().begin(), mcp::capabilitySet().end(), c) != mcp::capabilitySet().end());
        }
        const Json entry = mcp::ToolRegistry::toolListEntry(*t);
        QCOMPARE(entry["annotations"]["openWorldHint"].asBool(true), false);
        // No input property accepts a path, URL or command.
        for (const auto& [prop, sub] : t->inputSchema["properties"].asObject()) {
            (void)sub;
            QVERIFY2(!mcp::containsForbiddenToken(prop), prop.c_str());
        }
    }
    for (const auto& c : mcp::capabilitySet()) QVERIFY(!mcp::containsForbiddenToken(c));
}

void TestMcpRegistry::argumentFixtureCases() {
    const Json fx = fixture();
    const Json& schema = fx["reference"];
    QVERIFY(mcp::checkSchema(schema, mcp::SchemaRules{true, true}).empty());
    for (const auto& v : fx["valid"].asArray()) {
        const auto is = mcp::validate(schema, v);
        QVERIFY2(is.empty(), issuesText(is).c_str());
    }
    int n = 0;
    for (const auto& c : fx["arguments"].asArray()) {
        const auto is = mcp::validate(schema, c["value"]);
        bool found = false;
        for (const auto& i : is) found = found || i.path == c["path"].asString();
        const std::string msg = c["name"].asString() + " expected issue at '" + c["path"].asString() + "' got:\n" + issuesText(is);
        QVERIFY2(found, msg.c_str());
        ++n;
    }
    QVERIFY(n >= 15);
    // Issue count is bounded.
    Json many = Json::object();
    for (int i = 0; i < 100; ++i) many["k" + std::to_string(i)] = Json(i);
    QVERIFY(mcp::validate(schema, many).size() <= mcp::kMaxIssues);
}

void TestMcpRegistry::argumentsValidatedBeforeExecution() {
    int calls = 0;
    mcp::ToolRegistry r;
    QVERIFY(r.add(specFrom(fixture()["base"], &calls)).ok());
    mcp::ToolContext ctx;
    auto bad = r.call("test.echo_bar", Json::parse(R"({"bar":"7"})").value(), ctx);
    QVERIFY(bad && bad->isError);
    QCOMPARE(calls, 0);
    QCOMPARE(QString::fromStdString(bad->structured["errors"].asArray()[0]["path"].asString()), QString("/bar"));
    auto ok = r.call("test.echo_bar", Json::parse(R"({"bar":7})").value(), ctx);
    QVERIFY(ok && !ok->isError);
    QCOMPARE(calls, 1);
    QCOMPARE(ok->structured["bar"].asInt(), std::int64_t{7});
    QVERIFY(!ok->text.empty());
    QVERIFY(!r.call("test.unknown", Json::object(), ctx).has_value());
}

void TestMcpRegistry::outputAndHandlerFailuresBecomeErrors() {
    const Json base = fixture()["base"];
    mcp::ToolRegistry r;
    auto wrongOut = specFrom(merged(base, Json::parse(R"({"name":"t.wrong_output"})").value()));
    wrongOut.handler = [](const Json&, mcp::ToolContext&) {
        mcp::ToolOutcome o;
        o.structured = Json::parse(R"({"bar":"not an integer"})").value();
        return o;
    };
    auto thrower = specFrom(merged(base, Json::parse(R"({"name":"t.thrower"})").value()));
    thrower.handler = [](const Json&, mcp::ToolContext&) -> mcp::ToolOutcome { throw std::runtime_error("secret internal detail"); };
    auto slow = specFrom(merged(base, Json::parse(R"({"name":"t.slow"})").value()));
    QVERIFY(r.add(std::move(wrongOut)).ok());
    QVERIFY(r.add(std::move(thrower)).ok());
    QVERIFY(r.add(std::move(slow)).ok());
    const Json args = Json::parse(R"({"bar":3})").value();
    mcp::ToolContext ctx;
    auto o1 = r.call("t.wrong_output", args, ctx);
    QVERIFY(o1 && o1->isError);
    QVERIFY(o1->text.find("output schema") != std::string::npos);
    auto o2 = r.call("t.thrower", args, ctx);
    QVERIFY(o2 && o2->isError);
    QVERIFY(o2->text.find("secret") == std::string::npos);
    mcp::ToolContext late;
    late.deadline = std::chrono::steady_clock::now() - std::chrono::seconds(1);
    auto o3 = r.call("t.slow", args, late);
    QVERIFY(o3 && o3->isError);
}

void TestMcpRegistry::annotationsAndOrder() {
    const Json base = fixture()["base"];
    mcp::ToolRegistry r;
    QVERIFY(r.add(specFrom(merged(base, Json::parse(R"({"name":"z.read"})").value()))).ok());
    QVERIFY(r.add(specFrom(merged(base, Json::parse(R"({"name":"m.cand","sideEffect":"candidate_write","capabilities":["score.read","candidate.write"]})").value()))).ok());
    QVERIFY(r.add(specFrom(merged(base, Json::parse(R"({"name":"a.mut","sideEffect":"project_mutation","capabilities":["project.mutate"]})").value()))).ok());
    const Json list = r.toolList();
    QCOMPARE(list.size(), std::size_t{3});
    QCOMPARE(QString::fromStdString(list.asArray()[0]["name"].asString()), QString("a.mut"));
    QCOMPARE(QString::fromStdString(list.asArray()[2]["name"].asString()), QString("z.read"));
    const auto& mut = list.asArray()[0]["annotations"];
    QVERIFY(!mut["readOnlyHint"].asBool(true) && mut["destructiveHint"].asBool(false) && !mut["idempotentHint"].asBool(true));
    const auto& cand = list.asArray()[1]["annotations"];
    QVERIFY(!cand["readOnlyHint"].asBool(true) && !cand["destructiveHint"].asBool(true));
    const auto& ro = list.asArray()[2]["annotations"];
    QVERIFY(ro["readOnlyHint"].asBool(false) && !ro["destructiveHint"].asBool(true) && ro["idempotentHint"].asBool(false));
    QCOMPARE(QString::fromStdString(list.asArray()[0]["_meta"]["io.midigenesis/sideEffect"].asString()), QString("project_mutation"));
    QVERIFY(r.toolList() == list);  // deterministic
}

void TestMcpRegistry::mglToolsEndToEnd() {
    const auto reg = mcp::builtinRegistry();
    QVERIFY(reg.find("mgl.validate") && reg.find("mgl.format"));
    const std::string plan = mgtest::readText(std::string(MG_FIXTURE_DIR) + "/mgl/text/reference_plan.mgl");
    QVERIFY(!plan.empty());
    mcp::ToolContext ctx;
    Json args = Json::object();
    args["source"] = Json(plan);
    auto v = reg.call("mgl.validate", args, ctx);
    QVERIFY(v && !v->isError);
    QVERIFY2(v->structured["ok"].asBool(false), v->text.c_str());
    QVERIFY(mcp::validate(reg.find("mgl.validate")->outputSchema, v->structured).empty());
    args["source"] = Json("this is not { valid mgl");
    auto bad = reg.call("mgl.validate", args, ctx);
    QVERIFY(bad && !bad->isError);
    QVERIFY(!bad->structured["ok"].asBool(true));
    QVERIFY(bad->structured["diagnostics"].size() >= 1);
    args["source"] = Json(plan);
    args["form"] = Json("json");
    auto f = reg.call("mgl.format", args, ctx);
    QVERIFY(f && !f->isError && f->structured["ok"].asBool(false));
    QVERIFY(Json::parse(f->structured["text"].asString()).ok());
    args["form"] = Json("yaml");
    auto badForm = reg.call("mgl.format", args, ctx);
    QVERIFY(badForm && badForm->isError);
}

// MG-619: one strict read-only lint tool whose findings equal the core lint result.
void TestMcpRegistry::mglLintTool() {
    const auto reg = mcp::builtinRegistry();
    const auto* spec = reg.find("mgl.lint");
    QVERIFY(spec);
    QCOMPARE(spec->sideEffect, mcp::SideEffect::ReadOnly);
    QCOMPARE(spec->capabilities, std::vector<std::string>{"mgl.read"});
    QVERIFY(!spec->inputSchema["additionalProperties"].asBool(true));
    QVERIFY(!spec->outputSchema["additionalProperties"].asBool(true));
    const std::string plan = mgtest::readText(std::string(MG_FIXTURE_DIR) + "/mgl/lint/p0/r0_01_ignition.mgl");
    QVERIFY(!plan.empty());
    mcp::ToolContext ctx;
    Json args = Json::object();
    args["source"] = Json(plan);
    auto r = reg.call("mgl.lint", args, ctx);
    QVERIFY(r && !r->isError);
    QVERIFY(mcp::validate(spec->outputSchema, r->structured).empty());
    QVERIFY(r->structured["parseOk"].asBool(false));
    QVERIFY(!r->structured["ok"].asBool(true));
    const auto core = mgl::lintPlan(*mgl::parseAny(plan).document);
    QCOMPARE(r->structured["findings"].size(), core.findings.size());
    for (std::size_t i = 0; i < core.findings.size(); ++i) {
        const Json& f = r->structured["findings"].asArray()[i];
        QCOMPARE(QString::fromStdString(f["rule"].asString()), QString::fromStdString(core.findings[i].rule));
        QCOMPARE(QString::fromStdString(f["hint"].asString()), QString::fromStdString(core.findings[i].hint));
        QCOMPARE(f["line"].asInt(), std::int64_t{core.findings[i].location.line});
    }
    args["source"] = Json("this is not { valid mgl");
    auto bad = reg.call("mgl.lint", args, ctx);
    QVERIFY(bad && !bad->isError);
    QVERIFY(!bad->structured["parseOk"].asBool(true) && !bad->structured["ok"].asBool(true));
    QVERIFY(bad->structured["findings"].size() >= 1);
    QVERIFY(mcp::validate(spec->outputSchema, bad->structured).empty());
    args["extra"] = Json(1);
    auto strict = reg.call("mgl.lint", args, ctx);
    QVERIFY(strict && strict->isError);
}

// MG-638: whole-mix register planner over MCP is read/propose only: the proposal comes back as text, nothing is applied.
void TestMcpRegistry::mglRegistersTool() {
    const auto reg = mcp::builtinRegistry();
    const auto* spec = reg.find("mgl.registers");
    QVERIFY(spec);
    QCOMPARE(spec->sideEffect, mcp::SideEffect::ReadOnly);
    QCOMPARE(spec->capabilities, std::vector<std::string>{"mgl.read"});
    QVERIFY(!spec->inputSchema["additionalProperties"].asBool(true));
    QVERIFY(!spec->outputSchema["additionalProperties"].asBool(true));
    const std::string plan = mgtest::readText(std::string(MG_FIXTURE_DIR) + "/mgl/register_planner/crowded.mgl");
    QVERIFY(!plan.empty());
    mcp::ToolContext ctx;
    Json args = Json::object();
    args["source"] = Json(plan);
    JsonArray seeds;
    seeds.push_back(Json(1));
    args["seeds"] = Json(seeds);
    auto r = reg.call("mgl.registers", args, ctx);
    QVERIFY(r && !r->isError);
    const auto errs = mcp::validate(spec->outputSchema, r->structured);
    for (const auto& e : errs) qWarning() << QString::fromStdString(e.path) << QString::fromStdString(e.message);
    QVERIFY(errs.empty());
    QVERIFY(r->structured["ok"].asBool(false) && r->structured["parseOk"].asBool(false));
    mgl::RegisterPlanOptions o;
    o.seeds = {1};
    const auto core = mgl::planRegisters(*mgl::parseAny(plan).document, o);
    QCOMPARE(r->structured["changed"].asBool(false), core.changed);
    QCOMPARE(QString::fromStdString(r->structured["proposedText"].asString()), QString::fromStdString(core.proposedText));
    QVERIFY(core.changed && core.afterMean < core.beforeMean);
    QVERIFY(!r->structured["proposedText"].asString().empty());

    Json bad = Json::object();
    bad["source"] = Json("this is not { valid mgl");
    auto b = reg.call("mgl.registers", bad, ctx);
    QVERIFY(b && !b->isError);
    QVERIFY(!b->structured["parseOk"].asBool(true) && !b->structured["ok"].asBool(true));
    QVERIFY(mcp::validate(spec->outputSchema, b->structured).empty());

    JsonArray four;
    for (int i = 1; i <= 4; ++i) four.push_back(Json(i));
    args["seeds"] = Json(four);
    auto tooMany = reg.call("mgl.registers", args, ctx);
    QVERIFY(tooMany && tooMany->isError);
}

MG_QTEST_APPLESS_MAIN(test_mcp_registry, TestMcpRegistry)
#include "test_mcp_registry.moc"
