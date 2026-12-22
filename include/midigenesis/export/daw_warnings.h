#pragma once
// MG-2318 (extends MG-101): warnings a MIDI export prints for a DAW import, never written into a file. Qt-free.
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::exporter {

struct DawWarning {
    std::string code;  // tempo_map_outlasts_notes
    std::string text;  // the whole line, beginning with the code
};
// "tempo_map_outlasts_notes: the last tempo or meter change is at bar <b> (tick <t>), after the last note ends at bar <n>
// (tick <e>); a DAW may extend the song with silence" when the song's last tempo or meter change (other than at tick 0)
// lies after the end of its last note. Bars are 1-based: a change's bar is the bar it starts, the note-end bar holds the
// last sounding tick. Empty for a song without notes and for a change at or before the end tick.
std::vector<DawWarning> dawExportWarnings(const Composition& song);

}  // namespace mg::exporter
