// MG-638 whole-mix register planner for MGL plans. Contract: specs/638-mg-638-whole-mix-register-planner/contracts.
#include "midigenesis/mgl/register_plan.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"

namespace mg::mgl {
namespace {

using arrange::RegisterBand;

constexpr RegisterBand kUnderMelodyBand{38, 62};  // D2..D4: harmony kept below the melody lane

bool isDrumRole(TrackRole r) { return r == TrackRole::Drums || r == TrackRole::Percussion; }

std::vector<std::string> trackEngines(const TrackStmt& t) {
    std::vector<std::string> out;
    if (t.engine) out.push_back(*t.engine);
    for (const auto& o : t.overrides)
        if (o.engine && std::find(out.begin(), out.end(), *o.engine) == out.end()) out.push_back(*o.engine);
    return out;
}

std::optional<RegisterBand> writtenRegister(const TrackStmt& t) {
    if (!t.registerLow || !t.registerHigh) return std::nullopt;
    auto lo = pitchToMidi(*t.registerLow), hi = pitchToMidi(*t.registerHigh);
    if (!lo.ok() || !hi.ok() || lo.value() > hi.value()) return std::nullopt;
    return RegisterBand{lo.value(), hi.value()};
}

std::string fmtRate(double r) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.3f", r);
    return buf;
}

double mean(const std::vector<double>& v) {
    double s = 0;
    for (double x : v) s += x;
    return v.empty() ? 0.0 : s / double(v.size());
}

struct Part {
    std::size_t track = 0;
    TrackRole role = TrackRole::Other;
    bool engine = false;
    bool sustained = false;
    RegisterBand gate;
    std::optional<RegisterBand> current;
    RegisterBand observed;
    std::set<std::size_t> sections;  // arrangement section indices where the part plays (unmuted)
    std::vector<std::string> engines;
};

struct Probes {
    const gen::GeneratorRegistry& reg;
    std::map<std::tuple<std::string, int, int, int>, EngineProbe> cache;
    const EngineProbe& get(const std::string& e, TrackRole role, int lo, int hi) {
        auto key = std::make_tuple(e, static_cast<int>(role), lo, hi);
        auto it = cache.find(key);
        if (it == cache.end()) it = cache.emplace(key, probeEngine(e, role, lo, hi, reg)).first;
        return it->second;
    }
};

// Puts `want` inside the part's gate range and widens it to every engine's register minimum; nullopt when an engine
// still refuses (the caller keeps the current band).
std::optional<RegisterBand> fitBand(const Part& p, RegisterBand want, Probes& probes) {
    auto clampIn = [&](RegisterBand b) {
        const int width = std::min(b.high - b.low, p.gate.high - p.gate.low);
        if (b.low < p.gate.low) b.low = p.gate.low;
        if (b.low + width > p.gate.high) b.low = p.gate.high - width;
        b.high = b.low + width;
        return b;
    };
    RegisterBand b = clampIn(want);
    for (int round = 0; round < 2; ++round) {
        bool ok = true;
        for (const auto& e : p.engines) {
            if (!probes.reg.contains(e)) continue;
            const auto& pr = probes.get(e, p.role, b.low, b.high);
            if (!pr.known || pr.registerFeasible) continue;
            ok = false;
            if (!pr.minimumSpan) return std::nullopt;
            const int center = (b.low + b.high) / 2;
            b = clampIn({center - (*pr.minimumSpan + 1) / 2, center - (*pr.minimumSpan + 1) / 2 + *pr.minimumSpan});
        }
        if (ok) return b;
    }
    for (const auto& e : p.engines)
        if (probes.reg.contains(e)) {
            const auto& pr = probes.get(e, p.role, b.low, b.high);
            if (pr.known && !pr.registerFeasible) return std::nullopt;
        }
    return b;
}

std::size_t sharedSections(const Part& a, const Part& b) {
    std::size_t n = 0;
    for (auto s : a.sections) n += b.sections.count(s);
    return n;
}

enum class Group { Low, Melody, Comp, Arp, Sustain };
Group groupOf(TrackRole r) {
    switch (r) {
        case TrackRole::Bass: return Group::Low;
        case TrackRole::Lead:
        case TrackRole::Winds:
        case TrackRole::Brass: return Group::Melody;
        case TrackRole::Arpeggio: return Group::Arp;
        case TrackRole::Pad:
        case TrackRole::Strings: return Group::Sustain;
        default: return Group::Comp;
    }
}
std::vector<std::string> lanePreferences(Group g) {
    switch (g) {
        case Group::Low: return {"low"};
        case Group::Melody: return {"melody"};
        case Group::Arp: return {"high", "mid"};
        default: return {"mid", "high"};
    }
}

struct LaneLayout {
    std::map<std::size_t, std::string> lane;    // part index -> lane id
    std::map<std::size_t, std::string> reason;  // part index -> reason
};

LaneLayout assignLanes(const std::vector<Part>& parts, const std::vector<TrackStmt>& docTracks) {
    LaneLayout out;
    // fixed parts (themes) occupy their role's lane and are never sustained
    for (std::size_t i = 0; i < parts.size(); ++i)
        if (!parts[i].engine) out.lane[i] = arrange::laneForRole(parts[i].role).id;
    std::vector<std::size_t> order;
    for (Group g : {Group::Low, Group::Melody, Group::Comp, Group::Arp, Group::Sustain})
        for (std::size_t i = 0; i < parts.size(); ++i)
            if (parts[i].engine && groupOf(parts[i].role) == g) order.push_back(i);
    for (std::size_t i : order) {
        const auto prefs = lanePreferences(groupOf(parts[i].role));
        std::string chosen;
        std::size_t bestConflict = static_cast<std::size_t>(-1);
        std::string conflictWith;
        for (const auto& l : prefs) {
            std::size_t conflict = 0;
            std::string with;
            for (const auto& [j, lj] : out.lane) {
                if (lj != l || j == i) continue;
                if (!(parts[i].sustained || parts[j].sustained)) continue;
                const std::size_t shared = sharedSections(parts[i], parts[j]);
                if (shared && with.empty()) with = docTracks[parts[j].track].name;
                conflict += shared;
            }
            if (conflict < bestConflict) { bestConflict = conflict; chosen = l; conflictWith = with; }
            if (conflict == 0) break;
        }
        out.lane[i] = chosen;
        std::string r = "whole-mix " + chosen + " lane for the " + roleName(parts[i].role) + " role";
        if (chosen != prefs.front()) r += " (the " + prefs.front() + " lane already holds a part playing with it)";
        if (chosen == "high" && groupOf(parts[i].role) == Group::Sustain) r += "; sustained part placed above the melody";
        if (bestConflict > 0 && bestConflict != static_cast<std::size_t>(-1))
            r += "; still shares the band with " + conflictWith + " (mute one of them where both play)";
        out.reason[i] = r;
    }
    return out;
}

Document withBands(const Document& doc, const std::vector<std::pair<std::size_t, RegisterBand>>& bands) {
    Document d = doc;
    for (const auto& [t, b] : bands) {
        d.tracks[t].registerLow = theory::midiPitchName(b.low);
        d.tracks[t].registerHigh = theory::midiPitchName(b.high);
    }
    return d;
}

struct Measured {
    std::vector<double> rates;
    std::optional<Composition> first;  // composition of the first seed
    std::string failure;
    std::vector<Diagnostic> diagnostics;
    bool ok() const { return failure.empty(); }
};

Measured measure(const Document& d, const std::vector<std::uint64_t>& seeds, const gen::GeneratorRegistry& reg) {
    Measured m;
    for (auto seed : seeds) {
        CompileOptions o;
        o.seed = seed;
        o.registry = &reg;
        // Measure the engines the plan names: a section written by an MG-636 fallback engine is a different arrangement,
        // so a layout that only compiles through a fallback is a compile failure here (current plan: registers.compile;
        // candidate: discarded), never a suggestion that silently swaps an engine.
        o.engineFallback = false;
        auto r = compile(d, o);
        if (!r.ok()) {
            m.diagnostics = r.diagnostics;
            for (const auto& x : r.diagnostics)
                if (x.severity == Severity::Error) { m.failure = sanitizeText("seed " + std::to_string(seed) + ": " + x.message, 512); break; }
            if (m.failure.empty()) m.failure = "seed " + std::to_string(seed) + ": compile failed";
            return m;
        }
        m.rates.push_back(arrange::registerCollisions(*r.composition).rate);
        if (!m.first) m.first = std::move(*r.composition);
    }
    return m;
}

RegisterBand observedBand(const Composition& c, const std::string& name) {
    RegisterBand b{128, -1};
    for (const auto& t : c.tracks)
        if (t.name == name)
            for (const auto& n : t.notes) { b.low = std::min(b.low, n.pitch); b.high = std::max(b.high, n.pitch); }
    return b.valid() ? b : RegisterBand{};
}

std::vector<arrange::OverlapFlag> planOverlaps(const Document& d, const std::vector<Part>& parts, const Composition& c,
                                                const std::vector<std::string>& sectionNames) {
    const auto stats = arrange::registerCollisions(c);
    std::map<std::pair<std::string, std::string>, std::size_t> colliding;
    for (const auto& p : stats.pairs) {
        auto a = c.tracks[p.a].name, b = c.tracks[p.b].name;
        if (b < a) std::swap(a, b);
        colliding[{a, b}] += p.total();
    }
    std::vector<arrange::OverlapFlag> out;
    for (std::size_t x = 0; x < parts.size(); ++x)
        for (std::size_t y = x + 1; y < parts.size(); ++y) {
            const Part& a = parts[x];
            const Part& b = parts[y];
            if (!sharedSections(a, b)) continue;
            const auto& ta = d.tracks[a.track];
            const auto& tb = d.tracks[b.track];
            const RegisterBand ba = writtenRegister(ta).value_or(observedBand(c, ta.name));
            const RegisterBand bb = writtenRegister(tb).value_or(observedBand(c, tb.name));
            if (!ba.valid() || !bb.valid()) continue;
            const int overlap = std::min(ba.high, bb.high) - std::max(ba.low, bb.low);
            auto key = ta.name < tb.name ? std::make_pair(ta.name, tb.name) : std::make_pair(tb.name, ta.name);
            const std::size_t hits = colliding.count(key) ? colliding[key] : 0;
            if (overlap <= 0 && hits == 0) continue;
            arrange::OverlapFlag f;
            f.a = ta.name;
            f.b = tb.name;
            f.bandA = ba;
            f.bandB = bb;
            f.overlapSemitones = std::max(0, overlap);
            f.collidingNotes = hits;
            for (auto s : a.sections)
                if (b.sections.count(s) && s < sectionNames.size()) f.sections.push_back(sectionNames[s]);
            if (a.sustained && b.sustained)
                f.hint = "keep one sustained part per band: move '" + tb.name + "' above the melody or an octave lower, or mute it (IN " +
                         f.sections.front() + " { MUTE })";
            else
                f.hint = "give '" + ta.name + "' and '" + tb.name + "' their own bands (see the suggested layout)";
            out.push_back(std::move(f));
        }
    std::stable_sort(out.begin(), out.end(), [](const arrange::OverlapFlag& p, const arrange::OverlapFlag& q) {
        if (p.collidingNotes != q.collidingNotes) return p.collidingNotes > q.collidingNotes;
        if (p.overlapSemitones != q.overlapSemitones) return p.overlapSemitones > q.overlapSemitones;
        return std::tie(p.a, p.b) < std::tie(q.a, q.b);
    });
    if (out.size() > arrange::kMaxOverlapFlags) out.resize(arrange::kMaxOverlapFlags);
    return out;
}

}  // namespace

RegisterPlan planRegisters(const Document& doc, const RegisterPlanOptions& options) {
    RegisterPlan plan;
    const gen::GeneratorRegistry& reg = options.registry ? *options.registry : gen::GeneratorRegistry::builtin();
    plan.seeds = options.seeds;
    if (options.seeds.empty() || options.seeds.size() > kMaxRegisterSeeds) {
        plan.errorCode = "registers.seeds";
        plan.notes.push_back("give 1 to " + std::to_string(kMaxRegisterSeeds) + " seeds");
        return plan;
    }
    SemanticOptions so;
    so.registry = &reg;
    auto sem = validateSemantics(doc, so);
    if (!sem.ok()) {
        plan.errorCode = "registers.invalid";
        plan.diagnostics = sem.diagnostics;
        return plan;
    }
    auto tl = buildTimeline(doc);
    if (!tl.ok()) {
        plan.errorCode = "registers.invalid";
        plan.diagnostics = tl.diagnostics;
        return plan;
    }
    auto ar = compileArrangement(doc, *tl.timeline);
    if (!ar.ok()) {
        plan.errorCode = "registers.invalid";
        plan.diagnostics = ar.diagnostics;
        return plan;
    }
    const Arrangement& a = *ar.arrangement;
    std::vector<std::string> sectionNames;
    for (const auto& s : a.sections) sectionNames.push_back(s.name);

    Measured cur = measure(doc, options.seeds, reg);
    if (!cur.ok()) {
        plan.errorCode = "registers.compile";
        plan.diagnostics = cur.diagnostics;
        plan.notes.push_back(cur.failure);
        return plan;
    }
    plan.beforeRates = cur.rates;
    plan.beforeMean = mean(cur.rates);

    // ---- parts ----
    Probes probes{reg, {}};
    std::vector<Part> parts;
    for (std::size_t i = 0; i < doc.tracks.size() && i < a.tracks.size(); ++i) {
        if (isDrumRole(a.tracks[i].role)) continue;
        Part p;
        p.track = i;
        p.role = a.tracks[i].role;
        p.engines = trackEngines(doc.tracks[i]);
        p.engine = !p.engines.empty();
        const auto* tuned = theory::tunedRange(planTuning(doc), p.role, a.tracks[i].program);  // MG-3547
        const auto& prof = tuned ? *tuned : *theory::instrumentForTrack(p.role, a.tracks[i].program).profile;
        p.gate = {std::max(0, prof.low), std::min(127, prof.high)};
        p.current = writtenRegister(doc.tracks[i]);
        p.observed = observedBand(*cur.first, doc.tracks[i].name);
        for (const auto& cell : a.cells)
            if (cell.track == i && !cell.muted) p.sections.insert(cell.section);
        if (p.engine && reg.contains(p.engines.front())) {
            const auto& mid = arrange::lane("mid").band;
            const auto& pr = probes.get(p.engines.front(), p.role, std::max(p.gate.low, mid.low), std::min(p.gate.high, mid.high));
            p.sustained = pr.known && pr.registerFeasible && pr.meanPolyphony >= kSustainedPolyphony;
        }
        parts.push_back(std::move(p));
    }
    if (parts.empty()) plan.notes.push_back("no pitched parts: nothing to plan");

    // ---- candidates ----
    const LaneLayout lanes = assignLanes(parts, doc.tracks);
    std::map<std::size_t, std::string> reasons;  // part index -> reason (lanes)
    PlanCandidate cLanes, cMissing, cOct;
    cLanes.name = "lanes";
    cMissing.name = "lanes_missing";
    cOct.name = "octaves";
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (!parts[i].engine) continue;
        auto b = fitBand(parts[i], arrange::lane(lanes.lane.at(i)).band, probes);
        if (!b) { reasons[i] = "kept: the engine refuses the " + lanes.lane.at(i) + " lane"; continue; }
        reasons[i] = lanes.reason.at(i);
        cLanes.bands.emplace_back(parts[i].track, *b);
        if (!parts[i].current) cMissing.bands.emplace_back(parts[i].track, *b);
    }
    std::map<std::string, std::map<std::size_t, std::string>> candReasons;  // candidate -> part index -> reason
    for (std::size_t i = 0; i < parts.size(); ++i)
        if (reasons.count(i)) {
            candReasons["lanes"][i] = reasons[i];
            if (!parts[i].current) candReasons["lanes_missing"][i] = reasons[i];
        }
    // Octave refinement of a layout from its measured song: the score planner's octave moves of the engine tracks
    // (themes stay fixed), mapped back onto REGISTER bands (the layout's band, else REGISTER as written, else the notes).
    auto octaves = [&](const Composition& song, const std::vector<std::pair<std::size_t, RegisterBand>>& baseBands, PlanCandidate& out,
                       const std::string& from) {
        out.bands = baseBands;
        Composition c = song;
        std::set<std::string> movable;
        for (const auto& p : parts)
            if (p.engine) movable.insert(doc.tracks[p.track].name);
        for (auto& t : c.tracks) t.locked = !movable.count(t.name);
        const auto sp = arrange::planScoreRegisters(c);
        if (!sp.changed) return;
        auto& why = candReasons[out.name];
        for (std::size_t i = 0; i < parts.size(); ++i)
            if (candReasons[from].count(i)) why[i] = candReasons[from][i];
        for (const auto& tp : sp.tracks) {
            if (tp.shift == 0) continue;
            for (std::size_t i = 0; i < parts.size(); ++i) {
                if (doc.tracks[parts[i].track].name != tp.name || !parts[i].engine) continue;
                auto it = std::find_if(out.bands.begin(), out.bands.end(), [&](const auto& e) { return e.first == parts[i].track; });
                RegisterBand base = it != out.bands.end() ? it->second : parts[i].current.value_or(observedBand(song, tp.name));
                if (!base.valid()) continue;
                auto b = fitBand(parts[i], {base.low + tp.shift, base.high + tp.shift}, probes);
                if (!b) continue;
                const RegisterBand w = arrange::roleWindow(parts[i].role);  // the moved band's centre stays in the role window
                if ((b->low + b->high) / 2 < w.low || (b->low + b->high) / 2 > w.high) continue;
                if (it != out.bands.end()) it->second = *b;
                else out.bands.emplace_back(parts[i].track, *b);
                why[i] = std::string(from == "current" ? "" : why.count(i) ? why[i] + "; " : "") + "octave move " + (tp.shift > 0 ? "up " : "down ") +
                         std::to_string(std::abs(tp.shift) / 12) + (std::abs(tp.shift) == 12 ? " octave" : " octaves") + " measured on the compiled song";
            }
        }
    };
    std::vector<std::optional<Measured>> results;
    auto evaluate = [&](PlanCandidate& c) {
        bool same = true;
        for (const auto& [t, b] : c.bands) {
            auto w = writtenRegister(doc.tracks[t]);
            if (!w || !(*w == b)) same = false;
        }
        std::optional<Measured> m;
        if (same) {
            c.identicalToCurrent = true;
            c.compiled = true;
            c.rates = plan.beforeRates;
            c.meanRate = plan.beforeMean;
        } else {
            m = measure(withBands(doc, c.bands), options.seeds, reg);
            c.compiled = m->ok();
            c.failure = m->failure;
            c.rates = m->rates;
            c.meanRate = m->ok() ? mean(m->rates) : 0.0;
        }
        results.push_back(std::move(m));
        plan.candidates.push_back(c);
    };
    evaluate(cLanes);
    evaluate(cMissing);
    octaves(*cur.first, {}, cOct, "current");
    evaluate(cOct);
    PlanCandidate cLanesOct;
    cLanesOct.name = "lanes_octaves";
    if (results[0] && results[0]->ok()) octaves(*results[0]->first, cLanes.bands, cLanesOct, "lanes");
    else cLanesOct.bands = cLanes.bands;
    evaluate(cLanesOct);
    // Harmony under the melody: the same lanes with the middle lane lowered to D2..D4 so harmony and melody bands do not
    // overlap (lab folk/waltz layouts kept the accompaniment below the fiddle).
    PlanCandidate cUnder;
    cUnder.name = "lanes_under";
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (!parts[i].engine || !lanes.lane.count(i)) continue;
        const std::string& l = lanes.lane.at(i);
        auto b = fitBand(parts[i], l == "mid" ? kUnderMelodyBand : arrange::lane(l).band, probes);
        if (!b) continue;
        cUnder.bands.emplace_back(parts[i].track, *b);
        candReasons["lanes_under"][i] = reasons.count(i) ? reasons[i] + (l == "mid" ? "; middle lane lowered under the melody" : "") : "";
    }
    evaluate(cUnder);
    std::optional<std::size_t> best;
    for (std::size_t k = 0; k < plan.candidates.size(); ++k) {
        const auto& c = plan.candidates[k];
        if (!c.compiled || c.identicalToCurrent) continue;
        if (!best || c.meanRate < plan.candidates[*best].meanRate) best = k;
    }
    const Composition* afterComp = &*cur.first;
    if (best && plan.candidates[*best].meanRate < plan.beforeMean) {
        const auto& c = plan.candidates[*best];
        plan.chosen = c.name;
        plan.changed = true;
        plan.afterRates = c.rates;
        plan.afterMean = c.meanRate;
        plan.proposed = withBands(doc, c.bands);
        afterComp = &*results[*best]->first;
    } else {
        plan.afterRates = plan.beforeRates;
        plan.afterMean = plan.beforeMean;
        plan.proposed = doc;
    }
    if (auto f = formatText(*plan.proposed); f.ok()) plan.proposedText = *f.text;
    else plan.notes.push_back("the proposed plan cannot be printed as text");

    // ---- track report ----
    std::map<std::size_t, RegisterBand> chosenBands;
    if (plan.changed)
        for (const auto& c : plan.candidates)
            if (c.name == plan.chosen)
                for (const auto& [t, b] : c.bands) chosenBands[t] = b;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const Part& p = parts[i];
        PlanTrackBand tb;
        tb.track = p.track;
        tb.name = doc.tracks[p.track].name;
        tb.role = p.role;
        tb.current = p.current;
        tb.observed = p.observed;
        tb.sustained = p.sustained;
        if (!p.engine) {
            tb.fixed = true;
            tb.fixedReason = doc.tracks[p.track].theme ? "theme track" : "no engine";
            tb.reason = "fixed: written notes are not moved by REGISTER";
            plan.tracks.push_back(std::move(tb));
            continue;
        }
        tb.lane = lanes.lane.count(i) ? lanes.lane.at(i) : "";  // the whole-mix lane of the role layout
        if (auto it = chosenBands.find(p.track); it != chosenBands.end()) {
            tb.suggested = it->second;
            tb.changed = !(p.current && *p.current == it->second);
            tb.reason = candReasons[plan.chosen].count(i) ? candReasons[plan.chosen][i] : "";
            if (!tb.changed) tb.reason = "kept: already in its band";
        } else {
            tb.suggested = p.current;
            tb.reason = plan.changed ? "kept as written" : "kept: no candidate layout lowered the measured collisions";
            if (!p.current) tb.reason += " (no REGISTER: the engine uses the whole instrument range)";
        }
        plan.tracks.push_back(std::move(tb));
    }
    plan.overlapsBefore = planOverlaps(doc, parts, *cur.first, sectionNames);
    plan.overlapsAfter = planOverlaps(*plan.proposed, parts, *afterComp, sectionNames);
    plan.sectionsBefore = arrange::registerCollisionsBySection(*cur.first);  // MG-2591
    plan.sectionsAfter = plan.changed ? arrange::registerCollisionsBySection(*afterComp) : plan.sectionsBefore;
    return plan;
}

RegisterPlan planRegistersFromSource(std::string_view source, const RegisterPlanOptions& options) {
    auto parsed = parseAny(source);
    if (!parsed.ok()) {
        RegisterPlan p;
        p.errorCode = "registers.parse";
        p.diagnostics = parsed.diagnostics;
        p.seeds = options.seeds;
        return p;
    }
    return planRegisters(*parsed.document, options);
}

Json registerPlanJson(const RegisterPlan& p) {
    auto rates = [](const std::vector<double>& v, double m) {
        Json j = Json::object();
        JsonArray a;
        for (double x : v) a.push_back(Json(x));
        j["rates"] = Json(std::move(a));
        j["mean"] = Json(m);
        return j;
    };
    Json j = Json::object();
    j["ok"] = Json(p.ok());
    j["errorCode"] = Json(p.errorCode);
    j["changed"] = Json(p.changed);
    j["chosen"] = Json(p.chosen);
    JsonArray seeds;
    for (auto s : p.seeds) seeds.push_back(Json(static_cast<std::int64_t>(s)));
    j["seeds"] = Json(std::move(seeds));
    j["before"] = rates(p.beforeRates, p.beforeMean);
    j["after"] = rates(p.afterRates, p.afterMean);
    JsonArray tracks;
    for (const auto& t : p.tracks) {
        Json e = Json::object();
        e["name"] = Json(t.name);
        e["role"] = Json(roleName(t.role));
        e["lane"] = Json(t.lane);
        e["current"] = Json(t.current ? arrange::bandText(*t.current) : std::string());
        e["observed"] = Json(arrange::bandText(t.observed));
        e["suggested"] = Json(t.suggested ? arrange::bandText(*t.suggested) : std::string());
        e["changed"] = Json(t.changed);
        e["fixed"] = Json(t.fixed);
        e["fixedReason"] = Json(t.fixedReason);
        e["sustained"] = Json(t.sustained);
        e["reason"] = Json(sanitizeText(t.reason, 512));
        tracks.push_back(std::move(e));
    }
    j["tracks"] = Json(std::move(tracks));
    JsonArray cands;
    for (const auto& c : p.candidates) {
        Json e = Json::object();
        e["name"] = Json(c.name);
        e["compiled"] = Json(c.compiled);
        e["identicalToCurrent"] = Json(c.identicalToCurrent);
        e["mean"] = Json(c.meanRate);
        e["failure"] = Json(sanitizeText(c.failure, 512));
        cands.push_back(std::move(e));
    }
    j["candidates"] = Json(std::move(cands));
    JsonArray ob, oa;
    for (const auto& f : p.overlapsBefore) ob.push_back(arrange::overlapJson(f));
    for (const auto& f : p.overlapsAfter) oa.push_back(arrange::overlapJson(f));
    j["overlapsBefore"] = Json(std::move(ob));
    j["overlapsAfter"] = Json(std::move(oa));
    if (p.ok()) {  // MG-2591: realised collisions per section
        j["sectionsBefore"] = arrange::sectionBreakdownJson(p.sectionsBefore);
        j["outsideSectionsBefore"] = Json(static_cast<std::int64_t>(p.sectionsBefore.outsideSections));
        j["sectionsAfter"] = arrange::sectionBreakdownJson(p.sectionsAfter);
        j["outsideSectionsAfter"] = Json(static_cast<std::int64_t>(p.sectionsAfter.outsideSections));
    }
    j["proposedText"] = Json(p.proposedText);
    JsonArray diags;
    std::vector<Diagnostic> ds = p.diagnostics;
    boundDiagnostics(ds, 100);
    for (const auto& d : ds) {
        Json e = Json::object();
        e["severity"] = Json(severityName(d.severity));
        e["code"] = Json(d.code);
        e["message"] = Json(d.message);
        e["path"] = Json(d.path);
        e["line"] = Json(d.location.line);
        e["column"] = Json(d.location.column);
        diags.push_back(std::move(e));
    }
    j["diagnostics"] = Json(std::move(diags));
    JsonArray notes;
    for (const auto& n : p.notes) notes.push_back(Json(sanitizeText(n, 512)));
    j["notes"] = Json(std::move(notes));
    return j;
}

std::string formatRegisterPlan(const RegisterPlan& p, const std::string& label) {
    std::string s;
    if (!p.ok()) {
        for (const auto& d : p.diagnostics) s += label + ": " + formatDiagnostic(d) + "\n";
        for (const auto& n : p.notes) s += label + ": " + n + "\n";
        s += "registers " + label + " error " + p.errorCode + "\n";
        return s;
    }
    for (const auto& t : p.tracks) {
        s += label + ": " + t.name + " " + roleName(t.role) + " ";
        if (t.fixed) s += "fixed (" + t.fixedReason + ")";
        else
            s += (t.lane.empty() ? "-" : t.lane) + " " + (t.current ? arrange::bandText(*t.current) : std::string("none")) + " -> " +
                 (t.suggested ? arrange::bandText(*t.suggested) : std::string("none")) + (t.sustained ? " sustained" : "");
        if (!t.reason.empty()) s += " (" + t.reason + ")";
        s += "\n";
    }
    for (const auto& f : p.overlapsBefore) {
        s += label + ": overlap " + f.a + " " + arrange::bandText(f.bandA) + " / " + f.b + " " + arrange::bandText(f.bandB) + ": " +
             std::to_string(f.overlapSemitones) + " semitones, " + std::to_string(f.collidingNotes) + " colliding notes";
        if (!f.sections.empty()) {
            s += " in ";
            for (std::size_t i = 0; i < f.sections.size(); ++i) s += (i ? ", " : "") + f.sections[i];
        }
        s += " (" + f.hint + ")\n";
    }
    // MG-2591: one line per section (before; after only when the layout changed), at most 3 pairs each.
    auto sectionLines = [&](const arrange::SectionBreakdown& b, const char* tag) {
        for (const auto& sc : b.sections) {
            s += label + ": " + tag + " " + sc.section + " notes=" + std::to_string(sc.pitchedNotes) + " colliding=" + std::to_string(sc.collidingNotes) +
                 " rate=" + fmtRate(sc.rate);
            for (std::size_t i = 0; i < sc.pairs.size() && i < 3; ++i)
                s += (i ? ", " : " pairs: ") + sc.pairs[i].a + "/" + sc.pairs[i].b + " " + std::to_string(sc.pairs[i].notes);
            s += "\n";
        }
        if (b.outsideSections) s += label + ": " + tag + " outside sections colliding=" + std::to_string(b.outsideSections) + "\n";
    };
    sectionLines(p.sectionsBefore, "section");
    if (p.changed) sectionLines(p.sectionsAfter, "section after");
    for (const auto& c : p.candidates)
        s += label + ": candidate " + c.name + (c.identicalToCurrent ? " same as written" : c.compiled ? " mean " + fmtRate(c.meanRate) : " failed: " + c.failure) +
             "\n";
    for (const auto& n : p.notes) s += label + ": " + n + "\n";
    s += "registers " + label + " collisions before=" + fmtRate(p.beforeMean) + " after=" + fmtRate(p.afterMean) + " chosen=" + p.chosen +
         " changed=" + (p.changed ? "yes" : "no") + "\n";
    return s;
}

}  // namespace mg::mgl
