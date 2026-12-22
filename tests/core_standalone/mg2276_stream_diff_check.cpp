// MG-2276 (backlog.r8_003.ac02, extends MG-015): the SMF files written from two revisions of a song are compared stream
// by stream (conductor track, then each instrument track); an edit of one track changes that stream only. Planted
// failure: a writer change that also moves the conductor (here a tempo change standing in for it) is reported as a
// changed stream the edit did not touch. Also identical revisions, an added and a removed track, and a renamed track.
// Qt-free (mg_core only), offline. Prints "mg2276_stream_diff_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/smf_streams.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

Composition song() {
    Composition c;
    c.title = "streams fixture";
    const char* names[] = {"bass", "keys", "lead"};
    for (int t = 0; t < 3; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = names[t];
        tr.role = t == 0 ? TrackRole::Bass : TrackRole::Lead;
        tr.channel = t;
        for (int i = 0; i < 8; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 240;
            n.pitch = 40 + 12 * t + i;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    return c;
}

}  // namespace

MG_TEST_MAIN(mg2276_stream_diff_check) {
    const Composition before = song();
    const midi::SmfFile a = midi::compositionToSmf(before);

    // Identical revisions: nothing listed.
    CHECK(midi::compareEventStreams(a, midi::compositionToSmf(before)).empty());

    // One note of track 2 ("keys", file track 2) moves: only that stream changes.
    Composition edited = before;
    edited.tracks[1].notes[3].start += 120;
    const midi::SmfFile b = midi::compositionToSmf(edited);
    const auto d = midi::compareEventStreams(a, b);
    CHECK(d.size() == 1);
    CHECK(d[0].track == 2 && d[0].name == "keys" && d[0].change == "changed");
    CHECK(midi::untouchedStreamChanges(d, {2}).empty());
    // Naming the wrong track as touched reports the change.
    CHECK(midi::untouchedStreamChanges(d, {1}).size() == 1);

    // Planted writer fault: the conductor changes too (tempo), though only track 2 was edited.
    Composition faulty = edited;
    faulty.timeMap.setTempoMicros(0, 400000);
    const auto f = midi::compareEventStreams(a, midi::compositionToSmf(faulty));
    const auto untouched = midi::untouchedStreamChanges(f, {2});
    CHECK(untouched.size() == 1 && untouched[0].track == 0 && untouched[0].change == "changed");

    // An added track and a removed one are listed, never ignored.
    Composition more = before;
    Track extra = more.tracks[2];
    extra.id = more.allocateId();
    extra.name = "pad";
    extra.channel = 3;
    more.tracks.push_back(extra);
    const auto added = midi::compareEventStreams(a, midi::compositionToSmf(more));
    CHECK(added.size() == 1 && added[0].track == 4 && added[0].name == "pad" && added[0].change == "added");
    const auto removed = midi::compareEventStreams(midi::compositionToSmf(more), a);
    CHECK(removed.size() == 1 && removed[0].track == 4 && removed[0].name == "pad" && removed[0].change == "removed");

    // A rename changes that stream.
    Composition renamed = before;
    renamed.tracks[0].name = "low";
    const auto rn = midi::compareEventStreams(a, midi::compositionToSmf(renamed));
    CHECK(rn.size() == 1 && rn[0].track == 1 && rn[0].name == "low");

    std::printf("mg2276_stream_diff_check: OK\n");
    return 0;
}
