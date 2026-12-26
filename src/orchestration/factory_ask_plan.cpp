// MG-3665 planAsk, moved into orchestration for MG-3661's integration. See factory_ask_plan.h.
#include "midigenesis/orchestration/factory_ask_plan.h"

#include <utility>

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_brief.h"
#include "midigenesis/orchestration/factory_prompt.h"

namespace mg::factory {

Result<AskPlan> planAsk(const ai::BatchRequest& request, const ai::factory::Arm& arm, const std::filesystem::path& runDir,
                        std::uint64_t seed) {
    using R = Result<AskPlan>;
    std::error_code ec;
    if (std::filesystem::exists(runDir, ec) && !std::filesystem::is_empty(runDir, ec))
        return R::fail("factory.ask.exists", "the run folder is not empty; each request gets a new folder (nothing was planned)");
    auto pool = makePool(request.profile, request.count, seed);
    if (!pool.ok()) return R(pool.error());
    const auto seedJson = [](std::uint64_t v) { return Json(static_cast<std::int64_t>(v & 0x7fffffffffffffffULL)); };
    JsonArray cells;
    for (const auto& fb : pool.value().briefs) {
        std::string brief = "Create a song from this brief.\n" + briefBlock(fb);
        if (!request.note.empty()) brief += "\nThe person also said: " + request.note + "\n";
        cells.push_back(Json(JsonObject{{"number", Json(fb.number)}, {"title", Json(fb.title)}, {"brief", Json(brief)},
                                        {"seed", seedJson(fb.seed)}}));
    }
    const Json cellList(JsonObject{{"schema", Json(ai::factory::kCellsSchema)}, {"cells", Json(cells)}});
    AskPlan plan;
    plan.request = request;
    plan.seed = seed;
    plan.pilot = ai::pilotSize(request.count);
    plan.releaseStep = plan.pilot < request.count;
    auto parsed = ai::factory::parsePool(cellList);
    if (!parsed.ok()) return R(parsed.error());
    plan.cells = parsed.value();
    const std::string cellsText = cellList.dump() + "\n";
    plan.poolSha256 = sha256Hex(cellsText);
    // Plan into the new, empty folder first (MG-3656 refuses a folder holding other files), then keep the request beside it.
    auto pin = ai::factory::planRun(arm, plan.cells, plan.poolSha256, runDir, plan.releaseStep ? plan.pilot : 0, "dev", ai::factory::kCellsSchema,
                                     "", "", Json(), Json(), false, false, "", ai::factory::kPlanVersionArgv);  // MG-4574: a new pool
    if (!pin.ok()) return R(pin.error());
    plan.planSha256 = ai::factory::planSha256(pin.value());
    const Json ask(JsonObject{{"schema", Json("mg.factory.ask/1")}, {"sentence", Json(request.sentence)}, {"count", Json(request.count)},
                              {"profile", Json(request.profile)}, {"note", Json(request.note)}, {"seed", seedJson(seed)},
                              {"pilot", Json(plan.pilot)}, {"plan_sha256", Json(plan.planSha256)}});
    const std::pair<const char*, std::string> files[] = {
        {"ask.json", ask.dump() + "\n"}, {"brief-pool.json", poolToJson(pool.value()).dump() + "\n"}, {"cells.json", cellsText}};
    for (const auto& [name, text] : files)
        if (auto st = platform::saveAtomic(runDir / name, text); !st.ok()) return R(st.error());
    plan.cellsFile = runDir / "cells.json";
    return plan;
}

}  // namespace mg::factory
