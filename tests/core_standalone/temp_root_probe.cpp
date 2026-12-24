// Planted test program for core.test_temp_root (MG-4426, tests/governance/temp_root_test.cmake): leaves files in its
// temporary folder on purpose and ends in different ways. The files are the job of tests/support/mg_temp_root.h.
//   temp_root_probe plain           touches nothing and returns 0
//   temp_root_probe leave <code>    returns <code>
//   temp_root_probe exit <code>     calls std::exit, standing in its temporary folder
//   temp_root_probe die             ends at once, as after a kill
//   temp_root_probe second          starts "leave 0" as an independent run beside itself, then looks for its own files
//   temp_root_probe parent <file>   starts "hold <file>" as a child, then ends at once
//   temp_root_probe hold <file>     makes <file>.ready and runs until <file> exists (at most a minute)
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>

#include "mg_temp_root.h"
#include "mg_test_main.h"

namespace fs = std::filesystem;

namespace {

bool waitFor(const fs::path& file) {
    for (int i = 0; i < 600; ++i) {
        if (fs::exists(file)) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    return false;
}

int start(const std::string& runner, const std::string& arguments, bool wait) {
    const std::string program = "\"" + runner + "\" temp_root_probe " + arguments;
#ifdef _WIN32
    // The first word is "start" or "call": cmd removes the outer quotes of a line that begins with one.
    return std::system(((wait ? "call " : "start \"\" /B ") + program + " > nul 2>&1").c_str());
#else
    return std::system((program + " > /dev/null 2>&1" + (wait ? "" : " &")).c_str());
#endif
}

}  // namespace

MG_TEST_MAIN_ARGS(temp_root_probe, int argc, char** argv) {
#ifdef SIGPIPE
    // core.test_temp_root starts eight runs at once in one execute_process, which pipes each run's output into the next.
    // A run whose reader has already ended must end with its own result, as on Windows, not be killed by SIGPIPE.
    std::signal(SIGPIPE, SIG_IGN);
#endif
    const std::string mode = argc > 1 ? argv[1] : "";
    const std::string value = argc > 2 ? argv[2] : "0";
    if (mode == "plain") return 0;
    const fs::path temp = fs::temp_directory_path();
    if (mode == "hold") {
        std::ofstream(value + ".ready") << "ready\n";
        const bool told = waitFor(value);
        fs::remove(value + ".ready");
        return told ? 0 : 1;
    }
    fs::create_directories(temp / "probe" / "below");
    std::ofstream(temp / "probe" / "below" / "file.txt") << "left on purpose\n";
    std::ofstream(temp / "probe" / "read-only.txt") << "left on purpose\n";
    fs::permissions(temp / "probe" / "read-only.txt", fs::perms::owner_write, fs::perm_options::remove);
    std::printf("temp=%s\n", temp.generic_string().c_str());
    std::fflush(stdout);
    if (mode == "leave") return std::atoi(value.c_str());
    if (mode == "exit") {
        fs::current_path(temp / "probe");
        std::exit(std::atoi(value.c_str()));
    }
    if (mode == "die") std::_Exit(9);
    if (mode == "parent") {
        start(argv[0], "hold \"" + value + "\"", false);
        std::_Exit(waitFor(value + ".ready") ? 9 : 8);
    }
    if (mode == "second") {
        // An independent run starts with the folder this one was started with, not as its child.
        const fs::path before = mgtest::environmentPath("MG_TEST_TEMP_ROOT").parent_path();
        for (const char* v : {"TEMP", "TMP", "TMPDIR"}) mgtest::setEnvironmentPath(v, before);
        mgtest::setEnvironmentPath("MG_TEST_TEMP_ROOT", "none");
        const int code = start(argv[0], "leave 0", true);
        std::printf("second run: %d, own files: %s\n", code, fs::exists(temp / "probe" / "below" / "file.txt") ? "there" : "gone");
        return 0;
    }
    std::fprintf(stderr, "temp_root_probe: unknown mode '%s'\n", mode.c_str());
    return 2;
}
