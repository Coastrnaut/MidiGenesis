// MG-4575: silences of all lanes (include/midigenesis/analysis/song_silence.h).
#include "midigenesis/analysis/song_silence.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <set>
#include <tuple>

#include "midigenesis/analysis/factory_judge.h"

namespace mg::analysis {

namespace {

// The comment lines speak of a deliberate hole: silen..., gap(s), hole(s), stop(s), rest(s), break(s).
bool plannedHole(const std::vector<std::string>& comments) {
    static const std::set<std::string> words = {"gap", "gaps", "hole", "holes", "stop", "stops", "rest", "rests", "break", "breaks"};
    for (const auto& line : comments) {
        std::string l = line;
        for (char& c : l) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (l.find("silen") != std::string::npos) return true;
        std::string w;
        for (std::size_t i = 0; i <= l.size(); ++i) {
            if (i < l.size() && std::isalpha(static_cast<unsigned char>(l[i]))) {
                w += l[i];
                continue;
            }
            if (words.count(w)) return true;
            w.clear();
        }
    }
    return false;
}

chart::ChartWarning silenceWarning(const Silence& s, const std::string& next, const chart::ChartBars& bars) {
    const auto [first, last] = bars.touched(static_cast<double>(s.from), static_cast<double>(s.to));
    chart::ChartWarning w;
    w.code = "chart.song.silence";
    w.place = bars.bar(first);
    w.place.lane = "ALL";
    w.where = (first == last ? "song bar " + std::to_string(first) : "song bars " + std::to_string(first) + " to " + std::to_string(last)) +
              ", section \"" + w.place.section + "\"";
    char length[32];
    std::snprintf(length, sizeof length, "%.1f", s.seconds);
    w.message = std::string("all lanes are silent for ") + length + " seconds; " + next +
                " plays next. A silence over 2 seconds is held later, unless a # line says stop, rest, break, gap, hole or silence and it is 4 "
                "seconds at most";
    w.extra["last_song_bar"] = static_cast<std::int64_t>(last);
    w.extra["seconds"] = s.seconds;
    w.extra["next_lane"] = next;
    return w;
}

}  // namespace

std::vector<Silence> longSilences(std::vector<SoundSpan> notes, const std::function<double(long long)>& seconds,
                                  const std::vector<std::string>& comments) {
    std::sort(notes.begin(), notes.end(), [](const SoundSpan& a, const SoundSpan& b) { return std::tie(a.start, a.end) < std::tie(b.start, b.end); });
    const bool plan = plannedHole(comments);
    std::vector<Silence> out;
    long long end = 0;
    for (const auto& n : notes) {
        if (n.start > end && seconds(n.start) - seconds(end) > 2) {
            const double length = seconds(n.start) - seconds(end);
            out.push_back({end, n.start, length, length <= 4 && plan});
        }
        end = std::max(end, n.end);
    }
    return out;
}

std::vector<chart::ChartWarning> songWarnings(const chart::BuiltSong& song, const chart::ChartDocument& doc) {
    auto out = chart::chartWarnings(song, doc);
    const auto view = factory::songViewFromChart(song, doc);
    std::vector<SoundSpan> notes;
    for (const auto& [lane, ns] : view.lanes)
        for (const auto& n : ns) notes.push_back({n.start, n.start + n.dur});
    const chart::ChartBars bars(doc);
    for (const auto& s : longSilences(std::move(notes), [&view](long long tick) { return view.seconds(tick); }, view.comments)) {
        if (s.planned) continue;
        std::string next;  // of several lanes that begin together the first in track order
        for (const auto& code : view.laneCodes) {
            const auto it = view.lanes.find(code);
            if (it == view.lanes.end() || !next.empty()) continue;
            if (std::any_of(it->second.begin(), it->second.end(), [&s](const auto& n) { return n.start == s.to; })) next = code;
        }
        out.push_back(silenceWarning(s, next, bars));
    }
    return out;
}

}  // namespace mg::analysis
