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

// Names the time since the last start of this computer; a record keeps it beside the id and the start time. Linux needs it: there
// a start time counts from the start of the computer, so after a restart another process can have the same id and start time.
// Empty on macOS, where a start time is a date, and when it can't be read.
std::string currentBootId();

// `startTime` as processStartTime (platform.h) and `bootId` as currentBootId wrote them into the record. On Linux a record
// without a boot id is never "alive", only "unknown" or "gone". Never looks a process up by name; changes nothing.
// Never ask about a record from another computer or container: ids and start times mean nothing there, and "gone" would be
// wrong. The caller must know that the record was written here, for example from a computer name in the record.
ProcessLife recordedProcessLife(long long pid, const std::string& startTime, const std::string& bootId);

}  // namespace mg::platform
