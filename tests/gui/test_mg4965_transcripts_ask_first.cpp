// MG-4965: "Delete all transcripts" and "Delete the kept transcripts" ask first and name what goes; Enter, Escape, closing the
// question and No delete nothing (ruling 299). The real question box, offscreen. Invented transcripts in a fresh temporary
// folder; no provider, no key.
#include "mg_test_main.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <map>
#include <memory>

#include "mainwindow.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/transcripts.h"
#include "provider_studio.h"

using namespace mg;
using namespace mg::gui;

namespace {
class NoKeys : public qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return Result<bool>::fail("cred.none", "this test keeps no key"); }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "none (test)"; }
};

enum class Answer { Enter, Escape, Close, No, Yes };
const Answer kAnswers[] = {Answer::Enter, Answer::Escape, Answer::Close, Answer::No, Answer::Yes};

// Answers each question box the way a person does and keeps its text.
struct Person {
    explicit Person(Answer answer) {
        timer.setInterval(10);
        QObject::connect(&timer, &QTimer::timeout, [this, answer] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || !box->isVisible() || box->property("mgAnswered").toBool()) return;
            box->setProperty("mgAnswered", true);
            asked << box->text();
            QWidget* focus = box->focusWidget() ? box->focusWidget() : box;
            switch (answer) {
            case Answer::Enter: QTest::keyClick(focus, Qt::Key_Return); break;
            case Answer::Escape: QTest::keyClick(focus, Qt::Key_Escape); break;
            case Answer::Close: box->close(); break;
            case Answer::No: box->button(QMessageBox::No)->click(); break;
            case Answer::Yes: box->button(QMessageBox::Yes)->click(); break;
            }
        });
        timer.start();
    }
    QTimer timer;
    QStringList asked;
};

using Files = std::map<QString, QByteArray>;

// A studio window over a temporary folder that already holds transcripts.
struct Studio {
    QTemporaryDir d;
    QDateTime now;
    QString dir;
    std::unique_ptr<MainWindow> w;

    Studio() : now(QDateTime::currentDateTimeUtc()), dir(d.filePath("transcripts")) {
        now.setTime(QTime(now.time().hour(), now.time().minute(), now.time().second()));  // entries are stored in whole seconds
    }
    QSettings ini() const { return QSettings(d.filePath("settings.ini"), QSettings::IniFormat); }
    void retention(int days, bool declined) {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        s.setValue("studio/version", 1);
        s.setValue("studio/transcriptRetentionDays", days);
        if (!declined) {
            s.setValue("studio/transcriptRetentionConfirmedDays", days);
            return;
        }
        s.setValue("studio/transcriptRetentionDeclinedDays", days);  // the person said no earlier
        s.setValue("studio/transcriptRetentionDeclinedAt", now.toString(Qt::ISODateWithMs));
    }
    void entry(const QString& session, int daysAgo) const {
        qt::TranscriptStore writer(dir, 365, qt::defaultPrivacyPolicy());
        QVERIFY(writer.append({session, now.addDays(-daysAgo), "p", "m", "q", "a"}).value());
    }
    void foreignFile() const {
        QFile f(QDir(dir).filePath("notes.json"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"({"title":"mine"})");
    }
    void open() {
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = std::make_shared<NoKeys>();
        o.credentialTarget = "MidiGenesis/test/mg4965";
        w = std::make_unique<MainWindow>(o);
        QTest::qWait(30);  // whatever the start still has to ask
    }
    ProviderStudio* page() const { return w->providerStudio(); }
    QPushButton* button(const char* name) const { return page()->findChild<QPushButton*>(QLatin1String(name)); }
    Files files() const {
        Files out;
        for (const auto& name : QDir(dir).entryList(QDir::Files)) {
            QFile f(QDir(dir).filePath(name));
            if (f.open(QIODevice::ReadOnly)) out[name] = f.readAll();
        }
        return out;
    }
    QStringList sessions() const { return qt::TranscriptStore(dir, 365, qt::defaultPrivacyPolicy()).sessions(); }
    QString day(int daysAgo) const { return now.addDays(-daysAgo).toLocalTime().date().toString(Qt::ISODate); }
};
}  // namespace

class TestMg4965TranscriptsAskFirst : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void allAsksFirst();
    void keptAsksFirst();
    void keptQuestionReadsWell();
    void nothingStoredNoQuestion();
    void changeWhileOpenAsksAgain();
    void allClearsTheKeptCount();
};

// Planted faults: 4965-all-without-question, 4965-yes-is-preset, 4965-refusal-not-said.
void TestMg4965TranscriptsAskFirst::allAsksFirst() {
    for (const Answer a : kAnswers) {
        Studio s;
        s.retention(30, false);
        s.entry("one", 9);
        s.entry("one", 5);
        s.entry("two", 2);
        s.foreignFile();
        s.open();
        const Files before = s.files();
        QCOMPARE(int(before.size()), 3);
        Person person(a);
        s.button("studioDeleteTranscripts")->click();
        QCOMPARE(person.asked.size(), 1);
        const QString q = person.asked.front();
        QCOMPARE(q, QString("Delete all 3 stored transcripts? MidiGenesis can't bring them back. The music, its history, candidates and the audit records are kept."));
        const QString note = s.page()->transcriptNoteText();
        if (a != Answer::Yes) {
            QVERIFY(s.files() == before);
            QVERIFY2(note.contains("Nothing was deleted."), qPrintable(note));
            continue;
        }
        QCOMPARE(int(s.files().size()), 1);
        QVERIFY(s.files().at("notes.json") == before.at("notes.json"));
        QVERIFY2(note.contains("3 stored transcripts deleted.") && note.contains("notes.json"), qPrintable(note));
    }
}

// Planted faults: 4965-kept-without-question, 4965-yes-is-preset, 4965-refusal-not-said.
void TestMg4965TranscriptsAskFirst::keptAsksFirst() {
    for (const Answer a : kAnswers) {
        Studio s;
        s.retention(7, true);
        s.entry("ten", 10);
        s.entry("twenty", 20);
        s.entry("mixed", 15);
        s.entry("mixed", 1);
        s.entry("recent", 1);
        s.open();
        QCOMPARE(s.page()->keptTranscriptEntries(), 3);
        const Files before = s.files();
        QCOMPARE(int(before.size()), 4);
        const QString answered = s.ini().value("studio/transcriptRetentionDeclinedAt").toString();
        QVERIFY(!answered.isEmpty());
        QVERIFY(!s.button("studioDeleteKeptTranscripts")->isHidden());
        Person person(a);
        s.button("studioDeleteKeptTranscripts")->click();
        QCOMPARE(person.asked.size(), 1);
        const QString q = person.asked.front();
        QCOMPARE(q, QString("Delete 3 kept transcript entries now? 2 files in %1 are deleted and 1 is shortened. The entries are dated %2 to %3. "
                            "MidiGenesis can't bring them back. Musical work is not touched.")
                        .arg(QDir::toNativeSeparators(s.dir), s.day(20), s.day(10)));
        const QSettings after = s.ini();
        if (a != Answer::Yes) {
            QVERIFY(s.files() == before);
            QCOMPARE(s.page()->keptTranscriptEntries(), 3);
            QVERIFY(!s.button("studioDeleteKeptTranscripts")->isHidden());
            QCOMPARE(after.value("studio/transcriptRetentionDeclinedAt").toString(), answered);  // the earlier no stays as it was
            QVERIFY(!after.contains("studio/transcriptRetentionConfirmedDays"));
            QVERIFY2(s.page()->transcriptNoteText().contains("Nothing was deleted."), qPrintable(s.page()->transcriptNoteText()));
            continue;
        }
        QCOMPARE(s.sessions(), (QStringList{"mixed", "recent"}));
        QCOMPARE(int(qt::TranscriptStore(s.dir, 365, qt::defaultPrivacyPolicy()).load("mixed").size()), 1);
        QCOMPARE(s.page()->keptTranscriptEntries(), 0);
        QCOMPARE(after.value("studio/transcriptRetentionConfirmedDays").toInt(), 7);
    }
}

// The question stays a sentence when no file is shortened, none is deleted, or one entry goes.
void TestMg4965TranscriptsAskFirst::keptQuestionReadsWell() {
    for (const int what : {0, 1, 2}) {
        Studio s;
        s.retention(7, true);
        s.entry("one", 10);
        if (what == 0) s.entry("two", 20);
        if (what == 1) s.entry("one", 1);
        s.open();
        Person person(Answer::No);
        s.button("studioDeleteKeptTranscripts")->click();
        QCOMPARE(person.asked.size(), 1);
        const QString folder = QDir::toNativeSeparators(s.dir);
        QCOMPARE(person.asked.front(),
                 what == 0 ? QString("Delete 2 kept transcript entries now? 2 files in %1 are deleted. The entries are dated %2 to %3. MidiGenesis can't "
                                     "bring them back. Musical work is not touched.").arg(folder, s.day(20), s.day(10))
                           : QString("Delete 1 kept transcript entry now? 1 file in %1 is %2. The entry is dated %3. MidiGenesis can't bring it back. "
                                     "Musical work is not touched.").arg(folder, what == 1 ? "shortened" : "deleted", s.day(10)));
    }
}

void TestMg4965TranscriptsAskFirst::nothingStoredNoQuestion() {
    Studio s;
    s.retention(30, false);
    QVERIFY(QDir().mkpath(s.dir));
    s.foreignFile();
    s.open();
    Person person(Answer::Yes);
    s.button("studioDeleteTranscripts")->click();
    QVERIFY2(person.asked.isEmpty(), qPrintable(person.asked.join(" | ")));
    QCOMPARE(int(s.files().size()), 1);
    QVERIFY2(s.page()->transcriptNoteText().contains("0 stored transcripts deleted."), qPrintable(s.page()->transcriptNoteText()));
}

// A reply writes a transcript while the question is open: a yes to the old numbers deletes nothing, and the question comes again.
// Planted fault: 4965-no-second-look.
void TestMg4965TranscriptsAskFirst::changeWhileOpenAsksAgain() {
    for (const bool second : {false, true}) {
        Studio s;
        s.retention(30, false);
        s.entry("one", 5);
        s.open();
        QStringList asked;
        s.page()->setTranscriptDeleteConfirmation([&](const QString& q) {
            asked << q;
            if (asked.size() > 1) return second;
            s.entry("late", 0);
            s.entry("expired", 40);
            s.page()->expireTranscripts();  // the hourly check waits while the question is open
            return true;
        });
        s.button("studioDeleteTranscripts")->click();
        QCOMPARE(asked.size(), 2);
        QVERIFY2(asked[0].contains("Delete all 1 stored transcripts?"), qPrintable(asked[0]));
        QVERIFY2(asked[1].contains("Delete all 3 stored transcripts?"), qPrintable(asked[1]));
        QCOMPARE(s.sessions(), second ? QStringList{} : (QStringList{"expired", "late", "one"}));
    }
}

// Planted fault: 4965-kept-count-stays.
void TestMg4965TranscriptsAskFirst::allClearsTheKeptCount() {
    Studio s;
    s.retention(7, true);
    s.entry("ten", 10);
    s.entry("recent", 1);
    s.open();
    QCOMPARE(s.page()->keptTranscriptEntries(), 1);
    Person person(Answer::Yes);
    s.button("studioDeleteTranscripts")->click();
    QCOMPARE(person.asked.size(), 1);
    QVERIFY(s.sessions().isEmpty());
    QCOMPARE(s.page()->keptTranscriptEntries(), 0);
    QVERIFY(s.button("studioDeleteKeptTranscripts")->isHidden());
}

MG_QTEST_MAIN(test_mg4965_transcripts_ask_first, TestMg4965TranscriptsAskFirst)
#include "test_mg4965_transcripts_ask_first.moc"
