// MG-667 (R6-005): `studio analyze seeds --spec PLAN --n N` (studio family mg.studio.cli/1). Realises the MGL plan with
// seeds 1..N and reports the seed variance of every registered metric through the one registry report engine
// (midigenesis/analysis/registry_report.h). Offline, writes nothing. Contract:
// docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md. Qt-free.
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/workspace/legacy_import.h"

namespace mg::studio {

namespace {

// --n as a decimal string or a JSON integer, 1..kMaxSeedVarianceN.
Result<int> seedCount(const Json& n) {
    const std::string msg = "--n must be a whole number from 1 to " + std::to_string(analysis::kMaxSeedVarianceN);
    if (n.isInt()) {
        const auto v = n.asInt();
        if (v < 1 || v > analysis::kMaxSeedVarianceN) return Result<int>::fail("studio.usage.n", msg);
        return static_cast<int>(v);
    }
    if (!n.isString()) return Result<int>::fail("studio.usage.n", msg + " (missing)");
    const std::string s = n.asString();
    if (s.empty() || s.size() > 3) return Result<int>::fail("studio.usage.n", msg);
    int v = 0;
    for (char ch : s) {
        if (ch < '0' || ch > '9') return Result<int>::fail("studio.usage.n", msg);
        v = v * 10 + (ch - '0');
    }
    if (v < 1 || v > analysis::kMaxSeedVarianceN) return Result<int>::fail("studio.usage.n", msg);
    return v;
}

Result<Json> cmdAnalyzeSeeds(Invocation& inv) {
    const Json& specParam = inv.params["spec"];
    if (!specParam.isString() || specParam.asString().empty())
        return Result<Json>::fail("studio.usage.spec", "name the generator spec: studio analyze seeds --spec PLAN.mgl --n N");
    const std::string spec = specParam.asString();
    auto n = seedCount(inv.params["n"]);
    if (!n.ok()) return Result<Json>(n.error());
    const auto fmt = ws::legacyFormatForPath(spec);
    if (!fmt || *fmt != ws::LegacyFormat::Mgl)
        return Result<Json>::fail("studio.usage.spec_format", "--spec must be an MGL plan (.mgl or .json); MIDI and project files carry no seed");

    std::string sourceSha;
    std::string fileName;
    auto realise = [&](std::uint64_t seed) -> Result<analysis::SeedRealisation> {
        auto read = ws::readLegacy(spec, ws::LegacyFormat::Mgl, seed);
        if (!read.ok()) return Result<analysis::SeedRealisation>(read.error());
        sourceSha = read->sourceSha256;
        fileName = read->fileName;
        return analysis::SeedRealisation{read->envelope.score, read->scoreHash};
    };
    auto v = analysis::seedVariance(realise, n.value());
    if (!v.ok()) return Result<Json>(v.error());
    Json j = analysis::seedVarianceToJson(v.value());
    Json s = Json::object();
    s["file"] = fileName;  // last path component only, never a directory
    s["sha256"] = sourceSha;
    j["spec"] = s;
    return j;
}

}  // namespace

void addAnalyzeSeedsCommand(Registry& r) {
    r.add({"analyze seeds", "seed variance of every registered metric over seeds 1..N of an MGL plan (--spec FILE --n N)", nullptr, false,
           {0, 1, 2, 3, 4, 5}, cmdAnalyzeSeeds});
}

}  // namespace mg::studio
