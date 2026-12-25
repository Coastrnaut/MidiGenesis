// MG-1310 backlog.cap_0024.ac01_erased_words_absent_db_wal: after "Delete words" in the history panel and a close, the
// song's database file and its write-ahead log hold the deleted request's words only inside the song's stored drafts.
// A plain byte search of the files is compared with the draft copies the song itself holds (contracts/byte-scan.md):
//   delete case    A deleted through the panel with the confirmation accepted: copies of A in the files == draft copies of
//                  A (at least 1); A's history row holds no words and is marked erased; B is kept and can be reused;
//   cancel case    the confirmation declined: A's history row keeps its words;
//   no-draft case  A recorded without a draft and deleted: 0 copies;
//   PF-1           a planted UI-only delete (the entry only filtered from the panel) must be reported by the checker;
//   PF-2           a planted delete without the zero overwrite and with secure_delete off: its copy count is printed
//                  (sensitivity report, not a pass condition).
// Offscreen, temporary folders only; no network, provider or spend. No product behaviour is changed.
#include "mg_test_main.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QVariant>

#include <cstdio>
#include <memory>
#include <string>

#include "brief_panel.h"
#include "document.h"
#include "midigenesis/composer/prompt_history.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "prompt_history_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
int g_failures = 0;
#define EXPECT(cond, what)                                                                     \
    do {                                                                                       \
        if (!(cond)) {                                                                         \
            ++g_failures;                                                                      \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                      \
    } while (0)

const QByteArray kA = "Quokka theremin nocturne 7741 over glass";
const QByteArray kB = "Second idea with bright brass and strings";

int count(const QByteArray& bytes, const QByteArray& word) {
    int n = 0;
    for (qsizetype at = bytes.indexOf(word); at >= 0; at = bytes.indexOf(word, at + word.size())) ++n;
    return n;
}
QString dbFile(const QString& song) { return QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)); }
// files(song): the database file and its write-ahead log when present, read after close.
int countFiles(const QString& song, const QByteArray& word) {
    int n = 0;
    for (const QString& f : {dbFile(song), dbFile(song) + "-wal"}) {
        QFile file(f);
        if (file.exists() && file.open(QIODevice::ReadOnly)) n += count(file.readAll(), word);
    }
    return n;
}
int g_connection = 0;
template <class F>
void withDb(const QString& path, bool readOnly, F&& f) {
    const QString name = QStringLiteral("mg1310_%1").arg(++g_connection);
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(path);
        if (readOnly) db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (db.open()) f(db);
        else EXPECT(false, "open " + path.toStdString());
        db.close();
    }
    QSqlDatabase::removeDatabase(name);
}
// expected(song, A): the copies of A inside the song's stored drafts (blobs of kind 'draft').
int expected(const QString& song, const QByteArray& word) {
    int n = 0;
    withDb(dbFile(song), true, [&](QSqlDatabase& db) {
        QSqlQuery q(db);
        EXPECT(q.exec(QStringLiteral("SELECT data FROM blobs WHERE kind = 'draft'")), "read the drafts");
        while (q.next()) n += count(q.value(0).toByteArray(), word);
    });
    return n;
}
struct Row {
    bool found = false;
    QByteArray text, brief;
    bool erased = false;
};
Row rowOf(const QString& song, qint64 seq) {
    Row r;
    withDb(dbFile(song), true, [&](QSqlDatabase& db) {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("SELECT prompt_text, brief_json, erased_at FROM prompt_history WHERE seq = ?"));
        q.addBindValue(seq);
        if (q.exec() && q.next()) {
            r.found = true;
            r.text = q.value(0).toByteArray();
            r.brief = q.value(1).toByteArray();
            r.erased = !q.value(2).isNull();
        }
    });
    return r;
}
composer::SongBrief briefOf(const QByteArray& words) {
    composer::SongBrief b;
    b.prompt = words.toStdString();
    b.genre = "synthwave";
    return b;
}
// Plans A then B through the brief panel; returns their history seqs.
bool planBoth(StudioDocument& doc, BriefPanel& brief, qint64& seqA, qint64& seqB) {
    brief.setBrief(briefOf(kA));
    if (!brief.planSong()) return false;
    brief.setBrief(briefOf(kB));
    if (!brief.planSong()) return false;
    auto list = composer::listPrompts(*doc.workspaceService());
    if (!list.ok() || list.value().size() != 2) return false;
    seqB = list.value()[0].seq;  // newest first
    seqA = list.value()[1].seq;
    return true;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg1310_erase_bytes, int argc, char** argv) {
    QApplication app(argc, argv);
    QTemporaryDir root;
    EXPECT(root.isValid(), "temporary folder");

    // ---- delete case ----
    const QString song = root.filePath("delete.mgworkspace");
    qint64 seqA = 0, seqB = 0;
    {
        StudioDocument doc;
        EXPECT(doc.attachWorkspace(song, "Erase").ok(), "attach the delete song");
        BriefPanel brief(&doc);
        EXPECT(planBoth(doc, brief, seqA, seqB), "plan A and B through the brief panel");
        PromptHistoryPanel panel(&doc, &brief);
        panel.setConfirmHook([] { return true; });
        EXPECT(panel.selectSeq(seqA), "select A");
        EXPECT(panel.eraseSelected(), "Delete words on A, confirmed");
    }  // the song is closed
    const int filesA = countFiles(song, kA), draftsA = expected(song, kA);
    std::printf("delete case: copies of A in the files=%d, draft copies of A=%d, copies of B=%d\n", filesA, draftsA, countFiles(song, kB));
    EXPECT(draftsA >= 1, "A's draft copy is listed by the song");
    EXPECT(filesA == draftsA, "copies of A in the files equal the draft copies (FR-001, FR-002, SC-001)");
    EXPECT(countFiles(song, kB) >= 1, "B is still in the files (SC-002)");
    const Row a = rowOf(song, seqA), b = rowOf(song, seqB);
    EXPECT(a.found && a.erased && a.text.isEmpty() && a.brief.isEmpty(), "A's history row holds no words and is marked erased");
    EXPECT(b.found && !b.erased && b.text.contains(kB), "B's history row keeps its words (FR-003)");
    {
        StudioDocument doc;
        EXPECT(doc.attachWorkspace(song, "Erase").ok(), "reopen the delete song");
        auto reused = composer::reusePrompt(*doc.workspaceService(), seqB);
        EXPECT(reused.ok() && reused.value().prompt == kB.toStdString(), "B can be reused after reopening (SC-002)");
    }

    // ---- cancel case (FR-004) ----
    const QString kept = root.filePath("cancel.mgworkspace");
    qint64 keptA = 0, keptB = 0;
    {
        StudioDocument doc;
        EXPECT(doc.attachWorkspace(kept, "Cancel").ok(), "attach the cancel song");
        BriefPanel brief(&doc);
        EXPECT(planBoth(doc, brief, keptA, keptB), "plan A and B (cancel song)");
        PromptHistoryPanel panel(&doc, &brief);
        panel.setConfirmHook([] { return false; });
        EXPECT(panel.selectSeq(keptA), "select A (cancel song)");
        EXPECT(!panel.eraseSelected(), "Delete words declined");
    }
    const Row ka = rowOf(kept, keptA);
    EXPECT(ka.found && !ka.erased && ka.text.contains(kA), "a declined delete leaves A's words in place");

    // ---- no-draft case (SC-004) ----
    const QString bare = root.filePath("nodraft.mgworkspace");
    {
        StudioDocument doc;
        EXPECT(doc.attachWorkspace(bare, "No draft").ok(), "attach the no-draft song");
        auto seq = composer::recordPrompt(*doc.workspaceService(), doc.bridge()->branch(), briefOf(kA), "plan");
        EXPECT(seq.ok(), "record A without a draft");
        BriefPanel brief(&doc);
        PromptHistoryPanel panel(&doc, &brief);
        panel.setConfirmHook([] { return true; });
        EXPECT(seq.ok() && panel.selectSeq(seq.value()), "select A (no-draft song)");
        EXPECT(panel.eraseSelected(), "Delete words (no-draft song)");
    }
    const int bareDrafts = expected(bare, kA), bareFiles = countFiles(bare, kA);
    std::printf("no-draft case: copies of A in the files=%d, draft copies=%d\n", bareFiles, bareDrafts);
    EXPECT(bareDrafts == 0 && bareFiles == 0, "a request without a draft leaves 0 copies of A");

    // ---- PF-1: a UI-only delete (the entry only filtered from the panel) must be caught by the checker ----
    const QString hidden = root.filePath("pf1.mgworkspace");
    {
        StudioDocument doc;
        EXPECT(doc.attachWorkspace(hidden, "PF-1").ok(), "attach the PF-1 song");
        BriefPanel brief(&doc);
        qint64 hA = 0, hB = 0;
        EXPECT(planBoth(doc, brief, hA, hB), "plan A and B (PF-1)");
        PromptHistoryPanel panel(&doc, &brief);
        panel.setQuery(QStringLiteral("brass"));  // A no longer shows; nothing is erased
        EXPECT(panel.listedCount() == 1, "PF-1 hides A from the panel");
    }
    const bool pf1Caught = countFiles(hidden, kA) > expected(hidden, kA);
    std::printf("PF-1 (UI-only delete): copies=%d drafts=%d caught=%s\n", countFiles(hidden, kA), expected(hidden, kA), pf1Caught ? "yes" : "no");
    EXPECT(pf1Caught, "the checker reports the planted UI-only delete (FR-005, SC-003)");

    // ---- PF-2: no zero overwrite and secure_delete off, on a copy of a closed song (reported only) ----
    const QString copy = root.filePath("pf2.mgworkspace");
    EXPECT(QDir().mkpath(copy) && QFile::copy(dbFile(kept), dbFile(copy)), "copy the closed cancel song");
    withDb(dbFile(copy), false, [&](QSqlDatabase& db) {
        QSqlQuery q(db);
        EXPECT(q.exec(QStringLiteral("PRAGMA secure_delete=OFF")), "secure_delete off on the copy");
        EXPECT(q.exec(QStringLiteral("UPDATE prompt_history SET prompt_text='', brief_json='' WHERE seq = %1").arg(keptA)), "plain clear on the copy");
    });
    std::printf("PF-2 (no zero overwrite, secure_delete off): copies of A=%d, draft copies=%d (sensitivity report, not a pass condition)\n",
                countFiles(copy, kA), expected(copy, kA));

    if (g_failures == 0) {
        std::printf("mg1310_erase_bytes: OK\n");
        return 0;
    }
    std::printf("mg1310_erase_bytes: FAIL %d\n", g_failures);
    return 1;
}
