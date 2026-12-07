#pragma once
// Platform seam (MG-986, Round 7 L2): the operating-system differences used by the Qt-free core and the tools live
// here instead of `_WIN32` branches scattered through the sources. Library mg_platform (src/platform): one portable
// source plus exactly one implementation file per platform (platform_windows.cpp or platform_posix.cpp), chosen by
// the build system. This header is the only place that tests the platform macro. Qt-free and network-free; tools
// that link no mg_core (mg_ledger, mg_job_run) may link mg_platform alone. Per-platform answers:
// specs/986-mg-986-platform-seam-process-env/contracts/platform-seam.md. Windows behaviour is byte-identical to the
// inline code it replaced; nothing here logs or prints environment values or command lines.
#include <ctime>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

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
// The temp folder for scratch copies a store opens with QSQLITE_OPEN_NOFOLLOW (SQLite refuses a symbolic link in any
// part of the path). Windows: temp_directory_path as given. POSIX: its canonical form (macOS /var -> /private/var).
// Sets ec on failure (chore C45, port of e023ad1c0's studio dry-run fix).
std::filesystem::path noFollowTempDirectory(std::error_code& ec);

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
    std::optional<std::filesystem::path> workingDirectory;  // switched for the call and restored (single-threaded)
};
struct CommandResult {
    int exitCode = -1;  // -1: not started (unquotable argument, temp file or working directory failure)
    std::string out;
    std::string err;
};
// Starts `program args...`, waits for it and returns its exit code and output. Never throws, never falls back.
CommandResult runCommand(const std::string& program, const std::vector<std::string>& args,
                         const CommandOptions& options = {});

// Runs the command given after this program's name (argv[1..]) so that stopping it also ends every process it started,
// and returns the command's exit code (MG-987; the body of mg_job_run, chores C6 and C23). Windows: suppresses error
// dialogs first, pre-starts the shared sccache server outside the job (MG_JOB_RUN_SCCACHE=0 turns it off), runs the raw
// command-line text after this program's name in a kill-on-close job object, ends the job on a console control event
// (exit 130) and ends leftovers except sccache.exe, mspdbsrv.exe and conhost.exe; usage error 2, Windows API failure
// 125. POSIX: the command replaces the process (execvp; 127 when it cannot start), no tree guarantee.
int runOwnedTree(int argc, char** argv);

}  // namespace mg::platform
