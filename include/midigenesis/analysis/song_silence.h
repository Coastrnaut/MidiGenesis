#pragma once
// MG-4575: silences of all lanes. One rule for the judge of finished songs (factory.judge.silence), for `chart lint` and for
// `midi-export`, so that a chart is warned about exactly the silences that hold its song later. Qt-free.
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/mgl/chart_places.h"

namespace mg::analysis {

struct SoundSpan {
    long long start = 0, end = 0;  // ticks; the note rings until `end`
};
struct Silence {
    long long from = 0, to = 0;  // ticks: the last note's end (or the song's start) and the next note's start
    double seconds = 0;
    bool planned = false;  // a comment line speaks of it and it is at most 4 seconds long
};
// Every silence of more than 2 seconds before a note, in time order. What follows the last note is none.
std::vector<Silence> longSilences(std::vector<SoundSpan> notes, const std::function<double(long long)>& seconds,
                                  const std::vector<std::string>& comments);

// All warnings of a built chart with their places: bends, mutes (chart::chartWarnings), then the silences that are not planned.
std::vector<chart::ChartWarning> songWarnings(const chart::BuiltSong& song, const chart::ChartDocument& doc);

}  // namespace mg::analysis
