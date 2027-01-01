// MG-3070 (additions to MG-572): the restore procedure of the workspace format guide (docs/architecture/README.md,
// "Restore procedure") run end to end on real song folders through the workspace command line, in its order:
// check (health) -> keep the damaged folder -> rescue export -> restore a backup as a new workspace (and an altered
// backup refused) -> validate and history -> library resolve and forget. Every file of the damaged folder keeps its
// bytes through the whole run, and the guide's section must still name every command the run uses.
// --plant NAME breaks one step on purpose (write-damaged, partial-rescue, accept-altered, drop-version,
// resolve-without-copy, guide-drift); the run must then fail. --plants runs all of them and fails when one goes unnoticed.
// Contract: specs/3070-mg-3070-additions-mg-572-eng/contracts/rescue-procedure-check.md. Offline; test-time only.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include <cstdio>
#include <filesystem>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "ws_cli.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, m) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d): %s\n", #x, __FILE__, __LINE__, std::string(m).c_str()); return 1; } } while (0)

namespace {

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

struct Out {
    int code = -1;
    std::string out, err;
    mg::Json json() const {
        auto j = mg::Json::parse(out);
        return j.ok() ? j.value() : mg::Json();
    }
    std::string all() const { return out + err; }
};

Out runCli(const std::vector<std::string>& args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

QByteArray bytesOf(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

bool writeBytes(const QString& path, const QByteArray& bytes) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(bytes) == bytes.size();
}

// Relative path -> SHA-256 of every file under a folder (data-model.md FolderHashes).
std::map<std::string, QByteArray> folderHashes(const QString& root) {
    std::map<std::string, QByteArray> out;
    QDirIterator it(root, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString p = it.next();
        out[u8(QDir(root).relativeFilePath(p))] = QCryptographicHash::hash(bytesOf(p), QCryptographicHash::Sha256);
    }
    return out;
}

bool copyFolder(const QString& from, const QString& to) {
    if (!QDir().mkpath(to)) return false;
    QDirIterator it(from, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString p = it.next();
        const QString target = QDir(to).filePath(QDir(from).relativeFilePath(p));
        if (!QDir().mkpath(QFileInfo(target).path()) || !QFile::copy(p, target)) return false;
    }
    return true;
}

// The starting song: three versions (the empty one and two edits), made through the workspace service.
bool makeSong(const QString& dir) {
    if (!QDir().mkpath(dir)) return false;
    auto opened = mg::ws::openWorkspaceDirectory(u8(dir), "mg3070-rescue-procedure");
    if (!opened.ok() || opened->readOnly) return false;
    auto svc = mg::ws::WorkspaceService::create(*opened->store, "Rescued song");
    if (!svc.ok()) return false;
    for (const int pitch : {60, 67}) {
        auto head = svc->snapshot("main");
        if (!head.ok()) return false;
        mg::Composition score;
        mg::Track track;
        track.id = score.allocateId();
        track.name = "Lead";
        for (int i = 0; i < 8; ++i) {
            mg::Note note;
            note.id = score.allocateId();
            note.start = i * 480;
            note.duration = 480;
            note.pitch = pitch + i;
            track.notes.push_back(note);
        }
        score.tracks.push_back(track);
        mg::ws::ChangeRequest change;
        change.branch = "main";
        change.baseToken = head->token.str();
        change.proposed = mg::ws::envelopeFromScore(score).value();
        change.reason = "pitch " + std::to_string(pitch);
        if (!svc->commit(change, mg::ws::Actor::user()).ok()) return false;
    }
    return true;
}

// Version id -> score hash, newest first in `order`.
struct Versions {
    std::vector<std::string> order;
    std::map<std::string, std::string> scoreHash;
};

// The score hash of each version comes from `export --revision ID --json` (history lists ids only); the exported files go
// to `scratch`, outside every song folder.
Versions versionsOf(const QString& dir, const QString& scratch) {
    Versions v;
    const mg::Json history = runCli({"history", u8(dir), "--json"}).json();  // kept alive for the loop below
    QDir().mkpath(scratch);
    for (const auto& r : history["revisions"].asArray()) {
        const std::string id = r["id"].asString();
        const QString file = QDir(scratch).filePath(QString::fromStdString(id) + ".json");
        const mg::Json e = runCli({"export", u8(dir), "--revision", id, "--out", u8(file), "--format", "json", "--overwrite", "--json"}).json();
        v.order.push_back(id);
        v.scoreHash[id] = e["scoreHash"].asString();
    }
    return v;
}

// The guide text from the "Restore procedure" heading up to the next heading.
std::string procedureSection(const QString& guide) {
    const std::string text = bytesOf(guide).toStdString();
    const auto at = text.find("### Restore procedure");
    if (at == std::string::npos) return {};
    const auto end = text.find("\n#", at + 1);
    return text.substr(at, end == std::string::npos ? std::string::npos : end - at);
}

int run(const QString& tmp, const QString& guide, const std::string& plant) {
    const QString r1 = QDir(tmp).filePath("r1"), r2 = QDir(tmp).filePath("r2");
    const QString song = QDir(r1).filePath("song.mgworkspace");
    const QString library = QDir(tmp).filePath("library.json");
    CHECK(QDir().mkpath(r2));
    CHECK(makeSong(song));

    // Set-up: the library knows the song, a backup exists, then the song's database is damaged.
    const Out info = runCli({"info", u8(song), "--json"});
    CHECK_MSG(info.code == 0, info.all());
    const std::string id = info.json()["workspace"]["id"].asString();
    CHECK(!id.empty());
    const Out rebuilt = runCli({"library", "rebuild", "--index", u8(library), "--root", u8(r1)});
    CHECK_MSG(rebuilt.code == 0, rebuilt.all());
    const Out made = runCli({"backup", u8(song), "--label", "before the damage", "--json"});
    CHECK_MSG(made.code == 0, made.all());
    const QString backup = QString::fromStdString(made.json()["backup"].asString());
    CHECK(QFileInfo(backup).isDir());
    const Versions backedUp = versionsOf(song, QDir(tmp).filePath("hashes-before"));
    CHECK_MSG(backedUp.order.size() >= 3, std::to_string(backedUp.order.size()) + " versions");  // the creation revision plus the edits
    for (const auto& [v, sh] : backedUp.scoreHash) CHECK_MSG(!sh.empty(), "no score hash for " + v);  // the creation revision plus the three edits
    {
        QFile f(QDir(song).filePath("workspace.sqlite"));
        CHECK(f.open(QIODevice::ReadWrite));
        CHECK(f.size() > 12288);
        CHECK(f.seek(8192));
        CHECK(f.write(QByteArray(4096, static_cast<char>(0x5A))) == 4096);
    }
    const auto damaged = folderHashes(song);
    CHECK(!damaged.empty());
    auto kept = [&]() { return folderHashes(song) == damaged; };

    // 1. Check the song: the stored data is damaged (exit 5), writes are not allowed, nothing changes.
    const Out health = runCli({"health", u8(song), "--json"});
    CHECK_MSG(health.code == mg::wscli::kExitValidation, health.all());
    CHECK(!health.json()["writesAllowed"].asBool());
    CHECK(health.json()["problems"].size() >= 1);
    CHECK(kept());

    // 2 and 3. Keep the folder; copy out what still reads, outside the folder.
    const QString rescue = QDir(tmp).filePath("rescue.mgproj");
    const Out exported = runCli({"export", u8(song), "--out", u8(rescue), "--json"});
    if (plant == "partial-rescue" && exported.code != 0) CHECK(writeBytes(rescue, "{\"partial"));
    std::string rescueOutcome;
    if (exported.code == 0) {
        auto loaded = mg::loadProject(u8(rescue));
        CHECK_MSG(loaded.ok(), "the rescue copy does not load");
        const std::string h = mg::ws::contentHash(mg::ws::BlobKind::Score, mg::toJson(loaded.value()).dump());
        bool stored = false;
        for (const auto& [v, sh] : backedUp.scoreHash) stored = stored || sh == h;
        if (plant == "partial-rescue") stored = false;
        CHECK_MSG(stored, "the rescue copy equals no stored version");
        rescueOutcome = "copied";
    } else {
        CHECK_MSG(!QFileInfo::exists(rescue), "a refused rescue export left a file behind");
        rescueOutcome = "refused (exit " + std::to_string(exported.code) + ")";
    }
    CHECK(kept());

    // 4. Restore into a new folder; an altered backup is refused and nothing is created.
    const QString restored = QDir(r2).filePath("restored.mgworkspace");
    const Out restore = runCli({"restore", u8(backup), "--into", u8(restored), "--json"});
    CHECK_MSG(restore.code == 0, restore.all());
    CHECK(QFileInfo(QDir(restored).filePath("workspace.sqlite")).isFile());
    {
        const QString altered = QDir(tmp).filePath("altered-backup");
        CHECK(copyFolder(backup, altered));
        if (plant != "accept-altered") {
            const QString db = QDir(altered).filePath("backup.sqlite");
            QByteArray bytes = bytesOf(db);
            CHECK(bytes.size() > 5000);
            bytes[5000] = static_cast<char>(bytes[5000] ^ 1);
            CHECK(writeBytes(db, bytes));
        }
        const QString target = QDir(tmp).filePath("from-altered.mgworkspace");
        const Out refused = runCli({"restore", u8(altered), "--into", u8(target)});
        CHECK_MSG(refused.code != 0, "an altered backup was restored");
        CHECK(!QFileInfo::exists(target));
    }
    CHECK(kept());
    if (plant == "write-damaged") CHECK(writeBytes(QDir(song).filePath("repair-note.txt"), "fixed"));

    // 5. Check the new folder: no problems, every backed-up version listed, the newest content equal.
    const Out validate = runCli({"validate", u8(restored)});
    CHECK_MSG(validate.code == 0 && validate.out.find("no problems found") != std::string::npos, validate.all());
    const Versions now = versionsOf(restored, QDir(tmp).filePath("hashes-after"));
    std::vector<std::string> expected = backedUp.order;
    if (plant == "drop-version") expected.push_back("rev_planted_missing_version");
    for (const auto& v : expected) CHECK_MSG(now.scoreHash.count(v) == 1, "the restored history misses " + v);
    CHECK(!now.order.empty() && now.order.front() == backedUp.order.front());
    CHECK(now.scoreHash.at(now.order.front()) == backedUp.scoreHash.at(backedUp.order.front()));
    // MG-1624: each one-version copy says what stays only in the song folder; the whole-song archive carries no such note.
    {
        const auto others = static_cast<std::int64_t>(now.order.size()) - 1;
        const std::string counted = std::to_string(others) + " other versions stay only in the song folder";
        auto notKept = [&](const mg::Json& n) {
            return n.isObject() && n["other_versions"].asInt() == others && n["other_branches"].asInt() == 0 && n["pending_proposals"].asInt() == 0 &&
                   n["complete"].asBool() && n["text"].asString().find(counted) != std::string::npos;
        };
        for (const char* name : {"copy.mgproj", "copy.mid", "copy.json"}) {
            const QString file = QDir(tmp).filePath(QString::fromLatin1(name));
            const Out one = runCli({"export", u8(restored), "--out", u8(file), "--json"});
            CHECK_MSG(one.code == 0 && notKept(one.json()["not_kept"]), one.all());
            CHECK_MSG(one.err.find("not_kept: This file holds only this version's music. " + counted) != std::string::npos, one.err);
        }
        // Ruling 609 (owner decision 499): the original isn't found beside the restored song, so the copy stays closed to AI until the
        // person opens it, and its export says so (metadata privacy.marks "unreadable", with schemaVersion 2). Without that line the
        // export is the stored newest content.
        {
            auto exportedCopy = mg::Json::parse(bytesOf(QDir(tmp).filePath("copy.json")).toStdString());
            CHECK(exportedCopy.ok());
            mg::Json exportedSong = exportedCopy.value();
            if (exportedSong["metadata"]["privacy.marks"].asString() == "unreadable") {
                exportedSong.mutObject()["metadata"].mutObject().erase("privacy.marks");
                exportedSong.mutObject()["schemaVersion"] = mg::Json(1);
            }
            CHECK(mg::ws::contentHash(mg::ws::BlobKind::Score, exportedSong.dump()) == now.scoreHash.at(now.order.front()));
        }
        const Out studio = runCli({"studio", "snapshot", "--project", u8(restored), "--out", u8(QDir(tmp).filePath("studio.mid")), "--json"});
        CHECK_MSG(studio.code == 0 && notKept(studio.json()["result"]["output"]["not_kept"]), studio.all());
        const Out fromFile = runCli({"studio", "snapshot", "--input", u8(QDir(tmp).filePath("copy.mgproj")), "--out", u8(QDir(tmp).filePath("file.mid")), "--json"});
        CHECK_MSG(fromFile.code == 0 && fromFile.json()["result"]["output"]["not_kept"].isNull(), fromFile.all());
        // `studio export` writes the same project file, so it says it too, once the file is there; its MIDI and score files are for other
        // programs and say nothing, nor does the written manifest.
        const QString outDir = QDir(tmp).filePath("studio-export");
        CHECK(QDir().mkpath(outDir));
        auto studioExport = [&](const char* format, bool dryRun) {
            std::vector<std::string> args = {"studio", "export", "--project", u8(restored), "--format", format, "--out", u8(outDir), "--json"};
            if (dryRun) args.push_back("--dry-run");
            return runCli(args);
        };
        const Out dry = studioExport("mgproj", true);
        CHECK_MSG(dry.code == 0 && dry.json()["result"]["not_kept"].isNull(), dry.all());
        const Out project = studioExport("mgproj", false);
        CHECK_MSG(project.code == 0 && notKept(project.json()["result"]["not_kept"]), project.all());
        CHECK_MSG(project.json()["result"]["not_kept"]["text"].asString() == studio.json()["result"]["output"]["not_kept"]["text"].asString(), project.all());
        const std::string manifest = project.json()["result"]["manifest"]["name"].asString();
        CHECK(!manifest.empty() && !bytesOf(QDir(outDir).filePath(QString::fromStdString(manifest))).contains("not_kept"));
        for (const char* format : {"mid", "musicxml"}) {
            const Out other = studioExport(format, false);
            CHECK_MSG(other.code == 0 && other.json()["result"]["not_kept"].isNull(), other.all());
        }
        const Out whole = runCli({"export", u8(restored), "--out", u8(QDir(tmp).filePath("whole.mgarchive")), "--json"});
        CHECK_MSG(whole.code == 0 && whole.all().find("not_kept") == std::string::npos, whole.all());
        const Out refused = runCli({"export", u8(restored), "--out", u8(QDir(tmp).filePath("copy.mid")), "--json"});  // exists already
        CHECK_MSG(refused.code != 0 && refused.all().find("not_kept") == std::string::npos, refused.all());
    }
    const auto restoredHashes = folderHashes(restored);
    CHECK_MSG(kept(), "the damaged folder changed");

    // 6. The library: resolve over both folders lists the restored copy; forget removes the entry; no folder changes.
    std::vector<std::string> resolveArgs = {"library", "resolve", id, "--index", u8(library), "--root", u8(r1)};
    if (plant != "resolve-without-copy") {
        resolveArgs.push_back("--root");
        resolveArgs.push_back(u8(r2));
    }
    resolveArgs.push_back("--json");
    const Out resolved = runCli(resolveArgs);
    const mg::Json rj = resolved.json();
    CHECK_MSG(rj.isObject(), resolved.all());
    const std::string restoredPath = u8(QDir::toNativeSeparators(QDir::cleanPath(restored)));
    // Canonical paths on both sides: on macOS the temporary folder /var/... is reached through the /private/var link.
    auto canon = [](const QString& q) {
        std::error_code ec;
        const std::filesystem::path c = std::filesystem::weakly_canonical(std::filesystem::path(QDir::cleanPath(q).toStdU16String()), ec);
        return ec ? QDir::cleanPath(q) : QDir::cleanPath(QString::fromStdU16String(c.generic_u16string()));
    };
    auto sameFolder = [&](const std::string& p) {
        return canon(QString::fromStdString(p)).compare(canon(restored), Qt::CaseInsensitive) == 0;
    };
    bool listed = sameFolder(rj["path"].asString());
    for (const auto& c : rj["candidates"].asArray()) listed = listed || sameFolder(c.asString());
    CHECK_MSG(listed, "library resolve did not list the restored copy " + restoredPath + ": " + resolved.out);
    const Out forgot = runCli({"library", "forget", id, "--index", u8(library)});
    CHECK_MSG(forgot.code == 0, forgot.all());
    const Out listed2 = runCli({"library", "list", "--index", u8(library)});
    CHECK_MSG(listed2.code == 0 && listed2.out.find(id) == std::string::npos, listed2.all());
    CHECK(kept());
    CHECK(folderHashes(restored) == restoredHashes);

    // 7. The guide still names every command the run used.
    std::string section = procedureSection(guide);
    CHECK_MSG(!section.empty(), "the guide has no Restore procedure section");
    if (plant == "guide-drift") {
        const std::string drop = "midigenesis_ws validate";
        for (auto p = section.find(drop); p != std::string::npos; p = section.find(drop)) section.erase(p, drop.size());
    }
    for (const char* cmd : {"midigenesis_ws health", "midigenesis_ws export", "midigenesis_ws validate", "midigenesis_ws history",
                            "library resolve", "library forget"})
        CHECK_MSG(section.find(cmd) != std::string::npos, std::string("the guide's restore procedure no longer names ") + cmd);
    CHECK(section.find("Restore Backup as New Workspace") != std::string::npos || section.find("midigenesis_ws restore") != std::string::npos);

    std::printf("mg3070_rescue_procedure: OK health reported the damage; the damaged folder kept every byte (%zu files); rescue export %s; "
                "the backup restored with %zu versions and no problems; an altered backup was refused; library resolve listed the "
                "restored copy and forget touched no folder; the guide names every step\n",
                damaged.size(), rescueOutcome.c_str(), now.order.size());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg3070_rescue_procedure, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg3070_rescue_procedure GUIDE.md [--plant NAME]\n");
        return 2;
    }
    if (argc >= 3 && std::string(argv[2]) == "--plants") {
        int unnoticed = 0;
        for (const char* fault : {"write-damaged", "partial-rescue", "accept-altered", "drop-version", "resolve-without-copy", "guide-drift"}) {
            QTemporaryDir own;
            std::printf("planted %s:\n", fault);
            if (!own.isValid() || run(own.path(), QString::fromLocal8Bit(argv[1]), fault) == 0) {
                std::fprintf(stderr, "the planted fault %s was not noticed\n", fault);
                ++unnoticed;
            }
        }
        if (unnoticed == 0) std::printf("mg3070_rescue_procedure: planted OK\n");
        return unnoticed == 0 ? 0 : 1;
    }
    std::string plant;
    if (argc >= 4 && std::string(argv[2]) == "--plant") plant = argv[3];
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    return run(dir.path(), QString::fromLocal8Bit(argv[1]), plant);
}
