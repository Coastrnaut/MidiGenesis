// MG-3816 (CAP-0614, backlog.cap_0614.ac05_show_last_approved_take_delta_recove): after a session that stopped without
// closing, the recovery question of the studio window names the last approved take and exactly the notes added, removed
// and changed since (this test counts them itself from the two scores). Nothing approved, nothing changed, another kind
// of change, an undone take, a promoted candidate and a long list are said as they are; a normal close asks nothing.
// Open read-only leaves the song file byte-identical. No provider here.
#include "mg_test_main.h"
#include <QApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QFile>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <functional>
#include <map>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/recovery_take.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed(int notes = 8) {
    Composition c;
    c.title = "Take";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < notes; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + i % 12;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}
MainWindow::Options opts(const QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.workspaceDir = d.filePath("song.mgworkspace");
    o.workspaceRecoveryPrompt = true;
    o.audioDevice = false;
    return o;
}
// The person approves a result that raises the first note by an octave.
bool approveTake(StudioDocument& doc, const QString& label) {
    Composition c = doc.comp();
    c.tracks[0].notes[0].pitch += 12;
    return doc.approve(c, doc.revisionToken(), label);
}
// Runs `work` in a session that then stops without closing.
void stopAfter(const QString& ws, const std::function<void(StudioDocument&)>& work) {
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(ws).ok());
    work(doc);
}
struct Said {
    int asked = 0;
    QString text, details, summary;
};
// Reopens and recovers; returns what the question and the status line would say.
Said reopen(const QString& ws) {
    Said s;
    StudioDocument doc;
    doc.setRecoveryDecider([&](const ws::RecoveryScan&) {
        ++s.asked;
        s.text = doc.recoveryTakeText();
        s.details = doc.recoveryTakeDetails();
        return StudioDocument::RecoveryChoice{ws::RecoveryAction::Recover, {}};
    });
    if (!doc.attachWorkspace(ws).ok()) return s;
    s.summary = doc.recoverySummary();
    if (!s.asked) s.text = doc.recoveryTakeText();
    (void)doc.shutdown();
    return s;
}
// This test's own count of the note differences, by note id.
struct Count {
    int added = 0, removed = 0, changed = 0;
};
Count countNotes(const Composition& a, const Composition& b) {
    std::map<StableId, Note> x, y;
    for (const auto& n : a.tracks[0].notes) x[n.id] = n;
    for (const auto& n : b.tracks[0].notes) y[n.id] = n;
    Count c;
    for (const auto& [id, n] : x) {
        const auto it = y.find(id);
        if (it == y.end()) ++c.removed;
        else if (it->second.start != n.start || it->second.pitch != n.pitch || it->second.duration != n.duration || it->second.velocity != n.velocity) ++c.changed;
    }
    for (const auto& [id, n] : y) c.added += x.count(id) == 0;
    return c;
}
}  // namespace

class TestRecoveryApprovedTake : public QObject {
    Q_OBJECT
private slots:
    void questionNamesTakeAndNotes();
    void nothingApprovedOrNothingChanged();
    void otherChangesUndoAndPromotion();
    void longListAndFailureWords();
    void normalCloseSaysNothing();
};

void TestRecoveryApprovedTake::questionNamesTakeAndNotes() {
    QTemporaryDir dir;
    const auto o = opts(dir);
    Composition take, stored;
    QString number;
    qint64 approvedAt = 0;
    stopAfter(o.workspaceDir, [&](StudioDocument& doc) {
        doc.setComposition(seed(), "seed");
        QVERIFY(approveTake(doc, "darker intro"));
        take = doc.comp();
        number = QString::number(doc.bridge()->head().revision.sequence);
        approvedAt = doc.bridge()->head().revision.createdAt.ms;
        QVERIFY(doc.apply("edit", [](Composition& c) {
            auto& n = c.tracks[0].notes;
            n[1].pitch += 2;       // changed
            n[2].start += 120;     // moved: one change
            n.erase(n.begin() + 5);  // removed
            return okStatus();
        }));
        QVERIFY(doc.apply("add", [](Composition& c) {
            for (int i = 0; i < 3; ++i) {
                Note n;
                n.id = c.allocateId();
                n.start = 480 * (20 + i);
                n.duration = 240;
                n.pitch = 72;
                c.tracks[0].notes.push_back(n);
            }
            return okStatus();
        }));
        stored = doc.comp();
    });
    const Count want = countNotes(take, stored);
    QCOMPARE(want.added, 3);
    QCOMPARE(want.removed, 1);
    QCOMPARE(want.changed, 2);
    const QString when = QLocale().toString(QDateTime::fromMSecsSinceEpoch(approvedAt), QLocale::ShortFormat);
    const QString sentence = QStringLiteral("Last approved take: version %1, \"darker intro\", %2. Since then: %3 note(s) added, %4 removed, %5 changed.")
                                 .arg(number, when).arg(want.added).arg(want.removed).arg(want.changed);
    const QString db = o.workspaceDir + "/" + ws::kDatabaseFileName;
    const QByteArray before = fileHash(db);

    for (const bool recover : {false, true}) {
        QString text, details;
        QStringList buttons;
        int asked = 0;
        QTimer timer;
        connect(&timer, &QTimer::timeout, this, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            // macOS: QMessageBox ignores its window title (Apple guidelines), so the box is found by its text.
            if (!box || box->text() != "The last session of this song did not close normally.") return;
            ++asked;
            text = box->informativeText();
            details = box->detailedText();
            buttons.clear();
            QPushButton* press = nullptr;
            for (auto* b : box->findChildren<QPushButton*>()) {
                buttons << b->text();
                if (b->text() == (recover ? "&Recover" : "Open &read-only")) press = b;
            }
            QCOMPARE(box->defaultButton()->text(), QStringLiteral("&Recover"));
            QVERIFY(press);
            press->click();
        });
        timer.start(20);
        MainWindow w(o);
        timer.stop();
        QCOMPARE(asked, 1);
        QVERIFY2(text.contains(sentence), qPrintable(text + "\nwanted: " + sentence));
        const QStringList lines = details.split('\n', Qt::SkipEmptyParts);
        QCOMPARE(lines.size(), want.added + want.removed + want.changed);
        QCOMPARE(lines.filter(QRegularExpression("^\\+ Added: Lead note ")).size(), want.added);
        QCOMPARE(lines.filter(QRegularExpression("^x Removed: Lead note ")).size(), want.removed);
        QCOMPARE(lines.filter(QRegularExpression("^~ Changed: Lead note ")).size(), want.changed);
        for (const QString& l : lines) QVERIFY2(l.contains(QRegularExpression("bar \\d+.*beat \\d+")), qPrintable(l));
        QVERIFY(buttons.contains("&Recover") && buttons.contains("Open &read-only") && buttons.contains("&Export..."));
        QVERIFY2(w.document()->recoverySummary().contains(sentence), qPrintable(w.document()->recoverySummary()));
        QVERIFY2(w.statusBar()->currentMessage().contains(sentence), qPrintable(w.statusBar()->currentMessage()));
        QCOMPARE(w.document()->workspaceReadOnly(), !recover);
        if (!recover) {
            (void)w.document()->shutdown();
            QCOMPARE(fileHash(db), before);  // SC-002: nothing was written
        }
    }
}

void TestRecoveryApprovedTake::nothingApprovedOrNothingChanged() {
    QTemporaryDir dir;
    const QString a = dir.filePath("a"), b = dir.filePath("b");
    stopAfter(a, [](StudioDocument& doc) { doc.setComposition(seed(), "seed"); });
    Said s = reopen(a);
    QCOMPARE(s.asked, 1);
    QCOMPARE(s.text, QStringLiteral("No approved take is stored in this song."));
    QVERIFY(s.details.isEmpty());
    stopAfter(b, [](StudioDocument& doc) {
        doc.setComposition(seed(), "seed");
        QVERIFY(approveTake(doc, "take one"));
    });
    s = reopen(b);
    QVERIFY2(s.text.contains("\"take one\"") && s.text.endsWith("Nothing has changed since then."), qPrintable(s.text));
    QVERIFY(s.details.isEmpty() && s.summary.contains(s.text));
}

void TestRecoveryApprovedTake::otherChangesUndoAndPromotion() {
    QTemporaryDir dir;
    const QString a = dir.filePath("a"), b = dir.filePath("b"), c = dir.filePath("c");
    stopAfter(a, [](StudioDocument& doc) {
        doc.setComposition(seed(), "seed");
        QVERIFY(approveTake(doc, "take"));
        QVERIFY(doc.apply("title", [](Composition& x) { x.title = "Renamed"; return okStatus(); }));
    });
    Said s = reopen(a);
    QVERIFY2(s.text.endsWith("Since then no note changed. Also changed: song settings."), qPrintable(s.text));

    stopAfter(b, [](StudioDocument& doc) {
        doc.setComposition(seed(), "seed");
        QVERIFY(approveTake(doc, "older take"));
        QVERIFY(approveTake(doc, "newer take"));
        doc.undo();  // the newer take stays the last approved one
    });
    s = reopen(b);
    QVERIFY2(s.text.contains("\"newer take\"") && s.text.contains("0 note(s) added, 0 removed, 1 changed."), qPrintable(s.text));

    stopAfter(c, [](StudioDocument& doc) {
        doc.setComposition(seed(), "seed");
        const auto base = doc.bridge()->head();
        Composition cand = base.envelope.score;
        cand.tracks[0].notes[3].pitch += 5;
        auto saved = ws::saveCandidate(*doc.workspaceService(), base, "candidate/lead", ws::envelopeFromScore(cand).value(), "melody", "lift", "note 4",
                                       std::nullopt);
        QVERIFY2(saved.ok(), saved.ok() ? "" : saved.error().message.c_str());
        const auto entries = doc.candidateEntries();
        QCOMPARE(entries.size(), 1);
        QString why;
        const auto staged = doc.stagePromotion(entries[0].revision, entries[0].hash, &why);
        QVERIFY2(staged.has_value(), qPrintable(why));
        QVERIFY2(doc.acceptPromotion(*staged, "promoted lift", &why), qPrintable(why));
        QVERIFY(doc.apply("edit", [](Composition& x) { x.tracks[0].notes[1].pitch += 1; return okStatus(); }));
    });
    s = reopen(c);
    QVERIFY2(s.text.contains("promoted lift") && s.text.contains("0 note(s) added, 0 removed, 1 changed."), qPrintable(s.text));
}

void TestRecoveryApprovedTake::longListAndFailureWords() {
    QTemporaryDir dir;
    const QString a = dir.filePath("a");
    stopAfter(a, [](StudioDocument& doc) {
        doc.setComposition(seed(260), "seed");
        QVERIFY(approveTake(doc, QString(200, QChar(0x00E9))));  // a long label of two-byte letters
        QVERIFY(doc.apply("louder", [](Composition& x) {
            for (auto& n : x.tracks[0].notes) n.velocity = 33;
            return okStatus();
        }));
    });
    const Said s = reopen(a);
    QVERIFY2(s.text.contains("0 note(s) added, 0 removed, 260 changed."), qPrintable(s.text));
    QVERIFY2(s.text.contains(QString(38, QChar(0x00E9)) + "...\""), qPrintable(s.text));  // cut between letters
    const QStringList lines = s.details.split('\n', Qt::SkipEmptyParts);
    QCOMPARE(lines.size(), 201);
    QCOMPARE(lines.last(), QStringLiteral("... and 60 more changed note(s)."));
    QCOMPARE(orch::recoveryTakeFailure("ws.blob.missing"), std::string("The last approved take could not be compared (ws.blob.missing)."));
    orch::RecoveryTake none;
    none.searchedAll = false;
    QCOMPARE(orch::recoveryTakeText(none, ""), std::string("No approved take is among the latest 1000 versions."));
}

void TestRecoveryApprovedTake::normalCloseSaysNothing() {
    QTemporaryDir dir;
    const QString a = dir.filePath("a");
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(a).ok());
        doc.setComposition(seed(), "seed");
        QVERIFY(approveTake(doc, "take"));
        QVERIFY(doc.shutdown().ok());
    }
    const Said s = reopen(a);
    QCOMPARE(s.asked, 0);
    QVERIFY(s.text.isEmpty() && !s.summary.contains("approved take"));
}

MG_QTEST_MAIN(test_recovery_approved_take, TestRecoveryApprovedTake)
#include "test_recovery_approved_take.moc"
