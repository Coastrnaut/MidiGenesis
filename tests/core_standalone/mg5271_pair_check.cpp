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
#include <functional>
#include <iterator>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/plan_project_pair.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/record_append.h"
#include "held_file.h"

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
    std::error_code ec;
    if (fs::is_directory(p, ec)) return "(none)";  // Linux opens a folder as a file and throws at the first read; Windows doesn't open it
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

// MG-5326: each of the two files leaves a copy of its earlier content.
fs::path bak(const fs::path& file) { return fs::path(file) += ".bak"; }
void copiesAre(const Pair& p, const std::string& plan, const std::string& song) {
    check(read(bak(p.plan)) == plan && read(bak(p.project)) == song,
          "the plan's copy holds '" + read(bak(p.plan)) + "', not '" + plan + "'; the project's '" + read(bak(p.project)) + "', not '" + song + "'");
}

void stopAfter(const std::string& step, const Pair& p) {
    const auto r = pl::runBounded(self, {"mg5271_pair_check", "stop", step, mg::pathToUtf8(p.plan), mg::pathToUtf8(p.project)});
    check(r.exitCode == 9, "the child ends itself after the " + step + ": " + r.message + r.err);
}

// A reading command.
mg::UnfinishedSave reading(const fs::path& plan, const fs::path& project) {
    const auto r = mg::unfinishedSave(plan, project);
    check(r.ok(), r.ok() ? "" : r.error().message);
    return r.ok() ? r.value() : mg::UnfinishedSave{};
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
            check(!reading(p.plan, p.project).projectText, "nothing had begun, so nothing is waiting");
            check(finishCode(p).empty(), "nothing is said");
            check(p.holds(plan0, song0) && !p.noteLeft(), "as before, and the note is gone");
            copiesAre(p, "(none)", "(none)");
        }
        {
            const Pair p = fresh("after_plan" + tag, old);
            stopAfter("plan", p);
            check(p.holds(kNewPlan, song0), p.now());
            copiesAre(p, plan0, "(none)");
            const auto waiting = reading(p.plan, p.project);
            check(waiting.projectText == kNewSong && waiting.news.code == "mgl.pair.unfinished", "a reading command gets the new project");
            check(p.holds(kNewPlan, song0) && p.noteLeft(), "a reading command writes nothing");
            check(finishCode(p) == "mgl.pair.finished", "a writing command says that it finished the save");
            check(p.holds(kNewPlan, kNewSong) && !p.noteLeft(), p.now());
            check(finishCode(p).empty(), "it is said once");
            copiesAre(p, plan0, song0);
        }
        {
            const Pair p = fresh("after_project" + tag, old);
            stopAfter("project", p);
            check(p.holds(kNewPlan, kNewSong), p.now());
            check(!reading(p.plan, p.project).projectText, "all was done");
            check(finishCode(p).empty() && !p.noteLeft(), "the note goes without a word");
            copiesAre(p, plan0, song0);
        }
    }
    {   // the next save tidies up, too
        const Pair p = fresh("next_save");
        stopAfter("plan", p);
        std::string said;
        mg::PairOptions o;
        o.say = [&](const mg::PairNews& n) { said = n.code; };
        check(mg::savePlanAndProject(p.change("third plan", "third song"), o).ok() && said == "mgl.pair.finished", "the save finishes the earlier one first");
        check(p.holds("third plan", "third song") && !p.noteLeft(), p.now());
    }
    {   // said also when the next save then fails
        const Pair p = fresh("next_save_fails");
        stopAfter("plan", p);
        fs::remove(p.plan.parent_path() / "other.mgl");
        fs::create_directories(p.plan.parent_path() / "other.mgl");
        std::string said;
        mg::PairOptions o;
        o.say = [&](const mg::PairNews& n) { said = n.code; };
        auto change = p.change("third plan", "third song");
        change.plan = p.plan.parent_path() / "other.mgl";
        check(!mg::savePlanAndProject(change, o).ok() && said == "mgl.pair.finished" && p.holds(kNewPlan, kNewSong), "the earlier save is finished and said: " + p.now());
    }
    {   // the song's folder is moved after the stop
        Pair p = fresh("moved");
        stopAfter("plan", p);
        fs::rename(work / "moved", work / "moved_away");
        p = {work / "moved_away" / "plans" / "song.mgl", work / "moved_away" / "song.mgproj"};
        check(finishCode(p) == "mgl.pair.finished" && p.holds(kNewPlan, kNewSong), p.now());
    }
}

int keptFiles(const Pair& p) {
    int n = 0;
    for (const auto& e : fs::directory_iterator(p.project.parent_path())) n += mg::pathToUtf8(e.path().filename()).find("stopped-save") != std::string::npos;
    return n;
}

void changedSince() {
    for (const std::string which : {"project", "plan"}) {
        const Pair p = fresh("changed_" + which);
        stopAfter("plan", p);
        write(which == "plan" ? p.plan : p.project, "by hand");
        const std::string plan = read(p.plan), song = read(p.project);
        const auto waiting = reading(p.plan, p.project);
        check(!waiting.projectText && waiting.news.code == "mgl.pair.changed" && p.noteLeft(), "a reading command says it and writes nothing");
        const fs::path kept = p.project.parent_path() / "song.stopped-save.mgproj", second = p.project.parent_path() / "song.stopped-save-2.mgproj";
        if (which == "plan") write(kept, "of an earlier time");
        const auto r = mg::finishUnfinishedSave(p.plan, p.project);
        check(r.ok() && r.value().code == "mgl.pair.kept" && r.value().message.find("may not belong together") != std::string::npos, "a writing command says it");
        check(read(which == "plan" ? second : kept) == kNewSong, "the project of that save is kept");
        check(which != "plan" || read(kept) == "of an earlier time", "under a free name");
        check(p.holds(plan, song) && !p.noteLeft(), "the change by hand is kept: " + p.now());
        const std::string together = "The plan as it is now and '" + mg::pathToUtf8(which == "plan" ? second : kept) + "' belong together";
        check(r.ok() && (r.value().message.find(together) != std::string::npos) == (which == "project"), "the way back is said only when the plan is still the new one");
    }
    {   // a note that couldn't be deleted is found again: the same song isn't kept twice
        const Pair p = fresh("note_again");
        stopAfter("plan", p);
        const std::string note = read(mg::unfinishedSaveFile(p.project));
        write(p.project, "by hand");
        for (int i = 0; i < 3; ++i) {
            write(mg::unfinishedSaveFile(p.project), note);
            check(finishCode(p) == "mgl.pair.kept" && keptFiles(p) == 1 && !p.noteLeft(), std::to_string(keptFiles(p)) + " kept files");
        }
        check(p.holds(kNewPlan, "by hand"), p.now());
    }
    for (const bool taken : {false, true}) {  // a disk that can't refuse a taken name by itself; `taken`: another program takes it in that moment
        const Pair p = fresh(taken ? "kept_name_taken" : "kept_simple_disk");
        stopAfter("plan", p);
        write(p.project, "by hand");
        const fs::path kept = p.project.parent_path() / "song.stopped-save.mgproj", second = p.project.parent_path() / "song.stopped-save-2.mgproj";
        mg::PairOptions o;
        o.keep.noExclusiveRename = o.keep.noHardLink = true;
        o.keep.beforePublish = [&] { if (taken && !fs::exists(kept)) write(kept, "of another program"); };
        const auto r = mg::finishUnfinishedSave(p.plan, p.project, o);
        check(r.ok() && r.value().code == "mgl.pair.kept", r.ok() ? r.value().code : r.error().message);
        check(!taken || read(kept) == "of another program", "the other program's file is not written over: '" + read(kept) + "'");
        check(read(taken ? second : kept) == kNewSong && keptFiles(p) == (taken ? 2 : 1), "the project of that save is kept beside it");
    }
    {   // stopped before anything had changed, then a change by hand: that is no split pair
        const Pair p = fresh("changed_after_note");
        stopAfter("note", p);
        write(p.project, "by hand");
        check(finishCode(p).empty() && p.holds(kOldPlan, "by hand") && !p.noteLeft(), "nothing to say: " + p.now());
        check(!fs::exists(p.project.parent_path() / "song.stopped-save.mgproj"), "nothing to keep");
    }
    {   // another plan is not meant by this save
        const Pair p = fresh("other_plan");
        stopAfter("plan", p);
        const fs::path other = p.plan.parent_path() / "other.mgl";
        write(other, kNewPlan);
        check(!reading(other, p.project).projectText, "not for another plan");
        const auto r = mg::finishUnfinishedSave(other, p.project);
        check(r.ok() && r.value().code.empty() && p.holds(kNewPlan, kOldSong) && p.noteLeft(), "left alone: " + p.now());
    }
}

// Nobody can tell whether the pair is whole: every command stops and changes nothing. `block` makes a file unreadable.
void notJudged(const std::string& name, const std::function<std::function<void()>(const fs::path&)>& block) {
    for (const std::string which : {"note", "plan", "project"}) {
        const Pair p = fresh(name + "_" + which);
        stopAfter("plan", p);
        const fs::path file = which == "note" ? mg::unfinishedSaveFile(p.project) : which == "plan" ? p.plan : p.project;
        const auto release = block(file);
        if (!release) return;  // this user reads everything
        const auto refused = [](const mg::Error& e) { return e.code == "io.read" && e.message.find("nothing was changed") != std::string::npos; };
        const auto reads = mg::unfinishedSave(p.plan, p.project);
        const auto writes = mg::finishUnfinishedSave(p.plan, p.project);
        const auto saves = mg::savePlanAndProject(p.change("third plan", "third song"));
        release();
        check(!reads.ok() && refused(reads.error()), "a reading command stops");
        check(!writes.ok() && refused(writes.error()), "a writing command stops");
        check(!saves.ok() && refused(saves.error()), "a save stops");
        check(p.holds(kNewPlan, kOldSong) && p.noteLeft(), "nothing was changed: " + p.now());
        check(finishCode(p) == "mgl.pair.finished" && p.holds(kNewPlan, kNewSong), "afterwards it works: " + p.now());
    }
}

void noAccess() {
    notJudged("no_access", [](const fs::path& file) -> std::function<void()> {
        const auto before = fs::status(file).permissions();
        std::error_code ec;
        fs::permissions(file, fs::perms::none, ec);
        if (std::ifstream(file)) {  // Windows, or an administrator
            fs::permissions(file, before, ec);
            return {};
        }
        return [=] { fs::permissions(file, before); };
    });
}

// Only on Windows does a file that another program has open stop a save.
void heldFiles() {
    using mg::test::HeldFile;
    using mg::test::Shares;
    if constexpr (mg::test::kHoldsBlock) {
    const auto hold = [](const fs::path& f) { return std::make_shared<HeldFile>(f, Shares::Nothing, std::chrono::minutes(2)); };
    notJudged("held_after_stop", [&](const fs::path& file) -> std::function<void()> {
        auto h = hold(file);
        check(h->held(), "the file is held");
        return [h] { h->release(); };
    });
    for (const std::string which : {"project", "plan"}) {
        const Pair p = fresh("held_" + which);
        auto h = hold(which == "plan" ? p.plan : p.project);
        const auto r = mg::savePlanAndProject(p.change());
        h->release();
        check(!r.ok() && r.error().message.find("both files are as before") != std::string::npos && p.holds(kOldPlan, kOldSong) && !p.noteLeft(), p.now());
        check(mg::savePlanAndProject(p.change()).ok() && p.holds(kNewPlan, kNewSong), "the same save works afterwards");
    }
    {   // MG-5326: the plan's older copy is held, so it couldn't be put back
        const Pair p = fresh("held_copy");
        write(bak(p.plan), "an older plan");
        auto h = hold(bak(p.plan));
        const auto r = mg::savePlanAndProject(p.change());
        h->release();
        check(!r.ok() && r.error().message.find("song.mgl.bak'") != std::string::npos && p.holds(kOldPlan, kOldSong) && !p.noteLeft(), "refused before anything is changed: " + p.now());
        copiesAre(p, "an older plan", "(none)");
    }
    {   // held from the moment the plan is new
        const Pair p = fresh("held_between");
        std::shared_ptr<HeldFile> h;
        mg::PairOptions o;
        o.reached = [&](PairStep s) { if (s == PairStep::Plan) h = hold(p.project); };
        const auto r = mg::savePlanAndProject(p.change(), o);
        check(h && h->held(), "the project is held once the plan is new");
        if (h) h->release();
        check(!r.ok() && r.error().message.find("both files are as before") != std::string::npos && p.holds(kOldPlan, kOldSong) && !p.noteLeft(), "the plan is put back: " + p.now());
    }
    for (const bool briefly : {true, false}) {  // the note can be read but not deleted: a scanner looks at it
        const Pair p = fresh(briefly ? "held_note_briefly" : "held_note");
        stopAfter("plan", p);
        write(p.project, "by hand");
        HeldFile h(mg::unfinishedSaveFile(p.project), Shares::ReadWrite, briefly ? std::chrono::milliseconds(500) : std::chrono::milliseconds(120000));
        check(h.held(), "the note is held");
        check(finishCode(p) == "mgl.pair.kept" && p.noteLeft() == !briefly, "waited for as long as a held file is");
        if (!briefly) check(finishCode(p) == "mgl.pair.kept", "said again while the note is there");
        h.release();
        finishCode(p);
        check(keptFiles(p) == 1 && !p.noteLeft() && p.holds(kNewPlan, "by hand"), "one kept file: " + std::to_string(keptFiles(p)));
    }
    // MG-4759: a project that can't be replaced once the plan is new costs no earlier backup, and makes no new one.
    for (const std::string how : {"held", "read_only", "finish"})
        for (const std::string older : {"an older backup", "(none)"}) {
            const Pair p = fresh("backup_stays_" + how + (older == "(none)" ? "_none" : ""));
            const auto writable = fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write;
            fs::path backup = p.project;
            backup += ".bak";
            if (older != "(none)") write(backup, older);
            std::shared_ptr<HeldFile> h;
            const auto block = [&] {
                if (how == "read_only") fs::permissions(p.project, writable, fs::perm_options::remove);
                else h = std::make_shared<HeldFile>(p.project, Shares::Read, std::chrono::minutes(2));
            };
            std::string why;
            if (how == "finish") {
                stopAfter("plan", p);
                block();
                if (const auto r = mg::finishUnfinishedSave(p.plan, p.project); !r.ok()) why = r.error().message;
            } else {
                mg::PairOptions o;
                o.reached = [&](PairStep s) { if (s == PairStep::Plan) block(); };
                if (const auto r = mg::savePlanAndProject(p.change(), o); !r.ok()) why = r.error().message;
            }
            if (h) h->release();
            else fs::permissions(p.project, writable, fs::perm_options::add);
            check(!why.empty() && why.find(".bak") == std::string::npos, "it fails at the project itself: " + why);
            check(read(p.project) == kOldSong && read(p.plan) == (how == "finish" ? kNewPlan : kOldPlan), p.now());
            check(read(backup) == older, "the backup holds '" + read(backup) + "', not '" + older + "'");
            check(mg::savePlanAndProject(p.change("third plan", "third song")).ok() && p.holds("third plan", "third song"), "the next save works: " + p.now());
        }
    {   // the read-only attribute
        const Pair p = fresh("read_only");
        const auto write = fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write;
        fs::permissions(p.project, write, fs::perm_options::remove);
        const auto r = mg::savePlanAndProject(p.change());
        fs::permissions(p.project, write, fs::perm_options::add);
        check(!r.ok() && r.error().message.find("both files are as before") != std::string::npos && p.holds(kOldPlan, kOldSong) && !p.noteLeft(), p.now());
    }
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
        check(!reading(p.plan, p.project).projectText && finishCode(p) == "mgl.pair.damaged", "a damaged note is named and not followed");
        check(p.holds(kNewPlan, kOldSong), p.now());
        std::string said;
        mg::PairOptions o;
        std::string words;
        o.say = [&](const mg::PairNews& n) { said = n.code, words = n.message; };
        check(mg::savePlanAndProject(p.change(), o).ok() && p.holds(kNewPlan, kNewSong) && !p.noteLeft(), "the next save works: " + p.now());
        check(said == "mgl.pair.damaged", "a save names it, too");
        check(words.find("the next 'mgl patch' or 'mgl fill' that saves ") != std::string::npos, "it names the commands that replace it: " + words);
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
        check(!r.ok() && r.error().message.find("couldn't be put back (the earlier plan is in '") != std::string::npos &&
                  r.error().message.find("song.mgl.bak'), ") != std::string::npos,
              "the message says where the earlier plan is: " + (r.ok() ? std::string("saved") : r.error().message));
        check(p.noteLeft(), "the note stays");
        check(read(bak(p.plan)) == kOldPlan, "the copy stays, the only place of the old plan: '" + read(bak(p.plan)) + "'");
        fs::remove_all(p.project);
        fs::remove_all(p.plan);
        write(p.plan, kNewPlan);
        write(p.project, kOldSong);
        check(finishCode(p) == "mgl.pair.finished" && p.holds(kNewPlan, kNewSong), "the next command finishes it: " + p.now());
    }
}

// MG-5326: which plan leaves a copy, and what becomes of the copies when the save fails.
void copies() {
    for (const std::string older : {"an older plan", "(none)"}) {
        const std::string tag = older == "(none)" ? "_none" : "", olderSong = tag.empty() ? "an older song" : "(none)";
        const auto start = [&](const std::string& name) {
            const Pair p = fresh(name + tag);
            if (tag.empty()) {
                write(bak(p.plan), older);
                write(bak(p.project), olderSong);
            }
            return p;
        };
        bool copied = false;
        mg::PairOptions saying;
        saying.planCopied = &copied;
        {
            const Pair p = start("copy_changed");
            check(mg::savePlanAndProject(p.change(), saying).ok() && copied && p.holds(kNewPlan, kNewSong), "the caller hears of the copy: " + p.now());
            copiesAre(p, kOldPlan, kOldSong);
        }
        {
            const Pair p = start("copy_same_plan");
            check(mg::savePlanAndProject(p.change(kOldPlan), saying).ok() && !copied && p.holds(kOldPlan, kNewSong), "the plan's text stays: " + p.now());
            copiesAre(p, older, kOldSong);
        }
        {
            const Pair p = start("copy_new_plan");
            fs::remove(p.plan);
            check(mg::savePlanAndProject(p.change(), saying).ok() && !copied && p.holds(kNewPlan, kNewSong), "there was no plan: " + p.now());
            copiesAre(p, older, kOldSong);
        }
        // The copy is made, and then the file itself can't be replaced.
        for (const std::string which : {"plan", "project"}) {
            const Pair p = start("copy_fails_at_" + which);
            mg::PairOptions o = saying;
            o.reached = [&](PairStep s) {
                if (s == (which == "plan" ? PairStep::Note : PairStep::Plan)) pl::setSaveFaultForTest(pl::SaveStep::Replace, which == "plan" ? "song.mgl" : "song.mgproj");
            };
            const auto r = mg::savePlanAndProject(p.change(), o);
            pl::setSaveFaultForTest(pl::SaveStep::None);
            check(!r.ok() && !copied && r.error().message.find("both files are as before") != std::string::npos && p.holds(kOldPlan, kOldSong) && !p.noteLeft(), p.now());
            copiesAre(p, older, olderSong);
        }
    }
    for (const std::string which : {"plan", "project"}) {  // a folder has the copy's name, and it can't be replaced
        const Pair p = fresh("copy_is_folder_" + which);
        const fs::path folder = bak(which == "plan" ? p.plan : p.project), other = bak(which == "plan" ? p.project : p.plan);
        fs::create_directories(folder / "in_the_way");
        write(other, "an older copy");
        const auto r = mg::savePlanAndProject(p.change());
        check(!r.ok() && r.error().message.find("both files are as before") != std::string::npos && p.holds(kOldPlan, kOldSong) && !p.noteLeft(), p.now());
        check(fs::exists(folder / "in_the_way") && read(other) == "an older copy", "both copies are as before: '" + read(other) + "'");
    }
    {   // the plan's copy can't be put back: it is said
        const Pair p = fresh("copy_not_put_back");
        write(bak(p.plan), "an older plan");
        mg::PairOptions o;
        o.reached = [&](PairStep s) {
            if (s != PairStep::Plan) return;
            fs::remove(bak(p.plan));
            fs::create_directories(bak(p.plan) / "in_the_way");
            pl::setSaveFaultForTest(pl::SaveStep::Replace, "song.mgproj");
        };
        const auto r = mg::savePlanAndProject(p.change(), o);
        pl::setSaveFaultForTest(pl::SaveStep::None);
        check(!r.ok() && r.error().message.find("song.mgl.bak' was changed and couldn't be put back; both files are as before") != std::string::npos && p.holds(kOldPlan, kOldSong),
              "the message says it: " + (r.ok() ? std::string("saved") : r.error().message));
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
    {   // the note's own name in capitals
        Pair n = fresh("capitals_note", false);
        n.plan = n.project.parent_path() / ".SONG.MGPROJ.UNFINISHED-SAVE";
        const auto saved = mg::savePlanAndProject(n.change());
        if (saved.ok()) check(n.holds(kNewPlan, kNewSong), "two files: " + n.now());
        else check(saved.error().code == "pair.same_file" && n.holds("(none)", "(none)"), "one file, nothing is left: " + n.now());
    }
    {   // MG-5326: the project has the name of the plan's copy, in capitals
        Pair c = fresh("capitals_copy");
        c.project = c.plan.parent_path() / "SONG.MGL.BAK";
        const auto saved = mg::savePlanAndProject(c.change());
        if (saved.ok()) check(c.holds(kNewPlan, kNewSong) && read(bak(c.plan)) == kOldPlan, "two files: " + c.now());
        else check(saved.error().code == "pair.same_file" && c.holds(kOldPlan, "(none)"), "one file, the plan is as before: " + c.now());
        check(!c.noteLeft(), "no note is left");
    }
    const Pair q = fresh("own_names");
    {
        auto change = q.change();
        change.project = bak(q.plan);
        const auto refused = mg::savePlanAndProject(change);
        check(!refused.ok() && refused.error().code == "pair.same_file" && q.holds(kOldPlan, kOldSong) && !fs::exists(bak(q.plan)), "the plan's copy is no place for the project");
    }
    for (const fs::path& own : {fs::path(q.project) += ".bak", mg::unfinishedSaveFile(q.project)}) {
        auto change = q.change();
        change.plan = own;
        const auto refused = mg::savePlanAndProject(change);
        check(!refused.ok() && refused.error().code == "pair.same_file" && q.holds(kOldPlan, kOldSong) && !fs::exists(own), "the save's own files are no place for the plan");
    }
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
    noAccess();
    heldFiles();
    damagedNotes();
    failedSaves();
    copies();
    capitals();
    twoPrograms();
    if (failures) return 1;
    std::puts("mg5271_pair_check: OK");
    return 0;
}
