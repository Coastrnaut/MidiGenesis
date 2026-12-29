// MG-3549 and MG-3552: what a song that is read from a file does not say itself. Its low tuning follows from its lowest notes, and
// the sounds of its tracks, when the file names none, from the names of the tracks. All songs are made up for this test; nothing here is a song of the owner.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/arrange/part_proposals.h"
#include "midigenesis/arrange/song_from_source.h"
#include "midigenesis/arrange/track_ops.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/instrument_browser.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/opened_song.h"
#include "midigenesis/workspace/legacy_import.h"

using namespace mg;

#define OS_CHECK(x) do { if (!(x)) { std::printf("opened_song_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

Track trackOf(Composition& song, const std::string& name, TrackRole role, int channel, int program, const std::vector<int>& pitches) {
    Track t;
    t.id = song.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    t.program = program;
    Tick at = 0;
    for (int pitch : pitches) {
        Note n;
        n.id = song.allocateId();
        n.start = at;
        n.duration = 240;
        n.pitch = pitch;
        t.notes.push_back(n);
        at += 480;
    }
    return t;
}

// A song read from a file with one bass (picked unless told otherwise).
Composition bassSong(const std::vector<int>& pitches, int program = 34) {
    Composition song;
    song.metadata[kSourceKey] = "smf-import";
    Section s;
    s.label = "A";
    s.type = "verse";
    s.bars = 4;
    song.sections.push_back(s);
    song.tracks.push_back(trackOf(song, "Bass", TrackRole::Bass, 0, program, pitches));
    return song;
}

std::string tuningAfterOpening(Composition song) {
    const std::string remark = theory::setTuningFromNotes(song);
    const theory::LowTuning* tuning = theory::tuningOfSong(song);
    if (remark.empty() != (tuning == nullptr)) return "remark and tuning disagree";
    if (tuning && remark.find(tuning->title) == std::string::npos) return "the remark does not name the tuning";
    return tuning ? tuning->id : "";
}

// Notes that the song check reports as outside the range of their instrument.
int rangeReports(const Composition& song) {
    int count = 0;
    for (const auto& d : analysis::hardGate(song, {}).diagnostics) count += d.code == "gate.range" ? 1 : 0;
    return count;
}

int theFourthLowestNoteDecides() {
    OS_CHECK(tuningAfterOpening(bassSong({28, 28, 28, 28, 40})).empty());            // E1: standard
    OS_CHECK(tuningAfterOpening(bassSong({24, 24, 24, 28, 40})).empty());            // three stray notes
    OS_CHECK(tuningAfterOpening(bassSong({24, 24, 24, 24, 40})) == "drop_c");        // a fourth one
    OS_CHECK(tuningAfterOpening(bassSong({24, 24, 25, 25, 40})) == "drop_c_sharp");  // two C are strays
    OS_CHECK(tuningAfterOpening(bassSong({27, 27, 27, 27})) == "drop_d");            // E flat: the highest tuning that has it
    OS_CHECK(tuningAfterOpening(bassSong({23, 23, 23, 23, 23, 40})).empty());        // below every tuning of the app
    OS_CHECK(tuningAfterOpening(bassSong({23, 23, 23, 23, 26, 26, 26, 26})) == "drop_d");

    Composition both = bassSong({26, 26, 26, 26});
    both.tracks.push_back(trackOf(both, "Guitar", TrackRole::Guitar, 1, 30, {36, 36, 36, 36}));
    OS_CHECK(tuningAfterOpening(both) == "drop_c");  // the lower one counts for the song
    Composition guitars = bassSong({40});
    guitars.tracks.push_back(trackOf(guitars, "Guitar", TrackRole::Guitar, 1, 30, {38, 38, 38, 38, 52}));
    OS_CHECK(tuningAfterOpening(guitars) == "drop_d");  // only the guitars are low
    OS_CHECK(tuningAfterOpening(bassSong({24, 24, 24, 24}, 0)).empty() && tuningAfterOpening(bassSong({24, 24, 24, 24}, 39)).empty());  // no strings
    Composition drums = bassSong({40});
    drums.tracks.push_back(trackOf(drums, "Drums", TrackRole::Drums, kPercussionChannel, 34, {24, 24, 24, 24}));
    OS_CHECK(tuningAfterOpening(drums).empty());
    return 0;
}

int lowNotesAreNoLongerReported() {
    const Composition closed = bassSong({24, 24, 24, 24, 31, 36}, 33);  // MG-3712: a 4-string bass; PROGRAM 34 now reaches B0
    Composition opened = closed;
    OS_CHECK(!theory::setTuningFromNotes(opened).empty());
    OS_CHECK(opened.tracks == closed.tracks);  // no note changes
    OS_CHECK(rangeReports(closed) > 0 && rangeReports(opened) == 0);

    // A sub at B0 decides nothing and is not reported; one half step lower is. In a song that was not read from a file it is.
    Composition sub = bassSong({23, 23, 23, 23, 35}, 39);
    OS_CHECK(theory::setTuningFromNotes(sub).empty() && rangeReports(sub) == 0);
    Composition lower = bassSong({22, 35}, 39);
    OS_CHECK(rangeReports(lower) == 1);
    sub.metadata.erase(kSourceKey);
    OS_CHECK(rangeReports(sub) > 0);
    return 0;
}

int thePersonDecides() {
    Composition song = bassSong({24, 24, 24, 24});
    const Composition before = song;
    OS_CHECK(theory::setSongTuning(song, "standard").error().code == "tuning.no_change");
    OS_CHECK(theory::setSongTuning(song, "drop_b").error().code == "tuning.unknown");
    OS_CHECK(song.metadata == before.metadata);
    OS_CHECK(theory::setSongTuning(song, "drop_d").ok() && theory::tuningOfSong(song) == theory::findLowTuning("drop_d"));
    OS_CHECK(theory::setSongTuning(song, "drop_c").ok() && theory::tuningOfSong(song) == theory::findLowTuning("drop_c"));
    const Composition longer = arrange::repeatOnly(song, {});  // a song made from this one keeps the tuning
    OS_CHECK(theory::tuningOfSong(longer) == theory::findLowTuning("drop_c"));
    OS_CHECK(theory::setSongTuning(song, "standard").ok() && song.metadata == before.metadata && song.tracks == before.tracks);
    return 0;
}

// ---------------- MG-3552 ----------------

// The programs that a MIDI file names, as "track name: program", in the order of the file.
std::vector<std::string> programsIn(const midi::SmfFile& file) {
    std::vector<std::string> found;
    for (const auto& track : file.tracks) {
        std::string name;
        for (const auto& e : track.events) {
            if (e.isMeta() && e.metaType == 3) name.assign(e.data.begin(), e.data.end());
            if (!e.isMeta() && e.kind() == 0xC0) found.push_back(name + ": " + std::to_string(e.data[0]));
        }
    }
    return found;
}

// A file with one track for each name; programs are left out except those of `kept`.
midi::SmfFile fileWith(const std::vector<std::string>& names, const std::vector<std::string>& kept = {}) {
    Composition song;
    int channel = 0;
    for (const auto& name : names) {
        const bool drums = name.find("Kick") != std::string::npos || name.find("Shaker") != std::string::npos;
        song.tracks.push_back(trackOf(song, name, drums ? TrackRole::Drums : TrackRole::Piano, drums ? kPercussionChannel : channel++, 0, {40, 45, 50, 45}));
    }
    midi::SmfFile file = midi::compositionToSmf(song);
    for (auto& track : file.tracks) {
        std::string name;
        for (const auto& e : track.events)
            if (e.isMeta() && e.metaType == 3) name.assign(e.data.begin(), e.data.end());
        if (std::find(kept.begin(), kept.end(), name) != kept.end()) continue;
        std::erase_if(track.events, [](const midi::RawEvent& e) { return !e.isMeta() && e.kind() == 0xC0; });
    }
    return file;
}

struct Opened {
    Composition song, plain;  // plain: as the file says it, without the choices of the app
    std::vector<std::string> remarks;
};
Opened openFile(const midi::SmfFile& file) {
    midi::ImportReport report;
    Opened o;
    o.plain = midi::smfToComposition(midi::readSmf(midi::writeSmf(file)).value(), report).value();
    o.song = o.plain;
    o.remarks = theory::completeOpenedSong(o.song, report.tracksWithoutProgram);
    return o;
}

// Capital letters, numbers, signs and a plural "s" make no difference; only whole words count; the more exact combination wins.
int namesAreReadByWords() {
    const auto program = [](const char* name, bool drums = false) {
        const auto sound = theory::soundOfName(name, drums);
        return sound ? sound->program : -1;
    };
    OS_CHECK(program("12 Guitar Left") == 30 && program("GUITARS") == 30 && program("guitar_right-2") == 29);
    OS_CHECK(program("Synth Bass") == 38 && program("Bass") == 34 && program("Bass (synth)") == 38);
    OS_CHECK(program("Padding") == -1 && program("Alpha") == -1 && program("") == -1);
    OS_CHECK(program("Kick", true) == 16 && program("Kick") == -1 && program("Bass", true) == -1);  // drum names count on the drum channel only
    return 0;
}

int soundsComeFromTheNames() {
    const Opened o = openFile(fileWith({"09 Picked bass", "GUITAR right", "Choirs", "Subway", "01 Kick"}));
    const auto& t = o.song.tracks;
    OS_CHECK(t.size() == 5 && o.remarks.size() == 1);
    OS_CHECK(t[0].program == 34 && t[0].role == TrackRole::Bass);
    OS_CHECK(t[1].program == 29 && t[1].role == TrackRole::Guitar);
    OS_CHECK(t[2].program == 52 && t[2].role == TrackRole::Pad);
    OS_CHECK(t[3].program == 0 && t[3].role == TrackRole::Piano);  // only whole words count: this name is unknown
    OS_CHECK(t[4].program == 16 && t[4].role == TrackRole::Drums);
    OS_CHECK(o.remarks[0].find("sounds chosen from the track names for 4 tracks, 1 with other names") != std::string::npos);
    OS_CHECK(o.remarks[0].find("name no sound for 5 tracks, so a MIDI player uses the piano") != std::string::npos);
    for (std::size_t i = 0; i < t.size(); ++i) OS_CHECK(t[i].notes == o.plain.tracks[i].notes);

    // No known name: one remark all the same.
    const Opened strange = openFile(fileWith({"Alpha", "Beta"}));
    OS_CHECK(strange.remarks.size() == 1 && strange.remarks[0].find("2 with other names play as piano") != std::string::npos);
    OS_CHECK(strange.remarks[0].find("name no sound for 2 tracks") != std::string::npos);

    // The bass that got its sound from its name also gives the tuning.
    midi::SmfFile low = fileWith({"Bass"});
    for (auto& track : low.tracks)
        for (auto& e : track.events)
            if (!e.isMeta()) e.data[0] = 26;
    const Opened tuned = openFile(low);
    OS_CHECK(tuned.remarks.size() == 2 && theory::tuningOfSong(tuned.song) == theory::findLowTuning("drop_d"));
    return 0;
}

// MG-3549 FR-001: the way into a workspace uses the rule.
int openingSetsTheTuning() {
    Composition low = bassSong({24, 24, 24, 24, 40}), usual = bassSong({28, 28, 28, 28, 40});
    const auto open = [](const Composition& song) { return ws::readLegacyMidiBytes(midi::writeSmf(midi::compositionToSmf(song)), "made-up.mid"); };
    const auto lowRead = open(low), usualRead = open(usual);
    OS_CHECK(lowRead.ok() && usualRead.ok());
    const theory::LowTuning* tuning = theory::tuningOfSong(lowRead->envelope.score);
    OS_CHECK(tuning == theory::findLowTuning("drop_c") && theory::tuningOfSong(usualRead->envelope.score) == nullptr);
    const auto names = [&](const std::string& w) { return w.find(tuning->title) != std::string::npos; };
    OS_CHECK(std::any_of(lowRead->warnings.begin(), lowRead->warnings.end(), names));  // the person is told
    OS_CHECK(std::none_of(usualRead->warnings.begin(), usualRead->warnings.end(), names));
    return 0;
}

int namedProgramsStay() {
    // Program 0 in the file is a piano, whatever the name says; the other track has no program and gets a sound.
    const Opened one = openFile(fileWith({"Bass", "Choir", "Kick"}, {"Bass"}));
    OS_CHECK(one.song.tracks[0] == one.plain.tracks[0] && one.song.tracks[1].program == 52);
    OS_CHECK(one.song.tracks[2] == one.plain.tracks[2]);  // the file names programs; drums without one play the standard kit
    OS_CHECK(programsIn(midi::compositionToSmf(one.song)) == std::vector<std::string>{"Bass: 0"});

    // Programs everywhere: nothing is added to the song.
    const Opened all = openFile(fileWith({"Bass", "Choir"}, {"Bass", "Choir"}));
    OS_CHECK(all.remarks.empty() && all.song.tracks == all.plain.tracks && all.song.metadata == all.plain.metadata);

    // MG-3552 FR-006: such a song sounds and is written exactly as the file says it.
    OS_CHECK(midi::writeSmf(midi::compositionToSmf(all.song)) == midi::writeSmf(midi::compositionToSmf(all.plain)));
    OS_CHECK(programsIn(midi::compositionToSmf(all.song)).size() == 2);
    const auto heard = audio::render(all.song), asWritten = audio::render(all.plain);
    OS_CHECK(heard.ok() && asWritten.ok() && !heard->samples.empty() && heard->samples == asWritten->samples);

    // A program that comes later is a program of the file as well.
    midi::SmfFile later = fileWith({"Bass"}, {"Bass"});
    for (auto& track : later.tracks)
        for (auto& e : track.events)
            if (!e.isMeta() && e.kind() == 0xC0) e.tick = 480;
    OS_CHECK(openFile(later).remarks.empty());
    return 0;
}

int exportedFilesNameOnlyTheChoiceOfThePerson() {
    Opened o = openFile(fileWith({"Bass", "Choir", "Other", "Kick"}));
    const Composition heard = o.song;
    OS_CHECK(programsIn(midi::compositionToSmf(o.song)).empty());
    o.song.tracks[1].program = 91;  // the person chooses another sound
    OS_CHECK(programsIn(midi::compositionToSmf(o.song)) == std::vector<std::string>{"Choir: 91"});

    // Whatever somebody chooses is written: the sound that is heard already, and the piano. Each way to set an instrument counts.
    const std::vector<std::function<Status(Composition&, StableId, int)>> ways = {arrange::setTrackInstrument, edit::setTrackProgram, exporter::setTrackInstrument};
    for (const auto& choose : ways)
        for (int program : {52, 0, 91}) {
            Composition song = heard;
            OS_CHECK(song.tracks[1].program == 52 && choose(song, song.tracks[1].id, program).ok());
            OS_CHECK(programsIn(midi::compositionToSmf(song)) == std::vector<std::string>{"Choir: " + std::to_string(program)});
            OS_CHECK(arrange::leaveInstrumentOut(song, song.tracks[1].id).ok());  // and takes it out of the files again
            OS_CHECK(song.tracks[1].program == program && programsIn(midi::compositionToSmf(song)).empty());
            OS_CHECK(arrange::leaveInstrumentOut(song, song.tracks[1].id).error().code == "track.no_change");
        }
    Composition chosen = heard;
    OS_CHECK(arrange::setTrackInstrument(chosen, chosen.tracks[1].id, 52).ok());
    OS_CHECK(arrange::setTrackInstrument(chosen, chosen.tracks[1].id, 52).error().code == "track.no_change");  // the second time it is no change
    chosen.tracks[0].locked = true;
    OS_CHECK(arrange::leaveInstrumentOut(chosen, chosen.tracks[0].id).error().code == "track.locked");

    // A new part, and a song that is made from this one, leave the sounds to the DAW as well.
    arrange::NewPartRequest pad;
    pad.role = TrackRole::Pad;
    const auto part = arrange::composeNewPart(heard, pad);
    OS_CHECK(part.ok() && programsIn(midi::compositionToSmf(part->song)).empty());
    const Composition longer = arrange::repeatOnly(heard, {});
    OS_CHECK(longer.tracks.size() == heard.tracks.size() && hasOnlyPreviewSound(longer, longer.tracks[1]));

    Composition made = o.song;  // the same tracks in a song that names its sounds: written as always
    std::erase_if(made.metadata, [](const auto& entry) { return entry.first.rfind("preview.sound.", 0) == 0; });
    OS_CHECK(programsIn(midi::compositionToSmf(made)).size() == 4);
    return 0;
}

}  // namespace

MG_TEST_MAIN(opened_song_check) {
    if (theFourthLowestNoteDecides() != 0 || lowNotesAreNoLongerReported() != 0 || thePersonDecides() != 0) return 1;
    if (openingSetsTheTuning() != 0) return 1;
    if (namesAreReadByWords() != 0 || soundsComeFromTheNames() != 0 || namedProgramsStay() != 0 || exportedFilesNameOnlyTheChoiceOfThePerson() != 0) return 1;
    std::printf("opened_song_check: OK\n");
    return 0;
}
