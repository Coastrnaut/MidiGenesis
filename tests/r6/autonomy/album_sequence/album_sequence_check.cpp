// MG-765 (R6-101) core.r6_album_sequence: the sequencer returns the order known by construction (SC-001, US1).
// (1) Five songs in C, G, D, A, E given shuffled, `dominant` declared at every step -> C G D A E with 0 violations.
// (2) Four songs at 80, 100, 125 and 156.25 bpm given shuffled, tempo band [1.2, 1.3] at every step -> the rising chain.
// (3) Three songs at 100, 100 and 130 bpm with a tempo_ratio seam band [0.95, 1.05] at both steps: every order has at
//     least one seam violation; the 130-bpm song first is 1.81 band widths out, last 2.5 -> 130 first, then the two
//     100-bpm songs in input order.
// (4) An all-free plan without a profile: every order ties, the input order is chosen.
// (5) Profile rise-v1 with an all-free plan and planned energies 0.8, 0.2, 0.5, 0.35 -> the rising order; arch-v1
//     with 0.9, 0.2, 0.5, 0.35 -> p1 p0 p2 p3 (first order in input rank with score 0); with
//     profile none the profile has no effect (input order).
// (6) Profile none: changing the planned energies changes neither the chosen order nor any objective (SC-004).
// (7) Eight songs, `dominant` declared and a tempo_ratio seam band at every step: exhaustive (40,320 orders) in under
//     30 s (SC-005), byte-identical on rerun (FR-007).
// No argument; offline, 0 USD.
#include "mg_test_main.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "album_sequence_fixture.h"
#include "midigenesis/analysis/album_sequence.h"
#include "midigenesis/composer/album.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

std::string joined(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : " ") + x;
    return s;
}

std::vector<SeqTrack> tracksOf(const std::vector<std::string>& ids, const std::vector<Composition>& songs,
                               const std::vector<double>& energies = {}) {
    std::vector<SeqTrack> t;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        SeqTrack x{ids[i], &songs[i], std::nullopt};
        if (i < energies.size()) x.energy = energies[i];
        t.push_back(x);
    }
    return t;
}

// The objective parts and orders only (curves carry the planned energies by design).
std::string objectiveOf(const SeqReport& r) {
    Json j = albumSequenceJson(r);
    j.mutObject().erase("curves");
    return j.dump();
}

}  // namespace

MG_TEST_MAIN(album_sequence_check) {
    // (1) dominant chain
    {
        const std::vector<std::string> ids = {"D", "A", "C", "E", "G"};
        std::vector<Composition> songs = {seqfix::song(2, 100), seqfix::song(9, 100), seqfix::song(0, 100),
                                          seqfix::song(4, 100), seqfix::song(7, 100)};
        auto r = albumSequence(tracksOf(ids, songs), seqfix::plan(4, "dominant"), nullptr, {});
        CHECK_MSG(r.ok(), r.ok() ? "" : r.error().code + ": " + r.error().message);
        std::printf("dominant chain: chosen %s, violations %zu, current %zu, percentile %.3f\n", joined(r->chosen.order).c_str(),
                    r->chosen.total(), r->current.total(), r->chosen.percentile.value_or(-1));
        CHECK_MSG(joined(r->chosen.order) == "C G D A E", joined(r->chosen.order));
        CHECK(r->chosen.total() == 0 && r->chosen.relation == 0);
        CHECK(r->current.total() > 0);
        CHECK(r->method == "exhaustive" && r->orders == 120);
    }
    // (2) tempo band chain
    {
        const std::vector<std::string> ids = {"t125", "t80", "t156", "t100"};
        std::vector<Composition> songs = {seqfix::song(0, 125), seqfix::song(0, 80), seqfix::song(0, 156.25),
                                          seqfix::song(0, 100)};
        auto r = albumSequence(tracksOf(ids, songs), seqfix::plan(3, "free", seqfix::band(1.2, 1.3)), nullptr, {});
        CHECK(r.ok());
        std::printf("tempo chain: chosen %s, violations %zu\n", joined(r->chosen.order).c_str(), r->chosen.total());
        CHECK_MSG(joined(r->chosen.order) == "t80 t100 t125 t156", joined(r->chosen.order));
        CHECK(r->chosen.total() == 0);
    }
    // (3) seam distance decides between orders with the same violations
    {
        const std::vector<std::string> ids = {"a100", "b100", "c130"};
        std::vector<Composition> songs = {seqfix::song(0, 100), seqfix::song(0, 100), seqfix::song(0, 130)};
        auto p = seqfix::plan(2, "free", {}, {{"tempo_ratio", {0.95, 1.05}}});
        auto r = albumSequence(tracksOf(ids, songs), p, nullptr, {});
        CHECK(r.ok());
        std::printf("seam case: chosen %s, violations %zu (seam %zu), distance %.6f\n", joined(r->chosen.order).c_str(),
                    r->chosen.total(), r->chosen.seam, r->chosen.seamDistance);
        CHECK_MSG(joined(r->chosen.order) == "c130 a100 b100", joined(r->chosen.order));
        CHECK(r->chosen.seam == 1 && r->chosen.relation == 0);
        CHECK(std::abs(r->chosen.seamDistance - (0.95 - 100.0 / 130.0) / 0.1) < 1e-3);
        CHECK(r->current.seam == 1 && std::abs(r->current.seamDistance - 2.5) < 1e-3);
    }
    // (4) full tie -> the input order
    {
        const std::vector<std::string> ids = {"w", "x", "y", "z"};
        std::vector<Composition> songs = {seqfix::song(0, 100), seqfix::song(5, 90), seqfix::song(7, 120), seqfix::song(2, 70)};
        auto r = albumSequence(tracksOf(ids, songs), seqfix::plan(3), nullptr, {});
        CHECK(r.ok());
        CHECK_MSG(joined(r->chosen.order) == "w x y z", joined(r->chosen.order));
        CHECK(r->distribution.size() == 1 && r->distribution.at(0) == 24);
        CHECK(r->chosen.percentile && std::abs(*r->chosen.percentile - 100.0 * 11.5 / 24.0) < 1e-6);
    }
    // (5) profile rise-v1 on an all-free plan
    const std::vector<std::string> pids = {"p0", "p1", "p2", "p3"};
    std::vector<Composition> psongs = {seqfix::song(0, 100), seqfix::song(0, 100), seqfix::song(0, 100), seqfix::song(0, 100)};
    {
        const std::vector<double> energies = {0.8, 0.2, 0.5, 0.35};
        std::vector<album::TrackReadings> readings;
        for (std::size_t i = 0; i < pids.size(); ++i) {
            album::TrackReadings t;
            t.trackId = pids[i];
            t.measured = true;
            t.energy = energies[i];
            readings.push_back(t);
        }
        const ProfileScorer rise = [&](const std::vector<std::size_t>& order) {
            std::vector<album::TrackReadings> ordered;
            for (auto i : order) ordered.push_back(readings[i]);
            return album::orderProfileScore("rise-v1", ordered, album::kDefaultMargin);
        };
        SeqOptions o;
        o.profile = "rise-v1";
        auto r = albumSequence(tracksOf(pids, psongs, energies), seqfix::plan(3), &rise, o);
        CHECK(r.ok());
        std::printf("rise-v1: chosen %s, profile %zu, current profile %zu\n", joined(r->chosen.order).c_str(), r->chosen.profile,
                    r->current.profile);
        CHECK_MSG(joined(r->chosen.order) == "p1 p3 p2 p0", joined(r->chosen.order));
        CHECK(r->chosen.profile == 0 && r->current.profile > 0 && r->profile == "rise-v1");
        auto none = albumSequence(tracksOf(pids, psongs, energies), seqfix::plan(3), nullptr, {});
        CHECK(none.ok() && joined(none->chosen.order) == "p0 p1 p2 p3" && none->profile == "none");
        // arch-v1 with energies 0.9, 0.2, 0.5, 0.35: every order starting with p0 has its peak first (score >= 1); the
        // first order in input rank with score 0 is p1 p0 p2 p3 (rise to the peak, then falls only)
        const std::vector<double> archE = {0.9, 0.2, 0.5, 0.35};
        std::vector<album::TrackReadings> archR = readings;
        for (std::size_t i = 0; i < archR.size(); ++i) archR[i].energy = archE[i];
        const ProfileScorer arch = [&](const std::vector<std::size_t>& order) {
            std::vector<album::TrackReadings> ordered;
            for (auto i : order) ordered.push_back(archR[i]);
            return album::orderProfileScore("arch-v1", ordered, album::kDefaultMargin);
        };
        SeqOptions ao;
        ao.profile = "arch-v1";
        auto ar = albumSequence(tracksOf(pids, psongs, archE), seqfix::plan(3), &arch, ao);
        CHECK(ar.ok());
        std::printf("arch-v1: chosen %s, profile %zu, current profile %zu\n", joined(ar->chosen.order).c_str(), ar->chosen.profile,
                    ar->current.profile);
        CHECK_MSG(joined(ar->chosen.order) == "p1 p0 p2 p3", joined(ar->chosen.order));
        CHECK(ar->chosen.profile == 0 && ar->current.profile > 0);
        // an unknown profile is refused
        const ProfileScorer unknown = [](const std::vector<std::size_t>&) { return std::optional<std::size_t>(); };
        auto bad = albumSequence(tracksOf(pids, psongs, energies), seqfix::plan(3), &unknown, {});
        CHECK(!bad.ok() && bad.error().code == "ws.album.order_profile");
    }
    // (6) SC-004: profile none, energies change nothing
    {
        const std::vector<std::string> ids = {"D", "A", "C", "E", "G"};
        std::vector<Composition> songs = {seqfix::song(2, 100), seqfix::song(9, 104), seqfix::song(0, 96),
                                          seqfix::song(4, 110), seqfix::song(7, 100)};
        auto p = seqfix::plan(4, "dominant", {}, {{"tempo_ratio", {0.97, 1.03}}});
        auto a = albumSequence(tracksOf(ids, songs, {0.1, 0.2, 0.3, 0.4, 0.5}), p, nullptr, {});
        auto b = albumSequence(tracksOf(ids, songs, {0.9, 0.1, 0.7, 0.2, 0.6}), p, nullptr, {});
        CHECK(a.ok() && b.ok());
        CHECK_MSG(objectiveOf(a.value()) == objectiveOf(b.value()), "energies changed an objective");
    }
    // (7) eight tracks, exhaustive, timed, byte-identical rerun
    {
        const std::vector<std::string> ids = {"s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7"};
        const int tonics[] = {9, 0, 4, 7, 2, 11, 5, 10};
        const double bpms[] = {100, 104, 98, 110, 102, 96, 108, 100};
        std::vector<Composition> songs;
        for (int i = 0; i < 8; ++i) songs.push_back(seqfix::song(tonics[i], bpms[i], 55 + i));
        auto p = seqfix::plan(7, "dominant", {}, {{"tempo_ratio", {0.97, 1.03}}});
        const auto t0 = std::chrono::steady_clock::now();
        auto r = albumSequence(tracksOf(ids, songs), p, nullptr, {});
        const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        CHECK(r.ok());
        std::printf("8 tracks: %.2f s, method %s, %zu orders, chosen %s, violations %zu, distance %.4f, percentile %.3f\n", secs,
                    r->method.c_str(), r->orders, joined(r->chosen.order).c_str(), r->chosen.total(), r->chosen.seamDistance,
                    r->chosen.percentile.value_or(-1));
        CHECK(r->method == "exhaustive" && r->orders == 40320);
        CHECK_MSG(secs < 30.0, std::to_string(secs) + " s");
        std::size_t sum = 0;
        for (const auto& [v, n] : r->distribution) sum += n;
        CHECK(sum == 40320);
        CHECK(r->curves.size() == 8 && r->curves[0].tempo && r->curves[0].density && r->curves[0].registerMean);
        const std::string once = albumSequenceJson(r.value()).dump();
        CHECK(once == albumSequenceJson(albumSequence(tracksOf(ids, songs), p, nullptr, {}).value()).dump());
        const Json j = albumSequenceJson(r.value());
        CHECK(j["schema"].asString() == kAlbumSequenceSchema && j["statement"].asString() == kAlbumSequenceStatement);
        CHECK(j["chosen"]["violations"]["total"].isNumber() && j["current"]["percentile"].isNumber());
    }
    std::printf("album_sequence_check: OK\n");
    return 0;
}
