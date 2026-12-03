// MG-199 tool fuzzing. Acceptance: adversarial JSON and timeout fixtures. Every registered tool is called with 48 seeded,
// schema-derived argument sets (valid, boundary, invalid, adversarial) through the full server path and must answer with a
// well-formed result conforming to its output contract or a typed error (mcp.<area>.<reason>: ...), within its budget and the
// result bound, without crashing. The adversarial fixture replays hostile JSON lines with their expected outcome and checks the
// server keeps serving; the timeout fixture shows the typed timeout error.
#include "mg_test_main.h"
#include <QtTest>

#include <chrono>
#include <fstream>
#include <string>
#include <thread>

#include "../support/mcp_fuzz.h"
#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/tool_registry.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {

std::string joinFirst(const std::vector<std::string>& v, std::size_t n) {
    std::string s;
    for (std::size_t i = 0; i < v.size() && i < n; ++i) s += v[i] + "\n";
    return s;
}

}  // namespace

class TestMcpFuzz : public QObject {
    Q_OBJECT
private slots:
    void everyToolSurvivesFuzzing() {
        const auto t0 = std::chrono::steady_clock::now();
        mgtest::FuzzStats st;
        try {
            st = mgtest::fuzzAllTools(199, 48, std::chrono::milliseconds(2000));
        } catch (const std::exception& e) {
            QFAIL((std::string("fuzz harness threw: ") + e.what()).c_str());
        }
        const auto s = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - t0).count();
        qInfo("fuzz: %zu tools, %zu calls, %zu ok results (%zu tools with at least one), %zu typed tool errors, %zu protocol errors, %lld s",
              st.tools, st.calls, st.okResults, st.toolsWithOkResult, st.toolErrors, st.protocolErrors, static_cast<long long>(s));
        QVERIFY2(st.failures.empty(), joinFirst(st.failures, 20).c_str());
        QCOMPARE(st.tools, mcp::builtinRegistry().size());
        QCOMPARE(st.calls, st.tools * 48);
        QVERIFY(st.okResults > st.tools);  // valid sets reach the handlers, not only the validator
        QVERIFY(st.toolErrors > st.tools);
    }

    void fuzzIsReproducible() {
        const auto a = mgtest::fuzzAllTools(7, 8, std::chrono::milliseconds(2000), "metrics.catalog");
        const auto b = mgtest::fuzzAllTools(7, 8, std::chrono::milliseconds(2000), "metrics.catalog");
        QCOMPARE(a.okResults, b.okResults);
        QCOMPARE(a.toolErrors, b.toolErrors);
        QCOMPARE(a.calls, std::size_t{8});
    }

    void adversarialFixture() {
        mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
        mcp::ServerOptions o;
        o.workspace = f.ws();
        mcp::McpServer server(mcp::builtinRegistry(), o);
        std::ifstream in(std::string(MG_FIXTURE_DIR) + "/mcp/fuzz/adversarial.jsonl", std::ios::binary);
        QVERIFY(in.good());
        std::string row;
        int cases = 0;
        std::string mismatches;
        const std::string ping = R"({"jsonrpc":"2.0","id":"after","method":"ping","params":{"_meta":{"io.modelcontextprotocol/protocolVersion":"2026-07-28","io.modelcontextprotocol/clientCapabilities":{}}}})";
        while (std::getline(in, row)) {
            if (row.empty()) continue;
            auto c = Json::parse(row);
            QVERIFY2(c.ok(), row.substr(0, 80).c_str());
            const std::string name = c.value()["name"].asString();
            const Json& expect = c.value()["expect"];
            auto out = server.handleLine(c.value()["line"].asString());
            QVERIFY2(out.has_value(), name.c_str());
            auto reply = Json::parse(*out);
            QVERIFY2(reply.ok(), name.c_str());
            const Json& r = reply.value();
            std::string actual;
            if (r.contains("error")) actual = "protocol_error " + std::to_string(r["error"]["code"].asInt());
            else if (r["result"]["isError"].asBool()) {
                const std::string text = r["result"]["content"].asArray()[0]["text"].asString();
                QVERIFY2(mgtest::typedErrorText(text), (name + ": " + text.substr(0, 120)).c_str());
                actual = "tool_error " + text.substr(0, text.find(':'));
            } else {
                actual = "ok";
            }
            std::string expected;
            if (expect.contains("protocol_error")) expected = "protocol_error " + std::to_string(expect["protocol_error"].asInt());
            else if (expect.contains("tool_error")) expected = "tool_error " + expect["tool_error"].asString();
            else if (expect.contains("ok")) expected = "ok";
            if (actual != expected) mismatches += name + ": expected '" + expected + "', got '" + actual + "'\n";
            QVERIFY2(out->size() <= mcp::kMaxToolResultBytes * 2 + 4096, name.c_str());
            auto pong = server.handleLine(ping);  // still serving
            QVERIFY2(pong && pong->find("\"result\"") != std::string::npos, name.c_str());
            ++cases;
        }
        QVERIFY2(mismatches.empty(), mismatches.c_str());
        QVERIFY(cases >= 25);
        qInfo("adversarial fixture: %d cases", cases);
    }

    void timeoutFixture() {
        // 1. Any real tool under an already expired budget answers mcp.tool.timeout (never a result, never a hang).
        mcp::ServerOptions o;
        o.toolBudget = std::chrono::milliseconds(-1);
        mcp::McpServer server(mcp::builtinRegistry(), o);
        auto r = server.handle(mgtest::toolCallRequest(1, "metrics.catalog", Json::object()));
        QVERIFY(r.has_value());
        const std::string text = (*r)["result"]["content"].asArray()[0]["text"].asString();
        QVERIFY2(text.rfind("mcp.tool.timeout: ", 0) == 0, text.c_str());
        QVERIFY((*r)["result"]["isError"].asBool());
        // 2. A slow tool (synthetic, 60 ms) under a 10 ms budget: typed timeout after it returns; the audit records an error.
        mcp::ToolRegistry reg = mcp::builtinRegistry();
        mcp::ToolSpec slow;
        slow.name = "test.slow";
        slow.title = "Slow test tool";
        slow.description = "Test-only tool that takes 60 ms.";
        slow.inputSchema = Json::parse(R"({"type":"object","additionalProperties":false,"properties":{},"required":[]})").value();
        slow.outputSchema = Json::parse(R"({"type":"object"})").value();
        slow.capabilities = {"catalog.read"};
        slow.handler = [](const Json&, mcp::ToolContext&) {
            std::this_thread::sleep_for(std::chrono::milliseconds(60));
            mcp::ToolOutcome out;
            out.structured = Json::object();
            return out;
        };
        mcp::addBuiltin(reg, std::move(slow));
        mcp::ServerOptions o2;
        o2.toolBudget = std::chrono::milliseconds(10);
        mcp::McpServer s2(std::move(reg), o2);
        const auto t0 = std::chrono::steady_clock::now();
        auto r2 = s2.handle(mgtest::toolCallRequest(2, "test.slow", Json::object()));
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        QVERIFY(r2.has_value());
        QVERIFY((*r2)["result"]["content"].asArray()[0]["text"].asString().rfind("mcp.tool.timeout: ", 0) == 0);
        QVERIFY(ms < 2000);
        QCOMPARE(s2.audit().entries().back().outcome, std::string("error"));
    }

    void registryErrorsAreTyped() {
        mcp::ToolContext ctx;
        const auto reg = mcp::builtinRegistry();
        auto bad = reg.call("metrics.catalog", args({{"limit", Json(0)}}), ctx);
        QVERIFY(bad && bad->isError);
        QVERIFY2(bad->text.rfind("mcp.tool.invalid_arguments: ", 0) == 0, bad->text.c_str());
        QVERIFY(mgtest::typedErrorText(bad->text));
        QVERIFY(!mgtest::typedErrorText("invalid arguments for x"));
        QVERIFY(!mgtest::typedErrorText("mcp: x"));
        QVERIFY(!mgtest::typedErrorText("Tool error: x"));
        QVERIFY(mgtest::typedErrorText("gen.bad_template: section"));
        QVERIFY(mgtest::typedErrorText("mcp.quota.rate_limited: retry after 5 ms"));
    }
};

MG_QTEST_GUILESS_MAIN(test_mcp_fuzz, TestMcpFuzz)
#include "test_mcp_fuzz.moc"
