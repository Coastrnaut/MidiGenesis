// MG-975 (the platform plan HC) mg_studio_failure_standin: a test-only stand-in for a studio CLI, copied into a planted --dev-bin
// folder as midigenesis_studio_core by the evidence.r7_runner_failure_standins case of r6_runner_harness. It reads
// MG_STUDIO_STANDIN and, without writing any file (it reads its arguments only for `--version`, see hang):
//   crash      ends as a crashed process (Windows: 0xC0000005, an access violation exit status; POSIX: abort())
//   hang       sleeps 120 s, so the runner's per-call timeout fires. The runner's `--version --json` provenance probe
//              (mg_evidence runner_checks.cpp versionJson, no timeout) waited out the whole sleep and then saw exit 0
//              with no output; MAC-TT-4 answers that probe at once with the same exit 0 and no output, so the run
//              records are unchanged and the case no longer spends about 115 s in the probe.
//   startfail  ends with 0xC0000142 (STATUS_DLL_INIT_FAILED) and prints nothing, as a child that failed to
//              initialise (Windows only; elsewhere it behaves as crash)
// Standard C++ only; it opens nothing and starts nothing.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

int main(int argc, char** argv) {
    const char* m = std::getenv("MG_STUDIO_STANDIN");  // NOLINT(concurrency-mt-unsafe): single-threaded test helper
    const std::string mode = m ? m : "";
    if (mode == "hang") {
        for (int i = 1; i < argc; ++i)
            if (std::string(argv[i]) == "--version") return 0;  // the provenance probe: exit 0, no output, at once
        std::this_thread::sleep_for(std::chrono::seconds(120));
        return 0;
    }
#ifdef _WIN32
    if (mode == "startfail") std::_Exit(static_cast<int>(0xC0000142u));
    if (mode == "crash") std::_Exit(static_cast<int>(0xC0000005u));
#else
    if (mode == "crash" || mode == "startfail") std::abort();
#endif
    std::fprintf(stderr, "mg_studio_failure_standin: MG_STUDIO_STANDIN must be crash, hang or startfail\n");
    return 2;
}
