// MG-2446 (extends MG-334): a song folder that is not in the recent list can be opened by picking its folder, and a picked
// folder that is not a song gets one plain sentence. ac01: (1) a never-seen song picked by folder is recorded first in the
// recent list; a song moved to a new place and picked there keeps one library entry for its identity, at the new
// location, found, first in the recent list. (2) a folder inside a song, a folder with old project and MIDI files, an
// empty folder, a missing folder and a file are refused through `midigenesis_ws library opened` with their own reason
// code (exit 3 for missing, 7 for the others), a sentence without a full path, and a byte-identical library file; the
// same six kinds through the core check. Planted control: skipping the check (the MG-334 behaviour) fails part (2).
// Offline. Contract: specs/2446-mg-2446-extends-mg-334-library-integration/contracts/song-folder-check.md.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <cstdio>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/song_folder_check.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "ws_cli.h"

using namespace mg::ws;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, m) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n%s\n", #x, __FILE__, __LINE__, std::string(m).c_str()); return 1; } } while (0)

namespace {

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

struct Out {
    int code = -1;
    std::string out, err;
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
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("(unreadable)");
}

bool writeFile(const QString& path, const QByteArray& b) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(b) == b.size();
}

std::string workspaceIdOf(const Out& created) {
    auto j = mg::Json::parse(created.out);
    return j.ok() ? j.value()["workspace"].asString() : std::string();
}

int caseAc01(const QString& root) {
    const QString index = root + "/songs.library.json";
    QDir().mkpath(root + "/old");
    QDir().mkpath(root + "/new");
    QDir().mkpath(root + "/elsewhere");
    const QString a = root + "/old/alpha.mgworkspace", b = root + "/elsewhere/beta.mgworkspace";
    const Out ca = runCli({"create", u8(a), "--title", "Alpha", "--json"});
    const Out cb = runCli({"create", u8(b), "--title", "Beta", "--json"});
    CHECK_MSG(ca.code == 0 && cb.code == 0, ca.all() + cb.all());
    const std::string idA = workspaceIdOf(ca), idB = workspaceIdOf(cb);
    CHECK(!idA.empty() && !idB.empty() && idA != idB);

    // (1) Alpha is opened at its first place; Beta was never seen and is picked by folder.
    CHECK_MSG(runCli({"library", "opened", u8(a), "--index", u8(index)}).code == 0, "alpha opened");
    Out r = runCli({"library", "opened", u8(b), "--index", u8(index), "--json"});
    CHECK_MSG(r.code == 0, r.all());
    r = runCli({"library", "list", "--index", u8(index), "--recent", "5", "--json"});
    CHECK_MSG(r.code == 0 && r.out.find(idB) < r.out.find(idA), r.all());
    // Alpha moves outside every recent location and is picked at its new place.
    const QString moved = root + "/new/alpha-moved.mgworkspace";
    std::error_code ec;
    std::filesystem::rename(mg::pathFromUtf8(u8(a)), mg::pathFromUtf8(u8(moved)), ec);
    CHECK(!ec);
    r = runCli({"library", "opened", u8(moved), "--index", u8(index), "--json"});
    CHECK_MSG(r.code == 0, r.all());
    auto lib = mg::Json::parse(bytesOf(index).toStdString());
    CHECK(lib.ok());
    const auto& entries = lib.value()["entries"].asArray();
    CHECK(entries.size() == 2);
    int alphaEntries = 0;
    for (const mg::Json& e : entries) {
        if (e["id"].asString() != idA) continue;
        ++alphaEntries;
        CHECK_MSG(e["path"].asString().find("alpha-moved.mgworkspace") != std::string::npos, e.dump());
        CHECK_MSG(e["state"].asString() == "ok", e.dump());
    }
    CHECK(alphaEntries == 1);
    r = runCli({"library", "list", "--index", u8(index), "--recent", "1", "--json"});
    CHECK_MSG(r.code == 0 && r.out.find(idA) != std::string::npos && r.out.find(idB) == std::string::npos, r.all());

    // (2) Wrong picks: code, exit, sentence without a full path, library file byte-identical.
    QDir().mkpath(moved + "/assets/inner");
    QDir().mkpath(root + "/oldfiles");
    CHECK(writeFile(root + "/oldfiles/first.mgproj", "{}") && writeFile(root + "/oldfiles/second.mid", "MThd") &&
          writeFile(root + "/oldfiles/notes.wav", "RIFF"));
    QDir().mkpath(root + "/empty");
    CHECK(writeFile(root + "/plain.mid", "MThd"));
    struct Wrong {
        QString path;
        const char* code;
        int exit;
        const char* words;
    };
    const std::vector<Wrong> wrong = {
        {moved + "/assets/inner", "ws.library.inside_song", mg::wscli::kExitRefused, "inside the song folder alpha-moved.mgworkspace"},
        {root + "/oldfiles", "ws.library.importable", mg::wscli::kExitRefused, "holds 2 files that may be imported; use Import"},
        {root + "/empty", "ws.library.not_song", mg::wscli::kExitRefused, "The folder empty is not a song folder."},
        {root + "/gone", "ws.library.folder_missing", mg::wscli::kExitIo, "The folder gone does not exist."},
        {root + "/plain.mid", "ws.library.not_folder", mg::wscli::kExitRefused, "plain.mid is a file, not a folder"},
    };
    const QByteArray before = bytesOf(index);
    for (const Wrong& w : wrong) {
        for (bool json : {false, true}) {
            std::vector<std::string> args = {"library", "opened", u8(w.path), "--index", u8(index)};
            if (json) args.push_back("--json");
            r = runCli(args);
            CHECK_MSG(r.code == w.exit, w.code + std::string(": ") + r.all());
            CHECK_MSG(r.all().find(w.code) != std::string::npos, r.all());
            CHECK_MSG(r.all().find(w.words) != std::string::npos, r.all());
            CHECK_MSG(r.all().find(u8(root)) == std::string::npos && r.all().find(u8(QDir::toNativeSeparators(root))) == std::string::npos,
                      r.all());
            CHECK(bytesOf(index) == before);
        }
    }
    // The core check over the same six kinds.
    const std::string marker = kDatabaseFileName;
    CHECK(checkSongFolder(u8(moved), marker).kind == FolderKind::Song && checkSongFolder(u8(moved), marker).code.empty());
    const SongFolderCheck inside = checkSongFolder(u8(moved + "/assets/inner"), marker);
    CHECK(inside.kind == FolderKind::InsideSong && inside.songFolder == "alpha-moved.mgworkspace");
    const SongFolderCheck files = checkSongFolder(u8(root + "/oldfiles"), marker);
    CHECK(files.kind == FolderKind::Importable && files.importable == 2);
    CHECK(checkSongFolder(u8(root + "/empty"), marker).kind == FolderKind::NotSong);
    CHECK(checkSongFolder(u8(root + "/gone"), marker).kind == FolderKind::Missing);
    CHECK(checkSongFolder(u8(root + "/plain.mid"), marker).kind == FolderKind::NotFolder);

    std::printf("mg2446_open_outside_recent ac01: OK a never-seen song and a moved song were opened by folder (one entry "
                "per identity, new location, first in recents); 5 wrong picks refused with their own code and a path-free "
                "sentence, the library unchanged; the core check named all 6 kinds\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2446_open_outside_recent, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2446_open_outside_recent ac01\n");
        return 2;
    }
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    const std::string c = argv[1];
    if (c == "ac01") return caseAc01(dir.path());
    std::fprintf(stderr, "unknown case %s\n", c.c_str());
    return 2;
}
