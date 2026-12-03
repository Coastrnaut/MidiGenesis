// Links only mg_core (no Qt) — proves the core boundary (MG-009) and smoke-tests the MIDI round trip.
#include "mg_test_main.h"
#include <cstdio>

#include "midigenesis/core/score.h"
#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(core_standalone_check) {
    mg::Composition c;
    c.timeMap.setTempo(0, 128.0);
    mg::Track t;
    t.id = c.allocateId();
    t.role = mg::TrackRole::Lead;
    t.channel = 0;
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 200;
        n.pitch = 62 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(c));
    auto smf = mg::midi::readSmf(bytes);
    CHECK(smf.ok());
    mg::midi::ImportReport rep;
    auto back = mg::midi::smfToComposition(smf.value(), rep);
    CHECK(back.ok());
    CHECK(back.value().tracks.size() == 1);
    CHECK(back.value().tracks[0].notes.size() == 8);
    CHECK(back.value().timeMap.microsAt(0) == mg::TempoChange::microsFromBpm(128.0));
    // MG-277: the mutation catalog is part of the Qt-free core.
    CHECK(mg::evo::mutationCatalogSize() >= 50);
    {
        mg::Composition m = c;
        mg::RandomStream rng(1);
        mg::evo::MutationTarget target;
        target.track = 0;
        auto r = mg::evo::applyMutation(m, "expression.velocity_down", target, rng);
        CHECK(r.ok());
        CHECK(m.tracks[0].notes[0].velocity == 72);
    }
    std::puts("core_standalone_check: OK (mg_core linked without Qt)");
    return 0;
}
