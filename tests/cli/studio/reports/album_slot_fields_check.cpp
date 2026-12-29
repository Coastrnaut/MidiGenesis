// MG-3826: the optional slot fields of an album track. Each stated field on a song that meets it and on one that misses it; what cannot be
// measured; the value rules; the fields after a song is added and after a new order; and an album without the fields, whose bytes and
// check answer stay. Songs and albums in memory, offline.
#include "mg_test_main.h"

#include <map>

#include "midigenesis/composer/album_slots.h"
#include "midigenesis/generators/arrangement_templates.h"
#include "midigenesis/workspace/album_store.h"
#include "reports_common.h"

using namespace reports;
using namespace mg;

namespace {

const std::vector<std::string> kFields{"brightness", "metre", "form_template", "bars", "motif", "transform"};

// A song with the sections of the AABA form, 4/4, around C5, that states C E G F twice.
Composition fittingSong() {
    Composition c;
    c.title = "Fitting";
    c.key = {0, "major"};
    addTrack(c, "Lead", TrackRole::Lead);
    int bar = 0;
    for (const auto& form : gen::arrangementTemplates()) {
        if (form.id != "song_aaba") continue;
        for (const auto& s : form.sections) {
            Section x;
            x.label = s.label;
            x.type = s.type;
            x.startBar = bar;
            x.bars = s.bars;
            bar += s.bars;
            c.sections.push_back(x);
        }
    }
    const Tick quarter = c.timeMap.ppq();
    for (int at : {0, 8})
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = (at + i) * quarter;
            n.duration = quarter;
            n.pitch = std::vector<int>{72, 76, 79, 77}[static_cast<std::size_t>(i)];
            c.tracks[0].notes.push_back(n);
        }
    return c;
}

album::Album albumWithFields() {
    album::Album a;
    a.title = "Slots";
    a.bible.keys = {"C major"};
    a.bible.motifs = {{"SIGNAL", "MOTIF C5 E5 G5 F5; RHYTHM 1/4 1/4 1/4 1/4"}, {"PAIR", "MOTIF C4 E4; RHYTHM 1/4 1/4"}};
    album::Track t;
    t.id = "one";
    t.title = "One";
    t.key = "C major";
    t.tempo = 120;
    t.brightness = "bright";
    t.metre = "4/4";
    t.formTemplate = "song_aaba";
    t.bars = fittingSong().totalBars();
    t.motif = "SIGNAL";
    t.transform = "prime";
    a.tracks = {t};
    return a;
}

// field -> outcome of the album's only track.
std::map<std::string, album::SlotFieldResult> check(const album::Album& a, const Composition* song) {
    std::map<std::string, album::SlotFieldResult> out;
    const auto r = album::checkSlotFields(a, {song});
    EXPECT(r.ok(), "the check runs" + (r.ok() ? std::string() : ": " + r.error().message));
    if (r.ok() && !r->tracks.empty())
        for (const auto& f : r->tracks[0].fields) out[f.field] = f;
    return out;
}

// Only `field` misses; everything else still fits.
void onlyThisFails(const std::string& field, const album::Album& a, const Composition& song) {
    auto results = check(a, &song);
    EXPECT(results.size() == kFields.size(), "six results");
    for (const auto& f : kFields) {
        const std::string want = f == field ? "fail" : "pass";
        EXPECT(results[f].outcome == want, field + " missed: " + f + " is " + results[f].outcome + " (wanted '" + results[f].wanted + "', found '" + results[f].found + "')");
    }
}

void fields() {
    const album::Album a = albumWithFields();
    const Composition fits = fittingSong();
    for (const auto& [name, r] : check(a, &fits)) EXPECT(r.outcome == "pass", name + " fits: found " + r.found);
    EXPECT(album::checkSlotFields(a, {&fits})->outcome == "pass", "a fitting song passes");

    Composition low = fits;
    addTrack(low, "Bass", TrackRole::Bass);
    Note deep;
    deep.id = low.allocateId();
    deep.duration = low.timeMap.ppq() * 32;
    deep.pitch = 36;
    low.tracks[1].notes.push_back(deep);
    onlyThisFails("brightness", a, low);
    Composition waltz = fits;
    waltz.timeMap.setMeter(20, 3, 4);
    EXPECT(waltz.totalBars() == fits.totalBars(), "the length stays");
    onlyThisFails("metre", a, waltz);
    EXPECT(check(a, &waltz)["metre"].found == "4/4, 3/4", "every metre of the song is named");
    Composition swapped = fits;
    std::swap(swapped.sections[0].type, swapped.sections[1].type);
    onlyThisFails("form_template", a, swapped);
    Composition longer = fits;
    longer.sections.back().bars += 1;
    onlyThisFails("bars", a, longer);
    album::Album inverted = a;
    inverted.tracks[0].transform = "inversion";
    onlyThisFails("transform", inverted, fits);
    Composition other = fits;
    for (std::size_t i = 0; i < other.tracks[0].notes.size(); ++i) other.tracks[0].notes[i].pitch = 72 + static_cast<int>(i % 2);
    auto missing = check(a, &other);
    EXPECT(missing["motif"].outcome == "fail" && missing["transform"].outcome == "fail" && missing["metre"].outcome == "pass", "a song without the motif");
    EXPECT(album::checkSlotFields(a, {&other})->outcome == "fail", "one failing field fails the report");
}

void notMeasured() {
    const album::Album a = albumWithFields();
    const auto none = album::checkSlotFields(a, {nullptr});
    EXPECT(none.ok() && none->outcome == "not_measured" && none->tracks.at(0).fields.size() == 6, "a slot without a song is not measured");
    for (const auto& f : none->tracks.at(0).fields) EXPECT(f.outcome == "not_measured" && f.found.empty() && !f.reason.empty(), f.field + " says why");
    Composition plain = fittingSong();
    plain.sections.clear();
    EXPECT(check(a, &plain)["form_template"].outcome == "not_measured", "no sections, no form");
    Composition drums = fittingSong();
    drums.tracks[0].role = TrackRole::Drums;
    EXPECT(check(a, &drums)["brightness"].outcome == "not_measured", "no pitched note, no brightness");
    album::Album pair = a;
    pair.tracks[0].motif = "PAIR";
    const Composition fits = fittingSong();
    auto short2 = check(pair, &fits);
    EXPECT(short2["motif"].outcome == "not_measured" && short2["transform"].outcome == "not_measured", "a motif of two notes is not searched");
}

void values() {
    const auto refused = [](const std::string& what, void (*change)(album::Track&)) {
        album::Album a = albumWithFields();
        change(a.tracks[0]);
        const auto s = album::validateAlbum(a);
        EXPECT(!s.ok() && s.error().code == "ws.album.slot_field", what + " is refused");
        EXPECT(!album::albumFromJson(album::albumToJson(a)).ok(), what + " is refused in a file");
    };
    EXPECT(album::validateAlbum(albumWithFields()).ok(), "the fields are accepted");
    refused("another brightness", [](album::Track& t) { t.brightness = "shiny"; });
    refused("metre 4/5", [](album::Track& t) { t.metre = "4/5"; });
    refused("metre 04/4", [](album::Track& t) { t.metre = "04/4"; });
    refused("metre 65/4", [](album::Track& t) { t.metre = "65/4"; });
    refused("an unknown form", [](album::Track& t) { t.formTemplate = "no_such_form"; });
    refused("the second name of a form", [](album::Track& t) { t.formTemplate = "thirty_two_bar_song"; });
    refused("no bars", [](album::Track& t) { t.bars = 0; });
    refused("2049 bars", [](album::Track& t) { t.bars = 2049; });
    refused("an unknown motif", [](album::Track& t) { t.motif = "OTHER"; });
    refused("another transform", [](album::Track& t) { t.transform = "louder"; });
    refused("a transform without a motif", [](album::Track& t) { t.motif.reset(); });
    Json wrong = album::albumToJson(albumWithFields());
    Json track = wrong["tracks"].asArray()[0];
    track["bars"] = "64";
    wrong["tracks"] = Json::array();
    wrong["tracks"].push(track);
    const auto read = album::albumFromJson(wrong);
    EXPECT(!read.ok() && read.error().code == "ws.album.field", "bars as a text is refused");
}

// Old albums: the fixture's bytes, and an album with two of the fields.
void bytes(const fs::path& root) {
    const auto fixture = Json::parse(readFile(root / "tests/fixtures/album/album.json"));
    EXPECT(fixture.ok(), "the fixture is read");
    if (!fixture.ok()) return;
    const auto old = album::albumFromJson(fixture.value());
    EXPECT(old.ok() && album::canonicalAlbum(old.value()) == fixture.value().dump(), "an album without the fields keeps its bytes");
    for (const auto& f : kFields) EXPECT(album::canonicalAlbum(old.value()).find("\"" + f + "\"") == std::string::npos, "no field appears: " + f);
    album::Album some = albumWithFields();
    some.tracks[0].metre.reset();
    some.tracks[0].bars.reset();
    some.tracks[0].transform.reset();
    const auto back = album::albumFromJson(album::albumToJson(some));
    EXPECT(back.ok() && back.value() == some && album::canonicalAlbum(back.value()) == album::canonicalAlbum(some), "some fields are read back as written");
}

void command() {
    Song song(fittingSong());
    auto svc = song.service();
    ws::AlbumService albums(svc);
    album::Album a = albumWithFields();
    a.tracks.push_back(a.tracks[0]);
    a.tracks[1].id = "two";
    a.tracks[1].title = "Two";
    std::string token = albums.commit(a, "", "planned", ws::Actor::user()).value().token();
    Answer r = song.studio({"album", "check"});
    EXPECT(r.result()["slot_fields"]["outcome"].asString() == "not_measured", "planned slots: " + r.text());

    album::Track added;
    added.id = "one";
    added.title = "One";
    added.key = "C major";
    added.tempo = 120;
    Composition low = fittingSong();
    addTrack(low, "Bass", TrackRole::Bass);
    Note deep;
    deep.id = low.allocateId();
    deep.duration = low.timeMap.ppq() * 32;
    deep.pitch = 36;
    low.tracks[1].notes.push_back(deep);
    const auto stored = albums.addTrack(token, added, ws::envelopeFromScore(low).value(), "song", ws::Actor::user());
    EXPECT(stored.ok(), "a song is added" + (stored.ok() ? std::string() : ": " + stored.error().message));
    if (!stored.ok()) return;
    const album::Track& kept = stored->album.album.tracks[0];
    EXPECT(kept.brightness == a.tracks[0].brightness && kept.bars == a.tracks[0].bars && kept.transform == a.tracks[0].transform && kept.branch, "the slot keeps its fields");
    album::Album turned = stored->album.album;
    std::swap(turned.tracks[0], turned.tracks[1]);
    EXPECT(albums.commit(turned, stored->album.token(), "order", ws::Actor::user()).ok(), "a new order is stored");
    EXPECT(albums.head().value()->album.tracks[1] == kept, "the fields move with their song");

    r = song.studio({"album", "check"});
    const Json& slots = r.result()["slot_fields"];
    EXPECT(r.code == 0 && r.result()["outcome"].asString() == "fail" && slots["outcome"].asString() == "fail", "a missed field fails the check: " + r.text());
    EXPECT(slots["tracks"].asArray().size() == 2, "both slots are listed");
    EXPECT(slots["note"].asString().find("no judgement of quality") != std::string::npos, "the answer says that it doesn't judge (MG-3826 FR-007): " + slots.dump());
    if (slots["tracks"].asArray().size() == 2) {
        const Json& first = slots["tracks"].asArray()[1]["fields"].asArray()[0];
        EXPECT(first["field"].asString() == "brightness" && first["outcome"].asString() == "fail" && first["found"].asString().rfind("dark", 0) == 0, "the dark song: " + first.dump());
    }

    // Without the fields the answer has no such part.
    Song before(fittingSong());
    auto plainService = before.service();
    album::Album plain = albumWithFields();
    album::Track bare;
    bare.id = "one";
    bare.title = "One";
    bare.key = "C major";
    plain.tracks = {bare};
    EXPECT(ws::AlbumService(plainService).commit(plain, "", "planned", ws::Actor::user()).ok(), "a plain album");
    r = before.studio({"album", "check"});
    EXPECT(r.code == 0 && !r.result().contains("slot_fields"), "no field stated, no part in the answer: " + r.text());
}

}  // namespace

MG_TEST_MAIN_ARGS(album_slot_fields_check, int argc, char** argv) {
    if (argc != 3 || std::string(argv[1]) != "fields") {
        std::printf("usage: album_slot_fields_check fields ROOT\n");
        return 2;
    }
    try {
        fields();
        notMeasured();
        values();
        bytes(argv[2]);
        command();
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("album_slot_fields_check", "fields");
}
