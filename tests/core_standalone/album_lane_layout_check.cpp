// MG-3542 core.album_lane_layout: an album keeps its own copy of a lane layout, and every song of it gets the same lanes.
//   album_lane_layout_check <album fixtures (album.json)>
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/lane_export.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::exporter;

namespace {

int stored(const std::string& fixtures) {
    const auto bytes = midi::readFileBytes(fixtures + "/album.json");
    CHECK(bytes.ok());
    const auto json = Json::parse(std::string(bytes.value().begin(), bytes.value().end()));
    CHECK(json.ok());
    const auto a = album::albumFromJson(json.value());
    CHECK(a.ok() && !a.value().laneLayout);
    const std::string before = album::canonicalAlbum(a.value());
    CHECK(before.find("lane_layout") == std::string::npos);

    album::Album with = a.value();
    with.laneLayout = shippedLayout("industrial-26").value();
    CHECK(album::validateAlbum(with).ok() && album::albumHash(with) != album::albumHash(a.value()));
    const Json written = album::albumToJson(with);
    const auto read = album::albumFromJson(written);
    CHECK(read.ok() && read.value() == with && album::canonicalAlbum(read.value()) == album::canonicalAlbum(with));
    with.laneLayout.reset();
    CHECK(album::canonicalAlbum(with) == before);

    // A layout that the layout commands refuse is refused here too.
    Json bad = written;
    bad["lane_layout"]["lanes"].mutArray()[0]["number"] = Json(100);
    const auto refused = album::albumFromJson(bad);
    CHECK(!refused.ok() && refused.error().code == "ws.album.lane_layout");
    album::Album twice = read.value();
    twice.laneLayout->lanes[1].name = twice.laneLayout->lanes[0].name;
    CHECK(album::validateAlbum(twice).error().code == "ws.album.lane_layout");
    return 0;
}

Composition songWith(const std::string& part, TrackRole role) {
    Composition c;
    c.title = part;
    Section s;
    s.type = s.label = "a";
    s.bars = 2;
    c.sections.push_back(s);
    Track t;
    t.id = c.allocateId();
    t.name = part;
    t.role = role;
    Note n;
    n.id = c.allocateId();
    n.duration = 240;
    n.pitch = 48;
    n.velocity = 90;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

int files() {
    const LaneLayout layout = shippedLayout("general-14").value();
    const Composition bass = songWith("Bass", TrackRole::Bass), lead = songWith("Lead", TrackRole::Lead);
    const auto r = buildLaneAlbum({{"One / two", &bass}, {"Lead", &lead}}, layout);
    CHECK(r.ok() && r.value().size() == 2);
    CHECK(r.value()[0].name == "01 One _ two.mid" && r.value()[1].name == "02 Lead.mid");
    for (const auto& f : r.value()) {
        CHECK(f.sha256 == sha256Hex(f.bytes) && f.lanes.song.tracks.size() == layout.lanes.size());
        for (std::size_t i = 0; i < layout.lanes.size(); ++i) CHECK(f.lanes.song.tracks[i].name == r.value()[0].lanes.song.tracks[i].name);
    }
    const Json report = laneAlbumReportJson(layout, r.value());
    CHECK(report["schema"].asString() == "mg.lane_album" && report["songs"].size() == 2 && report["layout"]["name"].asString() == "general-14");

    // One song that cannot be exported refuses the album and is named.
    Composition silent = bass;
    silent.tracks[0].notes.clear();
    const auto quiet = buildLaneAlbum({{"One", &bass}, {"Silent", &silent}}, layout);
    CHECK(!quiet.ok() && quiet.error().code == "lanes.empty" && quiet.error().message.find("song 02 \"Silent\"") == 0);
    CHECK(buildLaneAlbum({{"One", &bass}, {"Later", nullptr}}, layout).error().code == "lanes.album");
    CHECK(buildLaneAlbum({}, layout).error().code == "lanes.album");
    CHECK(buildLaneAlbum(std::vector<LaneAlbumSong>(100, {"One", &bass}), layout).error().code == "lanes.album");
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    if (stored(argv[1]) || files()) return 1;
    std::printf("album_lane_layout_check: OK\n");
    return 0;
}
