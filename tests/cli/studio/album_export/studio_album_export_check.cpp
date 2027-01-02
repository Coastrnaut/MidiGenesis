// MG-691 Qt-free checks of `studio export` and `studio album ...` (mg_studio_cli, in process), every preset:
//   r6_studio_album_export_check export <song.mgl> <scratch dir>          core.r6_studio_export_manifest
//   r6_studio_album_export_check album  <songs dir (main-01..03.mgl)> <scratch dir>   core.r6_studio_album
// A test host keeps one MemoryWorkspaceStore across calls, so the commands run as on a persistent project. Byte identity
// is checked against direct calls of the mg_core functions the studio calls for the same revision. Prints
// "r6_studio_album_export_check: OK <mode>". Offline, 0 USD.
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/core/daw_layout.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/lineage_check.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                         \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            ++g_failures;                                                                          \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                          \
    } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
};

RunOut runStudio(const std::vector<std::string>& args, const st::Host& host) {
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, host, out, err, in);
    r.out = out.str();
    r.err = err.str();
    auto j = Json::parse(r.out);
    if (j.ok()) r.env = j.value();
    return r;
}

std::string errCode(const RunOut& r) { return r.env["error"]["code"].asString(); }

// A persistent-looking host over one in-memory store.
struct TestProject {
    std::unique_ptr<ws::MemoryWorkspaceStore> store = std::make_unique<ws::MemoryWorkspaceStore>();
    fs::path dir;
    st::Host host() {
        st::Host h;
        h.program = "r6_studio_album_export_check";
        ws::MemoryWorkspaceStore* s = store.get();
        h.openProject = [s](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = std::shared_ptr<ws::WorkspaceStore>(std::shared_ptr<void>(), s);  // non-owning
            return a;
        };
        return h;
    }
};

std::vector<std::string> cmd(std::initializer_list<std::string> words, const fs::path& project) {
    std::vector<std::string> v = {"studio"};
    v.insert(v.end(), words);
    v.push_back("--project");
    v.push_back(project.generic_string());
    v.push_back("--json");
    return v;
}

// ---------------- export ----------------
int modeExport(const std::string& song, const fs::path& work) {
    TestProject proj;
    proj.dir = work / "project";
    fs::create_directories(proj.dir);
    auto created = ws::WorkspaceService::create(*proj.store, "export check");
    if (!created.ok()) return std::fprintf(stderr, "create: %s\n", created.error().message.c_str()), 1;
    ws::WorkspaceService svc = std::move(created).take();
    auto read = ws::readLegacy(song, ws::LegacyFormat::Mgl, 1);
    if (!read.ok()) return std::fprintf(stderr, "read: %s\n", read.error().message.c_str()), 1;
    auto imported = ws::importLegacy(svc, read.value(), std::nullopt, ws::hostActor(ws::Host::Cli));
    if (!imported.ok()) return std::fprintf(stderr, "import: %s\n", imported.error().message.c_str()), 1;
    const ws::Snapshot first = svc.snapshot("main").value();
    // A second version: one note fewer (a manual edit), so the head differs from the first revision.
    mg::Composition edited = first.envelope.score;
    for (auto& t : edited.tracks)
        if (!t.notes.empty() && !t.locked) {
            t.notes.pop_back();
            break;
        }
    auto env2 = ws::applyManualEdit(first.envelope, edited, "drop one note");
    if (!env2.ok()) return std::fprintf(stderr, "edit: %s\n", env2.error().message.c_str()), 1;
    ws::ChangeRequest change;
    change.branch = "main";
    change.baseToken = first.token.str();
    change.proposed = env2.value();
    change.reason = "drop one note";
    auto committed = svc.commit(change, ws::hostActor(ws::Host::Cli));
    if (!committed.ok()) return std::fprintf(stderr, "commit: %s\n", committed.error().message.c_str()), 1;
    const ws::Snapshot head = svc.snapshot("main").value();
    EXPECT(head.revision.id.str() != first.revision.id.str(), "two revisions");

    const mg::Composition& c = first.envelope.score;
    const std::string firstId = first.revision.id.str();
    st::Host host = proj.host();
    const fs::path out = work / "out1";
    fs::create_directories(out);

    // Expected studio bytes of the FIRST revision.
    const auto smf = mg::midi::writeSmf(mg::midi::compositionToSmf(c));
    const std::string wantMid(smf.begin(), smf.end());
    const std::string wantXml = mg::exporter::toMusicXml(c).value().xml;
    const std::string wantProj = mg::projectText(c);
    const auto headSmf = mg::midi::writeSmf(mg::midi::compositionToSmf(head.envelope.score));
    EXPECT(std::string(headSmf.begin(), headSmf.end()) != wantMid, "the head's MIDI differs from the first revision's");

    struct Case {
        std::string format, file, want;
    };
    for (const Case& k : {Case{"mid", "song.mid", wantMid}, Case{"musicxml", "song.musicxml", wantXml}, Case{"mgproj", "song.mgproj", wantProj}}) {
        auto r = runStudio(cmd({"export", "--format", k.format, "--revision", firstId, "--out", out.generic_string()}, proj.dir), host);
        EXPECT(r.code == 0 && r.env["ok"].asBool(), "export " + k.format + " ok: " + r.err);
        EXPECT(readFile(out / k.file) == k.want, k.format + " byte-identical to the studio export of the revision");
        const auto manifestText = readFile(out / ("song." + k.format + ".manifest.json"));
        auto m = Json::parse(manifestText);
        EXPECT(m.ok(), k.format + " manifest parses");
        if (!m.ok()) continue;
        const Json& mj = m.value();
        EXPECT(mj["schema"].asString() == "mg.studio.export_manifest/1", "manifest schema");
        EXPECT(mj["revision"]["id"].asString() == firstId, "manifest names the addressed revision");
        EXPECT(mj["revision"]["content_hash"].asString() == first.revision.envelopeHash, "manifest content hash");
        EXPECT(mj["revision"]["token"].asString() == first.token.str(), "manifest token");
        EXPECT(mj["engine_version"].asString() == std::string(ws::kEngineVersion), "manifest engine version");
        EXPECT(mj["files"].size() == 1 && mj["files"].asArray()[0]["sha256"].asString() == mg::sha256Hex(k.want), "manifest file hash");
        EXPECT(manifestText.find(work.generic_string()) == std::string::npos && manifestText.find(":\\") == std::string::npos,
               "manifest has no path");
        EXPECT(r.env["revision"].asString() == head.revision.id.str(), "envelope still reports the branch head");
        // Same revision again: byte-identical files and manifest.
        const fs::path out2 = work / ("again-" + k.format);
        fs::create_directories(out2);
        auto r2 = runStudio(cmd({"export", "--format", k.format, "--revision", firstId, "--out", out2.generic_string()}, proj.dir), host);
        EXPECT(r2.code == 0, "second export ok");
        EXPECT(readFile(out2 / k.file) == k.want && readFile(out2 / ("song." + k.format + ".manifest.json")) == manifestText,
               k.format + " rerun byte-identical");
    }

    // Package: every file equal to the studio bundle of the same revision.
    {
        const fs::path want = work / "want-package";
        fs::create_directories(want);
        mg::exporter::BundleOptions options;
        options.recordedPlan = ws::recordedPlanOf(svc, first);  // MG-3832: the window and the command both record the plan of the version
        auto b = mg::exporter::exportBundle(c, nullptr, want.string(), "song", options);
        EXPECT(b.ok(), "reference bundle");
        auto r = runStudio(cmd({"export", "--format", "package", "--revision", firstId, "--out", out.generic_string()}, proj.dir), host);
        EXPECT(r.code == 0, "export package ok: " + r.err);
        std::size_t compared = 0;
        if (b.ok())
            for (const auto& rel : b->files) {
                EXPECT(readFile(out / "song" / rel) == readFile(want / "song" / rel), "package file " + rel + " byte-identical");
                ++compared;
            }
        EXPECT(compared >= 5, "package compared");
        auto m = Json::parse(readFile(out / "song.package.manifest.json"));
        EXPECT(m.ok() && m.value()["files"].size() == compared, "package manifest lists every bundle file");
        EXPECT(m.ok() && m.value()["reproducible"].asBool(), "package reproducible");
    }

    // Head by default; refusals.
    {
        const fs::path out3 = work / "head";
        fs::create_directories(out3);
        auto r = runStudio(cmd({"export", "--format", "mid", "--out", out3.generic_string()}, proj.dir), host);
        EXPECT(r.code == 0 && readFile(out3 / "song.mid") == std::string(headSmf.begin(), headSmf.end()), "default is the branch head");
        auto again = runStudio(cmd({"export", "--format", "mid", "--out", out3.generic_string()}, proj.dir), host);
        EXPECT(again.code == 7 && errCode(again) == "studio.output.exists", "existing output refused (7)");
        auto ow = runStudio(cmd({"export", "--format", "mid", "--out", out3.generic_string(), "--overwrite"}, proj.dir), host);
        EXPECT(ow.code == 0, "--overwrite replaces");
        auto inside = runStudio(cmd({"export", "--format", "mid", "--out", proj.dir.generic_string()}, proj.dir), host);
        EXPECT(inside.code == 7 && errCode(inside) == "studio.output.inside_project", "output inside the project refused (7)");
        auto badFormat = runStudio(cmd({"export", "--format", "ogg", "--out", out3.generic_string()}, proj.dir), host);
        EXPECT(badFormat.code == 2, "unknown format is a usage error");
        std::string missing = firstId;
        missing[4] = missing[4] == '7' ? '6' : '7';  // well-formed id of no revision: another time stamp, ids of one millisecond can be consecutive
        auto malformed = runStudio(cmd({"export", "--format", "mid", "--revision", "rev_bad", "--out", out3.generic_string(), "--overwrite"}, proj.dir), host);
        EXPECT(malformed.code == 2, "a malformed revision id is a usage error (2), got " + std::to_string(malformed.code) + " " + errCode(malformed));
        auto badRev = runStudio(cmd({"export", "--format", "mid", "--revision", missing, "--out", out3.generic_string(), "--overwrite"}, proj.dir), host);
        EXPECT(badRev.code == 2 && !badRev.env["ok"].asBool(), "unknown revision is a usage error (2), got " + std::to_string(badRev.code) + " " + errCode(badRev) + "; asked for " + missing + ", the first version is " + firstId);
        auto both = runStudio(cmd({"export", "--format", "mid", "--revision", firstId, "--branch", "main", "--out", out3.generic_string(), "--overwrite"}, proj.dir), host);
        EXPECT(both.code == 2, "--revision with --branch is a usage error");
        auto noOut = runStudio(cmd({"export", "--format", "mid", "--out", (work / "missing").generic_string()}, proj.dir), host);
        EXPECT(noOut.code == 3, "missing output folder is an I/O error (3)");
        auto archive = runStudio(cmd({"export", "--format", "archive", "--out", out3.generic_string()}, proj.dir), host);
        EXPECT(archive.code == 7 && errCode(archive) == "studio.host.no_persistent_store", "archive without a store opener refused (7)");
        auto archiveInput = runStudio({"studio", "export", "--input", song, "--format", "archive", "--out", out3.generic_string(), "--json"}, host);
        EXPECT(archiveInput.code == 7, "archive from --input refused (7)");
        const fs::path dry = work / "dry";
        fs::create_directories(dry);
        for (const char* f : {"mid", "package"}) {
            auto d = runStudio(cmd({"export", "--format", f, "--out", dry.generic_string(), "--dry-run"}, proj.dir), host);
            EXPECT(d.code == 0 && !d.env["result"]["written"].asBool(), std::string("dry run ") + f);
        }
        EXPECT(fs::is_empty(dry), "a dry run writes nothing");
        // MG-1041 amendment 002: a person's own folder is refused in the dry run too, and --overwrite is not advised.
        const fs::path own = work / "own";
        fs::create_directories(own / "song");
        std::ofstream(own / "song" / "mine.txt") << "my recordings";
        for (const bool overwrite : {true, false}) {
            auto args = cmd({"export", "--format", "package", "--out", own.generic_string(), "--dry-run"}, proj.dir);
            if (overwrite) args.push_back("--overwrite");
            auto d = runStudio(args, host);
            EXPECT(errCode(d) == "studio.output.exists" && d.env["error"]["message"].asString().find("--overwrite") == std::string::npos,
                   "dry run refuses a folder that is not a bundle" + std::string(overwrite ? " with --overwrite" : ""));
        }
        EXPECT(readFile(own / "song" / "mine.txt") == "my recordings", "the person's file is unchanged");
        // MG-4876: a bundle that also holds a file of the person; without that file it is replaced.
        const fs::path mixed = work / "mixed";
        fs::create_directories(mixed);
        fs::copy(out / "song", mixed / "song", fs::copy_options::recursive);
        std::ofstream(mixed / "song" / "vocal.wav") << "my recordings";
        const std::string oldManifest = readFile(mixed / "song" / "manifest.json");
        for (const bool dryRun : {true, false}) {
            auto args = cmd({"export", "--format", "package", "--out", mixed.generic_string(), "--overwrite"}, proj.dir);
            if (dryRun) args.push_back("--dry-run");
            auto d = runStudio(args, host);
            const std::string says = d.env["error"]["message"].asString();
            EXPECT(errCode(d) == "studio.output.exists" && says.find("'vocal.wav'") != std::string::npos, "a bundle with the person's file is refused and the file named: " + says);
            EXPECT(readFile(mixed / "song" / "vocal.wav") == "my recordings" && readFile(mixed / "song" / "manifest.json") == oldManifest &&
                       std::distance(fs::directory_iterator(mixed), fs::directory_iterator()) == 1, "nothing in the folder changed");
        }
        fs::remove(mixed / "song" / "vocal.wav");
        auto replaced = runStudio(cmd({"export", "--format", "package", "--out", mixed.generic_string(), "--overwrite"}, proj.dir), host);
        EXPECT(replaced.code == 0, "without the file the bundle is replaced: " + replaced.err);
    }
    // The Qt-free host (no persistent store) exports an --input file the same way.
    {
        st::Host core;
        core.program = "core";
        const fs::path out4 = work / "core";
        fs::create_directories(out4);
        auto r = runStudio({"studio", "export", "--input", song, "--format", "mid", "--out", out4.generic_string(), "--json"}, core);
        EXPECT(r.code == 0 && readFile(out4 / "song.mid") == wantMid, "Qt-free host: --input export equals the imported revision's bytes");
    }
    // MG-1529 FR-004: a score that cannot be read back (more than 100000 quarter notes; a bar of 64/1 is 256) is named in the notes.
    {
        fs::create_directories(work / "usual");
        fs::create_directories(work / "long");
        auto usual = runStudio(cmd({"export", "--format", "musicxml", "--revision", firstId, "--out", (work / "usual").generic_string()}, proj.dir), host);
        EXPECT(usual.code == 0 && usual.out.find("score notation") == std::string::npos, "nothing about the notation of the usual song: " + usual.out);
        TestProject far;
        far.dir = work / "far";
        fs::create_directories(far.dir);
        auto made = ws::WorkspaceService::create(*far.store, "long");
        EXPECT(made.ok(), "second project");
        if (made.ok()) {
            const ws::Snapshot empty = made.value().snapshot("main").value();
            mg::Composition longSong = empty.envelope.score;
            longSong.timeMap.setMeter(0, 64, 1);
            mg::Track t;
            t.id = longSong.allocateId();
            t.name = "Lead";
            t.role = mg::TrackRole::Lead;
            t.notes = {{longSong.allocateId(), longSong.timeMap.barToTick(390), 480, 60, 90}};
            longSong.tracks.push_back(t);
            auto edit = ws::applyManualEdit(empty.envelope, longSong, "a very long song");
            EXPECT(edit.ok(), "the long song is made" + (edit.ok() ? std::string() : ": " + edit.error().message));
            if (edit.ok()) {
                ws::ChangeRequest longer;
                longer.branch = "main";
                longer.baseToken = empty.token.str();
                longer.proposed = edit.value();
                longer.reason = "a very long song";
                auto stored = made.value().commit(longer, ws::hostActor(ws::Host::Cli));
                EXPECT(stored.ok(), "the long song is stored" + (stored.ok() ? std::string() : ": " + stored.error().message));
            }
            auto r = runStudio(cmd({"export", "--format", "musicxml", "--out", (work / "long").generic_string()}, far.dir), far.host());
            EXPECT(r.code == 0 && r.out.find("could not be read back") != std::string::npos, "the export says that the notation was not checked: " + r.out);
        }
    }
    // MG-1529: a mistake in the notation is named. An E flat held from E flat major into E major keeps its name, where E major has a D#
    // (MG-5349); without the key change there is no mistake.
    for (const bool changes : {true, false}) {
        const std::string name = changes ? "key_changes" : "key_stays";
        TestProject keyed;
        keyed.dir = work / name;
        fs::create_directories(keyed.dir);
        fs::create_directories(work / (name + "_out"));
        auto made = ws::WorkspaceService::create(*keyed.store, name);
        EXPECT(made.ok(), "the project " + name);
        if (!made.ok()) continue;
        const ws::Snapshot empty = made.value().snapshot("main").value();
        mg::Composition horn = empty.envelope.score;
        horn.key = {3, "major"};
        if (changes) horn.keyChanges = {{1, {4, "major"}}};
        mg::Track t;
        t.id = horn.allocateId();
        t.name = "Horn";
        t.role = mg::TrackRole::Lead;
        t.notes = {{horn.allocateId(), 0, 3840, 63, 90}};
        horn.tracks.push_back(t);
        auto edit = ws::applyManualEdit(empty.envelope, horn, "a held note");
        EXPECT(edit.ok(), "the song is made" + (edit.ok() ? std::string() : ": " + edit.error().message));
        if (!edit.ok()) continue;
        ws::ChangeRequest heldNote;
        heldNote.branch = "main";
        heldNote.baseToken = empty.token.str();
        heldNote.proposed = edit.value();
        heldNote.reason = "a held note";
        auto stored = made.value().commit(heldNote, ws::hostActor(ws::Host::Cli));
        EXPECT(stored.ok(), "the song is stored" + (stored.ok() ? std::string() : ": " + stored.error().message));
        for (const char* format : {"musicxml", "package"}) {
            auto r = runStudio(cmd({"export", "--format", format, "--out", (work / (name + "_out")).generic_string()}, keyed.dir), keyed.host());
            const bool said = r.out.find("score notation: bar 2, part 1") != std::string::npos && r.out.find("1 note written as Eb instead of D#") != std::string::npos;
            EXPECT(r.code == 0 && (changes ? said : r.out.find("score notation") == std::string::npos), name + " as " + format + ": " + r.out + r.err);
        }
    }
    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("r6_studio_album_export_check: OK export\n");
    return 0;
}

// ---------------- album ----------------
struct SongInfo {
    std::string path, key;
    std::set<int> programs;
};

SongInfo songInfo(const fs::path& p) {
    SongInfo s;
    s.path = p.generic_string();
    auto r = ws::readLegacy(s.path, ws::LegacyFormat::Mgl, 1);
    if (!r.ok()) return s;
    if (r->envelope.plan && r->envelope.plan->key) s.key = mg::album::albumKeyName(*r->envelope.plan->key);
    for (const auto& t : r->envelope.score.tracks)
        if (t.role != mg::TrackRole::Drums && t.channel != mg::kPercussionChannel && !t.notes.empty()) s.programs.insert(t.program);
    return s;
}

void writeAlbumFile(const fs::path& file, const std::vector<SongInfo>& songs, std::optional<int> dropProgram) {
    mg::album::Album a;
    a.title = "Check album";
    std::set<std::string> keys;
    std::set<int> programs;
    for (const auto& s : songs) {
        keys.insert(s.key);
        programs.insert(s.programs.begin(), s.programs.end());
    }
    a.bible.keys.assign(keys.begin(), keys.end());
    int n = 0;
    for (int p : programs)
        if (!dropProgram || p != *dropProgram) a.bible.palette.push_back({"part-" + std::to_string(n++), p});
    a.bible.palette.push_back({"unused-part", 127});  // no fixture song uses program 127 (checked below)
    std::ofstream(file, std::ios::binary) << mg::album::albumToJson(a).dump(1);
}

int modeAlbum(const fs::path& songsDir, const fs::path& work) {
    std::vector<SongInfo> songs;
    for (const char* n : {"main-01.mgl", "main-02.mgl", "main-03.mgl"}) songs.push_back(songInfo(songsDir / n));
    for (const auto& s : songs) EXPECT(!s.key.empty() && !s.programs.empty() && !s.programs.count(127), "fixture song " + s.path);
    if (g_failures) return 1;

    TestProject proj;
    proj.dir = work / "project";
    fs::create_directories(proj.dir);
    {
        auto created = ws::WorkspaceService::create(*proj.store, "album check");
        if (!created.ok()) return 1;
    }
    st::Host host = proj.host();
    const fs::path albumFile = work / "album.json";
    writeAlbumFile(albumFile, songs, std::nullopt);

    auto none = runStudio(cmd({"album", "check"}, proj.dir), host);
    EXPECT(none.code == 7 && errCode(none) == "ws.album.none", "check without an album refused (7)");
    auto c1 = runStudio(cmd({"album", "create", "--file", albumFile.generic_string()}, proj.dir), host);
    EXPECT(c1.code == 0 && c1.env["result"]["album"]["number"].asInt() == 1, "album create from a file: " + c1.err);
    const std::string token1 = c1.env["result"]["album"]["token"].asString();
    auto c2 = runStudio(cmd({"album", "create", "--title", "Again", "--keys", "C_major"}, proj.dir), host);
    EXPECT(c2.code == 7, "a second create is refused (7)");

    const char* ids[] = {"one", "two", "three"};
    for (std::size_t i = 0; i < songs.size(); ++i) {
        auto a = runStudio(cmd({"album", "add-track", "--mgl", songs[i].path, "--id", ids[i]}, proj.dir), host);
        EXPECT(a.code == 0 && a.env["result"]["album"]["number"].asInt() == static_cast<std::int64_t>(i + 2), std::string("add-track ") + ids[i] + ": " + a.err);
        EXPECT(a.env["result"]["branch"].asString().rfind("album-", 0) == 0, "track branch");
    }
    auto stale = runStudio(cmd({"album", "add-track", "--mgl", songs[0].path, "--id", "four", "--album-base", token1}, proj.dir), host);
    EXPECT(stale.code == 7 && errCode(stale) == "ws.album.stale", "stale --album-base refused (7), got " + errCode(stale));

    auto preview = runStudio(cmd({"album", "order"}, proj.dir), host);
    EXPECT(preview.code == 0 && !preview.env["result"]["applied"].asBool() && preview.env["result"]["album"]["number"].asInt() == 4,
           "order preview changes nothing");
    auto applied = runStudio(cmd({"album", "order", "--apply"}, proj.dir), host);
    const bool changed = applied.code == 0 && applied.env["result"]["applied"].asBool();
    const bool noop = applied.code == 7 && errCode(applied) == "ws.album.noop";  // already in the proposed order
    EXPECT(changed || noop, "order --apply stores the order (or reports it unchanged): " + applied.err);

    auto check = runStudio(cmd({"album", "check"}, proj.dir), host);
    const Json& cr = check.env["result"];
    EXPECT(check.code == 0, "album check ok: " + check.err);
    EXPECT(cr["outcome"].asString() == "pass" || cr["outcome"].asString() == "fail", "check outcome");
    EXPECT(cr["order"]["rules"].isArray() && cr["order"]["rules"].size() > 0, "order results reported");
    EXPECT(cr["palette"]["status"].asString() == "checked" && cr["palette"]["tracks"].size() == 3, "palette results reported");
    for (const auto& t : cr["palette"]["tracks"].asArray()) EXPECT(t["outcome"].asString() == "pass", "palette pass for " + t["id"].asString());
    EXPECT(cr["palette"]["unused_parts"].size() == 1 && cr["palette"]["unused_parts"].asArray()[0].asString() == "unused-part", "unused palette part");
    const bool orderPass = cr["order"]["pass"].asBool();
    EXPECT((cr["outcome"].asString() == "pass") == orderPass, "outcome follows the order result when the palette passes");

    auto early = runStudio(cmd({"album", "check", "--album-revision", token1}, proj.dir), host);
    EXPECT(early.code == 0 && early.env["result"]["album"]["number"].asInt() == 1 && early.env["result"]["palette"]["tracks"].size() == 0,
           "--album-revision checks revision 1");

    // Export: byte-identical to the album store export of the same album revision.
    const fs::path out = work / "album-out";
    fs::create_directories(out);
    auto ex = runStudio(cmd({"album", "export", "--out", out.generic_string()}, proj.dir), host);
    EXPECT(ex.code == 0, "album export ok: " + ex.err);
    {
        auto svc = ws::WorkspaceService::open(*proj.store);
        ws::AlbumService albums(svc.value());
        const auto head = albums.head().value().value();
        auto readings = albums.readings(head.album).value();
        auto inputs = albums.exportInputs(head.album).value();
        auto bundle = mg::album::exportBundle(head.album, head.token(), inputs, mg::album::checkArc(head.album, readings));
        EXPECT(bundle.ok() && bundle->size() == 7, "reference album bundle (3 x .mid, 3 x .mgl, manifest.json)");
        if (bundle.ok())
            for (const auto& f : bundle.value()) EXPECT(readFile(out / f.name) == f.bytes, "album file " + f.name + " byte-identical");
        auto m = Json::parse(readFile(out / "album.export.manifest.json"));
        EXPECT(m.ok() && m.value()["album"]["token"].asString() == head.token(), "album manifest token");
        EXPECT(m.ok() && m.value()["engine_version"].asString() == std::string(ws::kEngineVersion), "album manifest engine version");
        EXPECT(m.ok() && m.value()["album"]["track_sources"].size() == 3, "album manifest track sources");
        for (const auto& t : m.value()["album"]["track_sources"].asArray())
            EXPECT(t["song_revision"].isString() && !t["song_revision"].asString().empty(), "track song revision named");
    }
    auto exAgain = runStudio(cmd({"album", "export", "--out", out.generic_string()}, proj.dir), host);
    EXPECT(exAgain.code == 7, "album export onto existing files refused (7)");

    // MG-1282 (FR-014): the album export follows the manifest rule of `studio export`.
    {
        using mg::platform::SaveStep;
        const fs::path albumManifest = out / "album.export.manifest.json";
        const std::string before = readFile(albumManifest);
        const auto again = [&] { return runStudio(cmd({"album", "export", "--out", out.generic_string(), "--overwrite"}, proj.dir), host); };
        const auto message = [](const RunOut& r) { return r.env["error"]["message"].asString(); };
        host.exportFaults.outputSave = SaveStep::Write;
        auto r = again();
        EXPECT(r.code == 3 && errCode(r) == "studio.io.output" && readFile(albumManifest) == before, "no album file replaced: the manifest stays");
        host.exportFaults.outputSave = SaveStep::FolderFlush;
        host.exportFaults.manifestSave = SaveStep::FolderFlush;
        r = again();
        EXPECT(r.code == 0 && readFile(albumManifest) == before, "folder not flushed: every album file and the manifest are written");
        EXPECT(r.env["warnings"].size() == 1 && r.env["warnings"].asArray()[0].asString().rfind("studio.io.folder_flush: ", 0) == 0,
               "one warning for the whole album");
        host.exportFaults = {};
        host.exportFaults.manifestSave = SaveStep::Write;
        r = again();
        EXPECT(errCode(r) == "studio.io.output" && !fs::exists(albumManifest), "album manifest not saved: the old one is removed");
        EXPECT(message(r).find("original preserved") == std::string::npos, "no preserved original claimed: " + message(r));
        host.exportFaults = {};
    }
    // (The MG-1282 block above leaves `out` without its export manifest; no later step exports onto `out` again, since
    // MG-4478 would now refuse every album file there as changed.)

    // MG-4478: with --overwrite an album file changed since the last export is kept unless the person names it.
    {
        const fs::path c = work / "album-changed";
        fs::create_directories(c);
        const auto exportC = [&](std::vector<std::string> more) {
            std::vector<std::string> v = cmd({"album", "export", "--out", c.generic_string()}, proj.dir);
            v.insert(v.end(), more.begin(), more.end());
            return runStudio(v, host);
        };
        const auto snapshot = [&] {
            std::map<std::string, std::string> s;
            for (const auto& e : fs::directory_iterator(c)) s[e.path().filename().string()] = readFile(e.path());
            return s;
        };
        const auto message = [](const RunOut& r) { return r.env["error"]["message"].asString(); };
        EXPECT(exportC({}).code == 0, "ALB-S: first export");
        std::vector<std::string> mids;
        for (const auto& e : fs::directory_iterator(c))
            if (e.path().extension() == ".mid") mids.push_back(e.path().filename().string());
        std::sort(mids.begin(), mids.end());
        EXPECT(mids.size() == 3, "ALB-S: three .mid files");
        if (mids.size() == 3) {
            // ALB-S2: an unchanged export is replaced as before; files the export does not write are left alone.
            std::ofstream(c / "mix.wav", std::ios::binary) << "my mix";
            const auto clean = snapshot();
            auto s2 = exportC({"--overwrite"});
            EXPECT(s2.code == 0 && snapshot() == clean, "ALB-S2: an unchanged export is replaced as before: " + s2.err);
            EXPECT(s2.out.find("mix.wav") == std::string::npos && s2.err.find("mix.wav") == std::string::npos, "ALB-S2: mix.wav is not named");

            // ALB-S1: one changed byte: refused (dry run too), named, every file kept.
            std::string edited = readFile(c / mids[0]);
            edited.back() = static_cast<char>(edited.back() ^ 0x01);
            std::ofstream(c / mids[0], std::ios::binary | std::ios::trunc) << edited;
            const auto before = snapshot();
            const std::string one = "'" + mids[0] + "' changed since the last export and was kept; nothing was written. "
                                    "Name it with --replace-changed to replace it";
            auto s1 = exportC({"--overwrite"});
            EXPECT(s1.code == 7 && errCode(s1) == "studio.output.exists" && message(s1) == one, "ALB-S1: a changed file is refused and named: " + message(s1));
            EXPECT(snapshot() == before, "ALB-S1: every file keeps its bytes");
            auto s1d = exportC({"--overwrite", "--dry-run"});
            EXPECT(s1d.code == 7 && message(s1d) == one && snapshot() == before, "ALB-S1: a dry run refuses the same way and writes nothing");
            auto other = exportC({"--overwrite", "--replace-changed", mids[1] + ",mix.wav"});
            EXPECT(other.code == 7 && message(other) == one && snapshot() == before, "ALB-S1: naming other files lets nothing through");

            // Several changed files: the plural wording.
            std::string edited2 = readFile(c / mids[1]);
            edited2.back() = static_cast<char>(edited2.back() ^ 0x01);
            std::ofstream(c / mids[1], std::ios::binary | std::ios::trunc) << edited2;
            const auto before2 = snapshot();
            auto two = exportC({"--overwrite"});
            EXPECT(two.code == 7 && message(two) == "'" + mids[0] + "', '" + mids[1] + "' changed since the last export and were kept; nothing was written. "
                                                    "Name them with --replace-changed to replace them" && snapshot() == before2,
                   "ALB-S1: two changed files are named in the plural wording: " + message(two));

            // ALB-S3: named files are replaced (the CLI option and the JSON parameter).
            auto s3 = exportC({"--overwrite", "--replace-changed", mids[0] + ", " + mids[1]});
            EXPECT(s3.code == 0 && snapshot() == clean, "ALB-S3: the named changed files are replaced: " + message(s3));
            std::ofstream(c / mids[0], std::ios::binary | std::ios::trunc) << edited;
            auto s3p = exportC({"--overwrite", "--params", "{\"replace_changed\":\"" + mids[0] + "\"}"});
            EXPECT(s3p.code == 0 && snapshot() == clean, "ALB-S3: replace_changed as a parameter: " + message(s3p));

#if defined(_WIN32) || defined(__APPLE__)
            // ALB-S5 (outside reading, finding 3): a DAW saved the file under other letter case ("01-Ignition.MID" for
            // "01-ignition.mid") on a drive that ignores case: it is the file the export would replace, so it counts as changed.
            {
                std::string upper = mids[0];
                for (auto& ch : upper) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                std::string savedByDaw = clean.at(mids[0]);
                savedByDaw.back() = static_cast<char>(savedByDaw.back() ^ 0x01);
                fs::remove(c / mids[0]);
                std::ofstream(c / upper, std::ios::binary | std::ios::trunc) << savedByDaw;
                const auto before5 = snapshot();
                auto s5 = exportC({"--overwrite"});
                EXPECT(s5.code == 7 && message(s5).rfind("'" + mids[0] + "' changed since the last export", 0) == 0 && snapshot() == before5,
                       "ALB-S5: a file saved in other letter case is refused and kept: " + message(s5));
                fs::remove(c / upper);
                std::ofstream(c / mids[0], std::ios::binary | std::ios::trunc) << clean.at(mids[0]);
                EXPECT(snapshot() == clean, "ALB-S5: the test put the export back");
            }
#endif

            // ALB-S4: a file with an export's name that the manifest does not list, or no manifest at all, counts as changed.
            const fs::path manifest = c / "album.export.manifest.json";
            const std::string manifestBytes = readFile(manifest);
            auto m = Json::parse(manifestBytes);
            EXPECT(m.ok() && m.value()["files"].isArray(), "ALB-S4: the export manifest lists its files");
            if (m.ok() && m.value()["files"].isArray()) {
                Json pruned = m.value();
                Json kept = Json::array();
                for (const auto& e : m.value()["files"].asArray())
                    if (e["name"].asString() != mids[2]) kept.push(e);
                pruned["files"] = kept;
                std::ofstream(manifest, std::ios::binary | std::ios::trunc) << pruned.dump(1) << "\n";
                const auto unlisted = snapshot();
                auto s4 = exportC({"--overwrite"});
                EXPECT(s4.code == 7 && message(s4).rfind("'" + mids[2] + "' changed since the last export", 0) == 0 && snapshot() == unlisted,
                       "ALB-S4: an unlisted file is refused and kept: " + message(s4));
                fs::remove(manifest);
                const auto noManifest = snapshot();
                auto s4n = exportC({"--overwrite"});
                EXPECT(s4n.code == 7 && message(s4n).find(" and ") != std::string::npos && snapshot() == noManifest,
                       "ALB-S4: without a manifest every album file is refused and kept: " + message(s4n));
            }
        }
    }

    // MG-3542: the album keeps a lane layout and exports every song with it, all files or none.
    {
        using mg::platform::SaveStep;
        const fs::path lanesOut = work / "album-lanes", layoutFile = work / "set.json";
        fs::create_directories(lanesOut);
        const auto lanes = [&](std::vector<std::string> more) {
            std::vector<std::string> v = cmd({"album", "lanes"}, proj.dir);
            v.insert(v.end(), more.begin(), more.end());
            return runStudio(v, host);
        };
        const auto exportLanes = [&] { return runStudio(cmd({"album", "export-lanes", "--out", lanesOut.generic_string()}, proj.dir), host); };
        EXPECT(exportLanes().code == 5 && errCode(exportLanes()) == "ws.album.lane_layout", "no layout stored: refused (5)");
        EXPECT(lanes({}).env["result"]["lane_layout"].isNull(), "no layout to show");
        EXPECT(lanes({"--clear"}).code == 5, "nothing to clear (5)");
        EXPECT(lanes({"--set", "nothing"}).code == 5, "an unknown layout is refused (5)");
        EXPECT(lanes({"--set", "general-14", "--clear"}).code == 2, "--set with --clear is refused (2)");

        std::ofstream(layoutFile, std::ios::binary) << mg::exporter::layoutText(mg::exporter::shippedLayout("general-14").value());
        auto set = lanes({"--set", layoutFile.generic_string()});
        EXPECT(set.code == 0 && set.env["result"]["outcome"].asString() == "set", "a layout file is stored: " + set.err);
        std::ofstream(layoutFile, std::ios::binary) << "changed later";
        EXPECT(lanes({}).env["result"]["lane_layout"]["name"].asString() == "general-14", "the album has its own copy");

        host.exportFaults.manifestSave = SaveStep::Write;
        EXPECT(exportLanes().code != 0 && fs::is_empty(lanesOut), "a failed export leaves no file");
        host.exportFaults = {};
        auto done = exportLanes();
        EXPECT(done.code == 0 && done.env["result"]["files"].size() == 3, "three songs exported: " + done.err);
        for (const auto& f : done.env["result"]["files"].asArray()) {
            const std::string bytes = readFile(lanesOut / f["name"].asString());
            EXPECT(!bytes.empty() && mg::sha256Hex(bytes) == f["sha256"].asString(), "hash of " + f["name"].asString());
        }
        for (const auto& s : done.env["result"]["lanes"]["songs"].asArray())
            EXPECT(s["export"]["lanes"].size() >= 14 && s["export"]["layout"].asString() == "general-14", "every lane in " + s["file"].asString());
        const auto assigned = [&](const std::string& text) {
            return runStudio(cmd({"album", "export-lanes", "--out", (work / "album-assigned").generic_string(), "--assign", text}, proj.dir), host);
        };
        fs::create_directories(work / "album-assigned");
        EXPECT(assigned("no lane").code == 2, "--assign without a lane is refused (2)");
        EXPECT(assigned("nobody=3").code == 5 && fs::is_empty(work / "album-assigned"), "a part no song has is refused (5)");
        EXPECT(exportLanes().code == 7 && errCode(exportLanes()) == "studio.output.exists", "existing files are never replaced (7)");
        auto cleared = lanes({"--clear"});
        EXPECT(cleared.code == 0 && cleared.env["result"]["lane_layout"].isNull(), "the layout is removed: " + cleared.err);
    }

    // Planted palette failure: a second workspace whose palette misses the first program of song one.
    {
        TestProject bad;
        bad.dir = work / "bad-project";
        fs::create_directories(bad.dir);
        (void)ws::WorkspaceService::create(*bad.store, "palette fail");
        st::Host bh = bad.host();
        const int dropped = *songs[0].programs.begin();
        bool sharedByOthers = false;
        for (std::size_t i = 1; i < songs.size(); ++i) sharedByOthers = sharedByOthers || songs[i].programs.count(dropped) > 0;
        const fs::path badFile = work / "album-bad.json";
        writeAlbumFile(badFile, songs, dropped);
        EXPECT(runStudio(cmd({"album", "create", "--file", badFile.generic_string()}, bad.dir), bh).code == 0, "bad album created");
        EXPECT(runStudio(cmd({"album", "add-track", "--mgl", songs[0].path, "--id", "one"}, bad.dir), bh).code == 0, "bad album track");
        auto bc = runStudio(cmd({"album", "check"}, bad.dir), bh);
        const Json& t0 = bc.env["result"]["palette"]["tracks"].asArray()[0];
        EXPECT(bc.code == 0 && bc.env["result"]["outcome"].asString() == "fail", "palette failure makes the outcome fail");
        EXPECT(t0["outcome"].asString() == "fail" && t0["off_palette"].size() >= 1 &&
                   t0["off_palette"].asArray()[0].asInt() == dropped,
               "the dropped program is reported off palette");
        (void)sharedByOthers;
    }

    // Hosts without a persistent store refuse every album command.
    {
        st::Host core;
        core.program = "core";
        auto r = runStudio({"studio", "album", "check", "--input", songs[0].path, "--json"}, core);
        EXPECT(r.code == 7 && errCode(r) == "studio.host.no_persistent_store", "Qt-free host refuses album commands (7)");
    }
    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("r6_studio_album_export_check: OK album\n");
    return 0;
}

// MG-1417 cli.studio.album_check_undeclared_links: `studio album check` reports cross-track figures that the bible does
// not declare. The album holds the same song twice (tracks "one" and "two") and declares no motif, so every figure of
// that song is an undeclared link between the two tracks; the check must not read zero links. The `links` result must
// equal the core measurement (album::albumLinks) of the same album revision, and the outcome must not depend on it.
int modeLinks(const fs::path& songsDir, const fs::path& work) {
    std::vector<SongInfo> songs{songInfo(songsDir / "main-01.mgl")};
    TestProject proj;
    proj.dir = work / "project";
    fs::create_directories(proj.dir);
    {
        auto created = ws::WorkspaceService::create(*proj.store, "album links");
        if (!created.ok()) return 1;
    }
    st::Host host = proj.host();
    const fs::path albumFile = work / "album.json";
    writeAlbumFile(albumFile, songs, std::nullopt);
    EXPECT(runStudio(cmd({"album", "create", "--file", albumFile.generic_string()}, proj.dir), host).code == 0, "album created");
    for (const char* id : {"one", "two"}) {
        auto a = runStudio(cmd({"album", "add-track", "--mgl", songs[0].path, "--id", id}, proj.dir), host);
        EXPECT(a.code == 0, std::string("add-track ") + id + ": " + a.err);
    }
    auto check = runStudio(cmd({"album", "check"}, proj.dir), host);
    EXPECT(check.code == 0, "album check ok: " + check.err);
    const Json& links = check.env["result"]["links"];
    EXPECT(links.isObject(), "album check reports links");
    EXPECT(links["status"].asString() == "measured", "links measured, got " + links["status"].asString() + " " + links["reason"].asString());
    EXPECT(links["undeclared"].asInt() >= 1, "a song shared by two tracks gives undeclared links, not zero");
    bool pair = false;
    for (const auto& p : links["pairs"].asArray()) pair = pair || (p.isArray() && p.size() == 2 && p.asArray()[0].asString() == "one" &&
                                                                    p.asArray()[1].asString() == "two");
    EXPECT(pair, "the linked pair one/two is named");
    {
        auto svc = ws::WorkspaceService::open(*proj.store);
        ws::AlbumService albums(svc.value());
        const auto head = albums.head().value().value();
        auto inputs = albums.exportInputs(head.album).value();
        std::vector<const mg::Composition*> scores;
        for (const auto& in : inputs) scores.push_back(in.score ? &*in.score : nullptr);
        auto core = mg::album::albumLinks(head.album, scores);
        EXPECT(core.ok() && mg::album::albumLinksToJson(core.value()).dump() == links.dump(), "links equal the core measurement");
        auto readings = albums.readings(head.album).value();
        const bool orderPass = mg::album::checkArcForPerson(head.album, readings).pass;  // as album check judges it (MG-4798)
        EXPECT((check.env["result"]["outcome"].asString() == "pass") == orderPass, "the links never change the outcome");
    }
    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("r6_studio_album_export_check: OK links\n");
    return 0;
}

// MG-1418 AC-3 (cli.studio.album_sequence_user_profile; written and compiled, not run): `studio album sequence
// --profile-file FILE` ranks the orders under the user's seam bands, not a catalogue profile. With the band
// energy_step [0, 1] (energy never falls between neighbours) some order always meets it (ascending energy), so the
// chosen order must meet it too; the result names "user:<name>" and reports no breaks. A band no order can meet
// (tempo_ratio [100, 200]) is reported as broken on every step. A bad file and a second profile are refused.
int modeProfile(const fs::path& songsDir, const fs::path& work) {
    std::vector<SongInfo> songs;
    for (const char* n : {"main-01.mgl", "main-02.mgl", "main-03.mgl"}) songs.push_back(songInfo(songsDir / n));
    TestProject proj;
    proj.dir = work / "project";
    fs::create_directories(proj.dir);
    {
        auto created = ws::WorkspaceService::create(*proj.store, "album profile");
        if (!created.ok()) return 1;
    }
    st::Host host = proj.host();
    const fs::path albumFile = work / "album.json";
    writeAlbumFile(albumFile, songs, std::nullopt);
    EXPECT(runStudio(cmd({"album", "create", "--file", albumFile.generic_string()}, proj.dir), host).code == 0, "album created");
    const char* ids[] = {"one", "two", "three"};
    for (std::size_t i = 0; i < songs.size(); ++i) {
        auto a = runStudio(cmd({"album", "add-track", "--mgl", songs[i].path, "--id", ids[i]}, proj.dir), host);
        EXPECT(a.code == 0, std::string("add-track ") + ids[i] + ": " + a.err);
    }
    const auto writeProfile = [&](const char* name, const char* bands) {
        const fs::path f = work / (std::string(name) + ".json");
        std::ofstream(f, std::ios::binary) << R"({"schema": "mg.album.order_profile/1", "name": ")" << name << R"(", "bands": )" << bands << "}";
        return f.generic_string();
    };
    const std::string rising = writeProfile("rising", R"({"energy_step": [0, 1]})");
    auto r = runStudio(cmd({"album", "sequence", "--profile-file", rising}, proj.dir), host);
    EXPECT(r.code == 0, "sequence with a user profile: " + r.err);
    const Json& res = r.env["result"];
    EXPECT(res["sequence"]["profile"].asString() == "user:rising", "the user profile is used, got " + res["sequence"]["profile"].asString());
    EXPECT(res["user_profile"]["name"].asString() == "rising", "the result names the user profile");
    EXPECT(res["user_profile"]["chosen_meets_bands"].asBool(false), "an order meeting the bands exists, so the chosen one meets them");
    EXPECT(res["user_profile"]["chosen_breaks"].size() == 0, "no break in the chosen order");
    {
        auto svc = ws::WorkspaceService::open(*proj.store);
        ws::AlbumService albums(svc.value());
        const auto head = albums.head().value().value();
        auto readings = albums.readings(head.album).value();
        std::vector<mg::album::TrackReadings> ordered;
        for (const auto& id : res["sequence"]["chosen"]["order"].asArray())
            for (const auto& rd : readings)
                if (rd.trackId == id.asString()) ordered.push_back(rd);
        EXPECT(ordered.size() == 3, "the chosen order names the three tracks");
        auto prof = mg::album::parseUserOrderProfile(Json::parse(readFile(rising)).value());
        EXPECT(prof.ok() && mg::album::userOrderProfileBreaks(prof.value(), ordered).empty(), "the core check agrees: every step meets the band");
    }
    const std::string never = writeProfile("never", R"({"tempo_ratio": [100, 200]})");
    auto n = runStudio(cmd({"album", "sequence", "--profile-file", never}, proj.dir), host);
    EXPECT(n.code == 0, "an unmeetable profile still sequences: " + n.err);
    EXPECT(!n.env["result"]["user_profile"]["chosen_meets_bands"].asBool(true), "an unmeetable band is reported as not met");
    EXPECT(n.env["result"]["user_profile"]["chosen_breaks"].size() == 2, "both steps break the band");
    const fs::path bad = work / "bad.json";
    std::ofstream(bad, std::ios::binary) << R"({"schema": "mg.album.order_profile/1", "name": "bad", "bands": {"loudness": [0, 1]}})";
    auto b = runStudio(cmd({"album", "sequence", "--profile-file", bad.generic_string()}, proj.dir), host);
    EXPECT(b.code != 0 && b.env["error"]["code"].asString() == "ws.album.order_profile_file", "an unknown band is refused");
    // Invalid content and an unreadable profile have distinct error codes.
    const std::pair<const char*, const char*> badFiles[] = {
        {"schema", R"({"schema": "mg.album.order_profile/2", "name": "x", "bands": {"energy_step": [0, 1]}})"},
        {"name", R"({"schema": "mg.album.order_profile/1", "name": "", "bands": {"energy_step": [0, 1]}})"},
        {"bands", R"({"schema": "mg.album.order_profile/1", "name": "x"})"},
        {"order", R"({"schema": "mg.album.order_profile/1", "name": "x", "bands": {"energy_step": [1, 0]}})"},
        {"shape", R"({"schema": "mg.album.order_profile/1", "name": "x", "bands": {"energy_step": [0]}})"},
        {"none", R"({"schema": "mg.album.order_profile/1", "name": "x", "bands": {}})"},
        {"json", R"({"schema": )"},
    };
    for (const auto& [what, text] : badFiles) {
        const fs::path f = work / (std::string("bad_") + what + ".json");
        std::ofstream(f, std::ios::binary) << text;
        auto rejected = runStudio(cmd({"album", "sequence", "--profile-file", f.generic_string()}, proj.dir), host);
        EXPECT(rejected.code != 0 && rejected.env["error"]["code"].asString() == "ws.album.order_profile_file", std::string("a bad profile file (") + what + ") is refused");
    }
    auto gone = runStudio(cmd({"album", "sequence", "--profile-file", (work / "no_such_profile.json").generic_string()}, proj.dir), host);
    EXPECT(gone.code != 0 && gone.env["error"]["code"].asString() == "studio.io.album", "a profile file that cannot be read is refused (studio.io.album)");
    auto both = runStudio(cmd({"album", "sequence", "--profile-file", rising, "--order-profile", "rise-v1"}, proj.dir), host);
    EXPECT(both.code != 0 && both.env["error"]["code"].asString() == "ws.album.order_profile", "two profiles are refused");
    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("r6_studio_album_export_check: OK profile\n");
    return 0;
}

// MG-1725: `studio export --format wav` renders the version that is asked for, not the newest one.
int modeRenderRevision(const std::string& songFile, const fs::path& work) {
    TestProject proj;
    proj.dir = work / "project";
    fs::create_directories(proj.dir);
    auto created = ws::WorkspaceService::create(*proj.store, "render check");
    auto read = ws::readLegacy(songFile, ws::LegacyFormat::Mgl, 1);
    if (!created.ok() || !read.ok()) return std::fprintf(stderr, "no project\n"), 1;
    ws::WorkspaceService svc = std::move(created).take();
    if (!ws::importLegacy(svc, read.value(), std::nullopt, ws::hostActor(ws::Host::Cli)).ok()) return std::fprintf(stderr, "no song\n"), 1;
    const auto addVersion = [&](const mg::Composition& song) {
        const ws::Snapshot now = svc.snapshot("main").value();
        ws::ChangeRequest change;
        change.branch = "main";
        change.baseToken = now.token.str();
        change.reason = "test version";
        auto edited = ws::applyManualEdit(now.envelope, song, change.reason);
        if (!edited.ok()) return false;
        change.proposed = edited.value();
        return svc.commit(change, ws::hostActor(ws::Host::Cli)).ok();
    };
    const auto sound = [](const mg::Composition& song) {
        const auto wav = mg::audio::encodeWav16(mg::audio::render(song).value());
        return std::string(wav.begin(), wav.end());
    };
    const ws::Snapshot first = svc.snapshot("main").value();
    mg::Composition song = first.envelope.score;
    for (auto& t : song.tracks)
        for (auto& n : t.notes) n.pitch = std::min(n.pitch + 1, 127);
    EXPECT(addVersion(song), "second version");
    const ws::Snapshot head = svc.snapshot("main").value();
    const std::string firstId = first.revision.id.str(), wantFirst = sound(first.envelope.score), wantHead = sound(head.envelope.score);
    EXPECT(wantFirst != wantHead, "the two versions sound different");

    const st::Host host = proj.host();
    const auto folder = [&](const char* name) {
        const fs::path p = work / name;
        fs::create_directories(p);
        return p;
    };
    const auto exportTo = [&](const fs::path& out, std::vector<std::string> more) {
        auto args = cmd({"export", "--format", "wav", "--out", out.generic_string()}, proj.dir);
        args.insert(args.end(), more.begin(), more.end());
        return runStudio(args, host);
    };
    for (const bool older : {true, false}) {
        const fs::path out = folder(older ? "older" : "newest");
        const std::string& want = older ? wantFirst : wantHead;
        const auto r = exportTo(out, older ? std::vector<std::string>{"--revision", firstId} : std::vector<std::string>{});
        EXPECT(r.code == 0, "export: " + r.err);
        EXPECT(readFile(out / "song.wav") == want, older ? "the sound is the older version's" : "without a version the sound is the newest one's");
        const auto manifest = Json::parse(readFile(out / "song.wav.manifest.json"));
        EXPECT(manifest.ok(), "manifest parses");
        if (!manifest.ok()) return 1;
        const auto level = mg::audio::describe(mg::audio::render(older ? first.envelope.score : head.envelope.score).value());
        for (const Json& j : {r.env["result"], manifest.value()}) {
            EXPECT(j["revision"]["id"].asString() == (older ? firstId : head.revision.id.str()), "the version is named");
            const Json& file = j["files"].asArray().at(0);
            EXPECT(file["name"].asString() == "song.wav" && file["bytes"].asInt() == static_cast<std::int64_t>(want.size()) &&
                       file["sha256"].asString() == mg::sha256Hex(want), "name, size and hash of the file");
            const Json& render = j["render"];
            EXPECT(render["instrument_set"].asString() == mg::audio::kInstrumentSetId && render["sample_rate"].asInt() == 44100, "instrument set and rate");
            EXPECT(render["seconds"].asDouble() > 1 && render["peak_dbfs"].asDouble() == level.peakDbfs &&
                       render["clipped_samples"].asInt() == static_cast<std::int64_t>(level.clippedSamples), "length and level");
        }
    }

    // Refusals write nothing.
    const fs::path empty = folder("empty");
    std::string missing = firstId;
    missing[4] = missing[4] == '7' ? '6' : '7';  // the time stamp, not the last digit: ids of one millisecond can be consecutive
    const auto refused = [&](std::vector<std::string> more, int code, const char* error) {
        const auto r = exportTo(empty, more);
        EXPECT(r.code == code && (!*error || errCode(r) == error), std::string("refused as ") + error + ", got " + std::to_string(r.code) + " " + errCode(r) + (more.back() == missing ? "; asked for " + missing + ", the first version is " + firstId : std::string()));
        EXPECT(fs::is_empty(empty), "a refused export writes nothing");
    };
    refused({"--revision", "rev_bad"}, 2, "studio.usage.revision");
    refused({"--revision", missing}, 2, "");
    refused({"--exclude-muted"}, 2, "studio.usage.exclude_muted");
    refused({"--licence", "mine"}, 2, "studio.usage.licence");
    refused({"--ai-provenance"}, 2, "studio.usage.ai_provenance");
    refused({"--song-marks"}, 2, "studio.usage.song_marks");
    refused({"--export-report"}, 2, "studio.usage.export_report");
    const auto dry = exportTo(empty, {"--dry-run"});
    EXPECT(dry.code == 0 && fs::is_empty(empty) && !dry.env["result"]["written"].asBool(), "a dry run writes nothing");
    const auto inside = exportTo(proj.dir, {});
    EXPECT(errCode(inside) == "studio.output.inside_project", "not inside the project");

    const fs::path used = work / "older";
    const auto exists = exportTo(used, {});
    EXPECT(errCode(exists) == "studio.output.exists" && readFile(used / "song.wav") == wantFirst, "an existing file stays");
    EXPECT(exportTo(used, {"--overwrite"}).code == 0 && readFile(used / "song.wav") == wantHead, "--overwrite replaces it");

    // MG-1725 FR-002: with --branch the sound is that of the head of the named branch. MG-1225 FR-004, FR-006: that version was
    // written by a model, so with --ai-provenance every MIDI file, the score, the result and the manifest carry the mark.
    EXPECT(svc.createBranch("idea", ws::BranchKind::Draft, "main", ws::Actor::user()).ok(), "a draft branch");
    {
        const ws::Snapshot base = svc.snapshot("idea").value();
        mg::Composition other = base.envelope.score;
        for (auto& t : other.tracks)
            for (auto& n : t.notes) n.pitch = std::max(n.pitch - 3, 0);
        ws::ChangeRequest change;
        change.branch = "idea";
        change.baseToken = base.token.str();
        change.kind = ws::ChangeKind::AgentPatch;
        change.reason = "draft of a model";
        change.provider = ws::ProviderRef{"claude.api:default", "claude-x"};
        auto edited = ws::applyManualEdit(base.envelope, other, change.reason);
        EXPECT(edited.ok(), "the draft is a valid version");
        if (!edited.ok()) return 1;
        change.proposed = edited.value();
        EXPECT(svc.commit(change, ws::Actor::agent("composer")).ok(), "the draft is stored");
    }
    const ws::Snapshot idea = svc.snapshot("idea").value();
    const std::string wantIdea = sound(idea.envelope.score);
    EXPECT(wantIdea != wantHead, "the draft sounds different");
    const fs::path branchOut = folder("branch");
    const auto ofBranch = exportTo(branchOut, {"--branch", "idea"});
    EXPECT(ofBranch.code == 0 && readFile(branchOut / "song.wav") == wantIdea, "the sound is that of the branch: " + ofBranch.err);
    EXPECT(ofBranch.env["result"]["revision"]["id"].asString() == idea.revision.id.str(), "the version of the branch is named");

    for (const std::string format : {"mid", "musicxml", "package"}) {
        const fs::path out = folder(("marked-" + format).c_str());
        auto args = cmd({"export", "--format", format, "--ai-provenance", "--branch", "idea", "--out", out.generic_string()}, proj.dir);
        const auto marked = runStudio(args, host);
        EXPECT(marked.code == 0, "marked export " + format + ": " + marked.err);
        const Json& said = marked.env["result"]["ai_provenance"];
        const std::string text = said["text"].asString();
        EXPECT(said["marked"].asBool() && text.find("AI-assisted; models=claude-x; roles=composer;") != std::string::npos &&
                   text.find("revision=" + idea.token.str()) != std::string::npos, format + ": the result gives the text of the mark: " + text);
        if (text.empty()) continue;
        int midis = 0, scores = 0, manifests = 0, reports = 0;
        for (const auto& e : fs::recursive_directory_iterator(out)) {
            if (!e.is_regular_file()) continue;
            const std::string name = mg::pathToUtf8(e.path().filename()), bytes = readFile(e.path());
            if (e.path().extension() == ".mid") {
                ++midis;
                const auto file = mg::midi::readSmf(std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
                int marks = 0, onFirst = 0;
                if (file.ok())
                    for (const auto& track : file->tracks)
                        for (const auto& m : track.events)
                            if (m.isMeta() && m.metaType == 0x01 && m.tick == 0 && std::string(m.data.begin(), m.data.end()) == text) {
                                ++marks;
                                onFirst += &track == &file->tracks.front();
                            }
                EXPECT(marks == 1 && onFirst == 1, format + ": one mark in " + name + ", on its first track (FR-004); found " + std::to_string(marks) +
                                                       ", on the first track " + std::to_string(onFirst));
            } else if (e.path().extension() == ".musicxml") {
                ++scores;
                EXPECT(bytes.find("<miscellaneous-field name=\"midigenesis-ai-provenance\">" + text + "</miscellaneous-field>") != std::string::npos,
                       format + ": the mark is in " + name);
            } else if (name == "export_report.json") {
                ++reports;
                const auto report = Json::parse(bytes);
                EXPECT(report.ok() && report.value()["aiProvenance"].asString() == text, format + ": the report gives the mark");
            } else if (e.path().parent_path() == out && name.find("manifest") != std::string::npos) {
                ++manifests;
                const auto manifest = Json::parse(bytes);
                EXPECT(manifest.ok() && manifest.value()["ai_provenance"].dump() == said.dump(), format + ": the manifest says the same");
            }
        }
        EXPECT(midis >= (format == "package" ? 2 : format == "mid" ? 1 : 0) && scores == (format == "mid" ? 0 : 1) && manifests == 1 &&
                   reports == (format == "package" ? 1 : 0),
               format + ": files read: " + std::to_string(midis) + " MIDI, " + std::to_string(scores) + " scores, " + std::to_string(manifests) + " manifests, " +
                   std::to_string(reports) + " reports");
    }

    // A silent version has no peak; one that is too long is refused with the renderer's reason.
    mg::Composition silent = head.envelope.score;
    for (auto& t : silent.tracks) t.muted = true;
    EXPECT(addVersion(silent), "silent version");
    const auto quiet = exportTo(folder("silent"), {});
    EXPECT(quiet.code == 0 && quiet.env["result"]["render"]["peak_dbfs"].isNull(), "no peak in silence");
    mg::Composition tooLong = head.envelope.score;
    tooLong.tracks[0].notes[0].start = mg::Tick{tooLong.timeMap.ppq()} * 60 * 200;
    tooLong.tracks[0].sortEvents();
    EXPECT(addVersion(tooLong), "long version");
    const auto r = exportTo(empty, {});
    EXPECT(errCode(r) == "studio.export.wav" && r.env["error"]["message"].asString().find("audio.too_long") != std::string::npos && fs::is_empty(empty),
           "too long: " + errCode(r) + " " + r.env["error"]["message"].asString());

    if (g_failures == 0) std::printf("r6_studio_album_export_check: OK render_revision\n");
    return g_failures == 0 ? 0 : 1;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_album_export_check, int argc, char** argv) {
    if (argc != 4) {
        std::fprintf(stderr, "usage: r6_studio_album_export_check export|render_revision|album|links|profile ARG SCRATCH\n");
        return 2;
    }
    const std::string mode = argv[1];
    try {
        std::error_code ec;
        fs::remove_all(argv[3], ec);
        fs::create_directories(argv[3]);
        if (mode == "render_revision") return modeRenderRevision(argv[2], argv[3]);
        if (mode == "export") return modeExport(argv[2], argv[3]);
        if (mode == "album") return modeAlbum(argv[2], argv[3]);
        if (mode == "links") return modeLinks(argv[2], argv[3]);
        if (mode == "profile") return modeProfile(argv[2], argv[3]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "unknown mode\n");
    return 2;
}
