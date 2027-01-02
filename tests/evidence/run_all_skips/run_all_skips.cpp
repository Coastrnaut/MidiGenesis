// MG-3811 (specs/3811-mg-3811-run-all-skips-sealed-paid): a full `mg_evidence run-all` leaves out sealed and paid
// entries and what depends on them, and every report says so. Runs on a planted pipeline root (tests/r6/hb) with the
// planted entries E81 to E86; an entry is sealed by the planted root's own sealed list and paid by its own results
// registry. No registered entry of the repository is ever started.
//   mg_core_tests run_all_skips <sealed|paid|recorded|named|dependent|counts|nothing> --mg-evidence EXE --midigenesis EXE
//                 --studio-core EXE --python EXE --source DIR
#include "files.h"
#include "hb_evidence.h"
#include "hb_pipeline_root.h"
#include "mg_test_main.h"
#include "../../../tools/evidence/reproduce_track.h"
#include "report.h"

#include <system_error>

namespace {

namespace fs = std::filesystem;
using hb::Bins;
using hb::Deps;
using hb::EvidenceRun;
using hb::PipelineRoot;

const char* const kResults = "docs/lab/engineering/rounds/round6/results";
const char* const kRelease = "docs/lab/engineering/rounds/round6/evidence-release";
const char* const kSealedList = "docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json";
const char* const kSpec = R"({"schema": "midigenesis.r6.table_spec.v1", "id": "results-summary", "title": "Planted summary",
 "entries": "all", "columns": [{"heading": "Entry", "field": "id"}, {"heading": "Outcome", "field": "outcome"},
 {"heading": "Estimate", "field": "estimate", "places": 3}], "numbers": ["estimate"]})";

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
bool pathExists(const fs::path& p) {
    std::error_code ec;
    return fs::exists(p, ec);
}
std::string show(const mgh::JsonValue* v) { return v ? mgh::canonical(*v) : "(none)"; }
mgh::JsonValue readJson(const fs::path& p) {
    try {
        return mgh::parseJson(hb::readText(p));
    } catch (const std::exception&) {
        return mgh::JsonValue();
    }
}

// Plants the sealed list (`ids`: "\"E82\"") at the default place of the root.
void seal(PipelineRoot& p, const std::string& ids) {
    mgh::writeBytes(p.root() / kSealedList,
                    R"({"schema": "mg.evidence.sealed_entries/1", "reason": "holdout_sealed", "ids": [)" + ids + "]}\n");
}
// Plants a results registry whose record of `id` shows provider spend.
void pay(PipelineRoot& p, const std::string& id) {
    mgh::writeBytes(p.root() / kResults / "registry.json",
                    R"({"schema": "mg.r6.results_registry/1", "entries": [{"id": ")" + id +
                        R"(", "status": "run", "provider_spend_usd": 1.25}]})" + "\n");
}

EvidenceRun runAll(const PipelineRoot& p, const fs::path& out, std::vector<std::string> more = {}) {
    std::vector<std::string> args = {"run-all", "--dev-bin", p.devBin().string(), "--out", out.string()};
    args.insert(args.end(), more.begin(), more.end());
    return p.run(args);
}

const mgh::JsonValue* rowOf(const mgh::JsonValue& doc, const std::string& id) {
    if (const auto* e = doc.find("entries"))
        for (const auto& x : e->items)
            if (hb::text(x.find("id")) == id) return &x;
    return nullptr;
}
std::string fieldOf(const mgh::JsonValue& doc, const std::string& id, const std::string& key) {
    const auto* r = rowOf(doc, id);
    return r ? hb::text(r->find(key)) : "(no row)";
}

// No start line, no journal record and no folder: the entry's analysis was never started, so nothing was sent.
bool neverStarted(const fs::path& out, const std::string& id) {
    return pathExists(out / "journal.jsonl") && !pathExists(out / ("E-" + id.substr(1))) &&
           !contains(hb::readText(out / "run.log"), "start " + id) && !contains(hb::readText(out / "journal.jsonl"), "\"" + id + "\"");
}

bool planted(mgh::Report& rep, const PipelineRoot& p) { return rep.check(p.ok(), "RSK-000", "planted root: " + p.error()); }

void sealed(mgh::Report& rep, const Bins& bins) {
    PipelineRoot p(bins, {"E81", "E82"});
    if (!planted(rep, p)) return;
    seal(p, "\"E82\"");
    pay(p, "E82");  // sealed and paid: recorded as sealed
    p.commit();
    const fs::path out = p.tmp() / "full";
    const auto r = runAll(p, out);
    rep.check(r.code() == 0 && r.str("outcome") == "complete" && fieldOf(r.doc, "E81", "status") == "ran", "RSK-001",
              "the ordinary entry runs beside a sealed one: " + r.brief());
    rep.check(fieldOf(r.doc, "E82", "status") == "not_run" && fieldOf(r.doc, "E82", "reason") == "holdout_sealed", "RSK-002",
              "the sealed entry is recorded with its reason: " + show(rowOf(r.doc, "E82")));
    rep.check(neverStarted(out, "E82"), "RSK-003", "the sealed entry was started");
    std::error_code ec;
    fs::remove(p.root() / kSealedList, ec);
    const auto closed = runAll(p, p.tmp() / "closed", {"--json"});
    rep.check(closed.code() == 7 && contains(closed.r.out, "evidence.refused.sealed_list") && !pathExists(p.tmp() / "closed"),
              "RSK-004", "a missing sealed list refuses the full run: " + closed.brief());
}

void paid(mgh::Report& rep, const Bins& bins) {
    PipelineRoot p(bins, {"E81", "E82"});
    if (!planted(rep, p)) return;
    pay(p, "E82");
    p.commit();
    const fs::path out = p.tmp() / "full";
    const auto r = runAll(p, out);
    rep.check(r.code() == 0 && r.str("outcome") == "complete" && fieldOf(r.doc, "E81", "status") == "ran", "RSK-010",
              "the ordinary entry runs beside a paid one: " + r.brief());
    rep.check(fieldOf(r.doc, "E82", "status") == "not_run" && fieldOf(r.doc, "E82", "reason") == "paid_run_of_record",
              "RSK-011", "the paid entry is recorded with its reason: " + show(rowOf(r.doc, "E82")));
    rep.check(neverStarted(out, "E82"), "RSK-012", "the paid entry was started");
}

// The gate's part of the full run (specs/3811-.../amendments/002.md): the folder of studio programs is empty, so the check
// before the run fails and no entry can start, whatever the guard does. The run still writes down every entry: a sealed one,
// a paid one and one that needs the sealed one each with its own reason, and only the ordinary one with the failed check. An
// entry that is no longer left out would carry that reason too.
void recorded(mgh::Report& rep, const Bins& bins) {
    PipelineRoot p(bins, {"E81", "E82", "E83", "E85"}, Deps{{"E83", {"E81"}}});
    if (!planted(rep, p)) return;
    seal(p, "\"E81\"");
    pay(p, "E82");
    p.commit();
    const fs::path empty = p.tmp() / "no-programs", out = p.tmp() / "full";
    fs::create_directories(empty);
    const auto r = p.run({"run-all", "--dev-bin", empty.string(), "--out", out.string()});
    rep.check(r.code() == 0 && r.str("outcome") == "selfcheck_failed", "RSK-070", "a full run without studio programs: " + r.brief());
    const std::pair<const char*, const char*> want[] = {{"E81", "holdout_sealed"},
                                                        {"E82", "paid_run_of_record"},
                                                        {"E83", "depends on skipped E81"},
                                                        {"E85", "preflight failed (selfcheck.json)"}};
    for (const auto& [id, reason] : want) {
        rep.check(fieldOf(r.doc, id, "status") == "not_run" && fieldOf(r.doc, id, "reason") == reason, "RSK-071",
                  std::string(id) + " is not_run with the reason " + reason + ": " + show(rowOf(r.doc, id)));
        rep.check(neverStarted(out, id), "RSK-072", std::string(id) + " was started");
    }
    // the summary and the bundle say what was left out; the ordinary entry is not counted among the skipped ones
    const std::map<std::string, std::string> left = {{want[0].first, want[0].second}, {want[1].first, want[1].second},
                                                     {want[2].first, want[2].second}};
    const auto manifest = readJson(out / "bundle-manifest.json");
    for (const auto* c : {r.doc.find("coverage"), manifest.find("coverage")}) {
        auto n = [&](const char* k) { return c ? hb::text(c->find(k)) : std::string(); };
        rep.check(n("registered") == "4" && n("ran") == "0" && n("reused") == "0" && n("skipped") == "3" && n("not_completed") == "1",
                  "RSK-073", "the numbers of the coverage: " + show(c));
        const auto* list = c ? c->find("skipped_entries") : nullptr;
        std::map<std::string, std::string> skipped;
        if (list)
            for (const auto& x : list->items) skipped[hb::text(x.find("id"))] = hb::text(x.find("reason"));
        rep.check(skipped == left, "RSK-074", "the skipped entries with their reasons: " + show(c));
    }
}

void named(mgh::Report& rep, const Bins& bins) {
    PipelineRoot p(bins, {"E81", "E82", "E83", "E85"}, Deps{{"E83", {"E81"}}, {"E85", {"E83"}}});
    if (!planted(rep, p)) return;
    seal(p, "\"E81\"");
    pay(p, "E82");
    p.commit();
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"E81", "evidence.refused.sealed"}, {"E82", "evidence.refused.paid"}, {"E83", "evidence.refused.sealed"},
        {"E85", "evidence.refused.sealed"}};
    for (const auto& [id, code] : cases) {
        const fs::path out = p.tmp() / ("only-" + id);
        const auto r = runAll(p, out, {"--only", id, "--json"});
        rep.check(r.code() == 7 && contains(r.r.out, "\"" + code + "\""), "RSK-020", "--only " + id + " is refused: " + r.brief());
        rep.check(!pathExists(out), "RSK-021", "--only " + id + " wrote a run folder");
    }
}

void dependent(mgh::Report& rep, const Bins& bins) {
    hb::PlantOptions opt;
    opt.evidenceBuild = true;
    PipelineRoot p(bins, {"E81", "E82", "E83", "E85"}, Deps{{"E83", {"E82"}}, {"E85", {"E83"}}}, opt);
    if (!planted(rep, p)) return;
    // older results of record of every entry, which a run would reuse
    const std::string binRoot = p.binRoot().string();
    for (const char* id : {"E81", "E82", "E83", "E85"}) {
        const auto r = p.runner({id, "--bin-root", binRoot});
        if (!rep.check(r.code() == 0, "RSK-030", std::string("planted older result of ") + id + ": " + r.brief())) return;
        p.commit();
    }
    // a run folder written before the entry was sealed
    const fs::path older = p.tmp() / "older";
    const auto before = p.run({"run-all", "--bin-root", binRoot, "--out", older.string(), "--rerun-all"});
    rep.check(before.code() == 0 && fieldOf(before.doc, "E83", "status") == "ran", "RSK-031", "older run: " + before.brief());
    seal(p, "\"E82\"");
    p.commit();
    const auto plan = p.run({"run-all", "--dry-run"});
    rep.check(fieldOf(plan.doc, "E83", "decision") == "reuse" && fieldOf(plan.doc, "E85", "decision") == "reuse", "RSK-032",
              "the older results of the dependents can be reused: " + plan.brief());
    const fs::path out = p.tmp() / "full";
    const auto r = p.run({"run-all", "--bin-root", binRoot, "--out", out.string()});
    rep.check(r.code() == 0 && fieldOf(r.doc, "E81", "status") == "reused", "RSK-033",
              "the independent entry is reused as before: " + r.brief());
    const std::pair<const char*, const char*> chain[] = {{"E83", "E82"}, {"E85", "E83"}};
    for (const auto& [id, dep] : chain) {
        const auto* row = rowOf(r.doc, id);
        rep.check(fieldOf(r.doc, id, "status") == "not_run" &&
                      fieldOf(r.doc, id, "reason") == std::string("depends on skipped ") + dep && row &&
                      hb::strings(row->find("skipped_dependencies")) == std::vector<std::string>{dep},
                  "RSK-034", std::string(id) + " is not_run and names " + dep + ": " + show(row));
        rep.check(neverStarted(out, id) && row && !row->find("reuse"), "RSK-035", std::string(id) + " ran or used an older record");
    }
    const auto files = hb::digest(older);
    const auto resumed = p.run({"run-all", "--bin-root", binRoot, "--resume", older.string(), "--json"});
    rep.check(resumed.code() == 7 && contains(resumed.r.out, "evidence.refused.skipped_record"), "RSK-036",
              "a folder with a record of a skipped entry is not resumed: " + resumed.brief());
    rep.check(hb::digest(older) == files, "RSK-037", "the refused resume changed the folder");
}

// The coverage every report must carry: E81 ran; E82 is sealed, E83 depends on it, E86 is left out for its cost class.
bool covers(const mgh::JsonValue* c) {
    if (!c) return false;
    auto n = [&](const char* k) { return hb::text(c->find(k)); };
    if (n("registered") != "4" || n("ran") != "1" || n("reused") != "0" || n("skipped") != "3" || n("not_completed") != "0")
        return false;
    const auto* list = c->find("skipped_entries");
    if (!list || list->items.size() != 3) return false;
    const auto reasons = [&] {
        std::map<std::string, std::string> m;
        for (const auto& x : list->items) m[hb::text(x.find("id"))] = hb::text(x.find("reason"));
        return m;
    }();
    return reasons.count("E82") && reasons.at("E82") == "holdout_sealed" && reasons.count("E83") &&
           reasons.at("E83") == "depends on skipped E82" && reasons.count("E86") && contains(reasons.at("E86"), "cost_class_paid");
}

// The detail of the reproduce_differs defect of a `release check` answer, "" when it has none.
std::string reproduceDefect(const EvidenceRun& r) {
    if (const auto* list = r.doc.find("defects"))
        for (const auto& d : list->items)
            if (hb::text(d.find("code")) == "reproduce_differs") return hb::text(d.find("detail"));
    return "";
}

// MG-3925: a release whose reproduction compared nothing is never "verified". Seals the last entry too, assembles the run
// `out` again and checks that release as it is (not of record) and then marked as of record.
void releaseNothingCompared(mgh::Report& rep, PipelineRoot& p, const fs::path& out, const std::vector<std::string>& child) {
    seal(p, "\"E81\", \"E82\"");
    p.commit();
    const fs::path rel = p.tmp() / "release-nothing";
    std::vector<std::string> args = {"release", "assemble", "--run", out.string(), "--reproduce-build", p.binRoot().string(),
                                     "--out", rel.string()};
    args.insert(args.end(), child.begin(), child.end());
    const auto as = p.run(args);
    const fs::path manifest = rel / "release-manifest.json";
    const auto m = readJson(manifest);
    const auto* again = m.find("reproduce");
    if (!rep.check(again && hb::text(again->find("outcome")) == "nothing_compared", "RSK-053",
                   "the release's reproduction compares nothing: " + show(again) + as.brief()))
        return;
    const std::vector<std::string> check = {"release", "check", "--release", rel.string(), "--bundle", (out / "bundle.zip").string()};
    const auto dev = p.run(check);
    rep.check(dev.code() == 5 && dev.str("outcome") == "defects" && contains(reproduceDefect(dev), "nothing_compared"), "RSK-054",
              "a release not of record that compared nothing is reported: " + dev.brief());
    std::string text = hb::readText(manifest);
    const std::string no = "\"of_record\": false", yes = "\"of_record\": true";
    const auto pos = text.find(no);
    if (!rep.check(pos != std::string::npos, "RSK-055", "the manifest says that it is not of record")) return;
    mgh::writeBytes(manifest, text.replace(pos, no.size(), yes));
    const auto record = p.run(check);
    rep.check(record.code() == 5 && contains(reproduceDefect(record), "nothing_compared: 0 entries were compared (4 skipped)"), "RSK-056",
              "the defect of a release of record names the reason: " + reproduceDefect(record) + record.brief());
}

void counts(mgh::Report& rep, const Bins& bins) {
    hb::PlantOptions opt;
    opt.evidenceBuild = true;
    PipelineRoot p(bins, {"E81", "E82", "E83", "E86"}, Deps{{"E83", {"E82"}}}, opt);
    if (!planted(rep, p)) return;
    const std::string binRoot = p.binRoot().string();
    // the whole set runs once and is committed with its tables: older results of the entries skipped later
    const fs::path clean = p.tmp() / "clean";
    const auto first = p.run({"run-all", "--bin-root", binRoot, "--out", clean.string()});
    rep.check(first.code() == 0 && first.str("outcome") == "complete" && !first.doc.find("coverage"), "RSK-040",
              "without a sealed or paid entry no coverage is added: " + first.brief());
    for (const char* id : {"E-81", "E-82", "E-83"})
        for (const char* f : {"result.json", "manifest.json", "result.md"})
            mgh::writeBytes(p.root() / kResults / id / f, hb::readText(clean / id / f));
    mgh::writeBytes(p.root() / kRelease / "table-specs" / "results-summary.json", kSpec);
    for (const auto& args : std::vector<std::vector<std::string>>{{"claims", "holm"}, {"tables", "render"}}) {
        const auto x = p.run(args);
        rep.check(x.code() == 0, "RSK-041", args[0] + ": " + x.brief());
    }
    seal(p, "\"E82\"");
    p.commit();

    const fs::path out = p.tmp() / "full";
    const auto r = p.run({"run-all", "--bin-root", binRoot, "--out", out.string(), "--rerun-all"});
    rep.check(r.code() == 0 && covers(r.doc.find("coverage")), "RSK-042", "run summary: " + show(r.doc.find("coverage")) + r.brief());
    std::string line;
    const auto self = readJson(out / "selfcheck.json");
    if (const auto* cs = self.find("checks"))
        for (const auto& c : cs->items)
            if (hb::text(c.find("check")) == "results_complete") line = mgh::canonical(c);
    rep.check(contains(line, "1 of 4 entries complete, 3 not run"), "RSK-043", "a skipped entry counts as complete: " + line);
    rep.check(covers(readJson(out / "bundle-manifest.json").find("coverage")), "RSK-044", "bundle manifest without the coverage");
    const auto verified = hb::runEvidence(bins, {"bundle", "verify", (out / "bundle.zip").string()}, {}, p.tmp());
    rep.check(verified.code() == 0 && verified.str("outcome") == "verified", "RSK-045", "bundle verify: " + verified.brief());

    const std::vector<std::string> child = {"--python", bins.python.string(), "--runner",
                                            (bins.source / "scripts" / "experiments" / "run_experiment.py").string()};
    std::vector<std::string> args = {"reproduce", "--build-dir", binRoot, "--out", (p.tmp() / "repro").string()};
    args.insert(args.end(), child.begin(), child.end());
    const auto rp = p.run(args);
    const auto* compared = rp.doc.find("compared");
    rep.check(rp.code() == 0 && rp.str("outcome") == "reproduced" && covers(rp.doc.find("coverage")), "RSK-046",
              "reproduction: " + show(rp.doc.find("coverage")) + show(rp.doc.find("first_difference")) + rp.brief());
    rep.check(compared && hb::text(compared->find("entries")) == "1", "RSK-047",
              "a skipped entry counts as reproduced: " + show(compared));
    const std::string dropped = compared ? hb::text(compared->find("lines_left_out")) : "";
    rep.check(!dropped.empty() && dropped != "0", "RSK-048", "table lines left out are not counted: " + show(compared));

    const fs::path rel = p.tmp() / "release";
    args = {"release", "assemble", "--run", out.string(), "--reproduce-build", binRoot, "--out", rel.string()};
    args.insert(args.end(), child.begin(), child.end());
    const auto as = p.run(args);
    rep.check(as.code() == 0 && covers(as.doc.find("coverage")), "RSK-049", "printed release: " + as.brief());
    const auto m = readJson(rel / "release-manifest.json");
    const auto* run = m.find("run");
    const auto* again = m.find("reproduce");
    rep.check(run && covers(run->find("coverage")) && again && covers(again->find("coverage")), "RSK-050",
              "release manifest: " + show(run) + show(again));
    for (const char* id : {"E82", "E83"}) {
        const auto* row = rowOf(m, id);
        bool blank = row != nullptr;
        for (const char* k : {"outcome", "p_raw", "adjusted_p", "round_adjusted_p"})
            blank = blank && row->find(k) && row->find(k)->kind == mgh::JsonValue::Kind::Null;
        rep.check(blank && fieldOf(m, id, "result") == "not_run" && !fieldOf(m, id, "reason").empty(), "RSK-051",
                  std::string("the release shows an older outcome of a skipped entry: ") + show(row));
    }
    const std::string readme = hb::readText(rel / "README.md");
    rep.check(contains(readme, "1 of 4 ran, 0 reused, 3 skipped (E82: holdout_sealed; E83: depends on skipped E82; E86: ") &&
                  !contains(readme, "Reproduce every number") && contains(readme, "Reproduction covered: 1 of 4 ran"),
              "RSK-052", "README: " + hb::tail(readme, 1500));
    releaseNothingCompared(rep, p, out, child);
}

// MG-3925 (rp-statistics-wrap.md section 8): when every entry is skipped nothing is compared, so the reproduction is never
// "reproduced": the outcome is nothing_compared, the exit is not 0 and the report states 0 compared entries. One entry
// with equal files still gives "reproduced" (RSK-046 above).
void nothingCompared(mgh::Report& rep, const Bins& bins) {
    hb::PlantOptions opt;
    opt.evidenceBuild = true;
    PipelineRoot p(bins, {"E82", "E83"}, Deps{{"E83", {"E82"}}}, opt);
    if (!planted(rep, p)) return;
    const std::string binRoot = p.binRoot().string();
    seal(p, "\"E82\"");  // E82 sealed, E83 depends on it: every entry is skipped
    p.commit();
    const std::vector<std::string> child = {"--python", bins.python.string(), "--runner",
                                            (bins.source / "scripts" / "experiments" / "run_experiment.py").string()};
    std::vector<std::string> args = {"reproduce", "--build-dir", binRoot, "--out", (p.tmp() / "repro").string()};
    args.insert(args.end(), child.begin(), child.end());
    const auto rp = p.run(args);
    const auto* compared = rp.doc.find("compared");
    rep.check(rp.code() != 0 && rp.str("outcome") == "nothing_compared", "RSK-060",
              "every entry skipped: the outcome is not reproduced and the exit is not 0: " + rp.brief());
    rep.check(compared && hb::text(compared->find("entries")) == "0", "RSK-061", "the report states 0 compared entries: " + show(compared));
    rep.check(contains(rp.str("outcome_reason"), "0 entries were compared (2 skipped)"), "RSK-062",
              "the report says why: " + rp.str("outcome_reason"));
    const auto report = readJson(p.tmp() / "repro" / "reproduce-report.json");
    rep.check(hb::text(report.find("outcome")) == "nothing_compared", "RSK-063", "reproduce-report.json: " + show(report.find("outcome")));
    // --track: a track with no entries has no failing label, yet the exit is still not 0 (the pinned rules as repro_harness)
    const auto pinned = p.git({"-C", bins.source.string(), "show",
                               std::string(mgevidence::kReproductionRulesCommit) + ":" + mgevidence::kReproductionRules});
    if (!rep.check(pinned.exitCode == 0, "RSK-064", "the pinned reproduction rules are in the source repository: " + pinned.err))
        return;
    const fs::path rules = p.tmp() / "rules-pinned.bin";
    mgh::writeBytes(rules, pinned.out);
    std::vector<std::string> tracked = {"reproduce", "--build-dir", binRoot, "--out", (p.tmp() / "repro-track").string(), "--track", "A",
                                        "--rules-file", rules.string()};
    tracked.insert(tracked.end(), child.begin(), child.end());
    const auto tr = p.run(tracked);
    rep.check(tr.code() != 0 && tr.str("outcome") == "nothing_compared", "RSK-065",
              "every entry skipped, --track A: the exit is not 0: " + tr.brief());

    // No entry skipped and none registered: nothing is compared either.
    PipelineRoot none(bins, {}, Deps{}, opt);
    if (!planted(rep, none)) return;
    none.commit();
    std::vector<std::string> bare = {"reproduce", "--build-dir", none.binRoot().string(), "--out", (none.tmp() / "repro").string()};
    bare.insert(bare.end(), child.begin(), child.end());
    const auto nr = none.run(bare);
    const auto* zero = nr.doc.find("compared");
    rep.check(nr.code() != 0 && nr.str("outcome") == "nothing_compared" && zero && hb::text(zero->find("entries")) == "0", "RSK-066",
              "no registered result and no skipped entry: nothing compared, exit not 0: " + nr.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(run_all_skips, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    mgh::Report rep("run_all_skips_" + mode);
    const Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.midigenesis.empty() && !bins.studioCore.empty() && !bins.python.empty(), "RSK-900",
                   "usage: run_all_skips <sealed|paid|recorded|named|dependent|counts> --mg-evidence --midigenesis --studio-core "
                   "--python --source (" + bins.error + ")"))
        return rep.finish();
    try {
        if (mode == "sealed") sealed(rep, bins);
        else if (mode == "paid") paid(rep, bins);
        else if (mode == "recorded") recorded(rep, bins);
        else if (mode == "named") named(rep, bins);
        else if (mode == "dependent") dependent(rep, bins);
        else if (mode == "counts") counts(rep, bins);
        else if (mode == "nothing") nothingCompared(rep, bins);
        else rep.check(false, "RSK-901", "unknown mode " + mode);
    } catch (const std::exception& e) {
        rep.check(false, "RSK-902", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
