// MG-1487 interlock reading anchored to a selected phrase (see the header). Uses the groove family's sixteenth grid
// (detail::makeSixteenthGrid with the song's rhythm settings) read-only; metric_groove.cpp and metric_families.h are
// not changed, so groove.complementary_coverage keeps its value for every song.
#include "midigenesis/analysis/phrase_interlock.h"

#include <algorithm>
#include <cstdio>
#include <set>

#include "metric_families.h"
#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis {

namespace {

struct Part {
    std::size_t track = 0;
    std::set<long long> all;     // every occupied slot of the song
    std::set<long long> phrase;  // occupied slots whose bar is in the phrase
};

std::string fmt3(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.3f", v);
    return buf;
}

}  // namespace

Result<PhraseInterlock> phraseInterlock(const Composition& song, int firstBar, int bars) {
    using R = Result<PhraseInterlock>;
    if (firstBar < 1 || bars < 1) return R::fail("interlock.bad_phrase", "a phrase needs a first bar from 1 and at least one bar");
    Tick lastEnd = -1;
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes)
            if (n.duration > 0) lastEnd = std::max(lastEnd, n.end());
    if (lastEnd < 0) return R::fail("interlock.bad_phrase", "the song has no notes");
    const int songLastBar = song.timeMap.tickToBar(lastEnd - 1).bar + 1;  // 1-based
    if (firstBar > songLastBar)
        return R::fail("interlock.bad_phrase", "bar " + std::to_string(firstBar) + " is after the song's last bar " + std::to_string(songLastBar));

    PhraseInterlock r;
    r.firstBar = firstBar;
    r.lastBar = static_cast<int>(std::min<long long>(static_cast<long long>(firstBar) + bars - 1, songLastBar));
    const detail::SixteenthGrid g = detail::makeSixteenthGrid(song, rhythmSettingsFrom(song));
    const std::size_t b0 = static_cast<std::size_t>(r.firstBar - 1), b1 = static_cast<std::size_t>(r.lastBar);  // [b0, b1)
    for (std::size_t b = b0; b < b1 && b < g.bars.size(); ++b) r.phraseSlots += g.slotsIn(b);

    std::vector<Part> parts;
    for (std::size_t ti = 0; ti < song.tracks.size(); ++ti) {
        Part p;
        p.track = ti;
        for (const auto& n : song.tracks[ti].notes) {
            if (n.duration <= 0) continue;
            const long long x = g.slotOf(n.start);
            p.all.insert(x);
            const std::size_t bar = g.where(x).first;
            if (bar >= b0 && bar < b1) p.phrase.insert(x);
        }
        if (!p.all.empty()) parts.push_back(std::move(p));
    }
    // whole-song busiest part (most occupied slots, earliest track on ties)
    {
        std::size_t best = 0;
        for (std::size_t i = 1; i < parts.size(); ++i)
            if (parts[i].all.size() > parts[best].all.size()) best = i;
        if (!parts.empty()) r.songBusiest = song.tracks[parts[best].track].name;
    }
    std::vector<const Part*> in;
    for (const auto& p : parts)
        if (!p.phrase.empty()) in.push_back(&p);
    if (in.size() < 2) {
        r.reason = "fewer than two parts with notes in the phrase";
        return r;
    }
    const Part* busiest = in.front();
    for (const Part* p : in)
        if (p->phrase.size() > busiest->phrase.size()) busiest = p;
    r.busiest = song.tracks[busiest->track].name;
    r.busiestSlots = static_cast<int>(busiest->phrase.size());
    std::set<long long> all;
    for (const Part* p : in) all.insert(p->phrase.begin(), p->phrase.end());
    r.unionSlots = static_cast<int>(all.size());
    for (const Part* p : in) {
        if (p == busiest) continue;
        PartFill f{song.tracks[p->track].name, static_cast<int>(p->phrase.size()), 0};
        for (long long x : p->phrase)
            if (!busiest->phrase.count(x)) ++f.fills;
        r.others.push_back(std::move(f));
    }
    const int gaps = r.phraseSlots - r.busiestSlots;
    if (gaps <= 0) {
        r.reason = "the busiest part occupies every grid slot of the phrase";
        return r;
    }
    r.known = true;
    r.share = double(r.unionSlots - r.busiestSlots) / double(gaps);
    return r;
}

std::string phraseInterlockText(const PhraseInterlock& r) {
    std::string out = "bars " + std::to_string(r.firstBar) + "-" + std::to_string(r.lastBar) + ": ";
    if (!r.known) out += "unknown (" + r.reason + ")\n";
    else
        out += "busiest " + r.busiest + " (" + std::to_string(r.busiestSlots) + " of " + std::to_string(r.phraseSlots) + " slots; whole song: " +
               r.songBusiest + "), others fill " + std::to_string(r.unionSlots - r.busiestSlots) + " of " + std::to_string(r.phraseSlots - r.busiestSlots) +
               " gaps (" + fmt3(r.share) + ")\n";
    for (const auto& f : r.others)
        out += "  " + f.part + ": " + std::to_string(f.slots) + " slots, fills " + std::to_string(f.fills) + " gaps\n";
    return out;
}

}  // namespace mg::analysis
