// research.r6_e26 (MG-825, R6-087; converted by MG-981 from tests/r6/e26/test_e26.py): the E26 three-arm comparison,
// census and positive control, on planted inputs only. Subject: `mg_evidence entry analyze --entry E26 --mode dry`
// (subprocess, T4) on run folders whose steps.json names the arm and control bundles with their sha256 and keeps
// context.dry_run false, so the analysis judges the planted arms (the test-mode surface of research R11; registered
// mode is never used). The old planted run folders (plant_run: two entries with result, manifest and a .mid file, a
// summary and a run log, and the host/start, changed .mid, stray file and not_run variants) are committed P fixtures
// under tests/r6/e26/fixtures/recorded/; the bundles are built from copies at test time with `mg_evidence bundle
// write` (MG-910). The old in-process control_check, release_problems, plant_control and judge calls become planted
// control copies, planted arm folders and the analysis's own result and census.json. Expected values are the old
// test's hand-written constants (T1). The runner dry run stays a subprocess of the repository's runner on a planted
// root. Assertion map: specs/981-.../evidence/test_e26.assertion-map.md.
#include "he_entry.h"

#include "files.h"
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using he::JsonValue;

const char* const kFixtures = "tests/r6/e26/fixtures/recorded";

// One arm as steps.json names it.
struct Arm {
    fs::path run;                   // the arm's run folder (copy of a planted fixture), lineage beside the bundle
    bool bundled = true;            // false: "bundle": null
    std::string steps = "[]";       // JSON
    std::string failedStep = "null";  // JSON
    std::string mainUnchanged = "true";  // JSON, empty: key absent
};

struct Arms {
    Arm A, A_repeat, B;
    fs::path base;
};

void copyRun(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::remove_all(to, ec);
    fs::create_directories(to, ec);
    for (fs::recursive_directory_iterator it(from, ec), end; !ec && it != end; it.increment(ec)) {
        const fs::path rel = fs::relative(it->path(), from, ec);
        const std::string name = it->path().filename().string();
        if (name == "bundle.zip" || name == "bundle-manifest.json") continue;  // evidence.NOT_INPUT
        if (it->is_directory(ec)) fs::create_directories(to / rel, ec);
        else mgh::writeBytes(to / rel, mgh::readBytes(it->path()));
    }
}

// `mg_evidence bundle write RUN` (MG-910, the successor of evidence.bundle): RUN/bundle.zip.
bool bundle(const he::Args& a, const fs::path& run) {
    mgh::RunSpec spec;
    spec.program = a.evidence.string();
    spec.args = {"bundle", "write", run.string(), "--json"};
    spec.timeoutSeconds = 300.0;
    const auto r = hb::runJson(spec);
    return r.code() == 0;
}

std::string ref(const fs::path& bundleZip) {
    return "{\"path\": " + he::quote(bundleZip.generic_string()) + ", \"sha256\": " +
           he::quote(mgh::sha256File(bundleZip)) + "}";
}

class Cases {
public:
    explicit Cases(const he::Args& a, const fs::path& work) : a_(a), work_(work) {}

    // plant_run(A), plant_run(A_repeat, variant), plant_run(B, variant) as copies of the committed folders, bundled.
    Arms arms(const std::string& repeatVariant = "base", const std::string& bVariant = "base") {
        Arms out;
        out.base = work_ / ("case-" + std::to_string(++n_));
        const std::pair<Arm*, std::pair<const char*, std::string>> list[] = {
            {&out.A, {"A", "base"}}, {&out.A_repeat, {"A_repeat", repeatVariant}}, {&out.B, {"B", bVariant}}};
        for (const auto& [arm, nv] : list) {
            arm->run = out.base / nv.first;
            copyRun(a_.src / kFixtures / nv.second, arm->run);
            ok_ = bundle(a_, arm->run) && ok_;
        }
        return out;
    }

    // Two copies of arm A's run folder with their own planted tokens at CONTROL, bundled (the old control_check);
    // impure: the second copy also changes E-01/result.json and is bundled again.
    std::string control(const fs::path& runA, const fs::path& dir, const std::string& controlPath, bool impure = false) {
        std::string refs;
        int k = 0;
        for (const char* token : {"0123456789abcdef0123456789abcdef", "fedcba9876543210fedcba9876543210"}) {
            const fs::path dest = dir / ("control-" + std::to_string(++k));
            copyRun(runA, dest);
            mgh::writeBytes(dest / controlPath, std::string(token) + "\n");
            if (impure && k == 2) mgh::writeBytes(dest / "E-01" / "result.json", "{\"changed\": true}");
            ok_ = bundle(a_, dest) && ok_;
            refs += (refs.empty() ? "" : ", ") + ref(dest / "bundle.zip");
        }
        return "[" + refs + "]";
    }

    static std::string armJson(const Arm& arm) {
        std::string s = "{\"steps\": " + arm.steps + ", \"failed_step\": " + arm.failedStep +
                        ", \"bundle\": " + (arm.bundled ? ref(arm.run / "bundle.zip") : std::string("null"));
        if (!arm.mainUnchanged.empty()) s += ", \"main_checkout_unchanged\": " + arm.mainUnchanged;
        return s + "}";
    }

    static std::string steps(const Arms& x, const std::string& controlRefs) {
        return "{\"schema\": \"mg.entry.steps/1\", \"run_id\": \"r7-e26\", \"entry\": \"E26\", \"context\": {\"seeds\": [], "
               "\"fallback_active\": false, \"dry_run\": false}, \"arms\": {\"A\": " + armJson(x.A) +
               ", \"A_repeat\": " + armJson(x.A_repeat) + ", \"B\": " + armJson(x.B) + "}, \"control\": " + controlRefs +
               "}";
    }

    // The judgement: `entry analyze --entry E26 --mode dry` on a run folder naming the bundles.
    hb::EvidenceRun judge(const Arms& x, const std::string& controlRefs, const std::string& name) const {
        he::Run run(a_, x.base / name, "E26", "r7-e26");
        run.writeSteps(steps(x, controlRefs));
        return run.analyze("dry");
    }

    std::optional<JsonValue> census(const Arms& x, const std::string& name) const {
        return he::parse(hb::readText(x.base / name / "out" / "census.json"));
    }

    bool ok() const { return ok_; }

private:
    const he::Args& a_;
    fs::path work_;
    int n_ = 0;
    bool ok_ = true;
};

std::string reasonOf(const hb::EvidenceRun& r) {
    const JsonValue* res = he::result(r);
    return res ? he::str(res->find("reason")) : std::string();
}

std::string outcomeOf(const hb::EvidenceRun& r) {
    const JsonValue* res = he::result(r);
    return res ? he::str(res->find("outcome")) : std::string();
}

bool hasTechnicalFailure(const hb::EvidenceRun& r, const std::string& reason) {
    const JsonValue* t = r.hasDoc ? he::at(r.doc, "result.technical_failures") : nullptr;
    for (std::size_t i = 0; t && i < t->items.size(); ++i)
        if (he::str(t->items[i].find("reason")) == reason) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e26, int argc, char** argv) {
    const he::Args a = he::parseArgs(argc, argv);
    if (!a.error.empty()) {
        std::printf("FAIL usage: %s\n", a.error.c_str());
        return 2;
    }
    he::Checks c("r6_e26", a.mutate);
    he::Scratch tmp(a, "r7-e26");
    const fs::path work = tmp.path();
    Cases cs(a, work / "s");

    const he::Describe d = he::describe(a, "E26");
    const std::string controlPath = d.ok && d.constants.count("CONTROL") ? d.constants.at("CONTROL").text : std::string();

    // Case 1: three identical arms, B on another host and start (environment-only differences)
    Arms x = cs.arms("base", "host2");
    const std::string control = cs.control(x.A.run, x.base / "control", controlPath);
    auto r = cs.judge(x, control, "out");
    const JsonValue* res = he::result(r);
    const JsonValue* ctl = res ? res->find("control") : nullptr;
    c.expect(!controlPath.empty() && he::isTrue(ctl ? ctl->find("detected") : nullptr) &&
                 he::strings(ctl ? ctl->find("differences") : nullptr) == std::vector<std::string>{controlPath},
             "E26-001", "US2/AC1 the planted token is the only difference of the control pair: " + r.brief());
    c.expect(r.code() == 0 && !he::contains(reasonOf(r), "control file in an arm bundle") && outcomeOf(r) == "support",
             "E26-002", "US2/AC3 no control file in an arm bundle: " + reasonOf(r));
    std::set<std::string> roots;
    const JsonValue* cr = res ? he::at(*res, "primary.content_roots") : nullptr;
    for (const auto& kv : cr ? cr->members : std::map<std::string, JsonValue>{}) roots.insert(he::dump(kv.second));
    c.expect(outcomeOf(r) == "support" && he::str(he::at(*res, "primary.estimate")) == "1.0" && he::size(cr) == 3 &&
                 roots.size() == 1,
             "E26-003", "US1/AC1 three identical arms -> support, rate 1.0, one content root: " + reasonOf(r));
    const JsonValue* env = res ? he::at(*res, "secondary.environment_fields.A-B") : nullptr;
    bool runLog = false;
    for (std::size_t i = 0; env && i < env->items.size(); ++i) {
        const std::string p = he::str(env->items[i].find("path"));
        runLog = runLog || (p.size() >= 7 && p.compare(p.size() - 7, 7, "run.log") == 0);
    }
    c.expect(he::size(env) > 0 && runLog, "E26-004",
             "US1/AC3 environment differences listed by field, outcome unchanged (SC-003)");
    const auto census = cs.census(x, "out");
    c.expect(census && he::str(he::at(*census, "stage_seconds.A.E-01")) == "42.0", "E26-005", "wall time per stage");
    const JsonValue* pairs = census ? census->find("pairs") : nullptr;
    std::set<std::string> pairNames;
    for (const auto& kv : pairs ? pairs->members : std::map<std::string, JsonValue>{}) pairNames.insert(kv.first);
    c.expect(pairNames == std::set<std::string>{"A-B", "A-A_repeat"} &&
                 he::integer(he::at(*census, "pairs.A-B.content_files")) >= 7,
             "E26-006", "census.json: both pairs with every content file counted");
    c.expect(res && !he::contains(he::dump(*res), "p_raw") && he::isNull(res->find("family")) &&
                 res->find("moves") && res->find("moves")->kind == JsonValue::Kind::Array && he::size(res->find("moves")) == 0,
             "E26-007", "FR-010 no p-value, no family, moves nothing");

    // Case 2: one changed content file in B; then a lineage folder beside arm A's bundle
    x = cs.arms("base", "change");
    r = cs.judge(x, control, "out");
    res = he::result(r);
    auto cen = cs.census(x, "out");
    const JsonValue* m = cen ? he::at(*cen, "pairs.A-B.mismatches") : nullptr;
    c.expect(outcomeOf(r) == "contrary" && he::size(m) == 1 && he::str(he::at(*m, "0.path")) == "E-02/song.mid" &&
                 he::str(he::at(*m, "0.entry")) == "E-02" && he::str(he::at(*m, "0.stage")) == "song.mid" &&
                 he::integer(he::at(*m, "0.offset")) == 7 && he::num(he::at(*res, "primary.estimate"), 2.0) < 1.0,
             "E26-008", "US1/AC2 one changed content file -> contrary naming it with entry, stage, offset (SC-001)");
    mgh::writeBytes(x.A.run / "lineage" / "table-T1.json",
                    "{\"entity\": {\"e1\": {\"path\": \"E-02/song.mid\"}}, \"activity\": {\"render:T1\": {}}}");
    cs.judge(x, control, "out-lin");
    const auto lin = cs.census(x, "out-lin");
    const JsonValue* ml = lin ? he::at(*lin, "pairs.A-B.mismatches.0.lineage") : nullptr;
    c.expect(ml && he::dump(*ml) == he::dump(he::J("[{\"record\": \"table-T1.json\", \"activities\": [\"render:T1\"]}]")) &&
                 m && he::str(he::at(*m, "0.lineage")) == "absent",
             "E26-009", "FR-004 the writer is named from the lineage records when present");

    // Case 3: a file in A_repeat only
    x = cs.arms("extra", "base");
    r = cs.judge(x, control, "out");
    c.expect(outcomeOf(r) == "contrary" && he::contains(reasonOf(r), "A-A_repeat stray.txt"), "E26-010",
             "a file in A_repeat only -> contrary (same-build repeat counts): " + reasonOf(r));
    // Case 4: differing not_run lists
    x = cs.arms("base", "all-ran");
    r = cs.judge(x, control, "out");
    res = he::result(r);
    const JsonValue* nr = res ? he::at(*res, "secondary.not_run_counts") : nullptr;
    c.expect(outcomeOf(r) == "contrary" && nr && he::dump(*nr) == he::dump(he::J("{\"A\": 1, \"A_repeat\": 1, \"B\": 0}")),
             "E26-011", "US3/AC2 differing not_run lists listed and contrary: " + r.brief());

    // Case 5: an impure control, a missed control, a control file in an arm bundle
    x = cs.arms();
    const std::string impure = cs.control(x.A.run, x.base / "control-impure", controlPath, true);
    r = cs.judge(x, impure, "out");
    c.expect(outcomeOf(r) == "not_estimable" && he::contains(reasonOf(r), "E-01/result.json"), "E26-012",
             "US2/AC2 an impure control -> not_estimable naming the extra file: " + reasonOf(r));
    r = cs.judge(x, "null", "out-missed");
    c.expect(outcomeOf(r) == "not_estimable" && reasonOf(r) == "positive control not detected", "E26-013",
             "US2/AC2 a missed control -> not_estimable: " + reasonOf(r));
    mgh::writeBytes(x.B.run / controlPath, "deadbeef\n");  // the old plant_control(B run, "deadbeef")
    bundle(a, x.B.run);
    r = cs.judge(x, control, "out2");
    c.expect(outcomeOf(r) == "not_estimable" && he::contains(reasonOf(r), "control file"), "E26-014",
             "a control file in an arm bundle is refused: " + reasonOf(r));

    // Case 6: a failed arm
    x = cs.arms();
    x.B.bundled = false;
    x.B.steps = "[{\"name\": \"build\", \"exit_code\": 1}]";
    x.B.failedStep = "{\"name\": \"build\", \"exit_code\": 1}";
    x.B.mainUnchanged.clear();
    r = cs.judge(x, control, "out");
    res = he::result(r);
    c.expect(outcomeOf(r) == "not_estimable" && he::contains(reasonOf(r), "arm B step build exit 1") &&
                 he::str(he::at(*res, "coverage.2.status")) == "failed",
             "E26-015", "US3/AC1 a failed arm -> not_estimable naming arm, step and exit code: " + reasonOf(r));
    // Case 7: the clean-room arm changed the main checkout
    x = cs.arms();
    x.B.mainUnchanged = "false";
    r = cs.judge(x, control, "out");
    c.expect(outcomeOf(r) == "not_estimable" && he::contains(reasonOf(r), "main checkout"), "E26-016",
             "FR-009 a clean-room arm that changed the main checkout -> not_estimable: " + reasonOf(r));
    // Case 8: a damaged bundle (named with its sha256 after the damage, as the step list would)
    x = cs.arms();
    {
        std::string b = mgh::readBytes(x.B.run / "bundle.zip");
        if (b.size() > 40) b = b.substr(0, b.size() - 40) + std::string(40, '\0');
        mgh::writeBytes(x.B.run / "bundle.zip", b);
    }
    r = cs.judge(x, control, "out");
    c.expect(r.code() != 0 || outcomeOf(r) != "support", "E26-017", "a damaged bundle never gives support: " + r.brief());

    // E26-018: the step list imports no network module (read as text, never imported)
    const auto imports = he::pythonImports(hb::readText(a.src / "scripts/experiments/e26/analysis.py"));
    bool clean = !imports.empty();
    for (const char* mod : {"socket", "urllib", "http", "requests", "asyncio", "ssl"}) clean = clean && !imports.count(mod);
    c.expect(clean, "E26-018", "FR-009 no network module imported");

    // MG-981 additions
    {
        c.expect(d.ok && d.overridable.empty() && d.constants.count("ARM_TIMEOUT"), "E26-A01",
                 "describe: E26 declares no overridable constant");
        he::Run run(a, work / "fixed-override", "E26", "r7-e26");
        run.setOverrides("{\"ARM_TIMEOUT\": 1}");
        const auto rr = run.describe();
        c.expect(rr.code() == 5 && he::errorCode(rr) == "entry.validation.override_fixed", "E26-A02",
                 "a fixed ARM_TIMEOUT override is refused: " + rr.brief());
    }
    {
        he::Run run(a, work / "no-arms", "E26", "r7-e26");
        run.writeSteps("{\"schema\": \"mg.entry.steps/1\", \"run_id\": \"r7-e26\", \"entry\": \"E26\", \"context\": "
                       "{\"dry_run\": false}}");
        const auto rr = run.analyze("dry");
        c.expect(rr.code() == 5 && he::errorCode(rr) == "entry.validation.missing_key" &&
                     he::contains(he::errorMessage(rr), "arms") && he::contains(he::errorMessage(rr), "steps.json"),
                 "E26-A03", "condition 10: steps.json without arms exits 5 naming key and file: " + rr.brief());
    }
    {
        // determinism: the case-1 folder analysed again gives an identical result and census.json
        const fs::path base = work / "s" / "case-1" / "out" / "out";
        const std::string first = hb::readText(base / "census.json");
        const auto first1 = he::Run(a, work / "unused-1", "E26").evidence(
            {"entry", "analyze", "--entry", "E26", "--run", base.string(), "--mode", "dry"});
        const auto again = he::Run(a, work / "unused-2", "E26").evidence(
            {"entry", "analyze", "--entry", "E26", "--run", base.string(), "--mode", "dry"});
        c.expect(first1.code() == 0 && again.code() == 0 && first1.hasDoc && again.hasDoc &&
                     he::dump(*he::at(again.doc, "result")) == he::dump(*he::at(first1.doc, "result")) && !first.empty() &&
                     first == hb::readText(base / "census.json"),
                 "E26-A04", "the same run folder analysed twice gives identical results and census.json");
    }
    {
        // row O10 on E26's recorded pipeline inputs (the named bundles; E26 reads no studio call)
        Arms o = cs.arms();
        he::Run run(a, o.base / "o10-hash", "E26", "r7-e26");
        run.writeSteps(Cases::steps(o, control));
        mgh::writeBytes(o.B.run / "bundle.zip", mgh::readBytes(o.B.run / "bundle.zip") + std::string(1, '\0'));
        auto rr = run.analyze("dry");
        c.expect(rr.code() == 0 && hasTechnicalFailure(rr, "kept_file.hash_mismatch") &&
                     reasonOf(rr) == "incomplete run, not repeated: arm B has no bundle",
                 "E26-O10-hash", "O10: an arm bundle changed after it was named -> hash_mismatch, arm unbundled: " + rr.brief());
        Arms p = cs.arms();
        he::Run run2(a, p.base / "o10-missing", "E26", "r7-e26");
        run2.writeSteps(Cases::steps(p, control));
        std::error_code ec;
        fs::remove(p.B.run / "bundle.zip", ec);
        rr = run2.analyze("dry");
        c.expect(rr.code() == 0 && hasTechnicalFailure(rr, "kept_file.missing") &&
                     reasonOf(rr) == "incomplete run, not repeated: arm B has no bundle",
                 "E26-O10-missing", "O10: a named arm bundle missing -> kept_file.missing, arm unbundled: " + rr.brief());
        Arms q = cs.arms();
        const std::string qc = cs.control(q.A.run, q.base / "control", controlPath);
        he::Run run3(a, q.base / "o10-control", "E26", "r7-e26");
        run3.writeSteps(Cases::steps(q, qc));
        const fs::path c2 = q.base / "control" / "control-2" / "bundle.zip";
        mgh::writeBytes(c2, mgh::readBytes(c2) + std::string(1, '\0'));
        rr = run3.analyze("dry");
        c.expect(rr.code() == 0 && hasTechnicalFailure(rr, "kept_file.hash_mismatch") &&
                     reasonOf(rr) == "positive control not detected",
                 "E26-O10-control-hash", "O10: a control bundle changed after it was named -> not detected: " + rr.brief());
        he::Run run4(a, q.base / "o10-other-run", "E26", "r7-e26");
        run4.writeSteps(Cases::steps(q, control));
        mgh::writeBytes(run4.out() / "recorded" / "index.jsonl",
                        "{\"run_id\": \"another-run\", \"call\": 1, \"seq\": 1, \"path\": \"recorded/call-0001.json\"}\n");
        const auto r4 = run4.evidence({"entry", "analyze", "--entry", "E26", "--run", run4.out().string(), "--mode", "dry"});
        c.expect(r4.code() == 7 && he::errorCode(r4) == "entry.refused.recorded.other_run", "E26-O10-other-run",
                 "O10: a listing of another run -> exit 7 entry.refused.recorded.other_run: " + r4.brief());
    }
    c.expect(cs.ok(), "E26-A05", "every planted run folder and control copy was bundled by `mg_evidence bundle write`");
    he::manifestCheck(c, a, "e26", "E26-A06");

    // E26-019..021: the registered entry through the repository's runner on a planted root (dry run, no evidence
    // build); the step list runs `mg_evidence entry analyze` from the folder of mg_evidence (no studio binary).
    he::Args ra = a;
    ra.devBin = a.evidence.parent_path();
    he::EntryRoot er(ra, work / "entry-root", "E26");
    std::optional<JsonValue> dry;
    const auto rd = er.run(dry);
    const std::string reason = dry ? he::str(dry->find("reason")) : std::string();
    c.expect(rd.exitCode == 0 && dry && he::str(dry->find("outcome")) == "not_estimable" && reason.rfind("arms not run", 0) == 0,
             "E26-019", "runner dry run: arms not run: " + reason + " " + er.freezeMessage() +
                            rd.out.substr(rd.out.size() > 300 ? rd.out.size() - 300 : 0) +
                            rd.err.substr(rd.err.size() > 600 ? rd.err.size() - 600 : 0));
    const std::string dev = hb::readText(er.out() / "deviations.md");
    bool allD = true;
    for (int k = 1; k <= 4; ++k) allD = allD && he::contains(dev, "E26 D" + std::to_string(k));
    c.expect(allD, "E26-020", "deviations D1-D4 written to deviations.md");
    bool anyCall = false;
    std::string line;
    for (char ch : hb::readText(er.out() / "attempts.jsonl") + "\n") {
        if (ch != '\n') {
            line += ch;
            continue;
        }
        const auto v = he::parse(line);
        anyCall = anyCall || (v && he::str(v->find("kind")) == "call");
        line.clear();
    }
    c.expect(!anyCall, "E26-021", "no studio call in the dry run");
    std::printf("dry run (not of record): outcome %s: %s\n", dry ? he::str(dry->find("outcome")).c_str() : "None",
                dry ? reason.c_str() : "None");
    return c.done();
}
