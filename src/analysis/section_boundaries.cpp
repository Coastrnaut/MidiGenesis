#include "midigenesis/analysis/section_boundaries.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <tuple>

#include "midigenesis/analysis/structure_adherence.h"

namespace mg::analysis {

namespace {

constexpr int kSideBars = 4;  // bars compared before and after a place
using Rows = std::vector<std::vector<double>>;

// One row per bar: how many notes each part that is not muted begins there (log, length 1; a silent bar stays zero).
Rows noteRows(const Composition& song) {
    Rows rows;
    std::size_t parts = 0;
    for (const Track& t : song.tracks) parts += !t.muted;
    std::size_t column = 0;
    for (const Track& t : song.tracks) {
        if (t.muted) continue;
        for (const Note& n : t.notes) {
            if (n.velocity <= 0 || n.start < 0) continue;
            const auto bar = static_cast<std::size_t>(song.timeMap.tickToBar(n.start).bar);
            if (rows.size() <= bar) rows.resize(bar + 1, std::vector<double>(parts));
            rows[bar][column] += 1.0;
        }
        ++column;
    }
    for (auto& row : rows) {
        double length = 0.0;
        for (double& x : row) {
            x = std::log1p(x);
            length += x * x;
        }
        if (length > 0.0)
            for (double& x : row) x /= std::sqrt(length);
    }
    return rows;
}

// How alike the bars [a, b) and [b, c) are: 1 = the same parts play equally much, 0 = nothing in common.
double alike(const Rows& rows, int a, int b, int c) {
    double ab = 0.0, aa = 0.0, bb = 0.0;
    for (std::size_t i = 0; i < rows[0].size(); ++i) {
        double before = 0.0, after = 0.0;
        for (int r = a; r < b; ++r) before += rows[static_cast<std::size_t>(r)][i] / (b - a);
        for (int r = b; r < c; ++r) after += rows[static_cast<std::size_t>(r)][i] / (c - b);
        ab += before * after;
        aa += before * before;
        bb += after * after;
    }
    if (aa <= 0.0 && bb <= 0.0) return 1.0;
    return aa > 0.0 && bb > 0.0 ? ab / std::sqrt(aa * bb) : 0.0;
}

bool has(const std::vector<int>& bars, int bar) { return std::find(bars.begin(), bars.end(), bar) != bars.end(); }

}  // namespace

std::vector<int> noteChanges(const Composition& song) {
    const Rows rows = noteRows(song);
    std::vector<int> out;
    if (rows.empty()) return out;
    const int bars = static_cast<int>(rows.size());
    int first = 0;  // the first bar in which a note begins
    while (std::all_of(rows[static_cast<std::size_t>(first)].begin(), rows[static_cast<std::size_t>(first)].end(), [](double x) { return x == 0.0; })) ++first;
    out.push_back(first + 1);
    for (int start : formSegment(rows).starts) {
        if (start <= first || start < kFormMinBars || bars - start < kFormMinBars) continue;
        if (alike(rows, std::max(0, start - kSideBars), start, std::min(bars, start + kSideBars)) < kFormSameLabel) out.push_back(start + 1);
    }
    return out;
}

SectionBoundaryReport sectionBoundaries(const Composition& song) {
    SectionBoundaryReport out;
    out.changes = noteChanges(song);
    // The nearest pairs of section and change first; the earlier section on a tie. Each change serves one section.
    struct Pair {
        int distance;
        std::size_t section;
        int bar;
    };
    std::vector<Pair> pairs;
    for (std::size_t i = 0; i < song.sections.size(); ++i) {
        const Section& s = song.sections[i];
        out.sections.push_back({s.label, s.startBar + 1, s.bars, 0, false, out.changes.empty() ? "no_notes" : "no_change_near"});
        for (int bar : out.changes)
            if (const int distance = std::abs(bar - (s.startBar + 1)); distance <= kBoundaryReachBars) pairs.push_back({distance, i, bar});
    }
    std::sort(pairs.begin(), pairs.end(), [](const Pair& a, const Pair& b) { return std::tie(a.distance, a.section, a.bar) < std::tie(b.distance, b.section, b.bar); });
    std::vector<int> used;
    for (const Pair& p : pairs) {
        SectionBoundary& s = out.sections[p.section];
        if (s.known || has(used, p.bar)) continue;
        s.boundaryBar = p.bar;
        s.known = true;
        s.reason.clear();
        used.push_back(p.bar);
    }
    for (int bar : out.changes)
        if (!has(used, bar)) out.unnamedChanges.push_back(bar);
    const bool all = std::all_of(out.sections.begin(), out.sections.end(), [](const SectionBoundary& s) { return s.known; });
    out.outcome = out.sections.empty() ? "no_sections" : all ? "all_found" : "some_unknown";
    return out;
}

Status verifySectionBoundaries(const SectionBoundaryReport& report, const Composition& song) {
    const std::vector<int> changes = noteChanges(song);
    if (report.changes != changes) return Status::fail("sections.changes", "the list of changes is not the one the notes show");
    std::map<int, std::string> taken;  // change bar -> section that took it
    for (std::size_t i = 0; i < song.sections.size(); ++i) {
        const Section& want = song.sections[i];
        const std::string name = "section " + std::to_string(i + 1) + " '" + want.label + "'";
        if (i >= report.sections.size()) return Status::fail("sections.missing", name + " is missing from the report");
        const SectionBoundary& got = report.sections[i];
        if (got.plannedBar != want.startBar + 1 || got.bars != want.bars) return Status::fail("sections.missing", name + " is missing or has another place in the report");
        if (got.label != want.label) return Status::fail("sections.label", name + " is labelled '" + got.label + "'");
        if (!got.known) {
            if (got.reason != (changes.empty() ? "no_notes" : "no_change_near") || got.boundaryBar != 0)
                return Status::fail("sections.unknown", name + " has no boundary and does not say correctly why");
            continue;
        }
        if (!has(changes, got.boundaryBar)) return Status::fail("sections.boundary", name + ": the notes do not change at bar " + std::to_string(got.boundaryBar));
        if (std::abs(got.boundaryBar - got.plannedBar) > kBoundaryReachBars)
            return Status::fail("sections.boundary", name + ": bar " + std::to_string(got.boundaryBar) + " is too far from its start");
        if (const auto [it, added] = taken.emplace(got.boundaryBar, name); !added)
            return Status::fail("sections.boundary", name + " and " + it->second + " both use the change at bar " + std::to_string(got.boundaryBar));
        if (!got.reason.empty()) return Status::fail("sections.unknown", name + " has a boundary and a reason for having none");
    }
    if (report.sections.size() > song.sections.size()) return Status::fail("sections.missing", "the report has a section '" + report.sections.back().label + "' that the song does not have");
    std::vector<int> unnamed;
    for (int bar : changes)
        if (!taken.count(bar)) unnamed.push_back(bar);
    // A free change beside an unknown section would have to be its boundary.
    for (const SectionBoundary& s : report.sections)
        for (int bar : unnamed)
            if (!s.known && std::abs(bar - s.plannedBar) <= kBoundaryReachBars)
                return Status::fail("sections.unknown", "section '" + s.label + "' is called unknown, but the notes change at bar " + std::to_string(bar));
    if (report.unnamedChanges != unnamed) return Status::fail("sections.changes", "the list of changes without a section is wrong");
    const std::string outcome = song.sections.empty() ? "no_sections" : taken.size() == song.sections.size() ? "all_found" : "some_unknown";
    return report.outcome == outcome ? okStatus() : Status::fail("sections.outcome", "the outcome is '" + outcome + "', not '" + report.outcome + "'");
}

Json sectionBoundariesJson(const SectionBoundaryReport& report) {
    const auto list = [](const std::vector<int>& bars) {
        Json j = Json::array();
        for (int bar : bars) j.push(Json(bar));
        return j;
    };
    Json sections = Json::array();
    for (const SectionBoundary& s : report.sections) {
        Json j = Json::object();
        j["label"] = Json(s.label);
        j["planned_bar"] = Json(s.plannedBar);
        j["bars"] = Json(s.bars);
        j["boundary"] = s.known ? Json(s.boundaryBar) : Json("unknown");
        j["offset_bars"] = s.known ? Json(s.boundaryBar - s.plannedBar) : Json();
        j["reason"] = Json(s.reason);
        sections.push(j);
    }
    Json out = Json::object();
    out["schema"] = Json("mg.studio.song_sections/1");
    out["outcome"] = Json(report.outcome);
    out["sections"] = sections;
    out["changes"] = list(report.changes);
    out["unnamed_changes"] = list(report.unnamedChanges);
    out["note"] = Json("The boundaries are bars where the notes change: which parts play, and how much. They do not judge the form, and a new melody over the same band is not noticed.");
    return out;
}

}  // namespace mg::analysis
