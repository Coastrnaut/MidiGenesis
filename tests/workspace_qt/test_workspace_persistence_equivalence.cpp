// MG-2462: closing the studio normally and losing its process end in the same song. For each of the eight stages of MG-356 the child
// (tests/tools/workspace_e2e_child.cpp) lives the same song twice, on two files: one run ends with the normal close, one is killed.
// Both files are then opened the same way: scan, and the person's Recover where the scan asks for attention or a request is still
// marked as sent. Compared are the head's sequence and content hash, the notes, the undo and redo depth, and what waits (role,
// scope and status of every entry, never an id or a time). Opening sends nothing: the log of the stand-in requests keeps
// its lines. The notes are also read back from the file by tests/support/independent_notes.h and compared with what the
// child had acknowledged and with the notes written down here. Process kill only; no power cut is simulated or claimed.
#include "mg_test_main.h"
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <optional>
#include <string>
#include <vector>

#include "independent_notes.h"
#include "midigenesis/workspace/startup_recovery.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "persistence_fingerprint.h"

using namespace mg::ws;
using mg::test::NoteRow;

namespace {

const QStringList kStages{QStringLiteral("brief"),     QStringLiteral("intent"),   QStringLiteral("dispatched"), QStringLiteral("receipt"),
                          QStringLiteral("candidate"), QStringLiteral("approved"), QStringLiteral("undone"),     QStringLiteral("edited")};

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

int requestLines(const QString& db) {
    QFile f(db + QStringLiteral(".requests.log"));
    return f.open(QIODevice::ReadOnly) ? static_cast<int>(f.readAll().count('\n')) : 0;
}

QString text(const std::vector<NoteRow>& rows) {
    QStringList out;
    for (const auto& r : rows) {
        QStringList fields;
        for (const qint64 v : r) fields << QString::number(v);
        out << QStringLiteral("(") + fields.join(QLatin1Char(' ')) + QStringLiteral(")");
    }
    return QString::number(rows.size()) + QStringLiteral(" notes ") + out.join(QLatin1Char(' '));
}

enum class Ending { Closed, Killed };

// One life of the song in the child, up to `stage`. `notes` stays empty when the child did not report or did not end as asked.
struct Life {
    Ending ending = Ending::Closed;
    QString file;
    std::optional<std::vector<NoteRow>> notes;  // acknowledged by the child
};

Life live(const QTemporaryDir& dir, const QString& stage, Ending ending) {
    Life out{ending, dir.filePath(stage + (ending == Ending::Closed ? QStringLiteral("-closed.db") : QStringLiteral("-killed.db"))), std::nullopt};
    QProcess child;
    child.setProgram(QStringLiteral(MG_E2E_CHILD));
    child.setArguments({QStringLiteral(MG_E2E_CHILD_PROGRAM), out.file, stage,
                        ending == Ending::Closed ? QStringLiteral("close") : QStringLiteral("kill")});
    child.start();
    if (!child.waitForStarted(30000)) return out;
    QByteArray said;
    const QByteArray ready = "READY " + stage.toUtf8() + " ";
    const auto isReady = [&] { return said.contains(ready) && said.indexOf('\n', said.indexOf(ready)) >= 0; };
    while (!isReady() && child.waitForReadyRead(60000)) said += child.readAllStandardOutput();
    if (ending == Ending::Killed) child.kill();  // TerminateProcess
    // A child that ended while its output was read is not waited for: Qt answers false then.
    const bool ended = child.state() == QProcess::NotRunning || child.waitForFinished(60000);
    said += child.readAllStandardOutput();
    const bool asAsked = ending == Ending::Killed || (child.exitStatus() == QProcess::NormalExit && child.exitCode() == 0);
    if (!isReady() || !ended || !asAsked) {
        qWarning() << "the child did not report or did not end as asked:" << stage << said << child.readAllStandardError();
        return out;
    }
    for (const QByteArray& line : said.split('\n')) {
        if (!line.startsWith("NOTES ")) continue;
        const QJsonDocument rows = QJsonDocument::fromJson(line.mid(6).trimmed());
        if (!rows.isArray()) return out;
        out.notes.emplace();
        for (const auto& r : rows.array()) {
            const QJsonArray a = r.toArray();
            out.notes->push_back({a[0].toInteger(-1), a[1].toInteger(-1), a[2].toInteger(-1), a[3].toInteger(-1), a[4].toInteger(-1),
                                  a[5].toInteger(-1), a[6].toBool() ? 1 : 0});
        }
        std::sort(out.notes->begin(), out.notes->end());
    }
    return out;
}

// What the person finds after opening the song again.
struct Reopened {
    Ending ending = Ending::Closed;
    std::uint64_t sequence = 0;
    std::string contentHash;
    std::vector<NoteRow> notes;
    std::size_t undoDepth = 0, redoDepth = 0;
    std::vector<std::string> queues;
};

std::optional<Reopened> reopen(const Life& life) {
    const auto failed = [](const mg::Error& e) {
        qWarning("reopen: %s: %s", e.code.c_str(), e.message.c_str());
        return std::nullopt;
    };
    Reopened out;
    out.ending = life.ending;
    {
        auto store = SqliteWorkspaceStore::open(u8(life.file));
        if (!store.ok()) return failed(store.error());
        auto svc = WorkspaceService::open(*store.value());
        if (!svc.ok()) return failed(svc.error());
        auto scan = scanRecovery(svc.value());
        if (!scan.ok()) return failed(scan.error());
        bool stillSent = false;
        {
            auto rd = store.value()->read();
            if (!rd.ok()) return failed(rd.error());
            auto attempts = rd.value()->attempts(std::nullopt, 1000);
            if (!attempts.ok()) return failed(attempts.error());
            for (const auto& a : attempts.value()) stillSent = stillSent || a.state == DispatchState::Dispatched;
        }
        if (scan->needsAttention() || stillSent) {
            RequestJournal journal(*store.value());
            if (auto r = recoverSession(svc.value(), journal); !r.ok()) return failed(r.error());
        }
        auto head = svc->snapshot("main");
        if (!head.ok()) return failed(head.error());
        out.sequence = head->token.sequence;
        out.contentHash = head->revision.envelopeHash;
        auto undo = svc->undoState("main");
        if (!undo.ok()) return failed(undo.error());
        out.undoDepth = undo->undoDepth;
        out.redoDepth = undo->redoDepth;
        auto queues = mg::test::pendingQueues(*store.value());
        if (!queues.ok()) return failed(queues.error());
        out.queues = std::move(queues).take();
    }
    const auto stored = mg::test::readStoredNotes(life.file);
    if (!stored) return std::nullopt;
    out.notes = stored->rows;
    return out;
}

// Empty when both files hold the same song; otherwise what differs.
QString difference(const Reopened& a, const Reopened& b) {
    if (a.ending == b.ending) return QStringLiteral("inadequate: one ending only");
    if (a.sequence != b.sequence) return QStringLiteral("head sequence: %1 and %2").arg(a.sequence).arg(b.sequence);
    if (a.contentHash != b.contentHash) return QStringLiteral("head content");
    if (a.notes != b.notes) return QStringLiteral("notes: ") + text(a.notes) + QStringLiteral(" and ") + text(b.notes);
    if (a.undoDepth != b.undoDepth || a.redoDepth != b.redoDepth) return QStringLiteral("undo or redo depth");
    if (a.queues != b.queues) {
        std::string all = "queues:";
        for (const auto* q : {&a.queues, &b.queues}) {
            all += " [";
            for (const auto& line : *q) all += line + "; ";
            all += "]";
        }
        return QString::fromStdString(all);
    }
    return {};
}

// The role and scope of the task that the child runs, the first of the program's own plan, written down here.
const std::string kFormTask = R"(form_specialist {"key":"form@song","kind":"form","queue":0,"region":{"song":true},"schema":"mg.task.plan/1"})";

// The child's song at `stage`, written down here: (start, duration, pitch, velocity), one track.
std::vector<std::array<qint64, 4>> expectedNotes(const QString& stage) {
    const qint64 shift = stage == QStringLiteral("edited") ? 2 : 0;
    std::vector<std::array<qint64, 4>> out;
    for (qint64 bar = 0; bar < 4; ++bar) out.push_back({bar * 1920, 480, 60 + shift + bar, 90});
    if (stage == QStringLiteral("approved")) out.insert(out.begin() + 2, {1920 + 960, 240, 67, 90});
    return out;
}

}  // namespace

class TestWorkspacePersistenceEquivalence : public QObject {
    Q_OBJECT

private slots:
    void closedAndKilledAreEqual_data() {
        QTest::addColumn<QString>("stage");
        for (const auto& s : kStages) QTest::newRow(qPrintable(s)) << s;
    }
    void closedAndKilledAreEqual() {
        QFETCH(QString, stage);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const Life closed = live(dir, stage, Ending::Closed), killed = live(dir, stage, Ending::Killed);
        QVERIFY2(closed.notes && killed.notes, "the child did not report");
        const int sent = requestLines(closed.file);
        QCOMPARE(sent, kStages.indexOf(stage) >= kStages.indexOf(QStringLiteral("dispatched")) ? 1 : 0);
        QCOMPARE(requestLines(killed.file), sent);
        const auto a = reopen(closed), b = reopen(killed);
        QVERIFY(a && b);
        const QString differs = difference(*a, *b);
        QVERIFY2(differs.isEmpty(), qPrintable(differs));
        QCOMPARE(requestLines(closed.file), sent);
        QCOMPARE(requestLines(killed.file), sent);
        if (stage == QStringLiteral("dispatched"))
            for (const auto* r : {&*a, &*b}) {
                std::vector<std::string> requests;
                for (const auto& line : r->queues)
                    if (line.rfind("request ", 0) == 0) requests.push_back(line);
                QCOMPARE(requests, std::vector<std::string>{"request " + kFormTask + " unknown: retry abandon"});
            }
        if (stage == QStringLiteral("receipt")) QCOMPARE(b->queues.front(), "proposal " + kFormTask + " pending");
    }

    void comparisonNoticesDifferences() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const Life closed = live(dir, QStringLiteral("receipt"), Ending::Closed), killed = live(dir, QStringLiteral("receipt"), Ending::Killed);
        QVERIFY(closed.notes && killed.notes);
        const auto a = reopen(closed), b = reopen(killed);
        QVERIFY(a && b);
        QCOMPARE(difference(*a, *b), QString());
        // A waiting proposal is gone from one of the files.
        {
            auto store = SqliteWorkspaceStore::open(u8(killed.file));
            QVERIFY(store.ok());
            auto rd = store.value()->read();
            QVERIFY(rd.ok());
            auto pending = rd.value()->proposals(ProposalStatus::Pending, 10);
            QVERIFY(pending.ok() && pending->size() == 1);
            const ProposalId id = pending->front().id;
            rd.value().reset();
            auto tx = store.value()->write();
            QVERIFY(tx.ok());
            QVERIFY(tx.value()->setProposalStatus(id, ProposalStatus::Pending, ProposalStatus::Rejected, utcNow()).ok());
            QVERIFY(tx.value()->commit().ok());
        }
        const auto less = reopen(killed);
        QVERIFY(less);
        QVERIFY2(difference(*a, *less).startsWith(QStringLiteral("queues:")), qPrintable(difference(*a, *less)));
    }

    void notesReadBackFromTheFile_data() { closedAndKilledAreEqual_data(); }
    void notesReadBackFromTheFile() {
        QFETCH(QString, stage);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        for (const Ending ending : {Ending::Closed, Ending::Killed}) {
            const Life life = live(dir, stage, ending);
            QVERIFY2(life.notes.has_value(), "the child did not report");
            const auto after = reopen(life);
            QVERIFY(after);
            QVERIFY2(after->notes == *life.notes, qPrintable(text(after->notes) + QStringLiteral(" but acknowledged ") + text(*life.notes)));
            std::vector<std::array<qint64, 4>> plain;
            for (const auto& r : after->notes) {
                plain.push_back({r[1], r[2], r[3], r[4]});
                QVERIFY(r[0] > 0 && r[5] > 0 && r[6] == 0);
            }
            QVERIFY2(plain == expectedNotes(stage), qPrintable(text(after->notes)));
        }
    }

    // One pitch changed in the stored song, under the same head id and the same content name.
    void readerNoticesOneChangedNote() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const Life life = live(dir, QStringLiteral("receipt"), Ending::Closed);
        QVERIFY(life.notes.has_value());
        const auto before = mg::test::readStoredNotes(life.file);
        QVERIFY(before && before->rows == *life.notes);
        const NoteRow last = before->rows.back();
        const QByteArray was = QByteArrayLiteral("[") + QByteArray::number(last[5]) + ',' + QByteArray::number(last[1]) + ',' +
                               QByteArray::number(last[2]) + ',' + QByteArray::number(last[3]) + ',';
        QByteArray changed = before->score, now = was;
        now.replace(',' + QByteArray::number(last[3]) + ',', ',' + QByteArray::number(last[3] + 1) + ',');
        QCOMPARE(changed.count(was), 1);
        changed.replace(was, now);
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg2462_change"));
            db.setDatabaseName(life.file);
            QVERIFY(db.open());
            QSqlQuery q(db);
            q.prepare(QStringLiteral("UPDATE blobs SET data = ? WHERE hash = ?"));
            q.addBindValue(changed);
            q.addBindValue(before->scoreHash);
            const bool updated = q.exec();
            q.finish();
            db.close();
            QVERIFY(updated);
        }
        QSqlDatabase::removeDatabase(QStringLiteral("mg2462_change"));
        const auto after = mg::test::readStoredNotes(life.file);
        QVERIFY(after);
        QCOMPARE(after->head, before->head);
        QCOMPARE(after->scoreHash, before->scoreHash);
        QVERIFY(after->rows != *life.notes);
        QCOMPARE(after->rows.size(), life.notes->size());
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_persistence_equivalence, TestWorkspacePersistenceEquivalence)
#include "test_workspace_persistence_equivalence.moc"
