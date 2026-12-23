// MG-4195 core.mg4195.muted_part: export and midi-export name each muted part and whether it is in the MIDI files.
//   in        a song with Lead, Pad (muted, 1 note), Bass (2 notes) and a muted part with no name and no notes (role pad)
//             gives exactly the two lines of contracts/muted-part-lines.md, in song order; the part with no notes is not
//             said to play (planted fault "silent": the code before printed no line, so the count 2 fails);
//   left out  the same song with leftOut gives the two "left out" lines;
//   none      a song with no muted part gives no line, also with leftOut; a soloed part is not muted;
//   no hint   for `export SONG --out` (which refuses --exclude-muted) the same lines without the hint to the option.
// Qt-free (mg_core only), offline. specs/4195-mg-4195-muted-part-named-on-export.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/export/package.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

Track part(StableId id, const std::string& name, TrackRole role, int channel, bool muted, int notes) {
    Track t;
    t.id = id;
    t.name = name;
    t.role = role;
    t.channel = channel;
    t.muted = muted;
    for (int i = 0; i < notes; ++i) {
        Note n;
        n.id = id * 10 + static_cast<StableId>(i);
        n.start = 480 * i;
        n.duration = 480;
        n.pitch = 48 + i;
        t.notes.push_back(n);
    }
    return t;
}

Composition song(bool muted) {
    Composition c;
    c.title = "Muted parts";
    c.tracks.push_back(part(1, "Lead", TrackRole::Lead, 0, false, 2));
    c.tracks.push_back(part(2, "Pad", TrackRole::Pad, 1, muted, 1));
    c.tracks.push_back(part(3, "Bass", TrackRole::Bass, 2, false, 2));
    c.tracks.push_back(part(4, "", TrackRole::Pad, 3, muted, 0));
    return c;
}

void show(const std::vector<std::string>& lines) {
    for (const auto& l : lines) std::fprintf(stderr, "  line: %s\n", l.c_str());
}

int inFiles() {
    const auto lines = exporter::mutedPartLines(song(true), false);
    show(lines);
    CHECK(lines.size() == 2);  // planted fault "silent": no line at all fails here
    CHECK(lines[0] == "track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there "
                      "(--exclude-muted leaves it out)");
    CHECK(lines[1] == "track 4 '" + roleName(TrackRole::Pad) + "' is muted in the song but is in the MIDI files with no notes "
                      "(--exclude-muted leaves it out)");
    return 0;
}

int leftOut() {
    const auto lines = exporter::mutedPartLines(song(true), true);
    show(lines);
    CHECK(lines.size() == 2);
    CHECK(lines[0] == "track 2 'Pad' is muted in the song and is left out of the MIDI files (1 note)");
    CHECK(lines[1] == "track 4 '" + roleName(TrackRole::Pad) + "' is muted in the song and is left out of the MIDI files (no notes)");
    Composition more = song(true);
    more.tracks[2].muted = true;  // Bass, 2 notes: "N notes", and the order follows the song
    const auto three = exporter::mutedPartLines(more, true);
    show(three);
    CHECK(three.size() == 3);
    CHECK(three[1] == "track 3 'Bass' is muted in the song and is left out of the MIDI files (2 notes)");
    return 0;
}

int noHint() {
    const auto lines = exporter::mutedPartLines(song(true), false, false);
    show(lines);
    CHECK(lines.size() == 2);
    CHECK(lines[0] == "track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there");
    CHECK(lines[1] == "track 4 '" + roleName(TrackRole::Pad) + "' is muted in the song but is in the MIDI files with no notes");
    for (const auto& l : lines) CHECK(l.find("--exclude-muted") == std::string::npos);
    return 0;
}

int none() {
    Composition c = song(false);
    c.tracks[1].solo = true;  // solo is not read
    CHECK(exporter::mutedPartLines(c, false).empty());
    CHECK(exporter::mutedPartLines(c, true).empty());
    return 0;
}
}  // namespace

MG_TEST_MAIN(mg4195_muted_part_check) {
    int fails = 0;
    fails += inFiles();
    fails += leftOut();
    fails += noHint();
    fails += none();
    if (fails) {
        std::fprintf(stderr, "mg4195_muted_part_check: %d group(s) failed\n", fails);
        return 1;
    }
    std::printf("mg4195_muted_part_check: OK\n");
    return 0;
}
