// MG-4772: `midigenesis_ws album set --made-from TOKEN` on real song folders: an album file made from an older album is refused with the
// newest token too, and names what changed; the current one, one with the same content, and no argument are stored as before.
#include <sstream>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

// After album.h: Qt makes `slots` a macro, and an album report has a member of that name.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

using namespace mg;

namespace {
album::Album small(const std::string& title, int tracks) {
    album::Album a;
    a.title = title;
    a.albumConcept = "two short pieces";
    a.bible.keys = {"D major"};
    for (int i = 0; i < tracks; ++i) {
        album::Track t;
        t.id = i == 0 ? "intro" : "outro";
        t.title = i == 0 ? "Intro" : "Outro";
        t.key = "D major";
        a.tracks.push_back(t);
    }
    return a;
}

struct Folder {
    QTemporaryDir place;
    std::string dir = place.filePath("song").toStdString();
    int code = 0;
    std::string error;  // the code and message of the last refusal

    Folder() {
        QDir().mkpath(QString::fromStdString(dir));  // a song folder is a folder that is there (ws.lock.dir)
        auto opened = ws::openWorkspaceDirectory(dir, "test-mg4772");
        if (!opened.ok()) {
            error = "open: " + opened.error().code + ": " + opened.error().message;
            return;
        }
        auto made = ws::WorkspaceService::create(*opened.value().store, "Album");
        if (!made.ok()) error = "create: " + made.error().code + ": " + made.error().message;
    }
    // Stores `a`; the token of the new revision, empty when it was refused.
    std::string set(const album::Album& a, const std::string& base, const std::vector<std::string>& more = {}) {
        QFile file(place.filePath("album.json"));
        if (!file.open(QIODevice::WriteOnly)) return {};
        file.write(QByteArray::fromStdString(album::albumToJson(a).dump()));
        file.close();
        std::vector<std::string> args{"album", "set", dir, "--file", file.fileName().toStdString(), "--json"};
        if (!base.empty()) args.insert(args.end(), {"--base", base});
        args.insert(args.end(), more.begin(), more.end());
        const Json answer = run(args);
        return answer["revision"]["token"].asString();
    }
    std::size_t revisions() { return run({"album", "history", dir, "--json"})["revisions"].size(); }

private:
    Json run(const std::vector<std::string>& args) {
        std::ostringstream out, err;
        std::istringstream in;
        code = wscli::run(args, out, err, in);
        error = out.str() + err.str();
        const auto answer = Json::parse(out.str());
        return answer.ok() ? answer.value() : Json::object();
    }
};
bool has(const Folder& f, const std::string& part) { return f.error.find(part) != std::string::npos; }
}  // namespace

class TestMg4772WsAlbum : public QObject {
    Q_OBJECT
private slots:
    void olderAlbumIsRefused() {
        Folder f;
        QVERIFY2(f.error.empty(), f.error.c_str());
        const std::string first = f.set(small("Evening", 1), {});
        QVERIFY2(!first.empty(), f.error.c_str());
        const std::string second = f.set(small("Night", 2), first);
        QVERIFY2(!second.empty(), f.error.c_str());

        album::Album mine = small("Evening", 1);
        mine.albumConcept = "one short piece";
        QVERIFY(f.set(mine, second, {"--made-from", first}).empty());
        QCOMPARE(f.code, 7);
        const std::string said = f.error;
        QVERIFY2(has(f, "ws.album.stale") && has(f, "the album file was made on " + first + " and the album is now at " + second), said.c_str());
        QVERIFY2(has(f, "Nothing was changed. Changed since: title, track outro (added). Read the album again, make the change on it and name its version."),
                 said.c_str());
        QCOMPARE(f.revisions(), std::size_t(2));

        // A version that this album never had, and an old --base: refused; the old --base in the words of before.
        QVERIFY(f.set(mine, second, {"--made-from", "a9-" + std::string(64, '0')}).empty());
        QVERIFY2(has(f, "ws.album.token") && has(f, "is not a version of this album"), f.error.c_str());
        QVERIFY(f.set(mine, first, {"--made-from", first}).empty());
        const std::string withArgument = f.error;
        QVERIFY(f.set(mine, first).empty());
        QCOMPARE(QString::fromStdString(withArgument), QString::fromStdString(f.error));
        QCOMPARE(f.revisions(), std::size_t(2));

        album::Album again = small("Night", 2);
        again.albumConcept = mine.albumConcept;
        QVERIFY2(!f.set(again, second, {"--made-from", second}).empty(), f.error.c_str());
        QCOMPARE(f.revisions(), std::size_t(3));
    }
    void sameContentAndNoArgument() {
        Folder f;
        const std::string first = f.set(small("Evening", 1), {});
        const std::string second = f.set(small("Night", 2), first);
        const std::string back = f.set(small("Evening", 1), second);  // no argument: the older album is stored, as before
        QVERIFY2(!back.empty(), f.error.c_str());
        album::Album mine = small("Evening", 1);
        mine.albumConcept = "one short piece";
        QVERIFY2(!f.set(mine, back, {"--made-from", first}).empty(), f.error.c_str());
        QCOMPARE(f.revisions(), std::size_t(4));
    }
    void noAlbumYet() {
        Folder f;
        QVERIFY(f.set(small("Evening", 1), {}, {"--made-from", "a1-" + std::string(64, '0')}).empty());
        QVERIFY2(has(f, "ws.album.none"), f.error.c_str());
        QCOMPARE(f.revisions(), std::size_t(0));
    }
};

MG_QTEST_MAIN(test_mg4772_ws_album, TestMg4772WsAlbum)
#include "test_mg4772_ws_album.moc"
