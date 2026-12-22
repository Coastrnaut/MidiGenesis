// MG-3032 core.album_order_log: the album session's decision log of an MG-768 album run names the run and the album's
// song (track) ids in album order, and its hash chain verifies; planted copies of the log are rejected. Contract:
// specs/3032-mg-3032-cap-arrangement-structure-album-order-log-eng/contracts/album-order-log.md. Offline, memory
// workspace, no file writes, no product change.
#include "mg_test_main.h"

#include <string>
#include <utility>
#include <vector>

#include "album_loop_common.h"

using namespace albumtest;

namespace {

// "" when the records name run `runNo` and the track ids in album order, else the first mismatch.
std::string namingDiff(const std::vector<DecisionRecord>& recs, int runNo, const std::vector<std::string>& ids) {
    if (recs.empty()) return "no records";
    const std::string base = "auto-album/run-" + std::to_string(runNo);
    const int logRun = recs.front().run;
    bool budget = false, stop = false;
    std::size_t track = 0;
    for (const auto& r : recs) {
        if (r.run != logRun) return "record " + std::to_string(r.seq) + " of log run " + std::to_string(r.run);
        const std::string kind = r.step["kind"].asString();
        const Json& ev = r.step["evaluation"];
        if (kind == "album_budget") {
            budget = true;
            const Json& split = ev["split"];
            if (!split.isArray() || split.asArray().size() != ids.size()) return "budget split size";
            for (std::size_t i = 0; i < ids.size(); ++i)
                if (split.asArray()[i]["track"].asString() != ids[i]) return "budget split " + std::to_string(i);
        } else if (kind == "album_track") {
            if (track >= ids.size()) return "more track records than tracks";
            if (ev["track"].asString() != ids[track]) return "track record " + std::to_string(track) + " names " + ev["track"].asString();
            if (ev["branch"].asString() != base + "/" + ids[track]) return "track record branch " + ev["branch"].asString();
            ++track;
        } else if (kind == "album_stop") {
            stop = true;
            if (ev["run"].asInt(-1) != runNo) return "stop names run " + std::to_string(ev["run"].asInt(-1));
            if (ev["branch"].asString() != base) return "stop names branch " + ev["branch"].asString();
            const Json& tb = ev["track_branches"];
            if (!tb.isArray() || tb.asArray().size() != ids.size()) return "stop track_branches size";
            for (std::size_t i = 0; i < ids.size(); ++i)
                if (tb.asArray()[i].asString().rfind(base + "/" + ids[i], 0) != 0) return "stop track branch " + std::to_string(i);
        }
    }
    if (!budget) return "no budget record";
    if (track != ids.size()) return std::to_string(track) + " track records";
    if (!stop) return "no stop record";
    return "";
}

std::vector<std::size_t> trackPositions(const std::vector<DecisionRecord>& recs) {
    std::vector<std::size_t> p;
    for (std::size_t i = 0; i < recs.size(); ++i)
        if (recs[i].step["kind"].asString() == "album_track") p.push_back(i);
    return p;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_order_log_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: album_order_log_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    auto o = loadAlbum(root, "clean-4", false);
    CHECK(o.has_value());
    std::vector<std::string> ids;
    for (const auto& t : o->album.tracks) ids.push_back(t.id);
    CHECK(ids.size() == 4);

    AlbumWorld aw;
    auto run = aw.album->run(*o);
    CHECK(run.ok());
    const AlbumRun& r = run.value();
    CHECK(r.run == 1);
    const auto recs = aw.records(r);
    CHECK(recs.size() >= 6);
    const std::string names = namingDiff(recs, r.run, ids);
    if (!names.empty()) std::fprintf(stderr, "naming: %s\n", names.c_str());
    CHECK(names.empty());
    const ChainCheck cc = verifyDecisionChain(recs);
    CHECK(cc.intact && cc.checked == static_cast<int>(recs.size()));

    // a second run on the same project names only run 2, read from its own session
    auto run2 = aw.album->run(*o);
    CHECK(run2.ok());
    CHECK(run2.value().run == 2);
    const auto recs2 = aw.records(run2.value());
    CHECK(namingDiff(recs2, 2, ids).empty());
    CHECK(!namingDiff(recs2, 1, ids).empty());
    CHECK(verifyDecisionChain(recs2).intact);

    // ---- planted logs ----
    const auto tracks = trackPositions(recs);
    CHECK(tracks.size() == ids.size());
    std::size_t stopAt = recs.size();
    for (std::size_t i = 0; i < recs.size(); ++i)
        if (recs[i].step["kind"].asString() == "album_stop") stopAt = i;
    CHECK(stopAt < recs.size());

    auto otherRun = recs;
    otherRun[stopAt].step["evaluation"]["run"] = Json(r.run + 1);
    const ChainCheck p1 = verifyDecisionChain(otherRun);
    CHECK(!p1.intact && p1.firstBad == static_cast<int>(stopAt));
    CHECK(!namingDiff(otherRun, r.run, ids).empty());

    auto otherSong = recs;
    otherSong[tracks[1]].step["evaluation"]["track"] = Json(ids[2]);
    const ChainCheck p2 = verifyDecisionChain(otherSong);
    CHECK(!p2.intact && p2.firstBad == static_cast<int>(tracks[1]));
    CHECK(!namingDiff(otherSong, r.run, ids).empty());

    auto removed = recs;
    removed.erase(removed.begin() + static_cast<std::ptrdiff_t>(tracks[1]));
    const ChainCheck p3 = verifyDecisionChain(removed);
    CHECK(!p3.intact && p3.firstBad == static_cast<int>(tracks[1]));

    auto swapped = recs;
    std::swap(swapped[tracks[0]], swapped[tracks[1]]);
    const ChainCheck p4 = verifyDecisionChain(swapped);
    CHECK(!p4.intact && p4.firstBad == static_cast<int>(tracks[0]));
    CHECK(!namingDiff(swapped, r.run, ids).empty());

    std::printf("run %d: %zu records, chain intact; run 2 named apart; planted breaks at %d, %d, %d, %d (%s; %s; %s; %s)\n", r.run,
                recs.size(), p1.firstBad, p2.firstBad, p3.firstBad, p4.firstBad, p1.reason.c_str(), p2.reason.c_str(),
                p3.reason.c_str(), p4.reason.c_str());
    std::printf("album_order_log_check: OK\n");
    return 0;
}
