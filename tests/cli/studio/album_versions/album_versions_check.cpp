// MG-4117: the album stage record (mg.album.stage/3) names each song's measured version and the bible of the album
// revision that stored it, says when the songs are today's, and `studio album stage --check FILE` reads a written record
// (versions 1, 2 and 3) without opening a project. In process on a memory workspace through the studio command line
// (mg_studio_cli, Qt-free, every preset, offline, 0 USD). Songs: MG-3824's synthetic planted cases
// (tests/fixtures/album_stage/planted, read only); versions 1 and 2 come from their unchanged writers.
//   album_versions_check bible FIXTURE SCRATCH     cli.studio.album_versions_bible     (AC-1)
//   album_versions_check versions FIXTURE SCRATCH  cli.studio.album_versions_versions  (AC-2)
//   album_versions_check check FIXTURE SCRATCH     cli.studio.album_versions_check     (AC-3)
//   album_versions_check old FIXTURE SCRATCH       cli.studio.album_versions_old       (AC-4)
// Each check runs on the real output, then on a copy with its planted fault, which must be rejected.
// Each prints "album_versions_check: OK <mode>".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_stage.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/document_bridge.h"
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
    int code = -1, opened = 0;
    std::string out, err;
    Json env;
    const Json& result() const { return env["result"]; }
    std::string error() const { return env["error"]["code"].asString(); }
};

RunOut runStudio(std::vector<std::string> words, ws::MemoryWorkspaceStore* store) {
    RunOut r;
    st::Host h;
    h.program = "album_versions_check";
    h.openProject = [store, &r](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
        ++r.opened;
        if (!store) return mg::Result<st::ProjectAccess>::fail("ws.store.open", "not a project");
        st::ProjectAccess a;
        a.store = std::shared_ptr<ws::WorkspaceStore>(std::shared_ptr<void>(), store);  // non-owning
        return a;
    };
    words.insert(words.begin(), "studio");
    words.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    r.code = st::run(words, h, out, err, in);
    r.out = out.str();
    r.err = err.str();
    if (auto j = Json::parse(r.out); j.ok()) r.env = j.value();
    return r;
}

// `studio album stage --check FILE`: no project.
RunOut check(const fs::path& file, std::vector<std::string> more = {}) {
    std::vector<std::string> w = {"album", "stage", "--check", file.generic_string()};
    w.insert(w.end(), more.begin(), more.end());
    return runStudio(w, nullptr);
}

struct TestProject {
    std::unique_ptr<ws::MemoryWorkspaceStore> store = std::make_unique<ws::MemoryWorkspaceStore>();
    fs::path dir;
    RunOut run(std::vector<std::string> words) {
        words.push_back("--project");
        words.push_back(dir.generic_string());
        return runStudio(words, store.get());
    }
    std::vector<ws::AlbumRevision> history() {
        auto svc = ws::WorkspaceService::open(*store);
        if (!svc.ok()) return {};
        auto h = ws::AlbumService(svc.value()).history();
        return h.ok() ? h.value() : std::vector<ws::AlbumRevision>();
    }
    // A new album revision with another tempo band: another bible.
    bool changeBible() {
        auto svc = ws::WorkspaceService::open(*store);
        if (!svc.ok()) return false;
        ws::AlbumService albums(svc.value());
        auto head = albums.head();
        if (!head.ok() || !head.value()) return false;
        album::Album next = head.value()->album;
        next.bible.tempoBand.maxBpm += 5;
        return albums.commit(next, head.value()->token(), "another tempo band", ws::Actor::user()).ok();
    }
    // A new version of a song's branch (one note one step softer); returns its "rev_..." id.
    std::string editSong(const std::string& id) {
        auto svc = ws::WorkspaceService::open(*store);
        if (!svc.ok()) return {};
        auto snap = svc.value().snapshot("album-" + id);
        if (!snap.ok()) return {};
        mg::Composition score = snap->envelope.score;
        for (auto& t : score.tracks)
            if (!t.notes.empty()) {
                t.notes.front().velocity = t.notes.front().velocity > 1 ? t.notes.front().velocity - 1 : 2;
                break;
            }
        auto env = ws::envelopeWithScore(snap->envelope, score, "one note softer");
        if (!env.ok()) return {};
        ws::ChangeRequest req;
        req.branch = "album-" + id;
        req.baseToken = snap->token.str();
        req.proposed = env.value();
        req.reason = "one note softer";
        auto c = svc.value().commit(req, ws::Actor::user());
        return c.ok() ? c->revision.str() : std::string();
    }
};

std::string readFile(const fs::path& f) {
    std::ifstream in(f, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}
void writeFile(const fs::path& f, const std::string& text) {
    std::ofstream o(f, std::ios::binary);
    o << text;
}

std::string trackIdOf(const std::string& file) {
    const std::string stem = fs::path(file).stem().string();
    return stem.substr(0, stem.find('-'));
}

bool addSongs(TestProject& p, const fs::path& fixture, const std::vector<std::string>& songs, std::map<std::string, std::string>* added) {
    for (const auto& f : songs) {
        const std::string id = trackIdOf(f);
        auto a = p.run({"album", "add-track", "--mgl", (fixture / f).generic_string(), "--id", id});
        EXPECT(a.code == 0, "add-track " + f + ": " + a.err + a.out);
        if (a.code != 0) return false;
        if (added) (*added)[id] = a.result()["song_revision"].asString();
    }
    return true;
}

// The planted album; `songs` added through `studio album add-track` (track id -> its song version in `added`).
bool makeAlbum(TestProject& p, const fs::path& fixture, const std::vector<std::string>& songs, std::map<std::string, std::string>* added = nullptr) {
    fs::create_directories(p.dir);
    if (!ws::WorkspaceService::create(*p.store, "versions").ok()) return false;
    auto c = p.run({"album", "create", "--file", (fixture / "album.json").generic_string()});
    EXPECT(c.code == 0, "album create: " + c.err + c.out);
    return c.code == 0 && addSongs(p, fixture, songs, added);
}
// The record with a new sha256, as a writer that changed it would leave it.
std::string resigned(Json record) {
    record.mutObject().erase("sha256");
    record.mutObject()["sha256"] = mg::sha256Hex(record.dump());
    return record.dump();
}

std::map<std::string, Json> receipts(const Json& record) {
    std::map<std::string, Json> out;
    for (const auto& s : record["songs"].asArray()) out[s["id"].asString()] = s;
    return out;
}

// AC-1: each receipt names the bible it was made under. Empty = no defect.
std::string bibleDefect(const Json& record, const std::map<std::string, std::string>& expected) {
    auto got = receipts(record);
    for (const auto& [id, bible] : expected)
        if (got[id]["bible_sha256"].asString() != bible) return "song " + id + " names bible " + got[id]["bible_sha256"].asString() + ", expected " + bible;
    return {};
}

int modeBible(const fs::path& fixture, const fs::path& scratch) {
    TestProject p;
    p.dir = scratch / "bible";
    if (!makeAlbum(p, fixture, {"one.mgl"})) return 1;
    const std::string b1 = album::bibleSha256(p.history().back().album.bible);
    EXPECT(p.changeBible(), "the bible changes");
    if (!addSongs(p, fixture, {"two.mgl"}, nullptr)) return 1;
    const std::string b2 = album::bibleSha256(p.history().back().album.bible);
    EXPECT(b1 != b2 && b1.size() == 64, "two bibles");
    const fs::path file = scratch / "bible.json";
    auto r = p.run({"album", "stage", "--out", file.generic_string()});
    EXPECT(r.code == 0, "album stage: " + r.err + r.out);
    const Json record = Json::parse(readFile(file)).value();
    EXPECT(record["schema"].asString() == album::kAlbumStageSchema3, "version 3");
    const std::map<std::string, std::string> made{{"one", b1}, {"two", b2}, {"three", b2}, {"four", b2}};
    EXPECT(bibleDefect(record, made).empty(), bibleDefect(record, made));
    EXPECT(album::readStageRecord(readFile(file)).ok(), "a record naming an earlier bible is readable");
    EXPECT(check(file).code == 0, "and --check reads it");
    // Planted: the record re-signed with today's bible in every receipt.
    Json planted = record;
    for (auto& s : planted.mutObject()["songs"].mutArray()) s.mutObject()["bible_sha256"] = b2;
    EXPECT(!bibleDefect(Json::parse(resigned(planted)).value(), made).empty(), "planted: today's bible in every receipt is rejected");
    // The song is edited after it was added: no album revision stored that version, so its bible is unknown.
    const std::string edited = p.editSong("one");
    EXPECT(!edited.empty(), "the song one is edited");
    r = p.run({"album", "stage"});
    EXPECT(r.code == 0, "album stage after the edit: " + r.err + r.out);
    const std::map<std::string, std::string> after{{"one", album::kStageBibleUnknown}, {"two", b2}};
    EXPECT(bibleDefect(r.result()["record"], after).empty(), bibleDefect(r.result()["record"], after));
    EXPECT(receipts(r.result()["record"])["one"]["song_version"].asString() == edited, "the edited version is named");
    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_versions_check: OK bible\n");
    return 0;
}

// AC-2: every realised receipt names the version that was measured. Empty = no defect.
std::string versionsDefect(const Json& record, const std::map<std::string, std::string>& expected) {
    auto got = receipts(record);
    for (const auto& [id, version] : expected) {
        if (!got[id]["song_version"].isString()) return "song " + id + " names no song version";
        if (got[id]["song_version"].asString() != version) return "song " + id + " names " + got[id]["song_version"].asString() + ", expected " + version;
    }
    for (const auto& [id, s] : got)
        if (!expected.count(id) && s.contains("song_version")) return "song " + id + " has no version but names one";
    return {};
}

int modeVersions(const fs::path& fixture, const fs::path& scratch) {
    TestProject p;
    p.dir = scratch / "versions";
    std::map<std::string, std::string> added;
    if (!makeAlbum(p, fixture, {"one.mgl", "two.mgl", "three.mgl"}, &added)) return 1;
    auto r = p.run({"album", "stage"});
    EXPECT(r.code == 0, "album stage: " + r.err + r.out);
    const Json first = r.result()["record"];
    EXPECT(versionsDefect(first, added).empty(), versionsDefect(first, added));
    EXPECT(first["album_head"].asString() == r.result()["album"]["token"].asString() && first["songs_read"].asString() == album::kStageSongsRead,
           "the head revision and which songs were read: " + first.dump().substr(0, 300));
    EXPECT(!r.result().contains("songs_note"), "the head needs no note");
    // Planted: a receipt without its song version, and a record without the head revision.
    Json planted = first;
    planted.mutObject()["songs"].mutArray()[0].mutObject().erase("song_version");
    EXPECT(!versionsDefect(planted, added).empty(), "planted: a receipt without its version is rejected by the test");
    auto refused = album::readStageRecord(resigned(planted));
    EXPECT(!refused.ok() && refused.error().code == "album_stage.truncated", "and by the reader");
    Json headless = first;
    headless.mutObject().erase("album_head");
    refused = album::readStageRecord(resigned(headless));
    EXPECT(!refused.ok() && refused.error().code == "album_stage.truncated", "planted: a record without its head revision is refused");
    // One song edited: exactly one version changes.
    added["one"] = p.editSong("one");
    EXPECT(!added["one"].empty(), "the song one is edited");
    r = p.run({"album", "stage"});
    const Json second = r.result()["record"];
    EXPECT(versionsDefect(second, added).empty(), versionsDefect(second, added));
    int changed = 0;
    auto a = receipts(first), b = receipts(second);
    for (const auto& [id, s] : a) changed += s["song_version"] != b[id]["song_version"] ? 1 : 0;
    EXPECT(changed == 1, "one version changed: " + std::to_string(changed));
    // An older album revision: the songs are today's, and the answer says so.
    const auto history = p.history();
    const std::string older = history.front().token(), head = history.back().token();
    r = p.run({"album", "stage", "--album", older});
    EXPECT(r.code == 0, "album stage --album older: " + r.err + r.out);
    const Json& old = r.result()["record"];
    EXPECT(old["album_revision"].asString() == older && old["album_head"].asString() == head && old["songs_read"].asString() == album::kStageSongsRead,
           "the older revision with the head named: " + old.dump().substr(0, 300));
    EXPECT(r.result()["songs_note"].asString() == "the songs are today's newest versions, not those of album revision " + older,
           "the note: " + r.result()["songs_note"].dump());
    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_versions_check: OK versions\n");
    return 0;
}

// The planted checker: it only parses the JSON.
bool parsesOnly(const std::string& text) { return Json::parse(text).ok(); }

int modeCheck(const fs::path& fixture, const fs::path& scratch) {
    TestProject p;
    p.dir = scratch / "check";
    if (!makeAlbum(p, fixture, {"one.mgl", "two.mgl"})) return 1;
    const fs::path file = scratch / "record.json";
    EXPECT(p.run({"album", "stage", "--out", file.generic_string()}).code == 0, "the record is written");
    const std::string text = readFile(file);
    RunOut r = check(file);
    EXPECT(r.code == 0 && r.opened == 0, "a written record is readable and no project is opened: " + r.err + r.out);
    EXPECT(r.result()["outcome"].asString() == "readable" && r.result()["schema"].asString() == album::kAlbumStageSchema3 && r.result()["songs"].asInt() == 4,
           "the answer: " + r.out);
    // Cut by one character.
    const fs::path cut = scratch / "cut.json";
    writeFile(cut, text.substr(0, text.size() - 1));
    r = check(cut);
    EXPECT(r.code == 5 && r.error() == "album_stage.truncated", "a cut record: " + r.out);
    // One value changed.
    const fs::path changed = scratch / "changed.json";
    std::string other = text;
    const auto at = other.find("\"tempo\":100");
    EXPECT(at != std::string::npos, "the record holds a planned tempo 100");
    if (at != std::string::npos) other.replace(at, 11, "\"tempo\":101");
    writeFile(changed, other);
    r = check(changed);
    EXPECT(r.code == 5 && r.error() == "album_stage.digest_mismatch", "a changed record: " + r.out);
    // Wrong usage and an unreadable file.
    r = runStudio({"album", "stage", "--check", file.generic_string(), "--project", p.dir.generic_string()}, p.store.get());
    EXPECT(r.code == 2 && r.error() == "studio.usage.album_stage_check" && r.opened == 0, "--check with --project: " + r.out);
    r = check(file, {"--album", "a1-0000"});
    EXPECT(r.code == 2 && r.error() == "studio.usage.album_stage_check", "--check with --album: " + r.out);
    r = check(scratch / "no-such-record.json");
    EXPECT(r.code == 3 && r.error() == "studio.io.read" && r.opened == 0, "an unreadable file: " + r.out);
    r = runStudio({"album", "stage"}, nullptr);
    EXPECT(r.code == 7 && r.error() == "studio.host.no_persistent_store", "a record still needs a project: " + r.out);
    // Planted: a checker that only parses JSON accepts the record cut after its songs and closed again.
    Json reclosed = Json::parse(text).value();
    reclosed.mutObject().erase("seams");
    const fs::path closed = scratch / "reclosed.json";
    writeFile(closed, reclosed.dump());
    r = check(closed);
    EXPECT(parsesOnly(reclosed.dump()) && r.code == 5 && r.error() == "album_stage.truncated", "planted: the parse-only check accepts what --check refuses: " + r.out);
    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_versions_check: OK check\n");
    return 0;
}

// A synthetic song: eight notes of a scale in the key's tonic.
mg::Composition songOf(int tonic) {
    mg::Composition c;
    c.title = "Synthetic";
    c.key = {tonic, "major"};
    c.timeMap.setTempo(0, 100);
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    t.program = 73;
    const mg::Tick bar = c.timeMap.ticksPerBar(0);
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * bar / 4;
        n.duration = bar / 4;
        n.pitch = 60 + tonic + (i % 4) * 2;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

int modeOld(const fs::path& scratch) {
    album::Album a;
    a.title = "Old records";
    a.bible.keys = {"C major", "D major"};
    for (const auto& [id, key] : {std::pair<const char*, const char*>{"one", "C major"}, {"two", "D major"}, {"three", "C major"}}) {
        album::Track t;
        t.id = id;
        t.title = id;
        t.key = key;
        a.tracks.push_back(t);
    }
    const mg::Composition one = songOf(0), two = songOf(2);
    const std::vector<const mg::Composition*> scores{&one, &two, nullptr};
    auto v1 = album::buildStageRecord(a, "a1-old", std::string(64, 'b'), scores);
    EXPECT(v1.ok(), "the version 1 writer");
    if (!v1.ok()) return 1;
    auto v2 = v1.value();
    EXPECT(album::addStageFacts(v2, a, scores).ok() && v2.version == 2, "the version 2 writer");
    const std::string t1 = album::stageRecordText(v1.value()), t2 = album::stageRecordText(v2);
    for (const auto& [name, text, schema] : {std::tuple<const char*, std::string, const char*>{"v1.json", t1, album::kAlbumStageSchema},
                                             {"v2.json", t2, album::kAlbumStageSchema2}}) {
        writeFile(scratch / name, text);
        const RunOut r = check(scratch / name);
        EXPECT(r.code == 0 && r.result()["schema"].asString() == schema && r.result()["songs"].asInt() == 3, std::string(name) + " stays readable: " + r.out);
    }
    // Planted: a version 1 record re-labelled as version 2 (re-signed) lacks the titles and is refused.
    Json relabelled = Json::parse(t1).value();
    relabelled.mutObject()["schema"] = album::kAlbumStageSchema2;
    writeFile(scratch / "relabelled.json", resigned(relabelled));
    RunOut r = check(scratch / "relabelled.json");
    EXPECT(r.code == 5 && r.error() == "album_stage.truncated", "planted: version 1 re-labelled as version 2 is refused: " + r.out);
    // And a version 2 record re-labelled as version 3 lacks the song versions.
    relabelled = Json::parse(t2).value();
    relabelled.mutObject()["schema"] = album::kAlbumStageSchema3;
    writeFile(scratch / "relabelled3.json", resigned(relabelled));
    r = check(scratch / "relabelled3.json");
    EXPECT(r.code == 5 && r.error() == "album_stage.truncated", "version 2 re-labelled as version 3 is refused: " + r.out);
    // Version 1 and 2 keep their rule: every receipt names the record's bible.
    Json otherBible = Json::parse(t2).value();
    otherBible.mutObject()["songs"].mutArray()[0].mutObject()["bible_sha256"] = std::string(64, 'c');
    auto refused = album::readStageRecord(resigned(otherBible));
    EXPECT(!refused.ok() && refused.error().code == "album_stage.other_bible", "version 2 with another bible is still refused");
    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_versions_check: OK old\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_versions_check, int argc, char** argv) {
    if (argc != 4) {
        std::fprintf(stderr, "usage: album_versions_check bible|versions|check|old FIXTURE SCRATCH\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path fixture = argv[2];
    try {
        std::error_code ec;
        fs::remove_all(argv[3], ec);
        fs::create_directories(argv[3]);
        if (mode == "bible") return modeBible(fixture, argv[3]);
        if (mode == "versions") return modeVersions(fixture, argv[3]);
        if (mode == "check") return modeCheck(fixture, argv[3]);
        if (mode == "old") return modeOld(argv[3]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "unknown mode\n");
    return 2;
}
