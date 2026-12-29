// MG-5271 (specs/5271-*): the real `mgl patch` is stopped as soon as the plan on the disk is new. Whatever it had done by then,
// the two files then stand for the song before the change or after it, and the next change can be made.
// Usage: mg5271_killed_check <midigenesis> <plan.mgl> <work folder>. Prints "mg5271_killed_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/plan_project_pair.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/record_append.h"

namespace fs = std::filesystem;
namespace pl = mg::platform;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr, "FAIL %s\n", what.c_str());
}

std::string exe;

pl::BoundedResult run(const std::vector<std::string>& args, const pl::BoundedOptions& options = {}) { return pl::runBounded(exe, args, options); }

std::string revision(const fs::path& plan, const fs::path& project) {
    auto r = run({"mgl", "revision", mg::pathToUtf8(plan), mg::pathToUtf8(project)});
    while (!r.out.empty() && (r.out.back() == '\n' || r.out.back() == '\r')) r.out.pop_back();
    return r.exitCode == 0 ? r.out : "no revision: " + r.err;
}

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

fs::path writePatch(const fs::path& file, const std::string& base, int program) {
    std::ofstream(file, std::ios::binary) << "{\"mgl_patch\":1,\"base_revision\":\"" << base
                                          << "\",\"ops\":[{\"op\":\"adjust_track\",\"track\":\"BASS\",\"program\":" << program << "}]}";
    return file;
}

struct Song {
    fs::path plan, project;
    std::vector<std::string> patch(const fs::path& p) const {
        return {"mgl", "patch", mg::pathToUtf8(plan), mg::pathToUtf8(project), mg::pathToUtf8(p),
                "--out-plan", mg::pathToUtf8(plan), "--out-project", mg::pathToUtf8(project)};
    }
};

Song copyTo(const Song& from, const fs::path& folder) {
    fs::create_directories(folder);
    const Song to{folder / "song.mgl", folder / "song.mgproj"};
    fs::copy_file(from.plan, to.plan);
    fs::copy_file(from.project, to.project);
    return to;
}

// The names and the content of every file beside the song.
std::string contents(const Song& song) {
    std::vector<std::string> all;
    for (const auto& e : fs::directory_iterator(song.plan.parent_path())) {
        std::ifstream in(e.path(), std::ios::binary);
        all.push_back(mg::pathToUtf8(e.path().filename()) + "\n" + std::string(std::istreambuf_iterator<char>(in), {}));
    }
    std::sort(all.begin(), all.end());
    std::string text;
    for (const auto& one : all) text += one;
    return text;
}

// Runs the patch and stops it once the plan's time of change moves. True only when it was really stopped, not when it ended by itself.
bool stopOnceThePlanIsNew(const Song& song, const fs::path& patch) {
    const auto before = fs::last_write_time(song.plan);
    std::mutex m;
    long long pid = 0;
    std::string startTime;
    std::atomic<bool> started{false}, ended{false}, stopped{false};
    std::thread watcher([&] {
        while (!ended) {
            std::error_code ec;
            const auto now = fs::last_write_time(song.plan, ec);
            if (ec || now == before || !started) {
                std::this_thread::sleep_for(std::chrono::microseconds(200));  // never in the way of the replacement for long
                continue;
            }
            const std::lock_guard<std::mutex> hold(m);
            stopped = pl::stopRecordedProcess(pid, startTime) == pl::StopOutcome::stopped;
            return;
        }
    });
    pl::BoundedOptions options;
    options.onStarted = [&](long long p, const std::string& t) {
        const std::lock_guard<std::mutex> hold(m);
        pid = p;
        startTime = t;
        started = true;
    };
    run(song.patch(patch), options);
    ended = true;
    watcher.join();
    return stopped;
}

// `mgl fill` waits for a program that is saving the song, and reads it only then: never one file from before and one from after.
void waitsWithReading(const Song& before, const Song& after, const std::string& revisionAfter, const fs::path& folder) {
    const Song song = copyTo(before, folder);
    auto lock = std::make_unique<pl::NamedProcessLock>(mg::recordLockName(song.project));
    check(lock->acquire(true), "the lock of the project");
    pl::BoundedResult r;
    std::atomic<bool> runs{false};
    pl::BoundedOptions options;
    options.onStarted = [&](long long, const std::string&) { runs = true; };
    std::thread fill([&] {
        r = run({"mgl", "fill", mg::pathToUtf8(song.plan), mg::pathToUtf8(song.project), "--track", "BASS", "--before", "THEME", "--seed", "7", "--out-plan",
                 mg::pathToUtf8(song.plan), "--out-project", mg::pathToUtf8(song.project)}, options);
        runs = true;  // also when it never started
    });
    while (!runs) std::this_thread::sleep_for(std::chrono::milliseconds(5));
    std::this_thread::sleep_for(std::chrono::seconds(2));  // it has had the time to read the old pair
    fs::copy_file(after.plan, song.plan, fs::copy_options::overwrite_existing);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    fs::copy_file(after.project, song.project, fs::copy_options::overwrite_existing);
    lock.reset();
    fill.join();
    check(r.exitCode == 0 && has(r.out, "\"beforeRevision\": \"" + revisionAfter + "\""), "the fill starts from the saved song: " + r.out + r.err);
}

}  // namespace

MG_TEST_MAIN_ARGS(mg5271_killed_check, int argc, char** argv) {
    if (argc < 4) return 2;
    exe = argv[1];
    const fs::path work = mg::pathFromUtf8(argv[3]);
    fs::remove_all(work);
    fs::create_directories(work / "start");
    const Song start{work / "start" / "song.mgl", work / "start" / "song.mgproj"};
    fs::copy_file(mg::pathFromUtf8(argv[2]), start.plan);
    const auto made = run({"mgl", "compile", mg::pathToUtf8(start.plan), "--seed", "7", "--out", mg::pathToUtf8(work / "song.mid"), "--project",
                           mg::pathToUtf8(start.project)});
    check(made.exitCode == 0, "the song is made: " + made.err);
    const std::string before = revision(start.plan, start.project);
    const fs::path patch = writePatch(work / "patch.json", before, 40);
    const Song whole = copyTo(start, work / "whole");
    check(run(whole.patch(patch)).exitCode == 0, "the change works when nothing stops it");
    const std::string after = revision(whole.plan, whole.project);
    check(before != after, "the change changes the song");

    int stopped = 0, split = 0, told = 0;
    const int tries = 20, most = 200;  // the moment between the two files is short: after 20 tries it goes on until one stop has hit it
    int done = 0;
    for (int i = 0; (i < tries || (i < most && !told && !split)) && !failures; ++i) {
        const Song song = copyTo(start, work / ("try" + std::to_string(i)));
        ++done;
        stopped += stopOnceThePlanIsNew(song, patch);
        // Stopped between the two: the reading commands say so and write nothing; the next change says that it finished the save.
        const bool between = has(run({"mgl", "revision", mg::pathToUtf8(song.plan), mg::pathToUtf8(song.project)}).err, "[mgl.pair.unfinished]");
        const std::string now = revision(song.plan, song.project);
        if (now != before && now != after) {
            ++split;
            continue;
        }
        writePatch(work / "next.json", now, 41);
        if (between) {
            ++told;
            const std::string files = contents(song);
            const auto dry = run({"mgl", "patch", mg::pathToUtf8(song.plan), mg::pathToUtf8(song.project), mg::pathToUtf8(work / "next.json"), "--dry-run"});
            check(dry.exitCode == 0 && has(dry.err, "[mgl.pair.unfinished]"), "the dry run works with the finished state and says so: " + dry.err);
            check(contents(song) == files, "the reading commands write nothing");
        }
        const auto next = run(song.patch(work / "next.json"));
        check(has(next.err, "[mgl.pair.finished]") == between, "the next change says whether it finished the save: " + next.err);
        check(next.exitCode == 0, "the next change can be made: " + next.err);
        const std::string last = revision(song.plan, song.project);
        check(last != before && last != after && last.rfind("no revision", 0) != 0, "the next change is saved: " + last);
        for (const auto& e : fs::directory_iterator(song.plan.parent_path()))
            check(mg::pathToUtf8(e.path().filename()).find("unfinished-save") == std::string::npos, "no unfinished save is left");
    }
    std::printf("stopped %d of %d, between the two files %d, split pairs %d\n", stopped, done, told, split);
    check(split == 0, "a new plan stands beside an old project");
    check(told > 0 || split > 0, "at least one try was stopped between the two files");
    waitsWithReading(start, whole, after, work / "waits");
    if (failures) return 1;
    std::puts("mg5271_killed_check: OK");
    return 0;
}
