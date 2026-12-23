// MG-3756: the section-to-section contrast readout. Contract: specs/3756-mg-3756-energy-drives-arrangement/contracts/mgl-contrast.md.
#include "midigenesis/mgl/contrast.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {

namespace {

std::string fixed(double v, int digits) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", digits, v);
    return buf;
}

// a and b differ by at least 10 percent of the larger one (both zero: no difference)
bool differs(double a, double b) {
    const double m = std::max(std::abs(a), std::abs(b));
    return m > 0.0 && std::abs(a - b) >= 0.1 * m;
}

}  // namespace

ContrastReport sectionContrast(const Document& doc, std::uint64_t seed) {
    ContrastReport r;
    r.seed = seed;
    CompileOptions o;
    o.seed = seed;
    auto compiled = compile(doc, o);
    if (!compiled.ok()) {
        r.diagnostics = compiled.diagnostics;
        return r;
    }
    auto tl = buildTimeline(doc);
    if (!tl.ok()) {
        r.diagnostics = tl.diagnostics;
        return r;
    }
    auto ar = compileArrangement(doc, *tl.timeline);
    if (!ar.ok()) {
        r.diagnostics = ar.diagnostics;
        return r;
    }
    r.engineSwaps = engineSwaps(compiled);
    const Composition& c = *compiled.composition;
    const int ppq = tl.timeline->ppq();
    std::vector<SectionContrast> sections;
    for (std::size_t si = 0; si < ar.arrangement->sections.size(); ++si) {
        const auto& sec = ar.arrangement->sections[si];
        SectionContrast s;
        s.name = sec.name;
        s.energy = sec.energyStart;
        const double beats = ppq > 0 ? double(sec.endTick - sec.startTick) / double(ppq) : 0.0;
        for (const auto& t : c.tracks) {
            TrackContrast tc;
            tc.name = t.name;
            tc.role = roleName(t.role);
            std::set<Tick> starts;
            double velocity = 0.0;
            std::size_t notes = 0;
            for (const auto& n : t.notes) {
                if (n.start < sec.startTick || n.start >= sec.endTick) continue;
                starts.insert(n.start);
                velocity += n.velocity;
                ++notes;
                tc.low = tc.low < 0 ? n.pitch : std::min(tc.low, n.pitch);
                tc.high = std::max(tc.high, n.pitch);
            }
            tc.onsets = starts.size();
            tc.plays = notes > 0;
            tc.onsetsPerBeat = beats > 0 ? double(tc.onsets) / beats : 0.0;
            tc.meanVelocity = notes > 0 ? velocity / double(notes) : 0.0;
            if (tc.plays) ++s.playing;
            s.tracks.push_back(std::move(tc));
        }
        sections.push_back(std::move(s));
    }
    for (std::size_t i = 0; i + 1 < sections.size(); ++i) {
        ContrastPair p{sections[i], sections[i + 1], false};
        if (p.from.energy && p.to.energy && std::abs(*p.from.energy - *p.to.energy) >= 0.25) {
            bool moved = differs(double(p.from.playing), double(p.to.playing));
            for (std::size_t k = 0; k < p.from.tracks.size() && !moved; ++k) {
                const auto& a = p.from.tracks[k];
                const auto& b = p.to.tracks[k];
                moved = a.plays != b.plays || differs(a.onsetsPerBeat, b.onsetsPerBeat) ||
                        (a.plays && b.plays && differs(double(a.high - a.low), double(b.high - b.low)));
            }
            p.belowIntent = !moved;
        }
        r.pairs.push_back(std::move(p));
    }
    r.ok = true;
    return r;
}

std::string contrastText(const ContrastReport& r) {
    std::string out;
    const auto energy = [](const SectionContrast& s) { return s.energy ? fixed(*s.energy, 2) : std::string("-"); };
    const auto range = [](const TrackContrast& t) { return t.plays ? std::to_string(t.low) + ".." + std::to_string(t.high) : std::string("-"); };
    for (const auto& p : r.pairs) {
        out += "pair " + p.from.name + " -> " + p.to.name + " energy " + energy(p.from) + " -> " + energy(p.to) + " playing " +
               std::to_string(p.from.playing) + " -> " + std::to_string(p.to.playing) + (p.belowIntent ? " contrast_below_intent" : "") + "\n";
        for (std::size_t k = 0; k < p.from.tracks.size(); ++k) {
            const auto& a = p.from.tracks[k];
            const auto& b = p.to.tracks[k];
            out += "  " + a.name + " onsets/beat " + fixed(a.onsetsPerBeat, 2) + " -> " + fixed(b.onsetsPerBeat, 2) + " velocity " + fixed(a.meanVelocity, 1) +
                   " -> " + fixed(b.meanVelocity, 1) + " range " + range(a) + " -> " + range(b) + " plays " + (a.plays ? "yes" : "no") + " -> " +
                   (b.plays ? "yes" : "no") + "\n";
        }
    }
    if (r.pairs.empty()) out += "no section pairs (the plan has fewer than two sections)\n";
    return out + gen::engineSwapLines(r.engineSwaps);
}

Json contrastJson(const ContrastReport& r) {
    const auto section = [](const SectionContrast& s) {
        Json tracks = Json::array();
        for (const auto& t : s.tracks) {
            Json j = Json::object();
            j["name"] = t.name;
            j["role"] = t.role;
            j["onsets"] = static_cast<std::int64_t>(t.onsets);
            j["onsets_per_beat"] = t.onsetsPerBeat;
            j["mean_velocity"] = t.meanVelocity;
            j["low"] = t.low;
            j["high"] = t.high;
            j["plays"] = t.plays;
            tracks.push(std::move(j));
        }
        Json j = Json::object();
        j["name"] = s.name;
        j["energy"] = s.energy ? Json(*s.energy) : Json();
        j["playing"] = static_cast<std::int64_t>(s.playing);
        j["tracks"] = std::move(tracks);
        return j;
    };
    Json pairs = Json::array();
    for (const auto& p : r.pairs) {
        Json j = Json::object();
        j["from"] = section(p.from);
        j["to"] = section(p.to);
        j["contrast_below_intent"] = p.belowIntent;
        pairs.push(std::move(j));
    }
    Json out = Json::object();
    out["seed"] = static_cast<std::int64_t>(r.seed);
    out["pairs"] = std::move(pairs);
    gen::addEngineSwaps(out, r.engineSwaps);
    return out;
}

}  // namespace mg::mgl
