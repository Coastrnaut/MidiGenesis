// MG-331 song-workspace MCP tools. See include/midigenesis/mcp/song_workspace.h and
// specs/331-mg-331-mcp-bridge/contracts/song-workspace-tools.md. Every call goes through the shared workspace command
// contract (mg.workspace.command/1) or the workspace service with the host-bound assistant actor; no argument names a
// file, a path, an actor or a database statement, and no tool approves, restores or changes locks. MG-654: song.merge and
// song.promote (registerSongMergeTools) merge only into the branch the person named at host launch (--grant-merge).
#include "midigenesis/mcp/song_workspace.h"

#include <algorithm>
#include <atomic>
#include <set>
#include <string>

#include "midigenesis/ai/sent_names.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/package.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/theory/theory.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/made_from.h"
#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/merge_conflicts.h"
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

Json summaryOf(const Composition& song) {
    const Composition c = ai::songForProvider(song);  // MG-3551: names that came from a file are plain lines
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
    if (ctx.songSavingStopped) {  // MG-4384: the song is damaged (or the check failed); it is open read-only for this server
        Json s = Json::object();
        s["code"] = ctx.songSavingStopped->code;
        s["message"] = ctx.songSavingStopped->message;
        out["saving_stopped"] = std::move(s);
    }
    return ok(std::move(out));
}

// MG-2057: any branch (main, a candidate's draft, an alternative) is read through the shared `snapshot.read` command, the
// handler the command-line song route reaches with `studio do snapshot.read`, so both routes answer with the same version.
// Summary and score text both come from the canonical score that command returns.
ToolOutcome read(const Json& a, ToolContext& ctx) {
    if (!ctx.songWorkspace) return noSong();
    Json p = Json::object();
    p["branch"] = Json(a["branch"].asString("main"));
    auto snap = command(ctx, "snapshot.read", std::move(p));
    if (!snap.ok()) return fail(snap.error());
    const Json& s = snap.value();
    auto score = compositionFromJson(s["score"]);
    if (!score.ok()) return fail(score.error());
    Json out = Json::object();
    out["branch"] = s["branch"]["name"];
    out["revision"] = s["revision"];
    out["revision_token"] = s["token"];
    out["plan_state"] = s["planState"];
    out["summary"] = summaryOf(score.value());
    if (a["include_score"].asBool(false)) out["score"] = Json(s["score"].dump());  // canonical JSON text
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

// Stores a changed score as a proposal against `head`: one path for a score sent as text and for a session's candidate.
ToolOutcome storeProposal(const Json& a, ToolContext& ctx, ws::WorkspaceService& svc, const ws::Snapshot& head, Composition score) {
    keepImportOrigin(score, head.envelope.score);  // MG-4036: a proposal cannot make an imported song own
    const std::string reason = clip("assistant candidate: " + a["reason"].asString("change"), ws::kMaxReasonBytes);
    auto env = ws::envelopeWithScore(head.envelope, std::move(score), reason);
    if (!env.ok()) return fail(env.error());
    // Stored as a candidate on its own draft branch by the assistant (the service refuses main, approvals and lock
    // changes by agents and checks locks against the base version).
    auto saved = ws::saveCandidate(svc, head, "assistant/c", env.value(), ws::hostActor(ws::Host::Mcp).role, reason,
                                   "mcp song.propose", ws::ProviderRef{"mcp-local-stdio", "host-assistant-unreported"});  // MG-378 labels; the host does not report its model
    if (!saved.ok()) return fail(saved.error());
    if (ctx.songWritten) ctx.songWritten(saved->revision.str());  // MG-4036: this server's own write
    Json out = Json::object();
    out["candidate_revision"] = Json(saved->revision.str());
    out["candidate_hash"] = Json(saved->hash);
    out["candidate_branch"] = Json(saved->branch);
    out["origin_branch"] = Json(saved->origin.str());  // MG-382: approvable only on this branch
    out["base_revision"] = a["base_revision"];
    out["note"] = Json("stored as a candidate; only the person can approve it in the studio");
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
    if (a.contains("made_from"))  // MG-4772
        if (const auto current = ws::checkMadeFrom(svc, head.value(), a["made_from"].asString(), &score.value()); !current.ok())
            return fail(current.error());
    return storeProposal(a, ctx, svc, head.value(), std::move(score).take());
}

// MG-3953: a score as text, or a candidate of a session by its id. The refusals come in the order of the contract.
ToolOutcome proposeScoreOrCandidate(const Json& a, ToolContext& ctx) {
    if (!ctx.songWorkspace) return noSong();
    auto& svc = *ctx.songWorkspace;
    if (svc.readOnly()) return errorOutcome("ws.service.read_only: the song workspace is open read-only");
    const bool score = a.contains("score"), session = a.contains("session_id"), candidate = a.contains("candidate_id");
    if (session != candidate || score == candidate)
        return fail("mcp.song.propose_input", "give the changed song in one way: score, or session_id together with candidate_id; nothing was stored");
    if (candidate && a.contains("made_from"))
        return fail("mcp.song.propose_input", "made_from is only used with score: the server knows which version a candidate was made from; nothing was stored");
    if (score) return propose(a, ctx);

    if (!ctx.workspace) return fail("mcp.workspace.unavailable", "workspace sessions are not available in this server");
    const std::string sid = a["session_id"].asString(), cid = a["candidate_id"].asString();
    const Session* s = ctx.workspace->session(sid);
    if (!s) return fail("mcp.workspace.unknown_session", "unknown or closed session; nothing was stored");
    const auto found = s->candidates.find(cid);
    if (found == s->candidates.end()) {
        if (std::find(s->discarded.begin(), s->discarded.end(), cid) != s->discarded.end())
            return fail("mcp.song.candidate_discarded", "this candidate was discarded or undone; make the change again. Nothing was stored");
        if (ctx.workspace->heldByOtherSession(sid, cid))
            return fail("mcp.song.candidate_other_session", "this candidate belongs to another session; give the session that made it. Nothing was stored");
        return fail("mcp.workspace.unknown_candidate", "unknown candidate id in this session; nothing was stored");
    }
    const auto project = s->open.find(found->second.projectId);
    const std::string started = project == s->open.end() ? std::string() : project->second.songToken;
    if (started.empty())
        return fail("mcp.song.candidate_not_from_song", "this candidate was made from other music than the song of this workspace; open the project with "
                                                        "root_id song from workspace.list_projects and make the change there. Nothing was stored");
    auto head = svc.snapshot("main");
    if (!head.ok()) return fail(head.error());
    const std::string base = a["base_revision"].asString(), now = head->token.str();
    if (started != now || base != now)
        return fail("ws.service.stale", "the candidate started from " + started + ", base_revision is " + base + " and the song is at " + now +
                                            "; list the projects again, open the song and make the change on it. Nothing was stored");
    return storeProposal(a, ctx, svc, head.value(), found->second.project.score);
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
    midi::SmfExportReport midiReport;  // MG-830: returned as export_report (the lines every CLI MIDI path prints)
    const auto bytes = midi::writeSmf(midi::compositionToSmf(snap->envelope.score, midi::SmfExportVersion::V3, &midiReport));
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
    out["export_report"] = exporter::midiExportReportJson(midiReport);
    {  // MG-4292: each muted part written into the returned file (no option hint: the tool has no exclude_muted)
        JsonArray m;
        for (const auto& line : exporter::mutedPartLines(snap->envelope.score, false, false)) m.emplace_back(line);
        if (!m.empty()) out["muted_parts"] = Json(std::move(m));
    }
    out["written_to_disk"] = Json(false);
    return ok(std::move(out));
}

// Research mismatch item 12: the MG-375 full-song workflow (offline variant: deterministic engines, never a provider)
// with its MG-374 critique/revision rounds. Every stage and every kept round is a candidate on its own draft branch,
// written by the assistant; main is never written and the person approves the result in the studio.
ToolOutcome composeDraft(const Json& a, ToolContext& ctx) {
    if (!ctx.songWorkspace) return noSong();
    auto& svc = *ctx.songWorkspace;
    if (svc.readOnly()) return errorOutcome("ws.service.read_only: the song workspace is open read-only");
    orch::FullSongOptions o;
    o.variant = orch::WorkflowVariant::Offline;
    o.workers = 1;
    o.critiqueRounds = static_cast<int>(a["critique_rounds"].asInt(1));
    o.budget.maxWallMs = a["time_limit_seconds"].asInt(0) * 1000;  // MG-3020: as compose --time-limit; 0 = none
    o.cancelRequested = ctx.cancelled;                             // MG-3028
    o.salvageOnStageFailure = true;                                // MG-1457
    gen::ComposeRequest req = orch::referenceStudyRequest();
    const bool custom = a.contains("preset") || a.contains("seed") || a.contains("tempo") || a.contains("key") || a.contains("form") || a.contains("title") ||
                        a["drums_follow_parts"].asBool(false);
    if (a.contains("preset")) {
        req.preset = a["preset"].asString();
        const auto preset = gen::findPreset(req.preset);
        if (!preset) return fail("mcp.song.preset", "unknown preset '" + req.preset + "' (see the presets catalogue)");
        req.title = preset.value().name + " song";  // MG-1399: not the title of the reference study
        req.roles.clear();
        req.tempo.reset();
        req.key.reset();
        req.meterNumerator = 4;
        req.meterDenominator = 4;
        if (auto gp = gen::findGenreProfile(req.preset)) {
            const auto pr = gen::profileRequest(gp.value(), req.seed);
            req.meterNumerator = pr.meterNumerator;
            req.meterDenominator = pr.meterDenominator;
        }
    }
    // MG-1399, as the CLI compose: only the reference study composed with no options keeps the reference title; any
    // option names the song after its preset.
    if (custom && !a.contains("preset"))
        if (auto p = gen::findPreset(req.preset); p.ok()) req.title = p.value().name + " song";
    if (a.contains("seed")) req.seed = static_cast<std::uint64_t>(a["seed"].asInt());
    if (a.contains("tempo")) req.tempo = a["tempo"].asDouble();
    if (a.contains("key")) {
        const std::string k = a["key"].asString();
        const auto colon = k.find(':');
        auto tonic = theory::pitchClassFromName(k.substr(0, colon));
        if (!tonic.ok()) return fail("mcp.song.key", "key must be NOTE[:scale], e.g. D:minor");
        req.key = KeySignature{tonic.value(), colon == std::string::npos ? "major" : k.substr(colon + 1)};
    }
    if (a.contains("form")) req.form = a["form"].asString();
    if (a.contains("title")) req.title = a["title"].asString();
    req.drumsFollowParts = a["drums_follow_parts"].asBool(false);  // MG-3830, as `generate --drums-follow-parts`
    if (custom) o.request = req;
    auto r = orch::runFullSongWorkflow(svc, o);
    if (!r.ok()) return fail(r.error());
    const auto& rep = r.value();
    if (rep.stageFailure) return errorOutcome(rep.stageFailure->text());  // MG-1457
    std::string branch = rep.finalBranch, hash = rep.finalHash;
    for (const auto& st : rep.stages)
        if (st.name == "review" && !st.draftBranch.empty()) {
            branch = st.draftBranch;
            hash = st.draftHash;
        }
    Json out = Json::object();
    out["title"] = Json(rep.title);
    out["proposal_branch"] = Json(branch);
    out["proposal_hash"] = Json(hash);
    out["composed_branch"] = Json(rep.finalBranch);
    out["critique_stop"] = Json(rep.critiqueStop);
    out["stages"] = Json(static_cast<std::int64_t>(rep.stages.size()));
    out["tracks"] = Json(static_cast<std::int64_t>(rep.tracks));
    out["bars"] = Json(rep.bars);
    out["notes"] = Json(static_cast<std::int64_t>(rep.notes));
    out["provider_calls"] = Json(rep.calls);
    noteEngineSwaps(out, rep.engineSwaps);  // MG-4274: of the proposal
    orch::addSongOutcome(out, rep);  // MG-4432: a song with a hole is never reported as done
    orch::addComposeStop(out, rep);  // MG-3020, MG-3028
    if (rep.cancelStop) out["cancel_stop"] = rep.toJson()["cancel_stop"];  // MG-3028: the command has it in its report
    std::string note;
    if (orch::songOutcome(rep) != orch::SongOutcome::Complete) {
        note = rep.timeStop ? rep.timeStop->message : orch::songOutcomeSentence(rep);
        if (rep.cancelStop) {  // MG-3028
            const auto last = rep.cancelStop->lastCompleteSection;
            if (last && static_cast<std::size_t>(*last) < rep.sections.size()) {
                const auto& s = rep.sections[static_cast<std::size_t>(*last)];
                note += "\nThe last complete section is number " + std::to_string(*last + 1) + ", " + s.label + " (bars " + std::to_string(s.fromBar) + "-" +
                        std::to_string(s.toBar) + ").";
            } else {
                note += "\nNo section is complete yet.";
            }
        }
        for (const auto& line : orch::composeDetailLines(rep)) note += "\n" + line;
        note += "\nThe written parts were ";
    } else if (orch::composeCancelled(rep)) {
        note = rep.critiqueDetail + ".\nThe parts were ";
    }
    note += "composed offline by the built-in engines";
    if (!orch::composeCancelled(rep) && !rep.timeStop) note += " and revised by the critique rounds";
    note += "; stored as draft candidates only. "
            "The person approves the proposal in the studio; main was not changed";
    if (req.drumsFollowParts) note += ". The drums follow the other parts (drums_follow_parts).";
    out["note"] = Json(std::move(note));
    return ok(std::move(out));
}

// ---------------- MG-654 (R6-025): song.merge / song.promote under the person's launch grant ----------------
// The studio's merge and promotion (stageMerge/commitMerge, stagePromotion/commitPromotion) for a scripted client. The
// host registers these tools and grants project.mutate only when the person started it with --grant-merge BRANCH; a
// call must name that branch as `into`. Commits are the person's (DocumentBridge, Actor::user()) prepared against the
// target token the client read (base_revision), so a moved target is refused as stale by the service; conflicts
// (locked material and plan changes included) are reported and refused; nothing is written on any refusal.
// The sequence itself is ws::runMergeAction (merge_action.h, MG-690).

// A refusal with the staged report. The server sends only the text of an error (server.cpp), so the text of a conflict
// names each cause once, in the merge window's words (MG-4112 FR-011).
ToolOutcome refusedWith(const Error& e, Json report) {
    std::string text = e.code + ": " + e.message;
    if (e.code == "ws.merge.conflicts") {
        std::set<std::string> said;
        for (const auto& c : report["conflicts"].asArray())
            if (const std::string reason = c["reason"].asString(); said.insert(reason).second)
                text += (said.size() == 1 ? ". " : " ") + ws::conflictReasonText(reason);
    }
    ToolOutcome o = errorOutcome(text);
    o.structured["report"] = std::move(report);
    return o;
}

ToolOutcome mergeOrPromote(const Json& a, ToolContext& ctx, bool promote) {
    if (!ctx.songWorkspace) return noSong();
    auto& svc = *ctx.songWorkspace;
    const std::string into = a["into"].asString();
    if (!ctx.songMergeTarget || into != *ctx.songMergeTarget)
        return fail("mcp.song.merge_target", "the person allowed merges only into '" + ctx.songMergeTarget.value_or(std::string()) +
                                                 "' when starting this server; nothing was written");
    const bool apply = a["apply"].asBool(false);
    const std::string base = a["base_revision"].asString();
    if (apply && base.empty())
        return fail("mcp.song.base_required", "applying needs base_revision, the target token you read; nothing was written");
    if (apply && svc.readOnly()) return errorOutcome("ws.service.read_only: the song workspace is open read-only");
    // MG-690: the one merge-and-promote action shared with `midigenesis_ws merge|promote` and the studio family.
    ws::MergeActionRequest req;
    req.promote = promote;
    req.into = into;
    req.from = a["from"].asString();
    req.candidate = a["candidate_revision"].asString();
    req.candidateHash = a["candidate_hash"].asString();
    req.apply = apply;
    req.baseToken = base;  // the service refuses the commit as stale when the target moved since the client read it
    req.label = promote ? std::string("promote candidate (MCP, launch grant)") : "Merge from " + a["from"].asString() + " (MCP, launch grant)";
    ws::MergeActionOutcome act = ws::runMergeAction(svc, req);
    if (act.error) {
        if (!act.report || act.committed) return fail(*act.error);  // staging failed, or the stored version was not readable
        return refusedWith(*act.error, std::move(*act.report));    // conflicts, stale, locked
    }
    if (act.committed && ctx.songWritten) ctx.songWritten(act.committed->revision.str());  // MG-4036: this server's own write
    return ok(std::move(*act.report));
}

ToolOutcome mergeTool(const Json& a, ToolContext& ctx) { return mergeOrPromote(a, ctx, false); }
ToolOutcome promoteTool(const Json& a, ToolContext& ctx) { return mergeOrPromote(a, ctx, true); }

}  // namespace

void registerSongWorkspaceTools(ToolRegistry& r, ProposeInput proposeInput) {
    Json branch = parse(kBranchSchema);
    addTool(r, "song.info", "Song workspace information",
            "Identity, title and branches of the song workspace bound to this server, and whether it is read-only. "
            "Read only; the workspace is reached through the shared workspace command contract as the assistant.",
            objectSchema({}, {}),
            parse(R"J({"type":"object","required":["workspace","branches","read_only"],"properties":{
              "workspace":{"type":"object"},"branches":{"type":"object"},"read_only":{"type":"boolean"},
              "saving_stopped":{"type":"object","required":["code","message"],"properties":{"code":{"type":"string"},"message":{"type":"string"}}}}})J"),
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
            "Newest-first versions of a branch with author, reason, scope, times, revision token and the build that made each "
            "version. Read only.",
            objectSchema({{"branch", branch}, {"limit", intSchema(1, 200, "number of versions (default 20)")}}, {}),
            parse(R"J({"type":"object","required":["history"],"properties":{"history":{"type":"object"}}})J"),
            {"score.read"}, SideEffect::ReadOnly, history);
    const bool byCandidate = proposeInput == ProposeInput::ScoreOrCandidate;
    Json proposeIn = objectSchema({{"base_revision", parse(kRevisionTokenSchema)},
                                   {"score", stringSchema(2, kMaxScoreText, "the complete changed score as canonical JSON text (from song.read with include_score)")},
                                   {"reason", stringSchema(1, 500, "one line describing the change")}},
                                  {"base_revision", "score"});
    if (byCandidate) {  // MG-3953
        Json candidateId = parse(kCandidateIdSchema);
        candidateId["description"] = Json("a candidate of this session, made from the project with root_id song");
        Json madeFrom = parse(kRevisionTokenSchema);  // MG-4772
        madeFrom["description"] = Json("with score: the revision token that came with the score you changed. If the song has changed since, the "
                                       "proposal is refused and the newer notes that it lacks are named");
        proposeIn = objectSchema({{"base_revision", parse(kRevisionTokenSchema)},
                                  {"score", stringSchema(2, kMaxScoreText, "the complete changed score as canonical JSON text (from song.read with include_score); "
                                                                           "leave it out when you give a candidate")},
                                  {"session_id", parse(kSessionIdSchema)},
                                  {"candidate_id", candidateId},
                                  {"made_from", madeFrom},
                                  {"reason", stringSchema(1, 500, "one line describing the change")}},
                                 {"base_revision"});
    }
    addTool(r, "song.propose", "Propose a change as a candidate",
            byCandidate ? "Stores a changed song as a candidate version on a new draft branch, prepared against the revision token from song.read. Give "
                          "the change in one way: score (the complete changed score), or session_id with candidate_id (a candidate made in that "
                          "session from the project with root_id song). It never changes the main branch: the person reviews and approves "
                          "candidates in the studio. Refused when the song changed since the token or since the session opened it, when locked "
                          "material would change, or when the workspace is read-only. Requires the candidate.write grant."
                        : "Stores a complete changed score as a candidate version on a new draft branch, prepared against the revision "
                          "token from song.read. It never changes the main branch: the person reviews and approves candidates in the "
                          "studio. Refused when the song changed since the token, when locked material would change, or when the "
                          "workspace is read-only. Requires the candidate.write grant.",
            std::move(proposeIn),
            parse(R"J({"type":"object","required":["candidate_revision","candidate_hash","candidate_branch","base_revision","note"],"properties":{
              "candidate_revision":{"type":"string"},"candidate_hash":{"type":"string"},"candidate_branch":{"type":"string"},"origin_branch":{"type":"string"},
              "base_revision":{"type":"string"},"note":{"type":"string"}}})J"),
            {"candidate.write"}, SideEffect::CandidateWrite, byCandidate ? proposeScoreOrCandidate : propose);
    addTool(r, "song.export", "Export an approved candidate",
            "Returns a candidate the person approved in the studio as canonical MGL text (when its plan is attached) and a "
            "Standard MIDI File (base64, at most 180000 bytes) with SHA-256 of each, in the result. Refused with nothing "
            "returned (mcp.song.not_approved) until the person's approval version with the candidate's content exists. Takes no "
            "path and writes nothing: no file, no version.",
            objectSchema({{"candidate_revision", parse(R"J({"type":"string","minLength":40,"maxLength":40,"pattern":"^rev_[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$","description":"candidate revision from mgl.compile_candidate or song.propose"})J")},
                          {"candidate_hash", parse(R"J({"type":"string","minLength":64,"maxLength":64,"pattern":"^[0-9a-f]{64}$","description":"candidate content hash from mgl.compile_candidate or song.propose"})J")}},
                         {"candidate_revision", "candidate_hash"}),
            [] {
                Json out = parse(R"J({"type":"object","required":["candidate_revision","approved_revision","mgl","mgl_sha256","midi_base64","midi_bytes","midi_sha256","export_report","written_to_disk"],"properties":{
              "candidate_revision":{"type":"string"},"approved_revision":{"type":"string"},"mgl":{"type":"string"},"mgl_sha256":{"type":"string"},
              "midi_base64":{"type":"string"},"midi_bytes":{"type":"integer","minimum":0,"maximum":180000},"midi_sha256":{"type":"string"},
              "written_to_disk":{"type":"boolean","enum":[false]}}})J");
                out["properties"]["export_report"] = parse(kExportReportSchema);  // MG-830
                return out;
            }(),
            {"score.read"}, SideEffect::ReadOnly, exportSong);
    addTool(r, "song.compose_draft", "Compose a full song as a draft proposal",
            "Composes a full song offline with the built-in engines in durable stages (plan, foundation, rhythm, orchestration) "
            "and runs the critique/revision rounds (0..3, default 1), storing every stage and every kept round as a candidate on "
            "its own draft branch. No provider is contacted and nothing is spent. Without song fields it composes the reference "
            "study (five minutes, seven tracks). It never changes the main branch: the person listens to the proposal branch "
            "and approves it in the studio. Requires the candidate.write grant.",
            objectSchema({{"preset", stringSchema(1, 64, "genre preset id (default: the reference study's progressive_trance)", "^[a-z0-9_]{1,64}$")},
                          {"seed", intSchema(0, 2147483647, "seed of the deterministic engines")},
                          {"tempo", numberSchema(20, 400, "tempo in BPM (default: the preset's)")},
                          {"key", stringSchema(1, 24, "key as NOTE[:scale], e.g. D:minor", "^[A-Ga-g][#b]?(:[a-z_]{1,20})?$")},
                          {"form", stringSchema(1, 400, "form template id or label:bars,... (default: the preset's form)", "^[A-Za-z0-9_:,]{1,400}$")},
                          {"title", stringSchema(1, 128, "song title")},
                          {"drums_follow_parts",
                           parse(R"J({"type":"boolean","description":"true: kicks land with the bass and each closing fill fits the other parts, as generate --drums-follow-parts (default false)"})J")},
                          {"critique_rounds", intSchema(0, 3, "critique/revision rounds (default 1)")},
                          {"time_limit_seconds", intSchema(1, 604800, "start no further part after this time; what is written stays in the drafts (default: no limit)")}},
                         {}),
            withEngineSwaps(parse(R"J({"type":"object","required":["title","proposal_branch","proposal_hash","composed_branch","critique_stop","stages","tracks","bars","notes","provider_calls","note"],"properties":{
              "title":{"type":"string"},"proposal_branch":{"type":"string"},"proposal_hash":{"type":"string"},"composed_branch":{"type":"string"},
              "critique_stop":{"type":"string"},"stages":{"type":"integer"},"tracks":{"type":"integer"},"bars":{"type":"integer"},"notes":{"type":"integer"},
              "provider_calls":{"type":"integer","enum":[0]},"note":{"type":"string"},
              "outcome":{"type":"string","enum":["complete","incomplete","paused","stopped"]},"complete":{"type":"boolean"},
              "missing_parts":{"type":"array","items":{"type":"object"}},"left_empty":{"type":"array","items":{"type":"object"}},
              "sections":{"type":"array","items":{"type":"object"}},
              "windows":{"type":"array","items":{"type":"object"}},"cancelled":{"type":"boolean"},"cancel_stop":{"type":"object"},"time_stop":{"type":"boolean"}}})J")),
            {"candidate.write"}, SideEffect::CandidateWrite, composeDraft);
}

void registerSongMergeTools(ToolRegistry& r) {
    Json into = parse(R"J({"type":"string","minLength":1,"maxLength":128,"pattern":"^[A-Za-z0-9_./-]+$","description":"target branch; must be the branch the person named with --grant-merge"})J");
    Json token = parse(kRevisionTokenSchema);
    Json apply = parse(R"J({"type":"boolean","description":"commit the merge (default false: preview only, nothing written)"})J");
    Json out = parse(R"J({"type":"object","required":["operation","applied","target","incoming_revision","ancestor_revision","taken","conflicts","renumbered"],"properties":{
      "operation":{"type":"string","enum":["merge","promote"]},"applied":{"type":"boolean"},"target":{"type":"object"},
      "incoming_revision":{"type":"string"},"ancestor_revision":{"type":"string"},"taken":{"type":"array","items":{"type":"string"}},
      "conflicts":{"type":"array","items":{"type":"object"}},"renumbered":{"type":"array","items":{"type":"object"}},"stale_parts":{"type":"array","items":{"type":"object","required":["track","track_name","from","kinds","bars"],"properties":{"track":{"type":"integer"},"track_name":{"type":"string"},"from":{"type":"string","enum":["song","draft"]},"kinds":{"type":"array","items":{"type":"string"}},"bars":{"type":"array","items":{"type":"integer"}}}}},"left_out":{"type":"array","items":{"type":"object","required":["part","reason"],"properties":{"part":{"type":"string"},"reason":{"type":"string"}}}},"candidate":{"type":"object"},"result":{"type":"object"}}})J");
    // MG-4929: a merge names the newer notes that it takes out, only when there are any.
    out["properties"]["newer_notes"] = parse(R"J({"type":"object","required":["since_version","since_revision","parts"],"properties":{"since_version":{"type":"integer"},"since_revision":{"type":"string"},"parts":{"type":"array","items":{"type":"object"}}}})J");
    out["properties"]["unread_versions"] = parse(R"J({"type":"array","items":{"type":"integer"}})J");  // MG-4930
    out["properties"]["changed_since_draft"] = parse(R"J({"type":"string"})J");
    Json promoteOut = out;  // MG-4737: only a promotion also says what else changed in the song since the draft, and only when something did
    promoteOut["properties"]["interference"] = parse(R"J({"type":"array","items":{"type":"object"}})J");
    promoteOut["properties"]["moved_sections"] = parse(R"J({"type":"array","items":{"type":"string"}})J");  // MG-4967
    promoteOut["properties"]["plan_changes"] = parse(R"J({"type":"array","items":{"type":"string"}})J");
    addTool(r, "song.merge", "Merge a branch into the granted branch",
            "Stages the studio's three-way merge of `from` (branch, revision id or named version) into `into` and reports the "
            "items taken, the conflicts (locked material and plan changes are conflicts) and the target token. With apply it "
            "changes the granted branch at once, against base_revision (the target token you read). The person is not asked again "
            "and is named as the author. Show the preview to the person first. A moved target is refused "
            "(ws.service.stale), conflicts are refused (ws.merge.conflicts), and nothing is written on a refusal. Available "
            "only when the person started the server with --grant-merge naming `into` (project.mutate).",
            objectSchema({{"from", stringSchema(1, 160, "source: branch name, revision id or named version")},
                          {"into", into},
                          {"base_revision", token},
                          {"apply", apply}},
                         {"from", "into"}),
            out, {"project.mutate"}, SideEffect::ProjectMutation, mergeTool);
    addTool(r, "song.promote", "Promote an assistant candidate into the granted branch",
            "Verifies that candidate_revision is an assistant's version with content candidate_hash, stages it against `into` "
            "like the studio's Promote candidate and reports the changes and conflicts. With apply it changes the granted "
            "branch at once, against base_revision (the target token you read). The person is not asked again and is named as "
            "the author. Show the preview to the person first. Stale targets, conflicts, a wrong hash "
            "(ws.promote.hash) or a non-assistant version (ws.promote.candidate) are refused with nothing written. Available "
            "only when the person started the server with --grant-merge naming `into` (project.mutate).",
            objectSchema({{"candidate_revision", parse(R"J({"type":"string","minLength":40,"maxLength":40,"pattern":"^rev_[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$","description":"candidate revision"})J")},
                          {"candidate_hash", parse(R"J({"type":"string","minLength":64,"maxLength":64,"pattern":"^[0-9a-f]{64}$","description":"candidate content hash"})J")},
                          {"into", into},
                          {"base_revision", token},
                          {"apply", apply}},
                         {"candidate_revision", "candidate_hash", "into"}),
            promoteOut, {"project.mutate"}, SideEffect::ProjectMutation, promoteTool);
}

std::set<std::string, std::less<>> songHostUnlistedTools(bool proposeGranted) {
    if (proposeGranted) return {};
    return {"song.compose_draft", "song.propose"};
}

std::string songHostPermissionHint() {
    return "Start midigenesis_ws_mcp with --grant-propose to allow proposals (candidate.write).";
}

}  // namespace mg::mcp
