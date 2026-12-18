// MG-3674 amendment 002 Qt-free check: per-fixture mg.factory.song/2 conformance records over planted nollm fixtures.
// The header validates and checks clean; the steps are chart, (midi,) provenance; the MG-3686 forward provenance
// record has no send and checks against the chart and MIDI; the run's own record is unchanged; no forbidden key; a
// missing export and a second write are refused. Planted data only; no model, network or process.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/nollm.h"
#include "midigenesis/orchestration/factory_provenance.h"
#include "midigenesis/orchestration/factory_record.h"
#include "midigenesis/orchestration/nollm_records.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;
namespace fs = std::filesystem;
namespace nl = mg::chart::nollm;
namespace nr = mg::orch::nollm;

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
std::vector<Json> events(const fs::path& dir) {
    std::vector<Json> out;
    std::istringstream lines(slurp(dir / "events.jsonl"));
    std::string line;
    while (std::getline(lines, line))
        if (!line.empty()) out.push_back(Json::parse(line).value());
    return out;
}

nr::RecordsInput inputFor(const nl::FixtureSet& set, const fs::path& out, std::string& runText) {
    nr::RecordsInput in;
    std::map<std::string, std::string> charts;
    for (const auto& c : set.charts) charts[c.file] = c.text;
    const std::string manifestText = set.manifest.dump(2) + "\n";
    auto run = nl::runFixtures(set.manifest, charts, std::string(64, 'e'), sha256Hex(manifestText), "midigenesis test");
    check(run.ok(), "the planted run runs");
    runText = run.value().run.dump(2) + "\n";
    in.outDir = pathToUtf8(out);
    in.manifest = set.manifest;
    in.manifestSha256 = sha256Hex(manifestText);
    in.run = run.value().run;
    in.runSha256 = sha256Hex(runText);
    in.charts = charts;
    for (const auto& [rel, bytes] : run.value().files) in.files[rel] = bytes;
    in.binarySha256 = std::string(64, 'b');
    in.engine = "midigenesis test";
    return in;
}

void checkSet(const nl::FixtureSet& set, const fs::path& out, const std::string& label) {
    std::string runText;
    nr::RecordsInput in = inputFor(set, out, runText);
    const std::string before = in.run.dump();
    auto n = nr::writeRecords(in);
    check(n.ok() && n.value() == static_cast<int>(set.charts.size()), label + ": one folder per fixture");
    check(in.run.dump() == before, label + ": the run record is unchanged");
    int withMidi = 0, withoutMidi = 0;
    for (const auto& c : set.manifest["charts"].asArray()) {
        const std::string fixture = c["fixture"].asString();
        const fs::path dir = out / "songs" / fixture;
        const auto rc = mg::factory::checkRecord(pathToUtf8(dir));
        check(rc.problems.empty(), label + " " + fixture + ": the record checks clean");
        const Json header = Json::parse(slurp(dir / "record.json")).value();
        check(mg::factory::validateHeader(header).ok(), label + " " + fixture + ": the header validates");
        check(header["schema"].asString() == "mg.factory.song/2" && header["purpose"].asString() == "conformance" &&
                  header["arm"]["route"].asString() == "none" && header["mock"].asBool(),
              label + " " + fixture + ": v2 conformance, route none");
        check(header["build"]["binary_sha256"].asString() == std::string(64, 'b') && !header["build"]["gated"].asBool(),
              label + " " + fixture + ": binary hash, not gated");
        check(header["fixture"]["sha256"].asString() == c["sha256"].asString() && header["brief"]["sha256"].asString() == c["sha256"].asString(),
              label + " " + fixture + ": the fixture hash");
        check(header["conformance"]["outcomes_sha256"].asString() == std::string(64, 'e') &&
                  header["conformance"]["run_sha256"].asString() == sha256Hex(runText),
              label + " " + fixture + ": the outcome and run hashes");
        check(!nl::findForbiddenKey(header), label + " " + fixture + ": no forbidden key in the header");
        check(slurp(dir / "chart.mgchart") == in.charts.at(c["file"].asString()), label + " " + fixture + ": the chart bytes");
        const bool hasMidi = fs::exists(dir / "song.mid");
        (hasMidi ? withMidi : withoutMidi)++;
        const std::string chartSha = c["sha256"].asString();
        const std::string midiSha = hasMidi ? sha256Hex(slurp(dir / "song.mid")) : std::string();
        std::vector<std::string> names;
        for (const auto& e : events(dir)) names.push_back(e["data"]["name"].asString());
        const std::vector<std::string> want = hasMidi ? std::vector<std::string>{"chart", "midi", "provenance"}
                                                      : std::vector<std::string>{"chart", "provenance"};
        check(names == want, label + " " + fixture + ": the step events");
        const Json prov = Json::parse(slurp(dir / "provenance.json")).value();
        check(mg::orch::provenance::checkRecord(prov, chartSha, midiSha).ok(), label + " " + fixture + ": provenance checks");
        check(prov["cohort"].asString() == "conformance" && prov["send"].isNull() && prov["unknown"].asArray().empty(),
              label + " " + fixture + ": provenance with no send");
        check(prov["conformance"].dump() == header["conformance"].dump(), label + " " + fixture + ": provenance names the same hashes");
        check(!nl::findForbiddenKey(prov), label + " " + fixture + ": no forbidden key in provenance");
    }
    std::printf("%s: %d with MIDI, %d without\n", label.c_str(), withMidi, withoutMidi);
    // A second write is refused (records are written once).
    check(!nr::writeRecords(in).ok(), label + ": a second write is refused");
}
}  // namespace

MG_TEST_MAIN(nollm_records_check) {
    const fs::path root = fs::temp_directory_path() / ("mg-nollm-records-" + std::to_string(static_cast<long long>(
                                                           fs::file_time_type::clock::now().time_since_epoch().count() % 1000000007)));
    fs::remove_all(root);
    auto take = nl::generateTakeBounds(1, nl::kTakeBoundsCases);
    check(take.ok(), "take-bounds fixtures");
    if (take.ok()) checkSet(take.value(), root / "take", "take-bounds");
    auto mixed = nl::generateFixtures(7, 6);
    check(mixed.ok(), "mixed fixtures");
    if (mixed.ok()) checkSet(mixed.value(), root / "mixed", "mixed");
    if (take.ok()) {  // the run names a MIDI it did not hand over
        std::string runText;
        nr::RecordsInput in = inputFor(take.value(), root / "gap", runText);
        in.files.clear();
        auto r = nr::writeRecords(in);
        check(!r.ok() && r.error().code == "nollm.records", "a missing export is nollm.records");
    }
    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("nollm_records_check: OK\n");
    return failures == 0 ? 0 : 1;
}
