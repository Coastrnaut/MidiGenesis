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
    CHECK(buildLaneAlbum(std::vector<LaneAlbumSong>(1000, {"One", &bass}), layout).error().code == "lanes.album");
    CHECK(checkLaneAlbumSize(999).ok() && !checkLaneAlbumSize(1000).ok() && !checkLaneAlbumSize(0).ok());

    // More than 99 songs: three digits in every name, so the files sort in album order.
    const auto many = buildLaneAlbum(std::vector<LaneAlbumSong>(100, {"One", &bass}), layout);
    CHECK(many.ok() && many.value()[0].name == "001 One.mid" && many.value()[8].name == "009 One.mid" && many.value()[99].name == "100 One.mid");
    return 0;
}

void addPart(Composition& c, const std::string& name, TrackRole role, int pitch) {
    const Composition one = songWith(name, role);
    c.tracks.push_back(one.tracks[0]);
    c.tracks.back().id = c.allocateId();
    c.tracks.back().notes[0].id = c.allocateId();
    c.tracks.back().notes[0].pitch = pitch;
}
int laneOfPart(const LaneAlbumFile& f, const std::string& name) {
    for (const auto& p : f.lanes.parts)
        if (p.name == name) return p.lanes.empty() ? 0 : p.lanes.front().first;
    return -1;
}

// Layouts place by name, then by what is free, so one name can land differently. The album says so and --assign mends it.
int sameNameOtherLane() {
    const LaneLayout layout = shippedLayout("industrial-26").value();
    const Composition first = songWith("Glow", TrackRole::Lead);
    Composition second = songWith("Lead synth", TrackRole::Lead);
    addPart(second, "Glow", TrackRole::Lead, 60);
    const Composition third = songWith("Bass", TrackRole::Bass);
    const std::vector<LaneAlbumSong> songs = {{"One", &first}, {"Two", &second}, {"Three", &third}};
    const auto r = buildLaneAlbum(songs, layout);
    CHECK(r.ok() && laneOfPart(r.value()[0], "Glow") == 17 && laneOfPart(r.value()[1], "Glow") == 27);
    const auto lines = laneAlbumDifferences(r.value());
    CHECK(lines.size() == 1 && lines[0] == "\"Glow\": lane 17 in song 01, own track in song 02");
    CHECK(laneAlbumReportJson(layout, r.value())["different_lanes"].asArray()[0].asString() == lines[0]);

    // The assignment holds for every song that has the part, in any case of letters; the third song has none.
    LaneOptions o;
    const auto assign = parseLaneAssignments("glow = 18");
    CHECK(assign.ok() && assign.value().size() == 1 && assign.value()[0].part == "glow" && assign.value()[0].lane == 18);
    o.assign = assign.value();
    const auto mended = buildLaneAlbum(songs, layout, o);
    CHECK(mended.ok() && laneOfPart(mended.value()[0], "Glow") == 18 && laneOfPart(mended.value()[1], "Glow") == 18);
    CHECK(laneAlbumDifferences(mended.value()).empty() && laneAlbumReportJson(layout, mended.value())["different_lanes"].size() == 0);
    for (const char* unknown : {"nobody", "1"}) {  // a number would mean another part in every song
        o.assign = {{unknown, 18}};
        const auto bad = buildLaneAlbum(songs, layout, o);
        CHECK(!bad.ok() && bad.error().code == "lanes.assign");
    }
    const auto named = parseLaneAssignments("A=B=3,KIT=12");  // the last '=' counts
    CHECK(named.ok() && named.value().size() == 2 && named.value()[0].part == "A=B" && named.value()[1].lane == 12);
    const auto comma = parseLaneAssignments("Bells, high=24, Choir=22");  // a comma ends an item only after "=NUMBER"
    CHECK(comma.ok() && comma.value().size() == 2 && comma.value()[0].part == "Bells, high" && comma.value()[0].lane == 24 && comma.value()[1].part == "Choir");
    for (const char* bad : {"", "Glow", "Glow=", "=3", "Glow=0", "Glow=x", "Glow=100", "Glow=3,"}) CHECK(!parseLaneAssignments(bad).ok());
    return 0;
}

// A lane has one channel in the whole album, whatever is on it.
int sameChannels() {
    const LaneLayout layout = shippedLayout("industrial-26").value();
    Composition first = songWith("Bass", TrackRole::Bass);
    addPart(first, "KIT", TrackRole::Drums, 36);
    addPart(first, "Boom hits", TrackRole::Drums, 35);
    Composition second = songWith("Lead", TrackRole::Lead);
    addPart(second, "Own thing", TrackRole::Other, 50);
    LaneOptions o;
    o.assign = {{"Boom hits", 8}, {"Lead", 1}};  // drums on a lane for melodic parts, and the other way round
    const auto r = buildLaneAlbum({{"One", &first}, {"Two", &second}}, layout, o);
    CHECK(r.ok());
    const auto& a = r.value()[0].lanes.song.tracks;
    const auto& b = r.value()[1].lanes.song.tracks;
    CHECK(a.size() == 26 && b.size() == 27);
    for (std::size_t i = 0; i < 26; ++i) {
        CHECK(a[i].channel == b[i].channel);
        CHECK((a[i].channel == kPercussionChannel) == !layout.lanes[i].drums.empty());
    }
    CHECK(a[7].notes.size() == 1 && a[7].notes[0].pitch == 35);  // every note stays
    bool drums = false, melodic = false;
    for (const auto& n : r.value()[0].lanes.notes) drums |= n.find("lane 8 \"Big impacts\" is no drum lane, so the drums of \"Boom hits\" are on channel 2 ") == 0;
    for (const auto& n : r.value()[1].lanes.notes) melodic |= n.find("lane 1 \"Kick\" is a drum lane, so \"Lead\" are on channel 10 ") == 0;
    CHECK(drums && melodic);

    // Without the empty lanes a lane keeps its channel too.
    const auto alone = buildLaneSong(second, layout, {.assign = {{"Lead", 17}}});
    CHECK(alone.ok() && alone.value().song.tracks.size() == 2 && alone.value().song.tracks[0].channel == b[16].channel);

    // 26 lanes with their sounds need more channels than one synthesizer has; the advice fits an album.
    LaneOptions sounds;
    sounds.keepSounds = true;
    const auto refused = buildLaneAlbum({{"One", &first}, {"Two", &second}}, layout, sounds);
    CHECK(!refused.ok() && refused.error().code == "lanes.channels" && refused.error().message.find("song 01") == 0);
    CHECK(refused.error().message.find("at most 15 lanes besides the drums") != std::string::npos && refused.error().message.find("without the empty lanes") == std::string::npos);
    const auto small = buildLaneAlbum({{"One", &first}, {"Two", &second}}, shippedLayout("general-14").value(), sounds);
    CHECK(small.ok());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_lane_layout_check, int argc, char** argv) {
    if (argc < 2) return 2;
    if (stored(argv[1]) || files() || sameNameOtherLane() || sameChannels()) return 1;
    std::printf("album_lane_layout_check: OK\n");
    return 0;
}
