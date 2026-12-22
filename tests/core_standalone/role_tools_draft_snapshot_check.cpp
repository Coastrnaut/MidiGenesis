// MG-1955: role tools bound to a draft branch read that draft on both routes (core song tools and registry song tools),
// name the branch and revision they read, declare "draft_branch" in their identity, watch the draft for changes, and
// leave out the tools that can read only main. The default binding is unchanged. A planted workspace only: no provider
// is called. Planted runs in which the core route or the workspace route reads main must be caught.
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

using namespace mg;

namespace {
int g_fail = 0;
bool g_quiet = false;
#define EXPECT(cond)                                                                    \
    do {                                                                                \
        if (!(cond)) {                                                                  \
            if (!g_quiet) std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_fail;                                                                   \
        }                                                                               \
    } while (0)

bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

Composition song(bool withLead) {
    Composition c;
    c.title = "Draft snapshot";
    auto addTrack = [&c](const std::string& name, TrackRole role, int base, int count) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        for (int i = 0; i < count; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 480;
            n.pitch = base + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    };
    addTrack("Bass", TrackRole::Bass, 40, 4);
    if (withLead) addTrack("DraftLead", TrackRole::Melody, 72, 6);
    return c;
}
bool commit(ws::WorkspaceService& svc, const std::string& branch, Composition c, const std::string& reason) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return false;
    ws::ChangeRequest req{branch, head.value().token.str(), ws::envelopeFromScore(std::move(c)).value(), ws::ChangeKind::ManualEdit, reason, "song", {}};
    return svc.commit(req, ws::Actor::user()).ok();
}

struct Planted {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::string draftRevision, mainRevision;
    bool ok = false;
    Planted() {
        auto created = ws::WorkspaceService::create(store, "Draft snapshot");
        if (!created.ok()) return;
        svc.emplace(std::move(created).take());
        if (!commit(*svc, "main", song(false), "seed")) return;
        if (!svc->createBranch("alt-1", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok()) return;
        if (!commit(*svc, "alt-1", song(true), "draft adds a lead")) return;
        draftRevision = svc->snapshot("alt-1").value().revision.id.str();
        mainRevision = svc->snapshot("main").value().revision.id.str();
        ok = true;
    }
};

const ai::ClientTool* find(const std::vector<ai::ClientTool>& tools, const std::string& provider) {
    for (const auto& t : tools)
        if (t.definition.name == provider) return &t;
    return nullptr;
}
Json parsed(const ai::ToolOutcome& o) {
    auto j = Json::parse(o.content);
    return j.ok() ? j.value() : Json::object();
}

// The draft expectations of one route. Returns failed expectations (the planted runs count them).
int checkCoreRoute(const std::vector<ai::ClientTool>& tools, const std::string& revision) {
    const int before = g_fail;
    const auto* summary = find(tools, "song_summary");
    EXPECT(summary != nullptr);
    if (summary) {
        const auto out = summary->handler(Json::object());
        EXPECT(out.ok);
        EXPECT(has(out.content, "DraftLead"));  // the draft's content, not main's
        const Json j = parsed(out);
        EXPECT(j["read_from"]["branch"].asString() == "alt-1");
        EXPECT(j["read_from"]["revision"].asString() == revision);
        EXPECT(summary->identity.snapshotRead == "draft_branch");
    }
    return g_fail - before;
}
int checkWorkspaceRoute(const std::vector<ai::ClientTool>& tools, const std::string& revision) {
    const int before = g_fail;
    const auto* read = find(tools, "song_read");
    EXPECT(read != nullptr);
    if (read) {
        EXPECT(!read->definition.inputSchema["properties"].contains("branch"));  // never the model's choice
        const auto out = read->handler(Json::object());
        EXPECT(out.ok);
        const Json j = parsed(out);
        EXPECT(j["branch"].asString() == "alt-1");
        EXPECT(j["revision"].asString() == revision);
        EXPECT(j["read_from"]["branch"].asString() == "alt-1");
        EXPECT(j["read_from"]["revision"].asString() == revision);
        EXPECT(read->identity.snapshotRead == "draft_branch");
    }
    return g_fail - before;
}

std::vector<std::string> names(const std::vector<ai::ClientTool>& tools) {
    std::vector<std::string> n;
    for (const auto& t : tools) n.push_back(t.definition.name + "|" + t.definition.inputSchema.dump() + "|" + t.identity.snapshotRead);
    return n;
}
}  // namespace

MG_TEST_MAIN(role_tools_draft_snapshot_check) {
    const auto registry = mcp::inAppRegistry();
    Planted p;
    EXPECT(p.ok);
    if (!p.ok) return 1;

    // 1. a draft binding reads the draft on both routes, with the same branch and revision (US1, US2, US3)
    mcp::RoleToolRun run;
    mcp::RoleToolBinding draft{"alt-1"};
    auto tools = mcp::buildRoleClientTools(registry, "lead_composer", *p.svc, run, orch::ContentScope::LiteralNotes, draft);
    EXPECT(tools.ok());
    if (!tools.ok()) return 1;
    EXPECT(checkCoreRoute(tools.value(), p.draftRevision) == 0);
    EXPECT(checkWorkspaceRoute(tools.value(), p.draftRevision) == 0);
    EXPECT(run.boundBranch == "alt-1" && run.readRevision == p.draftRevision);
    EXPECT(p.draftRevision != p.mainRevision);
    // main-only tools are not offered on a draft (FR-007); other tools stay
    for (const char* n : {"chart_format_preview", "chart_from_score", "chart_patch", "song_propose"}) EXPECT(find(tools.value(), n) == nullptr);
    EXPECT(find(tools.value(), "guide_read") != nullptr && find(tools.value(), "guide_read")->identity.snapshotRead == "stateless");
    EXPECT(tools.value().size() <= 20);
    // the shared rule gives the same version the run recorded
    auto bound = mcp::boundSongVersion(*p.svc, "alt-1");
    EXPECT(bound.ok() && bound.value().revision == run.readRevision && bound.value().branch == "alt-1");
    // a failed result keeps no note
    const auto noted = mcp::withReadNote({false, "x"}, bound.value());
    EXPECT(!noted.ok && noted.content == "x");
    const auto wrapped = mcp::withReadNote({true, "plain text"}, bound.value());
    EXPECT(parsed(wrapped)["result"].asString() == "plain text" && parsed(wrapped)["read_from"]["branch"].asString() == "alt-1");

    // 2. the guard watches the bound draft (US3 scenario 2)
    {
        mcp::RoleToolRun r2;
        auto t2 = mcp::buildRoleClientTools(registry, "lead_composer", *p.svc, r2, orch::ContentScope::LiteralNotes, draft);
        EXPECT(t2.ok());
        if (t2.ok()) {
            Composition mainMoved = song(false);
            mainMoved.title = "main moved";
            EXPECT(commit(*p.svc, "main", mainMoved, "main moves"));
            const auto* summary = find(t2.value(), "song_summary");
            EXPECT(summary && summary->handler(Json::object()).ok);  // main moving does not stop a draft binding
            Composition moved = song(true);
            moved.title = "draft moved";
            EXPECT(commit(*p.svc, "alt-1", moved, "draft moves"));
            const auto changed = summary ? summary->handler(Json::object()) : ai::ToolOutcome{};
            EXPECT(!changed.ok && has(changed.content, "mcp.roletools.draft_changed"));
            const auto* read = find(t2.value(), "song_read");
            EXPECT(read && !read->handler(Json::object()).ok);  // every later call refused
        }
    }

    // 3. a missing branch builds no tool (FR-008, SC-004)
    {
        mcp::RoleToolRun r3;
        auto none = mcp::buildRoleClientTools(registry, "lead_composer", *p.svc, r3, orch::ContentScope::LiteralNotes, {"no-such-branch"});
        EXPECT(!none.ok() && none.error().code == "mcp.roletools.branch");
    }

    // 4. the default binding equals "main" and keeps today's tools (FR-009): same names, schemas, identities, no note
    {
        mcp::RoleToolRun a, b;
        auto def = mcp::buildRoleClientTools(registry, "lead_composer", *p.svc, a);
        auto main = mcp::buildRoleClientTools(registry, "lead_composer", *p.svc, b, orch::ContentScope::LiteralNotes, {"main"});
        EXPECT(def.ok() && main.ok());
        if (def.ok() && main.ok()) {
            EXPECT(names(def.value()) == names(main.value()));
            EXPECT(find(def.value(), "chart_patch") != nullptr && find(def.value(), "song_propose") != nullptr);
            const auto* summary = find(def.value(), "song_summary");
            EXPECT(summary && summary->identity.snapshotRead == "base");
            if (summary) {
                const auto out = summary->handler(Json::object());
                EXPECT(out.ok && !has(out.content, "read_from") && !has(out.content, "DraftLead"));
            }
            EXPECT(a.boundBranch == "main");
        }
    }

    // 5. planted: each route reverted to main must be caught (SC-003)
    {
        Planted fresh;
        mcp::RoleToolRun r5;
        auto mainTools = mcp::buildRoleClientTools(registry, "lead_composer", *fresh.svc, r5);
        EXPECT(mainTools.ok());
        if (mainTools.ok()) {
            g_quiet = true;
            const int saved = g_fail;
            const int core = checkCoreRoute(mainTools.value(), fresh.draftRevision);
            const int workspace = checkWorkspaceRoute(mainTools.value(), fresh.draftRevision);
            g_fail = saved;
            g_quiet = false;
            EXPECT(core > 0 && workspace > 0);
            std::printf("planted core route reads main: %s\n", core > 0 ? "caught" : "NOT caught");
            std::printf("planted workspace route reads main: %s\n", workspace > 0 ? "caught" : "NOT caught");
        }
    }

    if (g_fail) return 1;
    std::printf("role_tools_draft_snapshot_check: OK\n");
    return 0;
}
