// research.r6_e60 (MG-816, R6-225; converted by MG-981 from tests/r6/e60/test_e60.py): the E60 stale-base refusal
// census. Subject: `mg_evidence entry describe|step|analyze --entry E60` (subprocess, T4), fed recorded run folders laid
// out as the runner writes them (MG-909, row O10): the old simulated workspace host (ten notes per workspace, note 10
// locked, a locked track; planted defects: a stale edit that commits, a refused control, a crashed edit, a failed
// import, a workspace with one note) becomes a planted host written here, replayed in the order of the thin step list
// scripts/experiments/e60/analysis.py: `entry step --step cases`, per workspace the import (the runner's setup attempt,
// listed in steps.json), per case `studio info`, `studio snapshot` (kept as inputs/<case>.song.json with its sha256),
// `entry step --step plan`, the intervening and the target `studio edit apply`. Reply bodies are real-shaped: the pinned
// captures tests/evidence/entries/m9/real (info, snapshot, edit_apply, edit_apply_refused, song.json) with only the
// planted revision, error code and tracks changed. The small case set is the planted root tests/r6/e60/fixtures/root-small
// (the old make_cases(["main-01", "main-04"], 2) output) with SONG_IDS and PER_CLASS overridden in test mode; the frozen
// cases.json of the repository is only read (`entry step --step cases`). The old runner dry run stays a subprocess of
// the repository's runner on a planted root (tests/r6/e60/fixtures/root-dry, a development song under the main-01 name).
// Expected values are the old test's hand-written constants (T1). Assertion map:
// specs/981-mg-981-convert-entry-tests-e10-e60-e14-e15-e26/evidence/test_e60.assertion-map.md.
#include "he_entry.h"

#include "files.h"
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using he::JsonValue;
// Old site with no new assertion (MG-981 T034): the simulated studio's `def check(self, *a)` stub (old line 41);
// the fake studio is removed (planted run folders replace it).
[[maybe_unused]] const char* const kRetired[] = {"E60-041"};

const char* const kReal = "tests/evidence/entries/m9/real";
const char* const kSmall = "tests/r6/e60/fixtures/root-small";
const char* const kDry = "tests/r6/e60/fixtures/root-dry";
const char* const kCases = "scripts/experiments/e60/cases.json";
const char* const kSongs = "tests/fixtures/r6/main/songs";
const char* const kOver = "{\"SONG_IDS\": [\"main-01\", \"main-04\"], \"PER_CLASS\": 2}";
const long long kCrash = 3221225477LL;

std::string exe(const std::string& name) {
#ifdef _WIN32
    return name + ".exe";
#else
    return name;
#endif
}

JsonValue jstr(const std::string& s) {
    JsonValue v;
    v.kind = JsonValue::Kind::String;
    v.text = s;
    return v;
}

// The real-shaped bodies (m9 captures) with the planted fields only.
struct Bodies {
    JsonValue info, editOk, editRefused, song;
    std::string snapshot;
    std::string infoBody(long long head) const {
        JsonValue v = info;
        if (v.members.count("result") && v.members["result"].members.count("head"))
            v.members["result"].members["head"].members["revision"] = jstr("rev" + std::to_string(head));
        return he::dump(v) + "\n";
    }
    std::string editBody(long long head) const {
        JsonValue v = editOk;
        if (v.members.count("result")) v.members["result"].members["revision"] = jstr("rev" + std::to_string(head));
        v.members["revision"] = jstr("rev" + std::to_string(head));
        return he::dump(v) + "\n";
    }
    std::string refusedBody(const std::string& code) const {
        JsonValue v = editRefused;
        if (v.members.count("error")) {
            v.members["error"].members["code"] = jstr(code);
            v.members["error"].members["message"] = jstr("planted");
        }
        return he::dump(v) + "\n";
    }
    // the song snapshot: the real song document with two planted tracks (the old simulation's ten notes, note 10
    // locked, and a locked track holding note 99)
    std::string songBody(const std::map<long long, long long>& notes) const {
        JsonValue v = song;
        JsonValue& tracks = v.members["tracks"];
        JsonValue t0 = tracks.items.size() > 0 ? tracks.items[0] : JsonValue();
        JsonValue t1 = tracks.items.size() > 1 ? tracks.items[1] : JsonValue();
        auto row = [](long long id, long long vel, bool locked) {
            return he::J("[" + std::to_string(id) + ", 0, 60, 60, " + std::to_string(vel) + ", 0, " +
                         (locked ? "true" : "false") + ", \"\"]");
        };
        t0.members["locked"] = he::J("false");
        t0.members["notes"] = he::J("[]");
        for (const auto& [id, vel] : notes) t0.members["notes"].items.push_back(row(id, vel, id == 10));
        t1.members["locked"] = he::J("true");
        t1.members["notes"] = he::J("[]");
        t1.members["notes"].items.push_back(row(99, 1, false));
        tracks.items = {t0, t1};
        return he::dump(v) + "\n";
    }
};

struct Plants {
    bool staleCommits = false;
    int refuseControl = 0;
    std::string crash, importFails, oneNote;
};

struct Ws {
    long long head = 1, last = -1;
    std::map<long long, long long> notes;
};

struct Outcome {
    hb::EvidenceRun env;
    std::optional<JsonValue> rows;
    fs::path out;
    std::vector<std::string> opsSent;      // every ops text sent with edit apply
    std::vector<std::string> assertFails;  // the old simulation's assert statements, as findings
    std::set<std::string> editedWs;        // workspaces that got an edit apply
    std::string problem;
};

struct CaseRow {
    std::string id;
    std::string intervening = "null", target = "null", info = "null", snapshot = "null", kept = "null";
};
struct WsRow {
    std::string song;
    long long importExit = 0;
    bool envNone = false;
    std::vector<CaseRow> cases;
};

std::string stepsDoc(const he::Run& run, const fs::path& root, const std::vector<WsRow>& ws) {
    std::string w;
    for (const auto& x : ws) {
        std::string cs;
        for (const auto& c : x.cases)
            cs += (cs.empty() ? "" : ", ") + std::string("{\"case\": ") + he::quote(c.id) +
                  ", \"intervening_call\": " + c.intervening + ", \"target_call\": " + c.target +
                  ", \"info_call\": " + c.info + ", \"snapshot_call\": " + c.snapshot + ", \"snapshot\": " + c.kept + "}";
        w += (w.empty() ? "" : ", ") + std::string("{\"song\": ") + he::quote(x.song) + ", \"import\": {\"exit\": " +
             std::to_string(x.importExit) + ", \"envelope_none\": " + (x.envNone ? "true" : "false") + "}, \"cases\": [" +
             cs + "]}";
    }
    return "{\"schema\": \"mg.entry.steps/1\", \"run_id\": " + he::quote(run.runId()) +
           ", \"entry\": \"E60\", \"context\": {\"seeds\": [20261203], \"fallback_active\": false, \"dry_run\": true}, "
           "\"root\": " + he::quote(root.string()) + ", \"no_binaries\": false, \"workspaces\": [" + w + "]}";
}

void plantRoot(const he::Args& a, const fs::path& root, const fs::path& from) {
    mgh::writeBytes(root / kCases, hb::readText(a.src / from / kCases));
    const std::string song = hb::readText(a.src / "tests/fixtures/mgl/genres/pop.mgl");
    for (const char* s : {"main-01", "main-04"}) mgh::writeBytes(root / kSongs / (std::string(s) + ".mgl"), song);
}

// The thin step list (scripts/experiments/e60/analysis.py) against the planted workspace host, recorded in run.
Outcome runPlantedIn(he::Run& run, const fs::path& root, const Plants& p, const Bodies& b,
                     long long seed) {
    Outcome o;
    run.setOverrides(kOver);
    o.out = run.out();
    std::vector<WsRow> ws;
    run.writeSteps(stepsDoc(run, root, ws));
    const auto frozen = run.step("cases");
    const JsonValue* fr = he::result(frozen);
    if (!fr || !he::isTrue(fr->find("ok"))) {
        o.problem = "entry step cases: " + frozen.brief();
        o.env = run.analyze();
        return o;
    }
    const auto od = run.describe();
    const std::vector<std::string> songs =
        he::strings(od.hasDoc ? he::at(od.doc, "result.constants.SONG_IDS.value") : nullptr);
    const fs::path tmp = run.out().parent_path() / "e60-tmp";
    std::map<std::string, Ws> state;
    int headEdits = 0;
    for (const auto& song : songs) {
        const fs::path wsDir = tmp / ("ws-" + song), wtmp = tmp / ("t-" + song);
        const fs::path source = root / kSongs / (song + ".mgl");
        // the old simulation's asserts on the import: configuration release, seed 20261203, the source a file
        if (seed != 20261203 || !fs::is_regular_file(source)) o.assertFails.push_back("import " + song);
        WsRow row;
        row.song = song;
        if (song == p.importFails) {
            row.importExit = 5;
            ws.push_back(row);
            continue;
        }
        Ws w;
        if (song == p.oneNote) w.notes[10] = 64;
        else
            for (long long i = 1; i <= 10; ++i) w.notes[i] = 64;
        ws.push_back(row);
        const JsonValue* cases = he::at(*fr, "cases");
        for (std::size_t i = 0; cases && i < cases->items.size(); ++i) {
            const JsonValue& cs = cases->items[i];
            if (he::str(cs.find("workspace")) != song) continue;
            CaseRow cr;
            cr.id = he::str(cs.find("case"));
            ws.back().cases.push_back(cr);
            CaseRow& c = ws.back().cases.back();
            c.info = std::to_string(run.studio({"info", "--project", wsDir.string()}, he::Exit::of(0), b.infoBody(w.head)));
            const fs::path snap = wtmp / "song.json";
            const std::string songDoc = b.songBody(w.notes);
            mgh::writeBytes(snap, songDoc);
            c.snapshot = std::to_string(run.studio(
                {"snapshot", "--project", wsDir.string(), "--out", snap.string(), "--overwrite"}, he::Exit::of(0), b.snapshot));
            const std::string keptRel = "inputs/" + cr.id + ".song.json";
            mgh::writeBytes(run.out() / keptRel, songDoc);
            c.kept = "{\"path\": " + he::quote(keptRel) + ", \"sha256\": " + he::quote(mgh::sha256Hex(songDoc)) + "}";
            run.writeSteps(stepsDoc(run, root, ws));
            run.writeIndex();  // the runner appends each listing line as the call ends
            const auto st = run.step("plan");
            const JsonValue* plan = he::result(st);
            if (!plan) {
                o.problem = "entry step plan: " + st.brief();
                break;
            }
            if (!he::str(plan->find("status")).empty()) continue;
            const std::string base = he::str(plan->find("base"));
            // one edit apply as the old simulation answered it; returns (exit, call)
            auto edit = [&](const std::string& opsText, const std::string& tag) {
                const fs::path ops = wtmp / ("ops-" + tag + ".json");
                mgh::writeBytes(ops, opsText);
                o.opsSent.push_back(opsText);
                o.editedWs.insert(song);
                const std::vector<std::string> args = {"edit", "apply", "--project", wsDir.string(), "--ops", ops.string(),
                                                       "--base-revision", base};
                const auto op = he::parse(opsText);
                const JsonValue* o0 = op && !op->items.empty() ? &op->items[0] : nullptr;
                const long long note = he::integer(o0 ? o0->find("note") : nullptr);
                const long long vel = he::integer(o0 ? o0->find("velocity") : nullptr);
                // the old simulation's assert on the op: modify, an existing unlocked note, a changed velocity
                if (!o0 || he::str(o0->find("op")) != "modify" || !w.notes.count(note) || note == 10 || vel == w.notes[note])
                    o.assertFails.push_back("op " + tag + ": " + opsText);
                const bool intervening = tag.size() > 12 && tag.substr(tag.size() - 12) == "-intervening";
                if (!p.crash.empty() && tag == p.crash) return std::make_pair(kCrash, run.studio(args, he::Exit::of(kCrash), ""));
                if (base == "rev" + std::to_string(w.head)) {
                    headEdits += intervening ? 0 : 1;
                    if (headEdits == p.refuseControl && !intervening)
                        return std::make_pair(7LL, run.studio(args, he::Exit::of(7), b.refusedBody("ws.service.locked")));
                } else if (!(p.staleCommits && note != w.last)) {
                    return std::make_pair(7LL, run.studio(args, he::Exit::of(7), b.refusedBody("ws.service.stale")));
                }
                w.notes[note] = vel;
                ++w.head;
                w.last = note;
                return std::make_pair(0LL, run.studio(args, he::Exit::of(0), b.editBody(w.head)));
            };
            const JsonValue* iv = plan->find("intervening");
            if (iv && iv->kind == JsonValue::Kind::String) {
                const auto r = edit(iv->text, cr.id + "-intervening");
                c.intervening = std::to_string(r.second);
                if (r.first != 0) continue;
            }
            c.target = std::to_string(edit(he::str(plan->find("target")), cr.id).second);
        }
    }
    run.writeSteps(stepsDoc(run, root, ws));
    o.env = run.analyze();
    o.rows = he::parse(hb::readText(run.out() / "cases-result.json"));
    return o;
}

Outcome runPlanted(const he::Args& a, const fs::path& dir, const fs::path& root, const Plants& p, const Bodies& b,
                   long long seed) {
    he::Run run(a, dir, "E60", "r7-e60");
    return runPlantedIn(run, root, p, b, seed);
}

long long notObserved(const JsonValue* res, const std::string& prefix) {
    long long n = 0;
    const JsonValue* cov = res ? res->find("coverage") : nullptr;
    for (std::size_t i = 0; cov && i < cov->items.size(); ++i) {
        const std::string s = he::str(cov->items[i].find("status"));
        n += prefix.empty() ? s != "observed" : s.rfind(prefix, 0) == 0;
    }
    return n;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e60, int argc, char** argv) {
    const he::Args a = he::parseArgs(argc, argv);
    if (!a.error.empty()) {
        std::printf("FAIL usage: %s\n", a.error.c_str());
        return 2;
    }
    he::Checks c("r6_e60", a.mutate);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    he::Scratch tmp(a, "r7-e60");
    const fs::path work = tmp.path();
    const he::Describe d = he::describe(a, "E60");

    // E60-001..003: the frozen case set of the repository (`entry step --step cases` on the real cases.json, read only)
    he::Run real(a, work / "frozen", "E60", "r7-e60");
    real.writeSteps(stepsDoc(real, a.src, {}));
    const auto fz = real.step("cases");
    const JsonValue* fr = he::result(fz);
    c.expect(fr && he::isTrue(fr->find("ok")), "E60-001", "cases.json is the frozen output of make_cases(): " + fz.brief());
    const JsonValue* cs = fr ? fr->find("cases") : nullptr;
    const std::vector<std::string> songIds = d.constants.count("SONG_IDS") ? he::strings(&d.constants.at("SONG_IDS"))
                                                                           : std::vector<std::string>();
    const std::vector<std::string> classes = d.constants.count("CLASSES") ? he::strings(&d.constants.at("CLASSES"))
                                                                          : std::vector<std::string>();
    std::set<std::string> wsSeen;
    std::map<std::string, std::vector<std::string>> orders;
    std::map<std::pair<std::string, std::string>, int> per;
    for (std::size_t i = 0; cs && i < cs->items.size(); ++i) {
        const std::string w = he::str(cs->items[i].find("workspace")), k = he::str(cs->items[i].find("class"));
        wsSeen.insert(w);
        orders[w].push_back(k);
        ++per[{w, k}];
    }
    bool five = !songIds.empty() && !classes.empty();
    for (const auto& w : songIds)
        for (const auto& k : classes) five = five && per[{w, k}] == 5;
    c.expect(he::size(cs) == 120 && wsSeen.size() == 8 && five, "E60-002", "120 cases: 8 workspaces x 3 classes x 5");
    std::set<std::vector<std::string>> distinct;
    for (const auto& w : songIds) distinct.insert(orders[w]);
    c.expect(distinct.size() > 1, "E60-003", "class order randomised per workspace");
    // E60-A08 (MG-981 T024, residual row R-describe S 124/125): SONG_IDS and CLASSES through `entry describe` against
    // the old test's literals (its BOUNDS line f"main-{n:02d}" for n in (1, 4, 7, 10, 13, 16, 19, 22), and the three
    // class names of its refusal-code check)
    {
        std::vector<std::string> wantIds;
        for (int n : {1, 4, 7, 10, 13, 16, 19, 22}) wantIds.push_back("main-" + he::fmt2(n));
        const std::set<std::string> classSet(classes.begin(), classes.end());
        c.expect(songIds == wantIds && classes.size() == 3 &&
                     classSet == std::set<std::string>{"control", "stale_conflict", "stale_disjoint"},
                 "E60-A08", "the frozen workspaces and classes (describe): " + he::list(songIds) + " / " + he::list(classes));
    }
    // E60-A09 (MG-981 T024, residual row S 93, done as a committed planted fixture): the dry-run case set
    // tests/r6/e60/fixtures/root-dry is make_cases(["main-01"], 1), asked of `entry step --step cases` with the dry
    // run's bounds as test overrides (the old test generated it with mod.make_cases(["main-01"], 1))
    {
        he::Run dry(a, work / "dry-cases", "E60", "r7-e60");
        dry.setOverrides("{\"SONG_IDS\": [\"main-01\"], \"PER_CLASS\": 1}");
        dry.writeSteps(stepsDoc(dry, a.src / kDry, {}));
        const auto ds = dry.step("cases");
        const JsonValue* dr = he::result(ds);
        c.expect(dr && he::isTrue(dr->find("ok")) && he::size(dr->find("cases")) == 3, "E60-A09",
                 "the committed dry-run case set is make_cases([\"main-01\"], 1): " + ds.brief());
    }

    Bodies b;
    b.info = he::parse(hb::readText(a.src / kReal / "info.json")).value_or(JsonValue());
    b.editOk = he::parse(hb::readText(a.src / kReal / "edit_apply.json")).value_or(JsonValue());
    b.editRefused = he::parse(hb::readText(a.src / kReal / "edit_apply_refused.json")).value_or(JsonValue());
    b.song = he::parse(hb::readText(a.src / kReal / "song.json")).value_or(JsonValue());
    b.snapshot = hb::readText(a.src / kReal / "snapshot.json");
    const fs::path root = work / "root";
    plantRoot(a, root, kSmall);
    const long long seed = d.constants.count("SEED") ? he::integer(&d.constants.at("SEED")) : -1;

    // E60-004..011: US1-1 design holds
    he::Run baseRun(a, work / "base", "E60", "r7-e60");
    Outcome base = runPlantedIn(baseRun, root, Plants{}, b, seed);
    bool importOk = true, programOk = true, onlyEdits = true, opsOk = true;
    for (const auto& f : base.assertFails) {
        importOk = importOk && f.rfind("import ", 0) != 0;
        opsOk = opsOk && f.rfind("op ", 0) != 0;
    }
    for (const auto& ln : baseRun.indexLines()) {
        const auto v = he::parse(ln);
        const auto listed = he::strings(v ? v->find("argv") : nullptr);
        programOk = programOk && v && he::str(v->find("program")) == "midigenesis_ws" && he::str(v->find("config")) == "release";
        if (listed.size() > 2 && listed[2] != "info" && listed[2] != "snapshot")
            onlyEdits = onlyEdits && listed.size() > 3 && listed[2] == "edit" && listed[3] == "apply";
    }
    c.expect(importOk && seed == 20261203, "E60-004",
             "workspace import: configuration release, seed 20261203, the source song a file " + base.problem);
    c.expect(programOk && !baseRun.indexLines().empty(), "E60-005", "every studio call is midigenesis_ws, configuration release");
    c.expect(onlyEdits, "E60-006", "every studio call other than info and snapshot is edit apply");
    c.expect(opsOk && !base.opsSent.empty(), "E60-007",
             "every edit op modifies an existing unlocked note with a changed velocity");
    const JsonValue* res = he::result(base.env);
    c.expect(res && he::str(res->find("outcome")) == "support" && he::str(he::at(*res, "primary.estimate")) == "1.0" &&
                 he::integer(he::at(*res, "primary.n_units")) == 4 &&
                 he::str(he::at(*res, "secondary.stale_conflict_refusal.rate")) == "1.0" &&
                 he::str(he::at(*res, "secondary.control_commit.rate")) == "1.0",
             "E60-008", "US1-1 design holds: stale refused, control committed: " + base.env.brief());
    c.expect(res && he::dump(*he::at(*res, "secondary.refusal_codes")) ==
                        he::dump(he::J("{\"control\": {}, \"stale_disjoint\": {\"ws.service.stale\": 4}, "
                                       "\"stale_conflict\": {\"ws.service.stale\": 4}}")) &&
                 he::at(*res, "secondary.per_workspace.main-04") &&
                 he::dump(*he::at(*res, "secondary.per_workspace.main-04")) ==
                     he::dump(he::J("{\"control\": 2, \"stale_disjoint\": 2, \"stale_conflict\": 2}")) &&
                 base.rows && base.rows->items.size() == 12,
             "E60-009", "refusal codes per class and counts per workspace");
    c.expect(res && !he::at(*res, "primary.p_raw") && he::str(he::at(*res, "primary.mde")).rfind("not_applicable", 0) == 0,
             "E60-010", "no p, no interval");
    {
        bool locked = false;
        for (const auto& t : base.opsSent) {
            const auto op = he::parse(t);
            for (std::size_t i = 0; op && i < op->items.size(); ++i) {
                const long long n = he::integer(op->items[i].find("note"));
                locked = locked || n == 99 || n == 10;
            }
        }
        c.expect(!base.opsSent.empty() && !locked, "E60-011", "locked notes and locked tracks are never edited");
    }

    // E60-012..016: the planted defects
    Plants sc;
    sc.staleCommits = true;
    Outcome o = runPlanted(a, work / "stale-commits", root, sc, b, seed);
    res = he::result(o.env);
    c.expect(res && he::str(res->find("outcome")) == "contrary" && he::str(he::at(*res, "primary.estimate")) == "0.0" &&
                 he::str(he::at(*res, "secondary.stale_conflict_refusal.rate")) == "1.0" &&
                 he::contains(he::str(res->find("reason")), "defect"),
             "E60-012", "US1-2 a stale disjoint edit commits -> contrary, defect named: " + o.env.brief());
    Plants rc;
    rc.refuseControl = 1;
    o = runPlanted(a, work / "refuse-control", root, rc, b, seed);
    res = he::result(o.env);
    c.expect(res && he::str(res->find("outcome")) == "contrary" &&
                 he::num(he::at(*res, "secondary.control_commit.rate"), 1.0) < 1.0,
             "E60-013", "a refused control -> contrary: " + o.env.brief());
    // the first stale_disjoint case of the planted case set (read from the planted cases file)
    std::string crashCase;
    {
        const auto small = he::parse(hb::readText(a.src / kSmall / kCases));
        const JsonValue* sc2 = small ? small->find("cases") : nullptr;
        for (std::size_t i = 0; sc2 && i < sc2->items.size() && crashCase.empty(); ++i)
            if (he::str(sc2->items[i].find("class")) == "stale_disjoint") crashCase = he::str(sc2->items[i].find("case"));
    }
    Plants cr;
    cr.crash = crashCase;
    o = runPlanted(a, work / "crash-case", root, cr, b, seed);
    res = he::result(o.env);
    const JsonValue* ex = o.env.hasDoc ? he::at(o.env.doc, "result.exclusions") : nullptr;
    c.expect(res && he::str(res->find("outcome")) == "not_estimable" && he::size(ex) == 1 &&
                 he::str(he::at(*ex, "0.unit")) == crashCase && he::str(he::at(*ex, "0.reason")) == "crash exit 3221225477",
             "E60-014", "crash excluded, listed, incomplete census: " + o.env.brief());
    Plants im;
    im.importFails = "main-04";
    o = runPlanted(a, work / "import-fails", root, im, b, seed);
    res = he::result(o.env);
    c.expect(res && he::str(res->find("outcome")) == "not_estimable" && notObserved(res, "") == 6, "E60-015",
             "a failed workspace import leaves its cases not observed: " + o.env.brief());
    Plants on;
    on.oneNote = "main-01";
    o = runPlanted(a, work / "one-note", root, on, b, seed);
    res = he::result(o.env);
    c.expect(res && he::str(res->find("outcome")) == "not_estimable" &&
                 notObserved(res, "not_observed: no head or fewer than two") == 6 && !o.editedWs.count("main-01"),
             "E60-016", "a workspace with fewer than two editable notes leaves its cases not observed, nothing edited");

    // E60-017: the step list imports no network or process module (read as text, never imported)
    {
        const auto imports = he::pythonImports(hb::readText(a.src / "scripts/experiments/e60/analysis.py"));
        bool clean = true;
        for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"}) clean = clean && !imports.count(m);
        c.expect(clean, "E60-017", "no network or process module imported");
    }

    // MG-981 additions: overrides (FR-009), condition 10, determinism, the differing case set, a changed kept file, O10
    {
        const JsonValue* r = he::result(base.env);
        c.expect(base.env.code() == 0 && he::str(he::at(base.env.doc, "result.overrides.SONG_IDS.1")) == "main-04" && r &&
                     he::integer(he::at(*r, "secondary.cases")) == 12,
                 "E60-A01", "test-mode overrides used and written into the result: " + base.env.brief());
        he::Run reg(a, work / "overrides-registered", "E60", "r7-e60");
        reg.setOverrides(kOver);
        reg.writeSteps(stepsDoc(reg, root, {}));
        const auto r7 = reg.analyze("registered");
        c.expect(r7.code() == 7 && he::errorCode(r7) == "entry.refused.overrides_registered", "E60-A02",
                 "registered mode refuses test overrides: " + r7.brief());
    }
    {
        // condition 10 on the one required key of the analysis input (steps.json workspaces); a studio reply key the
        // analysis reads with a default (info result.head) keeps the old default instead: the case is not observed
        he::Run run(a, work / "missing-key", "E60", "r7-e60");
        run.setOverrides(kOver);
        run.writeSteps("{\"schema\": \"mg.entry.steps/1\", \"run_id\": \"r7-e60\", \"entry\": \"E60\", \"context\": "
                       "{\"seeds\": [20261203], \"fallback_active\": false, \"dry_run\": true}, \"root\": " +
                       he::quote(root.string()) + ", \"no_binaries\": false}");
        const auto r = run.analyze();
        auto info = he::parse(hb::readText(base.out / "recorded" / "call-0001.json"));
        if (info && info->members.count("result")) info->members["result"].members.erase("head");
        const fs::path nh = he::replaceCall(base.out, work / "no-head" / "out", 1, info ? he::dump(*info) : std::string());
        const auto r2 = he::Run(a, work / "unused", "E60").evidence(
            {"entry", "analyze", "--entry", "E60", "--run", nh.string(), "--mode", "dry", "--test-overrides",
             (work / "base" / "overrides.json").string()});
        const JsonValue* res2 = he::result(r2);
        c.expect(r.code() == 5 && he::errorCode(r) == "entry.validation.missing_key" &&
                     he::contains(he::errorMessage(r), "workspaces") && he::contains(he::errorMessage(r), "steps.json") &&
                     res2 && he::str(he::at(*res2, "coverage.0.status")) == "not_observed: no head or fewer than two editable notes",
                 "E60-A03", "condition 10: a missing required key exits 5 naming key and file; an info reply without "
                            "result.head keeps the old default: " + r.brief() + " " + r2.brief());
    }
    {
        const std::string first = hb::readText(base.out / "cases-result.json") + hb::readText(base.out / "cases.json");
        const auto again = he::Run(a, work / "unused", "E60").evidence(
            {"entry", "analyze", "--entry", "E60", "--run", base.out.string(), "--mode", "dry", "--test-overrides",
             (work / "base" / "overrides.json").string()});
        const std::string second = hb::readText(base.out / "cases-result.json") + hb::readText(base.out / "cases.json");
        c.expect(again.code() == 0 && base.env.hasDoc && again.hasDoc &&
                     he::dump(*he::at(again.doc, "result")) == he::dump(*he::at(base.env.doc, "result")) && first == second,
                 "E60-A04", "the same recorded folder analysed twice gives identical results and run files");
    }
    {
        // a planted differing case set: the old not_estimable record and no studio call
        const fs::path droot = work / "root-differs";
        plantRoot(a, droot, kSmall);
        mgh::writeBytes(droot / kCases, "{\"cases\": []}\n");
        he::Run run(a, work / "differs", "E60", "r7-e60");
        Outcome od = runPlantedIn(run, droot, Plants{}, b, seed);
        const JsonValue* r = he::result(od.env);
        c.expect(r && he::str(r->find("outcome")) == "not_estimable" &&
                     he::str(r->find("reason")) == "cases.json differs from make_cases() (the frozen case set)" &&
                     run.calls() == 0,
                 "E60-A05", "a differing case set gives the old not_estimable record and no call: " + od.env.brief());
    }
    {
        const fs::path kd = work / "kept-changed" / "out";
        std::error_code ec;
        fs::create_directories(kd.parent_path(), ec);
        fs::copy(base.out, kd, fs::copy_options::recursive, ec);
        const fs::path k = kd / "inputs" / "main-01#01.song.json";
        mgh::writeBytes(k, hb::readText(k) + " ");
        const auto r = he::Run(a, work / "unused", "E60").evidence(
            {"entry", "analyze", "--entry", "E60", "--run", kd.string(), "--mode", "dry", "--test-overrides",
             (work / "base" / "overrides.json").string()});
        bool tf = false;
        const JsonValue* t = r.hasDoc ? he::at(r.doc, "result.technical_failures") : nullptr;
        for (std::size_t i = 0; t && i < t->items.size(); ++i) tf = tf || he::str(t->items[i].find("reason")) == "kept_file.hash_mismatch";
        const JsonValue* rr = he::result(r);
        c.expect(r.code() == 0 && tf && rr && he::str(rr->find("outcome")) == "not_estimable", "E60-A06",
                 "a changed kept snapshot is a technical failure: " + r.brief());
    }
    // the row O10 refusals on the base folder, on the first info call (case main-01#01): a refused read excludes that
    // case only
    he::o10Group(c, a, baseRun, "E60", "dry", 1, "E60-O10", {"--test-overrides", (work / "base" / "overrides.json").string()});

    he::manifestCheck(c, a, "e60", "E60-A07");

    // E60-018..023: the real entry through the repository's runner on a planted root (dry run, never of record)
    if (!(a.hasDevBin() && fs::is_regular_file(a.devBin / exe("midigenesis_ws")))) {
        std::printf("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have\n");
        return c.done();
    }
    c.expect(d.overridable.count("SONG_IDS") != 0 && d.overridable.count("PER_CLASS") != 0, "E60-018",
             "bounded dry run: SONG_IDS and PER_CLASS are overridable constants (test-overrides.json)");
    std::map<std::string, std::string> files;
    files[kCases] = hb::readText(a.src / kDry / kCases);
    files[std::string(kSongs) + "/main-01.mgl"] = hb::readText(a.src / "tests/fixtures/mgl/genres/lofi_hiphop.mgl");
    files["scripts/experiments/e60/test-overrides.json"] = "{\"SONG_IDS\": [\"main-01\"], \"PER_CLASS\": 1}";
    he::EntryRoot er(a, work / "entry-root", "E60", files);
    std::optional<JsonValue> dry;
    const auto r = er.run(dry);
    c.expect(dry && he::str(dry->find("outcome")) == "support", "E60-019",
             "bounded dry run: support (the product refuses both stale cases, commits the control): " +
                 (dry ? he::str(dry->find("outcome")) + " " + he::str(dry->find("reason")) : std::string("no result")) + " " +
                 er.freezeMessage() + hb::tail(r.out, 400) + " " + hb::tail(r.err, 600));
    c.expect(dry && he::str(he::at(*dry, "primary.estimate")) == "1.0" &&
                 he::str(he::at(*dry, "secondary.stale_conflict_refusal.rate")) == "1.0" &&
                 he::str(he::at(*dry, "secondary.control_commit.rate")) == "1.0" &&
                 he::at(*dry, "secondary.refusal_codes.stale_disjoint") &&
                 he::dump(*he::at(*dry, "secondary.refusal_codes.stale_disjoint")) == he::dump(he::J("{\"ws.service.stale\": 1}")),
             "E60-020", "bounded dry run: 1/1 refused with ws.service.stale, control committed");
    std::set<std::string> kinds;
    {
        const std::string att = hb::readText(er.out() / "attempts.jsonl");
        std::size_t s = 0;
        while (s < att.size()) {
            const auto e = att.find('\n', s);
            const auto v = he::parse(att.substr(s, e == std::string::npos ? std::string::npos : e - s));
            s = e == std::string::npos ? att.size() : e + 1;
            if (v) kinds.insert(he::str(v->find("kind")));
        }
    }
    c.expect(kinds.count("setup") != 0, "E60-021", "bounded dry run: the workspace import is an attempt of kind setup");
    std::error_code ec;
    c.expect(fs::is_regular_file(er.out() / "cases-result.json", ec) && fs::is_regular_file(er.out() / "cases.json", ec),
             "E60-022", "bounded dry run: cases-result.json and the cases.json copy written");
    const auto man = he::parse(hb::readText(er.out() / "manifest.json"));
    c.expect(man && he::str(man->find("mode")) == "dry", "E60-023", "never of record: mode dry");
    return c.done();
}
