// The pure helpers of the review modules (MG-3699, slice 4 of the experiment-script thinning). Each op keeps the
// Python helper's answer byte for byte (review_modules_equiv_test.py checks the recorded answers), with the rules of
// experiment_rows.cpp (py_values.h):
//   - values follow Python's rules: 1 == 1.0 == True, truth of empty values, int op int stays int, floor division and
//     modulo round toward minus infinity, min and max keep the first of equal values;
//   - checks and subscripts run in the old evaluation order, so the first error is the one the old code raised;
//   - the answer is JSON text in the old insertion order. Objects the old helper copied from its inputs (compare's
//     scores, lead_selection's policy) are put back by the Python wrapper, which also restores the caller's order of
//     compare's metric maps.
// Not reproduced (no producer creates them): unhashable or incomparable values, integers beyond 2^53 compared with
// floats, non-ASCII digits in an overlap message, IndexError paths, float metre fields in the grid diagnostics.
#include "review_modules.h"

#include "py_values.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence {

namespace {

using namespace mgevidence::pysem;

// --- more Python arithmetic -----------------------------------------------------------------------------------------

Json numNeg(const Json& a) {
    if (!isNum(a)) raiseType(std::string("bad operand type for unary -: '") + typeName(a) + "'");
    if (isIntLike(a)) return Json(-intOf(a));
    return Json(-a.asDouble());
}
bool numLe(const Json& a, const Json& b) { return !numLess(b, a); }  // a <= b
bool numGt(const Json& a, const Json& b) { return numLess(b, a); }   // a > b
// max(0, v) and min(a, b): the first argument unless the second is strictly beyond it.
Json max0(const Json& v) { return numGt(v, Json(0)) ? v : Json(0); }
Json minOf(const Json& a, const Json& b) { return numLess(b, a) ? b : a; }

void numbersOnly(const Json& a, const Json& b, const char* op) {
    if (!isNum(a) || !isNum(b))
        raiseType(std::string("unsupported operand type(s) for ") + op + ": '" + typeName(a) + "' and '" + typeName(b) +
                  "'");
}
// Python's a // b and a % b.
Json floorDiv(const Json& a, const Json& b) {
    numbersOnly(a, b, "//");
    if (isIntLike(a) && isIntLike(b)) {
        const std::int64_t x = intOf(a), y = intOf(b);
        if (y == 0) raiseZero();
        std::int64_t q = x / y;
        if ((x % y != 0) && ((x < 0) != (y < 0))) --q;
        return Json(q);
    }
    const double x = numOf(a), y = numOf(b);
    if (y == 0.0) throw PyError{"zero", "float floor division by zero", Json()};
    double mod = std::fmod(x, y);
    double div = (x - mod) / y;
    if (mod != 0.0 && ((y < 0) != (mod < 0))) div -= 1.0;
    if (div == 0.0) return Json(std::copysign(0.0, x / y));
    double floored = std::floor(div);
    if (div - floored > 0.5) floored += 1.0;
    return Json(floored);
}
Json floorMod(const Json& a, const Json& b) {
    numbersOnly(a, b, "%");
    if (isIntLike(a) && isIntLike(b)) {
        const std::int64_t x = intOf(a), y = intOf(b);
        if (y == 0) raiseZero();
        std::int64_t r = x % y;
        if (r != 0 && ((r < 0) != (y < 0))) r += y;
        return Json(r);
    }
    const double x = numOf(a), y = numOf(b);
    if (y == 0.0) throw PyError{"zero", "float modulo", Json()};
    double mod = std::fmod(x, y);
    if (mod != 0.0) {
        if ((y < 0) != (mod < 0)) mod += y;
    } else {
        mod = std::copysign(0.0, y);
    }
    return Json(mod);
}
Json mul(const Json& a, const Json& b) {
    numbersOnly(a, b, "*");
    if (isIntLike(a) && isIntLike(b)) return Json(intOf(a) * intOf(b));
    return Json(numOf(a) * numOf(b));
}

// min(items, key=...) and max(items, key=...): the first of equal keys.
template <typename Key>
std::size_t minBy(const std::vector<Json>& items, Key key) {
    std::size_t best = 0;
    Json bestKey = key(items[0]);
    for (std::size_t i = 1; i < items.size(); ++i) {
        Json k = key(items[i]);
        if (numLess(k, bestKey)) best = i, bestKey = std::move(k);
    }
    return best;
}
template <typename Key>
std::size_t maxBy(const std::vector<Json>& items, Key key) {
    std::size_t best = 0;
    Json bestKey = key(items[0]);
    for (std::size_t i = 1; i < items.size(); ++i) {
        Json k = key(items[i]);
        if (numGt(k, bestKey)) best = i, bestKey = std::move(k);
    }
    return best;
}

// Python's tuple order for (a0, a1) keys of numbers.
bool pairLess(const std::pair<Json, Json>& a, const std::pair<Json, Json>& b) {
    if (!pyEq(a.first, b.first)) return numLess(a.first, b.first);
    if (!pyEq(a.second, b.second)) return numLess(a.second, b.second);
    return false;
}

// sorted() of distinct values (strings or numbers).
void sortValues(std::vector<Json>& v) {
    std::stable_sort(v.begin(), v.end(), [](const Json& a, const Json& b) {
        if (a.isString() && b.isString()) return a.asString() < b.asString();
        return numLess(a, b);
    });
}
std::string values(const std::vector<Json>& v) {
    std::vector<std::string> out;
    for (const auto& x : v) out.push_back(lit(x));
    return arr(out);
}
const JsonArray& listOf(const Json& v) {
    if (!v.isArray()) raiseType(std::string("'") + typeName(v) + "' object is not a list");
    return v.asArray();
}
std::int64_t intArg(const Json& v) {
    if (!isIntLike(v)) raiseType(std::string("'") + typeName(v) + "' object cannot be interpreted as an integer");
    return intOf(v);
}

// --- chart_review: mutation costs ---------------------------------------------------------------------------------

const char* const kFields[] = {"pitch", "start", "release", "velocity"};

struct Cost {
    std::int64_t changed = 0, added = 0, removed = 0, ambiguous = 0;
    std::int64_t fields[4] = {0, 0, 0, 0};
    std::string addedText;  // set when added is not this integer (scope_cost's max(0, ...) of float counts)
    std::string text() const {
        std::vector<std::pair<std::string, std::string>> f;
        for (int i = 0; i < 4; ++i) f.emplace_back(kFields[i], std::to_string(fields[i]));
        return obj({{"changed", std::to_string(changed)}, {"added", addedText.empty() ? std::to_string(added) : addedText},
                    {"removed", std::to_string(removed)}, {"ambiguous_matches", std::to_string(ambiguous)},
                    {"fields", obj(f)}});
    }
};

// field_changes(old, new), added into the cost in pitch, start, release, velocity order.
void fieldChanges(const Json& o, const Json& n, Cost& out) {
    const bool pitch = !pyEq(at(o, "pitch"), at(n, "pitch"));
    const bool start = !pyEq(at(o, "start"), at(n, "start"));
    const Json& oStart = at(o, "start");
    const Json oEnd = numAdd(oStart, at(o, "duration"));
    const Json& nStart = at(n, "start");
    const bool release = !pyEq(oEnd, numAdd(nStart, at(n, "duration")));
    const bool velocity = !pyEq(at(o, "velocity"), at(n, "velocity"));
    out.fields[0] += pitch;
    out.fields[1] += start;
    out.fields[2] += release;
    out.fields[3] += velocity;
}

std::vector<Json> byOnset(const Json& notes) {
    std::vector<Json> items = iterate(notes);
    std::vector<std::pair<Json, Json>> keys;
    for (const auto& n : items) {
        Json s = at(n, "start");
        keys.emplace_back(std::move(s), at(n, "pitch"));
    }
    std::vector<std::size_t> order(items.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return pairLess(keys[a], keys[b]); });
    std::vector<Json> out;
    for (auto i : order) out.push_back(items[i]);
    return out;
}

Cost matchCost(const Json& removed, const Json& added, const Json& tolerance) {
    Cost out;
    const std::vector<Json> fresh = byOnset(added);
    std::vector<bool> used(fresh.size(), false);
    for (const Json& o : byOnset(removed)) {
        std::vector<std::size_t> near;
        for (std::size_t j = 0; j < fresh.size(); ++j)
            if (!used[j] && numLe(numAbs(numSub(at(fresh[j], "start"), at(o, "start"))), tolerance)) near.push_back(j);
        if (near.empty()) {
            ++out.removed;
            continue;
        }
        std::vector<std::size_t> same;
        for (auto j : near)
            if (pyEq(at(fresh[j], "pitch"), at(o, "pitch"))) same.push_back(j);
        const auto& pool = same.empty() ? near : same;
        const std::size_t pick = pool[0];
        if (pool.size() > 1) ++out.ambiguous;
        used[pick] = true;
        ++out.changed;
        fieldChanges(o, fresh[pick], out);
    }
    out.added = static_cast<std::int64_t>(std::count(used.begin(), used.end(), false));
    return out;
}

const Json& orEmptyList(const Json* v) {
    static const Json empty{JsonArray{}};
    return v != nullptr ? *v : empty;
}

std::string matchCostOp(const JsonObject& r) {
    return matchCost(field(r, "removed"), field(r, "added"), field(r, "tolerance")).text();
}

std::string scopeCost(const JsonObject& r) {
    const Json& change = field(r, "change");
    const Json& events = orEmptyList(get(change, "events"));
    bool indexed = truthy(events);
    if (indexed) {
        for (const Json& e : iterate(events)) {
            const Json* index = get(e, "index");
            if (index == nullptr || index->isNull() || !has(e, "before") || !has(e, "after")) {
                indexed = false;
                break;
            }
        }
    }
    if (!indexed) return matchCost(orEmptyList(get(change, "removed")), orEmptyList(get(change, "added")), Json(2)).text();
    Cost out;
    const std::vector<Json> items = iterate(events);
    out.changed = static_cast<std::int64_t>(items.size());
    for (const Json& e : items) fieldChanges(at(e, "before"), at(e, "after"), out);
    out.removed = static_cast<std::int64_t>(iterate(orEmptyList(get(change, "omissions"))).size());
    const Json& after = at(change, "after_count");
    const Json grown = numAdd(numSub(after, at(change, "before_count")), Json(out.removed));
    const Json added = max0(grown);
    if (isIntLike(added)) out.added = intOf(added);
    else out.addedText = lit(added);
    return out.text();
}

std::string expandedCost(const JsonObject& r) {
    const Json& changes = field(r, "changes");
    const char* const counts[] = {"changed", "added", "removed", "ambiguous_matches"};
    Json totals[4] = {Json(0), Json(0), Json(0), Json(0)};
    Json fields[4] = {Json(0), Json(0), Json(0), Json(0)};
    const std::vector<Json> items = iterate(changes);
    for (const Json& c : items) {
        for (int k = 0; k < 4; ++k) totals[k] = numAdd(totals[k], at(at(c, "cost"), counts[k]));
        for (int f = 0; f < 4; ++f) fields[f] = numAdd(fields[f], at(at(at(c, "cost"), "fields"), kFields[f]));
    }
    const Json total = numAdd(numAdd(totals[0], totals[1]), totals[2]);
    std::vector<Json> lanes;
    for (const Json& c : items) {
        const Json& cost = at(c, "cost");
        const Json& changed = at(cost, "changed");
        const Json two = numAdd(changed, at(cost, "added"));
        const Json moved = numAdd(two, at(cost, "removed"));
        if (!truthy(moved)) continue;
        const Json& lane = at(c, "lane");
        if (!contains(lanes, lane)) lanes.push_back(lane);
    }
    sortValues(lanes);
    std::vector<std::pair<std::string, std::string>> f;
    for (int i = 0; i < 4; ++i) f.emplace_back(kFields[i], lit(fields[i]));
    return obj({{"changed", lit(totals[0])}, {"added", lit(totals[1])}, {"removed", lit(totals[2])},
                {"ambiguous_matches", lit(totals[3])}, {"fields", obj(f)}, {"total", lit(total)},
                {"lanes_touched", values(lanes)}});
}

// --- chart_review: scores and checks ------------------------------------------------------------------------------

std::vector<std::string> keyNames(const Json& d) {
    std::vector<std::string> out;
    for (const auto& [k, v] : dictOf(d)) out.push_back(k);
    return out;
}

std::string compare(const JsonObject& r) {
    const Json &baseline = field(r, "baseline"), &reference = field(r, "reference"), &scores = field(r, "scores"),
               &metrics = field(r, "metrics");
    const Json chart = numSub(at(scores, "chart"), at(baseline, "chart"));
    const Json midi = numSub(at(scores, "midi"), at(baseline, "midi"));
    std::vector<std::pair<std::string, std::string>> changes;
    for (const auto& [k, side] : dictOf(metrics)) {
        std::vector<std::pair<std::string, std::string>> one;
        for (const auto& [name, val] : dictOf(side)) {
            const Json& ref = at(reference, k);
            const Json* old = get(ref, name);
            if (old == nullptr || pyEq(val, *old)) continue;
            one.emplace_back(name, lit(numSub(val, *old)));
        }
        changes.emplace_back(k, obj(one));
    }
    bool comparable = true;
    for (const char* k : {"chart_coverage", "midi_coverage", "excluded", "basis"})
        if (!pyEq(at(scores, k), at(baseline, k))) {
            comparable = false;
            break;
        }
    if (comparable)
        for (const auto& [k, side] : dictOf(metrics))
            if (keyNames(side) != keyNames(at(reference, k))) {
                comparable = false;
                break;
            }
    const char* status;
    if (!truthy(at(scores, "hard_gate"))) status = "MIDI hard gate failed";
    else if (pyEq(at(scores, "midi_sha256"), at(baseline, "midi_sha256"))) status = "identical MIDI";
    else if (numGt(at(scores, "warnings"), at(baseline, "warnings"))) status = "additional chart warnings";
    else if (!comparable) status = "measurement coverage changed";
    else if (numLe(minOf(chart, midi), Json(1e-9))) status = "both scores must improve";
    else status = "eligible";
    std::vector<std::pair<std::string, std::string>> coverage;
    for (const std::string side : {"chart", "midi"}) {
        const auto refNames = keyNames(at(reference, side)), nowNames = keyNames(at(metrics, side));
        std::vector<std::string> lost, gained;
        for (const auto& n : refNames)
            if (std::find(nowNames.begin(), nowNames.end(), n) == nowNames.end()) lost.push_back(n);
        for (const auto& n : nowNames)
            if (std::find(refNames.begin(), refNames.end(), n) == refNames.end()) gained.push_back(n);
        coverage.emplace_back(side, obj({{"lost", strings(lost)}, {"gained", strings(gained)},
                                         {"before", lit(at(baseline, side + "_coverage"))},
                                         {"after", lit(at(scores, side + "_coverage"))}}));
    }
    return obj({{"delta", obj({{"chart", lit(chart)}, {"midi", lit(midi)}})}, {"metric_delta", obj(changes)},
                {"status", lit(Json(status))}, {"comparable", boolText(comparable)}, {"coverage_changes", obj(coverage)}});
}

std::string checkPatch(const JsonObject& r) {
    const Json &added = field(r, "added"), &profile = field(r, "profile");
    const std::vector<Json> notes = iterate(added);
    std::vector<Json> keys;
    for (const Json& n : notes) {
        const Json& p = at(n, "pitch");
        if (!contains(keys, p)) keys.push_back(p);
    }
    std::vector<Json> blocked;
    if (truthy(profile)) {
        const Json* listed = get(profile, "blocked_keys");
        if (listed != nullptr) {
            const std::vector<Json> stop = iterate(*listed);
            for (const Json& k : keys)
                if (contains(stop, k)) blocked.push_back(k);
        }
        const Json* allowed = get(profile, "allowed_keys");
        if (allowed != nullptr) {
            const std::vector<Json> ok = iterate(*allowed);
            for (const Json& k : keys)
                if (!contains(ok, k) && !contains(blocked, k)) blocked.push_back(k);
        }
    }
    std::vector<std::string> quiet;
    std::vector<std::pair<Json, Json>> unknown;
    const Json* bandList = profile.isObject() ? get(profile, "velocity_bands") : nullptr;
    const std::vector<Json> bands = bandList != nullptr ? iterate(*bandList) : std::vector<Json>{};
    std::vector<std::pair<Json, Json>> pairs;
    for (const Json& n : notes) {
        if (!has(n, "velocity")) continue;
        std::pair<Json, Json> pv{at(n, "pitch"), at(n, "velocity")};
        bool seen = false;
        for (const auto& q : pairs) seen = seen || (pyEq(q.first, pv.first) && pyEq(q.second, pv.second));
        if (!seen) pairs.push_back(std::move(pv));
    }
    std::stable_sort(pairs.begin(), pairs.end(), pairLess);
    for (const auto& [pitch, velocity] : pairs) {
        const Json* probe = nullptr;
        for (const Json& b : bands) {
            if (!pyEq(at(b, "key"), pitch)) continue;
            if (!numLe(at(b, "low"), velocity)) continue;
            if (!numLe(velocity, at(b, "high"))) continue;
            probe = &b;
            break;
        }
        if (probe == nullptr || !truthy(*probe)) {
            if (!bands.empty()) unknown.emplace_back(pitch, velocity);
        } else if (const Json& db = at(*probe, "db"); numLess(db, at(profile, "floor_db"))) {
            quiet.push_back(obj({{"key", lit(pitch)}, {"velocity", lit(velocity)}, {"db", lit(at(*probe, "db"))}}));
        }
    }
    sortValues(blocked);
    sortValues(keys);
    std::stable_sort(unknown.begin(), unknown.end(), pairLess);
    std::vector<std::string> unmeasured;
    for (const auto& [p, v] : unknown) unmeasured.push_back(arr({lit(p), lit(v)}));
    const bool refused = !blocked.empty() || !quiet.empty();
    const std::string check = obj({{"status", lit(Json(refused ? "blocked" : "unverified"))},
                                   {"blocked_keys", values(blocked)}, {"changed_keys", values(keys)},
                                   {"below_floor", arr(quiet)}, {"unmeasured", arr(unmeasured)}});
    const std::string refusal = !blocked.empty() ? lit(Json("patch key blocked"))
                                : !quiet.empty() ? lit(Json("patch velocity below floor"))
                                                 : "null";
    return obj({{"patch_check", check}, {"refusal", refusal}});
}

const Json& itemAt(const Json& list, const Json& index) {  // list[index - 1], negative indices from the end
    const JsonArray& a = listOf(list);
    std::int64_t i = intArg(index) - 1;
    if (i < 0) i += static_cast<std::int64_t>(a.size());
    if (i < 0 || i >= static_cast<std::int64_t>(a.size())) throw std::runtime_error("list index out of range");
    return a[static_cast<std::size_t>(i)];
}

std::string nearTies(const JsonObject& r) {
    const Json &rows = field(r, "rows"), &ranking = field(r, "ranking"), &tolerance = field(r, "tolerance");
    if (!truthy(ranking)) return "[]";
    const std::vector<Json> order = iterate(ranking);
    const Json& top = at(itemAt(rows, order[0]), "scores");
    std::vector<std::string> ties;
    for (std::size_t i = 1; i < order.size(); ++i) {
        const Json& other = at(itemAt(rows, order[i]), "scores");
        const Json chart = numSub(at(other, "chart"), at(top, "chart"));
        const Json midi = numSub(at(other, "midi"), at(top, "midi"));
        std::vector<std::string> close;
        if (numLe(numAbs(chart), tolerance)) close.push_back("chart");
        if (numLe(numAbs(midi), tolerance)) close.push_back("midi");
        if (close.empty()) continue;
        ties.push_back(obj({{"index", lit(order[i])}, {"close_on", strings(close)},
                            {"gaps", obj({{"chart", lit(chart)}, {"midi", lit(midi)}})},
                            {"both", boolText(close.size() == 2)}}));
    }
    return arr(ties);
}

std::string omissions(const JsonObject& r) {
    const std::vector<Json> items = iterate(field(r, "items"));
    std::vector<std::string> trials;
    for (std::size_t i = 0; i < items.size(); ++i)
        trials.push_back(obj({{"omitted", std::to_string(i + 1)}, {"indices", "[" + std::to_string(i + 1) + "]"}}));
    for (const char* name : {"section", "group", "lane"}) {
        std::vector<std::pair<Json, std::vector<std::string>>> subsets;
        for (std::size_t i = 0; i < items.size(); ++i) {
            const Json* v = get(items[i], name);
            if (v == nullptr) continue;
            auto it = std::find_if(subsets.begin(), subsets.end(), [&](const auto& s) { return pyEq(s.first, *v); });
            if (it == subsets.end()) {
                subsets.emplace_back(*v, std::vector<std::string>{});
                it = subsets.end() - 1;
            }
            it->second.push_back(std::to_string(i + 1));
        }
        for (const auto& [label, indices] : subsets)
            if (indices.size() > 1 && indices.size() < items.size())
                trials.push_back(obj({{"by", lit(Json(name))}, {"label", lit(label)}, {"indices", arr(indices)}}));
    }
    return arr(trials);
}

// re.search(r"chart\.write\.overlap.*?pitch (\d+) at absolute tick (\d+)", message): leftmost start, shortest gap,
// '.' not crossing a newline.
bool overlapIn(const std::string& s, std::int64_t& pitch, std::int64_t& tick) {
    static const std::string prefix = "chart.write.overlap", mid = " at absolute tick ";
    auto digits = [&](std::size_t at, std::int64_t& value) {
        std::size_t end = at;
        while (end < s.size() && s[end] >= '0' && s[end] <= '9') ++end;
        if (end == at) return std::string::npos;
        value = std::stoll(s.substr(at, end - at));
        return end;
    };
    for (std::size_t p = s.find(prefix); p != std::string::npos; p = s.find(prefix, p + 1)) {
        for (std::size_t q = p + prefix.size(); q <= s.size(); ++q) {
            if (s.compare(q, 6, "pitch ") == 0) {
                std::size_t e = digits(q + 6, pitch);
                if (e != std::string::npos && s.compare(e, mid.size(), mid) == 0 &&
                    digits(e + mid.size(), tick) != std::string::npos)
                    return true;
            }
            if (q == s.size() || s[q] == '\n') break;
        }
    }
    return false;
}

std::string nameOverlap(const JsonObject& r) {
    const Json& messageJ = field(r, "message");
    const std::string message = messageJ.isString() ? messageJ.asString() : std::string();
    const Json &edit = field(r, "edit"), &lane = field(r, "lane"), &section = field(r, "section"),
               &scope = field(r, "scope");
    std::int64_t pitch = 0, tick = 0;
    if (!overlapIn(message, pitch, tick) || !edit.isObject() || !has(edit, "bundle")) return lit(messageJ);
    const Json& notes = at(at(scope, "request"), "notes");
    const Json& begin = at(scope, "begin_tick");
    const JsonArray& noteList = listOf(notes);
    std::vector<std::pair<std::int64_t, JsonObject>> final;
    std::vector<std::pair<std::int64_t, std::vector<std::int64_t>>> positions;
    std::int64_t i = 0;
    for (const Json& item : iterate(at(edit, "bundle"))) {
        ++i;
        const Json* itemLane = get(item, "lane");
        if (!pyEq(itemLane != nullptr ? *itemLane : lane, lane)) continue;
        const Json* itemSection = get(item, "section");
        if (!pyEq(itemSection != nullptr ? *itemSection : Json(), section)) continue;
        const Json* index = get(item, "index");
        if (index == nullptr || index->type() != Json::Type::Int) continue;
        const std::int64_t x = index->asInt();
        if (x < 1 || x > static_cast<std::int64_t>(noteList.size())) continue;
        JsonObject copy = dictOf(noteList[static_cast<std::size_t>(x - 1)]);
        auto it = std::find_if(final.begin(), final.end(), [&](const auto& f) { return f.first == x; });
        if (it == final.end()) {
            final.emplace_back(x, std::move(copy));
            it = final.end() - 1;
        }
        for (const auto& [k, v] : dictOf(item))
            if (k == "start" || k == "duration" || k == "pitch") it->second[k] = v;
        auto pos = std::find_if(positions.begin(), positions.end(), [&](const auto& p) { return p.first == x; });
        if (pos == positions.end()) {
            positions.emplace_back(x, std::vector<std::int64_t>{});
            pos = positions.end() - 1;
        }
        pos->second.push_back(i);
    }
    std::vector<std::pair<Json, Json>> near;
    for (const auto& [x, n] : final) {
        const Json note(n);
        if (!pyEq(at(note, "pitch"), Json(pitch))) continue;
        near.emplace_back(numAbs(numSub(numAdd(begin, at(note, "start")), Json(tick))), Json(x));
    }
    std::stable_sort(near.begin(), near.end(), pairLess);
    if (near.size() > 2) near.resize(2);
    std::vector<std::int64_t> named;
    for (const auto& [d, x] : near)
        for (const auto& p : positions)
            if (p.first == x.asInt()) named.insert(named.end(), p.second.begin(), p.second.end());
    std::stable_sort(named.begin(), named.end());
    if (named.size() > 8) named.resize(8);
    if (named.empty()) return lit(messageJ);
    std::string text = message + "; bundle positions ";
    for (std::size_t k = 0; k < named.size(); ++k) {
        if (k) text += ", ";
        text += std::to_string(named[k]) + " (part " + std::to_string((named[k] - 1) / 512 + 1) + ")";
    }
    return lit(Json(text));
}

std::string leadSelection(const JsonObject& r) {
    const Json &op = field(r, "step"), &scope = field(r, "scope"), &line = field(r, "line"), &lead = field(r, "lead");
    const Json& req = at(scope, "request");
    require(pyEq(at(op, "select"), "lead_moves_over_two") && pyEq(at(req, "lane"), lead),
            "lead_moves_over_two requires the pinned lead lane");
    bool shape = true;
    for (const auto& [k, v] : dictOf(op))
        if (k != "select" && k != "scope_sha256" && k != "indices" && k != "policy") shape = false;
    const Json* policy = get(op, "policy");
    shape = shape && policy != nullptr && policy->isObject() && policy->asObject().size() == 1 &&
            (has(*policy, "transpose") || has(*policy, "map_keys"));
    require(shape, "choose one explicit transpose or map_keys for lead_moves_over_two");
    const Json& reqSha = at(req, "scope_sha256");
    const Json* opSha = get(op, "scope_sha256");
    require(pyEq(opSha != nullptr ? *opSha : reqSha, reqSha), "stale policy scope");
    const Json& notes = at(req, "notes");
    const std::int64_t count = static_cast<std::int64_t>(listOf(notes).size());
    std::vector<Json> allowed;
    const Json* given = get(op, "indices");
    bool ok = true;
    if (given != nullptr) {
        ok = given->isArray() && truthy(*given);
        if (ok) allowed = given->asArray();
    } else {
        for (std::int64_t i = 1; i <= count; ++i) allowed.emplace_back(i);
    }
    if (ok)
        for (const Json& i : allowed)
            if (i.type() != Json::Type::Int || i.asInt() < 1 || i.asInt() > count) ok = false;
    ok = ok && distinctOf(allowed).size() == allowed.size();
    require(ok, "invalid original lead indices");
    std::vector<std::pair<Json, Json>> arrivals;
    const std::vector<Json> points = iterate(line);
    for (std::size_t k = 0; k + 1 < points.size(); ++k) {
        const JsonArray &a = listOf(points[k]), &b = listOf(points[k + 1]);
        if (a.size() != 2 || b.size() != 2) raiseValue("expected 2 values to unpack");
        if (numGt(numAbs(numSub(b[1], a[1])), Json(2))) arrivals.emplace_back(b[0], b[1]);
    }
    std::vector<std::int64_t> targets;
    for (const Json& i : allowed) {
        const Json& n = listOf(notes)[static_cast<std::size_t>(i.asInt() - 1)];
        const Json& begin = at(scope, "begin_tick");
        const Json t = numAdd(begin, at(n, "start"));
        const Json& p = at(n, "pitch");
        for (const auto& a : arrivals)
            if (pyEq(a.first, t) && pyEq(a.second, p)) {
                targets.push_back(i.asInt());
                break;
            }
    }
    require(!targets.empty(), "no editable top-line arrivals over two semitones in selection");
    std::stable_sort(targets.begin(), targets.end());
    std::vector<std::string> out;
    for (auto t : targets) out.push_back(std::to_string(t));
    return arr(out);
}

// --- catalog_review.observations ----------------------------------------------------------------------------------

struct Findings {
    std::vector<Json> roles;  // link_roles
    std::vector<std::pair<std::string, std::pair<Json, std::string>>> found;  // kind -> (value, text) in insertion order

    void record(const char* kind, const std::vector<const Json*>& events, const Json& value,
                const std::vector<std::pair<std::string, std::string>>& details) {
        if (!roles.empty()) {
            bool any = false;
            for (const Json* e : events) {
                const Json& role = at(*e, "role");
                if (!truthy(role) || contains(roles, role)) {
                    any = true;
                    break;
                }
            }
            if (!any) return;
        }
        auto it = std::find_if(found.begin(), found.end(), [&](const auto& f) { return f.first == kind; });
        if (it != found.end() && !numGt(value, it->second.first)) return;
        std::vector<std::string> ids;
        for (const Json* e : events) ids.push_back(lit(at(*e, "id")));
        std::string text = obj({{"measure", lit(Json(kind))}, {"events", arr(ids)}, {"observed", obj(details)}});
        if (it == found.end()) found.emplace_back(kind, std::make_pair(value, std::move(text)));
        else it->second = std::make_pair(value, std::move(text));
    }
};

using Line = std::vector<Json>;

std::string observations(const JsonObject& r) {
    Findings f;
    const Json& linkRoles = field(r, "link_roles");
    if (!linkRoles.isNull()) f.roles = iterate(linkRoles);
    std::vector<Line> lines;
    for (const Json& l : iterate(field(r, "scopes"))) lines.push_back(iterate(l));
    auto group = [](std::vector<std::pair<Json, std::vector<std::size_t>>>& groups, const Json& key, std::size_t i) {
        auto it = std::find_if(groups.begin(), groups.end(), [&](const auto& g) { return pyEq(g.first, key); });
        if (it == groups.end()) groups.emplace_back(key, std::vector<std::size_t>{i});
        else it->second.push_back(i);
    };
    std::vector<std::pair<Json, std::vector<std::size_t>>> bySection, byLane;
    const auto vel = [](const Json& n) { return at(n, "velocity"); };
    for (std::size_t li = 0; li < lines.size(); ++li) {
        const Line& line = lines[li];
        if (line.empty()) throw std::runtime_error("list index out of range");
        group(bySection, at(line[0], "section"), li);
        group(byLane, at(line[0], "lane"), li);
        const Json& a = line[minBy(line, vel)];
        const Json& b = line[maxBy(line, vel)];
        {
            const Json value = numSub(at(b, "velocity"), at(a, "velocity"));
            const Json span = numSub(at(b, "velocity"), at(a, "velocity"));
            f.record("dynamics", {&a, &b}, value, {{"velocity_span", lit(span)}});
        }
        f.record("ghost", {&a}, numNeg(at(a, "velocity")), {{"quietest_velocity", lit(at(a, "velocity"))}});
        {
            const Json& peak = at(b, "velocity");
            const Json& pv = at(b, "velocity");
            const Json& beat = at(b, "beat");
            f.record("accent", {&b}, peak, {{"peak_velocity", lit(pv)}, {"beat", lit(beat)}});
        }
        const Json& longest = line[maxBy(line, [](const Json& n) { return at(n, "duration"); })];
        f.record("occupancy", {&longest}, at(longest, "duration"), {{"held_ticks", lit(at(longest, "duration"))}});
        for (const Json& n : line) {
            const Json offset = numSub(floorMod(numAdd(at(n, "start"), Json(60)), Json(120)), Json(60));
            f.record("grid", {&n}, numAbs(offset), {{"ticks_from_sixteenth", lit(offset)}});
        }
        for (std::size_t k = 0; k + 1 < line.size(); ++k) {
            const Json &x = line[k], &y = line[k + 1];
            const Json distance = numSub(at(y, "start"), at(x, "start"));
            const Json gap = numSub(distance, at(x, "duration"));
            const Json pitch = numSub(at(y, "pitch"), at(x, "pitch"));
            f.record("interval", {&x, &y}, numAbs(pitch), {{"semitones", lit(pitch)}, {"attack_distance", lit(distance)}});
            f.record("pulse", {&x, &y}, distance, {{"attack_distance", lit(distance)}});
            {
                const Json value = numNeg(gap);
                const Json overlap = max0(numNeg(gap));
                f.record("release", {&x, &y}, value, {{"gap_ticks", lit(gap)}, {"overlap_ticks", lit(overlap)}});
            }
            if (numLess(gap, Json(0))) {
                const Json value = numAbs(pitch);
                const Json span = numAbs(pitch);
                f.record("spacing", {&x, &y}, value, {{"span_semitones", lit(span)}, {"overlap_ticks", lit(numNeg(gap))}});
            }
            if (pyEq(floorMod(pitch, Json(12)), Json(0))) {
                const Json value = numNeg(numAbs(gap));
                const Json pc = floorMod(at(x, "pitch"), Json(12));
                f.record("common", {&x, &y}, value, {{"common_pitch_class", lit(pc)}, {"gap_ticks", lit(gap)}});
            }
        }
    }
    for (const auto& [lane, members] : byLane) {
        std::vector<std::size_t> ordered = members;
        std::vector<Json> keys;
        for (auto li : ordered) keys.push_back(at(lines[li][0], "section"));
        std::vector<std::size_t> idx(ordered.size());
        for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = i;
        std::stable_sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) {
            if (keys[a].isString() && keys[b].isString()) return keys[a].asString() < keys[b].asString();
            return numLess(keys[a], keys[b]);
        });
        for (std::size_t s = 0; s + 1 < idx.size(); ++s) {
            const Line &left = lines[ordered[idx[s]]], &right = lines[ordered[idx[s + 1]]];
            for (std::size_t k = 0; k < std::min(left.size(), right.size()); ++k) {
                const Json &x = left[k], &y = right[k];
                const Json d = numSub(at(y, "pitch"), at(x, "pitch"));
                const Json value = numAbs(d);
                const Json& aligned = at(x, "index");
                const Json shift = numSub(at(y, "start"), at(x, "start"));
                const Json dshift = numSub(at(y, "duration"), at(x, "duration"));
                f.record("return", {&x, &y}, value,
                         {{"aligned_index", lit(aligned)}, {"pitch_difference", lit(d)}, {"attack_shift", lit(shift)},
                          {"duration_shift", lit(dshift)}});
            }
        }
    }
    for (const auto& [section, members] : bySection) {
        for (std::size_t i = 0; i < members.size(); ++i) {
            for (std::size_t j2 = i + 1; j2 < members.size(); ++j2) {
                const Line &left = lines[members[i]], &right = lines[members[j2]];
                for (int side = 0; side < 2; ++side) {
                    const Line& a = side == 0 ? left : right;
                    const Line& b = side == 0 ? right : left;
                    std::size_t j = 0;
                    for (std::size_t k = 0; k < a.size(); ++k) {
                        const Json& x = a[k];
                        while (j + 1 < b.size() && numLe(at(b[j + 1], "start"), at(x, "start"))) ++j;
                        for (std::size_t n = j; n < std::min(j + 2, b.size()); ++n) {
                            const Json& y = b[n];
                            const Json d = numSub(at(y, "start"), at(x, "start"));
                            const Json gap = numSub(d, at(x, "duration"));
                            const Json pitch = numSub(at(y, "pitch"), at(x, "pitch"));
                            if (numLe(Json(0), d)) {
                                const Json value = numNeg(numAbs(gap));
                                f.record("response", {&x, &y}, value, {{"response_gap", lit(gap)}, {"interval", lit(pitch)}});
                                if (numLe(Json(0), gap))
                                    f.record("handoff", {&x, &y}, numNeg(gap), {{"open_ticks", lit(gap)}});
                            }
                            if (numLe(numAbs(d), Json(120))) {
                                f.record("synchrony", {&x, &y}, numAbs(d), {{"attack_offset", lit(d)}});
                                if (k && n) {
                                    const Json value = numNeg(numAbs(d));
                                    const Json m1 = numSub(at(x, "pitch"), at(a[k - 1], "pitch"));
                                    const Json m2 = numSub(at(y, "pitch"), at(b[n - 1], "pitch"));
                                    f.record("parallel", {&a[k - 1], &x, &b[n - 1], &y}, value,
                                             {{"motion", arr({lit(m1), lit(m2)})}});
                                }
                            }
                            const Json overlap =
                                numSub(minOf(at(x, "duration"), numAdd(d, at(y, "duration"))), max0(d));
                            if (numGt(overlap, Json(0))) {
                                {
                                    const Json value = numSub(Json(128), numAbs(pitch));
                                    const Json span = numAbs(pitch);
                                    f.record("spacing", {&x, &y}, value,
                                             {{"span_semitones", lit(span)}, {"overlap_ticks", lit(overlap)}});
                                }
                                {
                                    const Json ic = floorMod(numAbs(pitch), Json(12));
                                    f.record("harmony", {&x, &y}, overlap,
                                             {{"interval_class", lit(ic)}, {"overlap_ticks", lit(overlap)}});
                                }
                                if (pyEq(floorMod(pitch, Json(12)), Json(0))) {
                                    const Json pc = floorMod(at(x, "pitch"), Json(12));
                                    f.record("common", {&x, &y}, overlap,
                                             {{"common_pitch_class", lit(pc)}, {"overlap_ticks", lit(overlap)}});
                                }
                                if (truthy(at(x, "lead"))) {
                                    const Json value = numSub(at(y, "velocity"), at(x, "velocity"));
                                    const Json comp = numSub(at(y, "velocity"), at(x, "velocity"));
                                    f.record("foreground", {&x, &y}, value,
                                             {{"competing_velocity_minus_lead", lit(comp)},
                                              {"overlap_ticks", lit(overlap)},
                                              {"audibility", lit(Json("not measured"))}});
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    std::vector<std::pair<std::string, std::string>> out;
    for (const auto& [kind, v] : f.found) out.emplace_back(kind, v.second);
    return obj(out);
}

// --- morph --------------------------------------------------------------------------------------------------------

std::string gridDiagnostics(const JsonObject& r) {
    const Json &nameJ = field(r, "name"), &candidates = field(r, "candidates"), &metresJ = field(r, "metres"),
               &length = field(r, "length"), &tolerance = field(r, "tolerance");
    const std::string name = nameJ.isString() ? nameJ.asString() : std::string();
    const bool brush = name == "pc_brush_accents", tom = name == "pc_tom_fill",
               phrase = name == "pc_phrase_boundary_fills", fill = name == "tr_drum_fill";
    if (!(brush || tom || phrase || fill)) return "{}";
    std::vector<Json> keys;
    if (brush) keys = {Json(38)};
    else {
        for (int k : {50, 48, 47, 45, 43, 41}) keys.emplace_back(k);
        if (phrase) keys.emplace_back(38);
    }
    const std::vector<Json> metres = iterate(metresJ);
    std::vector<Json> ends;
    for (std::size_t i = 1; i < metres.size(); ++i) ends.push_back(at(metres[i], "start"));
    ends.push_back(length);
    std::vector<Json> points;
    std::vector<std::pair<Json, Json>> windows;
    const std::size_t count = std::min(metres.size(), ends.size());
    for (std::size_t i = 0; i < count; ++i) {
        const Json& m = metres[i];
        const Json& end = ends[i];
        const Json beat = floorDiv(Json(1920), at(m, "denominator"));
        const bool six = pyEq(at(m, "numerator"), Json(6)) && !fill;
        const Json step = floorDiv(beat, Json(six ? 2 : 4));
        const Json slots = floorDiv(numSub(end, at(m, "start")), step);
        const bool final = i + 1 == metres.size();
        if (fill && !final) continue;
        if (phrase && !final && intOf(floorMod(Json(static_cast<std::int64_t>(i + 1)), Json(metres.size() >= 4 ? 4 : 2))))
            continue;
        const Json offset = (tom || phrase) ? floorDiv(slots, Json(2)) : Json(0);
        windows.emplace_back(numAdd(at(m, "start"), mul(offset, step)), end);
        for (std::int64_t j = intArg(offset); j < intArg(slots); ++j) points.push_back(numAdd(at(m, "start"), mul(Json(j), step)));
    }
    std::vector<Json> relevant;
    for (const Json& n : iterate(candidates))
        if (contains(keys, at(n, "pitch"))) relevant.push_back(n);
    std::vector<Json> distances;
    for (const Json& n : relevant) {
        const Json& start = at(n, "start");
        std::size_t lo = 0, hi = points.size();
        while (lo < hi) {
            const std::size_t midp = (lo + hi) / 2;
            if (numLess(points[midp], start)) lo = midp + 1;
            else hi = midp;
        }
        if (points.empty()) continue;
        const std::size_t from = lo > 0 ? lo - 1 : 0, to = std::min(lo + 1, points.size());
        Json best = numAbs(numSub(points[from], start));
        for (std::size_t t = from + 1; t < to; ++t) best = minOf(best, numAbs(numSub(points[t], start)));
        distances.push_back(best);
    }
    std::stable_sort(distances.begin(), distances.end(), [](const Json& a, const Json& b) { return numLess(a, b); });
    auto pct = [&](std::int64_t k) {
        if (distances.empty()) return std::string("null");
        return lit(distances[static_cast<std::size_t>((static_cast<std::int64_t>(distances.size()) - 1) * k / 100)]);
    };
    std::int64_t inWindow = 0, exact = 0, within = 0;
    for (const Json& n : relevant)
        for (const auto& [a, b] : windows)
            if (numLe(a, at(n, "start")) && numLess(at(n, "start"), b)) {
                ++inWindow;
                break;
            }
    for (const Json& d : distances) exact += pyEq(d, Json(0));
    const std::string nearest = pct(0), median = pct(50), p95 = pct(95), max = pct(100);
    for (const Json& d : distances) within += numLe(d, tolerance);
    return obj({{"matching_keys", std::to_string(relevant.size())}, {"in_profile_window", std::to_string(inWindow)},
                {"exact_profile_slots", std::to_string(exact)}, {"nearest_slot_ticks", nearest},
                {"median_slot_ticks", median}, {"p95_slot_ticks", p95}, {"max_slot_ticks", max},
                {"tolerance_ticks", lit(tolerance)}, {"within_distance", std::to_string(within)},
                {"profile_grid", lit(Json(truthy(tolerance) ? "nearest" : "exact"))}});
}

std::string chooseProfiles(const JsonObject& r) {
    const std::vector<Json> controls = iterate(field(r, "controls"));
    const Json &strategy = field(r, "strategy"), &focus = field(r, "focus"), &pins = field(r, "pins"),
               &countJ = field(r, "count");
    const std::int64_t count = intArg(countJ);
    if (!focus.isNull()) {
        bool ok = (pyEq(strategy, "both") || pyEq(strategy, "all")) && focus.isArray() && !focus.asArray().empty() &&
                  static_cast<std::int64_t>(focus.asArray().size()) <= count;
        if (ok)
            for (const Json& n : focus.asArray())
                if (!n.isString() || !contains(controls, n)) ok = false;
        ok = ok && distinctOf(focus.asArray()).size() == focus.asArray().size();
        require(ok, "choose unique supported editors in focus");
    }
    std::vector<Json> chosen;
    if (truthy(focus)) chosen = iterate(focus);
    else if (pyEq(strategy, "both")) chosen = iterate(field(r, "dynamics"));
    else if (pyEq(strategy, "all")) chosen = controls;
    else chosen = {strategy};
    require(pins.isArray() && static_cast<std::int64_t>(pins.asArray().size()) <= count, "pin up to 50 prior settings");
    for (const Json& pin : pins.asArray()) {
        bool ok = pin.isObject() && pin.asObject().size() == 2 && has(pin, "strategy") && has(pin, "strength");
        if (ok) {
            const Json &s = at(pin, "strategy"), &w = at(pin, "strength");
            ok = s.isString() && contains(controls, s) && (w.type() == Json::Type::Int || w.type() == Json::Type::Double) &&
                 numLess(Json(0), w) && numLe(w, Json(1));
        }
        require(ok, "each pin requires a supported strategy and strength in (0,1]");
        require(contains(chosen, at(pin, "strategy")), "include every pin in the selected profiles");
    }
    return values(chosen);
}

// --- deliver_review.match -----------------------------------------------------------------------------------------

std::string matchOp(const JsonObject& r) {
    const Json &catalogue = field(r, "catalogue"), &row = field(r, "row");
    std::vector<std::pair<Json, std::vector<std::string>>> ids;
    const Json* evidence = get(row, "evidence");
    if (evidence != nullptr)
        for (const Json& scope : iterate(*evidence))
            for (const Json& e : iterate(at(scope, "events"))) {
                if (at(e, "index").isNull()) continue;
                std::vector<std::string> changed;
                for (const char* k : {"start", "duration", "pitch", "velocity"})
                {
                    const Json& old = at(at(e, "before"), k);
                    if (!pyEq(old, at(at(e, "after"), k))) changed.emplace_back(k);
                }
                const Json& id = at(e, "id");
                auto it = std::find_if(ids.begin(), ids.end(), [&](const auto& x) { return pyEq(x.first, id); });
                if (it == ids.end()) ids.emplace_back(id, std::move(changed));
                else it->second = std::move(changed);
            }
    std::vector<Json> groups;
    for (const Json& item : iterate(at(catalogue, "entries"))) {
        if (!truthy(at(item, "manual_review"))) continue;
        bool hit = false;
        for (const auto& [i, keys] : dictOf(at(item, "available"))) {
            auto it = std::find_if(ids.begin(), ids.end(), [&](const auto& x) { return pyEq(x.first, Json(i)); });
            if (it == ids.end()) continue;
            for (const Json& k : iterate(keys))
                if (k.isString() && std::find(it->second.begin(), it->second.end(), k.asString()) != it->second.end())
                    hit = true;
            if (hit) break;
        }
        if (!hit) continue;
        const Json& group = at(item, "evidence");
        if (!contains(groups, group)) groups.push_back(group);
    }
    sortValues(groups);
    return values(groups);
}

}  // namespace

Json reviewAnswer(const std::string& op, const JsonObject& request) {
    using Helper = std::string (*)(const JsonObject&);
    static const std::vector<std::pair<std::string, Helper>> helpers = {
        {"match_cost", matchCostOp},       {"scope_cost", scopeCost},       {"expanded_cost", expandedCost},
        {"compare", compare},              {"check_patch", checkPatch},     {"near_ties", nearTies},
        {"omissions", omissions},          {"name_overlap", nameOverlap},   {"lead_selection", leadSelection},
        {"observations", observations},    {"grid_diagnostics", gridDiagnostics},
        {"choose_profiles", chooseProfiles}, {"match", matchOp}};
    for (const auto& [name, helper] : helpers)
        if (name == op) return answer("review", [&] { return helper(request); });
    return Json(JsonObject{{"error", "unknown op review." + op}, {"kind", "value"}});
}

}  // namespace mgevidence
