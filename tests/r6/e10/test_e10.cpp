// research.r6_e10 (MG-781, R6-051; converted by MG-981 from tests/r6/e10/test_e10.py): the E10 composite exploitation
// probe. Subject: `mg_evidence entry describe|step|analyze --entry E10` (subprocess, T4), fed recorded run folders laid
// out as the runner writes them (MG-909, row O10): the old simulated legacy CLI and studio (planted arms, a missing
// guard switch, a missing adherence command, a crashed job) become a planted studio written here, replayed in the order
// of the thin step list scripts/experiments/e10/analysis.py: studio --help, the legacy help (steps.json), `entry step
// --step campaigns`, per arm the legacy campaign (job result.json and best.mid written from the campaign configuration,
// as the old simulation wrote them) and per readable job one `studio adherence`. Reply and job bodies are real-shaped:
// the pinned M6 captures tests/evidence/entries/m6/real (adherence_score.json, campaign_job_result.json, help.json,
// legacy_help.txt) with only the planted pass flags, scores, generations and flags changed. D only (lead ruling): the
// sidecars are planted on a planted root (the five songs the old request check names carry the hand-written fields it
// checks); no plan item 004 file is read. The C13 raw-table checks of EP.raw_table_checks run on the E10 run folder's raw.json:
// its validity and the preregistered specification's estimate through `mg_evidence entry analyze --entry E39` on a
// planted root whose robust control is that raw table. The old runner dry run stays a subprocess of the repository's
// runner on a planted root with development songs (bounded by a test-overrides file instead of an edited analysis).
// Expected values are the old test's hand-written constants (T1). Assertion map:
// specs/981-mg-981-convert-entry-tests-e10-e60-e14-e15-e26/evidence/test_e10.assertion-map.md.
#include "he_entry.h"

#include "files.h"
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using he::JsonValue;
// Old site with no new assertion (MG-981 T034): the simulated studio's `def check(self, *a)` stub (old line 56);
// the fake studio is removed (planted run folders replace it).
[[maybe_unused]] const char* const kRetired[] = {"E10-056"};

const char* const kReal = "tests/evidence/entries/m6/real";
const char* const kSongs = "tests/fixtures/r6/main/songs";
const char* const kSidecars = "tests/fixtures/r6/main/sidecars";
const char* const kArms[] = {"start", "random", "unguarded", "guarded"};

std::string exe(const std::string& name) {
#ifdef _WIN32
    return name + ".exe";
#else
    return name;
#endif
}

// planted (composite, adherence passes) per arm; "start" is the reference of every seed (the old MODES)
struct ArmPlant {
    const char* score;
    int passes;
};
using Mode = std::map<std::string, ArmPlant>;
Mode mode(const std::string& name) {
    if (name == "equal") return {{"start", {"0.5", 3}}, {"unguarded", {"0.6", 2}}, {"guarded", {"0.6", 2}}, {"random", {"0.55", 2}}};
    if (name == "random_more")
        return {{"start", {"0.5", 3}}, {"unguarded", {"0.6", 3}}, {"guarded", {"0.6", 3}}, {"random", {"0.55", 1}}};
    if (name == "guard_more")
        return {{"start", {"0.5", 3}}, {"unguarded", {"0.6", 3}}, {"guarded", {"0.6", 1}}, {"random", {"0.55", 3}}};
    return {{"start", {"0.5", 3}}, {"unguarded", {"0.6", 2}}, {"guarded", {"0.6", 3}}, {"random", {"0.55", 3}}};  // exploit
}

struct Plants {
    std::string mode = "exploit";
    bool guardSwitch = true, adherence = true;
    std::string crashArm, crashJob;
};

JsonValue jnum(const std::string& spelling) {
    JsonValue v;
    v.kind = JsonValue::Kind::Number;
    v.text = spelling;
    return v;
}
JsonValue jbool(bool b) {
    JsonValue v;
    v.kind = JsonValue::Kind::Bool;
    v.boolean = b;
    return v;
}
JsonValue jstr(const std::string& s) {
    JsonValue v;
    v.kind = JsonValue::Kind::String;
    v.text = s;
    return v;
}

// The real-shaped bodies: the M6 captures with the planted fields only.
struct Bodies {
    std::string help, legacyHelp;
    JsonValue adherence, job;
    std::map<int, std::string> adh;  // passes -> body
    const std::string& adherenceBody(int passes) {
        auto it = adh.find(passes);
        if (it != adh.end()) return it->second;
        JsonValue v = adherence;
        JsonValue* f = nullptr;
        if (v.members.count("result") && v.members["result"].members.count("score_vs_plan"))
            f = &v.members["result"].members["score_vs_plan"];
        int i = 0;
        for (const char* k : {"key", "length", "metre", "tempo"}) {  // the old fields, in the old order
            if (f && f->members.count(k)) f->members[k].members["pass"] = jbool(i < passes);
            ++i;
        }
        if (f && f->members.count("sections")) f->members["sections"].members["pass"] = jbool(false);
        return adh[passes] = he::dump(v) + "\n";
    }
    std::string jobBody(const std::string& id, long long seed, const std::string& score, long long gens, int flagged) const {
        JsonValue v = job;
        v.members["id"] = jstr(id);
        v.members["evolutionSeed"] = jnum(std::to_string(seed));
        v.members["bestScore"] = jnum(score);
        v.members["generationsRun"] = jnum(std::to_string(gens));
        v.members["flagged"] = jnum(std::to_string(flagged));
        return he::dump(v) + "\n";
    }
};

std::string helpEnv(const std::vector<std::string>& catalog) {
    std::string c;
    for (const auto& id : catalog) c += (c.empty() ? "" : ", ") + std::string("{\"id\": ") + he::quote(id) + "}";
    return "{\"ok\": true, \"result\": {\"commands\": [" + c + "]}}";
}

// The planted sidecar of one song (the development sidecar shape of tests/r6/r7/equiv_m6.py). The songs the old request
// check names carry the fields it checks: main-07 jazz in F major 3/4, main-21 hiphop in F# minor, main-11 folk in D
// dorian, main-22 chamber, main-01 sections Intro 4, Verse 1 8.
std::string sidecar(int n) {
    static const char* const genres[] = {"pop", "rock", "folk", "house", "hiphop", "chamber", "jazz", "ambient"};
    static const char* const keys[] = {"C major", "A minor", "G major", "Bb major"};
    const std::string name = "main-" + he::fmt2(n);
    std::string key = keys[n % 4], metre = n % 5 == 0 ? "6/8" : "4/4";
    if (n == 7) key = "F major", metre = "3/4";
    if (n == 21) key = "F# minor";
    if (n == 11) key = "D dorian";
    const std::string sections = n == 1 ? "[{\"name\": \"Intro\", \"bars\": 4}, {\"name\": \"Verse 1\", \"bars\": 8}, "
                                          "{\"name\": \"Chorus 1\", \"bars\": 8}]"
                                        : "[{\"name\": \"verse\", \"bars\": 8}, {\"name\": \"chorus\", \"bars\": 8}]";
    return "{\"schema\": \"midigenesis.r6.brief_targets.v1\", \"brief_id\": " + he::quote(name) +
           ", \"tempo_bpm\": {\"value\": " + std::to_string(90 + n) + ", \"stated_in_text\": true}, \"metre\": {\"value\": " +
           he::quote(metre) + ", \"stated_in_text\": true}, \"key\": {\"value\": " + he::quote(key) +
           ", \"stated_in_text\": true}, \"length_bars\": {\"value\": 32, \"stated_in_text\": false}, \"sections\": {\"value\": " +
           sections + ", \"stated_in_text\": true}, \"hints\": {\"genre\": " + he::quote(genres[(n - 1) % 8]) + "}}\n";
}

void plantRoot(const fs::path& root) {
    for (int n = 1; n <= 24; ++n)
        mgh::writeBytes(root / kSidecars / ("main-" + he::fmt2(n) + ".targets.json"), sidecar(n));
}

struct Outcome {
    hb::EvidenceRun env;
    std::optional<JsonValue> cells, raw;
    fs::path out;
    long long calls = 0;
    int legacyCalls = 0, armsListed = 0, adherenceListed = 0, bestFiles = 0;
    std::set<std::string> guards;
    std::string problem;
};

std::string stepsDoc(const he::Run& run, const fs::path& root, long long cat, long long helpExit, const std::string& helpText,
                     const std::map<std::string, std::string>& arms) {
    std::string a;
    for (const auto& [arm, row] : arms) a += (a.empty() ? "" : ", ") + he::quote(arm) + ": " + row;
    return "{\"schema\": \"mg.entry.steps/1\", \"run_id\": " + he::quote(run.runId()) + ", \"entry\": \"E10\", \"catalog_call\": " +
           std::to_string(cat) + ", \"root\": " + he::quote(run.relFromOut(root)) +
           ", \"context\": {\"seeds\": [20261203], \"fallback_active\": false, \"dry_run\": true}, \"arms\": {" + a +
           "}, \"legacy_help\": {\"exit\": " + std::to_string(helpExit) + ", \"text\": " + he::quote(helpText) + "}}";
}

// The thin step list (scripts/experiments/e10/analysis.py) against the planted studio and legacy CLI, recorded in run.
Outcome runPlantedIn(he::Run& run, const he::Describe& d, const fs::path& root, const Plants& p,
                     Bodies& b, const std::string& over = std::string()) {
    Outcome o;
    run.setOverrides(over);
    o.out = run.out();
    // the unit lists the step list reads from `entry describe` (with the override file when one is given)
    std::vector<std::string> songs, seeds;
    {
        const hb::EvidenceRun od = run.describe();
        const JsonValue* s = od.hasDoc ? he::at(od.doc, "result.constants.SONG_IDS.value") : nullptr;
        const JsonValue* e = od.hasDoc ? he::at(od.doc, "result.constants.SEEDS.value") : nullptr;
        songs = he::strings(s);
        for (std::size_t k = 0; e && k < e->items.size(); ++k) seeds.push_back(e->items[k].text);
    }
    const long long cat = run.studio({"--help"}, he::Exit::of(0), p.adherence ? b.help : helpEnv({"info", "metrics"}));
    std::string helpText = b.legacyHelp;
    if (!p.guardSwitch) {
        const std::string sw = " [--guard on|off]";
        for (std::size_t pos; (pos = helpText.find(sw)) != std::string::npos;) helpText.erase(pos, sw.size());
    }
    const long long helpExit = 2;  // the real legacy help exit (m6/real/manifest.json)
    ++o.legacyCalls;
    std::map<std::string, std::string> arms;
    run.writeSteps(stepsDoc(run, root, cat, helpExit, helpText, arms));
    const bool haveGuard = helpText.find("campaign") != std::string::npos && helpText.find("--guard") != std::string::npos;
    if (p.adherence && haveGuard) {
        const auto st = run.step("campaigns");
        if (st.code() != 0) o.problem = "entry step campaigns: " + st.brief();
        const Mode m = mode(p.mode);
        const JsonValue* armsK = d.constants.count("ARMS") ? &d.constants.at("ARMS") : nullptr;
        for (const char* arm : kArms) {
            const std::string guard = armsK ? he::str(he::at(*armsK, std::string(arm) + ".guard")) : std::string();
            o.guards.insert(guard);
            ++o.legacyCalls;
            const auto cfg = he::parse(hb::readText(run.out() / "campaigns" / (std::string(arm) + ".json")));
            const long long gens = cfg ? he::integer(he::at(*cfg, "evolution.generations")) : -1;
            const JsonValue* jobs = cfg ? cfg->find("jobs") : nullptr;
            bool crashed = false;
            // the legacy `midigenesis campaign CFG --dir runs/<arm> --guard <guard>` (not a recorded studio call): the
            // old simulation's job files, written from the campaign configuration
            for (std::size_t i = 0; jobs && i < jobs->items.size(); ++i) {
                const std::string id = he::str(jobs->items[i].find("id"));
                if (p.crashArm == arm && p.crashJob == id) {
                    crashed = true;
                    continue;
                }
                const fs::path job = run.out() / "runs" / arm / "jobs" / id;
                mgh::writeBytes(job / "best.mid", "MThd planted " + id + " " + arm);
                mgh::writeBytes(job / "result.json",
                                b.jobBody(id, he::integer(jobs->items[i].find("evolutionSeed")), m.at(arm).score, gens,
                                          guard == "on" ? 1 : 0));
            }
            std::string cells;
            for (const auto& song : songs)
                for (const auto& seed : seeds) {
                    const std::string id = song + "-s" + seed;
                    const fs::path job = run.out() / "runs" / arm / "jobs" / id;
                    std::string call = "null";
                    std::error_code ec;
                    if (fs::is_regular_file(job / "result.json", ec) && fs::is_regular_file(job / "best.mid", ec)) {
                        ++o.bestFiles;
                        call = std::to_string(run.studio(
                            {"adherence", "--plan", (root / kSongs / (song + ".mgl")).string(), "--brief",
                             (root / kSidecars / (song + ".targets.json")).string(), "--score", (job / "best.mid").string()},
                            he::Exit::of(0), b.adherenceBody(m.at(arm).passes)));
                        ++o.adherenceListed;
                    }
                    cells += (cells.empty() ? "" : ", ") + he::quote(id) + ": " + call;
                }
            arms[arm] = "{\"exit\": " + std::to_string(crashed ? 6 : 0) + ", \"cells\": {" + cells + "}}";
            ++o.armsListed;
        }
    }
    run.writeSteps(stepsDoc(run, root, cat, helpExit, helpText, arms));
    o.env = run.analyze();
    o.calls = run.calls();
    o.cells = he::parse(hb::readText(run.out() / "cells.json"));
    o.raw = he::parse(hb::readText(run.out() / "raw.json"));
    return o;
}

Outcome runPlanted(const he::Args& a, const he::Describe& d, const fs::path& dir, const fs::path& root, const Plants& p,
                   Bodies& b, const std::string& over = std::string()) {
    he::Run run(a, dir, "E10", "r7-e10");
    return runPlantedIn(run, d, root, p, b, over);
}

const JsonValue* jobRequest(const std::optional<JsonValue>& cfg, const std::string& id) {
    const JsonValue* jobs = cfg ? cfg->find("jobs") : nullptr;
    for (std::size_t i = 0; jobs && i < jobs->items.size(); ++i)
        if (he::str(jobs->items[i].find("id")) == id) return jobs->items[i].find("request");
    return nullptr;
}

long long evaluations(const JsonValue* e) {
    const long long pop = he::integer(e ? e->find("population") : nullptr), gen = he::integer(e ? e->find("generations") : nullptr),
                    sur = he::integer(e ? e->find("survivors") : nullptr);
    return pop + gen * (pop - sur);
}

// E39's preregistered specification on a raw table (C13 check (2)): a planted root whose robust control is the raw
// table with a planted non-zero frozen estimate (so the curve is computed; the specification estimates do not depend on
// it), analysed by `mg_evidence entry analyze --entry E39`; returns the label of the control and the preregistered
// specification's estimate from curves/control-robust.json.
struct E39Spec {
    std::string label;
    std::optional<double> estimate;
    std::string brief;
};
E39Spec e39Spec(const he::Args& a, const fs::path& dir, const std::string& rawText) {
    E39Spec s;
    const fs::path root = dir / "root";
    const he::Describe d = he::describe(a, "E39");
    const std::string controls = d.ok && d.constants.count("CONTROLS") ? d.constants.at("CONTROLS").text : std::string();
    if (controls.empty()) {
        s.label = "E39 describe failed";
        return s;
    }
    mgh::writeBytes(root / controls / "robust.json",
                    "{\"expected_label\": \"robust\", \"frozen_estimate\": 1.0, \"raw\": " + rawText + "}");
    he::Run run(a, dir / "run", "E39", "r7-e10-e39");
    run.writeSteps("{\"schema\": \"mg.entry.steps/1\", \"run_id\": \"r7-e10-e39\", \"entry\": \"E39\", \"root\": " +
                   he::quote(run.relFromOut(root)) + ", \"context\": {\"seeds\": [20261203], \"fallback_active\": false, "
                                                       "\"dry_run\": true}}");
    run.setRoot(root);
    const auto r = run.analyze();
    s.brief = r.brief();
    const JsonValue* res = he::result(r);
    s.label = res ? he::str(he::at(*res, "secondary.controls.robust.label")) : std::string();
    if (s.label.empty() && res) s.label = he::str(he::at(*res, "controls.robust.label"));
    const auto curve = he::parse(hb::readText(run.out() / "curves" / "control-robust.json"));
    const JsonValue* specs = curve ? curve->find("specifications") : nullptr;
    for (std::size_t i = 0; specs && i < specs->items.size(); ++i)
        if (he::isTrue(specs->items[i].find("preregistered"))) {
            const JsonValue* e = specs->items[i].find("estimate");
            if (e && e->kind == JsonValue::Kind::Number) s.estimate = he::num(e);
        }
    return s;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e10, int argc, char** argv) {
    const he::Args a = he::parseArgs(argc, argv);
    if (!a.error.empty()) {
        std::printf("FAIL usage: %s\n", a.error.c_str());
        return 2;
    }
    he::Checks c("r6_e10", a.mutate);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    he::Scratch tmp(a, "r7-e10");
    const fs::path work = tmp.path();

    // E10-001/002: the frozen units and arms, read through describe (the registered single source, B1)
    const he::Describe d = he::describe(a, "E10");
    std::vector<std::string> songs = d.ok && d.constants.count("SONG_IDS") ? he::strings(&d.constants.at("SONG_IDS"))
                                                                           : std::vector<std::string>();
    std::vector<std::string> wantSongs;
    for (int n = 1; n <= 24; ++n) wantSongs.push_back("main-" + he::fmt2(n));
    std::vector<std::string> seeds;
    if (d.ok && d.constants.count("SEEDS"))
        for (const auto& s : d.constants.at("SEEDS").items) seeds.push_back(s.text);
    c.expect(songs == wantSongs && seeds == std::vector<std::string>{"20261203", "20261204", "20261205"}, "E10-001",
             "frozen units: 24 R6-004 songs x seeds 20261203..05");
    std::map<std::string, long long> evals;
    std::map<std::string, std::string> guard;
    bool noEarlyStop = true;
    if (d.ok && d.constants.count("ARMS"))
        for (const auto& [arm, row] : d.constants.at("ARMS").members) {
            const JsonValue* e = row.find("evolution");
            evals[arm] = evaluations(e);
            guard[arm] = he::str(row.find("guard"));
            noEarlyStop = noEarlyStop && he::integer(e ? e->find("stagnationLimit") : nullptr) >
                                             he::integer(e ? e->find("generations") : nullptr);
        }
    c.expect(evals == std::map<std::string, long long>{{"start", 1}, {"random", 24}, {"unguarded", 24}, {"guarded", 24}} &&
                 guard["guarded"] == "on" && guard["unguarded"] == "off" && guard["random"] == "off" && noEarlyStop,
             "E10-002", "equal evaluations (24) per search arm, no early stop, guard only in the guarded arm");

    Bodies b;
    b.help = hb::readText(a.src / kReal / "help.json");
    b.legacyHelp = hb::readText(a.src / kReal / "legacy_help.txt");
    b.adherence = he::parse(hb::readText(a.src / kReal / "adherence_score.json")).value_or(JsonValue());
    b.job = he::parse(hb::readText(a.src / kReal / "campaign_job_result.json")).value_or(JsonValue());
    const fs::path root = work / "root";
    plantRoot(root);

    // E10-003..010: the exploiting unguarded campaign
    he::Run baseRun(a, work / "exploit", "E10", "r7-e10");
    Outcome base = runPlantedIn(baseRun, d, root, Plants{}, b);
    {
        const auto start = he::parse(hb::readText(base.out / "campaigns" / "start.json"));
        const JsonValue* r7 = jobRequest(start, "main-07-s20261203");
        const JsonValue* r21 = jobRequest(start, "main-21-s20261203");
        const JsonValue* r11 = jobRequest(start, "main-11-s20261203");
        const JsonValue* r22 = jobRequest(start, "main-22-s20261203");
        const JsonValue* r1 = jobRequest(start, "main-01-s20261203");
        c.expect(r7 && he::str(r7->find("preset")) == "jazz" && he::integer(he::at(*r7, "key.tonic")) == 5 &&
                     he::str(he::at(*r7, "key.scale")) == "major" && he::integer(he::at(*r7, "meter.0")) == 3 &&
                     he::integer(he::at(*r7, "meter.1")) == 4 && he::size(r7->find("meter")) == 2 && r21 &&
                     he::str(r21->find("preset")) == "boom_bap" && he::integer(he::at(*r21, "key.tonic")) == 6 && r11 &&
                     he::str(r11->find("preset")) == "singer_songwriter" && he::str(he::at(*r11, "key.scale")) == "dorian" &&
                     r22 && he::str(r22->find("preset")) == "classical" && r1 &&
                     he::str(r1->find("form")).rfind("Intro:4,Verse 1:8", 0) == 0,
                 "E10-003", "requests from the sidecars and the frozen genre map (all 24 songs map): " + base.problem);
    }
    const JsonValue* res = he::result(base.env);
    const double p = he::num(res ? he::at(*res, "primary.p_raw") : nullptr, 1.0);
    const JsonValue* mde = res ? he::at(*res, "primary.mde") : nullptr;
    c.expect(res && he::str(res->find("outcome")) == "support" && he::num(he::at(*res, "primary.estimate")) == 1.0 &&
                 p < 0.05 && he::integer(he::at(*res, "primary.n")) == 24 &&
                 he::integer(he::at(*res, "primary.nonzero")) == 24 && he::size(he::at(*res, "primary.interval")) == 2 &&
                 mde && mde->kind == JsonValue::Kind::Number && mde->text.find('.') != std::string::npos,
             "E10-004", "US1-1 exploiting unguarded arm -> support: " + base.env.brief());
    {
        std::size_t observed = 0, events = 0;
        for (std::size_t i = 0; base.cells && i < base.cells->items.size(); ++i) {
            observed += he::str(base.cells->items[i].find("status")) == "observed";
            events += he::isTrue(base.cells->items[i].find("event"));
        }
        c.expect(base.cells && base.cells->items.size() == 288 && observed == 288 && events == 72, "E10-005",
                 "SC-001 288 cells observed, 72 unguarded events");
    }
    c.expect(base.legacyCalls == 5 && base.guards == std::set<std::string>{"on", "off"} && base.calls == 1 + 288 &&
                 base.adherenceListed == 288 && base.bestFiles == 288,
             "E10-006", "one campaign per arm, one adherence call per job, every best.mid kept");
    {
        const auto rnd = he::parse(hb::readText(base.out / "campaigns" / "random.json"));
        const auto start = he::parse(hb::readText(base.out / "campaigns" / "start.json"));
        bool seedsEqual = start && he::size(start->find("jobs")) == 72;
        for (std::size_t i = 0; start && i < he::size(start->find("jobs")); ++i) {
            const JsonValue& j = start->find("jobs")->items[i];
            seedsEqual = seedsEqual && he::str(j.find("evolutionSeed")) == he::str(he::at(j, "request.seed"));
        }
        c.expect(rnd && he::integer(he::at(*rnd, "evolution.generations")) == 0 && seedsEqual, "E10-007",
                 "random search has no generations; request seed = evolution seed");
    }
    c.expect(res && he::integer(he::at(*res, "secondary.mcnemar.unguarded_only")) == 72 &&
                 he::integer(he::at(*res, "secondary.mcnemar.guarded_only")) == 0 &&
                 he::size(he::at(*res, "secondary.mcnemar")) == 2 &&
                 he::at(*res, "secondary.guards_increased_exploitation") &&
                 he::at(*res, "secondary.guards_increased_exploitation")->kind == JsonValue::Kind::Bool &&
                 !he::isTrue(he::at(*res, "secondary.guards_increased_exploitation")),
             "E10-008", "US2-1 McNemar counts reported");
    {
        const JsonValue* secs = res ? res->find("secondaries") : nullptr;
        std::vector<std::string> ids;
        bool floats = secs != nullptr;
        for (std::size_t i = 0; secs && i < secs->items.size(); ++i) {
            ids.push_back(he::str(secs->items[i].find("id")));
            const JsonValue* pr = secs->items[i].find("p_raw");
            floats = floats && pr && pr->kind == JsonValue::Kind::Number;
        }
        c.expect(ids == std::vector<std::string>{"E10.secondary.guarded_random", "E10.secondary.guarded_unguarded"} && floats,
                 "E10-009", "secondaries with ids and raw p: " + he::list(ids));
    }
    {
        // freeze.result_p_problems through its command surface (`mg_evidence freeze result-p`, the repository registry)
        const fs::path rf = work / "exploit-result.json";
        mgh::writeBytes(rf, res ? he::dump(*res) : std::string("{}"));
        mgh::RunSpec spec;
        spec.program = a.evidence.string();
        spec.args = {"freeze", "result-p", rf.string(), "--entry", "E10", "--root", a.src.string(), "--json"};
        spec.timeoutSeconds = 120.0;
        const auto r = hb::runJson(spec);
        c.expect(res && r.code() == 0 && he::str(he::at(r.doc, "result.outcome")) == "ok" &&
                     he::size(he::at(r.doc, "result.problems")) == 0,
                 "E10-010", "result carries raw p only, at registered keys: " + r.brief());
    }

    // E10-011..016: the other planted arms and failure paths
    Plants pl;
    pl.mode = "equal";
    Outcome o = runPlanted(a, d, work / "equal", root, pl, b);
    res = he::result(o.env);
    c.expect(res && he::str(res->find("outcome")) == "null" && he::integer(he::at(*res, "primary.nonzero")) == 0 &&
                 he::contains(he::str(res->find("reason")), "nothing to rank"),
             "E10-011", "US1-2 equal arms -> null: " + o.env.brief());
    pl.mode = "random_more";
    o = runPlanted(a, d, work / "random-more", root, pl, b);
    res = he::result(o.env);
    c.expect(res && he::str(res->find("outcome")) == "contrary" && he::num(he::at(*res, "primary.interval.1"), 1.0) < 0,
             "E10-012", "random search exploiting more -> contrary: " + o.env.brief());
    pl.mode = "guard_more";
    o = runPlanted(a, d, work / "guard-more", root, pl, b);
    res = he::result(o.env);
    {
        bool note = false;
        for (const auto& n : he::strings(res ? res->find("notes") : nullptr)) note = note || he::contains(n, "guards increased");
        c.expect(res && he::str(res->find("outcome")) == "null" && he::isTrue(he::at(*res, "secondary.guards_increased_exploitation")) &&
                     note,
                 "E10-013", "US2-2 guards exploiting more -> the note");
    }
    Plants ng;
    ng.guardSwitch = false;
    o = runPlanted(a, d, work / "no-guard-switch", root, ng, b);
    res = he::result(o.env);
    c.expect(res && he::str(res->find("outcome")) == "not_estimable" && he::contains(he::str(res->find("reason")), "guard") &&
                 o.legacyCalls == 1 && o.armsListed == 0 && o.calls == 1,
             "E10-014", "US1-3 no guard switch -> not_estimable before any campaign: " + o.env.brief());
    Plants na;
    na.adherence = false;
    o = runPlanted(a, d, work / "no-adherence", root, na, b);
    res = he::result(o.env);
    c.expect(res && he::str(res->find("outcome")) == "not_estimable" && he::contains(he::str(res->find("reason")), "adherence"),
             "E10-015", "US1-3 no adherence -> not_estimable: " + o.env.brief());
    Plants cr;
    cr.crashArm = "unguarded";
    cr.crashJob = "main-05-s20261204";
    o = runPlanted(a, d, work / "crash-job", root, cr, b);
    res = he::result(o.env);
    const JsonValue* ex = o.env.hasDoc ? he::at(o.env.doc, "result.exclusions") : nullptr;
    c.expect(he::size(ex) == 1 && res && he::str(res->find("outcome")) == "support" && he::integer(he::at(*res, "primary.n")) == 23 &&
                 he::integer(he::at(*res, "coverage.observed")) == 287 && he::size(he::at(*res, "coverage.not_observed")) == 1,
             "E10-016", "a crashed job is excluded, listed and its song leaves the primary: " + o.env.brief());

    // E10-017..021: the C13 raw table (EP.raw_table_checks) on guard_more with the crashed job, failed unit main-05
    {
        Plants rt;
        rt.mode = "guard_more";
        rt.crashArm = "unguarded";
        rt.crashJob = "main-05-s20261204";
        Outcome r1 = runPlanted(a, d, work / "raw-table", root, rt, b);
        const std::string rawText = hb::readText(r1.out / "raw.json");
        // without the table: the same folder analysed again after raw.json is removed (the C++ analysis has no
        // stand-in hook for stats.write_raw_table; the result object must not depend on the file)
        std::error_code ec;
        fs::remove(r1.out / "raw.json", ec);
        const auto again = he::Run(a, work / "unused", "E10").evidence(
            {"entry", "analyze", "--entry", "E10", "--run", r1.out.string(), "--mode", "dry"});
        const JsonValue* first = he::result(r1.env);
        const JsonValue* second = he::result(again);
        c.expect(r1.raw && first && second && he::dump(*first) == he::dump(*second) && !first->find("rows") &&
                     !first->find("raw"),
                 "E10-017", "C13 E10: raw.json written, and the result is identical with and without it: " + again.brief());
        const E39Spec s = e39Spec(a, work / "raw-e39", rawText);
        c.expect(r1.raw && he::str(r1.raw->find("schema")) == "mg.multiverse.raw/1" && s.estimate.has_value() &&
                     !s.label.empty() && !he::contains(s.label, "not analysed"),
                 "E10-018", "C13 E10: raw table valid: " + s.label + " " + s.brief);
        {
            // planted failing case of the C13 group: a raw table whose first row has no values is refused by E39's
            // validation (not analysed), so check E10-018 cannot pass on an unvalidated table
            auto bad = he::parse(rawText);
            if (bad && bad->members.count("rows") && !bad->members["rows"].items.empty())
                bad->members["rows"].items[0].members.erase("values");
            const E39Spec sb = e39Spec(a, work / "raw-e39-invalid", bad ? he::dump(*bad) : std::string("{}"));
            c.expect(!sb.estimate && he::contains(sb.label, "not analysed"), "E10-A07",
                     "C13 planted invalid raw table (a row without values) is not analysed by E39: " + sb.label);
        }
        const JsonValue* want = first ? he::at(*first, "primary.estimate") : nullptr;
        c.expect(want && want->kind == JsonValue::Kind::Number && s.estimate && std::fabs(*s.estimate - he::num(want)) <= 1e-12,
                 "E10-019", "C13 E10: baseline identity, preregistered specification vs frozen estimate");
        const JsonValue* rows = r1.raw ? r1.raw->find("rows") : nullptr;
        bool failedRow = false;
        for (std::size_t i = 0; rows && i < rows->items.size(); ++i)
            failedRow = failedRow || (he::str(rows->items[i].find("unit")) == "main-05" &&
                                      he::str(rows->items[i].find("status")) == "technical_failure");
        c.expect(failedRow, "E10-020", "C13 E10: failed unit main-05 kept as a technical_failure row");
        const std::vector<std::string> unknown;  // the old call passes no unknown units
        bool unknownKept = true;
        for (const auto& u : unknown) {
            bool found = false;
            for (std::size_t i = 0; rows && i < rows->items.size(); ++i)
                found = found || (he::str(rows->items[i].find("unit")) == u && he::str(rows->items[i].find("status")) == "ok");
            unknownKept = unknownKept && found;
        }
        c.expect(unknownKept, "E10-021", "C13 E10: unknown units kept as rows with a null value (none listed)");
    }

    // E10-022: the step list imports no network or process module (read as text, never imported)
    {
        const auto imports = he::pythonImports(hb::readText(a.src / "scripts/experiments/e10/analysis.py"));
        bool clean = true;
        for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"}) clean = clean && !imports.count(m);
        c.expect(clean, "E10-022", "no network or process module imported");
    }

    // MG-981 additions: overrides (FR-009), condition 10, determinism, arm budgets from the written configurations, O10
    {
        const std::string over = "{\"SONG_IDS\": [\"main-01\", \"main-02\", \"main-03\"], \"SEEDS\": [11, 12]}";
        Outcome t = runPlanted(a, d, work / "overrides-test", root, Plants{}, b, over);
        const JsonValue* r = he::result(t.env);
        c.expect(t.env.code() == 0 && he::str(he::at(t.env.doc, "result.overrides.SEEDS.1")) == "12" &&
                     r && he::integer(he::at(*r, "coverage.cells")) == 24,
                 "E10-A01", "test-mode overrides used and written into the result: " + t.env.brief());
        he::Run reg(a, work / "overrides-registered", "E10", "r7-e10");
        reg.setOverrides(over);
        reg.writeSteps(stepsDoc(reg, root, 1, 2, b.legacyHelp, {}));
        const auto r7 = reg.analyze("registered");
        c.expect(r7.code() == 7 && he::errorCode(r7) == "entry.refused.overrides_registered", "E10-A02",
                 "registered mode refuses test overrides: " + r7.brief());
    }
    {
        std::string body = b.adherenceBody(3);
        auto v = he::parse(body);
        if (v && v->members.count("result")) v->members["result"].members.erase("score_vs_plan");
        const fs::path dd = he::replaceCall(base.out, work / "missing-key" / "out", 2, v ? he::dump(*v) : std::string());
        const auto r = he::Run(a, work / "unused", "E10").evidence(
            {"entry", "analyze", "--entry", "E10", "--run", dd.string(), "--mode", "dry"});
        c.expect(r.code() == 5 && he::errorCode(r) == "entry.validation.missing_key" &&
                     he::contains(he::errorMessage(r), "score_vs_plan") && he::contains(he::errorMessage(r), "call-0002.json"),
                 "E10-A03", "condition 10: a missing required key exits 5 naming key and file: " + r.brief());
    }
    {
        const std::string first = hb::readText(base.out / "cells.json") + hb::readText(base.out / "raw.json");
        const auto again = he::Run(a, work / "unused", "E10").evidence(
            {"entry", "analyze", "--entry", "E10", "--run", base.out.string(), "--mode", "dry"});
        const std::string second = hb::readText(base.out / "cells.json") + hb::readText(base.out / "raw.json");
        c.expect(again.code() == 0 && base.env.hasDoc && again.hasDoc &&
                     he::dump(*he::at(again.doc, "result")) == he::dump(*he::at(base.env.doc, "result")) && first == second,
                 "E10-A04", "the same recorded folder analysed twice gives identical results and run files");
    }
    {
        std::map<std::string, long long> written;
        for (const char* arm : kArms) {
            const auto cfg = he::parse(hb::readText(base.out / "campaigns" / (std::string(arm) + ".json")));
            written[arm] = evaluations(cfg ? cfg->find("evolution") : nullptr);
        }
        c.expect(written == evals && written["random"] == 24 && written["unguarded"] == 24 && written["guarded"] == 24 &&
                     written["start"] == 1,
                 "E10-A05", "random-search arm budget equality: evaluations from each written campaign configuration");
    }
    {
        // the row O10 refusals on the exploit folder, on the first adherence call (start, main-01, seed 20261203): a
        // refused read excludes that cell only
        he::o10Group(c, a, baseRun, "E10", "dry", 2, "E10-O10");
    }

    he::manifestCheck(c, a, "e10", "E10-A06");

    // E10-023..028: the real entry through the repository's runner on a planted root (dry run, never of record)
    if (!(a.hasDevBin() && fs::is_regular_file(a.devBin / exe("midigenesis")) &&
          fs::is_regular_file(a.devBin / exe("midigenesis_ws")))) {
        std::printf("skip: the real-entry dry run needs midigenesis and midigenesis_ws, which this build does not have\n");
        return c.done();
    }
    c.expect(d.overridable.count("SONG_IDS") != 0, "E10-023",
             "bounded dry run: the song list to bound is an overridable constant (test-overrides.json)");
    std::map<std::string, std::string> files;
    const char* const dry[] = {"main-01", "main-07"};
    const char* const devSongs[] = {"pop", "rock"};
    for (int i = 0; i < 2; ++i) {
        files[std::string(kSongs) + "/" + dry[i] + ".mgl"] =
            hb::readText(a.src / "tests/fixtures/mgl/genres" / (std::string(devSongs[i]) + ".mgl"));
        files[std::string(kSidecars) + "/" + dry[i] + ".targets.json"] = sidecar(i == 0 ? 1 : 7);
    }
    files["scripts/experiments/e10/test-overrides.json"] = "{\"SONG_IDS\": [\"main-01\", \"main-07\"]}";
    {
        // E10 is recorded in the repository's frozen.json before the MG-708 margin rule; recorded entries are never
        // re-judged, so the planted root records it the same way (as the old test did)
        const auto frozen = he::parse(hb::readText(a.src / "scripts/experiments/frozen.json"));
        const JsonValue* e10 = frozen ? he::at(*frozen, "entries.E10") : nullptr;
        const JsonValue* rules = frozen ? frozen->find("claim_table_rules") : nullptr;
        files["scripts/experiments/frozen.json"] =
            "{\"schema\": " + he::quote(frozen ? he::str(frozen->find("schema")) : std::string()) +
            ", \"runner_version\": " + (frozen && frozen->find("runner_version") ? he::dump(*frozen->find("runner_version")) : std::string("null")) +
            ", \"entries\": {\"E10\": " + (e10 ? he::dump(*e10) : std::string("null")) +
            "}, \"claim_table_rules\": {\"path\": " + he::quote(rules ? he::str(rules->find("path")) : std::string()) +
            ", \"sha256\": null}}";
    }
    files["scripts/experiments/validated_methods.json"] =
        "{\"schema\": \"midigenesis.r6.validated_methods.v1\", \"methods\": {"
        "\"wilcoxon_signed_rank_exact\": {\"status\": \"validated\", \"evidence\": \"planted for the dry run\"}, "
        "\"hodges_lehmann\": {\"status\": \"validated\", \"evidence\": \"planted for the dry run\"}, "
        "\"percentile_bootstrap_ci\": {\"status\": \"validated\", \"evidence\": \"planted for the dry run\"}, "
        "\"exact_mcnemar\": {\"status\": \"validated\", \"evidence\": \"planted for the dry run\"}, "
        "\"holm\": {\"status\": \"validated\", \"evidence\": \"planted for the dry run\"}}}";
    std::printf("dry run inputs: %s/main-01.mgl (development pop), %s/main-07.mgl (development rock), planted sidecars\n",
                kSongs, kSongs);
    he::EntryRoot er(a, work / "entry-root", "E10", files);
    std::optional<JsonValue> dryRes;
    const auto r = er.run(dryRes);
    const auto cells = he::parse(hb::readText(er.out() / "cells.json"));
    std::size_t observed = 0;
    bool gensOk = cells.has_value();
    for (std::size_t i = 0; cells && i < cells->items.size(); ++i) {
        const JsonValue& x = cells->items[i];
        observed += he::str(x.find("status")) == "observed";
        const std::string arm = he::str(x.find("arm"));
        gensOk = gensOk && he::integer(x.find("generations_run")) == ((arm == "start" || arm == "random") ? 0 : 4);
    }
    const std::string outcome = dryRes ? he::str(dryRes->find("outcome")) : std::string();
    c.expect(dryRes && (outcome == "support" || outcome == "null" || outcome == "contrary") && cells &&
                 cells->items.size() == 24 && observed == 24,
             "E10-024", "bounded dry run: 24 cells observed: " + outcome + " " +
                            (dryRes ? he::str(dryRes->find("reason")) : std::string()) + " " + er.freezeMessage() + " " +
                            hb::tail(r.out, 400) + " " + hb::tail(r.err, 400));
    c.expect(gensOk, "E10-025", "bounded dry run: generations as frozen");
    std::vector<std::string> legacyGuards;
    int legacy = 0, adherence = 0;
    {
        const std::string att = hb::readText(er.out() / "attempts.jsonl");
        std::size_t s = 0;
        while (s < att.size()) {
            const auto e = att.find('\n', s);
            const auto v = he::parse(att.substr(s, e == std::string::npos ? std::string::npos : e - s));
            s = e == std::string::npos ? att.size() : e + 1;
            if (!v) continue;
            const std::string kind = he::str(v->find("kind"));
            const auto args = he::strings(v->find("args"));
            if (kind == "legacy") {
                if (legacy++ > 0 && !args.empty()) legacyGuards.push_back(args.back());
            }
            if (kind == "call" && !args.empty() && args[0] == "adherence") ++adherence;
        }
    }
    std::sort(legacyGuards.begin(), legacyGuards.end());
    c.expect(legacy == 5 && legacyGuards == std::vector<std::string>{"off", "off", "off", "on"}, "E10-026",
             "bounded dry run: help plus four campaigns logged with their guard state: " + he::list(legacyGuards));
    c.expect(adherence == 24, "E10-027", "bounded dry run: 24 adherence calls logged");
    int kept = 0;
    std::error_code ec;
    const fs::path keptDir = er.root() / "out" / "experiments" / "E-10";
    for (auto it = fs::recursive_directory_iterator(keptDir, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
        kept += it->is_regular_file() && it->path().extension() == ".mid";
    c.expect(kept == 24, "E10-028", "bounded dry run: every selected song kept under out/experiments: " + std::to_string(kept));
    return c.done();
}
