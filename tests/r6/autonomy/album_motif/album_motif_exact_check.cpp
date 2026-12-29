// MG-2674 (extends MG-703) core.album_motif_map_exact_sites: exact per-site coverage, the exact/transposed/no recurrence
// classification, the reported expected count and band, and the whole artifact on repeat. Synthetic songs only: "planted"
// has one track "plant" carrying the MG-703 five-note test motif at bars 2 (unchanged), 6 (+5) and 10 (-3), and no other
// notes; "noop" holds one C4 for 12 bars (no interval, so no interval pool and no occurrence). Default chance options
// (1,000 draws, seed 20261203). Asserts: exactly 3 whole uses on "plant" with bar, form, type, semitones and voice; the
// classification exact, transposed, transposed; the no-op song with 0 occurrences, chance rate null and not searched;
// expected count = sum of the per-song chance rates (1e-12) and band upper count = the Poisson-binomial upper end of
// those rates; the dump of the map built again from fresh inputs is byte-identical. No product change.
// Usage: album_motif_exact_check
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "album_motif_fixture.h"
#include "midigenesis/analysis/album_motif_map.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

struct Site { int bar; int semitones; const char* cls; };
const std::vector<Site> kSites = {{2, 0, "exact"}, {6, 5, "transposed"}, {10, -3, "transposed"}};

std::vector<int> shifted(int by) {
    std::vector<int> p = motiffix::kPitches;
    for (auto& x : p) x += by;
    return p;
}

Composition plantedSong() {
    Composition c;
    const int ppq = c.timeMap.ppq();
    for (const auto& s : kSites) motiffix::plant(c, "plant", motiffix::motifNotes(ppq, shifted(s.semitones)), s.bar);
    return c;
}

Composition noopSong() {
    Composition c;
    Track t;
    t.id = 1;
    t.name = "drone";
    t.role = TrackRole::Lead;
    t.channel = 0;
    Note n;
    n.start = 0;
    n.duration = c.timeMap.barToTick(12);
    n.pitch = 60;
    n.velocity = 80;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

// FR-003: exact = prime, 0 semitones, type exact or reharmonised; transposed = type transposed, semitones != 0.
std::string classify(const AlbumMotifOccurrence& o) {
    if (o.form == MotifForm::Prime && o.semitones == 0 && (o.type == "exact" || o.type == "reharmonised")) return "exact";
    if (o.type == "transposed" && o.semitones != 0) return "transposed";
    return "other";
}

std::string buildDump() {
    const Composition a = plantedSong(), b = noopSong();
    Composition probe;
    auto r = albumMotifMap({{"planted", &a}, {"noop", &b}}, {{"HOOK", motiffix::motifNotes(probe.timeMap.ppq())}});
    return r.ok() ? albumMotifMapJson(r.value()).dump(2) : std::string("error: ") + r.error().message;
}

}  // namespace

MG_TEST_MAIN(album_motif_exact_check) {
    const Composition planted = plantedSong(), noop = noopSong();
    const auto motif = motiffix::motifNotes(planted.timeMap.ppq());
    auto r = albumMotifMap({{"planted", &planted}, {"noop", &noop}}, {{"HOOK", motif}});
    CHECK_MSG(r.ok(), r.ok() ? "" : r.error().message);
    CHECK(r->motifs.size() == 1);
    const auto& m = r->motifs[0];
    CHECK(m.status == "searched" && m.cells.size() == 2);
    const auto& cell = m.cells[0];

    // US1: exactly the planted whole uses on "plant".
    std::vector<const AlbumMotifOccurrence*> whole;
    for (const auto& o : cell.occurrences)
        if (o.track == "plant" && o.type != "fragmented") whole.push_back(&o);
    for (const auto* o : whole)
        std::printf("whole use: bar %d form %s type %s semitones %d voice %s\n", o->bar, motifFormName(o->form), o->type.c_str(),
                    o->semitones, o->voice.c_str());
    CHECK_MSG(whole.size() == kSites.size(), "whole uses on plant: " + std::to_string(whole.size()));
    for (const auto& s : kSites) {
        const AlbumMotifOccurrence* hit = nullptr;
        for (const auto* o : whole)
            if (o->bar == s.bar) hit = o;
        CHECK_MSG(hit != nullptr, "no whole use at bar " + std::to_string(s.bar));
        CHECK_MSG(hit->form == MotifForm::Prime, "bar " + std::to_string(s.bar) + " form " + motifFormName(hit->form));
        CHECK_MSG(hit->semitones == s.semitones, "bar " + std::to_string(s.bar) + " semitones " + std::to_string(hit->semitones));
        CHECK_MSG(hit->voice == "top1", "bar " + std::to_string(s.bar) + " voice " + hit->voice);
        CHECK_MSG(hit->track == "plant" && hit->barLast >= hit->bar, "bar " + std::to_string(s.bar));
        CHECK_MSG(classify(*hit) == s.cls, "bar " + std::to_string(s.bar) + " class " + classify(*hit) + " type " + hit->type);
    }
    CHECK(cell.wholeUses == kSites.size());
    CHECK(cell.found && cell.chanceRate.has_value());

    // US2: the no-op song.
    const auto& none = m.cells[1];
    CHECK(none.song == "noop" && none.measured);
    CHECK(none.occurrences.empty() && none.wholeUses == 0 && none.fragments == 0 && !none.found);
    CHECK(!none.chanceRate.has_value());
    CHECK(m.coverage.songsSearched == 1);

    // US3: expected count and band from the per-song rates.
    std::vector<double> rates;
    double sum = 0.0;
    for (const auto& c : m.cells)
        if (c.measured && c.chanceRate) {
            rates.push_back(*c.chanceRate);
            sum += *c.chanceRate;
        }
    CHECK(rates.size() == 1);
    std::printf("expected count %.12f, sum of rates %.12f, band upper %zu\n", m.coverage.expectedCount, sum, m.coverage.bandUpperCount);
    CHECK(std::fabs(m.coverage.expectedCount - sum) <= 1e-12);
    CHECK(m.coverage.bandUpperCount == poissonBinomialUpper(rates, r->options.band));
    // FR-005 without the product's function: with one song the count is 0 or 1, so the smallest c with P(X <= c) >= 0.95 is 0
    // when the song's chance rate is at most 0.05, else 1.
    CHECK(r->options.band == 0.95);
    CHECK(m.coverage.bandUpperCount == (rates[0] <= 0.05 + 1e-12 ? 0u : 1u));
    const Json j = albumMotifMapJson(r.value());
    const Json& cov = j["motifs"].asArray()[0]["coverage"];
    CHECK(std::fabs(cov["expected_count"].asDouble() - sum) <= 1e-12);
    CHECK(cov["songs_searched"].asInt() == 1);
    CHECK(j["motifs"].asArray()[0]["cells"].asArray()[1]["chance_rate"].isNull());

    // US3: whole artifact on repeat, fresh inputs each time.
    const std::string first = j.dump(2), again = buildDump();
    CHECK_MSG(first == again, "artifact differs on repeat");
    CHECK(again == buildDump());

    std::printf("album_motif_exact_check: OK\n");
    return 0;
}
