// research.r6_e41 (MG-798, R6-143; converted by MG-982 from tests/r6/e41/test_e41.py): the E41 metamorphic census.
// Subject: `mg_evidence entry describe|analyze --entry E41` and `mg_evidence result check --entry E41` (subprocesses,
// T4), fed recorded run folders laid out as the runner writes them (MG-909, row O10): the old fake studio's answers (the
// catalog, the metric census over four metrics x three declared relations plus an undeclared and a known-change run,
// the canary) are planted replies (P) written call by call in the order of the thin step list
// scripts/experiments/e41/analysis.py, and the planted MG-715 verdict tables lie under a planted root named in
// steps.json. The old runner dry run stays a subprocess of the repository's runner on a planted root, bounded by a
// test-overrides file (CASES 3) instead of an edited analysis. Expected values are the old test's hand-written constants
// (T1). Assertion map: specs/982-.../evidence/test_e41.assertion-map.md.
#include "he_entry.h"

#include "files.h"
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

namespace fs = std::filesystem;
using he::JsonValue;

const char* const kSkip =
    "skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have";
const char* const kRelations[] = {"transpose", "time_shift:bars", "track_reorder"};
const char* const kMetrics[] = {"harmony.a", "harmony.b", "rhythm.c", "melody.d"};
const char* const kEngineHolds =
    "[{\"component\": \"e1\", \"relation\": \"transpose_equivariant\", \"verdict\": \"holds\", \"cases\": 2, \"applied\": 2}]";
const char* const kEngineFails =
    "[{\"component\": \"e2\", \"relation\": \"transpose_equivariant\", \"verdict\": \"fails\", \"cases\": 2, \"applied\": 2}]";

// The old Sim's keyword plants.
struct Plants {
    std::pair<std::string, std::string> violate, unchecked;
    bool canaryFlagged = true, catalog = true, crashCanary = false, release = true;
    std::vector<std::string> skipped;
    std::string engines = kEngineHolds;  // the planted engines verdict rows (analyzers and export empty)
};

std::string ok(const std::string& result, long long code = 0) {
    return "{\"schema\": \"mg.studio.cli/1\", \"ok\": " + std::string(code == 0 ? "true" : "false") +
           ", \"result\": " + result + "}";
}

std::string underscore(std::string s) {
    for (auto& ch : s)
        if (ch == ':') ch = '_';
    return s;
}

// run_row() of the old test; the counterexample file is an absolute path outside the root (the old "C:/x/...").
std::string runRow(const std::string& metric, const std::string& relation, const fs::path& elsewhere,
                   const std::string& kind = "invariant", long long passed = 1000, long long violations = 0,
                   long long unknown = 0, const std::string& inapplicable = "{}") {
    const std::string ce = violations ? "{\"case_seed\": \"77\", \"notes\": 2, \"original_notes\": 33}" : "null";
    const std::string files =
        violations ? he::list({(elsewhere / (metric + "__" + underscore(relation) + ".mgl")).generic_string()}) : "[]";
    return "{\"metric\": " + he::quote(metric) + ", \"relation\": " + he::quote(relation) + ", \"kind\": " +
           he::quote(kind) + ", \"cases\": 1000, \"applied\": " + std::to_string(1000 - unknown) + ", \"passed\": " +
           std::to_string(passed) + ", \"violations\": " + std::to_string(violations) + ", \"unknown\": " +
           std::to_string(unknown) + ", \"not_checkable\": 0, \"inapplicable\": " + inapplicable +
           ", \"identity\": 3, \"counterexample\": " + ce + ", \"counterexample_files\": " + files + "}";
}

// "ab" * 32 of the old test
std::string ab32() {
    std::string s;
    for (int i = 0; i < 32; ++i) s += "ab";
    return s;
}

std::string censusReply(const Plants& p, const fs::path& elsewhere) {
    std::string runs;
    bool bad = false;
    for (const char* m : kMetrics)
        for (const char* r : kRelations) {
            std::string row;
            if (p.violate == std::make_pair(std::string(m), std::string(r))) {
                row = runRow(m, r, elsewhere, "invariant", 999, 1);
                bad = true;
            } else if (p.unchecked == std::make_pair(std::string(m), std::string(r))) {
                row = runRow(m, r, elsewhere, "invariant", 0, 0, 1000);
            } else {
                row = runRow(m, r, elsewhere, "invariant", 1000, 0, 0,
                             std::string(r) == "transpose" ? "{\"tempo_scale.not_invertible\": 5}" : "{}");
            }
            runs += (runs.empty() ? "" : ", ") + row;
        }
    runs += ", " + runRow("melody.d", "velocity_scale", elsewhere, "undeclared");
    runs += ", " + runRow("rhythm.c", "tempo_scale", elsewhere, "known-change");
    const bool incomplete = !p.unchecked.first.empty() || !p.skipped.empty();
    const std::string outcome = bad ? "violations" : incomplete ? "incomplete" : "pass";
    return ok("{\"outcome\": " + he::quote(outcome) + ", \"cases\": 1000, \"seed\": \"20261203\", \"runs\": [" + runs +
              "], \"skipped\": " + he::list(p.skipped) +
              ", \"manifest\": {\"relation_declarations_sha256\": " + he::quote(ab32()) +
              ", \"metric_registry_size\": 124}}");
}

std::string canaryReply(bool flagged) {
    const int n = flagged ? 1 : 0;
    return ok("{\"outcome\": " + he::quote(n ? "violations" : "pass") + ", \"runs\": [], \"totals\": {\"violation_pairs\": " +
              std::to_string(n) + ", \"pairs\": 1}}");
}

void plantRoot(const fs::path& root, const std::string& engines, bool withExport = true) {
    auto table = [&](const std::string& suite, const std::string& rows) {
        mgh::writeBytes(root / "tests/r6/metamorphic" / suite / "verdicts.json",
                        "{\"schema\": \"x\", \"verdicts\": " + rows + "}");
    };
    table("engines", engines);
    table("analyzers", "[]");
    if (withExport) table("export", "[]");
}

std::string stepsDoc(const he::Run& run, const std::string& body) {
    return "{\"schema\": \"mg.entry.steps/1\", \"run_id\": " + he::quote(run.runId()) +
           ", \"entry\": \"E41\", \"context\": {\"seeds\": [20261203], \"fallback_active\": false, \"dry_run\": true}" +
           (body.empty() ? std::string() : ", " + body) + "}";
}

struct Outcome {
    hb::EvidenceRun env;
    std::optional<JsonValue> pairs;
    std::vector<std::string> problems;  // `mg_evidence result check` (the old RX.validate)
    bool checked = false;
    std::vector<std::vector<std::string>> argv;  // the listing argv of every recorded call
    std::vector<std::string> programs, configs;
    bool outDirs = true;  // every --out of a census call is a folder
};

std::vector<std::string> resultProblems(const he::Args& a, const fs::path& dir, const hb::EvidenceRun& env, bool& checked) {
    const JsonValue* r = he::result(env);
    checked = false;
    if (!r) return {"no result"};
    const fs::path f = dir / "result-check.json";
    mgh::writeBytes(f, he::dump(*r));
    mgh::RunSpec spec;
    spec.program = a.evidence.string();
    spec.args = {"result", "check", "--entry", "E41", "--result", f.string(), "--root", a.src.string(), "--json"};
    spec.timeoutSeconds = 120.0;
    const auto rc = hb::runJson(spec);
    if (rc.code() != 0 || !rc.hasDoc) return {"result check failed: " + rc.brief()};
    checked = true;
    return he::strings(he::at(rc.doc, "result.problems"));
}

// The thin step list (scripts/experiments/e41/analysis.py) against the planted studio; SEED, CASES and TIMEOUT read
// through `entry describe` as the step list reads them.
Outcome runPlanted(const he::Args& a, const fs::path& dir, const Plants& p,
                   const std::string& over = std::string(), const std::string& mode = "dry") {
    he::Run run(a, dir, "E41", "r7-e41");
    run.setOverrides(over);
    const fs::path root = dir / "root";
    plantRoot(root, p.engines);
    const fs::path elsewhere = dir / "elsewhere";
    Outcome o;
    std::string body;
    if (!p.release) {
        body = "\"release\": false";
    } else {
        const std::string cat = p.catalog ? "{\"commands\": [{\"id\": \"validity metamorphic\"}]}" : "{\"commands\": []}";
        const long long help = run.studio({"--help"}, he::Exit::of(0), ok(cat));
        body = "\"release\": true, \"help_call\": " + std::to_string(help) + ", \"root\": " + he::quote(root.generic_string());
        if (p.catalog) {
            const fs::path cex = run.out() / "counterexamples";
            std::error_code ec;
            fs::create_directories(cex, ec);
            // the step list's ctx.entry_constants: `entry describe` with the run's test overrides
            const auto desc = run.describe();
            const std::string seed = he::str(desc.hasDoc ? he::at(desc.doc, "result.constants.SEED.value") : nullptr);
            const std::string cases = he::str(desc.hasDoc ? he::at(desc.doc, "result.constants.CASES.value") : nullptr);
            std::vector<std::string> base = {"validity", "metamorphic", "--seed", seed};
            std::vector<std::string> metric = base;
            for (const auto& x : {std::string("--cases"), cases, std::string("--out"), cex.generic_string(), std::string("--overwrite")})
                metric.push_back(x);
            const long long m = run.studio(metric, he::Exit::of(0), censusReply(p, elsewhere));
            std::vector<std::string> canary = base;
            canary.push_back("--component");
            canary.push_back("canary");
            const long long c = p.crashCanary ? run.studio(canary, he::Exit::of(1), std::string())
                                              : run.studio(canary, he::Exit::of(0), canaryReply(p.canaryFlagged));
            body += ", \"metric_call\": " + std::to_string(m) + ", \"canary_call\": " + std::to_string(c);
            o.outDirs = fs::is_directory(cex, ec);
        }
    }
    run.writeSteps(stepsDoc(run, body));
    o.env = run.analyze(mode);
    o.pairs = he::parse(hb::readText(run.out() / "pairs.json"));
    for (const auto& l : run.indexLines()) {
        const auto v = he::parse(l);
        if (!v) continue;
        auto av = he::strings(v->find("argv"));
        if (av.size() >= 2) av.erase(av.begin(), av.begin() + 2);  // program, "studio"
        o.argv.push_back(av);
        o.programs.push_back(he::str(v->find("program")));
        o.configs.push_back(he::str(v->find("config")));
    }
    o.problems = resultProblems(a, dir, o.env, o.checked);
    return o;
}

std::string optionOf(const std::vector<std::string>& argv, const std::string& name) {
    for (std::size_t i = 0; i + 1 < argv.size(); ++i)
        if (argv[i] == name) return argv[i + 1];
    return std::string();
}

bool sameJson(const JsonValue* v, const std::string& literal) { return v && he::dump(*v) == he::dump(he::J(literal)); }

bool near(const JsonValue* v, double want) { return std::fabs(he::num(v) - want) < 1e-12; }

// The registered entry's evidence weight in docs/lab/round6/experiments-r6.md (freeze.load: confirmatory = contrast).
std::string weightOf(const he::Args& a, const std::string& entry) {
    std::string text;
    for (char ch : hb::readText(a.src / "docs/lab/round6/experiments-r6.md"))
        if (ch != '') text += ch;
    const auto head = text.find("\n## " + entry + "\n");
    if (head == std::string::npos) return std::string();
    const auto end = text.find("\n## ", head + 4);
    const std::string body = text.substr(head, end == std::string::npos ? std::string::npos : end - head);
    const std::string key = "- **Evidence weight**: ";
    const auto k = body.find(key);
    if (k == std::string::npos) return std::string();
    const auto e = body.find_first_of("\r\n", k);
    std::string w = body.substr(k + key.size(), e == std::string::npos ? std::string::npos : e - k - key.size());
    while (!w.empty() && w.back() == ' ') w.pop_back();
    return w;
}

// The row O10 group as he::o10Group, with one local difference: an entry built on the shared M4 reader (E41, E46, E65)
// records a folder without a listing as the technical failure recorded.no_manifest of the call it reads (the read is
// refused, nothing else changes), where the M6/M7 entries refuse the folder with exit 7; both are accepted for that
// planting. Every other planting and the call-log records are checked as the shared helper checks them.
hb::EvidenceRun analyzeCopy(const he::Args& a, const fs::path& out, const std::string& entry) {
    mgh::RunSpec spec;
    spec.program = a.evidence.string();
    spec.args = {"entry", "analyze", "--entry", entry, "--run", out.string(), "--mode", "dry", "--json"};
    spec.workingDir = out.parent_path().string();
    spec.timeoutSeconds = 900.0;
    return hb::runJson(spec);
}

bool readRefused(const hb::EvidenceRun& r, const std::string& reason) {
    if (r.code() == 7) return he::errorCode(r) == "entry.refused." + reason;
    if (r.code() != 0 || !r.hasDoc) return false;
    for (const char* key : {"result.technical_failures", "result.exclusions"}) {
        const JsonValue* v = he::at(r.doc, key);
        for (std::size_t i = 0; v && i < v->items.size(); ++i)
            if (he::contains(he::str(v->items[i].find("reason")), reason)) return true;
    }
    return false;
}

void o10Group(he::Checks& c, const he::Args& a, const he::Run& base, const std::string& entry, long long call,
              const std::string& prefix) {
    base.writeIndex();
    const fs::path parent = base.out().parent_path().parent_path();
    const std::string stem = base.out().parent_path().filename().string() + "-o10-";
    auto at_ = [&](const std::string& name) { return parent / (stem + name) / "out"; };
    const std::pair<he::Plant, const char*> cases[] = {{he::Plant::Unlisted, "unlisted"},
                                                       {he::Plant::HashMismatch, "hash"},
                                                       {he::Plant::Missing, "missing"}};
    const char* const reasons[] = {"recorded.unlisted", "recorded.hash_mismatch", "recorded.missing"};
    for (int i = 0; i < 3; ++i) {
        const auto r = analyzeCopy(a, he::plantCopy(base.out(), at_(cases[i].second), cases[i].first, call), entry);
        c.expect(readRefused(r, reasons[i]), prefix + "-" + cases[i].second,
                 std::string("O10: ") + reasons[i] + " of call " + std::to_string(call) +
                     " -> technical failure, exclusion or exit 7: " + r.brief());
    }
    {
        const auto r = analyzeCopy(a, he::plantCopy(base.out(), at_("no-listing"), he::Plant::NoListing, call), entry);
        const bool refused = (r.code() == 7 && he::contains(he::errorCode(r), "entry.refused.recorded")) ||
                             (r.code() == 0 && readRefused(r, "recorded.no_manifest"));
        c.expect(refused, prefix + "-no-listing",
                 "O10: no listing -> exit 7 entry.refused.recorded.* or the technical failure recorded.no_manifest: " +
                     r.brief());
    }
    {
        const auto r = analyzeCopy(a, he::plantCopy(base.out(), at_("other-run"), he::Plant::OtherRun, call), entry);
        c.expect(r.code() == 7 && he::errorCode(r) == "entry.refused.recorded.other_run", prefix + "-other-run",
                 "O10: a listing of another run -> exit 7 entry.refused.recorded.other_run: " + r.brief());
    }
    // the runner's call-log check (the retained run_experiment.call_log_difference, a subprocess, T4)
    const auto& rows = base.indexLines();
    if (rows.size() < 2) {
        c.expect(false, prefix + "-call-log", "O10: fewer than two recorded calls for the call-log plantings");
        return;
    }
    const std::string third = rows.size() > 2 ? rows[2] : rows[1];
    const fs::path probe = parent / (stem + "call-log.json");
    mgh::writeBytes(probe, "{\"base\": [" + rows[0] + ", " + rows[1] + ", " + third + "], \"extra\": [" + rows[0] + ", " +
                               rows[1] + ", " + third + ", " + rows[0] + "], \"reordered\": [" + rows[1] + ", " + rows[0] +
                               ", " + third + "]}");
    const std::string code =
        "import json,sys,importlib.util as u\n"
        "s=u.spec_from_file_location('rx',sys.argv[1]);m=u.module_from_spec(s);sys.path.insert(0,sys.argv[2]);"
        "s.loader.exec_module(m)\n"
        "d=json.load(open(sys.argv[3],encoding='utf-8'))\n"
        "print(json.dumps({k:(m.call_log_difference(d['base'],d[k]) or {}).get('kind') for k in ('extra','reordered')}))\n";
    mgh::RunSpec spec;
    spec.program = a.python.string();
    spec.args = {"-I", "-c", code, (a.src / "scripts/experiments/run_experiment.py").string(),
                 (a.src / "scripts/experiments").string(), probe.string()};
    spec.timeoutSeconds = 120.0;
    const auto r = hb::runJson(spec);
    c.expect(r.hasDoc && he::str(r.doc.find("extra")) == "extra" && he::str(r.doc.find("reordered")) == "reordered",
             prefix + "-call-log", "O10: planted extra and reordered calls give their call-log records: " + r.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e41, int argc, char** argv) {
    const he::Args a = he::parseArgs(argc, argv);
    if (!a.error.empty()) {
        std::printf("FAIL usage: %s\n", a.error.c_str());
        return 2;
    }
    he::Checks c("r6_e41", a.mutate);
    he::Scratch tmp(a, "r7-e41");
    const fs::path work = tmp.path();

    // E41-001: settings through describe (the registered single source, B1); the weight from the registered entry
    const he::Describe d = he::describe(a, "E41");
    auto k = [&](const std::string& name) { return d.constants.count(name) ? d.constants.at(name).text : std::string(); };
    const std::string weight = weightOf(a, "E41");
    c.expect(d.ok && k("CASES") == "1000" && k("SEED") == "20261203" && !weight.empty() && weight != "contrast", "E41-001",
             "E41 settings: 1,000 generated cases per pair, seed 20261203; a check (no confirmatory method): weight " + weight);

    // US1-1: every declared pair holds, canary flagged
    Outcome base = runPlanted(a, work / "base", Plants{});
    {
        bool cfg = !base.programs.empty();
        for (std::size_t i = 0; i < base.programs.size(); ++i)
            cfg = cfg && base.programs[i] == "midigenesis_ws" && base.configs[i] == "release";
        c.expect(cfg, "E41-002", "every recorded call is midigenesis_ws (release), no request");
        bool census = base.argv.size() == 3;
        for (std::size_t i = 1; census && i < base.argv.size(); ++i)
            census = base.argv[i].size() >= 2 && base.argv[i][0] == "validity" && base.argv[i][1] == "metamorphic" &&
                     optionOf(base.argv[i], "--seed") == "20261203";
        c.expect(census, "E41-003", "every call after the catalog is validity metamorphic --seed 20261203");
        c.expect(base.argv.size() == 3 && optionOf(base.argv[1], "--cases") == "1000" && base.outDirs, "E41-004",
                 "the metric census asks 1000 cases into an existing --out folder");
    }
    const JsonValue* res = he::result(base.env);
    const JsonValue* pr = res ? he::at(*res, "primary") : nullptr;
    const JsonValue* sec = res ? he::at(*res, "secondary") : nullptr;
    c.expect(res && he::str(he::at(*res, "outcome")) == "support" && near(he::at(*pr, "estimate"), 1.0) &&
                 he::integer(he::at(*pr, "declared")) == 12 && he::integer(he::at(*pr, "held")) == 12 &&
                 near(he::at(*pr, "detectable_rate_nominal"), 0.003) && near(he::at(*pr, "detectable_rate_max"), 0.003) &&
                 base.checked && base.problems.empty(),
             "E41-005", "US1-1 every declared pair holds, canary flagged: support, share 1, rate 0.003: " + base.env.brief() +
                            " " + he::list(base.problems));
    c.expect(base.pairs && base.pairs->items.size() == 14 && sec &&
                 sameJson(he::at(*sec, "outside_primary"), "{\"undeclared\": 1, \"known-change\": 1}"),
             "E41-006", "pairs.json lists every pair; undeclared and known-change stay outside the primary");
    c.expect(sec && sameJson(he::at(*sec, "inapplicable"), "{\"tempo_scale.not_invertible\": 20}") &&
                 he::integer(he::at(*sec, "identity_cases.transpose")) == 12 &&
                 he::integer(he::at(*sec, "by_family.harmony.held")) == 6 &&
                 he::integer(he::at(*sec, "by_relation.transpose.held")) == 4,
             "E41-007", "US2 inapplicable reasons, identity cases, per family and relation");
    c.expect(sec && sameJson(he::at(*sec, "components.engines.verdicts"), "{\"holds\": 1}") &&
                 he::str(he::at(*sec, "components.engines.sha256")).size() == 64 &&
                 he::str(he::at(*sec, "declarations_sha256")) == ab32(),
             "E41-008", "component tables and declarations pinned");

    // US1-2: one violation
    Plants pv;
    pv.violate = {"rhythm.c", "time_shift:bars"};
    Outcome o = runPlanted(a, work / "violated", pv);
    res = he::result(o.env);
    c.expect(res && he::str(he::at(*res, "outcome")) == "contrary" &&
                 sameJson(he::at(*res, "secondary.violations"),
                          "[{\"metric\": \"rhythm.c\", \"relation\": \"time_shift:bars\", \"case_seed\": \"77\", \"notes\": 2, "
                          "\"original_notes\": 33, \"files\": [\"rhythm.c__time_shift_bars.mgl\"]}]") &&
                 o.checked && o.problems.empty(),
             "E41-009", "US1-2 one violation named with seed, size and file: contrary: " + o.env.brief());
    // US1-3: canary not flagged
    Plants pn;
    pn.canaryFlagged = false;
    o = runPlanted(a, work / "canary-unflagged", pn);
    res = he::result(o.env);
    c.expect(res && he::str(he::at(*res, "outcome")) == "not_estimable" &&
                 he::contains(he::str(he::at(*res, "reason")), "negative control"),
             "E41-010", "US1-3: " + o.env.brief());
    // US1-4: a skipped metric
    Plants ps;
    ps.skipped = {"melody.x"};
    o = runPlanted(a, work / "skipped-metric", ps);
    res = he::result(o.env);
    c.expect(res && he::str(he::at(*res, "outcome")) == "not_estimable" &&
                 he::contains(he::str(he::at(*res, "reason")), "skipped 1 metric"),
             "E41-011", "US1-4: " + o.env.brief());
    // an unchecked pair
    Plants pu;
    pu.unchecked = {"melody.d", "transpose"};
    o = runPlanted(a, work / "unchecked-relation", pu);
    res = he::result(o.env);
    c.expect(res && he::str(he::at(*res, "outcome")) == "support" && he::integer(he::at(*res, "primary.unchecked")) == 1 &&
                 he::integer(he::at(*res, "primary.held")) == 11 &&
                 he::str(he::at(*res, "secondary.product_outcome")) == "incomplete",
             "E41-012", "an unchecked pair (all unknown) is neither a pass nor a violation and does not void the census");
    // US2: a recorded engine fail
    Plants pf;
    pf.engines = kEngineFails;
    o = runPlanted(a, work / "suite-fails", pf);
    res = he::result(o.env);
    c.expect(res && he::str(he::at(*res, "outcome")) == "contrary" && he::integer(he::at(*res, "primary.component_fails")) == 1 &&
                 he::str(he::at(*res, "secondary.component_fails.0.component")) == "e2",
             "E41-013", "a recorded engine fail is a violation");
    // missing command
    Plants pc;
    pc.catalog = false;
    o = runPlanted(a, work / "no-metamorphic", pc);
    res = he::result(o.env);
    c.expect(res && he::str(he::at(*res, "outcome")) == "not_estimable" && o.checked && o.problems.empty() &&
                 o.argv.size() == 1,
             "E41-014", "missing command: " + o.env.brief());
    // a crashed canary
    Plants pk;
    pk.crashCanary = true;
    o = runPlanted(a, work / "crash-canary", pk);
    res = he::result(o.env);
    c.expect(res && he::str(he::at(*res, "outcome")) == "not_estimable" &&
                 he::size(o.env.hasDoc ? he::at(o.env.doc, "result.exclusions") : nullptr) == 1 && o.checked &&
                 o.problems.empty(),
             "E41-015", "an excluded canary call: " + o.env.brief());

    // E41-016: the step list imports no network or process module (read as text, never imported)
    const auto imports = he::pythonImports(hb::readText(a.src / "scripts/experiments/e41/analysis.py"));
    bool clean = true;
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"}) clean = clean && !imports.count(m);
    c.expect(clean, "E41-016", "no network or process module imported");
    c.expect(d.ok && d.constants.count("DEVIATIONS") && d.constants.at("DEVIATIONS").items.size() == 4, "E41-017",
             "DEVIATIONS lists the four method notes");

    // MG-982 additions: overrides, condition 10, determinism, no release binaries, O10, manifest
    {
        Outcome t = runPlanted(a, work / "bounded-test", Plants{}, "{\"CASES\": 3}");
        const JsonValue* r = he::result(t.env);
        c.expect(r && he::str(he::at(*r, "overrides.CASES")) == "3" && t.argv.size() == 3 &&
                     optionOf(t.argv[1], "--cases") == "3",
                 "E41-A01", "test-mode override CASES used and written into the result: " + t.env.brief());
        Outcome reg = runPlanted(a, work / "bounded-registered", Plants{}, "{\"CASES\": 3}", "registered");
        c.expect(reg.env.code() == 7 && he::errorCode(reg.env) == "entry.refused.overrides_registered", "E41-A02",
                 "registered mode refuses test overrides: " + reg.env.brief());
    }
    {
        // condition 10: a catalog command without its required `id` (src/cli/studio_catalog.cpp); `runs` and
        // `counterexample` are optional (old defaults [] and {})
        he::Run run(a, work / "missing-key", "E41", "r7-e41");
        const long long help = run.studio({"--help"}, he::Exit::of(0), ok("{\"commands\": [{\"name\": \"validity metamorphic\"}]}"));
        run.writeSteps(stepsDoc(run, "\"release\": true, \"help_call\": " + std::to_string(help) + ", \"root\": " +
                                         he::quote((work / "missing-key" / "root").generic_string())));
        const auto r = run.analyze();
        c.expect(r.code() == 5 && he::errorCode(r) == "entry.validation.missing_key" && he::contains(he::errorMessage(r), "id") &&
                     he::contains(he::errorMessage(r), "call-0001.json"),
                 "E41-A03", "condition 10: a missing required key exits 5 naming key and file: " + r.brief());
    }
    {
        const std::string first = hb::readText(work / "base" / "out" / "pairs.json");
        const auto again = he::Run(a, work / "unused", "E41").evidence(
            {"entry", "analyze", "--entry", "E41", "--run", (work / "base" / "out").string(), "--mode", "dry"});
        const std::string second = hb::readText(work / "base" / "out" / "pairs.json");
        c.expect(again.code() == 0 && base.env.hasDoc && again.hasDoc &&
                     he::dump(*he::at(again.doc, "result")) == he::dump(*he::at(base.env.doc, "result")) && !first.empty() &&
                     first == second,
                 "E41-A04", "the same recorded folder analysed twice gives identical results and run files");
    }
    {
        Plants pr0;
        pr0.release = false;
        Outcome t = runPlanted(a, work / "no-release", pr0);
        const JsonValue* r = he::result(t.env);
        c.expect(r && he::str(he::at(*r, "outcome")) == "not_estimable" &&
                     he::str(he::at(*r, "reason")) == "no binaries for configuration release" && t.argv.empty(),
                 "E41-A05", "no release binaries: not_estimable before any studio call: " + t.env.brief());
    }
    {
        // the row O10 refusals on the base folder, on the canary call (3): a refused canary read only voids the census
        he::Run keep(a, work / "o10-base", "E41", "r7-e41");
        const fs::path root = work / "o10-base" / "root";
        plantRoot(root, kEngineHolds);
        const long long help = keep.studio({"--help"}, he::Exit::of(0), ok("{\"commands\": [{\"id\": \"validity metamorphic\"}]}"));
        const fs::path cex = keep.out() / "counterexamples";
        std::error_code ec;
        fs::create_directories(cex, ec);
        const long long m = keep.studio({"validity", "metamorphic", "--seed", "20261203", "--cases", "1000", "--out",
                                         cex.generic_string(), "--overwrite"},
                                        he::Exit::of(0), censusReply(Plants{}, work / "o10-base" / "elsewhere"));
        const long long cn =
            keep.studio({"validity", "metamorphic", "--seed", "20261203", "--component", "canary"}, he::Exit::of(0), canaryReply(true));
        keep.writeSteps(stepsDoc(keep, "\"release\": true, \"help_call\": " + std::to_string(help) + ", \"root\": " +
                                           he::quote(root.generic_string()) + ", \"metric_call\": " + std::to_string(m) +
                                           ", \"canary_call\": " + std::to_string(cn)));
        o10Group(c, a, keep, "E41", cn, "E41-O10");
    }
    he::manifestCheck(c, a, "e41", "E41-A06");

    // E41-018..023: the real entry through the repository's runner on a planted root (dry run, never of record)
    if (!a.hasDevBin()) {
        std::printf("%s\n", kSkip);
        return c.done();
    }
    c.expect(d.overridable.count("CASES") && k("CASES") == "1000", "E41-018",
             "bounded dry run: CASES (1000) is overridable, so the planted root bounds it with a test-overrides file");
    std::map<std::string, std::string> files;
    if (d.constants.count("SUITES"))
        for (const auto& [suite, rel] : d.constants.at("SUITES").members) files[rel.text] = hb::readText(a.src / rel.text);
    files["scripts/experiments/e41/test-overrides.json"] = "{\"CASES\": 3}";
    he::EntryRoot er(a, work / "entry-root", "E41", files);
    std::optional<JsonValue> dry;
    const auto r = er.run(dry);
    const std::string outcome = dry ? he::str(dry->find("outcome")) : std::string();
    const bool good = outcome == "support" || outcome == "contrary";
    c.expect(good, "E41-019", "dry run: the real E41 entry completes: " + outcome + " " +
                                  (dry ? he::str(dry->find("reason")) : std::string()) + " " + er.freezeMessage() + " " +
                                  hb::tail(r.out, 400) + " " + hb::tail(r.err, 600));
    if (!good) return c.done();
    const JsonValue* dpr = he::at(*dry, "primary");
    const JsonValue* dsec = he::at(*dry, "secondary");
    c.expect(he::integer(he::at(*dpr, "declared")) > 500 && he::isTrue(he::at(*dsec, "canary.flagged")) &&
                 he::size(he::at(*dsec, "by_relation")) >= 8,
             "E41-020", "dry run: declared pairs, canary flagged, relations: " + he::str(he::at(*dpr, "declared")));
    bool pinned = he::size(he::at(*dsec, "components")) > 0;
    if (const JsonValue* comps = he::at(*dsec, "components"))
        for (const auto& [name, v] : comps->members) pinned = pinned && !he::str(v.find("sha256")).empty();
    c.expect(pinned && he::str(he::at(*dsec, "declarations_sha256")).size() == 64, "E41-021",
             "dry run: component tables and declarations pinned");
    std::error_code ec;
    c.expect(fs::is_regular_file(er.out() / "pairs.json", ec), "E41-022", "dry run: pairs.json written");
    const auto man = he::parse(hb::readText(er.out() / "manifest.json"));
    c.expect(man && he::str(man->find("mode")) == "dry", "E41-023",
             "never of record: mode " + (man ? he::str(man->find("mode")) : std::string()));
    return c.done();
}
