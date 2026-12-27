// MG-1983: seam reading with an onset window (see the header).
#include "midigenesis/analysis/seam_onset_window.h"

#include <algorithm>
#include <cstdint>

namespace mg::analysis {

Composition onsetWindowSong(const Composition& song, int window, std::vector<int>* moved) {
    std::vector<Tick> ticks;
    for (const auto& b : seamReport(song).boundaries) ticks.push_back(b.tick);
    if (moved) moved->assign(ticks.size(), 0);
    Composition c = song;
    if (window <= 0 || ticks.empty()) return c;
    for (auto& t : c.tracks)
        for (auto& n : t.notes) {
            std::size_t best = ticks.size();
            Tick bestDistance = 0;
            for (std::size_t k = 0; k < ticks.size(); ++k) {
                const Tick d = n.start > ticks[k] ? n.start - ticks[k] : ticks[k] - n.start;
                if (d > window) continue;
                if (best == ticks.size() || d < bestDistance) best = k, bestDistance = d;  // earlier boundary on a tie
            }
            if (best == ticks.size() || bestDistance == 0) continue;
            n.start = ticks[best];
            if (moved) ++(*moved)[best];
        }
    for (auto& t : c.tracks)  // keep onset order
        std::stable_sort(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    return c;
}

Result<OnsetWindowReading> onsetWindowReading(const Composition& song, int window) {
    if (window < 0 || window > kOnsetWindowMax)
        return Result<OnsetWindowReading>::fail("studio.usage.onset_window",
                                                "the onset window is a whole number of ticks from 0 to " + std::to_string(kOnsetWindowMax));
    OnsetWindowReading r;
    r.window = window;
    const Composition c = onsetWindowSong(song, window, &r.movedPerBoundary);
    for (int m : r.movedPerBoundary) r.moved += m;
    r.report = seamReport(c);
    return r;
}

Json onsetWindowReadingJson(const OnsetWindowReading& r) {
    Json j = Json::object();
    j["schema"] = kOnsetWindowSchema;
    j["window"] = Json(r.window);
    j["moved"] = Json(r.moved);
    Json bs = Json::array();
    for (std::size_t k = 0; k < r.report.boundaries.size(); ++k) {
        const SeamBoundary& b = r.report.boundaries[k];
        Json o = Json::object();
        o["index"] = Json(b.index);
        o["bar"] = Json(b.bar);
        o["tick"] = Json(static_cast<std::int64_t>(b.tick));
        o["section_before"] = b.sectionBefore;
        o["section_after"] = b.sectionAfter;
        o["moved"] = Json(k < r.movedPerBoundary.size() ? r.movedPerBoundary[k] : 0);
        Json v = Json::object();
        for (const auto& [id, x] : b.values) v[id] = Json(x);
        o["values"] = v;
        Json u = Json::object();
        for (const auto& [id, why] : b.unknown) u[id] = why;
        o["unknown"] = u;
        o["cadence"] = b.cadenceSubtype;
        bs.push(o);
    }
    j["boundaries"] = bs;
    j["statement"] = "Seam measures read with onsets within the window of a section boundary placed at the boundary; "
                     "the frozen measures and E17 are unchanged. Descriptive, not a judgement of the music.";
    return j;
}

}  // namespace mg::analysis
