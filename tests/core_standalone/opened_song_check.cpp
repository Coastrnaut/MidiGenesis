// MG-3549: what a song that is read from a file does not say itself. Its low tuning follows from its lowest notes. All songs are
// made up for this test; nothing here is a song of the owner.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/theory/low_tuning.h"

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
    OS_CHECK(tuningAfterOpening(bassSong({24, 24, 24, 24}, 0)).empty() && tuningAfterOpening(bassSong({24, 24, 24, 24}, 39)).empty());  // no strings
    Composition drums = bassSong({40});
    drums.tracks.push_back(trackOf(drums, "Drums", TrackRole::Drums, kPercussionChannel, 34, {24, 24, 24, 24}));
    OS_CHECK(tuningAfterOpening(drums).empty());
    return 0;
}

int lowNotesAreNoLongerReported() {
    const Composition closed = bassSong({24, 24, 24, 24, 31, 36});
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
    OS_CHECK(theory::setSongTuning(song, "standard").ok() && song.metadata == before.metadata && song.tracks == before.tracks);
    return 0;
}

}  // namespace

MG_TEST_MAIN(opened_song_check) {
    if (theFourthLowestNoteDecides() != 0 || lowNotesAreNoLongerReported() != 0 || thePersonDecides() != 0) return 1;
    std::printf("opened_song_check: OK\n");
    return 0;
}
