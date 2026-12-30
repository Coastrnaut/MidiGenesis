// MG-5368 (specs/5368-mg-5368-kill-and-resume): a `mg_evidence run-all` is ended by force at every point that the program
// names, and resumed. No finished entry is lost or started again, and the content is that of a run that was never stopped.
// A small made-up run of two entries in a temporary folder. The entries are a stand-in: this program itself, in the mode
// `entry`, which writes the same made-up result every time and notes each of its starts outside the run folder.
// Offline; no window program, no Python, no provider. The checks RSP-... are listed in contracts/run-all-stops.md.
//   mg_core_tests run_all_stops between|record|file --mg-evidence EXE --midigenesis EXE --source DIR --stand-in EXE
//   mg_core_tests run_all_stops entry <list of starts> <entry that waits, or -> <pause file, or -> run --entry E.. --out DIR ...
#include "files.h"
#include "journal_common.h"
#include "mg_temp_root.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <thread>

namespace {

namespace fs = std::filesystem;
using Strings = std::vector<std::string>;
const Strings kEntries = {"E81", "E82"};
const Strings kStages = {"plan", "E81", "E82", "summary", "bundle"};
const Strings kFilePoints = {"atomic:plan.json",    "atomic:selfcheck-probe.json", "atomic:selfcheck.json",       "atomic:summary.json",
                             "atomic:bundle.zip",   "atomic:bundle-manifest.json", "bundle:mid"};

bool has(const Strings& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
bool contains(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }
bool isRecordPoint(const std::string& label) { return journal::startsWith(label, "start:") || journal::startsWith(label, "done:"); }
fs::path entryFolder(const fs::path& run, const std::string& id) { return run / ("E-" + id.substr(1)); }

std::string shown(const Strings& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : " ") + x;
    return "[" + s + "]";
}

void append(const fs::path& file, const std::string& text) {
    std::ofstream f(file, std::ios::binary | std::ios::app);
    f << text;
}

// ---- the stand-in entry ----

int standIn(int argc, char** argv) {
    const std::string id = hb::option(argc, argv, "--entry").value_or(""), out = hb::option(argc, argv, "--out").value_or("");
    if (argc < 5 || id.empty() || out.empty()) return 2;
    const fs::path folder = out;
    append(argv[2], id + "\n");
    mgh::writeBytes(folder / ".mg-run" / "state.json", "{\"mode\": \"dry\"}\n");
    if (id == argv[3]) {  // stopped while it works: half a result, then it waits for its end
        mgh::writeBytes(folder / "result.json", "{\"mode\": \"dr");
        mgh::writeBytes(folder / "half.txt", "only a stopped entry has this file\n");
        append(argv[4], "PAUSED 1 working:" + id + "\n");
        std::this_thread::sleep_for(std::chrono::seconds(60));
        return 1;
    }
    mgh::writeBytes(folder / "attempts.jsonl", "{\"kind\": \"attempt\", \"seq\": 1}\n");
    mgh::writeBytes(folder / "deviations.md", "none\n");
    mgh::writeBytes(folder / "manifest.json", "{\"mode\": \"dry\", \"songs\": 0}\n");
    mgh::writeBytes(folder / "result.json",
                    "{\"entry\": \"" + id + "\", \"exclusions\": 0, \"mode\": \"dry\", \"outcome\": \"null\", \"weight\": \"check\"}\n");
    return 0;
}

// Is the checksum in a journal record that of the record without it?
bool checksumHolds(const std::string& line) {
    const std::string key = R"("checksum":")";
    const auto at = line.find(key);
    if (at == std::string::npos) return false;
    std::string bare = line;
    bare.erase(at, key.size() + 64 + 2);  // the name, the value, its closing quote and the comma
    return line.substr(at + key.size(), 64) == mgh::sha256Hex(bare);
}

using Files = std::map<std::string, std::string>;  // name in the run folder -> sha256

Files filesOf(const fs::path& run, const std::string& id) {
    const std::string folder = entryFolder(run, id).filename().string() + "/";
    Files out;
    for (const auto& [file, sum] : hb::digest(run))
        if (journal::startsWith(file, folder)) out[file] = sum;
    return out;
}

// ---- the made-up run ----

// A run folder and the list of starts beside it.
struct Run {
    fs::path folder, starts;
};

class Lab {
public:
    Lab(mgh::Report& rep, const hb::Bins& bins, std::string standIn)
        : rep_(rep), bins_(bins), standIn_(std::move(standIn)), root_(bins_, kEntries, {{"E82", {"E81"}}}, options()) {
        if (!rep_.check(root_.ok(), "RSP-000", "made-up root: " + root_.error())) return;
        dev_ = root_.tmp() / "dev";
        std::error_code tempError;  // a stopped run leaves its own temporary folder; it goes with this one
        fs::create_directories(root_.tmp() / "temp", tempError);
        for (const char* name : {"TEMP", "TMP", "TMPDIR"}) mgtest::setEnvironmentPath(name, root_.tmp() / "temp");
        const fs::path studio = dev_ / hb::exeName("midigenesis", bins_.midigenesis);
        std::error_code ec;
        fs::create_directories(dev_, ec);
        fs::copy_file(bins_.midigenesis, studio, ec);
        probe_ = mgh::canonical(hb::jarray({studio.string(), "--version", "--json"}));

        // the uninterrupted run: its points, its journal and its content
        whole_ = make("whole");
        const fs::path marker = root_.tmp() / "points.txt";
        const auto r = start({"--out", whole_.folder.string(), "--test-pause-file", marker.string(), "--test-pause-at", "0"}, whole_);
        for (const auto& l : journal::lines(hb::readText(marker)))
            if (const auto space = l.find(' '); space != std::string::npos) points.push_back(l.substr(space + 1));
        records_ = journal::lines(hb::readText(whole_.folder / "journal.jsonl"));
        content_ = hb::contentRoot(whole_.folder);
        if (!rep_.check(r.code() == 0 && r.str("outcome") == "complete" && content_ && startsOf(whole_) == kEntries, "RSP-000",
                        "uninterrupted run: " + r.brief() + " starts " + shown(startsOf(whole_))))
            return;
        std::size_t before = 0;
        for (const auto& p : points) before += isRecordPoint(p);
        bool all = true;
        for (const auto& s : kStages) all = all && has(points, "start:" + s) && has(points, "done:" + s);
        for (const auto& p : kFilePoints) all = all && has(points, p);
        ok = rep_.check(all && before == records_.size(), "RSP-001",
                        "points " + shown(points) + ", journal records " + std::to_string(records_.size()));
    }

    bool ok = false;
    Strings points;

    // A new run that is ended by force at point `at` (counted from 1). Two stops at one point share no file.
    std::optional<Run> stoppedAt(std::size_t at) {
        const std::string name = "p" + std::to_string(at) + "-" + std::to_string(++stops_);
        const Run run = make(name);
        const fs::path pause = root_.tmp() / (name + "-pause.txt");
        const auto cmd = command({"--out", run.folder.string(), "--test-pause-file", pause.string(), "--test-pause-at", std::to_string(at)}, run);
        if (!killed(cmd, pause, points[at - 1])) return std::nullopt;
        return run;
    }

    // A run that is ended by force while entry `id` works.
    std::optional<Run> stoppedInEntry(const std::string& id) {
        const Run run = make("working");
        const fs::path pause = root_.tmp() / "working-pause.txt";
        if (!killed(command({"--out", run.folder.string()}, run, id, pause), pause, "working:" + id)) return std::nullopt;
        return run;
    }

    // A resume of `run` that is ended by force at its first point, which must be `label`.
    bool stopResume(const Run& run, const std::string& label) {
        const fs::path pause = root_.tmp() / "resume-pause.txt";
        return killed(command({"--resume", run.folder.string(), "--test-pause-file", pause.string(), "--test-pause-at", "1"}, run), pause, label);
    }

    // The first half of the record that the journal of `run` would have got next.
    void addHalfRecord(const Run& run) {
        const auto n = journal::lines(hb::readText(run.folder / "journal.jsonl")).size();
        if (!rep_.check(n < records_.size(), "RSP-002", "no next record after " + std::to_string(n))) return;
        append(run.folder / "journal.jsonl", records_[n].substr(0, records_[n].size() / 2));
    }

    // The next record whole, but with a wrong checksum.
    void addWrongRecord(const Run& run) {
        const auto n = journal::lines(hb::readText(run.folder / "journal.jsonl")).size();
        const std::string key = R"("checksum":")";
        std::string line = n < records_.size() ? records_[n] : std::string();
        const auto at = line.find(key);
        if (!rep_.check(at != std::string::npos && checksumHolds(line), "RSP-014", "no next record with a right checksum: " + line)) return;
        char& digit = line[at + key.size()];
        digit = digit == '0' ? '1' : '0';
        append(run.folder / "journal.jsonl", line + "\n");
    }

    hb::EvidenceRun resume(const Run& run, bool json = false) {
        Strings a = {"--resume", run.folder.string()};
        if (json) a.push_back("--json");
        return start(a, run);
    }

    // Resumes `run` and compares: RSP-003 to RSP-008.
    void resumeAndCompare(const std::string& name, const Run& run) {
        const Strings finished = finishedStages(run), startsBefore = startsOf(run);
        const auto filesBefore = hb::digest(run.folder);
        std::map<std::string, Files> entriesBefore;
        for (const auto& id : kEntries) entriesBefore[id] = filesOf(run.folder, id);
        if (!journal::pathExists(run.folder / "plan.json")) {  // stopped before the plan: refused, and nothing was lost
            const auto r = resume(run, true);
            rep_.check(r.code() == 7 && contains(r.r.out + r.r.err, "evidence.refused.plan_unreadable") &&
                           hb::digest(run.folder) == filesBefore && finished.empty() && startsOf(run).empty(),
                       "RSP-003", name + ": no plan yet, not refused or something changed: " + r.brief());
            return;
        }
        const auto r = resume(run);
        rep_.check(r.code() == 0 && r.str("outcome") == "complete", "RSP-003", name + ": " + r.brief());
        rep_.check(hb::contentRoot(run.folder) == content_, "RSP-004", name + ": the content differs from the uninterrupted run's");
        const Strings startsAfter = startsOf(run);
        for (const auto& id : kEntries) {
            const auto was = std::count(startsBefore.begin(), startsBefore.end(), id), is = std::count(startsAfter.begin(), startsAfter.end(), id);
            const bool done = has(finished, id);
            rep_.check(is == was + (done ? 0 : 1), "RSP-005",
                       name + ": " + id + (done ? " had finished" : " hadn't finished") + ", starts before " + std::to_string(was) +
                           ", after " + std::to_string(is));
            if (done) rep_.check(filesOf(run.folder, id) == entriesBefore[id], "RSP-006", name + ": a file of " + id + " changed");
        }
        const auto rec = journal::resumeDoc(run.folder);
        rep_.check(hb::strings(rec.find("reused")) == finished, "RSP-007",
                   name + ": taken over " + hb::text(rec.find("reused")) + shown(hb::strings(rec.find("reused"))) + ", finished " + shown(finished));
        bool leftover = false;
        for (const auto& [file, sum] : hb::digest(run.folder)) leftover = leftover || file.ends_with(".tmp");
        rep_.check(!leftover, "RSP-008", name + ": a temporary file is left");
    }

    Strings startsOf(const Run& run) const {
        std::error_code ec;
        return fs::exists(run.starts, ec) ? journal::lines(hb::readText(run.starts)) : Strings{};
    }
    const std::optional<std::string>& content() const { return content_; }

private:
    static hb::PlantOptions options() {
        hb::PlantOptions o;
        o.bins = false;  // only development programs, copied by hand: `midigenesis` alone
        return o;
    }

    Run make(const std::string& name) const { return {root_.tmp() / name / "run", root_.tmp() / (name + "-starts.txt")}; }

    Strings command(Strings args, const Run& run, const std::string& waits = "-", const fs::path& pause = "-") const {
        args.insert(args.begin(), "run-all");
        args.insert(args.end(), {"--dev-bin", dev_.string(), "--test-probe-cmd", probe_, "--test-runner",
                                 mgh::canonical(hb::jarray({standIn_, "run_all_stops", "entry", run.starts.string(), waits, pause.string()}))});
        return hb::evidenceCommand(bins_, args, root_.root());
    }

    hb::EvidenceRun start(const Strings& args, const Run& run) const {
        const auto cmd = command(args, run);
        mgh::RunSpec spec;
        spec.program = cmd.front();
        spec.args.assign(cmd.begin() + 1, cmd.end());
        spec.workingDir = root_.tmp().string();
        spec.timeoutSeconds = 300;
        return hb::runJson(spec);
    }

    bool killed(const Strings& cmd, const fs::path& pause, const std::string& want) {
        const auto k = hb::startPausedAndKill(cmd, root_.tmp(), pause, 120.0);
        return rep_.check(k.killed && k.label && *k.label == want, "RSP-002",
                          "stopped at " + k.label.value_or("(nothing)") + ", wanted " + want + " " + k.error);
    }

    // The stages with a whole `done` record whose checksum is right, in the journal's order.
    static Strings finishedStages(const Run& run) {
        const std::string text = hb::readText(run.folder / "journal.jsonl");
        Strings out;
        for (const auto& line : journal::lines(text.substr(0, text.rfind('\n') + 1))) {
            if (!checksumHolds(line)) continue;
            const auto doc = mgh::parseJson(line);
            if (hb::text(doc.find("event")) == "done") out.push_back(hb::text(doc.find("stage")));
        }
        return out;
    }

    mgh::Report& rep_;
    hb::Bins bins_;
    std::string standIn_, probe_;
    hb::PipelineRoot root_;
    fs::path dev_;
    Run whole_;
    Strings records_;
    std::optional<std::string> content_;
    int stops_ = 0;  // calls of stoppedAt so far
};

// ---- the three tests ----

std::size_t pointAt(const Lab& lab, const std::string& label) {
    return static_cast<std::size_t>(std::find(lab.points.begin(), lab.points.end(), label) - lab.points.begin()) + 1;
}

// Stopped right before each journal record.
void between(mgh::Report& rep, Lab& lab) {
    for (std::size_t i = 0; i < lab.points.size(); ++i) {
        if (!isRecordPoint(lab.points[i])) continue;
        if (const auto run = lab.stoppedAt(i + 1)) lab.resumeAndCompare("before " + lab.points[i], *run);
    }
    // a file of the finished E81 was changed after the stop: here a second start is right, and the count shows it
    const auto run = lab.stoppedAt(pointAt(lab, "done:E82"));
    if (!run) return;
    const auto before = lab.startsOf(*run);
    append(run->folder / "E-81" / "deviations.md", "changed\n");
    const Files changed = filesOf(run->folder, "E81");
    const auto r = lab.resume(*run);
    const auto rec = journal::resumeDoc(run->folder);
    const auto* first = rec.find("first_rerun");
    rep.check(before == kEntries && lab.startsOf(*run) == Strings{"E81", "E82", "E81", "E82"}, "RSP-009",
              "changed file: starts before " + shown(before) + ", after " + shown(lab.startsOf(*run)));
    rep.check(r.code() == 0 && first && hb::text(first->find("stage")) == "E81" &&
                  contains(hb::text(first->find("reason")), "E-81/deviations.md") && hb::contentRoot(run->folder) == lab.content(),
              "RSP-009", "changed file: " + r.brief() + " reason " + (first ? hb::text(first->find("reason")) : "(none)"));
    // so the comparison of RSP-006 can fail
    rep.check(filesOf(run->folder, "E81") != changed, "RSP-009", "changed file: E81's files are the same after its second start");
}

// Stopped inside each journal record: half of it is there.
void inRecord(mgh::Report& rep, Lab& lab) {
    for (std::size_t i = 0; i < lab.points.size(); ++i) {
        if (!isRecordPoint(lab.points[i])) continue;
        const auto run = lab.stoppedAt(i + 1);
        if (!run) continue;
        const std::string name = "in the record " + lab.points[i];
        const auto whole = journal::lines(hb::readText(run->folder / "journal.jsonl")).size();
        lab.addHalfRecord(*run);
        const bool planned = journal::pathExists(run->folder / "plan.json");
        lab.resumeAndCompare(name, *run);
        if (!planned) continue;
        const auto rec = journal::resumeDoc(run->folder);
        const auto* torn = rec.find("torn");
        rep.check(torn && hb::text(torn->find("line")) == std::to_string(whole + 1) &&
                      contains(hb::readText(run->folder / "run.log"), "torn last journal record"),
                  "RSP-010", name + ": the half record isn't named, torn line " + (torn ? hb::text(torn->find("line")) : "(none)"));
    }
    // E81's end is there as a whole line, but its checksum is wrong: it doesn't count
    const auto run = lab.stoppedAt(pointAt(lab, "done:E81"));
    if (!run) return;
    lab.addWrongRecord(*run);
    lab.resumeAndCompare("E81's end with a wrong checksum", *run);
    const auto rec = journal::resumeDoc(run->folder);
    const auto* torn = rec.find("torn");
    rep.check(torn && hb::text(torn->find("reason")) == "checksum or JSON", "RSP-014",
              "wrong checksum: torn reason " + (torn ? hb::text(torn->find("reason")) : "(none)"));
}

// A zip has its end record; every other file here is JSON.
bool isWhole(const fs::path& file) {
    const std::string bytes = hb::readText(file);
    if (file.extension() == ".zip") return contains(bytes, std::string("PK\x05\x06", 4));
    try {
        mgh::parseJson(bytes);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// Stopped inside each file that is written in one step, while packing, while an entry works, and in a resume.
void inFile(mgh::Report& rep, Lab& lab) {
    const std::string atomic = "atomic:";
    for (std::size_t i = 0; i < lab.points.size(); ++i) {
        const std::string label = lab.points[i];
        if (isRecordPoint(label)) continue;
        const auto run = lab.stoppedAt(i + 1);
        if (!run) continue;
        const bool file = journal::startsWith(label, atomic);
        const std::string target = file ? label.substr(atomic.size()) : std::string(), temporary = "." + target + ".tmp";
        if (file)
            rep.check((!journal::pathExists(run->folder / target) || isWhole(run->folder / target)) && journal::pathExists(run->folder / temporary),
                      "RSP-011", label + ": half a file, or no temporary file");
        const bool planned = journal::pathExists(run->folder / "plan.json");
        lab.resumeAndCompare("in " + label, *run);
        if (file && planned)
            rep.check(has(hb::strings(journal::resumeDoc(run->folder).find("removed")), temporary), "RSP-012",
                      label + ": the temporary file isn't listed as removed");
    }
    if (const auto run = lab.stoppedInEntry("E82")) {
        lab.resumeAndCompare("while E82 works", *run);
        rep.check(has(hb::strings(journal::resumeDoc(run->folder).find("removed")), "E-82/") &&
                      !journal::pathExists(run->folder / "E-82" / "half.txt"),
                  "RSP-013", "while E82 works: its folder isn't listed as removed, or a file of the stopped start is left");
    }
    if (const auto run = lab.stoppedAt(pointAt(lab, "start:E82"))) {
        lab.addHalfRecord(*run);
        if (lab.stopResume(*run, "atomic:journal.jsonl")) lab.resumeAndCompare("in a resume that repairs the journal", *run);
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(run_all_stops, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "entry") return standIn(argc, argv);
    mgh::Report rep("run_all_stops_" + mode);
    hb::Bins bins = hb::parseBins(argc, argv);
    bins.python = "python-is-never-started";
    const std::string standInProgram = hb::option(argc, argv, "--stand-in").value_or("");
    if (!rep.check(bins.error.empty() && !bins.midigenesis.empty() && !standInProgram.empty() && (mode == "between" || mode == "record" || mode == "file"),
                   "RSP-000", "usage: run_all_stops between|record|file --mg-evidence --midigenesis --source --stand-in " + bins.error))
        return rep.finish();
    try {
        Lab lab(rep, bins, standInProgram);
        if (lab.ok) {
            if (mode == "between") between(rep, lab);
            else if (mode == "record") inRecord(rep, lab);
            else inFile(rep, lab);
        }
    } catch (const std::exception& e) {
        rep.check(false, "RSP-000", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
