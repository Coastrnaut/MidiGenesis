// MG-5385 (specs/5385-mg-5385-window-salvage-restore): salvage restore in the real window. A song with seven versions on two branches loses
// two of them (its file is changed with QtSql). A refused restore offers salvage; Enter and Esc salvage nothing; after a yes the
// window lists what was lost, and the new song shows the same list again. The texts are written down by hand. The boxes are the
// studio's own and are answered by keys and clicks. Offscreen; nothing is sent.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <functional>
#include <vector>

#include "document.h"
#include "mainwindow.h"
#include "salvage_dialog.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {

const QString kLater = QStringLiteral("\n\nOpen the new song as a song workspace to continue there. File > Salvage Report shows this list again.");

QByteArray sha(const QString& file) {
    QFile f(file);
    return f.open(QIODevice::ReadOnly) ? QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256) : QByteArray();
}

ws::RevisionId store(ws::WorkspaceService& song, const std::string& branch, int pitch) {
    Composition c;
    c.title = "Damaged";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    Note n;
    n.id = c.allocateId();
    n.duration = 480;
    n.pitch = pitch;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    auto head = song.snapshot(branch);
    ws::ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = ws::envelopeFromScore(c).value();
    r.reason = "pitch " + std::to_string(pitch);
    auto done = song.commit(r, ws::Actor::user());
    return done.ok() ? done->revision : ws::RevisionId{};
}

// Changes the last byte of the stored content with each hash.
bool damage(const QString& db, const std::vector<std::string>& hashes) {
    bool ok = true;
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg5385"));
        c.setDatabaseName(db);
        ok = c.open();
        for (const auto& h : hashes) {
            QSqlQuery get(c);
            ok = ok && get.exec(QStringLiteral("SELECT data FROM blobs WHERE hash = '%1'").arg(QString::fromStdString(h))) && get.next();
            if (!ok) break;
            QByteArray data = get.value(0).toByteArray();
            get.finish();
            data[data.size() - 1] = static_cast<char>(data[data.size() - 1] ^ 0x01);
            QSqlQuery put(c);
            put.prepare(QStringLiteral("UPDATE blobs SET data = ? WHERE hash = ?"));
            put.addBindValue(data);
            put.addBindValue(QString::fromStdString(h));
            ok = put.exec();
        }
        c.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg5385"));
    return ok;
}

}  // namespace

class TestMg5385SalvageWindow : public QObject {
    Q_OBJECT
    QTemporaryDir d_;
    QString good_, damaged_, file_;  // the backup folder, the same with two damaged versions, its song file
    QString when3_, when7_;          // the times of the two lost versions as the window writes them
    QString code3_, code7_;
    QStringList questions_, messages_, reports_;
    std::function<void(QMessageBox&)> onQuestion_;
    std::function<void(QDialog&)> onReport_;
    bool answering_ = false;
    QTimer boxes_;
    const QString storedAgain_ = "The saved versions are stored again as yours, with the time of the salvage. When they were made, and which of them "
                                 "an AI wrote, stays only in the damaged song.";

    MainWindow::Options options(const QString& song) {
        MainWindow::Options o;
        o.settingsFile = d_.filePath("settings.ini");
        o.journalPath = d_.filePath("recovery.mgj");
        o.libraryPath = d_.filePath("library.sqlite");
        o.extensionDir = d_.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.workspaceDir = song;
        return o;
    }
    QString expectedReport() const {
        return QStringLiteral("Versions of the damaged song: 7\nSaved in the new song: 5\nThe same as the version before, so not saved again: 0\nLost: 2\n\n") +
               storedAgain_ +
               QStringLiteral("\n\nThe song file is not the one that the backup recorded.\n\nLost versions:\n") +
               QStringLiteral("Version 3 of main, saved %1: it can't be read (%2)\nVersion 7 of draft, saved %3: it can't be read (%4)\n\n").arg(when3_, code3_, when7_, code7_) +
               QStringLiteral("Branches that start elsewhere, because the version they started from is lost:\ndraft starts from an earlier version\n\n"
                              "Not carried over: sessions, proposals, named versions, checkpoints");
    }
    static void yes(QMessageBox& box) { box.findChild<QPushButton*>("salvageYes")->click(); }

private slots:
    void initTestCase() {
        QVERIFY(d_.isValid());
        const QString song = d_.filePath("source");
        QVERIFY(QDir().mkpath(song));
        std::vector<std::string> lost;
        {
            auto db = ws::SqliteWorkspaceStore::open((song + "/" + ws::kDatabaseFileName).toStdString());
            QVERIFY(db.ok());
            auto svc = ws::WorkspaceService::create(*db.value(), "Damaged");
            QVERIFY(svc.ok());
            (void)store(svc.value(), "main", 62);
            const auto third = store(svc.value(), "main", 63);
            QVERIFY(svc->createBranch("draft", ws::BranchKind::Draft, third.str(), ws::Actor::user()).ok());
            (void)store(svc.value(), "main", 64);
            (void)store(svc.value(), "main", 65);
            (void)store(svc.value(), "draft", 80);
            const auto seventh = store(svc.value(), "draft", 81);
            const auto time = [](const ws::RevisionRecord& r) { return QLocale().toString(QDateTime::fromMSecsSinceEpoch(r.createdAt.ms), QLocale::ShortFormat); };
            const auto a = svc->snapshotAt(third.str()), b = svc->snapshotAt(seventh.str());
            QVERIFY(a.ok() && b.ok());
            QCOMPARE(static_cast<int>(a->revision.sequence), 3);
            QCOMPARE(static_cast<int>(b->revision.sequence), 7);
            when3_ = time(a->revision);
            when7_ = time(b->revision);
            lost = {a->revision.envelopeHash, b->revision.envelopeHash};
            ws::BackupRequest request;
            request.root = d_.filePath("backups").toStdString();
            const auto backup = ws::createBackup(*db.value(), request, ws::sqliteStoreOpener());
            QVERIFY(backup.ok());
            good_ = QString::fromStdString(backup->directory);
        }
        damaged_ = d_.filePath("damaged");
        QVERIFY(QDir().mkpath(damaged_));
        for (const QString& name : QDir(good_).entryList(QDir::Files)) QVERIFY(QFile::copy(good_ + "/" + name, damaged_ + "/" + name));
        file_ = damaged_ + "/" + ws::kBackupDatabaseFile;
        QVERIFY(damage(file_, lost));
        {  // the reason of each is what reading the version says
            auto db = ws::SqliteWorkspaceStore::open(file_.toStdString(), [] { ws::SqliteOptions o; o.readOnly = true; return o; }());
            QVERIFY(db.ok());
            auto svc = ws::WorkspaceService::open(*db.value());
            QVERIFY(svc.ok());
            const auto main = svc->history("main", 100), draft = svc->history("draft", 100);
            QVERIFY(main.ok() && draft.ok());
            for (const auto* list : {&main.value(), &draft.value()})
                for (const auto& r : *list) {
                    const auto read = svc->snapshotAt(r.record.id.str());
                    if (read.ok()) continue;
                    (r.record.sequence == 3 ? code3_ : code7_) = QString::fromStdString(read.error().code);
                }
            QVERIFY(!code3_.isEmpty() && !code7_.isEmpty());
        }
        connect(&boxes_, &QTimer::timeout, this, [this] {
            if (answering_) return;
            auto* front = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (!front) return;
            answering_ = true;
            if (auto* box = qobject_cast<QMessageBox*>(front)) {
                const bool question = box->objectName() == "salvageQuestion";
                (question ? questions_ : messages_) << box->text();
                if (question && onQuestion_) onQuestion_(*box);
            } else if (auto* text = front->findChild<QPlainTextEdit*>("salvageReportText")) {
                reports_ << text->toPlainText();
                if (onReport_) onReport_(*front);
            }
            if (front->isVisible()) front->reject();  // also what a test forgot to answer
            answering_ = false;
        });
        boxes_.start(20);
    }
    void init() {
        questions_.clear();
        messages_.clear();
        reports_.clear();
        onQuestion_ = nullptr;
        onReport_ = nullptr;
    }

    // AC-1: the refusal of the restore and the offer in one question; no key says yes. AC-4: the damaged file stays as it is.
    void refusedRestoreOffersSalvage() {
        MainWindow w(options(d_.filePath("open")));
        QVERIFY(w.findChild<QAction*>("actionSalvageSong") && w.findChild<QAction*>("actionSalvageReport"));
        const QByteArray before = sha(file_);
        const QString target = d_.filePath("unwanted");
        for (const int key : {Qt::Key_Return, Qt::Key_Enter, Qt::Key_Escape})
            for (const bool onButton : {false, true}) {
                bool closed = false;
                onQuestion_ = [&](QMessageBox& box) {
                    QWidget* at = onButton ? box.findChild<QPushButton*>("salvageYes") : box.focusWidget();
                    at->setFocus();
                    QTest::keyClick(at, static_cast<Qt::Key>(key));
                    closed = !box.isVisible();
                };
                w.restoreInteractive(damaged_, target);
                QVERIFY2(closed, qPrintable(QString::number(key)));
                QVERIFY(!QFileInfo::exists(target));
            }
        QCOMPARE(questions_.size(), 6);
        QVERIFY2(questions_[0].startsWith("The backup was not restored (ws.backup.hash)") &&
                     questions_[0].endsWith("\n\nSalvage restore makes a new song from the versions that can still be read, and lists what was lost. "
                                            "The damaged song isn't changed."),
                 qPrintable(questions_[0]));
        QVERIFY(reports_.isEmpty() && messages_.isEmpty());
        QCOMPARE(sha(file_), before);
        // A good backup is restored as before; a place that is taken is no damage. Neither asks.
        w.restoreInteractive(good_, d_.filePath("restored"));
        w.restoreInteractive(damaged_, d_.filePath("restored"));
        w.restoreInteractive(d_.filePath("nothing-here"), target);
        QCOMPARE(questions_.size(), 6);
        QCOMPARE(messages_.size(), 3);
        QVERIFY2(messages_[0].startsWith("Restored 7 checked versions"), qPrintable(messages_[0]));
        QVERIFY2(messages_[1].contains("ws.restore.exists"), qPrintable(messages_[1]));
        QVERIFY2(messages_[2].contains("ws.backup.missing"), qPrintable(messages_[2]));
    }

    // AC-2, AC-3, AC-4, AC-5: the whole report by hand, then the same from the new song, opened again.
    void reportNamesWhatWasLost() {
        const QByteArray before = sha(file_);
        const QString target = d_.filePath("salvaged");
        {
            MainWindow w(options(d_.filePath("open")));
            onQuestion_ = yes;
            w.restoreInteractive(damaged_, target);
            QCOMPARE(questions_.size(), 1);
            QVERIFY2(messages_.isEmpty(), qPrintable(messages_.join('|')));
            QCOMPARE(reports_.size(), 1);
            QCOMPARE(reports_[0], expectedReport() + kLater);
            QVERIFY(QFileInfo::exists(target + "/" + ws::kDatabaseFileName));
            QCOMPARE(sha(file_), before);
            QVERIFY(!w.showSalvageReport());  // the open song is another one
            QCOMPARE(messages_, QStringList{"This song was not made by a salvage restore."});
        }
        MainWindow w(options(target));
        QVERIFY(w.document()->attached() && w.document()->songDamage().problems.isEmpty());
        QCOMPARE(w.document()->comp().tracks.at(0).notes.at(0).pitch, 65);
        w.findChild<QAction*>("actionSalvageReport")->trigger();
        QCOMPARE(reports_.size(), 2);
        QCOMPARE(reports_[1], expectedReport());
        for (const QString& text : questions_ + messages_ + reports_)
            QVERIFY2(!text.contains(d_.path()) && !text.contains(QDir::toNativeSeparators(d_.path())), qPrintable(text));
    }

    // A version whose row is gone: the report says what is still known, and never a number, branch or time that isn't.
    void missingVersionsAreNamedAsFarAsKnown() {
        const QDateTime at(QDate(2026, 12, 30), QTime(9, 5));
        const ws::UtcTime when{at.toMSecsSinceEpoch()};
        ws::SalvageReport r;
        r.total = 6;
        r.saved = 2;
        r.lost = 4;
        const std::string gone = ws::kMissingVersionCode;
        r.lostVersions = {{"a", 3, "main", when, gone}, {"b", 4, "", {}, gone}, {"c", 0, "main", {}, gone}, {"", 0, "", {}, gone}};
        const QString head = "Versions of the damaged song: 6\nSaved in the new song: 2\nThe same as the version before, so not saved again: 0\nLost: 4\n\n" + storedAgain_ + "\n\nLost versions:\n";
        const QString first = QStringLiteral("Version 3 of main, saved %1: it is missing from the damaged song").arg(QLocale().toString(at, QLocale::ShortFormat));
        QCOMPARE(salvageReportText(r), head + first + "\nVersion 4: it is missing from the damaged song\nA version of main: it is missing from the damaged song\n"
                                       "A version: it is missing from the damaged song\n"
                                       "The damaged song no longer tells more about these versions.");
        r.total = 3;
        r.lost = 1;
        r.lostVersions.resize(1);  // everything is known: nothing more to say
        QVERIFY(salvageReportText(r).endsWith("\n" + first));
        // A row that is there but can't be read: no version 0, no branch without a name, no date of 1970.
        r.lostVersions = {{"d", 0, "", {}, "ws.store.corrupt"}, {"e", 5, "main", when, "ws.blob.hash"}, {"f", 6, "main", when, "ws.service.branch"}};
        const QString saved = QLocale().toString(at, QLocale::ShortFormat);
        QVERIFY2(salvageReportText(r).endsWith("\nA version: it can't be read (ws.store.corrupt)\nVersion 5 of main, saved " + saved +
                                               ": it can't be read (ws.blob.hash)\nVersion 6 of main, saved " + saved +
                                               ": the new song did not take it (ws.service.branch)\nThe damaged song no longer tells more about these versions."),
                 qPrintable(salvageReportText(r)));
    }

    // Every other line of the report: what may be missing from the list, equal versions, branches that start elsewhere, merges.
    void everyLineOfTheReport() {
        ws::SalvageReport r;
        r.total = 3;
        r.saved = 2;
        r.sameAsBefore = {{"b", 3, "main", "a"}};
        r.reforks = {{"idea", "x", ""}, {"solo", "y", "a"}};
        r.droppedMergeParents = {"m"};
        r.notCarried = {"sessions", "proposals"};
        r.partlyRead = r.moreMayBeMissing = true;
        const QString head = "Versions of the damaged song: 3\nSaved in the new song: 2\nThe same as the version before, so not saved again: 1\nLost: 0\n\n" + storedAgain_;
        const QString partly = "\nSome of the damaged song's records can't be read, so this list may be incomplete.", more = "\nMore versions may be missing than are listed here.";
        const QString rest = "\n\nThe same as the version before:\nVersion 3 of main\n\nBranches that start elsewhere, because the version they started from is lost:\n"
                             "idea starts from an empty first version\nsolo starts from an earlier version\n\n"
                             "Merges that no longer name the branch they took from: 1\n\nNot carried over: sessions, proposals";
        QCOMPARE(salvageReportText(r), head + "\n" + partly + more + rest);
        r.partlyRead = false;
        QCOMPARE(salvageReportText(r), head + "\n" + more + rest);
        r.moreMayBeMissing = false;
        QCOMPARE(salvageReportText(r), head + rest);
    }

    // AC-4: a refused salvage says why and leaves nothing; a folder without a song file asks nothing.
    void refusedSalvageLeavesNothing() {
        MainWindow w(options(d_.filePath("open")));
        const QByteArray before = sha(file_);
        onQuestion_ = yes;
        QVERIFY(!w.salvageInteractive(damaged_, damaged_ + "/inside"));
        QCOMPARE(messages_.size(), 1);
        QVERIFY2(messages_[0].startsWith("Nothing was salvaged (ws.restore.target)") &&
                     messages_[0].endsWith("No song was created and the damaged song is unchanged."), qPrintable(messages_[0]));
        QVERIFY(questions_[0].startsWith("A backup that can be restored is the better way"));
        const QString junk = d_.filePath("junk");
        QVERIFY(QDir().mkpath(junk));
        {
            QFile f(junk + "/" + ws::kDatabaseFileName);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("this is no song");
        }
        QVERIFY(!w.salvageInteractive(junk, d_.filePath("from-junk")));
        QVERIFY2(messages_[1].startsWith("Nothing was salvaged (ws.salvage.open)"), qPrintable(messages_[1]));
        QVERIFY(QDir().mkpath(d_.filePath("empty")));
        QVERIFY(!w.salvageInteractive(d_.filePath("empty"), d_.filePath("from-empty")));
        QCOMPARE(messages_[2], QStringLiteral("There is no song file in this folder. Nothing was created."));
        QCOMPARE(questions_.size(), 2);
        QVERIFY(!QFileInfo::exists(damaged_ + "/inside") && !QFileInfo::exists(d_.filePath("from-junk")) && !QFileInfo::exists(d_.filePath("from-empty")));
        QCOMPARE(sha(file_), before);
        QVERIFY(reports_.isEmpty());
    }

    // AC-5: name for a screen reader, read by keyboard, closed by Enter.
    void reportByKeyboard() {
        MainWindow w(options(d_.filePath("open")));
        onQuestion_ = yes;
        bool readOnly = false, named = false, moved = false, closed = false;
        onReport_ = [&](QDialog& dialog) {
            auto* text = dialog.findChild<QPlainTextEdit*>("salvageReportText");
            dialog.resize(420, 160);
            QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
            readOnly = text->isReadOnly();
            named = !text->accessibleName().isEmpty() && dialog.focusWidget() == text;
            QTest::keyClick(text, Qt::Key_End, Qt::ControlModifier);
            moved = text->textCursor().atEnd() && text->verticalScrollBar()->value() > 0;
            QTest::keyClick(dialog.focusWidget(), Qt::Key_Return);
            closed = !dialog.isVisible();
        };
        QVERIFY(w.salvageInteractive(damaged_, d_.filePath("by-keyboard")));
        QVERIFY(readOnly);
        QVERIFY(named);
        QVERIFY(moved);
        QVERIFY(closed);
    }
};

MG_QTEST_MAIN(test_mg5385_salvage_window, TestMg5385SalvageWindow)
#include "test_mg5385_salvage_window.moc"
