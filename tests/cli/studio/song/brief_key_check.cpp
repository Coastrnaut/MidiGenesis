// MG-3986 ai.brief_key_text: `studio song create --brief FILE` with the key texts people write. The key is in the generation plan as it
// was named, or the command is refused with the field and an example, and then nothing is saved. In-memory songs, made-up briefs and the
// built-in planner; no provider, no network.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

using mg::Json;
using namespace mg::ws;
namespace st = mg::studio;
namespace fs = std::filesystem;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

fs::path g_work;
std::map<std::string, std::shared_ptr<MemoryWorkspaceStore>> g_stores;

std::shared_ptr<MemoryWorkspaceStore> buildFresh() {
    auto store = std::make_shared<MemoryWorkspaceStore>();
    auto ms = std::make_shared<std::int64_t>(1764892800000);
    auto state = std::make_shared<std::uint64_t>(0x3986);
    IdGenerator ids([ms] { return *ms += 7; },
                    [state](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            *state = *state * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(*state >> 56);
                        }
                        return true;
                    });
    WorkspaceService::Clock clock = [ms] { return UtcTime{*ms += 11}; };
    auto svc = WorkspaceService::create(*store, "Brief key", ids, clock);
    if (!svc.ok()) return {};
    return store;
}

st::Host testHost() {
    st::Host h;
    h.program = "studio_song_brief_key_check";
    h.openProject = [](const std::string& dir, bool, bool dryRun) -> mg::Result<st::ProjectAccess> {
        auto k = g_stores.find(dir);
        if (k == g_stores.end()) return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        a.store = dryRun ? buildFresh() : k->second;
        return a;
    };
    return h;
}

struct RunOut {
    int code = -1;
    Json env;
    std::string errCode() const { return env["error"]["code"].asString(); }
    std::string errMessage() const { return env["error"]["message"].asString(); }
    std::string describe() const { return "exit " + std::to_string(code) + " " + errCode() + " " + errMessage(); }
};

// `studio song create` up to the generated song, for a made-up brief with this key (and these sections of 8 bars); the generation plan goes
// to `planFile`.
RunOut create(const std::string& name, const std::string& key, const std::string& planFile, const std::vector<std::string>& sections = {}) {
    Json value = Json::object();
    value["value"] = Json(key);
    value["stated_in_text"] = Json(true);
    Json tempo = Json::object();
    tempo["value"] = Json(104);
    tempo["stated_in_text"] = Json(true);
    Json b = Json::object();
    b["schema"] = Json("midigenesis.r6.brief_targets.v1");
    b["brief_id"] = Json("made-up-1");
    b["tempo_bpm"] = tempo;
    b["key"] = value;
    if (!sections.empty()) {
        Json rows = Json::array();
        for (const auto& label : sections) {
            Json s = Json::object();
            s["name"] = Json(label);
            s["bars"] = Json(8);
            rows.push(s);
        }
        Json wanted = Json::object();
        wanted["value"] = rows;
        wanted["stated_in_text"] = Json(true);
        b["sections"] = wanted;
    }
    const fs::path file = g_work / (name + ".json");
    std::ofstream(file, std::ios::binary) << b.dump();

    g_stores[name] = buildFresh();
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run({"studio", "song", "create", "--project", name, "--brief", mg::pathToUtf8(file), "--until", "generate", "--plan-out", planFile, "--overwrite",
                      "--seed", "20261223", "--clock", "2026-12-23T00:00:00Z", "--json"},
                     testHost(), out, err, in);
    if (auto j = Json::parse(out.str()); j.ok()) r.env = j.value();
    return r;
}

std::size_t songBranches(const std::string& name) {
    auto svc = WorkspaceService::open(*g_stores[name]);
    if (!svc.ok()) return 0;
    std::size_t n = 0;
    auto all = svc->branches();
    if (all.ok())
        for (const auto& b : all.value()) n += b.name.rfind("song-", 0) == 0 ? 1 : 0;
    return n;
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_song_brief_key_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: studio_song_brief_key_check <work dir>\n");
        return 2;
    }
    g_work = mg::pathFromUtf8(argv[1]);
    std::error_code ec;
    fs::remove_all(g_work, ec);
    fs::create_directories(g_work, ec);
    const fs::path plan = g_work / "plan.mgl";

    struct Row { const char* key; const char* tonic; const char* mode; };
    int i = 0;
    for (const Row& row : {Row{"E", "E", "major"}, Row{"F#m", "F#", "minor"}, Row{"D minor", "D", "minor"}, Row{"B-flat", "Bb", "major"}, Row{"Em", "E", "minor"}}) {
        fs::remove(plan, ec);
        const auto r = create("read" + std::to_string(i++), row.key, mg::pathToUtf8(plan));
        EXPECT(r.code == 0, std::string("key ") + row.key + ": " + r.describe());
        std::ifstream f(plan, std::ios::binary);
        std::ostringstream text;
        text << f.rdbuf();
        const auto doc = mg::mgl::loadPlanSource(text.str()).document;
        EXPECT(doc && doc->key && doc->key->tonic == row.tonic && doc->key->mode == row.mode, std::string("the generation plan has the key ") + row.key);
        const auto& parts = r.env["result"]["plan"]["translation"].asArray();
        const auto key = std::find_if(parts.begin(), parts.end(), [](const Json& p) { return p["part"].asString() == "key"; });
        EXPECT(key != parts.end() && (*key)["result"].asString() == "kept" && (*key)["brief"].asString() == row.key,
               std::string("the result says that the key ") + row.key + " was kept: " + (key == parts.end() ? "no row" : key->dump()));
    }
    for (const char* key : {"H sharp-ish", "E and dark"}) {
        const std::string name = "refused" + std::to_string(i++);
        const auto r = create(name, key, mg::pathToUtf8(plan));
        EXPECT(r.code == 5 && r.errCode() == "studio.validation.brief", std::string("key ") + key + " is refused: " + r.describe());
        EXPECT(r.errMessage().find(std::string("key.value: \"") + key + "\" can't be read as a key; write it like F#m, F# minor or E; nothing was saved") !=
                   std::string::npos,
               "the message has the field, the text and examples: " + r.describe());
        EXPECT(songBranches(name) == 0, "nothing was saved");
    }
    // MG-3986 FR-005: an empty or blank key.value is refused in the same way (a brief that leaves the key open leaves
    // the field out); the message names the field and shows the trimmed text.
    for (const char* key : {"", "   "}) {
        const std::string name = "blank" + std::to_string(i++);
        const auto r = create(name, key, mg::pathToUtf8(plan));
        EXPECT(r.code == 5 && r.errCode() == "studio.validation.brief", std::string("blank key '") + key + "' is refused: " + r.describe());
        EXPECT(r.errMessage().find("key.value: \"\" can't be read as a key; write it like F#m, F# minor or E; nothing was saved") != std::string::npos,
               "the message names key.value for a blank key: " + r.describe());
        EXPECT(songBranches(name) == 0, "nothing was saved for a blank key");
    }
    {  // two sections of one name: the plan's own sections stay, and the warning says why
        const auto r = create("same_names", "D minor", mg::pathToUtf8(plan), {"Verse", "Chorus", "Verse"});
        const std::string warnings = r.env["warnings"].dump();
        EXPECT(r.code == 0 && warnings.find("sections 1 and 3 have the same name") != std::string::npos && warnings.find("tracks name") == std::string::npos,
               "the warning gives the true reason: " + r.describe() + " " + warnings);
    }
    if (g_failures == 0) std::printf("studio_song_brief_key_check: OK\n");
    return g_failures == 0 ? 0 : 1;
}
