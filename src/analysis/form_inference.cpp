// MG-2029: see form_inference.h.
#include "midigenesis/analysis/form_inference.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <utility>

#include "midigenesis/core/time.h"

namespace mg::analysis {

namespace {

struct UnitNotes {
    Tick start = 0, end = 0;
    std::map<std::pair<long long, int>, int> onsets;  // (slot, pitch) -> count
    int count = 0;
};

bool pitched(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel;
}

std::string letterFor(int i) {
    std::string s(1, static_cast<char>('A' + i % 26));
    if (i >= 26) s += std::to_string(i / 26 + 1);
    return s;
}

// Matched onsets of b against a when b = a shifted by t semitones.
int matched(const UnitNotes& a, const UnitNotes& b, int t) {
    int m = 0;
    for (const auto& [key, n] : b.onsets) {
        auto it = a.onsets.find({key.first, key.second - t});
        if (it != a.onsets.end()) m += std::min(n, it->second);
    }
    return m;
}

}  // namespace

FormReading inferForm(const Composition& c) {
    FormReading r;
    std::vector<UnitNotes> units;
    std::vector<std::pair<int, int>> spans;  // start bar, bars
    if (!c.sections.empty()) {
        r.basis = "sections";
        for (const auto& s : c.sections) spans.push_back({s.startBar, s.bars});
    } else {
        r.basis = "blocks4";
        const int total = c.totalBars();
        for (int b = 0; b < total; b += kFormBlockBars) spans.push_back({b, std::min(kFormBlockBars, total - b)});
    }
    for (const auto& [startBar, bars] : spans) {
        UnitNotes u;
        u.start = c.timeMap.barToTick(startBar);
        u.end = c.timeMap.barToTick(startBar + std::max(0, bars));
        units.push_back(std::move(u));
    }
    for (const auto& t : c.tracks) {
        if (!pitched(t) || t.muted) continue;
        for (const auto& n : t.notes) {
            if (n.velocity <= 0) continue;
            for (auto& u : units) {
                if (n.start < u.start || n.start >= u.end) continue;
                const Tick beat = std::max<Tick>(1, c.timeMap.ticksPerBeat(c.timeMap.tickToBar(u.start).bar));
                const long long slot = ((n.start - u.start) * 8 + beat / 2) / beat;
                ++u.onsets[{slot, n.pitch}];
                ++u.count;
                break;
            }
        }
    }
    int letters = 0;
    for (std::size_t i = 0; i < units.size(); ++i) {
        FormUnit fu;
        fu.startBar = spans[i].first;
        fu.bars = spans[i].second;
        fu.onsets = units[i].count;
        if (units[i].count >= kFormMinOnsets) {
            double best = 0.0;
            for (std::size_t j = 0; j < i; ++j) {
                if (units[j].count < kFormMinOnsets || units[j].end - units[j].start != units[i].end - units[i].start) continue;
                for (int k = 0; k <= 24; ++k) {
                    const int t = k == 0 ? 0 : (k % 2 == 1 ? (k + 1) / 2 : -(k / 2));  // 0, +1, -1, +2, -2, ...
                    const double sim = 2.0 * matched(units[j], units[i], t) / static_cast<double>(units[i].count + units[j].count);
                    if (sim >= kFormRepeatSimilarity && sim > best) {
                        best = sim;
                        fu.repeats = static_cast<int>(j);
                        fu.transpose = t;
                        fu.similarity = sim;
                    }
                }
            }
        }
        fu.letter = fu.repeats >= 0 ? r.units[static_cast<std::size_t>(fu.repeats)].letter : letterFor(letters++);
        r.units.push_back(std::move(fu));
    }
    for (std::size_t i = 0; i < r.units.size(); ++i) r.form += (i ? " " : "") + r.units[i].letter;
    return r;
}

Json formReadingJson(const FormReading& r) {
    Json j = Json::object();
    j["basis"] = r.basis;
    j["form"] = r.form;
    Json units = Json::array();
    for (const auto& u : r.units) {
        Json x = Json::object();
        x["start_bar"] = u.startBar + 1;
        x["bars"] = u.bars;
        x["letter"] = u.letter;
        x["repeats"] = u.repeats >= 0 ? Json(u.repeats + 1) : Json(nullptr);
        x["transpose"] = u.transpose;
        x["similarity"] = u.similarity;
        x["onsets"] = u.onsets;
        units.push(std::move(x));
    }
    j["units"] = std::move(units);
    j["note"] = "form read from the notes (labels ignored); a description, not a judgement";
    return j;
}

}  // namespace mg::analysis
