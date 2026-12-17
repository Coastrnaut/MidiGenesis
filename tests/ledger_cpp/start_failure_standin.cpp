// mg_start_failure_standin (chore C9, 2026-12-06): the planted interpreter of CTest
// governance.r6_ledger_cpp_bind_start_failure (tests/ledger_cpp/bind_start_failure.cmake).
// It replaces a Windows batch file, which needed a governance.r6_tooling_portable allowlist entry: a CMake script can
// only exit 0 or 1, and the case needs the Windows start-failure status 0xC0000142 (STATUS_DLL_INIT_FAILED).
//   MG_STANDIN_COUNTER  a file holding a count: while it is above zero the stand-in lowers it by one and exits with
//                       0xC0000142 without running anything (as a child that failed to initialise);
//   MG_STANDIN_PYTHON   otherwise the stand-in runs this interpreter with its own arguments and returns its exit code.
// With `--hold-append FILE READY` it is the other program of governance.ledger_crash_safety (MG-3434): it opens FILE,
// writes the file READY, waits until mg_ledger has put its new file (FILE.<...>.tmp) beside it, adds one line end to FILE
// a tenth of a second later and closes it. mg_ledger retries the replace for about two seconds (41 tries, 50 ms apart);
// the earlier half-second wait left too little of that window on a loaded machine (gate, CI shards), where a late
// wake-up let mg_ledger give up with "cannot replace" before the change was made (the likely cause of the flaky
// governance.ledger_crash_safety). Exit 0 when it did, 3 when no new file showed up within two minutes.
// Standard C++ only; it opens no file other than those named here and starts no program other than MG_STANDIN_PYTHON.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>

namespace {
std::string env(const char* name) {
    const char* v = std::getenv(name);  // NOLINT(concurrency-mt-unsafe): single-threaded test helper
    return v ? std::string(v) : std::string();
}

std::string inQuotes(const std::string& s) { return "\"" + s + "\""; }

int holdAndAppend(const std::filesystem::path& file, const std::filesystem::path& ready) {
    namespace fs = std::filesystem;
    std::ofstream held(file, std::ios::binary | std::ios::app);
    if (!held) return 2;
    std::ofstream(ready) << "open\n";
    const std::string name = file.filename().string() + ".";
    for (int i = 0; i < 2400; ++i) {
        std::error_code ec;
        for (fs::directory_iterator it(file.parent_path(), ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = it->path().filename().string();
            if (n.rfind(name, 0) != 0 || it->path().extension() != ".tmp") continue;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));  // the first attempts to replace FILE fail meanwhile
            held << "\n";
            held.close();
            return held ? 0 : 2;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    return 3;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc == 4 && std::string(argv[1]) == "--hold-append") return holdAndAppend(argv[2], argv[3]);
    const std::string counter = env("MG_STANDIN_COUNTER");
    const std::string python = env("MG_STANDIN_PYTHON");
    if (counter.empty() || python.empty()) {
        std::fprintf(stderr, "mg_start_failure_standin: MG_STANDIN_COUNTER and MG_STANDIN_PYTHON are required\n");
        return 2;
    }
    long left = 0;
    {
        std::ifstream in(counter);
        in >> left;
    }
    if (left > 0) {
        std::ofstream(counter, std::ios::trunc) << (left - 1) << "\n";
        return static_cast<int>(0xC0000142u);  // the start-failure status of a child that never ran
    }
    std::string cmd = inQuotes(python);
    for (int i = 1; i < argc; ++i) cmd += " " + inQuotes(argv[i]);
#ifdef _WIN32
    cmd = inQuotes(cmd);  // cmd /c removes the outer quotes of the whole line
#endif
    std::fflush(stdout);
    const int rc = std::system(cmd.c_str());  // NOLINT(cert-env33-c): runs the configured test interpreter only
#ifdef _WIN32
    return rc;  // the interpreter's exit code
#else
    return rc == -1 ? 1 : (rc >> 8) & 0xFF;  // wait status -> exit code
#endif
}
