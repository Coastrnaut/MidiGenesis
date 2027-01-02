// E51 theory-checker precision, recall and disagreement (MG-808; migrated by MG-940, M4): the analysis
// of scripts/experiments/e51/analysis.py before its rewrite, ported literally over recorded studio results.
//
// The step list makes the old calls (catalog; per passage the voice `theory check --notes` and the `theory check
// --input MGL --rules cad.type` calls; per song and seed `theory export-notes` then the voice check), plus one declared
// `theory fixtures generate --split test` call for the test split (research W1), runs the independent Python reference
// (theory_reference, unchanged) on every passage and exported song and writes its findings as listed run files (W2).
// Its call plan needs one answer from here (`entry step --step passages`: the fixture-group check and, per scored
// passage, the voice rules and whether the cad.type call is made). This file runs the generator-side exhaustive detector
// in process (mg_core theory fixtures `detectV1`, independent of the product checker, W3), scores the product and the
// reference against the construction labels with Wilson 95% intervals, the two controls, the per-rule kappa (the
// entry's local formula, W4) with its passage-cluster bootstrap, the three-way agreement, the cadence subtypes and the
// disagreement categories, writes per-rule.json and disagreements.json and returns the old result. No test, no p.
#include "entry.h"
#include "m4common.h"
#include "pyjson.h"

#include "canonjson.h"
#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/theory/fixtures.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;
using m4::Call;
using m4::Reader;

constexpr const char* kFixtures = "tests/r6/theory/fixtures";  // validity.FIXTURES

Json object(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}

const std::vector<std::string>& allRules() {
    static const std::vector<std::string> r = {"vl.parallel_fifths",   "vl.parallel_octaves_unisons", "vl.hidden_outer",
                                               "vl.voice_crossing",    "vl.spacing_upper",            "vl.range",
                                               "vl.unresolved_leading_tone", "vl.unresolved_seventh", "cad.type"};
    return r;
}

std::vector<Constant> constants() {
    const auto& rules = allRules();
    Json songs = Json::array();
    for (int n = 1; n <= 24; ++n) songs.push(Json((n < 10 ? "main-0" : "main-") + std::to_string(n)));
    Json seeds = Json::array();
    for (std::int64_t s : {20261203, 20261204, 20261205}) seeds.push(Json(s));
    return {
        {"RULES", m4::strArray(rules), false},
        {"VOICE_RULES", m4::strArray({rules.begin(), rules.end() - 1}), false},
        {"SPLIT", Json("test"), true},
        {"PASS", Json(0.90), true},
        {"SONGS", songs, true},
        {"SONG_DIR", Json("tests/fixtures/r6/main/songs"), false},
        {"SONG_SEEDS", seeds, true},
        {"RESAMPLES", Json(std::int64_t{10000}), true},
        {"BOOT_SEED", Json(std::int64_t{20261203}), false},
        {"LIMIT", Json(), true},  // passages per planted rule and polarity (null = all; a bounded dry run sets 2)
    };
}

fs::path rootOf(const EntryInput& in) {
    return pathFromUtf8(needString(in.steps, "root", "steps", "steps.json").asString());
}

Json parseOrThrow(const std::string& bytes, const std::string& what) {
    std::string why;
    const auto doc = parseJson(bytes, &why);
    if (!doc) throw EvidenceError(kExitValidation, "entry.validation.input", what + " is not JSON " + why);
    return *doc;
}

// --------------------------------------------------------------------------------------- Python tuples (match keys)
// A key is a JSON array standing for a Python tuple (nested arrays are nested tuples); its identity and order are its
// Python `str` (repr), as the old `sorted(cands, key=str)` and `list(map(str, k))` used them (research W3).
std::string reprOf(const Json& v);

std::string reprTuple(const Json& t) {
    const auto& a = t.asArray();
    std::string s = "(";
    for (std::size_t i = 0; i < a.size(); ++i) s += (i ? ", " : "") + reprOf(a[i]);
    if (a.size() == 1) s += ",";
    return s + ")";
}

std::string reprOf(const Json& v) {
    if (v.isString()) return m4::pyReprStr(v.asString());
    if (v.isArray()) return reprTuple(v);
    return m4::pyStr(v);
}

using KeySet = std::map<std::string, Json>;  // repr -> tuple

Json tupleOf(const Json& list) { return Json(mg::JsonArray(list.asArray().begin(), list.asArray().end())); }

// validity.match_key: (rule, subtype, voices, tick, (iac_reason, none_reason) for cad.type else ()).
Json matchKey(const Json& f, const std::string& file) {
    const Json& rule = need(f, "rule_id", "finding", file);
    const Json& ev = need(f, "evidence", "finding", file);
    Json last = Json::array();
    if (rule.isString() && rule.asString() == "cad.type")
        last = Json(mg::JsonArray{ev.contains("iac_reason") ? tupleOf(ev["iac_reason"]) : Json::array(), ev["none_reason"]});
    return Json(mg::JsonArray{rule, need(f, "subtype", "finding", file), tupleOf(need(f, "voices", "finding", file)),
                              need(f, "tick", "finding", file), last});
}

KeySet keys(const Json& findings, const std::string& rule, const std::string& file) {
    KeySet out;
    for (const auto& f : findings.asArray())
        if (f["rule_id"].isString() && f["rule_id"].asString() == rule) {
            Json k = matchKey(f, file);
            out.emplace(reprTuple(k), k);
        }
    return out;
}

KeySet unite(std::initializer_list<const KeySet*> sets) {
    KeySet out;
    for (const auto* s : sets) out.insert(s->begin(), s->end());
    return out;
}

// --------------------------------------------------------------------------------------------------- tallies
struct Row {
    KeySet flagged, expected;
    bool hard = false;
};

struct Ctx {
    EntryOutput& out;
    double pass;
    void wilsonCall() const {
        out.statsCalls.push(object({{"function", Json("wilson")}, {"method", Json("wilson_ci")}}));
    }
};

std::size_t countIn(const KeySet& a, const KeySet& b, bool inB) {
    std::size_t n = 0;
    for (const auto& [k, v] : a) n += (b.count(k) > 0) == inB;
    return n;
}

Json ci(const Ctx& cx, std::int64_t k, std::int64_t n) {
    cx.wilsonCall();
    const auto [lo, hi] = xs::wilson(k, n);
    return Json(mg::JsonArray{Json(lo), Json(hi)});
}

Json tally(const Ctx& cx, const std::vector<Row>& rows) {
    std::int64_t tp = 0, fp = 0, fn = 0, hn = 0, hnTrue = 0;
    for (const auto& r : rows) {
        tp += static_cast<std::int64_t>(countIn(r.flagged, r.expected, true));
        fp += static_cast<std::int64_t>(countIn(r.flagged, r.expected, false));
        fn += static_cast<std::int64_t>(countIn(r.expected, r.flagged, false));
        if (r.hard) {
            ++hn;
            // A near miss of the cadence rule has an expected answer of its own; only an unexpected one is a false alarm.
            hnTrue += countIn(r.flagged, r.expected, false) > 0;
        }
    }
    const Json p = tp + fp ? Json(static_cast<double>(tp) / static_cast<double>(tp + fp)) : Json();
    const Json r = tp + fn ? Json(static_cast<double>(tp) / static_cast<double>(tp + fn)) : Json();
    const Json pci = ci(cx, tp, tp + fp), rci = ci(cx, tp, tp + fn);
    const bool both = p.isNumber() && p.asDouble() != 0.0 && r.isNumber() && r.asDouble() != 0.0;
    return object({{"tp", Json(tp)}, {"fp", Json(fp)}, {"fn", Json(fn)}, {"precision", p}, {"recall", r},
                   {"precision_ci", pci}, {"recall_ci", rci},
                   {"f1", Json(both ? 2 * p.asDouble() * r.asDouble() / (p.asDouble() + r.asDouble()) : 0.0)},
                   {"hard_negatives", Json(hn)}, {"hard_negative_false_alarms", Json(hnTrue)}});
}

std::string verdict(const Ctx& cx, const Json& t) {
    const double pl = t["precision_ci"].asArray()[0].asDouble(), ph = t["precision_ci"].asArray()[1].asDouble();
    const double rl = t["recall_ci"].asArray()[0].asDouble(), rh = t["recall_ci"].asArray()[1].asDouble();
    if (t["tp"].asInt() + t["fn"].asInt() == 0) return "unscored";
    if ((ph == ph && ph < cx.pass) || (rh == rh && rh < cx.pass)) return "fails";
    return pl == pl && rl == rl && pl >= cx.pass && rl >= cx.pass ? "holds" : "undetermined";
}

// The entry's local kappa (W4) over pairs encoded 2a + b.
double kappa(const std::vector<double>& pairs) {
    const auto n = static_cast<double>(pairs.size());
    if (pairs.empty()) return std::nan("");
    std::int64_t same = 0, sa = 0, sb = 0;
    for (double v : pairs) {
        const bool a = v >= 2.0, b = std::fmod(v, 2.0) != 0.0;
        same += a == b;
        sa += a;
        sb += b;
    }
    const double po = static_cast<double>(same) / n, pa = static_cast<double>(sa) / n, pb = static_cast<double>(sb) / n;
    const double pe = pa * pb + (1 - pa) * (1 - pb);
    return pe == 1 ? 1.0 : (po - pe) / (1 - pe);
}

std::string category(bool prod, bool ref, bool det) {
    if (prod == ref) return "definition_difference";
    return ref == det ? "product_error" : "reference_error";
}

void disagreements(std::vector<Json>& out, const std::string& unit, const std::string& rule, const KeySet& cands,
                   const KeySet& prod, const KeySet& ref, const KeySet& det) {
    for (const auto& [repr, k] : cands) {  // sorted(cands, key=str)
        const bool p = prod.count(repr) > 0, q = ref.count(repr) > 0, d = det.count(repr) > 0;
        if (p == q && p == d) continue;
        Json key = Json::array();
        for (const auto& x : k.asArray()) key.push(Json(x.isArray() ? reprTuple(x) : m4::pyStr(x)));
        out.push_back(object({{"unit", Json(unit)}, {"rule", Json(rule)}, {"key", key}, {"product", Json(p)},
                              {"reference", Json(q)}, {"detector", Json(d)}, {"category", Json(category(p, q, d))}}));
    }
}

Json clean(const Json& x) {
    if (x.type() == Json::Type::Double && std::isnan(x.asDouble())) return Json();
    if (x.isArray()) {
        Json a = Json::array();
        for (const auto& v : x.asArray()) a.push(clean(v));
        return a;
    }
    if (x.isObject()) {
        Json o = Json::object();
        for (const auto& [k, v] : x.asObject()) o[k] = clean(v);
        return o;
    }
    return x;
}

// Python min() over doubles (NaN kept as the old builtin keeps it: an item replaces the current one only when smaller).
double pyMin(const std::vector<double>& v) {
    double cur = v.at(0);
    for (std::size_t i = 1; i < v.size(); ++i)
        if (v[i] < cur) cur = v[i];
    return cur;
}

// ------------------------------------------------------------------------------------------------- the split
struct Passage {
    std::string pid, labelName, notes, mgl;  // mgl "" when absent from the label or the split
    Json label, plant;
    std::vector<std::string> scored, voice;
    bool cad = false;  // cad.type scored and its MGL in the split (the cad call is made)
    bool noMgl = false;  // cad.type scored without an MGL file
};

struct Split {
    std::map<std::string, std::string> files;  // name -> bytes
    std::vector<std::string> badGroups;
    std::vector<Passage> passages;
};

std::map<std::string, std::string> readFolder(const fs::path& dir) {
    std::map<std::string, std::string> files;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) throw EvidenceError(kExitIo, "entry.io.input", "split folder " + pathToUtf8(dir.filename()) + " missing");
    for (const auto& e : fs::directory_iterator(dir)) {
        if (!e.is_regular_file()) continue;
        const auto b = readBytes(e.path());
        if (!b) throw EvidenceError(kExitIo, "entry.io.input", "cannot read " + pathToUtf8(e.path().filename()));
        files[pathToUtf8(e.path().filename())] = *b;
    }
    return files;
}

// materialise() and the passage selection of the old loop; no findings read here.
Split readSplit(const EntryInput& in, const Reader& rd) {
    Split s;
    const fs::path root = rootOf(in);
    const std::string split = in.c("SPLIT").asString();
    if (split == "dev") {
        s.files = readFolder(root / pathFromUtf8(std::string(kFixtures) + "/dev"));
    } else {
        const auto mbytes = readBytes(root / pathFromUtf8(std::string(kFixtures) + "/manifest.json"));
        if (!mbytes) throw EvidenceError(kExitIo, "entry.io.input", "cannot read the fixture manifest");
        const Json manifest = parseOrThrow(*mbytes, "the fixture manifest");
        const Call c = rd.call(in.steps["generate_call"]);
        if (!c.ok() || c.timeout || c.code != 0 || !c.env)  // the old in-process generate raised: the run fails
            throw EvidenceError(kExitValidation, "entry.validation.generate",
                                "theory fixtures generate (" + c.path + ") did not give the split" +
                                    (c.ok() ? "" : ": " + c.refused));
        const Json& res = rd.result(c, "theory fixtures generate");
        // Group order: the result's groups are sorted by name (the old dict kept the plan order; only the order of
        // several mismatching groups in the coverage list can differ, a declared difference).
        for (const auto& [g, row] : needObject(res, "groups", "result", c.path).asObject()) {
            const Json& want = manifest[split]["groups"][g]["sha256"];
            const Json& got = need(row, "sha256", "result.groups." + g, c.path);
            if (!(want == got)) s.badGroups.push_back(g);
        }
        if (!s.badGroups.empty()) return s;
        s.files = readFolder(in.runDir / "split-gen" / pathFromUtf8(split));
    }
    const Json& limit = in.c("LIMIT");
    std::map<std::string, std::int64_t> taken;
    for (const auto& [name, bytes] : s.files) {
        if (name.size() < 11 || name.compare(name.size() - 11, 11, ".label.json") != 0) continue;
        const Json lab = parseOrThrow(bytes, name);
        const std::string kind = need(lab, "kind", "label", name).asString();
        if (kind != "rule" && kind != "worked_example") continue;
        Passage p;
        p.labelName = name;
        p.label = lab;
        p.pid = m4::pyStr(need(lab, "passage_id", "label", name));
        const Json& cons = lab["construction"];
        p.plant = cons.isObject() && cons["plant"].isObject() ? cons["plant"] : Json::object();
        if (!limit.isNull()) {
            const std::string cell = Json(mg::JsonArray{p.plant["rule"], p.plant["polarity"]}).dump();
            if (++taken[cell] > limit.asInt()) continue;
        }
        const Json& absent = need(lab, "expected_absent", "label", name);
        const Json& expected = need(lab, "expected", "label", name);
        for (const auto& r : allRules()) {
            bool hit = false;
            for (const auto& x : absent.asArray()) hit = hit || (x.isString() && x.asString() == r);
            for (const auto& f : expected.asArray()) hit = hit || (need(f, "rule_id", "expected", name) == Json(r));
            if (hit) p.scored.push_back(r);
        }
        const Json& files = need(lab, "files", "label", name);
        p.notes = need(files, "notes", "label.files", name).asString();
        const Json& mgl = files["mgl"];
        for (const auto& r : p.scored)
            if (r != "cad.type") p.voice.push_back(r);
        const bool cadScored = std::find(p.scored.begin(), p.scored.end(), "cad.type") != p.scored.end();
        const bool mglThere = mgl.isString() && !mgl.asString().empty() && s.files.count(mgl.asString());
        if (mglThere) p.mgl = mgl.asString();
        p.cad = cadScored && mglThere;
        p.noMgl = cadScored && !mglThere;
        if (!s.files.count(p.notes))  // the old files[notes_name] raised KeyError (condition 5: a crash)
            throw EvidenceError(kExitValidation, "entry.validation.input", name + " names a notes file missing from the split");
        s.passages.push_back(std::move(p));
    }
    return s;
}

// --------------------------------------------------------------------------------------------- recorded results
// check(): the envelope of a `theory check` call, or nullopt with the old exclusion (timeout, crash exit N).
std::optional<Json> checkEnv(const Reader& rd, const Json& call, const std::string& unit) {
    const Call c = rd.call(call);
    if (!c.ok()) {
        rd.exclude(unit, "recorded input " + c.refused);
        return std::nullopt;
    }
    if (c.timeout || !c.env) {
        rd.exclude(unit, c.timeout ? "timeout" : "crash exit " + c.codeText());
        return std::nullopt;
    }
    return c.env;
}

// family(): the findings of one family of a `theory check` envelope, or nullopt when refused or absent.
std::optional<Json> family(const std::optional<Json>& env, const std::string& name, const std::string& file) {
    if (!env) return std::nullopt;
    const Json& fam = (*env)["result"]["families"][name];
    if (!fam.isObject() || fam.contains("error")) return std::nullopt;
    if (name == "cadence") {
        const Json& sub = fam["chord_map"];
        if (!sub.isObject() || sub.contains("error") || sub["findings"].isNull()) return std::nullopt;
        bool whole = false;
        for (const auto& n : sub["not_applicable"].asArray()) whole = whole || n["tick"].isNull();
        if (whole && sub["findings"].asArray().empty()) return std::nullopt;
        return sub["findings"];
    }
    return needArray(fam, "findings", "result.families." + name, file);
}

std::string listedFile(const EntryInput& in, const Json& row, const std::string& what) {
    const std::string rel = needString(row, "path", what, "steps.json").asString();
    const auto b = readBytes(in.runDir / pathFromUtf8(rel));
    if (!b) throw EvidenceError(kExitRefused, "entry.refused.recorded.missing", what + " " + rel + " missing");
    if (sha256(*b) != needString(row, "sha256", what, "steps.json").asString())
        throw EvidenceError(kExitRefused, "entry.refused.recorded.hash_mismatch", what + " " + rel + " sha256 differs");
    return *b;
}

std::vector<Json> detect(const Json& doc) { return mg::theory::fixtures::detectV1(doc); }

Json arr(const std::vector<Json>& v) { return Json(mg::JsonArray(v.begin(), v.end())); }

Json stepPassages(const EntryInput& in) {
    EntryOutput scratch;
    const Split s = readSplit(in, Reader{in, scratch});
    Json ps = Json::array();
    const fs::path root = rootOf(in);
    const std::string base = in.c("SPLIT").asString() == "dev" ? pathToUtf8(root / pathFromUtf8(std::string(kFixtures) + "/dev"))
                                                               : pathToUtf8(in.runDir / "split-gen" / pathFromUtf8(in.c("SPLIT").asString()));
    for (const auto& p : s.passages)
        ps.push(object({{"passage_id", Json(p.pid)}, {"notes", Json(p.notes)}, {"mgl", p.cad ? Json(p.mgl) : Json()},
                        {"voice", m4::strArray(p.voice)}, {"cad", Json(p.cad)}}));
    return object({{"bad_groups", m4::strArray(s.badGroups)}, {"source", Json(base)}, {"passages", ps}});
}

// MG-4624: the analysis version that steps.json names. Version 1 (also when none is named, as in the recorded run) looks
// for the polarity "negative", which no label has, and so counts no planted near miss; version 2 looks for the labels' own
// word, "hard_negative". Version 1 is never changed: the recorded result must stay reproducible.
int analysisVersion(const EntryInput& in) {
    const Json& v = in.steps["analysis_version"];
    if (v.isNull()) return 1;
    if (v.isInt() && (v.asInt() == 1 || v.asInt() == 2)) return static_cast<int>(v.asInt());
    throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json names an unknown analysis_version of E51; known: 1, 2");
}

EntryOutput analyze(const EntryInput& in) {
    const int version = analysisVersion(in);
    const Json nearMiss(version == 1 ? "negative" : "hard_negative");
    EntryOutput out;
    Reader rd{in, out};
    const Ctx cx{out, in.c("PASS").asDouble()};
    const auto& rules = allRules();
    std::set<std::string> have;
    {
        const Call c = rd.call(in.steps["help_call"]);
        if (c.ok() && c.env && c.env->isObject() && (*c.env)["result"].isObject())
            for (const auto& cmd : needArray((*c.env)["result"], "commands", "result", c.path).asArray())
                have.insert(needString(cmd, "id", "result.commands[]", c.path).asString());
    }
    if (!have.count("theory check") || !have.count("theory export-notes")) {
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("no `studio theory check` and `theory export-notes` (MG-757) in this build")},
                             {"coverage", arr({object({{"unit", Json("all passages and songs")}, {"status", Json("no_theory_commands")}})})}});
        return out;
    }
    const Split split = readSplit(in, rd);
    if (!split.badGroups.empty()) {
        Json cov = Json::array();
        for (const auto& g : split.badGroups) cov.push(object({{"unit", Json(g)}, {"status", Json("fixture_mismatch")}}));
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json(std::to_string(split.badGroups.size()) + " test group(s) differ from the frozen hashes")},
                             {"coverage", cov}});
        return out;
    }
    const auto& listed = in.steps["passages"].asArray();
    if (listed.size() != split.passages.size())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json passages do not match the split");
    std::map<std::string, std::map<std::string, std::vector<Row>>> rows;  // control -> rule -> rows
    std::map<std::string, std::vector<std::vector<double>>> pairs;         // rule -> passage clusters (passage order)
    std::map<std::string, std::pair<std::int64_t, std::int64_t>> agree;
    std::map<std::string, std::vector<Row>> subtypes;  // subtype repr -> rows (dumped by key, the order is not kept)
    std::map<std::string, Json> subtypeName;
    std::vector<Json> found, coverage, songRows;
    for (std::size_t i = 0; i < split.passages.size(); ++i) {
        const Passage& ps = split.passages[i];
        const Json& st = listed[i];
        if (st["passage_id"].asString() != ps.pid)
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json passage " + ps.pid + " out of order");
        std::vector<std::string> scored = ps.scored;
        std::vector<Json> prod;
        std::string status = "observed";
        auto keep = [&](bool cad) {
            std::vector<std::string> k;
            for (const auto& r : scored)
                if ((r == "cad.type") == cad) k.push_back(r);
            scored = k;
        };
        if (!ps.voice.empty()) {
            const auto env = checkEnv(rd, st["voice_call"], ps.pid);
            const auto got = family(env, "voice", "voice check of " + ps.pid);
            if (!got) {
                status = "voice_refused";
                keep(true);
            } else {
                for (const auto& f : got->asArray()) prod.push_back(f);
            }
        }
        if (std::find(scored.begin(), scored.end(), "cad.type") != scored.end()) {
            if (ps.noMgl) {
                status = "no_mgl";
                keep(false);
            } else {
                const auto env = checkEnv(rd, st["cad_call"], ps.pid + "|cad");
                const auto got = family(env, "cadence", "cadence check of " + ps.pid);
                if (!got) {
                    status = "cadence_refused";
                    keep(false);
                } else {
                    for (const auto& f : got->asArray()) prod.push_back(f);
                }
            }
        }
        coverage.push_back(object({{"unit", Json(ps.pid)}, {"status", Json(status)}}));
        const Json reff = parseOrThrow(listedFile(in, st["reference"], "reference of " + ps.pid), "reference of " + ps.pid);
        const Json doc = parseOrThrow(split.files.at(ps.notes), ps.notes);
        const Json det = arr(detect(doc));
        const Json prodJ = arr(prod);
        const Json& plant = ps.plant;
        for (const auto& r : scored) {
            const KeySet exp = keys(ps.label["expected"], r, ps.labelName), p = keys(prodJ, r, "theory check of " + ps.pid),
                         q = keys(reff, r, "reference of " + ps.pid), d = keys(det, r, "detector");
            KeySet cands = unite({&exp, &p, &q, &d});
            const bool neg = plant["rule"] == Json(r) && plant["polarity"] == nearMiss;
            if (neg) {
                Json k(mg::JsonArray{Json(r), Json("planted_negative"),
                                     plant["voices"].isArray() && !plant["voices"].asArray().empty() ? tupleOf(plant["voices"]) : Json::array(),
                                     plant["tick"], Json::array()});
                cands.emplace(reprTuple(k), k);
            }
            rows["product"][r].push_back({p, exp, neg});
            rows["reference"][r].push_back({q, exp, neg});
            rows["permissive"][r].push_back({cands, exp, neg});
            rows["strict"][r].push_back({KeySet{}, exp, neg});
            std::vector<double> cl;
            std::int64_t ag = 0;
            for (const auto& [repr, k] : cands) {
                const bool a = p.count(repr) > 0, b = q.count(repr) > 0, c = d.count(repr) > 0;
                cl.push_back(2.0 * a + b);
                ag += a == b && b == c;
            }
            pairs[r].push_back(cl);  // `pairs[r][pid] = ...`: one cluster per passage, in passage order
            agree[r].first += ag;
            agree[r].second += static_cast<std::int64_t>(cands.size());
            if (r == "cad.type") {
                std::map<std::string, Json> subs;
                for (const auto* s : {&exp, &p})
                    for (const auto& [repr, k] : *s) subs.emplace(reprOf(k.asArray()[1]), k.asArray()[1]);
                for (const auto& [srepr, sub] : subs) {
                    Row row;
                    for (const auto& [repr, k] : p)
                        if (reprOf(k.asArray()[1]) == srepr) row.flagged.emplace(repr, k);
                    for (const auto& [repr, k] : exp)
                        if (reprOf(k.asArray()[1]) == srepr) row.expected.emplace(repr, k);
                    row.hard = neg;
                    subtypes[srepr].push_back(row);
                    subtypeName[srepr] = sub;
                }
            }
            disagreements(found, ps.pid, r, cands, p, q, d);
        }
    }
    Json perRule = Json::object();
    for (const auto& r : rules) {
        const Json t = tally(cx, rows["product"][r]);
        perRule[r] = object({{"product", t}, {"verdict", Json(verdict(cx, t))}});
    }
    Json controls = Json::object();
    std::vector<std::string> inside;
    for (const char* c : {"permissive", "strict"}) {
        Json byRule = Json::object();
        for (const auto& r : rules) {
            Json t = tally(cx, rows[c][r]);
            const Json t2 = tally(cx, rows[c][r]);  // dict(tally(...), verdict=verdict(tally(...))): two tallies
            t["verdict"] = Json(verdict(cx, t2));
            byRule[r] = t;
        }
        controls[c] = byRule;
    }
    for (const char* c : {"permissive", "strict"})
        for (const auto& r : rules)
            if (controls[c][r]["verdict"].asString() == "holds") inside.push_back(std::string(c) + "/" + r);
    Json kap = Json::object();
    for (const auto& r : rules) {
        std::vector<std::vector<double>> clusters;
        for (const auto& c : pairs[r])
            if (!c.empty()) clusters.push_back(c);
        if (!clusters.empty()) out.clusterBootstraps.push(Json(static_cast<std::int64_t>(clusters.size())));  // MG-721
        out.statsCalls.push(object({{"function", Json("cluster_bootstrap_ci")}, {"method", Json("cluster_bootstrap_ci")}}));
        kap[r] = xs::clusterBootstrapCi(clusters, kappa, static_cast<int>(in.c("RESAMPLES").asInt()),
                                        static_cast<std::uint64_t>(in.c("BOOT_SEED").asInt()), 0.95, "cohen_kappa");
    }
    // the song stratum
    const auto& songs = in.steps["songs"].asArray();
    for (const auto& u : songs) {
        const std::string unit = u["unit"].asString();
        const Call c = rd.call(u["export_call"]);
        const std::string notes = u["notes"].asString();
        std::error_code ec;
        const bool file = fs::is_regular_file(in.runDir / pathFromUtf8(notes), ec);
        if (!c.ok()) {
            rd.exclude(unit, "recorded input " + c.refused);
            coverage.push_back(object({{"unit", Json(unit)}, {"status", Json("excluded")}}));
            continue;
        }
        if (c.timeout || !c.env || !file) {
            rd.exclude(unit, c.timeout ? "timeout" : "export exit " + c.codeText());
            coverage.push_back(object({{"unit", Json(unit)}, {"status", Json("excluded")}}));
            continue;
        }
        const auto got = family(checkEnv(rd, u["check_call"], unit), "voice", "voice check of " + unit);
        if (!got) {
            coverage.push_back(object({{"unit", Json(unit)}, {"status", Json("voice_refused")}}));
            continue;
        }
        coverage.push_back(object({{"unit", Json(unit)}, {"status", Json("observed")}}));
        const auto nb = readBytes(in.runDir / pathFromUtf8(notes));
        const Json doc = parseOrThrow(nb.value_or(""), notes);
        const Json reff = parseOrThrow(listedFile(in, u["reference"], "reference of " + unit), "reference of " + unit);
        const Json det = arr(detect(doc));
        for (const auto& r : rules) {
            if (r == "cad.type") continue;
            const KeySet p = keys(*got, r, "theory check of " + unit), q = keys(reff, r, "reference of " + unit),
                         d = keys(det, r, "detector");
            disagreements(songRows, unit, r, unite({&p, &q, &d}), p, q, d);
        }
    }
    Json counts = Json::object();
    for (const auto& [where, ds] : {std::pair<const char*, const std::vector<Json>*>{"labelled", &found}, {"songs", &songRows}})
        for (const auto& d : *ds) {
            const std::string k = std::string(where) + "/" + d["category"].asString();
            counts[k] = Json(counts[k].asInt() + 1);
        }
    writeRunJson(in, out, "per-rule.json", clean(object({{"product", perRule}, {"controls", controls}})));
    writeRunJson(in, out, "disagreements.json", object({{"counts", counts}, {"labelled", arr(found)}, {"songs", arr(songRows)}}));
    Json reference = Json::object(), f1 = Json::object(), hnfa = Json::object(), three = Json::object(), subs = Json::object();
    for (const auto& r : rules) reference[r] = tally(cx, rows["reference"][r]);
    for (const auto& r : rules) {
        f1[r] = perRule[r]["product"]["f1"];
        hnfa[r] = perRule[r]["product"]["hard_negative_false_alarms"];
    }
    for (const auto& [srepr, v] : subtypes) subs[m4::pyStr(subtypeName[srepr])] = tally(cx, v);
    for (const auto& r : rules) {
        const auto [a, n] = agree[r];
        three[r] = object({{"agree", Json(a)}, {"candidates", Json(n)},
                           {"share", n ? Json(static_cast<double>(a) / static_cast<double>(n)) : Json()}});
    }
    Json secondary = object({{"reference", reference}, {"kappa", kap}, {"disagreements", counts}, {"f1", f1},
                             {"hard_negative_false_alarms", hnfa}, {"cadence_subtypes", subs},
                             {"three_way_agreement", three}});
    if (version != 1) secondary["analysis_version"] = Json(static_cast<std::int64_t>(version));
    std::vector<std::string> unscored, failing, open;
    for (const auto& r : rules) {
        const std::string v = perRule[r]["verdict"].asString();
        if (v == "unscored") unscored.push_back(r);
        if (v == "fails") failing.push_back(r);
        if (v == "undetermined") open.push_back(r);
    }
    auto join = [](const std::vector<std::string>& v) {
        std::string s;
        for (std::size_t i = 0; i < v.size(); ++i) s += (i ? ", " : "") + v[i];
        return s;
    };
    if (!inside.empty() || !unscored.empty()) {
        const std::string why = !inside.empty() ? "control inside the passing range: " + join(inside)
                                                : "no scored instance: " + join(unscored);
        out.result = clean(object({{"outcome", Json("not_estimable")}, {"reason", Json(why)}, {"coverage", arr(coverage)},
                                   {"secondary", secondary}}));
        return out;
    }
    std::vector<double> lows;
    for (const auto& r : rules) {
        const auto& pr = perRule[r]["product"];
        lows.push_back(pyMin({pr["precision_ci"].asArray()[0].asDouble(), pr["recall_ci"].asArray()[0].asDouble()}));
    }
    Json ctl = Json::object();
    for (const char* c : {"permissive", "strict"}) {
        Json byRule = Json::object();
        for (const auto& r : rules) byRule[r] = controls[c][r]["verdict"];
        ctl[c] = byRule;
    }
    Json res = object({
        {"outcome", Json(!failing.empty() ? "contrary" : (!open.empty() ? "null" : "support"))},
        {"primary", object({{"metric", Json("per-rule product precision and recall against construction labels (Wilson 95%); "
                                            "estimate = the smallest lower bound over rules")},
                            {"estimate", Json(pyMin(lows))}, {"per_rule", perRule}, {"controls", ctl},
                            {"mde", Json("not_applicable: per-rule check against a fixed bar (no test, no p)")}})},
        {"secondary", secondary},
        {"coverage", arr(coverage)},
    });
    if (!failing.empty()) res["reason"] = Json("rule(s) failing the 0.90 bar: " + join(failing));
    else if (!open.empty()) res["reason"] = Json("undetermined rule(s): " + join(open));
    out.result = clean(res);
    return out;
}

}  // namespace

EntryDef e51Entry() {
    EntryDef e;
    e.id = "E51";
    e.summary = "theory-checker precision, recall and disagreement (MG-808, R6-179; migrated by MG-940)";
    e.constants = constants();
    e.methods = {"wilson_ci", "cluster_bootstrap_ci (cohen_kappa, the entry's local formula)"};
    e.deviations = {};
    e.analyze = analyze;
    e.steps = {{"passages", stepPassages}};
    return e;
}

}  // namespace mgevidence::entries
