// MG-198 MCP host configuration. Acceptance: no claim without an observed handshake (the observed Claude Code session is evidence
// in .autonomy/evidence/MG-201/real-client-session); here the generator is checked against hand-written oracles taken from the
// official examples (code.claude.com/docs/en/mcp, modelcontextprotocol.io connect-local-servers, accessed 2026-11-30): command and
// JSON documents carry exactly the requested executable, roots and grants; quoting follows Windows command-line rules; refusals are
// typed; host tool names use underscores; the allow-list equals the tools runnable under the default grants.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/mcp/host_config.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/tool_registry.h"

using namespace mg;
namespace mcp = mg::mcp;

namespace {

const char* kExe = "E:\\Apps\\MidiGenesis\\mcp\\midigenesis_mcp.exe";
const char* kRootSpaced = "D:\\Music\\Midi Genesis";
const char* kRootPlain = "D:\\Songs";

mcp::HostConfigRequest request() {
    mcp::HostConfigRequest r;
    r.exe = kExe;
    r.roots = {kRootSpaced, kRootPlain};
    r.grants = {"candidate.write"};
    return r;
}

std::vector<std::string> strings(const Json& a) {
    std::vector<std::string> out;
    for (const auto& v : a.asArray()) out.push_back(v.asString());
    return out;
}

// Extracts the text between the begin/end marker lines of one document.
std::string section(const std::string& text, const std::string& name) {
    const std::string b = "// --- begin " + name + " ---\n", e = "// --- end " + name + " ---";
    const auto p = text.find(b);
    if (p == std::string::npos) return {};
    const auto q = text.find(e, p);
    if (q == std::string::npos) return {};
    return text.substr(p + b.size(), q - p - b.size());
}

}  // namespace

class TestMcpHostConfig : public QObject {
    Q_OBJECT
private slots:
    void quoting() {
        QCOMPARE(mcp::quoteWindowsArg("C:\\plain\\x.exe"), std::string("C:\\plain\\x.exe"));
        QCOMPARE(mcp::quoteWindowsArg("candidate.write"), std::string("candidate.write"));
        QCOMPARE(mcp::quoteWindowsArg("C:\\Program Files\\M\\x.exe"), std::string("\"C:\\Program Files\\M\\x.exe\""));
        QCOMPARE(mcp::quoteWindowsArg("C:\\Rock & Roll"), std::string("\"C:\\Rock & Roll\""));
        QCOMPARE(mcp::quoteWindowsArg("C:\\100%"), std::string("\"C:\\100%\""));
        QCOMPARE(mcp::quoteWindowsArg("C:\\My Dir\\"), std::string("\"C:\\My Dir\\\\\""));  // trailing backslash doubled
        QCOMPARE(mcp::quoteWindowsArg("C:\\"), std::string("C:\\"));                    // unquoted: kept as is
        QCOMPARE(mcp::quoteWindowsArg(""), std::string("\"\""));
    }

    void claudeCodeCommand() {
        // Oracle written from the documented form `claude mcp add [options] <name> -- <command> [args...]`.
        QCOMPARE(mcp::claudeCodeCommand(request()),
                 std::string("claude mcp add --transport stdio --scope local midigenesis -- "
                             "E:\\Apps\\MidiGenesis\\mcp\\midigenesis_mcp.exe "
                             "--root \"D:\\Music\\Midi Genesis\" --root D:\\Songs --grant candidate.write"));
        auto r = request();
        r.scope = mcp::HostScope::User;
        r.name = "mg-dev";
        r.grants = {"candidate.write", "export.render", "candidate.write"};
        const std::string c = mcp::claudeCodeCommand(r);
        QVERIFY(c.find("--scope user mg-dev -- ") != std::string::npos);
        QVERIFY(c.find("--grant candidate.write --grant export.render") != std::string::npos);
        QCOMPARE(c.find("--grant candidate.write", c.find("export.render")), std::string::npos);  // duplicate dropped
    }

    void jsonDocumentsRoundTrip() {
        auto r = request();
        const std::vector<std::string> expectArgs = {"--root", kRootSpaced, "--root", kRootPlain, "--grant", "candidate.write"};
        const Json code = mcp::mcpJsonDocument(r);
        QCOMPARE(code["mcpServers"]["midigenesis"]["type"].asString(), std::string("stdio"));
        QCOMPARE(code["mcpServers"]["midigenesis"]["command"].asString(), std::string(kExe));
        QCOMPARE(strings(code["mcpServers"]["midigenesis"]["args"]), expectArgs);
        const Json desk = mcp::claudeDesktopDocument(r);
        QCOMPARE(desk["mcpServers"]["midigenesis"]["command"].asString(), std::string(kExe));
        QCOMPARE(strings(desk["mcpServers"]["midigenesis"]["args"]), expectArgs);
        QVERIFY(!desk["mcpServers"]["midigenesis"].contains("type"));

        const auto reg = mcp::builtinRegistry();
        auto out = mcp::renderHostConfig(r, reg);
        QVERIFY(out.ok());
        const std::string& text = out.value().text;
        for (const char* name : {".mcp.json", "claude_desktop_config.json"}) {
            const std::string doc = section(text, name);
            QVERIFY2(!doc.empty(), name);
            auto parsed = Json::parse(doc);
            QVERIFY2(parsed.ok(), name);
            QCOMPARE(strings(parsed.value()["mcpServers"]["midigenesis"]["args"]), expectArgs);
            QVERIFY(doc.find("D:\\\\Music\\\\Midi Genesis") != std::string::npos);  // escaped backslashes
        }
        QVERIFY(text.find(mcp::claudeCodeCommand(r)) != std::string::npos);
        QVERIFY(text.find("%APPDATA%\\Claude\\claude_desktop_config.json") != std::string::npos);
        QVERIFY(text.find("mcp-server-midigenesis.log") != std::string::npos);
        QVERIFY(text.find("mcp__midigenesis__workspace_open_session") != std::string::npos);
        for (unsigned char c : text) QVERIFY(c < 0x80);  // ASCII only
        QVERIFY(out.value().warnings.empty());

        // Single-host requests print only their section.
        r.host = mcp::HostKind::ClaudeDesktop;
        auto only = mcp::renderHostConfig(r, reg);
        QVERIFY(only.ok());
        QVERIFY(!section(only.value().text, "claude_desktop_config.json").empty());
        QVERIFY(section(only.value().text, ".mcp.json").empty());
        QCOMPARE(only.value().text.find("claude mcp add"), std::string::npos);
    }

    void refusals() {
        const auto reg = mcp::builtinRegistry();
        auto expect = [&](mcp::HostConfigRequest r, const char* code) {
            auto out = mcp::renderHostConfig(r, reg);
            QVERIFY2(!out.ok(), code);
            QCOMPARE(out.error().code, std::string(code));
        };
        auto r = request();
        r.exe = "midigenesis_mcp.exe";
        expect(r, "mcp.hostconfig.relative_path");
        r = request();
        r.roots = {"Music\\x"};
        expect(r, "mcp.hostconfig.relative_path");
        r.roots = {"\\\\server\\share\\music"};
        expect(r, "mcp.hostconfig.unc_path");
        r.roots = {"C:\\a\"b"};
        expect(r, "mcp.hostconfig.bad_path");
        r.roots = {std::string("C:\\a\nb")};
        expect(r, "mcp.hostconfig.bad_path");
        r = request();
        r.grants = {"shell.exec"};
        expect(r, "mcp.hostconfig.bad_grant");
        r.grants = {"project.mutate"};
        expect(r, "mcp.hostconfig.bad_grant");
        r = request();
        for (const char* bad : {"", "a.b", "a b"}) {
            r.name = bad;
            expect(r, "mcp.hostconfig.bad_name");
        }
        r.name = std::string(65, 'a');
        expect(r, "mcp.hostconfig.bad_name");
        QVERIFY(!mcp::parseHostKind("vscode").ok());
        QCOMPARE(mcp::parseHostKind("vscode").error().code, std::string("mcp.hostconfig.bad_host"));
        QVERIFY(mcp::parseHostKind("claude-desktop").ok() && mcp::parseHostKind("claude-desktop").value() == mcp::HostKind::ClaudeDesktop);
        QVERIFY(mcp::parseHostKind("all").ok() && mcp::parseHostKind("mcp-json").ok() && mcp::parseHostKind("claude-code").ok());
        QVERIFY(mcp::parseHostScope("project").ok() && !mcp::parseHostScope("global").ok());
        // No roots: allowed, with a warning.
        r = request();
        r.roots.clear();
        auto none = mcp::renderHostConfig(r, reg);
        QVERIFY(none.ok());
        QCOMPARE(none.value().warnings.size(), std::size_t{1});
    }

    void hostToolNames() {
        QCOMPARE(mcp::hostToolName("midigenesis", "workspace.open_session"), std::string("mcp__midigenesis__workspace_open_session"));
        QCOMPARE(mcp::hostToolName("mg-dev", "score.summary"), std::string("mcp__mg-dev__score_summary"));
        const auto reg = mcp::builtinRegistry();
        const auto allow = mcp::defaultGrantAllowList(reg, "midigenesis");
        const auto& defaults = mcp::defaultGrants();
        std::set<std::string> expected;
        for (const auto* t : reg.tools()) {
            bool runnable = true;
            for (const auto& c : t->capabilities)
                if (std::find(defaults.begin(), defaults.end(), c) == defaults.end()) runnable = false;
            if (runnable) expected.insert(mcp::hostToolName("midigenesis", t->name));
            QVERIFY(mcp::hostToolName("midigenesis", t->name).size() <= 128);
        }
        QCOMPARE(std::set<std::string>(allow.begin(), allow.end()), expected);
        QCOMPARE(allow.size(), expected.size());
        // The observed read-only session's six tools are all in the allow-list; candidate and export tools are not.
        for (const char* t : {"workspace_open_session", "workspace_list_projects", "workspace_open_project", "score_summary",
                              "metrics_catalog", "workspace_close_session"})
            QVERIFY2(expected.count(std::string("mcp__midigenesis__") + t), t);
        QVERIFY(!expected.count("mcp__midigenesis__candidate_create"));
        QVERIFY(!expected.count("mcp__midigenesis__export_midi"));
        for (const auto& n : allow) QCOMPARE(n.find('.'), std::string::npos);
    }

    void buildTreeHeuristic() {
        QVERIFY(mcp::looksLikeBuildTree("C:\\GIT\\MidiGenesis\\build\\windows-msvc\\src\\Release\\midigenesis_mcp.exe"));
        QVERIFY(mcp::looksLikeBuildTree("C:\\src\\mg\\out\\x64\\midigenesis_mcp.exe"));
        QVERIFY(mcp::looksLikeBuildTree("C:/src/mg/cmake-build-release/midigenesis_mcp.exe"));
        QVERIFY(mcp::looksLikeBuildTree("C:\\src\\mg\\Build-Release\\midigenesis_mcp.exe"));
        QVERIFY(!mcp::looksLikeBuildTree(kExe));
        QVERIFY(!mcp::looksLikeBuildTree("C:\\Users\\builder\\tools\\midigenesis_mcp.exe"));
        auto r = request();
        r.exe = "C:\\GIT\\MidiGenesis\\build\\windows-msvc\\src\\Release\\midigenesis_mcp.exe";
        auto out = mcp::renderHostConfig(r, mcp::builtinRegistry());
        QVERIFY(out.ok());
        QCOMPARE(out.value().warnings.size(), std::size_t{1});
        QVERIFY(out.value().warnings[0].find("build tree") != std::string::npos);
    }
};

MG_QTEST_GUILESS_MAIN(test_mcp_host_config, TestMcpHostConfig)
#include "test_mcp_host_config.moc"
