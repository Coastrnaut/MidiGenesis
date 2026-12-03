// MG-550 Qt-free check of the open-phase model: order, names, person-facing texts, non-decreasing fractions from 0 to 1,
// and which phases can be cancelled (everything before SessionStart; Recovery only at its start, before it writes).
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/workspace/open_progress.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::ws;

static_assert(kOpenPhaseCount == 8);
static_assert(static_cast<int>(OpenPhase::Lock) == 0 && static_cast<int>(OpenPhase::Done) == 7);

MG_TEST_MAIN(workspace_open_progress_check) {
    const OpenPhase all[] = {OpenPhase::Lock, OpenPhase::Database, OpenPhase::Head, OpenPhase::RecoveryScan,
                             OpenPhase::Recovery, OpenPhase::SessionStart, OpenPhase::Services, OpenPhase::Done};
    const char* names[] = {"lock", "database", "head", "recovery_scan", "recovery", "session_start", "services", "done"};
    double last = -1.0;
    for (int i = 0; i < kOpenPhaseCount; ++i) {
        CHECK(openPhaseName(all[i]) == names[i]);
        CHECK(!openPhaseText(all[i]).empty());
        CHECK(openPhaseFraction(all[i]) >= last);
        last = openPhaseFraction(all[i]);
        CHECK(openPhaseCancellable(all[i]) == (i < 5));
    }
    CHECK(openPhaseFraction(OpenPhase::Lock) == 0.0 && openPhaseFraction(OpenPhase::Done) == 1.0);
    CHECK(openPhaseText(OpenPhase::Head) == "Reading the current version...");
    std::puts("workspace_open_progress_check: OK");
    return 0;
}
