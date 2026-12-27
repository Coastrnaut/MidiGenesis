// MG-3023: see include/midigenesis/arrange/energy_preview.h.
#include "midigenesis/arrange/energy_preview.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <numeric>
#include <tuple>

#include "midigenesis/analysis/section_texture.h"
#include "midigenesis/arrange/energy_curve.h"

namespace mg::arrange {

namespace {

// "Name (role)" in the in/out lists, the plain name in motion and program lines (the contract's example); the role
// name for an unnamed part.
std::string partName(const Track& t) { return t.name.empty() ? roleName(t.role) : t.name + " (" + roleName(t.role) + ")"; }
std::string plainName(const Track& t) { return t.name.empty() ? roleName(t.role) : t.name; }

std::string controllerName(int number) {
    switch (number) {
        case 1: return "modulation";
        case 7: return "volume";
        case 10: return "pan";
        case 11: return "expression";
        case 64: return "sustain";
        case 74: return "brightness";
        default: return "cc " + std::to_string(number);
    }
}

std::string two(double x) {
    char text[32];
    std::snprintf(text, sizeof text, "%.2f", x);
    return text;
}

std::string listOf(const std::vector<std::string>& v) {
    if (v.empty()) return "no change";
    std::string out;
    for (const auto& s : v) out += (out.empty() ? "" : ", ") + s;
    return out;
}

}  // namespace

Result<std::vector<SectionPreviewRow>> sectionEnergyPreview(const Composition& song) {
    using R = Result<std::vector<SectionPreviewRow>>;
    if (song.sections.empty()) return R(std::vector<SectionPreviewRow>{});
    auto curve = buildEnergyCurve(song);
    if (!curve) return R(curve.error());
    return R(sectionEnergyPreview(song, curve.value()));
}

std::vector<SectionPreviewRow> sectionEnergyPreview(const Composition& song, const EnergyCurve& curve) {
    std::vector<SectionPreviewRow> rows;
    if (song.sections.empty()) return rows;
    const auto parts = analysis::partTrajectories(song);
    // Song order: a stored song may hold its sections, and its controller events, out of time order.
    std::vector<std::size_t> order(song.sections.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return song.sections[a].startBar < song.sections[b].startBar; });
    std::vector<std::vector<ControlEvent>> controls;
    for (const auto& t : song.tracks) {
        controls.push_back(t.controls);
        std::stable_sort(controls.back().begin(), controls.back().end(), [](const ControlEvent& a, const ControlEvent& b) { return a.tick < b.tick; });
    }
    for (std::size_t k = 0; k < order.size(); ++k) {
        const std::size_t si = order[k];
        const auto& s = song.sections[si];
        SectionPreviewRow row;
        row.index = si;
        row.label = s.label;
        row.startBar = s.startBar;
        row.bars = s.bars;
        row.target = s.energy;
        for (const auto& e : curve.sections)
            if (e.index == si) {
                row.target = e.target;
                row.measured = e.measuredMean;
            }
        for (std::size_t ti = 0; ti < song.tracks.size() && ti < parts.size(); ++ti) {
            const bool now = parts[ti].sounding[si], before = k > 0 && parts[ti].sounding[order[k - 1]];
            if (now && !before) row.entering.push_back(partName(song.tracks[ti]));
            if (!now && before) row.leaving.push_back(partName(song.tracks[ti]));
        }
        // [section start, next section start), the last up to its own end.
        const Tick from = song.timeMap.barToTick(s.startBar);
        const Tick to = k + 1 < order.size() ? song.timeMap.barToTick(song.sections[order[k + 1]].startBar) : song.timeMap.barToTick(s.startBar + s.bars);
        for (std::size_t ti = 0; ti < song.tracks.size(); ++ti) {
            const auto& t = song.tracks[ti];
            std::map<std::tuple<int, int>, std::vector<int>> series;  // (kind, number) -> values in time order
            std::vector<int> programs;
            for (const auto& c : controls[ti]) {
                if (c.tick < from || c.tick >= to) continue;
                if (c.type == ControlType::ControlChange) series[{0, c.a}].push_back(c.b);
                else if (c.type == ControlType::PitchBend) series[{1, 0}].push_back(c.b);
                else if (c.type == ControlType::ProgramChange) programs.push_back(c.a);
            }
            for (const auto& [key, values] : series) {
                const auto [lo, hi] = std::minmax_element(values.begin(), values.end());
                if (*lo == *hi) continue;  // one value held: no motion
                ControllerMotion m;
                m.part = plainName(t);
                m.kind = std::get<0>(key) == 0 ? "cc" : "pitch_bend";
                m.number = std::get<1>(key);
                m.name = m.kind == "cc" ? controllerName(m.number) : "pitch bend";
                m.first = values.front();
                m.last = values.back();
                m.lowest = *lo;
                m.highest = *hi;
                bool rises = true, falls = true;
                for (std::size_t i = 1; i < values.size(); ++i) {
                    rises = rises && values[i] >= values[i - 1];
                    falls = falls && values[i] <= values[i - 1];
                }
                m.direction = rises && m.last > m.first ? "up" : falls && m.last < m.first ? "down" : "both";
                row.motions.push_back(m);
            }
            // Each program change inside the section, from the program in effect before it (the last earlier change,
            // else the track's program).
            int before = t.program;
            for (const auto& c : controls[ti])
                if (c.type == ControlType::ProgramChange && c.tick < from) before = c.a;
            for (int p : programs) {
                if (p != before) row.programChanges.push_back(plainName(t) + " program " + std::to_string(before) + " -> " + std::to_string(p));
                before = p;
            }
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

std::string sectionEnergyPreviewText(const std::vector<SectionPreviewRow>& rows) {
    if (rows.empty()) return "no declared sections\n";
    std::string out;
    for (const auto& r : rows) {
        out += r.label + " (bar " + std::to_string(r.startBar + 1) + ", " + std::to_string(r.bars) + " bars): target " + two(r.target) + ", measured " +
               (r.measured ? two(*r.measured) : std::string("unknown")) + "\n";
        out += "  in: " + listOf(r.entering) + "\n";
        out += "  out: " + listOf(r.leaving) + "\n";
        std::vector<std::string> motions;
        for (const auto& m : r.motions)
            motions.push_back(m.part + " " + m.name + " " + m.direction + " " + std::to_string(m.first) + " -> " + std::to_string(m.last) + " (" +
                              std::to_string(m.lowest) + ".." + std::to_string(m.highest) + ")");
        out += "  motion: " + listOf(motions) + "\n";
        if (!r.programChanges.empty()) out += "  program: " + listOf(r.programChanges) + "\n";
    }
    return out;
}

}  // namespace mg::arrange
