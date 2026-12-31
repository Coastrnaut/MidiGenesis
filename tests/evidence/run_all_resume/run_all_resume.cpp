// MG-4536 (specs/4536-mg-4536-runall-resume-rerun-all): a `mg_evidence run-all --rerun-all` stopped after its first
// entry finished is resumed with `--resume`: the finished entry is reused with every file unchanged, only the others
// run, and the summary still says rerun_all true. A resume that cannot read the stopped run's choice from plan.json is
// refused (exit 7) and changes nothing; a registry change keeps MG-971's behaviour (every stage runs again). Planted
// three-entry root only (tests/r6/hb, E81, E82, E83); mg_evidence runs as a subprocess; offline, no provider.
// Mode `kind` is MG-5366 (specs/5366-mg-5366-resume-keeps-run-folders): a `--dev-bin` resume of a registered run's folder,
// or of one whose kind can't be told, is refused and changes no file; a resume with the run's own programs works as before.
// Mode `registered` is MG-5367 (specs/5367-mg-5367-bin-root-resume-dev): a `--bin-root` resume of a folder that holds results of
// a development run is refused and changes no file; a stopped registered run goes on as before.
//   mg_core_tests run_all_resume rerun_all|kind|registered --mg-evidence EXE --midigenesis EXE --studio-core EXE --python EXE --source DIR
#include "files.h"
#include "journal_common.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <memory>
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

// ---- MG-5366 ----

void put(const fs::path& f, const std::string& text) {
    std::error_code ec;
    fs::create_directories(f.parent_path(), ec);
    mgh::writeBytes(f, text);
}

std::string joined(const Strings& lines) {
    std::string s;
    for (const auto& l : lines) s += l + "\n";
    return s;
}

bool planStart(const std::string& line) { return contains(line, R"("event":"start")") && contains(line, R"("stage":"plan")"); }

// The journal as it was before MG-5366: no kind in the record `start plan`, its checksum worked out again.
std::string withoutKind(const std::string& journalText) {
    Strings out;
    for (std::string l : journal::lines(journalText)) {
        for (const std::string mode : {R"("mode":"registered",)", R"("mode":"dev",)"}) {
            const auto at = l.find(mode);
            if (!planStart(l) || at == std::string::npos) continue;
            l.erase(at, mode.size());
            const std::string key = R"("checksum":")";
            const auto c = l.find(key);
            if (c == std::string::npos) continue;
            std::string bare = l;
            bare.erase(c, key.size() + 64 + 2);  // the name, the value, its closing quote and the comma
            l.replace(c + key.size(), 64, mgh::sha256Hex(bare));
        }
        out.push_back(l);
    }
    return joined(out);
}

// A copy of a finished run, cut to "stopped after E81": the journal ends with E81's `done` record, E-82 holds only the
// running state that says `mode`, and a leftover that a resume would remove. The summary stays.
fs::path cut(const fs::path& finished, const fs::path& parent, const std::string& mode, bool older) {
    const fs::path to = parent / "run";
    copyTree(finished, to);
    Strings kept;
    for (const auto& l : journal::lines(hb::readText(to / "journal.jsonl"))) {
        kept.push_back(l);
        if (contains(l, R"("event":"done")") && contains(l, R"("stage":"E81")")) break;
    }
    mgh::writeBytes(to / "journal.jsonl", older ? withoutKind(joined(kept)) : joined(kept));
    std::error_code ec;
    fs::remove_all(to / "E-82", ec);
    fs::remove(to / "bundle.zip", ec);
    fs::remove(to / "bundle-manifest.json", ec);
    put(to / "E-82" / ".mg-run" / "state.json", R"({"mode": ")" + mode + "\"}\n");
    put(to / "E-82" / "left.tmp", "planted leftover");
    return to;
}

// One planted root with a finished registered and a finished development run of E81 and E82.
struct Finished {
    std::unique_ptr<hb::PipelineRoot> root;
    fs::path reg, dev;
    bool ok = false;
};

Finished finishedRuns(mgh::Report& rep, const hb::Bins& bins, const std::string& id) {
    hb::PlantOptions opt;
    opt.evidenceBuild = true;
    Finished f;
    f.root = std::make_unique<hb::PipelineRoot>(bins, std::vector<std::string>{"E81", "E82"}, hb::Deps{}, opt);
    const auto& p = *f.root;
    if (!rep.check(p.ok(), id, "planted root: " + p.error())) return f;
    f.reg = p.tmp() / "registered" / "run";
    f.dev = p.tmp() / "dev" / "run";
    const auto a = p.run({"run-all", "--bin-root", p.binRoot().string(), "--out", f.reg.string()});
    const auto b = p.run(journal::runArgs(p, f.dev));
    const bool regOk = rep.check(a.code() == 0 && a.str("outcome") == "complete" && a.str("mode") == "registered", id,
                                 "registered run: " + a.brief());
    const bool devOk = rep.check(b.code() == 0 && b.str("outcome") == "complete" && b.str("mode") == "dev", id,
                                 "development run: " + b.brief());
    f.ok = regOk && devOk;
    return f;
}

// A resume with the frozen programs (`registered`) or the development ones (`dev`).
hb::EvidenceRun resumeAs(const hb::PipelineRoot& p, const fs::path& f, const std::string& mode, const Strings& extra = {}) {
    if (mode != "registered") return journal::resume(p, f, extra);
    Strings args = {"run-all", "--bin-root", p.binRoot().string(), "--resume", f.string()};
    args.insert(args.end(), extra.begin(), extra.end());
    return p.run(args);
}

// Refused with exit 7, every one of `files` named, nothing changed.
void checkRefused(mgh::Report& rep, const hb::PipelineRoot& p, const std::string& name, const fs::path& f, const std::string& mode,
                  const Strings& files, const char* idAnswer, const char* idFiles) {
    const auto before = hb::digest(f);
    const auto r = resumeAs(p, f, mode, {"--json"});
    const std::string text = r.r.out + r.r.err;
    rep.check(r.code() == 7 && contains(text, "evidence.refused.resume_mode"), idAnswer, name + ": not refused: " + r.brief());
    for (const auto& file : files) rep.check(contains(text, file), idAnswer, name + ": " + file + " isn't named: " + r.brief());
    rep.check(!before.empty() && hb::digest(f) == before, idFiles, name + ": a file was changed, added or removed");
}

// The run's own kind of programs: E81 kept unchanged, E82 run again, the summary says the kind.
void checkGoesOn(mgh::Report& rep, const hb::PipelineRoot& p, const std::string& name, const fs::path& f, const std::string& mode,
                 const char* id) {
    const auto before = hb::digest(f / "E-81");
    const auto r = resumeAs(p, f, mode);
    const auto rec = journal::resumeDoc(f);
    rep.check(r.code() == 0 && r.str("outcome") == "complete" && r.str("mode") == mode, id, name + ": " + r.brief());
    rep.check(has(hb::strings(rec.find("reused")), "E81") && has(hb::strings(rec.find("rerun")), "E82") && !before.empty() &&
                  hb::digest(f / "E-81") == before,
              id, name + ": reused " + hb::text(rec.find("reused")) + " rerun " + hb::text(rec.find("rerun")));
    rep.check(hb::text(readJson(f / "summary.json").find("mode")) == mode, id, name + ": the summary's mode");
}

void kind(mgh::Report& rep, const hb::Bins& bins) {
    const Finished runs = finishedRuns(rep, bins, "RRK-000");
    if (!runs.ok) return;
    const auto& p = *runs.root;
    const fs::path &reg = runs.reg, &dev = runs.dev;

    // the first record of a new run says its kind
    for (const auto& [folder, mode] : {std::pair{reg, std::string("registered")}, std::pair{dev, std::string("dev")}}) {
        const auto lines = journal::lines(hb::readText(folder / "journal.jsonl"));
        const std::string first = lines.empty() ? std::string() : lines.front();
        rep.check(planStart(first) && contains(first, R"("mode":")" + mode + "\""), "RRK-010",
                  mode + " run, first journal record: " + first);
    }

    // refused with exit 7, the file named, nothing changed
    const auto refused = [&](const std::string& name, const fs::path& f, const std::string& file, const char* idAnswer, const char* idFiles) {
        checkRefused(rep, p, name, f, "dev", {file}, idAnswer, idFiles);
    };
    std::error_code ec;
    refused("stopped", cut(reg, p.tmp() / "r-new", "registered", false), "journal.jsonl", "RRK-001", "RRK-002");
    refused("stopped, older", cut(reg, p.tmp() / "r-old", "registered", true), "summary.json", "RRK-001", "RRK-002");
    {
        const fs::path f = cut(reg, p.tmp() / "r-old-results", "registered", true);
        fs::remove(f / "summary.json", ec);
        fs::remove(f / "selfcheck.json", ec);
        refused("stopped, older, no summary", f, "E-81/", "RRK-001", "RRK-002");
    }
    {
        const fs::path f = p.tmp() / "r-finished" / "run";
        copyTree(reg, f);
        refused("finished", f, "journal.jsonl", "RRK-001", "RRK-002");
    }
    refused("mixed", cut(dev, p.tmp() / "r-mixed", "registered", false), "E-82/.mg-run/state.json", "RRK-001", "RRK-002");

    // the kind can't be told
    {
        const fs::path f = cut(dev, p.tmp() / "u-log", "dry", true);
        fs::remove_all(f / "E-82", ec);
        put(f / "E-82" / "runner.log", "stopped\n");
        // the same with a kind in a record whose checksum is wrong: it doesn't count
        const fs::path g = p.tmp() / "u-damaged" / "run";
        copyTree(f, g);
        std::string text = hb::readText(g / "journal.jsonl");
        const std::string from = R"("event":"start",)";
        const auto at = text.find(from);
        if (at != std::string::npos) text.replace(at, from.size(), from + R"("mode":"dev",)");
        mgh::writeBytes(g / "journal.jsonl", text);
        refused("unknown entry", f, "E-82", "RRK-003", "RRK-004");
        rep.check(at != std::string::npos, "RRK-000", "the damaged record was planted");
        refused("kind in a damaged record", g, "E-82", "RRK-003", "RRK-004");
    }
    {
        const fs::path f = cut(dev, p.tmp() / "u-summary", "dry", true);
        mgh::writeBytes(f / "summary.json", "{not json");
        refused("unreadable summary", f, "summary.json", "RRK-003", "RRK-004");
    }
    {
        // one file of the entry says development, another can't be read: not enough, as in MG-5356
        const fs::path f = cut(dev, p.tmp() / "u-result", "dry", true);
        put(f / "E-82" / "result.json", "{\"mode\": \"regis");
        refused("unreadable result beside a development mark", f, "E-82/result.json", "RRK-003", "RRK-004");
    }

    // the run's own kind of programs: E81 kept unchanged, E82 run again, the summary says the kind
    const auto goesOn = [&](const std::string& name, const fs::path& f, const std::string& mode, const char* id) {
        checkGoesOn(rep, p, name, f, mode, id);
    };
    goesOn("registered", cut(reg, p.tmp() / "o-reg", "registered", false), "registered", "RRK-020");
    goesOn("development", cut(dev, p.tmp() / "o-dev", "dry", false), "dev", "RRK-021");
    goesOn("development, older", cut(dev, p.tmp() / "o-dev-old", "dry", true), "dev", "RRK-022");
    {
        const fs::path f = cut(dev, p.tmp() / "o-dev-damaged", "dry", false);
        fs::remove_all(f / "E-82" / ".mg-run", ec);
        put(f / "E-82" / "result.json", "{\"mode\": \"dr");
        goesOn("development, damaged result", f, "dev", "RRK-024");
    }
    // nothing to lose: no entry's files and no summary, only the journal's plan records
    {
        const fs::path f = p.tmp() / "o-empty" / "run";
        Strings two;
        for (const auto& l : journal::lines(hb::readText(dev / "journal.jsonl")))
            if (contains(l, R"("stage":"plan")")) two.push_back(l);
        put(f / "journal.jsonl", withoutKind(joined(two)));
        put(f / "plan.json", hb::readText(dev / "plan.json"));
        fs::create_directories(f / "E-81", ec);  // an empty entry folder doesn't count
        const auto r = journal::resume(p, f);
        rep.check(r.code() == 0 && r.str("outcome") == "complete", "RRK-023", "no entry's files, no kind: " + r.brief());
    }
}

// ---- MG-5367 ----

void registered(mgh::Report& rep, const hb::Bins& bins) {
    const Finished runs = finishedRuns(rep, bins, "RRR-000");
    if (!runs.ok) return;
    const auto& p = *runs.root;
    const fs::path &reg = runs.reg, &dev = runs.dev;
    std::error_code ec;

    // a development run's folder isn't resumed with the frozen programs
    const auto refused = [&](const std::string& name, const fs::path& f, const std::string& file) {
        checkRefused(rep, p, name, f, "registered", {file}, "RRR-001", "RRR-002");
    };
    refused("stopped", cut(dev, p.tmp() / "d-new", "dry", false), "journal.jsonl");
    refused("stopped, older", cut(dev, p.tmp() / "d-old", "dry", true), "summary.json");
    {
        const fs::path f = cut(dev, p.tmp() / "d-old-results", "dry", true);
        fs::remove(f / "summary.json", ec);
        fs::remove(f / "selfcheck.json", ec);
        refused("stopped, older, no summary", f, "E-81/");
    }
    {
        const fs::path f = p.tmp() / "d-finished" / "run";
        copyTree(dev, f);
        refused("finished", f, "journal.jsonl");
    }

    // results of both kinds: neither resume goes on, and both name one file of each kind
    for (const std::string with : {"registered", "dev"})
        checkRefused(rep, p, "mixed, resumed as " + with, cut(dev, p.tmp() / ("mixed-" + with), "registered", false), with,
                     {"journal.jsonl", "E-82/.mg-run/state.json", "Start a new run folder"}, "RRR-003", "RRR-004");

    // a stopped registered run goes on
    checkGoesOn(rep, p, "registered", cut(reg, p.tmp() / "o-new", "registered", false), "registered", "RRR-020");
    checkGoesOn(rep, p, "registered, older", cut(reg, p.tmp() / "o-old", "registered", true), "registered", "RRR-020");
    {
        const fs::path f = cut(reg, p.tmp() / "o-log", "registered", true);
        fs::remove_all(f / "E-82", ec);
        put(f / "E-82" / "runner.log", "stopped\n");
        checkGoesOn(rep, p, "registered, older, only a log", f, "registered", "RRR-021");
    }
    {
        const fs::path f = cut(reg, p.tmp() / "o-selfcheck", "registered", false);
        std::string text = hb::readText(f / "selfcheck.json");
        const std::string from = R"("mode": "registered")";
        const auto at = text.find(from);
        rep.check(at != std::string::npos, "RRR-000", "selfcheck.json of the registered run has no mode");
        if (at != std::string::npos) text.replace(at, from.size(), R"("mode": "dev")");
        mgh::writeBytes(f / "selfcheck.json", text);
        checkGoesOn(rep, p, "registered, self-check run later", f, "registered", "RRR-022");
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(run_all_resume, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    mgh::Report rep("run_all_resume_" + mode);
    const hb::Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.studioCore.empty() && !bins.python.empty(), "RRA-900",
                   "usage: run_all_resume rerun_all|kind|registered --mg-evidence --midigenesis --studio-core --python --source (" + bins.error + ")"))
        return rep.finish();
    try {
        if (mode == "rerun_all") rerunAll(rep, bins);
        else if (mode == "kind") kind(rep, bins);
        else if (mode == "registered") registered(rep, bins);
        else rep.check(false, "RRA-901", "unknown mode " + mode);
    } catch (const std::exception& e) {
        rep.check(false, "RRA-902", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
