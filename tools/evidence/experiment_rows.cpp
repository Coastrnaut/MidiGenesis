// The pure row helpers of scripts/experiments/review/experiment.py (MG-3696, slice 1 of the experiment-script
// thinning). Each op keeps the Python helper's answer byte for byte (rows_equiv_test.py checks the recorded answers):
//   - values follow Python's rules: 1 == 1.0 == True, truth of empty values, `is True`, int op int stays int;
//   - checks run in the old evaluation order, so the first error is the one the old code raised: a failed require
//     is kind "value" with the old message, a missing subscript kind "key" with the key, a str concatenation with a
//     non-str kind "type";
//   - the answer is JSON text written in the old insertion order (mg::Json objects are sorted maps). A sub-object
//     copied from an input (delta, role) is written in sorted key order; every producer writes those sorted already.
// Not reproduced (no producer creates them): TypeError from unhashable or incomparable values, iteration over a
// non-dict where the old code iterated a dict, integers beyond 2^53 compared with floats.
#include "experiment_rows.h"

#include "canonjson.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence {

namespace {

using mg::Json;
using mg::JsonArray;
using mg::JsonObject;
using Type = mg::Json::Type;

struct PyError {
    std::string kind;     // value | key | type
    std::string message;
    Json key;             // the missing key (kind key)
};

[[noreturn]] void raiseValue(const std::string& message) { throw PyError{"value", message, Json()}; }
[[noreturn]] void raiseType(const std::string& message) { throw PyError{"type", message, Json()}; }
void require(bool ok, const char* message) {
    if (!ok) raiseValue(message);
}

const char* typeName(const Json& v) {
    switch (v.type()) {
        case Type::Null: return "NoneType";
        case Type::Bool: return "bool";
        case Type::Int: return "int";
        case Type::Double: return "float";
        case Type::String: return "str";
        case Type::Array: return "list";
        case Type::Object: return "dict";
    }
    return "object";
}

// --- Python value semantics -------------------------------------------------------------------------------------

bool isNum(const Json& v) { return v.type() == Type::Bool || v.type() == Type::Int || v.type() == Type::Double; }
bool isIntLike(const Json& v) { return v.type() == Type::Bool || v.type() == Type::Int; }
std::int64_t intOf(const Json& v) { return v.type() == Type::Bool ? (v.asBool() ? 1 : 0) : v.asInt(); }
double numOf(const Json& v) { return v.type() == Type::Double ? v.asDouble() : static_cast<double>(intOf(v)); }

bool truthy(const Json& v) {
    switch (v.type()) {
        case Type::Null: return false;
        case Type::Bool: return v.asBool();
        case Type::Int: return v.asInt() != 0;
        case Type::Double: return v.asDouble() != 0.0;
        case Type::String: return !v.asString().empty();
        case Type::Array: return !v.asArray().empty();
        case Type::Object: return !v.asObject().empty();
    }
    return false;
}

bool pyEq(const Json& a, const Json& b) {
    if (isNum(a) && isNum(b)) {
        if (isIntLike(a) && isIntLike(b)) return intOf(a) == intOf(b);
        return numOf(a) == numOf(b);
    }
    if (a.type() != b.type()) return false;
    switch (a.type()) {
        case Type::Null: return true;
        case Type::String: return a.asString() == b.asString();
        case Type::Array: {
            const auto &x = a.asArray(), &y = b.asArray();
            if (x.size() != y.size()) return false;
            for (std::size_t i = 0; i < x.size(); ++i)
                if (!pyEq(x[i], y[i])) return false;
            return true;
        }
        case Type::Object: {
            const auto &x = a.asObject(), &y = b.asObject();
            if (x.size() != y.size()) return false;
            for (const auto& [k, v] : x) {
                const auto it = y.find(k);
                if (it == y.end() || !pyEq(v, it->second)) return false;
            }
            return true;
        }
        default: return false;
    }
}
bool pyEq(const Json& a, const char* s) { return a.isString() && a.asString() == s; }

bool isTrue(const Json* v) { return v != nullptr && v->type() == Type::Bool && v->asBool(); }

// a < b for numbers (Python's exact int-int comparison; floats as double).
bool numLess(const Json& a, const Json& b) {
    if (!isNum(a) || !isNum(b))
        raiseType(std::string("'<' not supported between instances of '") + typeName(a) + "' and '" + typeName(b) + "'");
    if (isIntLike(a) && isIntLike(b)) return intOf(a) < intOf(b);
    return numOf(a) < numOf(b);
}

Json numAdd(const Json& a, const Json& b, const char* op = "+") {
    if (!isNum(a) || !isNum(b))
        raiseType(std::string("unsupported operand type(s) for ") + op + ": '" + typeName(a) + "' and '" + typeName(b) + "'");
    if (isIntLike(a) && isIntLike(b)) return Json(intOf(a) + intOf(b));
    return Json(numOf(a) + numOf(b));
}
Json numSub(const Json& a, const Json& b) {
    if (!isNum(a) || !isNum(b))
        raiseType(std::string("unsupported operand type(s) for -: '") + typeName(a) + "' and '" + typeName(b) + "'");
    if (isIntLike(a) && isIntLike(b)) return Json(intOf(a) - intOf(b));
    return Json(numOf(a) - numOf(b));
}
Json numAbs(const Json& a) {
    if (!isNum(a)) raiseType(std::string("bad operand type for abs(): '") + typeName(a) + "'");
    if (isIntLike(a)) return Json(intOf(a) < 0 ? -intOf(a) : intOf(a));
    return Json(std::fabs(a.asDouble()));
}

const JsonObject& dictOf(const Json& v) {
    if (!v.isObject()) raiseType(std::string("'") + typeName(v) + "' object is not a dict");
    return v.asObject();
}
// d.get(key): nullptr when missing.
const Json* get(const Json& d, const std::string& key) {
    const auto& o = dictOf(d);
    const auto it = o.find(key);
    return it == o.end() ? nullptr : &it->second;
}
// d[key]: KeyError when missing.
const Json& at(const Json& d, const Json& key) {
    const auto& o = dictOf(d);
    if (key.isString()) {
        const auto it = o.find(key.asString());
        if (it != o.end()) return it->second;
    }
    throw PyError{"key", "missing key", key};
}
const Json& at(const Json& d, const char* key) { return at(d, Json(key)); }
bool has(const Json& d, const char* key) { return get(d, key) != nullptr; }

// d.values() in iteration order (sorted keys).
std::vector<const Json*> values(const Json& d) {
    std::vector<const Json*> out;
    for (const auto& [k, v] : dictOf(d)) out.push_back(&v);
    return out;
}

bool contains(const std::vector<Json>& seen, const Json& v) {
    return std::any_of(seen.begin(), seen.end(), [&](const Json& s) { return pyEq(s, v); });
}

// The elements iter(v) yields: list items, string characters, dict keys (sorted).
std::vector<Json> iterate(const Json& v) {
    std::vector<Json> out;
    if (v.isArray()) {
        out = v.asArray();
    } else if (v.isString()) {
        const std::string& s = v.asString();
        for (std::size_t i = 0; i < s.size();) {
            std::size_t n = 1;
            const auto c = static_cast<unsigned char>(s[i]);
            if (c >= 0xF0) n = 4;
            else if (c >= 0xE0) n = 3;
            else if (c >= 0xC0) n = 2;
            out.emplace_back(s.substr(i, n));
            i += n;
        }
    } else if (v.isObject()) {
        for (const auto& [k, x] : v.asObject()) out.emplace_back(k);
    } else {
        raiseType(std::string("'") + typeName(v) + "' object is not iterable");
    }
    return out;
}
std::vector<Json> distinctOf(const std::vector<Json>& items) {
    std::vector<Json> out;
    for (const auto& x : items)
        if (!contains(out, x)) out.push_back(x);
    return out;
}

std::string concat(const Json& a, const std::string& middle, const Json& b) {
    if (!a.isString()) raiseType(std::string("unsupported operand type(s) for +: '") + typeName(a) + "' and 'str'");
    if (!b.isString()) raiseType(std::string("can only concatenate str (not \"") + typeName(b) + "\") to str");
    return a.asString() + middle + b.asString();
}

// str(v) as far as an ID pattern can match it: floats, lists and dicts always contain a character outside the pattern.
std::string pyStr(const Json& v) {
    switch (v.type()) {
        case Type::Null: return "None";
        case Type::Bool: return v.asBool() ? "True" : "False";
        case Type::Int: return std::to_string(v.asInt());
        case Type::String: return v.asString();
        default: return ".";
    }
}
bool idMatch(const std::string& s) {  // [a-zA-Z0-9_-]{1,48}
    if (s.empty() || s.size() > 48) return false;
    return std::all_of(s.begin(), s.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
    });
}

// --- ordered answer text ----------------------------------------------------------------------------------------

std::string lit(const Json& v) { return dumps(v, Form::CompactAscii); }
std::string obj(const std::vector<std::pair<std::string, std::string>>& fields) {
    std::string out = "{";
    for (const auto& [k, v] : fields) {
        if (out.size() > 1) out += ",";
        out += lit(Json(k)) + ":" + v;
    }
    return out + "}";
}
std::string arr(const std::vector<std::string>& items) {
    std::string out = "[";
    for (const auto& v : items) {
        if (out.size() > 1) out += ",";
        out += v;
    }
    return out + "]";
}
std::string strings(const std::vector<std::string>& items) {
    std::vector<std::string> quoted;
    for (const auto& s : items) quoted.push_back(lit(Json(s)));
    return arr(quoted);
}
std::string boolText(bool b) { return b ? "true" : "false"; }

const Json& field(const JsonObject& r, const char* name) {
    static const Json none;
    const auto it = r.find(name);
    return it == r.end() ? none : it->second;
}

// --- the helpers --------------------------------------------------------------------------------------------------

const std::set<std::string> kWhen = {"dual", "strict", "tie", "loss", "scored", "refused", "no_gain", "contact",
                                     "coverage_loss"};

std::set<std::string> observed(const Json& row) {
    if (!pyEq(at(row, "state"), "completed")) return {};
    if (!has(row, "scores")) return {"refused"};
    std::set<std::string> flags{"scored"};
    if (truthy(at(row, "dual"))) flags.insert("dual");
    if (truthy(at(row, "strict"))) flags.insert("strict");
    const auto delta = values(at(row, "delta"));
    if (delta.empty()) raiseValue("max() iterable argument is empty");
    Json high = numAbs(*delta[0]);
    for (std::size_t i = 1; i < delta.size(); ++i) {
        Json a = numAbs(*delta[i]);
        if (numLess(high, a)) high = a;
    }
    if (!numLess(Json(1e-9), high)) flags.insert("tie");
    const Json* low = delta[0];
    for (const Json* v : delta)
        if (numLess(*v, *low)) low = v;
    if (numLess(*low, Json(-1e-9))) flags.insert("loss");
    if (const Json* c = get(row, "contacts"); c && truthy(*c)) flags.insert("contact");
    for (const Json* v : values(at(row, "coverage")))
        if (truthy(at(*v, "lost"))) {
            flags.insert("coverage_loss");
            break;
        }
    const Json& status = at(row, "status");
    if (pyEq(status, "both scores must improve") || pyEq(status, "identical MIDI")) flags.insert("no_gain");
    else if (!truthy(at(row, "eligible"))) flags.insert("refused");
    return flags;
}

std::string routes(const JsonObject& r) {
    const Json& choices = field(r, "choices");
    require(choices.isArray() && !choices.asArray().empty() && choices.asArray().size() <= 256,
            "provide 1..256 request IDs");
    const auto& list = choices.asArray();
    std::vector<std::pair<std::string, const Json*>> ids;
    const auto find = [&](const std::string& id) -> const Json* {
        for (const auto& [k, c] : ids)
            if (k == id) return c;
        return nullptr;
    };
    for (const Json& c : list) {
        const Json* id = c.isObject() ? get(c, "id") : nullptr;
        require(c.isObject() && id && id->isString() && idMatch(id->asString()) && !find(id->asString()),
                "invalid or duplicate request ID");
        ids.emplace_back(id->asString(), &c);
    }
    const auto roundOf = [](const Json& c) {
        const Json* v = get(c, "round");
        return v ? *v : Json(1);
    };
    for (const Json& c : list) {
        const Json round = roundOf(c);
        const Json* control = get(c, "control");
        require(round.isInt() && round.asInt() >= 1 && round.asInt() <= 3 && (!control || control->isBool()),
                "round must be 1..3 and control must be boolean");
        const Json* when = get(c, "when");
        require(!when || when->isObject(), "when maps earlier IDs to observations");
        if (!when) continue;
        for (const auto& [key, signal] : when->asObject()) {
            const Json* prior = find(key);
            require(prior && numLess(roundOf(*prior), round) && signal.isString() && kWhen.count(signal.asString()),
                    "branches must refer to earlier rounds and known predicates");
        }
    }
    std::vector<std::size_t> order(list.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        const std::int64_t ra = roundOf(list[a]).asInt(), rb = roundOf(list[b]).asInt();
        if (ra != rb) return ra < rb;
        return at(list[a], "id").asString() < at(list[b], "id").asString();
    });
    std::vector<std::string> out;
    for (const auto i : order) out.push_back(std::to_string(i));
    return arr(out);
}

const Json& aliased(const Json& rows, const Json& id) {
    const Json* alias = get(at(rows, id), "alias");
    return at(rows, alias ? *alias : id);
}

std::string conditions(const JsonObject& r) {
    const Json& rows = field(r, "rows");
    std::vector<std::string> why, unresolved;
    for (const Json& pair : field(r, "when").asArray()) {
        const Json& dependency = pair.asArray().at(0);  // throws on a malformed pair: a type reply
        const Json& predicate = pair.asArray().at(1);
        const Json& prior = aliased(rows, dependency);
        const Json& state = at(prior, "state");
        if (pyEq(state, "pending") || pyEq(state, "failed") || pyEq(state, "invalid")) {
            unresolved.push_back(concat(dependency, " is ", state));
        } else {
            const auto flags = observed(prior);
            if (!predicate.isString() || !flags.count(predicate.asString()))
                why.push_back(concat(dependency, " did not satisfy ", predicate));
        }
    }
    return arr({strings(why), strings(unresolved)});
}

std::string choose(const JsonObject& r) {
    const Json& top = field(r, "top");
    struct Entry {
        const Json* row;
        Json first, second;
    };
    std::vector<Entry> pool;
    for (const Json& row : field(r, "rows").asArray()) {
        const Json* eligible = get(row, "eligible");
        if (eligible && truthy(*eligible) && !truthy(at(row, "control"))) pool.push_back({&row, Json(), Json()});
    }
    for (auto& e : pool) {  // the sort keys, computed in list order as Python's sort does
        const auto delta = values(at(*e.row, "delta"));
        if (delta.empty()) raiseValue("min() iterable argument is empty");
        const Json* low = delta[0];
        Json sum(0);
        for (const Json* v : delta) {
            if (numLess(*v, *low)) low = v;
            sum = numAdd(sum, *v);
        }
        e.first = numSub(Json(0), *low);
        e.second = numSub(Json(0), sum);
        at(*e.row, "id");
    }
    std::stable_sort(pool.begin(), pool.end(), [](const Entry& a, const Entry& b) {
        if (numLess(a.first, b.first)) return true;
        if (numLess(b.first, a.first)) return false;
        if (numLess(a.second, b.second)) return true;
        if (numLess(b.second, a.second)) return false;
        const Json &x = at(*a.row, "id"), &y = at(*b.row, "id");
        if (x.isString() && y.isString()) return x.asString() < y.asString();
        return numLess(x, y);
    });
    std::vector<const Json*> distinct;
    std::vector<Json> seen;
    for (const auto& e : pool) {
        const Json& midi = at(at(*e.row, "scores"), "midi_sha256");
        if (!contains(seen, midi)) {
            distinct.push_back(e.row);
            seen.push_back(midi);
        }
    }
    std::vector<const Json*> candidates;
    for (const Json* row : distinct) {
        const Json* useful = get(*row, "useful");
        if (truthy(at(*row, "strict")) && (!useful || truthy(*useful))) candidates.push_back(row);
    }
    std::vector<std::string> chosen;
    std::vector<Json> effects;
    while (!candidates.empty() && numLess(Json(static_cast<std::int64_t>(chosen.size())), top)) {
        std::size_t pick = 0;
        if (chosen.size() >= 2) {
            std::int64_t best = -1;
            for (std::size_t i = 0; i < candidates.size(); ++i) {
                std::int64_t fresh = 0;
                for (const Json& x : distinctOf(iterate(at(*candidates[i], "effects"))))
                    if (!contains(effects, x)) ++fresh;
                if (fresh > best) {
                    best = fresh;
                    pick = i;
                }
            }
        }
        const Json* row = candidates[pick];
        for (const Json& x : iterate(at(*row, "effects")))
            if (!contains(effects, x)) effects.push_back(x);
        candidates.erase(candidates.begin() + static_cast<std::ptrdiff_t>(pick));
        chosen.push_back(lit(at(*row, "id")));
    }
    std::vector<std::string> ranking;
    for (const Json* row : distinct) ranking.push_back(lit(at(*row, "id")));
    return arr({arr(ranking), arr(chosen)});
}

std::string account(const JsonObject& r) {
    const auto& rows = field(r, "rows").asArray();
    std::vector<const Json*> unique, scored;
    for (const Json& row : rows) {
        const Json* alias = get(row, "alias");
        if (!(alias && truthy(*alias)) && !pyEq(at(row, "state"), "invalid")) unique.push_back(&row);
    }
    for (const Json* row : unique)
        if (has(*row, "scores")) scored.push_back(row);
    const auto count = [&](const char* state) {
        std::int64_t n = 0;
        for (const Json& row : rows)
            if (pyEq(at(row, "state"), state)) ++n;
        return n;
    };
    for (const Json& row : rows) at(row, "state");
    std::vector<std::pair<std::string, std::string>> out;
    std::int64_t progress = 0;
    for (const char* kind : {"completed", "failed", "skipped", "pending"}) {
        progress += count(kind);
        out.emplace_back(kind, std::to_string(count(kind)));
    }
    const auto put = [&](const char* name, std::int64_t n) { out.emplace_back(name, std::to_string(n)); };
    const auto distinct = [&](auto value) {
        std::vector<Json> seen;
        for (const Json* row : scored) {
            Json v = value(*row);
            if (!contains(seen, v)) seen.push_back(std::move(v));
        }
        return static_cast<std::int64_t>(seen.size());
    };
    put("requested", static_cast<std::int64_t>(rows.size()));
    put("aliases", count("alias"));
    put("preflight_refused", count("invalid"));
    put("unique", static_cast<std::int64_t>(unique.size()));
    std::int64_t hits = 0;
    for (const Json* row : unique)
        if (const Json* c = get(*row, "cached"); c && truthy(*c)) ++hits;
    put("cache_hits", hits);
    put("scored", static_cast<std::int64_t>(scored.size()));
    put("distinct_scores", distinct([](const Json& row) {
        const Json& s = at(row, "scores");
        return Json(JsonArray{at(s, "chart"), at(s, "midi")});
    }));
    put("distinct_charts", distinct([](const Json& row) { return at(row, "source_sha256"); }));
    put("distinct_midi", distinct([](const Json& row) { return at(at(row, "scores"), "midi_sha256"); }));
    put("distinct_metrics", distinct([](const Json& row) { return at(row, "metrics"); }));
    put("distinct_effects", distinct([](const Json& row) { return Json(iterate(at(row, "effects"))); }));
    std::int64_t refused = 0, noGain = 0;
    for (const Json* row : unique) refused += observed(*row).count("refused");
    for (const Json* row : unique) noGain += observed(*row).count("no_gain");
    put("refused", refused);
    put("no_gain", noGain);
    Json controls(0);
    for (const Json* row : unique) controls = numAdd(controls, at(*row, "control"));
    out.emplace_back("controls", lit(controls));
    for (const char* key : {"dual", "comparable", "eligible", "strict"}) {
        std::int64_t n = 0;
        for (const Json* row : scored)
            if (const Json* v = get(*row, key); v && truthy(*v)) ++n;
        put(key, n);
    }
    require(progress == static_cast<std::int64_t>(unique.size()), "inconsistent progress");
    return obj(out);
}

std::string checkGroups(const JsonObject& r) {
    const Json& groups = field(r, "groups");
    const auto& ids = field(r, "ids").asArray();
    const auto known = [&](const Json& v) { return contains(ids, v); };
    require(groups.isArray() && groups.asArray().size() <= 64, "groups must be a list of at most 64");
    std::vector<Json> seen;
    for (const Json& g : groups.asArray()) {
        bool ok = g.isObject();
        if (ok)
            for (const auto& [k, v] : g.asObject())
                if (k != "id" && k != "primary" && k != "members" && k != "required") ok = false;
        if (ok) {
            const Json* id = get(g, "id");
            ok = idMatch(pyStr(id ? *id : Json())) && !contains(seen, at(g, "id"));
        }
        require(ok, "each group needs a unique id, a primary and members");
        seen.push_back(at(g, "id"));
        const Json* members = get(g, "members");
        const Json* required = get(g, "required");
        const Json* primary = get(g, "primary");
        bool fine = known(primary ? *primary : Json()) && (!members || members->isArray()) &&
                    (!required || required->isArray());
        const JsonArray none;
        const JsonArray& m = members && members->isArray() ? members->asArray() : none;
        const JsonArray& q = required && required->isArray() ? required->asArray() : none;
        if (fine) fine = std::all_of(m.begin(), m.end(), known);
        if (fine) fine = std::all_of(q.begin(), q.end(), [&](const Json& x) { return contains(m, x); });
        if (fine) fine = !contains(m, at(g, "primary"));
        require(fine, "group members must be supplied choices other than the primary");
    }
    return "null";
}

std::string groupResults(const JsonObject& r) {
    const Json& rows = field(r, "rows");
    std::vector<std::string> out;
    const JsonArray none;
    for (const Json& g : field(r, "groups").asArray()) {
        const Json& p = aliased(rows, at(g, "primary"));
        const auto state = [&](const Json& m) -> const Json& { return at(aliased(rows, m), "state"); };
        const Json* req = get(g, "required");
        const Json* mem = get(g, "members");
        const JsonArray& required = req ? req->asArray() : none;
        const JsonArray& members = mem ? mem->asArray() : none;
        std::vector<Json> openRequired, openOptional;
        for (const Json& m : required)
            if (!pyEq(state(m), "completed") && !pyEq(state(m), "skipped")) openRequired.push_back(m);
        for (const Json& m : members)
            if (!contains(required, m) && !pyEq(state(m), "completed")) openOptional.push_back(m);
        std::vector<std::pair<std::string, std::string>> fields;
        fields.emplace_back("id", lit(at(g, "id")));
        fields.emplace_back("primary", lit(at(g, "primary")));
        const Json& pState = at(p, "state");
        fields.emplace_back("state", lit(pState));
        const Json* strict = get(p, "strict");
        fields.emplace_back("strict", boolText(strict && truthy(*strict)));
        const Json* delta = get(p, "delta");
        fields.emplace_back("delta", delta ? lit(*delta) : "null");
        std::vector<std::pair<std::string, std::string>> memberFields;
        for (const Json& m : members) {
            const Json& s = state(m);
            const Json* d = get(aliased(rows, m), "delta");
            const std::string text = obj({{"state", lit(s)}, {"delta", d ? lit(*d) : "null"}});
            const std::string key = m.isString() ? m.asString() : pyStr(m);
            auto it = std::find_if(memberFields.begin(), memberFields.end(), [&](const auto& f) { return f.first == key; });
            if (it == memberFields.end()) memberFields.emplace_back(key, text);
            else it->second = text;
        }
        fields.emplace_back("members", obj(memberFields));
        fields.emplace_back("qualified", boolText(openRequired.empty() && pyEq(pState, "completed")));
        std::vector<std::string> open;
        for (const Json& m : openRequired) open.push_back(lit(m));
        fields.emplace_back("unresolved_required", arr(open));
        const char* attribution = !openRequired.empty() ? "unresolved" : openOptional.empty() ? "complete" : "unknown";
        fields.emplace_back("attribution", lit(Json(attribution)));
        out.push_back(obj(fields));
    }
    return arr(out);
}

std::string record(const JsonObject& r) {
    const Json& row = field(r, "row");
    const Json& base = field(r, "base");
    const Json& floor = field(r, "floor");
    const Json& source = at(row, "source_sha256");
    const Json& midi = at(at(row, "scores"), "midi_sha256");
    const std::string final = obj({{"source_sha256", lit(source)}, {"midi_sha256", lit(midi)}});
    std::vector<const Json*> delta;
    std::string deltaText, checks, parent;
    bool ok = true;
    std::vector<Json> computed;
    if (base.isNull()) {
        const Json& d = at(row, "delta");
        dictOf(d);
        delta = values(d);
        deltaText = lit(d);
        checks = obj({{"terms", "true"}, {"lead", "true"}});
        parent = lit(Json("parent"));
    } else {
        for (const char* s : {"chart", "midi"}) {  // row's score, then the base's, as the dict comprehension reads them
            const Json& mine = at(at(row, "scores"), s);
            const Json& theirs = at(at(base, "scores"), s);
            computed.push_back(numSub(mine, theirs));
        }
        for (const Json& v : computed) delta.push_back(&v);
        deltaText = obj({{"chart", lit(computed[0])}, {"midi", lit(computed[1])}});
        const Json& baseTerms = at(base, "terms");
        const bool terms = pyEq(baseTerms, at(row, "terms"));
        const Json& baseTrack = at(base, "track");
        const bool lead = pyEq(baseTrack, at(row, "lead_track"));
        ok = terms && lead;
        checks = obj({{"terms", boolText(terms)}, {"lead", boolText(lead)}});
        const Json* role = get(base, "role");
        parent = role ? lit(*role) : lit(Json("original"));
    }
    bool strict = numLess(Json(.90), at(at(row, "scores"), "chart"));
    if (strict)
        for (const Json* v : delta)
            if (!numLess(floor, *v)) {
                strict = false;
                break;
            }
    strict = strict && ok && isTrue(get(row, "comparable")) && isTrue(get(at(row, "scores"), "hard_gate"));
    if (base.isNull() && strict) {
        const Json* s = get(row, "strict");
        strict = s && truthy(*s);
    }
    return obj({{"parent", parent}, {"final", final}, {"delta", deltaText}, {"checks", checks}, {"strict", boolText(strict)}});
}

std::string linkRecords(const JsonObject& r) {
    const Json& original = field(r, "vs_original");
    const Json& step = field(r, "vs_step");
    std::vector<std::string> reasons;
    const Json& a = at(original, "final");
    if (!pyEq(a, at(step, "final"))) reasons.push_back("the two records name different final pairs");
    for (const Json* rec : {&step, &original})
        if (!truthy(at(*rec, "strict"))) reasons.push_back(concat(Json("fails against"), " ", at(*rec, "parent")));
    return obj({{"reasons", strings(reasons)}, {"pass", boolText(reasons.empty())}});
}

std::string keyStatus(const JsonObject& r) {
    const Json* k = get(field(r, "scores"), "key_estimate");
    if (k && k->isObject()) {
        const Json* s = get(*k, "status");
        return s ? lit(*s) : lit(Json("unknown"));
    }
    return lit(Json("unknown"));
}

std::string terms(const JsonObject& r, bool points) {
    const Json& scores = field(r, "scores");
    const Json* bounds = get(scores, "bounds");
    const Json* chart = bounds ? get(*bounds, "chart") : nullptr;
    const Json* list = chart ? get(*chart, "bottlenecks") : nullptr;
    std::vector<std::pair<std::string, std::string>> out;
    if (list)
        for (const Json& t : iterate(*list)) {
            const Json& metric = at(t, "metric");
            const Json& value = at(t, points ? "contribution" : "value");
            std::string text;
            if (!points) {
                text = lit(value);
            } else if (isNum(value)) {
                text = isIntLike(value) ? lit(Json(100 * intOf(value))) : lit(Json(100 * numOf(value)));
            } else if (value.isString() || value.isArray()) {  // Python's 100 * sequence repeats it
                std::string chars;
                JsonArray items;
                for (int i = 0; i < 100; ++i) {
                    if (value.isString()) chars += value.asString();
                    else items.insert(items.end(), value.asArray().begin(), value.asArray().end());
                }
                text = value.isString() ? lit(Json(chars)) : lit(Json(items));
            } else {
                raiseType(std::string("unsupported operand type(s) for *: 'int' and '") + typeName(value) + "'");
            }
            const std::string key = metric.isString() ? metric.asString() : pyStr(metric);
            auto it = std::find_if(out.begin(), out.end(), [&](const auto& f) { return f.first == key; });
            if (it == out.end()) out.emplace_back(key, text);
            else it->second = text;
        }
    return obj(out);
}

std::string bundleFields(const JsonObject& r) {
    std::set<std::string> found;
    const auto starts = [](const std::string& s, const char* p) { return s.rfind(p, 0) == 0; };
    for (const Json& e : iterate(field(r, "bundle")))
        for (const Json& key : iterate(e)) {
            if (!key.isString()) continue;
            const std::string& k = key.asString();
            if (k == "pitch" || k == "octaves") found.insert("pitch");
            else if (starts(k, "start")) found.insert("start");
            else if (starts(k, "release") || k == "duration") found.insert("release");
            else if (starts(k, "velocity") || k == "accent_from") found.insert("velocity");
        }
    return strings(std::vector<std::string>(found.begin(), found.end()));
}

std::string observedOp(const JsonObject& r) {
    const auto flags = observed(field(r, "row"));
    return strings(std::vector<std::string>(flags.begin(), flags.end()));
}

}  // namespace

Json rowsAnswer(const std::string& op, const JsonObject& request) {
    try {
        std::string text;
        if (op == "routes") text = routes(request);
        else if (op == "observed") text = observedOp(request);
        else if (op == "conditions") text = conditions(request);
        else if (op == "choose") text = choose(request);
        else if (op == "account") text = account(request);
        else if (op == "check_groups") text = checkGroups(request);
        else if (op == "group_results") text = groupResults(request);
        else if (op == "record") text = record(request);
        else if (op == "link_records") text = linkRecords(request);
        else if (op == "key_status") text = keyStatus(request);
        else if (op == "term_values") text = terms(request, false);
        else if (op == "term_points") text = terms(request, true);
        else if (op == "bundle_fields") text = bundleFields(request);
        else return Json(JsonObject{{"error", "unknown op rows." + op}, {"kind", "value"}});
        return Json(JsonObject{{"text", std::move(text)}});
    } catch (const PyError& e) {
        JsonObject reply{{"error", e.message}, {"kind", e.kind}};
        if (e.kind == "key") reply.emplace("key", e.key);
        return Json(std::move(reply));
    } catch (const CanonError& e) {
        return Json(JsonObject{{"error", e.what()}, {"kind", "value"}});
    } catch (const std::exception& e) {  // a malformed request (asArray on a non-array and the like)
        return Json(JsonObject{{"error", std::string("invalid rows request: ") + e.what()}, {"kind", "type"}});
    }
}

}  // namespace mgevidence
