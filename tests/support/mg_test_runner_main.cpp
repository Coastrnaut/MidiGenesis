// main() of a consolidated test runner (tests/cmake/MidiGenesisTestRunners.cmake).
//
//   <runner> <program> [args...]   run one test or check program (argv[0] stays the runner path)
//   <runner> --list                print the program names of this runner
//   <runner> --planted-marker      print the planted stand-in marker this runner carries (MG-3774)
//   <runner> --live-call-guard     print the state of MG_NO_LIVE_CALLS after the start (MG-4742)
// MG-3774: every runner carries the planted stand-in marker, so with MG_NO_LIVE_CALLS=1 the live-call guard lets a
// runner (e.g. the fake Claude Code program `mg_core_tests fake_claude_cli`) start: it is never a live model.
// MG-4426: each run of a program gets a temporary folder of its own, removed at its end or by its next run (mg_temp_root.h).
// MG-5234: the documents folder that the studio suggests for new songs is one in that temporary folder, made when something is
// first saved there. Qt's test mode (mg_test_main.h) leaves the person's real documents in place.
// A direct run from a shell is headless: offscreen Qt platform, configured plugin folder, no dialogs (mg_headless.h).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#include "mg_headless.h"
#include "mg_temp_root.h"
#include "mg_test_main.h"
#ifdef MG_TEST_RUNNER_QT
#include "midigenesis/qt/studio_profile.h"
#endif

namespace mg::test {

std::vector<Program>& programs() {
    static std::vector<Program> all;
    return all;
}

std::vector<std::string>& sweptQtNames() {
    static std::vector<std::string> names;
    return names;
}

Registration::Registration(const char* name, int (*fn)()) { programs().push_back({name, fn, nullptr}); }
Registration::Registration(const char* name, int (*fn)(int, char**)) { programs().push_back({name, nullptr, fn}); }

}  // namespace mg::test

namespace {
// Must equal mg::ai::plantedStandInMarker() (checked by qt.live_call_guard); referenced below so it stays in the file.
const char kPlantedStandInMarker[] = "MG-PLANTED-STAND-IN/1 (MG-3774 test runner, never a live model)";
}  // namespace

int main(int argc, char** argv) {
    mg::test::prepareHeadlessStart(argc, argv);  // before any program builds its Q*Application: no window or dialog (mg_headless.h)
    const auto& all = mg::test::programs();
    if (argc >= 2 && std::strcmp(argv[1], "--planted-marker") == 0) {
        std::printf("%s\n", kPlantedStandInMarker);
        return 0;
    }
    if (argc >= 2 && std::strcmp(argv[1], "--live-call-guard") == 0) {
        const char* v = std::getenv("MG_NO_LIVE_CALLS");
        const bool on = v != nullptr && std::strcmp(v, "1") == 0;  // the product's rule (mg::ai::noLiveCalls)
        std::printf("MG_NO_LIVE_CALLS=%s guard=%s\n", v ? v : "", on ? "on" : "off");
        return 0;
    }
    if (argc >= 2 && std::strcmp(argv[1], "--list") == 0) {
        for (const auto& p : all) std::printf("%s\n", p.name);
        return 0;
    }
    if (argc >= 2) {
        for (const auto& p : all) {
            if (std::strcmp(p.name, argv[1]) != 0) continue;
            // Static: it also goes when the program ends with std::exit.
            const std::string runner = std::filesystem::path(argv[0]).stem().string();  // apart: GCC 15 takes path(argv[0]) for a declaration
            static const mgtest::RunTemp temp(runner, p.name);
            mg::test::sweptQtNames() = temp.sweptQtNames();
#ifdef MG_TEST_RUNNER_QT
            const auto documents = std::filesystem::temp_directory_path() / "mg-documents";
            mg::qt::setPersonFoldersForTests(mg::qt::PersonFolders{{}, {}, QString::fromStdU16String(documents.generic_u16string())});
#endif
            argv[1] = argv[0];  // the program sees the runner path as argv[0] and its own arguments after it
            return p.main0 ? p.main0() : p.main2(argc - 1, argv + 1);
        }
        std::fprintf(stderr, "%s: no test program named '%s' (see --list)\n", argv[0], argv[1]);
        return 2;
    }
    std::fprintf(stderr, "usage: %s <program> [args...] | --list  (%zu programs)\n", argc > 0 ? argv[0] : "runner",
                 all.size());
    return 2;
}
