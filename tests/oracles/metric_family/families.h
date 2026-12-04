// Independent recomputation of the round-2 metric families (MG-843, R6-267; ported from the former Python oracle of
// MG-258..MG-272). Standard C++20 only: this file and its siblings must never include product headers, link product
// libraries or copy product code (governance.oracle_independence).
#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "json.h"

namespace oracle {

struct Note {
    std::int64_t start = 0;
    std::int64_t duration = 0;
    int pitch = 0;
    int velocity = 0;
};

struct Track {
    std::string role;
    bool hasChannel = false;
    int channel = 0;
    std::vector<Note> notes;
};

struct Section {
    std::int64_t startTick = 0, endTick = 0;
    int startBar = 0, bars = 0;
    double tension = 0.0;
};

struct Meter { int bar = 0, numerator = 4, denominator = 4; };
struct KeyChange { int bar = 0; int tonic = 0; std::string scale; };
struct Tempo { std::int64_t tick = 0, micros = 500000; };
struct Chord {
    std::int64_t start = 0, duration = 0;
    int root = 0;
    std::vector<int> pitchClasses;
};

// The product's dump of one reference fixture (notes, sections, chords, maps) as plain data.
struct Doc {
    std::string fixture;
    std::int64_t ticksPerBeat = 0, ticksPerBar = 0, ppq = 0;
    int tonic = 0;
    std::string scale;
    std::vector<Track> tracks;
    std::vector<Section> sections;
    std::vector<Meter> meters;
    std::vector<KeyChange> keyChanges;
    std::vector<std::pair<std::string, std::string>> metadata;
    std::vector<Tempo> tempos;
    std::vector<Chord> chords;
};

Doc docFromJson(const JValue& j);

// Ordered metric values: id -> value, std::nullopt = unknown. Order = the documented id order of each family.
using Values = std::vector<std::pair<std::string, std::optional<double>>>;
std::optional<double> lookup(const Values& v, const std::string& id);

Values pitchFamily(const Doc& d);
Values intervalFamily(const Doc& d);
Values harmonicFamily(const Doc& d);
Values voiceFamily(const Doc& d);
Values tensionFamily(const Doc& d);
Values rhythmFamily(const Doc& d);
Values grooveFamily(const Doc& d);
Values textureFamily(const Doc& d);
Values formFamily(const Doc& d);
Values developmentFamily(const Doc& d);
Values expressiveFamily(const Doc& d);
Values audioFamily(int rate, int channels, const std::vector<int>& samples);

extern const std::vector<std::string> kAudioIds;

// Helpers shared with the checks.
bool isDrumRole(const std::string& role);
std::vector<Note> skyline(const std::vector<Note>& notes);
struct MeterBar { std::int64_t start, ticksPerBeat; int beats; };
std::vector<MeterBar> meterBars(const Doc& d, std::int64_t until);
double pyRound(double x);  // Python round(): half to even

}  // namespace oracle
