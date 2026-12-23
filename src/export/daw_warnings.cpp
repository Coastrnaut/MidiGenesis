// MG-2318: DAW export warnings (see the header).
#include "midigenesis/export/daw_warnings.h"

#include <algorithm>

namespace mg::exporter {

std::vector<DawWarning> dawExportWarnings(const Composition& song) {
    Tick lastEnd = -1;
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes) lastEnd = std::max(lastEnd, n.end());
    if (lastEnd <= 0) return {};
    Tick lastChange = 0;
    for (const auto& t : song.timeMap.tempos()) lastChange = std::max(lastChange, t.tick);
    for (const auto& m : song.timeMap.meters()) lastChange = std::max(lastChange, song.timeMap.barToTick(m.bar));
    if (lastChange <= lastEnd) return {};
    const int changeBar = song.timeMap.tickToBar(lastChange).bar + 1;
    const int endBar = song.timeMap.tickToBar(lastEnd - 1).bar + 1;
    DawWarning w;
    w.code = "tempo_map_outlasts_notes";
    w.text = w.code + ": the last tempo or meter change is at bar " + std::to_string(changeBar) + " (tick " + std::to_string(lastChange) +
             "), after the last note ends at bar " + std::to_string(endBar) + " (tick " + std::to_string(lastEnd) +
             "); a DAW may extend the song with silence";
    return {w};
}

}  // namespace mg::exporter
