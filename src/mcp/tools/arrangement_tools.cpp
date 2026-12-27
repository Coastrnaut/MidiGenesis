// MG-191 arrangement tools (contract: specs/191-mg-191-arrangement-tools/contracts/arrangement-tools.md).
// Read-only analysis of an opened project or candidate - part roles and registers against the orchestration lanes, per-section
// density and active roles, and a preview of the orchestration pass on a copy of the unlocked parts - plus catalog tools for
// arrangement templates, section plans and transitions. arrangement.apply changes settings of named parts (mute, program,
// channel, transposition, velocity offset) as one MGL transaction of adjust_track operations through the workspace candidate
// path (locks and base revision enforced by the transaction engine; nothing written to disk) and then verifies the change
// scope: every other part, the sections, chords and meters must be identical, otherwise the candidate is discarded.
#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/arrangement_templates.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/theory/theory.h"
#include "../music_context.h"
#include "tool_support.h"

namespace mg::mcp {

namespace {

using namespace support;
using namespace music;

constexpr int kToolVersion = 1;
constexpr std::size_t kMaxChanges = 16;

const gen::Lane* laneOf(TrackRole r, const std::vector<gen::Lane>& lanes) {
    if (r == TrackRole::Drums || r == TrackRole::Percussion) return nullptr;
    for (const auto& l : lanes)
        if (l.role == r) return &l;
    return nullptr;
}

Json targetSchema() {
    return objectSchema({{"session_id", parse(kSessionIdSchema)}, {"project_id", parse(kProjectIdSchema)}, {"candidate_id", parse(kCandidateIdSchema)}},
                        {"session_id", "project_id"});
}

// ---------------- arrangement.roles ----------------

ToolOutcome roles(const Json& a, ToolContext& ctx) {
    auto t = resolveTarget(a, ctx);
    if (!t.ok()) return fail(t.error());
    const Composition& c = t.value().shown();
    const auto lanes = gen::defaultLanes();
    JsonArray parts;
    std::set<int> present;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const Track& tr = c.tracks[i];
        present.insert(static_cast<int>(tr.role));
        Json p = Json::object();
        p["index"] = Json(static_cast<std::int64_t>(i));
        p["name"] = Json(clip(tr.name, 128));
        p["role"] = Json(roleName(tr.role));
        p["engine"] = Json(clip(tr.engine, 128));
        p["notes"] = Json(static_cast<std::int64_t>(tr.notes.size()));
        if (!tr.notes.empty()) {
            int lo = 127, hi = 0;
            for (const auto& n : tr.notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
            p["low"] = Json(lo);
            p["high"] = Json(hi);
        }
        const gen::Lane* l = laneOf(tr.role, lanes);
        std::int64_t out = 0;
        if (l) {
            Json lj = Json::object();
            lj["low"] = Json(l->low);
            lj["high"] = Json(l->high);
            lj["density"] = Json(l->density);
            p["lane"] = std::move(lj);
            for (const auto& n : tr.notes) out += (n.pitch < l->low || n.pitch > l->high) ? 1 : 0;
        }
        p["out_of_lane"] = Json(out);
        p["muted"] = Json(tr.muted);
        p["locked"] = Json(tr.locked);
        parts.push_back(std::move(p));
    }
    JsonArray rs;
    for (int r : present) rs.emplace_back(roleName(static_cast<TrackRole>(r)));
    Json r = Json::object();
    r["revision"] = Json(t.value().revision);
    r["parts"] = Json(std::move(parts));
    r["role_count"] = Json(static_cast<std::int64_t>(rs.size()));
    r["roles"] = Json(std::move(rs));
    return ok(std::move(r));
}

// ---------------- arrangement.density ----------------

ToolOutcome density(const Json& a, ToolContext& ctx) {
    auto t = resolveTarget(a, ctx);
    if (!t.ok()) return fail(t.error());
    const Composition& c = t.value().shown();
    const Page pg = pageOf(a, 32);
    const auto [first, last] = pageRange(pg, c.sections.size());
    JsonArray items;
    for (std::size_t s = first; s < last; ++s) {
        const Section& sec = c.sections[s];
        const Tick t0 = c.timeMap.barToTick(sec.startBar), t1 = c.timeMap.barToTick(sec.startBar + sec.bars);
        std::int64_t beats = 0;
        for (int b = sec.startBar; b < sec.startBar + sec.bars; ++b) beats += c.timeMap.meterAtBar(b).numerator;
        JsonArray parts;
        std::set<int> active;
        for (const auto& tr : c.tracks) {
            std::int64_t on = 0;
            for (const auto& n : tr.notes) on += (n.start >= t0 && n.start < t1) ? 1 : 0;
            if (on > 0) active.insert(static_cast<int>(tr.role));
            Json p = Json::object();
            p["name"] = Json(clip(tr.name, 128));
            p["role"] = Json(roleName(tr.role));
            p["notes"] = Json(on);
            p["notes_per_beat"] = Json(beats > 0 ? static_cast<double>(on) / static_cast<double>(beats) : 0.0);
            parts.push_back(std::move(p));
        }
        JsonArray ar;
        for (int r : active) ar.emplace_back(roleName(static_cast<TrackRole>(r)));
        Json e = Json::object();
        e["label"] = Json(clip(sec.label, 128));
        e["type"] = Json(clip(sec.type, 64));
        e["start_bar"] = Json(sec.startBar + 1);
        e["end_bar"] = Json(sec.startBar + sec.bars);
        e["bars"] = Json(sec.bars);
        e["beats"] = Json(beats);
        e["energy"] = Json(sec.energy);
        e["parts"] = Json(std::move(parts));
        e["active_roles"] = Json(std::move(ar));
        items.push_back(std::move(e));
    }
    Json r = pageResult(pg, c.sections.size(), std::move(items));
    r["revision"] = Json(t.value().revision);
    return ok(std::move(r));
}

// ---------------- arrangement.orchestrate ----------------

ToolOutcome orchestratePreview(const Json& a, ToolContext& ctx) {
    auto t = resolveTarget(a, ctx);
    if (!t.ok()) return fail(t.error());
    const Composition& c = t.value().shown();
    std::vector<Track> copy;
    JsonArray skipped;
    for (const auto& tr : c.tracks) {
        if (tr.locked) skipped.emplace_back(clip(tr.name, 128));
        else copy.push_back(tr);
    }
    const std::vector<Track> before = copy;
    const int changes = gen::orchestrate(copy, gen::defaultLanes(), c.timeMap);
    // clashes after: the copied parts plus the untouched locked parts
    std::vector<Track> afterAll = copy;
    for (const auto& tr : c.tracks)
        if (tr.locked) afterAll.push_back(tr);
    JsonArray parts;
    for (std::size_t i = 0; i < copy.size(); ++i) {
        std::map<StableId, int> pitch;
        for (const auto& n : before[i].notes) pitch[n.id] = n.pitch;
        std::int64_t moved = 0;
        for (const auto& n : copy[i].notes) moved += (pitch.count(n.id) && pitch[n.id] != n.pitch) ? 1 : 0;
        Json p = Json::object();
        p["name"] = Json(clip(copy[i].name, 128));
        p["role"] = Json(roleName(copy[i].role));
        p["pitches_moved"] = Json(moved);
        p["notes_thinned"] = Json(static_cast<std::int64_t>(before[i].notes.size()) - static_cast<std::int64_t>(copy[i].notes.size()));
        parts.push_back(std::move(p));
    }
    Json r = Json::object();
    r["revision"] = Json(t.value().revision);
    r["parts"] = Json(std::move(parts));
    r["skipped_locked"] = Json(std::move(skipped));
    r["changes"] = Json(changes);
    r["clashes_before"] = Json(gen::findClashes(c.tracks).clashes);
    r["clashes_after"] = Json(gen::findClashes(afterAll).clashes);
    r["note"] = Json("preview only: nothing was changed; locked parts and locked notes are never changed by the pass");
    return ok(std::move(r));
}

// ---------------- templates and sections ----------------

std::vector<std::string> familyNames() {
    std::set<std::string> f;
    for (const auto& t : gen::arrangementTemplates()) f.insert(t.family);
    return {f.begin(), f.end()};
}

JsonArray roleList(const std::vector<TrackRole>& rs) {
    JsonArray a;
    for (auto r : rs) a.emplace_back(roleName(r));
    return a;
}

ToolOutcome templates(const Json& a, ToolContext&) {
    const std::string family = a["family"].asString("");
    std::vector<const gen::ArrangementTemplate*> all;
    for (const auto& t : gen::arrangementTemplates())
        if (family.empty() || t.family == family) all.push_back(&t);
    const Page pg = pageOf(a, 20);
    const auto [first, last] = pageRange(pg, all.size());
    JsonArray items;
    for (std::size_t i = first; i < last; ++i) {
        const auto& t = *all[i];
        int bars = 0;
        for (const auto& s : t.sections) bars += s.bars;
        Json e = Json::object();
        e["id"] = Json(t.id);
        e["name"] = Json(clip(t.name, 128));
        e["family"] = Json(t.family);
        JsonArray al;
        for (const auto& x : t.aliases) al.emplace_back(x);
        e["aliases"] = Json(std::move(al));
        Json m = Json::object();
        m["numerator"] = Json(t.meterNumerator);
        m["denominator"] = Json(t.meterDenominator);
        e["meter"] = std::move(m);
        e["tempo"] = Json(t.tempo);
        e["sections"] = Json(static_cast<std::int64_t>(t.sections.size()));
        e["total_bars"] = Json(bars);
        e["minutes"] = Json(gen::templateMinutes(t, t.tempo));
        items.push_back(std::move(e));
    }
    return ok(pageResult(pg, all.size(), std::move(items)));
}

ToolOutcome sections(const Json& a, ToolContext&) {
    const bool hasT = a.contains("template"), hasS = a.contains("spec");
    if (hasT == hasS) return fail("mcp.arrangement.source", "give exactly one of template or spec", "/template");
    gen::ArrangementTemplate t;
    std::string source;
    if (hasT) {
        auto f = gen::findArrangementTemplate(a["template"].asString());
        if (!f.ok()) return errorOutcome(f.error().code + ": " + f.error().message, "/template");
        t = f.value();
        source = "template:" + t.id;
    } else {
        auto s = gen::parseTemplateSections(a["spec"].asString());
        if (!s.ok()) return errorOutcome(s.error().code + ": " + s.error().message, "/spec");
        t.id = "custom";
        t.sections = s.value();
        source = "spec";
    }
    const double tempo = a["tempo"].asDouble(t.tempo);
    JsonArray secs;
    int bar = 1;
    for (const auto& s : t.sections) {
        Json e = Json::object();
        e["label"] = Json(s.label);
        e["type"] = Json(s.type);
        e["start_bar"] = Json(bar);
        e["end_bar"] = Json(bar + s.bars - 1);
        e["bars"] = Json(s.bars);
        e["energy"] = Json(s.energy);
        e["roles"] = Json(roleList(s.roles));
        secs.push_back(std::move(e));
        bar += s.bars;
    }
    Json r = Json::object();
    r["source"] = Json(source);
    r["sections"] = Json(std::move(secs));
    r["total_bars"] = Json(bar - 1);
    r["beats"] = Json(gen::templateBeats(t));
    r["tempo"] = Json(tempo);
    r["minutes"] = Json(gen::templateMinutes(t, tempo));
    Json m = Json::object();
    m["numerator"] = Json(t.meterNumerator);
    m["denominator"] = Json(t.meterDenominator);
    r["meter"] = std::move(m);
    r["note"] = Json("roles: empty list = all roles; templates are generic form conventions");
    return ok(std::move(r));
}

// ---------------- arrangement.transition ----------------

ToolOutcome transition(const Json& a, ToolContext&) {
    BuiltContext bc;
    if (auto e = buildContext(a, TrackRole::Drums, bc)) return contextFailure(*e);
    gen::TransitionSpec s;
    s.kind = a["kind"].asString("fill");
    s.boundaryBar = static_cast<int>(a["boundary_bar"].asInt(bc.input.startBar + bc.input.bars + 1)) - 1;
    s.windowBeats = static_cast<int>(a["window_beats"].asInt(4));
    KeySignature next = bc.input.ctx.key;
    if (a.contains("next_key")) {
        Json k = Json::object();
        k["key"] = a["next_key"];
        std::string tonic;
        if (auto e = keyFrom(k, next, tonic)) return errorOutcome(e->code + ": " + e->message, "/next_key");
    }
    RandomStream rng(0);  // the transition library draws nothing
    auto notes = gen::generateTransition(s, bc.input.ctx, next, rng);
    if (!notes.ok()) return fail(notes.error());
    const Tick beat = bc.input.ctx.beatTicks(std::max(0, s.boundaryBar - 1));
    const Tick w1 = bc.input.ctx.barTick(s.boundaryBar), w0 = w1 - static_cast<Tick>(s.windowBeats) * beat;
    std::vector<Note> kept;
    std::int64_t dropped = 0;
    for (Note n : notes.value()) {
        if (n.duration <= 0 || n.start < w0 || n.start >= w1) { ++dropped; continue; }
        if (n.end() > w1) n.duration = w1 - n.start;
        n.velocity = std::clamp(n.velocity, 1, 127);
        kept.push_back(n);
    }
    if (kept.size() > kMaxGeneratedNotes) return fail("mcp.arrangement.too_many_notes", "the transition exceeds the note limit");
    Json r = Json::object();
    r["notes"] = notesJson(kept, bc.input.ctx.timeMap);
    Json w = Json::object();
    w["start_tick"] = Json(static_cast<std::int64_t>(w0));
    w["end_tick"] = Json(static_cast<std::int64_t>(w1));
    r["window"] = std::move(w);
    r["dropped"] = Json(dropped);
    Json prov = Json::object();
    prov["tool"] = Json("arrangement.transition");
    prov["tool_version"] = Json(kToolVersion);
    prov["kind"] = Json(s.kind);
    prov["boundary_bar"] = Json(s.boundaryBar + 1);
    prov["window_beats"] = Json(s.windowBeats);
    prov["next_key"] = Json(theory::spellPitchClass(next.tonic, false) + " " + next.scale);
    prov["context"] = bc.summary;
    r["provenance"] = std::move(prov);
    return ok(std::move(r));
}

// ---------------- arrangement.apply ----------------

ToolOutcome apply(const Json& a, ToolContext& ctx) {
    auto target = resolveTarget(a, ctx);
    if (!target.ok()) return fail(target.error());
    const mgl::Project base = *target.value().project;
    mgl::Transaction tx;
    tx.baseRevision = a["base_revision"].asString();
    std::set<std::string> declared;
    const auto& list = a["changes"].asArray();
    for (std::size_t i = 0; i < list.size(); ++i) {
        const Json& c = list[i];
        const std::string path = "/changes/" + std::to_string(i);
        mgl::TxOp op;
        op.kind = mgl::TxOpKind::AdjustTrack;
        // MG-3591 (FR-006): a name or "id:<n>"; a shared name is refused, never the first match.
        const auto trackRef = resolvePlanTrackRef(base.score, base.plan, c["track"].asString());
        if (!trackRef.ok()) return fail(trackRef.error().code, trackRef.error().message, path + "/track");
        op.track = trackRef.value();
        if (!declared.insert(op.track).second) return fail("mcp.arrangement.duplicate_track", "track '" + op.track + "' appears twice", path + "/track");
        if (c.contains("mute")) op.mute = c["mute"].asBool();
        if (c.contains("program")) op.program = static_cast<int>(c["program"].asInt());
        if (c.contains("channel")) op.channel = static_cast<int>(c["channel"].asInt());
        if (c.contains("transpose")) op.transpose = static_cast<int>(c["transpose"].asInt());
        if (c.contains("velocity_offset")) op.velocityOffset = static_cast<int>(c["velocity_offset"].asInt());
        if (!op.mute && !op.program && !op.channel && !op.transpose && !op.velocityOffset)
            return fail("mcp.arrangement.empty_change", "change " + std::to_string(i) + " sets nothing", path);
        tx.ops.push_back(op);
    }
    const std::string sid = a["session_id"].asString();
    auto c = ctx.workspace->createCandidate(sid, a["project_id"].asString(), tx, a["candidate_id"].asString(""));
    if (!c.ok()) return fail(c.error());
    const Candidate& cand = *c.value();
    // change scope (FR-006): every undeclared part, the sections, chords and meters must be identical
    const Composition& b = base.score;
    const Composition& n = cand.project.score;
    std::vector<std::string> outside, changed, unchanged;
    bool structure = b.tracks.size() == n.tracks.size() && b.sections == n.sections && b.chords.size() == n.chords.size() &&
                     b.timeMap.meters().size() == n.timeMap.meters().size();
    for (std::size_t i = 0; structure && i < b.chords.size(); ++i)
        structure = b.chords[i].start == n.chords[i].start && b.chords[i].duration == n.chords[i].duration && b.chords[i].symbol == n.chords[i].symbol;
    for (std::size_t i = 0; structure && i < b.timeMap.meters().size(); ++i)
        structure = b.timeMap.meters()[i].bar == n.timeMap.meters()[i].bar && b.timeMap.meters()[i].numerator == n.timeMap.meters()[i].numerator &&
                    b.timeMap.meters()[i].denominator == n.timeMap.meters()[i].denominator;
    const ai::SentTrackNames names(b);  // MG-3551: the answer names tracks as score.summary does
    for (std::size_t i = 0; structure && i < b.tracks.size(); ++i) {
        const bool same = b.tracks[i] == n.tracks[i];
        if (declared.count(b.tracks[i].name)) (same ? unchanged : changed).push_back(names.at(i));
        else if (same) unchanged.push_back(names.at(i));
        else outside.push_back(names.at(i));
    }
    if (!structure || !outside.empty()) {
        const std::string cid = cand.id;
        (void)ctx.workspace->discardCandidate(sid, cid);
        return fail("mcp.arrangement.scope", "the candidate changed material outside the declared parts; it was discarded");
    }
    std::sort(changed.begin(), changed.end());
    std::sort(unchanged.begin(), unchanged.end());
    auto arr = [](const std::vector<std::string>& v) {
        JsonArray x;
        for (const auto& s : v) x.emplace_back(clip(s, 128));
        return Json(std::move(x));
    };
    Json r = Json::object();
    r["candidate_id"] = Json(cand.id);
    r["project_id"] = Json(cand.projectId);
    r["base_revision"] = Json(cand.baseRevision);
    r["revision"] = Json(cand.revision);
    r["notes_modified"] = Json(static_cast<std::int64_t>(cand.diff.notesModified.size()));
    Json scope = Json::object();
    scope["declared"] = arr(std::vector<std::string>(declared.begin(), declared.end()));
    scope["changed"] = arr(changed);
    scope["unchanged"] = arr(unchanged);
    r["scope"] = std::move(scope);
    Json prov = Json::object();
    prov["tool"] = Json("arrangement.apply");
    prov["tool_version"] = Json(kToolVersion);
    prov["transaction"] = Json(clip(mgl::transactionToJson(tx).dump(), 8192));
    r["provenance"] = std::move(prov);
    return ok(std::move(r));
}

}  // namespace

void registerArrangementTools(ToolRegistry& r) {
    const char* readOnly = " Read only: the project and its candidates are unchanged.";
    addTool(r, "arrangement.roles", "Inspect part roles and registers",
            std::string("Lists every part of an opened project (or candidate) with its role, asked engine, note count, pitch range, the expected "
                        "register (orchestration lane) of its role and the number of notes outside it, plus the distinct roles present; "
                        "drums and percussion have no lane.") + readOnly,
            targetSchema(),
            parse(R"({"type":"object","required":["revision","parts","roles","role_count"],"properties":{"revision":{"type":"string"},
              "role_count":{"type":"integer","minimum":0},"roles":{"type":"array","items":{"type":"string"}},
              "parts":{"type":"array","items":{"type":"object","required":["index","name","role","engine","notes","out_of_lane","muted","locked"],"properties":{
                "lane":{"type":"object","description":"expected register of the role; absent for drums and percussion"},
                "index":{"type":"integer"},"name":{"type":"string"},"role":{"type":"string"},"engine":{"type":"string"},"notes":{"type":"integer","minimum":0},
                "low":{"type":"integer"},"high":{"type":"integer"},"out_of_lane":{"type":"integer","minimum":0},"muted":{"type":"boolean"},"locked":{"type":"boolean"}}}}}})"),
            {"score.read"}, SideEffect::ReadOnly, roles);
    Json din = targetSchema();
    din["properties"]["offset"] = offsetSchema();
    din["properties"]["limit"] = limitSchema(64, 32);
    addTool(r, "arrangement.density", "Measure density per section",
            std::string("For each section of an opened project (or candidate), a page of: bar range, beats, energy target and per part the "
                        "onsets starting in the section and onsets per beat, plus the roles active in the section.") + readOnly,
            std::move(din),
            pageOutputSchema(parse(R"({"type":"object","required":["label","start_bar","end_bar","bars","beats","parts","active_roles"],"properties":{
              "label":{"type":"string"},"start_bar":{"type":"integer"},"end_bar":{"type":"integer"},"bars":{"type":"integer"},"beats":{"type":"integer"},
              "parts":{"type":"array","items":{"type":"object","required":["name","role","notes","notes_per_beat"],"properties":{"name":{"type":"string"},
                "role":{"type":"string"},"notes":{"type":"integer","minimum":0},"notes_per_beat":{"type":"number","minimum":0}}}},
              "active_roles":{"type":"array","items":{"type":"string"}}}})"),
                             {{"revision", parse(R"({"type":"string"})")}}),
            {"score.read"}, SideEffect::ReadOnly, density);
    addTool(r, "arrangement.orchestrate", "Preview an orchestration pass",
            std::string("Runs the orchestration pass (octave moves into role registers, thinning beyond each role's density budget, clash "
                        "resolution between parts) on a copy of the unlocked parts and reports per part the pitches moved and notes thinned, "
                        "the parts skipped because they are locked, and clashes before and after. Preview only.") + readOnly,
            targetSchema(),
            parse(R"({"type":"object","required":["revision","parts","skipped_locked","changes","clashes_before","clashes_after"],"properties":{
              "revision":{"type":"string"},"changes":{"type":"integer","minimum":0},"clashes_before":{"type":"integer","minimum":0},
              "clashes_after":{"type":"integer","minimum":0},"skipped_locked":{"type":"array","items":{"type":"string"}},
              "parts":{"type":"array","items":{"type":"object","required":["name","role","pitches_moved","notes_thinned"],"properties":{
                "name":{"type":"string"},"role":{"type":"string"},"pitches_moved":{"type":"integer","minimum":0},"notes_thinned":{"type":"integer","minimum":0}}}}}})"),
            {"score.read"}, SideEffect::ReadOnly, orchestratePreview);
    addTool(r, "arrangement.templates", "List arrangement templates",
            "Pages through the arrangement template catalog (generic form conventions): id, name, family, aliases, meter, nominal tempo, "
            "section count, total bars and duration in minutes; optionally filtered by family. Read only.",
            objectSchema({{"family", enumSchema(familyNames(), "template family")}, {"offset", offsetSchema()}, {"limit", limitSchema(50, 20)}}, {}),
            pageOutputSchema(parse(R"({"type":"object","required":["id","name","family","aliases","meter","tempo","sections","total_bars","minutes"],"properties":{
              "id":{"type":"string"},"name":{"type":"string"},"family":{"type":"string"},"aliases":{"type":"array","items":{"type":"string"}},
              "meter":{"type":"object"},"tempo":{"type":"number"},"sections":{"type":"integer"},"total_bars":{"type":"integer"},"minutes":{"type":"number"}}})")),
            {"catalog.read"}, SideEffect::ReadOnly, templates);
    addTool(r, "arrangement.sections", "Expand a section plan",
            "Expands an arrangement template (id or alias) or a custom section list \"label:bars:energy:ROLES,...\" (role letters D B K C "
            "P S A G L W R X) into sections with 1-based inclusive bar ranges, energy and the roles that play (empty = all roles), with "
            "total bars, beats and duration at the tempo. Read only.",
            objectSchema({{"template", stringSchema(1, 64, "template id or alias (see arrangement.templates)")},
                          {"spec", stringSchema(1, 2048, "custom sections label:bars:energy:ROLES separated by commas")},
                          {"tempo", numberSchema(40, 200, "quarter-note BPM for the duration (default the template tempo)")}},
                         {}),
            parse(R"({"type":"object","required":["source","sections","total_bars","beats","tempo","minutes","meter"],"properties":{
              "source":{"type":"string"},"total_bars":{"type":"integer"},"beats":{"type":"number"},"tempo":{"type":"number"},"minutes":{"type":"number"},
              "meter":{"type":"object"},"sections":{"type":"array","items":{"type":"object","required":["label","type","start_bar","end_bar","bars","energy","roles"],
                "properties":{"label":{"type":"string"},"type":{"type":"string"},"start_bar":{"type":"integer"},"end_bar":{"type":"integer"},
                "bars":{"type":"integer"},"energy":{"type":"number"},"roles":{"type":"array","items":{"type":"string"}}}}}}})"),
            {"catalog.read"}, SideEffect::ReadOnly, sections);
    Json tin = objectSchema({{"kind", enumSchema({"fill", "pickup", "riser", "bridge"}, "transition kind (default fill)")},
                             {"boundary_bar", intSchema(2, 1001, "1-based bar on which the next section starts (default start_bar + bars)")},
                             {"window_beats", intSchema(1, 16, "transition length in beats before the boundary (default 4)")},
                             {"next_key", keySchema()}},
                            {});
    addContextProperties(tin, false);
    addTool(r, "arrangement.transition", "Generate a section transition",
            "Generates a transition (drum fill, melodic pickup into the next key, riser, or a dominant bridge chord of the next key) over "
            "the window_beats beats that end exactly at the boundary bar; every event lies inside the reported window. Deterministic; "
            "changes nothing.",
            std::move(tin),
            [] {
                Json s = parse(R"({"type":"object","required":["notes","window","dropped","provenance"],"properties":{
                  "window":{"type":"object","required":["start_tick","end_tick"],"properties":{"start_tick":{"type":"integer"},"end_tick":{"type":"integer"}}},
                  "dropped":{"type":"integer","minimum":0},"provenance":{"type":"object"}}})");
                Json notes = Json::object();
                notes["type"] = Json("array");
                notes["items"] = noteItemSchema();
                s["properties"]["notes"] = std::move(notes);
                return s;
            }(),
            {"catalog.read"}, SideEffect::ReadOnly, transition);

    Json change = objectSchema({{"track", laneRefSchema("part (track) name in the plan")}, {"mute", parse(R"({"type":"boolean"})")},
                                {"program", intSchema(0, 127, "General MIDI program")}, {"channel", intSchema(1, 16, "MIDI channel (1-based)")},
                                {"transpose", intSchema(-48, 48, "semitones applied to the part's unlocked notes")},
                                {"velocity_offset", intSchema(-126, 126, "added to unlocked note velocities (result clamped 1..127)")}},
                               {"track"});
    Json changes = Json::object();
    changes["type"] = Json("array");
    changes["minItems"] = Json(1);
    changes["maxItems"] = Json(static_cast<std::int64_t>(kMaxChanges));
    changes["items"] = std::move(change);
    Json ain = targetSchema();
    ain["properties"]["base_revision"] = parse(kRevisionSchema);
    ain["properties"]["changes"] = std::move(changes);
    ain["required"].push(Json("base_revision"));
    ain["required"].push(Json("changes"));
    addTool(r, "arrangement.apply", "Change part settings as a scoped candidate",
            "Changes settings of named parts (mute, program, channel, transposition, velocity offset) of an opened project (or one of its "
            "candidates) as one temporary candidate through an MGL transaction: locked parts are refused and the base revision must match. "
            "The change scope is verified: only the named parts may differ and sections, chords and meters must be identical, otherwise "
            "the candidate is discarded. Neither the project nor any file is changed.",
            std::move(ain),
            parse(R"({"type":"object","required":["candidate_id","project_id","base_revision","revision","notes_modified","scope","provenance"],"properties":{
              "candidate_id":{"type":"string","pattern":"^c_[0-9a-f]{32}$"},"project_id":{"type":"string"},"base_revision":{"type":"string"},"revision":{"type":"string"},
              "notes_modified":{"type":"integer","minimum":0},
              "scope":{"type":"object","required":["declared","changed","unchanged"],"properties":{"declared":{"type":"array","items":{"type":"string"}},
                "changed":{"type":"array","items":{"type":"string"}},"unchanged":{"type":"array","items":{"type":"string"}}}},
              "provenance":{"type":"object"}}})"),
            {"candidate.write", "score.read"}, SideEffect::CandidateWrite, apply);
}

}  // namespace mg::mcp
