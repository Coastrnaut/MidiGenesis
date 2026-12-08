// research.r6_e05 (MG-771, R6-021; converted by MG-980 from tests/r6/e05/test_e05.py): the E05 validator error-rate
// study. Subject: `mg_evidence entry describe|step|analyze --entry E05` (subprocess, T4), fed recorded run folders laid
// out as the runner writes them (MG-909, row O10): the old fake studio's answers are planted replies (P) written call
// by call in the order of the thin step list scripts/experiments/e05/analysis.py, with real-shaped bodies from the
// pinned M6 captures (tests/evidence/entries/m6/real); the old bounded real-studio run is the pinned capture
// tests/r6/e05/fixtures/recorded/real-2 (36 items, two per class, on S seeds: SEED_SHIFT 10000000 in test mode). The
// old runner dry run stays a subprocess of the repository's runner on a planted root. Expected values are the old
// test's hand-written constants (T1). Assertion map: specs/980-.../evidence/test_e05.assertion-map.md.
#include "he_entry.h"

#include "files.h"
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using he::JsonValue;

// Old site with no new assertion: the old fake studio's check() stub (no assertion of its own, fake studio removed;
// MG-980 T037).
[[maybe_unused]] const char* const kRetired[] = {"E05-sim-046"};
const char* const kReal = "tests/evidence/entries/m6/real";
const char* const kCapture = "tests/r6/e05/fixtures/recorded/real-2";
const char* const kShift = "{\"PER_CLASS\": 2, \"SEED_SHIFT\": 10000000}";

struct Plants {
    std::vector<std::string> catalog = {"plan lint", "plan apply"};
    std::set<std::string> passes, internal, crash, invisible;
};

struct Bodies {
    std::string lintOk, lintInvalid, applyRefused, applyAccepted;
};

std::string helpEnv(const std::vector<std::string>& catalog) {
    std::string c;
    for (const auto& id : catalog) c += (c.empty() ? "" : ", ") + std::string("{\"id\": ") + he::quote(id) + "}";
    return "{\"ok\": true, \"result\": {\"commands\": [" + c + "]}}";
}

std::string stem(const std::string& path) {
    const auto slash = path.find_last_of("/\\");
    std::string s = slash == std::string::npos ? path : path.substr(slash + 1);
    const auto dot = s.rfind('.');
    return dot == std::string::npos ? s : s.substr(0, dot);
}

std::string stepsDoc(const he::Run& run, const fs::path& root, long long catalogCall, const std::string& items) {
    return "{\"schema\": \"mg.entry.steps/1\", \"run_id\": " + he::quote(run.runId()) +
           ", \"entry\": \"E05\", \"catalog_call\": " + std::to_string(catalogCall) +
           ", \"root\": " + he::quote(run.relFromOut(root)) +
           ", \"context\": {\"seeds\": [20261203], \"fallback_active\": false, \"dry_run\": true}, \"items\": [" + items +
           "]}";
}

struct Outcome {
    hb::EvidenceRun env;
    std::optional<JsonValue> perClass;
    long long calls = 0;
};

// The thin step list (scripts/experiments/e05/analysis.py) against the planted studio.
Outcome runPlanted(const he::Args& a, const fs::path& dir, const Plants& p, const Bodies& b, const std::string& over,
                   const std::set<std::string>& validClasses) {
    he::Run run(a, dir, "E05", "r7-e05");
    run.setOverrides(over);
    const long long cat = run.studio({"--help"}, he::Exit::of(0), helpEnv(p.catalog));
    run.writeSteps(stepsDoc(run, a.src, cat, ""));
    const bool hasLint = std::find(p.catalog.begin(), p.catalog.end(), "plan lint") != p.catalog.end();
    const bool hasApply = std::find(p.catalog.begin(), p.catalog.end(), "plan apply") != p.catalog.end();
    std::string rows;
    if (hasLint && hasApply) {
        const auto st = run.step("items");
        const JsonValue* items = st.hasDoc ? he::at(st.doc, "result.result.items") : nullptr;
        for (std::size_t i = 0; items && i < items->items.size(); ++i) {
            const JsonValue& it = items->items[i];
            const std::string id = he::str(it.find("id")), file = (run.out() / he::str(it.find("file"))).string();
            const std::string cls = he::str(it.find("class")), label = he::str(it.find("label"));
            const std::string item = stem(file);
            long long code = 0;
            std::string bytes;
            if (p.crash.count(item)) {
                code = 3221225477LL;
            } else if (p.internal.count(item)) {
                code = 1;
                bytes = "{\"ok\": false, \"error\": {\"code\": \"studio.internal\"}}";
            } else if ((validClasses.count(cls) != 0) != (p.passes.count(item) != 0)) {
                code = 0;
                bytes = b.lintOk;
            } else {
                code = 5;
                bytes = b.lintInvalid;
            }
            const long long lint = run.studio({"plan", "lint", "--mgl", file}, he::Exit::of(code), bytes);
            std::string apply = "null";
            if (label == "invalid" && code >= 0 && code <= 10) {
                const std::string song = (a.src / "tests/fixtures/r6/main/songs" / (he::str(it.find("song")) + ".mgl")).string();
                const bool inv = p.invisible.count(item) != 0;
                apply = std::to_string(run.studio({"plan", "apply", "--mgl", file, "--input", song, "--replace", "--dry-run"},
                                                  he::Exit::of(inv ? 0 : 5), inv ? b.applyAccepted : b.applyRefused));
            }
            rows += (rows.empty() ? "" : ", ") + std::string("{\"id\": ") + he::quote(id) +
                    ", \"lint_call\": " + std::to_string(lint) + ", \"apply_call\": " + apply + "}";
        }
    }
    run.writeSteps(stepsDoc(run, a.src, cat, rows));
    Outcome o;
    o.env = run.analyze();
    o.calls = run.calls();
    o.perClass = he::parse(hb::readText(run.out() / "per-class.json"));
    return o;
}

const JsonValue* classRow(const std::optional<JsonValue>& pc, const std::string& cls) {
    const JsonValue* cs = pc ? he::at(*pc, "classes") : nullptr;
    for (std::size_t i = 0; cs && i < cs->items.size(); ++i)
        if (he::str(cs->items[i].find("class")) == cls) return &cs->items[i];
    return nullptr;
}

// The pinned real capture fed in the step list's order: items regenerated by `entry step items` (same overrides as
// the capture), each recorded reply from the capture's calls.json in call order.
Outcome runCapture(const he::Args& a, const fs::path& dir, std::string& problem) {
    Outcome o;
    const auto calls = he::parse(hb::readText(a.src / kCapture / "calls.json"));
    if (!calls || calls->kind != JsonValue::Kind::Array) {
        problem = "calls.json of the capture unreadable";
        return o;
    }
    he::Run run(a, dir, "E05", "r7-e05");
    run.setOverrides(kShift);
    std::string rows;
    long long cat = 0;
    std::map<std::string, std::pair<long long, std::string>> byItem;  // id -> lint call, apply call
    std::vector<std::string> order;
    bool itemsDone = false;
    for (const auto& c : calls->items) {
        std::vector<std::string> argv;
        for (const auto& x : he::strings(c.find("argv"))) {
            std::string s = x;
            const auto r = s.find("<run>");
            if (r != std::string::npos) s.replace(r, 5, run.out().generic_string());
            const auto q = s.find("<src>");
            if (q != std::string::npos) s.replace(q, 5, a.src.generic_string());
            argv.push_back(s);
        }
        if (!argv.empty() && argv[0] == "--help") {
            const std::string body = hb::readText(a.src / kCapture / he::str(c.find("file")));
            cat = run.studio(argv, he::Exit::of(he::integer(c.find("exit"))), body);
            run.writeSteps(stepsDoc(run, a.src, cat, ""));
            continue;
        }
        if (!itemsDone) {
            run.step("items");
            itemsDone = true;
        }
        const std::string body = hb::readText(a.src / kCapture / he::str(c.find("file")));
        const long long n = run.studio(argv, he::Exit::of(he::integer(c.find("exit"))), body);
        const std::string id = he::str(c.find("item"));
        if (argv.size() > 1 && argv[1] == "lint") {
            byItem[id] = {n, "null"};
            order.push_back(id);
        } else {
            byItem[id].second = std::to_string(n);
        }
    }
    for (const auto& id : order)
        rows += (rows.empty() ? "" : ", ") + std::string("{\"id\": ") + he::quote(id) +
                ", \"lint_call\": " + std::to_string(byItem[id].first) + ", \"apply_call\": " + byItem[id].second + "}";
    run.writeSteps(stepsDoc(run, a.src, cat, rows));
    o.env = run.analyze();
    o.calls = run.calls();
    return o;
}

// --capture: one bounded real-studio run (two items per class, S seeds) with the slot's midigenesis_ws, written to the
// capture folder with the run folder and the source root replaced by <run> and <src>. Development use only (the
// fixture regeneration); never part of the CTest.
int capture(const he::Args& a, const fs::path& dest) {
    const fs::path exe = a.devBin / "midigenesis_ws.exe";
    he::Scratch tmp(a, "r7-e05-capture");
    he::Run run(a, tmp.path() / "cap", "E05", "r7-e05");
    run.setOverrides(kShift);
    run.writeSteps(stepsDoc(run, a.src, 1, ""));
    const auto st = run.step("items");
    const JsonValue* items = st.hasDoc ? he::at(st.doc, "result.result.items") : nullptr;
    if (!items) {
        std::printf("capture: entry step items failed: %s\n", st.brief().c_str());
        return 1;
    }
    std::error_code ec;
    fs::remove_all(dest, ec);
    fs::create_directories(dest, ec);
    const std::string runText = run.out().generic_string(), srcText = a.src.generic_string();
    auto clean = [&](std::string s) {
        for (const auto& [from, to] : {std::pair<std::string, std::string>{runText, "<run>"}, {srcText, "<src>"}}) {
            for (std::size_t pos; (pos = s.find(from)) != std::string::npos;) s.replace(pos, from.size(), to);
            std::string bs = from;
            for (auto& ch : bs)
                if (ch == '/') ch = '\\';
            for (std::size_t pos; (pos = s.find(bs)) != std::string::npos;) s.replace(pos, bs.size(), to);
            std::string esc;
            for (char ch : bs) esc += ch == '\\' ? std::string("\\\\") : std::string(1, ch);
            for (std::size_t pos; (pos = s.find(esc)) != std::string::npos;) s.replace(pos, esc.size(), to);
        }
        return s;
    };
    std::string list = "[\n";
    int n = 0;
    auto one = [&](const std::vector<std::string>& argv, const std::string& item) {
        mgh::RunSpec spec;
        spec.program = exe.string();
        spec.args = {"studio"};
        spec.args.insert(spec.args.end(), argv.begin(), argv.end());
        spec.args.push_back("--json");
        spec.timeoutSeconds = 300.0;
        spec.env = {{"QT_QPA_PLATFORM", "offscreen"}};
        const auto r = mgh::run(spec);
        ++n;
        const std::string file = "call-" + he::fmt2(n / 100) + he::fmt2(n % 100) + ".json";
        std::string body = clean(r.out);
        if (argv.size() == 1 && argv[0] == "--help") {  // the catalog reduced to its command ids (as the M4-M6 captures)
            std::vector<std::string> ids;
            const auto h = he::parse(body);
            const JsonValue* cmds = h ? he::at(*h, "result.commands") : nullptr;
            for (std::size_t i = 0; cmds && i < cmds->items.size(); ++i) ids.push_back(he::str(cmds->items[i].find("id")));
            std::string cs;
            for (const auto& id : ids) cs += (cs.empty() ? "" : ", ") + std::string("{\"id\": ") + he::quote(id) + "}";
            body = "{\"ok\": true, \"result\": {\"commands\": [" + cs + "]}}\n";
        }
        mgh::writeBytes(dest / file, body);
        std::vector<std::string> cargv;
        for (const auto& x : argv) cargv.push_back(clean(x));
        list += std::string(n > 1 ? ",\n" : "") + " {\"argv\": " + he::list(cargv) + ", \"exit\": " +
                std::to_string(r.exitCode) + ", \"file\": " + he::quote(file) + ", \"item\": " + he::quote(item) + "}";
        return r.exitCode;
    };
    one({"--help"}, "");
    for (const auto& it : items->items) {
        const std::string file = (run.out() / he::str(it.find("file"))).generic_string();
        const int code = one({"plan", "lint", "--mgl", file}, he::str(it.find("id")));
        if (he::str(it.find("label")) == "invalid" && code >= 0 && code <= 10)
            one({"plan", "apply", "--mgl", file, "--input",
                 (a.src / "tests/fixtures/r6/main/songs" / (he::str(it.find("song")) + ".mgl")).generic_string(),
                 "--replace", "--dry-run"},
                he::str(it.find("id")));
    }
    mgh::writeBytes(dest / "calls.json", list + "\n]\n");
    std::printf("capture: %d calls written to %s\n", n, dest.generic_string().c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e05, int argc, char** argv) {
    const he::Args a = he::parseArgs(argc, argv);
    if (!a.error.empty()) {
        std::printf("FAIL usage: %s\n", a.error.c_str());
        return 2;
    }
    if (auto dest = hb::option(argc, argv, "--capture")) return capture(a, fs::path(*dest));
    he::Checks c("r6_e05", a.mutate);
    he::Scratch tmp(a, "r7-e05");
    const fs::path work = tmp.path();

    // E05-001: sizes, read through describe (the registered single source, B1)
    const he::Describe d = he::describe(a, "E05");
    std::set<std::string> valid;
    int nInvalid = 0, nValid = 0;
    if (d.ok && d.constants.count("CLASSES"))
        for (const auto& cl : d.constants.at("CLASSES").items) {
            const std::string label = cl.items.size() > 1 ? cl.items[1].text : std::string();
            if (label == "invalid") ++nInvalid;
            if (label == "valid") {
                ++nValid;
                valid.insert(cl.items[0].text);
            }
        }
    c.expect(d.ok && nInvalid == 12 && nValid == 6 && d.constants.count("PER_CLASS") && d.constants.at("PER_CLASS").text == "50" &&
                 d.constants.count("P0") && d.constants.at("P0").text == "0.05",
             "E05-001", "E05 sizes: 12 invalid and 6 valid classes, 50 items each, p0 0.05");

    // E05-002..005: the item generator (`entry step items`), twice
    std::vector<std::string> shaA, shaB;
    std::size_t total = 0, invalid = 0;
    bool allDiffer = true;
    std::set<std::string> tempoEdge;
    for (int k = 0; k < 2; ++k) {
        he::Run run(a, work / (k ? "items-b" : "items-a"), "E05", "r7-e05");
        run.writeSteps(stepsDoc(run, a.src, 1, ""));
        const auto st = run.step("items");
        const JsonValue* items = st.hasDoc ? he::at(st.doc, "result.result.items") : nullptr;
        for (std::size_t i = 0; items && i < items->items.size(); ++i) {
            const JsonValue& it = items->items[i];
            (k ? shaB : shaA).push_back(he::str(it.find("sha256")));
            if (k) continue;
            ++total;
            invalid += he::str(it.find("label")) == "invalid";
            const std::string song =
                hb::readText(a.src / "tests/fixtures/r6/main/songs" / (he::str(it.find("song")) + ".mgl"));
            allDiffer = allDiffer && hb::readText(run.out() / he::str(it.find("file"))) != song;
            if (he::str(it.find("class")) == "tempo_edge") tempoEdge.insert(he::str(it.find("sha256")));
        }
    }
    c.expect(!shaA.empty() && shaA == shaB, "E05-002", "SC-001 items identical on rerun");
    c.expect(total == 900 && invalid == 600, "E05-003", "900 items, 600 invalid");
    c.expect(total > 0 && allDiffer, "E05-004", "every item differs from its song");
    c.expect(tempoEdge.size() > 1, "E05-005", "items of a class vary");

    Bodies b;
    b.lintOk = hb::readText(a.src / kReal / "plan_lint_ok.json");
    b.lintInvalid = hb::readText(a.src / kReal / "plan_lint_invalid.json");
    b.applyRefused = hb::readText(a.src / kReal / "plan_apply_refused.json");
    b.applyAccepted = hb::readText(a.src / kReal / "plan_apply_accepted.json");

    // E05-006..009: all rejected
    Outcome base = runPlanted(a, work / "base", Plants{}, b, "", valid);
    const JsonValue* res = he::result(base.env);
    const double p = he::num(res ? he::at(*res, "primary.p_raw") : nullptr);
    c.expect(res && he::str(he::at(*res, "outcome")) == "support" && he::str(he::at(*res, "primary.estimate")) == "0.0" &&
                 he::integer(he::at(*res, "primary.n")) == 600 && std::fabs(p - std::pow(0.95, 600)) < 1e-12 &&
                 he::size(he::at(*res, "primary.interval")) == 2,
             "E05-006", "US1-1 all rejected -> support, p = 0.95^600: " + base.env.brief());
    const double mde = he::num(res ? he::at(*res, "primary.mde") : nullptr);
    c.expect(mde > 0.015 && mde < 0.03, "E05-007", "MDE at n = 600 about 0.02: " + std::to_string(mde));
    c.expect(res && he::integer(he::at(*res, "secondary.false_reject.k")) == 0 &&
                 he::str(he::at(*res, "secondary.patch_path_visibility.rate")) == "1.0",
             "E05-008", "no false rejects; every invalid item visible on the patch path");
    long long pcItems = 0;
    const JsonValue* pcs = base.perClass ? he::at(*base.perClass, "classes") : nullptr;
    for (std::size_t i = 0; pcs && i < pcs->items.size(); ++i) pcItems += he::integer(pcs->items[i].find("items"));
    c.expect(he::size(pcs) == 18 && pcItems == 900, "E05-009", "per-class.json: 18 classes");

    // E05-010: 40 planted false passes
    Plants p40;
    for (int i = 0; i < 40; ++i) p40.passes.insert("bad_note-" + he::fmt2(i));
    Outcome o = runPlanted(a, work / "passes-all", p40, b, "", valid);
    res = he::result(o.env);
    c.expect(res && he::str(he::at(*res, "outcome")) == "contrary" && he::integer(he::at(*res, "primary.k")) == 40 &&
                 he::contains(he::str(he::at(*res, "reason")), "Wilson upper"),
             "E05-010", "US1-2 planted false passes -> contrary: " + o.env.brief());
    // E05-011: two false passes
    Plants p2;
    p2.passes = {"bad_note-00", "bad_key-03"};
    o = runPlanted(a, work / "passes-two", p2, b, "", valid);
    res = he::result(o.env);
    c.expect(res && he::str(he::at(*res, "outcome")) == "support" &&
                 he::strings(he::at(*res, "primary.false_passes")) == std::vector<std::string>{"bad_note-00", "bad_key-03"},
             "E05-011", "two false passes listed; still support");
    // E05-012: no plan lint in the catalog
    Plants pc;
    pc.catalog = {"plan apply"};
    o = runPlanted(a, work / "catalog-no-lint", pc, b, "", valid);
    res = he::result(o.env);
    c.expect(res && he::str(he::at(*res, "outcome")) == "not_estimable" && o.calls == 1, "E05-012",
             "US1-3 no plan lint -> not_estimable (one studio call): " + o.env.brief());
    // E05-013..017: mixed faults
    Plants pm;
    pm.passes = {"title-07"};
    pm.invisible = {"bad_key-01"};
    pm.internal = {"bad_meter-00"};
    pm.crash = {"tempo_range-02"};
    o = runPlanted(a, work / "mixed-faults", pm, b, "", valid);
    res = he::result(o.env);
    const JsonValue* title = classRow(o.perClass, "title");
    c.expect(res && he::integer(he::at(*res, "secondary.false_reject.k")) == 1 && title &&
                 he::integer(title->find("k")) == 1,
             "E05-013", "US2-1 planted false reject counted in its class");
    c.expect(res && he::strings(he::at(*res, "secondary.patch_path_invisible")) == std::vector<std::string>{"bad_key-01"},
             "E05-014", "US2-2 invisible patch listed");
    const JsonValue* ir = res ? he::at(*res, "secondary.internal_rejects") : nullptr;
    c.expect(he::size(ir) == 1 && he::str(he::at(*ir, "0.id")) == "bad_meter-00" && he::integer(he::at(*res, "primary.k")) == 0,
             "E05-015", "US2-3 internal error is a reject, listed");
    const JsonValue* tr = classRow(o.perClass, "tempo_range");
    c.expect(res && he::integer(he::at(*res, "primary.n")) == 599 && tr && he::integer(tr->find("excluded")) == 1,
             "E05-016", "crash excluded from the primary and listed");
    const JsonValue* rr = o.env.hasDoc ? he::at(o.env.doc, "result.result") : nullptr;  // no dereference of a missing result
    c.expect(rr && !he::contains(he::lower(he::dump(*rr)), "holm"), "E05-017",
             "raw p only (no adjusted value): " + o.env.brief());

    // E05-018: the step list imports no network or process module (read as text, never imported)
    const auto imports = he::pythonImports(hb::readText(a.src / "scripts/experiments/e05/analysis.py"));
    bool clean = true;
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"}) clean = clean && !imports.count(m);
    c.expect(clean, "E05-018", "no network or process module imported");

    // E05-019/020: the old bounded real run (two items per class) as the pinned real capture
    std::string problem;
    o = runCapture(a, work / "real-2", problem);
    res = he::result(o.env);
    const JsonValue* ex = o.env.hasDoc ? he::at(o.env.doc, "result.exclusions") : nullptr;
    const auto itemsJson = he::parse(hb::readText(work / "real-2" / "out" / "items.json"));
    const long long lints = itemsJson ? static_cast<long long>(itemsJson->items.size()) : 0;
    c.expect(problem.empty() && lints == 36 && he::size(ex) == 0, "E05-019",
             "bounded real run: 36 items, none excluded: " + problem + " " + o.env.brief());
    const std::string outcome = res ? he::str(he::at(*res, "outcome")) : std::string();
    c.expect((outcome == "support" || outcome == "contrary" || outcome == "null") && he::integer(he::at(*res, "primary.n")) == 24,
             "E05-020", "bounded real run: the primary is computed over 24 invalid items: " + outcome);

    // MG-980 additions: overrides (FR-010, FR-013), condition 10, determinism, O10
    {
        Outcome t = runPlanted(a, work / "seed-shift-test", Plants{}, b, kShift, valid);
        const JsonValue* r = he::result(t.env);
        c.expect(r && he::str(he::at(*r, "overrides.SEED_SHIFT")) == "10000000" &&
                     he::str(he::at(t.env.doc, "result.overrides.PER_CLASS")) == "2",
                 "E05-A01", "test-mode overrides used and written into the result: " + t.env.brief());
        he::Run reg(a, work / "seed-shift-registered", "E05", "r7-e05");
        reg.setOverrides(kShift);
        reg.writeSteps(stepsDoc(reg, a.src, 1, ""));
        const auto r7 = reg.analyze("registered");
        c.expect(r7.code() == 7 && he::errorCode(r7) == "entry.refused.overrides_registered", "E05-A02",
                 "registered mode refuses test overrides: " + r7.brief());
    }
    {
        // a class that applies to no song: every song is the trap development fixture
        const fs::path root = work / "trap-root";
        for (int i = 1; i <= 24; ++i)
            mgh::writeBytes(root / "tests/fixtures/r6/main/songs" / ("main-" + he::fmt2(i) + ".mgl"),
                            hb::readText(a.src / "tests/fixtures/mgl/genres/trap.mgl"));
        he::Run run(a, work / "class-not-applicable", "E05", "r7-e05");
        run.writeSteps(stepsDoc(run, root, 1, ""));
        const auto st = run.step("items");
        c.expect(st.code() == 5 && he::errorCode(st) == "entry.validation.class_not_applicable" &&
                     he::contains(he::errorMessage(st), "applies to no song"),
                 "E05-A03", "a class that applies to no song: exit 5 class_not_applicable naming it: " + st.brief());
    }
    {
        he::Run run(a, work / "missing-key", "E05", "r7-e05");
        const long long cat = run.studio({"--help"}, he::Exit::of(0), "{\"ok\": true, \"result\": {}}");
        run.writeSteps(stepsDoc(run, a.src, cat, ""));
        const auto r = run.analyze();
        c.expect(r.code() == 5 && he::errorCode(r) == "entry.validation.missing_key" &&
                     he::contains(he::errorMessage(r), "commands") && he::contains(he::errorMessage(r), "call-0001.json"),
                 "E05-A04", "condition 10: a missing required key exits 5 naming key and file: " + r.brief());
    }
    {
        // determinism: the base folder analysed again gives byte-identical results and run files
        const std::string first = hb::readText(work / "base" / "out" / "items.json") +
                                  hb::readText(work / "base" / "out" / "per-class.json");
        const auto again = he::Run(a, work / "unused", "E05").evidence(
            {"entry", "analyze", "--entry", "E05", "--run", (work / "base" / "out").string(), "--mode", "dry"});
        const std::string second = hb::readText(work / "base" / "out" / "items.json") +
                                   hb::readText(work / "base" / "out" / "per-class.json");
        const JsonValue* ra = again.hasDoc ? he::at(again.doc, "result") : nullptr;
        const JsonValue* rb = base.env.hasDoc ? he::at(base.env.doc, "result") : nullptr;
        c.expect(again.code() == 0 && ra && rb && he::dump(*ra) == he::dump(*rb) && first == second,
                 "E05-A05", "the same recorded folder analysed twice gives identical results and run files");
    }
    {
        // the row O10 refusals on a planted all-rejected folder, on the first valid item's lint call (no apply call
        // follows a valid item, so the refused read is the only change)
        long long target = 0;
        he::Run keep(a, work / "o10-base", "E05", "r7-e05");
        const long long cat = keep.studio({"--help"}, he::Exit::of(0), helpEnv({"plan lint", "plan apply"}));
        keep.writeSteps(stepsDoc(keep, a.src, cat, ""));
        const auto st = keep.step("items");
        const JsonValue* items = st.hasDoc ? he::at(st.doc, "result.result.items") : nullptr;
        std::string rows;
        for (std::size_t i = 0; items && i < items->items.size(); ++i) {
            const JsonValue& it = items->items[i];
            const std::string file = (keep.out() / he::str(it.find("file"))).string();
            const bool isValid = valid.count(he::str(it.find("class"))) != 0;
            const long long lint =
                keep.studio({"plan", "lint", "--mgl", file}, he::Exit::of(isValid ? 0 : 5), isValid ? b.lintOk : b.lintInvalid);
            if (isValid && !target) target = lint;
            std::string apply = "null";
            if (!isValid)
                apply = std::to_string(keep.studio(
                    {"plan", "apply", "--mgl", file, "--input",
                     (a.src / "tests/fixtures/r6/main/songs" / (he::str(it.find("song")) + ".mgl")).string(), "--replace",
                     "--dry-run"},
                    he::Exit::of(5), b.applyRefused));
            rows += (rows.empty() ? "" : ", ") + std::string("{\"id\": ") + he::quote(he::str(it.find("id"))) +
                    ", \"lint_call\": " + std::to_string(lint) + ", \"apply_call\": " + apply + "}";
        }
        keep.writeSteps(stepsDoc(keep, a.src, cat, rows));
        he::o10Group(c, a, keep, "E05", "dry", target, "E05-O10");
    }

    he::manifestCheck(c, a, "e05", "E05-A06");

    // E05-021/022: the real entry through the repository's runner on a planted root (dry run, never of record)
    if (!a.hasDevBin()) {
        std::printf("skip: the real-binary runs need midigenesis_ws, which this build (Qt-free core) does not have\n");
        return c.done();
    }
    he::EntryRoot er(a, work / "entry-root", "E05");
    std::optional<JsonValue> dry;
    const auto r = er.run(dry);
    const std::string reason = dry ? he::str(dry->find("reason")) : std::string();
    c.expect(er.frozen() && dry && he::str(dry->find("outcome")) == "not_run" && he::contains(reason, "method_not_validated"),
             "E05-021", "planted dry run -> not_run: method_not_validated: " + reason + " " + er.freezeMessage() +
                            r.out.substr(r.out.size() > 300 ? r.out.size() - 300 : 0));
    std::vector<std::string> named;
    {
        const auto colon = reason.find(':');
        std::string rest = colon == std::string::npos ? std::string() : reason.substr(colon + 1);
        std::string cur;
        for (char ch : rest + ",") {
            if (ch == ',') {
                const auto f = cur.find_first_not_of(' '), l = cur.find_last_not_of(' ');
                if (f != std::string::npos) named.push_back(cur.substr(f, l - f + 1));
                cur.clear();
            } else {
                cur += ch;
            }
        }
    }
    const fs::path vm = a.src / "scripts/experiments/validated_methods.json";
    const auto listed = he::parse(hb::readText(vm));
    std::vector<std::string> unvalidated;
    for (const auto& m : named)
        if (!listed || he::str(he::at(*listed, "methods." + m + ".status")) != "validated") unvalidated.push_back(m);
    c.expect(!named.empty() && (!listed || unvalidated.empty()), "E05-022",
             "every entry method is validated in validated_methods.json (or MG-721 not merged): " + he::list(unvalidated));
    return c.done();
}
