// MG-4742, MG-4879: how a test program treats MG_NO_LIVE_CALLS when it starts.
//
// With MG_NO_LIVE_CALLS=1 the product refuses real models, model programs, the person's stored keys and their key-ring record
// (MG-3774, MG-4741). CTest sets it for every test; this rule covers a program that a person starts by hand:
//   - absent or empty -> 1, silently; programs started from here inherit it;
//   - 1 -> kept, silently;
//   - 0 -> kept only when the paid path is named on the same command line (mg_qt_tests provider_smoke --key-file FILE);
//     otherwise 1, with a line on stderr;
//   - anything else, a misspelling -> 1, with a line on stderr (the product reads every value but "1" as off).
// The three runners apply it in mg_headless.h. Every other program under tests/ gets live_call_start.cpp from CMake
// (tests/cmake/MidiGenesisTestPrograms.cmake). mg_real_run, the client of the approved paid runs, keeps the variable as given.
// Standard library only: the independent checkers (tests/oracles) use it too.
#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace mg::test {

inline void setEnv(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value);  // updates the CRT copies and the process environment block (inherited by children)
#else
    setenv(name, value, 1);
#endif
}

// The person wrote 0. hybrid_run uses it to open the port of the model server on this computer, and nothing else.
inline bool liveCallsOffAsked = false;

// `provider_smoke` as the first argument and a later `--key-file` with a file name.
inline bool namesPaidPath(int argc, char** argv) {
    if (argc < 2 || std::strcmp(argv[1], "provider_smoke") != 0) return false;
    for (int i = 2; i + 1 < argc; ++i)
        if (std::strcmp(argv[i], "--key-file") == 0 && argv[i + 1][0] != '\0' && argv[i + 1][0] != '-') return true;
    return false;
}

inline void guardLiveCalls(bool paidPathNamed) {
    constexpr const char* kName = "MG_NO_LIVE_CALLS";
    const char* v = std::getenv(kName);
    if (v != nullptr && std::strcmp(v, "1") == 0) return;
    if (v != nullptr && std::strcmp(v, "0") == 0) {
        liveCallsOffAsked = true;
        if (paidPathNamed) {
            std::fprintf(stderr, "test runner: MG_NO_LIVE_CALLS=0: the guard is OFF; real models and stored keys can be reached\n");
            return;
        }
        std::fprintf(stderr, "test program: MG_NO_LIVE_CALLS=0 is followed only for mg_qt_tests provider_smoke --key-file FILE; the guard is ON\n");
    } else if (v != nullptr && *v != '\0') {
        std::fprintf(stderr, "test program: MG_NO_LIVE_CALLS='%s' is not 0 or 1; the guard is ON\n", v);
    }
    setEnv(kName, "1");
}

// With MG_TEST_GUARD_REPORT=1: say the guard's state and end before the program does anything. core.test_program_guard finds
// the text "mg-test-start-guard/1" in the program file before it starts it. The status is a failure, so that a setting left in a shell
// never looks like a passed test.
inline void reportGuardIfAsked() {
    const char* ask = std::getenv("MG_TEST_GUARD_REPORT");
    if (ask == nullptr || std::strcmp(ask, "1") != 0) return;
    const char* v = std::getenv("MG_NO_LIVE_CALLS");
    const bool on = v != nullptr && std::strcmp(v, "1") == 0;  // the product's rule (mg::ai::noLiveCalls)
    std::printf("mg-test-start-guard/1 MG_NO_LIVE_CALLS=%s guard=%s\n", v ? v : "", on ? "on" : "off");
    std::fflush(stdout);
    std::fflush(stderr);
    std::_Exit(86);
}

}  // namespace mg::test
