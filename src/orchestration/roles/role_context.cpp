// Role context (MG-361). See include/midigenesis/orchestration/role_context.h and
// specs/361-mg-361-role-context/contracts/role-context.md.
#include "midigenesis/orchestration/role_context.h"

#include <algorithm>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/sent_names.h"
#include "midigenesis/mgl/song_flags.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/context_compression.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_tools.h"

namespace mg::orch {

namespace {
Error fail(const char* code, std::string message) { return Error{code, std::move(message)}; }

Json regionJson(const TaskRegion& r) {
    Json j = Json::object();
    if (r.song) {
        j["song"] = Json(true);
    } else {
        j["label"] = Json(ai::nameForProvider(r.label, ai::PrivacyPolicy{}));
        j["from"] = Json(r.fromBar);
        j["to"] = Json(r.toBar);
    }
    return j;
}
}  // namespace

Result<TaskContext> buildTaskContext(const ws::Snapshot& base, const SessionTaskView& task, const TaskContextOptions& options) {
    if (options.maxBytes < kMinContextBytes || options.maxBytes > kMaxContextBytes || options.maxNotes < 1 || options.maxNotes > kMaxRetrievedNotes)
        return fail("orch.ctx.bad_options", "maxBytes must be 1024..65536 and maxNotes 1..1024");
    if (base.revision.id != task.assignment.baseRevision)
        return fail("orch.ctx.base", "the snapshot is " + base.revision.id.str() + ", the task is based on " + task.assignment.baseRevision.str());

    // MG-3551: what is sent is written from a copy whose names are plain; the song and its content id stay.
    const Composition& song = base.envelope.score;
    const bool plain = ai::hasPlainNames(song);
    const Composition score = plain ? song : ai::songForProvider(song);
    const ai::SentTrackNames names(song);
    mgl::Project project{base.envelope.plan.value_or(mgl::Document{}), score};
    Snapshot snap = buildSnapshot(std::move(project), base.envelope.constraints, base.revision.sequence, 0);
    if (!plain) snap.contentRevision = mgl::revisionOf(mgl::Project{base.envelope.plan.value_or(mgl::Document{}), song});

    // Scope: bars and tracks.
    const TaskScope& scope = task.assignment.scope;
    const int totalBars = std::max(1, score.totalBars());
    const int fromBar = scope.region.song ? 1 : scope.region.fromBar;
    const int toBar = scope.region.song ? totalBars : scope.region.toBar;
    std::vector<std::string> tracks;
    if (scope.tracks.empty()) {
        for (const auto& t : score.tracks) tracks.push_back(t.name);
    } else {
        for (const auto& name : scope.tracks) {
            const auto sent = names.sentFor(name);
            if (sent.empty()) return fail("orch.ctx.scope", "scope track '" + name + "' does not exist in the base revision");
            tracks.insert(tracks.end(), sent.begin(), sent.end());
        }
    }

    // Exact notes of the scope (MG-220 retrieval), bounded.
    Json notes = Json::array();
    bool truncated = false;
    std::size_t remaining = options.maxNotes;
    for (const auto& name : tracks) {
        if (remaining == 0) {
            truncated = true;
            break;
        }
        NoteQuery q;
        q.track = name;
        q.fromBar = fromBar;
        q.toBar = toBar;
        q.maxNotes = remaining;
        const NoteRetrieval r = retrieveNotes(snap, q);
        if (!r.error.empty()) return fail("orch.ctx.scope", "note retrieval failed for track '" + name + "': " + r.error);
        truncated = truncated || r.truncated;
        for (const auto& n : r.notes) {
            Json o = Json::object();
            o["id"] = Json(static_cast<std::int64_t>(n.id));
            o["track"] = Json(n.track);
            o["bar"] = Json(n.bar);
            o["start"] = Json(static_cast<std::int64_t>(n.start));
            o["duration"] = Json(static_cast<std::int64_t>(n.duration));
            o["pitch"] = Json(n.pitch);
            o["velocity"] = Json(n.velocity);
            o["locked"] = Json(n.locked);
            notes.push(o);
        }
        remaining -= std::min(remaining, r.notes.size());
    }

    Json j = Json::object();
    j["schema"] = Json(kRoleContextSchema);
    Json t = Json::object();
    t["key"] = Json(task.key);
    t["kind"] = Json(taskKindName(task.kind));
    t["role"] = Json(task.assignment.role);
    t["queue"] = Json(task.queue);
    j["task"] = t;
    Json b = Json::object();
    b["revision"] = Json(base.revision.id.str());
    b["token"] = Json(base.token.str());
    b["content"] = Json(snap.contentRevision);
    j["base"] = b;
    Json sc = Json::object();
    sc["region"] = regionJson(scope.region);
    Json tr = Json::array();
    if (!scope.tracks.empty())
        for (const auto& name : tracks) tr.push(Json(name));
    sc["tracks"] = tr;
    sc["from_bar"] = Json(fromBar);
    sc["to_bar"] = Json(toBar);
    j["scope"] = sc;
    Json nn = Json::object();
    nn["notes"] = notes;
    nn["truncated"] = Json(truncated);
    j["notes"] = nn;
    Json motifs = Json::array();
    for (std::size_t i = 0; i < score.motifs.size() && i < kMaxContextMotifs; ++i) {
        const auto& m = score.motifs[i];
        Json o = Json::object();
        o["id"] = Json(m.id);
        Json d = Json::array(), du = Json::array();
        for (int x : m.degrees) d.push(Json(x));
        for (Tick x : m.durations) du.push(Json(static_cast<std::int64_t>(x)));
        o["degrees"] = d;
        o["durations"] = du;
        motifs.push(o);
    }
    j["score_motifs"] = motifs;
    Json cons = Json::array();
    for (const auto& c : task.assignment.constraints) cons.push(constraintToJson(c));
    j["task_constraints"] = cons;
    const std::vector<std::string> tools = roleToolNames(task.assignment.role);
    Json tl = Json::array();
    for (const auto& name : tools) tl.push(Json(name));
    j["tools"] = tl;
    j["toolSetVersion"] = Json(kRoleToolSetVersion);

    // The role's compressed song summary gets what remains of the budget (MG-220 keeps every lock and reference and
    // refuses rather than truncates).
    std::size_t used = j.dump().size() + 16;  // + ,"summary":
    // MG-1982: every AI role is told when the song is empty, holds a silent section or repeats one pitch class. Three flags
    // are named; they are left out only when the budget has no room for them beside the song summary.
    // A song in which nothing was made yet has no flags.
    const bool begun = !score.tracks.empty() || !score.sections.empty();
    auto flags = begun ? mgl::songFlags(score) : std::vector<mgl::SongFlag>{};
    if (!flags.empty()) {
        const std::size_t total = flags.size();
        if (total > 3) flags.resize(3);
        std::string text = mgl::songFlagsText(flags);
        if (total > 3) text += "; " + std::to_string(total - 3) + " more";
        if (used + 2 * text.size() + kMinContextBytes <= options.maxBytes) {
            j["song_flags"] = Json(text);
            used = j.dump().size() + 16;
        }
    }
    if (used + kMinContextBytes > options.maxBytes)
        return fail("orch.ctx.budget_too_small", "the scope alone uses " + std::to_string(used) + " of " + std::to_string(options.maxBytes) +
                                                     " bytes; raise the budget or narrow the scope");
    ContextOptions co;
    co.role = task.assignment.role;
    co.maxBytes = options.maxBytes - used;
    if (!scope.region.song && toBar - fromBar + 1 <= 64) {
        co.focusFromBar = fromBar;
        co.focusToBar = toBar;
    }
    ContextSummary summary = compressContext(snap, co);
    if (!summary.ok()) return fail(summary.error == "orch.ctx.bad_options" ? "orch.ctx.bad_options" : "orch.ctx.budget_too_small",
                                   "song summary: " + summary.error);
    j["summary"] = summary.context;

    TaskContext out;
    out.text = j.dump();
    if (out.text.size() > options.maxBytes) return fail("orch.ctx.budget_too_small", "the context exceeds its byte budget");
    // Minimization (MG-179 / MG-488 rule): no path-like or secret-like text in what would be sent.
    ai::StructuredRequest probe;
    probe.turns = {{"user", out.text, {}, {}}};
    ProviderBudget budget;
    budget.maxPromptBytes = options.maxBytes + 1;
    if (auto v = promptMinimizationViolation(probe, budget)) return fail("orch.ctx.minimization", *v);
    out.context = std::move(j);
    out.bytes = out.text.size();
    out.estimatedTokens = out.bytes / kBytesPerTokenEstimate;
    out.hash = sha256Hex(out.text);
    out.baseRevision = base.revision.id;
    out.baseToken = base.token.str();
    out.toolSetVersion = kRoleToolSetVersion;
    out.tools = tools;
    return out;
}

Result<TaskContext> buildTaskContextFor(ws::WorkspaceService& workspace, const SessionTaskView& task, const TaskContextOptions& options) {
    auto snap = workspace.snapshotAt(task.assignment.baseRevision.str());
    if (!snap.ok()) return snap.error();
    return buildTaskContext(snap.value(), task, options);
}

Status recordTaskContext(ws::WorkspaceStore& store, ws::IdGenerator& ids, const ws::TaskId& task, const TaskContext& context, ws::UtcTime at) {
    Json p = Json::object();
    p["hash"] = Json(context.hash);
    p["bytes"] = Json(static_cast<std::int64_t>(context.bytes));
    p["estimatedTokens"] = Json(static_cast<std::int64_t>(context.estimatedTokens));
    p["baseRevision"] = Json(context.baseRevision.str());
    p["toolSetVersion"] = Json(context.toolSetVersion);
    Json tools = Json::array();
    for (const auto& t : context.tools) tools.push(Json(t));
    p["tools"] = tools;
    auto id = ids.next<ws::IdKind::Event>();
    if (!id.ok()) return id.error();
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    auto row = tx.value()->task(task);
    if (!row.ok()) return row.error();
    if (!row.value()) return Status::fail("orch.session.not_found", "no task " + task.str());
    if (auto s = tx.value()->appendEvent(ws::EventRecord{id.value(), "task.context", task.str(), p.dump(), at}); !s.ok()) return s;
    return tx.value()->commit();
}

}  // namespace mg::orch
