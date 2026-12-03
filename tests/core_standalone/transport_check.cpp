// Qt-free transport state check (MG-512): links only mg_core and runs in every preset, including the core-only one.
// One owner at a time, preemption notices, seek/pause/stop rules, stale refusal.
#include "mg_test_main.h"
#include <cstdio>

#include "midigenesis/core/transport.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::transport;

int preempted(const TransportState& t, TransportOwner o) {
    int n = 0;
    for (const auto& e : t.events())
        if (e.kind == TransportEvent::Kind::Preempted && e.owner == o) ++n;
    return n;
}

int checkOwnership() {
    TransportState t;
    CHECK(t.claim(TransportOwner::InstrumentPreview, "preview", "track:1", 2.0).ok());
    CHECK(t.play().ok());
    CHECK(t.claim(TransportOwner::Song, "song", "song", 10.0).ok());
    CHECK(t.snapshot().owner == TransportOwner::Song);
    CHECK(t.snapshot().state == PlayState::Stopped && t.snapshot().position == 0.0);
    CHECK(preempted(t, TransportOwner::InstrumentPreview) == 1);
    CHECK(!t.claim(TransportOwner::CandidateAudition, "c", "c", 0.0).ok());
    CHECK(t.snapshot().owner == TransportOwner::Song);
    return 0;
}

int checkSeekPauseStop() {
    for (auto o : {TransportOwner::Song, TransportOwner::InstrumentPreview, TransportOwner::CandidateAudition}) {
        TransportState t;
        CHECK(t.claim(o, "x", "k", 4.0).ok());
        CHECK(t.play().ok());
        t.seek(1.5);
        t.pause();
        CHECK(t.snapshot().state == PlayState::Paused && t.snapshot().position == 1.5);
        CHECK(t.play().ok() && t.snapshot().position == 1.5);
        t.seek(9.0);
        CHECK(t.snapshot().position == 4.0 && t.snapshot().state == PlayState::Paused);
        t.stop();
        CHECK(t.snapshot().state == PlayState::Stopped && t.snapshot().position == 0.0);
    }
    return 0;
}

int checkStale() {
    TransportState t;
    CHECK(t.claim(TransportOwner::Song, "song", "song", 3.0).ok());
    CHECK(t.play().ok());
    t.invalidate(TransportOwner::Song);
    CHECK(t.snapshot().stale && t.snapshot().state == PlayState::Stopped);
    CHECK(!t.play().ok() && t.play().error().code == "transport.stale");
    return 0;
}
}  // namespace

MG_TEST_MAIN(transport_core_check) {
    if (checkOwnership()) return 1;
    if (checkSeekPauseStop()) return 1;
    if (checkStale()) return 1;
    std::printf("transport_check: OK\n");
    return 0;
}
