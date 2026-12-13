// MG-1418 core.album_relation_plan_intended: the optional `intended` mark of a pair in the album relation plan
// (specs/1418-mg-1418-album-musician-interact, contracts/relation-plan-intended.md). Checks:
//   1. a plan with pair 1 marked round-trips with the mark; the other pair has none;
//   2. a plan without the field is written with only `key`, `seams`, `tempo` per pair, and parse-write twice gives the
//      same bytes;
//   3. a non-boolean `intended` is refused with ws.album.relations.schema;
//   4. the mark changes no validation result (an unknown key relation is refused the same way with and without it).
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: relation_plan_intended_check.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>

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

    std::printf("relation_plan_intended_check: OK\n");
    return 0;
}
