// MG-1140: writes the synthetic songs of the listen CLI tests (tests/cli/studio/listen/listen_cli.cmake). Planted
// only: no real song, no listening set. Each song is distinct (pitch, length, sections), written through the product
// SMF export, so sections reach the packet as markers.
//   listening_songs_make <dir>   writes s00.mid .. s15.mid and broken.mid (not an SMF)
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "midigenesis/midi/smf.h"
#include "mg_test_main.h"

namespace {

mg::Composition song(int bars, int pitch, bool sections) {
    mg::Composition c;
    c.timeMap.setTempo(0, 120.0);
    mg::Track t;
    t.id = c.allocateId();
    t.name = "lead";
    for (int b = 0; b < bars; ++b)
        for (int q = 0; q < 4; ++q) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = c.timeMap.barToTick(b) + q * c.timeMap.ticksPerBar(b) / 4;
            n.duration = c.timeMap.ticksPerBar(b) / 4;
            n.pitch = pitch + (q * 2 + b) % 7;
            n.velocity = 90;
            t.notes.push_back(n);
        }
    c.tracks.push_back(t);
    if (sections) c.sections = {{"intro", "intro", 0, bars / 4}, {"verse1", "verse", bars / 4, bars - bars / 4}};
    return c;
}

}  // namespace

MG_TEST_MAIN_ARGS(listening_songs_make, int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: listening_songs_make <dir>\n";
        return 2;
    }
    const std::filesystem::path dir(argv[1]);
    std::filesystem::create_directories(dir);
    for (int i = 0; i < 16; ++i) {
        const auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(song(i % 3 == 0 ? 20 : 40, 48 + i, i % 2 == 0)));
        char name[16];
        std::snprintf(name, sizeof name, "s%02d.mid", i);
        std::ofstream(dir / name, std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    }
    std::ofstream(dir / "broken.mid", std::ios::binary) << "not a standard MIDI file";
    std::cout << "listening_songs_make: OK\n";
    return 0;
}
