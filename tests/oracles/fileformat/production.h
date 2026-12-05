// Production MIDI export oracle of the independent file-format oracles (MG-861, R6-286): re-derives every value of an
// export folder's stems.json from the MIDI files with the independent reader (smf.h) and, with a project and a lanes
// document, re-derives keyswitch, articulation-controller and lane events exactly. Standard C++20 only.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include "../metric_family/json.h"
#include "smf.h"

namespace oracle {

// Python-style KeyError: what() is the repr of the missing key ('name').
struct KeyErr : std::runtime_error {
    explicit KeyErr(const std::string& key) : std::runtime_error("'" + key + "'") {}
};

struct ProductionResult {
    std::vector<std::string> bad;
    int files = 0;
    std::int64_t notes = 0, keyswitches = 0, laneEvents = 0;
};

// .mgproj: first line JSON header with contentSha256, the body after it (without its final newline, universal newlines)
// must hash to it. Throws SmfError("project content hash mismatch").
JValue loadProject(const std::string& path);

ProductionResult checkExport(const std::string& folder, const JValue* project, const JValue* lanes);

// Helpers shared with the reader self-test.
std::int64_t roundHalfAway(std::int64_t num, std::int64_t den);
std::vector<std::pair<std::int64_t, std::int64_t>> laneEvents(const JValue& lane, int ppq,
                                                              const std::vector<std::tuple<std::int64_t, int, int>>& meters);
struct ArticulationExpect {
    std::vector<std::tuple<std::int64_t, std::int64_t, std::int64_t, std::int64_t>> keyswitches;  // on, off, pitch, vel
    std::vector<std::tuple<std::int64_t, std::int64_t, std::int64_t>> ccs;                        // tick, controller, value
    int clamped = 0;
    int mixed = 0;
};
// notes: (start, pitch, articulation index)
ArticulationExpect expectedArticulation(const std::vector<std::tuple<std::int64_t, std::int64_t, std::int64_t>>& notes,
                                        const JValue& amap);

}  // namespace oracle
