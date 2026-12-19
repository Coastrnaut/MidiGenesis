// MG-1467 section texture trace and part trajectories (see section_texture.h).
#include "midigenesis/analysis/section_texture.h"

#include <algorithm>
#include <set>

namespace mg::analysis {

namespace {

bool soundsIn(const Track& t, Tick a, Tick b) {
    for (const auto& n : t.notes) {
        const Tick end = n.duration > 0 ? n.start + n.duration : n.start + 1;
        if (n.start < b && end > a) return true;
    }
    return false;
}

std::vector<std::vector<bool>> soundingMatrix(const Composition& song) {
    std::vector<std::vector<bool>> m(song.tracks.size(), std::vector<bool>(song.sections.size(), false));
    for (std::size_t si = 0; si < song.sections.size(); ++si) {
        const auto& s = song.sections[si];
        const Tick a = song.timeMap.barToTick(s.startBar), b = song.timeMap.barToTick(s.startBar + s.bars);
        for (std::size_t ti = 0; ti < song.tracks.size(); ++ti) m[ti][si] = soundsIn(song.tracks[ti], a, b);
    }
    return m;
}

std::string roleList(const std::vector<TrackRole>& roles, char sign) {
    if (roles.empty()) return "none";
    std::string out;
    for (std::size_t i = 0; i < roles.size(); ++i) out += (i ? " " : "") + std::string(1, sign) + roleName(roles[i]);
    return out;
}

std::string labelList(const std::vector<std::string>& labels) {
    if (labels.empty()) return "none";
    std::string out;
    for (std::size_t i = 0; i < labels.size(); ++i) out += (i ? ", " : "") + labels[i];
    return out;
}

}  // namespace

std::vector<SectionTexture> sectionTexture(const Composition& song) {
    const auto m = soundingMatrix(song);
    std::vector<SectionTexture> out;
    std::set<TrackRole> prev;
    for (std::size_t si = 0; si < song.sections.size(); ++si) {
        const auto& s = song.sections[si];
        std::set<TrackRole> now;
        for (std::size_t ti = 0; ti < song.tracks.size(); ++ti)
            if (m[ti][si]) now.insert(song.tracks[ti].role);
        SectionTexture row{s.label, s.startBar, s.bars, static_cast<int>(now.size()), {now.begin(), now.end()}, {}, {}};
        for (TrackRole r : now)
            if (!prev.count(r)) row.entered.push_back(r);
        for (TrackRole r : prev)
            if (!now.count(r)) row.exited.push_back(r);
        out.push_back(std::move(row));
        prev = std::move(now);
    }
    return out;
}

std::vector<PartTrajectory> partTrajectories(const Composition& song) {
    const auto m = soundingMatrix(song);
    std::vector<PartTrajectory> out;
    for (std::size_t ti = 0; ti < song.tracks.size(); ++ti) {
        PartTrajectory p{song.tracks[ti].name, song.tracks[ti].role, m[ti], {}, {}};
        bool before = false;
        for (std::size_t si = 0; si < song.sections.size(); ++si) {
            if (m[ti][si] && !before) p.enters.push_back(song.sections[si].label);
            if (!m[ti][si] && before) p.drops.push_back(song.sections[si].label);
            before = m[ti][si];
        }
        out.push_back(std::move(p));
    }
    return out;
}

std::string sectionTextureText(const std::vector<SectionTexture>& rows) {
    std::string out;
    for (const auto& r : rows)
        out += r.label + " (bar " + std::to_string(r.startBar + 1) + ", " + std::to_string(r.bars) + " bars): " + std::to_string(r.count) +
               " roles | in: " + roleList(r.entered, '+') + " | out: " + roleList(r.exited, '-') + "\n";
    return out;
}

std::string partTrajectoryText(const std::vector<PartTrajectory>& rows) {
    std::string out;
    for (const auto& p : rows) {
        std::string marks;
        for (bool b : p.sounding) marks += b ? '#' : '.';
        out += p.part + " (" + roleName(p.role) + "): " + marks + " | enters: " + labelList(p.enters) + " | drops: " + labelList(p.drops) + "\n";
    }
    return out;
}

}  // namespace mg::analysis
