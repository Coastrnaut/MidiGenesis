// MG-3674: the no-LLM conformance companion on dev seeds only (7 and 8), never the set posted to research.
// Generator: byte reproducibility, seed sensitivity, full catalogue coverage and all six dialect/version pairs in 12
// charts, synthetic titles, a pinned manifest sha. Runner: refusals before running, one row per chart in order, every
// stage a product object or "no product report", determinism. No key that states an expected outcome, at any depth.
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <set>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/nollm.h"

using namespace mg;
using namespace mg::chart::nollm;

#define CK(x) do { if (!(x)) { std::fprintf(stderr, "nollm_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (false)

namespace {
const char* kPinnedManifest = "538b402c79553d5477c14059499b18bcc2e52f6d626ea5a834844a152f17a4fe";  // sha256 of manifest.dump(2) + "\n" for seed 7, count 12
const std::string kHash(64, 'a');

std::map<std::string, std::string> files(const FixtureSet& s) {
    std::map<std::string, std::string> m;
    for (const auto& c : s.charts) m[c.file] = c.text;
    return m;
}
bool productOrNone(const Json& v) { return v.isObject() || (v.isString() && v.asString() == kNoReport); }
}  // namespace

MG_TEST_MAIN(nollm_check) {
    // US1: generation
    CK(!generateFixtures(7, 0) && generateFixtures(7, 0).error().code == "nollm.count");
    CK(!generateFixtures(7, kMaxCount + 1));
    const auto a = generateFixtures(7, 12), b = generateFixtures(7, 12), c = generateFixtures(8, 12);
    CK(a && b && c);
    const std::string ma = a.value().manifest.dump(2) + "\n";
    CK(ma == b.value().manifest.dump(2) + "\n" && files(a.value()) == files(b.value()));
    CK(files(a.value()) != files(c.value()));
    std::printf("nollm_check: manifest sha256 %s generator %s\n", sha256Hex(ma).c_str(), generatorSha256().c_str());
    CK(sha256Hex(ma) == kPinnedManifest);
    std::set<std::string> catalogueIds, used;
    for (const auto& t : catalogue()) catalogueIds.insert(t.id);
    std::set<std::string> pairs;
    int offCatalogue = 0;
    const auto& entries = a.value().manifest["charts"].asArray();
    CK(entries.size() == 12);
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& e = entries[i];
        const auto& chart = a.value().charts[i];
        CK(e["sha256"].asString() == sha256Hex(chart.text) && chart.text.find('\r') == std::string::npos);
        CK(chart.text.find("SONG \"Fixture " + chart.fixture.substr(1) + "\"") != std::string::npos);
        pairs.insert(e["dialect"].asString() + std::to_string(e["version"].asInt()));
        for (const auto& d : e["directives"].asArray()) {
            used.insert(d["id"].asString());
            offCatalogue += d["in_place"].asBool() ? 0 : 1;
        }
        CK(e["edits"].size() <= 5);
    }
    // FR-003: the smallest and the largest of each bounded value (charts 1 to 6 write the smallest, 7 to 12 the largest), and the special takes.
    std::string all;
    for (const auto& chart : a.value().charts) all += "\n" + chart.text;
    for (const char* line : {"\nTEMPO 20\n", "\nTEMPO 400\n", "\nTEMPO 1 20\n", "\nTEMPO 1 400\n", "\nSWING 45\n", "\nSWING 75\n", " swing=45\n", " swing=75\n",
                             " late=-50\n", " late=50\n", "\nPUMP 0\n", "\nPUMP 127\n", "\nBARS 1\n", "\nBARS 64\n", "\nSECTION \"S1\" bars=1\n",
                             "\nSECTION \"S1\" bars=200\n", "\nN 1:2:C2:1 5:2:E2:90\n", "\nN 1:2:C2:127 5:2:E2:90\n", "\nTAKE SNARE preserve order 1 ",
                             "\nTAKE SNARE preserve order 128 ", " preserve empty\n", "\nTAKE TOMS 0 480 45 90 240 480 45 90\n"})
        if (all.find(line) == std::string::npos) {
            std::fprintf(stderr, "nollm_check: FAIL no chart has the boundary line%s\n", line);
            return 1;
        }
    CK(used == catalogueIds);
    CK(pairs.size() == 6 && offCatalogue >= 12);
    CK(!findForbiddenKey(a.value().manifest));

    // US2: the runner
    const auto fa = files(a.value());
    const std::string msha = sha256Hex(ma);
    CK(!runFixtures(a.value().manifest, fa, "", msha, "t") && runFixtures(a.value().manifest, fa, "", msha, "t").error().code == "nollm.outcomes_hash");
    CK(runFixtures(a.value().manifest, fa, std::string(64, 'A'), msha, "t").error().code == "nollm.outcomes_hash");
    CK(runFixtures(Json::object(), fa, kHash, msha, "t").error().code == "nollm.manifest");
    auto tampered = fa;
    tampered["F0003.chart"] += " ";
    CK(runFixtures(a.value().manifest, tampered, kHash, msha, "t").error().code == "nollm.fixture_digest");
    auto missing = fa;
    missing.erase("F0005.chart");
    CK(runFixtures(a.value().manifest, missing, kHash, msha, "t").error().code == "nollm.fixture_digest");
    const auto r1 = runFixtures(a.value().manifest, fa, kHash, msha, "t");
    if (!r1) std::fprintf(stderr, "%s: %s\n", r1.error().code.c_str(), r1.error().message.c_str());
    CK(r1.ok());
    const auto r2 = runFixtures(a.value().manifest, fa, kHash, msha, "t");
    CK(r1.value().run.dump() == r2.value().run.dump() && r1.value().files == r2.value().files);
    const Json& run = r1.value().run;
    CK(run["outcomes_sha256"].asString() == kHash && run["manifest_sha256"].asString() == msha);
    CK(run["rows"].size() == 12);
    int edits = 0, written = 0, refused = 0, findings = 0;
    for (std::size_t i = 0; i < 12; ++i) {
        const auto& row = run["rows"].asArray()[i];
        CK(row["fixture"].asString() == entries[i]["fixture"].asString());
        CK(productOrNone(row["check"]) && productOrNone(row["build"]));
        findings += static_cast<int>(row["check"]["findings"].size());
        CK(row["edits"].size() == entries[i]["edits"].size());
        for (const auto& e : row["edits"].asArray()) {
            ++edits;
            CK(productOrNone(e["extract"]) && productOrNone(e["write"]));
            if (e["write"].isObject() && e["write"]["chart_sha256"].isString()) ++written;
            if (e["write"].isObject() && e["write"]["code"].isString()) ++refused;
        }
    }
    std::printf("nollm_check: %d findings, %d edits, %d written, %d refused, %zu files\n", findings, edits, written, refused,
                r1.value().files.size());
    CK(findings > 0 && edits > 0 && written > 0);
    // US3
    if (const auto k = findForbiddenKey(run)) std::fprintf(stderr, "forbidden key %s\n", k->c_str());
    CK(!findForbiddenKey(run));
    CK(findForbiddenKey(Json(JsonObject{{"a", Json(JsonArray{Json(JsonObject{{"verdict", 1}})})}})).value_or("") == "verdict");
    // Amendment 001: the TAKE-bounds class (opt-in; the default class above keeps its pin)
    CK(generateTakeBounds(7, 0).error().code == "nollm.count" && !generateTakeBounds(7, kTakeBoundsCases + 1));
    const auto tb = generateTakeBounds(7, kTakeBoundsCases), tb2 = generateTakeBounds(7, kTakeBoundsCases);
    CK(tb && tb2 && tb.value().manifest.dump() == tb2.value().manifest.dump() && files(tb.value()) == files(tb2.value()));
    CK(tb.value().manifest["class"].asString() == "take_bounds");
    CK(tb.value().manifest["generator"]["sha256"].asString() != generatorSha256());
    std::set<std::string> fields;
    for (const auto& e : tb.value().manifest["charts"].asArray()) {
        CK(e["class"].asString() == "take_bounds" && e["directives"].size() == 1 && e["edits"].size() == 0);
        fields.insert(e["case"]["field"].asString());
    }
    CK(fields.size() == 5 && tb.value().charts.size() == 29);
    CK(tb.value().charts[8].text.find("\nTAKE KICK 100000000 120 36 100\n") != std::string::npos);
    const std::string tsha = sha256Hex(tb.value().manifest.dump(2) + "\n");
    const auto tr = runFixtures(tb.value().manifest, files(tb.value()), kHash, tsha, "t");
    CK(tr && tr.value().run["rows"].size() == 29 && !findForbiddenKey(tr.value().run) && !findForbiddenKey(tb.value().manifest));
    int built = 0, stopped = 0;
    for (const auto& row : tr.value().run["rows"].asArray()) {
        CK(productOrNone(row["check"]) && productOrNone(row["build"]));
        (row["build"]["code"].isString() ? stopped : built) += 1;
    }
    std::printf("nollm_check: take-bounds %d built, %d build codes\n", built, stopped);
    std::printf("nollm_check: OK\n");
    return 0;
}
