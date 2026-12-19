// MG-1495 accent-shift audition (see the header).
#include "midigenesis/export/accent_audition.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace mg::audio {

namespace {

struct Pos {
    int num = 4, den = 4;  // the bar's meter
    int slot = 0;          // sixteenth in the bar
    int slots = 16;        // sixteenths in the bar
};

Pos positionOf(const Composition& c, Tick tick) {
    const BarPosition bp = c.timeMap.tickToBar(tick);
    const Tick six = std::max<Tick>(1, Tick(c.timeMap.ppq()) / 4);
    const MeterChange m = c.timeMap.meterAtBar(bp.bar);
    Pos p;
    p.num = m.numerator;
    p.den = m.denominator;
    p.slot = static_cast<int>(bp.tickInBar / six);
    p.slots = std::max(1, static_cast<int>(c.timeMap.ticksPerBar(bp.bar) / six));
    return p;
}

}  // namespace

Result<AccentShiftCopy> accentShiftedCopy(const Composition& song, int shiftSixteenths) {
    using R = Result<AccentShiftCopy>;
    bool any = false;
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes)
            if (n.duration > 0) any = true;
    if (!any) return R::fail("audition.empty", "the song has no notes to audition");
    using Key = std::tuple<std::size_t, int, int, int>;  // track, meter numerator, denominator, position
    std::map<Key, std::pair<double, int>> sums;
    for (std::size_t ti = 0; ti < song.tracks.size(); ++ti)
        for (const auto& n : song.tracks[ti].notes) {
            if (n.duration <= 0) continue;
            const Pos p = positionOf(song, n.start);
            auto& e = sums[Key{ti, p.num, p.den, p.slot}];
            e.first += double(n.velocity);
            e.second += 1;
        }
    AccentShiftCopy out;
    out.song = song;
    out.shift = shiftSixteenths;
    for (std::size_t ti = 0; ti < out.song.tracks.size(); ++ti)
        for (auto& n : out.song.tracks[ti].notes) {
            if (n.duration <= 0) continue;
            const Pos p = positionOf(song, n.start);
            const int from = ((p.slot - shiftSixteenths) % p.slots + p.slots) % p.slots;
            const auto src = sums.find(Key{ti, p.num, p.den, from});
            if (src == sums.end()) continue;
            const auto& own = sums.at(Key{ti, p.num, p.den, p.slot});
            const double target = double(n.velocity) + src->second.first / src->second.second - own.first / own.second;
            const int v = static_cast<int>(std::clamp<long>(std::lround(target), 1L, 127L));
            if (v != n.velocity) {
                n.velocity = v;
                ++out.changed;
            }
        }
    return out;
}

Result<AccentAudition> accentShiftAudition(const Composition& song, int shiftSixteenths, const RenderOptions& opt) {
    auto copy = accentShiftedCopy(song, shiftSixteenths);
    if (!copy) return copy.error();
    auto audio = render(copy.value().song, opt);
    if (!audio) return audio.error();
    AccentAudition out;
    out.shift = copy.value().shift;
    out.changed = copy.value().changed;
    out.song = std::move(copy.value().song);
    out.audio = std::move(audio.value());
    return out;
}

}  // namespace mg::audio
