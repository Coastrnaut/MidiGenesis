// MG-1618 user path, on the released midigenesis_ws and real song folders (offline):
//   reimport_score_check <midigenesis_ws> <scratch dir>
// `reimport DIR two-part.musicxml`, whose second part holds only rests, stores one version with one track of notes. Then the
// same with the program ended (killed) as soon as the version is seen in the song: after reopening the version is there once,
// complete, and bringing the file back again stores nothing. A stored song that has a track without notes keeps it: an import
// into another song changes nothing in it, and it still opens as before.
// Prints "reimport_score_check: OK" on success.
#include "mg_test_main.h"

#include <QCoreApplication>
#include <QProcess>

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>

#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
namespace ws = mg::ws;

namespace {
const char* kTwoPart =
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<score-partwise version=\"4.0\"><part-list>"
    "<score-part id=\"P1\"><part-name>Horn</part-name></score-part><score-part id=\"P2\"><part-name>Tacet</part-name></score-part></part-list>\n"
    "<part id=\"P1\"><measure number=\"1\"><attributes><divisions>1</divisions></attributes>"
    "<note><pitch><step>C</step><octave>5</octave></pitch><duration>4</duration></note></measure></part>\n"
    "<part id=\"P2\"><measure number=\"1\"><attributes><divisions>1</divisions></attributes>"
    "<note><rest/><duration>4</duration></note></measure></part>\n</score-partwise>\n";

QString g_exe;
QString q(const fs::path& p) { return QString::fromStdString(mg::pathToUtf8(p)); }

struct Run {
    int code = -1;
    std::string said;
};
Run runWs(const QStringList& args) {
    QProcess p;
    p.setProcessChannelMode(QProcess::MergedChannels);
    p.start(g_exe, args);
    if (!p.waitForFinished(120000)) {
        p.kill();
        p.waitForFinished(5000);
        return {};
    }
    return {p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -1, p.readAll().toStdString()};
}

// The versions of the song's main branch, read from a fresh read-only open of the folder; -1 when it can't be read.
int versions(const fs::path& song, mg::Composition* newest = nullptr) {
    ws::SqliteOptions readOnly;
    readOnly.readOnly = true;
    auto store = ws::SqliteWorkspaceStore::open(mg::pathToUtf8(song / ws::kDatabaseFileName), readOnly);
    if (!store.ok()) return -1;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return -1;
    const auto list = svc->history("main", 100);
    if (!list.ok()) return -1;
    if (newest) {
        const auto head = svc->snapshot("main");
        if (!head.ok()) return -1;
        *newest = head->envelope.score;
    }
    return static_cast<int>(list->size());
}

// One version more than before, with one track of one note, and the same file brought back once more stores nothing.
int storedOnce(const fs::path& song, const fs::path& score, int before) {
    mg::Composition c;
    const int now = versions(song, &c);
    CHECK_MSG(now == before + 1, std::to_string(before) + " versions before, " + std::to_string(now) + " after");
    CHECK_MSG(c.tracks.size() == 1 && c.tracks[0].name == "Horn", std::to_string(c.tracks.size()) + " tracks");
    CHECK_MSG(c.tracks[0].notes.size() == 1 && c.tracks[0].notes[0].pitch == 72, "the note of the first part");
    const Run whole = runWs({"validate", q(song)});
    CHECK_MSG(whole.code == 0, whole.said);
    const Run again = runWs({"reimport", q(song), q(score)});
    CHECK_MSG(again.code == 7 && again.said.find("ws.reimport.unchanged") != std::string::npos, again.said);
    CHECK_MSG(versions(song) == before + 1, "the second import stored a version");
    return 0;
}

// Stores a version with one track of one note and one track without notes; 0 when it is stored.
int storeWithEmptyTrack(const fs::path& song) {
    auto store = ws::SqliteWorkspaceStore::open(mg::pathToUtf8(song / ws::kDatabaseFileName), {});
    CHECK_MSG(store.ok(), "the song can't be opened for writing");
    auto svc = ws::WorkspaceService::open(*store.value());
    CHECK_MSG(svc.ok(), "the song can't be read");
    const auto head = svc->snapshot("main");
    CHECK_MSG(head.ok(), "no newest version");
    auto edited = head->envelope;
    mg::Track full, empty;
    full.name = "Flute";
    mg::Note note;
    note.id = edited.score.allocateId();
    note.pitch = 74;
    note.start = 0;
    note.duration = 480;
    full.id = edited.score.allocateId();
    empty.id = edited.score.allocateId();
    full.notes = {note};
    empty.name = "No notes yet";
    edited.score.tracks = {full, empty};
    const auto done = svc->commit({"main", head->token.str(), edited, ws::ChangeKind::ManualEdit, "edit", "song", {}}, ws::Actor::user());
    CHECK_MSG(done.ok(), done.error().message);
    return 0;
}

// FR-005: importing into another song leaves a stored song with a track without notes as it is.
int storedSongStays(const fs::path& dir, const fs::path& score) {
    const fs::path kept = dir / "kept", other = dir / "other";
    CHECK_MSG(runWs({"create", q(kept), "--title", "Kept"}).code == 0, "create");
    CHECK_MSG(runWs({"create", q(other), "--title", "Other"}).code == 0, "create");
    if (storeWithEmptyTrack(kept) != 0) return 1;
    mg::Composition before, after;
    const int first = versions(kept, &before);
    CHECK_MSG(before.tracks.size() == 2 && before.tracks[1].notes.empty(), "the stored song has no track without notes, so this shows nothing");
    const Run done = runWs({"reimport", q(other), q(score)});
    CHECK_MSG(done.code == 0, done.said);
    CHECK_MSG(versions(kept, &after) == first, "the import stored a version in another song");
    CHECK_MSG(mg::toJson(after).dump() == mg::toJson(before).dump(), "the import changed another song");
    const Run whole = runWs({"validate", q(kept)});
    CHECK_MSG(whole.code == 0, whole.said);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(reimport_score_check, int argc, char** argv) {
    if (argc != 3) return 2;
    QCoreApplication app(argc, argv);
    g_exe = QString::fromUtf8(argv[1]);
    const fs::path dir = mg::pathFromUtf8(argv[2]) / std::to_string(QCoreApplication::applicationPid());  // this run's own folder
    fs::create_directories(dir);
    const fs::path score = dir / "two-part.musicxml";
    std::ofstream(score, std::ios::binary) << kTwoPart;

    const fs::path plain = dir / "plain";
    CHECK_MSG(runWs({"create", q(plain), "--title", "Plain"}).code == 0, "create");
    const int before = versions(plain);
    CHECK_MSG(before >= 1, "the new song can't be read");
    const Run done = runWs({"reimport", q(plain), q(score)});
    CHECK_MSG(done.code == 0 && done.said.find("imported musicxml two-part.musicxml") != std::string::npos, done.said);
    if (storedOnce(plain, score, before) != 0) return 1;

    if (storedSongStays(dir, score) != 0) return 1;

    // The program is ended as soon as its version is seen. It may be quicker than this test: tried until one was ended.
    int ended = 0, tries = 0;
    for (; ended == 0 && tries < 200; ++tries) {  // on a busy computer a try succeeds about once in 10 to 20
        const fs::path song = dir / ("ended-" + std::to_string(tries));
        CHECK_MSG(runWs({"create", q(song), "--title", "Ended"}).code == 0, "create");
        const int first = versions(song);
        QProcess writer;
        writer.start(g_exe, {"reimport", q(song), q(score)});
        CHECK_MSG(writer.waitForStarted(30000), "start");
        const auto giveUp = std::chrono::steady_clock::now() + std::chrono::seconds(60);
        while (versions(song) != first + 1 && std::chrono::steady_clock::now() < giveUp) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        writer.kill();  // only the program that this test started
        CHECK_MSG(writer.waitForFinished(30000), "the program did not end");
        if (writer.exitStatus() == QProcess::CrashExit || writer.exitCode() != 0) ++ended;
        if (storedOnce(song, score, first) != 0) return 1;
    }
    CHECK_MSG(ended == 1, "no program could be ended after its write in " + std::to_string(tries) + " tries");
    std::printf("ended after the write in try %d: the version is there once\n", tries);
    std::error_code ec;
    fs::remove_all(dir, ec);
    std::printf("reimport_score_check: OK\n");
    return 0;
}
