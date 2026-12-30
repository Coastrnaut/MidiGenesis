#pragma once
// MG-1982: numbers of a plan that can be changed without changing a note. For each density, variation, energy, tension and
// engine value up to 11 values over its allowed range are put in its place and the plan is compiled; neighbours with the
// same notes make a range. MG-4184: a track's REGISTER is one number too, both ends moved together by every whole semitone
// from -6 to +6 (13 values; a move past MIDI 0..127 is not compiled), and settingsNotTried() names every setting that is
// never tried. The report speaks only about the values it tried. Qt-free, offline, deterministic.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/mgl/ast.h"

namespace mg::mgl {

struct ValueRangeOptions {
    std::uint64_t seed = 1;
    std::size_t maxValues = 40;  // numbers of the plan that are tried
};

struct ValueRange {
    std::string path;  // "/tracks/0/density"
    std::string what;  // "track BASS DENSITY"
    double value = 0.0;
    double from = 0.0, to = 0.0;  // the first and last tried value with the same notes
    int tried = 0;                // values tried for this number, its own included
};

struct ValueRangeReport {
    bool compiled = false;  // false: the plan itself does not compile, nothing was tried
    std::vector<ValueRange> ranges;
    std::size_t valuesTried = 0;  // numbers of the plan
    std::size_t valuesLeft = 0;   // numbers beyond maxValues, not tried
};

ValueRangeReport identicalOutputRanges(const Document& plan, const ValueRangeOptions& options = {});
std::string formatValueRange(const ValueRange& range);

// MG-4184, MG-5364: the items of a SECTION, a level, a TRACK and an IN override and the statements for the whole song that
// identicalOutputRanges never tries, sorted (the rules of docs/mgl/grammar.md). With a plan, also each PARAM of that plan that
// its engine does not declare ("PARAM density_mode").
std::vector<std::string> settingsNotTried();
std::vector<std::string> settingsNotTried(const Document& plan);

}  // namespace mg::mgl
