// E31 album coherence: album loop vs shared bible vs independent songs (MG-788; migrated by MG-937,
// M2): the analysis of scripts/experiments/e31/analysis.py before its rewrite, ported literally over recorded studio
// results.
//
// The step list derives the album briefs (album i = songs i..i+5 of the main set, wrapping; keys and tempos from the
// songs' KEY and TEMPO lines) and makes, per brief and seed, the old calls in the old order: arm A (workspace import,
// `studio auto album`, `auto log`, the song exports, `album links`) and arms B and C (workspace import, `album create`,
// `album add-track` per song, `album arc`, `album relations`, `album duplicates`, `album links`, the exports), listing
// the call numbers (and the import exits, which the runner does not record) in steps.json. This file rebuilds the arm
// records from the recorded envelopes as `arm_a`/`arm_bc`/`links` did, writes albums.json, conformance.json,
// orders.json and (when a link value was measured) the C13 raw table, and returns the result the old script returned:
// A minus B held-out link rate over chance (album seed mean, related-by-construction albums left out), exact Wilcoxon
// (sign test under the fallback), Hodges-Lehmann shift, MDE; secondaries B-C, A-C, A-B.contour and the sensitivity
// analysis with the related albums. Every constant below is the one source (B1); the deviations keep the old text.
//
// E31 result-key contract (research ruling on E31-216, option A, 2026-12-17): the sensitivity analysis with the related
// albums is the exploratory secondary `E31.secondary.sensitivity_with_related` of the registered E31:exploratory family
// (BH, member prefix `E31.secondary.`), so it is a `secondaries[]` row with that id. Its raw p sat at
// `secondary.sensitivity_with_related.p_raw` before, which the result check (freeze.cpp resultPProblems) refuses as a
// p-value without a registry key. It never backs C18-R2 and is never pooled with the primary.
//
// MG-1136 (research rulings section 46): a summary mean over an arm with no values is written as null, never 0, and
// listed in secondary.no_source with n 0 (e31_summary.h); a non-empty mean keeps its old bytes.
#include "canonjson.h"
#include "entry.h"
#include "pyjson.h"
#include "e31_summary.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;

const char* const kBlocker =
    "the build has no cross-track link command (`studio album links`: R6-019 all-voice links between album "
    "tracks with the R6-099 chance baseline); proposed as a new product feature, see the MG-788 plan";
const char* const kLimitation =
    "the primary detector is held out from the loop's objective (declared bible-motif coverage) but shares "
    "its detector library; it is not an independent detector";

std::vector<std::string> deviations() {
    return {
        "E31 deviation: R6-004 has no album-brief fixtures; the 24 album briefs are derived from the 24 R6-004 songs "
        "(album i = songs i..i+5, wrapping, in that order); the R6-104 prompt's 12 briefs are superseded by the entry's 24.",
        "E31 method note: B and C realise the songs with `studio album add-track` (independent offline realisation); A's "
        "songs live on `auto album` track branches without an album record, so A is measured from its own album checks.",
        "E31 limitation: the R6-004 songs declare no shared motif, palette or harmonic signature, so B's bible holds "
        "only the key set and tempo band and C's bible is the widest valid one; `album add-track` realises the same songs "
        "in both, so B vs C is reported with `b_c_by_construction` (a fixture limitation for research, not an effect).",
        "E31 method note: each realised song is exported with `studio export --format mid` only to keep it for listening.",
    };
}

Json strs(std::initializer_list<const char*> v) {
    Json a = Json::array();
    for (const char* s : v) a.push(Json(s));
    return a;
}

Json relatedPairs() {
    Json r = Json::array();
    r.push(strs({"main-02", "main-03"}));
    r.push(strs({"main-13", "main-15"}));
    return r;
}

std::vector<Constant> constants() {
    Json ids = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "main-%02d", n);
        ids.push(Json(buf));
    }
    return {
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"SONG_IDS", ids, false},
        {"ALBUMS", Json(std::int64_t{24}), true},
        {"TRACKS", Json(std::int64_t{6}), false},
        {"SEEDS_USED", Json(std::int64_t{3}), true},
        {"RELATED", relatedPairs(), false},
        {"RELATED_SOURCE", Json("research ruling 2026-12-06 (research/paper 2f4ad7b85, docs/lab/paper/v2/deviation-log.md)"), false},
        {"ARMS", strs({"A", "B", "C"}), false},
        {"DIVERSITY_MARGIN", Json(0.05), false},
        {"BLOCKER", Json(kBlocker), false},
        {"LIMITATION", Json(kLimitation), false},
    };
}

Json obj(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}

// ------------------------------------------------------------------------- insertion-ordered json.dumps(indent=1)
std::string indented(const std::string& s, int depth) {
    std::string out;
    for (char ch : s) {
        out += ch;
        if (ch == '\n') out.append(static_cast<std::size_t>(depth), ' ');
    }
    return out;
}
std::string leaf(const Json& v, int depth) { return indented(pyDumps(v, 1), depth); }
std::string ordObj(const std::vector<std::pair<std::string, std::string>>& kv, int depth) {
    if (kv.empty()) return "{}";
    std::string s = "{\n";
    for (std::size_t i = 0; i < kv.size(); ++i) {
        s.append(static_cast<std::size_t>(depth + 1), ' ');
        s += pyDumps(Json(kv[i].first), 1) + ": " + kv[i].second;
        s += i + 1 < kv.size() ? ",\n" : "\n";
    }
    s.append(static_cast<std::size_t>(depth), ' ');
    return s + "}";
}
std::string ordArr(const std::vector<std::string>& items, int depth) {
    if (items.empty()) return "[]";
    std::string s = "[\n";
    for (std::size_t i = 0; i < items.size(); ++i) {
        s.append(static_cast<std::size_t>(depth + 1), ' ');
        s += items[i];
        s += i + 1 < items.size() ? ",\n" : "\n";
    }
    s.append(static_cast<std::size_t>(depth), ' ');
    return s + "]";
}

// ------------------------------------------------------------------------------------------------- arm records
struct Brief {
    std::string id;
    Json songs, related;
};

struct Cell {
    std::string album;
    std::int64_t seed = 0;
    bool related = false;
    std::vector<std::pair<std::string, Json>> arms;  // A, B, C in run order
    const Json* arm(const std::string& a) const {
        for (const auto& [k, v] : arms)
            if (k == a) return &v;
        return nullptr;
    }
};

Json get(const Json& o, const char* k) { return o.isObject() && o.contains(k) ? o[k] : Json(); }
bool truthy(const Json& v) {
    if (v.isNull()) return false;
    if (v.isBool()) return v.asBool();
    if (v.isNumber()) return v.asDouble() != 0;
    if (v.isString()) return !v.asString().empty();
    if (v.isArray() || v.isObject()) return v.size() != 0;
    return true;
}
std::string pyCode(const Json& code) { return code.isInt() ? std::to_string(code.asInt()) : "None"; }

Json share(const std::vector<bool>& v) {
    if (v.empty()) return Json();
    std::int64_t k = 0;
    for (bool b : v) k += b;
    return Json(static_cast<double>(k) / static_cast<double>(v.size()));
}

struct Run {
    const EntryInput& in;
    EntryOutput& out;

    Json excluded(const std::string& key, const Json& code) {
        out.exclusions.push(obj({{"unit", Json(key)}, {"reason", Json(code.isInt() ? "crash exit " + pyCode(code) : "timeout")}}));
        return obj({{"status", Json("excluded")}});
    }

    // One recorded call: exit (int, or null for a timeout), the envelope (null when none), the error code (null) and
    // the recorded file. A refused recorded read is a technical failure: reported as a timeout-like exit with no
    // envelope (the unit is excluded as `recorded input <reason>`).
    struct Call {
        Json code;
        std::optional<Json> env;
        Json err;
        std::string path, refused;
    };
    Call call(const Json& n) {
        Call c;
        if (!n.isInt())
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json names no call number where one is needed");
        const auto e = in.recorded->envelopeOfCall(n.asInt());
        c.path = e.path;
        if (!e.refused.empty()) {
            c.refused = e.refused;
            out.technicalFailures.push(technicalFailure(e.path, e.refused));
            return c;
        }
        c.code = e.exit.isInt() ? e.exit : Json();
        c.env = e.envelope;
        if (c.env) c.err = get(get(*c.env, "error"), "code");
        return c;
    }
    Json refusedRead(const std::string& key, const Call& c) {
        out.exclusions.push(obj({{"unit", Json(key)}, {"reason", Json("recorded input " + c.refused)}}));
        return obj({{"status", Json("excluded")}});
    }
    static bool crashed(const Call& c) {
        return c.code.isNull() || c.code.asInt() == 1 || (c.code.asInt() != 0 && !c.env);
    }
    static Json result(const Call& c) {  // `(env or {}).get("result") or {}`
        const Json r = c.env ? get(*c.env, "result") : Json();
        return truthy(r) ? r : Json::object();
    }

    // `links`: held-out link rate minus chance from `album links` (no such command in this build: its keys are
    // optional and keep the old defaults).
    Json links(const Json& n) {
        Call c = call(n);
        if (!c.refused.empty()) return obj({{"status", Json("recorded input " + c.refused)}});
        if (c.code.isNull() || c.code.asInt() != 0)
            return obj({{"status", c.err.isString() && !c.err.asString().empty() ? c.err : Json("exit " + pyCode(c.code))}});
        const Json r = result(c);
        return obj({{"status", Json("ok")}, {"over_chance", get(r, "rate_over_chance")},
                    {"contour_over_chance", get(r, "contour_over_chance")}});
    }

    Json armA(const std::string& key, const Json& a) {
        if (!(a["import"].isInt() && a["import"].asInt() == 0)) return excluded(key + "|import", a["import"]);
        Call c = call(a["auto_album"]);
        if (!c.refused.empty()) return refusedRead(key, c);
        if (crashed(c)) return excluded(key, c.code);
        if (c.code.asInt() != 0)
            return obj({{"status", Json("refused: " + (c.err.isString() ? c.err.asString() : std::string("None")))}});
        const Json& r = needObject(*c.env, "result", "", c.path);
        const Json& checks = needArray(r, "checks", "result", c.path);
        // items of the last check: optional (src/composer/autonomous_album.cpp:257 writes them for loop checks; a run
        // with no check has none); old default {}
        const Json items = checks.size() ? get(checks.asArray().back(), "items") : Json();
        std::vector<bool> rel;
        std::int64_t dup = 0;
        if (items.isObject())
            for (const auto& [k, v] : items.asObject()) {
                if (k.rfind("relation.", 0) == 0) rel.push_back(truthy(v));
                if (k.rfind("duplicate:", 0) == 0 && !truthy(v)) ++dup;
            }
        Json pct;
        Call lg = call(a["auto_log"]);
        if (lg.refused.empty() && lg.code.isInt() && lg.code.asInt() == 0) {
            const Json& recs = needArray(needObject(*lg.env, "result", "", lg.path), "records", "result", lg.path);
            for (const auto& rc : recs.asArray()) {
                const Json step = get(rc, "step");  // optional per record kind (src/cli/studio/studio_auto.cpp:502)
                if (get(step, "kind").isString() && get(step, "kind").asString() == "album_check") {
                    const Json ev = get(step, "evaluation");
                    if (ev.isObject() && ev.contains("sequence_percentile")) pct = ev["sequence_percentile"];
                }
            }
        }
        return obj({{"status", Json("ok")}, {"outcome", need(r, "outcome", "result", c.path)},
                    {"evaluations", need(r, "evaluations", "result", c.path)}, {"relations_pass", share(rel)},
                    {"duplicate_flags", Json(dup)}, {"order_percentile", pct}, {"links", links(a["links"])}});
    }

    Json armBC(const std::string& key, const Json& a, const Json& songs) {
        if (!(a["import"].isInt() && a["import"].asInt() == 0)) return excluded(key + "|import", a["import"]);
        auto stop = [&](const std::string& k, const Call& c) -> std::optional<Json> {
            if (!c.refused.empty()) return refusedRead(k, c);
            if (c.code.isInt() && c.code.asInt() == 0) return std::nullopt;
            if (c.code.isNull() || c.code.asInt() == 1 || !c.env) return excluded(k, c.code);
            return obj({{"status", Json("refused: " + (c.err.isString() ? c.err.asString() : std::string("None")))}});
        };
        if (auto s = stop(key + "|create", call(a["create"]))) return *s;
        const auto& adds = a["adds"].asArray();
        for (std::size_t k = 0; k < adds.size(); ++k)
            if (auto s = stop(key + "|add " + songs.asArray()[k].asString(), call(adds[k]))) return *s;
        Json res = obj({{"status", Json("ok")}});
        Call arc = call(a["arc"]);
        res["order_percentile"] = Json();
        if (arc.refused.empty() && arc.code.isInt() && arc.code.asInt() == 0)  // studio_album_arc.cpp:53 (null = unknown)
            res["order_percentile"] = need(needObject(needObject(*arc.env, "result", "", arc.path), "arc", "result", arc.path),
                                           "percentile", "result.arc", arc.path);
        Call rel = call(a["relations"]);
        std::vector<bool> passes;
        if (rel.refused.empty() && rel.code.isInt() && rel.code.asInt() == 0)  // src/analysis/album/album_relations.cpp:416
            for (const auto& p : needArray(needObject(*rel.env, "result", "", rel.path), "pairs", "result", rel.path).asArray())
                for (const char* f : {"key", "tempo"}) {
                    const Json o = get(get(p, f), "outcome");  // per-pair fields optional (old default {})
                    if (o.isString() && (o.asString() == "pass" || o.asString() == "fail")) passes.push_back(o.asString() == "pass");
                }
        res["relations_pass"] = share(passes);
        Call dup = call(a["duplicates"]);
        std::int64_t flags = 0;
        if (dup.refused.empty() && dup.code.isInt() && dup.code.asInt() == 0) {  // src/analysis/album/album_duplicates.cpp:401
            const Json& rep = needObject(needObject(*dup.env, "result", "", dup.path), "report", "result", dup.path);
            for (const auto& p : needArray(rep, "pairs", "result.report", dup.path).asArray())
                flags += get(p, "verdict").isString() && get(p, "verdict").asString() == "flagged";
        }
        res["duplicate_flags"] = Json(flags);
        res["links"] = links(a["links"]);
        return res;
    }
};

// ----------------------------------------------------------------------------------------------------- analysis
using Value = std::function<Json(const Json&)>;
using Keep = std::function<bool(const Cell&)>;

// `album_means`: {album: mean of the arm's values over its ok seeds}, albums in first-seen order.
std::vector<std::pair<std::string, double>> albumMeans(const std::vector<Cell>& cells, const std::string& arm, const Value& value,
                                                       const Keep& keep) {
    std::vector<std::string> order;
    std::map<std::string, std::vector<double>> vals;
    for (const auto& c : cells) {
        const Json* t = c.arm(arm);
        if (!t || !(get(*t, "status").isString() && get(*t, "status").asString() == "ok") || !keep(c)) continue;
        const Json v = value(*t);
        if (v.isNull()) continue;
        if (!vals.count(c.album)) order.push_back(c.album);
        vals[c.album].push_back(v.asDouble());
    }
    std::vector<std::pair<std::string, double>> out;
    for (const auto& a : order) out.emplace_back(a, xs::mean(vals[a]));
    return out;
}

std::vector<double> valuesOf(const std::vector<std::pair<std::string, double>>& m) {
    std::vector<double> v;
    for (const auto& [_, x] : m) v.push_back(x);
    return v;
}

Json linkValue(const Json& t) {
    const Json lk = get(t, "links");
    return get(lk, "status").isString() && get(lk, "status").asString() == "ok" ? get(lk, "over_chance") : Json();
}

std::optional<Json> paired(bool fallback, const std::vector<Cell>& cells, const std::string& a, const std::string& b,
                           const Value& value, const Keep& keep) {
    const auto ma = albumMeans(cells, a, value, keep), mb = albumMeans(cells, b, value, keep);
    std::map<std::string, double> A(ma.begin(), ma.end()), B(mb.begin(), mb.end());
    std::vector<double> d;
    for (const auto& [id, x] : A)  // sorted(set(ma) & set(mb))
        if (B.count(id)) d.push_back(x - B[id]);
    if (d.empty()) return std::nullopt;
    const Json t = fallback ? xs::signTest(d) : xs::wilcoxonSignedRank(d);
    const Json hl = xs::hodgesLehmann(d);
    return obj({{"estimate", hl["estimate"]}, {"interval", hl["interval"]}, {"p_raw", t["p_greater"]},
                {"n_units", Json(static_cast<std::int64_t>(d.size()))},
                {"method", Json(fallback ? "sign_test" : "wilcoxon_signed_rank_exact")},
                {"interval_method", Json("percentile_bootstrap_ci")}});
}

// stats.raw_row / raw_arm_rows / write_raw_table (local port; M1 adds shared raw-table helpers on its own branch, to
// be de-duplicated when both are on main).
Json rawRow(const std::string& unit, const std::string& ref, std::optional<double> value, std::int64_t seed, bool ok) {
    Json vals = Json::object();
    vals[ref] = ok && value ? (std::isfinite(*value) ? Json(*value) : Json()) : Json();
    return obj({{"unit", Json(unit)}, {"status", Json(ok ? "ok" : "technical_failure")}, {"values", vals}, {"seed", Json(seed)}});
}

void rawArmRows(Json& rows, const std::string& unit, const std::string& ref, const std::vector<std::int64_t>& seeds,
                const std::map<std::int64_t, Json>& a, const std::map<std::int64_t, Json>& b) {
    std::map<std::int64_t, double> va, vb;
    std::vector<double> la, lb;  // values in the dicts' insertion (seed) order
    for (auto s : seeds) {
        if (a.count(s) && !a.at(s).isNull() && !va.count(s)) { va[s] = a.at(s).asDouble(); la.push_back(va[s]); }
        if (b.count(s) && !b.at(s).isNull() && !vb.count(s)) { vb[s] = b.at(s).asDouble(); lb.push_back(vb[s]); }
    }
    std::optional<double> unitValue;
    if (!va.empty() && !vb.empty()) unitValue = xs::mean(la) - xs::mean(lb);
    std::vector<std::int64_t> carry;
    for (auto s : seeds)
        if (va.count(s) && vb.count(s) && std::find(carry.begin(), carry.end(), s) == carry.end()) carry.push_back(s);
    if (carry.empty() && unitValue)
        for (auto s : seeds)
            if (va.count(s) || vb.count(s)) {
                carry.push_back(s);
                break;
            }
    bool sameSets = va.size() == vb.size();
    for (const auto& [s, _] : va) sameSets = sameSets && vb.count(s);
    for (auto s : seeds) {
        if (std::find(carry.begin(), carry.end(), s) != carry.end())
            rows.push(rawRow(unit, ref, sameSets ? std::optional<double>(va[s] - vb[s]) : unitValue, s, true));
        else
            rows.push(rawRow(unit, ref, std::nullopt, s, a.count(s) && b.count(s)));
    }
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Run run{in, out};
    const Json& steps = in.steps;
    Json& res = out.result;
    const std::string limitation = in.c("LIMITATION").asString();
    const Json& ctxJ = need(steps, "context", "", "steps.json");
    if (get(ctxJ, "no_release").isBool() && get(ctxJ, "no_release").asBool()) {
        res = obj({{"outcome", Json("not_estimable")}, {"reason", Json("no binaries for configuration release")}});
        Json cov = Json::array();
        cov.push(obj({{"arm", Json("release")}, {"status", Json("no_binaries")}}));
        res["coverage"] = cov;
        return out;
    }
    if (!in.recorded->hasListing() && needArray(steps, "cells", "", "steps.json").size())
        throw EvidenceError(kExitRefused, "entry.refused.recorded.no_manifest", "the run folder has no recorded listing");
    const bool fallback = get(ctxJ, "fallback_active").isBool() && get(ctxJ, "fallback_active").asBool();
    std::vector<Brief> briefs;
    std::map<std::string, Json> songsOf;
    for (const auto& b : needArray(steps, "briefs", "", "steps.json").asArray()) {
        briefs.push_back({b["id"].asString(), b["songs"], b["related"]});
        songsOf[b["id"].asString()] = b["songs"];
    }
    std::vector<Cell> cells;
    for (const auto& c : needArray(steps, "cells", "", "steps.json").asArray()) {
        Cell cell;
        cell.album = c["album"].asString();
        cell.seed = c["seed"].asInt();
        cell.related = c["related"].asBool();
        const std::string key = cell.album + "|" + std::to_string(cell.seed) + "|";
        const Json& arms = c["arms"];
        Json a = run.armA(key + "A", arms["A"]);
        cell.arms.emplace_back("A", a);
        if (a["status"].asString() == "refused: studio.usage.unknown_command") {
            res = obj({{"outcome", Json("not_estimable")}, {"reason", Json("the build has no `studio auto album`")},
                       {"limitation", Json(limitation)}});
            Json cov = Json::array();
            cov.push(obj({{"album", Json(cell.album)}, {"seed", c["seed_raw"]}, {"status", Json("no_command")}}));
            res["coverage"] = cov;
            return out;
        }
        for (const char* arm : {"B", "C"}) {
            if (!arms.contains(arm)) break;
            cell.arms.emplace_back(arm, run.armBC(key + arm, arms[arm], songsOf[cell.album]));
        }
        cells.push_back(std::move(cell));
    }
    // finish(): albums.json (indent 1, insertion order)
    const Json related = in.c("RELATED");
    std::vector<std::string> pairTexts, albumTexts;
    for (const auto& p : related.asArray()) pairTexts.push_back(leaf(p, 3));
    for (const auto& b : briefs)
        albumTexts.push_back(ordObj({{"id", leaf(Json(b.id), 3)}, {"songs", leaf(b.songs, 3)}, {"related", leaf(b.related, 3)}}, 2));
    const std::string albumsText = ordObj(
        {{"related_by_construction",
          ordObj({{"pairs", ordArr(pairTexts, 2)}, {"source", leaf(in.c("RELATED_SOURCE"), 2)}}, 1)},
         {"albums", ordArr(albumTexts, 1)}},
        0);
    auto write = [&](const std::string& name, const std::string& text) {
        if (!writeText(in.runDir / name, text)) throw EvidenceError(kExitIo, "entry.io.write", "cannot write " + name);
        out.written[name] = Json(*fileSha256(in.runDir / name));
    };
    write("albums.json", albumsText);
    Json coverage = Json::array();
    for (const auto& c : cells)
        for (const auto& [a, t] : c.arms)
            coverage.push(obj({{"album", Json(c.album)}, {"seed", Json(c.seed)}, {"arm", Json(a)}, {"status", t["status"]}}));
    const Keep all = [](const Cell&) { return true; };
    // MG-1136: an arm with no values writes null (listed in secondary.no_source), never 0.
    e31summary::NoSource noSource;
    Json conformance = Json::object();
    for (const auto& a : in.c("ARMS").asArray()) {
        const std::string arm = a.asString();
        const Json relationsPass = noSource.meanOrNull(
            "conformance." + arm + ".relations_pass",
            valuesOf(albumMeans(cells, arm, [](const Json& t) { return get(t, "relations_pass"); }, all)));
        const Json duplicateFlags = noSource.meanOrNull(
            "conformance." + arm + ".duplicate_flags_per_album", valuesOf(albumMeans(cells, arm, [](const Json& t) {
                const Json f = get(t, "duplicate_flags");
                return Json(truthy(f) ? f.asDouble() : 0.0);
            }, all)));
        conformance[arm] = obj({{"relations_pass", relationsPass}, {"duplicate_flags_per_album", duplicateFlags}});
    }
    writeRunJson(in, out, "conformance.json", conformance);
    std::vector<std::string> orderTexts;
    std::map<std::string, std::vector<double>> pctVals;
    for (const auto& c : cells)
        for (const auto& [a, t] : c.arms) {
            if (!(get(t, "status").isString() && t["status"].asString() == "ok")) continue;
            const Json pct = get(t, "order_percentile");
            orderTexts.push_back(ordObj({{"album", leaf(Json(c.album), 2)}, {"seed", leaf(Json(c.seed), 2)},
                                         {"arm", leaf(Json(a), 2)}, {"percentile", leaf(pct, 2)}}, 1));
            if (!pct.isNull()) pctVals[a].push_back(pct.asDouble());
        }
    write("orders.json", ordArr(orderTexts, 0));
    std::vector<double> evals;
    for (const auto& c : cells) {
        const Json& A = *c.arm("A");
        if (A["status"].asString() == "ok") evals.push_back(truthy(get(A, "evaluations")) ? A["evaluations"].asDouble() : 0.0);
    }
    Json relAlbums = Json::array();
    for (const auto& b : briefs)
        if (b.related.size()) relAlbums.push(Json(b.id));
    const Json pctB = noSource.meanOrNull("order_percentile.B_classic_v1", pctVals["B"]);
    const Json pctC = noSource.meanOrNull("order_percentile.C_classic_v1", pctVals["C"]);
    const Json pctA = noSource.meanOrNull("order_percentile.A_chosen", pctVals["A"]);
    const Json evalsA = noSource.meanOrNull("evaluations_used.A", evals);
    Json secondary = obj({{"order_percentile", obj({{"B_classic_v1", pctB}, {"C_classic_v1", pctC}, {"A_chosen", pctA}})},
                          {"conformance", conformance},
                          {"evaluations_used", obj({{"A", evalsA}})},
                          {"b_c_by_construction", Json(true)},
                          {"related_by_construction", obj({{"pairs", related}, {"albums", relAlbums}})},
                          {"diversity", obj({{"status", Json("not_estimable")}, {"margin", in.c("DIVERSITY_MARGIN")},
                                             {"reason", Json("A's songs have no album record readable by the album commands")}})}});
    noSource.writeInto(secondary);
    bool measured = false;
    for (const auto& c : cells)
        for (const auto& [_, t] : c.arms) measured = measured || !linkValue(t).isNull();
    if (!measured) {
        res = obj({{"outcome", Json("not_estimable")}, {"reason", in.c("BLOCKER")}, {"secondary", secondary},
                   {"secondaries", Json::array()}, {"coverage", coverage}, {"limitation", Json(limitation)}});
        return out;
    }
    const Keep unrelated = [](const Cell& c) { return !c.related; };
    {  // raw_table over the unrelated cells
        Json rows = Json::array();
        std::vector<std::string> order;
        for (const auto& c : cells)
            if (!c.related && std::find(order.begin(), order.end(), c.album) == order.end()) order.push_back(c.album);
        for (const auto& album : order) {
            std::vector<std::int64_t> seeds;
            std::map<std::int64_t, Json> va, vb;
            for (const auto& c : cells) {
                if (c.related || c.album != album) continue;
                seeds.push_back(c.seed);
                for (const auto& [arm, dst] : {std::pair<const char*, std::map<std::int64_t, Json>*>{"A", &va}, {"B", &vb}}) {
                    const Json* t = c.arm(arm);
                    if (t && get(*t, "status").isString() && (*t)["status"].asString() == "ok") (*dst)[c.seed] = linkValue(*t);
                }
            }
            rawArmRows(rows, album, "B", seeds, va, vb);
        }
        Json levels = obj({{"aggregation", Json("seed_mean")}, {"zeros", Json("pratt")}, {"exclusions", Json("as_registered")},
                           {"unknown", Json("exclude")}, {"test", Json("wilcoxon")}, {"interval", Json("percentile")}});
        Json doc = obj({{"schema", Json("mg.multiverse.raw/1")}, {"preregistered", levels}, {"skipped", Json::array()},
                        {"reference", Json("B")}, {"rows", rows}});
        const std::string text = pyDumps(doc, 1) + "\n";
        if (!writeBytes(in.runDir / "raw.json", text)) throw EvidenceError(kExitIo, "entry.io.write", "cannot write raw.json");
        out.written["raw.json"] = Json(*fileSha256(in.runDir / "raw.json"));
    }
    const auto p = paired(fallback, cells, "A", "B", linkValue, unrelated);
    const auto sens = paired(fallback, cells, "A", "B", linkValue, all);
    Json secondaries = Json::array();
    const Value contour = [](const Json& t) { return get(get(t, "links"), "contour_over_chance"); };
    for (const auto& [sid, a, b, value] : {std::tuple<const char*, const char*, const char*, Value>{"B-C", "B", "C", linkValue},
                                           {"A-C", "A", "C", linkValue}, {"A-B.contour", "A", "B", contour}}) {
        const auto r = paired(fallback, cells, a, b, value, unrelated);
        Json row = r ? *r : obj({{"p_raw", Json()}, {"n_units", Json(std::int64_t{0})}});
        row["id"] = Json(sid);
        secondaries.push(row);
    }
    {
        Json row = sens ? *sens : obj({{"p_raw", Json()}, {"n_units", Json(std::int64_t{0})}});
        row["id"] = Json("E31.secondary.sensitivity_with_related");
        secondaries.push(row);
    }
    std::int64_t unrelatedBriefs = 0;
    for (const auto& b : briefs) unrelatedBriefs += b.related.size() == 0;
    if (!p || (*p)["n_units"].asInt() < unrelatedBriefs) {
        res = obj({{"outcome", Json("not_estimable")},
                   {"reason", Json("incomplete: " + std::to_string(p ? (*p)["n_units"].asInt() : 0) +
                                   " album briefs observed in both A and B")},
                   {"secondary", secondary}, {"secondaries", secondaries}, {"coverage", coverage}, {"limitation", Json(limitation)}});
        return out;
    }
    const std::int64_t n = (*p)["n_units"].asInt();
    const double mde = xs::mde([n](double e) { return xs::powerWilcoxon(n, e)["power"].asDouble(); }, xs::kPowerTarget, 0.0, 5.0);
    Json primary = *p;
    primary["metric"] = Json("held-out cross-track link rate minus chance, A minus B (album seed mean; albums with a "
                             "related-by-construction pair left out)");
    primary["mde"] = std::isnan(mde) ? Json() : Json(mde);
    primary["mde_note"] = std::isnan(mde) ? Json("power 0.8 not reached for d <= 5 at n = " + std::to_string(n)) : Json();
    primary["excluded_related"] = relAlbums;
    const double est = (*p)["estimate"].asDouble(), pr = (*p)["p_raw"].asDouble();
    const Json& iv = (*p)["interval"];
    std::string outcome = "null";
    if (pr < 0.05 && est > 0) outcome = "support";
    else if (est < 0 && iv.isArray() && iv.size() && iv.asArray()[1].isNumber() && iv.asArray()[1].asDouble() < 0) outcome = "contrary";
    res = obj({{"outcome", Json(outcome)}, {"primary", primary}, {"secondary", secondary}, {"secondaries", secondaries},
               {"coverage", coverage}, {"limitation", Json(limitation)}});
    return out;
}

}  // namespace

EntryDef e31Entry() {
    EntryDef e;
    e.id = "E31";
    e.summary = "album coherence: album loop vs shared bible vs independent songs (MG-788, R6-104; migrated by MG-937)";
    e.constants = constants();
    e.methods = {"wilcoxon_signed_rank", "sign_test (fallback)", "hodges_lehmann", "power_wilcoxon", "mde"};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
