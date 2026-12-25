#include "midigenesis/orchestration/factory_cells.h"

#include <algorithm>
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
                                   std::map<int, FactoryBrief>* briefsOut, const std::set<int>* rangeWaived = nullptr) {
    using R = Result<std::vector<Cell>>;
    auto text = platform::readLimited(file, std::size_t{64} << 20);
    if (!text.ok()) return R(text.error());
    sha = sha256Hex(text.value());
    auto j = Json::parseStrict(text.value());
    if (!j.ok()) return R::fail("factory.pool", "the pool is not JSON: " + j.error().message);
    schema = j.value().isObject() ? j.value()["schema"].asString() : std::string();
    if (schema != kPoolSchema) return parsePool(j.value());
    auto problems = checkPool(j.value());
    if (rangeWaived)  // MG-3654 amendment 007: a carried brief's range is waived; its prompt hash is checked after assembly
        problems.erase(std::remove_if(problems.begin(), problems.end(),
                                      [&](const Problem& p) { return p.code == "factory.pool_range" && rangeWaived->count(p.number); }),
                       problems.end());
    if (!problems.empty())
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

Result<std::map<int, StoredBrief>> readStoredBriefs(const std::filesystem::path& file, std::optional<int> only) {
    using R = Result<std::map<int, StoredBrief>>;
    const auto bad = [](const std::string& m) { return R::fail("factory.sent_brief", m); };
    auto text = platform::readLimited(file, std::size_t{16} << 20);
    if (!text.ok()) return R(text.error());
    auto j = Json::parseStrict(text.value());
    if (!j.ok()) return bad("the sent-brief file is not JSON: " + j.error().message);
    const Json& d = j.value();
    if (!d.isObject()) return bad("the sent-brief file is not a JSON object");
    for (const auto& [k, v] : d.asObject())
        if (k != "schema" && k != "briefs") return bad("the sent-brief file has the unknown field " + k);
    if (d["schema"].asString() != "mg.factory.sent-briefs/1") return bad("schema is not mg.factory.sent-briefs/1");
    if (!d["briefs"].isArray() || d["briefs"].size() == 0) return bad("briefs is a non-empty array");
    const auto hex64 = [](const Json& h) {
        const std::string s = h.asString();
        return h.isString() && s.size() == 64 && s.find_first_not_of("0123456789abcdef") == std::string::npos;
    };
    std::map<int, StoredBrief> out;
    for (const auto& e : d["briefs"].asArray()) {
        if (!e.isObject()) return bad("a sent-brief entry is not an object");
        for (const auto& [k, v] : e.asObject())
            if (k != "number" && k != "file" && k != "sha256" && k != "prompt_sha256" && k != "twist")
                return bad("a sent-brief entry has the unknown field " + k);
        if (!e["number"].isInt() || e["number"].asInt() < 1 || e["number"].asInt() > 9999) return bad("number is 1..9999");
        const int n = static_cast<int>(e["number"].asInt());
        const std::string w = "brief " + std::to_string(n);
        if (!e["file"].isString() || e["file"].asString().empty()) return bad(w + ": file is a path");
        if (!hex64(e["sha256"]) || !hex64(e["prompt_sha256"])) return bad(w + ": sha256 and prompt_sha256 are 64 lower-case hex");
        if (!e["twist"].isInt() || e["twist"].asInt() < 0 || e["twist"].asInt() > 3) return bad(w + ": twist is 0..3");
        StoredBrief c;
        c.sha256 = e["sha256"].asString();
        c.promptSha256 = e["prompt_sha256"].asString();
        c.twist = static_cast<int>(e["twist"].asInt());
        if (!only || *only == n) {
            auto t = platform::readLimited(file.parent_path() / pathFromUtf8(e["file"].asString()), std::size_t{1} << 20);
            if (!t.ok()) return R(t.error());
            c.text = t.value();
            if (const std::string have = sha256Hex(c.text); have != c.sha256)
                return bad(w + ": the text of " + e["file"].asString() + " has sha256 " + have + ", not " + c.sha256 + " as in the plan's list");
        }
        if (!out.emplace(n, std::move(c)).second) return bad(w + " is listed twice");
    }
    return out;
}

Result<std::vector<Cell>> readCellsOrBriefPool(const std::filesystem::path& file, std::string& sha, std::string& schema,
                                               std::string& dialect) {
    return readPool(file, sha, schema, dialect, nullptr);
}

Result<std::vector<Cell>> readArmCells(const ai::factory::Arm& arm, const std::filesystem::path& armFile,
                                       const std::filesystem::path& poolFile, std::string& sha, std::string& schema,
                                       std::string& dialect) {
    using R = Result<std::vector<Cell>>;
    std::map<int, FactoryBrief> briefs;
    // MG-3654 amendment 007: the arm's sent-brief carrier (its file hash was checked when the arm was read).
    std::map<int, StoredBrief> carried;
    std::set<int> waived;
    if (!arm.sentBriefsPath.empty()) {
        const auto file = armFile.parent_path() / pathFromUtf8(arm.sentBriefsPath);
        auto bytes = platform::readLimited(file, std::size_t{16} << 20);
        if (!bytes.ok()) return R(bytes.error());
        if (sha256Hex(bytes.value()) != arm.sentBriefsSha256)
            return R::fail("factory.sent_brief", "the sent-brief file changed after the arm was read; nothing was planned or sent");
        auto c = readStoredBriefs(file);
        if (!c.ok()) return c.error().code == "factory.sent_brief" ? R::fail(c.error().code, c.error().message + "; nothing was planned or sent") : R(c.error());
        carried = std::move(c.value());
        for (const auto& [n, c2] : carried) waived.insert(n);
    }
    auto cells = readPool(poolFile, sha, schema, dialect, &briefs, carried.empty() ? nullptr : &waived);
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
        Result<AssembledPrompt> p = Result<AssembledPrompt>::fail("factory.sent_brief", "");
        if (carried.empty()) {
            p = assemblePrompt(sheet.value(), b->second);
        } else {  // MG-3654 amendment 007: the brief exactly as it was sent, and the recorded prompt hash
            const auto k = carried.find(c.number);
            if (k == carried.end())
                return R::fail("factory.sent_brief", "cell " + std::to_string(c.number) + " has no sent brief; every cell of the arm needs one");
            ContinuityBrief x;
            x.text = k->second.text;
            x.sent = true;
            x.recordedSha256 = k->second.sha256;
            x.twist = k->second.twist;
            p = assembleContinuity(sheet.value(), b->second, x);
            if (p.ok() && sha256Hex(p.value().user) != k->second.promptSha256)
                return R::fail("factory.sent_brief", "cell " + std::to_string(c.number) + " assembles to sha256 " + sha256Hex(p.value().user) +
                                                         ", not the recorded prompt " + k->second.promptSha256 + "; nothing was planned or sent");
        }
        if (!p.ok()) return R(p.error());
        c.request = p.value().user;
        c.system = p.value().system;
    }
    if (!carried.empty())
        for (const auto& [n, c] : carried)
            if (!briefs.count(n))
                return R::fail("factory.sent_brief", "the sent-brief file names brief " + std::to_string(n) + ", which the pool does not hold");
    return cells;
}

int poolPlanVersion(const std::filesystem::path& poolFile) {
    auto text = platform::readLimited(poolFile, std::size_t{64} << 20);
    if (!text.ok()) return 1;
    auto j = Json::parse(text.value());
    if (!j.ok() || !j.value().isObject() || !j.value().contains("plan_version")) return 1;
    return j.value()["plan_version"].asInt(1) == ai::factory::kPlanVersionArgv ? ai::factory::kPlanVersionArgv : 1;
}

}  // namespace mg::factory
