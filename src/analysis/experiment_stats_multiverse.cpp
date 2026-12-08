// MG-904 (Round 7 G7b): stats.py multiverse / specification curve, statement by statement (scripts/experiments/stats.py
// MULTIVERSE_DIMENSIONS .. curve_svg). Research decisions: specs/904-mg-904-studio-stats-multiverse/research.md D1-D8.
// Qt-free, network-free, part of mg_core.
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/project.h"

namespace mg::xstats {

namespace {

const char* const kNote =
    "descriptive sensitivity analysis; no joint test and no multiverse p-value; the frozen primary stays the reported result";

// MULTIVERSE_DIMENSIONS in declaration order; the first option is the default.
const std::vector<std::pair<std::string, std::vector<std::string>>>& defaultDimensions() {
    static const std::vector<std::pair<std::string, std::vector<std::string>>> d = {
        {"aggregation", {"seed_mean", "seed_median", "first_seed"}},
        {"zeros", {"drop", "pratt"}},
        {"exclusions", {"as_registered", "failures_as_failures"}},
        {"unknown", {"exclude", "pessimistic", "incomparable"}},
        {"test", {"wilcoxon", "sign", "permutation"}},
        {"interval", {"percentile", "bca", "cluster_percentile"}},
    };
    return d;
}

const std::vector<std::string>* allowedOptions(const std::string& name) {
    for (const auto& [n, opts] : defaultDimensions())
        if (n == name) return &opts;
    return nullptr;
}

// Python `==` between parsed JSON values (numbers by value, bools as 0/1, containers element by element).
bool pyEqual(const Json& a, const Json& b) {
    if (isPyNumber(a) && isPyNumber(b)) {
        if (a.isInt() && b.isInt()) return a.asInt() == b.asInt();
        return pyNumber(a) == pyNumber(b);
    }
    if (a.type() != b.type()) return false;
    if (a.isArray()) {
        if (a.size() != b.size()) return false;
        for (std::size_t i = 0; i < a.size(); ++i)
            if (!pyEqual(a.asArray()[i], b.asArray()[i])) return false;
        return true;
    }
    if (a.isObject()) {
        if (a.size() != b.size()) return false;
        for (const auto& [k, v] : a.asObject())
            if (!b.contains(k) || !pyEqual(v, b[k])) return false;
        return true;
    }
    return a.dump() == b.dump();
}

bool contains(const std::vector<Json>& list, const Json& v) {
    for (const auto& x : list)
        if (pyEqual(x, v)) return true;
    return false;
}

bool plainName(const Json& v) {  // re.fullmatch(r"[A-Za-z0-9_.-]+", v)
    if (!v.isString() || v.asString().empty()) return false;
    for (char c : v.asString())
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '.' || c == '-')) return false;
    return true;
}

bool finiteNumber(const Json& v) { return isPyNumber(v) && std::isfinite(pyNumber(v)); }  // isinstance (int, float), isfinite

void appendEscaped(std::string& out, const std::string& s) {  // json.dumps string with ensure_ascii
    out.push_back('"');
    for (std::size_t i = 0; i < s.size();) {
        const auto b = static_cast<unsigned char>(s[i]);
        const std::size_t len = b >= 0xF0 ? 4 : b >= 0xE0 ? 3 : b >= 0xC0 ? 2 : 1;
        char32_t cp = len == 1 ? b : len == 2 ? (b & 0x1Fu) : len == 3 ? (b & 0x0Fu) : (b & 0x07u);
        for (std::size_t k = 1; k < len && i + k < s.size(); ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3Fu);
        i += len;
        char buf[16];
        switch (cp) {
            case '"': out += "\\\""; continue;
            case '\\': out += "\\\\"; continue;
            case '\n': out += "\\n"; continue;
            case '\r': out += "\\r"; continue;
            case '\t': out += "\\t"; continue;
            case '\b': out += "\\b"; continue;
            case '\f': out += "\\f"; continue;
            default: break;
        }
        if (cp < 0x20 || (cp > 0x7F && cp < 0x10000)) {
            std::snprintf(buf, sizeof buf, "\\u%04x", static_cast<unsigned>(cp));
            out += buf;
        } else if (cp >= 0x10000) {
            const char32_t v = cp - 0x10000;
            std::snprintf(buf, sizeof buf, "\\u%04x\\u%04x", static_cast<unsigned>(0xD800 + (v >> 10)), static_cast<unsigned>(0xDC00 + (v & 0x3FF)));
            out += buf;
        } else {
            out.push_back(static_cast<char>(cp));
        }
    }
    out.push_back('"');
}

std::string pyFloatJson(double d) {  // json float repr
    if (std::isnan(d)) return "NaN";
    if (std::isinf(d)) return d > 0 ? "Infinity" : "-Infinity";
    return pyRepr(d);
}

void dumpPy(std::string& out, const Json& v, int indent, int level) {
    auto newline = [&](int lvl) {
        out.push_back('\n');
        out.append(static_cast<std::size_t>(indent * lvl), ' ');
    };
    switch (v.type()) {
        case Json::Type::Null: out += "null"; break;
        case Json::Type::Bool: out += v.asBool() ? "true" : "false"; break;
        case Json::Type::Int: out += std::to_string(v.asInt()); break;
        case Json::Type::Double: out += pyFloatJson(v.asDouble()); break;
        case Json::Type::String: appendEscaped(out, v.asString()); break;
        case Json::Type::Array: {
            const auto& a = v.asArray();
            if (a.empty()) {
                out += "[]";
                break;
            }
            out.push_back('[');
            for (std::size_t i = 0; i < a.size(); ++i) {
                if (i) out.push_back(',');
                if (indent >= 0) newline(level + 1);
                dumpPy(out, a[i], indent, level + 1);
            }
            if (indent >= 0) newline(level);
            out.push_back(']');
            break;
        }
        case Json::Type::Object: {
            const auto& o = v.asObject();
            if (o.empty()) {
                out += "{}";
                break;
            }
            out.push_back('{');
            bool first = true;
            for (const auto& [k, x] : o) {
                if (!first) out.push_back(',');
                first = false;
                if (indent >= 0) newline(level + 1);
                appendEscaped(out, k);
                out += indent >= 0 ? ": " : ":";
                dumpPy(out, x, indent, level + 1);
            }
            if (indent >= 0) newline(level);
            out.push_back('}');
            break;
        }
    }
}

int sign(double x) { return (x > 0) - (x < 0); }

Json clean(double v) { return std::isfinite(v) ? Json(v) : Json(); }  // `_clean` of a float

double pyMinOf(const std::vector<double>& v) {  // Python min(list)
    double m = v.front();
    for (std::size_t i = 1; i < v.size(); ++i)
        if (v[i] < m) m = v[i];
    return m;
}
double pyMaxOf(const std::vector<double>& v) {
    double m = v.front();
    for (std::size_t i = 1; i < v.size(); ++i)
        if (v[i] > m) m = v[i];
    return m;
}

using Dims = std::vector<std::pair<std::string, std::pair<std::vector<Json>, Json>>>;  // name -> (options, preregistered)

Dims multiverseDimensions(const Json& decl, const Json& rows) {
    std::vector<std::string> refs;  // sorted set of the values' keys
    for (const auto& r : rows.asArray())
        if (r.isObject() && r["values"].isObject())
            for (const auto& [k, v] : r["values"].asObject()) refs.push_back(k);
    std::sort(refs.begin(), refs.end());
    refs.erase(std::unique(refs.begin(), refs.end()), refs.end());
    Dims dims;
    auto find = [&](const std::string& n) {
        for (auto& d : dims)
            if (d.first == n) return &d;
        return static_cast<std::pair<std::string, std::pair<std::vector<Json>, Json>>*>(nullptr);
    };
    if (decl.contains("dimensions"))
        for (const auto& d : decl["dimensions"].asArray()) {
            const std::string name = d["name"].asString();
            std::vector<Json> opts(d["options"].asArray().begin(), d["options"].asArray().end());
            if (auto* e = find(name))
                e->second = {opts, d["preregistered"]};
            else
                dims.push_back({name, {opts, d["preregistered"]}});
        }
    for (const auto& [name, options] : defaultDimensions())
        if (!find(name)) dims.push_back({name, {{Json(options[0])}, Json(options[0])}});
    if (!find("reference") && refs.size() == 1) dims.push_back({"reference", {{Json(refs[0])}, Json(refs[0])}});
    return dims;
}

std::vector<Json> enumerateSpecifications(const Dims& dims) {  // itertools.product, last dimension fastest
    std::vector<Json> out;
    std::vector<std::size_t> idx(dims.size(), 0);
    for (const auto& d : dims)
        if (d.second.first.empty()) return out;
    while (true) {
        Json s = Json::object();
        for (std::size_t i = 0; i < dims.size(); ++i) s[dims[i].first] = dims[i].second.first[idx[i]];
        out.push_back(s);
        std::size_t k = dims.size();
        while (k > 0) {
            --k;
            if (++idx[k] < dims[k].second.first.size()) break;
            idx[k] = 0;
            if (k == 0) return out;
        }
        if (dims.empty()) return out;
    }
}

Json preregisteredOf(const Dims& dims) {
    Json p = Json::object();
    for (const auto& d : dims) p[d.first] = d.second.second;
    return p;
}

std::pair<std::vector<Json>, bool> sampleSpecifications(const std::vector<Json>& specs, const Dims& dims, std::size_t limit,
                                                        std::uint64_t seed) {
    if (specs.size() <= limit) return {specs, false};
    const Json prereg = preregisteredOf(dims);
    std::size_t best = 0;
    for (std::size_t i = 1; i < dims.size(); ++i)
        if (dims[i].second.first.size() > dims[best].second.first.size()) best = i;  // first declared on ties
    const std::string stratumDim = dims[best].first;
    const auto& options = dims[best].second.first;
    const std::size_t base = limit / options.size(), rem = limit % options.size();
    PyRandom rng(seed);
    std::vector<std::size_t> chosen;
    for (std::size_t k = 0; k < options.size(); ++k) {
        std::vector<std::size_t> members;
        for (std::size_t i = 0; i < specs.size(); ++i)
            if (pyEqual(specs[i][stratumDim], options[k])) members.push_back(i);
        const std::size_t want = std::min(members.size(), base + (k < rem ? 1 : 0));
        std::vector<std::size_t> take;
        for (std::size_t j : rng.sampleIndices(members.size(), want)) take.push_back(members[j]);
        std::optional<std::size_t> pre;
        for (std::size_t i : members)
            if (pyEqual(specs[i], prereg)) {
                pre = i;
                break;
            }
        if (pre && std::find(take.begin(), take.end(), *pre) == take.end()) {
            if (take.empty()) throw std::out_of_range("list assignment index out of range");
            take.back() = *pre;
        }
        chosen.insert(chosen.end(), take.begin(), take.end());
    }
    std::sort(chosen.begin(), chosen.end());
    std::vector<Json> out;
    for (std::size_t i : chosen) out.push_back(specs[i]);
    return {out, true};
}

double failureValue(const Json& decl, const Json& rows, const Json& reference) {
    if (decl.contains("failure_value")) return pyNumber(decl["failure_value"]);
    std::vector<double> seen;
    const std::string ref = reference.asString();
    for (const auto& r : rows.asArray())
        if (r["status"].isString() && r["status"].asString() == "ok") {
            const Json v = r["values"].contains(ref) ? r["values"][ref] : Json();
            if (!v.isNull()) seen.push_back(pyNumber(v));
        }
    return seen.empty() ? 0.0 : pyMinOf(seen);
}

// The first_seed key (0, seed, i) or (1, 0, i), compared as Python tuples.
struct SeedKey {
    int group;
    double seed;
    std::int64_t seedInt;
    bool seedIsInt;
    std::size_t index;
};
bool keyLess(const SeedKey& a, const SeedKey& b) {
    if (a.group != b.group) return a.group < b.group;
    if (a.seedIsInt && b.seedIsInt) {
        if (a.seedInt != b.seedInt) return a.seedInt < b.seedInt;
    } else if (a.seed != b.seed) {
        return a.seed < b.seed;
    }
    return a.index < b.index;
}

std::string effectFor(const std::string& test) {
    return test == "wilcoxon" ? "hodges_lehmann_shift" : test == "sign" ? "median_difference" : "mean_difference";
}

Json analyseSpecification(const Json& rows, const Json& options, const Json& decl, int resamples) {
    const Json ref = options["reference"];
    const std::string refKey = ref.asString();
    const double fail = failureValue(decl, rows, ref);
    std::vector<std::string> unitOrder;
    std::map<std::string, std::vector<std::pair<SeedKey, double>>> perUnit;
    std::map<std::string, std::string> clusterOf;
    const auto& rs = rows.asArray();
    for (std::size_t i = 0; i < rs.size(); ++i) {
        const Json& r = rs[i];
        double v;
        if (r["status"].isString() && r["status"].asString() == "technical_failure") {
            if (options["exclusions"].asString() == "as_registered") continue;
            v = fail;
        } else {
            const Json x = r["values"].contains(refKey) ? r["values"][refKey] : Json();
            if (x.isNull()) {
                if (options["unknown"].asString() == "exclude") continue;
                v = options["unknown"].asString() == "pessimistic" ? fail : 0.0;
            } else {
                v = pyNumber(x);
            }
        }
        const Json seed = r.contains("seed") ? r["seed"] : Json();
        SeedKey key{1, 0.0, 0, true, i};
        if (seed.isNumber()) key = SeedKey{0, pyNumber(seed), seed.isInt() ? seed.asInt() : 0, seed.isInt(), i};
        const std::string unit = pyStr(r["unit"]);
        perUnit[unit].push_back({key, v});
        if (!clusterOf.count(unit)) clusterOf[unit] = r.contains("cluster") ? pyStr(r["cluster"]) : pyStr(r["unit"]);
    }
    std::vector<std::pair<std::string, double>> units;  // sorted(per_unit): std::map order is code point order
    const std::string agg = options["aggregation"].asString();
    for (const auto& [u, list] : perUnit) {
        if (agg == "first_seed") {
            const auto* best = &list.front();
            for (const auto& e : list)
                if (keyLess(e.first, best->first) || (!keyLess(best->first, e.first) && e.second < best->second)) best = &e;
            units.push_back({u, best->second});
        } else {
            std::vector<double> vals;
            for (const auto& e : list) vals.push_back(e.second);
            units.push_back({u, agg == "seed_mean" ? mean(vals) : median(vals)});
        }
    }
    const std::string zeros = options["zeros"].asString();
    if (zeros == "drop") {
        std::vector<std::pair<std::string, double>> kept;
        for (const auto& uv : units)
            if (uv.second != 0.0) kept.push_back(uv);
        units = kept;
    }
    std::vector<double> vals;
    for (const auto& uv : units) vals.push_back(uv.second);
    Json row = Json::object();
    row["options"] = options;
    row["n_units"] = static_cast<std::int64_t>(vals.size());
    if (vals.empty()) {
        row["effect"] = Json();
        row["estimate"] = Json();
        row["interval"] = Json(JsonArray{Json(), Json()});
        row["p_raw"] = Json();
        row["significant"] = false;
        row["reason"] = "no usable unit";
        return row;
    }
    const std::string test = options["test"].asString();
    double p;
    Statistic stat;
    if (test == "wilcoxon") {
        p = wilcoxonSignedRank(vals, zeros == "pratt" ? "pratt" : "wilcox")["p_two_sided"].asDouble();
        stat = [](const std::vector<double>& d) { return walshMedian(d); };
    } else if (test == "sign") {
        p = signTest(vals, zeros)["p_two_sided"].asDouble();
        stat = [](const std::vector<double>& d) { return median(d); };
    } else {
        p = permutationTest(vals, kMultiverseSeed)["p_two_sided"].asDouble();
        stat = [](const std::vector<double>& d) { return mean(d); };
    }
    const std::string effect = effectFor(test);
    const std::string interval = options["interval"].asString();
    Json iv;
    if (interval == "percentile") {
        iv = percentileBootstrapCi(vals, stat, resamples, kBootstrapSeed, 0.95, effect);
    } else if (interval == "cluster_percentile") {
        std::map<std::string, std::vector<double>> groups;
        for (const auto& [u, v] : units) groups[clusterOf[u]].push_back(v);
        std::vector<std::vector<double>> clusters;
        for (const auto& [c, g] : groups) clusters.push_back(g);
        const std::int64_t minClusters = decl.contains("min_clusters") ? static_cast<std::int64_t>(pyNumber(decl["min_clusters"])) : 0;
        if (static_cast<std::int64_t>(clusters.size()) < minClusters) {
            iv = Json::object();
            iv["interval"] = Json(JsonArray{Json(kNaN), Json(kNaN)});
            row["interval_reason"] = std::to_string(clusters.size()) + " clusters, fewer than the validated " + pyStr(decl["min_clusters"]);
        } else {
            iv = clusterBootstrapCi(clusters, stat, resamples, kBootstrapSeed, 0.95, effect);
        }
        row["n_clusters"] = static_cast<std::int64_t>(clusters.size());
    } else {
        iv = bcaCi(vals, stat, resamples, kBootstrapSeed, 0.95, nullptr, effect);
    }
    row["effect"] = effect;
    row["estimate"] = clean(stat(vals));
    Json ivOut = Json::array();
    for (const auto& x : iv["interval"].asArray()) ivOut.push(x.isNumber() ? clean(x.asDouble()) : Json());
    row["interval"] = ivOut;
    row["p_raw"] = clean(p);
    row["significant"] = p < 0.05;
    return row;
}

std::string robustnessLabel(double share) { return share >= 0.9 ? "robust" : (share < 0.5 ? "fragile" : "mixed"); }

}  // namespace

Json multiversePreregistered(const Json& decl, const Json& rows) { return preregisteredOf(multiverseDimensions(decl, rows)); }

Json analyseSpecificationRow(const Json& rows, const Json& options, const Json& decl, int resamples) {
    return analyseSpecification(rows, options, decl, resamples);
}

std::string pyJsonDumps(const Json& value, int indent) {
    std::string out;
    dumpPy(out, value, indent, 0);
    return out;
}

std::string pyFormatFixed(double x, int digits) {
    if (std::isnan(x)) return "nan";
    if (std::isinf(x)) return x > 0 ? "inf" : "-inf";
    char buf[400];
    const auto r = std::to_chars(buf, buf + sizeof buf, x, std::chars_format::fixed, digits);
    return std::string(buf, r.ptr);
}

std::string htmlEscape(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#x27;"; break;
            default: out.push_back(c);
        }
    }
    return out;
}

std::string pyStr(const Json& v) {
    if (v.isString()) return v.asString();
    return pyReprJson(v);
}

std::string pyReprJson(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return "None";
        case Json::Type::Bool: return v.asBool() ? "True" : "False";
        case Json::Type::Int: return std::to_string(v.asInt());
        case Json::Type::Double: return pyRepr(v.asDouble());
        case Json::Type::String: return pyReprString(v.asString());
        case Json::Type::Array: {
            std::string out = "[";
            for (std::size_t i = 0; i < v.size(); ++i) out += (i ? ", " : "") + pyReprJson(v.asArray()[i]);
            return out + "]";
        }
        case Json::Type::Object: {
            std::string out = "{";
            bool first = true;
            for (const auto& [k, x] : v.asObject()) {
                out += (first ? "" : ", ") + pyReprString(k) + ": " + pyReprJson(x);
                first = false;
            }
            return out + "}";
        }
    }
    return "";
}

std::string sha256Text(const std::string& bytes) { return sha256Hex(bytes); }

std::vector<std::string> validateMultiverse(const Json& decl, const Json& rows) {
    std::vector<std::string> out;
    if (!decl.isObject() || !decl["schema"].isString() || decl["schema"].asString() != "mg.multiverse.declaration/1")
        return {"declaration schema is not mg.multiverse.declaration/1"};
    for (const char* key : {"entry", "primary"})
        if (!plainName(decl[key])) out.push_back(std::string("declaration ") + key + " missing or not a plain name");
    if (!rows.isArray() || rows.size() == 0) {
        out.push_back("raw table has no rows");
        return out;
    }
    std::vector<std::string> refs;
    const auto& rs = rows.asArray();
    for (std::size_t i = 0; i < rs.size(); ++i) {
        const Json& r = rs[i];
        if (!r.isObject()) throw std::runtime_error("raw row " + std::to_string(i) + " is not an object ('" + pyStr(r) + "' has no attribute 'get')");
        const Json status = r.contains("status") ? r["status"] : Json();
        if (!(status.isString() && (status.asString() == "ok" || status.asString() == "technical_failure")))
            out.push_back("raw row " + std::to_string(i) + ": status " + pyReprJson(status) + " is not ok or technical_failure");
        const Json vals = r.contains("values") ? r["values"] : Json();
        if (!vals.isObject() || !r.contains("unit")) {
            out.push_back("raw row " + std::to_string(i) + ": unit or values missing");
            continue;
        }
        for (const auto& [k, v] : vals.asObject()) {
            refs.push_back(k);
            if (!v.isNull() && !(v.isNumber() && std::isfinite(v.asDouble())))
                out.push_back("raw row " + std::to_string(i) + ": value " + k + " is neither a number nor null");
        }
    }
    std::sort(refs.begin(), refs.end());
    refs.erase(std::unique(refs.begin(), refs.end()), refs.end());
    std::vector<std::string> seen;
    const Json dimsJ = decl.contains("dimensions") ? decl["dimensions"] : Json();
    if (!dimsJ.isNull() && !dimsJ.isArray() && !(dimsJ.isBool() && !dimsJ.asBool()) && !(dimsJ.isNumber() && pyNumber(dimsJ) == 0) &&
        !(dimsJ.isString() && dimsJ.asString().empty()) && !(dimsJ.isObject() && dimsJ.size() == 0))
        throw std::runtime_error("declaration dimensions is not a list");
    if (dimsJ.isArray())
        for (const auto& d : dimsJ.asArray()) {
            const Json name = d.isObject() && d.contains("name") ? d["name"] : Json();
            std::vector<Json> allowed;
            bool known = false;
            if (name.isString() && name.asString() == "reference") {
                for (const auto& r : refs) allowed.push_back(Json(r));
                known = true;
            } else if (name.isString()) {
                if (const auto* a = allowedOptions(name.asString())) {
                    for (const auto& o : *a) allowed.push_back(Json(o));
                    known = true;
                }
            }
            if (!known) {
                out.push_back("unknown dimension " + pyReprJson(name));
                continue;
            }
            const std::string n = name.asString();
            if (std::find(seen.begin(), seen.end(), n) != seen.end()) out.push_back("dimension " + n + " declared twice");
            seen.push_back(n);
            const Json opts = d.contains("options") ? d["options"] : Json();
            bool repeated = false;
            if (opts.isArray())
                for (std::size_t i = 0; i < opts.size() && !repeated; ++i)
                    for (std::size_t j = 0; j < i; ++j)
                        if (pyEqual(opts.asArray()[i], opts.asArray()[j])) repeated = true;
            if (!opts.isArray() || opts.size() == 0 || repeated) {
                out.push_back("dimension " + n + ": options missing or repeated");
                continue;
            }
            for (const auto& o : opts.asArray())
                if (!contains(allowed, o)) out.push_back("dimension " + n + ": unknown option " + pyReprJson(o));
            const std::vector<Json> optList(opts.asArray().begin(), opts.asArray().end());
            if (!contains(optList, d.contains("preregistered") ? d["preregistered"] : Json()))
                out.push_back("dimension " + n + ": the preregistered option must be exactly one of its options");
        }
    if (std::find(seen.begin(), seen.end(), "reference") == seen.end() && refs.size() != 1)
        out.push_back("several references in the raw table: declare a reference dimension");
    for (const char* key : {"failure_value", "frozen_estimate"})
        if (decl.contains(key) && !finiteNumber(decl[key])) out.push_back(std::string(key) + " is not a finite number");
    auto positiveInt = [](const Json& v) { return (v.isInt() && v.asInt() >= 1) || (v.isBool() && v.asBool()); };
    if (decl.contains("resamples") && !positiveInt(decl["resamples"])) out.push_back("resamples is not a positive integer");
    if (decl.contains("min_clusters") && !positiveInt(decl["min_clusters"])) out.push_back("min_clusters is not a positive integer");
    return out;
}

Json specificationCurve(const Json& decl, const Json& rows, const Json& frozenEstimate, const std::string& frozenSource) {
    const Dims dims = multiverseDimensions(decl, rows);
    const std::vector<Json> full = enumerateSpecifications(dims);
    const auto [specs, sampled] = sampleSpecifications(full, dims, kMultiverseLimit, kMultiverseSeed);
    const Json prereg = preregisteredOf(dims);
    const Json resamplesJ = decl.contains("resamples") ? decl["resamples"] : Json(kMultiverseResamples);
    const int resamples = static_cast<int>(pyNumber(resamplesJ));
    const int want = sign(pyNumber(frozenEstimate));
    Json outSpecs = Json::array();
    std::vector<Json> rowsOut;
    for (std::size_t k = 0; k < specs.size(); ++k) {
        Json row = analyseSpecification(rows, specs[k], decl, resamples);
        row["agrees"] = !row["estimate"].isNull() && sign(row["estimate"].asDouble()) == want;
        char id[32];  // room for any size_t
        std::snprintf(id, sizeof id, "S%03zu", k + 1);
        row["id"] = id;
        row["preregistered"] = pyEqual(specs[k], prereg);
        rowsOut.push_back(row);
        outSpecs.push(row);
    }
    const auto n = static_cast<std::int64_t>(rowsOut.size());
    std::vector<double> effects;
    std::int64_t agrees = 0, significant = 0, notEstimable = 0;
    for (const auto& s : rowsOut) {
        if (!s["estimate"].isNull()) effects.push_back(s["estimate"].asDouble());
        agrees += s["agrees"].asBool();
        significant += s["significant"].asBool();
        notEstimable += s["estimate"].isNull();
    }
    const double same = static_cast<double>(agrees) / static_cast<double>(n);
    Json moves = Json::object();
    std::string best;
    double bestMove = 0.0;
    for (const auto& [name, d] : dims) {
        if (d.first.size() < 2) continue;
        std::vector<double> meds;
        for (const auto& o : d.first) {
            std::vector<double> est;
            for (const auto& s : rowsOut)
                if (pyEqual(s["options"][name], o) && !s["estimate"].isNull()) est.push_back(s["estimate"].asDouble());
            const double m = median(est);
            if (!std::isnan(m)) meds.push_back(m);
        }
        const double move = meds.size() > 1 ? pyMaxOf(meds) - pyMinOf(meds) : 0.0;
        moves[name] = move;
        if (best.empty() || move > bestMove) {
            best = name;
            bestMove = move;
        }
    }
    Json curve = Json::object();
    curve["schema"] = "mg.multiverse.curve/1";
    curve["entry"] = decl["entry"];
    curve["primary"] = decl["primary"];
    curve["frozen_estimate"] = frozenEstimate;
    curve["frozen_source"] = frozenSource;
    curve["declaration_sha256"] = sha256Hex(pyJsonDumps(decl, -1));
    curve["raw_sha256"] = decl.contains("raw_sha256") ? decl["raw_sha256"] : Json();
    Json dimsOut = Json::array();
    for (const auto& [name, d] : dims) {
        Json o = Json::object();
        o["name"] = name;
        Json opts = Json::array();
        for (const auto& x : d.first) opts.push(x);
        o["options"] = opts;
        o["preregistered"] = d.second;
        dimsOut.push(o);
    }
    curve["dimensions"] = dimsOut;
    curve["n_full"] = static_cast<std::int64_t>(full.size());
    curve["sampled"] = sampled;
    curve["seed"] = kMultiverseSeed;
    curve["resamples"] = resamplesJ;
    curve["specifications"] = outSpecs;
    Json summary = Json::object();
    summary["n"] = n;
    summary["same_sign_share"] = same;
    summary["significant_share"] = static_cast<double>(significant) / static_cast<double>(n);
    summary["not_estimable"] = notEstimable;
    summary["median_effect"] = effects.empty() ? Json() : clean(median(effects));
    summary["effect_range"] = effects.empty() ? Json(JsonArray{Json(), Json()}) : Json(JsonArray{Json(pyMinOf(effects)), Json(pyMaxOf(effects))});
    summary["effect_range_by_dimension"] = moves;
    summary["most_influential_dimension"] = best.empty() ? Json() : Json(best);
    summary["label"] = robustnessLabel(same);
    curve["summary"] = summary;
    curve["note"] = kNote;
    return curve;
}

std::string curveSvg(const Json& curve) {
    struct R {
        double estimate;
        std::string id;
        Json interval;
        bool preregistered, significant;
    };
    std::vector<R> rows;
    for (const auto& s : curve["specifications"].asArray())
        if (!s["estimate"].isNull())
            rows.push_back({pyNumber(s["estimate"]), s["id"].asString(), s["interval"], s["preregistered"].asBool(), s["significant"].asBool()});
    std::stable_sort(rows.begin(), rows.end(), [](const R& a, const R& b) { return a.estimate < b.estimate || (a.estimate == b.estimate && a.id < b.id); });
    const double w = 720.0, h = 360.0, left = 60.0, top = 40.0, bottom = 320.0;
    std::vector<double> ys = {0.0};
    for (const auto& r : rows) ys.push_back(r.estimate);
    for (const auto& r : rows)
        for (const auto& v : r.interval.asArray())
            if (!v.isNull()) ys.push_back(pyNumber(v));
    double lo = pyMinOf(ys), hi = pyMaxOf(ys);
    if (hi == lo) {
        lo = lo - 1.0;
        hi = hi + 1.0;
    }
    auto y = [&](double v) { return bottom - (v - lo) / (hi - lo) * (bottom - top); };
    const double step = (w - left - 20.0) / static_cast<double>(std::max<std::size_t>(1, rows.size()));
    const Json& s = curve["summary"];
    const std::string title = pyStr(curve["entry"]) + " " + pyStr(curve["primary"]) + ": " + s["label"].asString() + ", same sign " +
                              pyFormatFixed(pyNumber(s["same_sign_share"]), 3) + ", significant " + pyFormatFixed(pyNumber(s["significant_share"]), 3) +
                              ", n = " + pyStr(s["n"]);
    auto f2 = [](double x) { return pyFormatFixed(x, 2); };
    std::vector<std::string> parts;
    parts.push_back("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" + pyFormatFixed(w, 0) + "\" height=\"" + pyFormatFixed(h, 0) +
                    "\" viewBox=\"0 0 " + pyFormatFixed(w, 0) + " " + pyFormatFixed(h, 0) + "\">");
    parts.push_back("<title>" + htmlEscape(title) + "</title>");
    parts.push_back("<text x=\"" + f2(left) + "\" y=\"20.00\" font-family=\"sans-serif\" font-size=\"12\">" + htmlEscape(title) + "</text>");
    parts.push_back("<line x1=\"" + f2(left) + "\" y1=\"" + f2(y(0.0)) + "\" x2=\"" + f2(w - 20) + "\" y2=\"" + f2(y(0.0)) +
                    "\" stroke=\"#888\" stroke-dasharray=\"4 3\"/>");
    parts.push_back("<text x=\"4.00\" y=\"" + f2(y(hi) + 4) + "\" font-family=\"sans-serif\" font-size=\"10\">" + pyFormatG(hi, 3) + "</text>");
    parts.push_back("<text x=\"4.00\" y=\"" + f2(y(lo) + 4) + "\" font-family=\"sans-serif\" font-size=\"10\">" + pyFormatG(lo, 3) + "</text>");
    for (std::size_t k = 0; k < rows.size(); ++k) {
        const R& r = rows[k];
        const double x = left + step * (static_cast<double>(k) + 0.5);
        const auto& iv = r.interval.asArray();
        if (iv.size() == 2 && !iv[0].isNull() && !iv[1].isNull())
            parts.push_back("<line x1=\"" + f2(x) + "\" y1=\"" + f2(y(pyNumber(iv[0]))) + "\" x2=\"" + f2(x) + "\" y2=\"" + f2(y(pyNumber(iv[1]))) +
                            "\" stroke=\"#9ab\"/>");
        const std::string fill = r.preregistered ? "#c33" : (r.significant ? "#246" : "#fff");
        parts.push_back("<circle cx=\"" + f2(x) + "\" cy=\"" + f2(y(r.estimate)) + "\" r=\"3.00\" fill=\"" + fill + "\" stroke=\"#246\"><title>" +
                        htmlEscape(r.id) + (r.preregistered ? " (preregistered)" : "") + "</title></circle>");
    }
    parts.push_back("<text x=\"" + f2(left) + "\" y=\"" + f2(h - 12) + "\" font-family=\"sans-serif\" font-size=\"10\">" + htmlEscape(kNote) + "</text>");
    parts.push_back("</svg>");
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) out += (i ? "\n" : "") + parts[i];
    return out + "\n";
}

}  // namespace mg::xstats
