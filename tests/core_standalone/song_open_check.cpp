// Opening a MIDI file of another program as a song (include/midigenesis/midi/song_open.h). One case per feature; the files are made
// here, event by event. Links only mg_core.
#include "mg_temp_dir.h"
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/text.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/workspace/legacy_import.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::midi;
using Bytes = std::vector<std::uint8_t>;

constexpr Tick kQuarter = 480;

RawEvent text(int type, const std::string& s) {
    RawEvent e;
    e.status = 0xFF;
    e.metaType = static_cast<std::uint8_t>(type);
    e.data.assign(s.begin(), s.end());
    return e;
}
RawEvent channel(Tick tick, int status, std::vector<std::uint8_t> data) {
    RawEvent e;
    e.tick = tick;
    e.status = static_cast<std::uint8_t>(status);
    e.data = std::move(data);
    return e;
}
void addNote(RawTrack& t, int ch, Tick start, Tick length, int pitch) {
    t.events.push_back(channel(start, 0x90 | ch, {static_cast<std::uint8_t>(pitch), 90}));
    t.events.push_back(channel(start + length, 0x80 | ch, {static_cast<std::uint8_t>(pitch), 0}));
}
// One quarter note per pitch, each `length` long.
RawTrack line(const std::string& name, int ch, const std::vector<int>& pitches, int program = -1, Tick length = kQuarter) {
    RawTrack t;
    if (!name.empty()) t.events.push_back(text(0x03, name));
    if (program >= 0) t.events.push_back(channel(0, 0xC0 | ch, {static_cast<std::uint8_t>(program)}));
    for (std::size_t i = 0; i < pitches.size(); ++i) addNote(t, ch, static_cast<Tick>(i) * kQuarter, length, pitches[i]);
    return t;
}
RawTrack chords(const std::string& name, int ch, int lowest) {
    RawTrack t;
    t.events.push_back(text(0x03, name));
    for (int bar = 0; bar < 2; ++bar)
        for (int step : {0, 4, 7}) addNote(t, ch, bar * 4 * kQuarter, 4 * kQuarter, lowest + step);
    return t;
}
Bytes file(std::vector<RawTrack> tracks) {
    SmfFile f;
    f.division = static_cast<int>(kQuarter);
    f.tracks.push_back({});  // the first track of a format 1 file holds no notes
    for (RawTrack& t : tracks) f.tracks.push_back(std::move(t));
    return writeSmf(f);
}

struct Opened {
    Composition song;
    ImportReport report;
};
Opened open(const Bytes& bytes) {
    auto r = openSong(bytes);
    if (!r) {
        std::fprintf(stderr, "not opened: %s\n", r.error().message.c_str());
        return {};
    }
    return {r->song, r->report};
}
TrackRole roleOf(const Composition& c, const std::string& name) {
    for (const Track& t : c.tracks)
        if (t.name == name) return t.role;
    return TrackRole::Percussion;  // no file here has one
}

// MG-2234
int bassRole() {
    const std::vector<int> low = {36, 36, 43, 41, 40, 36};
    const Bytes plain = file({line("Keys low", 0, low), chords("Keys", 1, 60)});
    const Opened r = open(plain);
    CHECK(roleOf(r.song, "Keys low") == TrackRole::Bass);
    CHECK(roleOf(r.song, "Keys") == TrackRole::Piano);
    CHECK(r.report.hasWarning(kBassFromRegister));

    // Only the role differs from the plain reader.
    ImportReport plainReport;
    auto smf = readSmf(plain);
    CHECK(smf);
    auto byProgram = smfToComposition(smf.value(), plainReport);
    CHECK(byProgram);
    CHECK(roleOf(byProgram.value(), "Keys low") == TrackRole::Piano);
    Composition same = r.song;
    for (Track& t : same.tracks)
        if (t.name == "Keys low") t.role = TrackRole::Piano;
    CHECK(projectText(same) == projectText(byProgram.value()));

    // Played legato: an eighth of a quarter note over the next one is one voice, a little more is not.
    CHECK(roleOf(open(file({line("Low", 0, low, -1, kQuarter + kQuarter / 8)})).song, "Low") == TrackRole::Bass);
    CHECK(roleOf(open(file({line("Low", 0, low, -1, kQuarter + kQuarter / 8 + 1)})).song, "Low") == TrackRole::Piano);

    // The middle pitch decides: below C3, not at C3.
    CHECK(roleOf(open(file({line("Low", 0, {47, 47, 47, 72, 72})})).song, "Low") == TrackRole::Bass);
    CHECK(roleOf(open(file({line("Low", 0, {48, 48, 48, 30, 30})})).song, "Low") == TrackRole::Piano);

    // A file with a bass keeps its roles; chords, timpani, effects and drums are never the bass.
    const Opened hasBass = open(file({line("Low", 0, low), line("Real", 1, {50, 52, 53}, 33)}));
    CHECK(roleOf(hasBass.song, "Real") == TrackRole::Bass && roleOf(hasBass.song, "Low") == TrackRole::Piano);
    CHECK(!hasBass.report.hasWarning(kBassFromRegister));
    CHECK(!open(file({chords("Low chords", 0, 36)})).report.hasWarning(kBassFromRegister));
    CHECK(!open(file({line("Timpani", 0, low, 47)})).report.hasWarning(kBassFromRegister));
    CHECK(!open(file({line("Effect", 0, low, 120)})).report.hasWarning(kBassFromRegister));
    CHECK(!open(file({line("Kit", 9, low)})).report.hasWarning(kBassFromRegister));

    // Two low lines: the lower one. A track without a name is called after its role.
    const Opened two = open(file({line("Higher", 0, {45, 45, 45}), line("Lower", 1, {33, 33, 33})}));
    CHECK(roleOf(two.song, "Lower") == TrackRole::Bass && roleOf(two.song, "Higher") == TrackRole::Piano);
    const Opened unnamed = open(file({line("", 0, low)}));
    CHECK(unnamed.song.tracks.size() == 1 && unnamed.song.tracks[0].role == TrackRole::Bass);
    CHECK(unnamed.song.tracks[0].name == roleName(TrackRole::Bass));

    // The import into a song folder follows the same rule and says so.
    const mgtest::ScopedTempDir dir("mg-song-open-");
    CHECK(dir.ok());
    const std::string path = pathToUtf8(dir.path() / "from-the-daw.mid");
    CHECK(writeFileAtomic(path, plain));
    auto legacy = ws::readLegacy(path, ws::LegacyFormat::Midi);
    CHECK(legacy);
    CHECK(roleOf(legacy->envelope.score, "Keys low") == TrackRole::Bass);
    bool said = false;
    for (const std::string& w : legacy->warnings) said = said || w.find("'Keys low'") != std::string::npos;
    CHECK(said);
    return 0;
}

// MG-1657
int title() {
    const auto titleOf = [](const Bytes& bytes, const std::string& path) {
        auto r = openSong(bytes, path);
        return r ? r->song.title : std::string("not opened");
    };
    const auto named = [](int format, const std::string& name) {
        SmfFile f;
        f.format = format;
        f.tracks.push_back(line(name, 0, {60, 62, 64}));
        if (format == 1) f.tracks.push_back(line("Second", 1, {60, 62, 64}));
        return writeSmf(f);
    };
    for (int format : {0, 1}) {
        CHECK(titleOf(named(format, "Night drive"), "C:/songs/take.mid") == "Night drive");
        CHECK(titleOf(named(format, ""), "C:/songs/take.2.mid") == "take.2");
        CHECK(titleOf(named(format, "   "), "take.mid") == "take");
        CHECK(titleOf(named(format, "UNTITLED"), "take.mid") == "take");
        CHECK(titleOf(named(format, ""), "") == "Untitled");
    }
    CHECK(titleOf(named(0, " M\xFC" "de\x01 "), "x.mid") == "M\xC3\xBC" "de");      // Latin-1, a control character, blanks
    CHECK(titleOf(named(0, "M\xC3\xBC" "de"), "x.mid") == "M\xC3\xBC" "de");
    CHECK(titleOf(named(0, std::string(199, 'a') + "\xC3\xBC"), "x.mid") == std::string(199, 'a'));  // not cut inside a letter

    // A song with a Latin-1 track name can be saved and opened again.
    const Opened latin = open(file({line("Fl\xF6te", 0, {60, 62})}));
    CHECK(latin.song.tracks.size() == 1 && latin.song.tracks[0].name == "Fl\xC3\xB6te");
    CHECK(text::isValidUtf8(projectText(latin.song)));

    // The import into a song folder has the same title.
    const mgtest::ScopedTempDir dir("mg-song-title-");
    CHECK(dir.ok());
    const std::string path = pathToUtf8(dir.path() / "take.mid");
    CHECK(writeFileAtomic(path, named(0, "")));
    auto legacy = ws::readLegacy(path, ws::LegacyFormat::Midi);
    CHECK(legacy && legacy->title == "take" && legacy->envelope.score.title == "take");
    auto fromFile = openSongFile(path);
    CHECK(fromFile && fromFile->song.title == "take");
    return 0;
}

// MG-1601. A file with one track that holds exactly `body`.
Bytes rawFile(const Bytes& body) {
    Bytes b = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, 1, 0x01, 0xE0, 'M', 'T', 'r', 'k'};
    for (int shift : {24, 16, 8, 0}) b.push_back(static_cast<std::uint8_t>(body.size() >> shift));
    b.insert(b.end(), body.begin(), body.end());
    return b;
}
bool refusedWith(const Bytes& bytes, const ReadLimits& limits, const std::string& code, const std::string& numbers) {
    auto r = readSmf(bytes, limits);
    if (r) return false;
    std::printf("%s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    return r.error().code == code && isOverLimit(code) && r.error().message.find(numbers) != std::string::npos &&
           r.error().message.find(" at offset ") != std::string::npos;
}

int limits() {
    const Bytes small = file({line("A", 0, {60, 62, 64}), line("B", 1, {60, 62, 64})});
    ReadLimits size, tracks, events;
    size.maxFileBytes = 50;
    tracks.maxTracks = 2;
    events.maxEventsTotal = 5;
    CHECK(refusedWith(small, size, "midi.too_large", ": " + std::to_string(small.size()) + " bytes, limit 50 bytes"));
    CHECK(refusedWith(small, tracks, "midi.too_many_tracks", ": 3 tracks, limit 2 tracks"));
    CHECK(refusedWith(small, events, "midi.too_many_events", ": more than 5 events"));

    // The real limits: a message of 1 MiB and one byte, as a text and as a system message.
    const Bytes length = {0xC0, 0x80, 0x01};  // 1048577
    CHECK(refusedWith(rawFile({0x00, 0xFF, 0x01, length[0], length[1], length[2]}), {}, "midi.meta_too_large", ": 1048577 bytes, limit 1048576 bytes"));
    CHECK(refusedWith(rawFile({0x00, 0xF0, length[0], length[1], length[2]}), {}, "midi.sysex_too_large", ": 1048577 bytes, limit 1048576 bytes"));
    // 4097 events with the longest waiting time between two events.
    Bytes late;
    for (int i = 0; i < 4097; ++i) late.insert(late.end(), {0xFF, 0xFF, 0xFF, 0x7F, 0xC0, 0x00});
    CHECK(refusedWith(rawFile(late), {}, "midi.tick_overflow", " ticks, limit 1099511627776 ticks"));
    CHECK(!isOverLimit("midi.truncated"));

    // A file that is too large is not read; its size comes from the file system.
    const mgtest::ScopedTempDir dir("mg-song-limits-");
    CHECK(dir.ok());
    const std::string path = pathToUtf8(dir.path() / "large.mid");
    CHECK(writeFileAtomic(path, small));
    auto large = readMidiFile(path, 50);
    CHECK(!large && large.error().code == "io.too_large" && isOverLimit(large.error().code));
    CHECK(large.error().message.find(": " + std::to_string(small.size()) + " bytes, limit 50 bytes") != std::string::npos);
    CHECK(readMidiFile(path));

    // 200,000 notes in 16 tracks are read as a song within 60 seconds (a wide bound: build machines are often busy).
    std::vector<RawTrack> many;
    for (int t = 0; t < 16; ++t) {
        std::vector<int> pitches;
        for (int i = 0; i < 12500; ++i) pitches.push_back(48 + (i * 7 + t) % 36);
        many.push_back(line("Track " + std::to_string(t + 1), t, pitches));
    }
    const Bytes big = file(std::move(many));
    const auto start = std::chrono::steady_clock::now();
    auto r = openSong(big, "big.mid");
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    CHECK(r);
    std::size_t notes = 0;
    for (const Track& t : r->song.tracks) notes += t.notes.size();
    std::printf("%zu notes, %zu bytes: %.2f s\n", notes, big.size(), seconds);
    CHECK(notes == 200000);
    CHECK(seconds <= 60.0);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(song_open_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    int failed = 1;
    if (name == "bass_role") failed = bassRole();
    else if (name == "title") failed = title();
    else if (name == "limits") failed = limits();
    else std::fprintf(stderr, "unknown case '%s'\n", name.c_str());
    if (failed == 0) std::printf("song_open_check: %s OK\n", name.c_str());
    return failed;
}
