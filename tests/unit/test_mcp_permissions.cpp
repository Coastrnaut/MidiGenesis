// MG-196 MCP permissions. Acceptance: unauthorized mutation denied, no shell/network/credential tool. A server with the default
// (read-only) policy denies every candidate-writing, export and project-mutation call before anything runs (a synthetic
// project-mutation tool's handler must never execute; the session must be unchanged); grants open exactly their class; per-session
// restrictions narrow and never widen; the registry and the policy refuse any shell, network, file or credential capability; the
// audit records every call without argument values.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/tool_registry.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {

bool g_mutated = false;

mcp::ToolRegistry registryWithMutation() {
    mcp::ToolRegistry r = mcp::builtinRegistry();
    mcp::ToolSpec s;
    s.name = "test.mutate_project";
    s.title = "Synthetic project mutation";
    s.description = "Test-only tool of the project_mutation class.";
    s.inputSchema = Json::parse(R"({"type":"object","additionalProperties":false,"properties":{"session_id":{"type":"string","maxLength":34}},"required":[]})").value();
    s.outputSchema = Json::parse(R"({"type":"object"})").value();
    s.capabilities = {"project.mutate"};
    s.sideEffect = mcp::SideEffect::ProjectMutation;
    s.handler = [](const Json&, mcp::ToolContext&) {
        g_mutated = true;
        mcp::ToolOutcome o;
        o.structured = Json::object();
        return o;
    };
    mcp::addBuiltin(r, std::move(s));
    return r;
}

struct Server {
    mcp::McpServer server;
    Server(mgtest::McpWorkspaceFixture& f, mcp::PermissionPolicy policy, std::optional<std::string> mergeTarget = std::nullopt)
        : server(registryWithMutation(), [&] {
              mcp::ServerOptions o;
              o.workspace = f.ws();
              o.permissions = std::move(policy);
              o.songMergeTarget = std::move(mergeTarget);  // the person's --grant-merge (MG-654)
              return o;
          }()) {}
    Json call(const std::string& tool, const Json& arguments) {
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json req = args({{"jsonrpc", Json("2.0")}, {"id", Json(7)}, {"method", Json("tools/call")},
                         {"params", args({{"name", Json(tool)}, {"arguments", arguments}, {"_meta", meta}})}});
        return *server.handle(req);
    }
};

bool denied(const Json& r, const char* cap) {
    if (!r["result"]["isError"].asBool()) return false;
    const std::string text = r["result"]["content"].asArray()[0]["text"].asString();
    return text.find("mcp.permission.denied") != std::string::npos && text.find(cap) != std::string::npos;
}
bool ok(const Json& r) { return r.contains("result") && !r["result"]["isError"].asBool(true); }

std::string patch(const std::string& rev) {
    return R"({"mgl_patch":1,"base_revision":")" + rev + R"(","ops":[{"op":"adjust_track","track":"BASS","transpose":2}]})";
}

}  // namespace

class TestMcpPermissions : public QObject {
    Q_OBJECT
private slots:
    void classesFollowCapabilities();
    void defaultsAreReadOnly();
    void unauthorizedMutationDenied();
    void grantsOpenExactlyTheirClass();
    void noShellNetworkOrCredentialTools();
    void sessionRestriction();
    void auditHasNoArguments();
    void statusTool();
    void listingLoggingAndRevoke();
};

void TestMcpPermissions::classesFollowCapabilities() {
    const auto reg = mcp::builtinRegistry();
    for (const auto* t : reg.tools()) {
        auto has = [&](const char* c) { return std::find(t->capabilities.begin(), t->capabilities.end(), c) != t->capabilities.end(); };
        switch (t->sideEffect) {
            case mcp::SideEffect::ReadOnly: QVERIFY2(!has("candidate.write") && !has("project.mutate") && !has("export.render"), t->name.c_str()); break;
            case mcp::SideEffect::CandidateWrite: QVERIFY2(has("candidate.write") || has("workspace.session"), t->name.c_str()); break;
            case mcp::SideEffect::ProjectMutation: QVERIFY2(has("project.mutate"), t->name.c_str()); break;
            case mcp::SideEffect::Export: QVERIFY2(has("export.render"), t->name.c_str()); break;
        }
        QVERIFY2(t->sideEffect != mcp::SideEffect::ProjectMutation, t->name.c_str());  // no built-in tool changes the project
    }
    QVERIFY(reg.find("permissions.status") != nullptr);
    QCOMPARE(reg.find("permissions.status")->capabilities, std::vector<std::string>{"audit.read"});
}

void TestMcpPermissions::defaultsAreReadOnly() {
    QCOMPARE(mcp::defaultGrants(), (std::vector<std::string>{"audit.read", "catalog.read", "mgl.read", "score.read", "workspace.session"}));
    QCOMPARE(mcp::launchGrantable(), (std::vector<std::string>{"candidate.write", "export.render"}));
    mcp::PermissionPolicy p;
    QCOMPARE(p.grants(), mcp::defaultGrants());
    for (const char* c : {"candidate.write", "export.render", "project.mutate"}) QVERIFY2(!p.granted(c), c);
    auto pm = p.grantFromLaunch("project.mutate");
    QVERIFY(!pm.ok() && pm.error().code == "mcp.permission.not_grantable");
    QVERIFY(!p.granted("project.mutate"));
    QVERIFY(p.grantFromLaunch("candidate.write").ok());
    QVERIFY(p.grantFromLaunch("candidate.write").ok());  // idempotent
    QVERIFY(p.granted("candidate.write"));
}

void TestMcpPermissions::unauthorizedMutationDenied() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    Server s(f, mcp::PermissionPolicy{});
    const Json t = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});
    Json withPatch = t;
    withPatch["patch"] = Json(patch(o.revision));
    Json withTx = t;
    withTx["transaction"] = Json(patch(o.revision));
    const auto* session = f.ws()->session(o.session);
    // read class runs
    QVERIFY(ok(s.call("score.summary", t)));
    QVERIFY(ok(s.call("edit.preview", withPatch)));
    // candidate write, export and project mutation are denied, nothing runs
    QVERIFY(denied(s.call("candidate.create", withTx), "candidate.write"));
    QVERIFY(denied(s.call("edit.apply", withPatch), "candidate.write"));
    QVERIFY(denied(s.call("export.midi", t), "export.render"));
    g_mutated = false;
    QVERIFY(denied(s.call("test.mutate_project", args({{"session_id", Json(o.session)}})), "project.mutate"));
    QVERIFY(!g_mutated);
    QCOMPARE(session->candidates.size(), std::size_t{0});
    // denial happens before argument validation: even invalid arguments get the permission answer and nothing else
    QVERIFY(denied(s.call("edit.apply", args({{"bogus", Json(1)}})), "candidate.write"));
    // session lifecycle stays possible by default (workspace.session)
    QVERIFY(ok(s.call("workspace.open_session", Json::object())));
}

void TestMcpPermissions::grantsOpenExactlyTheirClass() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    const Json t = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});
    Json withPatch = t;
    withPatch["patch"] = Json(patch(o.revision));
    mcp::PermissionPolicy p;
    QVERIFY(p.grantFromLaunch("candidate.write").ok());
    Server s(f, p);
    QVERIFY(ok(s.call("edit.apply", withPatch)));
    QCOMPARE(f.ws()->session(o.session)->candidates.size(), std::size_t{1});
    QVERIFY(denied(s.call("export.midi", t), "export.render"));
    g_mutated = false;
    QVERIFY(denied(s.call("test.mutate_project", Json::object()), "project.mutate"));
    QVERIFY(!g_mutated);
    // export only
    mcp::PermissionPolicy e;
    QVERIFY(e.grantFromLaunch("export.render").ok());
    Server se(f, e);
    QVERIFY(ok(se.call("export.midi", t)));
    QVERIFY(denied(se.call("edit.apply", withPatch), "candidate.write"));
    // the embedding application can grant project.mutate; the server's caller is an AI (MG-3579 FR-006), so a project
    // mutation is a host control: still refused before it runs, until the person also starts the server with --grant-merge
    mcp::PermissionPolicy m;
    QVERIFY(m.grant("project.mutate").ok());
    Server sm(f, m);
    g_mutated = false;
    const Json closed = sm.call("test.mutate_project", Json::object());
    QVERIFY(closed["result"]["isError"].asBool());
    QVERIFY(closed["result"]["content"].asArray()[0]["text"].asString().find("mcp.tool.host_control_closed") != std::string::npos);
    QVERIFY(!g_mutated);
    Server merge(f, m, std::string("main"));
    QVERIFY(ok(merge.call("test.mutate_project", Json::object())));
    QVERIFY(g_mutated);
    // without the grant of project.mutate, --grant-merge alone opens nothing
    g_mutated = false;
    Server mergeOnly(f, mcp::PermissionPolicy{}, std::string("main"));
    QVERIFY(denied(mergeOnly.call("test.mutate_project", Json::object()), "project.mutate"));
    QVERIFY(!g_mutated);
}

void TestMcpPermissions::noShellNetworkOrCredentialTools() {
    const char* words[] = {"shell", "exec", "process", "file", "path", "net", "http", "url", "socket", "download", "credential",
                           "credentials", "secret", "password", "passwd", "token", "apikey", "keychain", "keyring", "vault", "network",
                           "web", "fetch", "upload", "curl", "wget", "browser"};
    const auto reg = mcp::builtinRegistry();
    mcp::ToolSpec base = *reg.find("mgl.validate");
    for (const char* w : words) {
        QVERIFY2(mcp::containsForbiddenToken(std::string("get.") + w), w);
        mcp::ToolRegistry r;
        mcp::ToolSpec named = base;
        named.name = std::string("music.") + w;
        auto a = r.add(named);
        QVERIFY2(!a.ok() && a.error().code == "mcp.registry.forbidden_name", w);
        mcp::ToolSpec capped = base;
        capped.name = "music.safe";
        capped.capabilities = {std::string(w) + ".read"};
        auto b = r.add(capped);
        QVERIFY2(!b.ok() && b.error().code == "mcp.registry.forbidden_capability", w);
        mcp::PermissionPolicy p;
        auto g = p.grantFromLaunch(std::string(w) + ".read");
        QVERIFY2(!g.ok() && g.error().code == "mcp.permission.unknown_capability", w);
        QVERIFY(!p.grant(std::string(w) + ".access").ok());
    }
    QVERIFY(!mcp::containsForbiddenToken("harmony.key"));  // the musical key argument is not a credential
    // the built-in catalog: names, capabilities and input property names
    for (const auto* t : reg.tools()) {
        QVERIFY2(!mcp::containsForbiddenToken(t->name), t->name.c_str());
        for (const auto& c : t->capabilities) QVERIFY2(!mcp::containsForbiddenToken(c), c.c_str());
        for (const auto& [k, v] : t->inputSchema["properties"].asObject()) {
            (void)v;
            QVERIFY2(!mcp::containsForbiddenToken(k), (t->name + "/" + k).c_str());
        }
    }
    for (const auto& c : mcp::capabilitySet()) QVERIFY(!mcp::containsForbiddenToken(c));
}

void TestMcpPermissions::sessionRestriction() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto a = f.open("a.mgl");
    const auto b = f.open("a.mgl");  // a second session over the same project
    mcp::PermissionPolicy p;
    QVERIFY(p.grantFromLaunch("candidate.write").ok());
    Server s(f, p);
    QVERIFY(f.ws()->restrictSession(a.session, {"score.read"}).ok());
    auto apply = [&](const mgtest::McpWorkspaceFixture::Opened& o) {
        return s.call("edit.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"patch", Json(patch(o.revision))}}));
    };
    QVERIFY(denied(apply(a), "candidate.write"));
    QVERIFY(ok(apply(b)));
    QVERIFY(ok(s.call("score.summary", args({{"session_id", Json(a.session)}, {"project_id", Json(a.project)}}))));
    // narrowing never widens: granting export.render to a session does not grant it when the server lacks it
    QVERIFY(f.ws()->restrictSession(b.session, {"export.render", "score.read"}).ok());
    QVERIFY(denied(s.call("export.midi", args({{"session_id", Json(b.session)}, {"project_id", Json(b.project)}})), "export.render"));
    QVERIFY(denied(apply(b), "candidate.write"));
    // workspace.session (and audit.read) are always kept so the session can be closed; the restriction disappears with it
    QVERIFY(ok(s.call("workspace.close_session", args({{"session_id", Json(a.session)}}))));
    QVERIFY(!f.ws()->restrictSession(a.session, {"score.read"}).ok());
    QVERIFY(!f.ws()->restrictSession(b.session, {"shell.exec"}).ok());
}

void TestMcpPermissions::auditHasNoArguments() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    Server s(f, mcp::PermissionPolicy{});
    const std::string marker = "ZZ-SEEDED-ARGUMENT-TEXT-7351";
    std::string plan = mgtest::kSmallPlan;
    plan.replace(plan.find("Study A"), 7, marker);
    s.call("mgl.validate", args({{"source", Json(plan)}}));
    s.call("edit.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"patch", Json(marker)}}));
    s.call("no.such_tool", args({{"x", Json(marker)}}));
    const auto& log = s.server.audit();
    QCOMPARE(log.total(), std::uint64_t{3});
    const auto& e = log.entries();
    QCOMPARE(e[0].tool, std::string("mgl.validate"));
    QCOMPARE(e[0].decision, std::string("allowed"));
    QCOMPARE(e[0].outcome, std::string("ok"));
    QCOMPARE(e[1].tool, std::string("edit.apply"));
    QCOMPARE(e[1].decision, std::string("denied"));
    QCOMPARE(e[1].outcome, std::string("not_run"));
    QCOMPARE(e[1].sideEffect, std::string("candidate_write"));
    QCOMPARE(e[2].decision, std::string("unknown_tool"));
    QVERIFY(e[0].seq < e[1].seq && e[1].seq < e[2].seq);
    const std::string dumped = log.toJson(100).dump();
    QVERIFY(dumped.find(marker) == std::string::npos);
    QVERIFY(dumped.find(o.session) == std::string::npos);
    const Json st = s.call("permissions.status", args({{"audit_limit", Json(100)}}));
    QVERIFY(ok(st));
    QVERIFY(st.dump().find(marker) == std::string::npos);
    // bounded: capacity with a running total, oldest dropped first
    mcp::AuditLog small(4);
    for (int i = 0; i < 10; ++i) small.record(mcp::AuditEntry{0, "t" + std::to_string(i), "read_only", {"score.read"}, "allowed", "ok", 0});
    QCOMPARE(small.entries().size(), std::size_t{4});
    QCOMPARE(small.total(), std::uint64_t{10});
    QCOMPARE(small.entries().front().tool, std::string("t6"));
    QCOMPARE(small.entries().back().seq, std::uint64_t{10});
}

void TestMcpPermissions::listingLoggingAndRevoke() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    // tools/list does not vary with grants
    auto list = [&](mcp::PermissionPolicy p) {
        mcp::ServerOptions opts;
        opts.permissions = std::move(p);
        mcp::McpServer s(mcp::builtinRegistry(), opts);
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        return s.handle(args({{"jsonrpc", Json("2.0")}, {"id", Json(1)}, {"method", Json("tools/list")}, {"params", args({{"_meta", meta}})}}))->dump();
    };
    mcp::PermissionPolicy all;
    for (const auto& c : mcp::capabilitySet()) QVERIFY(all.grant(c).ok());
    QCOMPARE(list(mcp::PermissionPolicy{}), list(all));
    // a denial logs one info line with the tool and the missing capability, never argument values
    std::vector<std::string> lines;
    mcp::ServerOptions opts;
    opts.workspace = f.ws();
    opts.logLevel = mcp::LogLevel::Info;
    opts.log = [&](mcp::LogLevel, const std::string& text) { lines.push_back(text); };
    mcp::McpServer s(mcp::builtinRegistry(), opts);
    Json meta = Json::object();
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    const std::string marker = "QQ-LOG-MARKER-4410";
    Json a = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"patch", Json(marker)}});
    s.handle(args({{"jsonrpc", Json("2.0")}, {"id", Json(2)}, {"method", Json("tools/call")},
                   {"params", args({{"name", Json("edit.apply")}, {"arguments", a}, {"_meta", meta}})}}));
    int denials = 0;
    for (const auto& l : lines) {
        QVERIFY2(l.find(marker) == std::string::npos, l.c_str());
        QVERIFY2(l.find(o.session) == std::string::npos, l.c_str());
        if (l.find("denied edit.apply (missing candidate.write)") != std::string::npos) ++denials;
    }
    QCOMPARE(denials, 1);
    // the embedding application can revoke a default grant
    mcp::PermissionPolicy narrow;
    narrow.revoke("score.read");
    QVERIFY(!narrow.granted("score.read"));
    Server sv(f, narrow);
    QVERIFY(denied(sv.call("score.summary", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}})), "score.read"));
    QVERIFY(ok(sv.call("mgl.validate", args({{"source", Json(mgtest::kSmallPlan)}}))));
}

void TestMcpPermissions::statusTool() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    mcp::PermissionPolicy p;
    QVERIFY(p.grantFromLaunch("export.render").ok());
    Server s(f, p);
    QVERIFY(f.ws()->restrictSession(o.session, {"score.read"}).ok());
    s.call("score.summary", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}));
    const Json r = s.call("permissions.status", args({{"session_id", Json(o.session)}, {"audit_limit", Json(1)}}));
    QVERIFY2(ok(r), r.dump().c_str());
    const Json& sc = r["result"]["structuredContent"];
    std::set<std::string> granted;
    for (const auto& g : sc["granted"].asArray()) granted.insert(g.asString());
    QVERIFY(granted.count("export.render") && granted.count("score.read") && !granted.count("candidate.write"));
    std::set<std::string> notGranted;
    for (const auto& g : sc["not_granted"].asArray()) notGranted.insert(g.asString());
    QCOMPARE(notGranted, (std::set<std::string>{"candidate.write", "project.mutate"}));
    QCOMPARE(sc["launch_grantable"].size(), std::size_t{2});
    std::set<std::string> restriction;
    for (const auto& g : sc["session_restriction"].asArray()) restriction.insert(g.asString());
    QCOMPARE(restriction, (std::set<std::string>{"audit.read", "score.read", "workspace.session"}));
    QCOMPARE(sc["audit"].size(), std::size_t{1});
    QCOMPARE(sc["audit"].asArray()[0]["tool"].asString(), std::string("score.summary"));
    QVERIFY(sc["audit_total"].asInt() >= 1);
    QCOMPARE(sc["audit_capacity"].asInt(), std::int64_t{256});
    // without server context (registry called directly) the tool refuses
    auto direct = f.call("permissions.status", Json::object());
    QVERIFY(direct.isError && direct.text.find("mcp.permission.unavailable") != std::string::npos);
}

MG_QTEST_GUILESS_MAIN(test_mcp_permissions, TestMcpPermissions)
#include "test_mcp_permissions.moc"
