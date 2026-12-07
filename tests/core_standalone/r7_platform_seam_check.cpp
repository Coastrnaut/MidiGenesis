// MG-986 core.r7_platform_seam: every function of the platform seam (include/midigenesis/core/platform.h) on the host,
// against the per-platform answers of specs/986-mg-986-platform-seam-process-env/contracts/platform-seam.md: traits,
// newline conversion, environment round trip (non-ASCII UTF-8, unset), error-mode state, UTC calendar time, process
// CPU times, argument quoting and its refusals, and program start (the runner starts itself in child mode: standard
// output, standard error, standard input and exit code; an unquotable argument starts nothing and returns -1), and
// the link test of directory scans (chore C45: a regular directory is not a link; a symlink is, where the host allows
// creating one; the Windows junction case stays covered by the workspace scan tests, mklink /J is not available here).
// Usage: r7_platform_seam_check            (the test)
//        r7_platform_seam_check --child <exit code>   (child mode: echoes stdin to stdout with a prefix, writes stderr)
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <iostream>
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

    std::printf("r7_platform_seam_check: OK (%s)\n", std::string(platform::kPlatformName).c_str());
    return 0;
}
