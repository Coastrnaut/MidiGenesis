// MG-199 tool-call quotas. Acceptance (with test_mcp_fuzz): adversarial JSON and timeout fixtures; here the quota arithmetic is
// checked with a controllable clock against hand-computed oracles: refusal exactly after the burst, refill at the configured rate,
// lifetime totals, the server-wide bucket across sessions, the argument size bound, and that refused or denied calls run nothing,
// consume nothing and are audited.
#include "mg_test_main.h"
#include <QtTest>

#include <chrono>
#include <string>

#include "../support/mcp_fuzz.h"
#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/quotas.h"
#include "midigenesis/mcp/server.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;
using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;

namespace {

struct Harness {
    mgtest::McpWorkspaceFixture f{{{"a.mgl", mgtest::kSmallPlan}}};
    Clock::time_point now = Clock::time_point{} + std::chrono::hours(1);
    std::unique_ptr<mcp::McpServer> server;
    std::int64_t id = 1;
    explicit Harness(mcp::QuotaPolicy q) {
        mcp::ServerOptions o;
        o.workspace = f.ws();
        o.quotas = q;
        o.clock = [this] { return now; };
        server = std::make_unique<mcp::McpServer>(mcp::builtinRegistry(), o);
    }
    Json call(const std::string& tool, const Json& a) { return (*server->handle(mgtest::toolCallRequest(id++, tool, a)))["result"]; }
    static std::string text(const Json& r) { return r["content"].asArray()[0]["text"].asString(); }
    std::string openSession() { return call("workspace.open_session", Json::object())["structuredContent"]["session_id"].asString(); }
};

mcp::QuotaPolicy small() {
    mcp::QuotaPolicy q;
    q.serverPerMinute = 6000;
    q.serverBurst = 1000;
    q.sessionPerMinute = 60;  // one call per second
    q.sessionBurst = 3;
    q.sessionTotal = 7;
    return q;
}

}  // namespace

class TestMcpQuotas : public QObject {
    Q_OBJECT
private slots:
    void defaultsAreDocumented() {
        const mcp::QuotaPolicy q;
        QVERIFY(q.enabled);
        QCOMPARE(q.maxArgumentBytes, std::size_t{524288});
        QCOMPARE(q.serverPerMinute, 600u);
        QCOMPARE(q.serverBurst, 120u);
        QCOMPARE(q.sessionPerMinute, 240u);
        QCOMPARE(q.sessionBurst, 60u);
        QCOMPARE(q.sessionTotal, std::uint64_t{5000});
    }

    void burstAndRefill() {
        Harness h(small());
        const std::string sid = h.openSession();  // names no session: server bucket only
        const Json a = args({{"session_id", Json(sid)}});
        for (int i = 0; i < 3; ++i) QVERIFY2(!h.call("workspace.quota", a)["isError"].asBool(), "within burst");
        const Json r = h.call("workspace.quota", a);
        QVERIFY(r["isError"].asBool());
        QVERIFY(Harness::text(r).rfind("mcp.quota.rate_limited: ", 0) == 0);
        QVERIFY(Harness::text(r).find("retry after 1000 ms") != std::string::npos);  // 60/min: one token per second
        h.now += milliseconds(999);
        QVERIFY(h.call("workspace.quota", a)["isError"].asBool());
        h.now += milliseconds(1);
        QVERIFY(!h.call("workspace.quota", a)["isError"].asBool());
        QVERIFY(h.call("workspace.quota", a)["isError"].asBool());
        // the throttled call ran nothing: refill math only counts admitted calls (4 admitted so far)
        const Json q = h.call("workspace.quota", Json::object());  // no session: allowed by the server bucket
        QVERIFY(!q["isError"].asBool());
        QCOMPARE(q["structuredContent"]["policy"]["session_burst"].asInt(), std::int64_t{3});
    }

    void sessionTotal() {
        Harness h(small());
        const std::string sid = h.openSession();
        const Json a = args({{"session_id", Json(sid)}});
        int admitted = 0;
        for (int i = 0; i < 20; ++i) {
            h.now += std::chrono::seconds(5);  // always refilled
            const Json r = h.call("workspace.quota", a);
            if (!r["isError"].asBool()) {
                ++admitted;
                QCOMPARE(r["structuredContent"]["session"]["calls_used"].asInt(), std::int64_t{admitted});  // includes this call
            } else {
                QVERIFY(Harness::text(r).rfind("mcp.quota.session_exhausted: ", 0) == 0);
            }
        }
        QCOMPARE(admitted, 7);
        // a new session has its own total
        const std::string sid2 = h.openSession();
        QVERIFY(!h.call("workspace.quota", args({{"session_id", Json(sid2)}}))["isError"].asBool());
    }

    void serverBucketAcrossSessions() {
        mcp::QuotaPolicy q = small();
        q.serverBurst = 5;
        q.serverPerMinute = 60;
        q.sessionBurst = 100;
        q.sessionPerMinute = 6000;
        q.sessionTotal = 1000;
        Harness h(q);
        int ok = 0;
        for (int i = 0; i < 10; ++i) {
            // open/close cycles do not reset the server bucket
            const Json r = h.call("workspace.open_session", Json::object());
            if (r["isError"].asBool()) {
                QVERIFY(Harness::text(r).find("for this server") != std::string::npos);
                continue;
            }
            ++ok;
            h.call("workspace.close_session", args({{"session_id", r["structuredContent"]["session_id"]}}));
        }
        QCOMPARE(ok, 3);  // 5 tokens: open, close, open, close, open; then empty
    }

    void argumentsTooLarge() {
        Harness h(small());
        const Json r = h.call("mgl.validate", args({{"source", Json(std::string(600000, 'x'))}}));
        QVERIFY(r["isError"].asBool());
        QVERIFY(Harness::text(r).rfind("mcp.quota.arguments_too_large: ", 0) == 0);
        // with quotas disabled the bound still applies
        mcp::QuotaPolicy off;
        off.enabled = false;
        Harness h2(off);
        QVERIFY(Harness::text(h2.call("mgl.validate", args({{"source", Json(std::string(600000, 'x'))}}))).rfind("mcp.quota.arguments_too_large", 0) == 0);
        for (int i = 0; i < 300; ++i) QVERIFY(!h2.call("workspace.quota", Json::object())["isError"].asBool());
    }

    void refusalsRunNothingAndAreAudited() {
        Harness h(small());
        const std::string sid = h.openSession();
        const Json a = args({{"session_id", Json(sid)}});
        for (int i = 0; i < 3; ++i) h.call("workspace.list_projects", a);
        const auto before = h.f.ws()->session(sid)->projects.size();
        const Json r = h.call("workspace.close_session", a);  // throttled: the session must stay open
        QVERIFY(r["isError"].asBool());
        QVERIFY(h.f.ws()->session(sid) != nullptr);
        QCOMPARE(h.f.ws()->session(sid)->projects.size(), before);
        const auto& last = h.server->audit().entries().back();
        QCOMPARE(last.decision, std::string("throttled"));
        QCOMPARE(last.outcome, std::string("not_run"));
        QCOMPARE(last.tool, std::string("workspace.close_session"));
    }

    void deniedCallsConsumeNothing() {
        Harness h(small());  // default grants: candidate.create is denied
        const std::string sid = h.openSession();
        const Json a = args({{"session_id", Json(sid)}});
        for (int i = 0; i < 10; ++i) {
            const Json r = h.call("candidate.create", args({{"session_id", Json(sid)}, {"project_id", Json("p_" + std::string(32, '0'))},
                                                            {"transaction", Json("{}")}}));
            QVERIFY(Harness::text(r).rfind("mcp.permission.denied: ", 0) == 0);
        }
        const Json q = h.call("workspace.quota", a);
        QVERIFY(!q["isError"].asBool());
        QCOMPARE(q["structuredContent"]["session"]["calls_used"].asInt(), std::int64_t{1});  // only this report
    }

    void quotaToolReports() {
        Harness h(mcp::QuotaPolicy{});
        const std::string sid = h.openSession();
        const Json r = h.call("workspace.quota", args({{"session_id", Json(sid)}}));
        QVERIFY(!r["isError"].asBool());
        const Json& s = r["structuredContent"];
        QCOMPARE(s["policy"]["session_total"].asInt(), std::int64_t{5000});
        QCOMPARE(s["session"]["calls_used"].asInt(), std::int64_t{1});  // this report is counted
        QCOMPARE(s["session"]["calls_remaining"].asInt(), std::int64_t{4999});
        QCOMPARE(s["session"]["tokens_available"].asInt(), std::int64_t{59});
        QCOMPARE(s["server_tokens_available"].asInt(), std::int64_t{118});  // open_session and this call
        const Json bad = h.call("workspace.quota", args({{"session_id", Json("s_" + std::string(32, 'a'))}}));
        QVERIFY(mgtest::typedErrorText(Harness::text(bad)));
        const auto reg = mcp::builtinRegistry();
        const auto* t = reg.find("workspace.quota");
        QVERIFY(t && t->sideEffect == mcp::SideEffect::ReadOnly && t->capabilities == std::vector<std::string>{"workspace.session"});
    }

    void trackerPrunesClosedSessions() {
        mcp::QuotaTracker t(small());
        const auto now = Clock::time_point{} + std::chrono::hours(1);
        for (int i = 0; i < 50; ++i) {
            const std::string s = "s_" + std::to_string(i);
            QVERIFY(t.admit(10, &s, now + std::chrono::seconds(i), [&](const std::string& id) { return id == s; }).allowed);
        }
        QVERIFY(t.trackedSessions() <= 2);
    }
};

MG_QTEST_GUILESS_MAIN(test_mcp_quotas, TestMcpQuotas)
#include "test_mcp_quotas.moc"
