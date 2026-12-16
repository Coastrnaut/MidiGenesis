// MG-1418 core.album_relation_plan_intended: the optional `intended` mark of a pair in the album relation plan
// (specs/1418-mg-1418-album-musician-interact, contracts/relation-plan-intended.md). Checks:
//   1. a plan with pair 1 marked round-trips with the mark; the other pair has none;
//   2. a plan without the field is written with only `key`, `seams`, `tempo` per pair, and parse-write twice gives the
//      same bytes;
//   3. a non-boolean `intended` is refused with ws.album.relations.schema;
//   4. the mark changes no validation result (an unknown key relation is refused the same way with and without it);
//   5. (lead 2026-12-12: shown in the relations report) analysis::relationsReport over three small songs: the marked
//      seam carries "intended": true and its note, the unmarked seam has no such key, and every measured seam value,
//      window and outcome equals the report of the same plan without the mark.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: relation_plan_intended_check.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/analysis/album_relations.h"
#include "midigenesis/composer/autonomous_album_plan.h"
#include "midigenesis/core/json.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

Result<album::RelationPlan> parseText(const std::string& text) {
    auto j = Json::parse(text);
    if (!j.ok()) return Result<album::RelationPlan>(j.error());
    return album::parseRelationPlan(j.value());
}

std::set<std::string> keysOf(const Json& o) {
    std::set<std::string> out;
    for (const auto& [k, v] : o.asObject()) {
        (void)v;
        out.insert(k);
    }
    return out;
}

}  // namespace

MG_TEST_MAIN(relation_plan_intended_check) {
    const std::string marked = R"({"schema": "mg.album.relations/1", "pairs": [
        {"key": "free", "tempo": {"relation": "free"}, "seams": {}, "intended": true},
        {"key": "same", "tempo": {"relation": "free"}, "seams": {}}]})";
    const std::string plain = R"({"schema": "mg.album.relations/1", "pairs": [
        {"key": "free", "tempo": {"relation": "free"}, "seams": {}},
        {"key": "same", "tempo": {"relation": "band", "min": 0.9, "max": 1.1}, "seams": {"key_distance_fifths": [0, 2]}}]})";

    // 1. round trip with the mark.
    auto m = parseText(marked);
    CHECK(m.ok());
    CHECK(m->pairs.size() == 2 && m->pairs[0].intended && !m->pairs[1].intended);
    const Json mj = album::relationPlanToJson(m.value());
    CHECK(mj["pairs"].asArray()[0]["intended"].isBool() && mj["pairs"].asArray()[0]["intended"].asBool());
    CHECK(!mj["pairs"].asArray()[1].contains("intended"));
    auto m2 = album::parseRelationPlan(mj);
    CHECK(m2.ok() && m2.value() == m.value());

    // 2. without the field: the same keys as before, and a fixed point of parse-write.
    auto p = parseText(plain);
    CHECK(p.ok());
    CHECK(!p->pairs[0].intended && !p->pairs[1].intended);
    const Json pj = album::relationPlanToJson(p.value());
    const std::set<std::string> before{"key", "seams", "tempo"};
    for (const auto& e : pj["pairs"].asArray()) CHECK(keysOf(e) == before);
    auto p2 = album::parseRelationPlan(pj);
    CHECK(p2.ok() && album::relationPlanToJson(p2.value()).dump() == pj.dump());

    // 3. a non-boolean mark is refused.
    for (const char* bad : {R"("yes")", "1", "null", "{}"}) {
        const std::string text = std::string(R"({"schema": "mg.album.relations/1", "pairs": [{"key": "free", "intended": )") + bad + "}]}";
        auto r = parseText(text);
        CHECK(!r.ok() && r.error().code == "ws.album.relations.schema");
    }

    // 4. the mark changes no validation result.
    for (const char* mark : {"", R"(, "intended": true)"}) {
        const std::string text = std::string(R"({"schema": "mg.album.relations/1", "pairs": [{"key": "nonsense")") + mark + "}]}";
        auto r = parseText(text);
        CHECK(!r.ok() && r.error().code == "ws.album.relations.relation");
    }
    album::RelationPlan direct = p.value();
    const bool okBefore = album::validateRelationPlan(direct, 3).ok();
    direct.pairs[1].intended = true;
    CHECK(album::validateRelationPlan(direct, 3).ok() == okBefore && okBefore);

    // 5. the relations report shows the mark and changes no measured value.
    {
        auto song = [](int root) {
            Composition c;
            Track t;
            t.name = "lead";
            t.role = TrackRole::Lead;
            for (int i = 0; i < 32; ++i) t.notes.push_back({0, static_cast<Tick>(i) * 480, 480, root + (i % 5) * 2, 90});
            c.tracks.push_back(t);
            return c;
        };
        const Composition a = song(60), b = song(62), c = song(65);
        const std::vector<analysis::SongInput> songs = {{"one", &a}, {"two", &b}, {"three", &c}};
        auto withMark = parseText(marked);
        CHECK(withMark.ok());
        album::RelationPlan noMark = withMark.value();
        noMark.pairs[0].intended = false;
        auto r1 = analysis::relationsReport(withMark.value(), "file", songs);
        auto r2 = analysis::relationsReport(noMark, "file", songs);
        CHECK(r1.ok() && r2.ok());
        const Json j1 = analysis::relationsReportToJson(r1.value()), j2 = analysis::relationsReportToJson(r2.value());
        const auto& s1 = j1["seams"].asArray();
        const auto& s2 = j2["seams"].asArray();
        CHECK(s1.size() == 2 && s2.size() == 2);
        CHECK(s1[0]["intended"].isBool() && s1[0]["intended"].asBool() && !s1[0]["intended_note"].asString().empty());
        CHECK(!s1[1].contains("intended") && !s2[0].contains("intended") && !s2[1].contains("intended"));
        for (std::size_t k = 0; k < 2; ++k)
            for (const char* key : {"pair", "tracks", "windows", "metrics", "cadence_subtype"}) CHECK(s1[k][key].dump() == s2[k][key].dump());
        CHECK(j1["pairs"].dump() == j2["pairs"].dump() && j1["outcome"].asString() == j2["outcome"].asString());
    }

    std::printf("relation_plan_intended_check: OK\n");
    return 0;
}
