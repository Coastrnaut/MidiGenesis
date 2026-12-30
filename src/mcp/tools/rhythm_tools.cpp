// MG-190 rhythm tools (contract: specs/190-mg-190-rhythm-tools/contracts/rhythm-tools.md).
// Read-only tools over the rhythm generators (drum styles, groove templates and feel transformations, accent patterns,
// polyrhythms, fills). Every result is tied to a passage - [start of start_bar, start of start_bar + bars) in the stated meter -
// and reports it (meter, ticks, bars, ticks per bar) with a preservation record: generator output starting outside the passage is
// dropped and output running past its end shortened (counted); transformations of a given line report onset shifts, bar
// changes, shortenings and added notes. All randomness comes from the explicit seed. rhythm.apply regenerates a drum region as a
// workspace candidate through MGL adjust_track + regenerate_phrase (locks and base revision enforced by the transaction engine;
// nothing written to disk) and checks that the candidate keeps the base's meters, sections and total bars.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/generators/rhythm_guide.h"
#include "midigenesis/generators/drum_feel.h"
#include "midigenesis/generators/groove_algorithms.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/transaction.h"
#include "../music_context.h"
#include "tool_support.h"

namespace mg::mcp {

namespace {

using namespace support;
using namespace music;

constexpr int kToolVersion = 1;
constexpr std::size_t kMaxLineNotes = 1024;

const gen::GeneratorRegistry& registry() { return gen::GeneratorRegistry::builtin(); }

struct Passage {
    Tick t0 = 0, t1 = 0, barTicks = 0, beat = 0;
    int num = 4, den = 4, bars = 0;
};

Passage passageOf(const BuiltContext& bc) {
    const auto& in = bc.input;
    const TimeMap& tm = in.ctx.timeMap;
    const MeterChange mc = tm.meterAtBar(in.startBar);
    return Passage{tm.barToTick(in.startBar), tm.barToTick(in.startBar + in.bars), tm.ticksPerBar(in.startBar), tm.ticksPerBeat(in.startBar),
                   mc.numerator, mc.denominator, in.bars};
}

struct Preservation {
    std::int64_t notesIn = 0, notesOut = 0, dropped = 0, shortened = 0, added = 0, maxShift = 0, barChanges = 0;
};

// FR-006 guard: drop notes starting outside [t0, t1), shorten notes ending after t1; sorted by start then pitch.
void guard(std::vector<Note>& notes, const Passage& p, Preservation& pr) {
    std::vector<Note> out;
    for (Note n : notes) {
        if (n.duration <= 0 || n.start < p.t0 || n.start >= p.t1) { ++pr.dropped; continue; }
        if (n.end() > p.t1) { n.duration = p.t1 - n.start; ++pr.shortened; }
        n.velocity = std::clamp(n.velocity, 1, 127);
        out.push_back(n);
    }
    std::stable_sort(out.begin(), out.end(), [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.pitch < y.pitch; });
    notes = std::move(out);
    pr.notesOut = static_cast<std::int64_t>(notes.size());
}

std::optional<ToolOutcome> tooMany(std::size_t n) {
    if (n <= kMaxGeneratedNotes) return std::nullopt;
    return fail("mcp.rhythm.too_many_notes", std::to_string(n) + " notes exceed the limit of " + std::to_string(kMaxGeneratedNotes) + "; request fewer bars");
}

Json rhythmResult(const char* tool, std::vector<Note> notes, const BuiltContext& bc, Preservation pr, std::optional<std::int64_t> seed,
                  std::initializer_list<std::pair<const char*, Json>> params, std::initializer_list<std::pair<const char*, Json>> extra = {}) {
    const Passage p = passageOf(bc);
    guard(notes, p, pr);
    Json r = Json::object();
    r["notes"] = notesJson(notes, bc.input.ctx.timeMap);
    Json meter = Json::object();
    meter["numerator"] = Json(p.num);
    meter["denominator"] = Json(p.den);
    Json ps = Json::object();
    ps["meter"] = std::move(meter);
    ps["start_tick"] = Json(static_cast<std::int64_t>(p.t0));
    ps["end_tick"] = Json(static_cast<std::int64_t>(p.t1));
    ps["bars"] = Json(p.bars);
    ps["ticks_per_bar"] = Json(static_cast<std::int64_t>(p.barTicks));
    r["passage"] = std::move(ps);
    Json pv = Json::object();
    const int reqNum = static_cast<int>(bc.summary["meter"]["numerator"].asInt());
    const int reqDen = static_cast<int>(bc.summary["meter"]["denominator"].asInt());
    pv["meter_unchanged"] = Json(reqNum == p.num && reqDen == p.den && p.t1 - p.t0 == static_cast<Tick>(p.bars) * p.barTicks);
    pv["span_ticks"] = Json(static_cast<std::int64_t>(p.t1 - p.t0));
    pv["notes_in"] = Json(pr.notesIn);
    pv["notes_out"] = Json(pr.notesOut);
    pv["dropped"] = Json(pr.dropped);
    pv["shortened"] = Json(pr.shortened);
    pv["added"] = Json(pr.added);
    pv["max_onset_shift"] = Json(pr.maxShift);
    pv["bar_changes"] = Json(pr.barChanges);
    r["preservation"] = std::move(pv);
    Json prov = Json::object();
    prov["tool"] = Json(tool);
    prov["tool_version"] = Json(kToolVersion);
    if (seed) prov["seed"] = Json(*seed);
    prov["context"] = bc.summary;
    Json pa = Json::object();
    for (const auto& [k, v] : params) pa[k] = v;
    prov["params"] = std::move(pa);
    r["provenance"] = std::move(prov);
    for (const auto& [k, v] : extra) r[k] = v;
    return r;
}

std::optional<ToolOutcome> contextFor(const Json& a, BuiltContext& bc, TrackRole role) {
    if (auto e = buildContext(a, role, bc)) return contextFailure(*e);
    return std::nullopt;
}

// Reads a given line; every note must lie inside the passage (FR-006 input side).
std::optional<ToolOutcome> lineFrom(const Json& a, const Passage& p, std::vector<Note>& out) {
    const auto& list = a["notes"].asArray();
    for (std::size_t i = 0; i < list.size(); ++i) {
        Note n;
        n.id = static_cast<StableId>(i + 1);
        n.start = list[i]["start"].asInt();
        n.duration = list[i]["duration"].asInt();
        n.pitch = static_cast<int>(list[i]["pitch"].asInt());
        n.velocity = static_cast<int>(list[i]["velocity"].asInt(90));
        if (n.start < p.t0 || n.end() > p.t1)
            return fail("mcp.rhythm.span", "note " + std::to_string(i) + " lies outside the passage", "/notes/" + std::to_string(i));
        out.push_back(n);
    }
    return std::nullopt;
}

// Compares a transformed line with its input (input notes first in input order, then added notes).
void compareLines(const std::vector<Note>& in, const std::vector<Note>& out, const TimeMap& tm, Preservation& pr) {
    pr.notesIn = static_cast<std::int64_t>(in.size());
    pr.added = static_cast<std::int64_t>(out.size()) - static_cast<std::int64_t>(std::min(in.size(), out.size()));
    for (std::size_t i = 0; i < std::min(in.size(), out.size()); ++i) {
        pr.maxShift = std::max<std::int64_t>(pr.maxShift, std::llabs(static_cast<long long>(out[i].start - in[i].start)));
        if (tm.tickToBar(out[i].start).bar != tm.tickToBar(in[i].start).bar) ++pr.barChanges;
        if (out[i].duration < in[i].duration) ++pr.shortened;
    }
}

// ---------------- tools ----------------

ToolOutcome drums(const Json& a, ToolContext&) {
    BuiltContext bc;
    if (auto e = contextFor(a, bc, TrackRole::Drums)) return *e;
    gen::DrumSpec s;
    s.style = a["style"].asString(s.style);
    s.startBar = bc.input.startBar;
    s.bars = bc.input.bars;
    s.energy = a["energy"].asDouble(s.energy);
    s.ghostNotes = a["ghost_notes"].asDouble(s.ghostNotes);
    s.fillAtEnd = a["fill_at_end"].asBool(s.fillAtEnd);
    s.rules = static_cast<int>(a["rules"].asInt(1));  // MG-1550/MG-1493: the schema allows only 1 or 2
    const std::int64_t seed = a["seed"].asInt();
    RandomStream rng(static_cast<std::uint64_t>(seed));
    // MG-3497: additive_groups writes the additive x/8 pattern (eighth-note unit) instead of a style; hats_per_unit sets
    // the hats' density apart from the unit. The passage's meter must be filled by the groups (rhythm.meter_mismatch).
    const bool additive = a.contains("additive_groups");
    if (!additive && a.contains("hats_per_unit"))
        return fail("mcp.rhythm.additive", "hats_per_unit needs additive_groups", "/hats_per_unit");
    if (additive && (a.contains("style") || a.contains("rules")))
        return fail("mcp.rhythm.additive", "additive_groups replaces style and rules; give one or the other", "/additive_groups");
    // MG-3497 follow-up (lead 2026-12-13 00:53): the additive pattern has no energy, ghost notes or closing fill, so these
    // are refused like style instead of being accepted, ignored and listed as used.
    for (const char* unused : {"energy", "ghost_notes", "fill_at_end"})
        if (additive && a.contains(unused))
            return fail("mcp.rhythm.additive", std::string("additive_groups does not use ") + unused + "; leave it out", std::string("/") + unused);
    std::vector<int> groups;
    for (const auto& g : a["additive_groups"].asArray()) groups.push_back(static_cast<int>(g.asInt()));
    auto notes = additive ? gen::additiveDrumPattern(gen::AdditiveDrumSpec{groups, bc.input.ctx.timeMap.ppq() / 2, s.startBar, s.bars,
                                                                           static_cast<int>(a["hats_per_unit"].asInt(1))},
                                                     bc.input.ctx.timeMap)
                          : gen::generateDrums(s, bc.input.ctx, rng);
    if (additive) {  // provenance names what was played, never the unused default style
        s.style = "additive";
        for (std::size_t i = 0; i < groups.size(); ++i) s.style += (i ? "+" : " ") + std::to_string(groups[i]);
        if (a.contains("hats_per_unit")) s.style += ", hats per unit " + std::to_string(a["hats_per_unit"].asInt());
    }
    if (!notes.ok()) return fail(notes.error());
    if (auto e = tooMany(notes.value().size())) return *e;
    Preservation pr;
    pr.notesIn = static_cast<std::int64_t>(notes.value().size());
    const int feel = static_cast<int>(a["feel_percent"].asInt(0));  // MG-2072
    // The parameters used: an additive pattern lists only its grouping (in style) and hats per unit.
    JsonObject used;
    used["style"] = Json(s.style);
    if (additive) {
        used["hats_per_unit"] = Json(a["hats_per_unit"].asInt(1));
    } else {
        used["energy"] = Json(s.energy);
        used["ghost_notes"] = Json(s.ghostNotes);
        used["fill_at_end"] = Json(s.fillAtEnd);
    }
    auto withUsed = [&](Json r) {
        for (auto& [k, v] : used) r["provenance"]["params"][k] = std::move(v);
        return r;
    };
    if (feel > 0) {
        auto moved = gen::applyDrumFeel(notes.value(), bc.input.ctx.timeMap, true, feel, static_cast<std::uint64_t>(seed));
        compareLines(notes.value(), moved, bc.input.ctx.timeMap, pr);
        used["feel_percent"] = Json(feel);
        used["feel_values"] = Json(gen::kDrumFeelValuesLabel);
        return ok(withUsed(rhythmResult("rhythm.drums", std::move(moved), bc, pr, seed, {})));
    }
    return ok(withUsed(rhythmResult("rhythm.drums", notes.value(), bc, pr, seed, {})));
}

ToolOutcome groove(const Json& a, ToolContext&) {
    const bool hasTemplate = a.contains("template"), hasFeel = a.contains("feel");
    if (hasTemplate == hasFeel) return fail("mcp.rhythm.groove_choice", "give exactly one of template or feel", "/template");
    BuiltContext bc;
    if (auto e = contextFor(a, bc, TrackRole::Lead)) return *e;
    const Passage p = passageOf(bc);
    std::vector<Note> in;
    if (auto e = lineFrom(a, p, in)) return *e;
    const double amount = a["amount"].asDouble(1.0);
    const std::int64_t seed = a["seed"].asInt();
    RandomStream rng(static_cast<std::uint64_t>(seed));
    std::vector<Note> out;
    std::string method;
    if (hasTemplate) {
        auto g = gen::findGroove(a["template"].asString());
        if (!g.ok()) return fail(g.error());
        out = gen::applyGroove(in, g.value(), amount, bc.input.ctx);
        method = "template:" + g.value().name;
    } else {
        auto r = gen::groovealg::applyGrooveAlgorithm(a["feel"].asString(), in, bc.input, amount, rng);
        if (!r.ok()) return fail(r.error());
        out = std::move(r).take();
        method = "feel:" + a["feel"].asString();
    }
    if (auto e = tooMany(out.size())) return *e;
    Preservation pr;
    compareLines(in, out, bc.input.ctx.timeMap, pr);
    return ok(rhythmResult("rhythm.groove", std::move(out), bc, pr, seed, {{"method", Json(method)}, {"amount", Json(amount)}}));
}

ToolOutcome accent(const Json& a, ToolContext&) {
    BuiltContext bc;
    if (auto e = contextFor(a, bc, TrackRole::Lead)) return *e;
    const Passage p = passageOf(bc);
    std::vector<Note> in;
    if (auto e = lineFrom(a, p, in)) return *e;
    const std::string pattern = a["pattern"].asString();
    const int steps = static_cast<int>(a["steps"].asInt(8)), pulses = static_cast<int>(a["pulses"].asInt(3)),
              rotation = static_cast<int>(a["rotation"].asInt(0));
    const int strong = static_cast<int>(a["strong"].asInt(112)), medium = static_cast<int>(a["medium"].asInt(92)),
              weak = static_cast<int>(a["weak"].asInt(68));
    const double amount = a["amount"].asDouble(1.0);
    const TimeMap& tm = bc.input.ctx.timeMap;
    std::vector<bool> euclid;
    if (pattern == "euclidean") {
        if (pulses > steps) return fail("mcp.rhythm.grid", "pulses must not exceed steps", "/pulses");
        if (p.barTicks % steps != 0)
            return fail("mcp.rhythm.grid", "a bar of " + std::to_string(p.barTicks) + " ticks cannot be split into " + std::to_string(steps) + " equal steps", "/steps");
        euclid = gen::euclidean(pulses, steps, rotation);
    }
    std::vector<Note> out = in;
    for (auto& n : out) {
        const BarPosition bp = tm.tickToBar(n.start);
        const Tick beat = tm.ticksPerBeat(bp.bar);
        const bool onBeat = bp.tickInBar % beat == 0;
        int target = weak;
        if (pattern == "metric") {
            target = bp.tickInBar == 0 ? strong : onBeat ? medium : weak;
        } else if (pattern == "backbeat") {
            target = onBeat ? ((bp.tickInBar / beat) % 2 == 1 ? strong : medium) : weak;
        } else {
            const Tick step = tm.ticksPerBar(bp.bar) / steps;
            const bool onStep = step > 0 && bp.tickInBar % step == 0;
            const std::size_t idx = onStep ? static_cast<std::size_t>(bp.tickInBar / step) : 0;
            target = onStep && idx < euclid.size() && euclid[idx] ? strong : onStep ? medium : weak;
        }
        n.velocity = std::clamp(static_cast<int>(std::lround(n.velocity + amount * (target - n.velocity))), 1, 127);
    }
    Preservation pr;
    compareLines(in, out, tm, pr);
    return ok(rhythmResult("rhythm.accent", std::move(out), bc, pr, std::nullopt,
                           {{"pattern", Json(pattern)}, {"steps", Json(steps)}, {"pulses", Json(pulses)}, {"rotation", Json(rotation)},
                            {"strong", Json(strong)}, {"medium", Json(medium)}, {"weak", Json(weak)}, {"amount", Json(amount)}}));
}

ToolOutcome polyrhythm(const Json& a, ToolContext&) {
    BuiltContext bc;
    if (auto e = contextFor(a, bc, TrackRole::Percussion)) return *e;
    const Passage p = passageOf(bc);
    const int cycleBars = static_cast<int>(a["cycle_bars"].asInt(1));
    if (p.bars % cycleBars != 0)
        return fail("mcp.rhythm.cycle", "bars (" + std::to_string(p.bars) + ") must be a multiple of cycle_bars (" + std::to_string(cycleBars) + ")", "/cycle_bars");
    std::vector<int> ratios;
    for (const auto& r : a["ratios"].asArray()) ratios.push_back(static_cast<int>(r.asInt()));
    static const int kDefaultPitches[] = {36, 42, 38, 46};
    std::vector<int> pitches;
    if (a.contains("pitches")) {
        for (const auto& x : a["pitches"].asArray()) pitches.push_back(static_cast<int>(x.asInt()));
        if (pitches.size() != ratios.size()) return fail("mcp.rhythm.pitches", "give one pitch per ratio", "/pitches");
    } else {
        for (std::size_t i = 0; i < ratios.size(); ++i) pitches.push_back(kDefaultPitches[i]);
    }
    const double gate = a["gate"].asDouble(0.5);
    const Tick cycle = static_cast<Tick>(cycleBars) * p.barTicks;
    auto layers = gen::polyrhythm(ratios, cycle);
    if (!layers.ok()) return errorOutcome(layers.error().code + ": " + layers.error().message, "/ratios");
    std::vector<Note> notes;
    JsonArray lj;
    for (std::size_t li = 0; li < layers.value().size(); ++li) {
        const auto& l = layers.value()[li];
        const Tick interval = cycle / l.pulses;
        const Tick dur = std::max<Tick>(1, static_cast<Tick>(gate * static_cast<double>(interval)));
        for (Tick c = p.t0; c < p.t1; c += cycle)
            for (Tick on : l.onsets) notes.push_back(Note{0, c + on, dur, pitches[li], on == 0 ? 100 : 80});
        Json e = Json::object();
        e["ratio"] = Json(l.pulses);
        e["pitch"] = Json(pitches[li]);
        e["onsets_per_cycle"] = Json(static_cast<std::int64_t>(l.onsets.size()));
        e["interval_ticks"] = Json(static_cast<std::int64_t>(interval));
        lj.push_back(std::move(e));
    }
    if (auto e = tooMany(notes.size())) return *e;
    Preservation pr;
    pr.notesIn = static_cast<std::int64_t>(notes.size());
    JsonArray rj;
    for (int r : ratios) rj.emplace_back(r);
    return ok(rhythmResult("rhythm.polyrhythm", std::move(notes), bc, pr, std::nullopt,
                           {{"ratios", Json(std::move(rj))}, {"cycle_bars", Json(cycleBars)}, {"gate", Json(gate)}},
                           {{"layers", Json(std::move(lj))}}));
}

ToolOutcome fill(const Json& a, ToolContext&) {
    BuiltContext bc;
    if (auto e = contextFor(a, bc, TrackRole::Drums)) return *e;
    const Passage p = passageOf(bc);
    const int w = static_cast<int>(a["window_beats"].asInt(4));
    const Tick beat = bc.input.ctx.timeMap.ticksPerBeat(std::max(0, bc.input.startBar + bc.input.bars - 1));
    if (static_cast<Tick>(w) * beat > p.t1 - p.t0)
        return fail("mcp.rhythm.window", std::to_string(w) + " beats do not fit in the passage", "/window_beats");
    gen::TransitionSpec s;
    s.kind = "fill";
    s.boundaryBar = bc.input.startBar + bc.input.bars;
    s.windowBeats = w;
    RandomStream rng(0);
    auto notes = gen::generateTransition(s, bc.input.ctx, bc.input.ctx.key, rng);
    if (!notes.ok()) return fail(notes.error());
    if (auto e = tooMany(notes.value().size())) return *e;
    Preservation pr;
    pr.notesIn = static_cast<std::int64_t>(notes.value().size());
    Json win = Json::object();
    win["start_tick"] = Json(static_cast<std::int64_t>(p.t1 - static_cast<Tick>(w) * beat));
    win["end_tick"] = Json(static_cast<std::int64_t>(p.t1));
    return ok(rhythmResult("rhythm.fill", notes.value(), bc, pr, std::nullopt, {{"window_beats", Json(w)}}, {{"window", win}}));
}

// ---------------- rhythm.apply ----------------

bool servesRhythm(const gen::StrategyInfo& s) {
    return std::any_of(s.roles.begin(), s.roles.end(), [](TrackRole r) { return r == TrackRole::Drums || r == TrackRole::Percussion; });
}

std::vector<std::string> rhythmStrategies() {
    std::vector<std::string> ids;
    for (const auto& s : registry().list())
        if (servesRhythm(s)) ids.push_back(s.id);
    return ids;
}

bool sameMeters(const mgl::Project& x, const mgl::Project& y) {
    const auto& a = x.plan.meters;
    const auto& b = y.plan.meters;
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].numerator != b[i].numerator || a[i].denominator != b[i].denominator || a[i].bar != b[i].bar) return false;
    const auto& c = x.score.timeMap.meters();
    const auto& d = y.score.timeMap.meters();
    if (c.size() != d.size()) return false;
    for (std::size_t i = 0; i < c.size(); ++i)
        if (c[i].bar != d[i].bar || c[i].numerator != d[i].numerator || c[i].denominator != d[i].denominator) return false;
    return true;
}

bool sameSections(const mgl::Project& x, const mgl::Project& y) {
    const auto& a = x.plan.sections;
    const auto& b = y.plan.sections;
    if (a.size() != b.size() || x.score.sections.size() != y.score.sections.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].name != b[i].name || a[i].bars != b[i].bars) return false;
    for (std::size_t i = 0; i < x.score.sections.size(); ++i)
        if (x.score.sections[i].startBar != y.score.sections[i].startBar || x.score.sections[i].bars != y.score.sections[i].bars) return false;
    return true;
}

ToolOutcome apply(const Json& a, ToolContext& ctx) {
    const std::string strategy = a["strategy"].asString();
    auto info = registry().info(strategy);
    if (!info.ok()) return errorOutcome(info.error().code + ": " + info.error().message, "/strategy");
    // MG-1492: fill_before names a section; the region is the one bar just before it, and the track's engine is set
    // back after that bar is regenerated, so only that bar changes.
    const bool hasFill = a.contains("fill_before");
    const bool hasSection = a.contains("section");
    const bool hasBars = a.contains("from_bar") || a.contains("to_bar");
    if ((hasSection ? 1 : 0) + (hasBars ? 1 : 0) + (hasFill ? 1 : 0) != 1)
        return fail("mcp.generator.region", "give exactly one of section, from_bar and to_bar, or fill_before", "/section");
    if (hasBars && (!a.contains("from_bar") || !a.contains("to_bar") || a["from_bar"].asInt() > a["to_bar"].asInt()))
        return fail("mcp.generator.region", "from_bar and to_bar are both required and from_bar <= to_bar", "/from_bar");
    auto target = resolveTarget(a, ctx);
    if (!target.ok()) return fail(target.error());
    const mgl::Project base = *target.value().project;
    // MG-3591 (FR-006): a name or "id:<n>"; a shared name is refused, never the first match.
    const auto trackRef = resolvePlanTrackRef(base.score, base.plan, a["track"].asString());
    if (!trackRef.ok()) return fail(trackRef.error().code, trackRef.error().message, "/track");
    const std::string track = trackRef.value();
    int fillBar = 0;  // 1-based MGL bar of the fill (MG-1492)
    if (hasFill) {
        int start = 1;
        bool found = false;
        for (const auto& sec : base.plan.sections) {
            if (sec.name == a["fill_before"].asString()) { found = true; break; }
            start += sec.bars;
        }
        if (!found) return fail("mcp.rhythm.fill_section", "the plan has no section '" + a["fill_before"].asString() + "'", "/fill_before");
        if (start == 1) return fail("mcp.rhythm.fill_section", "section '" + a["fill_before"].asString() + "' is the first; there is no bar before it", "/fill_before");
        fillBar = start - 1;
    }
    const int fromBar = hasFill ? fillBar : static_cast<int>(a["from_bar"].asInt());
    const int toBar = hasFill ? fillBar : static_cast<int>(a["to_bar"].asInt());
    // Provenance must name the strategy actually used: refuse regions where a section override selects another engine.
    int bar = 1;
    for (const auto& sec : base.plan.sections) {
        const int first = bar, last = bar + sec.bars - 1;
        bar += sec.bars;
        const bool inRegion = hasSection ? sec.name == a["section"].asString() : first <= toBar && last >= fromBar;
        if (!inRegion) continue;
        for (const auto& t : base.plan.tracks) {
            if (t.name != track) continue;
            for (const auto& o : t.overrides)
                if (o.section == sec.name && !o.mute && o.engine && *o.engine != strategy)
                    return fail("mcp.generator.section_override",
                                "track '" + track + "' uses engine '" + *o.engine + "' in section '" + sec.name + "'; choose a region outside it");
        }
    }
    mgl::Transaction tx;
    tx.baseRevision = a["base_revision"].asString();
    mgl::TxOp adjust;
    adjust.kind = mgl::TxOpKind::AdjustTrack;
    adjust.track = track;
    adjust.engine = strategy;
    mgl::TxOp regen;
    regen.kind = mgl::TxOpKind::RegeneratePhrase;
    regen.track = track;
    const std::uint64_t seed = static_cast<std::uint64_t>(a["seed"].asInt());
    regen.seed = seed;
    if (hasSection) regen.section = a["section"].asString();
    else {
        regen.from = fromBar;
        regen.to = toBar;
    }
    tx.ops = {adjust, regen};
    if (hasFill) {  // set the engine back: the fill is one bar, the track keeps its own engine
        mgl::TxOp restore;
        restore.kind = mgl::TxOpKind::AdjustTrack;
        restore.track = track;
        restore.engine = std::string();
        for (const auto& t : base.plan.tracks)
            if (t.name == track && t.engine) restore.engine = *t.engine;
        tx.ops.push_back(restore);
    }
    const std::string sid = a["session_id"].asString();
    auto c = ctx.workspace->createCandidate(sid, a["project_id"].asString(), tx, a["candidate_id"].asString(""));
    if (!c.ok()) return fail(c.error());
    const Candidate& cand = *c.value();
    const bool meters = sameMeters(base, cand.project), sections = sameSections(base, cand.project);
    const int barsBefore = base.score.totalBars(), barsAfter = cand.project.score.totalBars();
    if (!meters || !sections || barsBefore != barsAfter) {
        const std::string cid = cand.id;
        (void)ctx.workspace->discardCandidate(sid, cid);
        return fail("mcp.rhythm.meter_changed", "the regenerated candidate changed meters, sections or length; it was discarded");
    }
    Json r = Json::object();
    r["candidate_id"] = Json(cand.id);
    r["project_id"] = Json(cand.projectId);
    r["base_revision"] = Json(cand.baseRevision);
    r["revision"] = Json(cand.revision);
    r["notes_added"] = Json(static_cast<std::int64_t>(cand.diff.notesAdded.size()));
    r["notes_removed"] = Json(static_cast<std::int64_t>(cand.diff.notesRemoved.size()));
    r["notes_modified"] = Json(static_cast<std::int64_t>(cand.diff.notesModified.size()));
    Json pv = Json::object();
    pv["meters_unchanged"] = Json(meters);
    pv["sections_unchanged"] = Json(sections);
    pv["bars_before"] = Json(barsBefore);
    pv["bars_after"] = Json(barsAfter);
    r["preservation"] = std::move(pv);
    noteEngineSwaps(r, cand.engineSwaps);
    noteDroppedNotes(r, cand.droppedNotes);
    Json prov = Json::object();
    prov["tool"] = Json("rhythm.apply");
    prov["tool_version"] = Json(kToolVersion);
    prov["strategy"] = Json(strategy);
    prov["version"] = Json(info.value().version);
    prov["seed"] = Json(static_cast<std::int64_t>(seed));
    prov["track"] = Json(track);
    prov["section"] = Json(hasSection ? a["section"].asString() : std::string());
    prov["from_bar"] = Json(hasSection ? std::int64_t{0} : std::int64_t{fromBar});
    prov["to_bar"] = Json(hasSection ? std::int64_t{0} : std::int64_t{toBar});
    prov["method_origin"] = Json(clip(info.value().provenance));
    prov["transaction"] = Json(clip(mgl::transactionToJson(tx).dump(), 4096));
    r["provenance"] = std::move(prov);
    return ok(std::move(r));
}

// ---------------- schemas ----------------

Json passageInput(std::initializer_list<std::pair<const char*, Json>> extra, std::initializer_list<const char*> required, bool fullContext = false) {
    Json s = objectSchema({}, {});
    if (fullContext) {
        addContextProperties(s, false);
    } else {
        Json& p = s["properties"];
        p["meter"] = meterSchema();
        p["bpm"] = numberSchema(20, 400, "tempo in quarter notes per minute (default 120)");
        p["start_bar"] = intSchema(1, 1000, "first bar, 1-based (default 1)");
        p["bars"] = intSchema(1, kMaxBars, "number of bars (default 8)");
    }
    for (const auto& [k, v] : extra) s["properties"][k] = v;
    for (const char* r : required) s["required"].push(Json(r));
    return s;
}

Json rhythmOutput(std::initializer_list<std::pair<const char*, Json>> extra = {}, std::initializer_list<const char*> required = {}) {
    Json s = parse(R"({"type":"object","required":["notes","passage","preservation","provenance"],"properties":{
        "passage":{"type":"object","required":["meter","start_tick","end_tick","bars","ticks_per_bar"],"properties":{
          "meter":{"type":"object","required":["numerator","denominator"],"properties":{"numerator":{"type":"integer"},"denominator":{"type":"integer"}}},
          "start_tick":{"type":"integer","minimum":0},"end_tick":{"type":"integer","minimum":0},"bars":{"type":"integer","minimum":1},
          "ticks_per_bar":{"type":"integer","minimum":1}}},
        "preservation":{"type":"object","required":["meter_unchanged","span_ticks","notes_in","notes_out","dropped","shortened","added","max_onset_shift","bar_changes"],
          "properties":{"meter_unchanged":{"type":"boolean"},"span_ticks":{"type":"integer","minimum":0},"notes_in":{"type":"integer","minimum":0},
          "notes_out":{"type":"integer","minimum":0},"dropped":{"type":"integer","minimum":0},"shortened":{"type":"integer","minimum":0},
          "added":{"type":"integer","minimum":0},"max_onset_shift":{"type":"integer","minimum":0},"bar_changes":{"type":"integer","minimum":0}}},
        "provenance":{"type":"object","required":["tool","tool_version","context","params"],"properties":{"tool":{"type":"string"},
          "tool_version":{"type":"integer"},"seed":{"type":"integer","minimum":0},"context":{"type":"object"},"params":{"type":"object"}}}}})");
    Json notes = Json::object();
    notes["type"] = Json("array");
    notes["items"] = noteItemSchema();
    s["properties"]["notes"] = std::move(notes);
    for (const auto& [k, v] : extra) s["properties"][k] = v;
    for (const char* r : required) s["required"].push(Json(r));
    return s;
}

Json lineSchema() {
    Json noteIn = objectSchema({{"start", intSchema(0, 1000000000, "start tick (PPQ 480)")}, {"duration", intSchema(1, 1000000000, "duration in ticks")},
                                {"pitch", intSchema(0, 127, "MIDI pitch or percussion key")}, {"velocity", intSchema(1, 127, "velocity (default 90)")}},
                               {"start", "duration", "pitch"});
    Json s = Json::object();
    s["type"] = Json("array");
    s["minItems"] = Json(1);
    s["maxItems"] = Json(static_cast<std::int64_t>(kMaxLineNotes));
    s["items"] = std::move(noteIn);
    s["description"] = Json("the line to transform; every note must lie inside the passage");
    return s;
}

std::vector<std::string> grooveTemplateNames() {
    std::vector<std::string> v;
    for (const auto& g : gen::grooveTemplates()) v.push_back(g.name);
    return v;
}

std::vector<std::string> feelIds() {
    std::vector<std::string> v;
    for (const auto& s : registry().list())
        if (s.id.rfind("gv_", 0) == 0) v.push_back(s.id);
    return v;
}

}  // namespace

void registerRhythmTools(ToolRegistry& r) {
    const char* passageText = " Every event lies inside the passage (start of start_bar to the end of its last bar); the result reports the passage "
                              "(meter, ticks, bars, ticks per bar) and a preservation record; changes nothing.";
    addTool(r, "rhythm.drums", "Generate a drum part",
            std::string("Generates a General MIDI drum part in a named style over the passage with energy, ghost-note amount and an optional fill "
                        "in the last bar; deterministic from the seed.") + passageText,
            passageInput({{"seed", seedSchema()}, {"style", enumSchema(gen::drumStyles(), "drum style (default four_on_floor)")},
                          {"energy", numberSchema(0, 1, "energy 0..1 (default 0.7)")}, {"ghost_notes", numberSchema(0, 1, "ghost-note amount 0..1 (default 0.2)")},
                          {"fill_at_end", parse(R"J({"type":"boolean","description":"fill in the second half of the last bar (default true)"})J")},
                          {"additive_groups", parse(R"J({"type":"array","minItems":1,"maxItems":16,"items":{"type":"integer","minimum":1,"maximum":16},"description":"an additive grouping of the bar in eighth notes, for example [3,2,2] in 7/8: kick on every group start, snare on the last, hats on every eighth; replaces style and rules"})J")},
                          {"hats_per_unit", parse(R"J({"type":"integer","minimum":1,"maximum":4,"description":"with additive_groups: closed hats per eighth note (default 1); kicks and snares stay where they are"})J")},
                          {"rules", parse(R"J({"type":"integer","minimum":1,"maximum":2,"description":"drum rules: 1 = the pattern every stored song was made with (default); 2 = an open hi-hat replaces the closed one on its step, and below energy 0.5 the pattern plays fewer hits"})J")},
                          {"feel_percent", parse(R"J({"type":"integer","minimum":0,"maximum":100,"description":"small shift and loudness change for each drum by its place in the bar, the same in every bar; values by convention, not measured (default 0: off)"})J")}},
                         {"seed"}),
            rhythmOutput(), {"catalog.read"}, SideEffect::ReadOnly, drums);
    addTool(r, "rhythm.groove", "Apply a groove to a line",
            std::string("Applies a groove template (onset offsets and accents per grid step; every note stays in its bar) or a seeded feel "
                        "transformation (input pitches and durations kept; may add ghost notes) to a given line, with an amount 0..1. Onset "
                        "shifts, bar changes, shortenings and added notes are counted.") + passageText,
            passageInput({{"seed", seedSchema()}, {"notes", lineSchema()}, {"template", enumSchema(grooveTemplateNames(), "groove template")},
                          {"feel", enumSchema(feelIds(), "feel transformation (needs at least two bars and a register of two octaves)")},
                          {"amount", numberSchema(0, 1, "amount 0..1 (default 1; 0 is the identity)")}},
                         {"seed", "notes"}, true),
            rhythmOutput(), {"catalog.read"}, SideEffect::ReadOnly, groove);
    addTool(r, "rhythm.accent", "Accent a line",
            std::string("Sets velocities of a given line by an accent pattern - metric (downbeat strong, beat starts medium), backbeat (odd beat "
                        "indices strong) or euclidean (pulses over equal steps of each bar) - blended by amount. Onsets, durations and pitches "
                        "are unchanged.") + passageText,
            passageInput({{"notes", lineSchema()}, {"pattern", enumSchema({"metric", "backbeat", "euclidean"}, "accent pattern")},
                          {"pulses", intSchema(1, 32, "euclidean accents per bar (default 3)")}, {"steps", intSchema(1, 32, "euclidean steps per bar (default 8)")},
                          {"rotation", intSchema(0, 31, "euclidean rotation (default 0)")}, {"strong", intSchema(1, 127, "strong velocity (default 112)")},
                          {"medium", intSchema(1, 127, "medium velocity (default 92)")}, {"weak", intSchema(1, 127, "weak velocity (default 68)")},
                          {"amount", numberSchema(0, 1, "blend toward the pattern 0..1 (default 1)")}},
                         {"notes", "pattern"}),
            rhythmOutput(), {"catalog.read"}, SideEffect::ReadOnly, accent);
    Json ratios = Json::object();
    ratios["type"] = Json("array");
    ratios["minItems"] = Json(2);
    ratios["maxItems"] = Json(4);
    ratios["items"] = intSchema(1, 16, "pulses of the layer per cycle");
    Json pitches = Json::object();
    pitches["type"] = Json("array");
    pitches["minItems"] = Json(2);
    pitches["maxItems"] = Json(4);
    pitches["items"] = intSchema(0, 127, "pitch or percussion key of the layer");
    addTool(r, "rhythm.polyrhythm", "Generate a polyrhythm",
            std::string("Lays 2..4 layers of evenly spaced pulses (e.g. 3 against 2) over cycles of cycle_bars bars, repeated over the passage; "
                        "every onset is exact in ticks (a cycle a layer cannot divide exactly is refused); default pitches kick, closed hat, "
                        "snare, open hat.") + passageText,
            passageInput({{"ratios", ratios}, {"cycle_bars", intSchema(1, 4, "bars per cycle (default 1); bars must be a multiple")},
                          {"pitches", pitches}, {"gate", numberSchema(0.05, 1, "note length as a fraction of the layer interval (default 0.5)")}},
                         {"ratios"}),
            rhythmOutput({{"layers", parse(R"({"type":"array","items":{"type":"object","required":["ratio","pitch","onsets_per_cycle","interval_ticks"],
                "properties":{"ratio":{"type":"integer"},"pitch":{"type":"integer"},"onsets_per_cycle":{"type":"integer"},"interval_ticks":{"type":"integer"}}}})")}},
                         {"layers"}),
            {"catalog.read"}, SideEffect::ReadOnly, polyrhythm);
    addTool(r, "rhythm.fill", "Generate a drum fill",
            std::string("Generates a drum fill in sixteenth steps over the last window_beats beats of the passage, ending exactly at its end.") + passageText,
            passageInput({{"window_beats", intSchema(1, 16, "fill length in beats (default 4); must fit in the passage")}}, {}),
            rhythmOutput({{"window", parse(R"({"type":"object","required":["start_tick","end_tick"],"properties":{"start_tick":{"type":"integer"},"end_tick":{"type":"integer"}}})")}},
                         {"window"}),
            {"catalog.read"}, SideEffect::ReadOnly, fill);

    Json in = objectSchema({{"session_id", parse(kSessionIdSchema)}, {"project_id", parse(kProjectIdSchema)},
                            {"candidate_id", parse(kCandidateIdSchema)}, {"base_revision", parse(kRevisionSchema)},
                            {"track", laneRefSchema("drum or percussion track name in the plan")},
                            {"strategy", enumSchema(rhythmStrategies(), "registered strategy serving drums or percussion")},
                            {"seed", seedSchema()}, {"section", stringSchema(1, 64, "section to regenerate (or give from_bar/to_bar)")},
                            {"from_bar", intSchema(1, 100000, "first bar to regenerate (1-based, inclusive)")},
                            {"to_bar", intSchema(1, 100000, "last bar to regenerate (1-based, inclusive)")},
                            {"fill_before", stringSchema(1, 64, "regenerate only the one bar just before this section (use strategy tr_drum_fill for a fill); the track keeps its engine")}},
                           {"session_id", "project_id", "base_revision", "track", "strategy", "seed"});
    addTool(r, "rhythm.apply", "Regenerate a drum region as a candidate",
            "Sets a drum or percussion track's strategy and regenerates one section or bar range with an explicit seed, as a temporary "
            "candidate of an opened project (or of one of its candidates) through an MGL transaction: a locked track or section is refused, locked notes "
            "stay, the base revision must match, and the candidate's meters, sections and total bars are checked against the base "
            "(preservation). Neither the project nor any file is changed.",
            std::move(in),
            withDroppedNotes(withEngineSwaps(parse(R"({"type":"object","required":["candidate_id","project_id","base_revision","revision","notes_added","notes_removed","notes_modified","preservation","provenance"],"properties":{
              "candidate_id":{"type":"string","pattern":"^c_[0-9a-f]{32}$"},"project_id":{"type":"string"},"base_revision":{"type":"string"},"revision":{"type":"string"},
              "notes_added":{"type":"integer","minimum":0},"notes_removed":{"type":"integer","minimum":0},"notes_modified":{"type":"integer","minimum":0},
              "preservation":{"type":"object","required":["meters_unchanged","sections_unchanged","bars_before","bars_after"],"properties":{
                "meters_unchanged":{"type":"boolean"},"sections_unchanged":{"type":"boolean"},"bars_before":{"type":"integer"},"bars_after":{"type":"integer"}}},
              "provenance":{"type":"object","required":["tool","tool_version","strategy","version","seed","track","section","from_bar","to_bar","method_origin","transaction"],"properties":{
                "tool":{"type":"string"},"tool_version":{"type":"integer"},"strategy":{"type":"string"},"version":{"type":"integer"},"seed":{"type":"integer"},
                "track":{"type":"string"},"section":{"type":"string"},"from_bar":{"type":"integer"},"to_bar":{"type":"integer"},
                "method_origin":{"type":"string"},"transaction":{"type":"string"}}}}})"))),
            {"candidate.write", "score.read"}, SideEffect::CandidateWrite, apply);
}

}  // namespace mg::mcp
