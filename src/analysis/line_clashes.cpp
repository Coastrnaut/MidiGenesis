// MG-1471 located line clash report (see line_clashes.h).
#include "midigenesis/analysis/line_clashes.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <tuple>

#include "midigenesis/generators/listen_context.h"

namespace mg::analysis {

namespace {

bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel; }

Tick endOf(const Note& n) { return std::max(n.start + n.duration, n.start + 1); }

std::string sectionAt(const Composition& song, Tick tick) {
    for (const auto& s : song.sections) {
        const Tick a = song.timeMap.barToTick(s.startBar), b = song.timeMap.barToTick(s.startBar + s.bars);
        if (tick >= a && tick < b) return s.label;
    }
    return "(none)";
}

std::string noteName(int pitch) {
    static constexpr std::array<const char*, 12> kNames = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return std::string(kNames[static_cast<std::size_t>(((pitch % 12) + 12) % 12)]) + std::to_string(pitch / 12 - 1);
}

}  // namespace

std::string lineFindingKindName(LineFindingKind k) {
    switch (k) {
        case LineFindingKind::Clash: return "clash";
        case LineFindingKind::UnisonDoubling: return "unison doubling";
        case LineFindingKind::OctaveDoubling: return "octave doubling";
    }
    return "clash";
}

ClashReport lineClashes(const Composition& song) {
    struct Keyed { LineFinding f; std::size_t ta, tb; };
    std::vector<Keyed> found;
    for (std::size_t ta = 0; ta < song.tracks.size(); ++ta) {
        if (!pitched(song.tracks[ta])) continue;
        for (std::size_t tb = ta + 1; tb < song.tracks.size(); ++tb) {
            if (!pitched(song.tracks[tb])) continue;
            for (const auto& a : song.tracks[ta].notes)
                for (const auto& b : song.tracks[tb].notes) {
                    if (!(a.start < endOf(b) && b.start < endOf(a))) continue;
                    const int d = std::abs(a.pitch - b.pitch);
                    LineFinding f;
                    if (edit::isClash(a.pitch, b.pitch)) {
                        f.kind = LineFindingKind::Clash;
                        f.interval = d % 12 == 1 ? "minor second" : "major seventh";
                    } else if (d == 0) {
                        f.kind = LineFindingKind::UnisonDoubling;
                        f.interval = "unison";
                    } else if (d % 12 == 0) {
                        f.kind = LineFindingKind::OctaveDoubling;
                        f.interval = d == 12 ? "octave" : std::to_string(d / 12) + " octaves";
                    } else {
                        continue;
                    }
                    f.partA = song.tracks[ta].name;
                    f.partB = song.tracks[tb].name;
                    f.pitchA = a.pitch;
                    f.pitchB = b.pitch;
                    f.tick = std::max(a.start, b.start);
                    const BarPosition pos = song.timeMap.tickToBar(f.tick);
                    f.bar = pos.bar + 1;
                    const Tick beatLen = std::max<Tick>(1, song.timeMap.ticksPerBeat(pos.bar));
                    f.beat = static_cast<int>(pos.tickInBar / beatLen) + 1;
                    f.section = sectionAt(song, f.tick);
                    f.sectionA = sectionAt(song, a.start);
                    f.sectionB = sectionAt(song, b.start);
                    f.boundary = f.sectionA != f.sectionB;
                    f.fromSection = a.start <= b.start ? f.sectionA : f.sectionB;
                    f.toSection = a.start <= b.start ? f.sectionB : f.sectionA;
                    found.push_back({std::move(f), ta, tb});
                }
        }
    }
    std::stable_sort(found.begin(), found.end(), [](const Keyed& x, const Keyed& y) {
        return std::tie(x.f.tick, x.ta, x.tb, x.f.pitchA, x.f.pitchB) < std::tie(y.f.tick, y.ta, y.tb, y.f.pitchA, y.f.pitchB);
    });
    ClashReport r;
    for (auto& k : found) {
        if (k.f.kind == LineFindingKind::Clash) ++r.clashes;
        else if (k.f.kind == LineFindingKind::UnisonDoubling) ++r.unisonDoublings;
        else ++r.octaveDoublings;
        r.findings.push_back(std::move(k.f));
    }
    return r;
}

std::string lineClashText(const ClashReport& report) {
    std::string out;
    for (const auto& f : report.findings) {
        const std::string where = f.boundary ? (f.fromSection + " -> " + f.toSection) : f.section;
        out += lineFindingKindName(f.kind) + " bar " + std::to_string(f.bar) + " beat " + std::to_string(f.beat) + " (" + where + "): " +
               f.partA + " " + noteName(f.pitchA) + " against " + f.partB + " " + noteName(f.pitchB) + " (" + f.interval + ")\n";
    }
    out += "clashes: " + std::to_string(report.clashes) + ", unison doublings: " + std::to_string(report.unisonDoublings) +
           ", octave doublings: " + std::to_string(report.octaveDoublings) + "\n";
    return out;
}

}  // namespace mg::analysis
