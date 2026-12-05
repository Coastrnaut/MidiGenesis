// Stand-in benchmark and test runner of governance.r6_perf_runner_cmake (MG-864, R6-288). Copied under the names of
// the gate manifest's benchmarks or of the consolidated test runners, it plays them without Qt, a window or a GPU:
//   <name> --list        print the entries of MG_PERF_STANDIN_LIST (separated by ',' or ';'), one per line
//   <name> <args...>     append the arguments and QT_QPA_PLATFORM to MG_PERF_STANDIN_MARKER (when set), copy
//                        MG_PERF_STANDIN_REPORTS/<file name of the --out value> to the --out path, then by
//                        MG_PERF_STANDIN_MODE: "sleep" waits 60 s (a run that overruns its timeout), "exit:N" returns N
//                        without writing a report, anything else returns 0.
// Standard C++20 only; no network.
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

namespace fs = std::filesystem;

namespace {
std::string env(const char* name) {
    const char* v = std::getenv(name);
    return v ? std::string(v) : std::string();
}
}  // namespace

int main(int argc, char** argv) {
    if (argc >= 2 && std::string(argv[1]) == "--list") {
        std::string list = env("MG_PERF_STANDIN_LIST");
        std::size_t start = 0;
        while (start <= list.size()) {
            const auto pos = list.find_first_of(",;", start);
            const std::string item = list.substr(start, pos == std::string::npos ? std::string::npos : pos - start);
            if (!item.empty()) std::cout << item << "\n";
            if (pos == std::string::npos) break;
            start = pos + 1;
        }
        return 0;
    }
    std::string joined, out;
    for (int i = 1; i < argc; ++i) {
        if (i > 1) joined += ' ';
        joined += argv[i];
        if (std::string(argv[i]) == "--out" && i + 1 < argc) out = argv[i + 1];
    }
    const std::string marker = env("MG_PERF_STANDIN_MARKER");
    if (!marker.empty()) {
        std::ofstream m(marker, std::ios::app);
        m << joined << " | platform=" << env("QT_QPA_PLATFORM") << "\n";
    }
    const std::string mode = env("MG_PERF_STANDIN_MODE");
    if (mode.rfind("exit:", 0) == 0) return std::atoi(mode.c_str() + 5);
    const std::string reports = env("MG_PERF_STANDIN_REPORTS");
    if (!out.empty() && !reports.empty()) {
        std::error_code ec;
        fs::copy_file(fs::path(reports) / fs::path(out).filename(), fs::path(out), fs::copy_options::overwrite_existing, ec);
        if (ec) {
            std::cerr << "perf stand-in: cannot write " << out << ": " << ec.message() << "\n";
            return 3;
        }
    }
    if (mode == "sleep") std::this_thread::sleep_for(std::chrono::seconds(60));
    std::cout << "perf stand-in: done\n";
    return 0;
}
