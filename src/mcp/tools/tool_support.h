#pragma once
// Private helpers shared by the musical MCP tools (MG-186+): schema fragments, the paging contract, bounded text, typed error
// outcomes and resolution of a (session, project[, candidate]) target to an in-memory project without changing the session.
// Not installed; toolservice layer only (no Qt, no I/O).
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/sent_names.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/lanes.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"

namespace mg::mcp::support {

inline constexpr const char* kSessionIdSchema =
    R"J({"type":"string","minLength":34,"maxLength":34,"pattern":"^s_[0-9a-f]{32}$","description":"opaque session id from workspace.open_session"})J";
inline constexpr const char* kProjectIdSchema =
    R"J({"type":"string","minLength":34,"maxLength":34,"pattern":"^p_[0-9a-f]{32}$","description":"opaque project id, opened in the session with workspace.open_project"})J";
inline constexpr const char* kCandidateIdSchema =
    R"J({"type":"string","minLength":34,"maxLength":34,"pattern":"^c_[0-9a-f]{32}$","description":"optional candidate of the project (inspect or build on it instead of the project)"})J";
inline constexpr const char* kRevisionSchema =
    R"J({"type":"string","minLength":67,"maxLength":67,"pattern":"^r1-[0-9a-f]{64}$","description":"revision the change is prepared against (from workspace.open_project, score.summary or a candidate)"})J";
inline constexpr std::int64_t kMaxOffset = 10000000;
// MG-830 (R6-254): the export report of a returned Standard MIDI File (export.midi, song.export): the same lines every
// CLI MIDI export path prints (exporter::midiExportReportJson).
inline constexpr const char* kExportReportSchema =
    R"J({"type":"object","required":["lines","rewrites","key_approximations"],"description":"what the MIDI file changed against the stored song: same-pitch overlap rewrites and keys the key signature cannot name (empty when nothing changed)","properties":{"lines":{"type":"array","items":{"type":"string"}},"rewrites":{"type":"integer","minimum":0},"key_approximations":{"type":"integer","minimum":0}}})J";

inline Json parse(const char* s) { return Json::parse(s).value(); }

// Closed object schema from (name, schema JSON text) pairs.
inline Json objectSchema(std::initializer_list<std::pair<const char*, Json>> props, std::initializer_list<const char*> required) {
    Json s = Json::object();
    s["type"] = Json("object");
    s["additionalProperties"] = Json(false);
    Json p = Json::object();
    for (const auto& [name, schema] : props) p[name] = schema;
    s["properties"] = std::move(p);
    JsonArray r;
    for (const char* n : required) r.emplace_back(n);
    s["required"] = Json(std::move(r));
    return s;
}

inline Json intSchema(std::int64_t lo, std::int64_t hi, const std::string& description) {
    Json s = Json::object();
    s["type"] = Json("integer");
    s["minimum"] = Json(lo);
    s["maximum"] = Json(hi);
    s["description"] = Json(description);
    return s;
}

inline Json numberSchema(double lo, double hi, const std::string& description) {
    Json s = Json::object();
    s["type"] = Json("number");
    s["minimum"] = Json(lo);
    s["maximum"] = Json(hi);
    s["description"] = Json(description);
    return s;
}

inline Json stringSchema(std::size_t minLen, std::size_t maxLen, const std::string& description, const char* pattern = nullptr) {
    Json s = Json::object();
    s["type"] = Json("string");
    s["minLength"] = Json(static_cast<std::int64_t>(minLen));
    s["maxLength"] = Json(static_cast<std::int64_t>(maxLen));
    if (pattern) s["pattern"] = Json(pattern);
    s["description"] = Json(description);
    return s;
}

inline Json enumSchema(const std::vector<std::string>& values, const std::string& description) {
    Json s = Json::object();
    s["type"] = Json("string");
    std::size_t longest = 1;
    JsonArray e;
    for (const auto& v : values) {
        e.emplace_back(v);
        longest = std::max(longest, v.size());
    }
    s["enum"] = Json(std::move(e));
    s["maxLength"] = Json(static_cast<std::int64_t>(longest));
    s["description"] = Json(description);
    return s;
}

inline Json offsetSchema() { return intSchema(0, kMaxOffset, "index of the first item of the page (default 0)"); }
inline Json limitSchema(std::int64_t max, std::int64_t def) {
    return intSchema(1, max, "page size, 1.." + std::to_string(max) + " (default " + std::to_string(def) + ")");
}

// Page result schema with the given item schema.
inline Json pageOutputSchema(Json item, std::initializer_list<std::pair<const char*, Json>> extra = {}) {
    Json s = parse(R"({"type":"object","required":["offset","limit","total","next_offset","items"],"properties":{
        "offset":{"type":"integer","minimum":0},"limit":{"type":"integer","minimum":1},"total":{"type":"integer","minimum":0},
        "next_offset":{"type":"integer","minimum":-1,"description":"offset of the next page, -1 when this page reaches the end"}}})");
    Json items = Json::object();
    items["type"] = Json("array");
    items["items"] = std::move(item);
    s["properties"]["items"] = std::move(items);
    for (const auto& [k, v] : extra) s["properties"][k] = v;
    return s;
}

struct Page {
    std::int64_t offset = 0;
    std::int64_t limit = 0;
};

inline Page pageOf(const Json& args, std::int64_t def) { return Page{args["offset"].asInt(0), args["limit"].asInt(def)}; }

// Fills offset/limit/total/next_offset/items from `all` (already filtered, in order).
inline Json pageResult(const Page& p, std::size_t total, JsonArray items) {
    Json r = Json::object();
    r["offset"] = Json(p.offset);
    r["limit"] = Json(p.limit);
    r["total"] = Json(static_cast<std::int64_t>(total));
    const std::int64_t end = p.offset + static_cast<std::int64_t>(items.size());
    r["next_offset"] = Json(end < static_cast<std::int64_t>(total) && !items.empty() ? end : std::int64_t{-1});
    r["items"] = Json(std::move(items));
    return r;
}

// Index range [first, last) of the page over `total` items.
inline std::pair<std::size_t, std::size_t> pageRange(const Page& p, std::size_t total) {
    const std::size_t first = static_cast<std::size_t>(std::min<std::int64_t>(p.offset, static_cast<std::int64_t>(total)));
    const std::size_t last = static_cast<std::size_t>(std::min<std::int64_t>(static_cast<std::int64_t>(first) + p.limit, static_cast<std::int64_t>(total)));
    return {first, last};
}

// Cuts text to kMaxToolTextBytes (UTF-8 safe: never splits a multi-byte sequence), ending in "..." when cut.
inline std::string clip(const std::string& s, std::size_t max = kMaxToolTextBytes) {
    if (s.size() <= max) return s;
    std::size_t n = max - 3;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return s.substr(0, n) + "...";
}

inline ToolOutcome fail(const std::string& code, const std::string& message, const std::string& path = {}) {
    return errorOutcome(code + ": " + message, path);
}
inline ToolOutcome fail(const Error& e) { return errorOutcome(e.code + ": " + e.message); }

// ---- MG-3591 (FR-006): one rule for every track (lane) field of an MCP tool, for today's tools and later ones (chart
// tools included). A reference is a track name or "id:<n>" (core/lanes.h findLane): a name only one track has resolves,
// a name two or more tracks share is refused with lane.ambiguous listing their ids, and an id no track holds is
// lane.unknown. Never the first match. A schema for such a field is laneRefSchema(what).
inline constexpr const char* kLaneRefHint = "or id:<n> when names repeat";
inline Json laneRefSchema(const std::string& what) { return stringSchema(1, 64, what + ", " + kLaneRefHint); }
// Tools that address the score's tracks: the track's index in stored order.
inline Result<std::size_t> resolveLaneRef(const Composition& score, const std::string& ref) { return findLane(score, ref); }
// Tools whose change goes through the plan, which knows tracks by name only: the plan track name `ref` names. A bare
// name is judged by the plan the tool changes: one plan track with it resolves (as before), two or more are lane.ambiguous,
// none is returned unchanged for the tool's own check. "id:<n>" (findLane on the score) gives that track's name, refused
// with lane.ambiguous when another score track shares the name (the plan could not keep the two apart) and lane.unknown
// when no track holds the id.
template <class Plan>
inline Result<std::string> resolvePlanTrackRef(const Composition& score, const Plan& plan, const std::string& ref) {
    const auto inPlan = [&](const std::string& name) {
        std::size_t n = 0;
        for (const auto& t : plan.tracks) n += t.name == name ? 1 : 0;
        return n;
    };
    if (ref.rfind("id:", 0) != 0 || inPlan(ref) > 0) {
        if (inPlan(ref) > 1) return Error{"lane.ambiguous", "the plan has " + std::to_string(inPlan(ref)) + " tracks named '" + ref + "'; rename one first"};
        return ref;
    }
    const auto lane = findLane(score, ref);
    if (!lane.ok()) return lane.error();
    const std::string& name = score.tracks[lane.value()].name;
    std::size_t sharing = 0;
    for (const auto& t : score.tracks) sharing += t.name == name ? 1 : 0;
    if (sharing > 1 || inPlan(name) > 1)
        return Error{"lane.ambiguous", "track " + laneLabel(score, lane.value()) +
                                           " shares its name with another track, and this tool changes tracks by name; rename one first"};
    return name;
}

// Final bounded-context guard (D3): a result above kMaxToolResultBytes is refused rather than silently truncated.
inline ToolOutcome ok(Json structured) {
    ToolOutcome o;
    if (structured.dump().size() > kMaxToolResultBytes)
        return fail("mcp.inspect.too_large", "the result exceeds 256 KiB; request a smaller page or range");
    o.structured = std::move(structured);
    return o;
}

struct Target {
    const mgl::Project* project = nullptr;
    std::string revision;
    bool candidate = false;
    // MG-3551: the score for an answer: names, keys and chord names that came from a file are plain lines (a song with plain
    // names is the score itself). Changes are always made to `project`. Valid as long as this target.
    const Composition& shown() const {
        if (!shown_ && ai::hasPlainNames(project->score)) return project->score;
        if (!shown_) shown_ = std::make_shared<const Composition>(ai::songForProvider(project->score));
        return *shown_;
    }
    // The name in shown() of the track that `name` means (as in the song or as it was sent); `name` when there is none.
    std::string shownTrack(const std::string& name) const {
        const ai::SentTrackNames names(project->score);
        const auto found = names.tracksNamed(name);
        return found.empty() ? name : names.at(found.front());
    }

private:
    mutable std::shared_ptr<const Composition> shown_;
};

// Resolves session/project[/candidate] without changing the session: the project must be open; a candidate must belong to it.
inline Result<Target> resolveTarget(const Json& args, ToolContext& ctx) {
    if (!ctx.workspace) return Error{"mcp.workspace.unavailable", "workspace sessions are not available in this server"};
    Session* s = ctx.workspace->session(args["session_id"].asString());
    if (!s) return Error{"mcp.workspace.unknown_session", "unknown or closed session"};
    const std::string pid = args["project_id"].asString();
    if (!s->projects.count(pid)) return Error{"mcp.workspace.unknown_project", "unknown project id in this session; list projects first"};
    auto op = s->open.find(pid);
    if (op == s->open.end()) return Error{"mcp.inspect.not_open", "open the project with workspace.open_project first"};
    Target t;
    const std::string cid = args["candidate_id"].asString("");
    if (cid.empty()) {
        t.project = &op->second.project;
        t.revision = op->second.revision;
        return t;
    }
    auto c = s->candidates.find(cid);
    if (c == s->candidates.end()) return Error{"mcp.workspace.unknown_candidate", "unknown candidate id in this session"};
    if (c->second.projectId != pid) return Error{"mcp.inspect.candidate_mismatch", "the candidate belongs to another project"};
    t.project = &c->second.project;
    t.revision = c->second.revision;
    t.candidate = true;
    return t;
}

// MG-3551 (MG-1518): what the person should hear about the sound, such as that VOICING now shapes the chords. `heard` is in the
// answer only when there is something to say.
// `lost` comes first when it is not empty (MG-4820: the words that a compile dropped).
inline void addHeard(Json& answer, const std::vector<mgl::Diagnostic>& found, const std::string& lost = {}) {
    JsonArray heard;
    if (!lost.empty()) heard.emplace_back(lost);
    for (const auto& d : found)
        if (heard.size() < 20 && (d.code == mgl::kVoicingHeardCode || d.code == "mgl.tx.voicing_region" || d.code == mgl::kTuningKeptCode)) heard.emplace_back(d.message);
    if (!heard.empty()) answer["heard"] = Json(std::move(heard));
}
inline Json heardSchema() {
    return parse(R"({"type":"array","maxItems":20,"description":"what now sounds different and why; tell the person","items":{"type":"string"}})");
}
inline Json withHeard(Json answerSchema) {
    answerSchema["properties"]["heard"] = heardSchema();
    return answerSchema;
}

// MG-4889: what the pad and bass guard repaired; in the answer only when it repaired something.
inline void notePadBassRepairs(Json& answer, const std::vector<gen::PadBassRepair>& repairs) {
    if (!repairs.empty()) answer["pad_bass_repairs"] = gen::padBassRepairsJson(repairs);
}
inline Json withPadBassRepairs(Json answerSchema) {
    answerSchema["properties"]["pad_bass_repairs"] = parse(R"({"type":"array","maxItems":4096,"description":"pad or bass lines of the plan that stayed on one pitch or one held note and were repaired, as for a new song; tell the person",
        "items":{"type":"object","required":["track","section","engine","start_bar","bars","reasons"],"properties":{
        "track":{"type":"string"},"section":{"type":"string"},"engine":{"type":"string"},"start_bar":{"type":"integer","minimum":1},"bars":{"type":"integer","minimum":1},
        "reasons":{"type":"array","items":{"type":"string"}},"left":{"type":"array","items":{"type":"string"},"description":"what could not be repaired"}}}})");
    return answerSchema;
}

// MG-4887: the registry adds the text when the plan file of the call is another one now, or gone (WorkspaceSessions::planFileNews).
inline Json withPlanNotice(Json answerSchema) {
    answerSchema["properties"]["plan_notice"] =
        parse(R"({"type":"string","description":"only when the plan on disk changed or is gone: what differs, and which music this answer is about; tell the person"})");
    return answerSchema;
}

// MG-4274: which engine really played, in every answer of a tool that compiles or edits. Without a swap the number is 0 and there is no list.
inline constexpr std::size_t kMostEngineSwaps = 200;
inline void noteEngineSwaps(Json& answer, const std::vector<gen::EngineSwap>& swaps) { gen::addEngineSwaps(answer, swaps, kMostEngineSwaps); }
inline Json withEngineSwaps(Json answerSchema) {
    answerSchema["properties"]["engine_swaps"] = parse(R"({"type":"array","maxItems":200,
        "description":"parts that the asked engine could not write: another engine played, or the part is silent; tell the person","items":{"type":"object",
        "required":["track","section","asked","silent","message"],"properties":{"track":{"type":"string"},"section":{"type":"string"},
        "from_bar":{"type":"integer","minimum":1},"to_bar":{"type":"integer","minimum":1},"asked":{"type":"string"},
        "played":{"type":"string","description":"absent when silent"},"silent":{"type":"boolean"},"code":{"type":"string"},
        "reason":{"type":"string"},"message":{"type":"string"}}}})");
    answerSchema["properties"]["engine_swap_count"] = parse(R"({"type":"integer","minimum":0,"description":"how many such parts there are; 0: every asked engine played; absent: not looked for"})");
    return answerSchema;
}

// MG-5352: the new notes that an edit left out because a note that stays has the same pitch at that time; nothing when there is none.
inline constexpr std::size_t kMostDroppedNotes = 200;
inline void noteDroppedNotes(Json& answer, const std::vector<mgl::DroppedNote>& dropped) {
    if (dropped.empty()) return;
    JsonArray list;
    for (const auto& d : dropped) {
        if (list.size() == kMostDroppedNotes) break;
        Json e = Json::object();
        e["track"] = Json(d.track);
        e["bar"] = Json(d.bar);
        e["beat"] = Json(d.beat);
        e["pitch"] = Json(d.pitch);
        e["reason"] = Json(d.reason);
        list.push_back(std::move(e));
    }
    answer["dropped_notes"] = Json(std::move(list));
    answer["dropped_note_count"] = Json(static_cast<std::int64_t>(dropped.size()));
}
inline Json withDroppedNotes(Json answerSchema) {
    answerSchema["properties"]["dropped_notes"] = parse(R"({"type":"array","maxItems":200,
        "description":"new notes that were left out because a note that stays, such as a locked one, has the same pitch at that time; tell the person","items":{"type":"object",
        "required":["track","bar","beat","pitch","reason"],"properties":{"track":{"type":"string"},"bar":{"type":"integer","minimum":1},
        "beat":{"type":"integer","minimum":1},"pitch":{"type":"integer","minimum":0,"maximum":127},"reason":{"type":"string"}}}})");
    answerSchema["properties"]["dropped_note_count"] = parse(R"({"type":"integer","minimum":1,"description":"how many notes were left out; absent when none was"})");
    return answerSchema;
}

// Registers a built-in tool from its parts.
inline void addTool(ToolRegistry& r, const char* name, const char* title, const std::string& description, Json in, Json out,
                    std::vector<std::string> caps, SideEffect se, ToolHandler h) {
    ToolSpec s;
    s.name = name;
    s.title = title;
    s.description = description;
    s.inputSchema = std::move(in);
    s.outputSchema = std::move(out);
    s.capabilities = std::move(caps);
    s.sideEffect = se;
    s.handler = std::move(h);
    addBuiltin(r, std::move(s));
}

}  // namespace mg::mcp::support
