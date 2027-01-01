// MG-4879: applies the rule of live_call_start.h before main(). CMake links this one object into every program under tests/
// outside the three runners (tests/cmake/MidiGenesisTestPrograms.cmake), so a new test program has it without a line of its own.
#include "live_call_start.h"

namespace {
struct GuardAtStart {
    GuardAtStart() {
        mg::test::guardLiveCalls(false);  // no paid path outside the Qt runner
        mg::test::reportGuardIfAsked();
    }
};
}  // namespace

// Ahead of the program's own start-up objects where the compiler can say so; before main() everywhere.
#if defined(_MSC_VER)
#pragma warning(disable : 4073)  // "initializers put in library initialization area": meant
#pragma init_seg(lib)
static const GuardAtStart guardAtStart;
#elif defined(__APPLE__)
[[maybe_unused]] static const GuardAtStart guardAtStart;
#else
static const GuardAtStart guardAtStart __attribute__((init_priority(101)));
#endif
