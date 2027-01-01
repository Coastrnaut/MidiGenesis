// MG-3038 through the studio commands: record ROOT DIR (an album run with two tracks shows one album id everywhere; no album, nothing new)
// and other_id (a place with another id, without one, or missing is named). Offline: the album run uses the product's engines.
#include "mg_test_main.h"

#include <algorithm>

#include "midigenesis/workspace/album_record.h"
#include "midigenesis/workspace/album_store.h"
#include "reports_common.h"

using namespace reports;
using namespace mg;

namespace {

Composition oneBar() {
    Composition c;
    addTrack(c, "Bass", TrackRole::Bass);
    play(c, 0, 1, 1, 4, 36);
    return c;
}

// The first two tracks of the clean-4 album fixture.
fs::path twoTrackBrief(const fs::path& root, const fs::path& dir, const std::string& inTitle = {}) {
    Json brief = Json::parse(readFile(root / "tests/r6/autonomy/album/albums/clean-4.json")).value();
    Json tracks = Json::array(), plans = Json::object();
    for (std::size_t i = 0; i < 2; ++i) {
        const Json track = brief["album"]["tracks"].asArray()[i];
        tracks.push(track);
        plans[track["id"].asString()] = Json(brief["plans"][track["id"].asString()].asString());
    }
    if (!inTitle.empty()) {  // the second song's title
        const std::string id = tracks.asArray()[1]["id"].asString();
        std::string plan = plans[id].asString();
        const auto at = plan.find("COMPOSITION \"");
        EXPECT(at != std::string::npos, "the plan has a title");
        if (at != std::string::npos) plans[id] = Json(plan.insert(at + 13, inTitle + " "));
    }
    brief["album"]["tracks"] = tracks;
    brief["plans"] = plans;
    const fs::path file = freshFolder(dir) / "two-tracks.json";
    std::ofstream(file, std::ios::binary) << brief.dump();
    return file;
}

void record(const fs::path& root, const fs::path& dir) {
    Song song(oneBar());
    // No album: the record says so and the other commands show nothing new.
    Answer r = song.studio({"album", "record"});
    EXPECT(r.code == 0 && r.result()["outcome"].asString() == "no_album" && r.result()["places"].size() == 0 && !r.result().contains("album_id"), "no album: " + r.text());
    EXPECT(song.studio({"branch", "list"}).out.find("album") == std::string::npos, "the branch list does not speak of an album");
    EXPECT(song.studio({"revision", "show"}).out.find("album") == std::string::npos, "nor does the version view");

    // MG-5023: a (made-up) access key in one song's title: nothing is written, and the answer doesn't repeat the key.
    const std::size_t versionsBefore = song.versions(), eventsBefore = song.events();
    r = song.studio({"auto", "album", "--album-brief", twoTrackBrief(root, dir, "sk-ant-fake0123456789").generic_string(), "--provider", "offline", "--stop",
                     "{\"max_iterations\":1}", "--seed", "1", "--clock", "2026-01-01T00:00:00Z"});
    EXPECT(r.code != 0 && r.text().find("ws.plan.key_text") != std::string::npos && r.text().find("fake0123456789") == std::string::npos, "a plan with a key: " + r.text());
    EXPECT(song.versions() == versionsBefore && song.events() == eventsBefore, "a plan with a key writes nothing");

    r = song.studio({"auto", "album", "--album-brief", twoTrackBrief(root, dir).generic_string(), "--provider", "offline", "--stop", "{\"max_iterations\":1}", "--seed", "1",
                     "--clock", "2026-01-01T00:00:00Z"});
    EXPECT(r.code == 0 && r.result()["track_branches"].size() == 2, "an album run with two tracks: " + r.text());
    if (failures) return;
    std::vector<std::string> trackBranches;
    for (const Json& b : r.result()["track_branches"].asArray()) trackBranches.push_back(b.asString());

    const std::size_t versions = song.versions(), events = song.events();
    r = song.studio({"album", "record"});
    const std::string id = r.result()["album_id"].asString();
    EXPECT(r.code == 0 && r.result()["outcome"].asString() == "consistent" && !id.empty() && r.result()["problems"].size() == 0, "one id: " + r.text());
    std::string kinds;
    for (const Json& p : r.result()["places"].asArray()) {
        kinds += p["kind"].asString() + " ";
        EXPECT(p["album_id"].asString() == id, "the same id at " + p.dump());
    }
    EXPECT(r.result()["places"].size() == 5, "two branches, two versions, one run: " + kinds);
    EXPECT(song.versions() == versions && song.events() == events, "the check stores nothing");

    // The places themselves, read one by one.
    const Json branches = song.studio({"branch", "list"}).result()["branches"];
    int shown = 0;
    for (const Json& b : branches.asArray()) {
        const std::string name = b["name"].asString();
        const auto at = std::find(trackBranches.begin(), trackBranches.end(), name);
        EXPECT(b.contains("album") == (at != trackBranches.end()), "only the album's tracks show an album: " + b.dump());
        if (at == trackBranches.end()) continue;
        ++shown;
        EXPECT(b["album"]["id"].asString() == id && b["album"]["position"].asInt() == 1 + (at - trackBranches.begin()), "id and place: " + b.dump());
        EXPECT(song.studio({"revision", "show", "--branch", name}).result()["album"]["id"].asString() == id, "the version view of " + name);
    }
    EXPECT(shown == 2, "both tracks are in the list");
    EXPECT(!song.studio({"revision", "show"}).result().contains("album"), "the main song is no track of the album");
    EXPECT(song.studio({"auto", "album-status", "--album-run", "1"}).result()["album_id"].asString() == id, "the history of the run");

    // Another title and another order: the id stays.
    auto svc = song.service();
    ws::AlbumService albums(svc);
    const auto before = albums.head().value().value();
    album::Album changed = before.album;
    changed.title = "Another title";
    std::swap(changed.tracks[0], changed.tracks[1]);
    const auto stored = albums.commit(changed, before.token(), "renamed", ws::Actor::user());
    EXPECT(stored.ok(), "the album is changed" + (stored.ok() ? std::string() : ": " + stored.error().message));
    r = song.studio({"album", "record"});
    EXPECT(r.result()["album_id"].asString() == id && r.result()["title"].asString() == "Another title" && r.result()["revision"].asInt() == 2 &&
               r.result()["outcome"].asString() == "consistent",
           "the id stays when the album changes: " + r.text());
}

void otherId() {
    const ws::AlbumRecord album{"wsp_a", "Album", 1, {{"t1", "One", 1, "brn_1"}, {"t2", "Two", 2, "brn_2"}, {"t3", "No branch yet", 3, ""}}};
    const std::vector<ws::AlbumPlace> good{{"branch", "one", "brn_1", "wsp_a"}, {"version", "rev_1", "brn_1", "wsp_a"}, {"branch", "two", "brn_2", "wsp_a"}, {"run", "run-1", "", "wsp_a"}};
    EXPECT(ws::checkAlbumPlaces(album, good).outcome == "consistent", "one id everywhere");
    const auto named = [&](std::vector<ws::AlbumPlace> places, const std::string& name, const char* what) {
        const auto c = ws::checkAlbumPlaces(album, places);
        EXPECT(c.outcome == "different" && c.problems.size() == 1 && c.problems[0].find(name) != std::string::npos,
               std::string(what) + (c.problems.empty() ? " was accepted" : ": " + c.problems[0]));
    };
    for (std::size_t i = 0; i < good.size(); ++i) {
        auto other = good, none = good;
        other[i].albumId = "wsp_b";
        none[i].albumId.clear();
        named(other, good[i].name, "another id");
        named(none, good[i].name, "no id");
    }
    named({good[0], good[1], good[3]}, "Two", "a track branch that is not listed");
}

}  // namespace

MG_TEST_MAIN_ARGS(album_record_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "record" && argc == 4) record(argv[2], argv[3]);
        else if (mode == "other_id") otherId();
        else {
            std::printf("usage: album_record_check record ROOT DIR|other_id\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("album_record_check", mode);
}
