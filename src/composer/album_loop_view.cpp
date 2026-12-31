// MG-1596: the shared album loop view and the album runner on one store connection. See album_loop_view.h.
#include "midigenesis/composer/album_loop_view.h"

#include <map>
#include <string>

#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/autonomy_loop.h"
#include "midigenesis/workspace/request_journal.h"

namespace mg::composer {

Result<std::vector<orch::DecisionRecord>> albumRunRecords(ws::WorkspaceService& song, orch::SessionService& sessions,
                                                          orch::DecisionLog& log, int albumRun) {
    using R = Result<std::vector<orch::DecisionRecord>>;
    const std::string branch = std::string(kAlbumBranchPrefix) + std::to_string(albumRun);
    auto snap = song.snapshot(branch);
    if (!snap.ok()) return R::fail("orch.auto.run_unknown", "no autonomous album run " + std::to_string(albumRun) + " (" + branch + ") in this workspace");
    auto list = sessions.list();
    if (!list.ok()) return R(list.error());
    for (const auto& r : list.value())
        if (r.mode == ws::SessionMode::Autonomous && r.branch.str() == snap.value().branch.id.str()) return log.read(r.id);
    return R::fail("orch.auto.run_unknown", "album run " + std::to_string(albumRun) + " (" + branch + ") has no autonomous session");
}

Json albumLoopView(const std::vector<orch::DecisionRecord>& records) {
    Json curve = Json::array(), decisions = Json::array();
    std::map<std::string, std::int64_t> counts;
    std::int64_t total = 0;
    std::string outcome;
    Json missing, warnings;  // MG-4262: null when the run has nothing to say
    for (const auto& r : records) {
        const Json& s = r.step;
        const std::string kind = s["kind"].asString();
        Json d = Json::object();
        d["seq"] = r.seq;
        d["kind"] = kind;
        d["pass"] = s["iteration"].asInt(0);
        d["reason"] = s["reason"].isString() ? s["reason"].asString() : std::string();
        d["code"] = s["code"].isString() ? s["code"].asString() : std::string();
        decisions.push(d);
        if (kind == "album_check") {
            const Json& ev = s["evaluation"];
            std::int64_t met = 0, all = 0;
            if (ev["items"].isObject())
                for (const auto& [id, v] : ev["items"].asObject()) {
                    (void)id;
                    ++all;
                    met += v.asBool(false) ? 1 : 0;
                }
            Json p = Json::object();
            p["round"] = s["iteration"].asInt(0);
            p["met"] = met;
            p["total"] = all;
            p["satisfied"] = ev["satisfied"].asBool(false);
            curve.push(p);
        } else if (kind == "album_locate" && s["code"].isString()) {
            ++counts[s["code"].asString()];
            ++total;
        } else if (kind == "album_stop") {
            outcome = s["reason"].isString() ? s["reason"].asString() : std::string();
            missing = s["evaluation"]["missing_tracks"];
            warnings = s["evaluation"]["track_warnings"];
        }
    }
    Json c = Json::object();
    for (const auto& [code, n] : counts) c[code] = n;
    Json faults = Json::object();
    faults["counts"] = c;
    faults["total"] = total;
    Json v = Json::object();
    v["curve"] = curve;
    v["decisions"] = decisions;
    v["faults"] = faults;
    v["outcome"] = outcome;
    if (missing.isArray()) v["missing_tracks"] = missing;
    if (warnings.isArray()) v["track_warnings"] = warnings;
    return v;
}

Result<AlbumRun> runAlbumOnStore(ws::WorkspaceStore& store, const AlbumRunOptions& options,
                                 std::shared_ptr<ws::WorkspaceService::StoredHereNotes> notes) {
    if (auto v = validateAlbumRunOptions(options); !v.ok()) return v.error();
    if (auto v = checkTrackPlans(options); !v.ok()) return v.error();  // MG-4262
    auto song = ws::WorkspaceService::open(store);
    if (!song.ok()) return song.error();
    ws::WorkspaceService& s = song.value();
    s.noteStoredIn(std::move(notes));
    orch::SessionService sessions(store);
    ws::RequestJournal journal(store);
    orch::AutonomousMode autonomy(s, sessions, journal, ws::processIdGenerator());
    // The decision log stamps every record with this clock (an empty clock would throw on the first record).
    const orch::DecisionLog::Clock now = [] { return ws::utcNow(); };
    orch::DecisionLog log(store, ws::processIdGenerator(), now);
    orch::DecisionLog trackLog(store, ws::processIdGenerator(), now);
    orch::AutonomyLoop loop(s, sessions, autonomy);
    AutonomousAlbum album(s, sessions, autonomy, loop, &log, &trackLog);
    return album.run(options);
}

}  // namespace mg::composer
