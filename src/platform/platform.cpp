// Platform seam, portable part (MG-986): newline conversion and the program runner built on runShellPipe; the
// portable steps of the atomic writer and the bounded reader (MG-1025).
#include "midigenesis/core/platform.h"

#include <atomic>
#include <cerrno>
#include <chrono>
#include <fstream>
#include <iterator>
#include <mutex>
#include <random>
#include <system_error>
#include <thread>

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
// Creates `tmp` (fails if it exists), writes all bytes and flushes them to the device. 0 ok, 1 create failed, 2 write
// failed, 3 flush or close failed; `sys` gets the system message. The fault switch acts at the named step.
int writeNewFileDurably(const std::filesystem::path& tmp, std::string_view bytes, SaveStep failAt, std::string& sys);
// Flushes the existing file `path` to the device. 0 ok, 3 open, flush or close failed (MG-1282).
int flushFileDurably(const std::filesystem::path& path, std::string& sys);
// Replaces `target` with `tmp`. 0 ok, 1 replace failed (tmp still there), 2 replaced but the folder flush failed.
int replaceDurably(const std::filesystem::path& tmp, const std::filesystem::path& target, std::string& sys);
// Flushes a file's naming to the device after it was renamed or linked (MG-1282). 0 ok or not supported by this disk,
// 2 failed. Windows: flushes the file itself, which is needed only after a hard link (its renames are write-through).
int flushNaming(const std::filesystem::path& target, std::string& sys);
// Renames `tmp` to `target` unless that name is taken, in one system step. 0 ok, 1 the name is taken, 2 not supported
// here, 3 failed (MG-1282).
int renameExclusive(const std::filesystem::path& tmp, const std::filesystem::path& target, std::string& sys);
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

DurableFlushCounts durableFlushCounts() {
    DurableFlushCounts c;
    c.fullAsked = detail::flushCounts[0].load();
    c.fullRefused = detail::flushCounts[1].load();
    c.plain = detail::flushCounts[2].load();
    return c;
}
void setPlainFlushOnlyForTest(bool on) { detail::plainOnly.store(on); }

long long currentProcessId() { return static_cast<long long>(detail::currentProcessId()); }

namespace {

std::atomic<unsigned long long> saveCounter{0};

std::string nativeUtf8(const std::filesystem::path& p) {
    const std::u8string s = p.u8string();
    return std::string(s.begin(), s.end());
}

std::string withSystem(std::string message, const std::string& sys) {
    if (!sys.empty()) message += ": " + sys;
    return message;
}

// The new temporary file of a save, beside its target.
std::filesystem::path tempBeside(const std::filesystem::path& target) {
    std::filesystem::path tmpName = ".";
    tmpName += target.filename();
    tmpName += "." + std::to_string(detail::currentProcessId()) + "-" + std::to_string(++saveCounter) + ".tmp";
    return target.parent_path() / tmpName;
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
    const fs::path tmp = tempBeside(target);
    const auto discard = [&tmp]() {
        std::error_code ec;
        fs::remove(tmp, ec);
    };

    std::string sys;
    switch (detail::writeNewFileDurably(tmp, bytes, options.failAt, sys)) {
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
        fs::copy_file(target, bak, fs::copy_options::overwrite_existing, ec);
        if (ec) {
            discard();
            return mg::Status::fail("io.backup", withSystem("cannot copy '" + where + "' to its backup", ec.message()));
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
    const fs::path tmp = tempBeside(target);
    std::string sys;
    const int written = detail::writeNewFileDurably(tmp, bytes, options.failAt, sys);
    if (written == 1) return mg::Status::fail("io.open", withSystem("cannot create a temporary file for '" + where + "'", sys));
    mg::Status placed = mg::okStatus();
    if (written != 0) placed = mg::Status::fail("io.write", withSystem("cannot write '" + where + "'", sys));
    else if (options.failAt == SaveStep::Replace) placed = mg::Status::fail("io.rename", "cannot give '" + where + "' its name");
    else placed = placeNewFile(tmp, target, options);
    if (!placed.ok() && placed.error().code == "io.no_exclusive_rename")
        placed = nameTaken() ? mg::Status::fail("io.exists", "") : replaceFile(tmp, target, options);
    if (placed.ok()) return placed;
    const mg::Error e = placed.error();
    fs::remove(tmp, ec);
    if (e.code == "io.exists") return taken();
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
    const auto size = fs::file_size(path, ec);
    if (ec) return R::fail("io.not_found", withSystem("cannot read '" + where + "'", ec.message()));
    if (fs::is_directory(path, ec)) return R::fail("io.not_found", "cannot read '" + where + "': not a regular file");
    if (size > maxBytes)
        return R::fail("io.too_large", "'" + where + "' is larger than " + std::to_string(maxBytes) + " bytes");
    std::ifstream in(path, std::ios::binary);
    if (!in) return R::fail("io.open", "cannot open '" + where + "'");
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

}  // namespace mg::platform
