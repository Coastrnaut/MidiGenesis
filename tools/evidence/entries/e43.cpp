// E43 known-groups and graded sensitivity of metrics to their constructs (MG-800, R6-148; migrated by MG-935, Round 7
// M2): the analysis of scripts/experiments/e43/analysis.py up to the R7 rewrite, over recorded studio results.
//
// The step list finds the holdout songs (H; a caller folder or the verified holdout), records one `studio validity
// levels --input SONG --seed S` call per song and seed (H songs, then the main-set songs M; a song stops at its first
// failed seed, as before) and lists the calls in steps.json. This file rebuilds the per-song level records with the
// MG-929 level summary module (the code behind `studio validity levels --summary rho` and `studio lab check-set`),
// writes levels-manifest-h.json, songs.json, metrics.json (and raw.json in a registered run) and returns the result
// the old script returned: the H primary (one-sided exact Wilcoxon, or the sign test under the runner's fallback, of
// the per-song mean direction-signed rho minus 0.8; Hodges-Lehmann shift; MDE), M only when its regenerated level set
// equals the MG-717 frozen manifest, the controls and void rule, agreement and the red-team rows. Every constant below
// is the one source (B1); the deviations keep the old text.
#include "canonjson.h"
#include "entry.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/analysis/level_summary.h"
#include "midigenesis/core/project.h"

#include <cmath>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
namespace lv = mg::analysis::levels;
using mg::Json;

Json strs(std::initializer_list<const char*> v) {
    Json a = Json::array();
    for (const char* s : v) a.push(Json(s));
    return a;
}

Json pair(const char* m, std::int64_t d) {
    Json p = Json::array();
    p.push(Json(m));
    p.push(Json(d));
    return p;
}

// CONSTRUCT_MAP in declaration order: construct -> [[metric, direction], ...]. mg::Json objects are sorted maps, so the
// declaration order (it fixes the summation order of a song value) lives in the level summary module (constructMap);
// research.r7_equiv_e43 checks this table against the old one and the module against its MG-929 goldens.
Json constructMap() {
    Json m = Json::object();
    auto add = [&](const char* c, std::initializer_list<std::pair<const char*, std::int64_t>> rows) {
        Json a = Json::array();
        for (const auto& [metric, d] : rows) a.push(pair(metric, d));
        m[c] = a;
    };
    add("repetition", {{"form.self_similarity_mean", 1}, {"form.repeated_block_coverage", 1}, {"development.novelty_ratio", -1},
                       {"interval.longest_repeat", 1}});
    add("loop_form", {{"form.section_contrast", -1}, {"song.section_contrast", -1}, {"form.self_similarity_mean", 1}});
    add("motif_recurrence", {{"melody.motif_recurrence", 1}, {"form.motif_recurrence", 1}, {"song.hook_recurrence", 1}});
    add("pitch_order", {{"melody.stepwise_ratio", -1}, {"interval.mean_abs", 1}, {"interval.leap_ratio", 1},
                        {"harmony.voice_leading_smoothness", -1}});
    add("onset_regularity", {{"rhythm.meter_coherence", -1}, {"rhythm.metric_accent_alignment", -1},
                             {"rhythm.groove_consistency", -1}, {"expression.microtiming", 1}});
    add("chord_fit", {{"harmony.chord_tone_ratio", -1}, {"harmony.chord_tone_duration", -1}, {"song.melody_chord_tone_time", -1}});
    add("register_separation", {{"arrangement.register_collisions", 1}, {"arrangement.role_separation", -1}, {"voice.crossing_rate", 1}});
    add("dynamics", {{"expression.velocity_range", -1}, {"expressive.dynamic_range", -1}});
    add("density", {{"rhythm.onset_entropy", 1}, {"pitch.repeated_ratio", 1}, {"rhythm.ioi_median", -1}});
    return m;
}

std::vector<std::string> deviations() {
    return {
        "E43 method note: the construct-to-metric map is declared in this analysis (CONSTRUCT_MAP) before any run; no "
        "R6-006 file holds it. The runner's scripts hash freezes it.",
        "E43 method note: RT-C15-2 and RT-C16-1 have no studio command on this build and are recorded not_estimable.",
        "E43 method note: per-metric permutation p is the sign-flip test of the per-song signed rhos (shuffled levels make "
        "a song's rho symmetric about 0).",
    };
}

std::vector<Constant> constants() {
    Json seeds = Json::array();
    for (auto s : lv::kSeeds) seeds.push(Json(static_cast<std::int64_t>(s)));
    Json levels = Json::array();
    for (int l = 0; l < lv::kLevels; ++l) levels.push(Json(std::int64_t{l}));
    Json redteam = Json::object();
    redteam["RT-C15-2"] = Json("no studio command applies the shipped self-calibrated recurrence bands to planted levels");
    redteam["RT-C16-1"] = Json("no studio command scores cross-part metrics on shuffled part pairings");
    return {
        {"SEEDS", seeds, true},
        {"LEVELS", levels, false},
        {"CONSTRUCTS", Json(), true},  // null = every construct the planting library reports
        {"MAX_SONGS", Json(), true},   // null = every song of a stratum (a dry run bounds it)
        {"THRESHOLD", Json(lv::kThreshold), false},
        {"RESAMPLES", Json(std::int64_t{lv::kResamples}), true},
        {"MAIN_SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"LEVELS_MANIFEST", Json("tests/r6/metamorphic/levels/manifest.json"), false},
        {"LEVELS_FROZEN", Json("tests/r6/metamorphic/levels/frozen.json"), false},
        {"CONTROLS", strs({"control.constant", "control.random"}), false},
        {"CONSTRUCT_MAP", constructMap(), false},
        {"REDTEAM", redteam, false},
    };
}

// stats._clean / the old `clean`: non-finite numbers become null, everywhere in a result.
Json clean(const Json& v) {
    if (v.type() == Json::Type::Double) return std::isfinite(v.asDouble()) ? v : Json();
    if (v.isArray()) {
        Json a = Json::array();
        for (const auto& x : v.asArray()) a.push(clean(x));
        return a;
    }
    if (v.isObject()) {
        Json o = Json::object();
        for (const auto& [k, x] : v.asObject()) o[k] = clean(x);
        return o;
    }
    return v;
}

Json obj(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}

std::optional<std::string> readFile(const fs::path& p) { return readBytes(p); }

// freeze_check: (matches, detail) of the regenerated M level set against the MG-717 frozen manifest.
std::pair<bool, Json> freezeCheck(const fs::path& root, const EntryInput& in, const Json& regenerated) {
    const auto raw = readFile(root / pathFromUtf8(in.c("LEVELS_MANIFEST").asString()));
    const auto frozenText = readFile(root / pathFromUtf8(in.c("LEVELS_FROZEN").asString()));
    std::optional<Json> frozenDoc;
    if (frozenText) frozenDoc = parseJson(*frozenText);
    if (!raw || !frozenDoc || !frozenDoc->isObject() || !frozenDoc->contains("manifest_sha256"))
        return {false, obj({{"reason", Json("frozen level-set manifest unreadable")}})};
    const Json frozen = (*frozenDoc)["manifest_sha256"];
    if (!frozen.isString() || mg::sha256Hex(*raw) != frozen.asString())
        return {false, obj({{"reason", Json("manifest.json differs from frozen.json manifest_sha256")}})};
    const auto man = parseJson(*raw);
    if (!man || !man->isObject() || !(*man)["entries"].isArray())
        throw EvidenceError(kExitValidation, "entry.validation.levels_manifest",
                            "the frozen level-set manifest has no entries list (the old analysis raised here)");
    std::map<std::pair<std::string, std::string>, Json> want;
    for (const auto& e : (*man)["entries"].asArray())
        want[{e["song_id"].isString() ? e["song_id"].asString() : e["song_id"].dump(),
              e["construct"].isString() ? e["construct"].asString() : e["construct"].dump()}] = e["outputs_sha256"];
    Json differing = Json::array(), first = Json::array();
    std::int64_t nDiff = 0;
    const auto& entries = regenerated["entries"].asArray();
    for (const auto& e : entries) {
        const auto it = want.find({e["song_id"].asString(), e["construct"].asString()});
        if (it == want.end() || it->second.dump() != e["outputs_sha256"].dump()) {
            if (nDiff < 20) first.push(Json(e["song_id"].asString() + "/" + e["construct"].asString()));
            ++nDiff;
        }
    }
    const bool matches = nDiff == 0 && !entries.empty();
    return {matches, obj({{"frozen_sha256", frozen}, {"compared", Json(static_cast<std::int64_t>(entries.size()))},
                          {"differing", Json(nDiff)}, {"differing_entries", first}})};
}

// cluster_minimum: validated_methods.json cluster_bootstrap_ci min_clusters (12 when unreadable or absent).
int clusterMinimum(const fs::path& root) {
    const auto text = readFile(root / "scripts/experiments/validated_methods.json");
    if (!text) return 12;
    const auto doc = parseJson(*text);
    if (!doc || !doc->isObject() || !(*doc)["methods"].isObject() || !(*doc)["methods"].contains("cluster_bootstrap_ci"))
        return 12;
    const Json row = (*doc)["methods"]["cluster_bootstrap_ci"];
    if (!row.isObject()) return 12;  // Python: AttributeError is not caught; a non-object row is a malformed file
    const Json v = row["min_clusters"];
    if (v.isNull() || (v.isBool() && !v.asBool())) return 12;  // `.get(...) or 12`
    if (v.isInt()) return v.asInt() == 0 ? 12 : static_cast<int>(v.asInt());
    if (v.type() == Json::Type::Double) return v.asDouble() == 0.0 ? 12 : static_cast<int>(std::trunc(v.asDouble()));
    if (v.isBool()) return 1;
    if (v.isString()) {
        try {
            std::size_t used = 0;
            const int n = std::stoi(v.asString(), &used);
            return used == v.asString().size() ? n : 12;
        } catch (...) {
            return 12;
        }
    }
    return 12;
}

// The `result` of a recorded `validity levels` envelope, every key the analysis reads checked (condition 10; emitter
// src/cli/studio/studio_validity.cpp: levels/pieces/song at 378-380, piece keys in the output schema at 516, label keys of
// the planting label read at 330-337).
const Json& levelsResult(const Json& env, const std::string& file) {
    const Json& res = needObject(env, "result", "", file);
    needArray(res, "levels", "result", file);
    needObject(res, "song", "result", file);
    for (const auto& piece : needArray(res, "pieces", "result", file).asArray()) {
        needString(piece, "construct", "result.pieces[]", file);
        need(piece, "level", "result.pieces[]", file);
        need(piece, "status", "result.pieces[]", file);
        need(piece, "piece_sha256", "result.pieces[]", file);
        const Json& lab = needObject(piece, "label", "result.pieces[]", file);
        for (const char* k : {"output_sha256", "eligible", "planted"}) need(lab, k, "result.pieces[].label", file);
    }
    return res;
}

struct Stratum {
    lv::Records recs;
    Json excluded = Json::array();
};

Stratum readStratum(const EntryInput& in, EntryOutput& out, const std::string& name, const Json& songs) {
    Stratum s;
    for (const auto& song : songs.asArray()) {
        const std::string id = needString(song, "song", "strata." + name + "[]", "steps.json").asString();
        lv::SongRecord& rec = s.recs[id];
        for (const auto& call : needArray(song, "calls", "strata." + name + "[]", "steps.json").asArray()) {
            const auto seed = static_cast<std::uint64_t>(need(call, "seed", "calls[]", "steps.json").asInt());
            const std::string status = needString(call, "status", "calls[]", "steps.json").asString();
            if (status != "ok") {
                Json x = obj({{"id", Json(name + ":" + id)}, {"seed", Json(static_cast<std::int64_t>(seed))},
                              {"reason", Json(status)}});
                s.excluded.push(x);
                lv::addResult(rec, id, seed, status, Json());
                break;
            }
            const auto env = in.recorded->envelopeOfCall(need(call, "call", "calls[]", "steps.json").asInt());
            if (!env.refused.empty() || !env.envelope) {
                const std::string reason = env.refused.empty() ? "recorded.no_envelope" : env.refused;
                out.technicalFailures.push(technicalFailure(env.path, reason));
                Json e = Json::object();
                e["unit"] = Json(name + ":" + id + ":" + std::to_string(seed));
                e["reason"] = Json("recorded input " + reason);
                out.exclusions.push(e);
                s.excluded.push(obj({{"id", Json(name + ":" + id)}, {"seed", Json(static_cast<std::int64_t>(seed))},
                                     {"reason", Json("excluded")}}));
                lv::addResult(rec, id, seed, "excluded", Json());
                break;
            }
            lv::addResult(rec, id, seed, "ok", levelsResult(*env.envelope, env.path));
        }
    }
    return s;
}

// stats.raw_row and write_raw_table (C13) for the H song values: no seed key, aggregation skipped; written with
// write_bytes (no newline translation) and allow_nan=False.
void writeRawTable(const EntryInput& in, EntryOutput& out, const Json& hRows) {
    Json rows = Json::array();
    for (const auto& r : hRows.asArray()) {
        const std::string st = r["status"].asString();
        const bool ok = st == "ok" || st == "inapplicable";
        Json vals = Json::object();
        const Json& v = r["value"];
        vals["threshold_0.8"] = ok && v.isNumber() && std::isfinite(v.asDouble()) ? v : Json();
        rows.push(obj({{"unit", r["song"]}, {"status", Json(ok ? "ok" : "technical_failure")}, {"values", vals}}));
    }
    Json pre = obj({{"aggregation", Json("seed_mean")}, {"zeros", Json("pratt")}, {"exclusions", Json("as_registered")},
                    {"unknown", Json("exclude")}, {"test", Json("wilcoxon")}, {"interval", Json("percentile")}});
    Json doc = obj({{"schema", Json("mg.multiverse.raw/1")}, {"preregistered", pre}, {"skipped", strs({"aggregation"})},
                    {"reference", Json("threshold_0.8")}, {"rows", rows}});
    const std::string text = pyDumps(doc, 1) + "\n";
    if (!writeBytes(in.runDir / "raw.json", text)) throw EvidenceError(kExitIo, "entry.io.write", "cannot write raw.json");
    out.written["raw.json"] = Json(mg::sha256Hex(text));
}

std::int64_t count(const Json& a) { return static_cast<std::int64_t>(a.asArray().size()); }

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    const Json& ctx = needObject(in.steps, "context", "", "steps.json");
    if (ctx.contains("holdout_problem") && ctx["holdout_problem"].isString()) {
        const Json problem = ctx["holdout_problem"];
        Json cov = Json::array();
        cov.push(obj({{"stratum", Json("H")}, {"status", problem}}));
        out.result = obj({{"outcome", Json("not_estimable")}, {"reason", problem}, {"coverage", cov}});
        return out;
    }
    const fs::path root = (in.runDir / pathFromUtf8(needString(ctx, "root", "context", "steps.json").asString())).lexically_normal();
    const bool fallback = ctx["fallback_active"].isBool() && ctx["fallback_active"].asBool();
    const bool ofRecord = ctx["mode"].isString() && ctx["mode"].asString() == "registered";
    lv::Options opt;
    opt.seeds.clear();
    for (const auto& s : in.c("SEEDS").asArray()) opt.seeds.push_back(static_cast<std::uint64_t>(s.asInt()));
    opt.resamples = static_cast<int>(in.c("RESAMPLES").asInt());
    std::vector<std::int64_t> counts;
    opt.clusterCounts = &counts;
    const double threshold = in.c("THRESHOLD").asDouble();

    const Json& strata = needObject(in.steps, "strata", "", "steps.json");
    const Stratum h = readStratum(in, out, "H", needArray(strata, "H", "strata", "steps.json"));
    const Stratum m = readStratum(in, out, "M", needArray(strata, "M", "strata", "steps.json"));
    const Json hRows = lv::songRows("H", h.recs), mRows = lv::songRows("M", m.recs);
    const Json hManifest = lv::levelManifest(h.recs, opt);
    writeRunJson(in, out, "levels-manifest-h.json", hManifest);
    const std::string hManifestSha = mg::sha256Hex(pyDumps(hManifest, 1));
    const auto [matches, levelSet] = freezeCheck(root, in, lv::levelManifest(m.recs, opt));
    const int minClusters = clusterMinimum(root);
    Json metrics = lv::metricRows("H", h.recs, minClusters, opt);
    const std::string mStatus = matches ? "ok" : "not_estimable: level_set_mismatch";
    if (matches) {
        const Json mMetrics = lv::metricRows("M", m.recs, minClusters, opt);  // named: no range-for over a temporary's member
        for (const auto& r : mMetrics.asArray()) metrics.push(r);
    }
    Json songs = Json::array();
    for (const auto& r : hRows.asArray()) songs.push(r);
    for (const auto& r : mRows.asArray()) songs.push(r);
    writeRunJson(in, out, "songs.json", clean(songs));
    if (ofRecord) writeRawTable(in, out, hRows);
    writeRunJson(in, out, "metrics.json", clean(metrics));
    for (auto n : counts) out.clusterBootstraps.push(Json(n));

    auto summary = [&](const char* stratum) {
        std::map<std::string, std::int64_t> c = {{"holds", 0}, {"fails", 0}, {"undetermined", 0}, {"not_estimable", 0}};
        for (const auto& r : metrics.asArray())
            if (r["stratum"].asString() == stratum && !r["control"].asBool()) ++c[r["verdict"].asString()];
        Json o = Json::object();
        for (const auto& [k, n] : c) o[k] = Json(n);
        return o;
    };
    std::map<std::pair<std::string, std::string>, std::string> byM;
    for (const auto& r : metrics.asArray())
        if (r["stratum"].asString() == "M" && !r["control"].asBool())
            byM[{r["construct"].asString(), r["metric"].asString()}] = r["verdict"].asString();
    std::int64_t same = 0, agree = 0;
    Json controls = Json::array(), held = Json::array();
    for (const auto& r : metrics.asArray()) {
        if (r["control"].asBool()) {
            Json c = Json::object();
            for (const char* k : {"stratum", "construct", "metric", "verdict", "median_song_rho"}) c[k] = r[k];
            controls.push(c);
            if (r["verdict"].asString() == "holds") held.push(c);
            continue;
        }
        if (r["stratum"].asString() != "H") continue;
        const auto it = byM.find({r["construct"].asString(), r["metric"].asString()});
        if (it == byM.end()) continue;
        ++same;
        agree += it->second == r["verdict"].asString();
    }
    Json hStratum = obj({{"status", Json("ok")}, {"songs", Json(count(hRows))}, {"verdicts", summary("H")}});
    Json mStratum = obj({{"status", Json(mStatus)}, {"songs", Json(count(mRows))}, {"verdicts", matches ? summary("M") : Json()}});
    Json ls = levelSet;
    ls["regenerated_matches"] = Json(matches);
    Json redteam = Json::object();
    for (const auto& [k, v] : in.c("REDTEAM").asObject()) redteam[k] = Json("not_estimable: " + v.asString());
    Json excluded = Json::array();
    for (const auto& x : h.excluded.asArray()) excluded.push(x);
    for (const auto& x : m.excluded.asArray()) excluded.push(x);
    Json devs = Json::array();
    for (const auto& d : deviations()) devs.push(Json(d));
    Json secondary = obj({{"strata", obj({{"H", hStratum}, {"M", mStratum}})}, {"level_set", ls},
                          {"h_manifest_sha256", Json(hManifestSha)},
                          {"agreement", obj({{"pairs", Json(same)}, {"same_verdict", Json(agree)},
                                             {"share", same ? Json(static_cast<double>(agree) / static_cast<double>(same)) : Json()}})},
                          {"controls", controls}, {"construct_map", in.c("CONSTRUCT_MAP")}, {"redteam", redteam},
                          {"excluded", excluded}, {"deviations", devs}});
    Json coverage = Json::array();
    for (const auto& r : songs.asArray())
        coverage.push(obj({{"id", Json(r["stratum"].asString() + ":" + r["song"].asString())}, {"status", r["status"]}}));
    if (!held.asArray().empty()) {
        std::string names;
        for (const auto& c : held.asArray())
            names += (names.empty() ? "" : ", ") + c["stratum"].asString() + " " + c["construct"].asString() + "/" +
                     c["metric"].asString();
        out.result = clean(obj({{"outcome", Json("not_estimable")}, {"coverage", coverage}, {"secondary", secondary},
                                {"reason", Json("void: control metric(s) met the monotonicity rule: " + names)}}));
        return out;
    }
    std::vector<double> d;
    for (const auto& r : hRows.asArray())
        if (!r["value"].isNull()) d.push_back(r["value"].asDouble());
    if (d.size() < 2) {
        out.result = clean(obj({{"outcome", Json("not_estimable")}, {"coverage", coverage}, {"secondary", secondary},
                                {"reason", Json(std::to_string(d.size()) + " holdout song value(s) left after exclusions; 2 needed")}}));
        return out;
    }
    const Json t = fallback ? xs::signTest(d) : xs::wilcoxonSignedRank(d);
    const double p = t["p_greater"].asDouble(), pLess = t["p_less"].asDouble();
    const Json hl = xs::hodgesLehmann(d, opt.resamples);
    const auto n = static_cast<std::int64_t>(d.size());
    const double mdeV = xs::mde([n](double e) { return xs::powerWilcoxon(n, e)["power"].asDouble(); }, xs::kPowerTarget, 0.0, 5.0);
    Json values = Json::array();
    for (double x : d) values.push(Json(x));
    Json primary = obj({{"metric", Json("per holdout song: mean direction-signed Spearman rho of the construct-declared "
                                        "metrics minus 0.8; one-sided test that the song values exceed 0, Hodges-Lehmann shift")},
                        {"stratum", Json("H")}, {"estimate", hl["estimate"]}, {"interval", hl["interval"]},
                        {"interval_method", hl["method"]}, {"p_raw", Json(p)},
                        {"method", Json(fallback ? "sign_test" : "wilcoxon_signed_rank_exact")}, {"n_units", Json(n)},
                        {"zeros", hl["zeros"]}, {"song_values", values},
                        {"mde", Json(std::isnan(mdeV) ? 5.0 : mdeV)},
                        {"mde_note", std::isnan(mdeV) ? Json("power 0.8 not reached for d <= 5 at n = " + std::to_string(n) +
                                                             "; the value is the bound")
                                                      : Json()},
                        {"mde_unit", Json("standardised paired effect d")}, {"threshold", Json(threshold)}});
    const double est = hl["estimate"].isNumber() ? hl["estimate"].asDouble() : std::nan("");
    Json res = obj({{"primary", primary}, {"secondary", secondary}, {"coverage", coverage}});
    if (p < 0.05 && est > 0) {
        res["outcome"] = Json("support");
    } else if (pLess < 0.05 && est < 0) {
        res["outcome"] = Json("contrary");
        res["reason"] = Json("song values below the threshold: one-sided p (below) = " + xs::pyFormatG(pLess, 4));
    } else {
        res["outcome"] = Json("null");
    }
    out.result = clean(res);
    return out;
}

}  // namespace

EntryDef e43Entry() {
    EntryDef e;
    e.id = "E43";
    e.summary = "known-groups and graded sensitivity of metrics to their constructs (MG-800, R6-148; migrated by MG-935)";
    e.constants = constants();
    e.methods = {"spearman", "percentile_bootstrap_ci", "cluster_bootstrap_ci", "permutation_test", "bh",
                 "auc_mann_whitney", "cliffs_delta", "wilcoxon_signed_rank_exact", "sign_test (fallback)",
                 "hodges_lehmann", "power_wilcoxon", "mde"};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
