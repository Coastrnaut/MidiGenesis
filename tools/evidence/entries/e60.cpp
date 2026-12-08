// MG-947 (Round 7 M7): E60 X4c stale-base refusal on planted edit cases (MG-816, R6-225) as an entry analysis of
// mg_evidence. Port of scripts/experiments/e60/analysis.py at the oracle revision (99dda71f1): make_cases (through the
// core generator of `studio lab lock-cases`, MG-922), editable, the edit plan of run_case, crashed, rate and analyze.
// The step list (scripts/experiments/e60/analysis.py) keeps the per-case loop: per case `studio info`, `studio snapshot
// --out song.json --overwrite` (kept as inputs/<case>.song.json with its sha256), `entry step --step plan`, the
// intervening `edit apply` for stale classes and the case's `edit apply`.
//
// Reversible decisions (slot-3, 2026-12-07; specs/947 research Y4/Y5):
//  Y4. `entry step --step cases` checks the frozen case set; `entry step --step plan` answers the last case of
//      steps.json from its recorded `info` reply and kept snapshot. analyze recomputes every plan from the same files.
//  Y5. The workspace import is the runner's setup attempt (not recorded); its exit and whether an envelope came back
//      are in steps.json.
//  A recorded call the MG-909 reader refuses excludes the case with "recorded input <reason>" (no old counterpart:
//  the old script had no recorded inputs).
#include "entry.h"
#include "m7common.h"
#include "pyjson.h"

#include "canonjson.h"
#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/analysis/lock_cases.h"
#include "pyfmt.h"

#include <algorithm>
#include <map>

namespace mgevidence::entries {

using mg::Json;

namespace {

const char* const kCasesFile = "scripts/experiments/e60/cases.json";

std::vector<std::string> deviations() {
    return {
        "E60 method note: workspaces are created with `midigenesis_ws import SONG --into DIR --format mgl --seed 20261203` "
        "(the studio catalog's documented setup for a {project}; no studio command creates a workspace), run by the "
        "runner's ctx.workspace_import; the head is read with `studio info` and edits go through `studio edit apply`.",
        "E60 method note: the entry's `studio do` is read as the studio CLI; every edit uses the R6-067 edit-op command "
        "`studio edit apply --ops FILE --base-revision BASE`, the studio command that takes a base revision.",
    };
}

std::vector<std::string> songIds() {
    std::vector<std::string> out;
    for (int n : {1, 4, 7, 10, 13, 16, 19, 22}) {
        char b[16];
        std::snprintf(b, sizeof b, "main-%02d", n);
        out.push_back(b);
    }
    return out;
}

std::vector<Constant> constants() {
    return {
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"SONG_IDS", m4::strArray(songIds()), true},
        {"CLASSES", m4::strArray({"control", "stale_disjoint", "stale_conflict"}), false},
        {"PER_CLASS", Json(std::int64_t{5}), true},
        {"SEED", Json(std::int64_t{20261203}), false},
        {"DEVIATIONS", m4::strArray(deviations()), false},
    };
}

bool truthy(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return v.asBool();
        case Json::Type::Int: return v.asInt() != 0;
        case Json::Type::Double: return v.asDouble() != 0.0;
        case Json::Type::String: return !v.asString().empty();
        case Json::Type::Array: return !v.asArray().empty();
        default: return !v.asObject().empty();
    }
}

// `(obj or {}).get(key)` of the old script, for a JSON value that may be null or not an object.
Json get(const Json& obj, const char* key) {
    if (!obj.isObject() || !truthy(obj)) return Json();
    return obj.contains(key) ? obj[key] : Json();
}

bool jsonLess(const Json& a, const Json& b) {
    if (a.isNumber() && b.isNumber()) return m4::pyLess(a, b);
    if (a.isString() && b.isString()) return a.asString() < b.asString();
    return false;
}

// The frozen case set (ported make_cases with the constants after overrides).
Json makeCases(const EntryInput& in) {
    return mg::analysis::e60Cases(m4::strList(in.c("SONG_IDS")), static_cast<int>(in.c("PER_CLASS").asInt()));
}

bool casesOk(const EntryInput& in) {
    const auto bytes = m7::rootFile(in, kCasesFile);
    if (!bytes) throw EvidenceError(kExitIo, "entry.io.cases", std::string(kCasesFile) + " missing under the root");
    const auto frozen = parseJson(*bytes);
    if (!frozen) throw EvidenceError(kExitValidation, "entry.validation.cases", std::string(kCasesFile) + " is not JSON");
    return pyEqual(*frozen, makeCases(in));
}

struct Note {
    Json id, velocity;
};

// editable(): (head revision, sorted editable notes) or nullopt (no head, info or snapshot failed, no snapshot file).
struct Editable {
    Json head;
    std::vector<Note> notes;
    bool ok = false;
};

std::optional<Editable> editable(const m4::Reader& rd, const Json& c, std::string& refused) {
    const m4::Call info = rd.call(c["info_call"]);
    if (!info.ok()) { refused = info.refused; return std::nullopt; }
    const m4::Call snap = rd.call(c["snapshot_call"]);
    if (!snap.ok()) { refused = snap.refused; return std::nullopt; }
    Editable e;
    const Json env = info.env ? *info.env : Json();
    if (!info.timeout && info.code == 0) e.head = get(get(get(env, "result"), "head"), "revision");
    const auto doc = m7::keptJson(rd.in, rd.out, c["snapshot"]);
    if (e.head.isNull() || snap.timeout || snap.code != 0 || !doc) return e;  // (None, None)
    std::vector<Note> notes;
    const Json tracks = get(*doc, "tracks");
    if (tracks.isArray())
        for (const auto& t : tracks.asArray()) {
            if (truthy(get(t, "locked"))) continue;
            const Json ns = get(t, "notes");
            if (!ns.isArray()) continue;
            for (const auto& n : ns.asArray())
                if (!truthy(n.asArray().at(6))) notes.push_back({n.asArray().at(0), n.asArray().at(4)});
        }
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) {
        if (jsonLess(a.id, b.id)) return true;
        if (jsonLess(b.id, a.id)) return false;
        return jsonLess(a.velocity, b.velocity);
    });
    e.notes = std::move(notes);
    e.ok = true;
    return e;
}

std::string opsText(const Json& note, std::int64_t velocity) {
    return "[{\"op\": \"modify\", \"note\": " + pyDumpsLine(note) + ", \"velocity\": " + std::to_string(velocity) + "}]";
}

struct Plan {
    std::string status;  // non-empty: not observed
    Json base;
    Json intervening;    // ops text or null
    Json target;
};

Plan planOf(const Json& cs, const Editable& e) {
    Plan p;
    if (!e.ok || e.notes.size() < 2) {
        p.status = "not_observed: no head or fewer than two editable notes";
        return p;
    }
    const auto n = static_cast<std::int64_t>(e.notes.size());
    const std::int64_t rank = cs["note_rank"].asInt();
    const Note& a = e.notes[static_cast<std::size_t>(m7::pyMod(rank, n))];
    const Note& b = e.notes[static_cast<std::size_t>(m7::pyMod(rank + 1, n))];
    const std::string cls = cs["class"].asString();
    p.base = e.head;
    if (cls != "control") p.intervening = Json(opsText(a.id, m7::pyMod(a.velocity.asInt(), 126) + 1));
    const Note& t = (cls == "control" || cls == "stale_conflict") ? a : b;
    p.target = Json(opsText(t.id, m7::pyMod(t.velocity.asInt() + 50, 126) + 1));
    return p;
}

// crashed(): the exclusion and the status text, or "" when the call ended normally.
std::string crashed(const m4::Reader& rd, const std::string& key, const m4::Call& c) {
    const bool noEnv = !c.env;
    if (c.timeout || c.code == 1 || (c.code != 0 && noEnv)) {
        rd.exclude(key, c.timeout ? "timeout" : "crash exit " + std::to_string(c.code));
        return c.timeout ? "excluded:timeout" : "excluded:exit " + std::to_string(c.code);
    }
    return "";
}

Json errCode(const m4::Call& c) { return get(get(c.env ? *c.env : Json(), "error"), "code"); }

Json row(const Json& cs, const std::string& status) {
    Json r = cs;
    r["status"] = Json(status);
    r["committed"] = Json();
    r["error_code"] = Json();
    return r;
}

Json runCase(const m4::Reader& rd, const Json& cs, const Json& c) {
    std::string refused;
    const auto e = editable(rd, c, refused);
    const std::string id = cs["case"].asString();
    if (!refused.empty()) {
        rd.exclude(id, "recorded input " + refused);
        return row(cs, "excluded:recorded input " + refused);
    }
    const Plan p = planOf(cs, *e);
    if (!p.status.empty()) return row(cs, p.status);
    if (p.intervening.isString()) {
        const m4::Call iv = rd.call(c["intervening_call"]);
        if (!iv.ok()) {
            rd.exclude(id + "|intervening", "recorded input " + iv.refused);
            return row(cs, "excluded:recorded input " + iv.refused);
        }
        const std::string bad = crashed(rd, id + "|intervening", iv);
        if (!bad.empty()) return row(cs, bad);
        if (iv.code != 0) return row(cs, "not_observed: intervening edit refused (" + m4::pyStr(errCode(iv)) + ")");
    }
    const m4::Call tg = rd.call(c["target_call"]);
    if (!tg.ok()) {
        rd.exclude(id, "recorded input " + tg.refused);
        return row(cs, "excluded:recorded input " + tg.refused);
    }
    const std::string bad = crashed(rd, id, tg);
    if (!bad.empty()) return row(cs, bad);
    Json r = row(cs, "observed");
    r["committed"] = Json(!tg.timeout && tg.code == 0 && truthy(get(tg.env ? *tg.env : Json(), "ok")));
    r["exit"] = m7::exitJson(tg);
    r["error_code"] = errCode(tg);
    return r;
}

Json rate(const std::vector<Json>& rows, const char* key) {
    std::int64_t k = 0, of = 0;
    for (const auto& r : rows)
        if (r["status"].asString() == "observed") {
            ++of;
            k += truthy(r[key]) ? 1 : 0;
        }
    Json o = Json::object();
    o["count"] = Json(k);
    o["of"] = Json(of);
    o["rate"] = of ? Json(mg::xstats::pyRound6(static_cast<double>(k) / static_cast<double>(of))) : Json();
    return o;
}

Json coverageRow(const char* k1, const Json& v1, const char* k2, const Json& v2) {
    Json o = Json::object();
    o[k1] = v1;
    o[k2] = v2;
    return o;
}

EntryOutput analyze(const EntryInput& in) {
    bool anyCase = false;
    if (in.steps["workspaces"].isArray())
        for (const auto& w : in.steps["workspaces"].asArray())
            anyCase = anyCase || (w.isObject() && w["cases"].isArray() && !w["cases"].asArray().empty());
    m7::refuseWithoutListing(in, anyCase);
    EntryOutput out;
    m4::Reader rd{in, out};
    Json& res = out.result;
    if (in.steps["no_binaries"].isBool() && in.steps["no_binaries"].asBool()) {
        res["outcome"] = "not_estimable";
        res["reason"] = "no binaries for configuration release";
        Json cov = Json::array();
        cov.push(coverageRow("arm", Json("release"), "status", Json("no_binaries")));
        res["coverage"] = cov;
        return out;
    }
    if (!casesOk(in)) {
        res["outcome"] = "not_estimable";
        res["reason"] = "cases.json differs from make_cases() (the frozen case set)";
        Json cov = Json::array();
        cov.push(coverageRow("file", Json("cases.json"), "status", Json("differs")));
        res["coverage"] = cov;
        return out;
    }
    const Json frozen = *parseJson(*m7::rootFile(in, kCasesFile));
    const std::vector<std::string> songs = m4::strList(in.c("SONG_IDS"));
    std::map<std::string, Json> stepsOf;
    for (const auto& w : needArray(in.steps, "workspaces", "steps", "steps.json").asArray())
        stepsOf[w["song"].asString()] = w;
    std::vector<Json> rows;
    for (const auto& song : songs) {
        const Json& w = stepsOf.at(song);
        std::vector<Json> cases;
        for (const auto& c : frozen["cases"].asArray())
            if (c["workspace"].asString() == song) cases.push_back(c);
        const Json& imp = w["import"];
        const bool timeout = imp["exit"].isNull();
        const std::int64_t code = timeout ? 0 : imp["exit"].asInt();
        if (timeout || code != 0) {
            m4::Call c;
            c.timeout = timeout;
            c.code = code;
            if (!(imp["envelope_none"].isBool() && imp["envelope_none"].asBool())) c.env = Json::object();
            std::string bad = crashed(rd, "import " + song, c);
            if (bad.empty()) bad = "not_observed: import exit " + std::to_string(code);
            for (const auto& cs : cases) rows.push_back(row(cs, bad));
            continue;
        }
        const auto& done = w["cases"].asArray();
        for (std::size_t i = 0; i < cases.size(); ++i) rows.push_back(runCase(rd, cases[i], done.at(i)));
    }
    for (auto& r : rows) r["refused"] = Json(r["committed"].isBool() && !r["committed"].asBool());
    const std::vector<std::string> classes = m4::strList(in.c("CLASSES"));
    std::map<std::string, std::vector<Json>> by;
    for (const auto& c : classes) by[c];
    for (const auto& r : rows) by[r["class"].asString()].push_back(r);
    Json codes = Json::object();
    for (const auto& c : classes) codes[c] = Json::object();
    for (const auto& r : rows)
        if (r["status"].asString() == "observed" && r["refused"].asBool()) {
            Json& m = codes[r["class"].asString()];
            const std::string k = m4::pyStr(r["error_code"]);
            m[k] = Json((m.contains(k) ? m[k].asInt() : 0) + 1);
        }
    Json perWs = Json::object();
    for (const auto& s : songs) {
        Json o = Json::object();
        for (const auto& c : classes) {
            std::int64_t n = 0;
            for (const auto& r : by[c]) n += (r["workspace"].asString() == s && r["status"].asString() == "observed") ? 1 : 0;
            o[c] = Json(n);
        }
        perWs[s] = o;
    }
    // the frozen set beside its results (write_bytes), then cases-result.json
    const std::string frozenBytes = *m7::rootFile(in, kCasesFile);
    if (!writeBytes(in.runDir / "cases.json", frozenBytes)) throw EvidenceError(kExitIo, "entry.io.write", "cannot write cases.json");
    out.written["cases.json"] = Json(sha256(frozenBytes));
    Json rowsJson = Json::array();
    for (const auto& r : rows) rowsJson.push(r);
    writeRunJson(in, out, "cases-result.json", rowsJson);
    const Json primary = rate(by["stale_disjoint"], "refused");
    Json secondary = Json::object();
    secondary["stale_conflict_refusal"] = rate(by["stale_conflict"], "refused");
    secondary["control_commit"] = rate(by["control"], "committed");
    secondary["refusal_codes"] = codes;
    secondary["per_workspace"] = perWs;
    secondary["cases"] = Json(static_cast<std::int64_t>(rows.size()));
    secondary["property"] = Json(
        "documented: src/workspace/service.cpp refuses every change whose base differs from the branch head "
        "(ws.service.stale); the stale_disjoint rate is 1.0 by construction");
    Json coverage = Json::array();
    std::int64_t unobserved = 0;
    for (const auto& r : rows) {
        Json o = Json::object();
        o["case"] = r["case"];
        o["class"] = r["class"];
        o["status"] = r["status"];
        coverage.push(o);
        unobserved += r["status"].asString() != "observed" ? 1 : 0;
    }
    if (unobserved) {
        res["outcome"] = "not_estimable";
        res["reason"] = "incomplete census: " + std::to_string(unobserved) + " case(s) not observed";
        res["coverage"] = coverage;
        res["secondary"] = secondary;
        return out;
    }
    std::vector<std::string> defects;
    for (const auto& r : rows) {
        const bool committed = truthy(r["committed"]);
        if ((r["class"].asString() != "control" && committed) || (r["class"].asString() == "control" && !committed))
            defects.push_back(r["case"].asString());
    }
    res["outcome"] = defects.empty() ? "support" : "contrary";
    Json p = Json::object();
    p["metric"] = "refusal rate on stale-but-non-conflicting cases (documented property 1.0)";
    p["estimate"] = primary["rate"];
    p["refused"] = primary["count"];
    p["n_units"] = primary["of"];
    p["mde"] = "not_applicable: by-construction census of a frozen case set (no interval, no p)";
    res["primary"] = p;
    res["secondary"] = secondary;
    res["coverage"] = coverage;
    if (!defects.empty()) {
        std::string s;
        for (std::size_t i = 0; i < defects.size() && i < 10; ++i) s += (i ? ", " : "") + defects[i];
        res["reason"] = "design deviation (defect): " + s;
    }
    return out;
}

// `entry step --step cases`: whether cases.json equals the ported make_cases(), and the cases when it does.
Json stepCases(const EntryInput& in) {
    Json r = Json::object();
    const bool ok = casesOk(in);
    r["ok"] = Json(ok);
    r["cases"] = ok ? (*parseJson(*m7::rootFile(in, kCasesFile)))["cases"] : Json::array();
    return r;
}

// `entry step --step plan`: the edit plan of the last case in steps.json (its info and snapshot recorded, its snapshot
// kept). {status} when the case is not observed (or a recorded read was refused), else {base, intervening, target}.
Json stepPlan(const EntryInput& in) {
    EntryOutput scratch;
    m4::Reader rd{in, scratch};
    const auto& ws = needArray(in.steps, "workspaces", "steps", "steps.json").asArray();
    const Json& w = ws.back();
    const Json& c = w["cases"].asArray().back();
    const Json frozen = *parseJson(*m7::rootFile(in, kCasesFile));
    Json cs;
    for (const auto& x : frozen["cases"].asArray())
        if (x["case"].asString() == c["case"].asString()) cs = x;
    std::string refused;
    const auto e = editable(rd, c, refused);
    Json r = Json::object();
    if (!refused.empty() || !scratch.technicalFailures.asArray().empty()) {
        r["status"] = Json("refused");
        return r;
    }
    const Plan p = planOf(cs, *e);
    if (!p.status.empty()) {
        r["status"] = Json(p.status);
        return r;
    }
    r["base"] = p.base;
    r["intervening"] = p.intervening;
    r["target"] = p.target;
    return r;
}

}  // namespace

EntryDef e60Entry() {
    EntryDef e;
    e.id = "E60";
    e.summary = "X4c stale-base refusal census on planted edit cases (MG-816, R6-225; migrated by MG-947)";
    e.constants = constants();
    e.deviations = deviations();
    e.analyze = analyze;
    e.steps = {{"cases", stepCases}, {"plan", stepPlan}};
    return e;
}

}  // namespace mgevidence::entries
