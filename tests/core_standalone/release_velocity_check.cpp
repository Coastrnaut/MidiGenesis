// MG-3556 core.release_velocity_round_trip: a note's release velocity is kept through import, edit, save and export on the
// person's own imports, and nothing changes anywhere else. A song of three notes is written, its note-offs are given
// release velocities 20, 110 and 64, and the bytes are read back: with the keep option the notes hold 20, 110 and none and
// the lost count is 0; without it (every other reader) they hold none and the lost count is 2. A moved and transposed note
// keeps 20; the stored song keeps 20 and 110 through save and open; the export ends the notes with 20, 110 and 64. A song
// without release velocities stores eight-value notes and ends every note with 64. Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using mg::Composition;
using mg::Note;

Composition song() {
    Composition c;
    c.title = "Release";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.channel = 0;
    const int pitches[] = {60, 64, 67};
    for (int i = 0; i < 3; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = pitches[i];
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// The note-off value of each pitch in the file, in file order.
std::vector<std::pair<int, int>> releases(const mg::midi::SmfFile& f) {
    std::vector<std::pair<int, int>> out;
    for (const auto& tr : f.tracks)
        for (const auto& e : tr.events)
            if (!e.isMeta() && !e.isSysEx() && e.kind() == 0x80) out.emplace_back(e.data[0], e.data[1]);
    return out;
}

int releaseOf(const Composition& c, int pitch) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.pitch == pitch) return n.releaseVelocity;
    return -1;
}

}  // namespace

MG_TEST_MAIN(release_velocity_check) {
    using namespace mg::midi;
    // A file whose note-offs carry 20, 110 and 64.
    SmfFile file = compositionToSmf(song());
    for (auto& tr : file.tracks)
        for (auto& e : tr.events)
            if (!e.isMeta() && !e.isSysEx() && e.kind() == 0x80) e.data[1] = e.data[0] == 60 ? 20 : e.data[0] == 64 ? 110 : 64;
    const std::vector<std::uint8_t> bytes = writeSmf(file);

    // Other readers: as before (US2).
    auto plain = openSong(bytes, "release.mid");
    CHECK(plain.ok());
    CHECK(plain->report.releaseVelocities == 2);
    CHECK(releaseOf(plain->song, 60) == 0 && releaseOf(plain->song, 64) == 0 && releaseOf(plain->song, 67) == 0);

    // The person's import keeps them (US1).
    OpenOptions keep;
    keep.keepReleaseVelocity = true;
    auto opened = openSong(bytes, "release.mid", keep);
    CHECK(opened.ok());
    CHECK(opened->report.releaseVelocities == 0);
    Composition c = opened->song;
    CHECK(releaseOf(c, 60) == 20 && releaseOf(c, 64) == 110 && releaseOf(c, 67) == 0);

    // An edit that keeps the note keeps the value: move and transpose 60 -> 62.
    for (auto& t : c.tracks)
        for (auto& n : t.notes)
            if (n.pitch == 60) {
                n.start += 120;
                n.pitch = 62;
            }
    CHECK(releaseOf(c, 62) == 20);

    // So do the edits of the program: longer, softer, moved and transposed.
    {
        Composition edited = c;
        const auto noteAt = [&](int pitch) {
            for (const auto& n : edited.tracks[0].notes)
                if (n.pitch == pitch) return n;
            return Note{};
        };
        const mg::StableId track = edited.tracks[0].id, id = noteAt(64).id;
        CHECK(mg::edit::resizeNote(edited, track, id, 400).ok() && noteAt(64).duration == 400 && releaseOf(edited, 64) == 110);
        CHECK(mg::edit::setVelocity(edited, track, id, 50).ok() && noteAt(64).velocity == 50 && releaseOf(edited, 64) == 110);
        CHECK(mg::edit::moveNote(edited, track, id, 60, 1).ok() && noteAt(65).id == id && releaseOf(edited, 65) == 110);
    }

    // Save and open.
    const mg::Json stored = mg::toJson(c);
    auto back = mg::compositionFromJson(stored);
    CHECK(back.ok());
    CHECK(releaseOf(back.value(), 62) == 20 && releaseOf(back.value(), 64) == 110 && releaseOf(back.value(), 67) == 0);
    CHECK(back.value().tracks == c.tracks);

    // Export: the note-offs carry 20, 110 and 64.
    const auto out = releases(compositionToSmf(back.value()));
    CHECK(out.size() == 3);
    for (const auto& [pitch, value] : out) CHECK(value == (pitch == 62 ? 20 : pitch == 64 ? 110 : 64));
    // And the exported file read again keeps them.
    auto again = openSong(writeSmf(compositionToSmf(back.value())), "again.mid", keep);
    CHECK(again.ok() && releaseOf(again->song, 62) == 20 && releaseOf(again->song, 64) == 110);

    // A song without release velocities: eight values per stored note, 64 on every note-off (US2).
    const Composition none = song();
    const mg::Json j = mg::toJson(none);
    for (const auto& n : j["tracks"].asArray()[0]["notes"].asArray()) CHECK(n.asArray().size() == 8);
    for (const auto& [pitch, value] : releases(compositionToSmf(none))) CHECK(value == 64);

    // A stored value outside 1..127 is refused when the song is opened (0 is never stored; 128 and -1 are out of range).
    for (const int wrong : {0, 128, -1}) {
        mg::Json bad = stored;
        auto& notes = bad["tracks"].mutArray()[0]["notes"].mutArray();
        for (auto& n : notes)
            if (n.asArray().size() == 9) n.mutArray()[8] = mg::Json(wrong);
        auto refused = mg::compositionFromJson(bad);
        CHECK(!refused.ok() && refused.error().code == "schema.note");
    }

    std::printf("release_velocity_check: OK\n");
    return 0;
}
