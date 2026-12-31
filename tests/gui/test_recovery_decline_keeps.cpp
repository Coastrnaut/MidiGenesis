// MG-2278 (R8-005, extends MG-020): saying "not now" to recovery never loses unsaved work. The real dialogs of the studio
// window are answered from a timer (keys, the close button, a named button). Oracles: the recovery journal's bytes, and the
// hash of every file in the song workspace folder. Offscreen, scratch folders, no provider, nothing sent.
// - classic window: No, Escape and the close button keep the journal byte for byte, and the next start offers it again;
// - song workspace: Open read-only, Escape and the close button of "Recover song" write nothing in the folder, and the next
//   open asks again; an export of the stored song writes nothing there either;
// - only a confirmed Discard removes the journal; a confirmed Discard whose delete fails keeps it and says it is kept;
// - an answer given by code that removes the journal (as MG-020 declined) is seen by the same oracle.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QMessageBox>
#include <QPointer>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <map>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/startup_recovery.h"
#include "recovery_prompt.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}

Composition song(int offset) {
    Composition c;
    c.title = "Journal";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

QByteArray bytes(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return f.readAll();
}

// Leaves a journal behind, as a crashed session does (the window goes away without a clean close).
void crash(QTemporaryDir& d) {
    MainWindow w(opts(d));
    w.document()->setComposition(song(0), "work");
    QVERIFY(w.document()->autosave().ok());
}

// Every file under the folder (relative path -> SHA-256 of its bytes).
std::map<QString, QByteArray> folderHashes(const QString& dir) {
    std::map<QString, QByteArray> out;
    QDirIterator it(dir, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString p = it.next();
        out[QDir(dir).relativeFilePath(p)] = QCryptographicHash::hash(bytes(p), QCryptographicHash::Sha256);
    }
    return out;
}
QString describe(const std::map<QString, QByteArray>& a, const std::map<QString, QByteArray>& b) {
    QStringList diff;
    for (const auto& [k, v] : a)
        if (!b.count(k)) diff << "gone " + k;
        else if (b.at(k) != v) diff << "changed " + k;
    for (const auto& [k, v] : b)
        if (!a.count(k)) diff << "new " + k;
    return diff.join(", ");
}

// A song workspace whose last session did not close normally: a stored edit, a draft and a pending proposal (as
// tests/gui/test_studio_recovery.cpp's crashedSession).
void crashedSession(const QString& ws, const Composition& stored) {
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(ws).ok());
    doc.setComposition(stored, "work");
    QVERIFY(doc.saveDraft("mgl.source", "MGL 1\n").ok());
    auto& store = doc.workspaceService()->store();
    ws::RequestJournal journal(store);
    auto head = doc.workspaceService()->snapshot("main").value();
    ws::IdGenerator& ids = ws::processIdGenerator();
    auto tx = std::move(store.write()).take();
    const ws::UtcTime t = ws::utcNow();
    ws::WorkspaceSessionRecord s{ids.next<ws::IdKind::Session>().value(), head.branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                 ws::SessionStatus::Completed, t, t};
    ws::TaskRecord task{ids.next<ws::IdKind::Task>().value(), s.id, "melody", "", head.revision.id, "[]", "[]", "local", 1, 1,
                        ws::TaskStatus::Queued, "", t, t};
    QVERIFY(tx->insertSession(s).ok());
    QVERIFY(tx->insertTask(task).ok());
    QVERIFY(tx->commit().ok());
    tx.reset();
    ws::IntentInput in;
    in.task = task.id;
    in.requestDigest = std::string(64, 'c');
    auto intent = journal.recordIntent(in);
    QVERIFY(intent.ok());
    QVERIFY(journal.dispatch(intent->attempt, [](ws::DispatchPermit) { return okStatus(); }).ok());
    ws::ReceiptInput rin;
    rin.attempt = intent->attempt;
    rin.proposed = ws::envelopeFromScore(song(9)).value();
    QVERIFY(journal.recordReceipt(rin).ok());
    // simulated stop: the document goes away without shutdown()
}

// Answers the modal dialogs as they appear, one step per new dialog: "esc", "close", "no", "discard", "readonly" (the
// button whose text says read-only) or a button's objectName.
class Answerer : public QObject {
public:
    explicit Answerer(QStringList steps) : steps_(std::move(steps)) {
        connect(&timer_, &QTimer::timeout, this, [this] { tick(); });
        timer_.start(10);
    }
    int answered() const { return answered_; }
    QStringList titles() const { return titles_; }

private:
    void tick() {
        QWidget* w = QApplication::activeModalWidget();
        if (!w || w == last_ || steps_.isEmpty()) return;
        last_ = w;
        const QString step = steps_.takeFirst();
        ++answered_;
        titles_ << w->windowTitle();
        auto* box = qobject_cast<QMessageBox*>(w);
        if (step == "esc") QTest::keyClick(w, Qt::Key_Escape);
        else if (step == "close") w->close();
        else if (step == "no" || step == "discard") {
            if (auto* b = box ? box->button(step == "no" ? QMessageBox::No : QMessageBox::Discard) : nullptr) b->click();
        } else if (step == "readonly") {
            for (auto* b : w->findChildren<QAbstractButton*>())
                if (b->text().remove('&').contains("read-only")) {
                    b->click();
                    break;
                }
        } else if (auto* b = w->findChild<QAbstractButton*>(step)) b->click();
    }
    QStringList steps_;
    QStringList titles_;
    QTimer timer_;
    QPointer<QWidget> last_;
    int answered_ = 0;
};

// The classic oracle: is the crashed session's journal still there, byte for byte?
QString journalState(const QString& journal, const QByteArray& before) {
    if (!QFile::exists(journal)) return "journal gone";
    return bytes(journal) == before ? "journal kept" : "journal changed";
}
}  // namespace

class TestRecoveryDeclineKeeps : public QObject {
    Q_OBJECT
private slots:
    void classicDeclineKeeps() {
        for (const QString& answer : {QString("no"), QString("esc"), QString("close")}) {
            QTemporaryDir d;
            crash(d);
            const QString journal = d.filePath("recovery.mgj");
            const QByteArray before = bytes(journal);
            QVERIFY(!before.isEmpty());
            {
                MainWindow w(opts(d));
                Answerer a({answer});
                QVERIFY(!w.checkRecovery());
                QCOMPARE(a.answered(), 1);
                QVERIFY2(journalState(journal, before) == "journal kept", qPrintable(answer + ": " + journalState(journal, before)));
                QVERIFY(w.statusText().startsWith("Kept the recovery journal for later"));
                w.setCloseDecider([] { return 1; });
                QVERIFY(w.close());
            }
            QCOMPARE(journalState(journal, before), QString("journal kept"));
            MainWindow next(opts(d));
            QVERIFY2(next.document()->hasRecovery(), qPrintable(answer));  // offered again at the next start
            Answerer again({"esc"});
            QVERIFY(!next.checkRecovery());
            QCOMPARE(again.answered(), 1);
        }
    }

    void workspaceDeclineKeeps() {
        for (const QString& answer : {QString("readonly"), QString("esc"), QString("close")}) {
            QTemporaryDir d;
            const QString wsDir = d.filePath("song.mgworkspace");
            crashedSession(wsDir, song(3));
            if (QTest::currentTestFailed()) return;
            const auto before = folderHashes(wsDir);
            QVERIFY(!before.empty());
            auto o = opts(d);
            o.workspaceDir = wsDir;
            o.workspaceRecoveryPrompt = true;
            {
                Answerer a({answer});
                MainWindow w(o);
                QCOMPARE(a.answered(), 1);
                QCOMPARE(a.titles(), QStringList{"Recover song"});
                QVERIFY2(w.document()->workspaceReadOnly(), qPrintable(answer));
                w.setCloseDecider([] { return 1; });
                QVERIFY(w.close());
            }
            const auto after = folderHashes(wsDir);
            QVERIFY2(after == before, qPrintable(answer + ": " + describe(before, after)));
            Answerer again({"readonly"});
            MainWindow next(o);
            QVERIFY2(again.answered() == 1, qPrintable(answer + ": the next open did not ask again"));
            next.setCloseDecider([] { return 1; });
            QVERIFY(next.close());
        }
        // Clarifications: an export of the stored song writes nothing in the folder either.
        QTemporaryDir d;
        const QString wsDir = d.filePath("song.mgworkspace");
        crashedSession(wsDir, song(4));
        const auto before = folderHashes(wsDir);
        const QString target = d.filePath("copy.mgproj");
        {
            StudioDocument doc;
            doc.setRecoveryDecider([&](const ws::RecoveryScan&) { return StudioDocument::RecoveryChoice{ws::RecoveryAction::Export, target}; });
            QVERIFY(doc.attachWorkspace(wsDir).ok());
            QVERIFY(doc.workspaceReadOnly());
        }
        QVERIFY(QFile::exists(target));
        const auto after = folderHashes(wsDir);
        QVERIFY2(after == before, qPrintable("export: " + describe(before, after)));
    }

    void onlyConfirmedDiscardRemoves() {
        {  // Discard, then the confirmation: gone
            QTemporaryDir d;
            crash(d);
            MainWindow w(opts(d));
            Answerer a({"discard", "recoveryConfirmDiscard"});
            QVERIFY(!w.checkRecovery());
            QCOMPARE(a.answered(), 2);
            QVERIFY(!QFile::exists(d.filePath("recovery.mgj")));
        }
        {  // Discard, then Escape at the confirmation: kept
            QTemporaryDir d;
            crash(d);
            const QByteArray before = bytes(d.filePath("recovery.mgj"));
            MainWindow w(opts(d));
            Answerer a({"discard", "esc"});
            QVERIFY(!w.checkRecovery());
            QCOMPARE(a.answered(), 2);
            QCOMPARE(journalState(d.filePath("recovery.mgj"), before), QString("journal kept"));
        }
        {  // a confirmed Discard whose delete fails: kept, and the status line says it is kept
            QTemporaryDir d;
            crash(d);
            const QString journal = d.filePath("recovery.mgj");
            const QByteArray before = bytes(journal);
#ifdef Q_OS_WIN
            QFile holder(journal);  // Qt opens files without share-delete on Windows: the delete fails while it is open
            QVERIFY(holder.open(QIODevice::ReadOnly));
#else
            const auto perms = QFile(d.path()).permissions();
            QVERIFY(QFile(d.path()).setPermissions(QFileDevice::ReadOwner | QFileDevice::ExeOwner));  // no delete in the folder
#endif
            {
                MainWindow w(opts(d));
                QStringList said;  // every text of the status line; that this one also stays is MG-4662
                connect(w.statusBar(), &QStatusBar::messageChanged, &w, [&said](const QString& text) { said << text; });
                Answerer a({"discard", "recoveryConfirmDiscard"});
                QVERIFY(!w.checkRecovery());
                QCOMPARE(a.answered(), 2);
                QVERIFY(QFile::exists(journal));
                QVERIFY2(!said.filter("The recovery journal could not be deleted; it is kept.").isEmpty(), qPrintable(said.join(" | ")));
                w.setCloseDecider([] { return 1; });
                (void)w.close();
            }
#ifdef Q_OS_WIN
            holder.close();
#else
            QVERIFY(QFile(d.path()).setPermissions(perms));
#endif
            QCOMPARE(journalState(journal, before), QString("journal kept"));
            MainWindow next(opts(d));
            QVERIFY(next.document()->hasRecovery());
        }
    }

    // FR-005: the oracle can see a loss: code answers Discard without a confirmation, and the journal is gone.
    void theOracleSeesALostJournal() {
        QTemporaryDir d;
        crash(d);
        const QString journal = d.filePath("recovery.mgj");
        const QByteArray before = bytes(journal);
        MainWindow w(opts(d));
        w.setRecoveryOfferDecider([] { return JournalOffer::Discard; });
        QVERIFY(!w.checkRecovery());
        QCOMPARE(journalState(journal, before), QString("journal gone"));
    }
};

MG_QTEST_MAIN(test_recovery_decline_keeps, TestRecoveryDeclineKeeps)
#include "test_recovery_decline_keeps.moc"
