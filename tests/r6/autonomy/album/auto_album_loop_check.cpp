// MG-768 (R6-103) core.r6_auto_album_loop: the album loop's flow, stop rules and determinism on the mock-scripted
// albums of tests/r6/autonomy/album/albums (offline and mock only, 0 USD).
//  - clean-4: satisfied after pass 0; budget split first (equal shares, remainder to the last); one track record per
//    track in plan order; every album check recorded (6 duplicate pairs; free relations measured, no item); main unchanged; one intact decision chain; rerun on a fresh
//    workspace gives byte-identical result JSON and record steps. MG-1111: the run stores its album as revision 1 (the
//    brief's album, each track naming the branch id of its track branch), the result and the stop record carry
//    album {revision, number}; the record count is unchanged.
//  - empty: no_tracks with only the budget and stop records; a 1-track album has no pair checks (duplicates,
//    relations, seams not applicable). MG-1111: no_tracks stores no album and has no album member.
//  - seam-1-2 offline (the repair cannot fix the tempo): album patience 1 ends `patience` after one pass; patience 4
//    with 3 passes ends `max_album_passes`; held-break with a 1-request budget ends `budget_requests`; a budget of one
//    second per track ends `budget_seconds` (album session clock).
//  - MG-3062, good plan: the clean-4 songs with one more part that plays the planned motif, and a palette with every
//    program they use: 11 of 11 items true, satisfied, the same items and order percentile on a rerun. Bad plan: the
//    clean-4 songs with a palette program and a motif that none of them has: exactly those 5 items false, not
//    satisfied, never held. The recorded order percentile equals the album order's one, computed again from the songs.
#include "mg_test_main.h"

#include <algorithm>
#include <map>
#include <set>

#include "album_loop_common.h"

using namespace albumtest;

namespace {

std::string stepsDump(const std::vector<DecisionRecord>& recs) {
    std::string s;
    for (const auto& r : recs) s += r.step.dump() + "\n";
    return s;
}

// ---- MG-3062: palette, motif and order ----
bool pitchedPart(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

// The programs of the pitched parts of the plans, compiled here; empty when a plan does not compile.
std::set<int> programsOf(const std::vector<std::string>& plans) {
    std::set<int> out;
    for (const auto& text : plans) {
        auto parsed = mgl::parseText(text);
        if (!parsed.ok()) return {};
        auto song = mgl::compile(*parsed.document, mgl::CompileOptions{});
        if (!song.ok()) return {};
        for (const auto& t : song.composition->tracks)
            if (pitchedPart(t)) out.insert(t.program);
    }
    return out;
}

// True when consecutive notes of one pitched part move by exactly these steps (semitones).
bool playsSteps(const Composition& song, const std::vector<int>& steps) {
    for (const auto& t : song.tracks) {
        if (!pitchedPart(t)) continue;
        std::vector<Note> notes = t.notes;
        std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
        for (std::size_t from = 0; from + steps.size() < notes.size(); ++from) {
            std::size_t k = 0;
            while (k < steps.size() && notes[from + k + 1].pitch - notes[from + k].pitch == steps[k]) ++k;
            if (k == steps.size()) return true;
        }
    }
    return false;
}

// The check items of a four-song album with a palette and one motif: six pairs (true), then the planned outcome.
std::map<std::string, bool> expectedItems(bool planKept) {
    std::map<std::string, bool> out;
    for (const char* pair : {"t1:t2", "t1:t3", "t1:t4", "t2:t3", "t2:t4", "t3:t4"}) out[std::string("duplicate:") + pair] = true;
    for (const char* track : {"t1", "t2", "t3", "t4"}) out[std::string("palette:") + track] = planKept;
    out["motif:CALL"] = planKept;
    return out;
}

std::map<std::string, bool> itemsOf(const Json& items) {
    std::map<std::string, bool> out;
    if (items.isObject())
        for (const auto& [id, held] : items.asObject()) out[id] = held.asBool(false);
    return out;
}

// The songs a run ended with, in album order; empty when a branch cannot be read.
std::vector<Composition> finalSongs(AlbumWorld& world, const AlbumRun& run) {
    std::vector<Composition> out;
    for (const auto& branch : run.trackBranches) {
        auto snap = world.w.song->snapshot(branch);
        if (!snap.ok()) return {};
        out.push_back(snap.value().envelope.score);
    }
    return out;
}

// The first album_check record of a run.
std::optional<Json> firstCheck(const std::vector<DecisionRecord>& recs) {
    for (const auto& r : recs)
        if (r.step["kind"].asString() == "album_check") return r.step["evaluation"];
    return std::nullopt;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_album_loop_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_album_loop_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];

    // ---- clean-4 ----
    std::string firstJson, firstSteps;
    for (int rep = 0; rep < 2; ++rep) {
        auto o = loadAlbum(root, "clean-4", false);
        CHECK(o.has_value());
        o->budget.evaluations = 66;  // 16, 16, 16, 18
        AlbumWorld aw;
        CHECK(aw.w.ok);
        const std::string main0 = aw.w.mainToken();
        auto run = aw.album->run(*o);
        if (!run.ok()) std::fprintf(stderr, "clean-4: %s %s\n", run.error().code.c_str(), run.error().message.c_str());
        CHECK(run.ok());
        const AlbumRun& r = run.value();
        if (r.outcome != "satisfied") std::fprintf(stderr, "clean-4 checks: %s\n", r.checks.dump().c_str());
        CHECK(r.outcome == "satisfied");
        CHECK(r.passes == 0 && r.repairs.empty());
        CHECK(r.trackRuns.size() == 4);
        for (int tr : r.trackRuns) CHECK(tr >= 1);
        CHECK(r.budgetSplit.asArray().size() == 4);
        CHECK(r.budgetSplit.asArray()[0]["evaluations"].asInt() == 16 && r.budgetSplit.asArray()[3]["evaluations"].asInt() == 18);
        CHECK(!r.held.empty());
        CHECK(aw.w.mainToken() == main0);
        const auto recs = aw.records(r);
        CHECK(recs.size() == 7);  // budget, 4 tracks, check, stop
        CHECK(recs.front().step["kind"].asString() == "album_budget");
        for (int i = 0; i < 4; ++i) {
            CHECK(recs[static_cast<std::size_t>(i + 1)].step["kind"].asString() == "album_track");
            CHECK(recs[static_cast<std::size_t>(i + 1)].step["evaluation"]["track"].asString() == "t" + std::to_string(i + 1));
        }
        CHECK(recs[5].step["kind"].asString() == "album_check");
        const Json& items = recs[5].step["evaluation"]["items"];
        // every duplicate pair is an item; the default relation plan declares free key/tempo relations, which are
        // measured only (no item), so any relation item present must hold
        bool dup = false, relOk = true;
        for (const auto& [k, v] : items.asObject()) {
            if (k.rfind("duplicate:", 0) == 0) dup = true;
            if (k.rfind("relation.", 0) == 0 && !v.asBool(false)) relOk = false;
        }
        if (!dup) std::fprintf(stderr, "album_check items: %s\n", items.dump().c_str());
        CHECK(dup && relOk && items.asObject().size() == 6);
        CHECK(recs.back().step["kind"].asString() == "album_stop" && recs.back().step["reason"].asString() == "satisfied");
        CHECK(verifyDecisionChain(recs).intact);
        CHECK(heldStillHolds(r));
        // MG-1111: the stored album
        CHECK(r.album.has_value() && r.album->number == 1);
        CHECK(r.run == 1 && r.toJson()["run"].asInt() == 1);  // MG-1137: the N of auto-album/run-N
        CHECK(recs.back().step["evaluation"]["album"]["number"].asInt() == 1);
        {
            ws::AlbumService albums(*aw.w.song);
            auto head = albums.head();
            CHECK(head.ok() && head.value().has_value());
            auto branches = aw.w.song->branches();
            CHECK(branches.ok());
            if (head.ok() && head.value() && branches.ok() && r.album) {
                const auto& stored = *head.value();
                CHECK(stored.token() == r.album->token && stored.number == 1);
                CHECK(stored.album.tracks.size() == r.trackBranches.size());
                for (std::size_t i = 0; i < stored.album.tracks.size() && i < r.trackBranches.size(); ++i) {
                    std::string id;
                    for (const auto& b : branches.value())
                        if (b.name == r.trackBranches[i]) id = b.id.str();
                    CHECK(!id.empty() && stored.album.tracks[i].branch && *stored.album.tracks[i].branch == id);
                    CHECK(stored.album.tracks[i].id == o->album.tracks[i].id);
                }
            }
        }
        // the stored album's revision token hashes this workspace's branch ids (different per workspace): compared
        // above against the stored head, left out of the rerun comparison
        Json rj = r.toJson();
        if (rj.contains("album")) rj["album"].mutObject().erase("revision");
        CHECK(!recs.back().step["evaluation"]["album"].contains("revision"));
        if (rep == 0) {
            firstJson = rj.dump();
            firstSteps = stepsDump(recs);
        } else {
            if (rj.dump() != firstJson) std::fprintf(stderr, "rerun result differs:\n%s\n%s\n", firstJson.c_str(), rj.dump().c_str());
            CHECK(rj.dump() == firstJson);
            CHECK(stepsDump(recs) == firstSteps);
        }
    }

    // ---- MG-3062: the songs keep the palette and the motif ----
    Json firstItems, firstPercentile;
    for (int rep = 0; rep < 2; ++rep) {
        auto o = loadAlbum(root, "clean-4", false);
        CHECK(o.has_value());
        o->budget.evaluations = 66;
        const std::string motif = "MOTIF B4 G4 D5 A4 E5 G4; RHYTHM 1/4 1/8 1/8 1/4 1/8 1/8";
        const std::vector<int> steps = {-4, 7, -5, 7, -9};
        for (auto& plan : o->trackPlans)
            plan += "THEME CALL { " + motif + " }\nTRACK CALLER { ROLE LEAD; PROGRAM 73; REGISTER C4..C6; THEME CALL; SECTIONS VERSE_1 }\n";
        const std::set<int> programs = programsOf(o->trackPlans);
        CHECK(programs.count(73) == 1 && programs.size() <= 16);
        for (int p : programs) o->album.bible.palette.push_back({"p" + std::to_string(p), p});
        o->album.bible.motifs.push_back({"CALL", motif});

        AlbumWorld aw;
        auto run = aw.album->run(*o);
        if (!run.ok()) std::fprintf(stderr, "good plan: %s %s\n", run.error().code.c_str(), run.error().message.c_str());
        CHECK(run.ok());
        const AlbumRun& r = run.value();
        const auto songs = finalSongs(aw, r);
        CHECK(songs.size() == 4);
        for (const auto& s : songs) CHECK(playsSteps(s, steps));
        const auto check = firstCheck(aw.records(r));
        CHECK(check.has_value());
        const Json& items = (*check)["items"];
        if (itemsOf(items) != expectedItems(true)) std::fprintf(stderr, "good plan items: %s\n", items.dump().c_str());
        CHECK(itemsOf(items) == expectedItems(true));
        CHECK(r.outcome == "satisfied" && r.passes == 0 && r.repairs.empty());
        CHECK(r.held.size() == 11);

        // the order percentile: a number on the report's scale, the same when computed again
        const Json& percentile = (*check)["sequence_percentile"];
        CHECK(percentile.isNumber() && percentile.asDouble() >= 0.0 && percentile.asDouble() <= 100.0);
        std::vector<const Composition*> scores;
        for (const auto& s : songs) scores.push_back(&s);
        auto again = albumCheckReport(o->album, scores, o->seed);
        CHECK(again.ok());
        CHECK(again.value()["sequence"]["current"]["percentile"].dump() == percentile.dump());
        if (rep == 0) {
            firstItems = items;
            firstPercentile = percentile;
        } else {
            CHECK(items.dump() == firstItems.dump() && percentile.dump() == firstPercentile.dump());
        }
    }

    // ---- MG-3062: the songs miss the palette and the motif ----
    {
        auto o = loadAlbum(root, "clean-4", false);
        CHECK(o.has_value());
        o->budget.evaluations = 66;
        const std::set<int> programs = programsOf(o->trackPlans);
        CHECK(!programs.empty());
        int unused = 0;
        while (programs.count(unused)) ++unused;
        CHECK(unused <= 127);
        o->album.bible.palette.push_back({"unused", unused});
        o->album.bible.motifs.push_back({"CALL", "MOTIF C3 F#4 D3 F#4 A2 C#4; RHYTHM 1/4. 1/8 1/4. 1/8 1/4 1/4"});
        const std::vector<int> steps = {18, -16, 16, -21, 16};

        AlbumWorld aw;
        auto run = aw.album->run(*o);
        if (!run.ok()) std::fprintf(stderr, "bad plan: %s %s\n", run.error().code.c_str(), run.error().message.c_str());
        CHECK(run.ok());
        const AlbumRun& r = run.value();
        const auto songs = finalSongs(aw, r);
        CHECK(songs.size() == 4);
        for (const auto& s : songs) CHECK(!playsSteps(s, steps));
        const auto check = firstCheck(aw.records(r));
        CHECK(check.has_value());
        const Json& items = (*check)["items"];
        if (itemsOf(items) != expectedItems(false)) std::fprintf(stderr, "bad plan items: %s\n", items.dump().c_str());
        CHECK(itemsOf(items) == expectedItems(false));
        CHECK(r.outcome != "satisfied");
        CHECK(r.held.size() == 6);
        for (const auto& id : r.held) CHECK(id.rfind("duplicate:", 0) == 0);
        CHECK(heldStillHolds(r));
    }

    // ---- empty and one track ----
    {
        auto o = loadAlbum(root, "empty", false);
        CHECK(o.has_value());
        AlbumWorld aw;
        auto run = aw.album->run(*o);
        CHECK(run.ok() && run.value().outcome == "no_tracks");
        const auto recs = aw.records(run.value());
        CHECK(recs.size() == 2 && recs[0].step["kind"].asString() == "album_budget" && recs[1].step["kind"].asString() == "album_stop");
        CHECK(!run.value().album.has_value() && !run.value().toJson().contains("album"));  // MG-1111
        ws::AlbumService albums(*aw.w.song);
        auto head = albums.head();
        CHECK(head.ok() && !head.value().has_value());
    }
    {
        auto o = loadAlbum(root, "clean-4", false);
        CHECK(o.has_value());
        o->album.tracks.resize(1);
        o->trackPlans.resize(1);
        AlbumWorld aw;
        auto run = aw.album->run(*o);
        CHECK(run.ok() && run.value().outcome == "satisfied");
        for (const auto& [k, v] : run.value().checks.asArray()[0]["items"].asObject())
            CHECK(k.rfind("duplicate:", 0) != 0 && k.rfind("relation.", 0) != 0 && k.rfind("seam.", 0) != 0);
        const Json& na = run.value().checks.asArray()[0]["not_applicable"];
        CHECK(na.isArray() && na.asArray().size() == 3 && na.asArray()[0].asString() == "duplicates" &&
              na.asArray()[1].asString() == "relations" && na.asArray()[2].asString() == "seams");
    }

    // ---- stop rules ----
    {
        auto o = loadAlbum(root, "seam-1-2", false);
        CHECK(o.has_value());
        AlbumWorld aw;
        auto run = aw.album->run(*o);  // patience 1 (default)
        CHECK(run.ok());
        std::printf("seam-1-2 offline, patience 1: %s after %d pass(es)\n", run.value().outcome.c_str(), run.value().passes);
        CHECK(run.value().outcome == "patience" && run.value().passes == 1);
        CHECK(heldStillHolds(run.value()));
    }
    {
        auto o = loadAlbum(root, "seam-1-2", false);
        CHECK(o.has_value());
        o->albumPatience = 4;  // patience is checked before the pass cap (spec order), so it must exceed the cap
        o->maxAlbumPasses = 3;
        AlbumWorld aw;
        auto run = aw.album->run(*o);
        CHECK(run.ok());
        std::printf("seam-1-2 offline, patience 4, 3 passes: %s after %d pass(es)\n", run.value().outcome.c_str(), run.value().passes);
        CHECK(run.value().outcome == "max_album_passes" && run.value().passes == 3);
        CHECK(heldStillHolds(run.value()));
    }
    {
        auto o = loadAlbum(root, "held-break", true);
        CHECK(o.has_value());
        o->budget.requests = 1;
        o->albumPatience = 5;
        AlbumWorld aw;
        auto run = aw.album->run(*o);
        CHECK(run.ok());
        std::printf("held-break, 1 request: %s after %d pass(es)\n", run.value().outcome.c_str(), run.value().passes);
        CHECK(run.value().outcome == "budget_requests");
        CHECK(run.value().providerRequests == 1);
    }
    {
        // the album seconds run on the album session's clock (1 s per reading in the test world): the smallest valid
        // budget (one second per track) is spent before the first repair pass
        auto o = loadAlbum(root, "seam-1-2", false);
        CHECK(o.has_value());
        o->budget.seconds = static_cast<std::int64_t>(o->album.tracks.size());
        o->albumPatience = 5;
        o->maxAlbumPasses = 10;
        AlbumWorld aw;
        auto run = aw.album->run(*o);
        CHECK(run.ok());
        std::printf("seam-1-2 offline, seconds = tracks: %s after %d pass(es)\n", run.value().outcome.c_str(), run.value().passes);
        CHECK(run.value().outcome == "budget_seconds");
        CHECK(heldStillHolds(run.value()));
    }
    // options refused before anything is written
    {
        auto o = loadAlbum(root, "clean-4", false);
        CHECK(o.has_value());
        o->maxAlbumPasses = 11;
        CHECK(validateAlbumRunOptions(*o).error().code == "orch.auto.album.options");
        o->maxAlbumPasses = 3;
        o->budget.costMicros = 1;
        CHECK(validateAlbumRunOptions(*o).error().code == "orch.auto.budget_cap");
    }
    std::printf("r6_auto_album_loop: OK\n");
    return 0;
}
