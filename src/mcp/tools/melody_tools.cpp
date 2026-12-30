// MG-189 melody tools (contract: specs/189-mg-189-melody-tools/contracts/melody-tools.md).
// Read-only tools over the melody generators (motifs, phrase pairs, constrained search, variation, first-species
// counterpoint). Every result passes one confinement step so that each note lies exactly inside the requested bar span and
// register: notes starting outside the span are dropped, notes running past its end are shortened, pitches outside the register
// are moved by octaves when the register holds all twelve pitch classes and dropped otherwise; the counts are reported. All
// randomness comes from the explicit seed. melody.apply_motif replaces a plan theme's motif as a workspace candidate through an
// MGL replace_motif transaction (locks and base revision enforced by the transaction engine; nothing written to disk).
#include <algorithm>
#include <map>
#include <cstdint>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/harmonize.h"
#include "midigenesis/generators/melody_search.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/theme_isolation.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/theory/theory.h"
#include "../music_context.h"
#include "tool_support.h"

namespace mg::mcp {

namespace {

using namespace support;
using namespace music;

constexpr int kToolVersion = 1;

struct Span {
    Tick t0 = 0, t1 = 0;
    int low = 0, high = 127;
};

struct Adjustments {
    std::int64_t shortened = 0, folded = 0, dropped = 0;
};

Span spanOf(const gen::StrategyInput& in) {
    return Span{in.ctx.timeMap.barToTick(in.startBar), in.ctx.timeMap.barToTick(in.startBar + in.bars), in.low, in.high};
}

// FR-006: confine notes to the span and register; returns what had to change.
Adjustments confine(std::vector<Note>& notes, const Span& s) {
    Adjustments a;
    const bool foldable = s.high - s.low >= 11;  // all twelve pitch classes fit
    std::vector<Note> out;
    for (Note n : notes) {
        if (n.duration <= 0 || n.start < s.t0 || n.start >= s.t1) { ++a.dropped; continue; }
        if (n.end() > s.t1) { n.duration = s.t1 - n.start; ++a.shortened; }
        if (n.pitch < s.low || n.pitch > s.high) {
            if (!foldable) { ++a.dropped; continue; }
            while (n.pitch < s.low) n.pitch += 12;
            while (n.pitch > s.high) n.pitch -= 12;
            ++a.folded;
        }
        n.velocity = std::clamp(n.velocity, 1, 127);
        out.push_back(n);
    }
    std::stable_sort(out.begin(), out.end(), [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.pitch < y.pitch; });
    notes = std::move(out);
    return a;
}

std::optional<ToolOutcome> tooMany(std::size_t n) {
    if (n <= kMaxGeneratedNotes) return std::nullopt;
    return fail("mcp.melody.too_many_notes", std::to_string(n) + " notes exceed the limit of " + std::to_string(kMaxGeneratedNotes) + "; request fewer bars");
}

Json melodyResult(const char* tool, std::vector<Note> notes, const BuiltContext& bc, std::int64_t seed,
                  std::initializer_list<std::pair<const char*, Json>> params, std::initializer_list<std::pair<const char*, Json>> extra = {}) {
    const Span s = spanOf(bc.input);
    const Adjustments adj = confine(notes, s);
    Json r = Json::object();
    r["notes"] = notesJson(notes, bc.input.ctx.timeMap);
    Json span = Json::object();
    span["start_tick"] = Json(static_cast<std::int64_t>(s.t0));
    span["end_tick"] = Json(static_cast<std::int64_t>(s.t1));
    span["low"] = Json(s.low);
    span["high"] = Json(s.high);
    r["span"] = std::move(span);
    Json a = Json::object();
    a["shortened"] = Json(adj.shortened);
    a["folded"] = Json(adj.folded);
    a["dropped"] = Json(adj.dropped);
    r["adjustments"] = std::move(a);
    Json prov = Json::object();
    prov["tool"] = Json(tool);
    prov["tool_version"] = Json(kToolVersion);
    prov["seed"] = Json(seed);
    prov["context"] = bc.summary;
    Json p = Json::object();
    for (const auto& [k, v] : params) p[k] = v;
    prov["params"] = std::move(p);
    r["provenance"] = std::move(prov);
    for (const auto& [k, v] : extra) r[k] = v;
    return r;
}

// MG-1071 FR-006: the relation of a variation to its input, from the notes: per onset tick, notes matched in pitch order
// (kept = same pitch and duration, changed otherwise; unmatched input notes removed, unmatched output notes added);
// contour_kept: the direction sequence of the highest notes at the input onsets present in both is unchanged;
// inside_span: every output note lies inside the bar span and register.
Json melodyRelation(const std::vector<Note>& in, const std::vector<Note>& out, const Span& s) {
    std::map<Tick, std::vector<const Note*>> a, b;
    for (const auto& n : in) a[n.start].push_back(&n);
    for (const auto& n : out) b[n.start].push_back(&n);
    auto byPitch = [](std::vector<const Note*>& v) {
        std::stable_sort(v.begin(), v.end(), [](const Note* x, const Note* y) { return x->pitch < y->pitch; });
    };
    std::int64_t kept = 0, changed = 0, added = 0, removed = 0;
    for (auto& [t, v] : a) byPitch(v);
    for (auto& [t, v] : b) byPitch(v);
    for (const auto& [t, v] : a) {
        auto it = b.find(t);
        const std::size_t m = it == b.end() ? 0 : std::min(v.size(), it->second.size());
        for (std::size_t i = 0; i < m; ++i)
            (v[i]->pitch == it->second[i]->pitch && v[i]->duration == it->second[i]->duration ? kept : changed) += 1;
        removed += static_cast<std::int64_t>(v.size() - m);
        if (it != b.end()) added += static_cast<std::int64_t>(it->second.size() - m);
    }
    for (const auto& [t, v] : b)
        if (!a.count(t)) added += static_cast<std::int64_t>(v.size());
    std::vector<int> ca, cb;
    for (const auto& [t, v] : a) {
        auto it = b.find(t);
        if (it == b.end()) continue;
        ca.push_back(v.back()->pitch);
        cb.push_back(it->second.back()->pitch);
    }
    bool contour = true;
    for (std::size_t i = 1; i < ca.size(); ++i) {
        const int da = (ca[i] > ca[i - 1]) - (ca[i] < ca[i - 1]), db = (cb[i] > cb[i - 1]) - (cb[i] < cb[i - 1]);
        if (da != db) contour = false;
    }
    bool inside = true;
    for (const auto& n : out)
        if (n.start < s.t0 || n.start + n.duration > s.t1 || n.pitch < s.low || n.pitch > s.high) inside = false;
    Json r = Json::object();
    r["kept"] = Json(kept);
    r["changed"] = Json(changed);
    r["added"] = Json(added);
    r["removed"] = Json(removed);
    r["contour_kept"] = Json(contour);
    r["inside_span"] = Json(inside);
    return r;
}

int tonicPitchFor(const BuiltContext& bc) {
    const int centre = (bc.input.low + bc.input.high) / 2;
    return centre - theory::pc(centre - bc.input.ctx.key.tonic);
}

std::string pitchName(int pitch, bool flats) { return theory::spellPitchClass(theory::pc(pitch), flats) + std::to_string(pitch / 12 - 1); }

std::string rhythmValue(Tick ticks, int ppq) {
    std::int64_t num = ticks, den = static_cast<std::int64_t>(ppq) * 4;
    const std::int64_t g = std::gcd(num, den);
    if (g > 0) { num /= g; den /= g; }
    return std::to_string(num) + "/" + std::to_string(den);
}

// Context for a tool; `bars` overrides the argument when the tool derives it.
std::optional<ToolOutcome> contextFor(const Json& a, BuiltContext& bc, std::optional<int> bars = std::nullopt, int defLow = -1, int defHigh = -1) {
    Json args = a;
    if (bars) args["bars"] = Json(*bars);
    if (defLow >= 0 && !args.contains("low")) args["low"] = Json(defLow);
    if (defHigh >= 0 && !args.contains("high")) args["high"] = Json(defHigh);
    if (auto e = buildContext(args, TrackRole::Lead, bc)) return contextFailure(*e);
    return std::nullopt;
}

// ---------------- tools ----------------

ToolOutcome motif(const Json& a, ToolContext&) {
    BuiltContext bc;
    if (auto e = contextFor(a, bc)) return *e;
    const std::int64_t seed = a["seed"].asInt();
    RandomStream rng(static_cast<std::uint64_t>(seed));
    const int length = static_cast<int>(a["length"].asInt(4));
    const gen::Motif m = gen::makeMotif(rng, length, bc.input.ctx.beatTicks(bc.input.startBar), "m");
    const int tonic = tonicPitchFor(bc);
    const std::vector<Note> placed = gen::placeMotif(m, bc.input.ctx.barTick(bc.input.startBar), bc.input.ctx, tonic);
    JsonArray degrees, durations, names, rhythm;
    for (std::size_t i = 0; i < m.degrees.size(); ++i) {
        degrees.emplace_back(m.degrees[i]);
        durations.emplace_back(static_cast<std::int64_t>(m.durations[i]));
        rhythm.emplace_back(rhythmValue(m.durations[i], bc.input.ctx.timeMap.ppq()));
        names.emplace_back(i < placed.size() ? pitchName(placed[i].pitch, bc.preferFlats) : std::string("r"));
    }
    Json mo = Json::object();
    mo["degrees"] = Json(std::move(degrees));
    mo["durations"] = Json(std::move(durations));
    mo["pitch_names"] = Json(std::move(names));
    mo["rhythm"] = Json(std::move(rhythm));
    return ok(melodyResult("melody.motif", placed, bc, seed, {{"length", Json(length)}, {"tonic_pitch", Json(tonic)}}, {{"motif", mo}}));
}

gen::PhrasePair phraseType(const std::string& s) {
    if (s == "call_response") return gen::PhrasePair::CallResponse;
    if (s == "question_answer") return gen::PhrasePair::QuestionAnswer;
    return gen::PhrasePair::AntecedentConsequent;
}

ToolOutcome phrase(const Json& a, ToolContext&) {
    const int barsEach = static_cast<int>(a["bars_each"].asInt(2));
    BuiltContext bc;
    if (auto e = contextFor(a, bc, 2 * barsEach)) return *e;
    const std::int64_t seed = a["seed"].asInt();
    RandomStream rng(static_cast<std::uint64_t>(seed));
    const int length = static_cast<int>(a["length"].asInt(4));
    const gen::Motif m = gen::makeMotif(rng, length, bc.input.ctx.beatTicks(bc.input.startBar), "m");
    const int tonic = tonicPitchFor(bc);
    const std::string type = a["type"].asString("antecedent_consequent");
    const gen::PhrasePairOptions po{a["cadence_on_chord"].asBool(false)};  // MG-2037, off by default
    auto pair = gen::generatePhrasePair(phraseType(type), m, bc.input.ctx.barTick(bc.input.startBar), barsEach, bc.input.ctx, tonic, rng, po);
    if (!pair.ok()) return fail(pair.error());
    std::vector<Note> notes = pair.value().first;
    const std::size_t firstCount = notes.size();
    notes.insert(notes.end(), pair.value().second.begin(), pair.value().second.end());
    if (auto e = tooMany(notes.size())) return *e;
    Json result = melodyResult("melody.phrase", std::move(notes), bc, seed,
                           {{"type", Json(type)}, {"length", Json(length)}, {"bars_each", Json(barsEach)}, {"tonic_pitch", Json(tonic)}},
                           {{"first_generated", Json(static_cast<std::int64_t>(firstCount))},
                            {"first_end_degree", Json(pair.value().firstEndDegree)},
                            {"second_end_degree", Json(pair.value().secondEndDegree)},
                            {"first_end_moved", Json(pair.value().firstEndMoved)},
                            {"first_end_reason", Json(pair.value().firstEndReason)}});
    if (po.cadenceOnChord) result["provenance"]["params"]["cadence_on_chord"] = Json(true);  // MG-2037: named when on
    return ok(std::move(result));
}

ToolOutcome constrained(const Json& a, ToolContext&) {
    BuiltContext bc;
    if (auto e = contextFor(a, bc)) return *e;
    const std::int64_t seed = a["seed"].asInt();
    RandomStream rng(static_cast<std::uint64_t>(seed));
    gen::SearchConstraints c;
    c.startBar = bc.input.startBar;
    c.bars = bc.input.bars;
    c.notesPerBeat = static_cast<int>(a["notes_per_beat"].asInt(1));
    c.low = bc.input.low;
    c.high = bc.input.high;
    c.maxLeap = static_cast<int>(a["max_leap"].asInt(7));
    c.chordTonesOnStrongBeats = a["chord_tones_on_strong_beats"].asBool(true);
    c.beamWidth = static_cast<int>(a["beam_width"].asInt(32));
    if (a.contains("end_pitch_class")) {
        auto pc = theory::pitchClassFromName(a["end_pitch_class"].asString());
        if (!pc.ok()) return fail("mcp.melody.bad_pitch_class", "unknown pitch class", "/end_pitch_class");
        c.endPitchClass = pc.value();
    }
    // MG-1537: with anchors, the melody keeps every anchor note exactly and is searched on the beat grid around them
    // (gen::search::anchoredMelody); notes_per_beat, end_pitch_class, chord_tones_on_strong_beats and beam_width are not
    // used then, so giving any of them together with anchors is refused (never ignored without a word; lead 2026-12-12).
    // Without anchors the route is unchanged.
    if (a.contains("anchors")) {
        for (const char* unused : {"end_pitch_class", "notes_per_beat", "chord_tones_on_strong_beats", "beam_width"})
            if (a.contains(unused))
                return fail("mcp.melody.anchors_conflict",
                            std::string(unused) + " is not used by the anchored search; give anchors or " + unused + ", not both", std::string("/") + unused);
        const Span s = spanOf(bc.input);
        std::vector<gen::search::MelodyAnchor> anchors;
        const auto& list = a["anchors"].asArray();
        for (std::size_t i = 0; i < list.size(); ++i) {
            gen::search::MelodyAnchor an;
            an.start = list[i]["start"].asInt();
            an.duration = list[i]["duration"].asInt();
            an.pitch = static_cast<int>(list[i]["pitch"].asInt());
            an.velocity = static_cast<int>(list[i]["velocity"].asInt(96));
            if (an.start < s.t0 || an.start + an.duration > s.t1)
                return fail("mcp.melody.span", "anchor " + std::to_string(i) + " lies outside the bar span", "/anchors/" + std::to_string(i));
            anchors.push_back(an);
        }
        auto anchored = gen::search::anchoredMelody(bc.input, anchors, c.maxLeap, rng);
        if (!anchored.ok()) return fail(anchored.error());
        if (auto e = tooMany(anchored.value().size())) return *e;
        return ok(melodyResult("melody.constrained", anchored.value(), bc, seed,
                               {{"max_leap", Json(c.maxLeap)}, {"anchors", Json(static_cast<std::int64_t>(anchors.size()))}}));
    }
    auto notes = gen::constrainedMelody(c, bc.input.ctx, rng);
    if (!notes.ok() && notes.error().code == "search.infeasible") {
        // MG-2239 AC-1: name the smallest group of the musician's constraints that cannot hold together.
        const gen::MelodyConflict mc = gen::minimalMelodyConflict(c, bc.input.ctx);
        std::string why;
        if (mc.kind == gen::MelodyConflict::Kind::Conflict) {
            why = "; minimal conflict set: ";
            for (std::size_t i = 0; i < mc.names.size(); ++i) why += (i ? ", " : "") + mc.names[i];
        } else if (mc.kind == gen::MelodyConflict::Kind::BackgroundOnly) {
            why = "; no constraint set is to blame: the bars, key and chords allow no melody";
        } else {
            why = "; a melody exists, but the search found none within its beam width";
        }
        return fail(notes.error().code, notes.error().message + why);
    }
    if (!notes.ok()) return fail(notes.error());
    if (auto e = tooMany(notes.value().size())) return *e;
    return ok(melodyResult("melody.constrained", notes.value(), bc, seed,
                           {{"notes_per_beat", Json(c.notesPerBeat)}, {"max_leap", Json(c.maxLeap)}, {"end_pitch_class", Json(c.endPitchClass)},
                            {"chord_tones_on_strong_beats", Json(c.chordTonesOnStrongBeats)}, {"beam_width", Json(c.beamWidth)}}));
}

ToolOutcome vary(const Json& a, ToolContext&) {
    BuiltContext bc;
    if (auto e = contextFor(a, bc)) return *e;
    const Span s = spanOf(bc.input);
    std::vector<Note> in;
    const auto& list = a["notes"].asArray();
    for (std::size_t i = 0; i < list.size(); ++i) {
        Note n;
        n.id = static_cast<StableId>(i + 1);
        n.start = list[i]["start"].asInt();
        n.duration = list[i]["duration"].asInt();
        n.pitch = static_cast<int>(list[i]["pitch"].asInt());
        n.velocity = static_cast<int>(list[i]["velocity"].asInt(90));
        if (n.start < s.t0 || n.end() > s.t1)
            return fail("mcp.melody.span", "note " + std::to_string(i) + " lies outside the bar span", "/notes/" + std::to_string(i));
        if (n.pitch < s.low || n.pitch > s.high)
            return fail("mcp.melody.register", "note " + std::to_string(i) + " lies outside the register", "/notes/" + std::to_string(i));
        in.push_back(n);
    }
    gen::VariationOptions opt;
    opt.ornament = a["ornament"].asDouble(opt.ornament);
    opt.passing = a["passing"].asDouble(opt.passing);
    opt.neighbor = a["neighbor"].asDouble(opt.neighbor);
    opt.syncopation = a["syncopation"].asDouble(opt.syncopation);
    opt.octave = a["octave"].asDouble(opt.octave);
    const std::int64_t seed = a["seed"].asInt();
    RandomStream rng(static_cast<std::uint64_t>(seed));
    std::vector<Note> out = gen::vary(in, bc.input.ctx, opt, rng);
    if (auto e = tooMany(out.size())) return *e;
    Json r = melodyResult("melody.vary", std::move(out), bc, seed,
                          {{"ornament", Json(opt.ornament)}, {"passing", Json(opt.passing)}, {"neighbor", Json(opt.neighbor)},
                           {"syncopation", Json(opt.syncopation)}, {"octave", Json(opt.octave)}});
    std::vector<Note> result;
    for (const auto& n : r["notes"].asArray()) {
        Note x;
        x.start = n["start"].asInt();
        x.duration = n["duration"].asInt();
        x.pitch = static_cast<int>(n["pitch"].asInt());
        result.push_back(x);
    }
    r["relation"] = melodyRelation(in, result, s);
    return ok(std::move(r));
}

ToolOutcome counterpoint(const Json& a, ToolContext&) {
    std::vector<int> cantus;
    for (const auto& c : a["cantus"].asArray()) cantus.push_back(static_cast<int>(c.asInt()));
    BuiltContext bc;
    if (auto e = contextFor(a, bc, static_cast<int>(cantus.size()), 48, 84)) return *e;
    theory::CounterpointOptions opt;
    opt.strict = a["strict"].asBool(true);
    opt.above = 1;  // the theory library writes the upper voice
    opt.lowLimit = bc.input.low;
    opt.highLimit = bc.input.high;
    const std::int64_t seed = a["seed"].asInt();
    RandomStream rng(static_cast<std::uint64_t>(seed));
    // MG-1541: with show_rejects the traced search runs instead; it takes the same random draws, so the counterpoint is
    // the same, and the result adds the rejected candidates (at most 256 listed, all counted).
    const bool showRejects = a["show_rejects"].asBool(false);
    std::optional<theory::CounterpointTrace> trace;
    Result<std::vector<int>> counter = Result<std::vector<int>>::fail("counterpoint.none", "not run");
    if (showRejects) {
        auto traced = theory::generateFirstSpeciesTraced(cantus, bc.input.ctx.key, opt, rng);
        if (!traced.ok()) return fail(traced.error());
        trace = traced.value();
        counter = Result<std::vector<int>>(trace->chosen);
    } else {
        counter = theory::generateFirstSpecies(cantus, bc.input.ctx.key, opt, rng);
    }
    if (!counter.ok()) return fail(counter.error());
    const auto violations = theory::checkFirstSpecies(cantus, counter.value(), opt);
    const TimeMap& tm = bc.input.ctx.timeMap;
    std::vector<Note> notes, cn;
    for (std::size_t i = 0; i < cantus.size(); ++i) {
        const int bar = bc.input.startBar + static_cast<int>(i);
        Note n;
        n.start = tm.barToTick(bar);
        n.duration = tm.ticksPerBar(bar);
        n.velocity = 90;
        n.pitch = i < counter.value().size() ? counter.value()[i] : 0;
        if (i < counter.value().size()) notes.push_back(n);
        n.pitch = cantus[i];
        cn.push_back(n);
    }
    JsonArray cp, vs;
    for (int p : counter.value()) cp.emplace_back(p);
    for (const auto& v : violations) {
        Json e = Json::object();
        e["index"] = Json(static_cast<std::int64_t>(v.index));
        e["rule"] = Json(v.rule);
        vs.push_back(std::move(e));
    }
    Json result = melodyResult("melody.counterpoint", std::move(notes), bc, seed, {{"above", Json(true)}, {"strict", Json(opt.strict)}},
                               {{"counter", Json(std::move(cp))}, {"cantus_notes", notesJson(cn, tm)}, {"violations", Json(std::move(vs))}});
    if (trace) {
        JsonArray rj;
        for (const auto& x : trace->rejected) {
            Json e = Json::object();
            e["index"] = Json(static_cast<std::int64_t>(x.index));
            e["pitch"] = Json(x.pitch);
            e["previous"] = Json(x.previous);
            e["rule"] = Json(x.rule);
            rj.push_back(std::move(e));
        }
        result["rejected"] = Json(std::move(rj));
        result["rejected_total"] = Json(static_cast<std::int64_t>(trace->totalRejected));
    }
    // MG-1545 AC-4 (only with show_rules): every hard rule with its failure count and every soft rule with its
    // violation count, kept apart (soft violations never count as hard failures).
    if (a["show_rules"].asBool(false)) {
        const auto rules = theory::counterpointRules(cantus, counter.value(), bc.input.ctx.key, opt);
        auto list = [](const std::vector<std::pair<std::string, int>>& v) {
            JsonArray out;
            for (const auto& [rule, count] : v) {
                Json e = Json::object();
                e["rule"] = Json(rule);
                e["count"] = Json(static_cast<std::int64_t>(count));
                out.push_back(std::move(e));
            }
            return Json(std::move(out));
        };
        Json rj = Json::object();
        rj["hard"] = list(rules.hard);
        rj["soft"] = list(rules.soft);
        rj["soft_violations"] = Json(static_cast<std::int64_t>(rules.softViolations));
        rj["hard_ok"] = Json(rules.hardOk);
        result["rules"] = std::move(rj);
    }
    return ok(std::move(result));
}

ToolOutcome applyMotif(const Json& a, ToolContext& ctx) {
    const auto& motifIn = a["motif"].asArray();
    const auto& rhythmIn = a["rhythm"].asArray();
    if (motifIn.size() != rhythmIn.size())
        return fail("mcp.melody.length_mismatch", "motif and rhythm must have the same number of items", "/rhythm");
    mgl::TxOp op;
    op.kind = mgl::TxOpKind::ReplaceMotif;
    op.theme = a["theme"].asString();
    for (std::size_t i = 0; i < motifIn.size(); ++i) {
        std::string p = motifIn[i].asString();
        if (p == "R") p = mgl::kRest;  // MG-4160: R (as plan text writes it) and r are both a rest
        if (p != mgl::kRest && !mgl::isPitchName(p))
            return fail("mcp.melody.bad_pitch", "'" + p + "' is not a pitch name (e.g. D5) or a rest (r or R)", "/motif/" + std::to_string(i));
        op.motif.push_back(p);
        auto d = mgl::Duration::parse(rhythmIn[i].asString());
        if (!d.ok()) return fail("mcp.melody.bad_duration", "'" + rhythmIn[i].asString() + "' is not a duration (e.g. 1/8)", "/rhythm/" + std::to_string(i));
        op.rhythm.push_back(d.value());
    }
    mgl::Transaction tx;
    tx.baseRevision = a["base_revision"].asString();
    tx.ops = {op};
    if (!ctx.workspace) return fail("mcp.workspace.unavailable", "workspace sessions are not available in this server");
    const std::string sid = a["session_id"].asString(), pid = a["project_id"].asString(), from = a["candidate_id"].asString("");
    // MG-3590 FR-009/FR-013: a motif edit scoped to one cell (track and section) of a shared theme first clones the theme
    // for that cell in the candidate's plan copy (MG-3577), then replaces the copy's motif, so every other consumer of
    // the theme keeps its notes. A clone refusal (mgl.clone.*) stages nothing. The project itself never changes.
    std::string clone, cellTrack;
    std::vector<mgl::DroppedNote> dropped;  // MG-5352: of the cell's own transaction
    Result<const Candidate*> c = Error{"mcp.workspace.unavailable", ""};
    if (a.contains("track") || a.contains("section")) {
        if (!a.contains("track") || !a.contains("section"))
            return fail("mcp.melody.cell", "a one-cell motif edit names both track and section", a.contains("track") ? "/section" : "/track");
        Session* s = ctx.workspace->session(sid);
        if (!s) return fail("mcp.workspace.unknown_session", "unknown or closed session");
        auto open = s->open.find(pid);
        if (open == s->open.end()) return fail("mcp.workspace.not_open", "open the project in this session first");
        mgl::Project work = open->second.project;
        if (!from.empty()) {
            auto k = s->candidates.find(from);
            if (k == s->candidates.end() || k->second.projectId != pid)
                return fail("mcp.workspace.unknown_candidate", "unknown candidate id for this project in this session");
            work = k->second.project;
        }
        if (mgl::revisionOf(work) != tx.baseRevision)
            return fail("mcp.workspace.transaction_refused", "mgl.tx.stale_revision: base_revision is not the project's current revision");
        const auto track = resolvePlanTrackRef(work.score, work.plan, a["track"].asString());  // MG-3591: a name or id:<n>
        if (!track.ok()) return fail(track.error().code, track.error().message, "/track");
        cellTrack = track.value();
        auto cl = mgl::cloneThemeForCell(work.plan, op.theme, track.value(), a["section"].asString());
        if (!cl.ok()) return fail(cl.error());
        mgl::Project result = work;
        result.plan = cl.value().plan;
        clone = cl.value().name;
        tx.ops[0].theme = clone;
        tx.baseRevision = mgl::revisionOf(result);
        auto receipt = mgl::applyTransaction(result, tx);
        if (!receipt.ok) {
            return fail("mcp.workspace.transaction_refused", transactionRefusal(receipt.diagnostics));
        }
        if (const auto st = orch::checkLocksBeforeSaving(work.score, result.score); !st.ok())
            return fail("mcp.workspace.transaction_refused", st.error().code + ": " + lockRefusal(st.error().message));
        tx.baseRevision = a["base_revision"].asString();
        dropped = receipt.droppedOverlaps;
        c = ctx.workspace->storeCandidate(sid, pid, std::move(result), from, "melody.apply_motif", mgl::transactionToJson(tx).dump());
    } else {
        c = ctx.workspace->createCandidate(sid, pid, tx, from);
    }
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
    Json prov = Json::object();
    prov["tool"] = Json("melody.apply_motif");
    prov["tool_version"] = Json(kToolVersion);
    prov["theme"] = Json(op.theme);
    prov["transaction"] = Json(clip(mgl::transactionToJson(tx).dump(), 8192));
    noteDroppedNotes(r, clone.empty() ? cand.droppedNotes : dropped);
    r["provenance"] = std::move(prov);
    if (!clone.empty()) {
        r["theme_clone"] = Json(clone);
        r["note"] = Json("theme cloned for " + cellTrack + "/" + a["section"].asString());
    }
    return ok(std::move(r));
}

// MG-3827 (contract: specs/3827-mg-3827-harmonize-tool/contracts/melody-harmonize.md): the step of `midigenesis harmonize`
// on a copy of the open song (or of one of its candidates), kept as a candidate. The project itself never changes.
ToolOutcome harmonizeTool(const Json& a, ToolContext& ctx) {
    auto target = resolveTarget(a, ctx);
    if (!target.ok()) return fail(target.error());
    const mgl::Project& start = *target.value().project;
    if (a["base_revision"].asString() != target.value().revision)
        return fail("mcp.workspace.transaction_refused", "mgl.tx.stale_revision: base_revision is not the current revision; reload and retry", "/base_revision");
    const ai::SentTrackNames shown(start.score);  // MG-3551: names that came from a file are plain lines in the answer
    const auto melody = resolveLaneRef(start.score, shown.songName(a["melody"].asString()));
    if (!melody.ok()) return fail(melody.error().code, melody.error().message, "/melody");
    gen::HarmonizeSongOptions options;
    options.grammar = a["grammar"].asString("pop");
    options.splitBars = a["split"].asBool(true);
    options.name = a["name"].asString("Harmony");
    mgl::Project result = start;
    gen::HarmonizeSongReport rep;
    if (const auto st = gen::harmonizeSong(result.score, melody.value(), options, &rep); !st.ok()) {
        const std::string& code = st.error().code;
        if (code == "harmonize.drum_melody" || code == "harmonize.empty")
            return fail(code, "track '" + shown.at(melody.value()) + (code == "harmonize.empty" ? "' has no notes" : "' is a drum track, not a melody"), "/melody");
        return fail(code, clip(st.error().message), code == "harmonize.name_taken" ? "/name" : "");
    }
    if (const auto st = orch::checkLocksBeforeSaving(start.score, result.score); !st.ok())
        return fail("mcp.workspace.transaction_refused", st.error().code + ": " + lockRefusal(clip(st.error().message)));
    if (ctx.expired()) return fail("mcp.tool.timeout", "the call took too long; nothing was stored");

    std::string note = "a proposal: the song changes only when the person accepts it. The chord track is in the notes, not in the "
                       "written plan; a song written again from the plan text does not have it.";
    if (rep.keyAssumed) {
        static const char* const kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
        note += std::string(" The song declares no key; ") + kNames[((start.score.key.tonic % 12) + 12) % 12] + " " + start.score.key.scale + " was assumed.";
    }
    if (rep.chords.strongNotes == 0) note += " No melody note falls on a strong beat, so no share of chord tones was measured.";
    if (rep.keysDiffer) note += " Keys used: " + clip(gen::keyStretchText(rep.keys)) + ".";
    JsonArray players;
    for (std::size_t i = 0; i < rep.oldPlayers.size() && i < 64; ++i) players.push_back(Json(clip(shown.at(rep.oldPlayers[i]))));
    JsonArray progression;
    for (std::size_t i = 0; i < rep.chords.romans.size() && i < 512; ++i) progression.push_back(Json(rep.chords.romans[i]));
    const std::string trackName = ai::SentTrackNames(result.score).at(result.score.tracks.size() - 1);
    const auto whole = [](auto n) { return Json(static_cast<std::int64_t>(n)); };

    auto stored = ctx.workspace->storeCandidate(a["session_id"].asString(), a["project_id"].asString(), std::move(result),
                                                a["candidate_id"].asString(""), "melody.harmonize", a.dump());
    if (!stored.ok()) return fail(stored.error());
    const Candidate& c = *stored.value();
    Json r = Json::object();
    r["candidate_id"] = Json(c.id);
    r["project_id"] = Json(c.projectId);
    r["base_revision"] = Json(c.baseRevision);
    r["revision"] = Json(c.revision);
    r["track"] = Json(trackName);
    Json bars = Json::object();
    bars["first"] = whole(rep.firstBar + 1);
    bars["last"] = whole(rep.lastBar + 1);
    r["bars"] = std::move(bars);
    r["progression"] = Json(std::move(progression));
    r["progression_total"] = whole(rep.chords.romans.size());
    r["strong_notes"] = whole(rep.chords.strongNotes);
    r["strong_chord_tones"] = whole(rep.chords.strongChordTones);
    r["distinct_chords"] = whole(rep.chords.distinctChords);
    r["chords_replaced"] = whole(rep.replaced);
    r["protected_spans"] = whole(rep.protectedSpans);
    r["notes_added"] = whole(c.diff.notesAdded.size());
    r["old_players"] = Json(std::move(players));
    r["note"] = Json(note);
    Json prov = Json::object();
    prov["tool"] = Json("melody.harmonize");
    prov["tool_version"] = Json(kToolVersion);
    prov["grammar"] = Json(options.grammar);
    r["provenance"] = std::move(prov);
    return ok(std::move(r));
}

// ---------------- schemas ----------------

Json melodyInput(std::initializer_list<std::pair<const char*, Json>> extra, std::initializer_list<const char*> required, bool withBars = true,
                 bool withChords = true) {
    Json s = objectSchema({{"seed", seedSchema()}}, {"seed"});
    addContextProperties(s, false);
    if (!withBars) s["properties"].mutObject().erase("bars");
    if (!withChords) s["properties"].mutObject().erase("chords");
    for (const auto& [k, v] : extra) s["properties"][k] = v;
    for (const char* r : required) s["required"].push(Json(r));
    return s;
}

Json melodyOutput(std::initializer_list<std::pair<const char*, Json>> extra, std::initializer_list<const char*> required = {}) {
    Json s = parse(R"({"type":"object","required":["notes","span","adjustments","provenance"],"properties":{
        "span":{"type":"object","required":["start_tick","end_tick","low","high"],"properties":{"start_tick":{"type":"integer","minimum":0},
          "end_tick":{"type":"integer","minimum":0},"low":{"type":"integer"},"high":{"type":"integer"}}},
        "adjustments":{"type":"object","required":["shortened","folded","dropped"],"properties":{"shortened":{"type":"integer","minimum":0},
          "folded":{"type":"integer","minimum":0},"dropped":{"type":"integer","minimum":0}}},
        "provenance":{"type":"object","required":["tool","tool_version","seed","context","params"],"properties":{"tool":{"type":"string"},
          "tool_version":{"type":"integer"},"seed":{"type":"integer"},"context":{"type":"object"},"params":{"type":"object"}}}}})");
    Json notes = Json::object();
    notes["type"] = Json("array");
    notes["items"] = noteItemSchema();
    s["properties"]["notes"] = std::move(notes);
    for (const auto& [k, v] : extra) s["properties"][k] = v;
    for (const char* r : required) s["required"].push(Json(r));
    return s;
}

Json amount(const char* what) { return numberSchema(0, 1, std::string(what) + " amount 0..1"); }

}  // namespace

void registerMelodyTools(ToolRegistry& r) {
    const char* spanText = " Every note lies inside the bar span and register (adjustments reported); deterministic from the seed; changes nothing.";
    addTool(r, "melody.motif", "Generate a motif",
            std::string("Generates a short motif (scale degrees and durations) in a key and places it at the start bar near the centre of "
                        "the register; also returns pitch names and rhythm values usable as an MGL theme (see melody.apply_motif).") + spanText,
            melodyInput({{"length", intSchema(2, 16, "number of motif notes (default 4)")}}, {}),
            melodyOutput({{"motif", parse(R"({"type":"object","required":["degrees","durations","pitch_names","rhythm"],"properties":{
                "degrees":{"type":"array","items":{"type":"integer"}},"durations":{"type":"array","items":{"type":"integer"}},
                "pitch_names":{"type":"array","items":{"type":"string"}},"rhythm":{"type":"array","items":{"type":"string"}}}})")}},
                         {"motif"}),
            {"catalog.read"}, SideEffect::ReadOnly, motif);
    addTool(r, "melody.phrase", "Develop a phrase pair",
            std::string("Develops a seed motif into two phrases (call and response, antecedent and consequent, or question and answer) of "
                        "bars_each bars each, starting at the start bar; the span is 2 x bars_each bars.") + spanText,
            melodyInput({{"type", enumSchema({"antecedent_consequent", "call_response", "question_answer"}, "phrase pair type")},
                         {"length", intSchema(2, 16, "seed motif length (default 4)")}, {"bars_each", intSchema(1, 8, "bars per phrase (default 2)")},
                         {"cadence_on_chord", parse(R"J({"type":"boolean","description":"the first ending (half cadence) is a tone of the chord sounding under it (default false)"})J")}},
                        {}, false),
            melodyOutput({{"first_generated", parse(R"({"type":"integer","minimum":0})")}, {"first_end_degree", parse(R"({"type":"integer"})")},
                          {"second_end_degree", parse(R"({"type":"integer"})")}, {"first_end_moved", parse(R"({"type":"boolean"})")},
                          {"first_end_reason", parse(R"({"type":"string","description":"why the first ending moved or not: off, moved, already a chord tone, no chord under it, no chord tone within a fifth"})")}}),
            {"catalog.read"}, SideEffect::ReadOnly, phrase);
    Json noteIn = objectSchema({{"start", intSchema(0, 1000000000, "start tick (PPQ 480)")}, {"duration", intSchema(1, 1000000000, "duration in ticks")},
                                {"pitch", intSchema(0, 127, "MIDI pitch")}, {"velocity", intSchema(1, 127, "velocity (default 90)")}},
                               {"start", "duration", "pitch"});
    // MG-1537: anchor notes the constrained melody must keep (start, duration, pitch exactly; velocity default 96).
    Json anchorsIn = Json::object();
    anchorsIn["type"] = Json("array");
    anchorsIn["minItems"] = Json(1);
    anchorsIn["maxItems"] = Json(64);
    anchorsIn["items"] = objectSchema({{"start", intSchema(0, 1000000000, "start tick (PPQ 480)")}, {"duration", intSchema(1, 1000000000, "duration in ticks")},
                                       {"pitch", intSchema(0, 127, "MIDI pitch")}, {"velocity", intSchema(1, 127, "velocity (default 96)")}},
                                      {"start", "duration", "pitch"});
    addTool(r, "melody.constrained", "Generate a constrained melody",
            std::string("Searches for a melody over the chords that keeps to the register, never leaps more than max_leap semitones, ends on "
                        "the requested pitch class (default the tonic) and, by default, puts chord tones on strong beats. With anchors, every "
                        "anchor note is kept exactly and the melody is searched on the beat grid around them.") + spanText,
            melodyInput({{"notes_per_beat", intSchema(1, 4, "grid density (default 1)")}, {"max_leap", intSchema(1, 12, "largest leap in semitones (default 7)")},
                         {"end_pitch_class", stringSchema(1, 2, "final pitch class, e.g. D or F#", "^[A-G](#|b)?$")},
                         {"chord_tones_on_strong_beats", parse(R"({"type":"boolean"})")}, {"beam_width", intSchema(1, 256, "search width (default 32)")},
                         {"anchors", anchorsIn}},
                        {}),
            melodyOutput({}), {"catalog.read"}, SideEffect::ReadOnly, constrained);
    Json notesIn = Json::object();
    notesIn["type"] = Json("array");
    notesIn["minItems"] = Json(1);
    notesIn["maxItems"] = Json(512);
    notesIn["items"] = std::move(noteIn);
    addTool(r, "melody.vary", "Vary a melodic line",
            std::string("Varies a given line (notes inside the span and register) with ornament, passing-tone, neighbour-tone, syncopation "
                        "and octave amounts.") + spanText,
            melodyInput({{"notes", notesIn}, {"ornament", amount("ornament")}, {"passing", amount("passing tone")}, {"neighbor", amount("neighbour tone")},
                         {"syncopation", amount("syncopation")}, {"octave", amount("octave displacement")}},
                        {"notes"}),
            melodyOutput({{"relation", parse(R"({"type":"object","required":["kept","changed","added","removed","contour_kept","inside_span"],
                "properties":{"kept":{"type":"integer","minimum":0},"changed":{"type":"integer","minimum":0},"added":{"type":"integer","minimum":0},
                "removed":{"type":"integer","minimum":0},"contour_kept":{"type":"boolean"},"inside_span":{"type":"boolean"}}})")}}),
            {"catalog.read"}, SideEffect::ReadOnly, vary);
    Json cantus = Json::object();
    cantus["type"] = Json("array");
    cantus["minItems"] = Json(2);
    cantus["maxItems"] = Json(64);
    cantus["items"] = intSchema(0, 127, "cantus firmus pitch");
    addTool(r, "melody.counterpoint", "Write first-species counterpoint",
            std::string("Writes a first-species counterpoint above a cantus firmus, one note per bar from the start bar, "
                        "inside the counterpoint register (default 48..84), and reports any rule violations found by the checker.") + spanText,
            melodyInput({{"cantus", cantus}, {"strict", parse(R"({"type":"boolean"})")},
                         {"show_rejects", parse(R"js({"type":"boolean","description":"also list the candidates the search rejected (MG-1541; same counterpoint)"})js")},
                         {"show_rules", parse(R"js({"type":"boolean","description":"also list every hard rule and the soft-rule violation count, kept apart (MG-1545; same counterpoint)"})js")}},
                        {"cantus"}, false, false),
            melodyOutput({{"counter", parse(R"({"type":"array","items":{"type":"integer","minimum":0,"maximum":127}})")},
                          {"cantus_notes", parse(R"({"type":"array","items":{"type":"object"}})")},
                          {"violations", parse(R"({"type":"array","items":{"type":"object","required":["index","rule"],"properties":{"index":{"type":"integer"},"rule":{"type":"string"}}}})")},
                          {"rejected", parse(R"({"type":"array","maxItems":256,"items":{"type":"object","required":["index","pitch","previous","rule"],"properties":{"index":{"type":"integer"},"pitch":{"type":"integer"},"previous":{"type":"integer"},"rule":{"type":"string"}}}})")},
                          {"rejected_total", parse(R"({"type":"integer","minimum":0})")},
                          {"rules", parse(R"({"type":"object","required":["hard","soft","soft_violations","hard_ok"],"properties":{
                            "hard":{"type":"array","maxItems":32,"items":{"type":"object","required":["rule","count"],"properties":{"rule":{"type":"string"},"count":{"type":"integer","minimum":0}}}},
                            "soft":{"type":"array","maxItems":32,"items":{"type":"object","required":["rule","count"],"properties":{"rule":{"type":"string"},"count":{"type":"integer","minimum":0}}}},
                            "soft_violations":{"type":"integer","minimum":0},"hard_ok":{"type":"boolean"}}})")}},
                         {"counter", "cantus_notes", "violations"}),
            {"catalog.read"}, SideEffect::ReadOnly, counterpoint);

    Json motifNames = Json::object();
    motifNames["type"] = Json("array");
    motifNames["minItems"] = Json(1);
    motifNames["maxItems"] = Json(64);
    motifNames["items"] = stringSchema(1, 4, "pitch name such as D5, F#4, Bb3, or r for a rest");
    Json rhythm = Json::object();
    rhythm["type"] = Json("array");
    rhythm["minItems"] = Json(1);
    rhythm["maxItems"] = Json(64);
    rhythm["items"] = stringSchema(1, 16, "duration as a fraction of a whole note, e.g. 1/4, 1/8, 3/8");
    addTool(r, "melody.apply_motif", "Replace a theme motif as a candidate",
            "Replaces the motif (pitches and rhythm) of a theme in an opened project's plan as a temporary candidate through an MGL "
            "transaction; tracks playing the theme are re-tiled, locked tracks and sections are refused, the base revision must match, "
            "and neither the project nor any file is changed. With track and section only that cell changes: the theme is "
            "cloned for the cell first (refused with mgl.clone.* when it cannot be, for example through a phrase).",
            objectSchema({{"session_id", parse(kSessionIdSchema)}, {"project_id", parse(kProjectIdSchema)}, {"candidate_id", parse(kCandidateIdSchema)},
                          {"base_revision", parse(kRevisionSchema)}, {"theme", stringSchema(1, 64, "theme name in the plan")}, {"motif", motifNames},
                          {"rhythm", rhythm},
                          {"track", laneRefSchema("with section: edit this plan track's cell only (the theme is cloned for it first)")},
                          {"section", stringSchema(1, 64, "with track: edit this section's cell only")}},
                         {"session_id", "project_id", "base_revision", "theme", "motif", "rhythm"}),
            withDroppedNotes(parse(R"({"type":"object","required":["candidate_id","project_id","base_revision","revision","notes_added","notes_removed","notes_modified","provenance"],"properties":{
              "candidate_id":{"type":"string","pattern":"^c_[0-9a-f]{32}$"},"project_id":{"type":"string"},"base_revision":{"type":"string"},"revision":{"type":"string"},
              "notes_added":{"type":"integer","minimum":0},"notes_removed":{"type":"integer","minimum":0},"notes_modified":{"type":"integer","minimum":0},
              "provenance":{"type":"object"},"theme_clone":{"type":"string"},"note":{"type":"string"}}})")),
            {"candidate.write", "score.read"}, SideEffect::CandidateWrite, applyMotif);
    addTool(r, "melody.harmonize", "Propose chords under a melody",
            "Writes a chord track under a melody track, the same chords and notes as the command midigenesis harmonize, and keeps the "
            "result as a temporary candidate: the song's chords in the melody's bars become the new ones and every other track stays. "
            "Locked chords, sections and regions keep theirs, the base revision must match, and neither the project nor any file is changed.",
            objectSchema({{"session_id", parse(kSessionIdSchema)}, {"project_id", parse(kProjectIdSchema)}, {"candidate_id", parse(kCandidateIdSchema)},
                          {"base_revision", parse(kRevisionSchema)}, {"melody", laneRefSchema("the melody track")},
                          {"grammar", enumSchema({"pop", "classical", "jazz", "trance", "ambient", "modal"}, "style of the chord steps (default pop)")},
                          {"split", parse(R"J({"type":"boolean","description":"allow two chords in a bar when one does not fit (default true)"})J")},
                          {"name", stringSchema(1, 64, "name of the new chord track (default Harmony); must be free")}},
                         {"session_id", "project_id", "base_revision", "melody"}),
            parse(R"({"type":"object","required":["candidate_id","project_id","base_revision","revision","track","bars","progression","progression_total",
              "strong_notes","strong_chord_tones","distinct_chords","chords_replaced","protected_spans","notes_added","old_players","note","provenance"],"properties":{
              "candidate_id":{"type":"string","pattern":"^c_[0-9a-f]{32}$"},"project_id":{"type":"string"},"base_revision":{"type":"string"},"revision":{"type":"string"},
              "track":{"type":"string"},"bars":{"type":"object","required":["first","last"],"properties":{"first":{"type":"integer","minimum":1},"last":{"type":"integer","minimum":1}}},
              "progression":{"type":"array","maxItems":512,"items":{"type":"string"}},"progression_total":{"type":"integer","minimum":0},
              "strong_notes":{"type":"integer","minimum":0},"strong_chord_tones":{"type":"integer","minimum":0},"distinct_chords":{"type":"integer","minimum":0},
              "chords_replaced":{"type":"integer","minimum":0},"protected_spans":{"type":"integer","minimum":0},"notes_added":{"type":"integer","minimum":0},
              "old_players":{"type":"array","maxItems":64,"items":{"type":"string"}},"note":{"type":"string"},"provenance":{"type":"object"}}})"),
            {"candidate.write", "score.read"}, SideEffect::CandidateWrite, harmonizeTool);
}

}  // namespace mg::mcp
