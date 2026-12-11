// E42 brief-paraphrase robustness of the offline parser (MG-799, R6-144; migrated by MG-941, Round 7 M4): the analysis
// of scripts/experiments/e42/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list makes the old calls in the old order (the neutral probe, then per brief the original and each
// paraphrase as `song create --brief FILE --until generate --plan-out FILE`, then the mock pipeline check) and writes
// the brief and mock-script files they read. Its call plan needs one answer from here (`entry step --step set`: the
// MG-713 set checked against its manifest and the briefs). This file reads the recorded replies and the written plans,
// takes the plan fields and the pair comparison from mg_core (MG-928, the functions `studio validity plan-fields`
// wraps), computes explicit-field agreement with a brief-cluster percentile bootstrap (rounded to 6 places), the
// per-field, per-class, silent-default and parse-failure rates and the mock summary, writes pairs.json and
// agreement.json and returns the old result. A check against a frozen threshold: no p, no claim family.
// `entry step --step pair-fields` gives the pair rows only (class I parse records: no rate, interval or outcome).
#include "entry.h"
#include "m4common.h"
#include "pyjson.h"

#include "canonjson.h"
#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/analysis/plan_fields.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
namespace pf = mg::analysis::planfields;
using mg::Json;
using m4::Call;
using m4::Reader;

Json object(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}

const std::vector<std::string> kExplicit = {"tempo", "metre", "key", "length_bars", "section_count"};
const std::vector<std::string> kFields = {"tempo", "metre", "key", "length_bars", "section_count", "genre", "section_names"};

std::vector<std::string> deviations() {
    return {
        "E42 method note: the entry names `studio song create --until plan`; that stage prints no field values, so the "
        "MG-716 harness path is used (`--until generate --plan-out`, fields read from the generation plan).",
        "E42 method note: the entry says the paraphrase manifest hash is in the entry; its text carries none. The pin is the "
        "MG-713 manifest tests/r6/metamorphic/briefs/manifest.json (every file's sha256 checked before any call).",
        "E42 method note: the set tags paraphrases with three Bhagat and Hovy classes (synonym substitution, filler "
        "insertion, change of voice) onto which MG-713's README maps the entry's six class names; per-class agreement is "
        "reported for the tags present.",
    };
}

std::vector<Constant> constants() {
    Json briefs = Json::array();
    for (int n = 1; n <= 24; ++n) briefs.push(Json((n < 10 ? "main-0" : "main-") + std::to_string(n)));
    return {
        {"THRESHOLD", Json(0.90), false},
        {"RESAMPLES", Json(std::int64_t{10000}), true},
        {"BRIEFS", briefs, false},
        {"SEED", Json("20261203"), false},
        {"SONG", Json("tests/fixtures/r6/main/songs/main-01.mgl"), false},
        {"SET_DIR", Json("tests/r6/metamorphic/briefs"), false},
        {"EXPLICIT", m4::strArray(kExplicit), false},
        {"FIELDS", m4::strArray(kFields), false},
        {"DEVIATIONS", m4::strArray(deviations()), false},
        {"ROBUST_PROBE_TEXT", Json("A song."), false},  // validity.ROBUST_PROBE_TEXT, the neutral probe brief
    };
}

bool truthy(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return v.asBool();
        case Json::Type::Int: return v.asInt() != 0;
        case Json::Type::Double: return v.asDouble() != 0.0;
        case Json::Type::String: return !v.asString().empty();
        default: return v.size() != 0;
    }
}

fs::path rootOf(const EntryInput& in) {
    return pathFromUtf8(needString(in.steps, "root", "steps", "steps.json").asString());
}

std::string readLf(const fs::path& p, const std::string& what) {
    const auto b = readBytes(p);
    if (!b) throw EvidenceError(kExitIo, "entry.io.input", "cannot read " + what);  // the old read_lf raised
    std::string out;
    out.reserve(b->size());
    for (std::size_t i = 0; i < b->size(); ++i) {
        if ((*b)[i] == '\r' && i + 1 < b->size() && (*b)[i + 1] == '\n') continue;
        out += (*b)[i];
    }
    return out;
}

Json parseOrThrow(const std::string& text, const std::string& what) {
    std::string why;
    const auto doc = parseJson(text, &why);
    if (!doc) throw EvidenceError(kExitValidation, "entry.validation.input", what + " is not JSON " + why);
    return *doc;
}

// ---------------------------------------------------------------------------------------------------------- set
struct Set {
    std::vector<std::string> problems;
    std::vector<Json> docs;  // in BRIEFS order
};

Set readSet(const EntryInput& in) {
    Set s;
    const fs::path dir = rootOf(in) / pathFromUtf8(in.c("SET_DIR").asString());
    const Json man = parseOrThrow(readLf(dir / "manifest.json", "the paraphrase manifest"), "the paraphrase manifest");
    const Json files = truthy(man["files"]) ? man["files"] : Json::object();
    for (const auto& [name, want] : files.asObject())  // sorted(files.items())
        if (!(Json(sha256(readLf(dir / pathFromUtf8(name), name))) == want)) s.problems.push_back(name);
    if (s.problems.empty())
        for (const auto& b : in.c("BRIEFS").asArray())
            if (!files.contains(b.asString() + ".json")) s.problems.push_back(b.asString());
    if (!s.problems.empty()) return s;
    for (const auto& b : in.c("BRIEFS").asArray())
        s.docs.push_back(parseOrThrow(readLf(dir / pathFromUtf8(b.asString() + ".json"), b.asString()), b.asString()));
    return s;
}

// ------------------------------------------------------------------------------------------------------- plans
struct Plan {
    std::string status;  // excluded, parse_failure, observed
    Json fields;         // observed only
    std::vector<std::string> announced;
    Json result;         // env.get("result") or {}
};

std::string readText(const fs::path& p) {  // Path.read_text: universal newlines
    const auto b = readBytes(p);
    std::string out;
    if (!b) return out;
    for (std::size_t i = 0; i < b->size(); ++i) {
        const char ch = (*b)[i];
        if (ch == '\r') {
            out += '\n';
            if (i + 1 < b->size() && (*b)[i + 1] == '\n') ++i;
        } else {
            out += ch;
        }
    }
    return out;
}

// plan(): one prose-only brief to its generation plan, over the recorded call and the written plan file.
Plan plan(const EntryInput& in, const Reader& rd, const Json& call, const std::string& name) {
    Plan p;
    p.result = Json::object();
    const Call c = rd.call(call);
    if (!c.ok()) {
        rd.exclude(name, "recorded input " + c.refused);
        p.status = "excluded";
        return p;
    }
    if (c.timeout || !c.env) {
        rd.exclude(name, c.timeout ? "timeout" : "crash exit " + c.codeText());
        p.status = "excluded";
        return p;
    }
    if (truthy((*c.env)["result"])) p.result = (*c.env)["result"];
    const fs::path file = in.runDir / "cells" / pathFromUtf8(name) / "plan.mgl";
    std::error_code ec;
    if (c.code != 0 || !fs::is_regular_file(file, ec)) {
        p.status = "parse_failure";
        return p;
    }
    // contract key table: result.genre.used and .fallback_announced are written on every exit-0 path of `song create`
    // (src/cli/studio/studio_song.cpp:526), so they are required (condition 10: a missing one fails the analysis, exit 5)
    const Json& res = rd.result(c, "song create of " + name);
    const Json& genre = needObject(res, "genre", "result", c.path);
    const Json& used = need(genre, "used", "result.genre", c.path);
    auto fields = pf::planFields(readText(file), used);
    if (!fields.ok())  // the old plan_fields raised ValueError: the run fails (condition 5, a crash)
        throw EvidenceError(kExitValidation, "entry.validation.plan_fields", name + ": " + fields.error().message);
    p.fields = fields.value();
    if (truthy(need(genre, "fallback_announced", "result.genre", c.path))) p.announced = {"genre"};
    p.status = "observed";
    return p;
}

struct Pairs {
    std::string probeStatus;
    std::vector<Json> rows, coverage;
};

Pairs pairRows(const EntryInput& in, const Reader& rd, const Set& set) {
    Pairs out;
    const Plan probe = plan(in, rd, in.steps["probe_call"], "probe");
    out.probeStatus = probe.status;
    if (probe.status != "observed") return out;
    Json defaults = Json::object();
    for (const auto& f : pf::fieldNames()) defaults[f] = probe.fields[f];
    const auto& listed = in.steps["docs"].asArray();
    if (listed.size() != set.docs.size())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json docs do not match the briefs");
    for (std::size_t i = 0; i < set.docs.size(); ++i) {
        const Json& d = set.docs[i];
        const Json& ld = listed[i];
        const std::string brief = m4::pyStr(d["brief_id"]);
        const Plan orig = plan(in, rd, ld["orig_call"], "offline/" + brief + "-orig");
        const auto& paras = d["paraphrases"].asArray();
        const auto& lp = ld["paraphrases"].asArray();
        if (lp.size() != paras.size())
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json paraphrases of " + brief + " differ");
        for (std::size_t j = 0; j < paras.size(); ++j) {
            const Json& p = paras[j];
            const std::string pid = m4::pyStr(p["id"]);
            std::set<std::string> classes;
            std::vector<std::string> tv;  // sorted(t["id"] ...): a list, duplicates kept
            for (const auto& t : p["templates"].asArray()) {
                classes.insert(m4::pyStr(t["class"]));
                tv.push_back(m4::pyStr(t["id"]));
            }
            std::sort(tv.begin(), tv.end());
            Json row = object({{"id", p["id"]}, {"brief", d["brief_id"]}, {"arm", Json("offline")}, {"label", Json("offline")},
                               {"is_model_result", Json(false)}, {"classes", m4::strArray({classes.begin(), classes.end()})},
                               {"templates", m4::strArray(tv)}, {"parse_failure", Json()}, {"fields", Json()}});
            if (orig.status == "excluded") {
                row["status"] = Json("excluded: original");
            } else {
                const Plan para = plan(in, rd, lp[j]["call"], "offline/" + pid);
                row["status"] = Json(para.status == "excluded" ? "excluded" : "observed");
                if (para.status == "parse_failure" || orig.status == "parse_failure")
                    row["parse_failure"] = Json(para.status == "parse_failure" ? "paraphrase" : "original");
                else if (para.status == "observed")
                    row["fields"] = pf::compare(orig.fields, para.fields, p["targets"], p["text"].asString(), defaults,
                                                para.announced);
            }
            if (row["status"].asString() == "observed") {
                const Json& f = row["fields"];
                bool agree = truthy(f);
                for (const auto& k : kExplicit) agree = agree && f[k]["verdict"] == Json("same");
                row["agree"] = Json(agree);
            }
            out.coverage.push_back(object({{"pair", p["id"]}, {"status", row["status"]}}));
            out.rows.push_back(row);
        }
    }
    return out;
}

// ------------------------------------------------------------------------------------------------------- rates
struct Rater {
    const EntryInput& in;
    EntryOutput& out;
    const std::vector<Json>& seen;

    Json rate(const std::function<double(const Json&)>& value, const std::function<bool(const Json&)>& keep) const {
        std::vector<std::vector<double>> cl;
        for (const auto& b : in.c("BRIEFS").asArray()) {
            std::vector<double> c;
            for (const auto& r : seen)
                if (r["brief"] == b && keep(r)) c.push_back(value(r));
            if (!c.empty()) cl.push_back(c);
        }
        if (cl.empty()) return object({{"rate", Json()}, {"interval", Json()}, {"pairs", Json(std::int64_t{0})},
                                       {"briefs", Json(std::int64_t{0})}});
        out.statsCalls.push(object({{"function", Json("cluster_bootstrap_ci")}, {"method", Json("cluster_bootstrap_ci")}}));
        out.clusterBootstraps.push(Json(static_cast<std::int64_t>(cl.size())));  // MG-721
        const Json r = xs::clusterBootstrapCi(cl, xs::mean, static_cast<int>(in.c("RESAMPLES").asInt()),
                                              static_cast<std::uint64_t>(std::stoll(in.c("SEED").asString())), 0.95, "statistic");
        const auto& iv = r["interval"].asArray();
        return object({{"rate", Json(pyRound(r["estimate"].asDouble(), 6))},
                       {"interval", Json(mg::JsonArray{Json(pyRound(iv[0].asDouble(), 6)), Json(pyRound(iv[1].asDouble(), 6))})},
                       {"pairs", r["n_units"]}, {"briefs", r["n_clusters"]}});
    }
};

// mock_check over the recorded calls (pipeline check only, never analysed).
Json mockCheck(const EntryInput& in, const Reader& rd) {
    const Json& m = in.steps["mock"];
    Json rows = Json::array();
    const Json& imp = m["import_exit"];
    if (!(imp == Json(std::int64_t{0})))
        return object({{"status", Json("setup import exit " + (imp.isNull() ? std::string("None") : m4::pyStr(imp)))}, {"rows", rows}});
    for (const auto& [word, key] : {std::pair<const char*, const char*>{"consent", "consent_call"}, {"budget", "budget_call"}}) {
        const Call c = rd.call(m[key]);
        const std::string code = c.ok() ? c.codeText() : "None";
        if (!c.ok() || c.timeout || c.code != 0)
            return object({{"status", Json(std::string("setup ") + word + " exit " + code)}, {"rows", rows}});
    }
    for (const auto& r : m["rows"].asArray()) {
        const std::string pid = r["id"].asString();
        const Plan reply = plan(in, rd, r["reply_call"], "mock-replies/" + pid);
        if (reply.status != "observed") {
            rows.push(object({{"id", Json(pid)}, {"arm", Json("mock")}, {"label", Json("mock")},
                              {"is_model_result", Json(false)}, {"status", Json("no_reply")}}));
            continue;
        }
        const Plan p = plan(in, rd, r["call"], "mock/" + pid);
        rows.push(object({{"id", Json(pid)}, {"arm", Json("mock")}, {"label", Json("mock")}, {"is_model_result", Json(false)},
                          {"status", Json(p.status)},
                          {"provider_is_mock", Json(p.result["provider"]["is_mock"] == Json(true))}}));
    }
    return object({{"status", Json("ran")}, {"rows", rows}});
}

Json notEstimable(const std::string& reason, Json coverage) {
    return object({{"outcome", Json("not_estimable")}, {"reason", Json(reason)}, {"coverage", std::move(coverage)}});
}

Json stepSet(const EntryInput& in) {
    const Set s = readSet(in);
    Json docs = Json::array();
    for (const auto& d : s.docs) {
        Json ps = Json::array();
        for (const auto& p : d["paraphrases"].asArray()) ps.push(object({{"id", p["id"]}, {"text", p["text"]}}));
        docs.push(object({{"brief_id", d["brief_id"]}, {"original", d["original"]}, {"paraphrases", ps}}));
    }
    return object({{"problems", m4::strArray(s.problems)}, {"docs", docs}, {"probe_text", in.c("ROBUST_PROBE_TEXT")}});
}

Json stepPairFields(const EntryInput& in) {
    EntryOutput scratch;
    const Reader rd{in, scratch};
    const Set s = readSet(in);
    if (!s.problems.empty()) return object({{"set_problems", m4::strArray(s.problems)}, {"pairs", Json::array()}});
    const Pairs p = pairRows(in, rd, s);
    return object({{"probe", Json(p.probeStatus)}, {"pairs", Json(mg::JsonArray(p.rows.begin(), p.rows.end()))}});
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Reader rd{in, out};
    const Set set = readSet(in);
    if (!set.problems.empty()) {
        std::string list;
        Json cov = Json::array();
        for (std::size_t i = 0; i < set.problems.size(); ++i) {
            list += (i ? ", " : "") + set.problems[i];
            cov.push(object({{"file", Json(set.problems[i])}, {"status", Json("sha256 differs or missing")}}));
        }
        out.result = notEstimable("paraphrase set differs from its frozen manifest: " + list, cov);
        return out;
    }
    const Pairs pr = pairRows(in, rd, set);
    if (pr.probeStatus != "observed") {
        out.result = notEstimable("the neutral probe failed (" + pr.probeStatus + ")",
                                  Json(mg::JsonArray{object({{"unit", Json("probe")}, {"status", Json(pr.probeStatus)}})}));
        return out;
    }
    std::vector<Json> seen;
    for (const auto& r : pr.rows)
        if (r["status"].asString() == "observed") seen.push_back(r);
    const Json coverage(mg::JsonArray(pr.coverage.begin(), pr.coverage.end()));
    if (seen.empty()) {
        out.result = notEstimable("no pair observed", coverage);
        return out;
    }
    const Rater rt{in, out, seen};
    auto all = [](const Json&) { return true; };
    auto agreeV = [](const Json& r) { return r["agree"].asBool() ? 1.0 : 0.0; };
    const Json primary = rt.rate(agreeV, all);
    Json fields = Json::object();
    for (const auto& f : kFields)
        fields[f] = rt.rate([f](const Json& r) { return truthy(r["fields"]) && r["fields"][f]["verdict"] == Json("same") ? 1.0 : 0.0; },
                            all);
    std::set<std::string> classNames;
    for (const auto& r : seen)
        for (const auto& c : r["classes"].asArray()) classNames.insert(c.asString());
    Json classes = Json::object();
    for (const auto& c : classNames)
        classes[c] = rt.rate(agreeV, [c](const Json& r) {
            for (const auto& x : r["classes"].asArray())
                if (x.asString() == c) return true;
            return false;
        });
    Json silent = Json::object();
    for (const auto& f : kFields)
        silent[f] = rt.rate([f](const Json& r) { return r["fields"][f]["target_check"] == Json("silent_default") ? 1.0 : 0.0; },
                            [f](const Json& r) { return truthy(r["fields"]) && truthy(r["fields"][f]["stated"]); });
    const Json failures = rt.rate([](const Json& r) { return r["parse_failure"].isNull() ? 0.0 : 1.0; }, all);
    const Json mock = mockCheck(in, rd);
    const Json threshold = in.c("THRESHOLD");
    const Json agreement = object({{"primary", primary}, {"fields", fields}, {"classes", classes}, {"silent_defaults", silent},
                                   {"parse_failures", failures}, {"threshold", threshold}});
    writeRunJson(in, out, "pairs.json",
                 object({{"pairs", Json(mg::JsonArray(pr.rows.begin(), pr.rows.end()))}, {"mock", mock["rows"]}}));
    writeRunJson(in, out, "agreement.json", agreement);
    const double lo = primary["interval"].asArray()[0].asDouble(), hi = primary["interval"].asArray()[1].asDouble();
    const double th = threshold.asDouble();
    std::vector<std::string> lowFields;
    for (const auto& f : kExplicit)
        if (fields[f]["rate"].isNumber() && fields[f]["rate"].asDouble() < th) lowFields.push_back(f);
    std::string outcome, reason;
    const std::string rateText = m4::pyStr(primary["rate"]), loT = m4::pyStr(Json(lo)), hiT = m4::pyStr(Json(hi)),
                      thT = m4::pyStr(threshold);
    if (hi < th || !lowFields.empty()) {
        std::vector<std::string> names(classNames.begin(), classNames.end());
        std::stable_sort(names.begin(), names.end(), [&](const std::string& a, const std::string& b) {
            return classes[a]["rate"].asDouble() < classes[b]["rate"].asDouble();
        });
        std::string low;
        for (std::size_t i = 0; i < lowFields.size(); ++i) low += (i ? ", " : "") + lowFields[i];
        outcome = "contrary";
        reason = "explicit-field agreement " + rateText + " [" + loT + ", " + hiT + "] against " + thT + "; fields below " +
                 thT + ": " + (low.empty() ? "none" : low) + "; weakest class: " + (names.empty() ? "" : names[0]);
    } else if (lo >= th) {
        outcome = "support";
    } else {
        outcome = "null";
        reason = "agreement " + rateText + " [" + loT + ", " + hiT + "] not distinguishable from " + thT;
    }
    Json excluded = Json::array();
    for (const auto& c : pr.coverage)
        if (c["status"].asString() != "observed") excluded.push(c);
    Json explicitRates = Json::object();
    for (const auto& f : kExplicit) explicitRates[f] = fields[f]["rate"];
    std::int64_t labelled = 0;
    for (const auto& r : mock["rows"].asArray()) labelled += r["label"] == Json("mock");
    Json res = object({
        {"outcome", Json(outcome)},
        {"primary", object({{"metric", Json("explicit-field agreement (tempo, metre, key, length, section count equal to the "
                                            "original's)")},
                            {"estimate", primary["rate"]}, {"interval", primary["interval"]}, {"lower_bound", Json(lo)},
                            {"threshold", threshold}, {"fields", explicitRates}, {"n_units", primary["pairs"]},
                            {"n_clusters", primary["briefs"]},
                            {"mde", Json("not_applicable: check against a frozen threshold (precision only, no p)")}})},
        {"secondary", object({{"agreement", object({{"fields", fields}, {"classes", classes}})}, {"silent_defaults", silent},
                              {"parse_failures", failures}, {"excluded", excluded},
                              {"mock", object({{"status", mock["status"]},
                                               {"rows", Json(static_cast<std::int64_t>(mock["rows"].size()))},
                                               {"labelled", Json(labelled)},
                                               {"note", Json("pipeline check only, never analysed or a model result")}})},
                              {"paraphrase_set", Json(in.c("SET_DIR").asString() + "/manifest.json")}})},
        {"coverage", coverage},
    });
    if (!reason.empty()) res["reason"] = Json(reason);
    out.result = res;
    return out;
}

}  // namespace

EntryDef e42Entry() {
    EntryDef e;
    e.id = "E42";
    e.summary = "brief-paraphrase robustness of the offline parser (MG-799, R6-144; migrated by MG-941)";
    e.constants = constants();
    e.methods = {"cluster_bootstrap_ci"};
    e.deviations = deviations();
    e.analyze = analyze;
    e.steps = {{"set", stepSet}, {"pair-fields", stepPairFields}};
    return e;
}

}  // namespace mgevidence::entries
