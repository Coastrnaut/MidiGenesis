// MG-1309 backlog.cap_0023.ac01_record on real files in a temporary folder: a song opened inside a folder named "OneDrive" has
// sync_folder in its durability.verified record, without path or folder name; reopened unchanged it gets no further record; a
// read-only open reports it and writes nothing; copied to a local folder it gets one new record without it and the old one
// stays. The full path counts, also when the song was named by a relative one.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <string>
#include <vector>

#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {
using Warnings = std::vector<std::string>;
std::string utf8(const QString& s) { return s.toUtf8().toStdString(); }

// The payloads of the durability records, newest first.
std::vector<std::string> records(WorkspaceStore& store) {
    std::vector<std::string> out;
    auto reader = store.read();
    if (!reader.ok()) return out;
    auto events = reader.value()->events(1000);
    if (!events.ok()) return out;
    for (const auto& e : events.value())
        if (e.kind == kDurabilityEventKind) out.push_back(e.payload);
    return out;
}

QByteArray fileHash(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256) : QByteArray();
}

// A new song at `path` (as given to the store): its warnings and its only record.
void newSong(const std::string& path, Warnings& warnings, std::string& record) {
    auto store = SqliteWorkspaceStore::open(path);
    QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
    QVERIFY(WorkspaceService::create(*store.value(), "sync").ok());
    QCOMPARE(store.value()->durability().cls, DurabilityClass::Durable);
    warnings = store.value()->durability().warnings;
    const auto all = records(*store.value());
    QCOMPARE(all.size(), std::size_t(1));
    record = all[0];
}
}  // namespace

class TestSyncFolderRecord : public QObject {
    Q_OBJECT
private slots:
    void recordFollowsTheFolder() {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("OneDrive/song")) && QDir(dir.path()).mkpath(QStringLiteral("local/song")));
        const QString synced = dir.filePath(QStringLiteral("OneDrive/song/workspace.sqlite"));
        const QString local = dir.filePath(QStringLiteral("local/song/workspace.sqlite"));
        Warnings warnings;
        std::string first;
        newSong(utf8(synced), warnings, first);
        QCOMPARE(warnings, Warnings{"sync_folder"});
        QVERIFY2(first.find("\"warnings\":[\"sync_folder\"]") != std::string::npos, first.c_str());
        QVERIFY(first.find("OneDrive") == std::string::npos && first.find(utf8(QDir(dir.path()).dirName())) == std::string::npos);
        {
            auto store = SqliteWorkspaceStore::open(utf8(synced));  // reopened unchanged
            QVERIFY(store.ok());
            QCOMPARE(records(*store.value()).size(), std::size_t(1));
        }
        const QByteArray before = fileHash(synced);
        QVERIFY(!before.isEmpty());
        {
            SqliteOptions o;
            o.readOnly = true;
            auto store = SqliteWorkspaceStore::open(utf8(synced), o);
            QVERIFY(store.ok());
            QCOMPARE(store.value()->durability().cls, DurabilityClass::ReadOnly);
            QCOMPARE(store.value()->durability().warnings, Warnings{"sync_folder"});
        }
        QCOMPARE(fileHash(synced), before);
        QVERIFY(QFile::copy(synced, local));
        auto store = SqliteWorkspaceStore::open(utf8(local));
        QVERIFY(store.ok());
        QVERIFY(store.value()->durability().warnings.empty());
        const auto all = records(*store.value());
        QCOMPARE(all.size(), std::size_t(2));
        QVERIFY2(all[0].find("\"warnings\":[]") != std::string::npos, all[0].c_str());
        QCOMPARE(all[1], first);
    }

    void relativePathInsideASyncedFolder() {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("OneDrive/song")));
        const QString back = QDir::currentPath();
        QVERIFY(QDir::setCurrent(dir.filePath(QStringLiteral("OneDrive"))));
        Warnings warnings;
        std::string record;
        newSong("song/workspace.sqlite", warnings, record);
        QVERIFY(QDir::setCurrent(back));
        QCOMPARE(warnings, Warnings{"sync_folder"});
        QVERIFY(record.find("\"warnings\":[\"sync_folder\"]") != std::string::npos);
    }

    void lookAlikeFolderRecordsNothing() {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("My Dropbox notes/song")));
        Warnings warnings{"not set"};
        std::string record;
        newSong(utf8(dir.filePath(QStringLiteral("My Dropbox notes/song/workspace.sqlite"))), warnings, record);
        QVERIFY(warnings.empty());
        QVERIFY(record.find("\"warnings\":[]") != std::string::npos);
    }
};

MG_QTEST_GUILESS_MAIN(test_sync_folder_record, TestSyncFolderRecord)
#include "test_sync_folder_record.moc"
