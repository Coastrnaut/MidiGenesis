// MG-874 core.r6_theory_fixtures_v2_load: the version 2 theory fixture set (tests/r6/theory/fixtures-v2/, definitions
// docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2.md) reads as checker input. Written before the set
// existed. Checks:
//  - manifest.json parses, has schema mg.theory.fixture_manifest/2 and lists every file of dev/ (no more, no fewer);
//  - every dev/*.notes.json loads with theory::voicedPassageFromNotes (PPQ 480, 4/4, monophonic sorted voices, sorted
//    chord spans);
//  - every dev/*.label.json has schema mg.theory.fixture_label/2, definitions_version 2, the version 2 definitions
//    sha256 of the manifest (top level and per finding), names an existing notes file, lists no rule in both expected
//    and expected_absent, and (worked examples and hard negatives) has a non-empty expected or expected_absent.
// Fails when no passage is found. Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/theory/checkers.h"

namespace {
namespace fs = std::filesystem;
using namespace mg;

int failures = 0;
void fail(const std::string& id, const std::string& what) {
    if (failures < 40) std::printf("FAIL %s: %s\n", id.c_str(), what.c_str());
    ++failures;
}

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

bool endsWith(const std::string& s, const std::string& tail) {
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_theory_fixtures_v2_load_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: r6_theory_fixtures_v2_load_check <fixtures-v2 dir>\n");
        return 2;
    }
    const fs::path root = argv[1];
    const fs::path dev = root / "dev";
    auto manifestDoc = Json::parse(readText(root / "manifest.json"));
    if (!manifestDoc.ok()) {
        std::printf("FAIL manifest.json does not parse\n");
        return 1;
    }
    const Json& man = manifestDoc.value();
    if (man["schema"].asString() != "mg.theory.fixture_manifest/2") fail("manifest", "schema");
    const std::string defs2 = man["definitions"]["v2"]["sha256"].asString();
    if (defs2.size() != 64) fail("manifest", "version 2 definitions sha256");

    std::set<std::string> listed;
    for (const auto& [path, hash] : man["files"].asObject()) listed.insert(path);
    std::set<std::string> present;
    if (fs::exists(dev))
        for (const auto& e : fs::directory_iterator(dev)) present.insert("dev/" + e.path().filename().string());
    for (const auto& p : present)
        if (!listed.count(p)) fail(p, "not listed in the manifest");
    for (const auto& p : listed)
        if (!present.count(p)) fail(p, "listed in the manifest but missing");

    int notes = 0;
    int labels = 0;
    for (const auto& p : present) {
        const std::string name = p.substr(4);
        if (endsWith(name, ".notes.json")) {
            auto doc = Json::parse(readText(dev / name));
            if (!doc.ok()) {
                fail(name, "notes do not parse");
                continue;
            }
            auto passage = theory::voicedPassageFromNotes(doc.value());
            if (!passage.ok()) fail(name, "not checker input: " + passage.error().message);
            ++notes;
        } else if (endsWith(name, ".label.json")) {
            auto doc = Json::parse(readText(dev / name));
            if (!doc.ok()) {
                fail(name, "label does not parse");
                continue;
            }
            const Json& lab = doc.value();
            ++labels;
            if (lab["schema"].asString() != "mg.theory.fixture_label/2") fail(name, "schema");
            if (lab["definitions_version"].asInt() != 2) fail(name, "definitions_version");
            if (lab["definitions_sha256"].asString() != defs2) fail(name, "definitions_sha256");
            const std::string notesName = lab["files"]["notes"].asString();
            if (!present.count("dev/" + notesName)) fail(name, "notes file missing: " + notesName);
            std::set<std::string> found;
            for (const auto& f : lab["expected"].asArray()) {
                found.insert(f["rule_id"].asString());
                if (f["definitions_sha256"].asString() != defs2) fail(name, "finding definitions_sha256");
            }
            std::size_t absent = 0;
            for (const auto& r : lab["expected_absent"].asArray()) {
                ++absent;
                if (found.count(r.asString())) fail(name, "rule in both lists: " + r.asString());
            }
            const bool scored = lab["kind"].asString() == "worked_example" || !lab["hard_negative"].isNull();
            if (scored && found.empty() && absent == 0) fail(name, "empty expected and expected_absent");
        }
    }
    if (labels == 0 || notes == 0) fail("set", "no passage found");
    if (labels != notes) fail("set", "label and notes counts differ");
    if (failures) {
        std::printf("r6_theory_fixtures_v2_load_check: FAIL (%d)\n", failures);
        return 1;
    }
    std::printf("r6_theory_fixtures_v2_load_check: OK notes=%d labels=%d\n", notes, labels);
    return 0;
}
