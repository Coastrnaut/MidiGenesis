// MG-5271 (specs/5271-*): two files saved together. A child program ends itself after each step of the save; every state that the
// files can then be in (data-model.md) is looked at by a reading and by a writing command.
// Usage: mg5271_pair_check run <test program> <work folder>, or as the child: mg5271_pair_check stop <note|plan|project> <plan>
// <project>. Prints "mg5271_pair_check: OK".
#include "mg_test_main.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/plan_project_pair.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/record_append.h"

namespace fs = std::filesystem;
namespace pl = mg::platform;
using mg::PairStep;

namespace {

int failures = 0;
std::string at;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr, "FAIL %s: %s\n", at.c_str(), what.c_str());
}

std::string read(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return in ? std::string(std::istreambuf_iterator<char>(in), {}) : "(none)";
}
void write(const fs::path& p, const std::string& text) { std::ofstream(p, std::ios::binary) << text; }

const std::string kOldPlan = "old plan\n", kNewPlan = "new plan\n", kOldSong = "old song\n", kNewSong = "new song\nwith \"two\" lines";

struct Pair {
    fs::path plan, project;
    bool holds(const std::string& p, const std::string& s) const { return read(plan) == p && read(project) == s; }
    std::string now() const { return "the plan holds '" + read(plan) + "', the project '" + read(project) + "'"; }
    mg::PlanProjectFiles change(const std::string& p = kNewPlan, const std::string& s = kNewSong) const { return {plan, project, p, s}; }
    bool noteLeft() const { return fs::exists(mg::unfinishedSaveFile(project)); }
};

fs::path work;
std::string self;

Pair fresh(const std::string& name, bool old = true) {
    at = name;
    const fs::path folder = work / name;
    fs::create_directories(folder / "plans");
    const Pair p{folder / "plans" / "song.mgl", folder / "song.mgproj"};
    if (old) {
        write(p.plan, kOldPlan);
        write(p.project, kOldSong);
    }
    return p;
}

void stopAfter(const std::string& step, const Pair& p) {
    const auto r = pl::runBounded(self, {"mg5271_pair_check", "stop", step, mg::pathToUtf8(p.plan), mg::pathToUtf8(p.project)});
    check(r.exitCode == 9, "the child ends itself after the " + step + ": " + r.message + r.err);
}

// A writing command, and what it says.
std::string finishCode(const Pair& p) {
    const auto r = mg::finishUnfinishedSave(p.plan, p.project);
    check(r.ok(), r.ok() ? "" : r.error().message);
    return r.ok() ? r.value().code : r.error().code;
}

void stops() {
    for (const bool old : {true, false}) {
        const std::string plan0 = old ? kOldPlan : "(none)", song0 = old ? kOldSong : "(none)", tag = old ? "" : "_new_files";
        {
            const Pair p = fresh("after_note" + tag, old);
            stopAfter("note", p);
            check(p.holds(plan0, song0), p.now());
            check(!mg::unfinishedSave(p.plan, p.project).projectText, "nothing had begun, so nothing is waiting");
            check(finishCode(p).empty(), "nothing is said");
            check(p.holds(plan0, song0) && !p.noteLeft(), "as before, and the note is gone");
        }
        {
            const Pair p = fresh("after_plan" + tag, old);
            stopAfter("plan", p);
            check(p.holds(kNewPlan, song0), p.now());
            const auto waiting = mg::unfinishedSave(p.plan, p.project);
            check(waiting.projectText == kNewSong && waiting.news.code == "mgl.pair.unfinished", "a reading command gets the new project");
            check(p.holds(kNewPlan, song0) && p.noteLeft(), "a reading command writes nothing");
            check(finishCode(p) == "mgl.pair.finished", "a writing command says that it finished the save");
            check(p.holds(kNewPlan, kNewSong) && !p.noteLeft(), p.now());
            check(finishCode(p).empty(), "it is said once");
        }
        {
            const Pair p = fresh("after_project" + tag, old);
            stopAfter("project", p);
            check(p.holds(kNewPlan, kNewSong), p.now());
            check(!mg::unfinishedSave(p.plan, p.project).projectText, "all was done");
            check(finishCode(p).empty() && !p.noteLeft(), "the note goes without a word");
        }
    }
    {   // the next save tidies up, too
        const Pair p = fresh("next_save");
        stopAfter("plan", p);
        const auto r = mg::savePlanAndProject(p.change("third plan", "third song"));
        check(r.ok() && r.value().code == "mgl.pair.finished", "the save finishes the earlier one first");
        check(p.holds("third plan", "third song") && !p.noteLeft(), p.now());
    }
    {   // the song's folder is moved after the stop
        Pair p = fresh("moved");
        stopAfter("plan", p);
        fs::rename(work / "moved", work / "moved_away");
        p = {work / "moved_away" / "plans" / "song.mgl", work / "moved_away" / "song.mgproj"};
        check(finishCode(p) == "mgl.pair.finished" && p.holds(kNewPlan, kNewSong), p.now());
    }
}

void changedSince() {
    for (const std::string which : {"project", "plan"}) {
        const Pair p = fresh("changed_" + which);
        stopAfter("plan", p);
        write(which == "plan" ? p.plan : p.project, "by hand");
        const std::string plan = read(p.plan), song = read(p.project);
        const auto waiting = mg::unfinishedSave(p.plan, p.project);
        check(!waiting.projectText && waiting.news.code == "mgl.pair.dropped" && p.noteLeft(), "a reading command says it and writes nothing");
        check(finishCode(p) == "mgl.pair.dropped", "a writing command says it");
        check(p.holds(plan, song) && !p.noteLeft(), "the change by hand is kept: " + p.now());
    }
    {   // another plan is not meant by this save
        const Pair p = fresh("other_plan");
        stopAfter("plan", p);
        const fs::path other = p.plan.parent_path() / "other.mgl";
        write(other, kNewPlan);
        check(!mg::unfinishedSave(other, p.project).projectText, "not for another plan");
        const auto r = mg::finishUnfinishedSave(other, p.project);
        check(r.ok() && r.value().code.empty() && p.holds(kNewPlan, kOldSong) && p.noteLeft(), "left alone: " + p.now());
    }
}

void damagedNotes() {
    const Pair made = fresh("note");
    stopAfter("plan", made);
    const std::string note = read(mg::unfinishedSaveFile(made.project));
    std::string otherVersion = note;
    otherVersion.replace(otherVersion.find("\"unfinished_save\":1"), 19, "\"unfinished_save\":2");
    const std::vector<std::string> damaged = {"", "\n", "{}\n", "not json\n" + kNewSong, note.substr(0, note.size() - 1), note + "x", note.substr(0, 20), otherVersion};
    for (std::size_t i = 0; i < damaged.size(); ++i) {
        const Pair p = fresh("damaged_" + std::to_string(i));
        write(p.plan, kNewPlan);
        write(mg::unfinishedSaveFile(p.project), damaged[i]);
        check(!mg::unfinishedSave(p.plan, p.project).projectText && finishCode(p).empty(), "a damaged note is not followed");
        check(p.holds(kNewPlan, kOldSong), p.now());
        check(mg::savePlanAndProject(p.change()).ok() && p.holds(kNewPlan, kNewSong) && !p.noteLeft(), "the next save works: " + p.now());
    }
}

// The program still runs and a file can't be replaced any more: something is put in its place between two steps.
void failedSaves() {
    const auto inTheWay = [](const fs::path& file) {
        fs::remove(file);
        fs::create_directories(file / "in_the_way");
    };
    for (const bool old : {true, false}) {
        const Pair p = fresh(std::string("project_fails") + (old ? "" : "_new_plan"));
        if (!old) fs::remove(p.plan);
        mg::PairOptions o;
        o.reached = [&](PairStep s) { if (s == PairStep::Plan) inTheWay(p.project); };
        const auto r = mg::savePlanAndProject(p.change(), o);
        check(!r.ok() && r.error().message.find("both files are as before") != std::string::npos, "the message says it");
        check(read(p.plan) == (old ? kOldPlan : "(none)") && !p.noteLeft(), "the plan is put back: " + p.now());
    }
    {
        const Pair p = fresh("plan_fails");
        mg::PairOptions o;
        o.reached = [&](PairStep s) { if (s == PairStep::Note) inTheWay(p.plan); };
        const auto r = mg::savePlanAndProject(p.change(), o);
        check(!r.ok() && r.error().message.find("both files are as before") != std::string::npos, "the message says it");
        check(read(p.project) == kOldSong && !p.noteLeft(), "the project was not touched");
    }
    {   // neither the project nor the old plan can be written: the message names both, and the note stays for the next command
        const Pair p = fresh("both_fail");
        mg::PairOptions o;
        o.reached = [&](PairStep s) {
            if (s != PairStep::Plan) return;
            inTheWay(p.project);
            inTheWay(p.plan);
        };
        const auto r = mg::savePlanAndProject(p.change(), o);
        check(!r.ok() && r.error().message.find("song.mgl' is new and couldn't be put back") != std::string::npos &&
                  r.error().message.find("song.mgproj' is as before") != std::string::npos,
              "the message says which is new: " + (r.ok() ? std::string("saved") : r.error().message));
        check(p.noteLeft(), "the note stays");
        fs::remove_all(p.project);
        fs::remove_all(p.plan);
        write(p.plan, kNewPlan);
        write(p.project, kOldSong);
        check(finishCode(p) == "mgl.pair.finished" && p.holds(kNewPlan, kNewSong), "the next command finishes it: " + p.now());
    }
}

// Names that differ only in capitals: one file on some disks, two on others. Never a project that has replaced the plan.
void capitals() {
    Pair p = fresh("capitals", false);
    p = {p.project.parent_path() / "Song.file", p.project.parent_path() / "song.file"};
    const auto r = mg::savePlanAndProject(p.change());
    if (r.ok()) check(p.holds(kNewPlan, kNewSong), "two files: " + p.now());
    else check(r.error().code == "pair.same_file" && p.holds("(none)", "(none)"), "one file, nothing is left: " + p.now());
    check(!p.noteLeft(), "no note is left");
}

void twoPrograms() {
    {
        const Pair p = fresh("busy");
        std::atomic<bool> held{false}, done{false};
        // A lock is per object, so another thread stands for another program.
        std::thread other([&] {
            pl::NamedProcessLock lock(mg::recordLockName(p.project));
            check(lock.acquire(true), "the other one holds the lock");
            held = true;
            while (!done) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        });
        while (!held) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        mg::PairOptions o;
        o.lockWait = std::chrono::milliseconds(100);
        const auto r = mg::savePlanAndProject(p.change(), o);
        check(!r.ok() && r.error().code == "pair.busy" && p.holds(kOldPlan, kOldSong) && !p.noteLeft(), "nothing is written: " + p.now());
        done = true;
        other.join();
        check(mg::savePlanAndProject(p.change(), o).ok() && p.holds(kNewPlan, kNewSong), "and works afterwards");
    }
    {   // many at once: the pair is always from one save
        const Pair p = fresh("at_once");
        std::vector<std::thread> threads;
        std::atomic<int> saved{0};
        for (int i = 0; i < 4; ++i)
            threads.emplace_back([&, i] {
                for (int k = 0; k < 5; ++k) {
                    const std::string n = std::to_string(i) + "." + std::to_string(k);
                    mg::PairOptions o;
                    o.lockWait = std::chrono::seconds(60);
                    saved += mg::savePlanAndProject(p.change("plan " + n, "song " + n), o).ok();
                }
            });
        for (auto& t : threads) t.join();
        check(saved == 20, std::to_string(saved) + " of 20 saved");
        check(read(p.plan).substr(5) == read(p.project).substr(5) && !p.noteLeft(), p.now());
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(mg5271_pair_check, int argc, char** argv) {
    if (argc == 5 && std::string(argv[1]) == "stop") {
        const std::string step = argv[2];
        mg::PairOptions o;
        o.reached = [&](PairStep s) {
            if (s == (step == "note" ? PairStep::Note : step == "plan" ? PairStep::Plan : PairStep::Project)) pl::terminateNow(9);
        };
        const Pair p{mg::pathFromUtf8(argv[3]), mg::pathFromUtf8(argv[4])};
        const auto r = mg::savePlanAndProject(p.change(), o);
        std::fprintf(stderr, "%s\n", r.ok() ? "not stopped" : r.error().message.c_str());
        return 1;
    }
    if (argc != 4 || std::string(argv[1]) != "run") return 2;
    self = argv[2];
    work = mg::pathFromUtf8(argv[3]);
    fs::remove_all(work);
    fs::create_directories(work);
    stops();
    changedSince();
    damagedNotes();
    failedSaves();
    capitals();
    twoPrograms();
    if (failures) return 1;
    std::puts("mg5271_pair_check: OK");
    return 0;
}
