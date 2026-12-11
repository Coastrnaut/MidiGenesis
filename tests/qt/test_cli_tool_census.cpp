// MG-1213: the CLI tool census. Every role's real tool set goes through the bridge host (MG-1211) and the bridge's
// tools/list (MG-1210) in memory; the census against the API definitions passes, and planted faults fail and are named.
// No provider request, no CLI process. Contract: specs/1213-mg-1213-cli-tool-census/contracts/census.md.
#include "mg_test_main.h"
#include <QtTest>

#include "bridge_host.h"
#include "bridge_server.h"
#include "cli_tool_census.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::clibridge;

namespace {
class HostLink : public BridgeLink {
public:
    explicit HostLink(BridgeHost& h) : host(h) {}
    std::optional<Json> request(const Json& m) override { return host.handle(m); }
    BridgeHost& host;
};

const char* kPlan = "MGL 1\nCOMPOSITION \"Census\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

std::vector<ToolDefinition> defs(const std::vector<ClientTool>& tools) {
    std::vector<ToolDefinition> d;
    for (const auto& t : tools) d.push_back(t.definition);
    return d;
}
// The tools/list result the CLI would see for these tools.
std::vector<Json> bridgeListing(BridgeHost& host) {
    HostLink link(host);
    McpBridgeServer server(link);
    if (!server.start()) return {};
    const auto reply = server.handleLine(R"({"jsonrpc":"2.0","id":1,"method":"tools/list"})");
    const Json answer = Json::parse(*reply.line).value();
    std::vector<Json> out;
    for (const auto& t : answer["result"]["tools"].asArray()) out.push_back(t);
    return out;
}
ClientTool tool(const char* name, const char* desc) {
    ClientTool t;
    t.definition.name = name;
    t.definition.description = desc;
    t.definition.inputSchema = Json::parse(R"({"type":"object","properties":{"track":{"type":"string"}},"required":["track"],"additionalProperties":false})").value();
    t.handler = [](const Json&) { return ToolOutcome{true, "ok"}; };
    return t;
}
std::vector<std::string> names(const Json& a) {
    std::vector<std::string> v;
    for (const auto& s : a.asArray()) v.push_back(s.asString());
    return v;
}
using Names = std::vector<std::string>;
}  // namespace

class CliToolCensusTest : public QObject {
    Q_OBJECT
private slots:
    // US1 / SC-001: every built-in role's tool set passes through the bridge with equal digests.
    void everyRoleCensusPasses() {
        mgl::Project p;
        p.plan = *mgl::parseText(kPlan).document;
        p.score = *mgl::compile(p.plan).composition;
        auto created = orch::CompositionState::create(p);
        QVERIFY(created.ok());
        const auto registry = mcp::inAppRegistry();
        auto policy = std::make_shared<orch::RoleToolPolicy>();
        policy->registryTool = mcp::registryToolResolver(registry);
        int withTools = 0;
        for (const auto& role : orch::builtinRoleProfiles()) {
            auto session = std::make_shared<orch::RoleToolSession>(role.id, created.state->current(), policy);
            const auto tools = session->clientTools(std::nullopt);
            BridgeHost host(tools, {});
            CensusInput in;
            in.apiTools = defs(tools);
            in.bridgeTools = bridgeListing(host);
            const Json c = cliToolCensus(in);
            QVERIFY2(c["pass"].asBool(false), role.id.c_str());
            QCOMPARE(c["tools"].asInt(-1), static_cast<std::int64_t>(tools.size()));
            const auto& exp = c["expected"].asArray();
            const auto& off = c["offered"].asArray();
            QCOMPARE(exp.size(), off.size());
            for (std::size_t i = 0; i < exp.size(); ++i) QCOMPARE(exp[i]["digest"].asString(), off[i]["digest"].asString());
            QCOMPARE(c["backend"].asString(), std::string("cli"));
            QVERIFY(c["mock"].asBool(false));
            QVERIFY(c["divergences"].contains("strict"));
            QVERIFY(c["divergences"].contains("per_turn_call_limit"));
            if (!tools.empty()) ++withTools;
        }
        QVERIFY(withTools >= 10);
    }
    // US1 scenarios 2-3 / SC-002: extra, missing, changed and duplicate fail and are named.
    void plantedExtraMissingChangedFail() {
        const std::vector<ClientTool> api{tool("read_track", "Read a track."), tool("score_summary", "Summary.")};
        BridgeHost good(api, {});
        const auto listing = bridgeListing(good);
        auto run = [&](std::vector<Json> bridge) {
            CensusInput in;
            in.apiTools = defs(api);
            in.bridgeTools = std::move(bridge);
            return cliToolCensus(in);
        };
        QVERIFY(run(listing)["pass"].asBool(false));
        auto extra = listing;
        extra.push_back(toolDefinitionJson(tool("shell", "Run a command.").definition));
        Json c = run(extra);
        QVERIFY(!c["pass"].asBool(true));
        QCOMPARE(names(c["extra"]), Names{"shell"});
        auto missing = listing;
        missing.pop_back();
        c = run(missing);
        QVERIFY(!c["pass"].asBool(true));
        QCOMPARE(names(c["missing"]), Names{"score_summary"});
        auto changed = listing;
        changed[0]["description"] = "Read a track, maybe.";
        c = run(changed);
        QVERIFY(!c["pass"].asBool(true));
        QCOMPARE(names(c["changed"]), Names{"read_track"});
        auto dup = listing;
        dup.push_back(listing[0]);
        c = run(dup);
        QVERIFY(!c["pass"].asBool(true));
        QCOMPARE(names(c["duplicate"]), Names{"read_track"});
    }
    // US2: the session-start list may only hold the bridge tools' CLI names.
    void sessionStartToolsChecked() {
        const std::vector<ClientTool> api{tool("read_track", "Read a track.")};
        BridgeHost host(api, {});
        CensusInput in;
        in.apiTools = defs(api);
        in.bridgeTools = bridgeListing(host);
        Json c = cliToolCensus(in);
        QCOMPARE(c["cli_offered"].asString(), std::string("not_reported"));
        QVERIFY(c["pass"].asBool(false));
        in.cliOffered = Names{cliToolName("read_track")};
        QVERIFY(cliToolCensus(in)["pass"].asBool(false));
        in.cliOffered->push_back("Bash");
        c = cliToolCensus(in);
        QVERIFY(!c["pass"].asBool(true));
        QCOMPARE(names(c["cli_unexpected"]), Names{"Bash"});
    }
    // US3: tools used, in order; an unoffered call fails.
    void usedToolsRecorded() {
        const std::vector<ClientTool> api{tool("read_track", "Read a track."), tool("score_summary", "Summary.")};
        BridgeHost host(api, {});
        CensusInput in;
        in.apiTools = defs(api);
        in.bridgeTools = bridgeListing(host);
        for (const char* n : {"score_summary", "read_track"}) {
            Json m = Json::object();
            m["op"] = "call";
            m["id"] = std::string("mcp-") + n;
            m["name"] = n;
            Json input = Json::object();
            input["track"] = "bass";
            m["input"] = input;
            host.handle(m);
        }
        in.used = host.toolsCalled();
        Json c = cliToolCensus(in);
        QVERIFY(c["pass"].asBool(false));
        QCOMPARE(names(c["used"]), (Names{"score_summary", "read_track"}));
        in.used.push_back("shell");
        c = cliToolCensus(in);
        QVERIFY(!c["pass"].asBool(true));
        QCOMPARE(names(c["used_not_offered"]), Names{"shell"});
    }
    // Edge case: a plan-only cell (no tools on either side) passes.
    void emptySetPasses() {
        const Json c = cliToolCensus(CensusInput{});
        QVERIFY(c["pass"].asBool(false));
        QCOMPARE(c["tools"].asInt(-1), std::int64_t{0});
    }
};

MG_QTEST_GUILESS_MAIN(test_cli_tool_census, CliToolCensusTest)
#include "test_cli_tool_census.moc"
