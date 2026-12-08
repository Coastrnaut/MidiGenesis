// MG-970 (Round 7 HB): governance.r6_cleanroom_compare, converted from tests/r6/pipeline/cleanroom/test_cleanroom_compare.py.
// `mg_evidence cleanroom --reference A --candidate B` (and `bundle write` for the pairs) as subprocesses: `identical` for
// two bundles of the same run folder, for a pair that differs only in a binary hash (named as the environment field
// binary_sha256_informational) and for a pair that differs only in run-log text and timestamps; the report files equal
// stdout and hold no absolute path; the summaries equal the sha256-pinned compare-golden.json. Chore C43: the release
// configuration of an evidence-build record (configure preset in `preset`, build preset in `named_as`) resolves to the
// committed presets; the resolution rule is hand-written here and applied to the committed CMakePresets.json (the old
// harness called the subject's own function in process).
// Assertion ids: specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/map-test_cleanroom_compare.md.
//   mg_core_tests r6_cleanroom_compare --mg-evidence EXE --midigenesis EXE --studio-core EXE --python EXE --source DIR
#include "cleanroom_common.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <map>
#include <set>

namespace {

namespace fs = std::filesystem;
using hb::Bins;

const char* const kBinField = "configurations.release.clis.midigenesis.binary_sha256_informational";

mgh::JsonValue readJson(const fs::path& p) {
    try {
        return mgh::parseJson(hb::readText(p));
    } catch (const std::exception&) {
        return mgh::JsonValue();
    }
}

// The C43 rule: a build preset named `preset` gives (its configure preset, preset); a configure preset named `preset`
// whose build preset `named_as` (default windows-msvc-release) configures it gives (preset, named_as); else nothing.
std::pair<std::string, std::string> resolve(const mgh::JsonValue& presets, const std::string& preset,
                                            const std::string& namedAs) {
    std::map<std::string, std::string> builds;
    std::set<std::string> configures;
    if (const auto* b = presets.find("buildPresets"))
        for (const auto& x : b->items) builds[hb::text(x.find("name"))] = hb::text(x.find("configurePreset"));
    if (const auto* c = presets.find("configurePresets"))
        for (const auto& x : c->items) configures.insert(hb::text(x.find("name")));
    const std::string named = namedAs.empty() ? "windows-msvc-release" : namedAs;
    if (auto it = builds.find(preset); it != builds.end()) return {it->second, preset};
    if (configures.count(preset) && builds.count(named) && builds[named] == preset) return {preset, named};
    return {"", ""};
}

void presetChecks(mgh::Report& rep, const Bins& bins) {
    const auto presets = readJson(bins.source / "CMakePresets.json");
    const std::pair<std::string, std::string> want{"windows-msvc", "windows-msvc-release"};
    const auto got = resolve(presets, "windows-msvc", "windows-msvc-release");  // what config_record writes
    rep.check(got == want, "CRC-001", "C43: record resolved to (" + got.first + ", " + got.second + ")");
    bool oldFound = false;
    if (const auto* b = presets.find("buildPresets"))
        for (const auto& x : b->items)
            if (hb::text(x.find("name")) == "windows-msvc" && x.find("configurePreset")) oldFound = true;
    rep.check(!oldFound, "CRC-002", "C43: the old lookup (configure preset as a build preset) was expected to find nothing");
    rep.check(resolve(presets, "windows-msvc-release", "") == want, "CRC-003",
              "C43: a record holding the build preset no longer resolves");
    rep.check(resolve(presets, "no-such-preset", "windows-msvc-release") == std::pair<std::string, std::string>{"", ""},
              "CRC-004", "C43: an unknown preset must not resolve");
}

mgh::JsonValue summary(const mgh::JsonValue& doc) {
    mgh::JsonValue s = hb::jobject();
    for (const char* k : {"outcome", "content_differences", "environment_differences"})
        s.members[k] = doc.find(k) ? *doc.find(k) : mgh::JsonValue();
    return s;
}

std::map<std::string, std::string> envFields(const mgh::JsonValue& sum) {
    std::map<std::string, std::string> m;
    if (const auto* e = sum.find("environment_differences"))
        for (const auto& d : e->items) {
            std::string f;
            for (const auto& x : hb::strings(d.find("fields"))) f += (f.empty() ? "" : ",") + x;
            m[hb::text(d.find("path"))] = f;
        }
    return m;
}

void compareCases(mgh::Report& rep, const Bins& bins, const fs::path& tmp) {
    struct Case {
        std::string label;
        std::function<void(const fs::path&)> plant;
    };
    const std::vector<Case> cases = {
        {"identical", {}},
        {"binary_hash", [](const fs::path& d) { cleanroom::replace(d / "E-81/manifest.json", "\"f00d\"", "\"beef\""); }},
        {"timestamps",
         [](const fs::path& d) {
             cleanroom::replace(d / "run.log", "2026-12-05T10:00:00Z", "2026-12-06T23:59:59Z");
             cleanroom::replace(d / "E-81/manifest.json", "\"started_utc\": \"2026-12-05T10:00:00Z\"",
                                "\"started_utc\": \"2026-12-07T01:02:03Z\"");
         }},
    };
    mgh::JsonValue got = hb::jobject();
    std::string failedRun, outcome, roots, mode, stdoutDiff, md, abs;
    std::map<std::string, std::string> texts;
    const std::string tmpText = tmp.string(), tmpSlash = tmp.generic_string();
    for (const auto& c : cases) {
        const auto [ref, cand] = cleanroom::pair(bins, tmp, c.label, c.plant);
        const fs::path repDir = tmp / c.label / "report";
        const auto r = cleanroom::run(bins, {"--reference", ref.string(), "--candidate", cand.string(), "--report-dir",
                                             repDir.string()},
                                      tmp);
        if (r.code() != 0 || !r.hasDoc) {
            failedRun += c.label + ": " + r.brief() + "; ";
            continue;
        }
        const auto& doc = r.doc;
        got.members[c.label] = summary(doc);
        if (r.str("outcome") != "identical") outcome += c.label + ": outcome " + r.str("outcome") + "; ";
        const auto* refd = doc.find("reference");
        const auto* candd = doc.find("candidate");
        if (!refd || !candd || hb::text(refd->find("content_root")) != hb::text(candd->find("content_root")))
            roots += c.label + " ";
        if (r.str("mode") != "compare" || r.str("schema") != "midigenesis.r6.cleanroom_report.v1")
            mode += c.label + ": " + r.str("mode") + " " + r.str("schema") + "; ";
        const std::string js = hb::readText(repDir / "cleanroom-report.json");
        texts[c.label] = js + hb::readText(repDir / "cleanroom-report.md");
        if (mgh::firstDifference(readJson(repDir / "cleanroom-report.json"), doc)) stdoutDiff += c.label + " ";
        if (hb::readText(repDir / "cleanroom-report.md").find("**identical**") == std::string::npos) md += c.label + " ";
        if (js.find(tmpText) != std::string::npos || js.find(tmpSlash) != std::string::npos) abs += c.label + " ";
    }
    rep.check(failedRun.empty(), "CRC-005", failedRun);
    rep.check(outcome.empty(), "CRC-006", outcome + "want identical");
    rep.check(roots.empty(), "CRC-007", roots + ": content roots differ");
    rep.check(mode.empty(), "CRC-008", "mode/schema " + mode);
    rep.check(stdoutDiff.empty(), "CRC-009", stdoutDiff + ": cleanroom-report.json differs from stdout");
    rep.check(md.empty(), "CRC-010", md + ": cleanroom-report.md lacks the outcome");
    rep.check(abs.empty(), "CRC-011", abs + ": absolute path in the report");
    const mgh::JsonValue none;
    const auto* bh = got.find("binary_hash");
    auto env = envFields(bh ? *bh : none);
    rep.check(env.count("raw/E-81/manifest.json") && env["raw/E-81/manifest.json"] == kBinField, "CRC-012",
              "binary hash not named as an environment field");
    const auto* id = got.find("identical");
    const auto* idEnv = id ? id->find("environment_differences") : nullptr;
    rep.check(!idEnv || idEnv->items.empty(), "CRC-013", "identical pair lists environment differences");
    const auto* ts = got.find("timestamps");
    env = envFields(ts ? *ts : none);
    rep.check(env.size() >= 2 && env["raw/run.log"] == "bytes" && env["raw/E-81/manifest.json"] == "started_utc", "CRC-014",
              "timestamp pair environment differences");
    const auto golden = readJson(bins.source / "tests/r6/pipeline/cleanroom/compare-golden.json");
    const auto diff = mgh::firstDifference(golden, got);
    rep.check(golden.kind == mgh::JsonValue::Kind::Object && !diff, "CRC-015",
              "summaries differ from compare-golden.json: " + diff.value_or(""));
    // The old harness compared the report files of evidence.py and mg_evidence byte for byte; with one tool the report
    // files must be reproducible: a second compare of the identical pair writes the same bytes.
    const fs::path ref = tmp / "identical" / "ref" / "fixture-run" / "bundle.zip";
    const fs::path cand = tmp / "identical" / "cand" / "fixture-run" / "bundle.zip";
    const fs::path again = tmp / "identical" / "report-again";
    cleanroom::run(bins, {"--reference", ref.string(), "--candidate", cand.string(), "--report-dir", again.string()}, tmp);
    rep.check(!texts["identical"].empty() &&
                  texts["identical"] ==
                      hb::readText(again / "cleanroom-report.json") + hb::readText(again / "cleanroom-report.md"),
              "CRC-016", "identical: report files differ between two runs");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_cleanroom_compare, int argc, char** argv) {
    mgh::Report rep("r6_cleanroom_compare");
    const Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.mgEvidence.empty(), "CRC-000",
                   "usage: r6_cleanroom_compare --mg-evidence --midigenesis --studio-core --python --source (" +
                       bins.error + ")"))
        return rep.finish();
    try {
        presetChecks(rep, bins);
        mgtest::ScopedTempDir dir("mg795c-");
        if (rep.check(dir.ok(), "CRC-017", "no scratch folder")) compareCases(rep, bins, dir.path());
    } catch (const std::exception& e) {  // a crash is a failure, never an OK
        rep.check(false, "CRC-018", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
