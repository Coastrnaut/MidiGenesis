#include "midigenesis/orchestration/factory_cells.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_brief.h"
#include "midigenesis/orchestration/factory_prompt.h"

namespace mg::factory {

using ai::factory::Cell;
using ai::factory::kCellsSchema;
using ai::factory::parsePool;

// Lead decision (MG-3656 vs MG-3653): the pool file is either the runner's own cell list (mg.factory.cells/1) or an
// MG-3653 brief pool (mg.factory.pool/1). A brief becomes a cell: its number, title and seed, and as the Create
// sentence MG-3654's generated brief block. The file's sha256 and schema are pinned in run.json. Any other schema is
// refused (factory.pool_schema); a shape is never guessed.
namespace {

Result<std::vector<Cell>> readPool(const std::filesystem::path& file, std::string& sha, std::string& schema, std::string& dialect,
                                   std::map<int, FactoryBrief>* briefsOut) {
    using R = Result<std::vector<Cell>>;
    auto text = platform::readLimited(file, std::size_t{64} << 20);
    if (!text.ok()) return R(text.error());
    sha = sha256Hex(text.value());
    auto j = Json::parseStrict(text.value());
    if (!j.ok()) return R::fail("factory.pool", "the pool is not JSON: " + j.error().message);
    schema = j.value().isObject() ? j.value()["schema"].asString() : std::string();
    if (schema != kPoolSchema) return parsePool(j.value());
    if (const auto problems = checkPool(j.value()); !problems.empty())
        return R::fail("factory.pool", "the MG-3653 pool fails its check (brief " + std::to_string(problems.front().number) + ": " +
                                           problems.front().code + " " + problems.front().detail + ")");
    const Json& briefs = j.value()["briefs"];
    if (!briefs.isArray() || briefs.size() == 0)
        return R::fail("factory.pool", "the MG-3653 pool has no briefs");
    JsonArray cells;
    std::set<std::string> dialects;  // MG-3679: the envelope label's dialect from the briefs' profiles
    for (const auto& b : briefs.asArray()) {
        const std::string profile = b["profile"].asString();
        dialects.insert(profile.rfind("funk", 0) == 0 ? "funk" : profile.rfind("industrial", 0) == 0 ? "industrial" : "unknown");
        auto brief = briefFromJson(b);
        if (!brief.ok()) return R::fail("factory.pool", "an MG-3653 brief cannot be read: " + brief.error().message);
        const auto& fb = brief.value();
        if (briefsOut) (*briefsOut)[fb.number] = fb;
        cells.push_back(Json(JsonObject{{"number", Json(fb.number)}, {"title", Json(fb.title)},
                                        {"brief", Json("Create a song from this brief.\n" + briefBlock(fb))},
                                        {"seed", Json(static_cast<std::int64_t>(fb.seed & 0x7fffffffffffffffULL))}}));
    }
    dialect = dialects.count("unknown") ? "unknown" : dialects.size() > 1 ? "mixed" : *dialects.begin();
    return parsePool(Json(JsonObject{{"schema", Json(kCellsSchema)}, {"cells", Json(cells)}}));
}

}  // namespace

Result<std::vector<Cell>> readCellsOrBriefPool(const std::filesystem::path& file, std::string& sha, std::string& schema,
                                               std::string& dialect) {
    return readPool(file, sha, schema, dialect, nullptr);
}

Result<std::vector<Cell>> readArmCells(const ai::factory::Arm& arm, const std::filesystem::path& armFile,
                                       const std::filesystem::path& poolFile, std::string& sha, std::string& schema,
                                       std::string& dialect) {
    using R = Result<std::vector<Cell>>;
    std::map<int, FactoryBrief> briefs;
    auto cells = readPool(poolFile, sha, schema, dialect, &briefs);
    if (!cells.ok() || arm.sheetSha256.empty()) return cells;
    Result<PromptSheet> sheet = findSheet(arm.sheet);
    if (!sheet.ok()) {
        auto text = platform::readLimited(armFile.parent_path() / pathFromUtf8(arm.sheet), std::size_t{1} << 20);
        if (!text.ok()) return R::fail("factory.sheet_pin", "sheet " + arm.sheet + " is neither a built-in sheet nor a readable sheet file");
        auto j = Json::parseStrict(text.value());
        if (!j.ok()) return R::fail("factory.sheet_pin", "sheet file " + arm.sheet + " is not JSON");
        sheet = sheetFromJson(j.value());
        if (!sheet.ok()) return R(sheet.error());
    }
    const std::string hash = sheetHash(sheet.value());
    if (hash != arm.sheetSha256)
        return R::fail("factory.sheet_pin", "sheet " + arm.sheet + " has sha256 " + hash + ", not the pinned " + arm.sheetSha256 +
                                                "; nothing was planned or sent");
    if (schema != kPoolSchema)
        return R::fail("factory.sheet_pool", "a sheet arm assembles each MG-3653 brief (mg.factory.pool/1); a cell list has no briefs to assemble");
    for (auto& c : cells.value()) {
        const auto b = briefs.find(c.number);
        if (b == briefs.end()) return R::fail("factory.sheet_pool", "cell " + std::to_string(c.number) + " has no brief");
        auto p = assemblePrompt(sheet.value(), b->second);
        if (!p.ok()) return R(p.error());
        c.request = p.value().user;
        c.system = p.value().system;
    }
    return cells;
}

}  // namespace mg::factory
