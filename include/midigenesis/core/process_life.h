#pragma once
// MG-5242 (the part for macOS and Linux): is the process that a record names by its id and start time still alive?
// Only compiled off Windows so far; the Windows side belongs to the rest of MG-5242.
#include <string>

namespace mg::platform {

enum class ProcessLife {
    alive,    // a process with this id and this start time runs
    gone,     // no process has this id, it has ended (also when nobody has collected it yet), or the id belongs to a later one
    unknown,  // a process has this id, but its start time can't be read, or the record names none: treat it as alive
};

// `startTime` as processStartTime (platform.h) wrote it into the record. Never looks a process up by name; changes nothing.
ProcessLife recordedProcessLife(long long pid, const std::string& startTime);

}  // namespace mg::platform
