// MG-1526, MG-1527, MG-1532: what a song keeps when its MIDI file is exported and imported again. Modes:
//   reexport  the second export equals the first one, byte for byte; a song with an empty track is stable from then on
//   examples  the MIDI files of the given folders (the committed SMF test fixtures): <folder> ...; first and second export are equal byte for byte
//   chords    the chord marks come back as the same chords; damaged marks are left out and named; a foreign file has none
//   roles     chords and part roles come back together
//   ai_mark   the text of the AI mark is in the song's information
//   chord_lengths  MG-1521: each note of a chord keeps its own length in every MIDI export path and after re-import
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <map>
#include <tuple>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/export/ai_provenance.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_marks.h"
#include "midigenesis/midi/song_open.h"
#include "mg_temp_dir.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using Bytes = std::vector<std::uint8_t>;

Track part(Composition& c, const std::string& name, TrackRole role, int channel, int program, std::vector<Note> notes) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    t.program = program;
    for (auto& n : notes) n.id = c.allocateId();
    t.notes = std::move(notes);
    return t;
}

// Eight bars with everything the MIDI writer knows: tempo, metre and key changes, a mode, sections, all kinds of
// controllers, a bank select, drums, overlapping notes and a song end on a bar line. With `waltzEnd` its last two bars are in 3/4.
Composition fullSong(bool waltzEnd = false) {
    Composition c;
    c.title = "Round trip";
    c.key = {2, "dorian"};
    c.timeMap.setTempoMicros(0, 500000);
    c.timeMap.setTempoMicros(4 * 1920, 461538);
    c.keyChanges = {{4, {9, "minor"}}};
    c.sections = {{"intro", "intro", 0, 4, 0.3, 0.3, false}, {"verse", "verse", 4, 4, 0.6, 0.6, false}};
    if (waltzEnd) c.timeMap.setMeter(6, 3, 4);
    const Tick end = c.timeMap.barToTick(8);
    Track lead = part(c, "Lead", TrackRole::Lead, 0, 80, {{{}, 0, 480, 62, 90}, {{}, 480, 333, 65, 1}, {{}, 1000, 7, 69, 127}, {{}, end - 960, 960, 62, 70}});
    lead.controls = {{0, ControlType::ControlChange, 0, 1},   {0, ControlType::ControlChange, 32, 2}, {0, ControlType::ControlChange, 7, 100},
                     {960, ControlType::ProgramChange, 81, 0}, {960, ControlType::ControlChange, 1, 64}, {1200, ControlType::PitchBend, 0, -4096},
                     {1440, ControlType::PitchBend, 0, 0},     {1500, ControlType::ChannelPressure, 0, 50}, {1600, ControlType::PolyPressure, 62, 40}};
    lead.sortEvents();
    Track bass = part(c, "Bass", TrackRole::Bass, 1, 38, {{{}, 0, 2000, 38, 100}, {{}, 1920, 1920, 38, 100}, {{}, 4 * 1920, 1920, 45, 100}});
    Track drums = part(c, "Drums", TrackRole::Drums, 9, 0, {{{}, 0, 120, 36, 110}, {{}, 480, 120, 38, 110}, {{}, 480, 120, 42, 60}});
    c.tracks = {lead, bass, drums};
    return c;
}

Bytes exported(const Composition& c, bool marks = false) {
    auto f = midi::compositionToSmf(c);
    if (marks) midi::addSongMarks(c, f);
    return midi::writeSmf(f);
}
// The song of a MIDI file; an empty one when it cannot be read.
Composition imported(const Bytes& bytes, midi::ImportReport* report = nullptr) {
    midi::ImportReport local;
    const auto file = midi::readSmf(bytes);
    if (!file.ok()) return {};
    auto song = midi::smfToComposition(file.value(), report ? *report : local);
    return song.ok() ? std::move(song).take() : Composition{};
}

ChordEvent chord(Tick start, Tick length, const std::string& symbol, const std::string& roman, int root, int bass, std::vector<int> notes) {
    ChordEvent e;
    e.start = start;
    e.duration = length;
    e.symbol = symbol;
    e.roman = roman;
    e.root = root;
    e.bass = bass;
    e.pitchClasses = std::move(notes);
    return e;
}
bool same(const ChordEvent& a, const ChordEvent& b) {
    return a.start == b.start && a.duration == b.duration && a.symbol == b.symbol && a.roman == b.roman && a.root == b.root && a.bass == b.bass && a.pitchClasses == b.pitchClasses && a.estimated == b.estimated;
}
bool same(const std::vector<ChordEvent>& a, const std::vector<ChordEvent>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (!same(a[i], b[i])) return false;
    return true;
}
std::vector<ChordEvent> someChords() {
    return {chord(0, 1920, "Dm7", "i7", 2, -1, {2, 5, 9, 0}), chord(1920, 960, "G7/B", "IV7", 7, 11, {7, 11, 2, 5}), chord(2880, 961, "a \"strange\" one", "", 1, -1, {1})};
}

int reexport() {
    const Bytes first = exported(fullSong());
    const Composition back = imported(first);
    CHECK(back.tracks.size() == 3);
    CHECK(exported(back) == first);
    // The same with a change of metre inside the song.
    const Bytes waltz = exported(fullSong(true));
    const Composition waltzBack = imported(waltz);
    CHECK(waltz != first && waltzBack.timeMap.meters().size() == 2);
    CHECK(waltzBack.timeMap.meters()[1].bar == 6 && waltzBack.timeMap.meters()[1].numerator == 3 && waltzBack.timeMap.meters()[1].denominator == 4);
    CHECK(exported(waltzBack) == waltz);
    // Opening the file as a song changes nothing either. Only a song without a title gets one: the name of the file.
    const auto opened = midi::openSong(first, "other.mid");
    CHECK(opened.ok() && exported(opened.value().song) == first);
    Composition unnamed = fullSong();
    unnamed.title = Composition().title;
    const auto renamed = midi::openSong(exported(unnamed), "other.mid");
    CHECK(renamed.ok() && renamed.value().song.title == "other");
    Composition again = renamed.value().song;
    again.title = unnamed.title;
    CHECK(exported(again) == exported(unnamed));

    Composition withEmpty = fullSong();
    withEmpty.tracks.insert(withEmpty.tracks.begin() + 1, part(withEmpty, "Nothing", TrackRole::Pad, 5, 0, {}));
    const Bytes one = exported(withEmpty), two = exported(imported(one)), three = exported(imported(two));
    CHECK(one != two);  // a MIDI file holds nothing of an empty track that an import could keep
    CHECK(two == three);

    // The writer moves the second of two equal starts by a tick. Its end then stands after the end of the higher key.
    Composition moved = fullSong();
    moved.tracks = {part(moved, "Pad", TrackRole::Pad, 2, 90, {{{}, 0, 100, 49, 80}, {{}, 0, 480, 49, 70}, {{}, 0, 480, 52, 80}})};
    const Bytes before = exported(moved), after = exported(imported(before));
    const Composition x = imported(before), y = imported(after);
    CHECK(before.size() == after.size() && x.tracks.size() == 1 && y.tracks.size() == 1 && x.tracks[0].notes.size() == 3 && y.tracks[0].notes.size() == 3);
    for (std::size_t i = 0; i < 3; ++i) {
        const Note &a = x.tracks[0].notes[i], &b = y.tracks[0].notes[i];
        CHECK(a.start == b.start && a.duration == b.duration && a.pitch == b.pitch && a.velocity == b.velocity);
    }
    CHECK(exported(imported(after)) == after);
    return 0;
}

int examples(int count, char** folders) {
    std::vector<std::string> paths;
    for (int i = 0; i < count; ++i)
        for (const auto& e : std::filesystem::directory_iterator(folders[i]))
            if (e.path().extension() == ".mid") paths.push_back(e.path().string());
    std::sort(paths.begin(), paths.end());
    CHECK(paths.size() >= 8);
    for (const std::string& path : paths) {
        const auto song = midi::openSongFile(path);
        CHECK(song.ok());
        const Bytes first = exported(song.value().song);
        if (exported(imported(first)) == first) continue;
        std::fprintf(stderr, "the second export differs: %s\n", path.c_str());
        return 1;
    }
    return 0;
}

int chords() {
    Composition c = fullSong();
    c.chords = someChords();
    CHECK(exported(c) == exported(fullSong()));  // without the option nothing is written
    CHECK(exported(c, true) != exported(c));
    midi::ImportReport report;
    const Composition back = imported(exported(c, true), &report);
    CHECK(same(back.chords, c.chords));
    CHECK(report.droppedMeta == 0);
    CHECK(exported(back) == exported(c));  // the marks change nothing else
    Composition guessed = c;
    guessed.chords[1].estimated = true;
    const Composition stillGuessed = imported(exported(guessed, true));
    CHECK(same(stillGuessed.chords, guessed.chords) && stillGuessed.chords[1].estimated && !stillGuessed.chords[0].estimated);

    CHECK(imported(exported(c)).chords.empty());
    const std::string longName(65, 'C');
    const std::vector<std::string> damaged = {"no json", "{}", R"({"bass":-1,"length":480,"notes":[2],"roman":"","root":2,"symbol":")" + longName + "\"}", R"({"bass":-1,"length":0,"notes":[2],"roman":"","root":2,"symbol":"D"})",
                                              R"({"bass":-1,"length":480,"notes":[12],"roman":"","root":2,"symbol":"D"})",
                                              R"({"bass":-1,"estimated":"yes","length":480,"notes":[2],"roman":"","root":2,"symbol":"D"})",
                                              R"({"bass":12,"length":480,"notes":[2],"roman":"","root":2,"symbol":"D"})"};
    auto file = midi::compositionToSmf(c);
    midi::addSongMarks(c, file);
    for (const auto& text : damaged) {
        const std::string mark = "mg:chord " + text;
        midi::RawEvent e;
        e.tick = 480;
        e.status = 0xFF;
        e.metaType = 0x01;
        e.data.assign(mark.begin(), mark.end());
        auto& events = file.tracks.front().events;
        events.insert(events.begin(), e);
    }
    midi::ImportReport second;
    CHECK(same(imported(midi::writeSmf(file), &second).chords, c.chords));
    std::size_t named = 0;
    for (const auto& w : second.warnings) named += w.code == "import.chord_text_ignored" && w.tick == 480 ? 1 : 0;
    CHECK(named == damaged.size());
    return 0;
}

int roles() {
    Composition c = fullSong();
    c.chords = someChords();
    c.tracks[0].role = TrackRole::Strings;  // its sound alone says otherwise
    c.tracks[1].role = TrackRole::Arpeggio;
    c.tracks[2].role = TrackRole::Percussion;
    const Composition plain = imported(exported(c));
    CHECK(plain.tracks.size() == 3 && plain.tracks[0].role != c.tracks[0].role && plain.tracks[1].role != c.tracks[1].role);
    const Composition back = imported(exported(c, true));
    CHECK(back.tracks.size() == 3);
    for (std::size_t i = 0; i < 3; ++i) CHECK(back.tracks[i].role == c.tracks[i].role && back.tracks[i].name == c.tracks[i].name);
    CHECK(same(back.chords, c.chords));

    auto file = midi::compositionToSmf(c);  // one track for all parts: the channel finds the role
    midi::addSongMarks(c, file);
    auto joined = midi::joinTracks(file, c.timeMap);
    CHECK(joined.ok());
    const Composition one = imported(midi::writeSmf(joined.value()));
    CHECK(one.tracks.size() == 3);
    for (const auto& t : one.tracks)
        for (const auto& source : c.tracks)
            if (source.channel == t.channel) CHECK(t.role == source.role);
    CHECK(same(one.chords, c.chords));

    auto disputed = midi::compositionToSmf(c);  // two different marks: neither counts
    midi::addSongMarks(c, disputed);
    Composition other = c;
    other.tracks[0].role = TrackRole::Bass;
    midi::addSongMarks(other, disputed);
    CHECK(!midi::markedRole(disputed.tracks[1], 0).has_value());
    CHECK(midi::markedRole(disputed.tracks[2], 1) == TrackRole::Arpeggio);

    // Twenty parts on nine channels: every part has its own mark, also when a channel comes twice with another role.
    Composition many = fullSong();
    many.tracks.clear();
    for (int i = 0; i < 20; ++i) {
        many.tracks.push_back(part(many, "Layer " + std::to_string(i), i % 3 == 0 ? TrackRole::Bass : i % 3 == 1 ? TrackRole::Pad : TrackRole::Winds, i % 9, 0, {{{}, 0, 480, 60, 90}}));
    }
    const Composition layers = imported(exported(many, true));
    CHECK(layers.tracks.size() == 20);
    for (std::size_t i = 0; i < 20; ++i) CHECK(layers.tracks[i].role == many.tracks[i].role && layers.tracks[i].channel == many.tracks[i].channel);

    // Opening a file as a song takes a low single line for the bass, but not when the file names the roles.
    Composition low = fullSong();
    low.tracks = {part(low, "Low line", TrackRole::Lead, 0, 80, {{{}, 0, 480, 40, 90}, {{}, 480, 480, 43, 90}})};
    const auto guessed = midi::openSong(exported(low));
    const auto kept = midi::openSong(exported(low, true));
    CHECK(guessed.ok() && guessed.value().song.tracks.size() == 1 && guessed.value().song.tracks[0].role == TrackRole::Bass);
    CHECK(kept.ok() && kept.value().song.tracks.size() == 1 && kept.value().song.tracks[0].role == TrackRole::Lead);
    return 0;
}

int aiMark() {
    const Composition c = fullSong();
    exporter::AiProvenanceMark mark;
    mark.models = {"a model"};
    mark.roles = {"composer"};
    mark.appVersion = "1";
    mark.revisionToken = "token";
    auto file = midi::compositionToSmf(c);
    exporter::addToSmf(mark, file);
    midi::ImportReport report;
    const Composition back = imported(midi::writeSmf(file), &report);
    const auto text = back.metadata.find("ai_provenance");
    CHECK(text != back.metadata.end() && text->second == mark.text());
    CHECK(report.droppedMeta == 0);
    CHECK(imported(exported(c)).metadata.count("ai_provenance") == 0);
    CHECK(exported(back) == exported(c));  // not written again without being asked for
    return 0;
}
// MG-1521: (channel, key, start) -> length of every note of a written file, paired from the raw events by the test itself
// (first in, first out per track, channel and key; a note-on with velocity 0 ends a note). Not the score import.
using NoteRows = std::map<std::tuple<int, int, Tick>, Tick>;
bool noteLengths(const Bytes& bytes, NoteRows& rows) {
    const auto file = midi::readSmf(bytes);
    if (!file.ok()) return false;
    for (const auto& t : file.value().tracks) {
        std::map<std::pair<int, int>, std::deque<Tick>> open;
        for (const auto& e : t.events) {
            if (e.isMeta() || e.isSysEx() || (e.kind() != 0x90 && e.kind() != 0x80)) continue;
            const std::pair<int, int> key{e.channel(), e.data[0]};
            if (e.kind() == 0x90 && e.data[1] > 0) {
                open[key].push_back(e.tick);
            } else {
                auto& q = open[key];
                if (q.empty()) return false;  // an end without a start
                rows[{key.first, key.second, q.front()}] = e.tick - q.front();
                q.pop_front();
            }
        }
        for (const auto& [key, q] : open)
            if (!q.empty()) return false;  // a note that never ends
    }
    return true;
}
bool chordKept(const Bytes& bytes, const char* what) {
    NoteRows rows;
    if (!noteLengths(bytes, rows)) {
        std::fprintf(stderr, "%s: the note events cannot be paired\n", what);
        return false;
    }
    bool ok = true;
    // T007: some channel must hold the whole chord, so a file without it cannot pass.
    bool wholeChord = false;
    for (int channel : {0, 1})
        wholeChord = wholeChord || (rows.count({channel, 60, 0}) && rows.count({channel, 64, 0}) && rows.count({channel, 67, 0}));
    if (!wholeChord) {
        std::fprintf(stderr, "%s: no channel holds the chord's three keys\n", what);
        ok = false;
    }
    for (int channel : {0, 1})
        for (const auto& [key, length] : {std::pair<int, Tick>{60, 1920}, {64, 960}, {67, 480}}) {
            const auto it = rows.find({channel, key, 0});
            if (it == rows.end()) continue;  // a track file holds one channel only
            if (it->second != length) {
                std::fprintf(stderr, "%s: channel %d key %d lasts %lld ticks, written %lld\n", what, channel, key, static_cast<long long>(it->second),
                             static_cast<long long>(length));
                ok = false;
            }
        }
    return ok;
}
int chordLengths() {
    Composition c;
    c.title = "Chord";
    c.timeMap.setTempo(0, 120);
    c.sections = {{"a", "a", 0, 2, 0.5, 0.5, false}};
    std::vector<Note> chordNotes = {{{}, 0, 1920, 60, 90}, {{}, 0, 960, 64, 80}, {{}, 0, 480, 67, 70}};
    c.tracks.push_back(part(c, "Keys", TrackRole::Piano, 0, 0, chordNotes));
    std::reverse(chordNotes.begin(), chordNotes.end());  // the same chord listed the other way round
    c.tracks.push_back(part(c, "Organ", TrackRole::Pad, 1, 16, chordNotes));
    const Bytes plain = exported(c);
    CHECK(chordKept(plain, "song file"));
    NoteRows rows;
    CHECK(noteLengths(plain, rows) && rows.size() == 6);
    const mgtest::ScopedTempDir temp("mg_chord_lengths_");
    CHECK(temp.ok());
    exporter::ProductionOptions po;
    po.name = "prod";
    const auto prod = exporter::exportProductionMidi(c, temp.path().string(), po);
    CHECK(prod.ok());
    const auto bytesOf = [](const std::filesystem::path& p) {
        auto b = midi::readFileBytes(pathToUtf8(p));
        return b.ok() ? std::move(b).take() : Bytes{};
    };
    CHECK(chordKept(bytesOf(temp.path() / "prod" / "prod.mid"), "production song file"));
    CHECK(chordKept(bytesOf(temp.path() / "prod" / "stems" / "01-Keys.mid"), "production track file"));
    exporter::BundleOptions bo;
    bo.renderAudio = false;
    bo.includeVariations = false;
    const auto bundle = exporter::exportBundle(c, nullptr, temp.path().string(), "bundle", bo);
    CHECK(bundle.ok());
    CHECK(chordKept(bytesOf(temp.path() / "bundle" / "full_composition.mid"), "bundle song file"));
    // Re-import: the score import reads each note with its own length.
    const Composition back = imported(plain);
    CHECK(back.tracks.size() == 2);
    for (const auto& t : back.tracks) {
        CHECK(t.notes.size() == 3);
        for (const auto& n : t.notes) CHECK(n.start == 0 && n.duration == (n.pitch == 60 ? 1920 : n.pitch == 64 ? 960 : 480));
    }
    return 0;
}
// MG-2112: the product's import of a written MIDI file: per track with a pitch bend, "last_bend track=N value=V"
// (N 1-based in import order, V signed, centre 0). Always passes when the file reads; the caller checks the lines.
int lastBend(int argc, char** argv) {
    if (argc < 1) return 2;
    auto b = midi::readFileBytes(argv[0]);
    if (!b.ok()) return 1;
    const Composition c = imported(b.value());
    if (c.tracks.empty()) return 1;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const ControlEvent* last = nullptr;
        for (const auto& ce : c.tracks[i].controls)
            if (ce.type == ControlType::PitchBend && (!last || ce.tick >= last->tick)) last = &ce;
        if (last) std::printf("last_bend track=%zu value=%d\n", i + 1, last->b);
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(midi_round_trip_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const int failed = mode == "reexport" ? reexport() : mode == "examples" ? examples(argc - 2, argv + 2) : mode == "chords" ? chords() : mode == "roles" ? roles() : mode == "ai_mark" ? aiMark() : mode == "chord_lengths" ? chordLengths() : mode == "last_bend" ? lastBend(argc - 2, argv + 2) : 2;
    if (failed == 0) std::printf("midi_round_trip_check %s: OK\n", mode.c_str());
    return failed;
}
