// MG-3540 core.lane_export: every part of a song gets a lane or its own track, no note is lost, layered parts are joined,
// competing controllers are reported, and the report says what each lane really holds.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/core/paths.h"
#include "midigenesis/export/lane_export.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::exporter;

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
bool anyHas(const std::vector<std::string>& lines, const std::string& part) {
    for (const auto& l : lines)
        if (has(l, part)) return true;
    return false;
}

struct NoteRow { Tick start, length; int key; };
// Adds a part; every part gets its own velocity so that a joined note is visible.
Track& add(Composition& c, const std::string& name, TrackRole role, int channel, const std::vector<NoteRow>& notes) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    for (const auto& n : notes) t.notes.push_back({c.allocateId(), n.start, n.length, n.key, 80 + static_cast<int>(c.tracks.size())});
    c.tracks.push_back(std::move(t));
    return c.tracks.back();
}
Composition emptySong() {
    Composition c;
    c.title = "Lanes";
    c.sections.push_back({"a", "verse", 0, 4});
    return c;
}
const LaneTrack* lane(const LaneSong& s, int number) {
    for (const auto& l : s.lanes)
        if (l.number == number) return &l;
    return nullptr;
}
const Track& trackOf(const LaneSong& s, int number) { return s.song.tracks[static_cast<std::size_t>(lane(s, number)->track)]; }
int laneOf(const LaneSong& s, std::size_t part) { return s.parts[part].lanes.empty() ? 0 : s.parts[part].lanes.front().first; }

// The part names of the owner's album songs on the 26 lanes.
int albumSong() {
    struct Row { const char* name; TrackRole role; int lane; };
    const std::vector<Row> rows = {
        {"GTR L MUTE", TrackRole::Guitar, 12}, {"GTR L OPEN", TrackRole::Guitar, 12}, {"GTR R MUTE", TrackRole::Guitar, 13}, {"GTR R OPEN", TrackRole::Guitar, 13},
        {"BASS", TrackRole::Bass, 9}, {"SYNTH BASS/SEQUENCER", TrackRole::Bass, 11}, {"LEAD", TrackRole::Lead, 17}, {"HARMONY", TrackRole::Lead, 18},
        {"VOICE LINE", TrackRole::Lead, 27}, {"CHOIR", TrackRole::Pad, 22}, {"PAD", TrackRole::Pad, 21}, {"ARP", TrackRole::Arpeggio, 19},
        {"BELL", TrackRole::Piano, 24}, {"METAL HITS", TrackRole::Other, 7}, {"BOOM HITS", TrackRole::Other, 8},
    };
    Composition c = emptySong();
    int key = 40;
    for (const auto& r : rows) add(c, r.name, r.role, 0, {{0, 240, ++key}, {480, 240, key}});
    add(c, "KIT", TrackRole::Drums, 9, {{0, 60, 36}, {0, 60, 42}, {480, 60, 38}, {960, 60, 49}, {1440, 60, 45}, {1440, 60, 54}});
    const Composition before = c;
    const auto r = buildLaneSong(c, shippedLayout("industrial-26").value());
    CHECK(r.ok());
    const LaneSong& s = r.value();
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (laneOf(s, i) != rows[i].lane) {
            std::fprintf(stderr, "%s went to lane %d, not %d\n", rows[i].name, laneOf(s, i), rows[i].lane);
            return 1;
        }
    CHECK(s.parts.back().reason == "drum group" && s.parts.back().lanes.size() == 6);  // hats 1, kick 1, snare 1, cymbals 1, toms 1, percussion 1
    for (int n = 1; n <= 6; ++n) CHECK(lane(s, n)->kind == LaneKind::DrumSplit && lane(s, n)->notes == 1 && trackOf(s, n).channel == kPercussionChannel);
    CHECK(lane(s, 27)->extra && lane(s, 27)->name == "VOICE LINE" && trackOf(s, 27).name == "27 VOICE LINE");
    CHECK(lane(s, 10)->kind == LaneKind::Empty && lane(s, 10)->track == -1);
    CHECK(s.notesIn == 36 && s.notesIn == s.notesOut + s.doubled);
    CHECK(c.tracks == before.tracks && c.nextId == before.nextId);  // the song is untouched
    // The tracks of the file follow the lane numbers.
    for (std::size_t i = 1; i < s.song.tracks.size(); ++i) CHECK(s.song.tracks[i - 1].name < s.song.tracks[i].name);
    return 0;
}

// The sound decides between two names that fit equally, and finds a free lane when no name fits.
int soundHints() {
    Composition c = emptySong();
    add(c, "STEAM AND VIBES", TrackRole::Other, 0, {{0, 100, 60}}).program = 121;
    add(c, "BELL", TrackRole::Other, 1, {{0, 100, 61}}).program = 14;
    add(c, "Ooh", TrackRole::Other, 2, {{0, 100, 62}}).program = 53;
    add(c, "Swell", TrackRole::Lead, 3, {{0, 100, 63}}).program = 89;
    add(c, "Swell 2", TrackRole::Other, 4, {{0, 100, 64}}).program = 89;
    add(c, "Arps", TrackRole::Other, 5, {{0, 100, 65}});
    const auto r = buildLaneSong(c, shippedLayout("industrial-26").value());
    CHECK(r.ok());
    const LaneSong& s = r.value();
    CHECK(laneOf(s, 0) == 26 && laneOf(s, 1) == 24 && s.parts[1].reason == "words");
    CHECK(laneOf(s, 2) == 22 && s.parts[2].reason == "sound" && laneOf(s, 3) == 21 && s.parts[3].reason == "sound");
    CHECK(laneOf(s, 4) == 27 && laneOf(s, 5) == 19);  // the pad lane is taken; "Arps" is "arp"
    // The short report names the part with its own track and no other part.
    CHECK(anyHas(laneReportLines(s, false), "\"Swell 2\"") && !anyHas(laneReportLines(s, false), "\"BELL\"") && anyHas(laneReportLines(s, true), "\"BELL\""));
    return 0;
}

// Names that point to a taken lane never put a later part there, however many there are.
int takenLanes() {
    Composition c = emptySong();
    for (const char* name : {"HARMONY", "COUNTER", "VOICE LINE", "HOOK", "VOICE LINE 2", "Harmony low"}) add(c, name, TrackRole::Other, 0, {{0, 100, 60 + static_cast<int>(c.tracks.size())}});
    const auto r = buildLaneSong(c, shippedLayout("industrial-26").value());
    CHECK(r.ok());
    const int lanes[] = {18, 27, 28, 29, 30, 18};
    for (std::size_t i = 0; i < 6; ++i) CHECK(laneOf(r.value(), i) == lanes[i]);
    return 0;
}

// A kit keeps its lanes; a melodic part with a drum's name does not join it, unless the person says so.
int drumsApart() {
    Composition c = emptySong();
    add(c, "Kick synth", TrackRole::Bass, 0, {{0, 100, 30}});
    add(c, "KIT", TrackRole::Drums, 9, {{0, 60, 36}, {480, 60, 38}});
    add(c, "KIT 2", TrackRole::Drums, 9, {{960, 60, 36}});
    const auto layout = shippedLayout("industrial-26").value();
    LaneOptions o;
    auto r = buildLaneSong(c, layout, o);
    CHECK(r.ok() && laneOf(r.value(), 0) == 9 && lane(r.value(), 1)->notes == 2 && trackOf(r.value(), 1).channel == kPercussionChannel);
    CHECK(trackOf(r.value(), 9).channel != kPercussionChannel);
    o.assign = {{"Kick synth", 1}};
    r = buildLaneSong(c, layout, o);
    CHECK(r.ok() && laneOf(r.value(), 0) == 1 && r.value().parts[1].lanes.back().first == 27 && laneOf(r.value(), 2) == 28);  // the kicks leave, the snare stays
    CHECK(lane(r.value(), 2)->notes == 1);
    o.assign = {{"Kick synth", 1}, {"KIT", 1}};
    r = buildLaneSong(c, layout, o);
    CHECK(r.ok() && anyHas(r.value().notes, "lane 1 \"Kick\" is a drum lane, so \"Kick synth\" are on channel 10 "));
    return 0;
}

// What one part of a lane loses to another is in the report.
int lossesAreNamed() {
    const auto layout = shippedLayout("industrial-26").value();
    LaneOptions sounds;
    sounds.keepSounds = true;
    Composition c = emptySong();
    auto& one = add(c, "GTR L MUTE", TrackRole::Guitar, 0, {{0, 960, 40}});
    one.controls = {{0, ControlType::ControlChange, 7, 60}, {0, ControlType::PitchBend, 100, 0}};
    auto& two = add(c, "GTR L OPEN", TrackRole::Guitar, 1, {{480, 480, 40}});
    two.controls = {{0, ControlType::ControlChange, 0, 5}, {0, ControlType::ControlChange, 101, 0}, {0, ControlType::ControlChange, 100, 0},
                    {0, ControlType::ControlChange, 6, 12}, {480, ControlType::ProgramChange, 31, 0}};
    const auto r = buildLaneSong(c, layout, sounds);
    CHECK(r.ok());
    const auto& lines = r.value().notes;
    CHECK(anyHas(lines, "1 notes end early, because another part of the lane plays the same key again"));
    CHECK(anyHas(lines, "the pitch bend and parameter numbers of part 2 \"GTR L OPEN\" is not written (3 events)"));
    // the whole sentence, as the line ends with it (both of its moving courses, joined in plain English: MG-3540 amendment 002)
    CHECK(std::any_of(lines.begin(), lines.end(), [](const std::string& l) {
        const std::string sentence = ": part 1 decides the pitch bend and parameter numbers and the volume of every part of the lane";
        return l.size() >= sentence.size() && l.compare(l.size() - sentence.size(), sentence.size(), sentence) == 0;
    }));
    CHECK(anyHas(lines, "the bank select and program of part 2 \"GTR L OPEN\" is not written (2 events), because part 1 decides it"));
    for (const auto& e : trackOf(r.value(), 12).controls) CHECK(!(e.type == ControlType::ControlChange && (e.a == 6 || e.a >= 100)));

    Composition both = c;
    both.tracks[0].controls = {{0, ControlType::ControlChange, 0, 8}, {960, ControlType::ProgramChange, 29, 0}};
    const auto s = buildLaneSong(both, layout, sounds);
    CHECK(s.ok() && anyHas(s.value().notes, "the bank select and program of part 2"));
    CHECK(anyHas(s.value().notes, "part 1 decides the bank select and program of every part"));
    return 0;
}

// The folder form: metre and tempo changes in the song file and the tempo file only, a note that ends after the last bar,
// and nothing left behind when a file cannot be written.
int folderForm() {
    Composition c = emptySong();
    c.timeMap.setMeter(2, 7, 8);
    c.timeMap.setTempo(3840, 90.0);
    const Tick last = c.endTick();
    add(c, "LEAD", TrackRole::Lead, 0, {{last - 120, 240, 70}});
    add(c, "Odd / name", TrackRole::Other, 1, {{0, 100, 50}});
    const auto lanes = buildLaneSong(c, shippedLayout("industrial-26").value());
    CHECK(lanes.ok());
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / ("mg_lane_export_" + std::to_string(std::random_device{}()));
    const mgtest::TempGuard guard(dir);
    fs::create_directories(dir);
    auto options = laneProductionOptions(lanes.value());
    options.name = "TEMPO";
    options.failAfterFile = "stems.json";
    CHECK(!exportProductionMidi(lanes.value().song, pathToUtf8(dir), options).ok() && fs::is_empty(dir));
    options.failAfterFile.clear();
    const auto r = exportProductionMidi(lanes.value().song, pathToUtf8(dir), options);
    CHECK(r.ok());
    const auto metas = [&](const std::string& file, int type) {
        const auto bytes = midi::readFileBytes(pathToUtf8(dir / "TEMPO" / pathFromUtf8(file)));
        const auto smf = bytes.ok() ? midi::readSmf(bytes.value()) : Result<midi::SmfFile>(bytes.error());
        int n = smf.ok() ? 0 : -1;
        if (smf.ok())
            for (const auto& t : smf.value().tracks)
                for (const auto& e : t.events) n += e.isMeta() && e.metaType == type ? 1 : 0;
        return n;
    };
    // The song is named like the tempo file, which therefore has another name; both are there.
    CHECK(r.value().metadata["tempo_file"].asString() == "tempo carrier.mid");
    for (const char* file : {"TEMPO.mid", "tempo carrier.mid"}) CHECK(metas(file, 0x51) == 2 && metas(file, 0x58) == 2);
    for (const char* file : {"stems/17 Lead synth.mid", "stems/27 Odd _ name.mid"}) CHECK(metas(file, 0x51) == 0 && metas(file, 0x58) == 0 && metas(file, 0x2F) == 1);

    // The usual production export of the song has none of this.
    ProductionOptions usual;
    usual.name = "usual";
    const auto u = exportProductionMidi(c, pathToUtf8(dir), usual);
    CHECK(u.ok() && !u.value().metadata.contains("lane_layout") && !u.value().metadata.contains("tempo_file") && !u.value().metadata["options"].contains("program_changes"));
    const std::vector<std::string> files = {"usual.mid", "stems/01-LEAD.mid", "stems/02-Odd _ name.mid", "stems.json", "daw_import_checklist.md"};
    CHECK(u.value().files == files);
    CHECK(midi::readFileBytes(pathToUtf8(dir / "usual" / "usual.mid")).value() == midi::writeSmf(midi::compositionToSmf(c)));
    return 0;
}

int joinedNotes() {
    Composition c = emptySong();
    // The open guitar doubles one chug a little late and longer, and has a note of its own.
    add(c, "GTR L MUTE", TrackRole::Guitar, 0, {{0, 100, 40}, {240, 100, 40}, {250, 100, 40}});
    add(c, "GTR L OPEN", TrackRole::Guitar, 1, {{20, 400, 40}, {960, 400, 45}});
    const auto r = buildLaneSong(c, shippedLayout("industrial-26").value());
    CHECK(r.ok());
    const auto& notes = trackOf(r.value(), 12).notes;
    CHECK(notes.size() == 4 && r.value().doubled == 1 && r.value().notesIn == 5);
    CHECK(notes[0].start == 0 && notes[0].end() == 420 && notes[0].velocity == 81);
    CHECK(anyHas(r.value().notes, "1 notes are played by several parts at once and written once, in the playing style of the louder part: 1 as \"GTR L OPEN\""));
    CHECK(notes[1].start == 240 && notes[2].start == 250);  // two notes of one part stay two
    return 0;
}

int manyParts() {
    Composition c = emptySong();
    for (int i = 0; i < 30; ++i) add(c, "Layer " + std::to_string(i + 1), TrackRole::Other, i % 16 == 9 ? 0 : i % 16, {{i * 10, 100, 40 + i}});
    const auto layout = shippedLayout("industrial-26").value();
    const auto r = buildLaneSong(c, layout);
    CHECK(r.ok());
    CHECK(r.value().song.tracks.size() == 30 && r.value().notesOut == 30);
    CHECK(laneOf(r.value(), 0) == 27 && laneOf(r.value(), 29) == 56);
    for (const auto& t : r.value().song.tracks) CHECK(t.channel != kPercussionChannel);
    CHECK(r.value().song.tracks[0].channel == r.value().song.tracks[15].channel && anyHas(r.value().notes, "channels repeat"));
    LaneOptions sounds;
    sounds.keepSounds = true;
    const auto refused = buildLaneSong(c, layout, sounds);
    CHECK(!refused.ok() && refused.error().code == "lanes.channels");

    // Every lane kept: 26 lanes and the 30 tracks of their own.
    LaneOptions all;
    all.keepEmpty = true;
    const auto kept = buildLaneSong(c, layout, all);
    CHECK(kept.ok() && kept.value().song.tracks.size() == 56 && kept.value().song.tracks[0].name == "01 Kick");
    CHECK(lane(kept.value(), 1)->kind == LaneKind::Empty && lane(kept.value(), 1)->track == 0);
    return 0;
}

int controllersAndSounds() {
    Composition c = emptySong();
    auto& mute = add(c, "GTR L MUTE", TrackRole::Guitar, 0, {{0, 100, 40}});
    mute.program = 28;
    mute.controls = {{0, ControlType::ControlChange, 0, 8}, {0, ControlType::ControlChange, 7, 100}, {0, ControlType::PitchBend, 500, 0}};
    auto& open = add(c, "GTR L OPEN", TrackRole::Guitar, 1, {{960, 100, 45}});
    open.program = 30;
    open.controls = {{0, ControlType::ControlChange, 7, 100}, {480, ControlType::PitchBend, -500, 0}, {480, ControlType::ProgramChange, 31, 0}};
    const auto layout = shippedLayout("industrial-26").value();
    const auto r = buildLaneSong(c, layout);
    CHECK(r.ok());
    const auto& lines = r.value().notes;
    CHECK(anyHas(lines, "the pitch bend and parameter numbers of part 2 \"GTR L OPEN\" is not written (1 events)"));
    CHECK(!anyHas(lines, "the volume of part") && !anyHas(lines, "volume of part 1 now act"));  // the same events in both parts need no word
    CHECK(anyHas(lines, "later ones), nor are 2 volumes and pans that a part sets once at its start; choose"));
    CHECK(anyHas(lines, "program changes and bank selects are not written"));

    // Without the sounds no program change and no bank select is in the file; with them the first part's are.
    for (const bool keep : {false, true}) {
        LaneOptions o;
        o.keepSounds = keep;
        const auto lanes = buildLaneSong(c, layout, o);
        CHECK(lanes.ok());
        const auto smf = buildProductionSmf(lanes.value().song, laneProductionOptions(lanes.value()));
        CHECK(smf.ok() && smf.value().song.tracks.size() == 2);
        int programs = 0, banks = 0, volumes = 0;
        for (const auto& e : smf.value().song.tracks[1].events) {
            if (e.isMeta()) continue;
            programs += e.kind() == 0xC0 ? 1 : 0;
            banks += e.kind() == 0xB0 && e.data[0] == 0 ? 1 : 0;
            volumes += e.kind() == 0xB0 && e.data[0] == 7 ? 1 : 0;
        }
        CHECK((programs > 0) == keep && (banks > 0) == keep && (volumes == 1) == keep);
    }
    // A fade needs its first value, so it stays.
    c.tracks[0].controls.push_back({960, ControlType::ControlChange, 7, 40});
    const auto fade = buildLaneSong(c, layout);
    CHECK(fade.ok() && anyHas(fade.value().notes, "nor are 1 volumes and pans"));
    int moves = 0;
    for (const auto& e : trackOf(fade.value(), 12).controls) moves += e.type == ControlType::ControlChange && e.a == 7 ? 1 : 0;
    CHECK(moves == 2);

    // A volume set once a little after the start is just as fixed; one set in the middle of the music is a change. The volume
    // of a part that is left out does not count.
    Composition late = emptySong();
    add(late, "GTR L", TrackRole::Guitar, 0, {{480, 100, 40}, {960, 100, 40}}).controls = {{30, ControlType::ControlChange, 7, 90}, {30, ControlType::ControlChange, 10, 20}};
    add(late, "Bass", TrackRole::Bass, 1, {{0, 100, 30}, {960, 100, 30}}).controls = {{960, ControlType::ControlChange, 7, 60}};
    auto& muted = add(late, "Pad", TrackRole::Pad, 2, {{0, 100, 60}});
    muted.controls = {{0, ControlType::ControlChange, 7, 70}};
    muted.muted = true;
    LaneOptions o;
    o.excludeMuted = true;
    const auto once = buildLaneSong(late, layout, o);
    CHECK(once.ok() && anyHas(once.value().notes, "nor are 2 volumes and pans that a part sets once"));
    CHECK(trackOf(once.value(), 12).controls.empty() && trackOf(once.value(), 9).controls.size() == 1);
    return 0;
}

int assignmentsAndDoubles() {
    Composition c = emptySong();
    add(c, "GTR L", TrackRole::Guitar, 0, {{0, 100, 40}, {480, 100, 43}});
    add(c, "GTR R", TrackRole::Guitar, 1, {{0, 100, 40}, {480, 100, 43}});
    add(c, "VOICE LINE", TrackRole::Lead, 2, {{0, 100, 60}});
    add(c, "Silent", TrackRole::Lead, 3, {}).controls = {{0, ControlType::ControlChange, 7, 1}};
    add(c, "Old idea", TrackRole::Pad, 4, {{0, 100, 60}}).muted = true;
    const auto layout = shippedLayout("industrial-26").value();
    LaneOptions o;
    o.assign = {{"voice line", 17}, {"5", 25}};
    auto r = buildLaneSong(c, layout, o);
    CHECK(r.ok());
    CHECK(laneOf(r.value(), 2) == 17 && r.value().parts[2].reason == "assigned" && laneOf(r.value(), 4) == 25 && r.value().parts[4].muted);
    CHECK(lane(r.value(), 12)->kind == LaneKind::Part);
    CHECK(lane(r.value(), 13)->kind == LaneKind::Double && lane(r.value(), 13)->doubleOf == 12);
    CHECK(r.value().parts[3].reason == "left out" && anyHas(r.value().notes, "\"Silent\" is left out: it has no notes"));
    const Json j = laneReportJson(r.value());
    CHECK(j["schema"].asString() == "mg.lane_export" && j["parts"].size() == 5 && j["lanes"].asArray()[12]["double_of"].asInt() == 12);
    CHECK(anyHas(laneReportLines(r.value(), true), "lane 13 \"Guitar right chug\" double of lane 12"));

    o.excludeMuted = true;
    o.assign.clear();
    r = buildLaneSong(c, layout, o);
    CHECK(r.ok() && r.value().parts[4].reason == "left out" && anyHas(r.value().notes, "it is muted (1 notes)"));
    CHECK(laneOf(r.value(), 2) == 18);

    for (const auto& a : {LaneAssignment{"nobody", 3}, LaneAssignment{"GTR L", 60}, LaneAssignment{"9", 3}}) {
        o.assign = {a};
        const auto bad = buildLaneSong(c, layout, o);
        CHECK(!bad.ok() && bad.error().code == "lanes.assign");
    }
    const auto none = buildLaneSong(emptySong(), layout);
    CHECK(!none.ok() && none.error().code == "lanes.empty");
    return 0;
}

// A report beside the music: both or neither, and music that stood there before is written over last.
int reportAndMusic() {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / ("mg_lane_report_" + std::to_string(std::random_device{}()));
    const mgtest::TempGuard guard(dir);
    fs::create_directories(dir);
    const std::string report = pathToUtf8(dir / "r.json"), music = pathToUtf8(dir / "m.mid"), nowhere = pathToUtf8(dir / "none" / "r.json");
    const auto bytes = [](const std::string& s) { return std::vector<std::uint8_t>(s.begin(), s.end()); };
    const auto holds = [&](const std::string& path, const std::string& s) {
        const auto r = midi::readFileBytes(path);
        return r.ok() && r.value() == bytes(s);
    };
    const auto has = [](const Status& st, const std::string& s) { return !st.ok() && st.error().message.find(s) != std::string::npos; };
    const auto good = [&] { return midi::writeFileAtomic(music, bytes("new")); };
    const auto locked = [] { return Status::fail("io.rename", "the music is open in another program"); };

    // The report cannot be written: the music is not even tried.
    CHECK(midi::writeFileAtomic(music, bytes("old")).ok());
    int calls = 0;
    CHECK(has(writeReportThenMusic(nowhere, "{}", [&] { ++calls; return good(); }), "no file was changed"));
    CHECK(calls == 0 && holds(music, "old"));
    // The music cannot be written: a new report goes away, an old one comes back.
    CHECK(has(writeReportThenMusic(report, "{}", locked), "open in another program; no file was changed") && !fs::exists(dir / "r.json"));
    CHECK(midi::writeFileAtomic(report, bytes("mine")).ok());
    CHECK(has(writeReportThenMusic(report, "{}", locked), "no file was changed") && holds(report, "mine"));
    // The way back fails too: the message names the file and what it holds.
    int writes = 0;
    const FileWriter once = [&](const std::string& path, const std::vector<std::uint8_t>& b) { return ++writes == 1 ? midi::writeFileAtomic(path, b) : Status::fail("io.write", "the disk is full"); };
    const auto stuck = writeReportThenMusic(report, "{}", locked, once);
    CHECK(has(stuck, report + " no longer holds what it held, but the report of this failed export") && has(stuck, "the disk is full") && has(stuck, "no other file was changed"));
    CHECK(holds(report, "{}") && holds(music, "old"));
    // Both.
    CHECK(writeReportThenMusic(report, "{ }", good).ok() && holds(report, "{ }") && holds(music, "new"));
    return 0;
}
}  // namespace

MG_TEST_MAIN(lane_export_check) {
    if (albumSong() || soundHints() || takenLanes() || drumsApart() || lossesAreNamed() || folderForm() || joinedNotes() || manyParts() || controllersAndSounds() || assignmentsAndDoubles() || reportAndMusic()) return 1;
    std::printf("lane_export_check: OK\n");
    return 0;
}
