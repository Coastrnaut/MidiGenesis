// mg_owner_standin (MG-865, R6-289): a stand-in for a DAW or tool program in CTest governance.r6_owner_tools_cmake.
// Standard C++ only. Every start appends one line (the arguments) to the file named by MG_STANDIN_MARKER, so a test can
// prove that a dry run started nothing. MG_STANDIN_MODE selects the behaviour:
//   reaper-done  write "done 0" to the file named by MG_REAPER_DONE (what the REAPER import script does), exit 0
//   exit         exit 0 without a done marker
//   sleep        sleep 10 s (outlives a short runner timeout)
// It never opens a window, a socket or any file other than the two named above.
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <string>
#include <thread>

namespace {
std::string env(const char* name) {
    const char* v = std::getenv(name);  // NOLINT(concurrency-mt-unsafe): single-threaded test helper
    return v ? std::string(v) : std::string();
}
}  // namespace

int main(int argc, char** argv) {
    const std::string marker = env("MG_STANDIN_MARKER");
    if (!marker.empty()) {
        std::ofstream out(marker, std::ios::app | std::ios::binary);
        out << "start";
        for (int i = 1; i < argc; ++i) out << ' ' << argv[i];
        out << '\n';
    }
    const std::string mode = env("MG_STANDIN_MODE");
    if (mode == "reaper-done") {
        const std::string done = env("MG_REAPER_DONE");
        if (!done.empty()) {
            std::ofstream d(done, std::ios::binary);
            d << "done 0\n";
        }
        return 0;
    }
    if (mode == "sleep") {
        std::this_thread::sleep_for(std::chrono::seconds(10));
        return 0;
    }
    return 0;
}
