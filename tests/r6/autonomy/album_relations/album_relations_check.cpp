// MG-759 (R6-100) core.r6_album_relations: declared song-to-song key and tempo relations checked against the music.
//   US1-1 ok3: every declared pair field passes with its measured value; outcome pass;
//   US1-2 wrong_key: pair 2-3 field key fails (declared dominant, realised tritone) and nothing else fails;
//   US1-3 tempo_jump: pair 1-2 field tempo fails with the measured ratio outside the band; nothing else fails;
//   US1-4 / SC-005 declared_mismatch: a declared KEY field that differs from the notes changes nothing (keys from the
//         notes only);
//   US1-5 / SC-002 free_all: every field `measured`, 0 pass/fail, every measurement present;
//   US1-6 invalid plans refused with the named ws.album.relations.* code and no report;
//   US1-7 no plan: the default plan (all free), plan_source default;
//   edge cases: half/double time within 3%, the tempo at the end of a tempo map, a track without music
//   (not_measured no_music), fewer than two produced tracks (not_applicable), relation rules on chosen keys.
// Usage: album_relations_check <albums dir> <plan item 004 songs dir>
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "album_fixture.h"
#include "midigenesis/composer/album.h"

namespace {
using namespace mg;
using namespace mg::analysis;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

// Every field outcome except the named ones is not `fail`.
void onlyFails(const RelationsReport& r, const std::string& name, const std::vector<std::string>& allowed) {
    const auto allowedHas = [&](const std::string& k) {
        for (const auto& a : allowed)
            if (a == k) return true;
        return false;
    };
    for (const auto& p : r.pairs) {
        const std::string pk = "pair " + std::to_string(p.position) + "-" + std::to_string(p.position + 1);
        if (p.keyOutcome.outcome == "fail") EXPECT(allowedHas(pk + " key"), name + ": unexpected fail " + pk + " key");
        if (p.tempoOutcome.outcome == "fail") EXPECT(allowedHas(pk + " tempo"), name + ": unexpected fail " + pk + " tempo");
    }
    for (const auto& s : r.seams)
        for (const auto& [id, m] : s.metrics)
            if (m.outcome.outcome == "fail")
                EXPECT(allowedHas("seam " + std::to_string(s.position) + "-" + std::to_string(s.position + 1) + " " + id),
                       name + ": unexpected seam fail " + std::to_string(s.position) + " " + id);
}

Result<RelationsReport> run(const reltest::FixtureAlbum& a) {
    const auto plan = a.plan ? *a.plan : album::defaultRelationPlan(a.songs.size());
    return relationsReport(plan, a.plan ? "album" : "default", a.inputs());
}

std::string refusedCode(const std::string& planText, std::size_t tracks) {
    auto j = Json::parse(planText);
    if (!j.ok()) return "unparsed";
    auto p = album::parseRelationPlan(j.value());
    if (!p.ok()) return p.error().code;
    if (auto s = album::validateRelationPlan(p.value(), tracks); !s.ok()) return s.error().code;
    return "accepted";
}

}  // namespace

MG_TEST_MAIN_ARGS(album_relations_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: album_relations_check <albums dir> <songs dir>\n");
        return 2;
    }
    const reltest::fs::path albums(argv[1]), songs(argv[2]);
    const auto load = [&](const std::string& n) {
        auto a = reltest::loadAlbum(albums, songs, n);
        if (!a.error.empty()) fail(a.error);
        return a;
    };

    // US1-1 ok3
    {
        auto a = load("ok3");
        auto r = run(a);
        EXPECT(r.ok(), "ok3: report");
        if (r.ok()) {
            EXPECT(r->outcome == "pass", "ok3: outcome pass, got " + r->outcome);
            EXPECT(r->pairs.size() == 2 && r->seams.size() == 2, "ok3: two pairs and two seams");
            for (const auto& p : r->pairs) {
                EXPECT(p.keyOutcome.outcome == "pass", "ok3: pair key pass");
                EXPECT(p.tempoOutcome.outcome == "pass", "ok3: pair tempo pass");
                EXPECT(p.key.before && p.key.after && p.key.fifths && p.key.profileDistance, "ok3: key measurements present");
                EXPECT(p.ratio && p.bpmEnd && p.bpmStart, "ok3: tempo measurements present");
            }
            onlyFails(r.value(), "ok3", {});
        }
    }
    // US1-2 wrong_key
    {
        auto a = load("wrong_key");
        auto r = run(a);
        EXPECT(r.ok() && r->outcome == "fail", "wrong_key: outcome fail");
        if (r.ok() && r->pairs.size() == 3) {
            EXPECT(r->pairs[1].keyOutcome.outcome == "fail", "wrong_key: pair 2-3 key fails");
            EXPECT(r->pairs[1].key.before && r->pairs[1].key.after &&
                       ((r->pairs[1].key.after->tonic - r->pairs[1].key.before->tonic + 12) % 12) == 6,
                   "wrong_key: realised a tritone apart");
            onlyFails(r.value(), "wrong_key", {"pair 2-3 key"});
        } else {
            fail("wrong_key: three pairs");
        }
    }
    // US1-3 tempo_jump
    {
        auto a = load("tempo_jump");
        auto r = run(a);
        EXPECT(r.ok() && r->outcome == "fail", "tempo_jump: outcome fail");
        if (r.ok() && !r->pairs.empty()) {
            const auto& p = r->pairs[0];
            EXPECT(p.tempoOutcome.outcome == "fail", "tempo_jump: pair 1-2 tempo fails");
            EXPECT(p.ratio && (*p.ratio < p.tempoDeclared.min || *p.ratio > p.tempoDeclared.max), "tempo_jump: ratio outside the band");
            onlyFails(r.value(), "tempo_jump", {"pair 1-2 tempo"});
        }
    }
    // US1-4 / SC-005 declared_mismatch: same songs as ok3, one declared key field changed
    {
        auto base = load("ok3");
        auto a = load("declared_mismatch");
        auto rb = run(base);
        auto r = run(a);
        EXPECT(r.ok() && rb.ok(), "declared_mismatch: reports");
        if (r.ok() && rb.ok() && r->pairs.size() == rb->pairs.size()) {
            EXPECT(!(a.songs[1].key == base.songs[1].key), "declared_mismatch: the declared key field differs");
            for (std::size_t i = 0; i < r->pairs.size(); ++i) {
                EXPECT(r->pairs[i].key.before == rb->pairs[i].key.before && r->pairs[i].key.after == rb->pairs[i].key.after,
                       "declared_mismatch: keys follow the notes, pair " + std::to_string(i + 1));
                EXPECT(r->pairs[i].keyOutcome.outcome == rb->pairs[i].keyOutcome.outcome, "declared_mismatch: same key outcome");
            }
            EXPECT(r->outcome == "pass", "declared_mismatch: outcome follows the realised keys (pass)");
        }
    }
    // US1-5 / SC-002 free_all and US1-7 default plan
    {
        auto a = load("free_all");
        EXPECT(!a.plan, "free_all: no stored plan");
        auto r = run(a);
        EXPECT(r.ok(), "free_all: report");
        if (r.ok()) {
            EXPECT(r->planSource == "default", "free_all: plan_source default");
            EXPECT(r->outcome == "measured", "free_all: outcome measured, got " + r->outcome);
            std::size_t verdicts = 0;
            for (const auto& p : r->pairs) {
                for (const auto* f : {&p.keyOutcome, &p.tempoOutcome}) {
                    if (f->outcome == "pass" || f->outcome == "fail") ++verdicts;
                    EXPECT(f->outcome == "measured", "free_all: pair field measured");
                }
                EXPECT(p.key.fifths && p.ratio, "free_all: measurements present");
            }
            for (const auto& s : r->seams)
                for (const auto& [id, m] : s.metrics)
                    if (m.outcome.outcome == "pass" || m.outcome.outcome == "fail") ++verdicts;
            EXPECT(verdicts == 0, "free_all: 0 pass/fail outcomes");
            const Json j = relationsReportToJson(r.value());
            EXPECT(j["plan_source"].asString() == "default" && j["key_evidence"].asString() == "notes_only", "free_all: JSON states the default plan");
        }
    }
    // US1-6 invalid plans
    {
        const std::string s = R"("schema": "mg.album.relations/1")";
        EXPECT(refusedCode("{" + s + R"(, "pairs": [{"key": "tritone"}, {}]})", 3) == "ws.album.relations.relation", "unknown key relation");
        EXPECT(refusedCode("{" + s + R"(, "pairs": [{"tempo": {"relation": "faster"}}, {}]})", 3) == "ws.album.relations.relation", "unknown tempo relation");
        EXPECT(refusedCode("{" + s + R"(, "pairs": [{}]})", 3) == "ws.album.relations.pairs", "pair count mismatch");
        EXPECT(refusedCode("{" + s + R"(, "pairs": [{"tempo": {"relation": "band", "min": 1.2, "max": 0.9}}, {}]})", 3) == "ws.album.relations.band", "tempo band min > max");
        EXPECT(refusedCode("{" + s + R"(, "pairs": [{"tempo": {"relation": "band", "min": 0, "max": 0.9}}, {}]})", 3) == "ws.album.relations.band", "tempo ratio <= 0");
        EXPECT(refusedCode("{" + s + R"(, "pairs": [{"seams": {"pitch_jump": [5, 1]}}, {}]})", 3) == "ws.album.relations.band", "seam band min > max");
        EXPECT(refusedCode("{" + s + R"(, "pairs": [{"seams": {"loudness": [0, 1]}}, {}]})", 3) == "ws.album.relations.band", "unknown seam metric id");
        EXPECT(refusedCode(R"({"schema": "mg.album.relations/2", "pairs": []})", 1) == "ws.album.relations.schema", "wrong schema");
        EXPECT(refusedCode("{" + s + R"(, "pairs": [{"colour": "red"}, {}]})", 3) == "ws.album.relations.schema", "unknown field");
        EXPECT(refusedCode("{" + s + R"(, "pairs": [{}, {}]})", 3) == "accepted", "a valid plan is accepted");
        // nothing is checked for an invalid plan
        auto a = load("ok3");
        album::RelationPlan bad = album::defaultRelationPlan(2);
        auto r = relationsReport(bad, "file", a.inputs());
        EXPECT(!r.ok() && r.error().code == "ws.album.relations.pairs", "relationsReport refuses a plan with the wrong pair count");
        // the album JSON keeps a stored plan and refuses an invalid one
        auto aj = Json::parse(reltest::readText(albums / "cli_album_with_relations.json"));
        EXPECT(aj.ok(), "album fixture parses");
        if (aj.ok()) {
            auto al = album::albumFromJson(aj.value());
            EXPECT(al.ok() && al->relations && al->relations->pairs.size() == 2,
                   "album JSON carries its relations" + (al.ok() ? std::string() : ": " + al.error().code + " " + al.error().message));
            if (al.ok()) {
                EXPECT(album::validateAlbum(al.value()).ok(), "album with relations validates");
                auto back = album::albumFromJson(album::albumToJson(al.value()));
                EXPECT(back.ok() && back.value() == al.value(), "album relations round-trip");
                album::Album plain = al.value();
                plain.relations.reset();
                EXPECT(!album::albumToJson(plain).contains("relations"), "relations written only when set");
            }
            Json broken = aj.value();
            broken["relations"]["pairs"].mutArray()[0]["key"] = "tritone";
            auto bad2 = album::albumFromJson(broken);
            EXPECT(!bad2.ok() && bad2.error().code == "ws.album.relations.relation", "album JSON with an invalid plan refused");
        }
    }
    // edge cases
    {
        auto a = load("free_all");
        // half/double time: song 2 starts at exactly half the end tempo of song 1, then 5% off
        if (a.songs.size() >= 2) {
            album::PairRelation hd;
            hd.tempo.relation = "half_double";
            Composition b = a.songs[1];
            const double end = a.songs[0].timeMap.bpmAt(a.songs[0].endTick() - 1);
            reltest::plant(b, Json::parse(R"({"op": "tempo", "bpm": )" + std::to_string(end / 2.0) + "}").value());
            EXPECT(measurePair(hd, a.songs[0], b).tempoOutcome.outcome == "pass", "half time passes");
            reltest::plant(b, Json::parse(R"({"op": "tempo", "bpm": )" + std::to_string(end * 2.0 * 1.02) + "}").value());
            EXPECT(measurePair(hd, a.songs[0], b).tempoOutcome.outcome == "pass", "double time within 3% passes");
            reltest::plant(b, Json::parse(R"({"op": "tempo", "bpm": )" + std::to_string(end * 0.5 * 1.05) + "}").value());
            EXPECT(measurePair(hd, a.songs[0], b).tempoOutcome.outcome == "fail", "half time 5% off fails");
            // tempo map: a change in the last bar of song 1 is the realised end tempo
            Composition c = a.songs[0];
            const int bars = c.totalBars();
            c.timeMap.setTempo(c.timeMap.barToTick(std::max(0, bars - 1)), 90.0);
            const auto p = measurePair(album::PairRelation{}, c, a.songs[1]);
            EXPECT(p.bpmEnd && std::abs(*p.bpmEnd - 90.0) < 0.01, "tempo at the end of the tempo map");
            EXPECT(p.bpmStart && std::abs(*p.bpmStart - a.songs[1].timeMap.bpmAt(0)) < 1e-9, "tempo at tick 0 of the next song");
        }
        // a track without music
        if (a.songs.size() >= 3) {
            auto in = a.inputs();
            in[1].score = nullptr;
            auto twoMissing = in;
            twoMissing[2].score = nullptr;
            auto r = relationsReport(album::defaultRelationPlan(3), "default", twoMissing);
            EXPECT(r.ok() && r->outcome == "not_applicable", "two of three tracks without music: not_applicable");
            Composition extra = a.songs[2];
            in.push_back({"d", &extra});
            auto r2 = relationsReport(album::defaultRelationPlan(4), "default", in);
            EXPECT(r2.ok(), "no-music report");
            if (r2.ok() && r2->pairs.size() == 3) {
                EXPECT(r2->pairs[0].keyOutcome.outcome == "not_measured" && r2->pairs[0].keyOutcome.reason == "no_music", "pair 1-2 not_measured no_music");
                EXPECT(r2->pairs[1].tempoOutcome.outcome == "not_measured" && r2->pairs[1].tempoOutcome.reason == "no_music", "pair 2-3 not_measured no_music");
                EXPECT(r2->pairs[2].keyOutcome.outcome == "measured", "pair 3-4 still measured");
                for (const auto& [id, m] : r2->seams[0].metrics) EXPECT(m.outcome.outcome == "not_measured", "seam 1-2 not measured: " + id);
            }
            auto one = a.inputs();
            one.resize(1);
            auto r3 = relationsReport(album::defaultRelationPlan(1), "default", one);
            EXPECT(r3.ok() && r3->outcome == "not_applicable" && !r3->reason.empty(), "one track: not_applicable with a reason");
        }
        // relation rules
        const KeySignature C{0, "major"}, G{7, "major"}, F{5, "major"}, Am{9, "minor"}, Cm{0, "minor"}, D{2, "major"}, Fs{6, "major"};
        EXPECT(keyRelationHolds("same", C, C) && !keyRelationHolds("same", C, Cm), "same: tonic and mode");
        EXPECT(keyRelationHolds("relative", C, Am) && keyRelationHolds("relative", Am, C) && !keyRelationHolds("relative", C, Cm), "relative");
        EXPECT(keyRelationHolds("dominant", C, G) && !keyRelationHolds("dominant", G, C), "dominant");
        EXPECT(keyRelationHolds("subdominant", C, F) && keyRelationHolds("subdominant", G, C), "subdominant");
        EXPECT(keyRelationHolds("step", C, D) && !keyRelationHolds("step", C, Fs), "step");
        EXPECT(keyRelationHolds("free", C, Fs), "free");
        const auto k = measureKeys(a.songs[0], a.songs[0]);
        EXPECT(k.fifths && *k.fifths == 0 && k.profileDistance && std::abs(*k.profileDistance) < 1e-9, "a song against itself: distance 0");
    }

    if (failures) {
        std::printf("album_relations_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("album_relations_check: OK (ok3, wrong_key, tempo_jump, declared_mismatch, free_all, invalid plans, edge cases)\n");
    return 0;
}
