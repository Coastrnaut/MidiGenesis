// MG-4859: the commands and a song file that another program (a virus scanner, a sync program) holds, or that is only
// online. validate, health, info and a writing command wait for it; held for longer they refuse with the cause in words,
// never with "damaged" or the advice to restore a backup, and the song stays byte for byte as it was. `album export` waits
// for the folder it replaces. In process through the command line's entry.
#include "mg_test_main.h"
#include <QByteArray>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <chrono>
#include <sstream>
#include <string>
#include <vector>

#include "held_file.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "ws_cli.h"

using namespace mg;
using mg::test::HeldFile;
using mg::test::Shares;
using Command = std::vector<std::string>;

namespace {
struct Out {
    int code = -1;
    std::string all;
};
Out runWs(const std::vector<std::string>& args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = wscli::run(args, o, e, in);
    r.all = o.str() + e.str();
    return r;
}
bool has(const Out& r, const char* part) { return r.all.find(part) != std::string::npos; }
bool blamesTheSong(const Out& r) { return has(r, "damaged") || has(r, "restore") || has(r, "problem"); }

QString dbOf(const QString& song) { return QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)); }
QByteArray bytesOf(const QString& file) {
    QFile f(file);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
std::filesystem::path pathOf(const QString& file) { return pathFromUtf8(file.toStdString()); }

const char* kAlbum = R"({"schema": "mg.album/1", "title": "Held album", "concept": "one track",
 "bible": {"motifs": [], "harmonic_signature": "i-iv-V-i", "palette": [], "tempo_band": {"min": 60, "max": 140}, "keys": ["A minor"]},
 "tracks": [{"id": "one", "title": "Trio study", "key": "A minor", "tempo": 100, "energy": 0.5, "slot": "unassigned"}]})";

const char* kTrio = R"(MGL 1
COMPOSITION "Trio study"
TEMPO 100
KEY A_MINOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { i | iv | V | i }
TRACK DRUMS { ROLE drums; ENGINE drums_rock }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER A1..A2 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";
}  // namespace

class TestMg4859HeldSong : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
    QString song_;
    std::string dir_;

private slots:
    void initTestCase() {
        song_ = tmp_.filePath("song");
        dir_ = song_.toStdString();
        QCOMPARE(runWs({"create", dir_, "--title", "Held"}).code, 0);
        if (!mg::test::kHoldsBlock) QSKIP("only on Windows can a program keep a file for itself");
    }
    void cleanup() { platform::setOnlineOnlyForTest({}); }

    // Longer than the database engine's own tries (about 1.4 s), shorter than the wait.
    void heldForAMoment() {
        for (const Command& args : {Command{"validate", dir_}, {"health", dir_}, {"info", dir_}, {"backup", dir_}, {"studio", "info", "--project", dir_}}) {
            const HeldFile held(pathOf(dbOf(song_)), Shares::Nothing, std::chrono::milliseconds(3000));
            QVERIFY(held.held());
            const Out r = runWs(args);
            QVERIFY2(r.code == 0, (args.front() + ": " + r.all).c_str());
        }
    }

    void heldForLonger() {
        const QByteArray before = bytesOf(dbOf(song_));
        for (const Command& args : {Command{"validate", dir_}, {"validate", dir_, "--json"}, {"health", dir_}, {"health", dir_, "--json"}, {"info", dir_},
                                    {"backup", dir_}, {"studio", "info", "--project", dir_}}) {
            const HeldFile held(pathOf(dbOf(song_)), Shares::Nothing, std::chrono::seconds(60));
            QVERIFY(held.held());
            const Out r = runWs(args);
            const std::string what = args.front() + ": exit " + std::to_string(r.code) + ": " + r.all;
            QVERIFY2(r.code == 7, what.c_str());
            QVERIFY2(has(r, "ws.open.held") && has(r, "Another program") && has(r, "Nothing was changed"), what.c_str());
            QVERIFY2(!blamesTheSong(r), what.c_str());
        }
        QCOMPARE(bytesOf(dbOf(song_)), before);
    }

    // The other program lets others read: looking at the song works, and a writing command names the hold.
    void heldAgainstWriting() {
        const HeldFile held(pathOf(dbOf(song_)), Shares::Read, std::chrono::seconds(60));
        QVERIFY(held.held());
        const Out look = runWs({"validate", dir_});
        QVERIFY2(look.code == 0, look.all.c_str());
        const Out write = runWs({"backup", dir_});
        QVERIFY2(write.code == 7 && has(write, "ws.open.held") && !blamesTheSong(write), write.all.c_str());
    }

    void onlyOnline() {
        platform::setOnlineOnlyForTest(pathOf(dbOf(song_)));
        for (const std::string command : {"validate", "health"}) {
            const HeldFile held(pathOf(dbOf(song_)), Shares::Nothing, std::chrono::seconds(60));  // the content can't be fetched
            QVERIFY(held.held());
            QElapsedTimer clock;
            clock.start();
            const Out r = runWs({command, dir_});
            const std::string what = command + ": exit " + std::to_string(r.code) + ": " + r.all;
            QVERIFY2(r.code == 3 && has(r, "ws.open.online_only") && has(r, "Connect to the internet"), what.c_str());
            QVERIFY2(!blamesTheSong(r), what.c_str());
            QVERIFY2(clock.elapsed() < 4500, "waiting does not bring the internet back");
        }
    }

    // `album export --overwrite` sets the old folder aside while a scanner reads a file in it.
    void albumExportWaits() {
        const std::string dir = tmp_.filePath("album").toStdString(), out = tmp_.filePath("exported").toStdString();
        QCOMPARE(runWs({"create", dir, "--title", "Held album"}).code, 0);
        const auto write = [&](const char* name, const char* text) {
            QFile f(tmp_.filePath(name));
            return f.open(QIODevice::WriteOnly) && f.write(text) > 0 ? f.fileName().toStdString() : std::string();
        };
        const Out set = runWs({"album", "set", dir, "--file", write("album.json", kAlbum), "--json"});
        QVERIFY2(set.code == 0, set.all.c_str());
        const auto answer = Json::parse(set.all);
        QVERIFY2(answer.ok(), set.all.c_str());
        const Out add = runWs({"album", "add-track", dir, "--mgl", write("trio.mgl", kTrio), "--id", "one", "--base",
                               answer.value()["revision"]["token"].asString()});
        QVERIFY2(add.code == 0, add.all.c_str());
        const Out first = runWs({"album", "export", dir, "--out", out});
        QVERIFY2(first.code == 0, first.all.c_str());
        QDirIterator files(QString::fromStdString(out), QDir::Files, QDirIterator::Subdirectories);
        QVERIFY(files.hasNext());
        const HeldFile held(pathOf(files.next()), Shares::Everything, std::chrono::milliseconds(1500));
        QVERIFY(held.held());
        const Out again = runWs({"album", "export", dir, "--out", out, "--overwrite"});
        QVERIFY2(again.code == 0, again.all.c_str());
        QVERIFY(!QDir(QString::fromStdString(out)).isEmpty());
        QCOMPARE(QDir(tmp_.path()).entryList({"exported?*"}, QDir::AllEntries | QDir::Hidden).size(), 0);  // nothing set aside is left
    }
};

MG_QTEST_GUILESS_MAIN(mg4859_held_song, TestMg4859HeldSong)
#include "test_mg4859_held_song.moc"
