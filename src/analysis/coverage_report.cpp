// MG-3043: see include/midigenesis/analysis/coverage_report.h.
#include "midigenesis/analysis/coverage_report.h"

#include <algorithm>

namespace mg::analysis {

namespace {

int rank(const std::string& state) { return state == "playing" ? 2 : state == "stray" ? 1 : 0; }

}  // namespace

CoverageReport coverageReport(const Composition& song) {
    CoverageReport r;
    r.songBars = song.totalBars();
    for (const auto& t : song.tracks) {
        PartCoverage p;
        p.part = t.name.empty() ? roleName(t.role) : t.name;
        p.role = roleName(t.role);
        p.notes = static_cast<int>(t.notes.size());
        for (int b = 0; b < r.songBars; ++b) {
            const Tick from = song.timeMap.barToTick(b), to = song.timeMap.barToTick(b + 1);
            const bool sounds = std::any_of(t.notes.begin(), t.notes.end(), [&](const Note& n) {
                return n.duration > 0 && n.start < to && n.end() > from;
            });
            if (sounds) ++p.barsSounded;
        }
        if (p.notes == 0) p.state = "silent";
        else if (p.barsSounded >= 2 || (r.songBars == 1 && p.barsSounded == 1)) p.state = "playing";
        else p.state = "stray";
        if (p.state == "playing") ++r.playingParts;
        r.parts.push_back(p);
    }
    r.partCount = static_cast<int>(r.parts.size());
    r.full = r.partCount > 0 && r.playingParts == r.partCount;
    for (int role = 0; role <= static_cast<int>(TrackRole::Other); ++role) {
        RoleCoverage rc;
        rc.role = roleName(static_cast<TrackRole>(role));
        rc.state = "silent";
        for (std::size_t i = 0; i < song.tracks.size(); ++i) {
            if (song.tracks[i].role != static_cast<TrackRole>(role)) continue;
            rc.parts.push_back(r.parts[i].part);
            if (rank(r.parts[i].state) > rank(rc.state)) rc.state = r.parts[i].state;
        }
        if (!rc.parts.empty()) r.roles.push_back(rc);
    }
    return r;
}

Json coverageReportToJson(const CoverageReport& report) {
    Json j = Json::object();
    j["schema"] = Json("mg.coverage_report/1");
    j["about"] = Json("playing: sounds in at least 2 bars (or the only bar); stray: has notes in at most 1 bar of a longer song; "
                      "silent: no notes. This is not the song-wide instrumentation coverage.");
    j["song_bars"] = Json(report.songBars);
    Json parts = Json::array();
    for (const auto& p : report.parts) {
        Json o = Json::object();
        o["part"] = Json(p.part);
        o["role"] = Json(p.role);
        o["notes"] = Json(p.notes);
        o["bars_sounded"] = Json(p.barsSounded);
        o["state"] = Json(p.state);
        parts.push(o);
    }
    j["parts"] = parts;
    j["playing_parts"] = Json(report.playingParts);
    j["parts_total"] = Json(report.partCount);
    j["full"] = Json(report.full);
    Json roles = Json::array();
    for (const auto& rc : report.roles) {
        Json o = Json::object();
        o["role"] = Json(rc.role);
        Json names = Json::array();
        for (const auto& n : rc.parts) names.push(Json(n));
        o["parts"] = names;
        o["state"] = Json(rc.state);
        roles.push(o);
    }
    j["roles"] = roles;
    return j;
}

}  // namespace mg::analysis
