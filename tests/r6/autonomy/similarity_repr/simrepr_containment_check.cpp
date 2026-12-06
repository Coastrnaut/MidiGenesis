// MG-743 (R6-219) core.r6_simrepr_containment: a section transplanted into a longer host is measured by containment.
// Hosts are built here from a seeded integer walk (original material, distinct n-grams, varying inter-onset intervals):
// A1 + S + A2 at bar lines on one pitched track; S also stands alone at tick 0. Checks, for interval and contour:
// containment of S in H = 1.0; for interval (host n-grams distinct, asserted) |containment of H in S - share| <=
// 1 / |G(H)| with share = windows wholly inside S / host windows; for contour, whose three-symbol n-grams repeat inside
// a host, containment of H in S < 1.0; for all three representations: H restricted to the span of S has resemblance 1.0 with S; a host
// without S does not contain S; and the diagnostics simrepr.mismatch, simrepr.bad_n, simrepr.bad_track, simrepr.bad_span.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/similarity_representations.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick kBar = 1920;  // 4/4 at 480 ppq

struct Lcg {
    std::uint64_t s;
    int next(int mod) {
        s = s * 6364136223846793005ull + 1442695040888963407ull;
        return static_cast<int>((s >> 33) % static_cast<std::uint64_t>(mod));
    }
};

// `bars` bars of a single line starting at `at`: inter-onset intervals from {120, 240, 360, 480}, pitches a walk.
std::vector<Note> walk(std::uint64_t seed, Tick at, int bars) {
    Lcg g{seed};
    std::vector<Note> out;
    int pitch = 60 + g.next(12);
    Tick t = at;
    const Tick end = at + bars * kBar;
    while (t < end) {
        const Tick ioi = 120 * (1 + g.next(4));
        Note n;
        n.start = t;
        n.duration = std::min(ioi, end - t);
        n.pitch = pitch;
        out.push_back(n);
        int step = g.next(11) - 5;
        if (step == 0) step = 7;
        pitch = std::clamp(pitch + step, 40, 90);
        t += ioi;
    }
    return out;
}

Composition song(const std::vector<std::vector<Note>>& parts) {
    Composition c;
    c.timeMap.setMeter(0, 4, 4);
    c.timeMap.setTempo(0, 120);
    Track t;
    t.name = "LINE";
    t.role = TrackRole::Lead;
    t.channel = 0;
    for (const auto& p : parts) t.notes.insert(t.notes.end(), p.begin(), p.end());
    c.tracks.push_back(t);
    Track d;
    d.name = "DRUMS";
    d.role = TrackRole::Drums;
    d.channel = 9;
    Note k;
    k.start = 0;
    k.duration = 120;
    k.pitch = 36;
    d.notes.push_back(k);
    c.tracks.push_back(d);
    return c;
}

std::vector<Note> shifted(std::vector<Note> v, Tick by) {
    for (auto& n : v) n.start += by;
    return v;
}

}  // namespace

MG_TEST_MAIN_ARGS(simrepr_containment_check, int, char**) {
    int hosts = 0;
    for (std::uint64_t seed = 1; seed <= 6; ++seed) {
        const int a1Bars = 6 + static_cast<int>(seed), sBars = 4 + static_cast<int>(seed % 3), a2Bars = 8;
        const auto a1 = walk(1000 + seed, 0, a1Bars);
        const auto sec = walk(2000 + seed, 0, sBars);
        const Tick sAt = a1Bars * kBar;
        const auto a2 = walk(3000 + seed, sAt + sBars * kBar, a2Bars);
        const Composition host = song({a1, shifted(sec, sAt), a2});
        const Composition alone = song({sec});
        const Composition other = song({walk(4000 + seed, 0, a1Bars + sBars + a2Bars)});
        const std::string tag = "seed " + std::to_string(seed);
        for (SimRepr r : {SimRepr::Interval, SimRepr::Contour}) {
            auto s = representation(alone, r);
            auto h = representation(host, r);
            auto o = representation(other, r);
            CHECK_MSG(s.ok() && h.ok() && o.ok() && !s->empty(), tag);
            auto c = compareRepresentations(s.value(), h.value());
            CHECK_MSG(c.ok() && c->known, tag);
            // windows wholly inside S equal the windows of S alone (same notes, same steps)
            const double share = double(s->windows) / double(h->windows);
            const double tol = 1.0 / double(h->grams.size());
            std::printf("%s %-8s |S|=%zu |H|=%zu S in H %.6f, H in S %.6f, share %.6f, tolerance %.6f\n", tag.c_str(), simReprName(r),
                        s->grams.size(), h->grams.size(), c->containmentAinB, c->containmentBinA, share, tol);
            CHECK_MSG(c->containmentAinB == 1.0, tag + " " + simReprName(r));
            if (r == SimRepr::Interval) {
                CHECK_MSG(h->grams.size() == h->windows && s->grams.size() == s->windows, tag + " interval n-grams not distinct");
                CHECK_MSG(std::fabs(c->containmentBinA - share) <= tol + 1e-12, tag + " " + simReprName(r));
            } else {
                CHECK_MSG(c->containmentBinA < 1.0, tag + " " + simReprName(r));
            }
            auto co = compareRepresentations(s.value(), o.value());
            CHECK_MSG(co.ok() && co->known && co->containmentAinB < 1.0, tag + " host without S");
        }
        for (SimRepr r : {SimRepr::Interval, SimRepr::Contour, SimRepr::Onset}) {
            ReprSelection span;
            span.spanStart = sAt;
            span.spanEnd = sAt + sBars * kBar;
            auto s = representation(alone, r);
            auto h = representation(host, r, 0, span);
            CHECK_MSG(s.ok() && h.ok(), tag);
            auto c = compareRepresentations(s.value(), h.value());
            CHECK_MSG(c.ok() && c->known && c->resemblance == 1.0, tag + " section level " + simReprName(r));
            auto whole = representation(host, r);
            auto cw = compareRepresentations(s.value(), whole.value());
            CHECK_MSG(cw.ok() && cw->known, tag);
            std::printf("%s %-8s section-level resemblance %.6f; whole-host containment of S %.6f\n", tag.c_str(), simReprName(r),
                        c->resemblance, cw->containmentAinB);
        }
        ++hosts;
    }

    // Diagnostics.
    const Composition c = song({walk(7, 0, 4)});
    auto i6 = representation(c, SimRepr::Interval);
    auto o2 = representation(c, SimRepr::Onset);
    auto i5 = representation(c, SimRepr::Interval, 5);
    CHECK(i6.ok() && o2.ok() && i5.ok());
    auto mm = compareRepresentations(i6.value(), o2.value());
    CHECK(!mm.ok() && mm.error().code == "simrepr.mismatch");
    auto mn = compareRepresentations(i6.value(), i5.value());
    CHECK(!mn.ok() && mn.error().code == "simrepr.mismatch");
    CHECK(representation(c, SimRepr::Interval, 1).error().code == "simrepr.bad_n");
    CHECK(representation(c, SimRepr::Interval, 17).error().code == "simrepr.bad_n");
    CHECK(representation(c, SimRepr::Onset, 9).error().code == "simrepr.bad_n");
    ReprSelection badTrack;
    badTrack.track = 5;
    CHECK(representation(c, SimRepr::Contour, 0, badTrack).error().code == "simrepr.bad_track");
    badTrack.track = 1;  // the drum track
    CHECK(representation(c, SimRepr::Contour, 0, badTrack).error().code == "simrepr.bad_track");
    ReprSelection badSpan;
    badSpan.spanStart = 100;
    badSpan.spanEnd = 100;
    CHECK(representation(c, SimRepr::Onset, 0, badSpan).error().code == "simrepr.bad_span");
    // Drum-only song: empty sets, comparisons unknown.
    Composition drums = c;
    drums.tracks.erase(drums.tracks.begin());
    auto dr = representation(drums, SimRepr::Onset);
    CHECK(dr.ok() && dr->empty());
    CHECK(!compareRepresentations(dr.value(), o2.value())->known);
    std::printf("hosts checked: %d\n", hosts);
    CHECK(hosts == 6);
    std::printf("simrepr_containment_check: OK\n");
    return 0;
}
