// Research mismatch item 10 (C08), Qt-free: SMF export v2 rewrites same-key overlapping notes in the written file and
// reports every rewrite to the caller (SmfExportReport); the bytes are the same as without a report. Written before the
// implementation.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

MG_TEST_MAIN(smf_overlap_report_check) {
    Composition c;
    c.title = "overlaps";
    c.timeMap = TimeMap(480);
    Track t;
    t.id = 1; t.name = "keys"; t.channel = 0;
    auto add = [&](StableId id, Tick s, Tick d, int p) { Note n; n.id = id; n.start = s; n.duration = d; n.pitch = p; n.velocity = 90; t.notes.push_back(n); };
    add(1, 0, 960, 60);
    add(2, 480, 480, 60);
    add(3, 0, 480, 62);
    c.tracks.push_back(t);
    midi::SmfExportReport rep;
    const auto withReport = midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V2, &rep));
    CHECK(withReport == midi::writeSmf(midi::compositionToSmf(c)));
    CHECK(rep.rewrites.size() == 1);
    CHECK(rep.rewrites[0].earlierId == 1 && rep.rewrites[0].laterId == 2);
    CHECK(rep.rewrites[0].earlierNewEnd == 479);
    CHECK(rep.describe().size() == 1);
    CHECK(rep.describe()[0] == "track 1 'keys' key 60: note 1 at tick 0 ends at tick 479 instead of 960 before note 2 at tick 480");

    // a generated song that overlaps under v1 has every v2 rewrite reported
    gen::ComposeRequest r; r.preset = "progressive_trance"; r.seed = 104;
    auto song = gen::composeSong(r);
    CHECK(song.ok());
    midi::SmfExportReport sr;
    CHECK(midi::writeSmf(midi::compositionToSmf(song.value(), midi::SmfExportVersion::V2, &sr)) == midi::writeSmf(midi::compositionToSmf(song.value())));
    CHECK(!sr.rewrites.empty());
    std::printf("smf_overlap_report_check: generated song rewrites=%zu\n", sr.rewrites.size());

    // nothing overlapping: empty report
    Composition clean = c;
    clean.tracks[0].notes.resize(1);
    midi::SmfExportReport cr;
    (void)midi::compositionToSmf(clean, midi::SmfExportVersion::V2, &cr);
    CHECK(cr.rewrites.empty());
    std::printf("smf_overlap_report_check: OK\n");
    return 0;
}
