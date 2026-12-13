// MG-3521: one new part follows the song and leaves every other part as it is. MG-1663: several versions of chosen bars differ
// from one another inside the bars only, and the same seeds give them again. The song is made up for this test.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/arrange/part_proposals.h"
#include "midigenesis/core/engine_record.h"

using namespace mg;

#define PP_CHECK(x) do { if (!(x)) { std::printf("part_proposals_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBar = 1920;

// Eight bars, two sections, a new chord in every bar; a lead that stops after four bars and a bass.
Composition madeUpSong() {
    Composition c;
    c.title = "Made up";
    c.key = {9, "natural_minor"};
    c.sections = {{"verse", "verse", 0, 4, 0.2, 0.5, false}, {"chorus", "chorus", 4, 4, 1.0, 0.5, false}};
    const std::vector<std::vector<int>> chords = {{9, 0, 4}, {5, 9, 0}, {0, 4, 7}, {7, 11, 2}};  // Am F C G
    const char* names[] = {"Am", "F", "C", "G"};
    for (int bar = 0; bar < 8; ++bar) {
        ChordEvent chord;
        chord.start = bar * kBar;
        chord.duration = kBar;
        chord.symbol = names[bar % 4];
        chord.root = chords[static_cast<std::size_t>(bar % 4)][0];
        chord.pitchClasses = chords[static_cast<std::size_t>(bar % 4)];
        c.chords.push_back(chord);
    }
    const auto part = [&](const char* name, TrackRole role, int channel, int program, const char* engine, int bars, int pitch) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        t.channel = channel;
        t.program = program;
        t.engine = engine;
        for (int beat = 0; beat < bars * 4; ++beat) {
            Note n;
            n.id = c.allocateId();
            n.start = beat * (kBar / 4);
            n.duration = 240;
            n.pitch = pitch + beat % 3;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    };
    part("Lead", TrackRole::Lead, 0, 81, "contour_arch", 4, 69);
    part("Bass", TrackRole::Bass, 1, 33, "bass_root_fifth", 8, 40);
    return c;
}

const ChordEvent* chordAt(const Composition& c, Tick t) {
    for (const auto& chord : c.chords)
        if (t >= chord.start && t < chord.start + chord.duration) return &chord;
    return nullptr;
}

int everyOtherPartStays() {
    const Composition song = madeUpSong();
    for (TrackRole role : {TrackRole::Pad, TrackRole::Bass, TrackRole::Lead, TrackRole::Strings, TrackRole::Arpeggio, TrackRole::Drums}) {
        arrange::NewPartRequest request;
        request.role = role;
        const auto part = arrange::composeNewPart(song, request);
        if (!part.ok()) std::printf("%s: %s\n", roleName(role).c_str(), part.error().message.c_str());
        PP_CHECK(part.ok());
        PP_CHECK(part->song.tracks.size() == 3 && part->song.tracks[0] == song.tracks[0] && part->song.tracks[1] == song.tracks[1]);
        PP_CHECK(part->song.chords == song.chords && part->song.sections == song.sections && part->song.metadata == song.metadata);
        const Track& added = part->song.tracks[2];
        PP_CHECK(added.id == part->track && added.role == role && static_cast<int>(added.notes.size()) == part->notes && part->notes > 0);
        PP_CHECK((added.channel == kPercussionChannel) == (role == TrackRole::Drums));
        for (const Note& n : added.notes) PP_CHECK(n.start >= 0 && n.end() <= 8 * kBar);
        const auto again = arrange::composeNewPart(song, request);
        PP_CHECK(again.ok() && again->song.tracks == part->song.tracks);
    }
    return 0;
}

int theNewPartFollowsTheSong() {
    const Composition song = madeUpSong();
    arrange::NewPartRequest request;
    request.role = TrackRole::Chords;
    const auto whole = arrange::composeNewPart(song, request);
    PP_CHECK(whole.ok() && whole->sections == (std::vector<std::string>{"verse", "chorus"}));
    long long quiet = 0, loud = 0, quietNotes = 0, loudNotes = 0;
    for (const Note& n : whole->song.tracks[2].notes) {
        const ChordEvent* chord = chordAt(song, n.start);
        PP_CHECK(chord && std::find(chord->pitchClasses.begin(), chord->pitchClasses.end(), n.pitch % 12) != chord->pitchClasses.end());
        (n.start < 4 * kBar ? quiet : loud) += n.velocity;
        ++(n.start < 4 * kBar ? quietNotes : loudNotes);
    }
    PP_CHECK(quietNotes > 0 && loudNotes > 0 && quiet * loudNotes < loud * quietNotes);  // the chorus has more energy

    // A song without chords that goes to another key in the chorus: the same notes there as in a song that is in that key from the start.
    Composition sharp = song, moved = song;
    sharp.chords.clear();
    sharp.key = {6, "major"};
    moved.chords.clear();
    moved.keyChanges = {{4, {6, "major"}}};
    Composition still = moved;
    still.keyChanges.clear();
    arrange::NewPartRequest tune;
    tune.role = TrackRole::Lead;
    tune.sections = {"chorus"};
    const auto inNewKey = arrange::composeNewPart(sharp, tune), afterChange = arrange::composeNewPart(moved, tune), without = arrange::composeNewPart(still, tune);
    PP_CHECK(inNewKey.ok() && afterChange.ok() && without.ok());
    PP_CHECK(afterChange->song.tracks[2].notes == inNewKey->song.tracks[2].notes && afterChange->song.tracks[2].notes != without->song.tracks[2].notes);

    // A song without sections is written over all its bars.
    Composition open = song;
    open.sections.clear();
    const auto allBars = arrange::composeNewPart(open, request);
    PP_CHECK(allBars.ok() && allBars->sections.size() == 1 && allBars->song.tracks[2].notes.back().start >= 7 * kBar);

    request.sections = {"chorus"};
    const auto chorus = arrange::composeNewPart(song, request);
    PP_CHECK(chorus.ok() && chorus->sections == std::vector<std::string>{"chorus"});
    for (const Note& n : chorus->song.tracks[2].notes) PP_CHECK(n.start >= 4 * kBar);

    request.sections = {"bridge"};
    const auto unknown = arrange::composeNewPart(song, request);
    PP_CHECK(!unknown.ok() && unknown.error().code == "part.unknown_section" && unknown.error().message.find("verse, chorus") != std::string::npos);
    request.sections.clear();
    request.name = "Bass";
    PP_CHECK(arrange::composeNewPart(song, request).error().code == "part.name_taken");
    request.name.clear();
    request.engine = "no_such_engine";
    const auto noEngine = arrange::composeNewPart(song, request);
    PP_CHECK(noEngine.error().code == "part.unknown_engine" && noEngine.error().message.find("the usual ones for the role") != std::string::npos);

    // MG-2232: in a song with a plan the new part says which bars its engine wrote.
    Composition planned = song;
    planned.metadata[kPlanCompilerMetadata] = "test";
    request.engine.clear();
    request.sections = {"chorus"};
    const auto recorded = arrange::composeNewPart(planned, request);
    PP_CHECK(recorded.ok() && recorded->song.metadata.at(engineRecordKey(recorded->track)) == "5-8=" + recorded->engine);
    PP_CHECK(chorus->song.metadata.count(engineRecordKey(chorus->track)) == 0);
    return 0;
}

int lockedBarsStayFree() {
    Composition song = madeUpSong();
    song.sections[0].locked = true;
    arrange::NewPartRequest request;
    request.role = TrackRole::Chords;
    const auto part = arrange::composeNewPart(song, request);
    PP_CHECK(part.ok() && part->leftOutForLocks > 0 && part->sections == std::vector<std::string>{"chorus"});
    for (const Note& n : part->song.tracks[2].notes) PP_CHECK(n.start >= 4 * kBar);
    song.sections[1].locked = true;
    PP_CHECK(arrange::composeNewPart(song, request).error().code == "part.nothing_written");
    return 0;
}

int versionsDifferInsideTheBars() {
    const Composition song = madeUpSong();
    arrange::AlternativesRequest request;
    request.track = song.tracks[0].id;
    request.startBar = 1;
    request.endBar = 3;
    const auto made = arrange::composeAlternatives(song, request);
    PP_CHECK(made.ok() && made->versions.size() == 3 && made->remark.empty());
    for (std::size_t i = 0; i < 3; ++i) {
        const auto& version = made->versions[i];
        for (std::size_t k = 0; k < i; ++k) PP_CHECK(made->versions[k].report.eventHash != version.report.eventHash && made->versions[k].seed != version.seed);
        PP_CHECK(version.song.tracks.size() == 2 && version.song.tracks[1] == song.tracks[1]);
        const auto outside = [](const Track& t) {
            std::vector<Note> notes;
            for (const Note& n : t.notes)
                if (n.start < kBar || n.start >= 3 * kBar) notes.push_back(n);
            return notes;
        };
        PP_CHECK(outside(version.song.tracks[0]) == outside(song.tracks[0]));
        // The seed in the answer gives the same version again.
        arrange::AlternativesRequest one = request;
        one.count = 1;
        one.seed = version.seed;
        const auto again = arrange::composeAlternatives(song, one);
        PP_CHECK(again.ok() && again->versions.size() == 1 && again->versions[0].report.eventHash == version.report.eventHash);
    }
    // Without chords and after a key change: the same notes as in a song that is in that key from the start.
    Composition sharp = song, moved = song;
    sharp.chords.clear();
    sharp.key = {6, "major"};
    moved.chords.clear();
    moved.keyChanges = {{4, {6, "major"}}};
    arrange::AlternativesRequest later = request;
    later.startBar = 4;
    later.endBar = 8;
    const auto inNewKey = arrange::composeAlternatives(sharp, later), afterChange = arrange::composeAlternatives(moved, later);
    moved.keyChanges.clear();
    const auto without = arrange::composeAlternatives(moved, later);
    PP_CHECK(inNewKey.ok() && afterChange.ok() && without.ok());
    PP_CHECK(afterChange->versions[0].song.tracks[0].notes == inNewKey->versions[0].song.tracks[0].notes);
    PP_CHECK(afterChange->versions[0].song.tracks[0].notes != without->versions[0].song.tracks[0].notes);

    // The notes that are there already are no alternative: asked again after the first version was accepted, with the same seed.
    arrange::AlternativesRequest same = request;
    same.count = 1;
    const auto next = arrange::composeAlternatives(made->versions[0].song, same);
    PP_CHECK(next.ok() && next->versions[0].report.eventHash != made->versions[0].report.eventHash);
    request.count = 6;
    PP_CHECK(arrange::composeAlternatives(song, request).error().code == "part.count");
    request.count = 3;
    request.endBar = 9;
    PP_CHECK(arrange::composeAlternatives(song, request).error().code == "part.beyond_song");
    return 0;
}

int aPartIsCarriedOn() {
    const Composition song = madeUpSong();  // the lead has notes in bars 1 to 4 only
    arrange::AlternativesRequest request;
    request.track = song.tracks[0].id;
    request.startBar = 4;
    request.endBar = 8;
    const auto made = arrange::composeAlternatives(song, request);
    PP_CHECK(made.ok() && !made->versions.empty());
    for (const auto& version : made->versions) {
        const Track& lead = version.song.tracks[0];
        PP_CHECK(version.song.tracks.size() == 2 && version.report.notesRemoved == 0 && lead.notes.size() > song.tracks[0].notes.size());
        PP_CHECK(std::equal(song.tracks[0].notes.begin(), song.tracks[0].notes.end(), lead.notes.begin()));
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(part_proposals_check) {
    if (everyOtherPartStays() != 0 || theNewPartFollowsTheSong() != 0 || lockedBarsStayFree() != 0) return 1;
    if (versionsDifferInsideTheBars() != 0 || aPartIsCarriedOn() != 0) return 1;
    std::printf("part_proposals_check: OK\n");
    return 0;
}
