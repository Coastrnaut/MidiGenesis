// MG-768 (R6-103) core.r6_auto_album_locality: each album repair touches only the located track, and a repair that
// breaks a held check is reverted (offline and mock only, 0 USD).
//  - duplicate-2-3 (t3 copies t2): the located fault names t3 (the later track); only t3 gets a new branch; every other
//    track's head hash is unchanged.
//  - seam-1-2 with scripts: the tempo relation of t1/t2 fails; the repair of t2 (scripted to the album tempo) clears it
//    and is accepted; t1, t3, t4 unchanged.
//  - held-break with scripts: the scripted t2 repair duplicates t1, breaking the held duplicate check: held_broken,
//    t2 keeps its previous branch, every held check still holds.
//  - locks: t2 locked moves the seam repair to t1; t1 and t2 locked records `lock` and repairs nothing.
#include "mg_test_main.h"

#include "album_loop_common.h"

using namespace albumtest;

namespace {

struct Heads {
    std::vector<std::string> branches, hashes;
};

[[maybe_unused]] Heads headsOf(AlbumWorld& aw, const AlbumRun& r) {
    Heads h;
    h.branches = r.trackBranches;
    for (const auto& b : r.trackBranches) h.hashes.push_back(aw.hashOf(b));
    return h;
}

// The pass-0 branch of track i of run r (auto-album/run-N/<id>).
std::string pass0Branch(const AlbumRun& r, const std::string& id) { return r.branch + "/" + id; }

// Exactly the tracks in `changed` are on a repair branch; the rest keep their pass-0 branch.
bool onlyChanged(const AlbumRun& r, const std::vector<std::string>& ids, const std::set<std::string>& changed) {
    for (std::size_t i = 0; i < ids.size(); ++i) {
        const bool moved = r.trackBranches[i] != pass0Branch(r, ids[i]);
        if (moved != (changed.count(ids[i]) > 0)) {
            std::fprintf(stderr, "track %s branch %s\n", ids[i].c_str(), r.trackBranches[i].c_str());
            return false;
        }
    }
    return true;
}

std::vector<std::string> idsOf(const AlbumRunOptions& o) {
    std::vector<std::string> ids;
    for (const auto& t : o.album.tracks) ids.push_back(t.id);
    return ids;
}

void dumpRepairs(const char* name, const AlbumRun& r) {
    std::printf("%s: %s, passes %d, repairs:", name, r.outcome.c_str(), r.passes);
    for (const auto& x : r.repairs) std::printf(" [%d %s %s %s]", x.pass, x.track.c_str(), x.code.c_str(), x.reason.c_str());
    std::printf("\n");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_album_locality_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_album_locality_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];

    // ---- duplicate-2-3 ----
    {
        auto o = loadAlbum(root, "duplicate-2-3", false);
        CHECK(o.has_value());
        AlbumWorld aw;
        auto run = aw.album->run(*o);
        CHECK(run.ok());
        const AlbumRun& r = run.value();
        dumpRepairs("duplicate-2-3", r);
        CHECK(!r.repairs.empty());
        CHECK(r.repairs.front().track == "t3");
        CHECK(r.repairs.front().code == "auto.album.duplicate");
        std::set<std::string> touched;
        for (const auto& x : r.repairs) touched.insert(x.track);
        CHECK(touched == std::set<std::string>{"t3"});
        const auto ids = idsOf(*o);
        std::set<std::string> moved;
        for (const auto& x : r.repairs)
            if (x.accepted) moved.insert(x.track);
        CHECK(onlyChanged(r, ids, moved));
        // pass-0 heads of the untouched tracks are what they were
        for (std::size_t i = 0; i < ids.size(); ++i)
            if (ids[i] != "t3") CHECK(aw.hashOf(r.trackBranches[i]) == aw.hashOf(pass0Branch(r, ids[i])));
        CHECK(heldStillHolds(r));
    }

    // ---- chore C57: duplicate-2-3 with the guard off (E32 part 2) and on ----
    {
        auto o = loadAlbum(root, "duplicate-2-3", false);
        CHECK(o.has_value());
        o->duplicateGuard = false;
        AlbumWorld aw;
        auto run = aw.album->run(*o);
        CHECK(run.ok());
        const AlbumRun& r = run.value();
        dumpRepairs("duplicate-2-3 guard off", r);
        for (const auto& x : r.repairs) CHECK(x.code != "auto.album.duplicate");
        for (const auto& c : r.checks.asArray())
            for (const auto& [k, v] : c["items"].asObject()) CHECK(k.rfind("duplicate:", 0) != 0);
        CHECK(r.toJson()["guard"].asString() == "off");
        bool recorded = false;
        for (const auto& x : aw.records(r))
            if (x.step["kind"].asString() == "album_budget") recorded = x.step["evaluation"]["guard"].asString() == "off";
        CHECK(recorded);
        auto on = loadAlbum(root, "duplicate-2-3", false);
        on->duplicateGuard = true;
        AlbumWorld aw2;
        auto run2 = aw2.album->run(*on);
        CHECK(run2.ok() && !run2.value().repairs.empty() && run2.value().repairs.front().code == "auto.album.duplicate");
        CHECK(run2.value().toJson()["guard"].asString() == "on");
        CHECK(!loadAlbum(root, "duplicate-2-3", false)->duplicateGuard.has_value());
    }

    // ---- seam-1-2 with scripts: accepted repair of the later track ----
    {
        auto o = loadAlbum(root, "seam-1-2", true);
        CHECK(o.has_value());
        AlbumWorld aw;
        auto run = aw.album->run(*o);
        CHECK(run.ok());
        const AlbumRun& r = run.value();
        dumpRepairs("seam-1-2 scripted", r);
        CHECK(!r.repairs.empty());
        CHECK(r.repairs.front().track == "t2" && r.repairs.front().code == "auto.album.relation");
        CHECK(r.repairs.front().accepted && r.repairs.front().reason == "accepted");
        CHECK(r.outcome == "satisfied");
        CHECK(onlyChanged(r, idsOf(*o), {"t2"}));
        CHECK(heldStillHolds(r));
        const auto recs = aw.records(r);
        bool locate = false, repair = false;
        for (const auto& x : recs) {
            if (x.step["kind"].asString() == "album_locate") locate = true;
            if (x.step["kind"].asString() == "album_repair") repair = true;
        }
        CHECK(locate && repair);
        CHECK(verifyDecisionChain(recs).intact);
    }

    // ---- held-break: the repair that breaks a held check is reverted ----
    {
        auto o = loadAlbum(root, "held-break", true);
        CHECK(o.has_value());
        AlbumWorld aw;
        auto run = aw.album->run(*o);
        CHECK(run.ok());
        const AlbumRun& r = run.value();
        dumpRepairs("held-break", r);
        CHECK(!r.repairs.empty());
        CHECK(r.repairs.front().track == "t2" && !r.repairs.front().accepted && r.repairs.front().reason == "held_broken");
        CHECK(onlyChanged(r, idsOf(*o), {}));
        CHECK(heldStillHolds(r));
    }

    // ---- locks ----
    {
        auto o = loadAlbum(root, "seam-1-2", false);
        CHECK(o.has_value());
        o->lockedTracks = {"t2"};
        AlbumWorld aw;
        auto run = aw.album->run(*o);
        CHECK(run.ok());
        dumpRepairs("seam-1-2 t2 locked", run.value());
        CHECK(!run.value().repairs.empty() && run.value().repairs.front().track == "t1");
        for (const auto& x : run.value().repairs) CHECK(x.track != "t2");
    }
    {
        auto o = loadAlbum(root, "seam-1-2", false);
        CHECK(o.has_value());
        o->lockedTracks = {"t1", "t2"};
        AlbumWorld aw;
        auto run = aw.album->run(*o);
        CHECK(run.ok());
        dumpRepairs("seam-1-2 t1+t2 locked", run.value());
        CHECK(!run.value().repairs.empty());
        CHECK(run.value().repairs.front().reason == "lock" && run.value().repairs.front().branch.empty());
        CHECK(onlyChanged(run.value(), idsOf(*o), {}));
    }
    std::printf("r6_auto_album_locality: OK\n");
    return 0;
}
