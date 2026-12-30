// MG-194 transactional edit tools (see music_tools.h and specs/194-mg-194-transactional-edit-tools/contracts/edit-tools.md).
// Every change goes through mgl::applyTransaction (all-or-nothing on a copy, locks and base revision enforced); edit.apply stores
// at most one candidate through WorkspaceSessions::createCandidate; edit.undo removes only the newest candidate of a chain. The
// opened project and its file are never changed.
#include <algorithm>
#include <cstdint>
#include <string>

#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/lock_check.h"
#include "tool_support.h"

namespace mg::mcp {

namespace {

using namespace support;

constexpr std::size_t kMaxIds = 256;
constexpr std::size_t kMaxPlanPaths = 100;
constexpr const char* kApproval =
    "The candidate is temporary: it lives only in this session, is gone when the session closes, and the MidiGenesis studio cannot "
    "see it. To keep the music, call export.midi before the session closes; that needs the permission export.render, which the "
    "person gives when starting the server; or work in a song workspace with the server midigenesis_ws_mcp. The project and its "
    "file are unchanged.";

Json patchSchema() {
    return stringSchema(2, 262144, transactionOpsDoc());  // MG-626: operations and fields documented
}

Json idsJson(const std::vector<StableId>& ids, bool& truncated) {
    JsonArray a;
    for (std::size_t i = 0; i < ids.size() && i < kMaxIds; ++i) a.emplace_back(static_cast<std::int64_t>(ids[i]));
    truncated = truncated || ids.size() > kMaxIds;
    return Json(std::move(a));
}

Json stringsJson(const std::vector<std::string>& v, std::size_t max, bool& truncated) {
    JsonArray a;
    for (std::size_t i = 0; i < v.size() && i < max; ++i) a.emplace_back(clip(v[i], 256));
    truncated = truncated || v.size() > max;
    return Json(std::move(a));
}

std::int64_t count(std::size_t n) { return static_cast<std::int64_t>(n); }

Json summaryJson(const mgl::ScoreDiff& d) {
    bool truncated = d.planPathsTruncated;
    Json s = Json::object();
    s["notes_added"] = Json(count(d.notesAdded.size()));
    s["notes_removed"] = Json(count(d.notesRemoved.size()));
    s["notes_modified"] = Json(count(d.notesModified.size()));
    Json ids = Json::object();
    ids["added"] = idsJson(d.notesAdded, truncated);
    ids["removed"] = idsJson(d.notesRemoved, truncated);
    ids["modified"] = idsJson(d.notesModified, truncated);
    s["note_ids"] = std::move(ids);
    s["chords_before"] = Json(count(d.chordsBefore));
    s["chords_after"] = Json(count(d.chordsAfter));
    s["chords_changed"] = Json(count(d.chordsChanged.size()));
    s["tracks_changed"] = stringsJson(d.tracksChanged, 1000, truncated);
    s["sections_changed"] = stringsJson(d.sectionsChanged, 1000, truncated);
    s["plan_paths"] = stringsJson(d.planPaths, kMaxPlanPaths, truncated);
    s["truncated"] = Json(truncated);
    return s;
}

Json summarySchema() {
    return parse(R"({"type":"object","required":["notes_added","notes_removed","notes_modified","note_ids","chords_before","chords_after",
        "chords_changed","tracks_changed","sections_changed","plan_paths","truncated"],"properties":{
        "notes_added":{"type":"integer","minimum":0},"notes_removed":{"type":"integer","minimum":0},"notes_modified":{"type":"integer","minimum":0},
        "note_ids":{"type":"object","required":["added","removed","modified"],"properties":{
          "added":{"type":"array","maxItems":256,"items":{"type":"integer"}},"removed":{"type":"array","maxItems":256,"items":{"type":"integer"}},
          "modified":{"type":"array","maxItems":256,"items":{"type":"integer"}}}},
        "chords_before":{"type":"integer","minimum":0},"chords_after":{"type":"integer","minimum":0},"chords_changed":{"type":"integer","minimum":0},
        "tracks_changed":{"type":"array","items":{"type":"string"}},"sections_changed":{"type":"array","items":{"type":"string"}},
        "plan_paths":{"type":"array","maxItems":100,"items":{"type":"string"},"description":"changed plan locations as JSON pointers"},
        "truncated":{"type":"boolean","description":"true when an id or location list was cut"}}})");
}

struct Refusal {
    std::string code, message, op;
};

// First error of a refused transaction, with the engine code mapped to the edit refusal codes.
Refusal refusalOf(const std::vector<mgl::Diagnostic>& ds) {
    Refusal r{"mcp.edit.refused", "transaction refused", ""};
    for (const auto& d : ds) {
        if (d.severity != mgl::Severity::Error) continue;
        r.code = d.code == "mgl.tx.stale_revision" ? "mcp.edit.stale_revision" : "mcp.edit.refused";
        r.message = clip(transactionRefusal(ds));
        r.op = clip(d.path, 64);
        break;
    }
    return r;
}

Result<mgl::Transaction> patchFrom(const Json& args) {
    auto tx = mgl::loadTransactionJson(args["patch"].asString());
    if (tx.ok()) return std::move(*tx.transaction);
    std::string msg = "invalid patch";
    for (const auto& d : tx.diagnostics)
        if (d.severity == mgl::Severity::Error) {
            msg = d.code + ": " + d.message + (d.path.empty() ? "" : " at " + d.path);
            break;
        }
    return Error{"mcp.edit.bad_patch", clip(msg)};
}

// Resolves the target; a candidate of another project is reported as mcp.edit.project_mismatch.
Result<Target> editTarget(const Json& args, ToolContext& ctx) {
    auto t = resolveTarget(args, ctx);
    if (!t.ok() && t.error().code == "mcp.inspect.candidate_mismatch")
        return Error{"mcp.edit.project_mismatch", "the candidate belongs to another project"};
    return t;
}

ToolOutcome preview(const Json& args, ToolContext& ctx) {
    auto t = editTarget(args, ctx);
    if (!t.ok()) return fail(t.error());
    auto tx = patchFrom(args);
    if (!tx.ok()) return fail(tx.error());
    mgl::Project copy = *t.value().project;  // dry run on a copy: the session is never changed
    auto receipt = mgl::applyTransaction(copy, tx.value());
    // MG-3558: the preview refuses what edit.apply refuses.
    Refusal locked;
    if (receipt.ok)
        if (const auto st = orch::checkLocksBeforeSaving(t.value().project->score, copy.score); !st.ok()) {
            receipt.ok = false;
            locked = Refusal{"mcp.edit.refused", clip(st.error().code + ": " + lockRefusal(st.error().message)), ""};
        }
    Json r = Json::object();
    r["ok"] = Json(receipt.ok);
    r["base_revision"] = Json(t.value().revision);
    r["revision"] = Json(receipt.ok ? receipt.afterRevision : std::string());
    if (!receipt.ok) {
        const Refusal rf = locked.code.empty() ? refusalOf(receipt.diagnostics) : locked;
        Json j = Json::object();
        j["code"] = Json(rf.code);
        j["message"] = Json(rf.message);
        j["op"] = Json(rf.op);
        r["refusal"] = std::move(j);
    }
    r["summary"] = summaryJson(receipt.ok ? receipt.diff : mgl::ScoreDiff{});
    if (receipt.ok) addHeard(r, receipt.diagnostics);
    if (receipt.ok) noteEngineSwaps(r, receipt.engineSwaps);
    if (receipt.ok) noteDroppedNotes(r, receipt.droppedOverlaps);
    return ok(std::move(r));
}

ToolOutcome apply(const Json& args, ToolContext& ctx) {
    auto t = editTarget(args, ctx);
    if (!t.ok()) return fail(t.error());
    auto tx = patchFrom(args);
    if (!tx.ok()) return fail(tx.error());
    const std::string sid = args["session_id"].asString(), pid = args["project_id"].asString();
    const std::string from = args["candidate_id"].asString("");
    auto c = ctx.workspace->createCandidate(sid, pid, tx.value(), from);
    if (!c.ok()) {
        const Error& e = c.error();
        if (e.code == "mcp.workspace.transaction_refused") {
            const bool stale = e.message.rfind("mgl.tx.stale_revision", 0) == 0;
            return fail(stale ? "mcp.edit.stale_revision" : "mcp.edit.refused", clip(e.message));
        }
        return fail(e);
    }
    const Candidate& cand = *c.value();
    Json r = Json::object();
    r["candidate_id"] = Json(cand.id);
    r["parent_candidate_id"] = Json(cand.parentCandidateId);
    r["base_revision"] = Json(cand.baseRevision);
    r["revision"] = Json(cand.revision);
    r["summary"] = summaryJson(cand.diff);
    addHeard(r, cand.notes);
    noteEngineSwaps(r, cand.engineSwaps);
    noteDroppedNotes(r, cand.droppedNotes);
    r["project_changed"] = Json(false);
    r["approval"] = Json(kApproval);
    return ok(std::move(r));
}

ToolOutcome undo(const Json& args, ToolContext& ctx) {
    if (!ctx.workspace) return fail("mcp.workspace.unavailable", "workspace sessions are not available in this server");
    auto u = ctx.workspace->undoCandidate(args["session_id"].asString(), args["candidate_id"].asString(), args["expected_revision"].asString());
    if (!u.ok()) return fail(u.error());
    Json r = Json::object();
    r["undone_candidate_id"] = Json(args["candidate_id"].asString());
    Json restored = Json::object();
    restored["candidate_id"] = Json(u.value().parentCandidateId);
    restored["revision"] = Json(u.value().restoredRevision);
    r["restored"] = std::move(restored);
    r["project_changed"] = Json(false);
    return ok(std::move(r));
}

// The opened project or one of its candidates (never another project's).
Result<std::pair<const mgl::Project*, std::string>> state(Session& s, const std::string& pid, const std::string& cid) {
    if (cid.empty()) {
        const auto& op = s.open.at(pid);
        return std::make_pair(&op.project, op.revision);
    }
    auto c = s.candidates.find(cid);
    if (c == s.candidates.end()) return Error{"mcp.workspace.unknown_candidate", "unknown candidate id in this session"};
    if (c->second.projectId != pid) return Error{"mcp.edit.project_mismatch", "the candidate belongs to another project"};
    return std::make_pair(static_cast<const mgl::Project*>(&c->second.project), c->second.revision);
}

ToolOutcome compare(const Json& args, ToolContext& ctx) {
    auto t = resolveTarget(args, ctx);  // session and opened project
    if (!t.ok()) return fail(t.error());
    Session& s = *ctx.workspace->session(args["session_id"].asString());
    const std::string pid = args["project_id"].asString();
    auto a = state(s, pid, args["from_candidate_id"].asString(""));
    if (!a.ok()) return fail(a.error());
    auto b = state(s, pid, args["to_candidate_id"].asString(""));
    if (!b.ok()) return fail(b.error());
    const auto d = mgl::diffProjects(*a.value().first, *b.value().first);
    Json r = Json::object();
    r["from_revision"] = Json(a.value().second);
    r["to_revision"] = Json(b.value().second);
    r["identical"] = Json(a.value().second == b.value().second && d.empty());
    r["summary"] = summaryJson(d);
    return ok(std::move(r));
}

}  // namespace

void registerEditTools(ToolRegistry& r) {
    const Json sid = parse(kSessionIdSchema), pid = parse(kProjectIdSchema), cid = parse(kCandidateIdSchema), rev = parse(kRevisionSchema);
    const Json revOut = parse(R"({"type":"string","maxLength":67})");

    Json previewOut = parse(R"({"type":"object","required":["ok","base_revision","revision","summary"],"properties":{
        "ok":{"type":"boolean"},"refusal":{"type":"object","required":["code","message","op"],"properties":{
          "code":{"type":"string","enum":["mcp.edit.stale_revision","mcp.edit.refused"]},"message":{"type":"string"},
          "op":{"type":"string","description":"failing operation, e.g. /ops/1"}}}}})");
    previewOut["properties"]["base_revision"] = revOut;
    previewOut["properties"]["revision"] = revOut;
    previewOut["properties"]["summary"] = summarySchema();
    previewOut["properties"]["heard"] = heardSchema();
    addTool(r, "edit.preview", "Preview a patch",
            "Dry run of an MGL patch against an opened project or one of its candidates: returns whether it would be accepted, "
            "the revision it would produce and the change summary, or the refusal (stale base revision, locked material, invalid "
            "operation). Nothing is stored and nothing changes.",
            objectSchema({{"session_id", sid}, {"project_id", pid}, {"candidate_id", cid}, {"patch", patchSchema()}}, {"session_id", "project_id", "patch"}),
            withDroppedNotes(withEngineSwaps(std::move(previewOut))), {"score.read"}, SideEffect::ReadOnly, preview);

    Json applyOut = parse(R"({"type":"object","required":["candidate_id","parent_candidate_id","base_revision","revision","summary","project_changed","approval"],
        "properties":{"candidate_id":{"type":"string","pattern":"^c_[0-9a-f]{32}$"},"parent_candidate_id":{"type":"string","maxLength":34,
        "description":"candidate the patch was applied to; empty when applied to the opened project"},
        "project_changed":{"type":"boolean","enum":[false]},"approval":{"type":"string"}}})");
    applyOut["properties"]["base_revision"] = revOut;
    applyOut["properties"]["revision"] = revOut;
    applyOut["properties"]["summary"] = summarySchema();
    applyOut["properties"]["heard"] = heardSchema();
    addTool(r, "edit.apply", "Apply a patch as a new candidate",
            "Applies an MGL patch all-or-nothing to a copy of an opened project or of one of its candidates and stores the result "
            "as exactly one new temporary candidate. If any operation fails, material is locked, the base revision is stale or "
            "candidate storage is full, nothing is stored. The project and its file are never changed. The candidate is gone when "
            "the session closes, and the studio cannot see it; the field approval of the answer says how the music can be kept.",
            objectSchema({{"session_id", sid}, {"project_id", pid}, {"candidate_id", cid}, {"patch", patchSchema()}}, {"session_id", "project_id", "patch"}),
            withPlanNotice(withDroppedNotes(withEngineSwaps(std::move(applyOut)))), {"candidate.write", "score.read"}, SideEffect::CandidateWrite, apply);

    Json undoOut = parse(R"({"type":"object","required":["undone_candidate_id","restored","project_changed"],"properties":{
        "undone_candidate_id":{"type":"string"},"restored":{"type":"object","required":["candidate_id","revision"],"properties":{
          "candidate_id":{"type":"string","maxLength":34,"description":"parent candidate, empty for the opened project"},
          "revision":{"type":"string","maxLength":67}}},"project_changed":{"type":"boolean","enum":[false]}}})");
    Json expected = rev;
    expected["description"] = Json("revision the candidate is expected to have; a different revision is refused as stale");
    Json undoCid = cid;
    undoCid["description"] = Json("candidate to undo; it must not have derived candidates");
    addTool(r, "edit.undo", "Undo the newest candidate step",
            "Removes a candidate whose revision equals expected_revision and returns the state it was derived from (its parent "
            "candidate or the opened project) with that state's revision. A stale expected revision, or a candidate that other "
            "candidates were derived from, is refused and nothing is removed.",
            objectSchema({{"session_id", sid}, {"candidate_id", undoCid}, {"expected_revision", expected}}, {"session_id", "candidate_id", "expected_revision"}),
            std::move(undoOut), {"candidate.write"}, SideEffect::CandidateWrite, undo);

    Json compareOut = parse(R"({"type":"object","required":["from_revision","to_revision","identical","summary"],"properties":{"identical":{"type":"boolean"}}})");
    compareOut["properties"]["from_revision"] = revOut;
    compareOut["properties"]["to_revision"] = revOut;
    compareOut["properties"]["summary"] = summarySchema();
    Json fromC = cid, toC = cid;
    fromC["description"] = Json("state compared from; absent = the opened project");
    toC["description"] = Json("state compared to; absent = the opened project");
    addTool(r, "edit.compare", "Compare two revisions",
            "Semantic difference between two states of one opened project (the project or its candidates): both revisions, notes "
            "added, removed and modified (ids, at most 256 per list), chords, parts and sections changed and changed plan "
            "locations (at most 100).",
            objectSchema({{"session_id", sid}, {"project_id", pid}, {"from_candidate_id", fromC}, {"to_candidate_id", toC}}, {"session_id", "project_id"}),
            std::move(compareOut), {"score.read"}, SideEffect::ReadOnly, compare);
}

}  // namespace mg::mcp
