// MG-921 (Round 7 G4): `studio lab seam-table --input PLAN.mgl --seeds S1,S2,... --mode default|boundary-aware`
// (studio family mg.studio.cli/1). E17's per-boundary rows (section pair, cadence subtype, hit for PAC/IAC/HC, defined,
// pitch jump, harmonic continuity, signed and absolute density step from the realised SMF) with the realisation checks
// of the E17 pre-run record (seed, humanize off, groove 0, scored-notes sha256 against the realisation, note identity
// against the default user realisation) for each seed, from midigenesis/analysis/seam_table.h. Each seed realises the
// plan in process exactly as `studio snapshot --input PLAN --seed S --engine-mode M` does (the MGL route never
// humanises). Chore C14: with no transition-off engine mode and no transition_counts on this build, mg766_differs is
// null with its reason for boundary-aware records, never false. Offline, read-only, writes nothing. Contract:
// specs/921-mg-921-studio-lab-seam-table/contracts/seam-table-cli.md. Qt-free.
#include <set>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/seam_table.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/workspace/legacy_import.h"

namespace mg::studio {

namespace {

using R = Result<Json>;
constexpr std::size_t kMaxSeamSeeds = 64;

Result<std::vector<std::uint64_t>> seedList(const std::string& text) {
    using S = Result<std::vector<std::uint64_t>>;
    const std::string msg = "--seeds must be 1 to 64 unique whole numbers from 1 to 18446744073709551615, comma-separated without spaces";
    std::vector<std::uint64_t> out;
    std::set<std::uint64_t> seen;
    std::size_t start = 0;
    while (true) {
        const std::size_t comma = text.find(',', start);
        const std::string part = text.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        if (part.empty() || part.size() > 20) return S::fail("studio.usage.seeds", msg);
        for (char ch : part)
            if (ch < '0' || ch > '9') return S::fail("studio.usage.seeds", msg);
        std::uint64_t v = 0;
        try {
            v = std::stoull(part);
        } catch (...) {
            return S::fail("studio.usage.seeds", msg);
        }
        if (v == 0 || !seen.insert(v).second || out.size() == kMaxSeamSeeds) return S::fail("studio.usage.seeds", msg);
        out.push_back(v);
        if (comma == std::string::npos) break;
        start = comma + 1;
    }
    return out;
}

R cmdSeamTable(Invocation& inv) {
    const std::string path = inv.inputPath;
    if (path.empty()) return R::fail("studio.usage.input", "name the plan: studio lab seam-table --input PLAN.mgl --seeds S --mode default|boundary-aware");
    const auto fmt = ws::legacyFormatForPath(path);
    if (!fmt || *fmt != ws::LegacyFormat::Mgl) return R::fail("studio.usage.input_format", "--input must be an MGL plan (.mgl or .json)");
    const Json& modeParam = inv.params["mode"];
    const std::string mode = modeParam.isString() ? modeParam.asString() : std::string();
    const auto engineMode = gen::engineModeFromName(mode);
    if (!engineMode) return R::fail("studio.usage.mode", std::string("give --mode ") + gen::kEngineModeValues);
    const Json& seedsParam = inv.params["seeds"];
    if (!seedsParam.isString()) return R::fail("studio.usage.seeds", "give --seeds S1,S2,... (the seeds to realise)");
    auto seeds = seedList(seedsParam.asString());
    if (!seeds) return seeds.error();
    auto text = readText(path, 16u * 1024u * 1024u);
    if (!text.ok()) return R::fail("studio.io.input", "cannot read the plan file");

    Json records = Json::array();
    for (std::uint64_t seed : seeds.value()) {
        // the scored realisation and the default user realisation: two independent realisations of the same call
        auto scored = ws::readLegacy(path, ws::LegacyFormat::Mgl, seed, *engineMode);
        if (!scored) return R::fail("studio.validation.plan", "seed " + std::to_string(seed) + ": [" + scored.error().code + "] " + scored.error().message);
        auto userDefault = ws::readLegacy(path, ws::LegacyFormat::Mgl, seed, *engineMode);
        if (!userDefault) return R::fail("studio.validation.plan", "seed " + std::to_string(seed) + ": [" + userDefault.error().code + "] " + userDefault.error().message);
        analysis::SeamTableRealisation r;
        r.seed = seed;
        r.engineMode = mode;
        r.scored = &scored->envelope.score;
        r.userDefault = &userDefault->envelope.score;
        r.warnings = scored->warnings;
        Json record = analysis::seamTableRecord(r);
        gen::addEngineSwapList(record, scored->engineSwaps);  // MG-4278: an experiment's record gets the list only, nothing without a swap
        records.push(record);
    }
    Json j = Json::object();
    j["schema"] = analysis::kSeamTableSchema;
    Json plan = Json::object();
    plan["file"] = pathToUtf8(pathFromUtf8(path).filename());
    plan["sha256"] = sha256Hex(text.value());
    j["plan"] = plan;
    j["mode"] = mode;
    Json sl = Json::array();
    for (auto s : seeds.value()) sl.push(Json(static_cast<std::uint64_t>(s)));
    j["seeds"] = sl;
    j["records"] = records;
    Json check = Json::object();  // C14: the MG-766 check on this build
    check["transition_off_mode"] = Json();
    check["transition_counts"] = "absent";
    check["mechanical"] = "not available";
    check["reason"] = analysis::kSeamTableNoMg766Check;
    j["mg766_check"] = check;
    return j;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

CatalogInfo seamTableCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": ["seeds", "mode"], "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "unused: the command realises --input"},
        "seeds": {"type": "string", "minLength": 1, "maxLength": 1400, "description": "comma-separated seeds to realise (1 to 64)"},
        "mode": {"type": "string", "enum": ["default", "boundary-aware"], "description": "engine mode of the realisation"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "plan", "mode", "seeds", "records", "mg766_check"], "properties": {
        "schema": {"type": "string", "enum": ["mg.seam_table/1"]},
        "plan": {"type": "object", "description": "file (last path component) and sha256"},
        "mode": {"type": "string", "enum": ["default", "boundary-aware"]},
        "seeds": {"type": "array", "items": {"type": "integer"}},
        "records": {"type": "array", "items": {"type": "object", "description": "seed, realisation, smf_sha256, assert_ok, smf_notes_match, identity_same, identity_check, boundaries, transition_counts, mg766_differs (null), mg766_reason, summary, and engine_swaps when another engine than the asked one played"},
            "description": "one E17 record per seed: realisation checks, per-boundary rows (with bar, and cadence: its type or undefined), metrics, summary"},
        "mg766_check": {"type": "object", "description": "C14: no transition-off mode and no transition_counts, so mg766_differs is null"}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "lab", "seam-table", "--input", "{song}", "--seeds", "1", "--mode", "default", "--json"}, 0,
                   "the seam rows and realisation checks of an MGL plan at seed 1"}};
    return c;
}

}  // namespace

void addLabSeamTableCommand(Registry& r) {
    CommandRow row{"lab seam-table",
                   "experimental research command: E17 per-boundary rows and realisation checks of an MGL plan per seed (--input PLAN.mgl --seeds S --mode default|boundary-aware)",
                   nullptr, false, {0, 1, 2, 3, 5}, cmdSeamTable};
    row.catalog = seamTableCatalog();
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
