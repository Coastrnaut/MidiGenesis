// MG-1982: see include/midigenesis/mgl/value_ranges.h.
#include "midigenesis/mgl/value_ranges.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>

#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"

namespace mg::mgl {

namespace {

constexpr int kSteps = 10;

// One number of the plan: where it is, what it may be, and how to put another value in its place.
struct Number {
    std::string path, what;
    double value = 0.0, low = 0.0, high = 1.0;
    bool whole = false;
    std::function<void(Document&, double)> put;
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

std::vector<Number> numbersOf(const Document& plan) {
    std::vector<Number> out;
    const auto& engines = gen::GeneratorRegistry::builtin();
    for (std::size_t i = 0; i < plan.sections.size(); ++i) {
        const SectionStmt& s = plan.sections[i];
        const std::string path = "/sections/" + std::to_string(i);
        if (s.energy) out.push_back({path + "/energy", "section " + s.name + " ENERGY", *s.energy, 0.0, 1.0, false, [i](Document& d, double v) { d.sections[i].energy = v; }});
        if (s.tension) out.push_back({path + "/tension", "section " + s.name + " TENSION", *s.tension, 0.0, 1.0, false, [i](Document& d, double v) { d.sections[i].tension = v; }});
    }
    for (std::size_t i = 0; i < plan.tracks.size(); ++i) {
        const TrackStmt& t = plan.tracks[i];
        const std::string path = "/tracks/" + std::to_string(i);
        if (t.density) out.push_back({path + "/density", "track " + t.name + " DENSITY", *t.density, 0.0, 1.0, false, [i](Document& d, double v) { d.tracks[i].density = v; }});
        if (t.variation) out.push_back({path + "/variation", "track " + t.name + " VARIATION", *t.variation, 0.0, 1.0, false, [i](Document& d, double v) { d.tracks[i].variation = v; }});
        if (!t.engine) continue;
        const auto engine = engines.info(*t.engine);
        if (!engine.ok()) continue;
        for (const auto& spec : engine.value().params) {
            const auto given = t.params.find(spec.name);
            if (given == t.params.end()) continue;
            const std::string name = spec.name;
            out.push_back({path + "/params/" + name, "track " + t.name + " PARAM " + name, given->second, spec.min, spec.max, spec.integer,
                           [i, name](Document& d, double v) { d.tracks[i].params[name] = v; }});
        }
    }
    return out;
}

// The number's own value and even steps over its allowed range, in rising order.
std::vector<double> valuesToTry(const Number& n) {
    std::vector<double> out{n.value};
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

std::string formatValueRange(const ValueRange& r) {
    return r.what + " " + shortNumber(r.value) + ": the same notes from " + shortNumber(r.from) + " to " + shortNumber(r.to) + " (" + std::to_string(r.tried) +
           " values tried)";
}

}  // namespace mg::mgl
