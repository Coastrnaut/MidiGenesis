// MG-331 song-workspace MCP tools. See include/midigenesis/mcp/song_workspace.h and
// specs/331-mg-331-mcp-bridge/contracts/song-workspace-tools.md. Every call goes through the shared workspace command
// contract (mg.workspace.command/1) or the workspace service with the host-bound assistant actor; no argument names a
// file, a path, an actor or a database statement, and no tool approves, restores, merges or changes locks.
#include "midigenesis/mcp/song_workspace.h"

#include <atomic>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "tool_support.h"

namespace mg::mcp {

namespace {

using namespace support;

constexpr const char* kBranchSchema =
    R"J({"type":"string","minLength":1,"maxLength":128,"pattern":"^[A-Za-z0-9_./-]+$","description":"branch name (default main)"})J";
constexpr std::size_t kMaxScoreText = 1024u * 1024u;  // registry bound for input strings
constexpr const char* kRevisionTokenSchema =
    R"J({"type":"string","minLength":5,"maxLength":160,"pattern":"^w1-[0-9]+-[0-9a-f]{64}$","description":"revision token the change was prepared against (from song.read)"})J";

ToolOutcome noSong() { return errorOutcome("mcp.song.unavailable: no song workspace is bound to this server"); }

// Runs one shared workspace command as the assistant (the host binds the actor; arguments never do).
Result<Json> command(ToolContext& ctx, std::string_view name, Json params) {
    const Json resp = ws::executeCommand(*ctx.songWorkspace, ws::makeCommand(name, std::move(params)), ws::hostActor(ws::Host::Mcp));
    if (!resp["ok"].asBool(false)) {
        const auto& e = resp["error"];
        return Result<Json>::fail(e["code"].asString("ws.command"), e["message"].asString());
    }
    return resp["result"];
}

Json summaryOf(const Composition& c) {
    Json s = Json::object();
    s["title"] = Json(c.title);
    std::int64_t notes = 0;
    JsonArray tracks;
    for (const auto& t : c.tracks) {
        Json o = Json::object();
        o["id"] = Json(static_cast<std::int64_t>(t.id));
        o["name"] = Json(t.name);
        o["notes"] = Json(static_cast<std::int64_t>(t.notes.size()));
        o["locked"] = Json(t.locked);
        notes += static_cast<std::int64_t>(t.notes.size());
        tracks.push_back(std::move(o));
    }
    s["tracks"] = Json(std::move(tracks));
    s["notes"] = Json(notes);
    return s;
}

ToolOutcome info(const Json&, ToolContext& ctx) {
    if (!ctx.songWorkspace) return noSong();
    auto r = command(ctx, "workspace.info", Json::object());
    if (!r.ok()) return fail(r.error());
    auto b = command(ctx, "branch.list", Json::object());
    if (!b.ok()) return fail(b.error());
    Json out = Json::object();
    out["workspace"] = r.value();
    out["branches"] = b.value();
    out["read_only"] = Json(ctx.songWorkspace->readOnly());
    return ok(std::move(out));
}

ToolOutcome read(const Json& a, ToolContext& ctx) {
    if (!ctx.songWorkspace) return noSong();
    const std::string branch = a["branch"].asString("main");
    auto snap = ctx.songWorkspace->snapshot(branch);
    if (!snap.ok()) return fail(snap.error());
    Json out = Json::object();
    out["branch"] = Json(snap->branch.name);
    out["revision"] = Json(snap->revision.id.str());
    out["revision_token"] = Json(snap->token.str());
    out["plan_state"] = Json(std::string(ws::planStateName(snap->envelope.planState)));
    out["summary"] = summaryOf(snap->envelope.score);
    if (a["include_score"].asBool(false)) out["score"] = Json(toJson(snap->envelope.score).dump());  // canonical JSON text
    return ok(std::move(out));
}

ToolOutcome history(const Json& a, ToolContext& ctx) {
    if (!ctx.songWorkspace) return noSong();
    Json p = Json::object();
    p["branch"] = Json(a["branch"].asString("main"));
    p["limit"] = Json(a["limit"].asInt(20));
    auto r = command(ctx, "history.list", std::move(p));
    if (!r.ok()) return fail(r.error());
    Json out = Json::object();
    out["history"] = r.value();
    return ok(std::move(out));
}

ToolOutcome propose(const Json& a, ToolContext& ctx) {
    if (!ctx.songWorkspace) return noSong();
    auto& svc = *ctx.songWorkspace;
    if (svc.readOnly()) return errorOutcome("ws.service.read_only: the song workspace is open read-only");
    auto head = svc.snapshot("main");
    if (!head.ok()) return fail(head.error());
    const std::string base = a["base_revision"].asString();
    if (base != head->token.str())
        return errorOutcome("ws.service.stale: the song changed since " + base + "; read it again and prepare the change on " +
                            head->token.str());
    auto parsed = Json::parse(a["score"].asString());  // canonical score JSON text (bounded by the schema and quotas)
    if (!parsed.ok()) return errorOutcome("mcp.song.score: the score is not JSON");
    auto score = compositionFromJson(parsed.value());  // validated again by the envelope
    if (!score.ok()) return fail(score.error());
    const std::string reason = clip("assistant candidate: " + a["reason"].asString("change"), ws::kMaxReasonBytes);
    auto env = ws::envelopeWithScore(head->envelope, std::move(score).take(), reason);
    if (!env.ok()) return fail(env.error());
    // Stored as a candidate on its own draft branch by the assistant (the service refuses main, approvals and lock
    // changes by agents and checks locks against the base version).
    auto saved = ws::saveCandidate(svc, head.value(), "assistant/c", env.value(), ws::hostActor(ws::Host::Mcp).role, reason,
                                   "mcp song.propose", ws::ProviderRef{"mcp-local-stdio", "host-assistant-unreported"});  // MG-378 labels; the host does not report its model
    if (!saved.ok()) return fail(saved.error());
    Json out = Json::object();
    out["candidate_revision"] = Json(saved->revision.str());
    out["candidate_hash"] = Json(saved->hash);
    out["candidate_branch"] = Json(saved->branch);
    out["origin_branch"] = Json(saved->origin.str());  // MG-382: approvable only on this branch
    out["base_revision"] = Json(base);
    out["note"] = Json("stored as a candidate; only the person can approve it in the studio");
    return ok(std::move(out));
}

// MG-626: the person's approval of a stored candidate: a version by the user of kind `approval` whose content hash
// equals the candidate's, on the branch the candidate was prepared on, after the candidate. Returns its revision id.
Result<std::string> approvalOf(ws::WorkspaceService& svc, const ws::Snapshot& candidate, const std::string& hash) {
    std::string origin = "main";
    if (auto meta = svc.revisionMetadata(candidate.revision.id.str()); meta.ok() && meta->baseRevision) {
        if (auto base = svc.snapshotAt(meta->baseRevision->str()); base.ok()) origin = base->branch.id.str();
    }
    auto hist = svc.history(origin, ws::kMaxHistoryLimit);
    if (!hist.ok()) return hist.error();
    for (const auto& v : hist.value()) {
        if (v.record.sequence <= candidate.revision.sequence) break;  // newest first: nothing older can approve it
        if (v.record.envelopeHash != hash) continue;
        auto m = svc.revisionMetadata(v.record.id.str());
        if (m.ok() && m->operation == "approval" && m->authorType == ws::ActorKind::User && m->resultHash == hash) return v.record.id.str();
    }
    return Error{"mcp.song.not_approved",
                 "the person has not approved this candidate; they approve it in the studio. Nothing was exported or written"};
}

ToolOutcome exportSong(const Json& a, ToolContext& ctx) {
    if (!ctx.songWorkspace) return noSong();
    auto& svc = *ctx.songWorkspace;
    const std::string rev = a["candidate_revision"].asString(), hash = a["candidate_hash"].asString();
    auto cand = ws::verifyCandidate(svc, rev, hash);  // an assistant's version with exactly this content
    if (!cand.ok()) return fail(cand.error());
    auto approved = approvalOf(svc, cand.value(), hash);
    if (!approved.ok()) return fail(approved.error());
    auto snap = svc.snapshotAt(approved.value());
    if (!snap.ok()) return fail(snap.error());
    if (snap->revision.envelopeHash != hash) return errorOutcome("ws.workbench.hash: the approved version does not match the candidate");
    const auto bytes = midi::writeSmf(midi::compositionToSmf(snap->envelope.score));
    if (bytes.size() > kMaxExportBytes)
        return fail("mcp.export.too_large", "the Standard MIDI File exceeds " + std::to_string(kMaxExportBytes) + " bytes; export it from the studio");
    const auto view = ws::planViewOf(snap->envelope);
    const std::string mglText = view.state == ws::PlanState::Attached ? view.planText : std::string();
    Json out = Json::object();
    out["candidate_revision"] = Json(rev);
    out["approved_revision"] = Json(approved.value());
    out["mgl"] = Json(mglText);
    out["mgl_sha256"] = Json(sha256Hex(mglText));
    out["midi_base64"] = Json(base64Encode(bytes));
    out["midi_bytes"] = Json(static_cast<std::int64_t>(bytes.size()));
    out["midi_sha256"] = Json(sha256Hex(bytes));
    out["written_to_disk"] = Json(false);
    return ok(std::move(out));
}

}  // namespace

void registerSongWorkspaceTools(ToolRegistry& r) {
    Json branch = parse(kBranchSchema);
    addTool(r, "song.info", "Song workspace information",
            "Identity, title and branches of the song workspace bound to this server, and whether it is read-only. "
            "Read only; the workspace is reached through the shared workspace command contract as the assistant.",
            objectSchema({}, {}),
            parse(R"J({"type":"object","required":["workspace","branches","read_only"],"properties":{
              "workspace":{"type":"object"},"branches":{"type":"object"},"read_only":{"type":"boolean"}}})J"),
            {"score.read"}, SideEffect::ReadOnly, info);
    addTool(r, "song.read", "Read the current song version",
            "The head version of a branch: revision id, the revision token a change must be prepared against, plan state, "
            "a track summary and optionally the full canonical score. Read only.",
            objectSchema({{"branch", branch},
                          {"include_score", parse(R"J({"type":"boolean","description":"include the full canonical score (default false)"})J")}},
                         {}),
            parse(R"J({"type":"object","required":["branch","revision","revision_token","plan_state","summary"],"properties":{
              "branch":{"type":"string"},"revision":{"type":"string"},"revision_token":{"type":"string"},"plan_state":{"type":"string"},
              "summary":{"type":"object"},"score":{"type":"string"}}})J"),
            {"score.read"}, SideEffect::ReadOnly, read);
    addTool(r, "song.history", "List song versions",
            "Newest-first versions of a branch with author, reason and revision token. Read only.",
            objectSchema({{"branch", branch}, {"limit", intSchema(1, 200, "number of versions (default 20)")}}, {}),
            parse(R"J({"type":"object","required":["history"],"properties":{"history":{"type":"object"}}})J"),
            {"score.read"}, SideEffect::ReadOnly, history);
    addTool(r, "song.propose", "Propose a change as a candidate",
            "Stores a complete changed score as a candidate version on a new draft branch, prepared against the revision "
            "token from song.read. It never changes the main branch: the person reviews and approves candidates in the "
            "studio. Refused when the song changed since the token, when locked material would change, or when the "
            "workspace is read-only. Requires the candidate.write grant.",
            objectSchema({{"base_revision", parse(kRevisionTokenSchema)},
                          {"score", stringSchema(2, kMaxScoreText, "the complete changed score as canonical JSON text (from song.read with include_score)")},
                          {"reason", stringSchema(1, 500, "one line describing the change")}},
                         {"base_revision", "score"}),
            parse(R"J({"type":"object","required":["candidate_revision","candidate_hash","candidate_branch","base_revision","note"],"properties":{
              "candidate_revision":{"type":"string"},"candidate_hash":{"type":"string"},"candidate_branch":{"type":"string"},"origin_branch":{"type":"string"},
              "base_revision":{"type":"string"},"note":{"type":"string"}}})J"),
            {"candidate.write"}, SideEffect::CandidateWrite, propose);
    addTool(r, "song.export", "Export an approved candidate",
            "Returns a candidate the person approved in the studio as canonical MGL text (when its plan is attached) and a "
            "Standard MIDI File (base64, at most 180000 bytes) with SHA-256 of each, in the result. Refused with nothing "
            "returned (mcp.song.not_approved) until the person's approval version with the candidate's content exists. Takes no "
            "path and writes nothing: no file, no version.",
            objectSchema({{"candidate_revision", parse(R"J({"type":"string","minLength":40,"maxLength":40,"pattern":"^rev_[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$","description":"candidate revision from mgl.compile_candidate or song.propose"})J")},
                          {"candidate_hash", parse(R"J({"type":"string","minLength":64,"maxLength":64,"pattern":"^[0-9a-f]{64}$","description":"candidate content hash from mgl.compile_candidate or song.propose"})J")}},
                         {"candidate_revision", "candidate_hash"}),
            parse(R"J({"type":"object","required":["candidate_revision","approved_revision","mgl","mgl_sha256","midi_base64","midi_bytes","midi_sha256","written_to_disk"],"properties":{
              "candidate_revision":{"type":"string"},"approved_revision":{"type":"string"},"mgl":{"type":"string"},"mgl_sha256":{"type":"string"},
              "midi_base64":{"type":"string"},"midi_bytes":{"type":"integer","minimum":0,"maximum":180000},"midi_sha256":{"type":"string"},
              "written_to_disk":{"type":"boolean","enum":[false]}}})J"),
            {"score.read"}, SideEffect::ReadOnly, exportSong);
}

}  // namespace mg::mcp
