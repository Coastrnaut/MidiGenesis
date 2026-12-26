#pragma once
// MG-4576: where something stands in a built MG Chart song: lane, section, the bar in the section and the bar of the song.
// The bar is that of the written step, before swing, late= and the lane's random shift (of a copied note: with the layer's later=), so a note on beat 1 that sounds a
// little early keeps its own bar. Used by the range check (MG-4576); other chart warnings give the same place. Qt-free.
#include <string>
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

private:
    struct Bar {
        double start = 0;
        std::string section;
        int bar = 0;
    };
    std::vector<Bar> bars_;
};

// {"lane", "section", "section_bar", "song_bar", "places"}, the same fields in every check; the line is a field beside it.
Json placeJson(const ChartPlace& p);
// VIBES, section "A" bar 1 (song bar 1)
std::string placeText(const ChartPlace& p);

}  // namespace mg::chart
