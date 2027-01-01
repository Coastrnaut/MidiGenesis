// MG-986 core.r7_platform_seam: every function of the platform seam (include/midigenesis/core/platform.h) on the host,
// against the per-platform answers of specs/986-mg-986-platform-seam-process-env/contracts/platform-seam.md: traits,
// newline conversion, environment round trip (non-ASCII UTF-8, unset), error-mode state, UTC calendar time, process
// CPU times, argument quoting and its refusals, and program start (the runner starts itself in child mode: standard
// output, standard error, standard input and exit code; an unquotable argument starts nothing and returns -1), and
// the link test of directory scans (chore C45: a regular directory is not a link; a symlink is, where the host allows
// creating one; the Windows junction case stays covered by the workspace scan tests, mklink /J is not available here).
// Chore C47a adds the test-tool seam: terminateNow in a child returns its code, hostCpuLoad is in [0, 1], processMemory
// is positive with the platform's source, and NamedProcessLock keeps a second process out until it is released.
// Usage: r7_platform_seam_check            (the test)
//        r7_platform_seam_check --child <exit code>   (child mode: echoes stdin to stdout with a prefix, writes stderr)
//        r7_platform_seam_check --terminate <code>    (child mode: ends itself with terminateNow(code))
//        r7_platform_seam_check --try-lock <name>     (child mode: exit 0 when the lock was free, 3 when held elsewhere)
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/core/platform.h"
#include "mg_temp_dir.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;

int child(int code) {
    std::string in((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());
    std::fputs(("child-out:" + in).c_str(), stdout);
    std::fputs("child-err", stderr);
    std::fflush(stdout);
    std::fflush(stderr);
    return code;
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_platform_seam_check, int argc, char** argv) {
    // The runner passes the program name after its own path: <runner> r7_platform_seam_check [args]; this program
    // sees argv[0] = runner path (mg_test_main.h).
    if (argc >= 3 && std::string(argv[1]) == "--child") return child(std::atoi(argv[2]));
    if (argc >= 3 && std::string(argv[1]) == "--terminate") platform::terminateNow(std::atoi(argv[2]));
    if (argc >= 3 && std::string(argv[1]) == "--try-lock") {
        platform::NamedProcessLock lock(argv[2]);
        return lock.acquire(false) ? 0 : 3;
    }

    // traits
    if constexpr (platform::kWindows) {
        CHECK(platform::kPlatformName == "windows");
        CHECK(platform::kExecutableSuffix == ".exe");
        CHECK(platform::kTextNewline == "\r\n");
        CHECK(platform::kCaseInsensitiveFileNames);
        CHECK(platform::toTextNewlines("a\nb\r\nc") == "a\r\nb\r\r\nc");
    } else {
        CHECK(platform::kPlatformName == "posix");
        CHECK(platform::kExecutableSuffix.empty());
        CHECK(platform::kTextNewline == "\n");
        CHECK(!platform::kCaseInsensitiveFileNames);
        CHECK(platform::toTextNewlines("a\nb\r\nc") == "a\nb\r\nc");
    }

    // environment
    const std::string name = "MG_R7_PLATFORM_SEAM_VAR";
    CHECK(platform::unsetEnv(name));
    CHECK(!platform::getEnv(name).has_value());
    const std::string value = "caf\xC3\xA9 \xE2\x99\xAA \xF0\x9F\x8E\xB5 x=1";  // cafe-acute, note, musical-note emoji
    CHECK(platform::setEnv(name, value));
    CHECK(platform::getEnv(name).value_or("") == value);
    CHECK(platform::unsetEnv(name));
    CHECK(!platform::getEnv(name).has_value());
    CHECK(platform::setEnv(name, ""));
    if constexpr (platform::kWindows) CHECK(!platform::getEnv(name).has_value());  // C runtime: empty = unset
    else CHECK(platform::getEnv(name).value_or("x").empty());
    platform::unsetEnv(name);

    // error mode
    platform::suppressErrorDialogs();
    CHECK(platform::errorDialogsSuppressed());

    // time
    const std::tm tm = platform::utcCalendar(static_cast<std::time_t>(86400) * 365 + 3661);  // 1971-01-01 01:01:01
    CHECK(tm.tm_year == 71 && tm.tm_mon == 0 && tm.tm_mday == 1 && tm.tm_hour == 1 && tm.tm_min == 1 && tm.tm_sec == 1);
    volatile double sink = 0;
    for (int i = 0; i < 2000000; ++i) sink = sink + i * 0.5;
    const platform::CpuTimes cpu = platform::processCpuTimes();
    CHECK(cpu.source == (platform::kWindows ? "GetProcessTimes" : "getrusage"));
    CHECK(cpu.userSeconds >= 0.0 && cpu.kernelSeconds >= 0.0);

    // quoting
    CHECK(!platform::quoteArgument(std::string("a\0b", 3)).has_value());
    CHECK(!platform::quoteArgument("a\nb").has_value());
    CHECK(!platform::quoteArgument("a\rb").has_value());
    if constexpr (platform::kWindows) {
        CHECK(platform::quoteArgument("a b").value_or("") == "\"a b\"");
        CHECK(platform::quoteArgument("C:\\x\\").value_or("") == "\"C:\\x\\\\\"");
        CHECK(!platform::quoteArgument("a\"b").has_value());
        CHECK(!platform::quoteArgument("100%").has_value());
    } else {
        CHECK(platform::quoteArgument("a b").value_or("") == "'a b'");
        CHECK(platform::quoteArgument("it's").value_or("") == "'it'\\''s'");
        CHECK(platform::quoteArgument("a\"b%").value_or("") == "'a\"b%'");
    }

    // file system: links and reparse points are never followed by directory scans
    {
        namespace fs = std::filesystem;
        CHECK(!platform::isLinkOrReparsePoint(fs::file_status(fs::file_type::directory)));
        CHECK(!platform::isLinkOrReparsePoint(fs::file_status(fs::file_type::regular)));
        CHECK(platform::isLinkOrReparsePoint(fs::file_status(fs::file_type::symlink)));
        mgtest::ScopedTempDir tmp("mg-r7-platform-seam");
        const fs::path dir = tmp.path() / "real";
        std::error_code ec;
        fs::create_directories(dir, ec);
        CHECK(!ec);
        CHECK(!platform::isLinkOrReparsePoint(fs::directory_entry(dir).symlink_status()));
        const fs::path link = tmp.path() / "link";
        fs::create_directory_symlink(dir, link, ec);  // may be refused (Windows without developer mode)
        if (!ec) CHECK(platform::isLinkOrReparsePoint(fs::directory_entry(link).symlink_status()));
        // The no-follow temp folder: Windows exactly temp_directory_path; POSIX its canonical form (no link in it).
        std::error_code tec, sec;
        const fs::path nf = platform::noFollowTempDirectory(tec);
        CHECK(!tec && !nf.empty());
        if constexpr (platform::kWindows) CHECK(nf == fs::temp_directory_path(sec));
        else CHECK(nf == fs::canonical(fs::temp_directory_path(sec), sec));
        // The no-follow open path (docs/lab/macos.md MAC-RUN-010): macOS maps the /var, /tmp, /etc roots to /private/...
        // and refuses (names) any other link in a parent folder; every other platform returns the path unchanged.
        std::string refused = "x";
        const fs::path dbUnderLink = link / "ws" / "workspace.db";
        const fs::path mapped = platform::noFollowOpenPath(dbUnderLink, refused);
#if defined(__APPLE__)
        if (fs::is_symlink(fs::symlink_status(link, sec))) {
            CHECK(refused == (fs::canonical(tmp.path(), sec) / "link").string());  // named in its /private form
            CHECK(mapped == dbUnderLink);
        }
        std::string none = "x";
        const fs::path tmpDb = fs::path("/tmp") / "mg-nofollow" / "workspace.db";
        CHECK(platform::noFollowOpenPath(tmpDb, none) == fs::canonical("/tmp", sec) / "mg-nofollow" / "workspace.db");
        CHECK(none.empty());
        const fs::path realDb = dir / "workspace.db";
        CHECK(platform::noFollowOpenPath(realDb, none) == fs::canonical(dir, sec) / "workspace.db" && none.empty());
#else
        CHECK(mapped == dbUnderLink && refused.empty());
#endif
        // SQLite special names are not files and come back unchanged on every platform.
        for (const char* special : {":memory:", "", "file:ws.db?mode=memory"}) {
            std::string why = "x";
            CHECK(platform::noFollowOpenPath(fs::path(special), why) == fs::path(special) && why.empty());
        }
    }

    // program start: this runner in child mode
    const std::string self = argv[0];
    platform::CommandOptions opt;
    opt.stdinText = std::string("hello \xC3\xA9");
    auto r = platform::runCommand(self, {"r7_platform_seam_check", "--child", "7"}, opt);
    CHECK(r.exitCode == 7);
    CHECK(r.out == "child-out:hello \xC3\xA9");
    CHECK(r.err == "child-err");
    platform::CommandOptions quiet;
    quiet.captureStderr = false;
    quiet.stdinText = std::string();
    r = platform::runCommand(self, {"r7_platform_seam_check", "--child", "0"}, quiet);
    CHECK(r.exitCode == 0 && r.out == "child-out:" && r.err.empty());
    r = platform::runCommand(self, {"r7_platform_seam_check", "--child", std::string("1\n")});
    CHECK(r.exitCode == -1 && r.out.empty());
    r = platform::runCommand("", {});
    CHECK(r.exitCode == -1);
    platform::CommandOptions badDir;
    badDir.workingDirectory = std::filesystem::path("mg-r7-no-such-directory-xyz");
    r = platform::runCommand(self, {"r7_platform_seam_check", "--child", "0"}, badDir);
    CHECK(r.exitCode == -1);

    // process end (chore C47a): the code arrives as the child's exit code
    r = platform::runCommand(self, {"r7_platform_seam_check", "--terminate", "9"});
    CHECK(r.exitCode == 9);

    // host and process measurements (chore C47a). Windows, Linux and macOS implement them; other POSIX hosts answer
    // "not available" until they get their own implementation file. MG-2777: on the three hosts with seam bodies the
    // measurement is required, so a body that falls back to "unavailable" there fails.
#if defined(__linux__) || defined(__APPLE__)
    const bool measured = true;
#else
    const bool measured = platform::kWindows || platform::processMemory().source != "unavailable";
#endif
    const std::optional<double> load = platform::hostCpuLoad(std::chrono::milliseconds(200));
    if (measured) CHECK(load.has_value());
    if (load) CHECK(*load >= 0.0 && *load <= 1.0);
    const platform::ProcessMemory mem = platform::processMemory();
    if (measured) {
        CHECK(mem.ok);
        // Each host names its own measurement source: Windows GetProcessMemoryInfo, macOS task_info (Mach),
        // Linux and other procfs hosts procfs.
#if defined(__APPLE__)
        const char* expectedSource = "task_info";
#else
        const char* expectedSource = platform::kWindows ? "GetProcessMemoryInfo" : "procfs";
#endif
        CHECK(mem.source == expectedSource);
        CHECK(mem.privateBytes > 0 && mem.peakWorkingSet > 0 && mem.peakPrivateBytes > 0);
    } else {
        CHECK(!mem.ok && mem.privateBytes == 0);
    }
    const std::optional<std::int64_t> ram = platform::physicalMemoryBytes();
    CHECK(ram.has_value() && *ram > 0);
    const std::string compiler = platform::compilerDescription();
#if defined(_MSC_FULL_VER)
    CHECK(compiler == "MSVC " + std::to_string(_MSC_FULL_VER));
#else
    CHECK(!compiler.empty());
#endif
#if defined(__APPLE__)
    CHECK(platform::cpuBrand().has_value());  // MG-2777 AC-1/AC-4: the macOS body names the processor
#endif
    if (const auto brand = platform::cpuBrand()) CHECK(!brand->empty() && brand->front() != ' ' && brand->back() != ' ');
    for (const std::string& exe : platform::otherProcessExeNames()) {
        CHECK(!exe.empty());
        for (char c : exe) CHECK(!(c >= 'A' && c <= 'Z'));
    }

    // named process lock (chore C47a): a second process is kept out while this one holds it
    {
        const std::string lockName = "MidiGenesisR7SeamCheck";
        platform::NamedProcessLock lock(lockName);
        CHECK(!lock.held());
        CHECK(lock.acquire(false));
        CHECK(lock.held());
        CHECK(lock.acquire(false));  // already held by this object
        r = platform::runCommand(self, {"r7_platform_seam_check", "--try-lock", lockName});
        CHECK(r.exitCode == 3);
    }
    r = platform::runCommand(self, {"r7_platform_seam_check", "--try-lock", "MidiGenesisR7SeamCheck"});
    CHECK(r.exitCode == 0);

    std::printf("r7_platform_seam_check: OK (%s)\n", std::string(platform::kPlatformName).c_str());
    return 0;
}
