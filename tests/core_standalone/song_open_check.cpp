// Opening a MIDI file of another program as a song (include/midigenesis/midi/song_open.h). One case per feature; the files are made
// here, event by event. Links only mg_core.
#include "mg_temp_dir.h"
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/arrange/harmony_lane.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/core/text.h"
#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/orchestration/context_compression.h"
#include "midigenesis/theory/theory.h"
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

std::string noteText(const ImportReport& report, const char* code) {
    for (const ImportWarning& w : report.warnings)
        if (w.code == code) return w.message;
    return {};
}

// MG-2234
const std::vector<int> low = {36, 36, 43, 41, 40, 36};
Bytes lowKeys() { return file({line("Keys low", 0, low), chords("Keys", 1, 60)}); }

int bassRole() {
    const Bytes plain = lowKeys();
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
    const Opened equal = open(file({line("First", 0, {40, 33, 45}), line("Second", 1, {40, 40, 40})}));  // the same middle pitch
    CHECK(roleOf(equal.song, "First") == TrackRole::Bass && roleOf(equal.song, "Second") == TrackRole::Piano);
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
    CHECK(refusedWith(small, events, "midi.too_many_events", ": at least 6 events, limit 5 events"));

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

// MG-1604
std::vector<std::size_t> trackHeaders(const Bytes& b) {
    std::vector<std::size_t> at;
    for (std::size_t i = 0; i + 4 <= b.size(); ++i)
        if (b[i] == 'M' && b[i + 1] == 'T' && b[i + 2] == 'r' && b[i + 3] == 'k') at.push_back(i);
    return at;
}
std::vector<int> pitchesOf(const Composition& c) {
    std::vector<int> all;
    for (const Track& t : c.tracks)
        for (const Note& n : t.notes) all.push_back(n.pitch);
    return all;
}
// `bytes` is refused by the plain reader and opens in the lenient mode with exactly these notes and losses (code and count, in any order).
bool rescues(const char* what, const Bytes& bytes, const std::vector<int>& pitches, std::vector<std::pair<std::string, std::size_t>> losses,
             bool strictRefuses = true) {
    std::printf("%s\n", what);
    auto strict = openSong(bytes);
    auto r = openSong(bytes, {}, {true});
    if (!r) {
        std::fprintf(stderr, "  not opened: %s\n", r.error().message.c_str());
        return false;
    }
    std::vector<std::pair<std::string, std::size_t>> found;
    for (const SmfLoss& loss : r->losses) {
        std::printf("  %s %zu at %zu: %s\n", loss.code.c_str(), loss.count, loss.offset, loss.message.c_str());
        found.emplace_back(loss.code, loss.count);
    }
    std::sort(found.begin(), found.end());
    std::sort(losses.begin(), losses.end());
    return (!strict) == strictRefuses && (!strict || strict->losses.empty()) && pitchesOf(r->song) == pitches && found == losses;
}
bool refusedAlike(const Bytes& bytes) {
    auto strict = openSong(bytes);
    auto lenient = openSong(bytes, {}, {true});
    return !strict && !lenient && strict.error().code == lenient.error().code && strict.error().message == lenient.error().message;
}

int lenient() {
    const Bytes good = file({line("A", 0, {60, 62, 64}), line("B", 1, {72, 74})});
    const std::vector<int> all = {60, 62, 64, 72, 74};
    const std::vector<std::size_t> headers = trackHeaders(good);
    CHECK(headers.size() == 3 && good[headers[1] + 7] + std::size_t{8} + headers[1] == headers[2] && good[11] == 3);
    CHECK(rescues("undamaged", good, all, {}, false));
    CHECK(projectText(openSong(good)->song) == projectText(openSong(good, {}, {true})->song));

    // A wrong length: too short, too long, far too long, and one that spans the next track.
    const std::size_t lengthAt = headers[1] + 7, lastTrack = good.size() - headers[2];
    for (const std::size_t length : {good[lengthAt] - std::size_t{3}, good[lengthAt] + std::size_t{5}, good[lengthAt] + lastTrack}) {
        Bytes b = good;
        CHECK(length < 256);
        b[lengthAt] = static_cast<std::uint8_t>(length);
        CHECK(rescues("wrong length", b, all, {{"midi.chunk_length_wrong", 1}}));
    }
    Bytes b = good;
    b[headers[1] + 4] = 0x7F;
    CHECK(rescues("huge length", b, all, {{"midi.chunk_length_wrong", 1}}));

    // The file ends inside the last note-off: two bytes and the end mark (4 bytes) are gone, three bytes of the note-off are left.
    b = good;
    b.resize(good.size() - 6);
    CHECK(rescues("cut file", b, all, {{"midi.chunk_length_wrong", 1}, {"midi.track_cut", 3}, {"midi.open_note_closed", 1}}));
    // Two notes are still open when the track breaks off; they end at its last event.
    const Bytes note = {0x00, 0x90, 60, 90, 0x83, 0x60, 0x80, 60, 0};  // a quarter note (480 ticks)
    b = note;
    b.insert(b.end(), {0x00, 0x90, 64, 90, 0x83, 0x60, 0x90, 67, 90, 0x83, 0x60});
    b = rawFile(b);
    CHECK(rescues("open notes", b, {60, 64, 67}, {{"midi.track_cut", 2}, {"midi.open_note_closed", 2}}));
    auto open = openSong(b, {}, {true});
    CHECK(open->report.danglingNoteOns == 2 && open->report.hasWarning("import.dangling_note_on"));
    CHECK(open->song.tracks.size() == 1 && open->song.tracks[0].notes[1].end() == 2 * kQuarter);

    // A text or system message longer than the rest of the track is damage, also when its length would be over the limit of 1 MiB.
    b = note;
    b.insert(b.end(), {0x00, 0xFF, 0x01, 0xC0, 0x80, 0x01});
    CHECK(rescues("broken text", rawFile(b), {60}, {{"midi.track_cut", 6}}));
    b = note;
    b.insert(b.end(), {0x00, 0xF0, 0xC0, 0x80, 0x01});
    CHECK(rescues("broken system message", rawFile(b), {60}, {{"midi.track_cut", 5}}));

    CHECK(rescues("no end mark", rawFile(note), {60}, {{"midi.track_end_missing", 1}}));
    b = note;
    b.insert(b.end(), {0x00, 0xFF, 0x2F, 0x00, 1, 2, 3});
    CHECK(rescues("bytes after the end mark", rawFile(b), {60}, {{"midi.bytes_skipped", 3}}, false));
    CHECK(noteText(openSong(rawFile(b))->report, kBytesLeftOut).find("3 bytes") == 0);
    CHECK(noteText(openSong(rawFile(b), {}, {true})->report, kBytesLeftOut).empty());

    // The header: too few tracks, too many, a wrong length.
    b = good;
    b[11] = 2;
    CHECK(rescues("too few tracks named", b, all, {{"midi.track_count_wrong", 1}}, false));
    CHECK(pitchesOf(openSong(b)->song) == std::vector<int>({60, 62, 64}));
    CHECK(noteText(openSong(b)->report, kTracksLeftOut).find("the file has 1 more track ") == 0);
    CHECK(noteText(openSong(b, {}, {true})->report, kTracksLeftOut).empty() && noteText(openSong(good)->report, kTracksLeftOut).empty());
    b[11] = 5;
    CHECK(rescues("too many tracks named", b, all, {{"midi.track_count_wrong", 2}}));
    b = good;
    b[9] = 0;  // format 0 has one track
    CHECK(rescues("wrong format", b, all, {{"midi.format_wrong", 1}}));
    b[11] = 1;
    CHECK(rescues("wrong format and one track named", b, all, {{"midi.format_wrong", 1}, {"midi.track_count_wrong", 2}}, false));
    for (const std::uint8_t length : {std::uint8_t{0}, std::uint8_t{9}}) {
        b = good;
        b[7] = length;
        CHECK(rescues("header length", b, all, {{"midi.header_length_wrong", 1}}));
    }

    // Bytes between two tracks are skipped and counted; a chunk of another kind is no loss.
    b = good;
    b.insert(b.begin() + static_cast<std::ptrdiff_t>(headers[2]), {0, 1, 2, 3, 4});
    CHECK(rescues("bytes between tracks", b, all, {{"midi.bytes_skipped", 5}}));
    b = good;
    b.insert(b.begin() + static_cast<std::ptrdiff_t>(headers[2]), {'X', 'F', 'I', 'H', 0, 0, 0, 2, 7, 7});
    CHECK(rescues("another chunk", b, all, {}, false));

    // A track that cannot be read from its first event: the other one is kept.
    b = good;
    b[headers[1] + 9] = 0xF5;
    CHECK(rescues("broken track", b, {72, 74}, {{"midi.track_cut", good[lengthAt]}}));

    // Still refused, with the same error: limits, other kinds of file, nothing to read.
    for (const Bytes& start : {Bytes{0x00, 0xFF, 0x01, 0xC0, 0x80, 0x01}, Bytes{0x00, 0xF0, 0xC0, 0x80, 0x01}}) {
        b = note;
        b.insert(b.end(), start.begin(), start.end());
        b.insert(b.end(), 1048577, 'x');  // the whole message is there
        b.insert(b.end(), {0x00, 0xFF, 0x2F, 0x00});
        CHECK(refusedAlike(rawFile(b)) && isOverLimit(openSong(rawFile(b), {}, {true}).error().code));
    }
    CHECK(refusedAlike(rawFile({0x00, 0xF5, 0x00})));
    CHECK(refusedAlike({'n', 'o', 't', ' ', 'm', 'i', 'd', 'i'}));
    b = good;
    b[9] = 2;  // format
    CHECK(refusedAlike(b));
    b = good;
    b[12] = b[13] = 0;  // time division
    CHECK(refusedAlike(b));
    ReadLimits two, few;
    two.maxTracks = 2;
    few.maxEventsTotal = 5;
    b = good;
    b[11] = 2;  // the header is within the limit, the tracks found are not
    CHECK(readSmf(b, two));
    auto refused = readSmfLenient(b, two);
    CHECK(!refused && refused.error().code == "midi.too_many_tracks");
    refused = readSmfLenient(good, few);
    CHECK(!refused && refused.error().code == "midi.too_many_events");

    // The import into a song folder lists the losses, and is refused without the option.
    const mgtest::ScopedTempDir dir("mg-song-lenient-");
    CHECK(dir.ok());
    const std::string path = pathToUtf8(dir.path() / "damaged.mid");
    b = good;
    b.resize(good.size() - 6);
    CHECK(writeFileAtomic(path, b));
    CHECK(!ws::readLegacy(path, ws::LegacyFormat::Midi));
    auto legacy = ws::readLegacy(path, ws::LegacyFormat::Midi, 1, gen::EngineMode::Default, gen::EngineFamily::Declared, {true});
    CHECK(legacy && legacy->dropped.size() == 3);
    CHECK(std::any_of(legacy->dropped.begin(), legacy->dropped.end(), [](const ws::DroppedItem& d) { return d.where == "midi.open_note_closed"; }));
    return 0;
}

// MG-1602. Three parts of 8 bars (A B A), one chord per bar; a pad, a bass, a lead that plays only in B and drums that play only in A.
constexpr Tick kBar = 4 * kQuarter;
const std::vector<std::string> kPartA = {"C", "Am", "F", "G", "C", "Am", "F", "G"}, kPartB = {"Dm", "G", "Em", "Am", "Dm", "G", "Em", "Am"};

void addChordAt(RawTrack& t, int ch, Tick start, Tick length, const std::string& symbol) {
    const auto chord = theory::parseChordSymbol(symbol);
    for (int pitch : theory::realizeChord(chord.value(), 60)) addNote(t, ch, start, length, pitch);
}
std::vector<RawTrack> threeParts() {
    RawTrack pad, bass, lead, drums;
    pad.events = {text(0x03, "Pad")};
    bass.events = {text(0x03, "Bass"), channel(0, 0xC1, {33})};
    lead.events = {text(0x03, "Lead"), channel(0, 0xC2, {81})};
    drums.events = {text(0x03, "Drums")};
    int bar = 0;
    for (const auto* part : {&kPartA, &kPartB, &kPartA})
        for (const std::string& symbol : *part) {
            const bool inB = part == &kPartB;
            const auto chord = theory::parseChordSymbol(symbol);
            const std::vector<int> tones = chord->pitchClasses();
            addChordAt(pad, 0, bar * kBar, kBar, symbol);
            if (inB) addNote(bass, 1, bar * kBar, kBar, 36 + chord->root);
            for (int beat = 0; beat < 4; ++beat) {
                const Tick at = bar * kBar + beat * kQuarter;
                if (inB) addNote(lead, 2, at, kQuarter, 72 + tones[static_cast<std::size_t>(beat % 3)]);
                else addNote(bass, 1, at, kQuarter, 36 + chord->root);
                if (!inB) addNote(drums, 9, at, kQuarter, 37);  // C sharp, in none of the chords
            }
            ++bar;
        }
    return {pad, bass, lead, drums};
}

int estimate() {
    const Bytes plain = file(threeParts());
    const OpenOptions guess{false, true};
    auto asked = openSong(plain, {}, guess);
    CHECK(asked);
    const Composition& song = asked->song;
    for (const Section& s : song.sections) std::printf("%s bar %d, %d bars\n", s.label.c_str(), s.startBar + 1, s.bars);
    CHECK(song.sections.size() == 3);
    for (std::size_t i = 0; i < 3; ++i) CHECK(song.sections[i].startBar == static_cast<int>(i) * 8 && song.sections[i].bars == 8);
    CHECK(song.sections[0].label == "A1" && song.sections[1].label == "B1" && song.sections[2].label == "A2");
    CHECK(song.chords.size() == 24);
    for (std::size_t bar = 0; bar < 24; ++bar) {
        const ChordEvent& c = song.chords[bar];
        const std::string& expected = (bar / 8 == 1 ? kPartB : kPartA)[bar % 8];
        std::printf("bar %zu: %s, expected %s\n", bar + 1, c.symbol.c_str(), expected.c_str());
        CHECK(c.symbol == expected && c.estimated && c.roman.empty() && c.start == static_cast<Tick>(bar) * kBar && c.duration == kBar);
        CHECK(c.root == theory::parseChordSymbol(expected)->root);
    }
    CHECK(asked->report.hasWarning(kSectionsEstimated) && asked->report.hasWarning(kChordsEstimated));
    CHECK(projectText(openSong(plain, {}, guess)->song) == projectText(song));

    // Without asking: no sections, no chords, no mark in the saved song. Asking adds nothing else.
    const Composition before = openSong(plain)->song;
    CHECK(noteText(openSong(plain)->report, kNotEstimated).empty() && noteText(asked->report, kNotEstimated).empty());
    CHECK(before.sections.empty() && before.chords.empty() && projectText(before).find("estimated") == std::string::npos);
    Composition stripped = song;
    stripped.sections.clear();
    stripped.chords.clear();
    CHECK(projectText(stripped) == projectText(before));

    // Markers stay the sections; only the chords are estimated.
    SmfFile marked;
    marked.division = static_cast<int>(kQuarter);
    marked.tracks.push_back({});
    marked.tracks[0].events = {text(0x06, "Verse")};
    for (RawTrack& t : threeParts()) marked.tracks.push_back(std::move(t));
    const Bytes withMarker = writeSmf(marked);
    const Composition own = openSong(withMarker)->song, both = openSong(withMarker, {}, guess)->song;
    CHECK(own.sections.size() == 1 && own.sections[0].label == "Verse" && both.sections == own.sections && both.chords.size() == 24);
    CHECK(noteText(openSong(withMarker, {}, guess)->report, kNotEstimated) == "no sections estimated: the file names its own sections");

    // The same music all along; a short song; a change inside a bar; a bar with one pitch; a very long song.
    const auto padFile = [&](int bars, const std::string& symbol) {
        RawTrack pad;
        for (int bar = 0; bar < bars; ++bar) addChordAt(pad, 0, bar * kBar, kBar, symbol);
        return openSong(file({pad}), {}, guess)->song;
    };
    const Composition same = padFile(16, "C");
    CHECK(same.sections.size() == 2 && same.sections[0].label == "A1" && same.sections[1].label == "A2" && same.sections[1].startBar == 8);
    CHECK(same.chords.size() == 1 && same.chords[0].duration == 16 * kBar);
    CHECK(padFile(4, "C").sections.size() == 1);
    RawTrack halves;
    addChordAt(halves, 0, 0, kBar / 2, "C");
    addChordAt(halves, 0, kBar / 2, kBar / 2, "F");
    addNote(halves, 0, kBar, kBar, 60);
    const Composition two = openSong(file({halves}), {}, guess)->song;
    CHECK(two.chords.size() == 2 && two.chords[0].symbol == "C" && two.chords[1].symbol == "F" && two.chords[1].start == kBar / 2 && two.chords[1].duration == kBar / 2);
    RawTrack late;
    addChordAt(late, 0, 0, kBar, "C");
    addNote(late, 0, 1024 * kBar, kQuarter, 60);
    const auto tooLong = openSong(file({late}), {}, guess);
    CHECK(tooLong->song.sections.empty() && tooLong->song.chords.empty());
    CHECK(noteText(tooLong->report, kNotEstimated).find("the song has 1025 bars") != std::string::npos);
    const auto onePitch = openSong(file({line("One", 0, {60, 60, 60, 60})}), {}, guess);
    CHECK(onePitch->song.chords.empty() && noteText(onePitch->report, kNotEstimated) == "no chords estimated: no chord fits the notes");

    // The mark is saved, shown, and goes when the person sets the symbol, also to the same one.
    auto reopened = compositionFromJson(toJson(song));
    CHECK(reopened && reopened->chords == song.chords);
    CHECK(arrange::buildHarmonyLane(song).chords[0].description.find(", estimated") != std::string::npos);
    Composition set = song;
    CHECK(edit::setChordSymbol(set, 1, "Dm") && !set.chords[1].estimated && set.chords[0].estimated);
    arrange::HarmonyEdit confirm;
    confirm.ref = arrange::chordRef(song, 0).value();
    confirm.symbol = "C";
    auto confirmed = arrange::previewHarmonyEdit(song, confirm);
    CHECK(confirmed && !confirmed->result.chords[0].estimated && confirmed->result.chords[0].symbol == "C");
    confirm.ref = arrange::chordRef(confirmed->result, 0).value();
    auto again = arrange::previewHarmonyEdit(confirmed->result, confirm);
    CHECK(!again && again.error().code == "harmony.no_change");

    // What the AI reads names the guess, for a phrase and for a role; a chord of the person has no mark.
    ai::MockProvider model({R"({"notes":[{"start":0,"duration":480,"pitch":72,"velocity":90}]})"});
    Composition asking = set;
    CHECK(ai::generatePhraseWithModel(model, asking, asking.tracks[0].id, {0, 0, 0, 3, asking.tracks[0].role, "pad"}, "contour_wave", 1));
    CHECK(model.lastUser().find("chords: C (estimated) Dm F (estimated) ") != std::string::npos);
    orch::Snapshot read;
    read.project.score = set;
    read.timeline.totalBars = 24;
    const std::string context = orch::compressContext(read, {}).text;
    CHECK(context.find("\"C (estimated)\"") != std::string::npos && context.find("\"Dm\"") != std::string::npos);

    // A guess that a variation copies to another bar is still a guess, and a copied chord of the person is none.
    for (const int bar : {1, 2}) {
        Composition varied = set;
        RandomStream rng(1);
        CHECK(evo::applyMutation(varied, "harmony.repeat_previous", {0, bar, 1}, rng));
        const auto at = static_cast<std::size_t>(bar);
        CHECK(varied.chords[at].symbol == set.chords[at - 1].symbol && varied.chords[at].estimated == (bar == 1));
    }

    // The import into a song folder: on request, and it says so.
    const mgtest::ScopedTempDir dir("mg-song-estimate-");
    CHECK(dir.ok());
    const std::string path = pathToUtf8(dir.path() / "parts.mid");
    CHECK(writeFileAtomic(path, plain));
    auto legacy = ws::readLegacy(path, ws::LegacyFormat::Midi, 1, gen::EngineMode::Default, gen::EngineFamily::Declared, guess);
    CHECK(legacy && legacy->envelope.score.sections.size() == 3 && legacy->envelope.score.chords.size() == 24);
    CHECK(std::any_of(legacy->warnings.begin(), legacy->warnings.end(), [](const std::string& w) { return w.find("chords estimated from the notes: 24") != std::string::npos; }));
    return 0;
}

// MG-3525. Three small files, each past one limit of the reader: no way to open a file returns a song.
int refusals() {
    Bytes late;  // 4097 times the longest wait between two events passes 2^40 ticks
    for (int i = 0; i < 4097; ++i) late.insert(late.end(), {0xFF, 0xFF, 0xFF, 0x7F, 0xC0, 0x00});
    const std::pair<std::string, Bytes> files[] = {{"midi.tick_overflow", rawFile(late)},
                                                   {"midi.meta_too_large", rawFile({0x00, 0xFF, 0x01, 0xC0, 0x80, 0x01})},  // 1048577 bytes of text
                                                   {"midi.sysex_too_large", rawFile({0x00, 0xF0, 0xC0, 0x80, 0x01})}};
    const mgtest::ScopedTempDir dir("mg-song-refused-");
    CHECK(dir.ok());
    for (const auto& [code, bytes] : files) {
        std::printf("%s: %zu bytes\n", code.c_str(), bytes.size());
        CHECK(bytes.size() <= 32 * 1024);
        const auto plain = openSong(bytes), lenient = openSong(bytes, {}, {true, false});
        CHECK(!plain && plain.error().code == code);
        CHECK(!lenient && lenient.error().code == code);
        const std::string path = pathToUtf8(dir.path() / "refused.mid");
        CHECK(writeFileAtomic(path, bytes));
        const auto imported = ws::readLegacy(path, ws::LegacyFormat::Midi);
        // The import into a song folder refuses as every legacy read does (MG-333 plan: ws.import.read, the reader's code and
        // message passed on in front of the message).
        CHECK(!imported && imported.error().code == "ws.import.read" && imported.error().message.rfind(code + ": ", 0) == 0);
    }
    return 0;
}

// MG-1604: three of five notes say how fast the key was let go; the note-off without a note does not count.
int releaseNamed() {
    const auto song = [](const std::vector<std::uint8_t>& releases) {
        Bytes b;
        for (std::size_t i = 0; i < releases.size(); ++i)
            for (const int v : {0x00, 0x90, 60 + static_cast<int>(i), 90, 0x83, 0x60, 0x80, 60 + static_cast<int>(i), static_cast<int>(releases[i])})
                b.push_back(static_cast<std::uint8_t>(v));
        b.insert(b.end(), {0x00, 0x90, 80, 90, 0x83, 0x60, 0x90, 80, 0, 0x00, 0x80, 81, 33, 0x00, 0xFF, 0x2F, 0x00});
        return rawFile(b);
    };
    const Bytes with = song({30, 64, 127, 0, 1}), without = song({0, 64, 64, 0, 64}), one = song({0, 64, 65, 0, 64});
    for (const bool lenient : {false, true}) {
        const auto r = openSong(with, {}, {lenient, false}), plain = openSong(without, {}, {lenient, false});
        CHECK(r && plain);
        CHECK(noteText(r->report, kReleaseVelocity) == "release velocity (how fast a key is let go) of 3 notes not kept");
        CHECK(std::count_if(r->report.warnings.begin(), r->report.warnings.end(), [](const ImportWarning& w) { return w.code == kReleaseVelocity; }) == 1);
        CHECK(noteText(plain->report, kReleaseVelocity).empty() && projectText(r->song) == projectText(plain->song));
    }
    CHECK(noteText(openSong(one)->report, kReleaseVelocity).find("of 1 note not kept") != std::string::npos);
    auto file = readSmf(with);
    CHECK(file);
    ImportReport scoring;  // the plain reader of the scoring tools counts, and warns as before
    CHECK(smfToComposition(file.value(), scoring) && scoring.releaseVelocities == 3 && !scoring.hasWarning(kReleaseVelocity));

    const mgtest::ScopedTempDir dir("mg-song-release-");
    CHECK(dir.ok());
    const std::string path = pathToUtf8(dir.path() / "release.mid");
    CHECK(writeFileAtomic(path, with));
    const auto read = ws::readLegacy(path, ws::LegacyFormat::Midi);
    CHECK(read);
    CHECK(std::count_if(read->dropped.begin(), read->dropped.end(), [](const auto& d) { return d.where == "midi.release_velocity"; }) == 1);
    for (const std::string& w : read->warnings) CHECK(w.find("release") == std::string::npos);
    return 0;
}

// MG-4264: the tracks that the header does not name. A file of `tracks`; its header names `named` of them.
Bytes shortHeader(std::vector<RawTrack> tracks, int named) {
    SmfFile f;
    f.division = static_cast<int>(kQuarter);
    f.tracks = std::move(tracks);
    Bytes b = writeSmf(f);
    b[10] = static_cast<std::uint8_t>(named >> 8);
    b[11] = static_cast<std::uint8_t>(named & 0xFF);
    return b;
}
// The song of cli.small_messages: a track with tempo, metre and key, a line, a track KEYS and one without a name.
Bytes leftOutSong(int named) {
    RawTrack plan;
    plan.events = {text(0x51, {'\x07', '\xA1', '\x20'}), text(0x58, {'\x04', '\x02', '\x18', '\x08'}), text(0x59, {'\0', '\0'})};
    return shortHeader({plan, line("LEAD", 0, {72, 74, 76, 77}, 80), line("KEYS", 1, {60, 62, 64, 65}, 0), line("", 2, {48, 48, 43, 43}, 33)}, named);
}
int leftOut() {
    auto whole = readSmf(leftOutSong(4)), two = readSmf(leftOutSong(2));
    CHECK(whole && whole->tracksLeftOut == 0 && whole->leftOut.empty() && leftOutTracksText(whole.value()).empty());
    CHECK(two && two->tracksLeftOut == 2);
    CHECK(leftOutTracksText(two.value()) == "the file has 2 more tracks than its header names, not imported: \"KEYS\" (track 3), track 4");
    CHECK(noteText(openSong(leftOutSong(2))->report, kTracksLeftOut) == leftOutTracksText(two.value()) + "; midigenesis_ws import --lenient reads all tracks");

    // Damage: a wrong byte after the name, a file that ends in the track, a track of which only the head is there.
    const RawTrack first = line("A", 0, {60});
    const auto textOf = [](const Bytes& b) {
        auto f = readSmf(b);
        return f ? leftOutTracksText(f.value()) : f.error().message;
    };
    Bytes b = shortHeader({first, line("B", 1, {62}), line("C", 2, {64})}, 1);
    const std::vector<std::size_t> headers = trackHeaders(b);
    CHECK(headers.size() == 3);
    const std::string both = "the file has 2 more tracks than its header names, not imported: \"B\" (track 2), ";
    Bytes broken = b;
    broken[headers[1] + 8 + 5 + 1] = 0xF5;  // the event after the name
    CHECK(textOf(broken) == both + "\"C\" (track 3)");
    broken = b;
    broken.resize(b.size() - 6);
    CHECK(textOf(broken) == both + "\"C\" (track 3)");
    broken.resize(headers[2] + 8);
    CHECK(textOf(broken) == both + "track 3");

    // A name in the letters of an older program, one with a line break, one that is too long.
    CHECK(textOf(shortHeader({first, line("Bl\xE4ser", 1, {62})}, 1)).find("\"Bl\xC3\xA4ser\" (track 2)") != std::string::npos);
    CHECK(textOf(shortHeader({first, line("two\nlines", 1, {62})}, 1)).find("\"two lines\" (track 2)") != std::string::npos);
    CHECK(textOf(shortHeader({first, line(std::string(1000, 'x'), 1, {62})}, 1)).find("\"" + std::string(128, 'x') + "\" (track 2)") != std::string::npos);

    // 300 tracks: 256 are named.
    std::vector<RawTrack> many(301, first);
    auto f = readSmf(shortHeader(many, 1));
    CHECK(f && f->tracksLeftOut == 300 && f->leftOut.size() == 256 && f->leftOut.back().number == 257);
    const std::string all = leftOutTracksText(f.value());
    CHECK(all.size() > 12 && all.substr(all.size() - 12) == " and 44 more");
    return 0;
}
// MG-1606: a format 0 file of one track "Song": channel 1 piano (instrument 1), channel 2 bass (instrument 34), channel 10
// drums, one note a bar for 16 bars. `later` (0-based program, -1 none) is a program change of channel 1 at bar 9;
// `early` (-1 none) one at tick 100, before the first note of channel 1 at tick 480.
Bytes format0Song(int later, int early, int format = 0) {
    RawTrack t;
    t.events.push_back(text(0x03, "Song"));
    t.events.push_back(channel(0, 0xC0, {0}));
    t.events.push_back(channel(0, 0xC1, {33}));
    if (early >= 0) t.events.push_back(channel(100, 0xC0, {static_cast<std::uint8_t>(early)}));
    if (later >= 0) t.events.push_back(channel(8 * 4 * kQuarter, 0xC0, {static_cast<std::uint8_t>(later)}));
    for (int bar = 0; bar < 16; ++bar) {
        const Tick at = bar * 4 * kQuarter;
        addNote(t, 0, at + kQuarter, 2 * kQuarter, 60 + bar % 5);
        addNote(t, 1, at, 4 * kQuarter - 10, 36 + bar % 3);
        addNote(t, 9, at, kQuarter / 2, 36);
    }
    std::stable_sort(t.events.begin(), t.events.end(), [](const RawEvent& a, const RawEvent& b) { return a.tick < b.tick; });
    SmfFile f;
    f.format = format;
    f.division = static_cast<int>(kQuarter);
    if (format != 0) f.tracks.push_back({});
    f.tracks.push_back(std::move(t));
    return writeSmf(f);
}
int changes(const ImportReport& r) {
    return static_cast<int>(std::count_if(r.warnings.begin(), r.warnings.end(), [](const ImportWarning& w) { return w.code == kChannelInstrumentChange; }));
}
int format0Split() {
    const Bytes plain = format0Song(-1, -1);
    const Opened r = open(plain);
    // One part per channel, named after the file track, with the role of its channel and first instrument.
    CHECK(r.song.tracks.size() == 3);
    const std::vector<std::pair<std::string, TrackRole>> want = {{"Song ch1", TrackRole::Piano}, {"Song ch2", TrackRole::Bass}, {"Song ch10", TrackRole::Drums}};
    for (std::size_t i = 0; i < want.size(); ++i) {
        CHECK(r.song.tracks[i].name == want[i].first);
        CHECK(r.song.tracks[i].role == want[i].second);
        CHECK(r.song.tracks[i].sourceChannel == (i == 0 ? 0 : i == 1 ? 1 : 9));
    }
    // Every written note is in exactly one part, unchanged.
    auto smf = readSmf(plain);
    CHECK(smf && smf->format == 0 && smf->tracks.size() == 1);
    int written = 0;
    for (const RawEvent& e : smf->tracks[0].events) {
        if ((e.status & 0xF0) != 0x90 || e.data[1] == 0) continue;
        ++written;
        Tick end = -1;
        for (const RawEvent& o : smf->tracks[0].events)
            if (o.tick > e.tick && (o.status & 0xF0) == 0x80 && (o.status & 0x0F) == (e.status & 0x0F) && o.data[0] == e.data[0]) { end = o.tick; break; }
        int found = 0;
        for (const Track& t : r.song.tracks)
            for (const Note& n : t.notes)
                if (t.sourceChannel == (e.status & 0x0F) && n.start == e.tick && n.pitch == e.data[0] && n.start + n.duration == end) ++found;
        CHECK(found == 1);
    }
    std::size_t notes = 0;
    for (const Track& t : r.song.tracks) notes += t.notes.size();
    CHECK(written == 48 && notes == 48);
    CHECK(changes(r.report) == 0);

    // A change of channel 1 at bar 9, after its first note: one warning with its place, and the part keeps every note.
    const Opened changed = open(format0Song(48, -1));
    CHECK(changes(changed.report) == 1);
    for (const ImportWarning& w : changed.report.warnings)
        if (w.code == kChannelInstrumentChange) {
            CHECK(w.track == 0 && w.tick == 8 * 4 * kQuarter && w.value == "instrument 1 -> 49");
            CHECK(w.message == "channel 1 changes instrument; its notes stay in one part");
            CHECK(describeImportWarning(w) == "import.channel_instrument_change at track 1 tick 15360: value instrument 1 -> 49; channel 1 changes instrument; its notes stay in one part");
        }
    CHECK(changed.song.tracks.size() == 3 && changed.song.tracks[0].notes.size() == 16 && changed.song.tracks[0].program == 0);
    // The song is the one of before: the change stays a control of the part, and nothing new is stored.
    const auto pc = std::find_if(changed.song.tracks[0].controls.begin(), changed.song.tracks[0].controls.end(),
                                 [](const ControlEvent& c) { return c.type == ControlType::ProgramChange; });
    CHECK(pc != changed.song.tracks[0].controls.end() && pc->tick == 8 * 4 * kQuarter && pc->a == 48);
    CHECK(projectText(changed.song).find("instrument_change") == std::string::npos);
    ImportReport plainReader;
    auto changedSmf = readSmf(format0Song(48, -1));
    CHECK(changedSmf);
    auto byReader = smfToComposition(changedSmf.value(), plainReader);
    CHECK(byReader && byReader.value().tracks.size() == changed.song.tracks.size());
    // The opened song has the reader's notes and controls part for part (names and roles are the opener's own).
    for (std::size_t i = 0; i < changed.song.tracks.size(); ++i) {
        const Track &a = byReader.value().tracks[i], &b = changed.song.tracks[i];
        CHECK(a.notes.size() == b.notes.size() && a.controls.size() == b.controls.size() && a.program == b.program);
        for (std::size_t k = 0; k < a.notes.size(); ++k)
            CHECK(a.notes[k].start == b.notes[k].start && a.notes[k].duration == b.notes[k].duration && a.notes[k].pitch == b.notes[k].pitch &&
                  a.notes[k].velocity == b.notes[k].velocity);
    }

    // A change before the first note sets the instrument; a change back to the instrument it has is no change.
    CHECK(changes(open(format0Song(-1, 5)).report) == 0);
    CHECK(changes(open(format0Song(5, 5)).report) == 0);
    CHECK(changes(open(format0Song(7, 5)).report) == 1);
    // A format 1 file whose track changes instrument mid-song: the same warning.
    const Opened one = open(format0Song(48, -1, 1));
    CHECK(changes(one.report) == 1);
    for (const ImportWarning& w : one.report.warnings)
        if (w.code == kChannelInstrumentChange) CHECK(w.track == 1);

    // Two changes on one channel give two warnings; a drum kit change on channel 10 is told the same way; a channel with
    // only controllers has no first note and gives none.
    RawTrack t;
    t.events.push_back(text(0x03, "Many"));
    t.events.push_back(channel(0, 0xC0, {0}));
    for (const int bar : {4, 8}) t.events.push_back(channel(bar * 4 * kQuarter, 0xC0, {static_cast<std::uint8_t>(bar * 2)}));
    t.events.push_back(channel(8 * 4 * kQuarter, 0xC9, {25}));
    t.events.push_back(channel(0, 0xB3, {7, 100}));
    t.events.push_back(channel(2 * 4 * kQuarter, 0xC3, {40}));
    for (int bar = 0; bar < 12; ++bar) {
        addNote(t, 0, bar * 4 * kQuarter + kQuarter, kQuarter, 60);
        addNote(t, 9, bar * 4 * kQuarter, kQuarter / 2, 36);
    }
    std::stable_sort(t.events.begin(), t.events.end(), [](const RawEvent& a, const RawEvent& b) { return a.tick < b.tick; });
    SmfFile many;
    many.format = 0;
    many.division = static_cast<int>(kQuarter);
    many.tracks.push_back(std::move(t));
    const Opened edges = open(writeSmf(many));
    std::vector<std::string> told;
    for (const ImportWarning& w : edges.report.warnings)
        if (w.code == kChannelInstrumentChange) told.push_back(w.message + " | " + std::to_string(w.tick) + " | " + w.value);
    CHECK(told.size() == 3);
    CHECK(told[0] == "channel 1 changes instrument; its notes stay in one part | 7680 | instrument 1 -> 9");
    CHECK(told[1] == "channel 1 changes instrument; its notes stay in one part | 15360 | instrument 9 -> 17");
    CHECK(told[2] == "channel 10 changes instrument; its notes stay in one part | 15360 | instrument 1 -> 26");

    // The import of the workspace gives one line with its place, not a summed count.
    const mgtest::ScopedTempDir dir("mg-song-format0-");
    CHECK(dir.ok());
    const std::string path = pathToUtf8(dir.path() / "format0.mid");
    CHECK(writeFileAtomic(path, format0Song(48, -1)));
    const auto read = ws::readLegacy(path, ws::LegacyFormat::Midi);
    CHECK(read);
    int lines = 0;
    for (const std::string& w : read->warnings) {
        CHECK(w.find("channel_instrument_change x") == std::string::npos);
        if (w.rfind("import.channel_instrument_change at track 1 tick 15360: ", 0) == 0) ++lines;
    }
    CHECK(lines == 1);
    return 0;
}
// MG-1607 US5: a limit error gives the value and the limit with units (render length, event count, MusicXML bars). The
// project-file case (256 MiB) is not run and is reviewed in the diff.
int limitValues() {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    for (int i = 0; i < 16; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    audio::RenderOptions ro;
    ro.maxSeconds = 1;
    auto frames = audio::renderFrames(c, ro);
    CHECK(!frames.ok() && frames.error().code == "audio.too_long");
    std::printf("render: %s\n", frames.error().message.c_str());
    CHECK(frames.error().message.rfind("render lasts ", 0) == 0 && frames.error().message.find(" seconds, limit 1 seconds") != std::string::npos);
    ValidationOptions vo;
    vo.maxEvents = 2;
    bool named = false;
    for (const auto& d : validateComposition(c, vo))
        if (d.code == "score.too_many_events") {
            std::printf("validate: %s\n", d.message.c_str());
            named = d.message.find(" 2 events") != std::string::npos && d.message.find("event count ") == 0 && d.message.find("limit") != std::string::npos;
        }
    CHECK(named);
    std::string xml = "<?xml version=\"1.0\"?><score-partwise version=\"3.1\"><part-list><score-part id=\"P1\"><part-name>A</part-name></score-part></part-list><part id=\"P1\">";
    for (int m = 1; m <= 10001; ++m) xml += "<measure number=\"" + std::to_string(m) + "\"></measure>";
    xml += "</part></score-partwise>";
    auto score = exporter::readMusicXml(xml);
    CHECK(!score.ok() && score.error().code == "musicxml.too_large");
    std::printf("musicxml: %s\n", score.error().message.c_str());
    CHECK(score.error().message.find("10000 bars, limit 10000 bars") != std::string::npos);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(song_open_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    int failed = 1;
    if (name == "bass_role") failed = bassRole();
    else if (name == "title") failed = title();
    else if (name == "limits") failed = limits();
    else if (name == "lenient") failed = lenient();
    else if (name == "estimate") failed = estimate();
    else if (name == "refusals") failed = refusals();
    else if (name == "release") failed = releaseNamed();
    else if (name == "left_out") failed = leftOut();
    else if (name == "format0_split") failed = format0Split();
    else if (name == "limit_values") failed = limitValues();
    else if (name == "write_format0" && argc > 3)  // for cli.import_part_g16: the file, and "change" for a mid-song instrument change
        failed = writeFileAtomic(argv[2], format0Song(std::string(argv[3]) == "change" ? 48 : -1, -1)) ? 0 : 1;
    else if (name == "write_left_out" && argc > 3)  // for cli.small_messages: the file and how many tracks its header names
        failed = writeFileAtomic(argv[2], leftOutSong(std::string(argv[3]) == "2" ? 2 : 4)) ? 0 : 1;
    else if (name == "write_zip" && argc > 3) {  // MG-1607 for cli.g16_import_zip: a zip local header, or an empty archive of 22 bytes
        std::vector<std::uint8_t> z = std::string(argv[3]) == "empty" ? std::vector<std::uint8_t>{'P', 'K', 5, 6} : std::vector<std::uint8_t>{'P', 'K', 3, 4, 20, 0};
        z.resize(std::string(argv[3]) == "empty" ? 22 : 64, 0);
        failed = writeFileAtomic(argv[2], z) ? 0 : 1;
    }
    else if (name == "write_low_keys" && argc > 2) failed = writeFileAtomic(argv[2], lowKeys()) ? 0 : 1;  // for cli.open_notes
    else std::fprintf(stderr, "unknown case '%s'\n", name.c_str());
    if (failed == 0) std::printf("song_open_check: %s OK\n", name.c_str());
    return failed;
}
