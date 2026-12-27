// MG-1161 album.stage_contract: the album stage record mg.album.stage/1. Builds the record of the fixture album with its
// compiled songs, compares it with the stored fixture, reads it back byte for byte, checks declared and realised facts,
// and refuses each planted bad record with its own reason: unknown version, cut text, changed value, missing field, no
// bible, two bibles, a bible inside a receipt, another bible, another field twice, another form. MG-3823: version 2.
// Usage: album_stage_check <tests/fixtures/album> <stored record> [--write]
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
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

#define ST_CHECK(x) do { if (!(x)) { std::printf("album_stage_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    std::string t = s.str();
    std::erase(t, '\r');
    return t;
}

std::string reasonOf(const std::string& text) {
    auto r = readStageRecord(text);
    return r.ok() ? "read" : r.error().code;
}

// The record with one edit and a fresh, matching sha256.
template <class Edit>
std::string resigned(const std::string& text, Edit edit) {
    Json j = Json::parse(text).value();
    j.mutObject().erase("sha256");
    edit(j);
    j["sha256"] = sha256Hex(j.dump());
    return j.dump();
}
}  // namespace

MG_TEST_MAIN_ARGS(album_stage_check, int argc, char** argv) {
    ST_CHECK(argc > 2);
    const std::string dir = argv[1];
    auto json = Json::parse(readFile(dir + "/album.json"));
    ST_CHECK(json.ok());
    auto album = albumFromJson(json.value());
    ST_CHECK(album.ok() && album->tracks.size() == 4);
    std::vector<Composition> songs;
    for (const auto& t : album->tracks) {
        const std::string file = t.id == "ignition" ? "01_ignition" : t.id == "long-watch" ? "02_long_watch" : t.id == "squall-line" ? "03_squall_line" : "04_first_light";
        const auto plan = mgl::loadPlanSource(readFile(dir + "/" + file + ".mgl"));
        ST_CHECK(plan.document);
        auto compiled = mgl::compile(*plan.document, {});
        ST_CHECK(compiled.ok());
        songs.push_back(*compiled.composition);
    }
    // The fourth song has no realisation.
    const std::vector<const Composition*> scores = {&songs[0], &songs[1], &songs[2], nullptr};
    const std::string binary(64, 'a');
    auto built = buildStageRecord(album.value(), "rev_fixture", binary, scores);
    ST_CHECK(built.ok());
    const std::string text = stageRecordText(built.value());
    if (argc > 3 && std::string(argv[3]) == "--write") {
        std::ofstream(argv[2], std::ios::binary) << text << "\n";
        std::printf("written\n");
        return 0;
    }

    // Round trip, of the built and of the stored record.
    std::string stored = readFile(argv[2]);
    ST_CHECK(!stored.empty() && stored.back() == '\n');
    stored.pop_back();
    ST_CHECK(stored == text);
    auto back = readStageRecord(stored);
    ST_CHECK(back.ok() && back.value() == built.value() && stageRecordText(back.value()) == stored);

    // One bible, one receipt per song, declared beside realised facts.
    const Json j = Json::parse(text).value();
    ST_CHECK(j["songs"].size() == 4 && j["seams"].size() == 3 && j["bible"] == albumToJson(album.value())["bible"]);
    ST_CHECK(j["seam_tempo_rule"].asString() == "album tempo band");
    for (std::size_t i = 0; i < 4; ++i) {
        const Json& s = j["songs"].asArray()[i];
        ST_CHECK(s["id"].asString() == album->tracks[i].id && s["position"].asInt() == static_cast<int>(i) + 1);
        ST_CHECK(s["declared"]["tempo"].asInt() == album->tracks[i].tempo && s["declared"]["key"].asString() == album->tracks[i].key);
        ST_CHECK(s["bible_sha256"].asString() == bibleSha256(album->bible));
        if (i == 3) {
            ST_CHECK(s["realised"].asString() == "missing");
            continue;
        }
        ST_CHECK(s["realised"]["tempo_start"].asDouble() == songs[i].timeMap.bpmAt(0));
        ST_CHECK(s["realised"]["keys"].size() == 1 + songs[i].keyChanges.size() && s["realised"]["programs"].size() > 0);
        ST_CHECK(s["realised"]["motifs"].size() > 0);
    }
    const auto& seams = j["seams"].asArray();
    ST_CHECK(seams[0]["tempo"]["outcome"].asString() == "within_band" && seams[2]["tempo"]["outcome"].asString() == "missing");
    ST_CHECK(seams[0]["key"].asString() == "undeclared" && j["not_declared"].size() == 0);

    // An empty palette is "not declared"; a tempo outside the band shows; a declared key relation is named.
    Album bare = album.value();
    bare.bible.palette.clear();
    bare.bible.tempoBand = {60, 61};
    bare.relations = RelationPlan{};
    bare.relations->pairs.resize(3);
    bare.relations->pairs[0].key = "relative";
    auto other = buildStageRecord(bare, "rev_fixture", binary, scores);
    ST_CHECK(other.ok());
    const Json o = Json::parse(stageRecordText(other.value())).value();
    ST_CHECK(o["not_declared"].size() == 1 && o["not_declared"].asArray()[0].asString() == "palette");
    ST_CHECK(o["seams"].asArray()[0]["tempo"]["outcome"].asString() == "outside_band" && o["seams"].asArray()[0]["key"].asString() == "relative");
    ST_CHECK(reasonOf(stageRecordText(other.value())) == "read");

    // MG-3823, version 2: titles, hooks and key results; a version 1 text stays as it is and is no version 2 text.
    StageRecord second = other.value();
    ST_CHECK(addStageFacts(second, bare, scores).ok() && second.version == 2);
    const std::string text2 = stageRecordText(second);
    const auto back2 = readStageRecord(text2);
    ST_CHECK(back2.ok() && back2.value() == second && stageRecordText(back2.value()) == text2);
    const Json j2 = Json::parse(text2).value();
    ST_CHECK(j2["schema"].asString() == "mg.album.stage/2" && j2["songs"].asArray()[0]["declared"]["title"].asString() == bare.tracks[0].title);
    ST_CHECK(j2["songs"].asArray()[0]["realised"]["title"].asString() == songs[0].title && !songs[0].title.empty());
    ST_CHECK(j2["seams"].asArray()[0]["key_outcome"].asString() == "holds");  // G major to E minor
    ST_CHECK(j2["seams"].asArray()[1]["key_outcome"].asString() == "undeclared");
    ST_CHECK(reasonOf(resigned(text, [](Json& r) { r["schema"] = "mg.album.stage/2"; })) == "album_stage.truncated");
    ST_CHECK(reasonOf(resigned(text2, [](Json& r) { r["schema"] = "mg.album.stage/1"; })) == "album_stage.not_canonical");
    ST_CHECK(reasonOf(resigned(text2, [](Json& r) { r["seams"].mutArray()[0].mutObject().erase("key_outcome"); })) == "album_stage.truncated");
    ST_CHECK(reasonOf(resigned(text2, [](Json& r) { r["seams"].mutArray()[0]["key_outcome"] = "violated"; })) == "album_stage.not_canonical");
    ST_CHECK(reasonOf(resigned(text2, [](Json& r) { r["songs"].mutArray()[0]["realised"].mutObject().erase("hooks"); })) == "album_stage.truncated");

    // Planted bad records.
    for (std::size_t n = 0; n < text.size(); n += 97) ST_CHECK(reasonOf(text.substr(0, n)) == "album_stage.truncated");
    ST_CHECK(reasonOf(text.substr(0, text.size() - 1)) == "album_stage.truncated");
    // MG-4117: version 3 exists now, so the planted unknown version is 4.
    const std::string next = resigned(text, [](Json& r) { r["schema"] = "mg.album.stage/4"; });
    ST_CHECK(reasonOf(next) == "album_stage.unknown_version");
    ST_CHECK(readStageRecord(next).error().message.find("mg.album.stage/4") != std::string::npos);
    ST_CHECK(reasonOf(resigned(text, [](Json& r) { r.mutObject().erase("songs"); })) == "album_stage.truncated");
    Json changed = j;
    changed.mutObject()["album_revision"] = "rev_other";
    ST_CHECK(reasonOf(changed.dump()) == "album_stage.digest_mismatch");
    ST_CHECK(reasonOf(resigned(text, [](Json& r) { r.mutObject().erase("bible"); })) == "album_stage.missing_bible");
    ST_CHECK(reasonOf("{\"bible\":" + j["bible"].dump() + "," + text.substr(1)) == "album_stage.duplicate_bible");
    ST_CHECK(reasonOf(resigned(text, [&](Json& r) { r["songs"].mutArray()[1]["bible"] = j["bible"]; })) == "album_stage.duplicate_bible");
    ST_CHECK(reasonOf("{\"songs\":[]," + text.substr(1)) == "album_stage.duplicate_field");
    ST_CHECK(reasonOf(resigned(text, [](Json& r) { r["bible"]["harmonic_signature"] = "I-V"; })) == "album_stage.other_bible");
    ST_CHECK(reasonOf(resigned(text, [](Json& r) { r["quality"] = "good"; })) == "album_stage.not_canonical");
    ST_CHECK(reasonOf(text + " ") == "album_stage.not_canonical");
    std::printf("album_stage_check: OK\n");
    return 0;
}
