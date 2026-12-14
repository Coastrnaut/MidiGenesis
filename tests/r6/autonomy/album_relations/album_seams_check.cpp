// MG-759 (R6-100) core.r6_album_seams: song-to-song seams measured like section seams.
//   US2-1 / SC-003: every seam lists the nine album seam metrics; the six frozen ids equal the MG-756 seamReport value
//         of the one boundary of the joined 4-bar windows (and its unknown reason when undefined);
//   US2-2 register_leap: seam 3-4 field pitch_jump fails (planted octave shift of song 4's opening) and no other seam
//         field fails;
//   US2-3: a song shorter than 4 bars is its whole window and the seam says window_short;
//   US2-4 / SC-004: two runs give byte-identical JSON, equal to golden/ok3.json;
//   US2-5: an empty window gives not_measured (empty_window) for the six seam ids, never pass;
//   FR-008: the nine album_seam.* ids are album-scope descriptors with unchecked cards, not in the per-song registry.
// Usage: album_seams_check <albums dir> <plan item 004 songs dir> <golden dir> [--write-golden | --probe]
//   --write-golden rewrites golden/ok3.json (review the diff); --probe prints the keys, tempi and seam values of the 24
//   songs in order (fixture design aid). Neither runs in CTest.
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <string>

#include "album_fixture.h"
#include "midigenesis/analysis/seam_metrics.h"

namespace {
using namespace mg;
using namespace mg::analysis;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

int probe(const reltest::fs::path& songs) {
    std::vector<std::pair<std::string, Composition>> all;
    for (int i = 1; i <= 24; ++i) {
        char n[16];
        std::snprintf(n, sizeof n, "main-%02d", i);
        auto c = reltest::compileSong(songs / (std::string(n) + ".mgl"));
        if (!c) continue;
        const auto k = measureKeys(*c, *c);
        std::printf("%s key %d %s bars %d bpm0 %.3f bpmEnd %.3f\n", n, k.before ? k.before->tonic : -1,
                    k.before ? k.before->scale.c_str() : "-", c->totalBars(), c->timeMap.bpmAt(0), c->timeMap.bpmAt(c->endTick() - 1));
        all.push_back({n, *c});
    }
    for (std::size_t i = 0; i + 1 < all.size(); ++i) {
        const auto s = measureSeam(album::PairRelation{}, all[i].second, all[i + 1].second);
        std::printf("%s->%s", all[i].first.c_str(), all[i + 1].first.c_str());
        for (const auto& [id, m] : s.metrics)
            std::printf(" %s=%s", id.c_str(), m.value ? std::to_string(*m.value).c_str() : m.outcome.reason.c_str());
        std::printf("\n");
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_seams_check, int argc, char** argv) {
    if (argc < 4) {
        std::printf("usage: album_seams_check <albums dir> <songs dir> <golden dir> [--write-golden | --probe]\n");
        return 2;
    }
    const reltest::fs::path albums(argv[1]), songs(argv[2]), golden(argv[3]);
    const std::string mode = argc > 4 ? argv[4] : "";
    if (mode == "--probe") return probe(songs);
    const auto load = [&](const std::string& n) {
        auto a = reltest::loadAlbum(albums, songs, n);
        if (!a.error.empty()) fail(a.error);
        return a;
    };

    // US2-1 / SC-003 and US2-4 / SC-004 on ok3
    {
        auto a = load("ok3");
        for (std::size_t i = 0; i + 1 < a.songs.size(); ++i) {
            const auto s = measureSeam(album::PairRelation{}, a.songs[i], a.songs[i + 1]);
            const std::string at = "ok3 seam " + std::to_string(i + 1);
            EXPECT(s.metrics.size() == album::albumSeamFieldIds().size(), at + ": nine metrics");
            EXPECT(s.barsBefore == kAlbumSeamWindowBars && s.barsAfter == kAlbumSeamWindowBars && !s.windowShort, at + ": 4-bar windows");
            const auto rep = seamReport(seamWindowComposition(a.songs[i], a.songs[i + 1]));
            EXPECT(rep.boundaries.size() == 1, at + ": the joined windows have one boundary");
            if (rep.boundaries.size() != 1) continue;
            const auto& b = rep.boundaries.front();
            std::size_t defined = 0;
            for (const auto& full : seamMetricIds()) {
                const std::string id = full.substr(5);
                const auto it = s.metrics.find(id);
                if (it == s.metrics.end()) {
                    fail(at + ": missing " + id);
                    continue;
                }
                if (auto v = b.values.find(full); v != b.values.end()) {
                    ++defined;
                    EXPECT(it->second.value && *it->second.value == v->second, at + ": " + id + " equals the section-seam value");
                } else {
                    EXPECT(!it->second.value && it->second.outcome.outcome == "not_measured" &&
                               it->second.outcome.reason == b.unknown.at(full),
                           at + ": " + id + " not_measured with the seam report's reason");
                }
            }
            EXPECT(defined >= 3, at + ": at least three seam values defined");
            for (const auto* id : {"key_distance_fifths", "key_profile_distance", "tempo_ratio"})
                EXPECT(s.metrics.at(id).value.has_value(), at + ": " + id + " measured");
        }
        const auto plan = a.plan ? *a.plan : album::defaultRelationPlan(a.songs.size());
        auto r1 = relationsReport(plan, "album", a.inputs());
        auto r2 = relationsReport(plan, "album", a.inputs());
        EXPECT(r1.ok() && r2.ok(), "ok3: reports");
        if (r1.ok() && r2.ok()) {
            const std::string j1 = relationsReportToJson(r1.value()).dump(2) + "\n";
            const std::string j2 = relationsReportToJson(r2.value()).dump(2) + "\n";
            EXPECT(j1 == j2, "ok3: byte-identical JSON on a second run");
            const auto gp = golden / "ok3.json";
            if (mode == "--write-golden") {
                std::ofstream(gp, std::ios::binary) << j1;
                std::printf("wrote %s\n", gp.string().c_str());
            } else {
                EXPECT(reltest::readText(gp) == j1, "ok3: JSON equals golden/ok3.json (rerun with --write-golden and review)");
            }
        }
    }
    // US2-2 register_leap
    {
        auto a = load("register_leap");
        if (a.plan && a.songs.size() == 4) {
            auto r = relationsReport(*a.plan, "album", a.inputs());
            EXPECT(r.ok() && r->outcome == "fail", "register_leap: outcome fail");
            if (r.ok()) {
                for (const auto& s : r->seams)
                    for (const auto& [id, m] : s.metrics) {
                        const bool planted = s.position == 3 && id == "pitch_jump";
                        if (planted) EXPECT(m.outcome.outcome == "fail", "register_leap: seam 3-4 pitch_jump fails");
                        else EXPECT(m.outcome.outcome != "fail", "register_leap: no other failure (seam " + std::to_string(s.position) + " " + id + ")");
                    }
                for (const auto& p : r->pairs)
                    EXPECT(p.keyOutcome.outcome != "fail" && p.tempoOutcome.outcome != "fail", "register_leap: no pair failure");
            }
        } else {
            fail("register_leap: four songs and a plan");
        }
    }
    // US2-3 short song
    {
        auto a = load("free_all");
        if (a.songs.size() >= 2) {
            Composition shortSong = a.songs[0];
            reltest::plant(shortSong, Json::parse(R"({"op": "truncate", "bars": 2})").value());
            const auto s = measureSeam(album::PairRelation{}, shortSong, a.songs[1]);
            EXPECT(s.windowShort && s.barsBefore == 2 && s.barsAfter == kAlbumSeamWindowBars, "short song: whole song window, window_short");
            const auto s2 = measureSeam(album::PairRelation{}, a.songs[1], shortSong);
            EXPECT(s2.windowShort && s2.barsAfter == 2, "short next song: window_short");
            // US2-5 empty window
            Composition empty = a.songs[1];
            for (auto& t : empty.tracks) t.notes.clear();
            empty.sections.clear();
            const auto e = measureSeam(album::PairRelation{}, a.songs[0], empty);
            for (const auto& full : seamMetricIds()) {
                const auto& m = e.metrics.at(full.substr(5));
                EXPECT(m.outcome.outcome == "not_measured" && m.outcome.reason == "empty_window" && !m.value, "empty window: " + full + " not_measured");
            }
            album::PairRelation banded;
            banded.seams["pitch_jump"] = {0.0, 100.0};
            const auto eb = measureSeam(banded, a.songs[0], empty);
            EXPECT(eb.metrics.at("pitch_jump").outcome.outcome == "not_measured", "empty window with a band: never pass");
        }
    }
    // FR-008 registry
    {
        const auto& specs = albumSeamMetricSpecs();
        EXPECT(specs.size() == album::albumSeamFieldIds().size(), "nine album seam specs");
        for (const auto& s : specs) {
            EXPECT(s.id.rfind("album_seam.", 0) == 0 && s.family == "album_seam", "album seam id and family: " + s.id);
            EXPECT(s.card.status == EvidenceStatus::Unchecked && s.kind == MetricKind::Descriptor && !s.source.empty(), "unchecked descriptor: " + s.id);
            EXPECT(findMetricSpec(s.id) == nullptr, "not in the per-song registry: " + s.id);
        }
    }

    if (failures) {
        std::printf("album_seams_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("album_seams_check: OK (ok3 seams equal the section seams, register_leap, short and empty windows, golden, registry)\n");
    return 0;
}
