#pragma once
// Platform seam (MG-986, Round 7 L2): the operating-system differences used by the Qt-free core and the tools live
// here instead of `_WIN32` branches scattered through the sources. Library mg_platform (src/platform): one portable
// source plus exactly one implementation file per platform (platform_windows.cpp or platform_posix.cpp), chosen by
// the build system. This header is the only place that tests the platform macro. Qt-free and network-free; tools
// that link no mg_core (mg_ledger, mg_job_run) may link mg_platform alone. Per-platform answers:
// specs/986-mg-986-platform-seam-process-env/contracts/platform-seam.md. Windows behaviour is byte-identical to the
// inline code it replaced; nothing here logs or prints environment values or command lines.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"

#if defined(_WIN32)
#define MG_PLATFORM_WINDOWS 1
#else
#define MG_PLATFORM_WINDOWS 0
#endif

namespace mg::platform {

// ---- traits ------------------------------------------------------------------------------------------------------
inline constexpr bool kWindows = MG_PLATFORM_WINDOWS != 0;
inline constexpr std::string_view kPlatformName = kWindows ? "windows" : "posix";
inline constexpr std::string_view kExecutableSuffix = kWindows ? ".exe" : "";
inline constexpr std::string_view kTextNewline = kWindows ? "\r\n" : "\n";
// File-name comparison of the platform's default file system (Windows: case-insensitive, as Python's PureWindowsPath).
inline constexpr bool kCaseInsensitiveFileNames = kWindows;

// "\n" becomes kTextNewline (what Python's text-mode write does); bytes other than LF are kept.
std::string toTextNewlines(std::string_view lf);

// ---- environment (UTF-8 names and values) --------------------------------------------------------------------------
// nullopt when the variable is not set.
std::optional<std::string> getEnv(std::string_view name);
// Windows: the C runtime stores an empty value as "unset". Returns false on failure.
bool setEnv(std::string_view name, std::string_view value);
bool unsetEnv(std::string_view name);

// ---- error mode ----------------------------------------------------------------------------------------------------
// Windows: SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX), inherited by
// children, so a failing process never waits on a system dialog. POSIX: nothing to do.
void suppressErrorDialogs();
// True when every flag above is set (always true on POSIX).
bool errorDialogsSuppressed();

// ---- math runtime (chore C42) -----------------------------------------------------------------------------------
// The C runtime that evaluates erfc, exp and log for this process, as "<library> <version>": Windows "ucrtbase
// <file version>" of the loaded ucrtbase.dll (a Debug build reports "ucrtbased <version>"); glibc "glibc <version>";
// "<library> unknown" when the version cannot be read. The stats parity pins record the value they were made with.
std::string mathRuntime();

// ---- time ----------------------------------------------------------------------------------------------------------
// UTC calendar time of t (gmtime_s / gmtime_r).
std::tm utcCalendar(std::time_t t);

struct CpuTimes {
    double userSeconds = 0.0;
    double kernelSeconds = 0.0;
    std::string source;  // "GetProcessTimes" | "GetProcessTimes failed" | "getrusage" | "getrusage failed"
};
// CPU time used by this process so far.
CpuTimes processCpuTimes();

// ---- file system ---------------------------------------------------------------------------------------------------
// True when a directory scan must not follow the entry: a symbolic link, and on Windows also a junction (the MSVC
// file_type::junction extension). POSIX: is_symlink only (chore C45, WSL finding B5).
bool isLinkOrReparsePoint(const std::filesystem::file_status& status);

// MG-4721 FR-015: removes `folder` and the regular files directly in it, all or nothing where the system allows it.
// Nothing is removed when the folder holds anything else (a folder, a link) or when a check cannot be made.
// Windows: every file is opened for deletion and marked first; when an open or a mark fails (a file held open without
// share-delete, a deletion an ACL denies, a read-only file) every mark is cleared and nothing is removed.
// macOS and Linux: the immutable and append-only flags of every file and of the folder, and write access to the folder,
// are checked first; any hit removes nothing. A removal that still fails part way stops at once.
// `removed` and `kept` name the files (by file name, sorted); `folderGone` is true when the folder no longer exists.
struct FolderRemoval {
    bool folderGone = false;
    std::vector<std::string> removed;
    std::vector<std::string> kept;
    std::string reason;  // why something is kept; empty when the folder is gone
};
FolderRemoval removeFolderWhole(const std::filesystem::path& folder);
// The temp folder for scratch copies a store opens with QSQLITE_OPEN_NOFOLLOW (SQLite refuses a symbolic link in any
// part of the path). Windows: temp_directory_path as given. POSIX: its canonical form (macOS /var -> /private/var).
// Sets ec on failure (chore C45, port of e023ad1c0's studio dry-run fix).
std::filesystem::path noFollowTempDirectory(std::error_code& ec);
// The path a store hands to a QSQLITE_OPEN_NOFOLLOW open (docs/lab/macos.md MAC-RUN-010, lead decision 2026-12-07).
// macOS: the absolute, lexically normal form, with a leading well-known system root that is a symbolic link (/var,
// /tmp, /etc -> /private/...) replaced by its canonical folder; any other symbolic link in a parent folder sets
// `refusedLink` to that link's path and returns `path` unchanged (the caller refuses the open and names the link). The
// last component is never resolved (the store's own symbolic-link check on the database file stays). Windows, Linux
// and other POSIX targets: `path` unchanged and `refusedLink` empty (src/platform/nofollow_passthrough.cpp).
std::filesystem::path noFollowOpenPath(const std::filesystem::path& path, std::string& refusedLink);

// SQLite sidecars after a read-only period (chore F6-3). SQLite's unix VFS (Linux, macOS) creates "<db>-wal" and
// "<db>-shm" with the permission bits of the database file and leaves them after the last connection closes, so
// sidecars made while the database was read-only (mode 0444) stay read-only after its write bits come back, and every
// later write fails (ws.store.io). Gives each existing sidecar the database file's permission bits when the database
// is writable by this process and the sidecar is not; returns the sidecars changed (empty when nothing was needed or
// possible). Windows: nothing, returns empty (no mode bits; the read-only attribute is not copied to sidecars).
std::vector<std::filesystem::path> restoreSqliteSidecarWriteAccess(const std::filesystem::path& database);

// ---- a file that another program has open (MG-5245) -----------------------------------------------------------------
// A sync program or a virus scanner often holds a file for a moment. On Windows a held file can't be replaced or removed, whatever the
// other program shares, a folder with a held file in it can't be renamed, and sometimes the file can't even be read.
// tryWhileHeld does `step` until it says true ("finished", also for a failure that no hold explains) or the time is over: this thread's
// limit while one of `files` is held, 31 ms when they are there and not held, no second try otherwise. Linux and macOS: one try.
inline constexpr std::string_view kHeldText = "another program has it open";  // the reason that a save or a reading then gives
bool tryWhileHeld(const std::vector<std::filesystem::path>& files, const std::function<bool()>& step);
// This thread's limit: 2.5 s, and 0.25 s on the window's thread (jobs::registerUiThread). Returns the earlier one.
std::chrono::milliseconds setHeldFileWait(std::chrono::milliseconds limit);
class HeldFileWait {  // another limit until the end of the scope
public:
    explicit HeldFileWait(std::chrono::milliseconds limit) : before_(setHeldFileWait(limit)) {}
    ~HeldFileWait() { setHeldFileWait(before_); }
    HeldFileWait(const HeldFileWait&) = delete;
    HeldFileWait& operator=(const HeldFileWait&) = delete;

private:
    std::chrono::milliseconds before_;
};
// MG-4859: for what a person started and waits for (opening a song, an export): 5 s, on the window's thread 1 s (ruling 463).
class PersonFileWait : public HeldFileWait {
public:
    PersonFileWait();
};
// MG-4859: why a file can't be read at this moment. Held: another program has it open and lets nobody else in. OnlineOnly: a file of a
// synchronised folder whose content can't be fetched now. Unknown: neither, or nothing is wrong (always on Linux and macOS, where an open
// file stops nothing). `forWriting`: also when others may read but not write.
enum class FileState { Unknown, Held, OnlineOnly };
FileState fileStateNow(const std::filesystem::path& path, bool forWriting = false);
void setOnlineOnlyForTest(const std::filesystem::path& path);  // this file counts as only online; empty: none (test only)
// The file that somebody has open: the path itself, or the first file in that folder. Empty: none (always on Linux and macOS).
std::filesystem::path heldFile(const std::filesystem::path& fileOrFolder);
// Renames a finished folder; `to` must not exist. Waits for a held file in it, on the window's thread up to 1 s (ruling 463). io.rename:
// "another program has <file name> open", else the system's reason. Messages name no folder. Never throws for a file name (MG-4970, below).
mg::Status renameFolder(const std::filesystem::path& from, const std::filesystem::path& to);
// MG-4496 (N2): renames a file only when no file has the name `to`, in one system step where the system offers one. Waits for a held
// file (this thread's limit). io.exists: the name is taken; io.rename: "another program has it open", else the system's reason.
mg::Status renameFileNoReplace(const std::filesystem::path& from, const std::filesystem::path& to);

// ---- atomic save and bounded read (MG-1025) ----------------------------------------------------------------------
// One durable atomic writer. saveAtomic writes `bytes` to a new temporary file `.<target name>.<mark>.<pid>-<counter>.tmp`
// (MG-4970: <mark> is computerMark(); without a mark, or when a name so long can't be created, `.<target name>.<pid>-<counter>.tmp`) in
// the target's folder, flushes it to the device (Windows: FlushFileBuffers on the handle; POSIX: fsync), optionally
// copies the old target to `<target>.bak` (written whole beside an older one, then replacing it; nothing when the target does not exist), then
// replaces the target (Windows: MoveFileExW REPLACE_EXISTING | WRITE_THROUGH; POSIX: rename, then fsync of the
// folder). On every failure but io.folder_flush the temporary file is removed and the old target is left as it was.
// MG-4970: before it writes, it removes the temporary files of earlier saves of the same target that were stopped inside
// their write on this computer: plain files named exactly `.<target name>.<this mark>.<digits>-<digits>.tmp` whose process
// id is not this program's and is known gone (processKnownGone), once they are 7 days old: a save stopped right before the
// replacing leaves the newest bytes only there. Links, unmarked names, another computer's mark (a network or
// synced folder) and everything else are kept; without a mark nothing is removed; a removal that fails is ignored.
// Codes: io.open (the temporary file cannot be created), io.write (write or flush failed), io.backup, io.rename (nothing
// replaced), io.folder_flush (POSIX: the new file is in place, but the folder could not be flushed; MG-1282).
// Messages name the path, except io.folder_flush; a system message, if any, follows ": ". Never throws. MG-4970: a part of a name that
// has no UTF-8 form (Windows: half a character pair) is shown as U+FFFD.
// MG-5245: a target that another program has open is waited for (tryWhileHeld); after that the reason is "another program has it open".
enum class SaveStep { None, Create, Write, Flush, Backup, Replace, FolderFlush };  // FolderFlush: replaced, then fails
struct SaveOptions {
    bool keepBackup = false;
    // Test switches only (no product caller sets them): fail at this step as if the system call had failed, or block
    // forever just before the replace (the kill test's child).
    SaveStep failAt = SaveStep::None;
    bool pauseBeforeReplace = false;
    // Test switches of placeNewFile (MG-1282): called just before the file gets its name; act as on a disk without hard
    // links; act as on a system that cannot rename without replacing. checkPlaceNewFile reads the last two.
    std::function<void()> beforePublish = {};
    bool noHardLink = false;
    bool noExclusiveRename = false;
    bool keepUnconfirmed = false;  // saveNew: a file whose folder the disk did not confirm stays, with io.folder_flush, as with saveAtomic
    bool clearStopped = true;  // false for a set of many files: the look for stopped saves reads the whole folder for each file
};
mg::Status saveAtomic(const std::filesystem::path& target, std::string_view bytes, const SaveOptions& options = {});

// MG-4811: could saveAtomic replace `target` at this moment? Nothing is changed. Ok when there is no such file. Refused
// (io.rename, with the system's reason): a folder and, on Windows, a read-only file or one that another program holds open; it
// is waited for as long as the real replacement would (MG-5245).
mg::Status checkReplaceable(const std::filesystem::path& target);
// MG-4757: saves a new file, as saveAtomic does, but never replaces one: io.exists when the name is taken, also when it was
// taken while the bytes were written. On every failure nothing of this call is left, also when only the folder is not
// confirmed (io.write), unless keepUnconfirmed is set. Other codes:
// io.open, io.write, io.rename. On a disk that cannot name a file exclusively the file is made under its own name
// (writeFileIfNew): it still never replaces one, but a program that ends in that instant leaves a part of it.
// Messages name the path. failAt: all steps but Backup; beforePublish and the two disk switches apply.
mg::Status saveNew(const std::filesystem::path& target, std::string_view bytes, const SaveOptions& options = {});

// MG-3838: on macOS each flush of a durable save (the temporary file, flushFileDurably, the folder) first asks the drive to
// empty its write cache (fcntl F_FULLFSYNC) and falls back to fsync when that is refused; Linux uses fsync; Windows is
// unchanged. Process-wide counts of those calls, for tests: fullAsked and fullRefused (macOS only), plain (POSIX fsync
// calls of the durable save). Windows: all 0. Counting changes no behaviour.
struct DurableFlushCounts {
    std::uint64_t fullAsked = 0;
    std::uint64_t fullRefused = 0;
    std::uint64_t plain = 0;
};
DurableFlushCounts durableFlushCounts();
// MG-3838 test switch only (no product caller): the durable save flushes as an fsync-only build would (no full flush).
void setPlainFlushOnlyForTest(bool on);
// MG-4760 test switch only (no product caller): every saveAtomic and saveNew of this process whose target has the file name
// `fileName` fails at `step`, as if the system call had failed. SaveStep::None turns it off.
void setSaveFaultForTest(SaveStep step, const std::filesystem::path& fileName = {});
// MG-4760 test switch only: `before` is called once, before the next save of a file with this name.
void setBeforeSaveForTest(const std::filesystem::path& fileName, std::function<void()> before);

// MG-1282: puts the finished file `tmp` in place of `target` (same folder; the target may exist or not) in one step:
// flushes `tmp` to the device, then replaces as saveAtomic does. Until the replace the old target is untouched, also
// when the process is killed in between. Codes: io.flush (nothing replaced), io.rename (nothing replaced),
// io.folder_flush (POSIX: replaced, but the folder could not be flushed). `tmp` is left for the caller on a failure.
// Messages name no path. Of the test switches only Flush, Replace, FolderFlush (replaced,
// then io.folder_flush) and pauseBeforeReplace apply.
mg::Status replaceFile(const std::filesystem::path& tmp, const std::filesystem::path& target, const SaveOptions& options = {});

// MG-1282: flushes the finished file `tmp` to the device, gives it the name `target` (same folder) only if nothing has that
// name, and flushes the naming. The check and the naming are one system step: a rename that never replaces (Windows
// MoveFileExW without REPLACE_EXISTING, Linux renameat2 RENAME_NOREPLACE, macOS renamex_np RENAME_EXCL), else a hard
// link. Codes: io.flush, io.exists (the name is taken), io.no_exclusive_rename (this disk can do neither), io.rename; on
// these nothing has changed and `tmp` is left for the caller. io.folder_flush: the file is in place, but the naming could
// not be flushed. Messages name no path; a system message, if any, follows ": ". failAt: Flush and FolderFlush apply.
mg::Status placeNewFile(const std::filesystem::path& tmp, const std::filesystem::path& target, const SaveOptions& options = {});

// For a disk where placeNewFile says io.no_exclusive_rename: creates `target` itself, only when nothing has that name, in one system
// step, and writes `bytes` into it. A program that ends in between leaves a part of it, so the caller must know a whole file. Codes:
// io.exists (nothing was changed), io.open, io.write (the part is removed).
mg::Status writeFileIfNew(const std::filesystem::path& target, std::string_view bytes);
// MG-1282: io.no_exclusive_rename when placeNewFile could not work in the folder of `probe`, found with two empty files,
// `probe` and `probe2`, which are removed again. Ok in every other case, also when the folder refuses the files.
mg::Status checkPlaceNewFile(const std::filesystem::path& probe, const std::filesystem::path& probe2, const SaveOptions& options = {});

// MG-1282: whether this errno of a folder flush means that the disk does not support one (the save then counts as done).
bool folderFlushUnsupported(int error);

// Reads a whole regular file of at most maxBytes. io.not_found (missing, not a regular file or size unknown),
// io.too_large (no content read), io.open (a held file is waited for first, MG-5245), io.read (short read). An empty file is an empty success; a failure is never
// returned as "".
mg::Result<std::string> readLimited(const std::filesystem::path& path, std::size_t maxBytes);

// ---- durable append (MG-1079 amendment 003) ------------------------------------------------------------------------
// Appends `bytes` to the end of `path` (created when missing), written through to the device before returning (Windows:
// FILE_FLAG_WRITE_THROUGH; POSIX: O_DSYNC). Codes: io.open, io.write (failed or short write), io.flush, io.disk_full
// (Windows ERROR_DISK_FULL / ERROR_HANDLE_DISK_FULL, POSIX ENOSPC). On a write failure part of `bytes` may be in the
// file; callers that need whole records detect a partial last line. MG-4774: every write lands at the end the file has at
// that moment (Windows: append access only; POSIX: O_APPEND), so two programs on a local disk never write over each other.
// A log that needs a check, or a fresh line after a cut-off one, uses appendRecordLine (record_append.h). Never throws.
enum class AppendFault { None, Open, Write, ShortWrite, Flush, DiskFull };
// What an append did, also when it failed (MG-4757): the bytes of its own that are in the file, and whether it made the file.
struct AppendReport {
    std::size_t written = 0;
    bool created = false;
};
struct AppendOptions {
    // Test switch only (no product caller sets it): fail at this step as if the system call had failed. ShortWrite
    // writes the first half of the bytes, then fails with io.write.
    AppendFault failAt = AppendFault::None;
    // true: written through to the device before the call returns (Windows FILE_FLAG_WRITE_THROUGH, POSIX O_DSYNC).
    // false: the bytes are written but not flushed to the device (the next flushed append of the file persists them).
    // Only for lines whose loss errs on the safe side (MG-1079 amendment 003: a settlement; a lost one stays held).
    bool flush = true;
    AppendReport* report = nullptr;  // filled in when given
};
mg::Status appendDurable(const std::filesystem::path& path, std::string_view bytes, const AppendOptions& options = {});

// ---- process start -------------------------------------------------------------------------------------------------
// Quotes one argument for the platform shell the C runtime pipe uses; nullopt when that cannot be done safely
// (NUL, CR, LF anywhere; on Windows also `"` and `%`).
std::optional<std::string> quoteArgument(std::string_view arg);

struct PipeResult {
    int exitCode = -1;  // -1 when the shell could not be started (POSIX: or did not exit normally)
    std::string out;    // raw standard output bytes
};
// Runs one already-quoted UTF-8 command line through the platform shell and reads its standard output.
// Windows: wide C runtime pipe in binary mode, the whole command wrapped in one more quote pair (the shell strips the
// first and the last quote), so non-ASCII arguments (also lone surrogates as WTF-8) reach the child unchanged.
PipeResult runShellPipe(const std::string& commandLine);

struct CommandOptions {
    std::optional<std::string> stdinText;            // fed through a temp file; otherwise inherited
    bool captureStderr = true;                        // false: discarded (temp file, removed)
    // MG-1200: the child's working directory and environment overrides are given to the child's own shell (a `cd`
    // and `set`/`env` prefix of the command line), never by changing this process's current directory or environment,
    // so runCommand may be called from several threads at once. A missing directory, or a name or value the shell
    // cannot carry (NUL, CR, LF, '=' in a name; on Windows also '"' and '%'), is "not started" (-1).
    std::optional<std::filesystem::path> workingDirectory;
    std::vector<std::pair<std::string, std::string>> environment;  // added to (or replacing in) the inherited env
};
struct CommandResult {
    int exitCode = -1;  // -1: not started (unquotable argument, temp file or working directory failure)
    std::string out;
    std::string err;
};
// Starts `program args...`, waits for it and returns its exit code and output. Never throws, never falls back.
CommandResult runCommand(const std::string& program, const std::vector<std::string>& args,
                         const CommandOptions& options = {});

// ---- bounded child run (MG-1027, Round 8 F08-5, R8F08-AC04) -------------------------------------------------------
// One run of `program args...` that always ends in one named outcome and never grows without bound. The child runs in
// its own process tree (Windows: a kill-on-close job object, created suspended and resumed after assignment; POSIX:
// its own process group). When the run ends, every process left in that tree is stopped (on timeout before the
// result is read; after a normal exit as well, so a leftover descendant never keeps the pipes open). Both output
// streams are read to the end in fixed 64 KiB blocks; at most maxOut / maxErr bytes are kept and the rest is
// discarded, so the child never blocks on a full pipe and the caller keeps at most the limits. Standard input is
// `stdinText` (written, then closed), or the file `stdinFile`, or empty and closed; giving both is StartFailed before
// anything starts. `env` entries are added to the inherited environment (Windows: names compared case-insensitively)
// and replace an inherited entry of the same name. A bare program name is searched as the system does (Windows
// CreateProcess search; POSIX posix_spawnp on PATH). Never throws, never retries.
//
// Outcome precedence: Timeout > OutputCap > Exited. exitCode: the child's code for Exited and OutputCap (POSIX: the
// signal number negated when a signal ended it, as Python's returncode); empty for Timeout and for a StartFailed that
// never ran. A Windows loader failure (0xC0000142 or 0xC000012D with no output, seen under machine load) is
// StartFailed with exitCode kept (the system's code, as a 32-bit value cast to int) and a message naming it, so a
// caller that recorded the raw code can still do so.
enum class RunKind { Exited, Timeout, StartFailed, OutputCap };
const char* runKindName(RunKind kind);  // "exited", "timeout", "start_failed", "output_cap"

struct BoundedOptions {
    double timeoutSeconds = 120.0;
    std::size_t maxOut = std::size_t{16} << 20;
    std::size_t maxErr = std::size_t{16} << 20;
    std::optional<std::filesystem::path> cwd;
    std::optional<std::string> stdinText;
    std::optional<std::filesystem::path> stdinFile;
    std::vector<std::pair<std::string, std::string>> env;
    // MG-1151: called once with the child's PID and start time (processStartTime) after it is created. Windows: while
    // it is still suspended, after job assignment, before it runs any of its own code. POSIX: the same ordering, by a
    // suspended start on macOS and a start gate before the exec on Linux (there the program is looked up after the
    // callback, so a program that cannot be started is still reported through it). Empty (the default): behaviour
    // byte-identical to MG-1027.
    std::function<void(long long pid, const std::string& startTime)> onStarted;
};

// MG-1151: what the read of a gated child's start record says. `n` is the result of that read: 0 = the exec has happened
// (the pipe closed without a record), the size of `childError` = the exec failed with it, anything else (a read error or
// a short record) = failed for an unknown reason. 0 started, > 0 an errno, kStartUnknown.
inline constexpr int kStartUnknown = -1;
constexpr int gatedStartResult(long long n, int childError) {
    if (n == 0) return 0;
    return n == static_cast<long long>(sizeof childError) && childError > 0 ? childError : kStartUnknown;
}

struct BoundedResult {
    RunKind kind = RunKind::StartFailed;
    std::optional<int> exitCode;
    std::string out;
    std::string err;
    bool truncated = false;  // some output was discarded (either stream)
    std::string message;     // empty for Exited; otherwise what happened, naming the program
};

BoundedResult runBounded(const std::string& program, const std::vector<std::string>& args,
                         const BoundedOptions& options = {});

// MG-1151: own-PID process control. A process is named only by its PID and the start time recorded when it was
// started; nothing here looks a process up by name or command line.
// The start time of a live process as a decimal string (Windows: creation FILETIME; Linux: /proc/<pid>/stat field 22;
// macOS: proc_pidinfo start seconds and microseconds), or nullopt when it is not alive or not readable.
std::optional<std::string> processStartTime(long long pid);
// This process's own id (MG-1151 journal.lock holder record).
long long currentProcessId();
// MG-4970: true only when the system reports that no process with this id runs (Windows: OpenProcess refuses the id as
// invalid, or the process has an exit code; POSIX: kill(pid, 0) gives ESRCH). A process this program may not inspect, a
// live one, an id <= 0 or one out of range is not gone.
bool processKnownGone(long long pid);
// MG-4970: this computer's mark in the saver's temporary names: 16 lowercase hex (FNV-1a 64), the same on every run. It is made of
// the computer's name (Windows: full DNS name, POSIX: host name) and the id that the system gave its installation, so that
// two computers of the same name have two marks; "" when one of the two cannot be read.
std::string computerMark();
std::string computerMark(std::string_view name, std::string_view installation);
enum class StopOutcome { stopped, not_alive, pid_reused, failed };
const char* stopOutcomeName(StopOutcome outcome);  // "stopped", "not_alive", "pid_reused", "failed"
// Stops the process only when its live start time equals startTime (Windows: that one process, nothing else).
StopOutcome stopRecordedProcess(long long pid, const std::string& startTime);

// Runs the command given after this program's name (argv[1..]) so that stopping it also ends every process it started,
// and returns the command's exit code (MG-987; the body of mg_job_run, chores C6 and C23). Windows: suppresses error
// dialogs first, pre-starts the shared sccache server outside the job (MG_JOB_RUN_SCCACHE=0 turns it off), runs the raw
// command-line text after this program's name in a kill-on-close job object, ends the job on a console control event
// (exit 130) and ends leftovers except sccache.exe, mspdbsrv.exe and conhost.exe; usage error 2, Windows API failure
// 125. POSIX: the command replaces the process (execvp; 127 when it cannot start), no tree guarantee.
int runOwnedTree(int argc, char** argv);

// ---- process end (test tools; chore C47a) --------------------------------------------------------------------------
// Ends this process at once with `code`: no destructor, atexit handler or stdio flush runs (a kill, not an exit).
// Windows: TerminateProcess on the current process (ExitProcess only if that ever returns). POSIX: _exit.
[[noreturn]] void terminateNow(int code);

// ---- host and process measurements (test tools and benches only; no product output uses these; chore C47a) --------
// The signatures name what is measured, not where it comes from, so each platform reads its own source behind them
// (Linux procfs, macOS host_statistics/task_info/sysctl/libproc in src/platform/host_info_macos.cpp).

// Busy fraction in [0, 1] of all processors over `window` (blocks for the window). nullopt when the platform cannot
// tell or no processor time passed. Windows: GetSystemTimes before and after (kernel time includes idle time).
// Linux: the aggregate `cpu` line of /proc/stat before and after (idle + iowait over the sum of the first 8 fields).
// macOS: host_statistics HOST_CPU_LOAD_INFO ticks before and after (idle over user + system + idle + nice).
std::optional<double> hostCpuLoad(std::chrono::milliseconds window);

struct ProcessMemory {
    std::int64_t privateBytes = 0;      // memory private to this process now (Windows PrivateUsage, which equals
                                        // PagefileUsage, the commit charge; Linux RssAnon; macOS phys_footprint)
    std::int64_t workingSet = 0;        // resident set now (Windows WorkingSetSize, Linux VmRSS, macOS resident_size)
    std::int64_t peakWorkingSet = 0;    // peak resident set (Windows PeakWorkingSetSize, Linux VmHWM, macOS
                                        // resident_size_peak)
    std::int64_t peakPrivateBytes = 0;  // peak commit (Windows PeakPagefileUsage, Linux VmPeak, macOS
                                        // ledger_phys_footprint_peak)
    std::string source;                 // "GetProcessMemoryInfo" | "procfs" | "task_info" | "<source> failed" |
                                        // "unavailable"
    bool ok = false;                    // false: every number is 0
};
// Memory counters of this process.
ProcessMemory processMemory();

// Installed physical memory in bytes; nullopt when unknown. Windows: GlobalMemoryStatusEx ullTotalPhys. POSIX:
// sysconf(_SC_PHYS_PAGES) * sysconf(_SC_PAGESIZE).
std::optional<std::int64_t> physicalMemoryBytes();

// ---- deep recursion (chore F6-1) ---------------------------------------------------------------------------------
// True when the platform's std::regex bounds its own work: the MSVC library throws regex_error (error_complexity or
// error_stack) instead of recursing without limit. libstdc++ and libc++ (POSIX) recurse once per matched character
// and overflow the thread stack on long input (about 10,000 characters per 8 MiB), so callers that match untrusted
// text bound the input and run the match through runWithStack.
inline constexpr bool kRegexBoundsItsComplexity = kWindows;

// Runs `fn` on a new thread whose stack holds at least `stackBytes`, waits for it and returns true; false (fn not run)
// when such a thread cannot be started. Windows: runs `fn` on the calling thread and returns true (the regex callers
// use it only when kRegexBoundsItsComplexity is false). POSIX: pthread_attr_setstacksize (page-rounded) and join;
// the stack is reserved address space, committed only as it is used. `fn` must not throw.
bool runWithStack(std::size_t stackBytes, void (*fn)(void*), void* context);

// The compiler that built the platform library, for report metadata: "MSVC <_MSC_FULL_VER>" (as the benches wrote it,
// also under clang-cl), "Clang <major.minor.patch>", "GCC <major.minor.patch>", otherwise "unknown".
std::string compilerDescription();

// Processor brand string, trimmed of surrounding spaces. nullopt when the platform does not report one.
// Windows and x86-64 Linux: CPUID leaves 0x80000002..4; other Linux: `model name` of /proc/cpuinfo; macOS: sysctl
// machdep.cpu.brand_string.
std::optional<std::string> cpuBrand();

// Executable file names of the other processes this user can see (lower-case, as the system reports them, so with
// kExecutableSuffix on Windows; this process excluded). Empty when the platform cannot list processes. macOS:
// proc_listallpids with proc_pidpath (proc_name as the fallback).
std::vector<std::string> otherProcessExeNames();

// A lock shared by the processes of this user on this machine, named by `name` (letters, digits, '-' and '_').
// Windows: the named mutex Local\<name>. POSIX: flock on midigenesis-<name>.lock in one folder per user that doesn't depend on
// the environment (MG-5233), and on the same name in the temporary folder, where older programs look (both removed by the
// holder when it releases, so no file is left). Released by the destructor (or when the process ends).
class NamedProcessLock {
public:
    explicit NamedProcessLock(std::string name);
    ~NamedProcessLock();
    NamedProcessLock(const NamedProcessLock&) = delete;
    NamedProcessLock& operator=(const NamedProcessLock&) = delete;
    // wait=true blocks until the lock is free; wait=false returns false at once when another process holds it.
    // Also false when the lock cannot be created. Returns true at once when this object already holds it.
    bool acquire(bool wait);
    // Waits at most `limit`. Windows: in the lock's own queue, so a program that takes the lock again at once can't keep a waiting
    // one out. POSIX has no such wait for a file lock: it looks again every 5 ms. False also at once when the lock can't be created.
    bool acquireWithin(std::chrono::milliseconds limit);
    bool held() const;
    // True when the last acquire returned false because the system could not create the lock, so no one holds it.
    bool createFailed() const { return createFailed_; }

private:
    struct Impl;
    bool createFailed_ = false;
    std::string name_;
    std::unique_ptr<Impl> impl_;
};

// MG-4848: Ctrl+C for a command whose work costs money, while this object lives (one at a time; a second one does nothing).
// The first press sets `stop` and writes `first` to the error channel: the caller starts nothing new and finishes what is under
// way. A second press, Ctrl+Break or the closing of the console also sets endNow() and writes `second`: the caller ends what is
// under way and records it. If it is not done after 8 seconds, or at a third press, the program ends at once with exit code 5, and
// the started programs with it. A key that is held down is one press. A closing that comes again changes nothing.
// Windows gives a closed console about 5 seconds. POSIX: SIGINT is the key, SIGHUP and SIGTERM are the closing; a signal that was
// set to be ignored stays ignored.
class StopKey {
public:
    StopKey(std::atomic<bool>& stop, std::string first, std::string second);  // `stop` outlives this object
    ~StopKey();
    StopKey(const StopKey&) = delete;
    StopKey& operator=(const StopKey&) = delete;
    static bool asked();   // a press came; false when no key is held
    static bool endNow();  // what is under way has to end now; false when no key is held

    // Linux and macOS: the process group of a started program, ended before this program ends at once. False: no room is left.
    static bool holdGroup(long long pid);
    static void releaseGroup(long long pid);

    // For the platform's handler only; both may run inside a signal handler.
    enum class Press { Key, End, Close };  // Ctrl+C; Ctrl+Break; the closing of the console
    static void pressed(Press press);
    static void timeIsUp();

private:
    static void take(Press press, std::atomic<bool>& stop);
    static void listen(bool on);
    static void say(const char* text, std::size_t size);
    static void quitLater();  // after 8 seconds, if the key is still held then
    [[noreturn]] static void quit();  // ends the groups first
    static std::atomic<long long> groups_[64];
    bool mine_ = false;
    std::string first_, second_;
};

}  // namespace mg::platform
