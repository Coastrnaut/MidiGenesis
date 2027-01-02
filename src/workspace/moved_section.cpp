#include "midigenesis/workspace/moved_section.h"

#include <algorithm>
#include <map>
#include <tuple>

namespace mg::ws {
namespace {

std::string nameOf(const Section& s) { return s.label.empty() ? s.type : s.label; }

const Section* sectionAt(const Composition& c, int bar) {
    for (const Section& s : c.sections)
        if (bar >= s.startBar && bar < s.startBar + s.bars) return &s;
    return nullptr;
}

// Whether a section called `name` starts at a bar of `newer` where none of that name started in `older`.
bool standsAtANewPlace(const Composition& older, const Composition& newer, const std::string& name) {
    std::set<int> before;
    for (const Section& s : older.sections)
        if (nameOf(s) == name) before.insert(s.startBar);
    return std::any_of(newer.sections.begin(), newer.sections.end(),
                       [&](const Section& s) { return nameOf(s) == name && !before.count(s.startBar); });
}

// The notes of each bar, by track, place in the bar, length and pitch. Only tracks that both versions have.
using BarMusic = std::vector<std::tuple<StableId, Tick, Tick, int>>;
std::map<int, BarMusic> musicByBar(const Composition& c, const Composition& other) {
    std::map<int, BarMusic> out;
    for (const Track& t : c.tracks) {
        if (std::none_of(other.tracks.begin(), other.tracks.end(), [&](const Track& o) { return o.id == t.id; })) continue;
        for (const Note& n : t.notes) {
            const int bar = c.timeMap.tickToBar(n.start).bar;
            out[bar].emplace_back(t.id, n.start - c.timeMap.barToTick(bar), n.duration, n.pitch);
        }
    }
    for (auto& [bar, notes] : out) std::sort(notes.begin(), notes.end());
    return out;
}

using Bars = std::map<int, BarMusic>;
// Whether the old music of `bar` stands in the bar `at` now, and did not stand there before.
bool movedTo(const Bars& older, const Bars& newer, int bar, int at) {
    const auto was = older.find(bar), now = newer.find(at), before = older.find(at);
    return was != older.end() && now != newer.end() && now->second == was->second && (before == older.end() || before->second != was->second);
}
// The bar where the old music of `bar` stands now; -1 when it is still there or did not move. One bar alone can be a repeated note, so a bar
// beside it must have moved by as many bars. `expected`: where it stands when it moved together with the bar before it.
int newBarOfMusic(const Bars& older, const Bars& newer, int bar, int expected) {
    const auto was = older.find(bar), now = newer.find(bar);
    if (was == older.end() || (now != newer.end() && now->second == was->second)) return -1;
    const auto together = [&](int at) {
        return movedTo(older, newer, bar, at) && (movedTo(older, newer, bar - 1, at - 1) || movedTo(older, newer, bar + 1, at + 1));
    };
    if (together(expected)) return expected;
    for (const auto& entry : newer)
        if (together(entry.first)) return entry.first;
    return -1;
}

std::string barsText(int first, int last) {
    return first == last ? "bar " + std::to_string(first) : "bars " + std::to_string(first) + "-" + std::to_string(last);
}

}  // namespace

std::vector<MovedSection> movedSections(const Composition& older, const Composition& newer, const std::set<int>& bars) {
    std::vector<MovedSection> out;
    std::map<int, BarMusic> was, now;
    bool musicRead = false;
    for (const int bar : bars) {
        MovedSection m;
        m.firstBar = m.lastBar = bar + 1;
        if (const Section* s = sectionAt(older, bar); s && !nameOf(*s).empty()) {
            const Section* there = sectionAt(newer, bar);
            m.was = nameOf(*s);
            m.is = there ? nameOf(*there) : std::string();
            if (m.was == m.is || !standsAtANewPlace(older, newer, m.was)) continue;
        } else {
            if (!musicRead) {
                was = musicByBar(older, newer);
                now = musicByBar(newer, older);
                musicRead = true;
            }
            const bool runs = !out.empty() && out.back().nowFrom != 0 && out.back().lastBar == bar;
            const int at = newBarOfMusic(was, now, bar, runs ? out.back().nowFrom + bar - out.back().firstBar : -1);
            if (at < 0) continue;
            m.nowFrom = at + 1;
        }
        if (!out.empty()) {
            MovedSection& last = out.back();
            const bool follows = last.lastBar == bar && last.was == m.was && last.is == m.is &&
                                 (m.nowFrom == 0 ? last.nowFrom == 0 : last.nowFrom != 0 && m.nowFrom - last.nowFrom == m.firstBar - last.firstBar);
            if (follows) {
                last.lastBar = m.lastBar;
                continue;
            }
        }
        out.push_back(std::move(m));
    }
    return out;
}

std::string describeMovedSection(const MovedSection& m) {
    const std::string bars = barsText(m.firstBar, m.lastBar);
    if (m.nowFrom)
        return "the music of " + bars + " stands in " + barsText(m.nowFrom, m.nowFrom + m.lastBar - m.firstBar) + " now";
    return "sections " + bars + ": was " + m.was + ", is " + (m.is.empty() ? "none" : m.is);
}

}  // namespace mg::ws
