// MG-730 (R6-199) mcp.r6_metrics_catalog_validity: every item of the MCP tool `metrics.catalog`, paged to the end,
// carries the registry validity card (construct, evidence_status, reference, known_failure_modes, interpretation) and
// its one card text; every registered metric appears once; `unchecked` metrics read `Validity: unchecked.`. The text is
// compared with the product formatter and with an independent recomputation here. The tool's output schema refuses an
// item without `card` and one with a non-string status (planted defects); a page of 200 stays under the result bound.
// Qt-free (mg_mcp over mg_core), offline.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/schema_validator.h"
#include "midigenesis/mcp/tool_registry.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        if (failures <= 40) std::printf("FAIL %s\n", what.c_str());
    }
}
std::string recomputed(const mg::Json& card) {
    return "Validity: " + card["evidence_status"].asString() + ". " + card["interpretation"].asString() +
           ". Construct: " + card["construct"].asString() + ". Evidence: " + card["reference"].asString() +
           ". Known failure modes: " + card["known_failure_modes"].asString() + ".";
}
}  // namespace

MG_TEST_MAIN(r6_metrics_catalog_validity_check) {
    using namespace mg;
    namespace an = mg::analysis;
    const mcp::ToolRegistry reg = mcp::builtinRegistry();
    const mcp::ToolSpec* tool = reg.find("metrics.catalog");
    check(tool != nullptr, "metrics.catalog registered");
    if (!tool) return 1;

    std::set<std::string> seen;
    std::size_t items = 0, unchecked = 0;
    std::int64_t offset = 0, total = -1;
    for (int page = 0; page < 100 && offset >= 0; ++page) {
        Json a = Json::object();
        a["offset"] = Json(offset);
        a["limit"] = Json(std::int64_t{25});
        mcp::ToolContext ctx;
        auto o = reg.call("metrics.catalog", a, ctx);
        check(o && !o->isError, "page at offset " + std::to_string(offset) + " succeeds");
        if (!o || o->isError) break;
        total = o->structured["total"].asInt();
        for (const auto& it : o->structured["items"].asArray()) {
            ++items;
            const std::string id = it["id"].asString();
            check(seen.insert(id).second, id + " listed once");
            const an::MetricSpec* m = an::findMetricSpec(id);
            check(m != nullptr, id + " is a registered metric");
            if (!m) continue;
            const Json& card = it["card"];
            check(card.isObject(), id + " has a card");
            const Json want = an::metricCardJson(m->card);
            for (const char* k : {"construct", "evidence_status", "reference", "known_failure_modes", "interpretation", "text"})
                check(card[k].isString() && card[k].asString() == want[k].asString(), id + " card." + k + " equals the registry card");
            check(card["text"].asString() == an::metricCardText(m->card), id + " text equals metricCardText");
            check(card["text"].asString() == recomputed(card), id + " text equals the recomputed card text");
            if (card["evidence_status"].asString() == "unchecked") {
                ++unchecked;
                check(card["text"].asString().rfind("Validity: unchecked.", 0) == 0, id + " unchecked text prefix");
            }
        }
        offset = o->structured["next_offset"].asInt();
    }
    check(total == static_cast<std::int64_t>(an::metricCount()), "total equals the registry count");
    check(items == an::metricCount() && seen.size() == an::metricCount(), "every registered metric listed once");

    // Bounded context: the largest page stays under the result bound with the cards.
    {
        Json a = Json::object();
        a["limit"] = Json(std::int64_t{200});
        mcp::ToolContext ctx;
        auto o = reg.call("metrics.catalog", a, ctx);
        check(o && !o->isError && o->structured.dump().size() <= mcp::kMaxToolResultBytes, "a 200-item page stays under 256 KiB");
        // Planted defects: the output schema refuses an item without its card and an item with a non-string status.
        if (o && !o->isError) {
            check(mcp::validate(tool->outputSchema, o->structured).empty(), "the real page conforms to the output schema");
            Json noCard = o->structured;
            Json item = noCard["items"].asArray()[0];
            Json stripped = Json::object();
            for (const auto& [k, v] : item.asObject())
                if (k != "card") stripped[k] = v;
            noCard["items"].mutArray()[0] = stripped;
            check(!mcp::validate(tool->outputSchema, noCard).empty(), "an item without card is refused by the schema");
            Json badStatus = o->structured;
            badStatus["items"].mutArray()[0]["card"]["evidence_status"] = Json(std::int64_t{1});
            check(!mcp::validate(tool->outputSchema, badStatus).empty(), "a non-string evidence_status is refused by the schema");
        }
    }

    std::printf("metrics.catalog: %zu items, %zu unchecked, every card equal to the registry\n", items, unchecked);
    if (failures) {
        std::printf("r6_metrics_catalog_validity_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_metrics_catalog_validity_check: OK\n");
    return 0;
}
