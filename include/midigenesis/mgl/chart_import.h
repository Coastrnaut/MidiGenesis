#pragma once
// MG-3714: whole-song MIDI -> MG Chart importer. Turns a Standard MIDI File (format 0 or 1, any PPQ) into one CHART 3
// chart whose export (writeSmf) gives back every note per part (channel, program at the first note, drum flag), the
// tempo map, the time signatures and the key signatures. Content the chart does not hold (controllers, pitch bend,
// aftertouch, later program changes, system exclusive, text, other meta events) is left out and reported per code.
// MG-3729: marker events become SECTIONs, track 0's name the SONG title, track names LANE name= options.
// MG-3728: a part's lanes follow the notes of one source track and channel; the lane comes from the track name, then
// the GM program (drum parts: their most frequent pitch), then the dialect's order (warning chart.import.lane_by_order).
// The importer compiles its own chart and checks the round trip before it returns one. Qt-free, no I/O.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/chart.h"

namespace mg::chart {

struct ImportOptions {
    Dialect dialect = Dialect::Funk;
    std::size_t maxChartBytes = 16u * 1024u * 1024u;
    std::string title;  // MG-3729: empty = track 0's first name, else "Imported MIDI" (diagnostic chart.import.no_title)
    // Test seam only (core.chart_import plants chart.import.roundtrip_mismatch with it): edits the chart text before the
    // self-check. Never set by the CLI or the MCP tool.
    std::function<void(std::string&)> editChart;
};

struct ImportResult {
    std::string chart;            // CHART 3 text; empty on a refusal
    Json report;                  // mg.chart.import/1
    std::string refusalCode;      // chart.import.*; empty when the chart was made
    std::string refusalMessage;
    // MG-4264: the sentence about tracks of the file that its header does not name (midi::leftOutTracksText); they are not in the
    // chart, and the report lists them under the loss chart.import.tracks_left_out. Empty when there are none.
    std::string leftOutTracks;
    bool ok() const { return refusalCode.empty(); }
};

ImportResult importMidi(const std::vector<std::uint8_t>& bytes, const ImportOptions& options = {});

}  // namespace mg::chart
