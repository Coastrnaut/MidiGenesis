// MG-636 engine robustness per section (research EP-15): measured engine limits and the per-section fallback used by
// the whole-song writers (src/mgl/compiler.cpp, src/generators/song.cpp).
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/family_strategies.h"

#include <algorithm>
#include <map>

#include "midigenesis/theory/theory.h"

namespace mg::gen {

namespace {

Result<std::vector<Note>> probe(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& in) {
    return reg.run(id, in, RandomStream(kCatalogFixtureSeed));
}

}  // namespace

const char* limitSituationName(LimitSituation situation) { return situation == LimitSituation::Song ? "song" : "catalogue"; }

StrategyInput limitProbeInput(const StrategyInfo& s, LimitSituation situation) {
    StrategyInput in = catalogFixtureInput(s);
    if (situation == LimitSituation::Catalogue) return in;
    Context c;
    c.timeMap.setTempo(0, 100);
    c.key = {0, "major"};
    const char* loop[] = {"I", "V", "vi", "IV"};
    for (int b = 0; b < 2 * kLimitProbeMaxBars; ++b) {
        const auto chord = theory::romanToChord(loop[b % 4], c.key).value();
        ChordEvent e;
        e.start = c.timeMap.barToTick(b);
        e.duration = c.timeMap.ticksPerBar(b);
        e.roman = loop[b % 4];
        e.symbol = chord.symbol(true);
        e.root = chord.root;
        e.pitchClasses = chord.pitchClasses();
        c.chords.push_back(e);
    }
    in.ctx = c;
    in.startBar = kLimitProbeMaxBars;
    return in;
}

std::string limitProvenance(const StrategyInfo& s, LimitSituation situation) {
    static const char* const names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const StrategyInput in = limitProbeInput(s, situation);
    const Tick start = in.ctx.timeMap.barToTick(in.startBar);
    const MeterChange meter = in.ctx.timeMap.meterAtBar(in.startBar);
    std::string chords;
    for (std::size_t i = 0; i < 4 && i < in.ctx.chords.size(); ++i) chords += " " + in.ctx.chords[i].roman;
    return std::string(names[theory::pc(in.ctx.key.tonic)]) + " " + in.ctx.key.scale + ", " +
           std::to_string(static_cast<int>(in.ctx.timeMap.bpmAt(start) + 0.5)) + " BPM, " + std::to_string(meter.numerator) + "/" +
           std::to_string(meter.denominator) + ", chords" + chords + ", from bar " + std::to_string(in.startBar + 1) + ", role " + roleName(in.role) +
           ", register " + std::to_string(in.low) + ".." + std::to_string(in.high) + ", seed " + std::to_string(kCatalogFixtureSeed) +
           ", engine version " + std::to_string(s.version);
}

EngineLimits measureEngineLimits(const GeneratorRegistry& reg, const StrategyInfo& s) {
    return measureEngineLimits(reg, s, LimitSituation::Catalogue);
}

EngineLimits measureEngineLimits(const GeneratorRegistry& reg, const StrategyInfo& s, LimitSituation situation) {
    EngineLimits l;
    l.id = s.id;
    const StrategyInput base = limitProbeInput(s, situation);
    l.role = base.role;
    l.fixtureSpan = base.high - base.low;

    // Minimum bars: walk down from the fixture length; the limit is the last length of the unbroken run of successes.
    StrategyInput in = base;
    for (int n = kLimitProbeMaxBars; n >= 1; --n) {
        in.bars = n;
        auto r = probe(reg, s.id, in);
        if (!r.ok()) { l.barsReason = r.error().code; break; }
        l.minBars = n;
    }
    if (l.minBars <= 1 && l.minBars != 0) l.barsReason.clear();

    // Minimum register span: fixture length, register centred on the fixture register's midpoint (the full span is the
    // fixture register itself). The registry requires low < high, so the smallest probed span is 1.
    in = base;
    const int mid = (base.low + base.high) / 2;
    for (int span = l.fixtureSpan; span >= 1; --span) {
        in.low = mid - span / 2;
        in.high = in.low + span;
        auto r = probe(reg, s.id, in);
        if (!r.ok()) { l.spanReason = r.error().code; break; }
        l.minSpan = span;
    }
    if (l.minSpan == 1) l.spanReason.clear();
    return l;
}

std::vector<EngineLimits> measureCatalogLimits(const GeneratorRegistry& reg) {
    std::vector<EngineLimits> out;
    for (const auto& s : reg.list(true)) out.push_back(measureEngineLimits(reg, s));
    return out;
}

const std::vector<std::string>& fallbackChain(TrackRole role) {
    // Chosen from the measurement on tests/resources/generated/reference/catalog/engine-limits.md: first a conventional engine of the role that works at
    // one bar, then one that also works at one bar with a register of at most 2 semitones, so a narrow register cannot
    // defeat the whole chain. Roles without engines of their own borrow melodic or chordal ones. core.engine_robustness
    // enforces registration, the one-bar limit and the narrow-register last resort.
    static const std::map<TrackRole, std::vector<std::string>> chains = {
        {TrackRole::Drums, {"drums_rock", "drums_four_on_floor"}},
        {TrackRole::Percussion, {"drums_rock", "drums_four_on_floor"}},
        {TrackRole::Bass, {"bass_root_fifth", "tresillo_bass"}},
        {TrackRole::Lead, {"contour_arch", "chord_tone_weighted"}},
        {TrackRole::Winds, {"contour_arch", "chord_tone_weighted"}},
        {TrackRole::Brass, {"comp_block", "chord_tone_weighted"}},
        {TrackRole::Guitar, {"comp_block", "chord_tone_weighted"}},
        {TrackRole::Other, {"contour_arch", "chord_tone_weighted"}},
        {TrackRole::Piano, {"comp_block", "arp_up"}},
        {TrackRole::Chords, {"comp_block", "arp_up"}},
        {TrackRole::Pad, {"pad_voice_led", "drone_fifths"}},
        {TrackRole::Strings, {"pad_voice_led", "drone_fifths"}},
        {TrackRole::Arpeggio, {"arp_up", "arp_down"}},
    };
    static const std::vector<std::string> none;
    auto it = chains.find(role);
    return it == chains.end() ? none : it->second;
}

std::string refusalStage(const std::string& code) { return code.rfind("registry.", 0) == 0 ? "validation" : "engine"; }

SectionRun runWithFallback(const GeneratorRegistry& reg, const std::string& engine, const StrategyInput& in, const RandomStream& stream) {
    SectionRun r;
    auto first = reg.run(engine, in, stream);
    if (first.ok()) {
        r.notes = first.value();
        return r;
    }
    EngineFallback f;
    f.requested = engine;
    f.code = first.error().code;
    f.message = first.error().message;
    f.stage = refusalStage(f.code);  // MG-2605
    for (const auto& id : fallbackChain(in.role)) {
        if (id == engine || !reg.contains(id) || !reg.enabled(id)) continue;
        auto info = reg.info(id);
        if (!info.ok()) continue;
        StrategyInput fin = in;
        fin.params.clear();  // the cell's parameters belong to the requested engine: keep only those the fallback declares
        for (const auto& p : info.value().params)
            if (auto v = in.params.find(p.name); v != in.params.end()) fin.params[p.name] = std::clamp(v->second, p.min, p.max);
        auto out = reg.run(id, fin, stream);
        if (out.ok()) {
            f.used = id;
            r.notes = out.value();
            break;
        }
        f.attempts.push_back(id + ": [" + out.error().code + "] " + out.error().message);
    }
    r.fallback = std::move(f);
    return r;
}

std::string describeFallback(const EngineFallback& f, const std::string& track, const std::string& section) {
    std::string s = "engine " + f.requested + " failed for track " + track + " in section " + section + " ([" + f.code + "] " + f.message + "); ";
    if (!f.used.empty()) return s + "section written by fallback engine " + f.used;
    s += "no fallback engine could write the section";
    if (!f.attempts.empty()) {
        s += " (";
        for (std::size_t i = 0; i < f.attempts.size(); ++i) s += (i ? "; " : "") + f.attempts[i];
        s += ")";
    }
    return s + ", so it is left silent";
}

std::string fallbackHint(const GeneratorRegistry& reg, const std::string& engine, int sectionBars, int registerSpan) {
    auto info = reg.info(engine);
    if (!info.ok()) return "choose a registered engine";
    const EngineLimits l = measureEngineLimits(reg, info.value());
    auto txt = [](int v, int none) { return v == none ? std::string("none") : std::to_string(v); };
    return "the catalogue measures " + engine + " at >= " + txt(l.minBars, 0) + " bars and a register of >= " + txt(l.minSpan, -1) +
           " semitones (this section: " + std::to_string(sectionBars) + " bars, register " + std::to_string(registerSpan) +
           " semitones; docs/guides/engines.md#engine-limits); lengthen the section, widen the register or choose another engine";
}

std::string engineFamilyName(EngineFamily f) {
    switch (f) {
        case EngineFamily::Declared: return "declared";
        case EngineFamily::Primary: return "primary";
        case EngineFamily::Alternate: return "alternate";
        case EngineFamily::Contrast: return "contrast";
    }
    return "declared";
}

std::optional<EngineFamily> engineFamilyFromName(const std::string& name) {
    for (auto f : {EngineFamily::Declared, EngineFamily::Primary, EngineFamily::Alternate, EngineFamily::Contrast})
        if (engineFamilyName(f) == name) return f;
    return std::nullopt;
}

std::optional<std::string> familyEngine(const GeneratorRegistry& reg, EngineFamily family, TrackRole role, const std::string& declared) {
    const auto& chain = fallbackChain(role);
    std::string pick;
    switch (family) {
        case EngineFamily::Declared: return std::nullopt;
        case EngineFamily::Primary:
        case EngineFamily::Alternate: {
            const std::size_t i = family == EngineFamily::Primary ? 0 : 1;
            if (chain.size() <= i) return std::nullopt;
            pick = chain[i];
            break;
        }
        case EngineFamily::Contrast: {
            std::vector<std::string> ids;
            for (const auto& s : reg.list(false))
                if (std::find(s.roles.begin(), s.roles.end(), role) != s.roles.end() && !fam::pickedOnlyByName(s.id)) ids.push_back(s.id);
            std::sort(ids.begin(), ids.end());
            const std::string c0 = chain.size() > 0 ? chain[0] : std::string(), c1 = chain.size() > 1 ? chain[1] : std::string();
            for (const auto& id : ids) {
                if (id == declared || id == c0 || id == c1) continue;
                pick = id;
                break;
            }
            if (pick.empty()) return std::nullopt;
            break;
        }
    }
    if (pick == declared || !reg.contains(pick) || !reg.enabled(pick)) return std::nullopt;
    return pick;
}

}  // namespace mg::gen
