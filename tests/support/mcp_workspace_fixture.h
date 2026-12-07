#pragma once
// Shared MCP musical-tool test fixture (MG-186+): a temporary workspace root holding MGL projects, a WorkspaceSessions over it
// and a tool-call helper. Header-only, standard library + mg_mcp only (used by QtTest suites and the Qt-free mcp_check).
#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <utility>

#include "mg_temp_dir.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"

namespace mgtest {

// Small original study (C major, 4 bars): one BASS track following a I-IV-V-I harmony.
inline const char* kSmallPlan = R"({"mgl_version":1,"title":"Study A","tempos":[{"bpm":120}],"key":{"tonic":"C","mode":"major"},
 "meters":[{"numerator":4,"denominator":4}],"sections":[{"name":"A","bars":4}],
 "harmonies":[{"name":"h","bars":[["C"],["F"],["G"],["C"]]}],
 "tracks":[{"name":"BASS","engine":"bass_octave","follow":{"kind":"harmony","target":"h"},"register":{"low":"C2","high":"C3"}}]})";

struct ToolCall {
    bool isError = false;
    std::string text;
    mg::Json structured;
    std::size_t bytes = 0;  // compact JSON size of `structured`
};

class McpWorkspaceFixture {
public:
    // files: (root-relative name, content)
    explicit McpWorkspaceFixture(std::initializer_list<std::pair<std::string, std::string>> files) {
        namespace fs = std::filesystem;
        base_ = fs::temp_directory_path() / ("mg_mcp_fx_" + std::to_string(std::random_device{}()) + std::to_string(std::random_device{}()));
        fs::create_directories(base_ / "root");
        for (const auto& [name, text] : files) {
            const fs::path p = base_ / "root" / name;
            fs::create_directories(p.parent_path());
            std::ofstream(p, std::ios::binary) << text;
        }
        // Freshly written files can be briefly held open by an on-access scanner, which makes canonicalization (used by
        // workspace listing) fail transiently; wait until every file can be canonicalized and read (bounded, 2 s).
        for (const auto& [name, text] : files) {
            const fs::path p = base_ / "root" / name;
            for (int attempt = 0; attempt < 40; ++attempt) {
                std::error_code ec;
                (void)fs::canonical(p, ec);
                std::ifstream probe(p, std::ios::binary);
                if (!ec && probe) break;
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
        }
        mg::mcp::WorkspaceConfig cfg;
        cfg.roots = {base_ / "root"};
        auto w = mg::mcp::WorkspaceSessions::create(cfg);
        if (!w.ok()) throw std::runtime_error(w.error().message);
        ws_ = std::move(w).take();
        registry_ = std::make_unique<mg::mcp::ToolRegistry>(mg::mcp::builtinRegistry());
    }
    ~McpWorkspaceFixture() {
        ws_.reset();
        cleanupTemp(base_);  // chore C11: read-only files and brief holds no longer leave the folder behind
    }
    McpWorkspaceFixture(const McpWorkspaceFixture&) = delete;
    McpWorkspaceFixture& operator=(const McpWorkspaceFixture&) = delete;

    mg::mcp::WorkspaceSessions* ws() { return ws_.get(); }
    const mg::mcp::ToolRegistry& registry() const { return *registry_; }
    const std::filesystem::path& base() const { return base_; }

    // MG-195: simulates the user's launch-time export grant (off by default, like the server).
    void setExportAllowed(bool allowed) { exportAllowed_ = allowed; }

    // Wall-clock budget of each tool call (default kDefaultToolBudget, 10 s, as the server). A test that compares
    // results of seeded searches raises it so a busy machine cannot end a search at its deadline and change the result
    // (chore C8, 2026-12-06: core.melody_guards under parallel ctest and build load).
    void setToolBudget(std::chrono::milliseconds budget) { toolBudget_ = budget; }

    ToolCall call(const std::string& tool, const mg::Json& args) {
        mg::mcp::ToolContext ctx;
        ctx.deadline = std::chrono::steady_clock::now() + toolBudget_;
        ctx.workspace = ws_.get();
        ctx.exportAllowed = exportAllowed_;
        auto o = registry_->call(tool, args, ctx);
        if (!o) throw std::runtime_error("unknown tool " + tool);
        ToolCall r;
        r.isError = o->isError;
        r.text = o->text;
        r.structured = o->structured;
        r.bytes = o->structured.dump().size();
        return r;
    }

    // Opens a session, lists projects and opens the one named `name`; returns {session id, project id, revision}.
    struct Opened { std::string session, project, revision; };
    Opened open(const std::string& name) {
        Opened o;
        o.session = call("workspace.open_session", mg::Json::object()).structured["session_id"].asString();
        mg::Json a = mg::Json::object();
        a["session_id"] = mg::Json(o.session);
        const auto listed = call("workspace.list_projects", a);
        for (const auto& p : listed.structured["projects"].asArray())
            if (p["name"].asString() == name) o.project = p["project_id"].asString();
        if (o.project.empty()) throw std::runtime_error("fixture project not listed: " + name + " in " + listed.text);
        a["project_id"] = mg::Json(o.project);
        auto op = call("workspace.open_project", a);
        if (op.isError) throw std::runtime_error("open failed: " + op.text);
        o.revision = op.structured["revision"].asString();
        return o;
    }

private:
    std::filesystem::path base_;
    std::unique_ptr<mg::mcp::WorkspaceSessions> ws_;
    std::unique_ptr<mg::mcp::ToolRegistry> registry_;
    bool exportAllowed_ = false;
    std::chrono::milliseconds toolBudget_ = mg::mcp::kDefaultToolBudget;
};

inline mg::Json args(std::initializer_list<std::pair<const char*, mg::Json>> kv) {
    mg::Json j = mg::Json::object();
    for (const auto& [k, v] : kv) j[k] = v;
    return j;
}

}  // namespace mgtest
