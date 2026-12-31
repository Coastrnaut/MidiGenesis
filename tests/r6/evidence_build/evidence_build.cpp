// MG-971 (Round 7 HB): governance.r6_evidence_build_{record,after_products,configurations}, converted from
// tests/r6/evidence_build/test_evidence_build_<mode>.py (and planted.py). Runs `mg_evidence build check|freeze
// --check-only` (MG-916) and `mg_evidence preflight` (MG-915, the runner's evidence-build check) as subprocesses on
// planted git repositories, ledgers and records in the --scratch folder; `evidence.py build-freeze` without
// --check-only (--rehearse, the unknown --commit refusal) is not migrated and stays a retained-script subprocess (T4).
// Expected values are hand-written constants. Assertion ids:
// specs/971-mg-971-convert-orchestrator-journal-release/evidence/map-test_evidence_build_<mode>.md.
//   mg_core_tests r6_evidence_build <record|after_products|configurations> --mg-evidence EXE --python EXE --source DIR
//                 --scratch DIR [--midigenesis EXE --studio-core EXE]
#include "files.h"
#include "hb_evidence.h"
#include "hb_pipeline_root.h"
#include "hb_planted_repo.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <system_error>

namespace {

namespace fs = std::filesystem;
using hb::PlantedRepo;
using Strings = std::vector<std::string>;

struct Ctx {
    hb::Bins bins;
    mgh::Report* rep;
};

// The JSON document of an output that ends with a line after it (the checks print `evidence build <check>: OK` after
// the document on ok and pre_freeze, as evidence.py did), as the old harness read it with json.loads of the object.
void documentPrefix(hb::EvidenceRun& e) {
    if (e.hasDoc) return;
    const auto open = e.r.out.find('{');
    const auto close = e.r.out.rfind('}');
    if (open == std::string::npos || close == std::string::npos || close < open) return;
    try {
        e.doc = mgh::parseJson(e.r.out.substr(open, close - open + 1));
        e.hasDoc = true;
    } catch (const std::exception&) {
    }
}

// `mg_evidence build <args> --root <root>`.
hb::EvidenceRun build(const Ctx& c, const fs::path& root, Strings args) {
    args.insert(args.begin(), "build");
    auto e = hb::runEvidence(c.bins, args, root, root.parent_path(), 300);
    documentPrefix(e);
    return e;
}

// `python -I scripts/experiments/evidence.py build-freeze <args> --root <root>` (not migrated: retained script).
hb::EvidenceRun pyFreeze(const Ctx& c, const fs::path& root, const Strings& args) {
    mgh::RunSpec s;
    s.program = c.bins.python.string();
    s.args = {"-I", (c.bins.source / "scripts/experiments/evidence.py").string(), "build-freeze"};
    s.args.insert(s.args.end(), args.begin(), args.end());
    s.args.push_back("--root");
    s.args.push_back(root.string());
    s.timeoutSeconds = 300;
    s.env.emplace_back("MG_EVIDENCE", c.bins.mgEvidence.string());  // MG-4730: mg_repo_check lies beside it
    auto e = hb::runJson(s);
    documentPrefix(e);
    return e;
}

// The old Checks.outcome: exit 0, the outcome, and every name inside the problems text.
mgh::JsonValue outcome(const Ctx& c, const hb::EvidenceRun& r, const std::string& want, const std::string& id,
                       const std::string& what, const Strings& names = {}) {
    const std::string got = r.str("outcome");
    const std::string problems = r.hasDoc && r.doc.find("problems") ? mgh::canonical(*r.doc.find("problems")) : "null";
    bool ok = r.code() == 0 && got == want;
    for (const auto& n : names) ok = ok && problems.find(n) != std::string::npos;
    c.rep->check(ok, id, what + ": exit " + std::to_string(r.code()) + ", outcome " + got + ", want " + want +
                             "; problems " + hb::tail(problems, 300) + "; stderr " + hb::tail(r.r.err, 300));
    return r.hasDoc ? r.doc : hb::jobject();
}

void liveCheck(const Ctx& c, const std::string& which, const std::string& id) {
    const auto live = build(c, c.bins.source, {"check", which});
    const std::string got = live.str("outcome");
    outcome(c, live, got == "ok" || got == "pre_freeze" ? got : "ok|pre_freeze", id,
            "live check on this repository (ok or pre_freeze)");
}

// ---- record (test_evidence_build_record.py 7 sites + planted.py 1) ------------------------------------------------

PlantedRepo frozenRepo(const fs::path& scratch, const std::string& name) {
    PlantedRepo r(scratch, name);
    r.commit({{"src/core/a.cpp", "int a;\n"}, {"README.md", "planted\n"}}, "base");
    const std::string fc = r.commit({{"docs/x.md", "freeze\n"}}, "freeze commit");
    r.writeJson(hb::kRecord, hb::record(fc, {"MG-601"}, fc));
    r.commit({}, "record");
    return r;
}

void record(const Ctx& c, const fs::path& scratch) {
    {
        PlantedRepo r(scratch, "none");
        c.rep->check(r.ok(), "EBR-008", "planted repository: " + r.error());
        r.commit({{"src/a.cpp", "x\n"}});
        outcome(c, build(c, r.root(), {"check", "record"}), "pre_freeze", "EBR-001", "no record -> pre_freeze");
    }
    const Strings inputs = {"src/core/a.cpp", "include/midigenesis/a.h", "cmake/a.cmake", "CMakePresets.json",
                            "CMakeLists.txt", "src/cli/CMakeLists.txt"};
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        auto r = frozenRepo(scratch, "input" + std::to_string(i));
        const std::string sha = r.commit({{inputs[i], "changed\n"}}, "change " + inputs[i]);
        outcome(c, build(c, r.root(), {"check", "record"}), "build_input_after_freeze", "EBR-002",
                inputs[i] + " after the freeze fails", {sha.substr(0, 12), inputs[i]});
    }
    {
        auto r = frozenRepo(scratch, "noinput");
        std::map<std::string, std::string> files;
        for (const char* p : {"docs/lab/a.md", "tests/CMakeLists.txt", "tests/r6/a/x.cmake", "scripts/experiments/a.py",
                              "tests/cli/studio/CMakeLists.txt"})
            files[p] = "changed\n";
        r.commit(files, "docs, tests and experiments only");
        outcome(c, build(c, r.root(), {"check", "record"}), "ok", "EBR-003",
                "docs, tests/**/CMakeLists.txt, tests/**/*.cmake and scripts/experiments pass");
    }
    {
        auto r = frozenRepo(scratch, "newer");
        r.commit({{"src/core/b.cpp", "changed\n"}}, "build input change");
        const std::string nc = r.head();
        r.writeJson(hb::kRecord, hb::record(nc, {"MG-601"}, nc));
        r.commit({}, "newer record");
        outcome(c, build(c, r.root(), {"check", "record"}), "ok", "EBR-004", "a newer record after the change passes");
    }
    {
        auto r = frozenRepo(scratch, "unknown");
        std::string ab;
        for (int i = 0; i < 20; ++i) ab += "ab";
        r.writeJson(hb::kRecord, hb::record(ab, {"MG-601"}, ab));
        r.commit({}, "record naming an unknown commit");
        outcome(c, build(c, r.root(), {"check", "record"}), "history_missing", "EBR-005",
                "unknown source_commit -> history_missing", {ab});
    }
    {
        auto r = frozenRepo(scratch, "incomplete");
        auto rec = hb::record(r.head(), {"MG-601"}, r.head());
        rec.members["configurations"].members["release"].members.erase("compiler");
        r.writeJson(hb::kRecord, rec);
        outcome(c, build(c, r.root(), {"check", "record"}), "record_incomplete", "EBR-006",
                "a record without a field is incomplete", {"release.compiler"});
    }
    liveCheck(c, "record", "EBR-007");
}

// ---- after_products (test_evidence_build_after_products.py, 28 sites) ---------------------------------------------

constexpr int kN = 97;

struct Planted {
    PlantedRepo repo;
    std::string base, fc;
    Strings ids;
};

Planted planted(const fs::path& scratch, const std::string& name, int n = kN,
                const std::map<std::string, std::string>& states = {}, const Strings& later = hb::laterIds(),
                const Strings& ledgerExtra = hb::laterIds(), const std::string& tempo = "merged",
                const Strings& dropRev = {}) {
    Planted p{PlantedRepo(scratch, name), "", "", hb::preds(n)};
    p.base = p.repo.commit({{"src/a.cpp", "int a;\n"}}, "base (gated revision of every predecessor)");
    std::map<std::string, std::string> revs;
    for (const auto& i : p.ids) revs[i] = p.base;
    for (const auto& i : ledgerExtra) revs[i] = p.base;
    for (const auto& i : dropRev) revs.erase(i);
    p.repo.writeJson(hb::kLedger, hb::ledger(p.ids, revs, states, ledgerExtra));
    p.repo.writeJson(hb::kPreconditions, hb::preconditions(later));
    p.repo.writeJson(hb::kParserInputs, hb::parserInputs(p.base, tempo));
    p.fc = p.repo.commit({}, "ledger and records");
    return p;
}

Planted& withRecord(Planted& p, const Strings* ids = nullptr) {
    Strings all = p.ids;
    all.insert(all.end(), hb::laterIds().begin(), hb::laterIds().end());
    p.repo.writeJson(hb::kRecord, hb::record(p.fc, ids ? *ids : all, p.base));
    p.repo.commit({}, "record");
    return p;
}

bool fileExists(const fs::path& p) {
    std::error_code ec;
    return fs::exists(p, ec);
}

void afterProducts(const Ctx& c, const fs::path& scratch) {
    const Strings P = hb::preds(kN);
    auto ap = [&](Planted& p) { return build(c, p.repo.root(), {"check", "after-products"}); };
    {
        auto p = planted(scratch, "none");
        outcome(c, ap(p), "pre_freeze", "EBA-001", "no record -> pre_freeze");
    }
    {
        auto p = planted(scratch, "allok");
        withRecord(p);
        outcome(c, ap(p), "ok", "EBA-002", "all predecessors and preconditions ancestors -> ok");
    }
    {
        auto p = planted(scratch, "last-open");
        const std::string side = p.repo.sideCommit();
        std::map<std::string, std::string> revs;
        for (const auto& i : p.ids) revs[i] = p.base;
        for (const auto& i : hb::laterIds()) revs[i] = p.base;
        revs[P.back()] = side;
        p.repo.writeJson(hb::kLedger, hb::ledger(p.ids, revs, {}, hb::laterIds()));
        p.fc = p.repo.commit({}, "ledger: the last predecessor gated on a branch never merged");
        withRecord(p);
        outcome(c, ap(p), "predecessor_open", "EBA-003", "the 97th of 97 predecessors with a non-ancestor revision",
                {P.back()});
    }
    {
        auto p = planted(scratch, "norev", kN, {}, hb::laterIds(), hb::laterIds(), "merged", {P[40]});
        withRecord(p);
        outcome(c, ap(p), "predecessor_open", "EBA-004", "a predecessor without source_revision", {P[40]});
    }
    {
        auto p = planted(scratch, "mg890-missing", kN, {}, hb::laterIds(), {"MG-891", "MG-894", "MG-895"});
        withRecord(p);
        outcome(c, ap(p), "predecessor_open", "EBA-005", "MG-890 missing from the ledger", {"MG-890"});
    }
    {
        auto p = planted(scratch, "mg890-pending", kN, {{"MG-890", "pending"}});
        withRecord(p);
        outcome(c, ap(p), "predecessor_open", "EBA-006", "MG-890 pending", {"MG-890"});
    }
    {
        auto p = planted(scratch, "differs");
        Strings ids(p.ids.begin() + 1, p.ids.end());
        ids.insert(ids.end(), hb::laterIds().begin(), hb::laterIds().end());
        withRecord(p, &ids);
        outcome(c, ap(p), "checked_list_differs", "EBA-007", "record checked list differs", {p.ids[0]});
    }
    {
        auto p = planted(scratch, "na", kN, {{P[3], "not_applicable"}}, hb::laterIds(), hb::laterIds(), "merged", {P[3]});
        withRecord(p);
        outcome(c, ap(p), "ok", "EBA-008", "not_applicable without a revision is accepted");
    }
    // build freeze --check-only refusals
    auto co = [&](Planted& p, Strings extra = {}) {
        Strings a = {"freeze", "--check-only"};
        a.insert(a.end(), extra.begin(), extra.end());
        return build(c, p.repo.root(), a);
    };
    {
        auto p = planted(scratch, "fz-open", kN, {{P[10], "pending"}, {P[kN - 1], "fail"}});
        outcome(c, co(p), "refused_preconditions", "EBA-009", "every open predecessor listed", {P[10], P[kN - 1]});
    }
    {
        auto p = planted(scratch, "fz-891", kN, {}, hb::laterIds(), {"MG-890", "MG-894", "MG-895"});
        outcome(c, co(p), "refused_preconditions", "EBA-010", "MG-891 absent from the ledger", {"MG-891"});
    }
    {
        auto p = planted(scratch, "fz-noprecond");
        std::error_code ec;
        fs::remove(p.repo.root() / hb::kPreconditions, ec);
        p.repo.commit({}, "no preconditions record");
        outcome(c, co(p), "refused_preconditions", "EBA-011", "preconditions record missing",
                {"evidence-build-preconditions.json"});
    }
    {
        auto p = planted(scratch, "fz-tempo", kN, {}, hb::laterIds(), hb::laterIds(), "pending");
        outcome(c, co(p), "refused_parser_inputs", "EBA-012", "undecided tempo branch named", {"prompt_tempo_parser_fix"});
    }
    {
        auto p = planted(scratch, "fz-side");
        const std::string side = p.repo.sideCommit();
        outcome(c, co(p, {"--commit", side}), "refused_commit_not_on_main", "EBA-013", "a commit off main is refused");
    }
    {
        auto p = planted(scratch, "fz-ok");
        const auto doc = outcome(c, co(p), "preconditions_ok", "EBA-014", "all preconditions met");
        const auto* checked = doc.find("checked");
        const std::size_t n = checked && checked->kind == mgh::JsonValue::Kind::Array ? checked->items.size() : 0;
        c.rep->check(n == static_cast<std::size_t>(kN) + hb::laterIds().size(), "EBA-015",
                     "check-only lists every checked id: " + std::to_string(n));
        c.rep->check(!fileExists(p.repo.root() / "out") && !fileExists(p.repo.root() / hb::kRecord), "EBA-016",
                     "check-only builds and writes nothing");
        const auto bad = pyFreeze(c, p.repo.root(), {"--commit", "no-such-rev"});
        c.rep->check(bad.code() == 2, "EBA-017", "unknown --commit is a usage error (exit 2): " + bad.brief());
    }
    // --rehearse (evidence.py, retained script)
    {
        auto p = planted(scratch, "rehearse", kN, {{P[5], "pending"}});
        const auto doc = outcome(c, pyFreeze(c, p.repo.root(), {"--rehearse"}), "build_failed", "EBA-018",
                                 "rehearsal on a planted root without presets", {"release: configure"});
        const auto* pre = doc.find("preconditions");
        c.rep->check(pre && hb::text(pre->find("outcome")) == "refused_preconditions" &&
                         mgh::canonical(*pre).find(P[5]) != std::string::npos,
                     "EBA-019", "rehearsal still reports the preconditions");
        c.rep->check(hb::text(doc.find("record_written")) == "false" && !fileExists(p.repo.root() / hb::kRecord), "EBA-020",
                     "rehearsal writes no record");
        const fs::path out = p.repo.root() / "out";
        Strings names;
        std::error_code ec;
        for (const auto& de : fs::directory_iterator(out, ec)) names.push_back(de.path().filename().string());
        c.rep->check(names == Strings{"r6-evidence-rehearsal"}, "EBA-021", "rehearsal writes only under out/r6-evidence-rehearsal/");
        const fs::path reh = out / "r6-evidence-rehearsal" / p.repo.head();
        c.rep->check(fileExists(reh / "logs" / "release-configure.log") && !fileExists(reh / "src"), "EBA-022",
                     "rehearsal keeps its logs and removes its worktree");
        mgh::JsonValue kept = hb::jobject();
        try {
            kept = mgh::parseJson(hb::readText(reh / "rehearsal.json"));
        } catch (const std::exception&) {
        }
        const auto* confs = kept.find("configurations");
        c.rep->check(hb::text(kept.find("outcome")) == "build_failed" && confs &&
                         confs->kind == mgh::JsonValue::Kind::Object && confs->members.empty(),
                     "EBA-023", "a failed rehearsal still writes rehearsal.json with the configurations that built");
        c.rep->equal(pyFreeze(c, p.repo.root(), {"--rehearse", "--check-only"}).code(), 2, "EBA-024");
        c.rep->equal(pyFreeze(c, p.repo.root(), {"--rehearse", "--rebuild"}).code(), 2, "EBA-025");
        c.rep->check(!fileExists(p.repo.root() / hb::kRecord), "EBA-026", "no record after the refused runs either");
    }
    // static scan: the freeze code and these tests never name the sealed holdout folder or its backup
    {
        const Strings needles = {std::string("r6-") + "holdout", std::string("holdout-") + "backup"};
        std::vector<fs::path> files = {c.bins.source / "scripts/experiments/evidence.py"};
        std::error_code ec;
        const fs::path toolDir = c.bins.source / "tools" / "evidence";  // the migrated freeze and build-check code
        for (const fs::path& dir : {toolDir, c.bins.source / "tests/r6/evidence_build", c.bins.source / "tests/r6/hb"}) {
            ec.clear();
            for (auto it = fs::directory_iterator(dir, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
                if (!it->is_regular_file()) continue;
                const auto name = it->path().filename().string(), ext = it->path().extension().string();
                if (dir == toolDir ? (name == "freeze.cpp" || name == "build_record.cpp" || name == "build_commands.cpp")
                                   : (ext == ".cpp" || ext == ".h" || ext == ".py"))
                    files.push_back(it->path());
            }
        }
        std::string hits;
        for (const auto& f : files) {
            const std::string t = hb::readText(f);
            for (const auto& n : needles)
                if (t.find(n) != std::string::npos) hits += f.filename().string() + ": " + n + "; ";
        }
        c.rep->check(hits.empty(), "EBA-027", "no reference to the sealed holdout folder or its backup: " + hits);
    }
    liveCheck(c, "after-products", "EBA-028");
}

// ---- configurations (test_evidence_build_configurations.py, 10 sites) ---------------------------------------------

// evidence.py RECORD_FIELDS and CONFIG_FIELDS, written down by hand (equivalent rows: the old test imported them).
const Strings kRecordFields = {"schema",       "feature",          "source_commit",     "recorded_utc", "bin_root",
                               "source_worktree", "fixture_set",   "fixture_set_sha256", "holdout_hash_file",
                               "parser_inputs", "checked",         "supersedes",        "binary_sha256_note",
                               "configurations"};
const Strings kConfigFields = {"preset",       "named_as", "configure_command", "build_command", "extra_flags",
                               "compile_flags", "build_type", "fp_mode",         "qt",            "compiler",
                               "engine_version", "clis",    "bin_dir",           "build_tree",    "binary_sha256"};

void configurations(const Ctx& c, const fs::path& scratch) {
    PlantedRepo r(scratch, "repo");
    const std::string fc = r.commit({{"src/a.cpp", "int a;\n"}}, "freeze commit");
    const auto good = hb::record(fc, {"MG-601"}, fc);
    auto cfgCheck = [&](const mgh::JsonValue& rec, const std::string& id, const std::string& what, const std::string& want,
                        const Strings& names = {}) {
        r.writeJson(hb::kRecord, rec);
        outcome(c, build(c, r.root(), {"check", "configurations"}), want, id, what, names);
    };
    outcome(c, build(c, r.root(), {"check", "configurations"}), "pre_freeze", "EBC-001", "no record -> pre_freeze");
    cfgCheck(good, "EBC-002", "complete planted record -> ok", "ok");
    for (const auto& k : kRecordFields) {
        auto rec = good;
        rec.members.erase(k);
        cfgCheck(rec, "EBC-003", "missing " + k, "record_incomplete", {k});
    }
    for (const auto& [name, clis] : hb::configClis())
        for (const auto& k : kConfigFields) {
            auto rec = good;
            rec.members["configurations"].members[name].members.erase(k);
            cfgCheck(rec, "EBC-004", "missing " + name + "." + k, "record_incomplete", {name + "." + k});
        }
    {
        auto rec = good;
        rec.members["configurations"].members.erase("fp-fast-probe");
        cfgCheck(rec, "EBC-005", "two configurations only", "record_incomplete", {"configurations"});
    }
    struct Variant {
        const char* what;
        const char* want;
        const char* name;
        const char* cfg;  // "" for a top-level field
        const char* key;
        mgh::JsonValue value;
    };
    const std::vector<Variant> variants = {
        {"fp-fast-probe without /fp:fast", "fp_split_wrong", "fp-fast-probe", "fp-fast-probe", "compile_flags", hb::jstring("/DWIN32 /O2")},
        {"fp-fast-probe with fp_mode precise", "fp_split_wrong", "fp-fast-probe", "fp-fast-probe", "fp_mode", hb::jstring("precise")},
        {"release with /fp:fast", "fp_split_wrong", "release", "release", "compile_flags", hb::jstring("/fp:fast /O2")},
        {"core-release with Qt", "qt_split_wrong", "core-release", "core-release", "qt", hb::jbool(true)},
        {"release without Qt", "qt_split_wrong", "release", "release", "qt", hb::jbool(false)},
        {"compilers differ", "compiler_differs", "MSVC 19.50", "core-release", "compiler", hb::jstring("MSVC 19.50.1.0")},
        {"source worktree in a slot", "built_outside_bin_root", "source_worktree", "", "source_worktree",
         hb::jstring(".claude/worktrees/slot-3")},
        {"build tree in a slot", "built_outside_bin_root", "release: build_tree", "release", "build_tree",
         hb::jstring(".claude/worktrees/slot-3/build/windows-msvc-ninja")},
        {"bin dir of another commit", "built_outside_bin_root", "core-release: bin_dir", "core-release", "bin_dir",
         hb::jstring("out/r6-evidence/" + std::string(40, '0') + "/core-release")},
        {"drive-letter path", "absolute_path_in_record", "release.build_tree", "release", "build_tree",
         hb::jstring("C:/GIT/x/trees/release")},
        {"leading-slash path", "absolute_path_in_record", "bin_root", "", "bin_root", hb::jstring("/srv/planted/out")},
        {"UNC path", "absolute_path_in_record", "source_worktree", "", "source_worktree", hb::jstring("\\\\host\\share\\src")},
    };
    for (const auto& v : variants) {
        auto rec = good;
        auto& target = std::string(v.cfg).empty() ? rec : rec.members["configurations"].members[v.cfg];
        target.members[v.key] = v.value;
        // config_record's relative-path rule (absolute_paths) is re-expressed by the absolute-path refusals.
        const bool absolute = std::string(v.want) == "absolute_path_in_record";
        cfgCheck(rec, absolute ? "EBC-015" : "EBC-006", v.what, v.want, {v.name});
    }
    {
        auto rec = good;
        rec.members["parser_inputs"].members["prompt_tempo_parser_fix"].members["decision"] = hb::jstring("pending");
        cfgCheck(rec, "EBC-007", "tempo branch undecided", "parser_inputs_undecided", {"prompt_tempo_parser_fix"});
        rec = good;
        auto& key = rec.members["parser_inputs"].members["prompt_key_parser_fix"];
        key.members["decision"] = hb::jstring("excluded");
        key.members["merge_commit"] = hb::jnull();
        cfgCheck(rec, "EBC-008", "key branch must be merged", "parser_inputs_undecided", {"prompt_key_parser_fix"});
    }
    std::error_code ec;
    fs::remove(r.root() / hb::kRecord, ec);
    // The runner's evidence-build check (run_experiment.check_evidence_build, migrated as `mg_evidence preflight`) on
    // a planted pipeline root whose record lists the slot CLIs (a same-version rebuild; the recorded sha256 differ).
    {
        auto sums = hb::jobject();
        sums.members["midigenesis"] = hb::jstring(std::string(64, '0'));
        sums.members["midigenesis_studio_core"] = hb::jstring(std::string(64, '0'));
        auto run = [&](const std::map<std::string, mgh::JsonValue>& overrides) {
            hb::PlantOptions opt;
            opt.evidenceBuild = true;
            opt.git = true;
            opt.recordOverrides = overrides;
            opt.recordOverrides["release.binary_sha256"] = sums;
            hb::PipelineRoot p(c.bins, {"E81"}, {}, opt);
            if (!p.ok()) return std::string("planted root: ") + p.error();
            const auto r2 = p.run({"preflight", "--entry", "E81", "--bin-root", p.binRoot().string()});
            return r2.r.out + r2.r.err;
        };
        const std::string same = run({});
        c.rep->check(same.find("wrong_build") == std::string::npos, "EBC-009",
                     "same-version rebuild with different binary sha256 accepted by the runner check: " + hb::tail(same, 300));
        const std::string other = run({{"source_commit", hb::jstring(std::string(40, 'e'))}});
        c.rep->check(other.find("wrong_build") != std::string::npos, "EBC-010",
                     "a record of another commit is refused as wrong_build: " + hb::tail(other, 300));
        const std::string missing = run({{"configurations", hb::jobject()}});
        c.rep->check(missing.find("wrong_build") != std::string::npos, "EBC-011",
                     "a configuration missing from the record is wrong_build: " + hb::tail(missing, 300));
    }
    // What config_record reads: the copied CLI answers --version --json with a compiler and a Release build type.
    {
        mgh::RunSpec s;
        s.program = c.bins.midigenesis.string();
        s.args = {"--version", "--json"};
        s.timeoutSeconds = 60;
        const auto vr = mgh::run(s);
        std::string last = vr.out;
        while (!last.empty() && (last.back() == '\n' || last.back() == '\r')) last.pop_back();
        last = last.substr(last.rfind('\n') == std::string::npos ? 0 : last.rfind('\n') + 1);
        mgh::JsonValue v = hb::jobject();
        try {
            v = mgh::parseJson(last);
        } catch (const std::exception&) {
        }
        c.rep->check(vr.exitCode == 0 && v.kind == mgh::JsonValue::Kind::Object && !v.members.empty(), "EBC-012",
                     "the CLI answers --version --json: " + hb::tail(vr.out + vr.err, 300));
        c.rep->check(!hb::text(v.find("compiler")).empty() && hb::text(v.find("buildType")) == "Release", "EBC-016",
                     "the CLI's --version --json names its compiler and a Release build type");
        c.rep->check(!hb::text(v.find("sourceCommit")).empty() && hb::text(v.find("sourceCommit")) != std::string(40, 'f'),
                     "EBC-013", "the CLI names a sourceCommit other than a planted freeze commit");
    }
    liveCheck(c, "configurations", "EBC-014");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_evidence_build, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    std::string check = mode;
    std::replace(check.begin(), check.end(), '_', '-');
    // The old pass line is `evidence build <check>: OK`; Report prints `<name>: OK checks=<n>`.
    mgh::Report rep("evidence build " + check);
    Ctx c{hb::parseBins(argc, argv), &rep};
    const auto scratchArg = hb::option(argc, argv, "--scratch");
    if (!rep.check(c.bins.error.empty() && scratchArg && !c.bins.python.empty(), "ARGS",
                   "usage: r6_evidence_build <record|after_products|configurations> --mg-evidence --python --source "
                   "--scratch [--midigenesis --studio-core] (" + c.bins.error + ")"))
        return rep.finish();
    const fs::path scratch = fs::absolute(fs::path(*scratchArg)) / mode;
    if (mode == "record") {
        record(c, scratch);
    } else if (mode == "after_products") {
        afterProducts(c, scratch);
    } else if (mode == "configurations") {
        if (rep.check(!c.bins.midigenesis.empty() && !c.bins.studioCore.empty(), "ARGS", "configurations needs the CLIs"))
            configurations(c, scratch);
    } else {
        rep.check(false, "ARGS", "unknown mode " + mode);
    }
    const int code = rep.finish();
    mgtest::cleanupTemp(scratch);
    return code;
}
