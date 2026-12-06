// mg_start_failure_standin (chore C9, 2026-12-06): the planted interpreter of CTest
// governance.r6_ledger_cpp_bind_start_failure (tests/ledger_cpp/bind_start_failure.cmake), built for that test only.
// It replaces a Windows batch file, which needed a governance.r6_tooling_portable allowlist entry: a CMake script can
// only exit 0 or 1, and the case needs the Windows start-failure status 0xC0000142 (STATUS_DLL_INIT_FAILED).
//   MG_STANDIN_COUNTER  a file holding a count: while it is above zero the stand-in lowers it by one and exits with
//                       0xC0000142 without running anything (as a child that failed to initialise);
//   MG_STANDIN_PYTHON   otherwise the stand-in runs this interpreter with its own arguments and returns its exit code.
// Standard C++ only; it opens no file other than the counter and starts no program other than MG_STANDIN_PYTHON.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

namespace {
std::string env(const char* name) {
    const char* v = std::getenv(name);  // NOLINT(concurrency-mt-unsafe): single-threaded test helper
    return v ? std::string(v) : std::string();
}

std::string quoted(const std::string& s) { return "\"" + s + "\""; }
}  // namespace

int main(int argc, char** argv) {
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
    std::string cmd = quoted(python);
    for (int i = 1; i < argc; ++i) cmd += " " + quoted(argv[i]);
#ifdef _WIN32
    cmd = quoted(cmd);  // cmd /c removes the outer quotes of the whole line
#endif
    std::fflush(stdout);
    const int rc = std::system(cmd.c_str());  // NOLINT(cert-env33-c): runs the configured test interpreter only
#ifdef _WIN32
    return rc;  // the interpreter's exit code
#else
    return rc == -1 ? 1 : (rc >> 8) & 0xFF;  // wait status -> exit code
#endif
}
