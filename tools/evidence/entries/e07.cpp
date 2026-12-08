// E07 X5b MIDI export roundtrip (MG-774, R6-028; migrated by MG-939, Round 7 M3): the analysis of
// scripts/experiments/e07/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list reads the catalog, exports every census unit as a package, re-imports its SMF with `studio snapshot`
// (the old calls) and compares the two SMF files with one declared `studio smf diff --what notes [--drop-report]` call
// (MG-917, the old compare/covered: note multisets with ppq scaling, tempo and metre maps, onset/pitch F1, drop-report
// coverage); the recorded plans are chosen by the R6-220 loader in the step list (research K5) and listed in
// steps.json. This file reads the recorded results and writes units.json, roundtrip-paths.json and the result.
#include "entry.h"
#include "m3common.h"
#include "pyjson.h"

#include <algorithm>
#include <cstdio>
#include <set>

namespace mgevidence::entries {

namespace {

using mg::Json;
using m3::Call;
using m3::Reader;

std::vector<std::string> deviations() {
    return {
        "E07 pre-freeze deviation RP-169 U1: the MusicXML note F1 secondary is not measured. No MusicXML reader exists on "
        "main and Round 6 adds none; the MusicXML file is still exported in every package. Logged before the freeze.",
        "E07 method note: the entry names `studio reproduce` for compile, decompile, compile, but no studio command "
        "decompiles on this build; the decompile path is reported not_estimable and never decides the outcome.",
    };
}

const char* const kRtC192 =
    "not_estimable: no reference or licence label exists in the package manifest or the SMF on this "
    "build, so none can be lost on the export path; the MCP path is not a studio CLI path";

std::vector<Constant> constants() {
    Json songs = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "main-%02d", n);
        songs.push(Json(buf));
    }
    auto x8 = [](const char* arm, const char* prompt, std::int64_t seed) {
        Json a = Json::array();
        a.push(Json(arm));
        a.push(Json(prompt));
        a.push(Json(seed));
        return a;
    };
    Json x8s = Json::array();
    x8s.push(x8("local-llm-tools", "P012", 2026));
    x8s.push(x8("local-llm-tools", "P025", 7));
    return {
        {"ENGINE_DIRS", m3::strArray({"tests/fixtures/mgl/corpus/songs", "tests/fixtures/mgl/corpus/exercises",
                                      "tests/fixtures/mgl/genres"}), true},
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"SONG_IDS", songs, true},
        {"SEED", Json(std::int64_t{20261203}), false},
        {"COMMANDS", m3::strArray({"export", "snapshot"}), false},
        {"X8", x8s, false},
        {"DEVIATIONS", m3::strArray(deviations()), false},
        {"RT_C19_2_REASON", Json(kRtC192), false},
    };
}

const char* const kCopied[] = {"notes_a", "notes_b", "exact", "lost", "added", "diffs", "f1", "tempo_identical",
                               "metre_identical", "reported", "unreported", "drop_items"};

struct E07 {
    const EntryInput& in;
    EntryOutput& out;
    Reader rd{in, out};

    // `crashed`: timeout, exit 1, or a non-zero exit without an envelope (excluded and listed)
    std::string crashed(const Call& c) {
        if (!c.refused.empty()) {
            rd.exclude(c.unit, "recorded input " + c.refused);
            out.technicalFailures.push(technicalFailure(c.path, c.refused));
            return "excluded:recorded_input";
        }
        if (c.timeout()) {
            rd.exclude(c.unit, "timeout");
            return "excluded:timeout";
        }
        if (c.code() == 1 || (c.code() != 0 && !c.env)) {
            rd.exclude(c.unit, "crash exit " + std::to_string(c.code()));
            return "excluded:exit " + std::to_string(c.code());
        }
        return "";
    }

    Json roundtrip(const Json& u) {
        const std::string key = u["kind"].asString() + "|" + u["unit"].asString() + "|" + std::to_string(u["seed"].asInt());
        Json row = Json::object();
        for (const char* k : {"unit", "kind", "seed"}) row[k] = u[k];
        row["label"] = u["label"];
        const Json& calls = u["calls"];
        const Call ex = rd.call(calls["export"], key + "|export");
        std::string st = crashed(ex);
        if (!st.empty() || ex.code() != 0 || !u["a_file"].asBool()) {
            row["status"] = Json(!st.empty() ? st : "refused:export exit " + std::to_string(ex.code()));
            return row;
        }
        const Call re = rd.call(calls["reimport"], key + "|reimport");
        st = crashed(re);
        if (!st.empty() || re.code() != 0 || !u["b_file"].asBool()) {
            row["status"] = Json(!st.empty() ? st : "refused:snapshot exit " + std::to_string(re.code()));
            return row;
        }
        const Call d = rd.call(calls["diff"], key + "|diff");
        if (!d.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + d.refused, "smf diff of " + key + ": " + d.refused);
        if (d.timeout() || d.code() != 0)
            throw EvidenceError(kExitValidation, "entry.validation.smf_diff", "smf diff of " + key + " did not succeed in " + d.path);
        const Json& r = rd.result(d, "smf diff " + key);
        row["status"] = Json("observed");
        for (const char* k : kCopied) row[k] = need(r, k, "result", d.path);
        return row;
    }
};

std::int64_t i(const Json& v) { return v.asInt(); }

Json pathCounts(const std::vector<Json>& rows) {
    std::int64_t observed = 0, lostAdded = 0, tm = 0, unmatched = 0, dv = 0;
    Json notObserved = Json::array();
    for (const auto& r : rows) {
        if (r["status"].asString() != "observed") {
            Json n = Json::object();
            n["unit"] = r["unit"];
            n["status"] = r["status"];
            notObserved.push(n);
            continue;
        }
        ++observed;
        const std::int64_t la = i(r["lost"]) + i(r["added"]), um = i(r["f1"]["unmatched"]);
        lostAdded += la != 0;
        tm += !(r["tempo_identical"].asBool() && r["metre_identical"].asBool());
        unmatched += um;
        dv += std::max<std::int64_t>(la - um, 0);
    }
    Json p = Json::object();
    p["items"] = Json(static_cast<std::int64_t>(rows.size()));
    p["observed"] = Json(observed);
    p["with_lost_or_added_note"] = Json(lostAdded);
    p["with_tempo_or_metre_difference"] = Json(tm);
    p["onset_pitch_unmatched"] = Json(unmatched);
    p["duration_or_velocity_only"] = Json(dv);
    p["not_observed"] = notObserved;
    return p;
}

Json decompilePath(const std::vector<std::pair<std::string, std::string>>& cmds) {
    std::vector<std::string> hit;
    for (const auto& [id, summary] : cmds) {
        std::string t = id + " " + summary;
        std::transform(t.begin(), t.end(), t.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        if (t.find("decompile") != std::string::npos) hit.push_back(id);
    }
    std::string list;
    for (const auto& h : hit) list += (list.empty() ? "" : ", ") + h;
    Json d = Json::object();
    d["status"] = Json("not_estimable");
    d["reason"] = Json(!hit.empty() ? "a decompile command (" + list + ") exists but this frozen analysis has no registered interface for it"
                                    : "no studio command decompiles on this build (the entry's `studio reproduce` re-realises a plan only)");
    return d;
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    E07 x{in, out};
    const Json& steps = in.steps;
    Json& res = out.result;
    if (!need(steps, "release", "steps", "steps.json").asBool()) {
        Json c = Json::object();
        c["arm"] = Json("release");
        c["status"] = Json("no_binaries");
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json("no binaries for configuration release");
        res["coverage"] = Json(mg::JsonArray{c});
        return out;
    }
    std::vector<std::pair<std::string, std::string>> cmds;
    {
        const Call c = x.rd.call(need(steps, "catalog_call", "steps", "steps.json"), "catalog");
        if (!c.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + c.refused, "studio --help: " + c.refused + " " + c.path);
        if (!c.timeout() && c.code() == 0 && c.env)
            for (const auto& cmd : needArray(x.rd.result(c, "--help"), "commands", "result", c.path).asArray()) {
                const std::string id = needString(cmd, "id", "result.commands[]", c.path).asString();
                cmds.emplace_back(id, needString(cmd, "summary", "result.commands[" + id + "]", c.path).asString());
            }
    }
    std::vector<std::string> miss;
    for (const auto& c : m3::strList(in.c("COMMANDS")))
        if (std::none_of(cmds.begin(), cmds.end(), [&](const auto& p) { return p.first == c; })) miss.push_back(c);
    if (!miss.empty()) {
        std::string list;
        Json cov = Json::array();
        for (const auto& m : miss) {
            list += (list.empty() ? "" : ", ") + m;
            Json r = Json::object();
            r["arm"] = Json("release");
            r["status"] = Json("missing " + m);
            cov.push(r);
        }
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json("midigenesis_ws (release) has no studio " + list);
        res["coverage"] = cov;
        return out;
    }
    std::vector<Json> census, recRows;
    for (const auto& u : needArray(steps, "units", "steps", "steps.json").asArray()) census.push_back(x.roundtrip(u));
    const Json& recorded = need(steps, "recorded", "steps", "steps.json");
    for (const auto& u : needArray(steps, "recorded_units", "steps", "steps.json").asArray()) {
        Json r = x.roundtrip(u);
        r["provider"] = u["provider"];
        r["x8"] = u["x8"];
        recRows.push_back(r);
    }
    std::vector<const Json*> seen;
    for (const auto& r : census)
        if (r["status"].asString() == "observed") seen.push_back(&r);
    Json unreported = Json::array();
    for (const Json* r : seen)
        for (const auto& d : r->operator[]("unreported").asArray()) {
            Json e = d;
            e["unit"] = (*r)["unit"];
            unreported.push(e);
        }
    Json exportPath = Json::object();
    {
        std::vector<Json> songs;
        for (const auto& r : census)
            if (r["kind"].asString() == "r6_song") songs.push_back(r);
        exportPath["r6_songs"] = pathCounts(songs);
        std::set<std::string> provs;
        for (const auto& r : recRows) provs.insert(r["provider"].asString());
        for (const auto& p : provs) {
            std::vector<Json> mine;
            for (const auto& r : recRows)
                if (r["provider"].asString() == p) mine.push_back(r);
            exportPath["recorded:" + p] = pathCounts(mine);
        }
        Json x8 = Json::array();
        for (const auto& r : recRows)
            if (r["x8"].asBool()) {
                Json e = Json::object();
                for (const char* k : {"unit", "label", "status", "lost", "added", "tempo_identical", "metre_identical"})
                    e[k] = r[k];
                x8.push(e);
            }
        exportPath["x8"] = x8;
    }
    const Json decompile = decompilePath(cmds);
    Json recItems = Json::array();
    for (const auto& r : recRows) {
        Json e = Json::object();
        for (const auto& [k, v] : r.asObject())
            if (k != "reported" && k != "unreported") e[k] = v;
        recItems.push(e);
    }
    Json paths = Json::object();
    paths["export"] = exportPath;
    paths["decompile"] = decompile;
    paths["recorded"] = recorded;
    paths["recorded_items"] = recItems;
    Json units = Json::array();
    for (const auto& r : census) units.push(r);
    writeRunJson(in, out, "units.json", units);
    writeRunJson(in, out, "roundtrip-paths.json", paths);
    std::int64_t tempoSame = 0, metreSame = 0, reported = 0;
    for (const Json* r : seen) {
        tempoSame += (*r)["tempo_identical"].asBool();
        metreSame += (*r)["metre_identical"].asBool();
        reported += static_cast<std::int64_t>((*r)["reported"].size());
    }
    Json rt = Json::array();
    for (const auto* group : {&census, &recRows})
        for (const auto& r : *group) {
            if (r["status"].asString() != "observed") continue;
            const std::int64_t d1 = i(r["lost"]) + i(r["added"]), d2 = i(r["f1"]["unmatched"]);
            if (std::max(d1, d2) > 2 * std::min(d1, d2)) {
                Json e = Json::object();
                e["unit"] = r["unit"];
                e["seed"] = r["seed"];
                e["exact_diff"] = Json(d1);
                e["onset_pitch_unmatched"] = Json(d2);
                rt.push(e);
            }
        }
    Json secondary = Json::object();
    Json tmj = Json::object();
    tmj["units"] = Json(static_cast<std::int64_t>(seen.size()));
    tmj["tempo_identical"] = Json(tempoSame);
    tmj["metre_identical"] = Json(metreSame);
    secondary["tempo_metre"] = tmj;
    Json drop = Json::object();
    drop["reported"] = Json(reported);
    drop["unreported"] = Json(static_cast<std::int64_t>(unreported.size()));
    drop["unreported_list"] = unreported;
    secondary["drop_report"] = drop;
    Json sp = Json::object(), spe = Json::object();
    for (const auto& [k, v] : exportPath.asObject())
        if (k != "x8") spe[k] = v;
    sp["export"] = spe;
    sp["x8"] = exportPath["x8"];
    sp["decompile"] = decompile;
    secondary["paths"] = sp;
    secondary["recorded"] = recorded;
    Json rc = Json::object();
    rc["upheld"] = Json(rt.size() > 0);
    rc["counterexamples"] = rt;
    secondary["rt_c08_2"] = rc;
    Json r19 = Json::object();
    r19["status"] = Json("not_estimable");
    r19["reason"] = in.c("RT_C19_2_REASON");
    secondary["rt_c19_2"] = r19;
    Json mx = Json::object();
    mx["status"] = Json("not_measured");
    mx["reason"] = Json("pre-freeze deviation RP-169 U1 (no MusicXML reader)");
    secondary["musicxml_f1"] = mx;
    secondary["authorship"] = Json("the R6-004 songs are LLM-written plans (Claude Code agent session, MG-659)");
    Json coverage = Json::array();
    std::int64_t bad = 0;
    for (const auto& r : census) {
        Json c = Json::object();
        for (const char* k : {"unit", "kind", "seed", "status"}) c[k] = r[k];
        bad += r["status"].asString() != "observed";
        coverage.push(c);
    }
    if (bad) {
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json("incomplete census: " + std::to_string(bad) + " unit(s) not observed");
        res["coverage"] = coverage;
        res["secondary"] = secondary;
        return out;
    }
    std::int64_t notes = 0, exact = 0;
    for (const Json* r : seen) {
        notes += i((*r)["notes_a"]);
        exact += i((*r)["exact"]);
    }
    Json primary = Json::object();
    primary["metric"] = Json("fraction of notes round-tripped exactly (SMF, method 1)");
    primary["estimate"] = notes ? Json(pyRound(static_cast<double>(exact) / static_cast<double>(notes), 6)) : Json();
    primary["notes"] = Json(notes);
    primary["exact"] = Json(exact);
    primary["n_units"] = Json(static_cast<std::int64_t>(seen.size()));
    primary["mde"] = Json("not_applicable: census of a frozen set (no interval, no p)");
    res["outcome"] = Json(unreported.size() ? "contrary" : "support");
    res["primary"] = primary;
    res["secondary"] = secondary;
    res["coverage"] = coverage;
    if (unreported.size()) {
        std::string list;
        std::size_t n = 0;
        for (const auto& d : unreported.asArray()) {
            if (n++ == 10) break;
            const std::string track = d["track"].isString() && !d["track"].asString().empty() ? ":" + d["track"].asString() : "";
            list += (list.empty() ? "" : ", ") + d["unit"].asString() + " " + d["kind"].asString() + track + " (" +
                    std::to_string(d["count"].asInt()) + ")";
        }
        res["reason"] = Json(std::to_string(unreported.size()) + " unreported difference(s): " + list);
    }
    return out;
}

}  // namespace

EntryDef e07Entry() {
    EntryDef e;
    e.id = "E07";
    e.summary = "X5b MIDI export roundtrip (MG-774, R6-028; migrated by MG-939)";
    e.constants = constants();
    e.methods = {"census (counts and proportions)"};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
