// MG-932 (Round 7 M1): E17 seam baseline (MG-785, R6-055) as an entry analysis of mg_evidence. Port of
// scripts/experiments/e17/analysis.py (the old analysis at the oracle revision): `realise` (one record from the
// recorded snapshot and analyze envelopes plus the kept SMF), `boundary_rows`, `density`, `seed_values`, `song_table`,
// `primary_block`, `grade`, `defined_only`, `bounds`, `secondaries`, `strata_block`, `raw_table`, `overlap_block`,
// `plan_scan` (transition_engines, plan_engines), `variant_set`, `exploratory`, `manipulation_check`, `studio_route`
// and `analyze`. The step list (scripts/experiments/e17/analysis.py) makes the old studio calls in the old order.
//
// Reversible decisions (slot-7, 2026-12-07; recorded in the commit, ROSTER and specs/932 notes):
//  R1. The per-realisation record (FR-003 fields) is computed inside `entry analyze` from the recorded envelopes and the
//      kept SMF named in steps.json, not by a separate `entry step --step record` call after each realisation: the
//      record is never written to a run file by the old script, so a per-call step command would only add calls. The
//      SMF is checked against the snapshot envelope's `output.sha256` (a mismatch is a technical-failure record and the
//      unit is treated as not realised; the old script read whatever file was there).
//  R2. Two `entry step` names are needed because the old call plan depends on analysis state: `route` (the
//      MG-891 route from the recorded `--help` call: missing commands and the melody-only engine mode) and `scored`
//      (after the original realisations: whether the analysis goes on past the m4a / notes / sep/1 refusals, the scored
//      songs and the exploratory variant plans by name). Both are pure functions of the recorded inputs; analyze
//      recomputes them and is the only source of the result.
//  R3. The MG-921 seam-table core (src/analysis/seam_table.cpp) takes Compositions, not envelopes; its row and seed
//      helpers are file-local. The row, density and seed-value logic below is the same port over the recorded seam
//      report (same smf_view.h reader and CPython sum), and the record matches `studio lab seam-table` for the same
//      plan, seed and mode on the fields both have (cross-check test T015); seam_table.cpp is not edited.
//  R4. A malformed kept SMF made the old `smf.read` raise (runner not_run); here it is exit 5
//      `entry.validation.smf` (same unit class: the run, condition 5).
#include "canonjson.h"
#include "entry.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/analysis/py_sum.h"
#include "midigenesis/analysis/smf_view.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;

constexpr const char* kNoMg766Check = "no transition-off mode and no transition_counts on this build";
// The catalogue moved (MG-1112). The result and the constants keep the recorded old name, so a re-run still matches the
// committed record; planScan() reads the new place first and then the old one (recorded roots hold the old one).
constexpr const char* kCatalog = "docs/lab/reference/catalog/strategies.md";
constexpr const char* kCatalogFile = "tests/resources/generated/reference/catalog/strategies.md";
constexpr const char* kVariantDir = "docs/lab/round6/e17-transition-variants";
constexpr const char* kVariantSetSha256 = "aa7fac016fe0e09b1eac2cf5f9847139bfc8ceca3f81ba54dc7b604630db585c";
constexpr const char* kHlMethod = "hodges_lehmann + percentile_bootstrap_ci (10000, seed 20261203)";
const char* const kModes[] = {"default", "boundary-aware"};
const char* const kSecondaries[] = {"pitch_jump_semitones", "density_step_signed", "density_step_abs", "harmonic_continuity"};

Json strs(std::initializer_list<const char*> v) {
    Json a = Json::array();
    for (const char* s : v) a.push(Json(s));
    return a;
}
Json strArray(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}
const mg::JsonArray& arr(const Json& v) {
    static const mg::JsonArray empty;
    return v.isArray() ? v.asArray() : empty;
}
bool isNum(const Json& v) { return v.isNumber() && !v.isBool(); }
double num(const Json& v) { return v.isBool() ? (v.asBool() ? 1.0 : 0.0) : v.asDouble(); }
Json optNum(const std::optional<double>& v) { return v ? Json(*v) : Json(); }
bool startsWith(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
std::string pyRepr(const std::vector<std::string>& v) { return xs::pyReprJson(strArray(v)); }

std::vector<Constant> constants() {
    Json seeds = Json::array();
    for (std::int64_t s = 20261203; s <= 20261207; ++s) seeds.push(Json(s));
    Json pairs = Json::array();
    pairs.push(strs({"main-02", "main-03"}));
    pairs.push(strs({"main-13", "main-15"}));
    Json byc = Json::object();
    byc["seam.closing_tonic"] = Json("boundary-aware arm (MG-760 places closing tones); not an E17 metric");
    byc["seam.closing_long_note"] = Json("boundary-aware arm (MG-760 places long final notes); not an E17 metric");
    return {
        {"SEEDS", seeds, true},
        {"MODES", strs({"default", "boundary-aware"}), false},
        {"HITS", strs({"PAC", "IAC", "HC"}), false},
        {"PAIRS", pairs, false},
        {"VARIANT_DIR", Json(kVariantDir), false},
        {"VARIANT_SET_SHA256", Json(kVariantSetSha256), true},  // test mode only (planted variant folders)
        {"ALPHA", Json(0.05), false},
        {"MARGIN", Json(0.05), false},
        {"DEFINABILITY_SHIFT", Json(0.10), false},
        {"MDE", Json(0.55), false},
        {"GLOBAL_OPTIONS", strs({"input", "seed"}), false},
        {"SNAPSHOT_PARAMS", strs({"engine_mode", "out", "humanize", "groove"}), false},
        {"ANALYZE_PARAMS", strs({"all", "engine_mode", "humanize", "groove"}), false},
        {"SECONDARIES", strs({"pitch_jump_semitones", "density_step_signed", "density_step_abs", "harmonic_continuity"}), false},
        {"CATALOG", Json(kCatalog), false},
        {"NO_MG766_CHECK", Json(kNoMg766Check), false},
        {"BY_CONSTRUCTION", byc, false},
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},  // new: the old analyze() literal, for the step list
    };
}

// The old module has no DEVIATIONS list; its method notes are the docstring rulings. The runner writes these to
// deviations.md before the analysis, as `entry describe` lists them (none: the old E17 run wrote none).
std::vector<std::string> deviations() { return {}; }

// e17 `find`: the first value stored under `key` anywhere in an envelope (depth first, keys in the studio's sorted
// order, which is the order json.loads keeps for studio output), skipping null; nullptr when none. Used only for the
// optional keys (transition_counts, warnings), whose old default it keeps exactly.
const Json* pyFind(const Json& obj, const std::string& key) {
    if (obj.isObject()) {
        if (obj.contains(key)) return &obj[key];
        for (const auto& [k, v] : obj.asObject())
            if (const Json* got = pyFind(v, key); got && !got->isNull()) return got;
        return nullptr;
    }
    if (obj.isArray())
        for (const auto& v : obj.asArray())
            if (const Json* got = pyFind(v, key); got && !got->isNull()) return got;
    return nullptr;
}

// ------------------------------------------------------------------------------------------------ one realisation
struct Row {
    Json index, sectionAfter, subtype;
    std::int64_t hit = 0;
    bool defined = false;
    std::optional<double> pj, hc, dss, dsa;
    std::optional<double> get(const std::string& k) const {
        if (k == "pitch_jump_semitones") return pj;
        if (k == "harmonic_continuity") return hc;
        if (k == "density_step_signed") return dss;
        return dsa;
    }
};

struct Rec {
    std::string unit;
    std::optional<std::string> smfSha;
    bool assertOk = false, smfNotesMatch = false, identitySame = false, sep1 = false, transitionFallback = false;
    Json overlap;  // int or null
    std::string identityCheck;
    Json scope, defaultScope;
    std::vector<Row> boundaries;
    std::map<std::string, double> metrics;
    std::optional<std::vector<std::pair<std::string, Json>>> transitionCounts;  // null when absent or {}
    std::vector<std::pair<std::string, Json>> trackNotes;  // name -> notes_sha256 in track order
    std::vector<std::string> densityProblems;
    std::optional<bool> mg766Differs;
    Json mg766Reason;
};

struct Key {
    std::string song;
    std::int64_t seed;
    std::string mode;
    bool operator<(const Key& o) const { return std::tie(song, seed, mode) < std::tie(o.song, o.seed, o.mode); }
};

// A set of realisations in the old insertion order (songs x seeds x modes); nullopt = technical failure.
struct Records {
    std::vector<Key> order;
    std::map<Key, std::optional<Rec>> by;
    const Rec* get(const std::string& s, std::int64_t sd, const std::string& m) const {
        const auto it = by.find({s, sd, m});
        return it != by.end() && it->second ? &*it->second : nullptr;
    }
};

// e17 `realisation_ok` over the required `result.realisation` of a recorded envelope.
bool realisationOk(const Json& r, std::int64_t seed, bool needUnhumanised) {
    bool ok = xs::pyStr(r["seed"]) == std::to_string(seed);
    if (needUnhumanised) {
        const Json& h = r["humanize"];
        const Json& g = r["groove"];
        ok = ok && ((h.isBool() && !h.asBool()) || (h.isString() && h.asString() == "off")) &&
             ((g.isNumber() || g.isBool()) && num(g) == 0.0);
    }
    return ok;
}

struct Reader {
    const EntryInput& in;
    EntryOutput& out;
    const fs::path root;

    // The recorded envelope of a call (exit 0 and an envelope required: the step list lists only successful calls);
    // a refused read is a technical-failure record and the unit is not realised.
    std::optional<Json> env(std::int64_t call, std::string& path) {
        const auto e = in.recorded->envelopeOfCall(call);
        path = e.path;
        if (!e.refused.empty()) {
            out.technicalFailures.push(technicalFailure(e.path, e.refused));
            return std::nullopt;
        }
        if (!e.envelope || !e.exit.isInt() || e.exit.asInt() != 0)
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "steps.json lists " + e.path + " as a realised call but it has no exit-0 envelope");
        return e.envelope;
    }

    std::vector<Row> boundaryRows(const Json& seams, const std::string& smfBytes, const std::string& file,
                                  std::vector<std::string>& problems) {
        std::optional<mg::analysis::smfview::SmfView> view;
        if (!smfBytes.empty()) {
            auto r = mg::analysis::smfview::readSmf(smfBytes);
            if (!r.ok()) throw EvidenceError(kExitValidation, "entry.validation.smf", "kept SMF is not readable: " + file);
            view = r.value();
        }
        std::vector<Row> rows;
        for (const auto& b : needArray(seams, "boundaries", "result.seams", file).asArray()) {
            const Json& values = needObject(b, "values", "result.seams.boundaries[]", file);
            const Json& sub = need(b, "cadence_subtype", "result.seams.boundaries[]", file);
            Row row;
            row.index = need(b, "index", "result.seams.boundaries[]", file);
            row.sectionAfter = need(b, "section_after", "result.seams.boundaries[]", file);
            row.subtype = sub;
            row.hit = sub.isString() && (sub.asString() == "PAC" || sub.asString() == "IAC" || sub.asString() == "HC");
            row.defined = !sub.isNull();
            const Json& pj = need(values, "seam.pitch_jump", "result.seams.boundaries[].values", file);
            const Json& hc = need(values, "seam.harmonic_continuity", "result.seams.boundaries[].values", file);
            if (isNum(pj)) row.pj = num(pj);
            if (isNum(hc)) row.hc = num(hc);
            const Json& tick = need(b, "tick", "result.seams.boundaries[]", file);
            if (view && tick.isInt()) {
                double ab[2];
                const long long ts[2] = {tick.asInt(), tick.asInt() - 1};
                for (int k = 0; k < 2; ++k) {
                    const auto [start, length] = mg::analysis::smfview::barOf(std::max(ts[k], 0LL), view->ppq, view->metres);
                    long long n = 0;
                    for (const auto& nt : view->notes)
                        if (nt.duration > 0 && start <= nt.onset && nt.onset < start + length) ++n;
                    ab[k] = static_cast<double>(n) / (static_cast<double>(length) / static_cast<double>(view->ppq));
                }
                const double a = ab[0], bb = ab[1], mx = std::max(a, bb);
                const std::optional<double> rel = mx > 0 ? std::optional<double>(std::fabs(a - bb) / mx) : std::nullopt;
                const Json& reported = need(values, "seam.density_step", "result.seams.boundaries[].values", file);
                if (!reported.isNull() && (!rel || std::fabs(*rel - num(reported)) > 1e-9)) {
                    problems.push_back("boundary " + xs::pyStr(row.index) + ": density from the SMF " +
                                       (rel ? xs::pyRepr(*rel) : std::string("None")) + " != reported " + xs::pyStr(reported));
                } else {
                    row.dss = a - bb;
                    row.dsa = std::fabs(a - bb);
                }
            }
            rows.push_back(std::move(row));
        }
        return rows;
    }

    // e17 `realise` over the recorded calls of one unit; nullopt when the step list excluded it (calls null) or a
    // recorded read was refused.
    std::optional<Rec> realise(const Json& u, const std::string& melodyOnly) {
        Rec rec;
        const std::string song = u["song"].asString(), mode = u["mode"].asString(), set = u["set"].asString();
        const std::int64_t seed = u["seed"].asInt();
        rec.unit = set + "/" + song + "/s" + std::to_string(seed) + "/" + mode;
        if (!u["calls"].isArray()) return std::nullopt;
        std::string p0, p1, p2;
        const auto e0 = env(u["calls"].asArray()[0].asInt(), p0);
        const auto e1 = env(u["calls"].asArray()[1].asInt(), p1);
        const auto e2 = env(u["calls"].asArray()[2].asInt(), p2);
        if (!e0 || !e1 || !e2) return std::nullopt;
        const Json& r0 = needObject(*e0, "result", "", p0);
        const Json& r1 = needObject(*e1, "result", "", p1);
        const Json& r2 = needObject(*e2, "result", "", p2);
        const Json& real0 = needObject(r0, "realisation", "result", p0);
        const Json& real1 = needObject(r1, "realisation", "result", p1);
        const Json& real2 = needObject(r2, "realisation", "result", p2);
        for (const auto& [r, f] : {std::pair<const Json*, const std::string*>{&real0, &p0}, {&real1, &p1}, {&real2, &p2}})
            for (const char* k : {"seed", "humanize", "groove", "notes_sha256", "source"}) need(*r, k, "result.realisation", *f);
        const Json& output = needObject(r0, "output", "result", p0);
        rec.overlap = need(output, "overlap_rewrites", "result.output", p0);
        const std::string wantSha = needString(output, "sha256", "result.output", p0).asString();

        std::string smfBytes;
        const fs::path smfPath = in.runDir / pathFromUtf8(u["smf"].asString());
        if (const auto b = readBytes(smfPath)) {
            if (sha256(*b) != wantSha) {  // R1
                out.technicalFailures.push(technicalFailure(u["smf"].asString(), "kept_smf.hash_mismatch"));
                return std::nullopt;
            }
            smfBytes = *b;
        }
        const Json& seams = needObject(r1, "seams", "result", p1);
        const Json& seamsDefault = needObject(r2, "seams", "result", p2);
        const Json& scored = needObject(seams, "scored_notes", "result.seams", p1);
        const Json& scoredDefault = needObject(seamsDefault, "scored_notes", "result.seams", p2);
        const Json& tracks = needArray(scored, "tracks", "result.seams.scored_notes", p1);
        const Json& tracksDefault = needArray(scoredDefault, "tracks", "result.seams.scored_notes", p2);
        const Json& notes = need(scored, "notes_sha256", "result.seams.scored_notes", p1);
        const Json& snapNotes = real0["notes_sha256"];
        const bool byConstruction = realisationOk(real2, seed, true) && real2["source"].isString() &&
                                    real2["source"].asString() == "mgl_plan";
        std::vector<Json> ids, idsDefault;
        for (const auto& t : tracks.asArray()) ids.push_back(need(t, "identity_sha256", "result.seams.scored_notes.tracks[]", p1));
        for (const auto& t : tracksDefault.asArray())
            idsDefault.push_back(need(t, "identity_sha256", "result.seams.scored_notes.tracks[]", p2));
        rec.identitySame = ids == idsDefault && !tracks.asArray().empty();
        const bool hasNotes = notes.isString() && !notes.asString().empty();
        rec.smfSha = smfBytes.empty() ? std::nullopt : std::optional<std::string>(sha256(smfBytes));
        rec.assertOk = realisationOk(real0, seed, true) && realisationOk(real1, seed, true) &&
                       realisationOk(real2, seed, false) && hasNotes;
        rec.smfNotesMatch = hasNotes && snapNotes == notes;
        rec.identityCheck = byConstruction && rec.identitySame ? "holds by construction" : "computed";
        rec.scope = need(seams, "cadence_scope", "result.seams", p1);
        rec.defaultScope = need(seamsDefault, "cadence_scope", "result.seams", p2);
        // sep1_of (chore C29): neither name present -> the old KeyError; here exit 5 (condition 5, same class)
        if (!seams.contains("cadence_voice_separation") && !seams.contains("voice_separation"))
            throw EvidenceError(kExitValidation, "entry.validation.missing_key",
                                "required key result.seams.cadence_voice_separation missing in " + p1);
        const Json& flags = need(seams, "cadence_scope_flags", "result.seams", p1);
        for (const char* k : {"cadence_voice_separation", "voice_separation"})
            if (seams.contains(k) && seams[k].isString() && seams[k].asString() == "sep/1") rec.sep1 = true;
        if (flags.isArray())
            for (const auto& f : flags.asArray()) rec.sep1 = rec.sep1 || (f.isString() && f.asString() == "sep/1");
        else if (flags.isString())
            rec.sep1 = rec.sep1 || flags.asString().find("sep/1") != std::string::npos;  // `in` on a str
        rec.boundaries = boundaryRows(seams, smfBytes, u["smf"].asString(), rec.densityProblems);
        // metric_values: report.metrics [{id, value, unknown}], seam.* and non-numbers dropped
        const Json& report = needObject(r1, "report", "result", p1);
        for (const auto& m : needArray(report, "metrics", "result.report", p1).asArray()) {
            const Json& id = need(m, "id", "result.report.metrics[]", p1);
            const Json& value = need(m, "value", "result.report.metrics[]", p1);
            const Json& unknown = need(m, "unknown", "result.report.metrics[]", p1);
            const std::string sid = xs::pyStr(id);
            const bool unk = unknown.isBool() ? unknown.asBool() : !unknown.isNull() && num(unknown) != 0.0;
            if (startsWith(sid, "seam.")) continue;
            if (unk || !isNum(value)) {
                rec.metrics.erase(sid);  // a later duplicate id replaces an earlier one, as the dict comprehension
                continue;
            }
            rec.metrics[sid] = num(value);
        }
        // optional keys (never written on this build): transition_counts -> None when absent or {}; warnings -> []
        if (const Json* tc = pyFind(*e1, "transition_counts"); tc && tc->isObject() && !tc->asObject().empty()) {
            rec.transitionCounts.emplace();
            for (const auto& [k, v] : tc->asObject()) rec.transitionCounts->push_back({k, v});
        }
        for (const auto& t : tracks.asArray())
            rec.trackNotes.push_back({xs::pyStr(need(t, "name", "result.seams.scored_notes.tracks[]", p1)),
                                      need(t, "notes_sha256", "result.seams.scored_notes.tracks[]", p1)});
        if (const Json* ws = pyFind(*e1, "warnings"); ws && ws->isArray())
            for (const auto& w : ws->asArray()) {
                const std::string text = w.isString() ? w.asString() : pyDumpsLine(w);
                rec.transitionFallback = rec.transitionFallback || (text.find("mgl.compile.engine_fallback") != std::string::npos &&
                                                                    text.find("TRANSITION") != std::string::npos);
            }
        if (mode == "boundary-aware") {
            if (!melodyOnly.empty()) {
                const Json& off = u["off"];
                const auto e = in.recorded->envelopeOfCall(off["call"].asInt());
                const auto bytes = readBytes(in.runDir / pathFromUtf8(off["smf"].asString()));
                if (e.refused.empty() && e.exit.isInt() && e.exit.asInt() == 0 && bytes)
                    rec.mg766Differs = !rec.smfSha || sha256(*bytes) != *rec.smfSha;
                else
                    rec.mg766Reason = Json("transition-off snapshot (" + melodyOnly + ") failed");
            } else if (rec.transitionCounts) {
                double total = 0.0;
                for (const auto& [k, v] : *rec.transitionCounts)
                    if (v.isNumber() || v.isBool()) total += num(v);
                rec.mg766Differs = total > 0;
            } else {
                rec.mg766Reason = Json(kNoMg766Check);
            }
        }
        return rec;
    }

    Records records(const Json& units, const std::string& melodyOnly) {
        Records r;
        for (const auto& u : arr(units)) {
            const Key k{u["song"].asString(), u["seed"].asInt(), u["mode"].asString()};
            r.order.push_back(k);
            r.by[k] = realise(u, melodyOnly);
        }
        return r;
    }
};

// ------------------------------------------------------------------------------------------------ song values
struct SeedVals {
    std::map<std::string, std::optional<double>> v;  // rate, undefined, hits, undefined_n, n, secondaries
};

std::optional<double> definedMean(const std::vector<std::optional<double>>& values) {
    mg::analysis::PySum s;
    std::size_t n = 0;
    for (const auto& x : values)
        if (x) {
            s.add(*x);
            ++n;
        }
    return n ? std::optional<double>(s.value() / static_cast<double>(n)) : std::nullopt;
}

SeedVals seedValues(const Rec& rec) {
    const auto& rows = rec.boundaries;
    const double n = static_cast<double>(rows.size());
    std::int64_t hits = 0, und = 0;
    for (const auto& r : rows) {
        hits += r.hit;
        und += r.defined ? 0 : 1;
    }
    SeedVals out;
    out.v["rate"] = rows.empty() ? std::nullopt : std::optional<double>(static_cast<double>(hits) / n);
    out.v["undefined"] = rows.empty() ? std::nullopt : std::optional<double>(static_cast<double>(und) / n);
    out.v["hits"] = static_cast<double>(hits);
    out.v["undefined_n"] = static_cast<double>(und);
    out.v["n"] = n;
    for (const char* k : kSecondaries) {
        std::vector<std::optional<double>> vals;
        for (const auto& r : rows) vals.push_back(r.get(k));
        out.v[k] = definedMean(vals);
    }
    return out;
}

struct SongRow {
    std::map<std::string, std::map<std::string, std::optional<double>>> mode;  // mode -> quantity -> seed mean
    std::vector<std::int64_t> seeds;
};
using Table = std::map<std::string, SongRow>;

std::vector<std::int64_t> pairedSeeds(const Records& recs, const std::string& s, const std::vector<std::int64_t>& seeds) {
    std::vector<std::int64_t> out;
    for (auto sd : seeds)
        if (recs.get(s, sd, kModes[0]) && recs.get(s, sd, kModes[1])) out.push_back(sd);
    return out;
}

Table songTable(const Records& recs, const std::vector<std::string>& songs, const std::vector<std::int64_t>& seeds) {
    Table t;
    for (const auto& s : songs) {
        const auto paired = pairedSeeds(recs, s, seeds);
        if (paired.empty()) continue;
        SongRow row;
        row.seeds = paired;
        for (const char* m : kModes) {
            std::vector<SeedVals> vals;
            for (auto sd : paired) vals.push_back(seedValues(*recs.get(s, sd, m)));
            for (const auto& [k, _] : vals[0].v) {
                std::vector<std::optional<double>> xsv;
                for (const auto& v : vals) xsv.push_back(v.v.at(k));
                row.mode[m][k] = definedMean(xsv);
            }
        }
        t[s] = std::move(row);
    }
    return t;
}

bool inTable(const Table& t, const std::string& s) { return t.count(s) > 0; }

std::vector<double> diffsOf(const Table& t, const std::vector<std::string>& songs, const std::string& key) {
    std::vector<double> out;
    for (const auto& s : songs) {
        const auto& a = t.at(s).mode.at("boundary-aware").at(key);
        const auto& b = t.at(s).mode.at("default").at(key);
        if (a && b) out.push_back(*a - *b);
    }
    return out;
}

// ------------------------------------------------------------------------------------------------ statistics
struct Stats {
    Json& calls;
    void log(const char* f, const char* m) {
        Json c = Json::object();
        c["function"] = Json(f);
        c["method"] = Json(m);
        calls.push(c);
    }
    Json hl(const std::vector<double>& d) {
        log("hodges_lehmann", "hodges_lehmann");
        const Json row = xs::hodgesLehmann(d);
        Json r = Json::object();
        r["estimate"] = row["estimate"];
        r["interval"] = row["interval"];
        r["n_units"] = row["n_units"];
        r["zeros"] = row["zeros"];
        r["method"] = Json(kHlMethod);
        return r;
    }
    Json wilcoxon(const std::vector<double>& d) {
        log("wilcoxon_signed_rank", "wilcoxon_signed_rank_exact");
        return xs::wilcoxonSignedRank(d);
    }
    Json sign(const std::vector<double>& d) {
        log("sign_test", "sign_test");
        return xs::signTest(d);
    }
    Json tost(const std::vector<double>& d, double margin) {
        log("tost_paired", "tost");
        return xs::tostPaired(d, margin);
    }
};

Json noP(Json block) {
    block["note"] = Json("descriptive: no p-value");
    return block;
}

double est(const Json& b) { return b["estimate"].isNumber() ? b["estimate"].asDouble() : xs::kNaN; }
double ivAt(const Json& b, std::size_t i) {
    const Json& iv = b["interval"];
    return iv.isArray() && iv.asArray().size() > i && iv.asArray()[i].isNumber() ? iv.asArray()[i].asDouble() : xs::kNaN;
}

Json refuse(const std::string& reason, const Json& coverage) {
    Json r = Json::object();
    r["outcome"] = Json("not_estimable");
    r["reason"] = Json(reason);
    r["coverage"] = coverage;
    return r;
}
Json cov(const std::string& unit, const std::string& status) {
    Json c = Json::object();
    c["unit"] = Json(unit);
    c["status"] = Json(status);
    return c;
}

// ------------------------------------------------------------------------------------------------ route, plans, variants
struct Route {
    std::vector<std::string> missing;
    std::string melodyOnly;  // empty = None
};

Route studioRoute(const EntryInput& in, EntryOutput& out, const Json& helpCall) {
    Route r;
    std::map<std::string, Json> cmds;  // id -> params_schema.properties (or {})
    std::optional<Json> env;
    std::string path;
    if (helpCall.isInt()) {
        const auto e = in.recorded->envelopeOfCall(helpCall.asInt());
        path = e.path;
        if (!e.refused.empty()) out.technicalFailures.push(technicalFailure(e.path, e.refused));
        else if (e.exit.isInt() && e.exit.asInt() == 0) env = e.envelope;  // `catalog if code == 0 else None`
    }
    if (env) {
        const Json& res = needObject(*env, "result", "", path);
        for (const auto& c : needArray(res, "commands", "result", path).asArray()) {
            const Json& id = need(c, "id", "result.commands[]", path);
            const Json& ps = c.contains("params_schema") ? c["params_schema"] : Json();  // optional: old `or {}`
            const Json props = ps.isObject() && ps.contains("properties") && ps["properties"].isObject() ? ps["properties"] : Json::object();
            cmds[xs::pyStr(id)] = props;
        }
    }
    const std::vector<std::pair<const char*, std::vector<const char*>>> needs = {
        {"snapshot", {"engine_mode", "out", "humanize", "groove"}}, {"analyze", {"all", "engine_mode", "humanize", "groove"}}};
    for (const auto& [cid, ps] : needs) {
        const auto it = cmds.find(cid);
        if (it == cmds.end()) {
            r.missing.push_back(std::string("studio ") + cid);
            continue;
        }
        for (const char* p : ps)
            if (!it->second.contains(p)) {
                std::string flag = p;
                std::replace(flag.begin(), flag.end(), '_', '-');
                r.missing.push_back(std::string("studio ") + cid + " --" + flag);
            }
    }
    if (const auto it = cmds.find("snapshot"); it != cmds.end() && it->second.contains("engine_mode")) {
        const Json& em = it->second["engine_mode"];
        if (em.isObject() && em["enum"].isArray())
            for (const auto& m : em["enum"].asArray()) {
                const std::string s = xs::pyStr(m);
                if (s != "default" && s != "boundary-aware" && s.find("melody") != std::string::npos) {
                    r.melodyOnly = s;
                    break;
                }
            }
    }
    return r;
}

// plan_engines: every `ENGINE <id>` an MGL plan names; string literals kept, /* */ and // comments removed (C21).
std::set<std::string> planEngines(const std::string& t) {
    std::string s;
    const std::size_t n = t.size();
    for (std::size_t i = 0; i < n;) {
        if (t[i] == '"') {
            std::size_t j = i + 1;
            bool closed = false;
            while (j < n) {
                if (t[j] == '"') {
                    closed = true;
                    break;
                }
                if (t[j] == '\\') {
                    if (j + 1 >= n) break;
                    j += 2;
                    continue;
                }
                if (t[j] == '\n') break;
                ++j;
            }
            if (closed) {
                s.append(t, i, j + 1 - i);
                i = j + 1;
            } else {
                s += t[i++];
            }
        } else if (t.compare(i, 2, "/*") == 0) {
            const std::size_t e = t.find("*/", i + 2);
            if (e == std::string::npos) {
                s += t[i++];
            } else {
                s += ' ';
                i = e + 2;
            }
        } else if (t.compare(i, 2, "//") == 0) {
            const std::size_t e = t.find('\n', i);
            s += ' ';
            i = e == std::string::npos ? n : e;
        } else {
            s += t[i++];
        }
    }
    auto word = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; };
    auto space = [](char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; };
    auto idc = [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; };
    std::set<std::string> out;
    for (std::size_t p = 0; p + 6 <= s.size();) {
        if (s.compare(p, 6, "ENGINE") == 0 && (p == 0 || !word(s[p - 1]))) {
            std::size_t q = p + 6, w = q;
            while (w < s.size() && space(s[w])) ++w;
            std::size_t e = w;
            while (e < s.size() && idc(s[e])) ++e;
            if (w > q && e > w) {
                out.insert(s.substr(w, e - w));
                p = e;
                continue;
            }
        }
        ++p;
    }
    return out;
}

std::vector<std::string> splitLines(const std::string& text) {  // str.splitlines for \n, \r\n and \r
    std::vector<std::string> out;
    std::string cur;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '\n' || c == '\r') {
            out.push_back(cur);
            cur.clear();
            if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') ++i;
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::string strip(const std::string& s, const char* chars = " \t\n\r\f\v") {
    const auto b = s.find_first_not_of(chars);
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(chars) - b + 1);
}

Json planScan(const fs::path& root, const std::vector<std::pair<std::string, std::string>>& plans) {
    Json r = Json::object();
    r["catalog"] = Json(kCatalog);
    r["of"] = Json(static_cast<std::int64_t>(plans.size()));
    auto cat = readBytes(root / pathFromUtf8(kCatalogFile));
    if (!cat) cat = readBytes(root / pathFromUtf8(kCatalog));
    if (!cat) {
        r["status"] = Json("catalog_missing");
        r["engines"] = Json();
        r["songs_with_hits"] = Json::object();
        r["count"] = Json();
        return r;
    }
    std::vector<std::string> engines;
    for (const auto& line : splitLines(*cat)) {
        if (!startsWith(line, "|")) continue;
        std::vector<std::string> c;
        std::size_t st = 0;
        for (std::size_t p; (p = line.find('|', st)) != std::string::npos; st = p + 1) c.push_back(line.substr(st, p - st));
        c.push_back(line.substr(st));
        if (c.size() > 5 && strip(c[5]) == "transition") engines.push_back(strip(strip(c[2]), "`"));
    }
    std::sort(engines.begin(), engines.end());
    const std::set<std::string> eset(engines.begin(), engines.end());
    Json hits = Json::object();
    std::int64_t count = 0;
    for (const auto& [song, rel] : plans) {  // sorted by song
        const auto text = readBytes(root / pathFromUtf8(rel));
        if (!text) throw EvidenceError(kExitIo, "entry.io.plan", "cannot read plan " + rel);
        std::vector<std::string> h;
        for (const auto& e : planEngines(*text))
            if (eset.count(e)) h.push_back(e);
        if (!h.empty()) {
            hits[song] = strArray(h);
            ++count;
        }
    }
    r["status"] = Json("scanned");
    r["engines"] = strArray(engines);
    r["songs_with_hits"] = hits;
    r["count"] = Json(count);
    return r;
}

struct VariantSet {
    std::string status, detail;
    std::map<std::string, std::string> plans;  // stem -> manifest name (stripped)
};

VariantSet variantSet(const fs::path& root, const std::string& expect) {
    VariantSet v;
    const fs::path folder = root / pathFromUtf8(kVariantDir);
    const auto data = readBytes(folder / "manifest.sha256");
    if (!data) return {"not_run", std::string("variant folder ") + kVariantDir + " missing", {}};
    const std::string h = sha256(*data);
    if (h != expect) return {"refused", "set hash " + h + " != " + expect, {}};
    for (const auto& line : splitLines(*data)) {
        if (strip(line).empty()) continue;
        const std::string t = line.substr(line.find_first_not_of(" \t\f\v"));
        const std::size_t sp = t.find_first_of(" \t\f\v");
        const std::string digest = t.substr(0, sp);
        const std::string rawName = sp == std::string::npos ? std::string() : t.substr(t.find_first_not_of(" \t\f\v", sp));
        std::string name = rawName;
        name.erase(0, name.find_first_not_of('*'));
        name = strip(name);
        const auto bytes = readBytes(folder / pathFromUtf8(name));
        if (!bytes || sha256(*bytes) != digest) return {"refused", "plan " + strip(rawName) + " does not match manifest.sha256", {}};
        v.plans[fs::path(pathFromUtf8(name)).stem().string()] = name;
    }
    v.status = "run";
    v.detail = "set hash and plan hashes match";
    return v;
}

// ------------------------------------------------------------------------------------------------ preliminaries
struct Prelim {
    Json refusal;  // null when the analysis goes on
    std::vector<std::string> songs, voids, live, excludedTechnical, scored;
    std::set<std::string> outOfScope;
    Table table;
    Records records;
    Json common = Json::object();
    Route route;
    std::vector<std::pair<std::string, std::string>> plans;
};

std::vector<std::int64_t> seedList(const EntryInput& in) {
    std::vector<std::int64_t> s;
    for (const auto& v : arr(in.c("SEEDS"))) s.push_back(v.asInt());
    return s;
}

Json overlapBlock(const Records& recs) {
    std::map<std::string, std::int64_t> bySong;
    std::int64_t units = 0, total = 0;
    for (const auto& k : recs.order) {
        const auto& r = recs.by.at(k);
        if (r && r->overlap.isInt()) {
            bySong[k.song] += r->overlap.asInt();
            ++units;
        }
    }
    Json b = Json::object();
    for (const auto& [s, n] : bySong) {
        total += n;
        if (n) b[s] = Json(n);
    }
    Json o = Json::object();
    o["by_song"] = b;
    o["total"] = Json(total);
    o["units_reported"] = Json(units);
    o["note"] = Json("seams are scored on the realised (in-memory) notes; the kept .mid shortens these same-pitch "
                     "overlaps, so the file differs from the scored notes there");
    return o;
}

Prelim prelim(const EntryInput& in, EntryOutput& out, bool withRecords) {
    Prelim p;
    const Json& st = in.steps;
    const auto seeds = seedList(in);
    p.route = studioRoute(in, out, st["help_call"]);
    if (!withRecords) return p;
    for (const auto& [s, rel] : needObject(st, "plans", "steps", "steps.json").asObject()) p.plans.push_back({s, rel.asString()});
    for (const auto& [s, _] : p.plans) p.songs.push_back(s);
    Reader rd{in, out, fs::path(pathFromUtf8(needString(st, "root", "steps", "steps.json").asString()))};
    p.records = rd.records(needArray(st, "records", "steps", "steps.json"), p.route.melodyOnly);
    std::vector<const Rec*> done;
    for (const auto& k : p.records.order)
        if (const auto& r = p.records.by.at(k)) done.push_back(&*r);
    bool allOk = !done.empty();
    Json bad = Json::array();
    for (const Rec* r : done)
        if (!r->assertOk) {
            allOk = false;
            bad.push(cov(r->unit, "humanize/groove/notes_sha256 not asserted"));
        }
    if (!allOk) {
        if (bad.asArray().empty()) bad.push(cov("all", "nothing realised"));
        p.refusal = refuse("m4a_assertion_missing", bad);
        return p;
    }
    Json mismatch = Json::array();
    for (const Rec* r : done)
        if (!r->smfNotesMatch) mismatch.push(cov(r->unit, "analyze scored_notes.notes_sha256 != snapshot realisation"));
    if (!mismatch.asArray().empty()) {
        p.refusal = refuse("notes_sha256_mismatch", mismatch);
        return p;
    }
    std::set<std::string> voids;
    for (const auto& k : p.records.order)
        if (const auto& r = p.records.by.at(k); r && !r->identitySame) voids.insert(k.song);
    p.voids.assign(voids.begin(), voids.end());
    std::vector<std::string> live;
    for (const auto& s : p.songs)
        if (!voids.count(s)) live.push_back(s);
    p.table = songTable(p.records, live, seeds);
    for (const auto& s : live) (inTable(p.table, s) ? p.live : p.excludedTechnical).push_back(s);
    for (const auto& k : p.records.order)
        if (const auto& r = p.records.by.at(k);
            r && std::find(p.live.begin(), p.live.end(), k.song) != p.live.end() && startsWith(xs::pyStr(r->scope), "diagnostic"))
            p.outOfScope.insert(k.song);
    bool sep1 = true;
    for (const Rec* r : done) sep1 = sep1 && r->sep1;
    Json& c = p.common;
    c["seeds"] = in.c("SEEDS");
    c["voids"] = strArray(p.voids);
    c["excluded_technical"] = strArray(p.excludedTechnical);
    c["smf_overlap_rewrites"] = overlapBlock(p.records);
    bool allByc = true;
    for (const Rec* r : done) allByc = allByc && r->identityCheck == "holds by construction";
    c["identity_check"] = Json(allByc ? "holds by construction" : "computed");
    Json adapter = Json::object();
    adapter["route"] = Json("studio snapshot + studio analyze --all (MG-891)");
    adapter["mg766_off"] = Json(!p.route.melodyOnly.empty()
                                    ? "engine mode " + p.route.melodyOnly
                                    : std::string("transition rule counts when the envelope has transition_counts, else not available "
                                                  "(plan scan only)"));
    c["adapter"] = adapter;
    Json drs = Json::object();
    for (const char* m : kModes) {
        std::int64_t n = 0;
        for (const auto& s : p.songs) {
            bool any = false;
            for (auto sd : seeds)
                if (const Rec* r = p.records.get(s, sd, m); r && startsWith(xs::pyStr(r->defaultScope), "diagnostic")) any = true;
            n += any;
        }
        drs[m] = Json(n);
    }
    c["default_realisation_scope"] = drs;
    std::set<std::string> probs;
    for (const Rec* r : done) probs.insert(r->densityProblems.begin(), r->densityProblems.end());
    c["density_problems"] = strArray(std::vector<std::string>(probs.begin(), probs.end()));
    if (!p.outOfScope.empty() && !sep1) {
        Json covs = Json::array();
        for (const auto& s : p.outOfScope) covs.push(cov(s, "diagnostic scope, no sep/1"));
        p.refusal = refuse("sep1_missing", covs);  // strata and common added by analyze
        return p;
    }
    for (const auto& s : p.live)
        if (!p.outOfScope.count(s)) p.scored.push_back(s);
    return p;
}

// ------------------------------------------------------------------------------------------------ analysis parts
Json strataBlock(Stats& st, const Table& t, const std::vector<std::string>& songs, const std::set<std::string>& poly) {
    Json out = Json::object();
    std::vector<std::string> mono, polyv(poly.begin(), poly.end());
    for (const auto& s : songs)
        if (!poly.count(s)) mono.push_back(s);
    for (const auto& [name, members] : {std::pair<const char*, const std::vector<std::string>*>{"monophonic", &mono}, {"polyphonic", &polyv}}) {
        std::vector<std::string> m;
        for (const auto& s : *members)
            if (inTable(t, s)) m.push_back(s);
        const auto d = diffsOf(t, m, "rate");
        Json b = noP(st.hl(d));
        b["songs"] = Json(static_cast<std::int64_t>(d.size()));
        b["label"] = Json("diagnostic stratum, never pooled or graded");
        out[name] = b;
    }
    return out;
}

Json primaryBlock(Stats& st, const std::vector<double>& diffs, double mdeV) {
    const Json w = st.wilcoxon(diffs);
    const Json sign = st.sign(diffs);
    const Json row = st.hl(diffs);
    const bool useSign = !(w["exact"].isBool() && w["exact"].asBool());
    Json b = Json::object();
    b["metric"] = Json("cadence-at-boundary rate (PAC/IAC/HC per boundary, undefined = 0, song = seed mean), "
                       "boundary-aware minus default");
    b["estimate"] = row["estimate"];
    b["interval"] = row["interval"];
    b["p_raw"] = useSign ? sign["p_greater"] : w["p_greater"];
    b["test"] = Json(useSign ? "sign_test (fallback: exact Wilcoxon not computable)"
                             : "wilcoxon_signed_rank_exact, one-sided (boundary-aware above default)");
    b["mde"] = Json(mdeV);
    b["mde_unit"] = Json("standardised effect d at the family level (RP-175)");
    b["n_units"] = Json(static_cast<std::int64_t>(diffs.size()));
    b["nonzero"] = w["n"];
    b["w_plus"] = w["w_plus"];
    b["w_minus"] = w["w_minus"];
    Json fsc = Json::object();
    fsc["positive"] = sign["positive"];
    fsc["negative"] = sign["negative"];
    fsc["zeros"] = sign["zeros"];
    b["fallback_sign_counts"] = fsc;
    b["method"] = row["method"];
    return b;
}

std::string grade(const Json& pb, double alpha) {
    const double e = est(pb), p = pb["p_raw"].isNumber() ? pb["p_raw"].asDouble() : xs::kNaN;
    if (p < alpha && e > 0) return "support";
    if (e < 0 && ivAt(pb, 1) < 0) return "contrary";
    return "null";
}

Json definedOnly(Stats& st, const Records& recs, const Table& t, const std::vector<std::string>& songs) {
    std::vector<double> diffs;
    std::vector<std::string> dropped;
    for (const auto& s : songs) {
        std::vector<double> perSeed;
        for (auto sd : t.at(s).seeds) {
            const Rec* a = recs.get(s, sd, "boundary-aware");
            const Rec* b = recs.get(s, sd, "default");
            // {index: row} dicts: a later row of the same index replaces an earlier one; key order = first insertion
            std::vector<Json> order;
            std::map<std::string, const Row*> am, bm;
            for (const auto& r : a->boundaries) {
                const std::string k = pyDumpsLine(r.index);
                if (!am.count(k)) order.push_back(r.index);
                am[k] = &r;
            }
            for (const auto& r : b->boundaries) bm[pyDumpsLine(r.index)] = &r;
            std::int64_t ha = 0, hb = 0, n = 0;
            for (const auto& idx : order) {
                const std::string k = pyDumpsLine(idx);
                if (bm.count(k) && am[k]->defined && bm[k]->defined) {
                    ha += am[k]->hit;
                    hb += bm[k]->hit;
                    ++n;
                }
            }
            if (n) perSeed.push_back(static_cast<double>(ha - hb) / static_cast<double>(n));
        }
        if (!perSeed.empty()) {
            std::vector<std::optional<double>> v(perSeed.begin(), perSeed.end());
            diffs.push_back(*definedMean(v));
        } else {
            dropped.push_back(s);
        }
    }
    Json b = noP(st.hl(diffs));
    b["dropped"] = strArray(dropped);
    return b;
}

Json bounds(Stats& st, const Table& t, const std::vector<std::string>& songs) {
    std::vector<double> worst, best;
    for (const auto& s : songs) {
        const auto& a = t.at(s).mode.at("boundary-aware");
        const auto& b = t.at(s).mode.at("default");
        const double an = a.at("n").value_or(0.0), bn = b.at("n").value_or(0.0);
        if (!(an != 0.0 && bn != 0.0)) continue;
        worst.push_back(*a.at("hits") / an - (*b.at("hits") + *b.at("undefined_n")) / bn);
        best.push_back((*a.at("hits") + *a.at("undefined_n")) / an - *b.at("hits") / bn);
    }
    Json r = Json::object();
    r["worst_case"] = noP(st.hl(worst));
    r["best_case"] = noP(st.hl(best));
    return r;
}

void secondaries(Stats& st, const EntryInput& in, const Table& t, const std::vector<std::string>& songs, const Records& recs,
                 Json& rows, Json& family, Json& info) {
    rows = Json::array();
    for (const char* k : kSecondaries) {
        const auto d = diffsOf(t, songs, k);
        const Json w = st.wilcoxon(d);
        Json r = st.hl(d);
        r["id"] = Json(std::string("E17.secondary.") + k);
        r["p_raw"] = w["p_two_sided"];
        r["test"] = Json("wilcoxon_signed_rank_exact, two-sided");
        r["claim"] = Json("none (M6)");
        rows.push(r);
    }
    std::vector<std::optional<double>> pj;
    for (const auto& s : songs)
        for (const char* m : kModes)
            if (const auto& v = t.at(s).mode.at(m).at("pitch_jump_semitones")) pj.push_back(std::min(1.0, *v / 12.0));
    std::set<std::string> metrics;
    for (const auto& k : recs.order)
        if (const auto& r = recs.by.at(k))
            for (const auto& [id, _] : r->metrics) metrics.insert(id);
    const double margin = in.c("MARGIN").asDouble();
    for (const auto& k : metrics) {
        std::vector<double> d;
        for (const auto& s : songs) {
            std::optional<double> vals[2];
            bool none = false;
            for (int mi = 0; mi < 2; ++mi) {
                std::vector<std::optional<double>> xsv;
                for (auto sd : t.at(s).seeds) {
                    const Rec* r = recs.get(s, sd, kModes[mi]);
                    const auto it = r->metrics.find(k);
                    xsv.push_back(it == r->metrics.end() ? std::nullopt : std::optional<double>(it->second));
                }
                vals[mi] = definedMean(xsv);
                none = none || !vals[mi];
            }
            if (!none) d.push_back(*vals[1] - *vals[0]);
        }
        if (d.empty()) continue;
        const Json tt = st.tost(d, margin);
        Json r = Json::object();
        r["id"] = Json("E17.secondary.noninferiority." + k);
        r["p_raw"] = tt["p_tost"];
        r["estimate"] = tt["estimate"];
        r["interval_90"] = tt["interval90"];
        r["margin"] = in.c("MARGIN");
        r["equivalent"] = tt["equivalent"];
        r["different"] = tt["different"];
        r["equivalence"] = tt["outcome"];
        r["n_units"] = Json(static_cast<std::int64_t>(d.size()));
        r["test"] = Json("tost (paired Wilcoxon, margin 0.05)");
        r["claim"] = Json("none");
        rows.push(r);
    }
    family = Json::object();
    Json members = Json::array();
    for (const char* k : kSecondaries) members.push(Json(std::string("E17.secondary.") + k));
    family["members"] = members;
    family["rule"] = Json("Holm within the entry (M6), applied in R6-090; the multiplicity registry lists these under "
                          "E17:exploratory (BH): divergence reported");
    info = Json::object();
    info["pitch_jump_saturated_mean"] = optNum(definedMean(pj));
    info["note"] = Json("saturated min(1, mean/12), for information only");
}

Json manipulationCheck(const Records& variant, const std::vector<std::int64_t>& seeds) {
    std::vector<const Rec*> done;
    for (const auto& k : variant.order)
        if (const auto& r = variant.by.at(k)) done.push_back(&*r);
    bool allCounts = !done.empty();
    for (const Rec* r : done) allCounts = allCounts && r->transitionCounts.has_value();
    Json out = Json::object();
    if (allCounts) {
        std::vector<std::pair<std::string, double>> counts;  // insertion order
        bool allInt = true;
        std::map<std::string, std::int64_t> icounts;
        for (const auto& k : variant.order)
            if (const auto& r = variant.by.at(k); r && k.mode == "boundary-aware")
                for (const auto& [name, v] : *r->transitionCounts) {
                    auto it = std::find_if(counts.begin(), counts.end(), [&](const auto& x) { return x.first == name; });
                    if (it == counts.end()) counts.push_back({name, num(v)});
                    else it->second += num(v);
                    allInt = allInt && v.isInt();
                    icounts[name] += v.isInt() ? v.asInt() : 0;
                }
        Json c = Json::object();
        for (const auto& [name, v] : counts) c[name] = allInt ? Json(icounts[name]) : Json(v);
        out["method"] = Json("transition_counts");
        out["transition_rule_counts"] = c;
        return out;
    }
    std::set<std::string> songs;
    for (const auto& k : variant.order) songs.insert(k.song);
    Json bySong = Json::object();
    std::vector<std::string> inactive;
    for (const auto& s : songs) {
        std::vector<std::optional<bool>> verdicts;
        for (auto sd : seeds) {
            const Rec* a = variant.get(s, sd, kModes[0]);
            const Rec* b = variant.get(s, sd, kModes[1]);
            if (!a || !b) continue;
            std::optional<Json> notes[2];
            const Rec* pair[2] = {a, b};
            for (int i = 0; i < 2; ++i)
                for (const auto& [n, h] : pair[i]->trackNotes) {
                    std::string low = n;
                    std::transform(low.begin(), low.end(), low.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
                    if (low == "transition") {
                        notes[i] = h;
                        break;
                    }
                }
            const bool none = !notes[0] || !notes[1] || notes[0]->isNull() || notes[1]->isNull();
            verdicts.push_back(none ? std::nullopt : std::optional<bool>(!(*notes[0] == *notes[1])));
        }
        const bool anyNone = std::any_of(verdicts.begin(), verdicts.end(), [](const auto& v) { return !v; });
        std::string verdict;
        if (verdicts.empty() || anyNone) verdict = "not measurable (no TRANSITION track in scored_notes)";
        else verdict = std::any_of(verdicts.begin(), verdicts.end(), [](const auto& v) { return *v; }) ? "transition engine active"
                                                                                                       : "transition engine inactive";
        bySong[s] = Json(verdict);
        if (verdict.size() >= 8 && verdict.compare(verdict.size() - 8, 8, "inactive") == 0) inactive.push_back(s);
    }
    out["method"] = Json(std::string("TRANSITION-track notes_sha256, default vs boundary-aware (") + kNoMg766Check + ")");
    out["by_song"] = bySong;
    out["inactive"] = strArray(inactive);
    return out;
}

Json exploratory(Stats& st, const EntryInput& in, EntryOutput& out, const Prelim& p, const fs::path& root,
                 const std::vector<std::int64_t>& seeds) {
    const std::string expect = in.c("VARIANT_SET_SHA256").asString();
    const VariantSet vs = variantSet(root, expect);
    Json block = Json::object();
    block["label"] = Json("exploratory, unregistered, claim-free (owner decision 2026-12-06); no p-value");
    block["status"] = Json(vs.status);
    block["detail"] = Json(vs.detail);
    block["set_sha256"] = Json(expect);
    if (vs.status != "run") return block;
    Reader rd{in, out, root};
    const Records variant = rd.records(in.steps.contains("variants") ? in.steps["variants"] : Json::array(), "");
    std::set<std::string> fb;
    for (const auto& k : variant.order)
        if (const auto& r = variant.by.at(k); r && r->transitionFallback) fb.insert(k.song);
    std::vector<std::string> keep;
    for (const auto& s : p.scored)
        if (vs.plans.count(s) && !fb.count(s)) keep.push_back(s);
    const Table vt = songTable(variant, keep, seeds), ot = songTable(p.records, keep, seeds);
    std::vector<std::string> keep2;
    for (const auto& s : keep)
        if (inTable(vt, s) && inTable(ot, s)) keep2.push_back(s);
    Json rows = Json::object();
    for (const auto& [name, key] : std::vector<std::pair<const char*, const char*>>{
             {"seam.pitch_jump (semitones)", "pitch_jump_semitones"},
             {"seam.harmonic_continuity", "harmonic_continuity"},
             {"seam.cadence_at_boundary", "rate"}}) {
        std::vector<double> d;
        for (const auto& s : keep2) {
            const auto v0 = vt.at(s).mode.at("boundary-aware").at(key), v1 = vt.at(s).mode.at("default").at(key);
            const auto v2 = ot.at(s).mode.at("boundary-aware").at(key), v3 = ot.at(s).mode.at("default").at(key);
            if (v0 && v1 && v2 && v3) d.push_back((*v0 - *v1) - (*v2 - *v3));
        }
        rows[name] = noP(st.hl(d));
    }
    block["did"] = Json("(variant BA - variant default) - (original BA - original default), per song (seed mean)");
    block["rows"] = rows;
    block["manipulation_check"] = manipulationCheck(variant, seeds);
    block["excluded_fallback"] = strArray(std::vector<std::string>(fb.begin(), fb.end()));
    block["by_construction"] = strs({"seam.closing_tonic", "seam.closing_long_note", "seam.density_step"});
    return block;
}

// ------------------------------------------------------------------------------------------------ analyze
EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Json statsCalls = Json::array();
    Stats st{statsCalls};
    const Json& steps = in.steps;
    const auto seeds = seedList(in);
    auto finish = [&](Json result) {
        out.result = std::move(result);
        out.statsCalls = statsCalls;
        return out;
    };
    if (!(steps.contains("early") && steps["early"].isObject()) && (!in.recorded || !in.recorded->hasListing()))
        throw EvidenceError(kExitRefused, "entry.refused.recorded.no_manifest", "the run folder has no recorded-call listing");
    if (steps.contains("early") && steps["early"].isObject()) {
        const std::string kind = steps["early"]["kind"].asString();
        Json c = Json::array();
        if (kind == "no_binaries") {
            c.push(cov("build", "no_binaries"));
            return finish(refuse("no_binaries", c));
        }
        if (kind == "seeds_differ") {
            Json given = Json::array();
            const auto& s = arr(steps["context"]["seeds"]);
            for (std::size_t i = 0; i < s.size() && i < 5; ++i) given.push(s[i]);
            c.push(cov("seeds", xs::pyReprJson(given) + " != " + xs::pyReprJson(in.c("SEEDS"))));
            return finish(refuse("seeds_differ", c));
        }
        if (kind == "route") {
            const Route r = studioRoute(in, out, steps["help_call"]);
            for (const auto& m : r.missing) c.push(cov(m, "missing"));
            Json res = refuse("studio_route_missing", c);
            res["note"] = Json("the E17 studio route arrives with MG-891; nothing was realised");
            return finish(res);
        }
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json early.kind " + kind + " unknown");
    }
    Prelim p = prelim(in, out, true);
    if (!p.route.missing.empty())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json has realisations but the route is missing");
    if (!p.refusal.isNull()) {
        Json res = p.refusal;
        if (res["reason"].asString() == "sep1_missing") {
            res["strata"] = strataBlock(st, p.table, p.live, p.outOfScope);
            for (const auto& [k, v] : p.common.asObject()) res[k] = v;
        }
        return finish(res);
    }
    const fs::path root = pathFromUtf8(steps["root"].asString());
    // C13 raw table: every song that is not void and not out of scope (excluded technical songs keep failure rows)
    {
        std::vector<Json> rows;
        for (const auto& s : p.songs) {
            if (std::find(p.voids.begin(), p.voids.end(), s) != p.voids.end() || p.outOfScope.count(s)) continue;
            SeedValues a, b;
            for (auto sd : pairedSeeds(p.records, s, seeds)) {
                a.push_back({sd, seedValues(*p.records.get(s, sd, "boundary-aware")).v["rate"]});
                b.push_back({sd, seedValues(*p.records.get(s, sd, "default")).v["rate"]});
            }
            for (auto& r : rawArmRows(s, "default", seeds, a, b)) rows.push_back(r);
        }
        writeRawTable(in, out, rows, "default");
    }
    std::set<std::string> mg766s, unchecked;
    for (const auto& k : p.records.order)
        if (const auto& r = p.records.by.at(k); r && k.mode == "boundary-aware") {
            if (r->mg766Differs && *r->mg766Differs) mg766s.insert(k.song);
            if (!r->mg766Differs) unchecked.insert(k.song);
        }
    const std::vector<std::string> mg766(mg766s.begin(), mg766s.end()), uncheckedV(unchecked.begin(), unchecked.end());
    const Json scan = planScan(root, p.plans);
    std::vector<std::string> reasons, unverified;
    std::string attribution;
    if (!unchecked.empty()) {
        std::set<std::string> rs;
        for (const auto& k : p.records.order)
            if (const auto& r = p.records.by.at(k); r && r->mg766Reason.isString()) rs.insert(r->mg766Reason.asString());
        reasons.assign(rs.begin(), rs.end());
        std::vector<std::string> hit;
        if (scan["status"].asString() == "scanned")
            for (const auto& [s, _] : scan["songs_with_hits"].asObject()) hit.push_back(s);
        else
            hit = uncheckedV;
        for (const auto& s : hit)
            if (unchecked.count(s)) unverified.push_back(s);
        const std::string scanText = scan["status"].asString() == "scanned"
                                         ? std::to_string(scan["count"].asInt()) + " of " + std::to_string(scan["of"].asInt()) +
                                               " plans name a transition-category engine"
                                         : std::string("the plan scan could not run (") + kCatalog + " missing)";
        std::string joined;
        for (const auto& r : reasons) joined += (joined.empty() ? "" : "; ") + r;
        attribution = "effect of the R6-200 boundary-aware melody engine; R6-201 (MG-766) present. The mechanical "
                      "MG-766 check was not available (" + joined + "), so this attribution rests on the plan scan: " +
                      scanText + "; attribution is unverified for " + (unverified.empty() ? "no song" : pyRepr(unverified)) +
                      ". E17 is not cited for R6-201";
    } else {
        attribution = "effect of the R6-200 boundary-aware melody engine; R6-201 (MG-766) present, changing " +
                      std::to_string(mg766.size()) + " of " + std::to_string(p.songs.size()) + " plans; E17 is not cited for R6-201";
    }
    Json mg766Check = Json::object();
    mg766Check["mechanical"] = Json(unchecked.empty() ? "available" : "not available");
    mg766Check["reasons"] = strArray(reasons);
    mg766Check["songs_unchecked"] = strArray(uncheckedV);
    mg766Check["plan_scan"] = scan;
    Json abs = Json::object();
    for (const auto& s : unverified) abs[s] = Json("unverified");
    mg766Check["attribution_by_song"] = abs;

    Json pb = primaryBlock(st, diffsOf(p.table, p.scored, "rate"), in.c("MDE").asDouble());
    std::string outcome = grade(pb, in.c("ALPHA").asDouble());
    std::string reason;
    const Json und = st.hl(diffsOf(p.table, p.scored, "undefined"));
    const bool moved = ivAt(und, 0) > 0 || ivAt(und, 1) < 0 || std::fabs(est(und)) > in.c("DEFINABILITY_SHIFT").asDouble();
    const Json dob = definedOnly(st, p.records, p.table, p.scored);
    if (moved && outcome == "support" && !(est(dob) > 0 && ivAt(dob, 0) > 0)) {
        outcome = "null";
        reason = "definability_confound";
    }
    std::set<std::string> related;
    for (const auto& pr : arr(in.c("PAIRS")))
        for (const auto& x : arr(pr)) related.insert(x.asString());
    Json rows, family, info;
    secondaries(st, in, p.table, p.scored, p.records, rows, family, info);
    std::vector<std::string> without;
    for (const auto& s : p.scored)
        if (!related.count(s)) without.push_back(s);

    Json res = p.common;
    res["outcome"] = Json(outcome);
    res["primary"] = pb;
    res["secondaries"] = rows;
    res["secondary_family"] = family;
    res["secondary_info"] = info;
    Json def = Json::object();
    def["undefined_share_shift"] = noP(und);
    def["moved"] = Json(moved);
    def["rule"] = Json("CI excludes 0 or |shift| > 0.10 -> support also needs the defined-only shift > 0 with CI above 0");
    Json dbs = Json::object();
    for (const auto& s : p.scored) {
        Json m = Json::object();
        for (const char* md : kModes) m[md] = optNum(p.table.at(s).mode.at(md).at("undefined"));
        dbs[s] = m;
    }
    def["by_song"] = dbs;
    res["definability"] = def;
    res["defined_only"] = dob;
    res["bounds"] = bounds(st, p.table, p.scored);
    Json sens = Json::object();
    sens["without_related_pairs"] = in.c("PAIRS");
    Json sr = noP(st.hl(diffsOf(p.table, without, "rate")));
    sr["n_units"] = Json(static_cast<std::int64_t>(without.size()));
    sens["result"] = sr;
    res["sensitivity"] = sens;
    res["out_of_scope"] = strArray(std::vector<std::string>(p.outOfScope.begin(), p.outOfScope.end()));
    Json byc = in.c("BY_CONSTRUCTION");
    byc["seam.density_step"] = Json("songs changed by MG-766: " + pyRepr(mg766) +
                                    (unverified.empty() ? std::string() : "; unverified (plan scan): " + pyRepr(unverified)));
    res["by_construction"] = byc;
    res["mg766_changed"] = strArray(mg766);
    res["mg766_check"] = mg766Check;
    res["attribution"] = Json(attribution);
    res["exploratory"] = exploratory(st, in, out, p, root, seeds);
    Json bySong = Json::object();
    for (const auto& s : p.scored) {
        Json m = Json::object();
        for (const char* md : kModes) m[md] = optNum(p.table.at(s).mode.at(md).at("rate"));
        bySong[s] = m;
    }
    res["primary"]["by_song"] = bySong;
    if (!reason.empty()) res["reason"] = Json(reason);
    return finish(res);
}

// `entry step --entry E17 --step route|scored` (R2): pure functions of the recorded inputs that the step list needs
// to make the old call plan; analyze recomputes both.
Json stepRoute(const EntryInput& in) {
    EntryOutput scratch;
    const Route r = studioRoute(in, scratch, in.steps["help_call"]);
    Json j = Json::object();
    j["missing"] = strArray(r.missing);
    j["melody_only"] = r.melodyOnly.empty() ? Json() : Json(r.melodyOnly);
    return j;
}

Json stepScored(const EntryInput& in) {
    EntryOutput scratch;
    const Prelim p = prelim(in, scratch, true);
    Json j = Json::object();
    j["proceed"] = Json(p.refusal.isNull());
    j["scored"] = strArray(p.refusal.isNull() ? p.scored : std::vector<std::string>{});
    Json plans = Json::object();
    if (p.refusal.isNull()) {
        const VariantSet vs = variantSet(pathFromUtf8(in.steps["root"].asString()), in.c("VARIANT_SET_SHA256").asString());
        for (const auto& [s, name] : vs.plans) plans[s] = Json(name);
    }
    j["variant_plans"] = plans;
    return j;
}

// `entry step --entry E17 --step records` (MG-932 T015, F1): the per-realisation records analyze builds, in the field
// names of `studio lab seam-table` (mg.seam_table/1 records) for the fields both have, so a test can compare a record
// with seam-table's record for the same plan, seed and mode. Not used by the step list; analyze is the only source of
// the result. A unit that was not realised (technical failure) is listed with `record` null.

Json stepRecords(const EntryInput& in) {
    EntryOutput scratch;
    const Route route = studioRoute(in, scratch, in.steps["help_call"]);
    Reader rd{in, scratch, fs::path(pathFromUtf8(needString(in.steps, "root", "steps", "steps.json").asString()))};
    Json units = Json::array();
    for (const auto& u : arr(needArray(in.steps, "records", "steps", "steps.json"))) {
        Json row = Json::object();
        row["set"] = u["set"];
        row["song"] = u["song"];
        row["seed"] = u["seed"];
        row["engine_mode"] = u["mode"];
        const auto rec = rd.realise(u, route.melodyOnly);
        if (!rec) {
            row["record"] = Json();
            units.push(row);
            continue;
        }
        Json r = Json::object();
        r["smf_sha256"] = rec->smfSha ? Json(*rec->smfSha) : Json();
        r["assert_ok"] = Json(rec->assertOk);
        r["smf_notes_match"] = Json(rec->smfNotesMatch);
        r["identity_same"] = Json(rec->identitySame);
        r["identity_check"] = Json(rec->identityCheck);
        r["overlap_rewrites"] = rec->overlap;
        r["scope"] = rec->scope;
        r["default_scope"] = rec->defaultScope;
        r["sep1"] = Json(rec->sep1);
        Json bs = Json::array();
        for (const auto& b : rec->boundaries) {
            Json x = Json::object();
            x["index"] = b.index;
            x["section_after"] = b.sectionAfter;
            x["subtype"] = b.subtype;
            x["hit"] = Json(b.hit);
            x["defined"] = Json(b.defined);
            x["pitch_jump_semitones"] = optNum(b.pj);
            x["harmonic_continuity"] = optNum(b.hc);
            x["density_step_signed"] = optNum(b.dss);
            x["density_step_abs"] = optNum(b.dsa);
            bs.push(x);
        }
        r["boundaries"] = bs;
        Json m = Json::object();
        for (const auto& [k, v] : rec->metrics) m[k] = Json(v);
        r["metrics"] = m;
        Json tn = Json::object();  // name -> notes_sha256 (a later duplicate name wins, as seam-table's object)
        for (const auto& [name, sha] : rec->trackNotes) tn[name] = sha;
        r["track_notes"] = tn;
        r["transition_fallback"] = Json(rec->transitionFallback);
        Json dp = Json::array();
        for (const auto& d : rec->densityProblems) dp.push(Json(d));
        r["density_problems"] = dp;
        r["mg766_differs"] = rec->mg766Differs ? Json(*rec->mg766Differs) : Json();
        r["mg766_reason"] = rec->mg766Reason;
        const SeedVals sv = seedValues(*rec);
        Json summary = Json::object();
        for (const auto& [k, v] : sv.v) summary[k] = optNum(v);
        r["summary"] = summary;
        row["record"] = r;
        units.push(row);
    }
    Json j = Json::object();
    j["records"] = units;
    return j;
}

}  // namespace

EntryDef e17Entry() {
    EntryDef e;
    e.id = "E17";
    e.summary = "E17 seam baseline: cadence-at-boundary rate, boundary-aware vs default engine mode (MG-785, R6-055)";
    e.constants = constants();
    e.methods = {"wilcoxon_signed_rank_exact", "sign_test", "hodges_lehmann", "percentile_bootstrap_ci", "tost"};
    e.deviations = deviations();
    e.analyze = analyze;
    e.steps = {{"route", stepRoute}, {"scored", stepScored}, {"records", stepRecords}};
    return e;
}

}  // namespace mgevidence::entries
