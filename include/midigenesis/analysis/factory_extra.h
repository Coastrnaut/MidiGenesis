#pragma once
// MG-3671 (owner decision 200, harness parity rows 123-125): the factory's extra measurements. Intended kick and bass
// unisons (written grid against the delivered build), call and answer phrases from pattern names, and the pitch-bend
// reset guard read from the delivered MIDI bytes. Qt-free, no I/O. Spec: specs/3671-mg-3671-factory-extra-checks/.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"

namespace mg::analysis::factory {

inline constexpr int kUnisonMatchMs = 15;
inline constexpr int kBendLateTicks = 45;
inline constexpr int kBendSetTicks = 60;

struct UnisonRow {
    std::string section, at, lane;  // at = "bar:step" (bar from 1 inside the section, step from 1 in sixteenths)
    double offsetMs = 0;            // bass minus kick in the delivered build
    bool matched = false;
};
struct Unisons {
    std::vector<UnisonRow> rows;
    int matched = 0, expected = 0;
    bool pairedByNearest = false;  // the two builds differ in note count
};
// `delivered` is the song as built; `grid` the same chart expanded with ExpandOptions::writtenGrid.
Unisons unisonsOf(const chart::BuiltSong& delivered, const chart::BuiltSong& grid);
Json unisonsJson(const Unisons& u);

struct AnswerRow {
    std::string lane;
    int startBar = 0, endBar = 0;  // song bars from 1
    std::string source;            // "line N: <stripped line>"
};
std::vector<AnswerRow> answersOf(const chart::ChartDocument& doc);
Json answersJson(const std::vector<AnswerRow>& rows);

struct BendExample {
    std::string track;
    long long tick = 0;
    double semitones = 0;
    long long setBefore = 0;
    long long resetAfter = -1;  // -1: no later reset
    std::string kind;           // late_reset | left_bent
};
struct BendResult {
    int notes = 0, bends = 0, lateReset = 0, leftBent = 0, onPurpose = 0;
    std::vector<BendExample> examples;  // at most five
    bool holds() const { return lateReset + leftBent > 0; }
};
// Reads Standard MIDI bytes. factory.midi.unreadable when the bytes are no MIDI file.
Result<BendResult> bendResetOf(const std::vector<std::uint8_t>& smf);
Json bendJson(const BendResult& b);

}  // namespace mg::analysis::factory
