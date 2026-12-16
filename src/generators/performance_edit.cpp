#include "midigenesis/generators/performance_edit.h"

#include "performance_curves.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include "midigenesis/generators/transition_generation.h"

#include "midigenesis/core/portable_math.h"
#include "midigenesis/generators/expression_generation.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/groove_algorithms.h"
#include "midigenesis/generators/motif_transforms.h"
#include "midigenesis/generators/narrative_energy.h"
#include "midigenesis/generators/spectral_mappings.h"

namespace mg::gen {
const PerformanceEditor* editorFor(const std::string& id) {
    if (const auto* curve = curveEditor(id)) return curve;
    static const PerformanceEditor drum{"velocity","accent","match existing GM key and onset within one eighth of a grid step"};
    static const PerformanceEditor arp{"duration velocity","release","chord emphasis and gate only, no pitch or attack movement"};
    static const PerformanceEditor bass{"duration velocity","accent","cap gates and apply style accents at matching bass slots"};
    static const auto bassIds = bassStyles();
    if (id.starts_with("bass_") && std::find(bassIds.begin(), bassIds.end(), id.substr(5)) != bassIds.end()) return &bass;
    static const PerformanceEditor chord{"duration velocity","release","gate and accent only, matching supplied chord voices"};
    static const auto compIds = compStyles();
    if (id.starts_with("comp_") && std::find(compIds.begin(), compIds.end(), id.substr(5)) != compIds.end()) return &chord;
    static const auto styles = drumStyles();
    static const auto patterns = arpPatterns();
    if (id.starts_with("drums_") && std::find(styles.begin(), styles.end(), id.substr(6)) != styles.end()) return &drum;
    if (id.starts_with("arp_") && std::find(patterns.begin(), patterns.end(), id.substr(4)) != patterns.end()) return &arp;
    static const std::map<std::string, PerformanceEditor> editors{
        {"ex_accent_shaping", {"velocity","accent","existing attacks"}},
        {"ex_phrase_crescendo", {"velocity","dynamics","existing attacks"}},
        {"ex_articulation_contrast", {"duration","release","existing gates"}},
        {"ex_ensemble_timing", {"start duration","synchrony","non-barline beats"}},
        {"ex_cadence_ritardando", {"start duration","grid","cadence bars"}},
        {"ex_rubato_compensation", {"start duration","grid","within bars"}},
        {"gv_accent_redistribution", {"velocity","accent","two bars, upper register"}},
        {"gv_correlated_timing", {"start","synchrony","two bars"}},
        {"gv_laid_back_bass", {"start","synchrony","two bars, lower register"}},
        {"gv_push_pull", {"start","synchrony","two bars"}},
        {"gv_swing_curve", {"start","grid","two bars, offbeat pulses"}},
        {"groove_swing_riff", {"start duration velocity","grid","eighth swing on existing attacks"}},
        {"motif_rhythm_rotation", {"start duration","grid","monophonic, no clipping"}},
        {"motif_progressive_rhythm", {"start duration","grid","monophonic, minimum gate"}},
        {"motif_metric_reinterpretation", {"velocity","accent","monophonic, 3+3+2 grouping"}},
        {"motif_rational_augmentation", {"start duration","grid","monophonic, exact 3:2 ticks and trailing space"}},
        {"motif_rational_diminution", {"start duration","grid","monophonic, exact 3:4 ticks"}},
        {"motif_metric_displacement", {"start","grid","monophonic, half beat, no wrap"}},
        {"ne_delayed_climax", {"velocity","dynamics","bar dynamics only"}},
        {"ne_multiple_climaxes", {"velocity","dynamics","bar dynamics only"}},
        {"ne_controlled_release", {"velocity","dynamics","bar dynamics only"}},
        {"ne_piecewise_target", {"velocity","dynamics","bar dynamics only"}},
        {"additive_meter_riff", {"velocity","accent","existing half beats"}},
        {"rudin_shapiro_accents", {"velocity","accent","existing eighths"}},
        {"shepard_ascent", {"velocity","dynamics","register envelope only"}},
        {"ax_rhythmic_mask", {"duration","release","monophonic, release at next attack, final release fixed"}},
        {"ot_timbral_handoff", {"duration velocity","handoff","alternating velocity and gate caps on aligned half beats"}},
        {"sa_beat_accents", {"velocity","accent","beat envelope, existing attacks"}},
        {"sa_modal_contour", {"velocity","dynamics","mode amplitude only"}},
        {"sa_interference_rhythm", {"velocity","accent","coincident pulses only, no new hits"}},
        {"tr_energy_ramp", {"velocity","dynamics","last window of existing events"}},
        {"pc_tom_fill", {"velocity","dynamics","existing GM tom hits, second half of each bar"}},
        {"pc_phrase_boundary_fills", {"velocity","dynamics","existing GM tom and snare hits in phrase endings"}},
        {"pc_brush_accents", {"velocity","accent","existing GM snare hits"}},
        {"tr_drum_fill", {"velocity","dynamics","existing GM tom hits, final window"}}
    };
    auto it = editors.find(id);
    return it == editors.end() ? nullptr : &it->second;
}

namespace {
using Events = std::vector<Note>;
using R = Result<Events>;

// Anchor at the first supplied attack. The ordinal survives all figure operations
// and is checked before any timing is copied back. No scale mapping or placement.
R figureEdit(const std::string& id, Events notes, Tick end, Tick beat) {
    const Tick anchor = notes.front().start;
    motif::Figure f;
    f.span = notes.back().end() - anchor;
    for (const auto& n : notes)
        f.notes.push_back({static_cast<int>(f.notes.size()), n.start - anchor, n.duration, n.velocity, false});
    if (auto st = motif::validate(f); !st) return st.error();
    if (id == "ax_rhythmic_mask") {
        for (std::size_t i = 1; i < notes.size(); ++i)
            notes[i - 1].duration = notes[i].start - notes[i - 1].start;
        return notes;
    }
    if (id == "motif_metric_displacement") {
        if (notes.back().end() > end - beat / 2) return R::fail("edit.wrap", "Displacement would wrap or clip");
        f.span = end - anchor;
    }
    auto transformed = [&]() -> Result<motif::Figure> {
        if (id == "motif_rhythm_rotation") return motif::rotateRhythm(f, 1);
        if (id == "motif_progressive_rhythm") return motif::progressiveRhythm(f, 0.5);
        if (id == "motif_rational_augmentation") return motif::augmentRational(f, 3, 2);
        if (id == "motif_rational_diminution") return motif::diminishRational(f, 3, 4);
        if (id == "motif_metric_displacement") return motif::displace(f, beat / 2);
        return motif::reinterpretMeter(f, {3,3,2}, beat / 2);
    }();
    if (!transformed) return transformed.error();
    if (transformed->notes.size() != notes.size()) return R::fail("edit.count","Figure count changed");
    for (std::size_t i = 0; i < notes.size(); ++i) {
        const auto& n = transformed->notes[i];
        if (n.degree != static_cast<int>(i)) return R::fail("edit.order","Figure reordered");
        if (id == "motif_rhythm_rotation" && n.duration != f.notes[(i + 1) % notes.size()].duration)
            return R::fail("edit.clip","Rotation would clip a gate");
        notes[i].start = anchor + n.onset;
        notes[i].duration = n.duration;
        notes[i].velocity = n.velocity;
    }
    return notes;
}

bool tom(int pitch) {
    return std::find(std::begin(tr::kToms), std::end(tr::kToms), pitch) != std::end(tr::kToms);
}

// Project only the velocity/gate term onto existing hits. Never run a catalogue
// callback that builds its own grid, draws pitches or inserts accompanying parts.
R envelope(const std::string& id, Events notes, const StrategyInput& in, RandomStream& rng) {
    const Tick tolerance = in.params.contains("grid_tolerance_ticks")
        ? static_cast<Tick>(in.param("grid_tolerance_ticks")) : 0;
    // Associate an existing hit with a nearby slot only for measuring velocity.
    // Never move the hit. An exact tie between adjacent slots is ambiguous.
    auto slot = [tolerance](Tick actual, Tick step, Tick limit) -> std::optional<Tick> {
        if (actual < 0 || actual >= limit || step < 1) return std::nullopt;
        const Tick nearest = ((actual + step / 2) / step) * step;
        const Tick distance = std::abs(nearest - actual);
        if (nearest >= limit || distance > tolerance || distance * 2 >= step) return std::nullopt;
        return nearest;
    };
    const Tick origin = in.ctx.barTick(in.startBar);
    const Tick end = in.ctx.barTick(in.startBar + in.bars);
    if (id.starts_with("ne_")) {
        auto curve = ne::targetCurve(id, in.bars, rng);
        if (!curve) return curve.error();
        for (auto& n : notes) {
            const int b = in.ctx.timeMap.tickToBar(n.start).bar - in.startBar;
            n.velocity = ne::velocityFor(curve->at(static_cast<std::size_t>(b)).dynamics);
        }
        return notes;
    }
    if (id.starts_with("tr_")) {
        const auto window = tr::windowStart(in);
        if (!window) return window.error();
        const auto quantum = in.ctx.timeMap.ticksPerBeat(in.ctx.timeMap.tickToBar(window.value()).bar) / 4;
        if (quantum <= 0 || end - window.value() < quantum) return R::fail("edit.grid","Invalid transition grid");
        const auto steps = (end - window.value()) / quantum;
        for (auto& n : notes) {
            const auto dt = slot(n.start - window.value(), quantum, end - window.value());
            if (!dt || *dt / quantum >= steps) continue;
            const auto j = *dt / quantum;
            if (id == "tr_energy_ramp") n.velocity = 60 + static_cast<int>(60 * (j + 1) / steps);
            else if (tom(n.pitch)) n.velocity = 70 + static_cast<int>(50 * j / steps);
        }
        return notes;
    }
    const auto signs = seq::rudinShapiro(64);
    const bool variant = in.params.contains("variant") && in.param("variant") >= 0.5;
    const auto [pa, pb] = sac::periodPairs().front();
    constexpr double pi = 3.14159265358979323846;
    for (auto& n : notes) {
        const auto pos = in.ctx.timeMap.tickToBar(n.start);
        const int b = pos.bar - in.startBar;
        const auto beat = in.ctx.timeMap.ticksPerBeat(pos.bar);
        const auto bar = in.ctx.timeMap.ticksPerBar(pos.bar);
        const auto half = beat / 2;
        if (beat < 4 || bar < beat) return R::fail("edit.grid","Invalid beat span");
        const auto elapsed = n.start - origin;
        const auto t = pos.tickInBar;
        if (id == "rudin_shapiro_accents") {
            if (elapsed % 240 == 0)
                n.velocity = signs[static_cast<std::size_t>(elapsed / 240) % signs.size()] > 0 ? 105 : 65;
        } else if (id == "shepard_ascent") {
            const double width = (in.high - in.low) / 2.0;
            if (width <= 0) return R::fail("edit.range","Register needs a positive width");
            const double x = (n.pitch - (in.low + in.high) / 2.0) / width;
            n.velocity = static_cast<int>(25 + 90 * std::exp(-2 * x * x));
        } else if (id == "sa_beat_accents") {
            const double f = sac::noteFrequency(n.pitch);
            const double df = sac::beatFrequency(f, f * std::exp2(sac::detuningCents().front() / 1200.0));
            const double seconds = static_cast<double>(t) / in.ctx.timeMap.ppq() * 60.0 / in.ctx.timeMap.bpmAt(n.start);
            n.velocity = 30 + static_cast<int>(std::lround(90 * std::abs(pmath::cos(pi * df * seconds))));
        } else if (id == "sa_modal_contour") {
            const double u = sac::modeShape(1, (static_cast<double>(t) + 0.5 * static_cast<double>(half)) / static_cast<double>(bar));
            n.velocity = 50 + static_cast<int>(std::lround(60 * std::abs(u * pmath::cos(2 * pi * (b + 0.5) / 8))));
        } else if (id.starts_with("pc_")) {
            const Tick step = beat / (bar / beat == 6 ? 2 : 4);
            const auto hit = slot(t, step, bar);
            if (!hit) continue;
            const int slots = static_cast<int>(bar / step);
            const int j = static_cast<int>(*hit / step) - slots / 2;
            const int denom = std::max(1, slots - slots / 2 - 1);
            if (id == "pc_brush_accents" && n.pitch == 38)
                n.velocity = *hit % beat == 0 && (*hit / beat) % 2 ? 103 : 22 + 6 * static_cast<int>((*hit % beat) / step);
            if (id == "pc_tom_fill" && tom(n.pitch) && j >= 0) n.velocity = 90 + 25 * j / denom;
            if (id == "pc_phrase_boundary_fills" && j >= 0 && (tom(n.pitch) || n.pitch == 38) &&
                ((b + 1) % (in.bars >= 4 ? 4 : 2) == 0 || b + 1 == in.bars))
                n.velocity = 70 + 45 * j / denom;
        } else if (id == "ot_timbral_handoff") {
            if (t % half == 0) {
                n.duration = std::min(n.duration, b % 2 ? half / 2 : half);
                n.velocity = b % 2 ? 64 : 96;
            }
        } else if (elapsed % half == 0) {
            const auto k = elapsed / half;
            if (id == "additive_meter_riff") {
                const auto step = k % (variant ? 7 : 8);
                n.velocity = step == 0 || step == (variant ? 2 : 3) || step == (variant ? 4 : 6) ? 105 : 70;
            } else if (id == "sa_interference_rhythm" && (k % pa == 0 || k % pb == 0)) {
                n.velocity = k % pa == 0 ? (k % pb == 0 ? 110 : 80) : 72;
            }
        }
    }
    return notes;
}

R transform(const std::string& id, const Events& original, const StrategyInput& in, RandomStream& rng) {
    const auto start = in.ctx.barTick(in.startBar);
    const auto end = in.ctx.barTick(in.startBar + in.bars);
    const auto beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
    if (original.empty() || beat < 4 || end <= start) return R::fail("edit.scope","Empty performance or invalid grid");
    for (const auto& n : original)
        if (n.start < start || n.start >= end || n.duration <= 0 || n.duration > end - n.start)
            return R::fail("edit.scope","Editor requires fully contained events");
    if (curveEditor(id)) return editCurve(id, original, in, rng);
    if (id.starts_with("bass_")) return editBassPerformance(id.substr(5), in.ctx, original, rng);
    if (id.starts_with("comp_")) {
        CompSpec s;
        s.style = id.substr(5);
        s.startBar = in.startBar;
        s.bars = in.bars;
        return editChordPerformance(s, in.ctx, original, rng);
    }
    if (id.starts_with("drums_")) {
        DrumSpec s;
        s.style = id.substr(6);
        s.startBar = in.startBar;
        s.bars = in.bars;
        s.energy = in.param("energy");
        s.energyVelocity = in.param("energy_velocity") >= 0.5;
        s.velocityScale = in.param("velocity");
        s.rules = static_cast<int>(in.param("rules"));
        return editDrumPerformance(s, in.ctx, original, rng);
    }
    if (id.starts_with("arp_")) {
        ArpSpec s;
        s.pattern = id.substr(4);
        s.startBar = in.startBar;
        s.bars = in.bars;
        s.gate = in.param("gate");
        s.notesPerBeat = 4;
        return editArpPerformance(s, in.ctx, original, rng);
    }
    if (id.starts_with("ex_")) return ex::shapeExpression(id, original, in, rng);
    if (id.starts_with("motif_") || id == "ax_rhythmic_mask") return figureEdit(id, original, end, beat);
    if (id == "groove_swing_riff") {
        const auto swing = in.params.contains("swing") ? in.param("swing") : 1.0;
        if (!(swing >= 0 && swing <= 1)) return R::fail("edit.amount","Swing must be in [0,1]");
        return applyGroove(original, findGroove("swing_8th").value(), swing, in.ctx);
    }
    if (id.starts_with("gv_")) {
        if (in.bars < 2 || (in.ctx.barTick(in.startBar + 1) - start) / (beat/2) < 2)
            return R::fail("edit.grid", "Groove needs two bars and two pulses per bar");
        for (int b = in.startBar; b < in.startBar + in.bars; ++b)
            if (in.ctx.timeMap.ticksPerBeat(b) != beat)
                return R::fail("edit.grid", "Groove requires a constant pulse");
        return groovealg::applyGrooveAlgorithm(id, original, in, in.params.contains("amount") ? in.param("amount") : 0.6, rng);
    }
    return envelope(id, original, in, rng);
}
} // namespace

Result<Events> GeneratorRegistry::edit(const std::string& id, const Events& original, StrategyInput in, RandomStream& rng) const {
    const auto* entry = find(id);
    if (!entry) return R::fail("registry.unknown", "Unknown editor ID");
    if (!entry->enabled) return R::fail("registry.disabled", "Editor is disabled");
    for (const auto& [key,value] : in.params) {
        if (key == "grid_tolerance_ticks" && (id.starts_with("pc_") || id == "tr_drum_fill")) {
            if (!(value >= 0 && value <= 30 && value == std::floor(value)))
                return R::fail("edit.tolerance","Use 0..30 whole ticks for percussion grid matching");
            continue;
        }
        const auto& specs = entry->info.params;
        const auto spec = std::find_if(specs.begin(), specs.end(), [&](const ParamSpec& p) { return p.name == key; });
        if (spec == specs.end()) return R::fail("registry.unknown_param","Unknown edit parameter");
        if (auto status = checkParamValue(*spec, value); !status) return status.error();
    }
    for (const auto& p : entry->info.params) in.params.emplace(p.name, p.def);
    if (!performanceEditor(id)) return R::fail("edit.unsupported","No verified existing-event adapter");
    if (in.bars < 1 || in.bars > 4096 || in.startBar < 0 || in.startBar > 1000000)
        return R::fail("edit.scope","Invalid section");
    auto out = transform(id, original, in, rng);
    if (!out) return out.error();
    if (out->size() != original.size()) return R::fail("edit.count","Attack count changed");
    const Tick end = in.ctx.barTick(in.startBar + in.bars);
    for (std::size_t i = 0; i < original.size(); ++i) {
        const auto& n = out->at(i);
        if (n.pitch != original[i].pitch || n.id != original[i].id)
            return R::fail("edit.identity","Event identity changed");
        if (n.start < in.ctx.barTick(in.startBar) || n.start >= end || n.duration < 1 || n.duration > end - n.start)
            return R::fail("edit.scope","Edit exceeds the section");
        if (n.velocity < 1 || n.velocity > 127) return R::fail("edit.velocity","Invalid velocity");
    }
    return out;
}
} // namespace mg::gen
