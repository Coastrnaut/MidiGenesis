// MG-4536 (specs/4536-mg-4536-runall-resume-rerun-all): a `mg_evidence run-all --rerun-all` stopped after its first
// entry finished is resumed with `--resume`: the finished entry is reused with every file unchanged, only the others
// run, and the summary still says rerun_all true. A resume that cannot read the stopped run's choice from plan.json is
// refused (exit 7) and changes nothing; a registry change keeps MG-971's behaviour (every stage runs again). Planted
// three-entry root only (tests/r6/hb, E81, E82, E83); mg_evidence runs as a subprocess; offline, no provider.
//   mg_core_tests run_all_resume rerun_all --mg-evidence EXE --midigenesis EXE --studio-core EXE --python EXE --source DIR
#include "files.h"
#include "journal_common.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <system_error>

namespace {

namespace fs = std::filesystem;
using Strings = std::vector<std::string>;
const Strings kStages = {"plan", "E81", "E82", "E83", "summary", "bundle"};

bool has(const Strings& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

void copyTree(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
}

mgh::JsonValue readJson(const fs::path& p) {
    try {
        return mgh::parseJson(hb::readText(p));
    } catch (const std::exception&) {
        return mgh::JsonValue();
    }
}

// "true", "false" or "(other)" for a boolean member.
std::string boolText(const mgh::JsonValue& doc, const std::string& key) {
    const auto* v = doc.find(key);
    if (!v || v->kind != mgh::JsonValue::Kind::Bool) return "(other)";
    return v->boolean ? "true" : "false";
}

// A run (with `--rerun-all` when `rerunAll`) stopped at the kill point right after E81's `done` record was written.
journal::Killed stopAfterFirst(const hb::PipelineRoot& p, const std::string& parent, bool rerunAll, mgh::Report& rep,
                               const std::string& id) {
    const fs::path refFolder = p.tmp() / (parent + "-ref") / "run";
    const fs::path marker = p.tmp() / (parent + "-ref-points.txt");
    auto a = journal::runArgs(p, refFolder);
    if (rerunAll) a.push_back("--rerun-all");
    a.insert(a.end(), {"--test-pause-file", marker.string(), "--test-pause-at", "0"});
    const auto ref = p.run(a);
    std::size_t at = 0;
    std::size_t n = 0;
    for (const auto& l : journal::lines(hb::readText(marker))) {
        if (l.empty() || !std::isdigit(static_cast<unsigned char>(l[0]))) continue;
        ++n;
        if (l.substr(l.find(' ') + 1) == "done:E81") at = n + 1;  // the next point: E81's record is written
    }
    rep.check(ref.code() == 0 && at > 0, id, "reference run and its done:E81 point: " + ref.brief());
    journal::Killed k;
    k.folder = p.tmp() / parent / "run";
    const fs::path pause = p.tmp() / (parent + "-pause.txt");
    auto b = journal::runArgs(p, k.folder);
    if (rerunAll) b.push_back("--rerun-all");
    b.insert(b.end(), {"--test-pause-file", pause.string(), "--test-pause-at", std::to_string(at)});
    const auto res = hb::startPausedAndKill(hb::evidenceCommand(p.bins(), b, p.root()), p.tmp(), pause, 300.0);
    k.label = res.label;
    k.error = res.error;
    rep.check(k.label.has_value(), id, "the run did not pause at point " + std::to_string(at) + ": " + k.error);
    return k;
}

void rerunAll(mgh::Report& rep, const hb::Bins& bins) {
    auto p = hb::three(bins);
    if (!rep.check(p->ok(), "RRA-000", "planted root: " + p->error())) return;
    // 1. a stopped --rerun-all run resumed: E81 reused unchanged, the rest run, rerun_all stays true
    const auto k = stopAfterFirst(*p, "full", true, rep, "RRA-000");
    if (!k.label) return;
    const fs::path e81 = k.folder / "E-81";
    const auto before = hb::digest(e81);
    const std::string planBefore = hb::readText(k.folder / "plan.json");
    rep.check(!before.empty() && contains(planBefore, "\"rerun_all\": true"), "RRA-000",
              "the stopped run holds E-81 files and a plan with rerun_all true");
    // a copy of the stopped folder for the refusal and registry cases below
    const fs::path stopped = p->tmp() / "stopped-copy";
    copyTree(k.folder, stopped);
    const auto r = journal::resume(*p, k.folder);
    const auto rec = journal::resumeDoc(k.folder);
    const Strings reused = hb::strings(rec.find("reused")), rerun = hb::strings(rec.find("rerun")),
                  removed = hb::strings(rec.find("removed"));
    rep.check(r.code() == 0 && r.str("outcome") == "complete", "RRA-001", "resume: " + r.brief());
    rep.check(has(reused, "E81") && !has(rerun, "E81") && !has(removed, "E-81/"), "RRA-002",
              "E81 reused, not run again, not removed: reused " + hb::text(rec.find("reused")) + " rerun " +
                  hb::text(rec.find("rerun")) + " removed " + hb::text(rec.find("removed")));
    rep.check(hb::digest(e81) == before, "RRA-003", "every E-81 file keeps its sha256 and none is added or missing");
    rep.check(has(rerun, "E82") && !has(reused, "E82"), "RRA-004", "the unfinished E82 runs: rerun " + hb::text(rec.find("rerun")));
    const auto summary = readJson(k.folder / "summary.json");
    rep.check(boolText(summary, "rerun_all") == "true", "RRA-005", "summary.json rerun_all: " + boolText(summary, "rerun_all"));
    rep.check(hb::readText(k.folder / "plan.json") == planBefore, "RRA-006", "plan.json bytes unchanged by the resume");

    // 2. an ordinary run stopped the same way: unchanged behaviour (FR-007)
    {
        const auto o = stopAfterFirst(*p, "plain", false, rep, "RRA-007");
        if (o.label) {
            const auto before2 = hb::digest(o.folder / "E-81");
            const auto r2 = journal::resume(*p, o.folder);
            const auto rec2 = journal::resumeDoc(o.folder);
            const auto sum2 = readJson(o.folder / "summary.json");
            rep.check(r2.code() == 0 && boolText(sum2, "rerun_all") == "false" && has(hb::strings(rec2.find("reused")), "E81") &&
                          hb::digest(o.folder / "E-81") == before2,
                      "RRA-007", "ordinary run resumed: rerun_all " + boolText(sum2, "rerun_all") + " reused " +
                                     hb::text(rec2.find("reused")) + " " + r2.brief());
        }
    }

    // 3. the stopped run's choice cannot be read: exit 7, nothing in the folder changes (FR-004)
    const std::vector<std::pair<std::string, std::string>> damages = {
        {"text", "yes"}, {"missing", ""}, {"notjson", "{not json"}};
    for (const auto& [name, how] : damages) {
        const fs::path f = p->tmp() / ("refused-" + name) / "run";
        copyTree(stopped, f);
        std::error_code ec;
        if (name == "missing") {
            fs::remove(f / "plan.json", ec);
        } else if (name == "text") {
            std::string plan = hb::readText(f / "plan.json");
            const std::string from = "\"rerun_all\": true";
            const auto pos = plan.find(from);
            if (pos != std::string::npos) plan.replace(pos, from.size(), "\"rerun_all\": \"yes\"");
            mgh::writeBytes(f / "plan.json", plan);
        } else {
            mgh::writeBytes(f / "plan.json", how);
        }
        mgh::writeBytes(f / "E-82" / "left.tmp", "planted leftover");  // a resume would remove it; a refusal must not
        const auto snap = hb::digest(f);
        const auto rr = journal::resume(*p, f, {"--json"});
        rep.check(rr.code() == 7 && contains(rr.r.out + rr.r.err, "evidence.refused.plan_unreadable") &&
                      contains(rr.r.out + rr.r.err, "plan.json"),
                  "RRA-008", name + ": refused with exit 7 and plan_unreadable naming plan.json: " + rr.brief());
        rep.check(hb::digest(f) == snap, "RRA-009", name + ": every file of the run folder unchanged, none added or removed");
    }

    // 4. a registry change since the stop keeps MG-971's behaviour: every stage runs again, exit 0 (FR-005)
    {
        const fs::path f = p->tmp() / "registry" / "run";
        copyTree(stopped, f);
        const fs::path reg = p->root() / "scripts/experiments/evidence_registry.json";
        const std::string saved = hb::readText(reg);
        std::string edited = saved;
        const std::string from = "\"depends_reason\": \"planted\"";
        const auto pos = edited.find(from);
        if (pos != std::string::npos) edited.replace(pos, from.size(), "\"depends_reason\": \"planted again\"");
        mgh::writeBytes(reg, edited);
        const auto rg = journal::resume(*p, f);
        mgh::writeBytes(reg, saved);
        const auto recg = journal::resumeDoc(f);
        const auto* first = recg.find("first_rerun");
        rep.check(pos != std::string::npos && rg.code() == 0 && hb::strings(recg.find("rerun")) == kStages &&
                      first && hb::text(first->find("stage")) == "plan",
                  "RRA-010", "registry change: " + rg.brief() + " rerun " + hb::text(recg.find("rerun")));
    }

    // 5. --resume with --rerun-all stays a usage error (FR-006)
    rep.check(journal::resume(*p, stopped, {"--rerun-all"}).code() == 2, "RRA-011", "--resume with --rerun-all: not exit 2");
}

}  // namespace

MG_TEST_MAIN_ARGS(run_all_resume, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    mgh::Report rep("run_all_resume_" + mode);
    const hb::Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.studioCore.empty() && !bins.python.empty(), "RRA-900",
                   "usage: run_all_resume rerun_all --mg-evidence --midigenesis --studio-core --python --source (" + bins.error + ")"))
        return rep.finish();
    try {
        if (mode == "rerun_all") rerunAll(rep, bins);
        else rep.check(false, "RRA-901", "unknown mode " + mode);
    } catch (const std::exception& e) {
        rep.check(false, "RRA-902", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
