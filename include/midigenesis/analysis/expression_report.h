#pragma once
// MG-1393: which expression events a song uses: channel pressure, poly pressure and MPE zones (MIDI Polyphonic Expression,
// one channel per sounding note). Contract: specs/1393-mg-1393-mgl-expression-controls-musician-create/contracts/expression.md.
// Counts only; no judgement. Part of mg_core: no Qt, no I/O.
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

struct MpeZone {
    int channel = 1;  // zone channel, 1 or 16
    int voices = 0;   // number of voice channels next to it
    // On the voice channels:
    int notes = 0, bends = 0, timbre = 0, pressure = 0;
};

struct ExpressionReport {
    int channelPressure = 0;
    int polyPressure = 0;
    std::vector<MpeZone> zones;  // channel 1 first
    bool empty() const { return channelPressure == 0 && polyPressure == 0 && zones.empty(); }
};

ExpressionReport expressionReport(const Composition& c);
Json expressionReportToJson(const ExpressionReport& r);

}  // namespace mg::analysis
