// MG-626 MCP authoring (research EP-7, MCP trial P3; specs/626-mg-626-mcp-authoring-and-keeping-work/contracts/
// mcp-authoring.md). mgl.compile_candidate turns MGL text into a candidate with the existing compiler:
//  - session target (session_id [+ project_id]): a temporary in-memory session candidate; over an opened project its
//    locked tracks, notes, chords and sections are kept by the compiler and audited with orch::lockViolations; without a
//    project a session-only project (no file) is created;
//  - song target (base_revision): the assistant's candidate on a new draft branch of the bound song workspace, prepared
//    against the token (MG-328 compile path, MG-331 staging path). Only the person approves it in the studio.
// No argument names a path, a file, an actor or a branch; nothing is written to disk and the main branch never changes.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/key_text.h"
#include "midigenesis/mgl/song_flags.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/lyric_marks.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/made_from.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "tool_support.h"

namespace mg::mcp {

const char* transactionOpsDoc() {
    return "MGL patch JSON {\"mgl_patch\":1,\"base_revision\":\"r1-...\",\"ops\":[...]} with 1..256 operations, each an "
           "object with \"op\" and only its own fields: replace_motif {theme, motif:[pitch names or \"r\"] or "
           "intervals:{start, steps:[-127..127 or \"r\"]}, rhythm:[durations like \"1/4\"], early_notes}; revise_chord {harmony, bar "
           "(1-based over the expanded progression), chords:[symbols]}; regenerate_phrase {track, seed, section or "
           "from/to (MGL bars), early_notes}; adjust_track {track and at least one of program 0..127, channel 1..16, engine (strategy "
           "id, \"\" clears), mute, transpose -127..127, velocity_offset -126..126}. early_notes is optional: 1 (default) keeps a "
           "note that starts up to 20 ticks before a bar line with the bar it sounds in, 0 goes by the start tick. There is no note-level velocity "
           "operation: use adjust_track velocity_offset, or evolve.refine_keep for note-level changes.";
}

namespace {

using namespace support;

constexpr const char* kSongTokenSchema =
    R"J({"type":"string","minLength":5,"maxLength":160,"pattern":"^w1-[0-9]+-[0-9a-f]{64}$","description":"song target: revision token from song.read; the candidate is stored on a draft branch for the person's approval"})J";

struct FirstError {
    bool locked = false;
    std::string text;
};

FirstError firstError(const std::vector<mgl::Diagnostic>& ds) {
    FirstError f{false, "the plan did not compile"};
    for (const auto& d : ds) {
        if (d.severity != mgl::Severity::Error) continue;
        f.locked = d.code.find("locked") != std::string::npos;
        f.text = clip(d.code + " at line " + std::to_string(d.location.line) + ": " + d.message, 1024);
        break;
    }
    return f;
}

std::int64_t warnings(const std::vector<mgl::Diagnostic>& ds) {
    std::int64_t n = 0;
    for (const auto& d : ds) n += d.severity == mgl::Severity::Warning;
    return n;
}

ToolOutcome compileRefusal(const std::vector<mgl::Diagnostic>& ds) {
    const auto f = firstError(ds);
    return fail(f.locked ? "mcp.compile.locked" : "mcp.compile.invalid", f.text + " (nothing was stored)");
}

std::int64_t noteCount(const Composition& c) {
    std::int64_t n = 0;
    for (const auto& t : c.tracks) n += static_cast<std::int64_t>(t.notes.size());
    return n;
}

// MG-1982: what the compiled song is like, for the assistant that wrote the plan: flags (a song without notes is stored, but
// it is not a success) and what was done to each theme every time it is played.
constexpr std::size_t kMaxOccurrences = 200;

void addSongReports(Json& r, const Composition& song, const std::vector<mgl::MotifOccurrence>& occurrences) {
    if (const auto flags = mgl::songFlags(song); !flags.empty()) r["flags"] = mgl::songFlagsJson(flags);
    if (occurrences.empty()) return;
    Json list = Json::array();
    for (std::size_t i = 0; i < occurrences.size() && i < kMaxOccurrences; ++i) {
        const auto& m = occurrences[i];
        Json o = Json::object();
        o["motif"] = Json(m.motif);
        o["track"] = Json(m.track);
        o["section"] = Json(m.section);
        o["bar"] = Json(m.bar);
        o["statement"] = Json(m.statement);
        o["operation"] = Json(m.operation);
        o["notes"] = Json(static_cast<std::int64_t>(m.notes));
        list.push(o);
    }
    r["motif_occurrences"] = list;
    r["motif_occurrences_total"] = Json(static_cast<std::int64_t>(occurrences.size()));
}

// MG-1544: without the argument a song that has no note yet gets the pad and bass guard, any other song keeps its setting.
std::optional<bool> askedGuard(const Json& a) {
    return a["guard_pad_bass"].isBool() ? std::optional<bool>(a["guard_pad_bass"].asBool()) : std::nullopt;
}

ToolOutcome compileSession(const Json& a, ToolContext& ctx, const std::string& source, std::uint64_t seed) {
    if (!ctx.workspace) return fail("mcp.workspace.unavailable", "workspace sessions are not available in this server");
    const std::string sid = a["session_id"].asString();
    Session* s = ctx.workspace->session(sid);
    if (!s) return fail("mcp.workspace.unknown_session", "unknown or closed session");
    std::string pid = a["project_id"].asString("");
    const Composition* base = nullptr;
    if (!pid.empty()) {
        if (!s->projects.count(pid)) return fail("mcp.workspace.unknown_project", "unknown project id in this session; list projects first");
        auto op = s->open.find(pid);
        if (op == s->open.end()) return fail("mcp.inspect.not_open", "open the project with workspace.open_project first");
        base = &op->second.project.score;
    }
    auto parsed = mgl::parseAny(source);
    if (!parsed.ok()) return compileRefusal(parsed.diagnostics);
    mgl::CompileOptions co;
    co.seed = seed;
    co.base = base;  // the compiler keeps the base's locked material or refuses
    co.guardPadBass = gen::newSongGuard(base, askedGuard(a));  // MG-1544
    co.limits.maxNotes = ctx.workspace->limits().maxCompiledNotes;
    auto compiled = mgl::compile(*parsed.document, co);
    if (!compiled.ok()) return compileRefusal(compiled.diagnostics);
    if (base) {  // independent lock audit (fail closed)
        if (const auto st = orch::checkLocksBeforeSaving(*base, *compiled.composition, orch::ControllerSource::PlanOnly); !st.ok())  // MG-3558
            return fail("mcp.compile.locked", lockRefusal(clip(st.error().message)));
    }
    // MG-4820: read before a new candidate or project can move what `base` points to.
    const std::string droppedWords = base ? midi::droppedWordsText(midi::fittedWordsText(*base), "the opened project") : std::string();
    bool sessionProject = false;
    if (pid.empty()) {
        auto pe = ctx.workspace->createSessionProject(sid, parsed.document->title.value_or(""));
        if (!pe.ok()) return fail(pe.error());
        pid = pe.value()->id;
        sessionProject = true;
    }
    Json reports = Json::object();
    addSongReports(reports, *compiled.composition, compiled.motifOccurrences);
    mgl::Project result{std::move(*parsed.document), std::move(*compiled.composition)};
    const std::int64_t tracks = static_cast<std::int64_t>(result.score.tracks.size());
    const std::int64_t sections = static_cast<std::int64_t>(result.score.sections.size());
    const std::int64_t notes = noteCount(result.score);
    auto c = ctx.workspace->storeCandidate(sid, pid, std::move(result), "", "mgl_compile", "seed=" + std::to_string(seed));
    if (!c.ok()) {
        if (sessionProject) {  // nothing stays behind
            s->open.erase(pid);
            s->projects.erase(pid);
        }
        return fail(c.error());
    }
    Json r = Json::object();
    r["target"] = Json("session");
    r["candidate_id"] = Json(c.value()->id);
    r["project_id"] = Json(pid);
    r["session_project"] = Json(sessionProject);
    r["base_revision"] = Json(c.value()->baseRevision);
    r["revision"] = Json(c.value()->revision);
    r["tracks"] = Json(tracks);
    r["sections"] = Json(sections);
    r["notes"] = Json(notes);
    r["warnings"] = Json(warnings(compiled.diagnostics));
    addHeard(r, compiled.diagnostics, droppedWords);
    noteEngineSwaps(r, mgl::engineSwaps(compiled));
    r["project_changed"] = Json(false);
    for (const auto& [key, value] : reports.asObject()) r[key] = value;
    return ok(std::move(r));
}

ToolOutcome compileSong(const Json& a, ToolContext& ctx, const std::string& source, std::uint64_t seed) {
    if (!ctx.songWorkspace) return fail("mcp.song.unavailable", "no song workspace is bound to this server");
    auto& svc = *ctx.songWorkspace;
    if (svc.readOnly()) return fail("ws.service.read_only", "the song workspace is open read-only");
    auto head = svc.snapshot("main");
    if (!head.ok()) return fail(head.error());
    const std::string base = a["base_revision"].asString();
    if (base != head->token.str())
        return fail("ws.service.stale", "the song changed since " + base + "; read it again and compile against " + head->token.str());
    if (a.contains("made_from"))  // MG-4772
        if (const auto current = ws::checkMadeFrom(svc, head.value(), a["made_from"].asString(), nullptr); !current.ok()) return fail(current.error());
    auto loaded = orch::wb::loadPlan(source, seed, &head->envelope.score, gen::newSongGuard(&head->envelope.score, askedGuard(a)));  // existing compiler; locks kept or refused
    if (!loaded.ok()) return compileRefusal(loaded.diagnostics);
    auto st = orch::wb::planState(*loaded.composition);
    if (!st.project) return fail("mcp.compile.invalid", "the compiled plan could not be read back");
    const std::string reason = clip("assistant MGL compile: " + a["reason"].asString("compile MGL plan"), ws::kMaxReasonBytes);
    auto env = ws::compiledEnvelope(head->envelope, st.project->plan, *loaded.composition);
    if (!env.ok()) return fail(env.error());
    auto saved = ws::saveCandidate(svc, head.value(), "assistant/mgl", env.value(), ws::hostActor(ws::Host::Mcp).role, reason,
                                   "mcp mgl.compile_candidate", ws::ProviderRef{"mcp-local-stdio", "host-assistant-unreported"});
    if (!saved.ok()) {
        const auto& e = saved.error();
        if (e.code == "ws.service.locked") return fail("mcp.compile.locked", e.message + " (nothing was stored)");
        return fail(e);
    }
    Json r = Json::object();
    r["target"] = Json("song");
    r["candidate_revision"] = Json(saved->revision.str());
    r["candidate_hash"] = Json(saved->hash);
    r["candidate_branch"] = Json(saved->branch);
    r["origin_branch"] = Json(saved->origin.str());
    r["base_revision"] = Json(base);
    r["approval"] = Json("pending");
    r["warnings"] = Json(warnings(loaded.diagnostics));
    addHeard(r, loaded.diagnostics, midi::droppedWordsText(midi::fittedWordsText(head->envelope.score), "the version it was made from"));  // MG-4820
    noteEngineSwaps(r, loaded.engineSwaps);
    addSongReports(r, *loaded.composition, {});
    r["note"] = Json("stored as a candidate on a draft branch; only the person can approve it in the studio; song.export returns it once approved");
    return ok(std::move(r));
}

ToolOutcome compileCandidate(const Json& a, ToolContext& ctx) {
    const bool session = a.contains("session_id"), song = a.contains("base_revision");
    if (session == song)
        return fail("mcp.compile.target", "give exactly one target: session_id (optionally with project_id) or base_revision (song workspace)");
    if (a.contains("project_id") && !session) return fail("mcp.compile.target", "project_id needs session_id");
    if (a.contains("reason") && !song) return fail("mcp.compile.target", "reason is only used with base_revision");
    if (a.contains("made_from") && !song) return fail("mcp.compile.target", "made_from is only used with base_revision");
    const std::string source = a["source"].asString();
    // MG-5023: the song's candidate would keep it, and song.propose can bring a session's candidate into the song.
    if (planTextHoldsKey(source)) return fail("ws.plan.key_text", keyIssueText("plan text"));
    const auto seed = static_cast<std::uint64_t>(a["seed"].asInt(1));
    return session ? compileSession(a, ctx, source, seed) : compileSong(a, ctx, source, seed);
}

}  // namespace

void registerAuthoringTools(ToolRegistry& r) {
    Json sid = parse(kSessionIdSchema), pid = parse(kProjectIdSchema);
    sid["description"] = Json("session target: opaque session id from workspace.open_session");
    pid["description"] = Json("optional with session_id: an opened project whose locks the compiled plan must keep; absent = a new session-only project");
    Json madeFrom = parse(kSongTokenSchema);
    madeFrom["description"] = Json("song target: the revision token that came with the plan you changed. If the song has changed since, nothing is stored and "
                                   "the changes are named");
    Json in = objectSchema({{"source", stringSchema(1, 262144, "MGL plan as text or canonical JSON")},
                            {"seed", intSchema(1, 2147483647, "compile seed (default 1); the same text, seed and base give the same revision")},
                            {"session_id", sid},
                            {"project_id", pid},
                            {"base_revision", parse(kSongTokenSchema)},
                            {"made_from", madeFrom},
                            {"guard_pad_bass", parse(R"({"type":"boolean","description":"Repair a pad or bass line that stays on one pitch or one held note. Stored with the song. Default true for a new song, else the stored setting"})")},
                            {"reason", stringSchema(1, 500, "song target: one line describing the change")}},
                           {"source"});
    Json out = parse(R"({"type":"object","required":["target"],"properties":{
        "target":{"type":"string","enum":["session","song"]},
        "candidate_id":{"type":"string","pattern":"^c_[0-9a-f]{32}$"},"project_id":{"type":"string"},"session_project":{"type":"boolean"},
        "base_revision":{"type":"string"},"revision":{"type":"string"},"tracks":{"type":"integer","minimum":0},
        "sections":{"type":"integer","minimum":0},"notes":{"type":"integer","minimum":0},"warnings":{"type":"integer","minimum":0},
        "project_changed":{"type":"boolean","enum":[false]},
        "candidate_revision":{"type":"string"},"candidate_hash":{"type":"string"},"candidate_branch":{"type":"string"},
        "origin_branch":{"type":"string"},"approval":{"type":"string","enum":["pending"]},"note":{"type":"string"},
        "motif_occurrences":{"type":"array","maxItems":200,"description":"session target: each time a theme or phrase is played, with what was done to it","items":{"type":"object",
            "required":["motif","track","section","bar","statement","operation","notes"],"properties":{"motif":{"type":"string"},"track":{"type":"string"},
            "section":{"type":"string"},"bar":{"type":"integer","minimum":1},"statement":{"type":"integer","minimum":1},"operation":{"type":"string"},"notes":{"type":"integer","minimum":1}}}},
        "motif_occurrences_total":{"type":"integer","minimum":1}}})");
    out["properties"]["flags"] = parse(mgl::songFlagsSchema());
    out["properties"]["heard"] = heardSchema();
    addTool(r, "mgl.compile_candidate", "Compile MGL text into a candidate",
            "Compiles MGL text with the existing compiler into a candidate. Session target (session_id, optional project_id): a "
            "temporary session candidate; an opened project's locked tracks, notes, chords and sections must stay unchanged; "
            "without project_id a session-only project is created. Song target (base_revision from song.read, song-workspace "
            "servers only): the assistant's candidate on a new draft branch for the person's approval in the studio; stale "
            "tokens, locked material and lock changes are refused. A song without notes is stored with a flag and is not a success. Refusals store nothing. Takes no path and writes no file; "
            "the project, its file and the song's main branch never change.",
            std::move(in), withEngineSwaps(std::move(out)), {"candidate.write", "score.read"}, SideEffect::CandidateWrite, compileCandidate);
}

}  // namespace mg::mcp
