// MG-187 generator tools (contract: specs/187-mg-187-generator-tools/contracts/generator-tools.md).
// generator.describe / generator.run expose every registered strategy; five typed convenience tools restrict the strategy to a
// part's roles; generator.apply regenerates a track region of an opened project as a workspace candidate through an MGL
// transaction (adjust_track engine + regenerate_phrase seed), so locks and the base revision are enforced by the transaction
// engine and nothing is written to disk. Every run reports provenance (strategy, version, seed, substream, parameters used,
// method origin, context, fingerprint).
#include "midigenesis/generators/performance_edit.h"
#include <algorithm>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/catalog_metadata.h"
#include "midigenesis/generators/control_response.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/expression_generation.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/transaction.h"
#include "../music_context.h"
#include "tool_support.h"
#include "performance_policy_schema.h"

namespace mg::mcp {

namespace {

using namespace support;
using namespace music;

constexpr int kToolVersion = 1;

// The generator strategy registry (the process-wide gen::GeneratorRegistry::builtin() singleton); not the MCP
// ToolRegistry the server dispatches through.
const gen::GeneratorRegistry& registry() { return gen::GeneratorRegistry::builtin(); }

Json strategyIdSchema() { return stringSchema(1, 64, "registered strategy id (see engines.search)", "^[a-z][a-z0-9_]{0,63}$"); }

Json paramsSchema() {
    Json item = objectSchema({{"name", stringSchema(1, 32, "parameter name (see generator.describe)", "^[a-z][a-z0-9_]{0,31}$")},
                              {"value", numberSchema(-1e9, 1e9, "value within the declared range")}},
                             {"name", "value"});
    Json s = Json::object();
    s["type"] = Json("array");
    s["maxItems"] = Json(32);
    s["items"] = std::move(item);
    s["description"] = Json("parameter values; omitted parameters use their declared defaults");
    return s;
}

Json runInputSchema(Json strategy, bool strategyRequired, bool withRole) {
    Json s = objectSchema({{"strategy", std::move(strategy)}, {"seed", seedSchema()}, {"params", paramsSchema()}}, {"seed"});
    if (strategyRequired) s["required"].push(Json("strategy"));
    addContextProperties(s, withRole);
    // MG-1544 (lead 2026-12-12 21:23: off by default): true repairs a stuck pad or bass line; one_note_riff keeps an
    // intended one-note line.
    s["properties"]["guard_pad_bass"] = parse(R"js({"type":"boolean","description":
      "repair a stuck pad or bass line (one pitch held over 4 bars, or one pitch over 8 bars); sustained engines (drones, pedals) are left alone and a pad is judged by its whole chord (MG-1544; default false)"})js");
    s["properties"]["one_note_riff"] = parse(R"js({"type":"boolean","description":
      "with guard_pad_bass: this part's one-note line is intended (a riff), so the guard leaves it alone (MG-1544; default false)"})js");
    return s;
}

Json provenanceSchema() {
    return parse(R"({"type":"object","required":["tool","tool_version","strategy","version","category","seed","substream","params","method_origin","context","fingerprint"],
      "properties":{"tool":{"type":"string"},"tool_version":{"type":"integer"},"strategy":{"type":"string"},"version":{"type":"integer","minimum":1},
      "category":{"type":"string"},"seed":{"type":"integer","minimum":0},"substream":{"type":"string"},"params":{"type":"object"},
      "method_origin":{"type":"string","maxLength":512},"context":{"type":"object"},
      "fingerprint":{"type":"string","pattern":"^[0-9a-f]{64}$"}}})");
}

Json runOutputSchema() {
    Json s = parse(R"({"type":"object","required":["notes","note_count","provenance"],"properties":{"note_count":{"type":"integer","minimum":0}}})");
    Json notes = Json::object();
    notes["type"] = Json("array");
    notes["items"] = noteItemSchema();
    s["properties"]["notes"] = std::move(notes);
    s["properties"]["provenance"] = provenanceSchema();
    // Optional provenance for supplied-note edits. Keep the run family on one output schema.
    s["properties"]["input_policy"]=performancePolicySchema(true);
    s["properties"]["original_indices"]=parse(R"({"type":"array","maxItems":4096,"items":{"type":"integer","minimum":1,"maximum":4096}})");
    s["properties"]["omissions"]=parse(R"({"type":"array","maxItems":4096,"items":{"type":"object"}})");

    // MG-1544: present only when guard_pad_bass repaired the line (1-based bar of each finding, its pitch and code).
    s["properties"]["pad_bass_repairs"] = parse(R"({"type":"array","maxItems":4096,"items":{"type":"object","required":["bar","pitch","reason"],
      "properties":{"bar":{"type":"integer","minimum":1},"pitch":{"type":"integer","minimum":0,"maximum":127},
      "reason":{"type":"string","enum":["pad_bass.long_run","pad_bass.single_pitch_window"]}}}})");
    // MG-1536: present only when generator.run shapes given notes with `controls`.
    s["properties"]["tempo_map"] = parse(R"({"type":"array","maxItems":4096,"items":{"type":"object","required":["tick","micros_per_quarter","bpm"],
      "properties":{"tick":{"type":"integer","minimum":0},"micros_per_quarter":{"type":"integer","minimum":1},"bpm":{"type":"number"}}}})");
    s["properties"]["control_changes"] = parse(R"({"type":"array","maxItems":16384,"items":{"type":"object","required":["tick","controller","value"],
      "properties":{"tick":{"type":"integer","minimum":0},"controller":{"type":"integer","minimum":0,"maximum":127},
      "value":{"type":"integer","minimum":0,"maximum":127}}}})");
    return s;
}

bool serves(const gen::StrategyInfo& s, TrackRole r) { return std::find(s.roles.begin(), s.roles.end(), r) != s.roles.end(); }

ToolOutcome registryFailure(const Error& e) {
    const bool param = e.code == "registry.unknown_param" || e.code == "registry.param_range" || e.code == "registry.param_integer";
    const bool strategy = e.code == "registry.unknown" || e.code == "registry.disabled";
    return errorOutcome(e.code + ": " + e.message, param ? "/params" : strategy ? "/strategy" : "");
}

// Shared run path. `roles` (convenience tools) restricts and chooses the role; otherwise args["role"] or the first role.
ToolOutcome runStrategy(const std::string& tool, const std::string& id, const Json& a, const std::vector<TrackRole>& roles) {
    auto info = registry().info(id);
    if (!info.ok()) return registryFailure(info.error());
    const gen::StrategyInfo& s = info.value();
    TrackRole role = s.roles.empty() ? TrackRole::Lead : s.roles.front();
    for (auto r : roles)
        if (serves(s, r)) { role = r; break; }
    if (a.contains("role")) role = roleFromName(a["role"].asString()).value();
    BuiltContext bc;
    if (auto e = buildContext(a, role, bc)) return contextFailure(*e);
    std::map<std::string, double> given;
    for (const auto& p : a["params"].isArray() ? a["params"].asArray() : JsonArray{}) {
        if (!given.emplace(p["name"].asString(), p["value"].asDouble()).second)
            return fail("mcp.generator.duplicate_param", "parameter '" + p["name"].asString() + "' is given twice", "/params");
    }
    for (const auto& [name, value] : given) {  // MG-621: whole-number parameters refuse fractions (no silent truncation)
        auto spec = std::find_if(s.params.begin(), s.params.end(), [&](const gen::ParamSpec& p) { return p.name == name; });
        if (spec == s.params.end()) continue;  // unknown names are reported by the registry
        if (auto st = gen::checkParamValue(*spec, value); !st && st.error().code == "registry.param_integer") return registryFailure(st.error());
    }
    bc.input.params = given;
    const std::uint64_t seed = static_cast<std::uint64_t>(a["seed"].asInt());
    // MG-1539: follow_chords runs a lead engine in chord-following mode (gen::runFollowingChords); other engines are
    // refused, never silently run plain. Without it the route is unchanged.
    const bool follow = a["follow_chords"].asBool(false);
    if (follow && !gen::isLeadEngine(s))
        return fail("mcp.generator.not_lead_engine", "follow_chords needs a lead engine; " + s.id + " has no Lead role", "/follow_chords");
    if (follow)
        for (const auto& p : s.params)
            if (p.name == "chord_snap") given["chord_snap"] = 1.0;  // reported as used
    // MG-1536: shape_notes gives the notes of an existing part; an expression strategy (ex_*) shapes them (velocity,
    // timing, duration, articulation). Optional input_policy acts on existing events first. `controls`
    // (opt-in, only with shape_notes) adds the strategy's tempo map, sustain pedal and expression controller.
    const bool shaping = a.contains("shape_notes");
    const bool corrected = a.contains("input_policy");
    if (corrected && (!shaping || a.contains("controls")))
        return fail("mcp.generator.input_policy","Use supplied shape_notes without generated controls","/input_policy");
    gen::InputEdits edits;
    if (a.contains("controls") && !shaping)
        return fail("mcp.generator.controls_need_notes", "controls shapes given notes; pass shape_notes", "/controls");
    if (shaping && follow)
        return fail("mcp.generator.shape_follow", "Supplied pitches cannot follow new chords", "/follow_chords");
    if (shaping && !s.id.starts_with("ex_") && a.contains("controls"))
        return fail("mcp.generator.controls_expression_only", "Only expression editors accept controller options", "/controls");
    if (shaping && !gen::performanceEditor(s.id))
        return fail("mcp.generator.not_expression_strategy", "shape_notes needs a performance editor; " + s.id + " draws its own line",
                    "/shape_notes");
    std::vector<Note> given_notes;
    if (shaping) {
        const auto& list = a["shape_notes"].asArray();
        const Tick t0 = bc.input.ctx.barTick(bc.input.startBar), t1 = bc.input.ctx.barTick(bc.input.startBar + bc.input.bars);
        for (std::size_t i = 0; i < list.size(); ++i) {
            Note n;
            n.id = static_cast<StableId>(i + 1);
            n.start = list[i]["start"].asInt();
            n.duration = list[i]["duration"].asInt();
            n.pitch = static_cast<int>(list[i]["pitch"].asInt());
            n.velocity = static_cast<int>(list[i]["velocity"].asInt(90));
            if (n.start < t0 || n.start >= t1)
                return fail("mcp.generator.span", "note " + std::to_string(i) + " starts outside the bar span", "/shape_notes/" + std::to_string(i));
            given_notes.push_back(n);
        }
    }
    auto shapeNotes = [&]() -> Result<std::vector<Note>> {
        RandomStream rng(seed);
        if (!corrected) return registry().edit(s.id, given_notes, bc.input, rng);
        edits.rules=a["input_policy"];
        edits.declaredKey=a.contains("key");
        edits.percussion=role==TrackRole::Drums || role==TrackRole::Percussion ||
                         gen::percussionEditor(id);
        return gen::editPerformance(registry(),s.id,given_notes,bc.input,rng,&edits);
    };
    auto notes = shaping ? shapeNotes()
                 : follow ? gen::runFollowingChords(registry(), id, bc.input, RandomStream(seed))
                          : registry().run(id, bc.input, RandomStream(seed));
    if (!notes.ok()) return shaping ? fail(notes.error().code, notes.error().message, "/shape_notes") : registryFailure(notes.error());
    gen::ex::ExpressionControls ec;
    if (shaping && a.contains("controls")) {
        gen::ex::ExpressionControlOptions o;
        o.tempo = a["controls"]["tempo_map"].asBool(false);
        o.pedal = a["controls"]["pedal"].asBool(false);
        o.expression = a["controls"]["expression"].asBool(false);
        // With a tempo map the timing is carried by the tempo: the notes keep the given timing (lead 2026-12-12).
        if (o.tempo && gen::ex::shapesTime(s.id)) notes = gen::ex::keepTiming(notes.value(), given_notes);
        auto got = gen::ex::expressionControls(s.id, notes.value(), bc.input, o);
        if (!got.ok()) return fail(got.error().code, got.error().message, "/controls");
        ec = std::move(got).value();
    }
    // MG-1544 (opt-in): the same pad and bass guard as the song builder, for Pad and Bass roles; sustained engines,
    // shaped notes and an intended one-note riff are left alone; a pad is judged by its whole chord. Each repair is listed.
    JsonArray padBassRepairs;
    if (!shaping && a["guard_pad_bass"].asBool(false) && !a["one_note_riff"].asBool(false) &&
        (bc.input.role == TrackRole::Pad || bc.input.role == TrackRole::Bass) && !s.sustained) {
        const bool wholeChord = bc.input.role == TrackRole::Pad;
        const auto found = gen::padBassFindings(notes.value(), bc.input.ctx.timeMap, bc.input.startBar, bc.input.bars, wholeChord);
        if (!found.empty()) {
            notes = gen::guardPadBassLine(std::move(notes).value(), bc.input.ctx, bc.input.startBar, bc.input.bars, bc.input.low, bc.input.high, wholeChord);
            for (const auto& f : found) {
                Json e = Json::object();
                e["bar"] = Json(f.bar + 1);
                e["pitch"] = Json(f.pitch);
                e["reason"] = Json(f.code);
                padBassRepairs.push_back(std::move(e));
            }
        }
    }
    if (notes.value().size() > kMaxGeneratedNotes)
        return fail("mcp.generator.too_many_notes", "the strategy produced " + std::to_string(notes.value().size()) + " notes (limit " +
                                                        std::to_string(kMaxGeneratedNotes) + "); request fewer bars");
    Json prov = Json::object();
    prov["tool"] = Json(tool);
    prov["tool_version"] = Json(kToolVersion);
    prov["strategy"] = Json(s.id);
    prov["version"] = Json(s.version);
    prov["category"] = Json(s.category);
    prov["seed"] = Json(static_cast<std::int64_t>(seed));
    prov["substream"] = Json(s.id);
    Json params = Json::object();
    for (const auto& p : s.params) params[p.name] = Json(given.count(p.name) ? given.at(p.name) : p.def);
    prov["params"] = std::move(params);
    prov["method_origin"] = Json(clip(s.provenance));
    prov["context"] = bc.summary;
    prov["fingerprint"] = Json(gen::catalogFingerprint(notes.value()));
    if (follow) prov["follow_chords"] = Json(true);
    if (shaping) prov["shaped_notes"] = Json(static_cast<std::int64_t>(given_notes.size()));
    Json r = Json::object();
    r["notes"] = notesJson(notes.value(), bc.input.ctx.timeMap);
    if (corrected) {
        Json ids=Json::array();
        for (const auto& n:notes.value()) ids.push(n.id);
        r["original_indices"]=ids;
        r["omissions"]=std::move(edits.omissions);
        r["input_policy"]=edits.rules;
    }
    if (!padBassRepairs.empty()) r["pad_bass_repairs"] = Json(std::move(padBassRepairs));  // MG-1544: only when repaired
    if (shaping && a.contains("controls")) {
        JsonArray tempo, controls;
        for (const auto& t : ec.tempos) {
            Json e = Json::object();
            e["tick"] = Json(static_cast<std::int64_t>(t.tick));
            e["micros_per_quarter"] = Json(static_cast<std::int64_t>(t.microsPerQuarter));
            e["bpm"] = Json(t.bpm());
            tempo.push_back(std::move(e));
        }
        for (const auto& c : ec.controls) {
            Json e = Json::object();
            e["tick"] = Json(static_cast<std::int64_t>(c.tick));
            e["controller"] = Json(static_cast<std::int64_t>(c.a));
            e["value"] = Json(static_cast<std::int64_t>(c.b));
            controls.push_back(std::move(e));
        }
        r["tempo_map"] = Json(std::move(tempo));
        r["control_changes"] = Json(std::move(controls));
    }
    r["note_count"] = Json(static_cast<std::int64_t>(notes.value().size()));
    r["provenance"] = std::move(prov);
    return ok(std::move(r));
}

ToolOutcome describe(const Json& a, ToolContext&) {
    auto info = registry().info(a["strategy"].asString());
    if (!info.ok()) return registryFailure(info.error());
    const gen::StrategyInfo& s = info.value();
    Json r = Json::object();
    r["id"] = Json(s.id);
    r["name"] = Json(clip(s.name, 128));
    r["version"] = Json(s.version);
    r["category"] = Json(s.category);
    JsonArray roles, params;
    for (auto x : s.roles) roles.emplace_back(roleName(x));
    for (const auto& p : s.params) {
        Json e = Json::object();
        e["name"] = Json(p.name);
        e["min"] = Json(p.min);
        e["max"] = Json(p.max);
        e["default"] = Json(p.def);
        e["description"] = Json(clip(p.description));
        params.push_back(std::move(e));
    }
    r["roles"] = Json(std::move(roles));
    r["params"] = Json(std::move(params));
    r["description"] = Json(clip(s.description));
    r["method_origin"] = Json(clip(s.provenance));
    r["enabled"] = Json(registry().enabled(s.id));
    r["accepts_shape_notes"] = Json(gen::performanceEditor(s.id));
    if (a["metadata_only"].asBool()) {
        if (const auto* editor = gen::editorFor(s.id)) {
            r["edit_fields"] = Json(editor->fields);
            r["edit_effect"] = Json(editor->effect);
            r["edit_constraint"] = Json(editor->constraint);
        }
        if (a.contains("control") || a.contains("chord_response") || a.contains("values") ||
            a.contains("declares") || a.contains("chord_shift"))
            return fail("mcp.generator.metadata_only", "Metadata queries cannot request probes", "/metadata_only");
        return ok(std::move(r));
    }
    // MG-1543: a sentence when the seed does not matter (declared, or measured on the catalog fixture); absent otherwise.
    if (const std::string note = gen::seedIndependenceNote(registry(), s); !note.empty()) r["seed_note"] = Json(clip(note));
    // MG-1545 (opt-in): what a control really does, and whether the engine follows a change of harmony, measured on
    // the catalog fixture input with the catalog seed.
    if (a.contains("control")) {
        std::vector<double> values;
        for (const auto& v : a["values"].isArray() ? a["values"].asArray() : JsonArray{}) values.push_back(v.asDouble());
        std::set<std::string> declared = a.contains("declares") ? std::set<std::string>{}
                                                                  : gen::declaredControlEffects(s.id, a["control"].asString());
        for (const auto& d : a["declares"].isArray() ? a["declares"].asArray() : JsonArray{}) declared.insert(d.asString());
        auto rep = gen::controlResponse(registry(), s.id, gen::catalogFixtureInput(s), a["control"].asString(), values, declared,
                                        gen::kCatalogFixtureSeed);
        if (!rep.ok()) return fail(rep.error().code, rep.error().message, "/control");
        r["control_response"] = gen::controlResponseJson(rep.value());
    }
    if (a["chord_response"].asBool(false)) {
        const int shift = static_cast<int>(a["chord_shift"].asInt(2));
        auto cr = gen::chordResponsiveness(registry(), s.id, gen::catalogFixtureInput(s), shift, gen::kCatalogFixtureSeed);
        if (!cr.ok()) return fail(cr.error().code, cr.error().message, "/chord_response");
        r["chord_response"] = gen::chordResponsivenessJson(cr.value(), shift);
    }
    return ok(std::move(r));
}

// ---------------- generator.apply ----------------

struct Span { std::string name; int first; int last; };  // MGL bars, inclusive

std::vector<Span> sectionSpans(const mgl::Document& d) {
    std::vector<Span> out;
    int bar = 1;
    for (const auto& s : d.sections) {
        out.push_back({s.name, bar, bar + s.bars - 1});
        bar += s.bars;
    }
    return out;
}

// One reroll asked with these arguments, checked and ready to be stored (generator.apply) or only told (generator.preview).
struct Reroll {
    gen::StrategyInfo info;
    std::string track;
    Target target;
    bool byContext = false;
    edit::RegenSpec spec;      // byContext: the library's selective regeneration, run on a copy
    edit::RegenReport report;
    mgl::Project result;
    std::string replay;
    mgl::Transaction tx;       // otherwise the plan transaction, not run yet
};

// Every check that comes before a candidate is made; the refusal, or nothing when `r` is ready.
std::optional<ToolOutcome> prepareReroll(const Json& a, ToolContext& ctx, Reroll& r) {
    const std::string strategy = a["strategy"].asString();
    auto info = registry().info(strategy);
    if (!info.ok()) return registryFailure(info.error());
    const bool hasSection = a.contains("section");
    const bool hasBars = a.contains("from_bar") || a.contains("to_bar");
    if (hasSection == hasBars) return fail("mcp.generator.region", "give either section or from_bar and to_bar", "/section");
    if (hasBars && (!a.contains("from_bar") || !a.contains("to_bar") || a["from_bar"].asInt() > a["to_bar"].asInt()))
        return fail("mcp.generator.region", "from_bar and to_bar are both required and from_bar <= to_bar", "/from_bar");
    auto target = resolveTarget(a, ctx);
    if (!target.ok()) return fail(target.error());
    const mgl::Document& plan = target.value().project->plan;
    // MG-3591 (FR-006): a name or "id:<n>"; a shared name is refused, never the first match.
    const auto trackRef = resolvePlanTrackRef(target.value().project->score, plan, a["track"].asString());
    if (!trackRef.ok()) return fail(trackRef.error().code, trackRef.error().message, "/track");
    const std::string track = trackRef.value();
    r.info = info.value();
    r.track = track;
    r.target = target.value();
    // Provenance must name the strategy actually used: refuse regions where a section override selects another engine.
    for (const auto& t : plan.tracks) {
        if (t.name != track) continue;
        for (const auto& sp : sectionSpans(plan)) {
            const bool inRegion = hasSection ? sp.name == a["section"].asString()
                                             : sp.first <= a["to_bar"].asInt() && sp.last >= a["from_bar"].asInt();
            if (!inRegion) continue;
            for (const auto& o : t.overrides)
                if (o.section == sp.name && !o.mute && o.engine && *o.engine != strategy)
                    return fail("mcp.generator.section_override", "track '" + track + "' uses engine '" + *o.engine + "' in section '" + sp.name +
                                                                      "'; choose a region outside it");
        }
    }
    // MG-3852: with `context` or `context_section` the region is regenerated by the library's selective regeneration
    // (MG-1061 context arm, MG-2208 chosen section) on a copy of the base score and stored as a candidate. The library's
    // refusals keep their code (regen.context_section, regen.context_required, regen.locked, ...). Without them: the plan
    // transaction below, as before.
    if (a["context"].asBool(false) || a.contains("context_section")) {
        if (a["base_revision"].asString() != target.value().revision)
            return fail("mcp.workspace.transaction_refused", "mgl.tx.stale_revision: base_revision is not the current revision; reload and retry", "/base_revision");
        if (a["one_note_riff"].asBool(false) && !a["guard_pad_bass"].asBool(false))
            return fail("mcp.generator.one_note_riff", "one_note_riff needs guard_pad_bass", "/one_note_riff");
        r.byContext = true;
        r.result = *target.value().project;
        edit::RegenSpec& spec = r.spec;
        for (const auto& t : r.result.score.tracks)
            if (t.name == track) {
                spec.tracks = {t.id};
                if (a["one_note_riff"].asBool(false)) spec.oneNoteRiff = {t.role};
            }
        if (spec.tracks.empty()) return fail("mcp.generator.track", "track '" + track + "' is not in the score", "/track");
        int first = 0, last = 0;  // 1-based, inclusive
        if (hasSection) {
            for (const auto& sp : sectionSpans(plan))
                if (sp.name == a["section"].asString()) { first = sp.first; last = sp.last; }
            if (first == 0) return fail("mcp.generator.region", "no section '" + a["section"].asString() + "' in the plan", "/section");
        } else {
            first = static_cast<int>(a["from_bar"].asInt());
            last = static_cast<int>(a["to_bar"].asInt());
        }
        spec.startBar = first - 1;
        spec.endBar = last;
        spec.seed = static_cast<std::uint64_t>(a["seed"].asInt());
        spec.strategy = strategy;
        spec.contextAware = a["context"].asBool(false);
        if (a.contains("context_section")) spec.contextSection = static_cast<int>(a["context_section"].asInt());
        if (a.contains("guard_pad_bass")) spec.guardPadBass = a["guard_pad_bass"].asBool();
        auto rep = edit::regenerateRegion(r.result.score, spec);
        if (!rep.ok()) return fail(rep.error().code, rep.error().message, a.contains("context_section") ? "/context_section" : "/context");
        Json replay = Json::object();
        for (const char* k : {"track", "strategy", "seed", "section", "from_bar", "to_bar", "context", "context_section", "guard_pad_bass", "one_note_riff"})
            if (a.contains(k)) replay[k] = a[k];
        r.report = std::move(rep).take();
        r.replay = replay.dump();
        return std::nullopt;
    }
    mgl::Transaction& tx = r.tx;
    tx.baseRevision = a["base_revision"].asString();
    mgl::TxOp adjust;
    adjust.kind = mgl::TxOpKind::AdjustTrack;
    adjust.track = track;
    adjust.engine = strategy;
    mgl::TxOp regen;
    regen.kind = mgl::TxOpKind::RegeneratePhrase;
    regen.track = track;
    regen.seed = static_cast<std::uint64_t>(a["seed"].asInt());
    if (hasSection) regen.section = a["section"].asString();
    else {
        regen.from = static_cast<int>(a["from_bar"].asInt());
        regen.to = static_cast<int>(a["to_bar"].asInt());
    }
    // adjust_track is op 0, so a locked track is refused there first: the message names adjust_track
    // ("mgl.tx.locked_track: adjust_track: ..."); regenerate_phrase then refuses a locked section and keeps locked
    // notes. The input candidate_id is the base candidate to start from; the result's candidate_id is the new one.
    tx.ops = {adjust, regen};
    if (a["one_note_riff"].asBool(false) && !a["guard_pad_bass"].asBool(false))
        return fail("mcp.generator.one_note_riff", "one_note_riff needs guard_pad_bass", "/one_note_riff");
    if (a.contains("guard_pad_bass")) {  // MG-1544: stored with the candidate, so candidates made from it keep it
        tx.guardPadBass = a["guard_pad_bass"].asBool();
        if (a["one_note_riff"].asBool(false) && *tx.guardPadBass)
            for (const auto& t : target.value().project->score.tracks)
                if (t.name == track) tx.oneNoteRiff = {t.role};
    }
    return std::nullopt;
}

ToolOutcome apply(const Json& a, ToolContext& ctx) {
    Reroll made;
    if (auto refused = prepareReroll(a, ctx, made)) return *refused;
    const std::string strategy = a["strategy"].asString();
    const std::string& track = made.track;
    const bool hasSection = a.contains("section"), hasBars = !hasSection;
    if (made.byContext) {
        const edit::RegenSpec& spec = made.spec;
        const edit::RegenReport& rep = made.report;
        auto c = ctx.workspace->storeCandidate(a["session_id"].asString(), a["project_id"].asString(), std::move(made.result),
                                               a["candidate_id"].asString(""), "generator.apply", made.replay);
        if (!c.ok()) return fail(c.error());
        const Candidate& cand = *c.value();
        Json r = Json::object();
        r["candidate_id"] = Json(cand.id);
        r["project_id"] = Json(cand.projectId);
        r["base_revision"] = Json(cand.baseRevision);
        r["revision"] = Json(cand.revision);
        r["notes_added"] = Json(static_cast<std::int64_t>(cand.diff.notesAdded.size()));
        r["notes_removed"] = Json(static_cast<std::int64_t>(cand.diff.notesRemoved.size()));
        r["notes_modified"] = Json(static_cast<std::int64_t>(cand.diff.notesModified.size()));
        addHeard(r, cand.notes);
        noteEngineSwaps(r, {});  // MG-4274: here the asked engine writes the region itself, or the call has failed above
        if (gen::padBassGuardOf(cand.project.score).on) r["pad_bass_repairs"] = gen::padBassRepairsJson(rep.padBassRepairs);
        Json prov = Json::object();
        prov["tool"] = Json("generator.apply");
        prov["tool_version"] = Json(kToolVersion);
        prov["strategy"] = Json(strategy);
        prov["version"] = Json(made.info.version);
        prov["seed"] = Json(static_cast<std::int64_t>(spec.seed));
        prov["track"] = Json(track);
        prov["section"] = Json(hasSection ? a["section"].asString() : std::string());
        prov["from_bar"] = Json(hasBars ? a["from_bar"].asInt() : std::int64_t{0});
        prov["to_bar"] = Json(hasBars ? a["to_bar"].asInt() : std::int64_t{0});
        prov["method_origin"] = Json(clip(made.info.provenance));
        prov["transaction"] = Json(std::string());
        prov["context"] = Json(spec.contextAware);
        if (spec.contextSection) {
            prov["context_section"] = Json(static_cast<std::int64_t>(rep.contextSection));
            Json window = Json::object();
            window["begin"] = Json(static_cast<std::int64_t>(rep.contextWindowBegin));
            window["end"] = Json(static_cast<std::int64_t>(rep.contextWindowEnd));
            prov["context_window"] = window;
        }
        r["provenance"] = std::move(prov);
        return ok(std::move(r));
    }
    const mgl::Transaction& tx = made.tx;
    auto c = ctx.workspace->createCandidate(a["session_id"].asString(), a["project_id"].asString(), tx, a["candidate_id"].asString(""));
    if (!c.ok()) return fail(c.error());
    const Candidate& cand = *c.value();
    Json r = Json::object();
    r["candidate_id"] = Json(cand.id);
    r["project_id"] = Json(cand.projectId);
    r["base_revision"] = Json(cand.baseRevision);
    r["revision"] = Json(cand.revision);
    r["notes_added"] = Json(static_cast<std::int64_t>(cand.diff.notesAdded.size()));
    r["notes_removed"] = Json(static_cast<std::int64_t>(cand.diff.notesRemoved.size()));
    r["notes_modified"] = Json(static_cast<std::int64_t>(cand.diff.notesModified.size()));
    addHeard(r, cand.notes);
    noteEngineSwaps(r, cand.engineSwaps);
    noteDroppedNotes(r, cand.droppedNotes);
    if (gen::padBassGuardOf(cand.project.score).on) r["pad_bass_repairs"] = gen::padBassRepairsJson(cand.padBassRepairs);  // MG-1544: only with the guard
    Json prov = Json::object();
    prov["tool"] = Json("generator.apply");
    prov["tool_version"] = Json(kToolVersion);
    prov["strategy"] = Json(strategy);
    prov["version"] = Json(made.info.version);
    prov["seed"] = a["seed"];
    prov["track"] = Json(track);
    prov["section"] = Json(hasSection ? a["section"].asString() : std::string());
    prov["from_bar"] = Json(hasBars ? a["from_bar"].asInt() : std::int64_t{0});
    prov["to_bar"] = Json(hasBars ? a["to_bar"].asInt() : std::int64_t{0});
    prov["method_origin"] = Json(clip(made.info.provenance));
    prov["transaction"] = Json(clip(mgl::transactionToJson(tx).dump(), 4096));
    r["provenance"] = std::move(prov);
    return ok(std::move(r));
}

// ---------------- generator.preview (MG-3026) ----------------

// A tool's answer gives every field one type, so the value stands in `value` (a number), `text` or `on`.
Json activeParameter(const std::string& name, Json value, const char* origin) {
    Json p = Json::object();
    p["name"] = Json(name);
    const char* field = value.isString() ? "text" : value.isBool() ? "on" : "value";
    p[field] = std::move(value);
    p["origin"] = Json(origin);
    return p;
}

// What the engine really receives for each setting it declares, in every section of the region where it plays. The plan route
// passes the plan's PARAM values (and a section's ENERGY to an engine with an `energy` setting, as mgl::compile does); the
// context route passes none, so the engine runs on its defaults. Settings that differ between sections get one entry each.
void addEngineSettings(const Json& a, const Reroll& r, const mgl::Document& plan, Json& out) {
    const auto timeline = mgl::buildTimeline(plan);
    if (!timeline.ok()) return;
    const auto arranged = mgl::compileArrangement(plan, *timeline.timeline);
    if (!arranged.ok()) return;
    const auto& sections = arranged.arrangement->sections;
    std::vector<const mgl::ArrangementCell*> cells;
    for (const auto& cell : arranged.arrangement->cells) {
        if (plan.tracks[cell.track].name != r.track || (!r.byContext && cell.engine.empty())) continue;
        const auto& s = sections[cell.section];
        if (a.contains("section") ? s.name == a["section"].asString() : s.startBar <= a["to_bar"].asInt() && s.startBar + s.bars > a["from_bar"].asInt())
            cells.push_back(&cell);
    }
    const auto declares = [&](const char* name) {
        return std::any_of(r.info.params.begin(), r.info.params.end(), [&](const auto& p) { return p.name == name; });
    };
    // One entry for the region when every section has the same value, else one per section.
    const auto add = [&](const std::function<std::optional<Json>(const mgl::ArrangementCell&)>& of) {
        std::vector<std::pair<std::string, Json>> entries;
        for (const mgl::ArrangementCell* cell : cells)
            if (auto e = of(*cell)) entries.emplace_back(sections[cell->section].name, std::move(*e));
        const bool same = entries.size() == cells.size() && std::all_of(entries.begin(), entries.end(), [&](const auto& e) { return e.second.dump() == entries.front().second.dump(); });
        for (auto& [section, e] : entries) {
            if (!same) e["section"] = Json(section);
            out.push(std::move(e));
            if (same) break;
        }
    };
    if (r.byContext && cells.empty()) {  // no section of the plan covers the region: the engine still runs on its defaults
        for (const auto& p : r.info.params) out.push(activeParameter("settings." + p.name, Json(p.def), "default"));
        return;
    }
    if (!r.byContext) {
        add([&](const mgl::ArrangementCell& cell) -> std::optional<Json> {  // a section's own ENGINE plays there, not the strategy
            if (cell.engine == r.info.id) return std::nullopt;
            return activeParameter("section_engine", Json(cell.engine), "recorded");
        });
        add([&](const mgl::ArrangementCell& cell) -> std::optional<Json> {
            if (!cell.density) return std::nullopt;
            return activeParameter("density", Json(*cell.density), "recorded");
        });
        add([&](const mgl::ArrangementCell& cell) -> std::optional<Json> {
            if (!cell.variation) return std::nullopt;
            return activeParameter("variation", Json(*cell.variation), "recorded");
        });
        for (const char* name : {mgl::kDensityModeParam, mgl::kEnergyEntryParam})
            add([&](const mgl::ArrangementCell& cell) -> std::optional<Json> {
                const auto v = cell.params.find(name);
                if (v == cell.params.end()) return std::nullopt;
                return activeParameter(name, Json(v->second), "recorded");
            });
    }
    for (const auto& p : r.info.params) {
        add([&](const mgl::ArrangementCell& at) -> std::optional<Json> {
            const mgl::ArrangementCell* cell = &at;
            if (!r.byContext && cell->engine != r.info.id) return std::nullopt;
            const auto written = cell->params.find(p.name);
            const bool recorded = written != cell->params.end();
            const bool byEnergy = cell->energyStart && !cell->params.count("energy") && declares("energy");
            Json e;
            if (r.byContext) {
                e = activeParameter("settings." + p.name, Json(p.def), "default");
                if (recorded) {
                    e["recorded_value"] = Json(written->second);
                    e["note"] = Json("recorded, not used with context");
                }
            } else if (recorded) {
                e = activeParameter("settings." + p.name, Json(written->second), "recorded");
            } else if (byEnergy && p.name == "energy") {
                e = activeParameter("settings." + p.name, Json(std::clamp(*cell->energyStart, p.min, p.max)), "recorded");
                e["note"] = Json("the section's ENERGY");
            } else if (byEnergy && p.name == "energy_velocity") {
                e = activeParameter("settings." + p.name, Json(0.0), "default");
            } else {
                e = activeParameter("settings." + p.name, Json(p.def), "default");
            }
            return e;
        });
    }
}

std::string familyOf(TrackRole role) { return role == TrackRole::Percussion ? roleName(TrackRole::Drums) : roleName(role); }

struct Family {
    std::vector<std::string> tracks;
    int removed = 0, added = 0, modified = 0, leftOutForLocks = 0;
};

// One entry for every family of the song, the unchanged ones too; the counts are those of the candidate's diff.
std::map<std::string, Family> noteFamilies(const Reroll& r, const Candidate& c) {
    std::map<std::string, Family> out;
    const Composition &before = r.target.project->score, &shown = r.target.shown();
    for (std::size_t i = 0; i < before.tracks.size(); ++i) out[familyOf(before.tracks[i].role)].tracks.push_back(shown.tracks[i].name);
    const auto count = [&](const Composition& song, const std::vector<StableId>& ids, int Family::*number) {
        for (const auto& t : song.tracks)
            for (const auto& n : t.notes)
                if (std::binary_search(ids.begin(), ids.end(), n.id)) ++(out[familyOf(t.role)].*number);
    };
    count(before, c.diff.notesRemoved, &Family::removed);
    count(c.project.score, c.diff.notesAdded, &Family::added);
    count(c.project.score, c.diff.notesModified, &Family::modified);
    for (const auto& t : r.report.tracks)
        for (const auto& song : before.tracks)
            if (song.id == t.track) out[familyOf(song.role)].leftOutForLocks += t.leftOutForLocks;
    return out;
}

ToolOutcome preview(const Json& a, ToolContext& ctx) {
    Reroll r;
    if (auto refused = prepareReroll(a, ctx, r)) return *refused;
    const std::string sid = a["session_id"].asString(), pid = a["project_id"].asString(), from = a["candidate_id"].asString("");
    auto made = r.byContext ? ctx.workspace->previewCandidate(sid, pid, std::move(r.result), from, "generator.apply", r.replay)
                            : ctx.workspace->previewCandidate(sid, pid, r.tx, from);
    if (!made.ok()) return fail(made.error());
    const Candidate& c = made.value();

    Json active = Json::array();
    active.push(activeParameter("strategy", a["strategy"], "given"));
    active.push(activeParameter("seed", a["seed"], "given"));
    active.push(activeParameter("track", Json(r.target.shownTrack(r.track)), "given"));
    for (const char* name : {"section", "from_bar", "to_bar"})
        if (a.contains(name)) active.push(activeParameter(name, a[name], "given"));
    if (r.spec.contextAware) active.push(activeParameter("context", Json(true), "given"));
    if (r.spec.contextSection) active.push(activeParameter("context_section", a["context_section"], "given"));
    const bool guarded = gen::padBassGuardOf(c.project.score).on;
    if (a.contains("guard_pad_bass")) active.push(activeParameter("guard_pad_bass", a["guard_pad_bass"], "given"));
    else if (guarded) active.push(activeParameter("guard_pad_bass", Json(true), "recorded"));
    if (a["one_note_riff"].asBool(false)) active.push(activeParameter("one_note_riff", Json(true), "given"));
    addEngineSettings(a, r, c.project.plan, active);

    Json families = Json::array();
    for (const auto& [name, f] : noteFamilies(r, c)) {
        Json e = Json::object();
        e["family"] = Json(name);
        e["tracks"] = Json::array();
        for (const auto& t : f.tracks) e["tracks"].push(Json(t));
        e["removed"] = Json(f.removed);
        e["added"] = Json(f.added);
        e["modified"] = Json(f.modified);
        if (r.byContext) e["left_out_for_locks"] = Json(f.leftOutForLocks);
        e["changed"] = Json(f.removed + f.added + f.modified > 0);
        families.push(std::move(e));
    }
    // Each route names only what it counts.
    Json leftOut = Json::object();
    if (r.byContext) {
        leftOut["collision"] = Json(r.report.leftOutForCollision);
        leftOut["register"] = Json(r.report.leftOutRegister);
        leftOut["protected"] = Json(r.report.leftOutProtected);
        leftOut["clipped_at_end"] = Json(r.report.clippedAtEnd);
    } else {
        leftOut["same_pitch_overlap"] = Json(static_cast<std::int64_t>(c.droppedNotes.size()));
    }
    Json totals = Json::object();
    totals["removed"] = Json(static_cast<std::int64_t>(c.diff.notesRemoved.size()));
    totals["added"] = Json(static_cast<std::int64_t>(c.diff.notesAdded.size()));
    totals["modified"] = Json(static_cast<std::int64_t>(c.diff.notesModified.size()));
    Json out = Json::object();
    out["schema"] = Json("mg.reroll.preview/1");
    out["base_revision"] = Json(c.baseRevision);
    out["active_parameters"] = std::move(active);
    out["families"] = std::move(families);
    out["left_out"] = std::move(leftOut);
    out["totals"] = std::move(totals);
    noteEngineSwaps(out, c.engineSwaps);
    noteDroppedNotes(out, c.droppedNotes);
    if (guarded) out["pad_bass_repairs"] = gen::padBassRepairsJson(r.byContext ? r.report.padBassRepairs : c.padBassRepairs);
    if (const auto room = ctx.workspace->candidateRoom(sid); !room.ok())
        out["apply_refused_now"] = Json(room.error().code + ": " + room.error().message);
    return ok(std::move(out));
}

// ---------------- convenience tools ----------------

struct Convenience {
    const char* name;
    const char* title;
    const char* part;
    std::vector<TrackRole> roles;
    const char* preferred;      // default strategy when registered
    const char* preferredPrefix; // else first strategy with this prefix
};

void addConvenience(ToolRegistry& r, const Convenience& c) {
    std::vector<std::string> ids;
    for (const auto& s : registry().list())
        if (std::any_of(c.roles.begin(), c.roles.end(), [&](TrackRole x) { return serves(s, x); })) ids.push_back(s.id);
    if (ids.empty()) return;  // nothing serves the part: no tool
    std::string def;
    if (c.preferred && std::find(ids.begin(), ids.end(), c.preferred) != ids.end()) def = c.preferred;
    if (def.empty() && c.preferredPrefix)
        for (const auto& id : ids)
            if (id.rfind(c.preferredPrefix, 0) == 0) { def = id; break; }
    if (def.empty()) def = ids.front();
    Json strategy = ids.size() <= 256 ? enumSchema(ids, std::string("strategy serving ") + c.part + " (default " + def + ")")
                                      : strategyIdSchema();
    std::string roleList;
    for (auto x : c.roles) roleList += (roleList.empty() ? "" : ", ") + roleName(x);
    const std::vector<TrackRole> roles = c.roles;
    const std::string tool = c.name;
    addTool(r, c.name, c.title,
            std::string("Generates ") + c.part + " material with a registered strategy serving " + roleList + " (default " + def +
                "), over a stated key, meter, tempo, chords, bars and register, with an explicit seed. Returns notes and "
                "provenance like generator.run; changes nothing.",
            runInputSchema(strategy, false, false), runOutputSchema(), {"catalog.read"}, SideEffect::ReadOnly,
            [roles, tool, def](const Json& a, ToolContext&) { return runStrategy(tool, a["strategy"].asString(def), a, roles); });
}

}  // namespace

void registerGeneratorTools(ToolRegistry& r) {
    addTool(r, "generator.describe", "Describe a generator strategy",
            "Returns the catalog record of a registered generation strategy: name, version, category, roles, description, method "
            "origin and every parameter with its range, default and meaning. Read only.",
            [] {
                Json s = objectSchema({{"strategy", strategyIdSchema()}}, {"strategy"});
                s["properties"]["metadata_only"] = parse(R"({"type":"boolean","description":"Skip fixture probes and return registry metadata only"})");
                // MG-1545 (opt-in): control response and chord responsiveness on the catalog fixture.
                s["properties"]["control"] = parse(R"js({"type":"string","minLength":1,"maxLength":64,"description":
                  "measure what this parameter really does (MG-1545): runs at the default and at each of values"})js");
                s["properties"]["values"] = parse(R"js({"type":"array","maxItems":16,"items":{"type":"number","minimum":-1e9,"maximum":1e9},
                  "description":"probed values of control (default: min, default, max)"})js");
                s["properties"]["declares"] = parse(R"js({"type":"array","maxItems":5,"items":{"type":"string","maxLength":16,
                  "enum":["pitch","onset","duration","velocity","count"]},"description":"what the control states it changes (default: nothing; a repeated name counts once)"})js");
                s["properties"]["chord_response"] = parse(R"js({"type":"boolean","description":
                  "measure whether the engine follows a change of harmony (MG-1545; default false)"})js");
                s["properties"]["chord_shift"] = parse(R"js({"type":"integer","minimum":1,"maximum":11,"description":
                  "semitones the second harmony is moved by (default 2)"})js");
                return s;
            }(),
            parse(R"({"type":"object","required":["id","name","version","category","roles","params","description","method_origin","enabled"],"properties":{
              "accepts_shape_notes":{"type":"boolean"},
              "id":{"type":"string"},"name":{"type":"string"},"version":{"type":"integer","minimum":1},"category":{"type":"string"},
              "roles":{"type":"array","items":{"type":"string"}},"description":{"type":"string","maxLength":512},"method_origin":{"type":"string","maxLength":512},
              "enabled":{"type":"boolean"},"seed_note":{"type":"string","maxLength":512},"control_response":{"type":"object"},
              "chord_response":{"type":"object"},"params":{"type":"array","items":{"type":"object","required":["name","min","max","default","description"],"properties":{
                "name":{"type":"string"},"min":{"type":"number"},"max":{"type":"number"},"default":{"type":"number"},"description":{"type":"string"}}}}}})"),
            {"catalog.read"}, SideEffect::ReadOnly, describe);
    addTool(r, "generator.run", "Run a generator strategy",
            "Runs any registered strategy over a stated musical context (key, meter, tempo, chords one per bar as symbols or roman "
            "numerals, start bar, bars, register, role) with an explicit seed and validated parameters. Returns the notes and a "
            "provenance record (strategy, version, seed, parameters used, method origin, context, fingerprint). Changes nothing.",
            [] {
                Json s = runInputSchema(strategyIdSchema(), true, true);
                s["properties"]["follow_chords"] =
                    parse(R"js({"type":"boolean","description":"run a lead engine in chord-following mode (MG-1539; default false)"})js");
                // start and duration are ticks, bounded by the piano roll's tick domain 0..2^40 (kMaxTick, MG-408).
                s["properties"]["shape_notes"] = parse(R"js({"type":"array","minItems":1,"maxItems":4096,"description":
                  "supplied events for an enabled editor; optional input_policy corrects pitch or filters before shaping. Groove requires two bars",
                  "items":{"type":"object","required":["start","duration","pitch"],"additionalProperties":false,"properties":{
                  "start":{"type":"integer","minimum":0,"maximum":1099511627776},"duration":{"type":"integer","minimum":1,"maximum":1099511627776},
                  "pitch":{"type":"integer","minimum":0,"maximum":127},"velocity":{"type":"integer","minimum":1,"maximum":127}}}})js");
                s["properties"]["input_policy"] = performancePolicySchema(true);
                s["properties"]["controls"] = parse(R"js({"type":"object","additionalProperties":false,"description":
                  "with shape_notes: also return the strategy's tempo map, sustain pedal (CC64) and expression (CC11) (MG-1536; default off)",
                  "properties":{"tempo_map":{"type":"boolean"},"pedal":{"type":"boolean"},"expression":{"type":"boolean"}}})js");
                return s;
            }(),
            runOutputSchema(), {"catalog.read"}, SideEffect::ReadOnly,
            [](const Json& a, ToolContext&) { return runStrategy("generator.run", a["strategy"].asString(), a, {}); });
    const std::vector<Convenience> conv = {
        {"generator.melody", "Generate a melody", "melody", {TrackRole::Lead}, "contour_arch", nullptr},
        {"generator.bass", "Generate a bass line", "bass", {TrackRole::Bass}, "bass_octave", nullptr},
        {"generator.drums", "Generate a drum part", "drum", {TrackRole::Drums, TrackRole::Percussion}, "drums_four_on_floor", nullptr},
        {"generator.chords", "Generate a chord part", "chord", {TrackRole::Chords, TrackRole::Piano, TrackRole::Pad, TrackRole::Strings}, nullptr, "hp_"},
        {"generator.arpeggio", "Generate an arpeggio", "arpeggio", {TrackRole::Arpeggio}, "arp_up", nullptr},
    };
    for (const auto& c : conv) addConvenience(r, c);

    Json in = objectSchema({{"session_id", parse(kSessionIdSchema)}, {"project_id", parse(kProjectIdSchema)},
                            {"candidate_id", parse(kCandidateIdSchema)}, {"base_revision", parse(kRevisionSchema)},
                            {"track", laneRefSchema("track name in the plan")}, {"strategy", strategyIdSchema()},
                            {"seed", seedSchema()}, {"section", stringSchema(1, 64, "section to regenerate (or give from_bar/to_bar)")},
                            {"from_bar", intSchema(1, 100000, "first bar to regenerate (1-based, inclusive)")},
                            {"to_bar", intSchema(1, 100000, "last bar to regenerate (1-based, inclusive)")},
                            {"guard_pad_bass", parse(R"js({"type":"boolean","description":
      "switch the song's pad and bass guard on or off: with it on a stuck pad or bass line is repaired and each repair is listed; stored with the candidate and kept by candidates made from it (MG-1544; without it the song's stored setting, on for an opened plan file)"})js")},
                            {"one_note_riff", parse(R"js({"type":"boolean","description":
      "with guard_pad_bass: this part's one-note line is intended (a riff), so the guard leaves it alone (MG-1544; default false)"})js")},
                            {"context", parse(R"js({"type":"boolean","description":
      "read the music around the region (the context arm, MG-1061): the region is regenerated by selective regeneration instead of the plan transaction (MG-3852; default false)"})js")},
                            {"context_section", parse(R"js({"type":"integer","minimum":0,"maximum":100000,"description":
      "with context: read this whole section of the song (the first section is 1) on its side instead of one bar (MG-2208); outside the list or overlapping the region: regen.context_section; without context: regen.context_required"})js")}},
                           {"session_id", "project_id", "base_revision", "track", "strategy", "seed"});
    addTool(r, "generator.preview", "Preview a track region reroll",
            "Takes the arguments of generator.apply and tells what that call would do, without making a candidate or changing anything: "
            "every setting in effect with its value and origin (given, recorded in the song, default), and for each note family (track "
            "role) how many notes would be removed, added and modified. It refuses what generator.apply refuses, with the same codes; "
            "only full candidate storage is named in apply_refused_now instead. A count that the chosen route does not make is absent.",
            in,
            withDroppedNotes(withEngineSwaps(parse(R"({"type":"object","required":["schema","base_revision","active_parameters","families","left_out","totals"],"properties":{
              "schema":{"type":"string","enum":["mg.reroll.preview/1"]},"base_revision":{"type":"string"},
              "active_parameters":{"type":"array","maxItems":4096,"items":{"type":"object","required":["name","origin"],"properties":{
                "name":{"type":"string"},"value":{"type":"number"},"text":{"type":"string"},"on":{"type":"boolean"},"origin":{"type":"string","enum":["given","recorded","default"]},"section":{"type":"string"},
                "recorded_value":{"type":"number"},"note":{"type":"string"}}}},
              "families":{"type":"array","maxItems":64,"items":{"type":"object","required":["family","tracks","removed","added","modified","changed"],"properties":{
                "family":{"type":"string"},"tracks":{"type":"array","items":{"type":"string"}},"removed":{"type":"integer","minimum":0},
                "added":{"type":"integer","minimum":0},"modified":{"type":"integer","minimum":0},"left_out_for_locks":{"type":"integer","minimum":0},
                "changed":{"type":"boolean"}}}},
              "left_out":{"type":"object","properties":{"collision":{"type":"integer","minimum":0},"register":{"type":"integer","minimum":0},
                "protected":{"type":"integer","minimum":0},"clipped_at_end":{"type":"integer","minimum":0},"same_pitch_overlap":{"type":"integer","minimum":0}}},
              "totals":{"type":"object","required":["removed","added","modified"],"properties":{"removed":{"type":"integer","minimum":0},
                "added":{"type":"integer","minimum":0},"modified":{"type":"integer","minimum":0}}},
              "pad_bass_repairs":{"type":"array","maxItems":4096,"items":{"type":"object","required":["track","section","engine","start_bar","bars","reasons"],"properties":{
                "track":{"type":"string"},"section":{"type":"string"},"engine":{"type":"string"},"start_bar":{"type":"integer","minimum":1},"bars":{"type":"integer","minimum":1},
                "reasons":{"type":"array","items":{"type":"string"}},"left":{"type":"array","items":{"type":"string"}}}}},
              "apply_refused_now":{"type":"string"}}})"))),
            {"score.read"}, SideEffect::ReadOnly, preview);
    addTool(r, "generator.apply", "Regenerate a track region as a candidate",
            "Sets a track's strategy and regenerates one section or bar range with an explicit seed, as a temporary candidate of an "
            "opened project (or of one of its candidates) through an MGL transaction: a locked track or section is refused, locked notes stay, "
            "the base revision must match, and neither the project nor any file is changed. With context or context_section the region "
            "is regenerated by selective regeneration that reads the music around it (a chosen section on its side); the "
            "answer then doesn't name new notes that a locked note left out.",
            std::move(in),
            withDroppedNotes(withEngineSwaps(withHeard(parse(R"({"type":"object","required":["candidate_id","project_id","base_revision","revision","notes_added","notes_removed","notes_modified","provenance"],"properties":{
              "candidate_id":{"type":"string","pattern":"^c_[0-9a-f]{32}$"},"project_id":{"type":"string"},"base_revision":{"type":"string"},"revision":{"type":"string"},
              "notes_added":{"type":"integer","minimum":0},"notes_removed":{"type":"integer","minimum":0},"notes_modified":{"type":"integer","minimum":0},
              "pad_bass_repairs":{"type":"array","maxItems":4096,"items":{"type":"object","required":["track","section","engine","start_bar","bars","reasons"],"properties":{
                "track":{"type":"string"},"section":{"type":"string"},"engine":{"type":"string"},"start_bar":{"type":"integer","minimum":1},"bars":{"type":"integer","minimum":1},
                "reasons":{"type":"array","items":{"type":"string"}},"left":{"type":"array","items":{"type":"string"}}}}},
              "provenance":{"type":"object","required":["tool","tool_version","strategy","version","seed","track","section","from_bar","to_bar","method_origin","transaction"],"properties":{
                "tool":{"type":"string"},"tool_version":{"type":"integer"},"strategy":{"type":"string"},"version":{"type":"integer"},"seed":{"type":"integer"},
                "track":{"type":"string"},"section":{"type":"string"},"from_bar":{"type":"integer"},"to_bar":{"type":"integer"},
                "method_origin":{"type":"string"},"transaction":{"type":"string"},"context":{"type":"boolean"},"context_section":{"type":"integer","minimum":1},
                "context_window":{"type":"object","required":["begin","end"],"properties":{"begin":{"type":"integer"},"end":{"type":"integer"}}}}}}})")))),
            {"candidate.write", "score.read"}, SideEffect::CandidateWrite, apply);
}

}  // namespace mg::mcp
