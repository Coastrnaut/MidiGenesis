// MG-717 (R6-145) core.r6_construct_levels: every planting of the level set (24 main-set songs x 9 constructs x
// 6 levels x 3 seeds) is reproducible, level 0 returns the input byte for byte (composition hash and SMF bytes), labels
// carry the required fields, bad requests fail with their codes, and the regenerated manifest equals the committed
// tests/r6/metamorphic/levels/manifest.json. `--write <songs> <levels>` rewrites the manifest and creates frozen.json
// when it is missing (a frozen set is changed only with a hand-written deviation entry). Qt-free, offline.
#include "mg_test_main.h"

#include "levels_test_util.h"
#include "midigenesis/midi/smf.h"

using namespace mrtest;
namespace an = mg::analysis;

MG_TEST_MAIN_ARGS(r6_construct_levels_check, int argc, char** argv) {
    const bool write = argc == 4 && std::string(argv[1]) == "--write";
    if (!write && argc != 3) {
        std::printf("usage: r6_construct_levels_check <songs dir> <levels dir> | --write <songs dir> <levels dir>\n");
        return 2;
    }
    const std::string songsDir = write ? argv[2] : argv[1];
    const std::filesystem::path levelsDir = write ? argv[3] : argv[2];
    const auto songs = loadSongs(songsDir);
    check(songs.size() == 24, "24 R6-004 main-set songs loaded (got " + std::to_string(songs.size()) + ")");

    int plantings = 0, level0 = 0;
    const auto manifest = lvtest::forEachPlanting(songs, [&](const Song& s, const an::ConstructRequest& req, const an::PlantResult& res) {
        ++plantings;
        const std::string tag = s.name + "/" + req.construct + "/L" + std::to_string(req.level) + "/" + std::to_string(req.seed);
        // Reproducible from (song, construct, level, seed).
        auto again = an::plantConstruct(s.comp, req);
        check(again.ok() && again.value().label.dump() == res.label.dump() &&
                  an::compositionSha256(again.value().output) == an::compositionSha256(res.output),
              tag + " reproducible");
        const auto& L = res.label;
        for (const char* k : {"schema", "class", "generator_version", "song_id", "construct", "level", "seed", "unit", "eligible", "planted",
                              "units", "input_sha256", "output_sha256"})
            check(L.contains(k), tag + " label has " + k);
        check(L["schema"].asString() == an::kPlantedLabelsSchema && L["class"].asString() == "construct", tag + " one label schema, class construct");
        check(L["output_sha256"].asString() == an::compositionSha256(res.output), tag + " output hash in the label");
        if (req.level == 0) {
            ++level0;
            check(L["planted"].asInt() == 0, tag + " level 0 plants nothing");
            check(L["output_sha256"].asString() == L["input_sha256"].asString(), tag + " level 0 hash equals the input");
            check(mg::midi::writeSmf(mg::midi::compositionToSmf(res.output)) == mg::midi::writeSmf(mg::midi::compositionToSmf(s.comp)),
                  tag + " level 0 SMF bytes equal the input");
        } else if (L["planted"].asInt() > 0) {
            check(L["output_sha256"].asString() != L["input_sha256"].asString(), tag + " planted units change the song");
        }
    });
    std::printf("plantings %d (level 0: %d)\n", plantings, level0);
    check(plantings == 24 * 9 * 6 * 3, "3,888 plantings");

    // Bad requests.
    if (!songs.empty()) {
        auto u = an::plantConstruct(songs.front().comp, {"x", "no_such_construct", 1, 1});
        check(!u.ok() && u.error().code == "construct.unknown", "unknown construct -> construct.unknown");
        auto b = an::plantConstruct(songs.front().comp, {"x", "repetition", 6, 1});
        check(!b.ok() && b.error().code == "construct.bad_level", "level 6 -> construct.bad_level");
        auto n = an::plantConstruct(songs.front().comp, {"x", "repetition", -1, 1});
        check(!n.ok() && n.error().code == "construct.bad_level", "level -1 -> construct.bad_level");
    }

    // Level-set coverage: every construct plants something on some song at level 5 (no dead construct).
    for (const auto& c : an::constructNames()) {
        int total = 0;
        for (const auto& e : manifest["entries"].asArray())
            if (e["construct"].asString() == c) total += static_cast<int>(e["planted"].asArray()[5].asArray()[0].asInt());
        std::printf("  %-20s level-5 planted units over 24 songs (seed 1): %d\n", c.c_str(), total);
        check(total > 0, c + " plants units on the main set");
    }

    const std::string text = lvtest::manifestText(manifest);
    const auto manifestPath = levelsDir / "manifest.json";
    const auto frozenPath = levelsDir / "frozen.json";
    if (write) {
        if (mrtest::failures) {
            std::printf("not writing: %d failure(s)\n", mrtest::failures);
            return 1;
        }
        std::filesystem::create_directories(levelsDir);
        bool ok = lvtest::writeFile(manifestPath, text);
        if (!std::filesystem::exists(frozenPath)) {
            mg::Json f = mg::Json::object();
            f["schema"] = lvtest::kFrozenSchema;
            f["manifest_sha256"] = mg::sha256Hex(text);
            f["frozen_on"] = "2026-12-06";
            f["frozen_by"] = "MG-717";
            f["deviations"] = mg::Json::array();
            ok = ok && lvtest::writeFile(frozenPath, f.dump(2) + "\n");
            std::printf("froze level set sha256 %s\n", mg::sha256Hex(text).c_str());
        } else {
            std::printf("frozen.json exists: a changed level set needs a deviation entry (new sha256 %s)\n", mg::sha256Hex(text).c_str());
        }
        std::printf("wrote %s: %s\n", manifestPath.string().c_str(), ok ? "ok" : "failed");
        return ok ? 0 : 2;
    }
    check(lvtest::noCr(lvtest::readFile(manifestPath)) == text, "regenerated manifest equals the committed manifest.json");
    if (mrtest::failures) {
        std::printf("r6_construct_levels_check: %d failure(s)\n", mrtest::failures);
        return 1;
    }
    std::printf("r6_construct_levels_check: OK\n");
    return 0;
}
