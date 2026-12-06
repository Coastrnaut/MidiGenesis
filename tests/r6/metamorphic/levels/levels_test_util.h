#pragma once
// MG-717 (R6-145) shared helpers of the construct level-set checks: the frozen seeds, the manifest builder and the
// file helpers. Qt-free, offline.
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "../mr_test_util.h"
#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/project.h"

namespace lvtest {

inline constexpr std::uint64_t kSeeds[3] = {20261203, 20261204, 20261205};
inline constexpr const char* kManifestSchema = "midigenesis.r6.construct_levels.v1";
inline constexpr const char* kFrozenSchema = "midigenesis.r6.construct_levels_frozen.v1";

// Visits every planting of the level set (song order, construct order, level, seed); the callback gets the input, the
// request and the result. Returns the manifest.
inline mg::Json forEachPlanting(const std::vector<mrtest::Song>& songs,
                                const std::function<void(const mrtest::Song&, const mg::analysis::ConstructRequest&,
                                                         const mg::analysis::PlantResult&)>& visit) {
    using namespace mg;
    Json entries = Json::array();
    for (const auto& s : songs) {
        const std::string inSha = analysis::compositionSha256(s.comp);
        for (const auto& c : analysis::constructNames()) {
            Json planted = Json::array();
            std::string outs;
            int eligible = -1;
            for (int level = 0; level < analysis::kConstructLevels; ++level) {
                Json row = Json::array();
                for (auto seed : kSeeds) {
                    analysis::ConstructRequest req{s.name, c, level, seed};
                    auto r = analysis::plantConstruct(s.comp, req);
                    if (!r.ok()) {
                        mrtest::check(false, s.name + "/" + c + " level " + std::to_string(level) + ": " + r.error().code);
                        row.push(-1);
                        continue;
                    }
                    const auto& res = r.value();
                    if (eligible < 0) eligible = static_cast<int>(res.label["eligible"].asInt());
                    row.push(res.label["planted"]);
                    outs += res.label["output_sha256"].asString() + "\n";
                    if (visit) visit(s, req, res);
                }
                planted.push(row);
            }
            Json e = Json::object();
            e["song_id"] = s.name;
            e["construct"] = c;
            e["input_sha256"] = inSha;
            e["eligible"] = eligible;
            e["planted"] = planted;
            e["outputs_sha256"] = sha256Hex(outs);
            entries.push(e);
        }
    }
    Json m = Json::object();
    m["schema"] = kManifestSchema;
    m["generator_version"] = analysis::kConstructSuiteVersion;
    Json seeds = Json::array();
    for (auto s : kSeeds) seeds.push(std::to_string(s));
    m["seeds"] = seeds;
    m["levels"] = analysis::kConstructLevels;
    Json cs = Json::array();
    for (const auto& c : analysis::constructNames()) cs.push(c);
    m["constructs"] = cs;
    m["songs"] = static_cast<int>(songs.size());
    m["entries"] = entries;
    return m;
}

inline std::string manifestText(const mg::Json& m) { return m.dump(2) + "\n"; }

inline std::string readFile(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    return o.str();
}
inline std::string noCr(const std::string& s) {
    std::string out;
    for (char ch : s)
        if (ch != '\r') out += ch;
    return out;
}
inline bool writeFile(const std::filesystem::path& p, const std::string& bytes) {
    std::ofstream f(p, std::ios::binary);
    f << bytes;
    return static_cast<bool>(f);
}

}  // namespace lvtest
