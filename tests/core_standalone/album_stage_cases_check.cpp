// MG-3824 backlog.mg_3824.ac01: 14 planted albums, a holding and a broken one for each of the measures A1-A6 and H1. Builds the
// album-stage record of every case, judges it from the record's text alone and compares label and place with the index cases.json.
// Planted in memory: every label swapped in turn, a changed file, a changed index, a dropped and a doubled case, a missing reason.
// Usage: album_stage_cases_check <tests/fixtures/album_stage/planted> [--hashes]
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/composer/album_stage.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"

using namespace mg;
using namespace mg::album;

namespace {

// A changed index needs a new version, and that version's sha256 here.
const std::map<int, std::string> kIndexSha256 = {{1, "1c8d2abfb011eb1b3dbb37d6a95ce3c0bcb7585de8940f8474260417fd4b3ed3"}};
const std::vector<std::string> kMeasures{"A1", "A2", "A3", "A4", "A5", "A6", "H1"};

using Files = std::map<std::string, std::string>;  // name -> text with line feeds only

Files readFolder(const std::string& dir) {
    Files files;
    for (const auto& e : std::filesystem::directory_iterator(dir)) {
        std::ifstream in(e.path(), std::ios::binary);
        std::ostringstream s;
        s << in.rdbuf();
        std::string text = s.str();
        std::erase(text, '\r');
        files[e.path().filename().string()] = text;
    }
    return files;
}

struct Verdict {
    std::string label;
    std::vector<std::string> where;
};

// One measure on one record. Reads the record's text and nothing else.
Verdict judge(const std::string& measure, const std::string& recordText) {
    const Json record = Json::parse(recordText).value();
    const auto& songs = record["songs"].asArray();
    const auto& seams = record["seams"].asArray();
    const Json& bible = record["bible"];
    bool declared = false, missing = false;
    std::vector<std::string> where;

    for (const Json& song : songs) missing = missing || song["realised"].isString();
    if (missing) return {"not_run", {}};

    if (measure == "A4") {
        for (std::size_t i = 0; i < seams.size(); ++i) {
            const std::string tempo = seams[i]["tempo"]["outcome"].asString(), key = seams[i]["key_outcome"].asString();
            declared = declared || bible.contains("tempo_band") || key != "undeclared";
            if (tempo == "outside_band" || key == "violated") where.push_back(songs[i]["id"].asString() + ">" + songs[i + 1]["id"].asString());
        }
    } else if (measure == "H1") {
        declared = true;
        std::map<std::string, std::string> firstSong;  // hook fingerprint -> the first song that has it
        for (const Json& song : songs)
            for (const Json& hook : song["realised"]["hooks"].asArray()) {
                const auto [at, added] = firstSong.emplace(hook.asString(), song["id"].asString());
                const std::string pair = at->second + "=" + song["id"].asString();
                // Two songs can share several hooks; the pair is named once.
                if (!added && at->second != song["id"].asString() && std::find(where.begin(), where.end(), pair) == where.end()) where.push_back(pair);
            }
    } else {
        std::set<int> palette;
        for (const Json& part : bible["palette"].asArray()) palette.insert(static_cast<int>(part["program"].asInt()));
        for (const Json& song : songs) {
            const Json &want = song["declared"], &has = song["realised"];
            bool good = true;
            if (measure == "A1") {
                declared = true;
                good = has["title"].asString() == want["title"].asString();
            } else if (measure == "A2") {
                declared = true;
                good = std::abs(has["tempo_start"].asDouble() - want["tempo"].asDouble()) <= 0.01;
            } else if (measure == "A3") {
                declared = true;
                good = has["keys"].asArray()[0].asString() == want["key"].asString();
            } else if (measure == "A5") {
                declared = bible["motifs"].size() > 0;
                good = has["motifs"].size() == bible["motifs"].size();
            } else if (measure == "A6") {
                declared = !palette.empty();
                for (const Json& program : has["programs"].asArray()) good = good && palette.count(static_cast<int>(program.asInt())) > 0;
            }
            if (!good) where.push_back(song["id"].asString());
        }
    }
    if (!declared) return {"not_applicable", {}};
    return {where.empty() ? "holds" : "violated", where};
}

// Empty, or why the set of files is refused (names the file or the case).
std::string indexDefect(const Files& files) {
    const std::string& text = files.at("cases.json");
    const auto parsed = Json::parse(text);
    if (!parsed.ok()) return "cases.json cannot be read";
    const Json& index = parsed.value();
    if (index["schema"].asString() != "mg.album.stage_cases/1") return "cases.json has another schema";
    const auto version = kIndexSha256.find(static_cast<int>(index["version"].asInt()));
    if (version == kIndexSha256.end()) return "cases.json has an unknown version";
    if (version->second != sha256Hex(text)) return "cases.json changed without a new version";
    for (const auto& [name, content] : files) {
        if (name == "cases.json") continue;
        if (!index["files"].contains(name)) return name + " is not in the index";
        if (index["files"][name].asString() != sha256Hex(content)) return name + " differs from its sha256";
    }
    for (const auto& [name, sha] : index["files"].asObject())
        if (!files.count(name)) return name + " is missing";
    return "";
}

// Empty, or the first case that is missing, doubled, without a reason or has another label or place than the index says.
std::string caseDefect(const Json& index, const std::map<std::string, std::string>& records) {
    std::set<std::string> seen;
    for (const Json& c : index["cases"].asArray()) {
        const std::string name = c["name"].asString();
        if (!seen.insert(name).second) return name + " is there twice";
        const Verdict v = judge(c["measure"].asString(), records.at(name));
        std::vector<std::string> where;
        for (const Json& w : c["where"].asArray()) where.push_back(w.asString());
        if (v.label != c["label"].asString()) return name + ": found " + v.label + ", the index says " + c["label"].asString();
        if (v.where != where) return name + ": another place";
        if ((v.label == "holds") != name.ends_with("-P")) return name + ": the name and the label do not agree";
    }
    for (const Json& c : index["not_expressible"].asArray()) {
        const std::string name = c["name"].asString();
        if (!seen.insert(name).second) return name + " is there twice";
        if (!c.contains("reason") || c["reason"].asString().empty()) return name + " has no reason";
    }
    for (const auto& m : kMeasures)
        for (const char* side : {"-P", "-F"})
            if (!seen.count("FX-" + m + side)) return "FX-" + m + side + " is missing";
    if (seen.size() != 2 * kMeasures.size()) return "there is an unknown case";
    return "";
}

// The version 2 record of a case, or an empty text.
std::string recordOf(const Json& c, const Files& files) {
    const auto album = albumFromJson(Json::parse(files.at(c["album"].asString())).value());
    if (!album.ok()) {
        std::printf("album: %s\n", album.error().message.c_str());
        return "";
    }
    std::vector<Composition> songs;
    for (const Json& file : c["songs"].asArray()) {
        const auto plan = mgl::loadPlanSource(files.at(file.asString()));
        if (!plan.document) return "";
        auto compiled = mgl::compile(*plan.document, {});
        if (!compiled.ok()) return "";
        songs.push_back(*compiled.composition);
    }
    std::vector<const Composition*> scores;
    for (const auto& s : songs) scores.push_back(&s);
    auto record = buildStageRecord(album.value(), "planted", std::string(64, 'a'), scores);
    if (!record.ok() || !addStageFacts(record.value(), album.value(), scores).ok()) return "";
    return stageRecordText(record.value());
}

Json withoutCase(const Json& index, std::size_t drop) {
    Json out = index;
    Json cases = Json::array();
    for (std::size_t i = 0; i < index["cases"].size(); ++i)
        if (i != drop) cases.push(index["cases"].asArray()[i]);
    out["cases"] = cases;
    return out;
}

}  // namespace

#define CASE_CHECK(x, what)                                                                      \
    do {                                                                                         \
        if (!(x)) {                                                                              \
            std::printf("album_stage_cases_check: FAIL %s (line %d)\n", (what).c_str(), __LINE__); \
            return 1;                                                                            \
        }                                                                                        \
    } while (0)

MG_TEST_MAIN_ARGS(album_stage_cases_check, int argc, char** argv) {
    CASE_CHECK(argc > 1, std::string("usage: album_stage_cases_check FOLDER [--hashes]"));
    const Files files = readFolder(argv[1]);
    if (argc > 2 && std::string(argv[2]) == "--hashes") {
        for (const auto& [name, text] : files) std::printf("%s %s\n", sha256Hex(text).c_str(), name.c_str());
        return 0;
    }
    CASE_CHECK(files.count("cases.json"), std::string("no cases.json"));
    CASE_CHECK(indexDefect(files).empty(), indexDefect(files));
    const Json index = Json::parse(files.at("cases.json")).value();

    std::map<std::string, std::string> records;
    for (const Json& c : index["cases"].asArray()) {
        const std::string name = c["name"].asString();
        records[name] = recordOf(c, files);
        CASE_CHECK(!records[name].empty(), name + ": no record");
        const Verdict v = judge(c["measure"].asString(), records[name]);
        std::printf("%s %s", name.c_str(), v.label.c_str());
        for (const auto& w : v.where) std::printf(" %s", w.c_str());
        std::printf("\n");
    }
    CASE_CHECK(caseDefect(index, records).empty(), caseDefect(index, records));

    // Planted: each label swapped, each case dropped.
    const std::size_t n = index["cases"].size();
    for (std::size_t i = 0; i < n; ++i) {
        const std::string name = index["cases"].asArray()[i]["name"].asString();
        Json swapped = index;
        Json& label = swapped["cases"].mutArray()[i]["label"];
        label = std::string(label.asString() == "holds" ? "violated" : "holds");
        CASE_CHECK(caseDefect(swapped, records).starts_with(name + ": found"), name + ": a swapped label is not noticed");
        CASE_CHECK(caseDefect(withoutCase(index, i), records) == name + " is missing", name + ": a dropped case is not noticed");
    }
    // Planted: a case twice; a case that cannot be expressed, with and without a reason.
    Json twice = index;
    twice["cases"].push(index["cases"].asArray()[0]);
    CASE_CHECK(caseDefect(twice, records) == "FX-A1-P is there twice", std::string("a doubled case is not noticed"));
    Json listed = withoutCase(index, 0);
    Json entry = Json::object();
    entry["name"] = std::string("FX-A1-P");
    listed["not_expressible"].push(entry);
    CASE_CHECK(caseDefect(listed, records) == "FX-A1-P has no reason", std::string("a missing reason is not noticed"));
    listed["not_expressible"].mutArray()[0]["reason"] = std::string("planted");
    CASE_CHECK(caseDefect(listed, records).empty(), caseDefect(listed, records));
    // Planted: a changed file, a file that is not in the index, a changed index.
    Files changed = files;
    changed["two.mgl"] += "\n";
    CASE_CHECK(indexDefect(changed) == "two.mgl differs from its sha256", std::string("a changed file is not noticed"));
    changed = files;
    changed["five.mgl"] = "MGL 1\n";
    CASE_CHECK(indexDefect(changed) == "five.mgl is not in the index", std::string("an extra file is not noticed"));
    changed = files;
    changed["cases.json"] += "\n";
    CASE_CHECK(indexDefect(changed) == "cases.json changed without a new version", std::string("a changed index is not noticed"));

    // An album that declares nothing, and a song without a version, are never "holds".
    const Json clean = Json::parse(records.at("FX-A1-P")).value();
    Json bare = clean;
    bare["bible"]["motifs"] = Json::array();
    bare["bible"]["palette"] = Json::array();
    CASE_CHECK(judge("A5", bare.dump()).label == "not_applicable" && judge("A6", bare.dump()).label == "not_applicable", std::string("an undeclared measure"));
    Json gap = clean;
    gap["songs"].mutArray()[1]["realised"] = std::string("missing");
    for (const auto& m : kMeasures) CASE_CHECK(judge(m, gap.dump()).label == "not_run", m + ": a missing song");

    std::printf("album_stage_cases_check: OK\n");
    return 0;
}
