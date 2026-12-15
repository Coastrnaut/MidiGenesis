// MG-185 workspace and candidate tools. Every id argument is schema-constrained to an opaque handle (no path can pass), every
// result names projects by id and root-relative name only, and nothing is written to disk.
#include <string>

#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "tool_support.h"

namespace mg::mcp {

namespace {

constexpr const char* kSessionId = R"({"type":"string","minLength":34,"maxLength":34,"pattern":"^s_[0-9a-f]{32}$","description":"opaque session id from workspace.open_session"})";
constexpr const char* kProjectId = R"({"type":"string","minLength":34,"maxLength":34,"pattern":"^p_[0-9a-f]{32}$","description":"opaque project id from workspace.list_projects, valid only in its session"})";
constexpr const char* kCandidateId = R"({"type":"string","minLength":34,"maxLength":34,"pattern":"^c_[0-9a-f]{32}$","description":"opaque candidate id, valid only in its session"})";

Json parse(const char* s) { return Json::parse(s).value(); }

Json inputSchema(std::initializer_list<std::pair<const char*, const char*>> props, std::initializer_list<const char*> required) {
    Json s = Json::object();
    s["type"] = Json("object");
    s["additionalProperties"] = Json(false);
    Json p = Json::object();
    for (const auto& [name, schema] : props) p[name] = parse(schema);
    s["properties"] = std::move(p);
    JsonArray r;
    for (const char* n : required) r.emplace_back(n);
    s["required"] = Json(std::move(r));
    return s;
}

ToolOutcome noWorkspace() { return errorOutcome("workspace sessions are not available in this server"); }
ToolOutcome fail(const Error& e) { return errorOutcome(e.code + ": " + e.message); }

ToolOutcome ok(Json structured) {
    ToolOutcome o;
    o.structured = std::move(structured);
    return o;
}

Json countOf(const std::vector<StableId>& ids) { return Json(static_cast<std::int64_t>(ids.size())); }

Json stringsArray(const std::vector<std::string>& v) {
    JsonArray a;
    for (const auto& s : v) a.emplace_back(s);
    return Json(std::move(a));
}

Json candidateJson(const Candidate& c) {
    Json j = Json::object();
    j["candidate_id"] = Json(c.id);
    j["project_id"] = Json(c.projectId);
    j["base_revision"] = Json(c.baseRevision);
    j["revision"] = Json(c.revision);
    // MG-3590: the full MG-3578 record (approval state included; session candidates are never applied by a tool).
    const auto& r = c.record;
    Json rec = Json::object();
    rec["id"] = Json(r.id);
    JsonArray parents;
    for (const auto& p : r.details.parentIds) parents.emplace_back(p);
    rec["parent_ids"] = Json(std::move(parents));
    rec["tool"] = Json(r.details.tool);
    rec["tool_version"] = Json(static_cast<std::int64_t>(r.details.toolVersion));
    Json params = Json::object();
    for (const auto& [k, v] : r.details.parameters) params[k] = Json(v);
    rec["parameters"] = params;
    rec["seed"] = Json(std::to_string(r.details.seed));
    rec["base_token"] = Json(r.baseToken);
    rec["base_hash"] = Json(r.baseHash);
    rec["result_hash"] = Json(r.resultHash);
    rec["scope"] = Json(edit::regenScopeText(r.scope));
    JsonArray added, removed;
    for (StableId id : r.added) added.emplace_back(static_cast<std::int64_t>(id));
    for (StableId id : r.removed) removed.emplace_back(static_cast<std::int64_t>(id));
    rec["added"] = Json(std::move(added));
    rec["removed"] = Json(std::move(removed));
    Json approval = Json::object();
    approval["approved"] = Json(r.approval.approved);
    approval["approver"] = Json(r.approval.approver);
    rec["approval"] = approval;
    j["record"] = rec;
    return j;
}

ToolOutcome openSession(const Json&, ToolContext& ctx) {
    if (!ctx.workspace) return noWorkspace();
    auto id = ctx.workspace->openSession();
    if (!id.ok()) return fail(id.error());
    Json r = Json::object();
    r["session_id"] = Json(id.value());
    JsonArray roots;
    for (std::size_t i = 0; i < ctx.workspace->roots().size(); ++i) {
        Json e = Json::object();
        e["root_id"] = Json("r" + std::to_string(i + 1));
        const auto u8 = ctx.workspace->roots()[i].filename().generic_u8string();
        e["name"] = Json(std::string(u8.begin(), u8.end()));
        roots.push_back(std::move(e));
    }
    r["roots"] = Json(std::move(roots));
    Json lim = Json::object();
    lim["max_open_projects"] = Json(static_cast<std::int64_t>(ctx.workspace->limits().maxOpenProjects));
    lim["max_candidates"] = Json(static_cast<std::int64_t>(ctx.workspace->limits().maxCandidates));
    r["limits"] = std::move(lim);
    return ok(std::move(r));
}

ToolOutcome closeSession(const Json& a, ToolContext& ctx) {
    if (!ctx.workspace) return noWorkspace();
    const std::string sid = a["session_id"].asString();
    std::int64_t discarded = 0;
    if (auto* s = ctx.workspace->session(sid)) discarded = static_cast<std::int64_t>(s->candidates.size());
    auto st = ctx.workspace->closeSession(sid);
    if (!st.ok()) return fail(st.error());
    Json r = Json::object();
    r["closed"] = Json(true);
    r["discarded_candidates"] = Json(discarded);
    return ok(std::move(r));
}

ToolOutcome listProjects(const Json& a, ToolContext& ctx) {
    if (!ctx.workspace) return noWorkspace();
    auto list = ctx.workspace->listProjects(a["session_id"].asString());
    if (!list.ok()) return fail(list.error());
    JsonArray ps;
    for (const auto* p : list.value()) {
        Json e = Json::object();
        e["project_id"] = Json(p->id);
        e["root_id"] = Json(p->rootId);
        e["name"] = Json(p->name);
        ps.push_back(std::move(e));
    }
    Json r = Json::object();
    r["truncated"] = Json(list.value().size() >= ctx.workspace->limits().maxListedProjects);
    r["projects"] = Json(std::move(ps));
    return ok(std::move(r));
}

ToolOutcome openProject(const Json& a, ToolContext& ctx) {
    if (!ctx.workspace) return noWorkspace();
    const std::string sid = a["session_id"].asString(), pid = a["project_id"].asString();
    auto op = ctx.workspace->openProject(sid, pid);
    if (!op.ok()) return fail(op.error());
    const auto& p = op.value()->project;
    std::int64_t notes = 0;
    for (const auto& t : p.score.tracks) notes += static_cast<std::int64_t>(t.notes.size());
    Json r = Json::object();
    r["project_id"] = Json(pid);
    r["name"] = Json(ctx.workspace->session(sid)->projects.at(pid).name);
    r["revision"] = Json(op.value()->revision);
    r["title"] = Json(p.plan.title.value_or(""));
    r["tracks"] = Json(static_cast<std::int64_t>(p.score.tracks.size()));
    r["sections"] = Json(static_cast<std::int64_t>(p.score.sections.size()));
    r["notes"] = Json(notes);
    return ok(std::move(r));
}

ToolOutcome createCandidate(const Json& a, ToolContext& ctx) {
    if (!ctx.workspace) return noWorkspace();
    auto tx = mgl::loadTransactionJson(a["transaction"].asString());
    if (!tx.ok()) {
        std::string msg = "invalid transaction";
        for (const auto& d : tx.diagnostics)
            if (d.severity == mgl::Severity::Error) { msg = d.code + ": " + d.message; break; }
        return errorOutcome(msg, "/transaction");
    }
    auto c = ctx.workspace->createCandidate(a["session_id"].asString(), a["project_id"].asString(), *tx.transaction,
                                            a["from_candidate_id"].asString(""));
    if (!c.ok()) return fail(c.error());
    Json r = candidateJson(*c.value());
    const auto& d = c.value()->diff;
    r["notes_added"] = countOf(d.notesAdded);
    r["notes_removed"] = countOf(d.notesRemoved);
    r["notes_modified"] = countOf(d.notesModified);
    r["tracks_changed"] = stringsArray(d.tracksChanged);
    r["sections_changed"] = stringsArray(d.sectionsChanged);
    support::addHeard(r, c.value()->notes);
    return ok(std::move(r));
}

ToolOutcome listCandidates(const Json& a, ToolContext& ctx) {
    if (!ctx.workspace) return noWorkspace();
    Session* s = ctx.workspace->session(a["session_id"].asString());
    if (!s) return fail(Error{"mcp.workspace.unknown_session", "unknown or closed session"});
    JsonArray cs;
    for (const auto& [id, c] : s->candidates) {
        (void)id;
        cs.push_back(candidateJson(c));
    }
    Json r = Json::object();
    r["candidates"] = Json(std::move(cs));
    return ok(std::move(r));
}

ToolOutcome discardCandidate(const Json& a, ToolContext& ctx) {
    if (!ctx.workspace) return noWorkspace();
    auto st = ctx.workspace->discardCandidate(a["session_id"].asString(), a["candidate_id"].asString());
    if (!st.ok()) return fail(st.error());
    Json r = Json::object();
    r["discarded"] = Json(true);
    return ok(std::move(r));
}

const char* kRevision = R"({"type":"string","maxLength":67})";
const char* kStrings = R"({"type":"array","maxItems":10000,"items":{"type":"string"}})";

}  // namespace

void registerWorkspaceTools(ToolRegistry& r) {
    auto add = [&](const char* name, const char* title, const char* description, Json in, const char* out,
                   std::vector<std::string> caps, SideEffect se, ToolHandler h) {
        ToolSpec s;
        s.name = name;
        s.title = title;
        s.description = description;
        s.inputSchema = std::move(in);
        s.outputSchema = Json::parse(out).value();
        s.capabilities = std::move(caps);
        s.sideEffect = se;
        s.handler = std::move(h);
        addBuiltin(r, std::move(s));
    };
    add("workspace.open_session", "Open a workspace session",
        "Opens an isolated session over the workspace roots the user configured when starting the server. Returns an opaque "
        "session id; projects, candidates and ids are private to the session and discarded when it closes.",
        inputSchema({}, {}),
        R"({"type":"object","required":["session_id","roots","limits"],"properties":{"session_id":{"type":"string"},
           "roots":{"type":"array","items":{"type":"object","required":["root_id","name"],"properties":{"root_id":{"type":"string"},"name":{"type":"string"}}}},
           "limits":{"type":"object","properties":{"max_open_projects":{"type":"integer"},"max_candidates":{"type":"integer"}}}}})",
        {"workspace.session"}, SideEffect::CandidateWrite, openSession);
    add("workspace.close_session", "Close a workspace session",
        "Closes a session and discards its open projects and temporary candidates. Project files are never modified.",
        inputSchema({{"session_id", kSessionId}}, {"session_id"}),
        R"({"type":"object","required":["closed","discarded_candidates"],"properties":{"closed":{"type":"boolean"},"discarded_candidates":{"type":"integer","minimum":0}}})",
        {"workspace.session"}, SideEffect::CandidateWrite, closeSession);
    add("workspace.list_projects", "List workspace projects",
        "Lists MGL projects (*.mgl) under the configured roots as opaque project ids with root-relative names. Ids are valid "
        "only in the given session.",
        inputSchema({{"session_id", kSessionId}}, {"session_id"}),
        R"({"type":"object","required":["projects","truncated"],"properties":{"truncated":{"type":"boolean"},
           "projects":{"type":"array","items":{"type":"object","required":["project_id","root_id","name"],"properties":{
           "project_id":{"type":"string","pattern":"^p_[0-9a-f]{32}$"},"root_id":{"type":"string"},"name":{"type":"string"}}}}}})",
        {"workspace.session"}, SideEffect::ReadOnly, listProjects);
    add("workspace.open_project", "Open a project read-only",
        "Loads a listed project into session memory (parse + compile) and returns its revision and a short summary. The "
        "project file is read, never written.",
        inputSchema({{"session_id", kSessionId}, {"project_id", kProjectId}}, {"session_id", "project_id"}),
        R"({"type":"object","required":["project_id","name","revision","title","tracks","sections","notes"],"properties":{
           "project_id":{"type":"string"},"name":{"type":"string"},"revision":{"type":"string"},"title":{"type":"string"},
           "tracks":{"type":"integer","minimum":0},"sections":{"type":"integer","minimum":0},"notes":{"type":"integer","minimum":0}}})",
        {"workspace.session", "score.read"}, SideEffect::ReadOnly, openProject);
    Json candIn = inputSchema({{"session_id", kSessionId}, {"project_id", kProjectId},
                               {"transaction", R"({"type":"string","minLength":2,"maxLength":262144})"},
                               {"from_candidate_id", kCandidateId}},
                              {"session_id", "project_id", "transaction"});
    candIn["properties"]["transaction"]["description"] = Json(std::string(transactionOpsDoc()) + " Same format as midigenesis mgl apply.");  // MG-626
    Json candOut = Json::parse(R"({"type":"object","required":["candidate_id","project_id","base_revision","revision","notes_added","notes_removed","notes_modified","tracks_changed","sections_changed"],
        "properties":{"candidate_id":{"type":"string","pattern":"^c_[0-9a-f]{32}$"},"project_id":{"type":"string"},
        "notes_added":{"type":"integer","minimum":0},"notes_removed":{"type":"integer","minimum":0},"notes_modified":{"type":"integer","minimum":0}}})").value();
    candOut["properties"]["base_revision"] = parse(kRevision);
    candOut["properties"]["revision"] = parse(kRevision);
    candOut["properties"]["tracks_changed"] = parse(kStrings);
    candOut["properties"]["sections_changed"] = parse(kStrings);
    candOut["properties"]["heard"] = support::heardSchema();
    add("candidate.create", "Create a candidate from a transaction",
        "Applies an MGL transaction to a copy of an open project (or of one of its candidates) and keeps the result as a "
        "temporary in-memory candidate. Locked tracks, sections, chords and notes are refused; the base revision must match. "
        "The project itself and its file are not changed.",
        std::move(candIn), candOut.dump().c_str(), {"candidate.write", "score.read"}, SideEffect::CandidateWrite, createCandidate);
    add("candidate.list", "List session candidates", "Lists the temporary candidates of a session with their revisions.",
        inputSchema({{"session_id", kSessionId}}, {"session_id"}),
        R"({"type":"object","required":["candidates"],"properties":{"candidates":{"type":"array","items":{"type":"object",
           "required":["candidate_id","project_id","base_revision","revision"],"properties":{"candidate_id":{"type":"string"},"project_id":{"type":"string"},"base_revision":{"type":"string"},"revision":{"type":"string"}}}}}})",
        {"workspace.session"}, SideEffect::ReadOnly, listCandidates);
    add("candidate.discard", "Discard a candidate", "Removes a temporary candidate from its session.",
        inputSchema({{"session_id", kSessionId}, {"candidate_id", kCandidateId}}, {"session_id", "candidate_id"}),
        R"({"type":"object","required":["discarded"],"properties":{"discarded":{"type":"boolean"}}})",
        {"candidate.write"}, SideEffect::CandidateWrite, discardCandidate);
}

}  // namespace mg::mcp
