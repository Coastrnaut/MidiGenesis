// MG-4868: the instruments, banks and ports of a MIDI file after import and export. Every file is made here.
//   file_sounds_check setup|off|late|order        one case of specs/4868-mg-4868-midi-keeps-instruments/spec.md
//   file_sounds_check tracked FOLDER...           the MIDI files of these folders are read and written as before
//   file_sounds_check write FOLDER                the made files, for tests/cli/midi_instruments_kept.cmake
//   file_sounds_check show FILE...                "<name>: <sounds>" for each file (see soundsIn)
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/paths.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/theory/opened_song.h"

#define FS_CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

midi::RawEvent event(Tick tick, int status, std::vector<std::uint8_t> data, int metaType = 0) {
    midi::RawEvent e;
    e.tick = tick;
    e.status = static_cast<std::uint8_t>(status);
    e.metaType = static_cast<std::uint8_t>(metaType);
    e.data = std::move(data);
    return e;
}
std::uint8_t byte(int v) { return static_cast<std::uint8_t>(v); }
midi::RawEvent program(Tick tick, int channel, int number) { return event(tick, 0xC0 + channel - 1, {byte(number)}); }
midi::RawEvent control(Tick tick, int channel, int number, int value) { return event(tick, 0xB0 + channel - 1, {byte(number), byte(value)}); }

// A file track: its name, its port (0: no port event), its events; with `notes` four quarter notes from C4 on `channel`.
midi::RawTrack track(const std::string& name, int port, std::vector<midi::RawEvent> events, int channel = 0) {
    midi::RawTrack t;
    t.events.push_back(event(0, 0xFF, std::vector<std::uint8_t>(name.begin(), name.end()), 0x03));
    if (port > 0) t.events.push_back(event(0, 0xFF, {byte(port)}, 0x21));
    t.events.insert(t.events.end(), events.begin(), events.end());
    for (int i = 0; channel > 0 && i < 4; ++i) {
        t.events.push_back(event(i * 480, 0x90 + channel - 1, {byte(60 + i), 90}));
        t.events.push_back(event(i * 480 + 400, 0x80 + channel - 1, {byte(60 + i), 0}));
    }
    return t;
}
midi::SmfFile fileOf(std::vector<midi::RawTrack> tracks, int format = 1) {
    midi::SmfFile f;
    f.format = format;
    f.bankSelectFirst = true;  // programs and controllers of one tick stay as given
    f.tracks = std::move(tracks);
    return f;
}

// The programs, bank selects and volumes of a file by tick, then by track: "0:c1:P33;960:c1:C0=1".
std::string soundsIn(const midi::SmfFile& f) {
    std::vector<std::pair<Tick, std::string>> all;
    for (const auto& t : f.tracks)
        for (const auto& e : t.events) {
            if (e.isMeta() || e.isSysEx()) continue;
            const std::string at = std::to_string(e.tick) + ":c" + std::to_string(e.channel() + 1) + ":";
            if (e.kind() == 0xC0) all.push_back({e.tick, at + "P" + std::to_string(e.data[0])});
            else if (e.kind() == 0xB0) all.push_back({e.tick, at + "C" + std::to_string(e.data[0]) + "=" + std::to_string(e.data[1])});
        }
    std::stable_sort(all.begin(), all.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
    std::string s;
    for (const auto& [tick, text] : all) s += (s.empty() ? "" : ";") + text;
    return s;
}

struct Opened {
    midi::OpenedSong file;
    Composition song;
    std::vector<std::string> remarks;
};
// As the commands open a file: the person's own import (keep) or an analysis.
Opened open(const midi::SmfFile& f, bool keep) {
    midi::OpenOptions options;
    options.keepFileSounds = keep;
    Opened o;
    o.file = midi::openSong(midi::writeSmf(f), "made.mid", options).value();
    o.song = o.file.song;
    const auto& report = o.file.report;
    o.remarks = theory::completeOpenedSong(o.song, report.tracksWithoutProgram, report.sounds ? &*report.sounds : nullptr);
    return o;
}
std::vector<std::uint8_t> exported(const Composition& song) { return midi::writeSmf(midi::compositionToSmf(song, midi::SmfExportVersion::V3)); }
std::string soundsAfter(const Composition& song) { return soundsIn(midi::readSmf(exported(song)).value()); }

midi::SmfFile setupFile() {
    return fileOf({track("Setup", 0, {program(0, 1, 33), program(0, 2, 48), program(0, 3, 81)}), track("Alpha", 0, {}, 1), track("Beta", 0, {}, 2),
                   track("Gamma", 0, {}, 3)});
}
midi::SmfFile sharedFile() { return fileOf({track("Song", 0, {}), track("Alpha", 0, {program(0, 1, 40)}, 1), track("Beta", 0, {program(960, 1, 50)}, 1)}); }
midi::SmfFile loneFile() { return fileOf({track("Song", 0, {}), track("Alpha", 0, {program(960, 1, 50)}, 1)}); }
midi::SmfFile bankFile() {
    return fileOf({track("Song", 0, {}),
                   track("Alpha", 0, {program(0, 1, 5), control(960, 1, 7, 90), control(960, 1, 0, 1), control(960, 1, 32, 2), program(960, 1, 30)}, 1)});
}
midi::SmfFile portsFile() {
    std::vector<midi::RawTrack> tracks{track("Song", 0, {})};
    for (int port = 0; port < 2; ++port)
        for (int k = 0; k < 12; ++k) {
            const int channel = k < 9 ? k + 1 : k + 2;  // not channel 10
            tracks.push_back(track("Part " + std::to_string(port * 12 + k + 1), port, {program(0, channel, port * 40 + k + 1)}, channel));
        }
    return fileOf(std::move(tracks));
}
midi::SmfFile secondPortFile() { return fileOf({track("Song", 0, {}), track("Alpha", 1, {program(0, 1, 7)}, 1), track("Beta", 1, {program(0, 2, 8)}, 2)}); }
// The set-up file with a kick and a section mark, and the same music without any instrument.
midi::SmfFile bandFile(bool sounds) {
    midi::SmfFile f = setupFile();
    if (!sounds) f.tracks[0] = track("Setup", 0, {});
    f.tracks[0].events.push_back(event(0, 0xFF, {'v', 'e', 'r', 's', 'e'}, 0x06));
    f.tracks.push_back(track("Kick", 0, {}, 10));
    return f;
}
// Eight bars of three parts with roles over one chord, as song-from-source needs them; the instruments stand in the set-up track.
midi::SmfFile sourceFile() {
    const auto text = [](const std::string& s) { return event(0, 0xFF, std::vector<std::uint8_t>(s.begin(), s.end()), 0x01); };
    std::vector<midi::RawTrack> tracks{setupFile().tracks[0]};
    tracks[0].events.push_back(text(R"(mg:chord {"symbol":"C","roman":"I","root":0,"bass":-1,"length":15360,"notes":[0,4,7]})"));
    const char* const names[] = {"Alpha", "Beta", "Gamma"};
    const char* const roles[] = {"bass", "pad", "lead"};
    for (int k = 0; k < 3; ++k) {
        std::vector<midi::RawEvent> events{text("mg:role " + std::to_string(k + 1) + " " + roles[k])};
        for (int i = 0; i < 32; ++i) {
            events.push_back(event(i * 480, 0x90 + k, {byte(60 + i % 4), 90}));
            events.push_back(event(i * 480 + 400, 0x80 + k, {byte(60 + i % 4), 0}));
        }
        tracks.push_back(track(names[k], 0, std::move(events)));
    }
    return fileOf(std::move(tracks));
}
midi::SmfFile namedFile() { return fileOf({track("Song", 0, {}), track("Bass", 0, {}, 1), track("Choir", 0, {}, 2)}); }

bool sameRoles(const Composition& a, const Composition& b) {
    return a.tracks.size() == b.tracks.size() &&
           std::equal(a.tracks.begin(), a.tracks.end(), b.tracks.begin(), [](const Track& x, const Track& y) { return x.role == y.role && x.name == y.name; });
}

int setup() {
    const Opened o = open(setupFile(), true);
    FS_CHECK(soundsAfter(o.song) == "0:c1:P33;0:c2:P48;0:c3:P81");
    FS_CHECK(o.remarks.empty() && sameRoles(o.song, open(setupFile(), false).song));

    midi::SmfFile own = setupFile();  // the part's own program wins
    own.tracks[2] = track("Beta", 0, {program(0, 2, 40)}, 2);
    FS_CHECK(soundsAfter(open(own, true).song) == "0:c1:P33;0:c2:P40;0:c3:P81");

    midi::SmfFile twice = setupFile();  // the last one of the channel counts
    twice.tracks[0] = track("Setup", 0, {program(0, 1, 5), program(0, 1, 33), program(0, 2, 48), program(0, 3, 81)});
    FS_CHECK(soundsAfter(open(twice, true).song) == "0:c1:P33;0:c2:P48;0:c3:P81");

    midi::SmfFile one = setupFile();  // one part without a sound: the message speaks of that one
    one.tracks[0] = track("Setup", 0, {program(0, 1, 33), program(0, 2, 48)});
    const Opened missing = open(one, true);
    FS_CHECK(missing.remarks.size() == 1 && missing.remarks[0].rfind("the file names no sound for 1 part: 1 plays as piano", 0) == 0);
    FS_CHECK(soundsAfter(missing.song) == "0:c1:P33;0:c2:P48");

    midi::SmfFile more = setupFile();  // channels on which nothing plays
    for (int channel = 4; channel <= 8; ++channel) more.tracks[0].events.push_back(program(0, channel, 10));
    const auto& lines = open(more, true).file.report.warnings;
    const auto unused = std::find_if(lines.begin(), lines.end(), [](const midi::ImportWarning& w) { return w.code == midi::kProgramUnused; });
    FS_CHECK(unused != lines.end() && unused->message == "the file sets instruments on channels that no part plays: 4, 5, 6, 7, 8; they are not kept");

    // The same channel on two ports has two sounds.
    const Opened ports = open(fileOf({track("Setup 1", 0, {program(0, 1, 10)}), track("Setup 2", 1, {program(0, 1, 20)}), track("Alpha", 0, {}, 1),
                                      track("Beta", 1, {}, 1)}), true);
    FS_CHECK(ports.song.tracks.size() == 2 && ports.song.tracks[0].program == 10 && ports.song.tracks[1].program == 20);

    // The songs of a format 2 file share nothing.
    midi::ImportReport report;
    midi::ImportOptions keep;
    keep.keepFileSounds = true;
    FS_CHECK(midi::smfToComposition(fileOf(setupFile().tracks, 2), report, keep).ok() && report.sounds && report.sounds->parts.empty());

    // Drums without a program play the standard kit; nothing is written and nothing is said.
    midi::SmfFile drums = setupFile();
    drums.tracks.push_back(track("Kick", 0, {}, 10));
    const Opened kit = open(drums, true);
    FS_CHECK(kit.remarks.empty() && soundsAfter(kit.song) == "0:c1:P33;0:c2:P48;0:c3:P81");

    // The role still comes from the name of the part, the sound from the file.
    midi::SmfFile names = setupFile();
    names.tracks[1] = track("Choir", 0, {}, 1);
    const Opened choir = open(names, true);
    FS_CHECK(choir.song.tracks[0].program == 33 && choir.song.tracks[0].role == TrackRole::Pad && sameRoles(choir.song, open(names, false).song));

    // A set-up track that also has a controller is kept, and its channel's part has the sound as well.
    midi::SmfFile volume = setupFile();
    volume.tracks[0].events.push_back(control(0, 1, 7, 100));
    const Opened kept = open(volume, true);
    FS_CHECK(kept.remarks.empty() && kept.song.tracks.size() == 4 && kept.song.tracks[1].program == 33);

    // A file that names no sound at all: today's sentence.
    const Opened none = open(namedFile(), true);
    FS_CHECK(none.remarks.size() == 1 && none.remarks[0].rfind("the file names no sounds: sounds chosen from the track names for 2 tracks", 0) == 0);
    return 0;
}

int off() {
    const Opened o = open(setupFile(), false);
    FS_CHECK(!o.file.report.sounds && o.file.report.tracksWithoutProgram.size() == 3);
    FS_CHECK(soundsAfter(o.song).empty() && o.remarks.size() == 1);
    FS_CHECK(o.remarks[0].rfind("the file names no sounds: 3 with other names play as piano; MIDI files of this song name no sound for 3 tracks", 0) == 0);
    FS_CHECK(soundsAfter(open(sharedFile(), false).song) == "0:c1:P40;0:c1:P0;960:c1:P50");
    FS_CHECK(soundsAfter(open(loneFile(), false).song) == "0:c1:P0;960:c1:P50");
    // The song before the sounds are given, and every line but the one about unused channels, are the same with the option on.
    for (const auto& f : {setupFile(), sharedFile(), loneFile(), bankFile(), portsFile(), namedFile()}) {
        const Opened plain = open(f, false), kept = open(f, true);
        FS_CHECK(toJson(plain.file.song).dump() == toJson(kept.file.song).dump());
        FS_CHECK(plain.file.report.warnings.size() == kept.file.report.warnings.size());
        FS_CHECK(plain.file.report.tracksWithoutProgram == kept.file.report.tracksWithoutProgram);
    }
    return 0;
}

int late() {
    const Opened shared = open(sharedFile(), true);
    FS_CHECK(shared.remarks.empty() && soundsAfter(shared.song) == "0:c1:P40;0:c1:P40;960:c1:P50");
    Opened lone = open(loneFile(), true);
    FS_CHECK(lone.remarks.empty() && soundsAfter(lone.song) == "960:c1:P50");
    chooseSound(lone.song, lone.song.tracks[0], 22);  // the person sets an instrument
    FS_CHECK(soundsAfter(lone.song) == "0:c1:P22;960:c1:P50");
    // A set-up track names an instrument a moment after the start: the part plays as piano until then, and it is not
    // counted as a part without a sound.
    const midi::SmfFile moment = fileOf({track("Setup", 0, {program(0, 1, 33), program(10, 2, 48)}), track("Alpha", 0, {}, 1), track("Beta", 0, {}, 2)});
    const Opened soon = open(moment, true);
    FS_CHECK(soon.remarks.empty() && soundsAfter(soon.song) == "0:c1:P33;10:c2:P48");
    // A second way through changes nothing.
    const Composition song = open(loneFile(), true).song;
    FS_CHECK(exported(open(midi::readSmf(exported(song)).value(), true).song) == exported(song));
    return 0;
}

int order() {
    using C = ControlType;
    const auto sorted = [](std::vector<ControlEvent> given) {
        Track t;
        t.controls = std::move(given);
        t.sortEvents();
        return t.controls;
    };
    const ControlEvent volume{960, C::ControlChange, 7, 90}, bank{960, C::ControlChange, 0, 1}, fine{960, C::ControlChange, 32, 2};
    const ControlEvent sound{960, C::ProgramChange, 30, 0}, other{960, C::ProgramChange, 31, 0}, bend{960, C::PitchBend, 0, 100};
    using List = std::vector<ControlEvent>;
    FS_CHECK(sorted({bend, volume, bank, fine, sound}) == List({bank, fine, sound, volume, bend}));
    FS_CHECK(sorted({bank, fine, sound, volume, bend}) == List({bank, fine, sound, volume, bend}));
    FS_CHECK(sorted({sound, bank, other}) == List({sound, bank, other}));
    // As before: the program first, no bank, no program, tick 0.
    FS_CHECK(sorted({bend, volume, sound, bank}) == List({sound, volume, bank, bend}));
    FS_CHECK(sorted({volume, sound}) == List({sound, volume}));
    FS_CHECK(sorted({bend, volume, bank}) == List({volume, bank, bend}));
    ControlEvent bank0 = bank, sound0 = sound;
    bank0.tick = sound0.tick = 0;
    FS_CHECK(sorted({sound, bank0, sound0}) == List({sound0, bank0, sound}));
    FS_CHECK(soundsAfter(open(bankFile(), true).song) == "0:c1:P5;960:c1:C0=1;960:c1:C32=2;960:c1:P30;960:c1:C7=90");
    return 0;
}

int tracked(const std::vector<std::string>& folders) {
    namespace fs = std::filesystem;
    int files = 0, given = 0;
    for (const auto& folder : folders)
        for (const auto& entry : fs::directory_iterator(pathFromUtf8(folder))) {
            if (entry.path().extension() != ".mid") continue;
            const std::string name = pathToUtf8(entry.path());
            const auto bytes = midi::readFileBytes(name);
            FS_CHECK(bytes.ok());
            midi::OpenOptions keep;
            keep.keepFileSounds = true;
            const auto plain = midi::openSong(bytes.value(), name), kept = midi::openSong(bytes.value(), name, keep);
            FS_CHECK(plain.ok() == kept.ok());
            if (!plain.ok()) continue;  // the damaged ones are refused as before
            ++files;
            FS_CHECK(toJson(plain->song).dump() == toJson(kept->song).dump());
            for (const Track& t : plain->song.tracks) {  // the order of the events is the one of before
                auto controls = t.controls;
                std::stable_sort(controls.begin(), controls.end(), [](const ControlEvent& a, const ControlEvent& b) {
                    return std::make_tuple(a.tick, static_cast<int>(a.type)) < std::make_tuple(b.tick, static_cast<int>(b.type));
                });
                if (controls != t.controls) std::fprintf(stderr, "another order: %s\n", name.c_str());
                FS_CHECK(controls == t.controls);
            }
            Composition a = plain->song, b = kept->song;
            const auto before = theory::completeOpenedSong(a, plain->report.tracksWithoutProgram);
            theory::completeOpenedSong(b, kept->report.tracksWithoutProgram, &*kept->report.sounds);
            if (!kept->report.sounds->parts.empty()) {
                ++given;
                continue;
            }
            if (exported(a) != exported(b)) std::fprintf(stderr, "other bytes: %s\n", name.c_str());
            FS_CHECK(exported(a) == exported(b));
        }
    std::printf("%d files, %d with sounds from another track or a later program\n", files, given);
    FS_CHECK(files >= 400);
    return 0;
}

int write(const std::string& folder) {
    const std::map<std::string, midi::SmfFile> made = {{"setup", setupFile()}, {"shared", sharedFile()}, {"lone", loneFile()},
                                                       {"bank", bankFile()},   {"ports", portsFile()},   {"named", namedFile()},
                                                       {"second", secondPortFile()}, {"band", bandFile(true)}, {"plain", bandFile(false)},
                                                       {"source", sourceFile()}};
    for (const auto& [name, file] : made) FS_CHECK(midi::writeFileAtomic(folder + "/" + name + ".mid", midi::writeSmf(file)).ok());
    return 0;
}

int show(const std::vector<std::string>& files) {
    for (const auto& f : files) {
        const auto bytes = midi::readFileBytes(f);
        FS_CHECK(bytes.ok());
        std::printf("%s: %s\n", pathToUtf8(pathFromUtf8(f).filename()).c_str(), soundsIn(midi::readSmf(bytes.value()).value()).c_str());
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(file_sounds_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const std::vector<std::string> rest(argv + std::min(argc, 2), argv + argc);
    const std::map<std::string, int (*)()> cases = {{"setup", setup}, {"off", off}, {"late", late}, {"order", order}};
    int rc = 2;
    if (const auto it = cases.find(mode); it != cases.end()) rc = it->second();
    else if (mode == "tracked") rc = tracked(rest);
    else if (mode == "write" && rest.size() == 1) rc = write(rest[0]);
    else if (mode == "show") rc = show(rest);
    if (rc == 0) std::printf("file_sounds_check %s: OK\n", mode.c_str());
    return rc;
}
