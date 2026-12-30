// MG-185 workspace and candidate tools. Every id argument is schema-constrained to an opaque handle (no path can pass), every
// result names projects by id and root-relative name only, and nothing is written to disk.
#include <algorithm>
#include <string>

#include "midigenesis/ai/sent_names.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/orchestration/workbench.h"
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

// MG-3953: on the song server the song itself, at the head of its main branch, with its plan when that describes the music.
Result<const ProjectEntry*> offerCurrentSong(ToolContext& ctx, const std::string& sessionId) {
    auto head = ctx.songWorkspace->snapshot("main");
    if (!head.ok()) return head.error();
    const Composition& score = head->envelope.score;
    auto planned = orch::wb::planState(score).project;
    return ctx.workspace->offerSong(sessionId, head->token.str(), ai::songForProvider(score).title, planned ? std::move(*planned) : mgl::Project{{}, score});
}

ToolOutcome listProjects(const Json& a, ToolContext& ctx) {
    if (!ctx.workspace) return noWorkspace();
    const std::string sid = a["session_id"].asString();
    auto list = ctx.workspace->listProjects(sid);
    if (!list.ok()) return fail(list.error());
    JsonArray ps;
    const auto add = [&ps](const ProjectEntry& p) {
        Json e = Json::object();
        e["project_id"] = Json(p.id);
        e["root_id"] = Json(p.rootId);
        e["name"] = Json(p.name);
        ps.push_back(std::move(e));
    };
    for (const auto* p : list.value()) add(*p);
    if (ctx.workspace->offersSong() && ctx.songWorkspace) {
        auto song = offerCurrentSong(ctx, sid);
        if (!song.ok()) return fail(song.error());
        add(*song.value());
    }
    Json r = Json::object();
    r["truncated"] = Json(list.value().size() >= ctx.workspace->limits().maxListedProjects);
    r["projects"] = Json(std::move(ps));
    return ok(std::move(r));
}

ToolOutcome openProject(const Json& a, ToolContext& ctx) {
    if (!ctx.workspace) return noWorkspace();
    const std::string sid = a["session_id"].asString(), pid = a["project_id"].asString();
    if (const Session* s = ctx.workspace->session(sid); s && s->offered.count(pid) && ctx.songWorkspace)
        if (auto song = offerCurrentSong(ctx, sid); !song.ok()) return fail(song.error());  // the song may have moved on since it was listed
    auto op = ctx.workspace->openProject(sid, pid);
    if (!op.ok()) return fail(op.error());
    const auto& p = op.value()->project;
    std::int64_t notes = 0;
    for (const auto& t : p.score.tracks) notes += static_cast<std::int64_t>(t.notes.size());
    Json r = Json::object();
    r["project_id"] = Json(pid);
    r["name"] = Json(ctx.workspace->session(sid)->projects.at(pid).name);
    r["revision"] = Json(op.value()->revision);
    r["title"] = Json(p.plan.title.value_or(op.value()->songToken.empty() ? std::string() : ai::songForProvider(p.score).title));  // a song without a plan has its own
    r["tracks"] = Json(static_cast<std::int64_t>(p.score.tracks.size()));
    r["sections"] = Json(static_cast<std::int64_t>(p.score.sections.size()));
    r["notes"] = Json(notes);
    support::noteEngineSwaps(r, op.value()->engineSwaps);
    support::notePadBassRepairs(r, op.value()->padBassRepairs);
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
    support::noteEngineSwaps(r, c.value()->engineSwaps);
    support::noteDroppedNotes(r, c.value()->droppedNotes);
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

// ---------------- MG-3757: songs written by id ----------------
constexpr const char* kSongId = R"({"type":"string","minLength":34,"maxLength":34,"pattern":"^g_[0-9a-f]{32}$","description":"opaque song id from workspace.create_song, valid only in its session"})";
constexpr const char* kProposalId = R"({"type":"string","minLength":34,"maxLength":34,"pattern":"^q_[0-9a-f]{32}$","description":"opaque proposal id from workspace.revise_song"})";
constexpr const char* kSongRevision = R"({"type":"string","minLength":1,"maxLength":128,"description":"song revision returned by the last song tool; a change prepared against an older one is refused"})";
constexpr const char* kSummarySchema = R"({"type":"object","required":["title","tracks","notes"],"properties":{"title":{"type":"string"},
    "tracks":{"type":"array","items":{"type":"object","required":["name","notes"],"properties":{"name":{"type":"string"},"notes":{"type":"integer","minimum":0}}}},
    "notes":{"type":"integer","minimum":0}}})";

Json songSummary(const SongState& st) {
    JsonArray tracks;
    std::int64_t total = 0;
    for (const auto& tr : st.score.tracks) {
        Json e = Json::object();
        e["name"] = Json(tr.name);
        e["notes"] = Json(static_cast<std::int64_t>(tr.notes.size()));
        total += static_cast<std::int64_t>(tr.notes.size());
        tracks.push_back(std::move(e));
    }
    Json r = Json::object();
    r["title"] = Json(st.title);
    r["tracks"] = Json(std::move(tracks));
    r["notes"] = Json(total);
    return r;
}

ToolOutcome createSong(const Json& a, ToolContext& ctx) {
    if (!ctx.workspace) return noWorkspace();
    auto st = ctx.workspace->createSong(a["session_id"].asString(), a["title"].asString(), a["mgl"].asString(), a["guard_pad_bass"].asBool(true));
    if (!st.ok()) return fail(st.error());
    Json r = Json::object();
    r["song_id"] = Json(st->songId);
    r["revision"] = Json(st->revision);
    r["summary"] = songSummary(st.value());
    support::noteEngineSwaps(r, st->engineSwaps);
    return ok(std::move(r));
}

// MG-4887: the exact notes of a song that its plan does not give, from byte `from`, cut after a line.
constexpr std::size_t kNotesPart = 128 * 1024;
void addNotesText(Json& r, const std::string& text, std::int64_t from) {
    if (text.empty()) {
        r["plan_note"] = Json("The plan in mgl does not give this song: an edit is in the notes only. The notes cannot be written as MGL.");
        return;
    }
    r["plan_note"] = Json("The plan in mgl does not give this song: an edit is in the notes only. notes_mgl has the exact notes; use it to make this music again.");
    const auto inCharacter = [&text](std::size_t i) { return i < text.size() && (static_cast<unsigned char>(text[i]) & 0xC0) == 0x80; };
    std::size_t begin = std::min(static_cast<std::size_t>(from), text.size());
    while (inCharacter(begin)) ++begin;
    std::size_t end = std::min(begin + kNotesPart, text.size());
    if (end < text.size())
        if (const std::size_t line = text.rfind('\n', end - 1); line != std::string::npos && line >= begin) end = line + 1;
    while (inCharacter(end)) --end;
    r["notes_mgl"] = Json(text.substr(begin, end - begin));
    r["notes_mgl_bytes"] = Json(static_cast<std::int64_t>(text.size()));
    r["notes_next"] = Json(end < text.size() ? static_cast<std::int64_t>(end) : std::int64_t{-1});
}

ToolOutcome openSong(const Json& a, ToolContext& ctx) {
    if (!ctx.workspace) return noWorkspace();
    auto st = ctx.workspace->openSong(a["session_id"].asString(), a["song_id"].asString());
    if (!st.ok()) return fail(st.error());
    Json r = Json::object();
    r["song_id"] = Json(st->songId);
    r["revision"] = Json(st->revision);
    r["mgl"] = Json(st->mgl);
    r["plan_matches"] = Json(st->planMatches);
    if (!st->planMatches) addNotesText(r, st->notesText, a["notes_from"].asInt(0));
    r["summary"] = songSummary(st.value());
    return ok(std::move(r));
}

ToolOutcome reviseSong(const Json& a, ToolContext& ctx) {
    if (!ctx.workspace) return noWorkspace();
    auto tx = mgl::loadTransactionJson(a["transaction"].asString());
    if (!tx.ok()) {
        std::string msg = "invalid transaction";
        for (const auto& d : tx.diagnostics)
            if (d.severity == mgl::Severity::Error) { msg = d.code + ": " + d.message; break; }
        return errorOutcome(msg, "/transaction");
    }
    auto p = ctx.workspace->reviseSong(a["session_id"].asString(), a["song_id"].asString(), a["base_revision"].asString(), *tx.transaction);
    if (!p.ok()) return fail(p.error());
    const auto& d = p.value()->diff;
    Json diff = Json::object();
    diff["notes_added"] = countOf(d.notesAdded);
    diff["notes_removed"] = countOf(d.notesRemoved);
    diff["notes_modified"] = countOf(d.notesModified);
    diff["tracks_changed"] = stringsArray(d.tracksChanged);
    diff["sections_changed"] = stringsArray(d.sectionsChanged);
    Json r = Json::object();
    r["proposal_id"] = Json(p.value()->id);
    r["base_revision"] = Json(p.value()->baseToken);
    r["diff"] = std::move(diff);
    support::noteEngineSwaps(r, p.value()->engineSwaps);
    support::noteDroppedNotes(r, p.value()->droppedNotes);
    return ok(std::move(r));
}

ToolOutcome commitSong(const Json& a, ToolContext& ctx) {
    if (!ctx.workspace) return noWorkspace();
    auto st = ctx.workspace->commitSong(a["session_id"].asString(), a["song_id"].asString(), a["proposal_id"].asString(),
                                        a["base_revision"].asString());
    if (!st.ok()) return fail(st.error());
    Json r = Json::object();
    r["revision"] = Json(st->revision);
    r["summary"] = songSummary(st.value());
    support::noteEngineSwaps(r, st->engineSwaps);
    return ok(std::move(r));
}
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
    const auto swapped = [](const std::string& out) { return support::withEngineSwaps(Json::parse(out).value()).dump(); };  // MG-4274
    const auto leftOut = [](const std::string& out) { return support::withDroppedNotes(Json::parse(out).value()).dump(); };  // MG-5352
    add("workspace.open_session", "Open a workspace session",
        "Opens an isolated session over the workspace roots the user configured when starting the server. Returns an opaque "
        "session id; projects, candidates and ids are private to the session and discarded when it closes.",
        inputSchema({}, {}),
        R"({"type":"object","required":["session_id","roots","limits"],"properties":{"session_id":{"type":"string"},
           "roots":{"type":"array","items":{"type":"object","required":["root_id","name"],"properties":{"root_id":{"type":"string"},"name":{"type":"string"}}}},
           "limits":{"type":"object","properties":{"max_open_projects":{"type":"integer"},"max_candidates":{"type":"integer"}}}}})",
        {"workspace.session"}, SideEffect::CandidateWrite, openSession);
    add("workspace.close_session", "Close a workspace session",
        "Closes a session and discards its open projects, its temporary candidates and the songs written in it. Those songs "
        "cannot be got back. Project files are never modified.",
        inputSchema({{"session_id", kSessionId}}, {"session_id"}),
        R"({"type":"object","required":["closed","discarded_candidates"],"properties":{"closed":{"type":"boolean"},"discarded_candidates":{"type":"integer","minimum":0}}})",
        {"workspace.session"}, SideEffect::CandidateWrite, closeSession);
    add("workspace.list_projects", "List workspace projects",
        "Lists MGL projects (*.mgl) under the configured roots as opaque project ids with root-relative names. The names of all "
        "projects and folders below the roots are returned. Ids are valid only in the given session.",
        inputSchema({{"session_id", kSessionId}}, {"session_id"}),
        R"({"type":"object","required":["projects","truncated"],"properties":{"truncated":{"type":"boolean"},
           "projects":{"type":"array","items":{"type":"object","required":["project_id","root_id","name"],"properties":{
           "project_id":{"type":"string","pattern":"^p_[0-9a-f]{32}$"},"root_id":{"type":"string"},"name":{"type":"string"}}}}}})",
        {"workspace.session"}, SideEffect::ReadOnly, listProjects);
    add("workspace.open_project", "Open a project read-only",
        "Loads a listed project into session memory (parse + compile) and returns its revision and a short summary. The "
        "project file is read, never written.",
        inputSchema({{"session_id", kSessionId}, {"project_id", kProjectId}}, {"session_id", "project_id"}),
        support::withPadBassRepairs(support::withPlanNotice(parse(swapped(R"({"type":"object","required":["project_id","name","revision","title","tracks","sections","notes"],"properties":{
           "project_id":{"type":"string"},"name":{"type":"string"},"revision":{"type":"string"},"title":{"type":"string"},
           "tracks":{"type":"integer","minimum":0},"sections":{"type":"integer","minimum":0},"notes":{"type":"integer","minimum":0}}})").c_str()))).dump().c_str(),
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
        "temporary in-memory candidate. A change of a locked track, section or chord is refused; locked notes stay and the rest of the "
        "edit goes on; the base revision must match. "
        "The project itself and its file are not changed.",
        std::move(candIn), leftOut(swapped(candOut.dump())).c_str(), {"candidate.write", "score.read"}, SideEffect::CandidateWrite, createCandidate);
    add("candidate.list", "List session candidates", "Lists the temporary candidates of a session with their revisions.",
        inputSchema({{"session_id", kSessionId}}, {"session_id"}),
        R"({"type":"object","required":["candidates"],"properties":{"candidates":{"type":"array","items":{"type":"object",
           "required":["candidate_id","project_id","base_revision","revision"],"properties":{"candidate_id":{"type":"string"},"project_id":{"type":"string"},"base_revision":{"type":"string"},"revision":{"type":"string"}}}}}})",
        {"workspace.session"}, SideEffect::ReadOnly, listCandidates);
    add("candidate.discard", "Discard a candidate", "Removes a temporary candidate from its session.",
        inputSchema({{"session_id", kSessionId}, {"candidate_id", kCandidateId}}, {"session_id", "candidate_id"}),
        R"({"type":"object","required":["discarded"],"properties":{"discarded":{"type":"boolean"}}})",
        {"candidate.write"}, SideEffect::CandidateWrite, discardCandidate);

    // MG-3757: create, read, revise and commit the song being written, by id. Songs live in session memory; commits go to
    // the song's draft branch "writing" (the person's main branch is never changed); a role-restricted session can only
    // propose.
    const auto withSummary = [](const char* base, std::initializer_list<const char*> revisionKeys, bool summary = true) {
        Json o = Json::parse(base).value();
        if (summary) o["properties"]["summary"] = Json::parse(kSummarySchema).value();
        for (const char* k : revisionKeys) o["properties"][k] = Json::parse(kSongRevision).value();
        return o.dump();
    };
    const std::string createOut = withSummary(R"({"type":"object","required":["song_id","revision","summary"],"properties":{"song_id":{"type":"string","pattern":"^g_[0-9a-f]{32}$"}}})", {"revision"});
    add("workspace.create_song", "Create a song from an MGL plan",
        "Compiles an MGL plan into a new song held in this session (never on disk) and commits it as the song's first "
        "revision. Returns the song id, its revision and a summary (title, tracks with note counts, total notes).",
        inputSchema({{"session_id", kSessionId}, {"title", R"({"type":"string","minLength":1,"maxLength":200})"},
                     {"mgl", R"({"type":"string","minLength":1,"maxLength":1048576,"description":"MGL plan text or MGL JSON"})"},
                     {"guard_pad_bass", R"({"type":"boolean","description":"Repair a pad or bass line that stays on one pitch or one held note. Stored with the song. Default true"})"}},
                    {"session_id", "title", "mgl"}),
        swapped(createOut).c_str(), {"workspace.session", "candidate.write"}, SideEffect::CandidateWrite, createSong);
    const std::string openOut = withSummary(R"({"type":"object","required":["song_id","revision","mgl","plan_matches","summary"],"properties":{"song_id":{"type":"string"},"mgl":{"type":"string"},
        "plan_matches":{"type":"boolean","description":"true: mgl compiles to exactly this song"},
        "plan_note":{"type":"string","description":"only when plan_matches is false; tell the person"},
        "notes_mgl":{"type":"string","description":"only when plan_matches is false: an MGL text with the song's exact notes, in parts of at most 131072 bytes"},
        "notes_mgl_bytes":{"type":"integer","minimum":0,"description":"length of the whole text"},
        "notes_next":{"type":"integer","minimum":-1,"description":"notes_from of the next part; -1: this was the last"}}})", {"revision"});
    add("workspace.open_song", "Read a song by id",
        "Returns the current revision of a song created in this session, its MGL plan text and a summary.",
        inputSchema({{"session_id", kSessionId}, {"song_id", kSongId},
                     {"notes_from", R"({"type":"integer","minimum":0,"maximum":1000000000,"description":"notes_next of the last part; default 0"})"}},
                    {"session_id", "song_id"}), openOut.c_str(),
        {"workspace.session", "score.read"}, SideEffect::ReadOnly, openSong);
    Json reviseIn = inputSchema({{"session_id", kSessionId}, {"song_id", kSongId}, {"base_revision", kSongRevision},
                                 {"transaction", R"({"type":"string","minLength":2,"maxLength":262144})"}},
                                {"session_id", "song_id", "base_revision", "transaction"});
    reviseIn["properties"]["transaction"]["description"] =
        Json(std::string(transactionOpsDoc()) + " The patch's own base_revision is not used: base_revision of this tool is the song revision.");
    const std::string reviseOut = withSummary(R"({"type":"object","required":["proposal_id","base_revision","diff"],"properties":{"proposal_id":{"type":"string","pattern":"^q_[0-9a-f]{32}$"},
        "diff":{"type":"object","properties":{"notes_added":{"type":"integer","minimum":0},"notes_removed":{"type":"integer","minimum":0},
        "notes_modified":{"type":"integer","minimum":0},"tracks_changed":{"type":"array","items":{"type":"string"}},"sections_changed":{"type":"array","items":{"type":"string"}}}}}})", {"base_revision"}, false);
    add("workspace.revise_song", "Propose a revision of a song",
        "Applies an MGL transaction to the current revision of a song (a change of a locked track, section or chord is "
        "refused; locked notes stay and the rest of the edit goes on) and keeps the result as a proposal with its diff. Nothing changes until workspace.commit_song.",
        std::move(reviseIn), leftOut(swapped(reviseOut)).c_str(), {"workspace.session", "candidate.write"}, SideEffect::CandidateWrite, reviseSong);
    const std::string commitOut = withSummary(R"({"type":"object","required":["revision","summary"],"properties":{}})", {"revision"});
    add("workspace.commit_song", "Commit a proposed revision",
        "Commits a proposal as the song's new revision when base_revision is still the song's revision (else ws.service.stale). "
        "A session restricted to a role may only propose (mcp.workspace.propose_only).",
        inputSchema({{"session_id", kSessionId}, {"song_id", kSongId}, {"proposal_id", kProposalId}, {"base_revision", kSongRevision}},
                    {"session_id", "song_id", "proposal_id", "base_revision"}),
        swapped(commitOut).c_str(), {"workspace.session", "candidate.write"}, SideEffect::CandidateWrite, commitSong);
}

}  // namespace mg::mcp
