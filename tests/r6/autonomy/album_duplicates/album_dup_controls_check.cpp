// MG-2704 core.album_dup_controls: the controls of the album near-duplicate guard. Album of frozen plan item 004 songs
// main-01..main-04 (ids one..four): every song has a transpose, time_scale and mode_change probe; each probe differs
// from its source; all transpose and time_scale probes are caught by the unchanged MG-746 guard and the mode_change
// miss rate is printed; miss rates equal missed / count. Palette rows: 6, sorted and disjoint program lists, overlap =
// shared / union; a built pair (programs 0, 33 / 0, 48 + drums) gives shared [0], only_a [33], only_b [48], overlap 1/3;
// a pair with no pitched track gives a null overlap. Baseline: album one, two, one again (whole flag on the copy pair):
// count = clear pairs, max below every whole threshold, every whole flag margin > 0. Mask: main-02 and main-04 with a
// declared motif used 4 times each: removed == inside == 20, mask_exact; the unrelated-copy control is caught.
// Planted faults, each rejected: an identity probe (probe_unchanged, counted missed); a flagged pair counted in the
// baseline (a whole flag margin drops to 0 or below); a mask that removes one note outside a use (mask_exact false); a
// copy masked away (the copied notes declared a motif) reads missed, also when the pair was flagged before the copy; a
// song whose mode_change copy has the same notes is probe_unchanged and counted missed in the album's miss rate.
// Edge cases: a one-song album (probes run, palette and baseline empty, unrelated copy not_applicable); a drums-only
// song (probes not_applicable). Rerun byte-identical; the four-song album under 60 s. FR-008: after the controls every
// song has the same notes and track order and the album the same order (code plant planted-2704-song-changed.patch).
// Usage: album_dup_controls_check <tests/fixtures>
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "album_dup_fixture.h"
#include "midigenesis/analysis/album_duplicate_controls.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

namespace {

bool sameNotes(const Composition& a, const Composition& b) {
    if (a.tracks.size() != b.tracks.size()) return false;
    for (std::size_t i = 0; i < a.tracks.size(); ++i)
        if (!(a.tracks[i].notes == b.tracks[i].notes)) return false;
    return true;
}

// The baseline check the controls promise: every whole flag sits above the baseline maximum.
bool marginsPositive(const DupBaseline& b) {
    for (const auto& m : b.margins)
        if (m.kind == "whole" && (!m.margin || *m.margin <= 0.0)) return false;
    return true;
}

// The motif four times back to back from 1-based `bar` on track "motif": exact, +2, exact, -3 (as core.r6_album_dup_mask).
void plantRun(Composition& c, int bar) {
    const int ppq = c.timeMap.ppq();
    const Tick barLen = c.timeMap.barToTick(1);
    const int shifts[] = {0, 2, 0, -3};
    for (int i = 0; i < 4; ++i) {
        std::vector<int> p = motiffix::kPitches;
        for (auto& x : p) x += shifts[i];
        auto notes = motiffix::motifNotes(ppq, p);
        for (auto& n : notes) n.start += i * 2 * barLen;
        motiffix::plant(c, "motif", notes, bar);
    }
}

Track simpleTrack(StableId id, int program, int channel, TrackRole role, int basePitch) {
    Track t;
    t.id = id;
    t.name = "t" + std::to_string(id);
    t.program = program;
    t.channel = channel;
    t.role = role;
    for (int i = 0; i < 8; ++i) {
        Note n;
        n.start = i * 480;
        n.duration = 480;
        n.pitch = basePitch + (i % 4);
        t.notes.push_back(n);
    }
    return t;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_dup_controls_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: album_dup_controls_check <tests/fixtures>\n");
        return 2;
    }
    const fs::path songsDir = fs::path(argv[1]) / "r6/main/songs";
    std::vector<Composition> base;
    for (const char* n : {"main-01", "main-02", "main-03", "main-04"}) {
        auto c = dupfix::compileSong(songsDir / (std::string(n) + ".mgl"));
        CHECK_MSG(c.has_value(), n);
        base.push_back(std::move(*c));
    }
    const char* ids[] = {"one", "two", "three", "four"};

    // ---- four-song album: probes, palette, baseline ----
    std::vector<AlbumSongInput> in;
    for (std::size_t i = 0; i < base.size(); ++i) in.push_back({ids[i], &base[i]});
    const std::vector<Composition> before = base;  // FR-008: the controls change no song and no album order
    const auto t0 = std::chrono::steady_clock::now();
    auto rep = albumDuplicates(in, {});
    CHECK_MSG(rep.ok(), rep.ok() ? "" : rep.error().message);
    auto ctl = albumDuplicateControls(in, {}, rep.value());
    CHECK_MSG(ctl.ok(), ctl.ok() ? "" : ctl.error().message);
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("four-song album with controls: %.1f s\n", secs);
    CHECK(secs < 60.0);
    for (std::size_t i = 0; i < base.size(); ++i) {
        CHECK_MSG(in[i].id == ids[i] && in[i].song == &base[i], "FR-008: album order changed");
        CHECK_MSG(sameNotes(base[i], before[i]), std::string("FR-008: the controls changed song ") + ids[i]);
        for (std::size_t t = 0; t < base[i].tracks.size(); ++t)
            CHECK_MSG(base[i].tracks[t].id == before[i].tracks[t].id && base[i].tracks[t].name == before[i].tracks[t].name,
                      std::string("FR-008: track order changed in ") + ids[i]);
    }

    CHECK(ctl->probes.size() == 12);
    for (std::size_t i = 0; i < base.size(); ++i)
        for (DupProbeKind k : {DupProbeKind::Transpose, DupProbeKind::TimeScale, DupProbeKind::ModeChange})
            CHECK_MSG(!sameNotes(base[i], dupProbe(base[i], k)), std::string(ids[i]) + " " + dupProbeKindName(k));
    for (const auto& p : ctl->probes) {
        std::printf("  probe %s %s: %s (%zu flags)\n", p.song.c_str(), dupProbeKindName(p.kind), p.outcome.c_str(),
                    p.flags.size());
        CHECK(p.outcome == "caught" || p.outcome == "missed");
        CHECK((p.outcome == "caught") == !p.flags.empty());
        if (p.kind != DupProbeKind::ModeChange) CHECK_MSG(p.outcome == "caught", p.song + " " + dupProbeKindName(p.kind));
    }
    for (std::size_t k = 0; k < 3; ++k) {
        const auto& mr = ctl->missRates[k];
        CHECK(mr.count == 4 && mr.rate.has_value());
        CHECK(std::abs(*mr.rate - static_cast<double>(mr.missed) / 4.0) < 1e-9);
    }
    std::printf("miss rates: transpose %.3f, time_scale %.3f, mode_change %.3f\n", *ctl->missRates[0].rate,
                *ctl->missRates[1].rate, *ctl->missRates[2].rate);
    CHECK(ctl->missRates[0].missed == 0 && ctl->missRates[1].missed == 0);

    CHECK(ctl->palette.size() == 6);
    for (const auto& r : ctl->palette) {
        CHECK(std::is_sorted(r.shared.begin(), r.shared.end()) && std::is_sorted(r.onlyA.begin(), r.onlyA.end()));
        const std::size_t uni = r.shared.size() + r.onlyA.size() + r.onlyB.size();
        CHECK(uni > 0 && r.overlap);
        CHECK(std::abs(*r.overlap - static_cast<double>(r.shared.size()) / static_cast<double>(uni)) < 1e-6);
        for (int p : r.onlyA) CHECK(std::find(r.onlyB.begin(), r.onlyB.end(), p) == r.onlyB.end());
    }
    {
        std::size_t clear = 0;
        for (const auto& p : rep->pairs) clear += p.verdict == "clear";
        CHECK(ctl->baseline.reprs[0].count == clear);
    }

    // ---- built palette pair and an empty palette ----
    {
        Composition a, b, e;
        a.tracks = {simpleTrack(1, 0, 0, TrackRole::Lead, 60), simpleTrack(2, 33, 1, TrackRole::Bass, 40)};
        b.tracks = {simpleTrack(1, 0, 0, TrackRole::Lead, 62), simpleTrack(2, 48, 2, TrackRole::Pad, 55),
                    simpleTrack(3, 0, kPercussionChannel, TrackRole::Drums, 36)};
        e.tracks = {simpleTrack(1, 0, kPercussionChannel, TrackRole::Drums, 36)};
        std::vector<AlbumSongInput> small = {{"a", &a}, {"b", &b}, {"e", &e}};
        auto r = albumDuplicates(small, {});
        CHECK(r.ok());
        auto c = albumDuplicateControls(small, {}, r.value());
        CHECK_MSG(c.ok(), c.ok() ? "" : c.error().message);
        CHECK(c->palette.size() == 3);
        const auto& ab = c->palette[0];
        CHECK(ab.shared == std::vector<int>({0}) && ab.onlyA == std::vector<int>({33}) && ab.onlyB == std::vector<int>({48}));
        CHECK(!ab.drumsA && ab.drumsB && ab.overlap && std::abs(*ab.overlap - 0.333333) < 1e-6);
        // Drums-only song e: palette overlap with nothing pitched in e is shared / union of a's programs (0); e vs e not
        // built, so check the drums-only probes instead.
        std::size_t na = 0;
        for (const auto& p : c->probes)
            if (p.song == "e") {
                CHECK(p.outcome == "not_applicable" && !p.reason.empty());
                ++na;
            }
        CHECK(na == 3);
        CHECK(c->missRates[0].count == 2);
        // A pair where neither song has a pitched track: null overlap.
        Composition e2 = e;
        std::vector<AlbumSongInput> drums = {{"e", &e}, {"e2", &e2}};
        auto rd = albumDuplicates(drums, {});
        CHECK(rd.ok());
        auto cd = albumDuplicateControls(drums, {}, rd.value());
        CHECK(cd.ok() && cd->palette.size() == 1 && !cd->palette[0].overlap);
        CHECK(albumDuplicateControlsJson(cd.value())["palette"].asArray()[0]["overlap"].isNull());
    }

    // ---- baseline with a whole flag; planted fault: the flagged pair counted ----
    {
        std::vector<AlbumSongInput> dupIn = {{"one", &base[0]}, {"two", &base[1]}, {"again", &base[0]}};
        auto r = albumDuplicates(dupIn, {});
        CHECK(r.ok());
        const DupBaseline b = dupBaseline(r.value());
        bool wholeFlag = false;
        for (const auto& m : b.margins) wholeFlag |= m.kind == "whole";
        CHECK(wholeFlag);
        for (std::size_t k = 0; k < 3; ++k)
            if (b.reprs[k].max) CHECK(*b.reprs[k].max < albumDupThresholds()[k].whole);
        CHECK(marginsPositive(b));
        AlbumDupReport planted = r.value();
        for (auto& p : planted.pairs)
            if (!p.flags.empty()) p.verdict = "clear";
        CHECK_MSG(!marginsPositive(dupBaseline(planted)), "planted: a flagged pair counted in the baseline was accepted");
        // All pairs flagged: empty baseline, null margins.
        std::vector<AlbumSongInput> twin = {{"one", &base[0]}, {"again", &base[0]}};
        auto rt = albumDuplicates(twin, {});
        CHECK(rt.ok() && rt->verdict == "flagged");
        const DupBaseline bt = dupBaseline(rt.value());
        CHECK(bt.reprs[0].count == 0 && !bt.reprs[0].max && !bt.reprs[0].median);
        for (const auto& m : bt.margins) CHECK(!m.margin);
    }

    // ---- planted fault: an identity probe ----
    {
        auto row = dupProbeRow("one", base[0], base[0], DupProbeKind::Transpose);
        CHECK(row.ok() && row->outcome == "probe_unchanged" && row->flags.empty());
        // The same through the album controls: a song in C major that only plays C, D, F and G has none of the notes a
        // mode change moves, so its mode_change copy is unchanged and counts as missed.
        Composition plain = base[0];
        plain.key = {0, "major"};
        const int kept[] = {0, 2, 5, 7};
        for (auto& t : plain.tracks)
            if (t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel)
                for (auto& n : t.notes) n.pitch = n.pitch / 12 * 12 + kept[n.pitch % 4];
        std::vector<AlbumSongInput> songs = {{"plain", &plain}, {"two", &base[1]}};
        auto r = albumDuplicates(songs, {});
        CHECK(r.ok());
        auto c = albumDuplicateControls(songs, {}, r.value());
        CHECK_MSG(c.ok(), c.ok() ? "" : c.error().message);
        std::size_t missedTwo = 0, unchanged = 0;
        for (const auto& p : c->probes) {
            if (p.kind != DupProbeKind::ModeChange) continue;
            if (p.song == "plain") {
                CHECK_MSG(p.outcome == "probe_unchanged" && p.flags.empty(), p.outcome);
                ++unchanged;
            } else {
                missedTwo += p.outcome == "missed";
            }
        }
        CHECK(unchanged == 1 && c->missRates[2].count == 2 && c->missRates[2].missed == 1 + missedTwo);
        CHECK(c->missRates[2].rate && std::abs(*c->missRates[2].rate - static_cast<double>(1 + missedTwo) / 2.0) < 1e-9);
    }

    // ---- mask specificity and the unrelated-copy control ----
    {
        Composition a = base[1], b = base[3];
        plantRun(a, 5);
        plantRun(b, 13);
        const AlbumMotifInput hook{"HOOK", motiffix::motifNotes(a.timeMap.ppq())};
        std::vector<AlbumSongInput> songs = {{"two", &a}, {"four", &b}};
        auto r = albumDuplicates(songs, {hook});
        CHECK(r.ok());
        auto c = albumDuplicateControls(songs, {hook}, r.value());
        CHECK_MSG(c.ok(), c.ok() ? "" : c.error().message);
        CHECK(c->mask.size() == 2);
        for (const auto& m : c->mask) {
            std::printf("mask %s: removed %zu inside %zu\n", m.song.c_str(), m.removed, m.inside);
            CHECK(m.exact && m.removed == 20 && m.inside == 20);
        }
        std::printf("unrelated copy: %s %s %s bars %d-%d %s\n", c->unrelatedCopy.outcome.c_str(),
                    c->unrelatedCopy.track.c_str(), c->unrelatedCopy.label.c_str(), c->unrelatedCopy.bar,
                    c->unrelatedCopy.barLast, c->unrelatedCopy.reason.c_str());
        CHECK(r->pairs.size() == 1 && r->pairs[0].verdict == "clear" && r->pairs[0].flags.empty());
        CHECK(c->unrelatedCopy.outcome == "caught" && c->unrelatedCopy.priorVerdict == "clear");
        CHECK(albumDuplicateControlsJson(c.value())["unrelated_copy"]["prior_verdict"].asString() == "clear");

        // The copied notes declared a motif: the mask takes the copy away and the control reads missed. The report given
        // is the one without that motif, so the control picks the same passage.
        AlbumMotifInput copied{"COPIED", {}};
        const Tick from = a.timeMap.barToTick(c->unrelatedCopy.bar - 1), to = a.timeMap.barToTick(c->unrelatedCopy.barLast);
        for (const auto& t : a.tracks)
            if (t.name == c->unrelatedCopy.track)
                for (const auto& n : t.notes)
                    if (n.start >= from && n.start < to) copied.notes.push_back(n);
        CHECK(copied.notes.size() >= 16);
        auto away = albumDuplicateControls(songs, {hook, copied}, r.value());
        CHECK_MSG(away.ok(), away.ok() ? "" : away.error().message);
        CHECK(away->unrelatedCopy.track == c->unrelatedCopy.track && away->unrelatedCopy.bar == c->unrelatedCopy.bar);
        CHECK_MSG(away->unrelatedCopy.outcome == "missed", away->unrelatedCopy.outcome);

        // The same pair with itself: flagged before the copy. The copy is caught by its own flags; masked away it is
        // missed, although the pair still has flags.
        const Composition again = a;
        std::vector<AlbumSongInput> twins = {{"two", &a}, {"again", &again}};
        auto rt = albumDuplicates(twins, {hook});
        CHECK(rt.ok() && rt->pairs.size() == 1 && rt->pairs[0].verdict == "flagged");
        auto seen = albumDuplicateControls(twins, {hook}, rt.value());
        CHECK_MSG(seen.ok(), seen.ok() ? "" : seen.error().message);
        CHECK(seen->unrelatedCopy.outcome == "caught" && seen->unrelatedCopy.priorVerdict == "flagged");
        auto still = albumDuplicates(twins, {hook, copied});
        CHECK(still.ok() && still->pairs[0].verdict == "flagged");
        auto hidden = albumDuplicateControls(twins, {hook, copied}, rt.value());
        CHECK_MSG(hidden.ok(), hidden.ok() ? "" : hidden.error().message);
        CHECK_MSG(hidden->unrelatedCopy.outcome == "missed" && hidden->unrelatedCopy.priorVerdict == "flagged", hidden->unrelatedCopy.outcome);

        // Planted: a mask that removes one note outside every use.
        AlbumMotifOptions opt;
        opt.chanceDraws = 0;
        auto map = albumMotifMap(songs, {hook}, opt);
        CHECK(map.ok());
        const auto& occ = map->motifs[0].cells[0].occurrences;
        Composition over = maskMotifOccurrences(a, occ);
        bool removedExtra = false;
        for (auto& t : over.tracks)
            if (t.name != "motif" && !t.notes.empty()) {
                t.notes.pop_back();
                removedExtra = true;
                break;
            }
        CHECK(removedExtra);
        CHECK(dupMaskRow("two", a, maskMotifOccurrences(a, occ), occ).exact);
        CHECK_MSG(!dupMaskRow("two", a, over, occ).exact, "planted: a mask removing an extra note was accepted");
    }

    // ---- one-song album ----
    {
        std::vector<AlbumSongInput> one = {{"one", &base[0]}, {"none", nullptr}};
        auto r = albumDuplicates(one, {});
        CHECK(r.ok() && r->verdict == "too_few_songs");
        auto c = albumDuplicateControls(one, {}, r.value());
        CHECK(c.ok());
        CHECK(c->probes.size() == 3 && c->palette.empty() && c->baseline.reprs[0].count == 0);
        CHECK(c->unrelatedCopy.outcome == "not_applicable" && c->mask.size() == 1);
    }

    // ---- rerun byte-identical ----
    auto ctl2 = albumDuplicateControls(in, {}, rep.value());
    CHECK(ctl2.ok());
    CHECK(albumDuplicateControlsJson(ctl.value()).dump() == albumDuplicateControlsJson(ctl2.value()).dump());
    const Json j = albumDuplicateControlsJson(ctl.value());
    CHECK(j["schema"].asString() == kAlbumDupControlsSchema && !j["statement"].asString().empty());

    std::printf("album_dup_controls_check: OK\n");
    return 0;
}
