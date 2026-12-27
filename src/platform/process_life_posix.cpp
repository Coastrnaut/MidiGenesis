// MG-5242, macOS and Linux: see include/midigenesis/core/process_life.h. Stand-in for the red test: looks at the id only.
#include "midigenesis/core/process_life.h"

#include <signal.h>

namespace mg::platform {
ProcessLife recordedProcessLife(long long pid, const std::string&) {
    return ::kill(static_cast<pid_t>(pid), 0) == 0 ? ProcessLife::alive : ProcessLife::gone;
}
}  // namespace mg::platform
