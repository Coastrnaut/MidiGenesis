// MG-5242 core.process_life (macOS, Linux): recordedProcessLife tells a living process from one that has ended, from one that
// nobody has collected yet and from a later one with the same id, and says "unknown" when it can't tell.
#include "midigenesis/core/process_life.h"

#include <cstdio>
#include <string>

#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include "mg_test_main.h"
#include "midigenesis/core/platform.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (ok) return;
    std::printf("FAIL %s\n", what);
    ++failures;
}
}  // namespace

MG_TEST_MAIN(process_life_check) {
    using mg::platform::ProcessLife;
    using mg::platform::processStartTime;
    using mg::platform::recordedProcessLife;

    const std::string boot = mg::platform::currentBootId();
    const long long me = ::getpid();
    const auto mine = processStartTime(me);
    check(mine.has_value(), "the own start time can be read");
    check(recordedProcessLife(me, mine.value_or(""), boot) == ProcessLife::alive, "this process is alive");
    check(recordedProcessLife(me, mine.value_or("") + "1", boot) == ProcessLife::gone, "the same id with another start time is a later process");
    check(recordedProcessLife(me, "", boot) == ProcessLife::unknown, "a record without a start time can't be told");

#if defined(__linux__)
    check(!boot.empty() && boot == mg::platform::currentBootId(), "the boot id can be read and stays");
    check(recordedProcessLife(me, mine.value_or(""), "another") == ProcessLife::gone, "a record from before a restart is gone");
    check(recordedProcessLife(me, mine.value_or(""), "") == ProcessLife::unknown, "without a boot id it can't be told");
    check(recordedProcessLife(me, mine.value_or("") + "1", "") == ProcessLife::gone, "another start time is another process all the same");
#else
    check(recordedProcessLife(me, mine.value_or(""), "") == ProcessLife::alive, "a date as start time needs no boot id");
#endif

    const pid_t child = ::fork();
    if (child == 0) {
        for (;;) ::pause();
    }
    check(child > 0, "a second process starts");
    const auto start = processStartTime(child);
    const std::string recorded = start.value_or("");
    check(start.has_value() && recordedProcessLife(child, recorded, boot) == ProcessLife::alive, "the second process is alive");
    check(recordedProcessLife(child, recorded + "1", boot) == ProcessLife::gone, "the id and the start time must belong together");
    ::kill(child, SIGSTOP);
    int status = 0;
    ::waitpid(child, &status, WUNTRACED);
    check(recordedProcessLife(child, recorded, boot) == ProcessLife::alive, "a stopped process is alive");
    ::kill(child, SIGKILL);
    siginfo_t info{};
    check(::waitid(P_PID, static_cast<id_t>(child), &info, WEXITED | WNOWAIT) == 0, "it has ended, and nobody has collected it");
    check(recordedProcessLife(child, recorded, boot) == ProcessLife::gone, "an ended process that nobody has collected is gone");
    check(recordedProcessLife(child, "", boot) == ProcessLife::gone, "also without a start time");
    ::waitpid(child, &status, 0);
    check(recordedProcessLife(child, recorded, boot) == ProcessLife::gone, "a collected process is gone");

    check(recordedProcessLife(0, "1", boot) == ProcessLife::gone && recordedProcessLife(-1, "1", boot) == ProcessLife::gone &&
              recordedProcessLife(1LL << 40, "1", boot) == ProcessLife::gone,
          "no process has such an id");
    // Process 1 belongs to the system: its start time isn't the recorded one, or it can't be read. It is never "alive" here.
    check(recordedProcessLife(1, "none", boot) != ProcessLife::alive, "another user's process with another start time is not the recorded one");
    check(recordedProcessLife(1, "", boot) == ProcessLife::unknown, "another user's process is seen");

    if (failures == 0) std::printf("process_life_check: OK\n");
    return failures == 0 ? 0 : 1;
}
