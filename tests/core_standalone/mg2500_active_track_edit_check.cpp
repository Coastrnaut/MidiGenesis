// MG-2500 (extends MG-430) backlog.r8_227.ac01: edit latency of the active track on the MG-543 notes1m song (1,000,000
// notes, 7 tracks), offline. 3 warm-ups and 20 timed one-note edits of the lead track, each rebuilt with
// Scene::rebuild(edited, previous): every rebuild takes over the 6 untouched tracks. 2 warm-ups and 5 timed full
// rebuilds (Scene::build) take over none. Optimised builds also require the active p95 below the full p95 and below
// 250 ms; other builds print the timings and check the reuse only.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/pianoroll/edit_latency.h"
#include "midigenesis/pianoroll/stress.h"

using namespace mg;

namespace {
int g_failures = 0;
void check(bool cond, const std::string& what) {
    if (!cond) {
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
        ++g_failures;
    }
}
}  // namespace

MG_TEST_MAIN(mg2500_active_track_edit_check) {
    auto song = roll::makeStressCase("notes1m");
    check(song.ok(), "notes1m builds");
    if (!song.ok()) return 1;
    const Track* lead = nullptr;
    for (const auto& t : song->tracks)
        if (t.role == TrackRole::Lead) lead = &t;
    check(lead != nullptr, "notes1m has a lead track");
    if (!lead) return 1;
    const auto r = roll::activeTrackEditTiming(song.value(), lead->id, 3, 20, 2, 5);
    check(r.error.empty(), "no error, got " + r.error);
    check(r.notes == 1000000 && r.tracks == 7, "1,000,000 notes in 7 tracks");
    check(r.reusedMin == 6 && r.reusedMax == 6, "every active-track rebuild takes over 6 of 7 tracks, got " +
                                                    std::to_string(r.reusedMin) + ".." + std::to_string(r.reusedMax));
    check(r.fullReusedMax == 0, "a full rebuild takes over no track");
    check(r.edits == 20 && r.fullEdits == 5, "20 timed edits, 5 timed full rebuilds");
    std::printf("notes1m, track %s: active median %.1f p95 %.1f max %.1f ms; full median %.1f p95 %.1f max %.1f ms\n",
                r.activeTrack.c_str(), r.active.medianMs, r.active.p95Ms, r.active.maxMs, r.full.medianMs, r.full.p95Ms, r.full.maxMs);
#if defined(NDEBUG)
    check(r.active.p95Ms < r.full.p95Ms, "the active-track p95 is below the full rebuild's p95");
    check(r.active.p95Ms < 250.0, "the active-track p95 is below 250 ms");
#endif
    if (g_failures) {
        std::fprintf(stderr, "mg2500_active_track_edit_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("mg2500_active_track_edit_check: OK\n");
    return 0;
}
