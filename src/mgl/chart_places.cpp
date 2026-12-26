// MG-4576: the place of a note in a built MG Chart song (include/midigenesis/mgl/chart_places.h).
#include "midigenesis/mgl/chart_places.h"

namespace mg::chart {

ChartBars::ChartBars(const ChartDocument& doc) {
    double t = 0;
    for (const auto& s : doc.sections)
        for (std::size_t i = 0; i < s.metres.size(); ++i) {
            bars_.push_back({t, s.name, static_cast<int>(i) + 1});
            t += static_cast<double>(s.metres[i].num) * 4 * doc.ppq / s.metres[i].den;
        }
}

ChartPlace ChartBars::at(double tick) const {
    ChartPlace p;
    if (bars_.empty()) return p;
    std::size_t i = 0;
    while (i + 1 < bars_.size() && bars_[i + 1].start <= tick + 1e-6) ++i;  // a triplet step is a sum of thirds
    p.section = bars_[i].section;
    p.bar = bars_[i].bar;
    p.songBar = static_cast<int>(i) + 1;
    return p;
}

Json placeJson(const ChartPlace& p) {
    return JsonObject{{"lane", p.lane},
                      {"section", p.section},
                      {"section_bar", static_cast<std::int64_t>(p.bar)},
                      {"song_bar", static_cast<std::int64_t>(p.songBar)},
                      {"places", static_cast<std::int64_t>(p.places)}};
}

std::string placeText(const ChartPlace& p) {
    return p.lane + ", section \"" + p.section + "\" bar " + std::to_string(p.bar) + " (song bar " + std::to_string(p.songBar) + ")";
}

}  // namespace mg::chart
