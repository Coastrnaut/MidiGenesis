// Qt-free MG-365 conflict resolution check (mg_core only; every preset including core-only): a candidate is rebasable
// over a disjoint change (no reasons) and conflicts with a change in the same cell (write) and with a change to a note
// it modifies (id).
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/conflict_resolution.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(conflict_resolution_check) {
    using namespace mg;
    using namespace mg::orch;
    Composition c;
    for (const char* name : {"Bass", "Drums"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        for (int b = 0; b < 8; ++b) {
            Note n;
            n.id = c.allocateId();
            n.start = b * 1920;
            n.duration = 480;
            n.pitch = 40;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    NotePatch p;
    p.modify = {NoteModify{c.tracks[0].notes[4].id, 43, std::nullopt, std::nullopt, std::nullopt}};
    const auto r = checkNotePatch(c, IngestScope::bars("bass_specialist", 5, 8, {"Bass"}), p);
    CHECK(r.candidate.has_value());
    const auto base = ws::envelopeFromScore(c).take();
    const auto cand = ws::envelopeFromScore(*r.candidate).take();
    Composition disjoint = c;
    disjoint.tracks[1].notes[0].pitch = 36;
    CHECK(conflictsBetween(base, cand, ReadSet{}, ws::envelopeFromScore(disjoint).take()).empty());
    Composition sameNote = c;
    sameNote.tracks[0].notes[4].velocity = 20;
    const auto reasons = conflictsBetween(base, cand, ReadSet{}, ws::envelopeFromScore(sameNote).take());
    bool write = false, id = false;
    for (const auto& x : reasons) {
        write = write || x.kind == "write";
        id = id || x.kind == "id";
    }
    CHECK(write && id);
    std::printf("conflict_resolution_check: OK\n");
    return 0;
}
