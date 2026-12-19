// File helpers of lakh-select shared with giga-select (MG-3709): the lead-lane cells of a kept file and the refusal of
// an output folder inside a Git working tree. Defined in lakh_commands.cpp. Qt-free.
#pragma once

#include "files.h"

#include <string>

namespace mgevidence::lakh {

// The lead lane of one kept file under the shared rule (MG-3704 FR-017), on the song as `analyze` opens a MIDI file.
struct Lead {
    std::string track, median, name;  // cells; empty when there is no lead lane
    bool loadFailed = false;
};
Lead leadOf(const fs::path& file);

// Throws EvidenceError (exit 5) when `dir` or a parent holds a .git entry.
void refuseInsideGit(const fs::path& dir);

}  // namespace mgevidence::lakh
