// MG-975 (Round 7 HC) mg_studio_failure_standin: a test-only stand-in for a studio CLI, copied into a planted --dev-bin
// folder as midigenesis_studio_core by the evidence.r7_runner_failure_standins case of r6_runner_harness. It reads
// MG_STUDIO_STANDIN and, without reading its arguments or writing any file:
//   crash      ends as a crashed process (Windows: 0xC0000005, an access violation exit status; POSIX: abort())
//   hang       sleeps 120 s, so the runner's per-call timeout fires
//   startfail  ends with 0xC0000142 (STATUS_DLL_INIT_FAILED) and prints nothing, as a child that failed to
//              initialise (Windows only; elsewhere it behaves as crash)
// Standard C++ only; it opens nothing and starts nothing.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

int main() {
    const char* m = std::getenv("MG_STUDIO_STANDIN");  // NOLINT(concurrency-mt-unsafe): single-threaded test helper
    const std::string mode = m ? m : "";
    if (mode == "hang") {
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
