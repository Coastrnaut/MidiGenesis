// MG-1956: bounded-domain screen of the role tools. See include/midigenesis/mcp/domain_screen.h and
// specs/1956-mg-1956-mcp-and-role-tools-system-measure/contracts/domain-screen.md.
#include "midigenesis/mcp/domain_screen.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>

namespace mg::mcp {

namespace {

std::uint64_t fnv1a(const std::string& s) {
    std::uint64_t h = 1469598103934665603ULL;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    return h;
}
// SplitMix64: the same sequence on every compiler (std distributions are not portable).
struct SplitMix {
    std::uint64_t state;
    std::uint64_t next() {
        std::uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
};

std::string typeOf(const Json& schema) {
    const Json& t = schema["type"];
    if (t.isString()) return t.asString();
    if (t.isArray())
        for (const auto& x : t.asArray())
            if (x.isString() && x.asString() != "null") return x.asString();
    return {};
}

struct Values {
    std::vector<DomainValue>& out;
    std::set<std::string> seen;
    bool add(Json v, SeedRange r = SeedRange::None) {
        if (!seen.insert(v.dump()).second) return false;
        out.push_back({std::move(v), false, r});
        return true;
    }
};

void uncovered(ParameterDomain& d, const std::string& why) {
    d.kind = "uncovered";
    d.covered = false;
    d.exhaustive = false;
    d.values.clear();
    d.notes.push_back("not covered: " + why);
}

// Whether a number stands on the schema's step (multipleOf, counted from 0 as JSON Schema does); true without a step.
bool onStep(const Json& schema, const Json& value) {
    if (!schema["multipleOf"].isNumber() || !(schema["multipleOf"].asDouble() > 0)) return true;
    if (schema["multipleOf"].isInt() && value.isInt()) return value.asInt() % schema["multipleOf"].asInt() == 0;
    const double steps = value.asDouble() / schema["multipleOf"].asDouble();
    return std::fabs(steps - std::round(steps)) <= 1e-9 * std::max(1.0, std::fabs(steps));
}

// A default that is not one of the values of an enumerated domain (every value of a range or of its steps) is noted.
void noteUnusedDefault(ParameterDomain& d, const Json& schema) {
    if (!schema.contains("default")) return;
    const Json& def = schema["default"];
    const bool typed = d.kind == "integer" ? def.isInt() : def.isNumber();
    const bool inRange = typed && def.asDouble() >= schema["minimum"].asDouble() && def.asDouble() <= schema["maximum"].asDouble();
    if (!typed) d.notes.push_back("default " + def.dump() + " is not of the parameter's type; not used");
    else if (!inRange) d.notes.push_back("default " + def.dump() + " is outside the range; not used");
    else if (!onStep(schema, def)) d.notes.push_back("default " + def.dump() + " is not on the step; not used");
}

void wideIntegerPoints(ParameterDomain& d, const Json& schema, std::int64_t lo, std::int64_t hi, const DomainOptions& o) {
    Values v{d.values, {}};
    v.add(Json(lo));
    v.add(Json(hi));
    if (schema.contains("default")) {
        const Json& def = schema["default"];
        if (def.isInt() && def.asInt() >= lo && def.asInt() <= hi && !onStep(schema, def))
            d.notes.push_back("default " + def.dump() + " is not on the step; not used");
        else if (def.isInt() && def.asInt() >= lo && def.asInt() <= hi) v.add(def);
        else d.notes.push_back("default " + def.dump() + " is outside the range or not an integer; not used");
    }
    int even = 0;
    const double span = static_cast<double>(hi) - static_cast<double>(lo);
    for (int i = 1; i <= kScreenEvenPoints; ++i) {
        const double p = static_cast<double>(lo) + span * i / (kScreenEvenPoints + 1);
        const auto r = static_cast<std::int64_t>(std::llround(p));
        if (v.add(Json(std::clamp(r, lo, hi)))) ++even;
    }
    if (even < kScreenEvenPoints) d.notes.push_back("evenly spaced points: " + std::to_string(even) + " distinct of 16");
    SplitMix rng{fnv1a(std::to_string(o.screenSeed) + "|" + o.tool + "|" + d.name)};
    const std::uint64_t width = static_cast<std::uint64_t>(hi) - static_cast<std::uint64_t>(lo) + 1;  // 0: full range
    int seeded = 0, draws = 0;
    while (seeded < kScreenSeededPoints && draws < kScreenSeededPoints + kScreenRedraws) {
        ++draws;
        const std::uint64_t r = rng.next();
        const std::uint64_t off = width == 0 ? r : r % width;
        if (v.add(Json(static_cast<std::int64_t>(static_cast<std::uint64_t>(lo) + off)))) ++seeded;
    }
    if (seeded < kScreenSeededPoints) d.notes.push_back("seeded points: " + std::to_string(seeded) + " distinct of 16");
    d.exhaustive = false;
}

void wideNumberPoints(ParameterDomain& d, const Json& schema, double lo, double hi, const DomainOptions& o) {
    Values v{d.values, {}};
    v.add(Json(lo));
    v.add(Json(hi));
    if (schema.contains("default")) {
        const Json& def = schema["default"];
        if (def.isNumber() && def.asDouble() >= lo && def.asDouble() <= hi && !onStep(schema, def))
            d.notes.push_back("default " + def.dump() + " is not on the step; not used");
        else if (def.isNumber() && def.asDouble() >= lo && def.asDouble() <= hi) v.add(Json(def.asDouble()));
        else d.notes.push_back("default " + def.dump() + " is outside the range; not used");
    }
    int even = 0;
    for (int i = 1; i <= kScreenEvenPoints; ++i)
        if (v.add(Json(lo + (hi - lo) * i / (kScreenEvenPoints + 1)))) ++even;
    if (even < kScreenEvenPoints) d.notes.push_back("evenly spaced points: " + std::to_string(even) + " distinct of 16");
    SplitMix rng{fnv1a(std::to_string(o.screenSeed) + "|" + o.tool + "|" + d.name)};
    int seeded = 0, draws = 0;
    while (seeded < kScreenSeededPoints && draws < kScreenSeededPoints + kScreenRedraws) {
        ++draws;
        const double u = static_cast<double>(rng.next() >> 11) * (1.0 / 9007199254740992.0);
        if (v.add(Json(lo + (hi - lo) * u))) ++seeded;
    }
    if (seeded < kScreenSeededPoints) d.notes.push_back("seeded points: " + std::to_string(seeded) + " distinct of 16");
    d.exhaustive = false;
}

}  // namespace

const char* seedRangeName(SeedRange r) {
    switch (r) {
        case SeedRange::Declared: return "declared";
        case SeedRange::Control: return "control";
        default: return "none";
    }
}

ParameterDomain buildDomain(const std::string& name, const Json& schema, bool required, const DomainOptions& o) {
    ParameterDomain d;
    d.name = name;
    d.required = required;
    const std::string type = typeOf(schema);
    if (schema.contains("enum") && schema["enum"].isArray()) {
        d.kind = "enum";
        Values v{d.values, {}};
        for (const auto& e : schema["enum"].asArray()) v.add(e);
    } else if (type == "boolean") {
        d.kind = "boolean";
        Values v{d.values, {}};
        v.add(Json(false));
        v.add(Json(true));
    } else if (type == "integer") {
        const bool hasLo = schema["minimum"].isNumber(), hasHi = schema["maximum"].isNumber();
        const std::int64_t lo = hasLo ? schema["minimum"].asInt() : std::numeric_limits<std::int64_t>::min();
        const std::int64_t hi = hasHi ? schema["maximum"].asInt() : std::numeric_limits<std::int64_t>::max();
        if (name == "seed") {
            d.kind = "seed";
            d.exhaustive = false;
            Values v{d.values, {}};
            int kept = 0;
            for (int i = 0; i < 2 * kScreenSeeds; ++i) {
                const std::int64_t s = o.seedBase + i;
                if (s < lo || s > hi) continue;
                if (v.add(Json(s), i < kScreenSeeds ? SeedRange::Declared : SeedRange::Control)) ++kept;
            }
            if (kept < 2 * kScreenSeeds) d.notes.push_back("seeds: " + std::to_string(kept) + " of 64 inside the schema range");
            d.notes.push_back("seed: declared range " + std::to_string(o.seedBase) + ".." + std::to_string(o.seedBase + kScreenSeeds - 1) +
                              ", control range " + std::to_string(o.seedBase + kScreenSeeds) + ".." + std::to_string(o.seedBase + 2 * kScreenSeeds - 1));
        } else if (!hasLo || !hasHi || lo > hi) {
            uncovered(d, "integer without a finite range");
        } else {
            d.kind = "integer";
            const std::uint64_t width = static_cast<std::uint64_t>(hi) - static_cast<std::uint64_t>(lo) + 1;
            const std::int64_t step = schema["multipleOf"].isInt() ? schema["multipleOf"].asInt() : 0;
            if (width != 0 && width <= static_cast<std::uint64_t>(kScreenEnumerateWidth)) {
                Values v{d.values, {}};
                for (std::int64_t x = lo; x <= hi; ++x) v.add(Json(x));
                noteUnusedDefault(d, schema);
            } else if (step > 0) {
                const std::int64_t first = lo % step == 0 ? lo : lo + (step - ((lo % step) + step) % step);
                const std::uint64_t count = first > hi ? 0 : (static_cast<std::uint64_t>(hi) - static_cast<std::uint64_t>(first)) / static_cast<std::uint64_t>(step) + 1;
                if (count > 0 && count <= static_cast<std::uint64_t>(kScreenEnumerateWidth)) {
                    Values v{d.values, {}};
                    for (std::uint64_t i = 0; i < count; ++i) v.add(Json(first + static_cast<std::int64_t>(i) * step));
                    noteUnusedDefault(d, schema);
                } else {
                    wideIntegerPoints(d, schema, lo, hi, o);
                }
            } else {
                wideIntegerPoints(d, schema, lo, hi, o);
            }
        }
    } else if (type == "number") {
        const bool hasLo = schema["minimum"].isNumber(), hasHi = schema["maximum"].isNumber();
        const double lo = schema["minimum"].asDouble(), hi = schema["maximum"].asDouble();
        if (!hasLo || !hasHi || !(lo <= hi) || !std::isfinite(lo) || !std::isfinite(hi)) {
            uncovered(d, "number without a finite range");
        } else {
            d.kind = "number";
            const double step = schema["multipleOf"].isNumber() ? schema["multipleOf"].asDouble() : 0.0;
            const double count = step > 0 ? std::floor(hi / step) - std::ceil(lo / step) + 1 : 0.0;
            if (step > 0 && count >= 1 && count <= kScreenEnumerateWidth) {
                Values v{d.values, {}};
                const double first = std::ceil(lo / step);
                for (int i = 0; i < static_cast<int>(count); ++i) v.add(Json((first + i) * step));
                noteUnusedDefault(d, schema);
            } else {
                wideNumberPoints(d, schema, lo, hi, o);
            }
        }
    } else {
        uncovered(d, type.empty() ? "no type" : type + " without an enum");
    }
    if (!required) d.values.push_back({Json(), true, SeedRange::None});
    return d;
}

std::vector<ParameterDomain> buildDomains(const Json& inputSchema, const DomainOptions& o) {
    std::vector<ParameterDomain> out;
    std::set<std::string> required;
    if (inputSchema["required"].isArray())
        for (const auto& r : inputSchema["required"].asArray()) required.insert(r.asString());
    if (!inputSchema["properties"].isObject()) return out;
    for (const auto& [name, schema] : inputSchema["properties"].asObject()) out.push_back(buildDomain(name, schema, required.count(name) > 0, o));
    return out;
}

CombinationSet buildCombinations(const std::vector<ParameterDomain>& domains, std::uint64_t limit) {
    CombinationSet c;
    const std::size_t n = domains.size();
    std::vector<std::size_t> sizes(n);
    std::uint64_t product = 1;
    bool empty = false;
    for (std::size_t i = 0; i < n; ++i) {
        sizes[i] = domains[i].values.size();
        if (sizes[i] == 0) empty = true;
        if (product != 0 && sizes[i] != 0 && product > std::numeric_limits<std::uint64_t>::max() / sizes[i]) product = std::numeric_limits<std::uint64_t>::max();
        else if (product != std::numeric_limits<std::uint64_t>::max()) product *= sizes[i];
    }
    if (empty) product = 0;
    c.productSize = product;
    if (product <= limit) {
        c.mode = "full_product";
        if (product == 0) return c;
        std::vector<std::size_t> row(n, 0);
        for (std::uint64_t k = 0; k < product; ++k) {
            c.rows.push_back(row);
            for (std::size_t i = n; i-- > 0;) {  // the first parameter changes slowest
                if (++row[i] < sizes[i]) break;
                row[i] = 0;
            }
        }
        return c;
    }
    // Pairwise covering design: greedy, deterministic (research R3).
    c.mode = "pairwise";
    struct Pair {
        std::size_t i, j;
        std::vector<char> covered;  // a * sizes[j] + b
    };
    std::vector<Pair> pairs;
    std::uint64_t left = 0;
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = i + 1; j < n; ++j) {
            pairs.push_back({i, j, std::vector<char>(sizes[i] * sizes[j], 0)});
            left += sizes[i] * sizes[j];
        }
    auto pairIndex = [n](std::size_t i, std::size_t j) {  // i < j
        return i * n - i * (i + 1) / 2 + (j - i - 1);
    };
    auto isCovered = [&](std::size_t i, std::size_t a, std::size_t j, std::size_t b) {
        if (i > j) {
            std::swap(i, j);
            std::swap(a, b);
        }
        const Pair& p = pairs[pairIndex(i, j)];
        return p.covered[a * sizes[j] + b] != 0;
    };
    std::size_t cursor = 0;  // first pair that may still have an uncovered cell
    while (left > 0) {
        while (cursor < pairs.size() && std::find(pairs[cursor].covered.begin(), pairs[cursor].covered.end(), 0) == pairs[cursor].covered.end()) ++cursor;
        const Pair& seed = pairs[cursor];
        const std::size_t cell = static_cast<std::size_t>(std::find(seed.covered.begin(), seed.covered.end(), 0) - seed.covered.begin());
        std::vector<std::size_t> row(n, 0);
        std::vector<char> fixed(n, 0);
        row[seed.i] = cell / sizes[seed.j];
        row[seed.j] = cell % sizes[seed.j];
        fixed[seed.i] = fixed[seed.j] = 1;
        for (std::size_t k = 0; k < n; ++k) {
            if (fixed[k]) continue;
            std::size_t best = 0;
            int bestGain = -1;
            for (std::size_t v = 0; v < sizes[k]; ++v) {
                int gain = 0;
                for (std::size_t m = 0; m < n; ++m)
                    if (fixed[m] && !isCovered(k, v, m, row[m])) ++gain;
                if (gain > bestGain) {
                    bestGain = gain;
                    best = v;
                }
            }
            row[k] = best;
            fixed[k] = 1;
        }
        for (auto& p : pairs) {
            char& cov = p.covered[row[p.i] * sizes[p.j] + row[p.j]];
            if (!cov) {
                cov = 1;
                --left;
            }
        }
        c.rows.push_back(std::move(row));
    }
    if (n < 2 && c.rows.empty()) {  // one parameter above the limit: its values one by one (pairs need two)
        for (std::size_t v = 0; n == 1 && v < sizes[0]; ++v) c.rows.push_back({v});
    }
    return c;
}

Json argumentsFor(const std::vector<ParameterDomain>& domains, const std::vector<std::size_t>& row) {
    Json args = Json::object();
    for (std::size_t i = 0; i < domains.size() && i < row.size(); ++i) {
        const DomainValue& v = domains[i].values[row[i]];
        if (!v.absent) args[domains[i].name] = v.value;
    }
    return args;
}

SeedRange rangeOf(const std::vector<ParameterDomain>& domains, const std::vector<std::size_t>& row) {
    SeedRange r = SeedRange::None;
    for (std::size_t i = 0; i < domains.size() && i < row.size(); ++i) {
        const SeedRange v = domains[i].values[row[i]].range;
        if (v == SeedRange::Control) return SeedRange::Control;
        if (v == SeedRange::Declared) r = SeedRange::Declared;
    }
    return r;
}

ScreenReport screenTools(const std::vector<ai::ClientTool>& tools, const CollisionCheck& check, const ScreenOptions& options) {
    ScreenReport report;
    report.screenSeed = options.screenSeed;
    bool refused = false;
    for (const auto& tool : tools) {
        ToolScreen ts;
        ts.tool = tool.definition.name;
        ts.domains = buildDomains(tool.definition.inputSchema, {options.screenSeed, options.seedBase, ts.tool});
        for (const auto& d : ts.domains)
            if (d.required && !d.covered) {
                ts.refused = "required parameter '" + d.name + "' is not covered";
                break;
            }
        if (!ts.refused.empty()) {
            refused = true;
            report.tools.push_back(std::move(ts));
            continue;
        }
        ts.combinations = buildCombinations(ts.domains, options.limit);
        for (const auto& row : ts.combinations.rows) {
            Json args = argumentsFor(ts.domains, row);
            const ai::ToolOutcome out = tool.handler ? tool.handler(args) : ai::ToolOutcome{false, "no handler"};
            if (!out.ok) {
                report.failedCalls.push_back({ts.tool, std::move(args), rangeOf(ts.domains, row), out.content});
                continue;
            }
            if (auto reason = check ? check(ts.tool, args, out) : std::nullopt) {
                const SeedRange r = rangeOf(ts.domains, row);
                if (r == SeedRange::Control) ++report.controlCollisions;
                else ++report.declaredCollisions;
                report.collisions.push_back({ts.tool, std::move(args), r, *reason});
            }
        }
        report.tools.push_back(std::move(ts));
    }
    if (!report.collisions.empty() || !report.failedCalls.empty()) report.verdict = "fail";
    else if (refused) report.verdict = "incomplete";
    else report.verdict = "pass";
    return report;
}

Json ScreenReport::toJson() const {
    Json j = Json::object();
    j["screen_seed"] = Json(std::to_string(screenSeed));
    j["verdict"] = Json(verdict);
    j["statement"] = Json(statement);
    j["declared_collisions"] = Json(static_cast<std::int64_t>(declaredCollisions));
    j["control_collisions"] = Json(static_cast<std::int64_t>(controlCollisions));
    Json ts = Json::array();
    for (const auto& t : tools) {
        Json o = Json::object();
        o["tool"] = Json(t.tool);
        if (!t.refused.empty()) o["refused"] = Json(t.refused);
        o["mode"] = Json(t.combinations.mode);
        o["combinations"] = Json(static_cast<std::int64_t>(t.combinations.size()));
        o["full_product_size"] = Json(std::to_string(t.combinations.productSize));
        Json ds = Json::array();
        for (const auto& d : t.domains) {
            Json dj = Json::object();
            dj["name"] = Json(d.name);
            dj["kind"] = Json(d.kind);
            dj["required"] = Json(d.required);
            dj["exhaustive"] = Json(d.exhaustive);
            Json vs = Json::array();
            for (const auto& v : d.values) vs.push(v.absent ? Json("(absent)") : v.value);
            dj["values"] = vs;
            Json ns = Json::array();
            for (const auto& n : d.notes) ns.push(Json(n));
            dj["notes"] = ns;
            ds.push(dj);
        }
        o["domains"] = ds;
        ts.push(o);
    }
    j["tools"] = ts;
    Json cs = Json::array();
    for (const auto& c : collisions) {
        Json o = Json::object();
        o["tool"] = Json(c.tool);
        o["arguments"] = c.arguments;
        o["seed_range"] = Json(seedRangeName(c.range));
        o["reason"] = Json(c.reason);
        cs.push(o);
    }
    j["collisions"] = cs;
    Json fs = Json::array();
    for (const auto& f : failedCalls) {
        Json o = Json::object();
        o["tool"] = Json(f.tool);
        o["arguments"] = f.arguments;
        o["seed_range"] = Json(seedRangeName(f.range));
        o["content"] = Json(f.content);
        fs.push(o);
    }
    j["failed_calls"] = fs;
    return j;
}

}  // namespace mg::mcp
