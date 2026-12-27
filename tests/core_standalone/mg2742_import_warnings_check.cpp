// MG-2742 (backlog.r8_469.ac01..ac03, extends MG-879): planted files for the three import warnings and the core rules.
//   write <dir>  writes lyric.mid, no_eot.mid, defaults_none.mid, defaults_key.mid and defaults_all.mid (used by
//                tests/cli/mg2742/import_warnings.cmake);
//   ac02         a track without End Of Track: the strict reader refuses it (midi.missing_eot), the workspace option keeps
//                its 3 notes with one import.missing_eot naming track 2 and its last tick;
//   ac03         import.defaults_assumed names 3, 1 and 0 defaults for the three defaults files, and the song is the same
//                with the option off.
// Qt-free (mg_core only), offline, synthetic files.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
namespace fs = std::filesystem;

namespace {

midi::RawEvent channel(Tick tick, std::uint8_t status, std::uint8_t a, std::uint8_t b) {
    midi::RawEvent e;
    e.tick = tick;
    e.status = status;
    e.data = {a, b};
    return e;
}
midi::RawEvent meta(Tick tick, std::uint8_t type, std::vector<std::uint8_t> data) {
    midi::RawEvent e;
    e.tick = tick;
    e.status = 0xFF;
    e.metaType = type;
    e.data = std::move(data);
    return e;
}
midi::RawEvent tempo120(Tick t) { return meta(t, 0x51, {0x07, 0xA1, 0x20}); }
midi::RawEvent meter44() { return meta(0, 0x58, {4, 2, 24, 8}); }
midi::RawEvent keyC() { return meta(0, 0x59, {0, 0}); }

// A format 1 file: a conductor track with the given meta events, then one note track of three quarter notes.
midi::SmfFile song(std::vector<midi::RawEvent> conductor, std::vector<midi::RawEvent> extraNoteTrack = {}) {
    midi::SmfFile f;
    f.format = 1;
    f.division = 480;
    midi::RawTrack c;
    c.events = std::move(conductor);
    midi::RawTrack n;
    n.events.push_back(meta(0, 0x03, {'p', 'i', 'a', 'n', 'o'}));
    for (const auto& e : extraNoteTrack) n.events.push_back(e);
    for (int i = 0; i < 3; ++i) {
        n.events.push_back(channel(i * 480, 0x90, static_cast<std::uint8_t>(60 + 2 * i), 90));
        n.events.push_back(channel(i * 480 + 480, 0x80, static_cast<std::uint8_t>(60 + 2 * i), 0));
    }
    f.tracks = {c, n};
    return f;
}

// The bytes of `f` with the End Of Track (delta 0, at the tick of the last note-off) of its last track removed.
std::vector<std::uint8_t> withoutLastEot(const midi::SmfFile& f) {
    std::vector<std::uint8_t> b = midi::writeSmf(f);
    std::size_t at = 0;
    for (std::size_t i = 0; i + 4 <= b.size(); ++i)
        if (b[i] == 'M' && b[i + 1] == 'T' && b[i + 2] == 'r' && b[i + 3] == 'k') at = i;
    if (b.size() < 4 || b[b.size() - 4] != 0x00 || b[b.size() - 3] != 0xFF || b[b.size() - 2] != 0x2F || b[b.size() - 1] != 0x00) return {};
    b.resize(b.size() - 4);
    std::uint32_t len = (std::uint32_t(b[at + 4]) << 24) | (std::uint32_t(b[at + 5]) << 16) | (std::uint32_t(b[at + 6]) << 8) | b[at + 7];
    len -= 4;
    b[at + 4] = static_cast<std::uint8_t>(len >> 24);
    b[at + 5] = static_cast<std::uint8_t>(len >> 16);
    b[at + 6] = static_cast<std::uint8_t>(len >> 8);
    b[at + 7] = static_cast<std::uint8_t>(len);
    return b;
}

bool save(const fs::path& p, const std::vector<std::uint8_t>& b) {
    std::ofstream out(p, std::ios::binary);
    out.write(reinterpret_cast<const char*>(b.data()), static_cast<std::streamsize>(b.size()));
    return static_cast<bool>(out) && !b.empty();
}

std::vector<std::uint8_t> lyricBytes() {
    return midi::writeSmf(song({tempo120(0), meter44(), keyC()}, {meta(0, 0x05, {'l', 'a'})}));
}
std::vector<std::uint8_t> noEotBytes() { return withoutLastEot(song({tempo120(0), meter44(), keyC()})); }
std::vector<std::uint8_t> defaultsNone() { return midi::writeSmf(song({})); }
std::vector<std::uint8_t> defaultsKey() { return midi::writeSmf(song({tempo120(0), meter44()})); }
std::vector<std::uint8_t> defaultsAll() { return midi::writeSmf(song({tempo120(0), meter44(), keyC()})); }

int write(const fs::path& dir) {
    std::error_code ec;
    fs::create_directories(dir, ec);
    CHECK(save(dir / "lyric.mid", lyricBytes()));
    CHECK(save(dir / "no_eot.mid", noEotBytes()));
    CHECK(save(dir / "defaults_none.mid", defaultsNone()));
    CHECK(save(dir / "defaults_key.mid", defaultsKey()));
    CHECK(save(dir / "defaults_all.mid", defaultsAll()));
    return 0;
}

int count(const midi::ImportReport& r, const std::string& code) {
    int n = 0;
    for (const auto& w : r.warnings) n += w.code == code ? 1 : 0;
    return n;
}
std::size_t notes(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

int ac02() {
    const auto bytes = noEotBytes();
    CHECK(!bytes.empty());
    const auto strict = midi::readSmf(bytes);
    CHECK(!strict.ok() && strict.error().code == "midi.missing_eot");
    const auto plain = midi::openSong(bytes, "no_eot.mid");  // every reader but the workspace import
    CHECK(!plain.ok() && plain.error().code == "midi.missing_eot");
    midi::OpenOptions o;
    o.acceptMissingEot = true;
    const auto kept = midi::openSong(bytes, "no_eot.mid", o);
    CHECK(kept.ok());
    CHECK(notes(kept->song) == 3);
    CHECK(count(kept->report, "import.missing_eot") == 1);
    for (const auto& w : kept->report.warnings)
        if (w.code == "import.missing_eot") {
            CHECK(w.track == 1 && w.tick == 1440);
            CHECK(w.message == "track 2 has no End Of Track; its chunk was read to its end at tick 1440");
        }
    // Planted contrast: the same song with End Of Track gives no such warning and the same notes.
    const auto whole = midi::openSong(defaultsAll(), "no_eot.mid", o);
    CHECK(whole.ok() && count(whole->report, "import.missing_eot") == 0 && notes(whole->song) == 3);
    // A chunk cut inside an event stays refused even with the option.
    auto cut = bytes;
    cut.resize(cut.size() - 1);
    std::size_t at = 0;
    for (std::size_t i = 0; i + 4 <= cut.size(); ++i)
        if (cut[i] == 'M' && cut[i + 1] == 'T' && cut[i + 2] == 'r' && cut[i + 3] == 'k') at = i;
    cut[at + 7] = static_cast<std::uint8_t>(cut[at + 7] - 1);
    CHECK(!midi::openSong(cut, "cut.mid", o).ok());
    return 0;
}

std::string defaultsNote(const midi::OpenedSong& s) {
    std::string found;
    int n = 0;
    for (const auto& w : s.report.warnings)
        if (w.code == midi::kDefaultsAssumed) { found = w.message; ++n; }
    return n > 1 ? "more than one" : found;
}

int ac03() {
    midi::OpenOptions on;
    on.noteDefaults = true;
    const auto none = midi::openSong(defaultsNone(), "a.mid", on);
    const auto key = midi::openSong(defaultsKey(), "a.mid", on);
    const auto all = midi::openSong(defaultsAll(), "a.mid", on);
    CHECK(none.ok() && key.ok() && all.ok());
    CHECK(defaultsNote(none.value()) ==
          "the file sets no tempo, time signature and key signature at tick 0; the import assumed 120 qpm, 4/4 and no key");
    CHECK(defaultsNote(key.value()) == "the file sets no key signature at tick 0; the import assumed no key");
    CHECK(defaultsNote(all.value()).empty());
    CHECK(midi::isOpenNote(midi::kDefaultsAssumed));
    // A tempo first set later still counts as absent at tick 0.
    const auto late = midi::openSong(midi::writeSmf(song({tempo120(960), meter44(), keyC()})), "a.mid", on);
    CHECK(late.ok() && defaultsNote(late.value()) == "the file sets no tempo at tick 0; the import assumed 120 qpm");
    // The song is the same with the option off, and off gives no note.
    const auto off = midi::openSong(defaultsNone(), "a.mid");
    CHECK(off.ok() && defaultsNote(off.value()).empty());
    CHECK(notes(off->song) == notes(none->song) && off->song.tracks.size() == none->song.tracks.size());
    CHECK(midi::writeSmf(midi::compositionToSmf(off->song)) == midi::writeSmf(midi::compositionToSmf(none->song)));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2742_import_warnings_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "write" && argc > 2) rc = write(fs::path(argv[2]));
    else if (which == "ac02") rc = ac02();
    else if (which == "ac03") rc = ac03();
    else std::fprintf(stderr, "usage: mg2742_import_warnings_check write DIR|ac02|ac03\n");
    if (rc == 0) std::printf("mg2742_import_warnings_check %s: OK\n", which.c_str());
    return rc;
}
