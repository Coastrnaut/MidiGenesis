#pragma once
// MG-4576: where something stands in a built MG Chart song: lane, section, the bar in the section and the bar of the song.
// The bar is that of the written step, before swing, late= and the lane's random shift (of a copied note: with the layer's
// later=), so a note on beat 1 that sounds a little early keeps its own bar.
// MG-4575: the warnings of a chart that name lane and bar. `chart lint` and `midi-export` print them; they are never stored,
// never counted and change no exit code. Qt-free.
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/chart.h"

namespace mg::chart {

struct ChartPlace {
    std::string lane;     // lane code
    std::string section;  // the section's name
    int bar = 0;          // bar in the section, from 1; 0 when it stands nowhere in the song
    int songBar = 0;      // bar of the song, from 1; 0 when it stands nowhere in the song
    int places = 1;       // how many places the finding stands for; 0 when it stands nowhere in the song
    int line = 0;         // line of the chart, from 1; 0 when none
};

// The bars of a song in ticks, from the sections and their metres, as the builder lays them out.
class ChartBars {
public:
    explicit ChartBars(const ChartDocument& doc);
    // The place of a tick. A tick before the song counts for its first bar, one after its end for its last.
    ChartPlace at(double tick) const;
    // The place of a bar of the song, from 1; without a bar when the song has none such.
    ChartPlace bar(int songBar) const;
    // The first and the last bar of the song of which [from, to) covers more than 12 ticks (at 480 a quarter note).
    std::pair<int, int> touched(double from, double to) const;

private:
    struct Bar {
        double start = 0;
        std::string section;
        int bar = 0;
    };
    std::vector<Bar> bars_;
    double end_ = 0;
    double least_ = 12;
};

// The first and the last bar, from 1, of which [from, to) covers more than `least` ticks; {0, 0} when there is none. `starts` are the
// bars' first ticks. One rule for a chart's warnings and the judge of finished songs (MG-4577).
std::pair<int, int> touchedBars(const std::vector<double>& starts, double end, double least, double from, double to);

// {"lane", "section", "section_bar", "song_bar", "places"}, the same fields in every check; the line is a field beside it.
Json placeJson(const ChartPlace& p);
// VIBES, section "A" bar 1 (song bar 1)
std::string placeText(const ChartPlace& p);

struct ChartWarning {
    std::string code;     // chart.bend.falls_back, chart.mute.more_lanes, chart.song.silence
    ChartPlace place;     // the first place; `places` counts them
    std::string where;    // the place in words
    std::string message;  // what is wrong and what to write
    Json extra = Json::object();  // the fields of this code only
};
// The bends that fall back under a ringing note and the mutes that silence a lane they do not name, by chart line.
std::vector<ChartWarning> chartWarnings(const BuiltSong& song, const ChartDocument& doc);
// Where the pattern that has chart line `line` plays: its lane, its first pass and the number of passes (0: in no section).
ChartPlace patternPlace(const BuiltSong& song, const ChartDocument& doc, int line);
// `LEAD, pattern used at section "V" bar 1 (song bar 1), 4 places`, or `LEAD, not used in any section`
std::string patternPlaceText(const ChartPlace& p);
// The line `midi-export` prints for a finding of the reader, with the place between its "line N: " and its text, both unchanged.
std::string placedLine(const BuiltSong& song, const ChartDocument& doc, const Diagnostic& d);
// "warning CODE: WHERE: MESSAGE" without a line end
std::string warningLine(const ChartWarning& w);
Json warningJson(const ChartWarning& w);

}  // namespace mg::chart
