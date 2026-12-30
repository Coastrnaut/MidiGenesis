// MG-1982: see include/midigenesis/mgl/value_ranges.h.
#include "midigenesis/mgl/value_ranges.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <set>

#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/theory/theory.h"

namespace mg::mgl {

namespace {

constexpr int kSteps = 10;

// One number of the plan: where it is, what it may be, and how to put another value in its place.
struct Number {
    std::string path, what;
    double value = 0.0, low = 0.0, high = 1.0;
    bool whole = false;
    std::function<void(Document&, double)> put;
    int step = 0;                         // MG-4184: 0 = the even steps; 1 = every whole value from low to high
    std::function<bool(double)> valid{};  // MG-4184: a value that is not valid is not compiled and counts as other notes
};

using Tracks = std::vector<std::vector<Note>>;

std::optional<Tracks> notesOf(const Document& plan, std::uint64_t seed) {
    CompileOptions options;
    options.seed = seed;
    const CompileResult r = compile(plan, options);
    if (!r.ok()) return std::nullopt;
    Tracks out;
    for (const auto& t : r.composition->tracks) out.push_back(t.notes);
    return out;
}

using Params = std::map<std::string, double>;

// The engine values that the plan names, for an engine of the app. `place` finds the values in another copy of the plan.
void addParams(std::vector<Number>& out, const std::string& engineId, const Params& given, const std::string& path, const std::string& what,
               const std::function<Params&(Document&)>& place) {
    const auto engine = gen::GeneratorRegistry::builtin().info(engineId);
    if (!engine.ok()) return;
    for (const auto& spec : engine.value().params) {
        const auto value = given.find(spec.name);
        if (value == given.end()) continue;
        const std::string name = spec.name;
        out.push_back({path + "/params/" + name, what + " PARAM " + name, value->second, spec.min, spec.max, spec.integer,
                       [place, name](Document& d, double v) { place(d)[name] = v; }});
    }
}

std::vector<Number> numbersOf(const Document& plan) {
    std::vector<Number> out;
    for (std::size_t i = 0; i < plan.sections.size(); ++i) {
        const SectionStmt& s = plan.sections[i];
        const std::string path = "/sections/" + std::to_string(i);
        if (s.energy) out.push_back({path + "/energy", "section " + s.name + " ENERGY", *s.energy, 0.0, 1.0, false, [i](Document& d, double v) { d.sections[i].energy = v; }});
        if (s.energyTo)  // the end of ENERGY a TO b
            out.push_back({path + "/energy_to", "section " + s.name + " ENERGY TO", *s.energyTo, 0.0, 1.0, false, [i](Document& d, double v) { d.sections[i].energyTo = v; }});
        if (s.tension) out.push_back({path + "/tension", "section " + s.name + " TENSION", *s.tension, 0.0, 1.0, false, [i](Document& d, double v) { d.sections[i].tension = v; }});
    }
    for (std::size_t i = 0; i < plan.tracks.size(); ++i) {
        const TrackStmt& t = plan.tracks[i];
        const std::string path = "/tracks/" + std::to_string(i);
        if (t.density) out.push_back({path + "/density", "track " + t.name + " DENSITY", *t.density, 0.0, 1.0, false, [i](Document& d, double v) { d.tracks[i].density = v; }});
        if (t.variation) out.push_back({path + "/variation", "track " + t.name + " VARIATION", *t.variation, 0.0, 1.0, false, [i](Document& d, double v) { d.tracks[i].variation = v; }});
        if (t.engine) addParams(out, *t.engine, t.params, path, "track " + t.name, [i](Document& d) -> Params& { return d.tracks[i].params; });
        // MG-4184: both REGISTER ends moved together by every whole semitone from -6 to +6.
        if (t.registerLow && t.registerHigh) {
            const auto lo = pitchToMidi(*t.registerLow), hi = pitchToMidi(*t.registerHigh);
            if (lo.ok() && hi.ok()) {
                const int low = lo.value(), high = hi.value();
                Number n{path + "/register", "track " + t.name + " REGISTER " + *t.registerLow + ".." + *t.registerHigh + " moved by semitones", 0.0, -6.0, 6.0, true,
                         [i, low, high](Document& d, double v) {
                             const int by = static_cast<int>(std::lround(v));
                             d.tracks[i].registerLow = theory::midiPitchName(low + by);
                             d.tracks[i].registerHigh = theory::midiPitchName(high + by);
                         }};
                n.step = 1;
                n.valid = [low, high](double v) {
                    const int by = static_cast<int>(std::lround(v));
                    return low + by >= 0 && high + by <= 127;
                };
                out.push_back(std::move(n));
            }
        }
        for (std::size_t k = 0; k < t.overrides.size(); ++k) {  // changes for one section
            const SectionOverride& o = t.overrides[k];
            const std::string inSection = path + "/overrides/" + std::to_string(k), what = "track " + t.name + " IN " + o.section;
            if (o.density) out.push_back({inSection + "/density", what + " DENSITY", *o.density, 0.0, 1.0, false, [i, k](Document& d, double v) { d.tracks[i].overrides[k].density = v; }});
            if (o.variation) out.push_back({inSection + "/variation", what + " VARIATION", *o.variation, 0.0, 1.0, false, [i, k](Document& d, double v) { d.tracks[i].overrides[k].variation = v; }});
            const std::string engine = o.engine.value_or(t.engine.value_or(""));
            addParams(out, engine, o.params, inSection, what, [i, k](Document& d) -> Params& { return d.tracks[i].overrides[k].params; });
        }
    }
    return out;
}

// The number's own value and even steps over its allowed range, in rising order.
std::vector<double> valuesToTry(const Number& n) {
    std::vector<double> out{n.value};
    if (n.step > 0) {  // MG-4184: every whole value, the own one included
        out.clear();
        for (double v = n.low; v <= n.high + 1e-9; v += n.step) out.push_back(v);
        if (std::none_of(out.begin(), out.end(), [&](double known) { return std::abs(known - n.value) < 1e-9; })) out.push_back(n.value);
        std::stable_sort(out.begin(), out.end());
        return out;
    }
    for (int k = 0; k <= kSteps; ++k) {
        double v = n.low + (n.high - n.low) * k / kSteps;
        if (n.whole) v = std::round(v);
        if (std::none_of(out.begin(), out.end(), [&](double known) { return std::abs(known - v) < 1e-9; })) out.push_back(v);
    }
    std::stable_sort(out.begin(), out.end());
    return out;
}

std::string shortNumber(double v) {
    std::string s = std::to_string(v);
    while (s.back() == '0') s.pop_back();
    if (s.back() == '.') s.pop_back();
    return s;
}

}  // namespace

ValueRangeReport identicalOutputRanges(const Document& plan, const ValueRangeOptions& options) {
    ValueRangeReport report;
    const auto original = notesOf(plan, options.seed);
    if (!original) return report;
    report.compiled = true;
    std::vector<Number> numbers = numbersOf(plan);
    if (numbers.size() > options.maxValues) {
        report.valuesLeft = numbers.size() - options.maxValues;
        numbers.resize(options.maxValues);
    }
    report.valuesTried = numbers.size();
    for (const auto& n : numbers) {
        const std::vector<double> values = valuesToTry(n);
        const auto own = static_cast<std::size_t>(std::find(values.begin(), values.end(), n.value) - values.begin());
        const auto sameNotes = [&](std::size_t k) {
            if (n.valid && !n.valid(values[k])) return false;
            Document changed = plan;
            n.put(changed, values[k]);
            const auto notes = notesOf(changed, options.seed);
            return notes && *notes == *original;
        };
        std::size_t first = own, last = own;
        while (first > 0 && sameNotes(first - 1)) --first;
        while (last + 1 < values.size() && sameNotes(last + 1)) ++last;
        if (first == last) continue;
        report.ranges.push_back({n.path, n.what, n.value, values[first], values[last], static_cast<int>(values.size())});
    }
    return report;
}

std::vector<std::string> settingsNotTried() {
    return {"ANCHOR", "ARRANGE",  "CC",        "CHANNEL", "CHANNELS", "CUE",  "DRUM_MAP", "ENDING",  "ENGINE", "FOLLOW", "GENRE",
            "HARMONY", "INSTRUMENT", "INTENSITY", "KEY",   "KEY_CHANGE", "MAX_LEAP", "METER", "MUTE",  "PICKUP", "POLYPHONY", "PPQ",
            "PROGRAM", "ROLE",    "SCALE",     "SECTIONS", "STYLE",   "TEMPO", "THEME",    "TUNING", "TYPE",   "VELOCITY"};
}

std::vector<std::string> settingsNotTried(const Document& plan) {
    std::set<std::string> names;
    for (const auto& s : settingsNotTried()) names.insert(s);
    // A PARAM that its engine does not declare is passed over by addParams (density_mode, energy_entry).
    const auto params = [&](const std::string& engineId, const Params& given) {
        const auto engine = gen::GeneratorRegistry::builtin().info(engineId);
        for (const auto& [name, value] : given) {
            const bool declared = engine.ok() && std::any_of(engine.value().params.begin(), engine.value().params.end(), [&, &key = name](const auto& p) { return p.name == key; });
            if (!declared) names.insert("PARAM " + name);
        }
    };
    for (const auto& t : plan.tracks) {
        params(t.engine.value_or(""), t.params);
        for (const auto& o : t.overrides) params(o.engine.value_or(t.engine.value_or("")), o.params);
    }
    return {names.begin(), names.end()};
}

std::string formatValueRange(const ValueRange& r) {
    return r.what + " " + shortNumber(r.value) + ": the same notes from " + shortNumber(r.from) + " to " + shortNumber(r.to) + " (" + std::to_string(r.tried) +
           " values tried)";
}

}  // namespace mg::mgl
