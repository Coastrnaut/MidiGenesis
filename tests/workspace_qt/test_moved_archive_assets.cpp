// MG-1639 backlog.cap_0229.ac04_moved_archive_opens_offline: a portable archive moved to another folder (with a space and
// a non-ASCII letter) after the source folder is deleted imports into a new song folder that opens on its own, with
// every linked asset present and its licence; nothing stored names the old folder or the assets' source paths. Then a
// deleted asset is listed missing, an edited one changed, a folder without a listing has none, and an unreadable listing
// is reported. Real SQLite files; nothing is sent anywhere.
#include "mg_test_main.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>
#include <string>

#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

bool writeFile(const QString& path, const QByteArray& bytes, bool append = false) {
    QFile f(path);
    if (!f.open(append ? QIODevice::Append : QIODevice::WriteOnly)) return false;
    return f.write(bytes) == bytes.size();
}

const ImportedAsset* find(const ImportedAssetList& l, const std::string& name) {
    for (const auto& a : l.assets)
        if (a.name == name) return &a;
    return nullptr;
}

}  // namespace

class TestMovedArchiveAssets : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;

private slots:
    void movedArchiveOpensWithEveryAsset() {
        QVERIFY(tmp_.isValid());
        const QString a = tmp_.filePath(QStringLiteral("A")), b = tmp_.filePath(QString::fromUtf8("B d\xC3\xA9j\xC3\xA0")), c = tmp_.filePath(QStringLiteral("C"));
        QVERIFY(QDir().mkpath(a + QStringLiteral("/song")) && QDir().mkpath(b) && QDir().mkpath(c));
        const QString render = a + QStringLiteral("/render.wav"), notes = a + QStringLiteral("/notes.txt");
        QVERIFY(writeFile(render, QByteArray(4000, 'w')) && writeFile(notes, QByteArray("bass enters at bar 9\n")));
        const QString archiveA = a + QStringLiteral("/song.mgarchive");
        std::string headHash;
        {
            auto store = SqliteWorkspaceStore::open(u8(a + QStringLiteral("/song/song.db")));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "Moved song");
            QVERIFY(svc.ok());
            for (int i = 0; i < 3; ++i) {
                auto head = svc->snapshot("main");
                QVERIFY(head.ok());
                mg::Composition score = head->envelope.score;
                mg::Track t;
                t.id = score.allocateId();
                t.name = "Part " + std::to_string(i);
                mg::Note n;
                n.id = score.allocateId();
                n.duration = 480;
                n.pitch = 48 + i;
                t.notes.push_back(n);
                score.tracks.push_back(t);
                ChangeRequest r;
                r.branch = "main";
                r.baseToken = head->token.str();
                r.proposed = envelopeFromScore(score).value();
                r.reason = "part " + std::to_string(i);
                QVERIFY(svc->commit(r, Actor::user()).ok());
            }
            headHash = svc->snapshot("main").value().revision.scoreHash;
            ArchiveRequest req;
            req.target = u8(archiveA);
            req.assets = {{"render.wav", "Rendered by me from this song.", u8(render)}, {"notes.txt", "My own notes.", u8(notes)}};
            auto r = exportArchive(*store.value(), req, sqliteStoreOpener());
            QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
            QVERIFY(store.value()->checkpointJournal(JournalCheckpointMode::Truncate).ok());
        }
        const QString moved = b + QStringLiteral("/Moved song.mgarchive");
        QVERIFY(QFile::copy(archiveA, moved));
        QVERIFY(QDir(a).removeRecursively());
        QVERIFY(!QFileInfo::exists(a));

        const QString received = c + QStringLiteral("/received");
        auto imported = importArchiveAsNewWorkspace(u8(moved), u8(received), "song.db", sqliteStoreOpener());
        QVERIFY2(imported.ok(), imported.ok() ? "" : (imported.error().code + ": " + imported.error().message).c_str());
        auto list = listImportedAssets(u8(received));
        QVERIFY(list.ok());
        QVERIFY(list->listing && !list->unreadable);
        QCOMPARE(list->assets.size(), std::size_t(2));
        const ImportedAsset* r1 = find(list.value(), "render.wav");
        const ImportedAsset* r2 = find(list.value(), "notes.txt");
        QVERIFY(r1 && r2);
        QCOMPARE(r1->state, ImportedAssetState::Present);
        QCOMPARE(r2->state, ImportedAssetState::Present);
        QCOMPARE(r1->licence, std::string("Rendered by me from this song."));
        QCOMPARE(r2->licence, std::string("My own notes."));

        // No stored byte names the deleted folder or the assets' source paths (either slash spelling).
        const QStringList forbidden = {a, QDir::toNativeSeparators(a), render, QDir::toNativeSeparators(render), notes, QDir::toNativeSeparators(notes)};
        QDirIterator it(received, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
        int files = 0;
        while (it.hasNext()) {
            const QString f = it.next();
            QFile in(f);
            QVERIFY(in.open(QIODevice::ReadOnly));
            const QByteArray bytes = in.readAll();
            ++files;
            for (const QString& p : forbidden) QVERIFY2(!bytes.contains(p.toUtf8()), qPrintable(f + " names " + p));
        }
        QVERIFY(files >= 3);
        {
            auto store = SqliteWorkspaceStore::open(u8(received + QStringLiteral("/song.db")));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::open(*store.value());
            QVERIFY(svc.ok());
            QCOMPARE(svc->snapshot("main").value().revision.scoreHash, headHash);
        }

        // A deleted asset is missing, an edited one changed.
        QVERIFY(QFile::remove(received + QStringLiteral("/assets/render.wav")));
        QVERIFY(writeFile(received + QStringLiteral("/assets/notes.txt"), QByteArray("!"), true));
        auto after = listImportedAssets(u8(received));
        QVERIFY(after.ok());
        QCOMPARE(find(after.value(), "render.wav")->state, ImportedAssetState::Missing);
        QCOMPARE(find(after.value(), "notes.txt")->state, ImportedAssetState::Changed);
        QCOMPARE(std::string(importedAssetStateName(ImportedAssetState::Missing)), std::string("missing"));

        // No listing: none; an unreadable listing: reported, nothing listed.
        const QString bare = tmp_.filePath(QStringLiteral("bare"));
        QVERIFY(QDir().mkpath(bare));
        auto none = listImportedAssets(u8(bare));
        QVERIFY(none.ok() && !none->listing && none->assets.empty());
        QVERIFY(QDir().mkpath(bare + QStringLiteral("/assets")));
        QVERIFY(writeFile(bare + QStringLiteral("/assets/LICENCES.json"), QByteArray("{\"x\":1}")));
        auto bad = listImportedAssets(u8(bare));
        QVERIFY(bad.ok() && bad->listing && bad->unreadable && bad->assets.empty());
        QVERIFY(!listImportedAssets(u8(tmp_.filePath(QStringLiteral("no-such-folder")))).ok());
    }
};

MG_QTEST_GUILESS_MAIN(test_moved_archive_assets, TestMovedArchiveAssets)
#include "test_moved_archive_assets.moc"
