// MG-5271 (specs/5271-*): the real `mgl patch` is stopped as soon as the plan on the disk is new. Whatever it had done by then,
// the two files then stand for the song before the change or after it, and the next change can be made.
// Usage: mg5271_killed_check <midigenesis> <plan.mgl> <work folder>. Prints "mg5271_killed_check: OK".
#include "mg_test_main.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"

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

// Runs the patch and stops it once the plan's time of change moves. False when it had ended by itself before that.
bool stopOnceThePlanIsNew(const Song& song, const fs::path& patch) {
    const auto before = fs::last_write_time(song.plan);
    std::mutex m;
    long long pid = 0;
    std::string startTime;
    std::atomic<bool> started{false}, ended{false};
    std::thread watcher([&] {
        while (!ended) {
            std::error_code ec;
            const auto now = fs::last_write_time(song.plan, ec);
            if (ec || now == before || !started) {
                std::this_thread::yield();
                continue;
            }
            const std::lock_guard<std::mutex> hold(m);
            pl::stopRecordedProcess(pid, startTime);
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
    const auto r = run(song.patch(patch), options);
    ended = true;
    watcher.join();
    return !(r.exitCode && *r.exitCode == 0);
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

    int stopped = 0, split = 0;
    const int tries = 20;
    for (int i = 0; i < tries && !failures; ++i) {
        const Song song = copyTo(start, work / ("try" + std::to_string(i)));
        stopped += stopOnceThePlanIsNew(song, patch);
        const std::string now = revision(song.plan, song.project);
        if (now != before && now != after) {
            ++split;
            continue;
        }
        const auto next = run(song.patch(writePatch(work / "next.json", now, 41)));
        check(next.exitCode == 0, "the next change can be made: " + next.err);
        const std::string last = revision(song.plan, song.project);
        check(last != before && last != after && last.rfind("no revision", 0) != 0, "the next change is saved: " + last);
        for (const auto& e : fs::directory_iterator(song.plan.parent_path()))
            check(mg::pathToUtf8(e.path().filename()).find("unfinished-save") == std::string::npos, "no unfinished save is left");
    }
    std::printf("stopped %d of %d, split pairs %d\n", stopped, tries, split);
    check(stopped > 0, "at least one try was stopped before its end");
    check(split == 0, "a new plan stands beside an old project");
    if (failures) return 1;
    std::puts("mg5271_killed_check: OK");
    return 0;
}
