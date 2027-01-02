// Platform seam, portable part (MG-986): newline conversion and the program runner built on runShellPipe; the
// portable steps of the atomic writer and the bounded reader (MG-1025).
#include "midigenesis/core/platform.h"
#include "midigenesis/core/checked_replace.h"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <exception>
#include <fstream>
#include <iterator>
#include <mutex>
#include <random>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#include "midigenesis/core/fnv.h"
#include "midigenesis/core/text.h"

namespace mg::platform {

namespace {

std::atomic<unsigned long long> tempCounter{0};

std::filesystem::path tempFile(const char* tag) {
    static const unsigned long long seed = std::random_device{}();
    std::error_code ec;
    auto dir = std::filesystem::temp_directory_path(ec);
    if (ec) dir = std::filesystem::current_path(ec);
    return dir / ("mg_platform_" + std::to_string(seed) + "_" + std::to_string(++tempCounter) + "_" + tag + ".tmp");
}

std::string utf8Path(const std::filesystem::path& p) {
    const std::u8string s = p.generic_u8string();
    return std::string(s.begin(), s.end());
}

bool writeBytes(const std::filesystem::path& p, const std::string& bytes) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}

std::string readBytes(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return {};
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

}  // namespace

std::string toTextNewlines(std::string_view lf) {
    if constexpr (!kWindows) {
        return std::string(lf);
    } else {
        std::string out;
        out.reserve(lf.size() + lf.size() / 32);
        for (char c : lf) {
            if (c == '\n') out += '\r';
            out += c;
        }
        return out;
    }
}

const char* stopOutcomeName(StopOutcome outcome) {
    switch (outcome) {
        case StopOutcome::stopped: return "stopped";
        case StopOutcome::not_alive: return "not_alive";
        case StopOutcome::pid_reused: return "pid_reused";
        case StopOutcome::failed: return "failed";
    }
    return "failed";
}

const char* runKindName(RunKind kind) {
    switch (kind) {
        case RunKind::Exited: return "exited";
        case RunKind::Timeout: return "timeout";
        case RunKind::StartFailed: return "start_failed";
        case RunKind::OutputCap: return "output_cap";
    }
    return "start_failed";
}

CommandResult runCommand(const std::string& program, const std::vector<std::string>& args,
                         const CommandOptions& options) {
    CommandResult res;
    if (program.empty()) return res;
    auto qp = quoteArgument(program);
    if (!qp) return res;
    std::string cmd = *qp;
    for (const auto& a : args) {
        auto q = quoteArgument(a);
        if (!q) return res;
        cmd += " " + *q;
    }
    std::filesystem::path in, err = tempFile("err");
    std::error_code ec;
    const auto cleanup = [&] {
        if (!in.empty()) std::filesystem::remove(in, ec);
        std::filesystem::remove(err, ec);
    };
    if (options.stdinText) {
        in = tempFile("in");
        auto qi = quoteArgument(utf8Path(in));
        if (!qi || !writeBytes(in, *options.stdinText)) {
            cleanup();
            return res;
        }
        cmd += " <" + *qi;
    }
    auto qe = quoteArgument(utf8Path(err));
    if (!qe) {
        cleanup();
        return res;
    }
    cmd += " 2>" + *qe;

    // MG-1200 (FR-017): no process-wide state. The working directory and the environment overrides go to the child's
    // own shell as a prefix of the command line; this process's current directory and environment never change.
    std::string prefix;
    for (const auto& [name, value] : options.environment) {
        if (name.empty() || name.find_first_of("=\r\n") != std::string::npos || name.find('\0') != std::string::npos) {
            cleanup();
            return res;
        }
        if constexpr (kWindows) {
            // set "NAME=value": inside the quotes the shell keeps & | < > ^ literally (quoteArgument refuses " and %)
            auto q = quoteArgument(name + "=" + value);
            if (!q) {
                cleanup();
                return res;
            }
            prefix += "set " + *q + " && ";
        } else {
            auto q = quoteArgument(name + "=" + value);
            if (!q) {
                cleanup();
                return res;
            }
            prefix += (prefix.empty() ? "env " : "") + *q + " ";
        }
    }
    if (options.workingDirectory) {
        if (!std::filesystem::is_directory(*options.workingDirectory, ec)) {
            cleanup();
            return res;
        }
        std::filesystem::path dir = std::filesystem::absolute(*options.workingDirectory, ec);
        if (ec) {
            cleanup();
            return res;
        }
        dir.make_preferred();
        std::string d = utf8Path(dir);
        if constexpr (kWindows) {
            for (auto& c : d)
                if (c == '/') c = '\\';
        }
        while (d.size() > 1 && (d.back() == '/' || d.back() == '\\') && !(d.size() == 3 && d[1] == ':')) d.pop_back();
        auto qd = quoteArgument(d);
        if (!qd) {
            cleanup();
            return res;
        }
        prefix = (kWindows ? "cd /d " : "cd ") + *qd + " && " + prefix;
    }
    PipeResult p = runShellPipe(prefix + cmd);
    res.exitCode = p.exitCode;
    res.out = std::move(p.out);
    if (options.captureStderr) res.err = readBytes(err);
    cleanup();
    return res;
}

// ---- atomic save and bounded read (MG-1025) ----------------------------------------------------------------------
namespace detail {
// Defined once per platform (platform_windows.cpp / platform_posix.cpp).
unsigned long currentProcessId();
std::string computerName();    // MG-4970; "" when it cannot be read
std::string installationId();  // MG-4970; "" when it cannot be read
// Creates `tmp` (fails if it exists), writes all bytes and flushes them to the device. 0 ok, 1 create failed, 2 write
// failed, 3 flush or close failed; `sys` gets the system message. The fault switch acts at the named step.
int writeNewFileDurably(const std::filesystem::path& tmp, std::string_view bytes, SaveStep failAt, std::string& sys);
// Flushes the existing file `path` to the device. 0 ok, 3 open, flush or close failed (MG-1282).
int flushFileDurably(const std::filesystem::path& path, std::string& sys);
// How a file stands (Windows): Held also when it is free at this moment, because the step before failed for some reason; Refused:
// read-only, or the right is missing. A folder: Held also when no file in it is open.
enum class Standing { Missing, Refused, Free, Held };
Standing standingOf(const std::filesystem::path& path);
// Replaces `target` with `tmp`. 0 ok, 1 replace failed (tmp still there), 2 replaced but the folder flush failed.
int replaceDurably(const std::filesystem::path& tmp, const std::filesystem::path& target, std::string& sys);
// Flushes a file's naming to the device after it was renamed or linked (MG-1282). 0 ok or not supported by this disk,
// 2 failed. Windows: flushes the file itself, which is needed only after a hard link (its renames are write-through).
int flushNaming(const std::filesystem::path& target, std::string& sys);
FileState fileStateNow(const std::filesystem::path& path, bool forWriting);  // MG-4859: what the system says
// Renames `tmp` to `target` unless that name is taken, in one system step. 0 ok, 1 the name is taken, 2 not supported
// here, 3 failed (MG-1282).
int renameExclusive(const std::filesystem::path& tmp, const std::filesystem::path& target, std::string& sys);
// MG-4880: opens `path` so that no other program can open it for writing while the result lives (Windows: read,
// sharing read only); null when that is not possible now (another program has it open for writing). POSIX has no such
// hold: a non-null token.
std::shared_ptr<void> holdWithoutWriters(const std::filesystem::path& path, std::string& sys);
// Appends bytes at the end of `path` (created when missing) and flushes to the device. 0 ok, 1 open failed, 2 write
// failed or short, 3 flush or close failed, 4 disk full (MG-1079 amendment 003).
int appendFileDurably(const std::filesystem::path& path, std::string_view bytes, AppendFault failAt, bool flush, std::string& sys, AppendReport& report);

// MG-3838: the durable flush counts (kind 0 full asked, 1 full refused, 2 plain) and the plant switch, read by
// platform_posix.cpp; Windows never calls them.
std::atomic<std::uint64_t> flushCounts[3] = {};
void noteFlush(int kind) { flushCounts[kind].fetch_add(1, std::memory_order_relaxed); }
std::atomic<bool> plainOnly{false};
bool plainFlushOnly() { return plainOnly.load(std::memory_order_relaxed); }
}  // namespace detail

namespace {
thread_local std::chrono::milliseconds heldFileWait{2500};
}  // namespace

std::chrono::milliseconds setHeldFileWait(std::chrono::milliseconds limit) { return std::exchange(heldFileWait, limit); }

PersonFileWait::PersonFileWait() : HeldFileWait(std::chrono::milliseconds(heldFileWait < std::chrono::milliseconds(2500) ? 1000 : 5000)) {}

namespace {
std::mutex onlineOnlyMutex;
std::filesystem::path onlineOnlyFile;
}  // namespace
void setOnlineOnlyForTest(const std::filesystem::path& path) {
    const std::lock_guard<std::mutex> hold(onlineOnlyMutex);
    onlineOnlyFile = path;
}
FileState fileStateNow(const std::filesystem::path& path, bool forWriting) {
    {
        const std::lock_guard<std::mutex> hold(onlineOnlyMutex);
        if (!onlineOnlyFile.empty() && onlineOnlyFile == path) return FileState::OnlineOnly;
    }
    return detail::fileStateNow(path, forWriting);
}

namespace {
// `renames`: the step renames a folder, so a hold that no look at its files shows counts, too. For every other step a folder without an open
// file isn't held: it only lies where a file should be, and that is answered at once.
bool tryWhile(const std::vector<std::filesystem::path>& files, const std::function<bool()>& step, bool renames) {
    using Clock = std::chrono::steady_clock;
    using std::chrono::milliseconds;
    if (step()) return true;
    if constexpr (!kWindows) return false;
    const auto start = Clock::now();
    auto tried = start;  // when the last try began; the first one was before
    bool wasHeld = false;
    for (milliseconds pause{1};; pause = std::min(pause * 2, milliseconds(50))) {
        bool held = false, there = false, refused = false;
        for (const auto& f : files) {
            detail::Standing s = detail::standingOf(f);
            std::error_code ec;
            if (!renames && std::filesystem::is_directory(f, ec)) s = heldFile(f).empty() ? detail::Standing::Free : detail::Standing::Held;
            held = held || s == detail::Standing::Held;
            there = there || s != detail::Standing::Missing;
            refused = refused || s == detail::Standing::Refused;
        }
        held = held && !refused;
        // A hold can end between the try and the look: then the limit of a hold still counts for one more try.
        const milliseconds limit = held || (there && wasHeld) ? heldFileWait : there ? std::min(heldFileWait, milliseconds(31)) : milliseconds(0);
        wasHeld = held;
        // The time is over only after a try that began when it was over: on a busy machine the try or the look before can itself take seconds,
        // and the hold can have ended meanwhile.
        if (limit.count() <= 0 || tried - start >= limit) return false;
        const auto left = limit - (Clock::now() - start);
        if (left.count() > 0) std::this_thread::sleep_for(std::min<Clock::duration>(pause, left));
        tried = Clock::now();
        if (step()) return true;
    }
}
}  // namespace

bool tryWhileHeld(const std::vector<std::filesystem::path>& files, const std::function<bool()>& step) { return tryWhile(files, step, false); }

namespace {

// The path for a message. On Windows a name can hold half a character pair, which has no UTF-8 form: u8string() then throws (MG-4970), and
// each such half is shown as U+FFFD.
std::string nativeUtf8(const std::filesystem::path& p) {
    std::u8string s;
    try {
        s = p.u8string();
    } catch (const std::system_error&) {
        std::u16string units = p.u16string();
        const auto within = [&](std::size_t i, int from, int to) { return i < units.size() && units[i] >= from && units[i] <= to; };
        for (std::size_t i = 0; i < units.size(); ++i) {
            if (within(i, 0xD800, 0xDBFF) && within(i + 1, 0xDC00, 0xDFFF)) ++i;  // a whole pair
            else if (within(i, 0xD800, 0xDFFF)) units[i] = 0xFFFD;
        }
        s = std::filesystem::path(units).u8string();
    }
    return std::string(s.begin(), s.end());
}

}  // namespace

mg::Status renameFolder(const std::filesystem::path& from, const std::filesystem::path& to) {
    const HeldFileWait limit(std::max(heldFileWait, std::chrono::milliseconds(1000)));
    std::error_code ec;
    (void)tryWhile({from}, [&] {
        std::filesystem::rename(from, to, ec);
        std::error_code none;
        return ec != std::errc::permission_denied || std::filesystem::exists(to, none);  // a taken name is no hold
    }, true);
    if (!ec) return mg::okStatus();
    const std::string held = nativeUtf8(heldFile(from).filename());
    return mg::Status::fail("io.rename", held.empty() ? ec.message() : "another program has " + held + " open");
}

mg::Status renameFileNoReplace(const std::filesystem::path& from, const std::filesystem::path& to) {
    std::string sys;
    int rc = 3;
    (void)tryWhileHeld({from}, [&] {
        sys.clear();
        rc = detail::renameExclusive(from, to, sys);
        if (rc == 2) {  // no such step here: look first, then rename (a name taken in between is replaced, as before MG-4496)
            std::error_code ec;
            if (std::filesystem::exists(to, ec)) {
                rc = 1;
            } else {
                std::filesystem::rename(from, to, ec);
                rc = ec ? 3 : 0;
                if (ec) sys = ec.message();
            }
        }
        return rc != 3;
    });
    if (rc == 0) return mg::okStatus();
    if (rc == 1) return mg::Status::fail("io.exists", "the name is taken");
    return mg::Status::fail("io.rename", heldFile(from).empty() ? sys : std::string(kHeldText));
}

DurableFlushCounts durableFlushCounts() {
    DurableFlushCounts c;
    c.fullAsked = detail::flushCounts[0].load();
    c.fullRefused = detail::flushCounts[1].load();
    c.plain = detail::flushCounts[2].load();
    return c;
}
void setPlainFlushOnlyForTest(bool on) { detail::plainOnly.store(on); }

long long currentProcessId() { return static_cast<long long>(detail::currentProcessId()); }

std::string computerMark(std::string_view name, std::string_view installation) {
    if (name.empty() || installation.empty()) return {};
    std::uint64_t h = fnv1a64(text::asciiLower(std::string(name) + '\n' + std::string(installation)), kMgFnvBasis);  // MG-1026
    static const char* hex = "0123456789abcdef";
    std::string s(16, '0');
    for (int i = 15; i >= 0; --i, h >>= 4) s[static_cast<std::size_t>(i)] = hex[h & 0xF];
    return s;
}

std::string computerMark() {
    static const std::string mark = computerMark(detail::computerName(), detail::installationId());
    return mark;
}

namespace {

std::atomic<unsigned long long> saveCounter{0};

std::string withSystem(std::string message, const std::string& sys) {
    if (!sys.empty()) message += ": " + sys;
    return message;
}

// MG-4970: the temporary files `.<name>.<this computer's mark>.<pid>-<n>.tmp` of earlier saves of `target` that were stopped
// inside their write. Only plain files of exactly that name, of a process known gone and not this one, and at least 7 days old: a
// save stopped right before its rename leaves the newest bytes only there. Every error is ignored. Names are compared as the system
// gives them: on Windows a name with half a character pair has no UTF-8 form.
constexpr auto kKeepStoppedSave = std::chrono::hours(7 * 24);

void clearStoppedSaves(const std::filesystem::path& target) try {
    namespace fs = std::filesystem;
    using Name = fs::path::string_type;
    const std::string mark = computerMark();
    if (mark.empty()) return;  // another computer's file could not be told apart
    fs::path start = ".";
    start += target.filename();
    start += "." + mark + ".";
    const Name prefix = start.native(), ending = fs::path(".tmp").native();
    const long long self = static_cast<long long>(detail::currentProcessId());
    std::error_code ec;
    const fs::path folder = target.parent_path().empty() ? fs::path(".") : target.parent_path();
    fs::directory_iterator it(folder, ec), end;
    std::vector<fs::path> stale;
    for (; !ec && it != end; it.increment(ec)) {
        const Name n = it->path().filename().native();
        if (n.size() <= prefix.size() + 4 || n.compare(0, prefix.size(), prefix) != 0 || n.compare(n.size() - 4, 4, ending) != 0) continue;
        const Name mid = n.substr(prefix.size(), n.size() - prefix.size() - 4);  // <pid>-<n>
        const std::size_t dash = mid.find(Name::value_type('-'));
        const auto digits = [](const Name& s) {
            return !s.empty() && s.size() <= 18 && std::all_of(s.begin(), s.end(), [](Name::value_type c) { return c >= '0' && c <= '9'; });
        };
        if (dash == Name::npos || !digits(mid.substr(0, dash)) || !digits(mid.substr(dash + 1))) continue;
        std::error_code sec;
        if (!fs::is_regular_file(fs::symlink_status(it->path(), sec))) continue;
        const auto written = fs::last_write_time(it->path(), sec);
        if (sec || written > fs::file_time_type::clock::now() - kKeepStoppedSave) continue;
        const long long pid = std::stoll(mid.substr(0, dash));
        if (pid != self && processKnownGone(pid)) stale.push_back(it->path());
    }
    for (const auto& p : stale) {
        std::error_code rec;
        fs::remove(p, rec);
    }
} catch (const std::exception&) {  // the save goes on, with nothing or not everything cleared
}

// A new name for a temporary file of a save of `target`, beside it. `mark`: this computer's (MG-4970), or empty.
std::filesystem::path temporaryName(const std::filesystem::path& target, const std::string& mark) {
    std::filesystem::path n = ".";
    n += target.filename();
    if (!mark.empty()) n += "." + mark;
    n += "." + std::to_string(detail::currentProcessId()) + "-" + std::to_string(++saveCounter) + ".tmp";
    return target.parent_path() / n;
}

// MG-4759: `bak` becomes a copy of `target`, first written whole as `copy`, so that a stop or a full disk costs no older backup.
// False with the system's reason: `bak` is as it was and `copy` is gone.
bool backUp(const std::filesystem::path& target, const std::filesystem::path& copy, const std::filesystem::path& bak, std::string& sys) {
    namespace fs = std::filesystem;
    std::error_code ec;
    (void)tryWhileHeld({target}, [&] {  // MG-4859: also a file that another program doesn't let be read
        fs::copy_file(target, copy, ec);
        return ec != std::errc::permission_denied;
    });
    const bool held = ec == std::errc::permission_denied && !heldFile(target).empty();
    if (!ec) fs::permissions(copy, fs::perms::owner_write, fs::perm_options::add, ec);  // the copy of a read-only file must be replaceable later
    if (ec) sys = held ? std::string(kHeldText) : ec.message();
    else if (detail::flushFileDurably(copy, sys) == 0 && detail::replaceDurably(copy, bak, sys) != 1) return true;
    fs::remove(copy, ec);
    return false;
}

// Writes the new temporary file of a save, beside its target, and says where it is. `mark` is cleared when the name was too long with
// it. The codes are writeNewFileDurably's.
int writeBeside(const std::filesystem::path& target, std::string_view bytes, const SaveOptions& options, std::filesystem::path& tmp, std::string& mark, std::string& sys) {
    if (options.clearStopped) clearStoppedSaves(target);
    mark = computerMark();
    tmp = temporaryName(target, mark);  // MG-4970
    const int step = detail::writeNewFileDurably(tmp, bytes, options.failAt, sys);
    if (step != 1 || mark.empty()) return step;
    mark.clear();  // MG-4970 FR-006: the mark can make the name too long for the system; the name without it is shorter
    tmp = temporaryName(target, mark);
    return detail::writeNewFileDurably(tmp, bytes, options.failAt, sys);
}

// MG-4760: the process-wide test fault of the saves. `on` keeps the usual path free of the lock.
std::atomic<bool> saveFaultOn{false};
std::mutex saveFaultMutex;
SaveStep saveFaultStep = SaveStep::None;
std::filesystem::path saveFaultName;
std::filesystem::path beforeSaveName;
std::function<void()> beforeSave;

SaveStep testFaultFor(const std::filesystem::path& target) {
    if (!saveFaultOn.load()) return SaveStep::None;
    std::function<void()> before;
    SaveStep step = SaveStep::None;
    {
        const std::lock_guard<std::mutex> lock(saveFaultMutex);
        if (beforeSave && target.filename() == beforeSaveName) before.swap(beforeSave);
        if (target.filename() == saveFaultName) step = saveFaultStep;
    }
    if (before) before();
    return step;
}

}  // namespace

void setSaveFaultForTest(SaveStep step, const std::filesystem::path& fileName) {
    const std::lock_guard<std::mutex> lock(saveFaultMutex);
    saveFaultStep = step;
    saveFaultName = fileName;
    saveFaultOn.store(step != SaveStep::None || beforeSave);
}

void setBeforeSaveForTest(const std::filesystem::path& fileName, std::function<void()> before) {
    const std::lock_guard<std::mutex> lock(saveFaultMutex);
    beforeSaveName = fileName;
    beforeSave = std::move(before);
    saveFaultOn.store(saveFaultStep != SaveStep::None || beforeSave);
}

mg::Status saveAtomic(const std::filesystem::path& target, std::string_view bytes, const SaveOptions& options) {
    namespace fs = std::filesystem;
    if (const SaveStep fault = testFaultFor(target); fault != SaveStep::None && options.failAt == SaveStep::None) {
        SaveOptions failing = options;
        failing.failAt = fault;
        return saveAtomic(target, bytes, failing);
    }
    const std::string where = nativeUtf8(target);
    if (target.filename().empty()) return mg::Status::fail("io.open", "cannot create a temporary file for '" + where + "'");
    fs::path tmp;
    std::string mark;
    const auto discard = [&tmp]() {
        std::error_code ec;
        fs::remove(tmp, ec);
    };

    std::string sys;
    switch (writeBeside(target, bytes, options, tmp, mark, sys)) {
        case 0: break;
        case 1: return mg::Status::fail("io.open", withSystem("cannot create a temporary file for '" + where + "'", sys));
        case 2: discard(); return mg::Status::fail("io.write", withSystem("cannot write '" + where + "'", sys));
        default: discard(); return mg::Status::fail("io.write", withSystem("cannot flush '" + where + "'", sys));
    }

    std::error_code ec;
    if (options.keepBackup && fs::exists(target, ec)) {
        fs::path bak = target;
        bak += ".bak";
        if (options.failAt == SaveStep::Backup) {
            discard();
            return mg::Status::fail("io.backup", "cannot copy '" + where + "' to its backup");
        }
        if (!backUp(target, temporaryName(target, mark), bak, sys)) {
            discard();
            return mg::Status::fail("io.backup", withSystem("cannot copy '" + where + "' to its backup", sys));
        }
    }

    if (options.pauseBeforeReplace)
        for (;;) std::this_thread::sleep_for(std::chrono::seconds(1));  // test child: wait to be killed
    if (options.failAt == SaveStep::Replace) {
        discard();
        return mg::Status::fail("io.rename", "cannot replace '" + where + "'");
    }
    switch (detail::replaceDurably(tmp, target, sys)) {
        case 0:
            if (options.failAt != SaveStep::FolderFlush) return mg::okStatus();
            return mg::Status::fail("io.folder_flush", "replaced, but the folder could not be flushed");
        case 1: discard(); return mg::Status::fail("io.rename", withSystem("cannot replace '" + where + "'", sys));
        default: return mg::Status::fail("io.folder_flush", withSystem("replaced, but the folder could not be flushed", sys));
    }
}

mg::Status replaceFile(const std::filesystem::path& tmp, const std::filesystem::path& target, const SaveOptions& options) {
    std::string sys;
    if (options.failAt == SaveStep::Flush || detail::flushFileDurably(tmp, sys) != 0)
        return mg::Status::fail("io.flush", withSystem("the new file could not be flushed to the device", sys));
    if (options.pauseBeforeReplace)
        for (;;) std::this_thread::sleep_for(std::chrono::seconds(1));  // test child: wait to be killed
    if (options.failAt == SaveStep::Replace) return mg::Status::fail("io.rename", "the file could not be replaced");
    switch (detail::replaceDurably(tmp, target, sys)) {
        case 0:
            if (options.failAt != SaveStep::FolderFlush) return mg::okStatus();
            return mg::Status::fail("io.folder_flush", "replaced, but the folder could not be flushed");
        case 1: return mg::Status::fail("io.rename", withSystem("the file could not be replaced", sys));
        default: return mg::Status::fail("io.folder_flush", withSystem("replaced, but the folder could not be flushed", sys));
    }
}

namespace {

// The naming step of placeNewFile. `linked`: it was a hard link, not a rename.
mg::Status nameExclusively(const std::filesystem::path& tmp, const std::filesystem::path& target, const SaveOptions& options, bool& linked) {
    namespace fs = std::filesystem;
    const auto taken = [] { return mg::Status::fail("io.exists", "a file with that name exists; it was not changed"); };
    std::string sys;
    switch (options.noExclusiveRename ? 2 : detail::renameExclusive(tmp, target, sys)) {
        case 0: return mg::okStatus();
        case 1: return taken();
        case 2: break;  // not supported here: try a hard link
        default: return mg::Status::fail("io.rename", withSystem("the file could not be given its name", sys));
    }
    if (!options.noHardLink) {
        std::error_code ec;
        fs::create_hard_link(tmp, target, ec);
        if (!ec) {
            linked = true;
            fs::remove(tmp, ec);  // the file has both names until here; a leftover is the caller's to clean up
            return mg::okStatus();
        }
        if (ec == std::errc::file_exists) return taken();
    }
    return mg::Status::fail("io.no_exclusive_rename", "this disk cannot name a file without the risk of replacing another one");
}

}  // namespace

mg::Status placeNewFile(const std::filesystem::path& tmp, const std::filesystem::path& target, const SaveOptions& options) {
    std::string sys;
    if (options.failAt == SaveStep::Flush || detail::flushFileDurably(tmp, sys) != 0)
        return mg::Status::fail("io.flush", withSystem("the new file could not be flushed to the device", sys));
    if (options.beforePublish) options.beforePublish();
    bool linked = false;
    if (auto s = nameExclusively(tmp, target, options, linked); !s.ok()) return s;
    if (options.failAt == SaveStep::FolderFlush || ((linked || !kWindows) && detail::flushNaming(target, sys) != 0))
        return mg::Status::fail("io.folder_flush", withSystem("in place, but the folder could not be flushed", sys));
    return mg::okStatus();
}

mg::Status writeFileIfNew(const std::filesystem::path& target, std::string_view bytes) {
    std::string sys;
    std::error_code ec;
    switch (detail::writeNewFileDurably(target, bytes, SaveStep::None, sys)) {
        case 0: return mg::okStatus();
        case 1:
            if (std::filesystem::exists(std::filesystem::symlink_status(target, ec))) return mg::Status::fail("io.exists", "a file with that name exists; it was not changed");
            return mg::Status::fail("io.open", withSystem("cannot create '" + nativeUtf8(target) + "'", sys));
        default:
            std::filesystem::remove(target, ec);  // made by this call
            return mg::Status::fail("io.write", withSystem("cannot write '" + nativeUtf8(target) + "'", sys));
    }
}

mg::Status saveNew(const std::filesystem::path& target, std::string_view bytes, const SaveOptions& options) {
    namespace fs = std::filesystem;
    if (const SaveStep fault = testFaultFor(target); fault != SaveStep::None && options.failAt == SaveStep::None) {
        SaveOptions failing = options;
        failing.failAt = fault;
        return saveNew(target, bytes, failing);
    }
    const std::string where = nativeUtf8(target);
    if (target.filename().empty()) return mg::Status::fail("io.open", "cannot create a temporary file for '" + where + "'");
    std::error_code ec;
    const auto taken = [&where] { return mg::Status::fail("io.exists", "'" + where + "' exists; it was not changed"); };
    const auto nameTaken = [&target, &ec] { return fs::exists(fs::symlink_status(target, ec)); };
    if (nameTaken()) return taken();
    fs::path tmp;
    std::string mark, sys;
    const int written = writeBeside(target, bytes, options, tmp, mark, sys);
    if (written == 1) return mg::Status::fail("io.open", withSystem("cannot create a temporary file for '" + where + "'", sys));
    mg::Status placed = mg::okStatus();
    if (written != 0) placed = mg::Status::fail("io.write", withSystem("cannot write '" + where + "'", sys));
    else if (options.failAt == SaveStep::Replace) placed = mg::Status::fail("io.rename", "cannot give '" + where + "' its name");
    else placed = placeNewFile(tmp, target, options);
    if (!placed.ok() && placed.error().code == "io.no_exclusive_rename") {  // never a check and then a rename that replaces
        placed = writeFileIfNew(target, bytes);
        if (placed.ok() && (options.failAt == SaveStep::FolderFlush || (!kWindows && detail::flushNaming(target, sys) != 0)))
            placed = mg::Status::fail("io.folder_flush", "");
        fs::remove(tmp, ec);  // only now: a power cut before the flush then leaves the prepared file, never neither of the two
    }
    if (placed.ok()) return placed;
    const mg::Error e = placed.error();
    fs::remove(tmp, ec);
    if (e.code == "io.exists") return taken();
    if (e.code == "io.folder_flush" && options.keepUnconfirmed)
        return mg::Status::fail(e.code, withSystem("in place, but the folder could not be flushed", sys));
    if (e.code == "io.folder_flush") {  // it has its name, but the caller is told that it was not saved
        fs::remove(target, ec);
        return mg::Status::fail("io.write", "cannot flush the folder of '" + where + "'; the file was removed again");
    }
    if (written != 0 || options.failAt == SaveStep::Replace) return placed;
    return mg::Status::fail(e.code == "io.flush" ? "io.write" : e.code, withSystem("cannot save '" + where + "'", e.message));
}

mg::Status checkPlaceNewFile(const std::filesystem::path& probe, const std::filesystem::path& probe2, const SaveOptions& options) {
    std::string sys;
    if (detail::writeNewFileDurably(probe, {}, SaveStep::None, sys) != 0) return mg::okStatus();
    bool linked = false;
    auto s = nameExclusively(probe, probe2, options, linked);
    std::error_code ec;
    if (s.ok()) std::filesystem::remove(probe2, ec);  // only what this call made: probe2 may be another program's file
    std::filesystem::remove(probe, ec);
    return s.ok() || s.error().code != "io.no_exclusive_rename" ? mg::okStatus() : s;
}

// MG-4880: the old file is moved aside under a name of its own, checked there (held without writers), and the new file
// is given the name without replacing anything, so a file another program put there after the check is never replaced.
Status checkedPlace(const std::filesystem::path& tmp, const std::filesystem::path& target,
                      const std::function<void(const std::filesystem::path&)>& check) {
    namespace fs = std::filesystem;
    static std::atomic<unsigned> asideCounter{0};
    std::error_code ec;
    std::string sys;
    fs::path aside = target;
    aside += "." + std::to_string(currentProcessId()) + "-" + std::to_string(++asideCounter) + ".old";
    const std::string asideName = utf8Path(aside), targetName = utf8Path(target);
    const bool had = fs::exists(fs::symlink_status(target, ec));
    if (had) switch (detail::renameExclusive(target, aside, sys)) {
            case 0: break;
            case 1: return Status::fail("io.changed", asideName + " already exists; nothing was changed");
            default: return Status::fail("io.rename", withSystem("the old file could not be set aside", sys));
        }
    // the old file back under its name, never over a file that took the name meanwhile
    const auto putBack = [&] { return !had || detail::renameExclusive(aside, target, sys) == 0; };
    const auto lost = [&] {
        return Status::fail("io.changed", "another program wrote " + targetName + " during the save; that file was kept, and this save was not stored" +
                                            (had ? ". The file that was there before is now " + asideName : std::string()));
    };
    std::shared_ptr<void> held;
    if (had) {
        held = detail::holdWithoutWriters(aside, sys);
        if (!held) return putBack() ? Status::fail("io.rename", withSystem("the old file is open for writing", sys)) : lost();
    }
    try {
        if (check) check(had ? aside : fs::path());
    } catch (...) {
        held.reset();
        if (putBack()) throw;
        return lost();
    }
    const Status placed = placeNewFile(tmp, target);
    held.reset();
    if (placed.ok() || placed.error().code == "io.folder_flush") {
        if (had) fs::remove(aside, ec);
        return placed;
    }
    if (placed.error().code == "io.exists") return lost();
    return putBack() ? placed : lost();
}

bool folderFlushUnsupported(int error) {
    for (const int known : {EINVAL, ENOTSUP, EOPNOTSUPP, ENOSYS})
        if (error == known) return true;
    return false;
}

mg::Status appendDurable(const std::filesystem::path& path, std::string_view bytes, const AppendOptions& options) {
    const std::string where = nativeUtf8(path);
    std::string sys;
    AppendReport report;
    const int code = detail::appendFileDurably(path, bytes, options.failAt, options.flush, sys, report);
    if (options.report) *options.report = report;
    switch (code) {
        case 0: return mg::okStatus();
        case 1: return mg::Status::fail("io.open", withSystem("cannot open '" + where + "' for appending", sys));
        case 2: return mg::Status::fail("io.write", withSystem("cannot append to '" + where + "'", sys));
        case 3: return mg::Status::fail("io.flush", withSystem("cannot flush '" + where + "'", sys));
        default: return mg::Status::fail("io.disk_full", withSystem("the disk is full while appending to '" + where + "'", sys));
    }
}

mg::Result<std::string> readLimited(const std::filesystem::path& path, std::size_t maxBytes) {
    namespace fs = std::filesystem;
    using R = mg::Result<std::string>;
    const std::string where = nativeUtf8(path);
    std::error_code ec;
    std::uintmax_t size = fs::file_size(path, ec);
    if (ec) return R::fail("io.not_found", withSystem("cannot read '" + where + "'", ec.message()));
    if (fs::is_directory(path, ec)) return R::fail("io.not_found", "cannot read '" + where + "': not a regular file");
    if (size > maxBytes)
        return R::fail("io.too_large", "'" + where + "' is larger than " + std::to_string(maxBytes) + " bytes");
    std::ifstream in;
    int tries = 0;
    const bool open = tryWhileHeld({path}, [&] {
        ++tries;
        in.clear();
        in.open(path, std::ios::binary);
        return static_cast<bool>(in);
    });
    if (!open) return R::fail("io.open", withSystem("cannot open '" + where + "'", heldFile(path).empty() ? std::string() : std::string(kHeldText)));
    if (tries > 1) {  // MG-5245: the file may be a new one after the wait
        size = static_cast<std::uintmax_t>(in.seekg(0, std::ios::end).tellg());
        in.seekg(0);
        if (!in) return R::fail("io.read", "short read on '" + where + "'");
        if (size > maxBytes) return R::fail("io.too_large", "'" + where + "' is larger than " + std::to_string(maxBytes) + " bytes");
    }
    std::string s(static_cast<std::size_t>(size), '\0');
    if (size) in.read(s.data(), static_cast<std::streamsize>(size));
    if (!in && size) return R::fail("io.read", "short read on '" + where + "'");
    return s;
}

// Compiler macros, not platform macros: the same answer on every operating system for the same compiler (chore C47a).
std::string compilerDescription() {
#if defined(_MSC_FULL_VER)
    return "MSVC " + std::to_string(_MSC_FULL_VER);
#elif defined(__clang__)
    return "Clang " + std::to_string(__clang_major__) + "." + std::to_string(__clang_minor__) + "." + std::to_string(__clang_patchlevel__);
#elif defined(__GNUC__)
    return "GCC " + std::to_string(__GNUC__) + "." + std::to_string(__GNUC_MINOR__) + "." + std::to_string(__GNUC_PATCHLEVEL__);
#else
    return "unknown";
#endif
}

// MG-4848: the part of the stop key that is the same everywhere. Only lock-free atomics are touched in pressed().
namespace {
std::atomic<std::atomic<bool>*> keyStop{nullptr};  // null: no key is held
std::atomic<const std::string*> keyFirst{nullptr}, keySecond{nullptr};
std::atomic<bool> keyAsked{false}, keyEnd{false};
std::atomic<int> keyBusy{0};        // handlers at work; the key's object waits for them before it goes
std::atomic<long long> keyLast{0};  // when Ctrl+C came last, in milliseconds
static_assert(std::atomic<bool>::is_always_lock_free && std::atomic<const std::string*>::is_always_lock_free &&
              std::atomic<int>::is_always_lock_free && std::atomic<long long>::is_always_lock_free);
}  // namespace

std::atomic<long long> StopKey::groups_[64];

StopKey::StopKey(std::atomic<bool>& stop, std::string first, std::string second)
    : first_(std::move(first) + "\n"), second_(std::move(second) + "\n") {
    std::atomic<bool>* none = nullptr;
    if (!keyStop.compare_exchange_strong(none, &stop)) return;
    mine_ = true;
    keyAsked = false;
    keyEnd = false;
    keyFirst = &first_;
    keySecond = &second_;
    listen(true);
}

StopKey::~StopKey() {
    if (!mine_) return;
    keyStop = nullptr;  // first: a handler that waits for the end of the work goes on
    listen(false);
    while (keyBusy.load() > 0) std::this_thread::yield();
}

bool StopKey::asked() { return keyStop.load() && keyAsked; }
bool StopKey::endNow() { return keyStop.load() && keyEnd; }

bool StopKey::holdGroup(long long pid) {
    for (auto& g : groups_) {
        long long none = 0;
        if (pid > 0 && g.compare_exchange_strong(none, pid)) return true;
    }
    return false;
}

void StopKey::releaseGroup(long long pid) {
    for (auto& g : groups_) {
        long long held = pid;
        if (pid > 0 && g.compare_exchange_strong(held, 0)) return;
    }
}

void StopKey::pressed(Press press) {
    ++keyBusy;
    if (std::atomic<bool>* stop = keyStop.load()) take(press, *stop);
    --keyBusy;
}

void StopKey::take(Press press, std::atomic<bool>& stop) {
    if (press == Press::Key) {  // a key that is held down comes again and again: one press
        const long long now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
        if (now - keyLast.exchange(now) < 1000 && keyAsked) return;
    }
    if (keyEnd) {
        if (press == Press::Close) return;
        quit();
    }
    const bool end = keyAsked.exchange(true) || press != Press::Key;
    stop.store(true);
    if (end) {
        keyEnd = true;
        quitLater();
    }
    const std::string* text = end ? keySecond.load() : keyFirst.load();
    say(text->data(), text->size());
}

void StopKey::timeIsUp() {
    if (endNow()) quit();
}

}  // namespace mg::platform
