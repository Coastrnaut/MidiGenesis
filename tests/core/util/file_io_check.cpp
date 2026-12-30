// MG-1025 (the refactor plan F08-4, AC02): the shared atomic writer (fault at every step, a child killed before the replace, two
// writers racing), the bounded reader, the path helpers and the forwards' unchanged codes and messages.
// MG-3838: full_flush <work> (the macOS full flush and its planted fsync-only case) | cut_off <work> (a write stopped by a
// file size limit).
//   util_file_io_check faults <work> | kill <work> | kill_child <work> [replace] | replace <work> | place <work> | race <work> | read <work> | paths <work> | midi_digest <work>
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <string>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/hash.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "mg_test_main.h"
#include "subprocess.h"

#if !defined(_WIN32)
#include <csignal>
#include <sys/resource.h>
#include <unistd.h>
#else
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

namespace fs = std::filesystem;
namespace pf = mg::platform;
int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}

// SHA-256 of "old contents\n", typed by hand (recorded with coreutils sha256sum, 2026-12-09).
const std::string kOld = "old contents\n";
const std::string kOldSha = "96b9f6459c75d4da775df463f308060982b4e83a315d06a52eedd613451624a6";

fs::path workDir(int argc, char** argv) {
    fs::path d = argc > 2 ? fs::path(argv[2]) : fs::temp_directory_path() / "mg_util_file_io";
    std::error_code ec;
    fs::create_directories(d, ec);
    return fs::absolute(d, ec);
}

void writeFile(const fs::path& p, const std::string& bytes) {
    std::ofstream o(p, std::ios::binary | std::ios::trunc);
    o.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

// Temporary files of `target` left in its folder (".<name>.<mark>.<pid>-<n>.tmp", MG-4970; the prefix match covers both forms).
std::vector<fs::path> leftovers(const fs::path& target) {
    std::vector<fs::path> out;
    const std::string prefix = "." + mg::pathToUtf8(target.filename()) + ".";
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(target.parent_path(), ec)) {
        const std::string n = mg::pathToUtf8(e.path().filename());
        if (n.rfind(prefix, 0) == 0 && n.size() > 4 && n.compare(n.size() - 4, 4, ".tmp") == 0) out.push_back(e.path());
    }
    return out;
}

// As if the file had been written so many hours ago.
void makeOld(const fs::path& p, int hours) {
    std::error_code ec;
    fs::last_write_time(p, fs::file_time_type::clock::now() - std::chrono::hours(hours), ec);
    expect(!ec, "the age of a file is set: " + ec.message());  // without its name, which can be a damaged one (MG-4970)
}
constexpr int kDay = 24;

void faultsCase(const fs::path& dir) {
    const fs::path target = dir / "song.mgproj";
    const fs::path bak = dir / "song.mgproj.bak";
    const struct {
        pf::SaveStep step;
        const char* code;
    } rows[] = {{pf::SaveStep::Create, "io.open"},
                {pf::SaveStep::Write, "io.write"},
                {pf::SaveStep::Flush, "io.write"},
                {pf::SaveStep::Backup, "io.backup"},
                {pf::SaveStep::Replace, "io.rename"}};
    for (const auto& r : rows) {
        for (const std::string& content : {std::string("new contents\n"), std::string()}) {
            writeFile(target, kOld);
            std::error_code ec;
            fs::remove(bak, ec);
            pf::SaveOptions o;
            o.keepBackup = true;
            o.failAt = r.step;
            const auto st = pf::saveAtomic(target, content, o);
            const std::string what = std::string(r.code) + (content.empty() ? " (empty content)" : "");
            expect(!st.ok() && st.error().code == r.code, "fault code " + what);
            expect(!st.ok() && st.error().message.find(mg::pathToUtf8(target)) != std::string::npos,
                   "fault message names the path " + what);
            expect(mg::sha256Hex(readFile(target)) == kOldSha, "old target intact after fault " + what);
            expect(leftovers(target).empty(), "no temporary file after fault " + what);
            if (r.step != pf::SaveStep::Replace) expect(!fs::exists(bak), "no backup before the backup step " + what);
        }
    }
    // Success, with and without a backup.
    writeFile(target, kOld);
    writeFile(bak, "stale backup");
    auto st = pf::saveAtomic(target, "new contents\n", {true});
    expect(st.ok() && readFile(target) == "new contents\n", "save replaces the target");
    expect(readFile(bak) == kOld, "backup holds the old bytes and overwrote the stale one");
    expect(leftovers(target).empty(), "no temporary file after success");
    st = pf::saveAtomic(target, "again", {});
    expect(st.ok() && readFile(target) == "again" && readFile(bak) == kOld, "no backup unless asked");

    // MG-4759: the older backup is replaced by a whole copy, never written into: a second name of it keeps the older bytes, and a
    // link of the backup's name is replaced, not followed.
    std::error_code le;
    for (const bool symbolic : {false, true}) {
        const fs::path other = dir / "second name of the backup";
        fs::remove(bak, le);
        fs::remove(other, le);
        writeFile(target, kOld);
        writeFile(other, "an older backup");
        if (symbolic) fs::create_symlink(other, bak, le);
        else fs::create_hard_link(other, bak, le);
        const std::string kind = symbolic ? "symbolic link" : "hard link";
        if (le) {
            std::cout << "backup, " << kind << ": not shown, links can't be made here\n";
            continue;
        }
        st = pf::saveAtomic(target, "newer contents\n", {true});
        expect(st.ok() && readFile(bak) == kOld && !fs::is_symlink(bak), "the backup is a whole copy: " + kind);
        expect(readFile(other) == "an older backup", "the older backup was not written into: " + kind);
        expect(leftovers(target).empty() && leftovers(bak).empty(), "no temporary file of the backup: " + kind);
        fs::remove(other, le);
    }
    // A backup that can't be replaced: nothing is changed and nothing is left.
    fs::remove_all(bak, le);
    fs::create_directories(bak / "inner", le);
    writeFile(target, kOld);
    st = pf::saveAtomic(target, "newer contents\n", {true});
    expect(!st.ok() && st.error().code == "io.backup" && readFile(target) == kOld && fs::is_directory(bak / "inner"), "a folder with the backup's name");
    expect(leftovers(target).empty() && leftovers(bak).empty(), "a folder with the backup's name: nothing is left");
    fs::remove_all(bak, le);

    // MG-1282: only the folder flush fails: its own code, the new file is in place.
    pf::SaveOptions folderFlush;
    folderFlush.failAt = pf::SaveStep::FolderFlush;
    st = pf::saveAtomic(target, "flushed", folderFlush);
    expect(!st.ok() && st.error().code == "io.folder_flush", "folder flush has its own code");
    expect(readFile(target) == "flushed" && leftovers(target).empty(), "folder flush: the new file is in place");

    const fs::path fresh = dir / "fresh.mid";
    std::error_code ec;
    fs::remove(fresh, ec);
    fs::remove(dir / "fresh.mid.bak", ec);
    expect(pf::saveAtomic(fresh, "x", {true}).ok() && !fs::exists(dir / "fresh.mid.bak"), "no .bak for a new file");
    expect(pf::saveAtomic(fresh, "", {}).ok() && fs::file_size(fresh, ec) == 0, "zero-byte content");

    const fs::path wide = dir / mg::pathFromUtf8("canci\xC3\xB3n-\xE9\x9F\xB3.mid");
    expect(pf::saveAtomic(wide, "wide", {}).ok() && readFile(wide) == "wide", "non-ASCII file name");

    const fs::path noFolder = dir / "no-such-folder" / "x.mid";
    st = pf::saveAtomic(noFolder, "x", {});
    expect(!st.ok() && st.error().code == "io.open" && !fs::exists(noFolder.parent_path()), "missing folder: io.open");

    const fs::path folder = dir / "a-folder";
    fs::create_directories(folder, ec);
    st = pf::saveAtomic(folder, "x", {});
    expect(!st.ok() && (st.error().code == "io.open" || st.error().code == "io.rename"), "target is a folder");
    expect(fs::is_directory(folder) && leftovers(folder).empty(), "folder target: nothing left behind");
}

// The finished file a replaceFile case puts in place (MG-1282); its name matches leftovers().
fs::path preparedFile(const fs::path& target) {
    return target.parent_path() / mg::pathFromUtf8("." + mg::pathToUtf8(target.filename()) + ".prepared.tmp");
}

void killChildCase(const fs::path& dir, bool replace) {
    if (replace) {
        writeFile(preparedFile(dir / "k.txt"), "child contents that must never land\n");
        writeFile(dir / "marker", "started");
        pf::SaveOptions p;
        p.pauseBeforeReplace = true;
        (void)pf::replaceFile(preparedFile(dir / "k.txt"), dir / "k.txt", p);  // blocks until killed
        return;
    }
    writeFile(dir / "marker", "started");
    pf::SaveOptions o;
    o.pauseBeforeReplace = true;
    (void)pf::saveAtomic(dir / "k.txt", "child contents that must never land\n", o);  // blocks until killed
}

void killCase(const fs::path& dir, const fs::path& runner, bool replace = false) {
    const fs::path target = dir / "k.txt";
    const fs::path marker = dir / "marker";
    std::error_code ec;
    fs::remove(marker, ec);
    for (const auto& p : leftovers(target)) fs::remove(p, ec);
    writeFile(target, kOld);
    mgh::RunSpec spec;
    spec.program = mg::pathToUtf8(runner);
    spec.args = {"util_file_io_check", "kill_child", mg::pathToUtf8(dir)};
    if (replace) spec.args.push_back("replace");
    spec.timeoutSeconds = 60.0;
    {
        mgh::Session child(spec);
        expect(child.started(), "child started");
        const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(30);
        while (!fs::exists(marker) && std::chrono::steady_clock::now() < until)
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        expect(fs::exists(marker), "child reached the save within 30 s");
        // Give the child time to write and flush its temporary file, then kill it before the replace.
        const auto tmpUntil = std::chrono::steady_clock::now() + std::chrono::seconds(30);
        while (leftovers(target).empty() && std::chrono::steady_clock::now() < tmpUntil)
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        (void)child.wait(0.1);  // times out and kills the child tree
        expect(child.timedOut(), "child killed while paused");
    }
    expect(mg::sha256Hex(readFile(target)) == kOldSha, "target intact after the writer was killed");
    const auto left = leftovers(target);
    expect(left.size() == 1, "the killed child's temporary file is left beside the target");
    expect(pf::saveAtomic(target, "after\n", {}).ok() && readFile(target) == "after\n", "next save succeeds");
    // MG-4970 FR-002: the killed child's file may hold the only copy of what it was saving, so for 7 days it stays with its bytes.
    if (!replace) expect(leftovers(target) == left && !left.empty() && readFile(left[0]) == "child contents that must never land\n",
                         "MG-4970: the next save keeps the killed child's file, which is younger than 7 days");
    // FR-005 (a): when it is older, the next save removes it. A file that another part of the program prepared under a name of
    // its own is not the saver's and stays (FR-003).
    for (const auto& p : leftovers(target)) makeOld(p, 8 * kDay);
    expect(pf::saveAtomic(target, "after that\n", {}).ok(), "a later save succeeds");
    expect(leftovers(target).empty() != replace, replace ? "MG-4970: the next save left the prepared file of another name alone"
                                                         : "MG-4970: the next save removed the killed child's temporary file");
    for (const auto& p : left) fs::remove(p, ec);
}

// MG-4970 FR-005 (b)-(d): only the saver's own name pattern, only of a process known gone, and never at the save's cost.
void leftoversCase(const fs::path& dir, const fs::path& runner) {
    std::error_code ec;
    {
        // (b2) A process that runs now, whoever it is: the child waits in a save of another folder, so the file here only bears its
        // number, as after a restart when another program has taken it. It stays while that process runs, and goes after its end.
        fs::remove_all(dir / "taken", ec);
        fs::create_directories(dir / "taken" / "child", ec);
        writeFile(dir / "taken" / "child" / "k.txt", kOld);
        mgh::RunSpec spec;
        spec.program = mg::pathToUtf8(runner);
        spec.args = {"util_file_io_check", "kill_child", mg::pathToUtf8(dir / "taken" / "child")};
        spec.timeoutSeconds = 60.0;
        const fs::path song = dir / "taken" / "clip.mid";
        fs::path left;
        {
            mgh::Session child(spec);
            const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(30);
            while (leftovers(dir / "taken" / "child" / "k.txt").empty() && std::chrono::steady_clock::now() < until)
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            const auto writing = leftovers(dir / "taken" / "child" / "k.txt");
            expect(writing.size() == 1, "MG-4970: the child waits in its save");
            if (writing.empty()) return;
            const std::string name = mg::pathToUtf8(writing[0].filename());  // .k.txt.<mark>.<pid>-<n>.tmp
            left = dir / "taken" / (".clip.mid" + name.substr(std::string(".k.txt").size()));
            writeFile(left, "half");
            makeOld(left, 8 * kDay);
            expect(pf::saveAtomic(song, "new\n", {}).ok() && fs::exists(left), "MG-4970: the file of a process that runs is kept");
            (void)child.wait(0.1);  // times out and ends the child
        }
        expect(pf::saveAtomic(song, "newer\n", {}).ok() && !fs::exists(left), "MG-4970: it is removed once that process has ended");
        fs::remove_all(dir / "taken", ec);
    }
    fs::remove_all(dir / "lo", ec);
    fs::create_directories(dir / "lo", ec);
    const fs::path target = dir / "lo" / "clip.mid";
    long long gone = 0;
    for (long long id = 999999937; id < 999999999 && !gone; ++id)
        if (pf::processKnownGone(id)) gone = id;
    expect(gone != 0, "MG-4970: an unused process id is known gone");
    expect(!pf::processKnownGone(pf::currentProcessId()), "MG-4970: this process is not gone");
    expect(!pf::processKnownGone(0) && !pf::processKnownGone(-5), "MG-4970: ids <= 0 are not gone");
    const std::string mark = pf::computerMark();
    expect(mark.size() == 16 && mark.find_first_not_of("0123456789abcdef") == std::string::npos && mark == pf::computerMark(),
           "MG-4970: this computer has a stable 16-hex mark: " + mark);
    // Two computers of the same name, and one whose installation or name cannot be read.
    expect(pf::computerMark("pc", "a1") != pf::computerMark("pc", "b2") && pf::computerMark("pc", "a1") == pf::computerMark("PC", "A1"),
           "MG-4970: two computers of the same name have two marks");
    expect(pf::computerMark("pc", "").empty() && pf::computerMark("", "a1").empty(), "MG-4970: no mark when the computer cannot be told");
    // MG-1026: marks stand in the names of files on disk, so the value itself is fixed: FNV-1a 64 from the project basis over "pc\na1".
    expect(pf::computerMark("PC", "a1") == "4d8d88436a6f2e22", "MG-1026: the mark of a known computer keeps its value: " + pf::computerMark("PC", "a1"));
    const std::string other = mark == "0123456789abcdef" ? "fedcba9876543210" : "0123456789abcdef";
    const std::string g = std::to_string(gone), self = std::to_string(pf::currentProcessId());
    const fs::path stale = dir / "lo" / (".clip.mid." + mark + "." + g + "-3.tmp");
    const fs::path mine = dir / "lo" / (".clip.mid." + mark + "." + self + "-999.tmp");
    // (c2) another computer's file in a network or synced folder, and one written before marks: both kept.
    const fs::path otherComputer = dir / "lo" / (".clip.mid." + other + "." + g + "-2.tmp");
    const fs::path unmarked = dir / "lo" / (".clip.mid." + g + "-2.tmp");
    writeFile(otherComputer, "another computer's save");
    writeFile(unmarked, "an older save");
    // (e) FR-002: whatever its size, a file younger than 7 days may be the only copy of the newest bytes. Also one of tomorrow, whose
    // clock was wrong.
    const std::pair<const char*, int> youngOnes[] = {{"-20.tmp", 0}, {"-21.tmp", 7 * kDay - 1}, {"-22.tmp", -kDay}};
    for (const auto& [end, hours] : youngOnes) {
        const fs::path p = dir / "lo" / (".clip.mid." + mark + "." + g + end);
        writeFile(p, "the newest bytes");
        makeOld(p, hours);
    }
    const std::vector<fs::path> lookAlikes = {
        dir / "lo" / ("clip.mid." + mark + "." + g + "-1.tmp"),  dir / "lo" / (".clip.mid." + mark + ".abc-1.tmp"),
        dir / "lo" / (".clip.mid." + mark + "." + g + "-x.tmp"), dir / "lo" / (".clip.mid." + mark + "." + g + "-1.tmp.bak"),
        dir / "lo" / (".other.mid." + mark + "." + g + "-1.tmp"), dir / "lo" / (".clip.mid." + mark + "." + g + "1.tmp"),
        dir / "lo" / (".clip.mid." + mark + ".-1.tmp"),           dir / "lo" / ("x.clip.mid." + mark + "." + g + "-1.tmp"),
        dir / "lo" / (".clip.mid." + mark.substr(0, 15) + "." + g + "-1.tmp")};
    for (const auto& p : lookAlikes) writeFile(p, "theirs");
    writeFile(stale, "half");
    writeFile(mine, "mine");
    for (const auto& p : lookAlikes) makeOld(p, 8 * kDay);  // so that the name alone keeps them
    for (const auto& p : {stale, mine, otherComputer, unmarked}) makeOld(p, 8 * kDay);
    // (c) a link of the pattern's name is kept, and so is what it points to. Where links can't be made this is not shown.
    const fs::path linkLike = dir / "lo" / (".clip.mid." + mark + "." + g + "-5.tmp");
    writeFile(dir / "lo" / "theirs.txt", "theirs");
    makeOld(dir / "lo" / "theirs.txt", 8 * kDay);
    std::error_code noLink;
    fs::create_symlink(dir / "lo" / "theirs.txt", linkLike, noLink);
    if (noLink) std::cout << "a link of the pattern's name: not shown, links can't be made here\n";
    const fs::path folderLike = dir / "lo" / (".clip.mid." + mark + "." + g + "-4.tmp");
    fs::create_directories(folderLike / "inner", ec);
    expect(pf::saveAtomic(target, "new\n", {}).ok() && readFile(target) == "new\n", "MG-4970: the save succeeds");
    expect(!fs::exists(stale), "MG-4970: a stopped save's temporary file of a gone process is removed");
    expect(fs::exists(mine) && readFile(mine) == "mine", "MG-4970: this process's own temporary file is kept");
    for (const auto& p : lookAlikes) expect(fs::exists(p) && readFile(p) == "theirs", "MG-4970: kept " + mg::pathToUtf8(p.filename()));
    expect(fs::is_directory(folderLike / "inner"), "MG-4970: a folder of the pattern's name is kept");
    if (!noLink) expect(fs::is_symlink(linkLike) && readFile(dir / "lo" / "theirs.txt") == "theirs", "MG-4970: a link of the pattern's name is kept");
    for (const auto& [end, hours] : youngOnes)
        expect(readFile(dir / "lo" / (".clip.mid." + mark + "." + g + end)) == "the newest bytes",
               "MG-4970: a file younger than 7 days is kept: " + std::to_string(hours) + " hours");
    expect(fs::exists(otherComputer) && readFile(otherComputer) == "another computer's save",
           "MG-4970: another computer's temporary file is kept although its id is not running here");
    expect(fs::exists(unmarked) && readFile(unmarked) == "an older save", "MG-4970: an unmarked temporary file is kept");
    // (d) a leftover that cannot be removed stays and the save still succeeds.
    const fs::path stuck = dir / "lo" / (".clip.mid." + mark + "." + g + "-7.tmp");
    writeFile(stuck, "stuck");
    makeOld(stuck, 8 * kDay);
#ifdef _WIN32
    HANDLE held = CreateFileW(stuck.wstring().c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    expect(held != INVALID_HANDLE_VALUE, "MG-4970: the leftover is held open");
#else
    fs::permissions(dir / "lo", fs::perms::owner_write, fs::perm_options::remove, ec);
#endif
#ifdef _WIN32
    const bool saved = pf::saveAtomic(target, "again\n", {}).ok();
    expect(saved && readFile(target) == "again\n" && fs::exists(stuck), "MG-4970: a held leftover stays and the save succeeds");
    CloseHandle(held);
#else
    // Without write access to the folder the save cannot write either: only the leftover's survival is checked, and only
    // when the folder's mode binds this user (not root).
    (void)pf::saveAtomic(target, "again\n", {});
    if (geteuid() != 0) expect(fs::exists(stuck), "MG-4970: a leftover in a folder that cannot be changed stays");
    fs::permissions(dir / "lo", fs::perms::owner_write, fs::perm_options::add, ec);
#endif
    fs::remove_all(dir / "lo", ec);
}

// MG-1282: replaceFile leaves the old target and the prepared file on a fault, and replaces in one step otherwise.
void replaceCase(const fs::path& dir) {
    const fs::path target = dir / "song.mgarchive";
    const fs::path tmp = preparedFile(target);
    const struct {
        pf::SaveStep step;
        const char* code;
    } rows[] = {{pf::SaveStep::Flush, "io.flush"}, {pf::SaveStep::Replace, "io.rename"}};
    for (const auto& r : rows) {
        writeFile(target, kOld);
        writeFile(tmp, "new contents\n");
        pf::SaveOptions o;
        o.failAt = r.step;
        const auto st = pf::replaceFile(tmp, target, o);
        expect(!st.ok() && st.error().code == r.code, std::string("replace fault code ") + r.code);
        expect(mg::sha256Hex(readFile(target)) == kOldSha, std::string("old target intact after ") + r.code);
        expect(readFile(tmp) == "new contents\n", std::string("prepared file left for the caller after ") + r.code);
    }
    expect(pf::replaceFile(tmp, target).ok() && readFile(target) == "new contents\n" && !fs::exists(tmp), "replaces an existing target");
    std::error_code ec;
    fs::remove(target, ec);
    writeFile(tmp, "first\n");
    expect(pf::replaceFile(tmp, target).ok() && readFile(target) == "first\n" && !fs::exists(tmp), "gives a new target its name");
    const auto none = pf::replaceFile(tmp, target);
    expect(!none.ok() && none.error().code == "io.flush" && readFile(target) == "first\n", "missing prepared file: target intact");
}

// MG-1282: placeNewFile flushes, then names in one step that never replaces; a failure leaves the prepared file.
void placeCase(const fs::path& dir) {
    const fs::path target = dir / "song.mgarchive";
    const fs::path tmp = preparedFile(target);
    std::error_code ec;
    for (const auto& p : leftovers(target)) fs::remove(p, ec);  // of an earlier run that failed: the folder stays between runs
    for (const bool byLink : {false, true}) {
        const std::string what = byLink ? " (hard link)" : " (rename)";
        pf::SaveOptions o;
        o.noHardLink = !byLink;
        o.noExclusiveRename = byLink;
        fs::remove(target, ec);
        writeFile(tmp, "new contents\n");
        bool named = false;
        o.beforePublish = [&] { named = true; };
        o.failAt = pf::SaveStep::Flush;
        auto st = pf::placeNewFile(tmp, target, o);
        expect(!st.ok() && st.error().code == "io.flush" && !named, "not flushed: the naming is not reached" + what);
        expect(!fs::exists(target) && readFile(tmp) == "new contents\n", "not flushed: no name, prepared file left" + what);
        o.beforePublish = {};
        o.failAt = pf::SaveStep::FolderFlush;
        st = pf::placeNewFile(tmp, target, o);
        expect(!st.ok() && st.error().code == "io.folder_flush", "folder flush has its own code" + what);
        expect(readFile(target) == "new contents\n" && !fs::exists(tmp), "folder flush: the file is in place" + what);
        o.failAt = pf::SaveStep::None;
        writeFile(target, kOld);
        writeFile(tmp, "new contents\n");
        st = pf::placeNewFile(tmp, target, o);
        expect(!st.ok() && st.error().code == "io.exists" && mg::sha256Hex(readFile(target)) == kOldSha, "a taken name is kept" + what);
        fs::remove(target, ec);
        expect(pf::placeNewFile(tmp, target, o).ok() && readFile(target) == "new contents\n" && !fs::exists(tmp), "a free name is given" + what);
        expect(pf::checkPlaceNewFile(dir / ".p1", dir / ".p2", o).ok(), "the check finds the step" + what);
    }
    pf::SaveOptions neither;
    neither.noHardLink = neither.noExclusiveRename = true;
    fs::remove(target, ec);
    writeFile(tmp, "new contents\n");
    const auto st = pf::placeNewFile(tmp, target, neither);
    expect(!st.ok() && st.error().code == "io.no_exclusive_rename" && !fs::exists(target) && fs::exists(tmp), "neither step: refused");
    const auto check = pf::checkPlaceNewFile(dir / ".p1", dir / ".p2", neither);
    expect(!check.ok() && check.error().code == "io.no_exclusive_rename", "neither step: found by the check");
    expect(!fs::exists(dir / ".p1") && !fs::exists(dir / ".p2"), "the check leaves nothing");
    expect(pf::checkPlaceNewFile(dir / "no-such-folder" / ".p1", dir / "no-such-folder" / ".p2").ok(), "a folder that refuses files is not judged");

    // MG-4757, MG-4755: a new file on such a disk is made under its own name, never by a rename that could replace one made meanwhile.
    fs::remove(tmp, ec);
    expect(pf::saveNew(target, "new contents\n", neither).ok() && readFile(target) == "new contents\n" && leftovers(target).empty(), "saveNew, neither step");
    fs::remove(target, ec);
    neither.beforePublish = [&] { writeFile(target, kOld); };
    const auto meanwhile = pf::saveNew(target, "new contents\n", neither);
    expect(!meanwhile.ok() && meanwhile.error().code == "io.exists" && mg::sha256Hex(readFile(target)) == kOldSha && leftovers(target).empty(),
           "saveNew, neither step: a file made meanwhile stays");

    // Only these errors of a folder flush mean "not supported"; a real failure or a missing right never does.
    for (const int e : {EINVAL, ENOTSUP, EOPNOTSUPP, ENOSYS}) expect(pf::folderFlushUnsupported(e), "unsupported errno " + std::to_string(e));
    for (const int e : {0, EACCES, EPERM, EIO, ENOSPC, EBADF, EROFS}) expect(!pf::folderFlushUnsupported(e), "other errno " + std::to_string(e));
}

void raceCase(const fs::path& dir) {
    const fs::path target = dir / "race.bin";
    const std::string a(64 * 1024, 'a'), b(64 * 1024, 'b');
    for (int round = 0; round < 20; ++round) {
        std::atomic<bool> go{false};
        bool okA = false, okB = false;
        std::thread ta([&] {
            while (!go) std::this_thread::yield();
            okA = pf::saveAtomic(target, a, {}).ok();
        });
        std::thread tb([&] {
            while (!go) std::this_thread::yield();
            okB = pf::saveAtomic(target, b, {}).ok();
        });
        go = true;
        ta.join();
        tb.join();
        const std::string now = readFile(target);
        expect(okA || okB, "round " + std::to_string(round) + ": at least one writer succeeded");
        expect((okA && now == a) || (okB && now == b), "round " + std::to_string(round) + ": target is one whole content");
        expect(leftovers(target).empty(), "round " + std::to_string(round) + ": no temporary file left");
    }
}

void readCase(const fs::path& dir) {
    const fs::path missing = dir / "missing.txt";
    auto r = pf::readLimited(missing, 100);
    expect(!r.ok() && r.error().code == "io.not_found" &&
               r.error().message.find(mg::pathToUtf8(missing)) != std::string::npos,
           "missing file: io.not_found naming the path");
    std::error_code ec;
    fs::create_directories(dir / "sub", ec);
    r = pf::readLimited(dir / "sub", 100);
    expect(!r.ok() && r.error().code == "io.not_found", "folder: io.not_found");
    writeFile(dir / "ten.txt", "0123456789");
    r = pf::readLimited(dir / "ten.txt", 5);
    expect(!r.ok() && r.error().code == "io.too_large", "over the limit: io.too_large");
    r = pf::readLimited(dir / "ten.txt", 10);
    expect(r.ok() && r.value() == "0123456789", "file at the limit is read");
    writeFile(dir / "empty.txt", "");
    r = pf::readLimited(dir / "empty.txt", 10);
    expect(r.ok() && r.value().empty(), "empty file: empty success");

    // The forwards keep the codes and messages recorded from the pre-MG-1025 code (src/core/project.cpp,
    // src/midi/smf.cpp at e688885ba).
    const std::string m = mg::pathToUtf8(missing);
    const auto t = mg::readText(m);
    expect(!t.ok() && t.error().code == "io.not_found" && t.error().message == "cannot read '" + m + "'",
           "readText missing message");
    const auto t2 = mg::readText(mg::pathToUtf8(dir / "ten.txt"), 5);
    expect(!t2.ok() && t2.error().code == "io.too_large" && t2.error().message == "file exceeds size limit",
           "readText too large message");
    expect(mg::readText(mg::pathToUtf8(dir / "ten.txt")).value() == "0123456789", "readText bytes");
    const auto b = mg::midi::readFileBytes(m);
    expect(!b.ok() && b.error().code == "io.not_found" && b.error().message.rfind("cannot stat '" + m + "': ", 0) == 0,
           "readFileBytes missing message");
    const auto b2 = mg::midi::readFileBytes(mg::pathToUtf8(dir / "ten.txt"), 5);
    expect(!b2.ok() && b2.error().code == "io.too_large" && b2.error().message == "file exceeds size limit",
           "readFileBytes too large message");
    expect(mg::midi::readFileBytes(mg::pathToUtf8(dir / "ten.txt")).value().size() == 10, "readFileBytes bytes");
    // A folder (T025): the forwards keep their pre-MG-1025 results (MSVC: file_size of a folder succeeds with 0, so
    // readText gave an empty success and readFileBytes failed to open; libstdc++/libc++ refuse the size).
    const std::string sub = mg::pathToUtf8(dir / "sub");
    const auto tf = mg::readText(sub);
    const auto bf = mg::midi::readFileBytes(sub);
    if constexpr (pf::kWindows) {
        expect(tf.ok() && tf.value().empty(), "readText folder: empty success as before");
        expect(!bf.ok() && bf.error().code == "io.open" && bf.error().message == "cannot open '" + sub + "'",
               "readFileBytes folder: io.open as before");
    } else {
        expect(!tf.ok() && tf.error().code == "io.not_found", "readText folder: io.not_found as before");
        expect(!bf.ok() && bf.error().code == "io.not_found" && bf.error().message.rfind("cannot stat '", 0) == 0,
               "readFileBytes folder: io.not_found as before");
    }

    const std::string nf = mg::pathToUtf8(dir / "no-such-folder" / "x.mgproj");
    const auto w = mg::writeTextAtomic(nf, "x");
    expect(!w.ok() && w.error().code == "io.open" && w.error().message == "cannot create temporary file for '" + nf + "'",
           "writeTextAtomic open message");
    const auto w2 = mg::midi::writeFileAtomic(nf, {1, 2, 3});
    expect(!w2.ok() && w2.error().code == "io.open" &&
               w2.error().message == "cannot write temporary file for '" + nf + "'",
           "writeFileAtomic open message");
    const std::string ok = mg::pathToUtf8(dir / "fwd.mgproj");
    expect(mg::writeTextAtomic(ok, "one").ok() && mg::writeTextAtomic(ok, "two").ok() &&
               readFile(dir / "fwd.mgproj") == "two" && readFile(dir / "fwd.mgproj.bak") == "one",
           "writeTextAtomic writes and keeps the backup by default");
    expect(mg::midi::writeFileAtomic(mg::pathToUtf8(dir / "fwd.mid"), {0x4d, 0x54}).ok() &&
               readFile(dir / "fwd.mid") == "MT" && !fs::exists(dir / "fwd.mid.bak"),
           "writeFileAtomic writes without a backup");
}

void pathsCase(const fs::path& base) {
    using mg::CaseRule;
    const fs::path ab = base / "a" / "b";
    // Ten or more rows (component prefix, never a string prefix).
    expect(!mg::isInsideDir(base / "a" / "bc" / "x", ab, CaseRule::Exact), "a/bc/x is outside a/b");
    expect(!mg::isInsideDir(ab / ".." / "c", ab, CaseRule::Exact), "a/b/../c is outside a/b");
    expect(mg::isInsideDir(ab, ab, CaseRule::Exact), "the folder itself is inside");
    expect(mg::isInsideDir(ab / "x" / "y", ab, CaseRule::Exact), "a nested file is inside");
    expect(mg::isInsideDir(base / "CASE" / "q" / "x", base / "case" / "Q", CaseRule::Insensitive),
           "Insensitive: other letter case inside");
    expect(!mg::isInsideDir(base / "CASE" / "q" / "x", base / "case" / "Q", CaseRule::Exact),
           "Exact: other letter case outside");
    std::error_code ec;
    const fs::path before = fs::current_path(ec);
    fs::current_path(base, ec);
    expect(mg::isInsideDir(fs::path("rel") / "x", base / "rel", CaseRule::Exact), "relative target resolved");
    expect(!mg::isInsideDir(fs::path("..") / "x", base, CaseRule::Exact), "relative target above the folder");
    fs::current_path(before, ec);
    fs::path trailing = ab;
    trailing += fs::path::preferred_separator;
    expect(mg::isInsideDir(ab / "x", trailing, CaseRule::Exact), "trailing separator on the folder");
    const fs::path uml = base / mg::pathFromUtf8("\xC3\xBC");
    expect(mg::isInsideDir(uml / "x", uml, CaseRule::Exact), "non-ASCII folder");
    expect(!mg::isInsideDir(base / mg::pathFromUtf8("\xC3\xBC" "2") / "x", uml, CaseRule::Exact),
           "non-ASCII prefix is not containment");

    fs::create_directories(base / "home", ec);
    fs::create_directories(base / "outside", ec);
    writeFile(base / "outside" / "f.txt", "f");
    fs::remove(base / "home" / "l", ec);
    fs::create_directory_symlink(base / "outside", base / "home" / "l", ec);
    if (ec) {
        std::cout << "note: directory links unavailable here (" << ec.message() << "); link row skipped\n";
    } else {
        expect(!mg::isInsideDir(base / "home" / "l" / "f.txt", base / "home", CaseRule::Exact),
               "a link inside the folder pointing outside is outside");
    }
    // MG-4721: overlapsDir is true both ways (a is b, a inside b, a holds b), never for a sibling with a shared prefix.
    fs::create_directories(base / "ov" / "ws" / "inner", ec);
    fs::create_directories(base / "ov" / "ws2", ec);
    const fs::path ovWs = base / "ov" / "ws";
    expect(mg::overlapsDir(ovWs, ovWs), "overlapsDir: the folder itself");
    expect(mg::overlapsDir(ovWs / "inner", ovWs), "overlapsDir: a folder inside");
    expect(mg::overlapsDir(base / "ov", ovWs), "overlapsDir: the parent holds the folder");
    expect(mg::overlapsDir(base, ovWs), "overlapsDir: a grandparent holds the folder");
    expect(!mg::overlapsDir(base / "ov" / "ws2", ovWs), "overlapsDir: ws2 is a sibling of ws, not inside or holding it");
    expect(!mg::overlapsDir(ovWs, base / "ov" / "ws2"), "overlapsDir: ws does not hold ws2");
    fs::path ovTrailing = base / "ov";
    ovTrailing += fs::path::preferred_separator;
    expect(mg::overlapsDir(ovTrailing, ovWs), "overlapsDir: a trailing separator on the holder");
    if constexpr (mg::platform::kCaseInsensitiveFileNames) {
        expect(mg::overlapsDir(base / "OV", ovWs), "overlapsDir: the parent in other letter case holds the folder (Windows)");
        expect(mg::overlapsDir(base / "ov" / "WS", ovWs), "overlapsDir: the folder in other letter case (Windows)");
    }
    // MG-4721: holdsByIdentity compares folder identity both ways. Same-spelling rows (coverage only: a path-part check
    // passes them too); the second-path rows below are the identity proof.
    expect(!mg::holdsByIdentity(base / "ov" / "missing", ovWs), "holdsByIdentity: a missing target holds nothing");
    expect(mg::holdsByIdentity(ovWs, ovWs), "holdsByIdentity: the folder itself");
    expect(mg::holdsByIdentity(base / "ov", ovWs), "holdsByIdentity: the parent");
    expect(mg::holdsByIdentity(base, ovWs), "holdsByIdentity: a grandparent");
    expect(mg::holdsByIdentity(ovWs / "inner", ovWs), "holdsByIdentity: a folder inside");
    expect(mg::holdsByIdentity(ovWs / "inner" / "new", ovWs), "holdsByIdentity: a new name inside (nearest existing folder)");
    expect(!mg::holdsByIdentity(base / "ov" / "ws2", ovWs), "holdsByIdentity: a sibling");
#ifdef _WIN32
    {
        // Second paths through the admin share (\\localhost\C$\...), which compare differently by path parts.
        const auto share = [](const fs::path& p) -> fs::path {
            const std::wstring s = fs::absolute(p).make_preferred().wstring();
            if (s.size() < 3 || s[1] != L':' || s[2] != L'\\') {
                return {};
            }
            return fs::path(L"\\\\localhost\\" + s.substr(0, 1) + L"$" + s.substr(2));
        };
        const fs::path parent2 = share(base / "ov"), inner2 = share(ovWs / "inner"), sib2 = share(base / "ov" / "ws2");
        if (parent2.empty() || !fs::exists(parent2, ec)) {
            std::cout << "note: the admin share cannot be opened here; second-path rows skipped\n";
        } else {
            std::error_code eq;
            const bool same = fs::equivalent(parent2, base / "ov", eq);
            expect(!eq && same, "holdsByIdentity: the file system answers identity for the second path (no answer fails)");
            expect(mg::holdsByIdentity(parent2, ovWs), "holdsByIdentity: a second path to the parent");
            expect(mg::holdsByIdentity(inner2, ovWs), "holdsByIdentity: a second path to a folder inside");
            expect(mg::holdsByIdentity(inner2 / "new", ovWs), "holdsByIdentity: a new name under a second path inside");
            expect(!mg::holdsByIdentity(sib2, ovWs), "holdsByIdentity: a second path to a sibling");
        }
    }
#else
    std::cout << "note: second-path rows need the Windows admin share; skipped here\n";
#endif
    expect(mg::pathToGenericUtf8(fs::path("a") / "b" / "c.mid") == "a/b/c.mid", "pathToGenericUtf8 uses /");

    // Repository-root finder.
    fs::create_directories(base / "root" / "x" / "y", ec);
    writeFile(base / "root" / "m.marker", "");
    const auto found = mg::findRepoRoot(base / "root" / "x" / "y", "m.marker");
    expect(found.ok() && found.value() == fs::absolute(base / "root").lexically_normal(), "marker two levels up");
    const auto none = mg::findRepoRoot(base / "root" / "x", "mg-1025-no-such-marker.none");
    expect(!none.ok() && none.error().code == "io.not_found", "no marker: io.not_found");
}


// MG-1025 FR-013 / SC-006 (review residual RR15-0004, CX012-0161): a small fixed song saved through the MIDI byte save
// equals the legacy plain-stream write and a hand-typed byte list; reading it back keeps the event order and digest;
// the reader's size cap and the parser's event cap refuse it; the export path containment holds.
void midiDigestCase(const fs::path& dir) {
    namespace mm = mg::midi;
    // Format 1, one track, PPQ 480: tempo 500000 at 0, note on C4 vel 100 at 0, note off vel 64 at 480, End Of Track.
    const std::vector<std::uint8_t> hand = {
        0x4d, 0x54, 0x68, 0x64, 0x00, 0x00, 0x00, 0x06, 0x00, 0x01, 0x00, 0x01, 0x01, 0xe0,
        0x4d, 0x54, 0x72, 0x6b, 0x00, 0x00, 0x00, 0x14,
        0x00, 0xff, 0x51, 0x03, 0x07, 0xa1, 0x20,
        0x00, 0x90, 0x3c, 0x64,
        0x83, 0x60, 0x80, 0x3c, 0x40,
        0x00, 0xff, 0x2f, 0x00};
    // SHA-256 of `hand`, typed by hand (recorded with coreutils sha256sum over the same 42 bytes, 2026-12-20).
    const std::string kSongSha = "06a06cc9fd2da3955003d1b6f803445b6acac454c23c28afdfca70957d97e43a";

    mm::SmfFile song;
    song.format = 1;
    song.division = 480;
    mm::RawTrack t;
    auto ev = [](mg::Tick tick, std::uint8_t status, std::uint8_t meta, std::vector<std::uint8_t> data) {
        mm::RawEvent e;
        e.tick = tick;
        e.status = status;
        e.metaType = meta;
        e.data = std::move(data);
        return e;
    };
    t.events = {ev(0, 0xFF, 0x51, {0x07, 0xa1, 0x20}), ev(0, 0x90, 0, {0x3c, 0x64}), ev(480, 0x80, 0, {0x3c, 0x40}),
                ev(480, 0xFF, 0x2F, {})};
    song.tracks.push_back(t);
    const std::vector<std::uint8_t> bytes = mm::writeSmf(song);
    expect(bytes == hand, "writeSmf gives the hand-typed bytes");
    expect(mg::sha256Hex(hand) == kSongSha, "hand bytes have the recorded digest");

    std::error_code ec;
    const fs::path outDir = dir / "midi_digest";
    fs::remove_all(outDir, ec);
    fs::create_directories(outDir, ec);
    const fs::path saved = outDir / "song.mid";
    const fs::path legacy = outDir / "legacy.mid";
    expect(mm::writeFileAtomic(mg::pathToUtf8(saved), bytes).ok(), "writeFileAtomic saves the song");
    {  // Frozen copy of the pre-MG-1025 save: the serialized bytes through a plain binary stream.
        std::ofstream o(legacy, std::ios::binary | std::ios::trunc);
        o.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    }
    const auto dSaved = mg::sha256File(mg::pathToUtf8(saved));
    const auto dLegacy = mg::sha256File(mg::pathToUtf8(legacy));
    expect(dSaved.ok() && dSaved.value().first == kSongSha && dSaved.value().second == hand.size(),
           "saved file digest equals the recorded digest");
    expect(dLegacy.ok() && dLegacy.value().first == kSongSha, "legacy write digest equals the recorded digest");
    expect(leftovers(saved).empty(), "no temporary file left by the save");

    // Replay: byte reader + parser, then serialize again.
    const auto back = mm::readFileBytes(mg::pathToUtf8(saved));
    expect(back.ok() && back.value() == hand, "readFileBytes gives the saved bytes");
    if (back.ok()) {
        const auto parsed = mm::readSmf(back.value());
        expect(parsed.ok(), "readSmf parses the saved song");
        if (parsed.ok()) {
            const auto& f = parsed.value();
            bool sameOrder = f.tracks.size() == 1 && f.tracks[0].events.size() == t.events.size();
            for (std::size_t i = 0; sameOrder && i < t.events.size(); ++i) {
                const auto& a = f.tracks[0].events[i];
                const auto& b = t.events[i];
                sameOrder = a.tick == b.tick && a.status == b.status && a.metaType == b.metaType && a.data == b.data;
            }
            expect(sameOrder, "every event read back in its original order");
            expect(mg::sha256Hex(mm::writeSmf(f)) == kSongSha, "replayed song re-serializes to the recorded digest");
        }
        mm::ReadLimits few;
        few.maxEventsTotal = 3;
        const auto refused = mm::readSmf(back.value(), few);
        expect(!refused.ok() && refused.error().code == "midi.too_many_events", "event cap: midi.too_many_events");
    }
    const auto capped = mm::readFileBytes(mg::pathToUtf8(saved), hand.size() - 1);
    expect(!capped.ok() && capped.error().code == "io.too_large", "size cap: io.too_large and no content");

    // Path checks: the export target is inside its folder; a `..` path leaving it is not.
    expect(mg::isInsideDir(saved, outDir, mg::CaseRule::Exact), "export path inside its folder");
    expect(!mg::isInsideDir(outDir / ".." / "escape.mid", outDir, mg::CaseRule::Exact), "`..` path outside");
}

// MG-3838: the full flush counts of one durable save over an existing file.
pf::DurableFlushCounts saveCounts(const fs::path& target, const std::string& bytes) {
    writeFile(target, kOld);
    const auto before = pf::durableFlushCounts();
    const auto st = pf::saveAtomic(target, bytes);
    expect(st.ok(), "durable save succeeds");
    const auto after = pf::durableFlushCounts();
    pf::DurableFlushCounts d;
    d.fullAsked = after.fullAsked - before.fullAsked;
    d.fullRefused = after.fullRefused - before.fullRefused;
    d.plain = after.plain - before.plain;
    return d;
}

// The macOS check: the save asked the drive to empty its cache for the file and for its folder.
bool fullFlushOnFileAndFolder(const pf::DurableFlushCounts& d) { return d.fullAsked >= 2; }

void fullFlushCase(const fs::path& dir) {
    const fs::path target = dir / "song.mgproj";
    const auto real = saveCounts(target, "new contents\n");
    pf::setPlainFlushOnlyForTest(true);  // planted: what an fsync-only build does
    const auto planted = saveCounts(target, "planted contents\n");
    pf::setPlainFlushOnlyForTest(false);
    expect(readFile(target) == "planted contents\n", "the planted save still saves");
    std::cout << "full_flush: real fullAsked=" << real.fullAsked << " fullRefused=" << real.fullRefused << " plain=" << real.plain
              << "; planted fullAsked=" << planted.fullAsked << " plain=" << planted.plain << "\n";
#if defined(__APPLE__)
    expect(fullFlushOnFileAndFolder(real), "macOS: the durable save asks for a full flush of the file and of its folder");
    expect(real.plain == real.fullRefused, "macOS: a plain flush runs only after a refused full flush");
    expect(!fullFlushOnFileAndFolder(planted), "macOS: the planted fsync-only save is rejected by the same check");
    expect(planted.plain >= 2, "macOS: the planted save flushed with fsync");
    std::cout << "full_flush: planted fsync-only save rejected\n";
#elif defined(_WIN32)
    expect(real.fullAsked == 0 && real.fullRefused == 0 && real.plain == 0, "Windows: the flush path is not counted");
    expect(!fullFlushOnFileAndFolder(real) && !fullFlushOnFileAndFolder(planted), "Windows: no full flush is counted");
    std::cout << "full_flush: skipped on Windows (its flush path is unchanged)\n";
#else
    expect(real.fullAsked == 0 && real.fullRefused == 0, "Linux: no full flush");
    expect(real.plain >= 2, "Linux: fsync of the file and of its folder");
    expect(!fullFlushOnFileAndFolder(planted), "Linux: the check never passes without a full flush");
#endif
}

void cutOffCase(const fs::path& dir) {
#if defined(_WIN32)
    (void)dir;
    std::cout << "cut_off: skipped on Windows (no file size limit)\n";
#else
    const fs::path target = dir / "song.mgproj";
    writeFile(target, kOld);
    rlimit old{};
    expect(::getrlimit(RLIMIT_FSIZE, &old) == 0, "getrlimit");
    rlimit small = old;
    small.rlim_cur = 4096;  // above the old file, below the new one
    if (old.rlim_cur != RLIM_INFINITY && old.rlim_cur < small.rlim_cur) small.rlim_cur = old.rlim_cur;
    const auto oldHandler = std::signal(SIGXFSZ, SIG_IGN);
    expect(::setrlimit(RLIMIT_FSIZE, &small) == 0, "setrlimit");
    const auto st = pf::saveAtomic(target, std::string(64 * 1024, 'x'));
    ::setrlimit(RLIMIT_FSIZE, &old);
    std::signal(SIGXFSZ, oldHandler);
    expect(!st.ok(), "the cut-off save fails");
    if (!st.ok()) std::cout << "cut_off: refused with " << st.error().code << "\n";
    expect(mg::sha256Hex(readFile(target)) == kOldSha, "the original is byte-identical after the cut-off save");
    expect(leftovers(target).empty(), "no partial or temporary file after the cut-off save");
#endif
}

// MG-4970 FR-006: the computer's mark makes the temporary name 17 characters longer. Where only the name without it fits (260
// characters of a path on Windows, 255 bytes of a name elsewhere), the save still works, and leaves nothing.
void longNameCase(const fs::path& dir) {
    std::error_code ec;
#ifdef _WIN32
    const std::size_t before = fs::absolute(dir, ec).native().size() + 1;
    const std::size_t size = before < 200 ? 240 - before : 0;
    expect(size > 20, "MG-4970: the test's folder leaves room for a long name");
#else
    const std::size_t size = 232;
#endif
    if (size < 21) return;
    const fs::path target = dir / (std::string(size - 4, 'n') + ".mid");
    writeFile(target, kOld);
    const auto st = pf::saveAtomic(target, "new\n", {true});
    expect(st.ok() && readFile(target) == "new\n", "MG-4970: a save near the length limit works: " + (st.ok() ? std::string() : st.error().message));
    expect(leftovers(target).empty(), "MG-4970: and leaves no temporary file");
}

// A name without a UTF-8 form, as after a program cut a long name inside an emoji: half a character pair, or on Linux a single byte.
fs::path damagedName() {
#ifdef _WIN32
    return fs::path(std::wstring(1, static_cast<wchar_t>(0xD800)));
#else
    return fs::path(std::string(1, static_cast<char>(0xFF)));
#endif
}

// MG-4970 FR-004: a file with a damaged name lies beside the target.
void damagedNameCase(const fs::path& dir) {
    std::error_code ec;
    const fs::path folder = dir / "damaged";
    fs::remove_all(folder, ec);
    fs::create_directories(folder, ec);
    const fs::path half = damagedName();
    long long gone = 0;
    for (long long id = 999999937; id < 999999999 && !gone; ++id)
        if (pf::processKnownGone(id)) gone = id;
    const std::string start = ".clip.mid." + pf::computerMark() + "." + std::to_string(gone);
    fs::path like = start + "-3";  // like a leftover's name, up to the damage
    like += half;
    like += ".tmp";
    const std::vector<fs::path> theirs = {folder / half, folder / like};
    for (const auto& p : theirs) {
        writeFile(p, "theirs");
        if (!fs::exists(p, ec)) {
            std::cout << "MG-4970: not shown, this disk takes no damaged names\n";
            return;
        }
        makeOld(p, 8 * kDay);
    }
    const fs::path stale = folder / (start + "-3.tmp"), target = folder / "clip.mid";
    writeFile(stale, "half");
    makeOld(stale, 8 * kDay);
    std::string said;
    try {
        const auto st = pf::saveAtomic(target, "new\n", {});
        if (!st.ok()) said = st.error().message;
    } catch (const std::exception& e) {
        said = std::string("thrown: ") + e.what();
    }
    expect(said.empty() && readFile(target) == "new\n", "MG-4970: a save beside a file with a damaged name works: " + said);
    for (const auto& p : theirs) expect(readFile(p) == "theirs", "MG-4970: a file with a damaged name is kept");
    expect(!fs::exists(stale, ec), "MG-4970: an old leftover in the same folder is still removed");
    fs::remove_all(folder, ec);  // no such name stays in the build folder
}

// MG-4970 FR-007 (ruling 492): the target itself, or the file that keeps a folder from its new name, has a damaged name. Nothing is
// thrown, and the message shows the name with U+FFFD for the damaged part.
void damagedTargetCase(const fs::path& dir) {
    std::error_code ec;
    const fs::path folder = dir / "target";
    fs::remove_all(folder, ec);
    fs::create_directories(folder, ec);
    fs::path name(u"\U0001F600");  // a whole pair stays as it is
    name += damagedName();
    name += ".mid";
    writeFile(folder / name, kOld);
    if (!fs::exists(folder / name, ec)) {
        std::cout << "MG-4970: not shown, this disk takes no damaged names\n";
        return;
    }
    const auto said = [](const std::function<mg::Status()>& step) {
        try {
            const auto st = step();
            return st.ok() ? std::string() : st.error().code + " " + st.error().message;
        } catch (const std::exception& e) {
            return std::string("thrown: ") + e.what();
        }
    };
    std::string text = said([&] { return pf::saveAtomic(folder / name, "new\n", {}); });
    expect(text.empty() && readFile(folder / name) == "new\n", "MG-4970: a save to a damaged name works: " + text);
    pf::SaveOptions fails;
    fails.failAt = pf::SaveStep::Write;
    text = said([&] { return pf::saveAtomic(folder / name, "lost\n", fails); });
    expect(text.rfind("io.write ", 0) == 0 && readFile(folder / name) == "new\n", "MG-4970: a save to it that fails says so: " + text);
#ifdef _WIN32
    const std::string shown = "\xF0\x9F\x98\x80\xEF\xBF\xBD.mid";
    expect(text.find(shown) != std::string::npos, "MG-4970: the message shows the name as far as it goes: " + text);
    const HANDLE held = CreateFileW((folder / name).c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    expect(held != INVALID_HANDLE_VALUE, "MG-4970: the file is held open");
    text = said([&] { return pf::renameFolder(folder, dir / "renamed"); });
    if (held != INVALID_HANDLE_VALUE) CloseHandle(held);
    expect(text == "io.rename another program has " + shown + " open", "MG-4970: a folder that can't be renamed names the held file: " + text);
    expect(fs::exists(folder / name, ec), "MG-4970: that folder stays where it is");
    fs::remove_all(dir / "renamed", ec);
#endif
    fs::remove_all(folder, ec);  // no such name stays in the build folder
}

// MG-4970 SC-003, by hand and in no test: what the look into the folder costs one save.
void timingCase(const fs::path& dir) {
    using Clock = std::chrono::steady_clock;
    std::error_code ec;
    const auto median = [&](const fs::path& target) {
        std::vector<double> ms;
        for (int i = 0; i < 101; ++i) {
            const auto t = Clock::now();
            expect(pf::saveAtomic(target, "some bytes\n", {}).ok(), "the timed save works");
            ms.push_back(std::chrono::duration<double, std::milli>(Clock::now() - t).count());
        }
        std::sort(ms.begin(), ms.end());
        return ms[50];
    };
    for (int files : {0, 1000, 10000}) {
        const fs::path d = dir / ("beside-" + std::to_string(files));
        fs::remove_all(d, ec);
        fs::create_directories(d, ec);
        for (int i = 0; i < files; ++i) writeFile(d / ("clip-" + std::to_string(i) + ".mid"), "x");
        std::cout << "one save beside " << files << " files: median " << median(d / "song.mid") << " ms of 101\n";
        fs::remove_all(d, ec);
    }
}

}  // namespace

// MG-4721 FR-012 (Mac run at 723199c306, ALB-084): the removal call given a link written with a trailing separator ("link/", and
// "link\" on Windows) refuses it like "link"; the folder behind the link keeps its file.
void removeFolderLinkCase(const fs::path& dir) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir / "real", ec);
    writeFile(dir / "real" / "keep.txt", "kept\n");
    const fs::path link = dir / "link";
    fs::create_directory_symlink(dir / "real", link, ec);
#ifdef _WIN32
    if (ec) {  // without the right to make symbolic links: a junction
        const char* comspec = std::getenv("ComSpec");
        mgh::RunSpec spec;
        spec.program = comspec ? comspec : "C:\\Windows\\System32\\cmd.exe";
        spec.args = {"/c", "mklink", "/J", mg::pathToUtf8(fs::path(link).make_preferred()), mg::pathToUtf8(fs::path(dir / "real").make_preferred())};
        spec.timeoutSeconds = 60;
        (void)mgh::run(spec);
    }
#endif
    if (!fs::is_regular_file(link / "keep.txt", ec)) {
        std::cout << "ALB-084 skipped: directory links cannot be made here\n";
        return;
    }
    std::vector<fs::path> spellings = {link / "", fs::path(link.native() + fs::path::string_type(1, fs::path::value_type('/')))};
#ifdef _WIN32
    spellings.push_back(fs::path(link.native() + fs::path::string_type(1, fs::path::value_type('\\'))));
#endif
    for (const auto& p : spellings) {
        const mg::platform::FolderRemoval r = mg::platform::removeFolderWhole(p);
        expect(!r.folderGone && r.removed.empty() && r.reason.find("never followed") != std::string::npos,
               "ALB-084 '" + mg::pathToUtf8(p) + "' is refused as a link (reason: " + r.reason + ", removed " + std::to_string(r.removed.size()) + ")");
        expect(fs::is_regular_file(dir / "real" / "keep.txt", ec) &&
                   fs::exists(link, ec),
               "ALB-084 after '" + mg::pathToUtf8(p) + "' the link and the file behind it are kept");
    }
    fs::remove(link, ec);  // the link only
}

MG_TEST_MAIN_ARGS(util_file_io_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const fs::path dir = workDir(argc, argv);
    if (mode == "faults")
        faultsCase(dir);
    else if (mode == "kill") {
        std::error_code ec;
        killCase(dir, fs::absolute(fs::path(argv[0]), ec));
    } else if (mode == "kill_child") {
        killChildCase(dir, argc > 3 && std::string(argv[3]) == "replace");
        return 3;  // reached only if the pause returned
    } else if (mode == "replace") {
        std::error_code ec;
        replaceCase(dir);
        killCase(dir, fs::absolute(fs::path(argv[0]), ec), true);
    } else if (mode == "place")
        placeCase(dir);
    else if (mode == "race")
        raceCase(dir);
    else if (mode == "read")
        readCase(dir);
    else if (mode == "paths")
        pathsCase(dir);
    else if (mode == "midi_digest")
        midiDigestCase(dir);
    else if (mode == "full_flush")
        fullFlushCase(dir);
    else if (mode == "cut_off")
        cutOffCase(dir);
    else if (mode == "leftovers") {
        std::error_code ec;
        leftoversCase(dir, fs::absolute(fs::path(argv[0]), ec));
    } else if (mode == "long_name")
        longNameCase(dir);
    else if (mode == "damaged_name")
        damagedNameCase(dir);
    else if (mode == "damaged_target")
        damagedTargetCase(dir);
    else if (mode == "timing")
        timingCase(dir);
    else if (mode == "remove_folder_link")
        removeFolderLinkCase(dir);
    else {
        std::cerr << "usage: util_file_io_check faults|kill|kill_child|replace|place|race|read|paths|midi_digest|full_flush|cut_off|leftovers|long_name|damaged_name|damaged_target|timing|remove_folder_link <work>\n";
        return 2;
    }
    if (g_failures) return 1;
    std::cout << "file_io_check: OK\n";
    return 0;
}
