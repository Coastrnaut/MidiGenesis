// MG-3042: see include/midigenesis/analysis/dynamics_report.h.
#include "midigenesis/analysis/dynamics_report.h"

#include <algorithm>
#include <map>
#include <optional>

namespace mg::analysis {

namespace {

// Readings in bar order; a run never moves against its direction (equal steps allowed). A swell needs a run of at
// least kSwellMinReadings readings whose first and last differ by at least kSwellMinChange.
bool hasSwell(const std::vector<std::vector<double>>& series) {
    for (const auto& r : series) {
        for (std::size_t i = 0; i < r.size(); ++i) {
            for (int dir : {1, -1}) {
                std::size_t j = i;
                while (j + 1 < r.size() && dir * (r[j + 1] - r[j]) >= 0) ++j;
                if (j - i + 1 >= static_cast<std::size_t>(kSwellMinReadings) && dir * (r[j] - r[i]) >= kSwellMinChange) return true;
            }
        }
    }
    return false;
}

}  // namespace

DynamicsReport dynamicsReport(const Composition& song) {
    DynamicsReport r;
    std::map<int, std::pair<double, int>> roleSums;  // role -> velocity sum, notes
    std::map<int, std::vector<PartLevel>> roleParts;
    for (const auto& t : song.tracks) {
        const std::string name = t.name.empty() ? roleName(t.role) : t.name;
        if (t.notes.empty()) {
            r.leftOut.push_back(name);
            continue;
        }
        DynamicsPart p;
        p.part = name;
        p.role = roleName(t.role);
        p.notes = static_cast<int>(t.notes.size());
        double sum = 0;
        for (const auto& n : t.notes) sum += n.velocity;
        p.meanVelocity = sum / p.notes;
        // Velocity readings: the mean velocity of the notes starting in each bar; a bar without notes breaks the run.
        std::map<int, std::pair<double, int>> perBar;
        int firstBar = -1, lastBar = -1;
        for (const auto& n : t.notes) {
            const int bar = song.timeMap.tickToBar(n.start).bar;
            perBar[bar].first += n.velocity;
            perBar[bar].second += 1;
            firstBar = firstBar < 0 ? bar : std::min(firstBar, bar);
            lastBar = std::max(lastBar, bar);
        }
        std::vector<std::vector<double>> velocitySeries(1);
        int previous = -2;
        for (const auto& [bar, v] : perBar) {
            if (bar != previous + 1 && !velocitySeries.back().empty()) velocitySeries.emplace_back();
            velocitySeries.back().push_back(v.first / v.second);
            previous = bar;
        }
        p.velocityReadings = static_cast<int>(perBar.size());
        // Controller readings: CC7 and CC11 apart, the value in force at the end of each bar from the first note's bar to
        // the last note's bar; none before the controller's first event.
        std::vector<std::vector<double>> controllerSeries;
        for (int number : {7, 11}) {
            std::vector<double> readings;
            for (int bar = firstBar; bar <= lastBar; ++bar) {
                const Tick end = song.timeMap.barToTick(bar + 1);
                // The latest event by time: a stored song keeps its controls in the order they were written. Of two at one
                // tick the later stored one counts.
                std::optional<int> value;
                Tick at = 0;
                for (const auto& c : t.controls)
                    if (c.type == ControlType::ControlChange && c.a == number && c.tick < end && (!value || c.tick >= at)) {
                        value = c.b;
                        at = c.tick;
                    }
                if (value) readings.push_back(*value);
            }
            p.controllerReadings = std::max(p.controllerReadings, static_cast<int>(readings.size()));
            controllerSeries.push_back(readings);
        }
        const bool byVelocity = hasSwell(velocitySeries), byController = hasSwell(controllerSeries);
        p.swell = byVelocity && byController ? "both" : byVelocity ? "velocity" : byController ? "controller" : "none";
        // Accent steps over this part's onsets only; notes starting together are one onset at the loudest velocity.
        std::map<Tick, int> onsets;
        for (const auto& n : t.notes) onsets[n.start] = std::max(onsets[n.start], n.velocity);
        std::optional<int> before;
        for (const auto& [tick, v] : onsets) {
            if (before && v >= *before + kAccentStep) ++p.accentSteps;
            before = v;
        }
        r.parts.push_back(p);
        roleSums[static_cast<int>(t.role)].first += sum;
        roleSums[static_cast<int>(t.role)].second += p.notes;
        roleParts[static_cast<int>(t.role)].push_back({name, p.meanVelocity});
    }
    for (const auto& [role, parts] : roleParts) {
        const auto& sums = roleSums[role];
        r.crossRole.push_back({roleName(static_cast<TrackRole>(role)), sums.first / sums.second});
        if (parts.size() < 2) continue;
        WithinRoleLevels w;
        w.role = roleName(static_cast<TrackRole>(role));
        w.parts = parts;
        const auto [lo, hi] = std::minmax_element(parts.begin(), parts.end(), [](const PartLevel& a, const PartLevel& b) { return a.meanVelocity < b.meanVelocity; });
        w.spread = hi->meanVelocity - lo->meanVelocity;
        r.withinRole.push_back(w);
    }
    if (!r.crossRole.empty()) {
        const auto [lo, hi] = std::minmax_element(r.crossRole.begin(), r.crossRole.end(), [](const RoleLevel& a, const RoleLevel& b) { return a.meanVelocity < b.meanVelocity; });
        r.crossRoleSpread = hi->meanVelocity - lo->meanVelocity;
    }
    return r;
}

Json dynamicsReportToJson(const DynamicsReport& report) {
    Json j = Json::object();
    j["schema"] = Json("mg.dynamics_report/1");
    j["about"] = Json("swell: what carries a steady rise or fall of at least 16 over 3 or more bars (velocity, controller 7/11, both, none); "
                      "accent_steps: notes at least 12 louder than the previous note of the same part");
    Json parts = Json::array();
    for (const auto& p : report.parts) {
        Json o = Json::object();
        o["part"] = Json(p.part);
        o["role"] = Json(p.role);
        o["notes"] = Json(p.notes);
        o["mean_velocity"] = Json(p.meanVelocity);
        o["swell"] = Json(p.swell);
        o["velocity_readings"] = Json(p.velocityReadings);
        o["controller_readings"] = Json(p.controllerReadings);
        o["accent_steps"] = Json(p.accentSteps);
        parts.push(o);
    }
    j["parts"] = parts;
    Json left = Json::array();
    for (const auto& n : report.leftOut) left.push(Json(n));
    j["left_out"] = left;
    Json within = Json::array();
    for (const auto& w : report.withinRole) {
        Json o = Json::object();
        o["role"] = Json(w.role);
        Json ps = Json::array();
        for (const auto& p : w.parts) {
            Json e = Json::object();
            e["part"] = Json(p.part);
            e["mean_velocity"] = Json(p.meanVelocity);
            ps.push(e);
        }
        o["parts"] = ps;
        o["spread"] = Json(w.spread);
        within.push(o);
    }
    Json cross = Json::array();
    for (const auto& c : report.crossRole) {
        Json o = Json::object();
        o["role"] = Json(c.role);
        o["mean_velocity"] = Json(c.meanVelocity);
        cross.push(o);
    }
    Json levels = Json::object();
    levels["within_role"] = within;
    levels["cross_role"] = cross;
    levels["cross_role_spread"] = Json(report.crossRoleSpread);
    j["levels"] = levels;
    return j;
}

}  // namespace mg::analysis
