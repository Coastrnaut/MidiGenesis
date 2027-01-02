// MG-4154: adding a song to an album keeps the planned key, tempo and energy, stores the song's own values beside them
// and shows both. In process on a memory workspace through the studio command line (mg_studio_cli, Qt-free, every preset,
// offline, 0 USD). Songs: MG-3824's synthetic planted cases (tests/fixtures/album_stage/planted, read only).
//   album_planned_check cases FIXTURE SCRATCH     cli.studio.album_planned_cases      (AC-1)
//   album_planned_check old FIXTURE SCRATCH       cli.studio.album_planned_old_album  (AC-2)
//   album_planned_check help FIXTURE SCRATCH      cli.studio.album_planned_help       (AC-3)
//   album_planned_check together FIXTURE SCRATCH  cli.studio.album_planned_together   (AC-4)
// Each check runs on the real output, then on a copy with its planted fault, which must be rejected.
// Each prints "album_planned_check: OK <mode>".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;
namespace album = mg::album;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                             \
    do {                                                                                               \
        if (!(cond)) {                                                                                 \
            ++g_failures;                                                                              \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                              \
    } while (0)

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
    const Json& result() const { return env["result"]; }
};

struct TestProject {
    std::unique_ptr<ws::MemoryWorkspaceStore> store = std::make_unique<ws::MemoryWorkspaceStore>();
    fs::path dir;
    st::Host host() {
        st::Host h;
        h.program = "album_planned_check";
        ws::MemoryWorkspaceStore* s = store.get();
        h.openProject = [s](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = std::shared_ptr<ws::WorkspaceStore>(std::shared_ptr<void>(), s);  // non-owning
            return a;
        };
        return h;
    }
    RunOut run(std::initializer_list<std::string> words) {
        std::vector<std::string> v = {"studio"};
        v.insert(v.end(), words);
        v.push_back("--project");
        v.push_back(dir.generic_string());
        v.push_back("--json");
        std::ostringstream out, err;
        std::istringstream in;
        RunOut r;
        r.code = st::run(v, host(), out, err, in);
        r.out = out.str();
        r.err = err.str();
        auto j = Json::parse(r.out);
        if (j.ok()) r.env = j.value();
        return r;
    }
    std::optional<ws::AlbumRevision> head() {
        auto svc = ws::WorkspaceService::open(*store);
        if (!svc.ok()) return std::nullopt;
        auto h = ws::AlbumService(svc.value()).head();
        if (!h.ok() || !h.value()) return std::nullopt;
        return *h.value();
    }
};

std::string readFile(const fs::path& f) {
    std::ifstream in(f, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

// "two-4-bpm-fast.mgl" -> "two": the planted songs land in their planned slots whatever their order (spec Clarifications).
std::string trackIdOf(const std::string& file) {
    const std::string stem = fs::path(file).stem().string();
    return stem.substr(0, stem.find('-'));
}

// A project holding the planted album with the given songs added through `studio album add-track`.
bool makeAlbum(TestProject& p, const fs::path& fixture, const std::vector<std::string>& songs, std::map<std::string, Json>* added = nullptr) {
    fs::create_directories(p.dir);
    if (!ws::WorkspaceService::create(*p.store, "planned").ok()) return false;
    auto c = p.run({"album", "create", "--file", (fixture / "album.json").generic_string()});
    EXPECT(c.code == 0, "album create: " + c.err + c.out);
    for (const auto& f : songs) {
        const std::string id = trackIdOf(f);
        auto a = p.run({"album", "add-track", "--mgl", (fixture / f).generic_string(), "--id", id});
        EXPECT(a.code == 0, "add-track " + f + ": " + a.err + a.out);
        if (added) (*added)[id] = a.result();
    }
    return c.code == 0 && g_failures == 0;
}

std::string differsOf(const Json& entry) {
    std::string s;
    for (const auto& d : entry["differs"].asArray()) s += (s.empty() ? "" : ",") + d.asString();
    return s;
}

// AC-1: the stored album against the planned album file and the expected named differences. Empty = no defect.
// `album` is the stored album JSON, `plan` the planned album file, `named` track id -> differs as add-track named it.
std::string casesDefect(const Json& album, const Json& plan, const std::map<std::string, std::string>& named,
                        const std::map<std::string, std::string>& expected) {
    std::map<std::string, Json> planned;
    for (const auto& t : plan["tracks"].asArray()) planned[t["id"].asString()] = t;
    for (const auto& t : album["tracks"].asArray()) {
        const std::string id = t["id"].asString();
        const Json& p = planned[id];
        if (t["key"].asString() != p["key"].asString() || t["tempo"].asInt() != p["tempo"].asInt())
            return "track " + id + " lost its planned key or tempo: " + t.dump();
        if (t.contains("branch") && !t.contains("song")) return "track " + id + " has a song but no stored song values";
        const auto e = expected.find(id);
        const std::string want = e == expected.end() ? std::string() : e->second;
        const auto n = named.find(id);
        const std::string got = n == named.end() ? std::string() : n->second;
        if (got != want) return "track " + id + " named '" + got + "', expected '" + want + "'";
    }
    return {};
}

int modeCases(const fs::path& fixture, const fs::path& scratch) {
    const Json cases = Json::parse(readFile(fixture / "cases.json")).value();
    const Json plan = Json::parse(readFile(fixture / "album.json")).value();
    int checked = 0;
    for (const auto& c : cases["cases"].asArray()) {
        const std::string name = c["name"].asString();
        std::vector<std::string> songs;
        for (const auto& s : c["songs"].asArray()) songs.push_back(s.asString());
        TestProject p;
        p.dir = scratch / name;
        std::map<std::string, Json> added;
        if (!makeAlbum(p, fixture, songs, &added)) return std::fprintf(stderr, "case %s could not be built\n", name.c_str()), 1;
        std::map<std::string, std::string> named;
        for (const auto& [id, r] : added) {
            EXPECT(r["plan"]["song_version"].asString() == r["song_revision"].asString(), name + " " + id + ": the plan entry names the new song version");
            if (!differsOf(r["plan"]).empty()) named[id] = differsOf(r["plan"]);
        }
        std::map<std::string, std::string> expected;
        if (name == "FX-A2-F") expected["two"] = "tempo";
        if (name == "FX-A3-F") expected["two"] = "key";
        auto head = p.head();
        EXPECT(head.has_value(), name + ": the album is stored");
        if (!head) continue;
        const Json stored = album::albumToJson(head->album);
        const std::string defect = casesDefect(stored, plan, named, expected);
        EXPECT(defect.empty(), name + ": " + defect);
        if (name == "FX-A2-F") {
            const Json& two = added["two"]["plan"];
            EXPECT(two["planned"]["tempo"].asInt() == 110 && two["song"]["tempo"].asInt() == 114, "FX-A2-F: planned 110, song 114: " + two.dump());
            // Planted: today's overwrite (the plan replaced by the song's values, no song values, nothing named).
            Json planted = stored;
            for (auto& t : planted.mutObject()["tracks"].mutArray())
                if (t["id"].asString() == "two") {
                    t.mutObject()["tempo"] = 114;
                    t.mutObject().erase("song");
                }
            EXPECT(!casesDefect(planted, plan, {}, expected).empty(), "planted: the overwritten plan is rejected");
        }
        if (name == "FX-A3-F") {
            const Json& two = added["two"]["plan"];
            EXPECT(two["planned"]["key"].asString() == "G major" && two["song"]["key"].asString() == "A major", "FX-A3-F: planned G major, song A major: " + two.dump());
        }
        ++checked;
    }
    EXPECT(checked == 14, "14 planted cases went through add-track: " + std::to_string(checked));
    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_planned_check: OK cases\n");
    return 0;
}

// AC-2: a plan entry of a track that has a song but no stored song values must call the plan unknown.
std::string oldDefect(const Json& entry) {
    if (!entry["planned"].isString() || entry["planned"].asString() != "unknown") return "the plan of an old filled track is not unknown: " + entry.dump();
    if (entry["song_version"].asString() != "unknown") return "the song version of an old filled track is not unknown";
    if (!entry["differs"].asArray().empty()) return "an unknown plan names a difference";
    return {};
}

int modeOld(const fs::path& fixture, const fs::path& scratch) {
    TestProject p;
    p.dir = scratch / "old";
    if (!makeAlbum(p, fixture, {"one.mgl", "two-4-bpm-fast.mgl"})) return 1;
    auto head = p.head();
    if (!head) return std::fprintf(stderr, "no album\n"), 1;
    // The album as it was stored before MG-4154: the song's values over the plan, no song field.
    album::Album old = head->album;
    for (auto& t : old.tracks)
        if (t.song) {
            t.key = t.song->key;
            t.tempo = t.song->tempo;
            t.energy = t.song->energy;
            t.song.reset();
        }
    const std::string bytes = album::canonicalAlbum(old);
    EXPECT(bytes.find("\"song\"") == std::string::npos, "the old album has no song field");
    auto back = album::albumFromJson(Json::parse(bytes).value());
    EXPECT(back.ok() && album::canonicalAlbum(back.value()) == bytes && album::albumHash(back.value()) == album::albumHash(old),
           "an album stored before opens with the same bytes and hash");
    {
        auto svc = ws::WorkspaceService::open(*p.store);
        auto c = ws::AlbumService(svc.value()).commit(old, head->token(), "an album in its old form", ws::Actor::user());
        EXPECT(c.ok(), "the old album is stored" + (c.ok() ? std::string() : ": " + c.error().message));
    }
    auto r = p.run({"album", "stage"});
    EXPECT(r.code == 0, "album stage: " + r.err + r.out);
    std::map<std::string, Json> entries;
    for (const auto& e : r.result()["plan"].asArray()) entries[e["track"].asString()] = e;
    for (const char* id : {"one", "two"}) {
        EXPECT(oldDefect(entries[id]).empty(), std::string(id) + ": " + oldDefect(entries[id]));
        EXPECT(entries[id].contains("song"), std::string(id) + ": the stored values are shown as the song's");
    }
    EXPECT(entries["two"]["song"]["tempo"].asInt() == 114, "two: the stored 114 is the song's tempo");
    for (const char* id : {"three", "four"}) {
        EXPECT(entries[id]["planned"].isObject() && !entries[id].contains("song"), std::string(id) + ": a planned slot shows its plan");
    }
    EXPECT(entries["three"]["planned"]["tempo"].asInt() == 92, "three: planned 92");
    // Planted: the old filled track shown with a planned value (the song's values taken for the plan).
    Json planted = entries["two"];
    planted.mutObject()["planned"] = entries["two"]["song"];
    EXPECT(!oldDefect(planted).empty(), "planted: a planned value claimed for an old filled track is rejected");
    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_planned_check: OK old\n");
    return 0;
}

const char* kKeySentence = "A song's real key is the KEY line of the song (its declared key), not a key read from its notes.";

std::string helpDefect(const std::string& help) {
    return help.find(kKeySentence) == std::string::npos ? "the help does not say where the real key comes from" : std::string();
}

int modeHelp() {
    st::Host host;
    host.program = "album_planned_check";
    int opened = 0;
    host.openProject = [&opened](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
        ++opened;
        return mg::Result<st::ProjectAccess>::fail("ws.store.open", "not a project");
    };
    std::ostringstream out, err;
    std::istringstream in;
    const int code = st::run({"studio", "album", "stage", "--help"}, host, out, err, in);
    const std::string help = out.str();
    EXPECT(code == 0 && opened == 0, "the help opens nothing: " + err.str());
    EXPECT(helpDefect(help).empty(), helpDefect(help) + ":\n" + help);
    // Planted: the same help without the sentence.
    std::string planted = help;
    if (const auto at = planted.find(kKeySentence); at != std::string::npos) planted.erase(at, std::string(kKeySentence).size());
    EXPECT(!helpDefect(planted).empty(), "planted: a help without the sentence is rejected");
    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_planned_check: OK help\n");
    return 0;
}

// AC-4: one entry shows planned values, the song version and the song's values together.
std::string togetherDefect(const Json& entry, const std::string& songVersion) {
    if (!entry["planned"].isObject()) return "no planned values";
    if (!entry["song"].isObject()) return "no song values";
    if (!entry.contains("song_version") || entry["song_version"].asString() != songVersion) return "no song version " + songVersion;
    return {};
}

int modeTogether(const fs::path& fixture, const fs::path& scratch) {
    TestProject p;
    p.dir = scratch / "together";
    std::map<std::string, Json> added;
    if (!makeAlbum(p, fixture, {"one.mgl", "two-4-bpm-fast.mgl", "three.mgl"}, &added)) return 1;
    // A new slot (not planned before): its values are its plan, nothing differs.
    auto five = p.run({"album", "add-track", "--mgl", (fixture / "four.mgl").generic_string(), "--id", "five"});
    EXPECT(five.code == 0, "add-track five: " + five.err + five.out);
    added["five"] = five.result();
    // MG-5023: a plan file with an access key makes no song version and no track.
    const fs::path keyed = scratch / "keyed.mgl";
    std::ofstream(keyed, std::ios::binary) << readFile(fixture / "four.mgl") << "\n// sk-ant-fake0123456789\n";  // an MGL comment line
    const auto before = p.head();
    auto six = p.run({"album", "add-track", "--mgl", keyed.generic_string(), "--id", "six"});
    const auto after = p.head();
    EXPECT(six.code != 0 && (six.out + six.err).find("ws.plan.key_text") != std::string::npos && (six.out + six.err).find("fake0123456789") == std::string::npos,
           "add-track with a key: " + six.err + six.out);
    EXPECT(before && after && before->album.tracks.size() == after->album.tracks.size(), "add-track with a key: the album stays");
    for (const auto& [id, r] : added)
        EXPECT(togetherDefect(r["plan"], r["song_revision"].asString()).empty(), "add-track " + id + ": " + togetherDefect(r["plan"], r["song_revision"].asString()));
    EXPECT(added["five"]["plan"]["planned"] == added["five"]["plan"]["song"] && differsOf(added["five"]["plan"]).empty(), "five: a new slot's plan is its song");

    auto r = p.run({"album", "stage"});
    EXPECT(r.code == 0, "album stage: " + r.err + r.out);
    std::map<std::string, Json> entries;
    for (const auto& e : r.result()["plan"].asArray()) entries[e["track"].asString()] = e;
    EXPECT(entries.size() == 5, "one plan entry per track");
    for (const char* id : {"one", "two", "three", "five"}) {
        const std::string version = added[id]["song_revision"].asString();
        EXPECT(togetherDefect(entries[id], version).empty(), std::string(id) + ": " + togetherDefect(entries[id], version));
        EXPECT(entries[id]["current_version"].asString() == version, std::string(id) + ": the current version is the one read");
    }
    const Json& two = entries["two"];
    EXPECT(two["planned"]["tempo"].asInt() == 110 && two["song"]["tempo"].asInt() == 114 && differsOf(two) == "tempo", "two: " + two.dump());
    EXPECT(two["line"].asString().find("planned G major 110") != std::string::npos && two["line"].asString().find("song G major 114") != std::string::npos &&
               two["line"].asString().find("differs: tempo") != std::string::npos,
           "two: the text line: " + two["line"].asString());
    EXPECT(!entries["four"].contains("song") && entries["four"]["planned"]["tempo"].asInt() == 104, "four: planned, no song yet");
    // The record declares the plan; what the song holds stays in its realised part.
    for (const auto& s : r.result()["record"]["songs"].asArray())
        if (s["id"].asString() == "two")
            EXPECT(s["declared"]["tempo"].asInt() == 110 && s["realised"]["tempo_start"].asDouble() > 113.5, "the record: declared 110, realised 114: " + s.dump());
    // Planted: the entry without its song version.
    Json planted = two;
    planted.mutObject().erase("song_version");
    EXPECT(!togetherDefect(planted, added["two"]["song_revision"].asString()).empty(), "planted: an entry without the song version is rejected");
    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_planned_check: OK together\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_planned_check, int argc, char** argv) {
    if (argc != 4) {
        std::fprintf(stderr, "usage: album_planned_check cases|old|help|together FIXTURE SCRATCH\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path fixture = argv[2];
    try {
        std::error_code ec;
        fs::remove_all(argv[3], ec);
        fs::create_directories(argv[3]);
        if (mode == "cases") return modeCases(fixture, argv[3]);
        if (mode == "old") return modeOld(fixture, argv[3]);
        if (mode == "help") return modeHelp();
        if (mode == "together") return modeTogether(fixture, argv[3]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "unknown mode\n");
    return 2;
}
