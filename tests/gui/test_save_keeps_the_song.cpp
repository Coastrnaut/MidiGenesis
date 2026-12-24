// MG-4434: an unsaved song that gets its first file, by closing the studio, File > New or Save, is the song that is written.
// A Compose job that ends while the question or the file window is open puts another song in the window: then nothing is
// written, closed or replaced, the window says so, and Undo gives the first song. Offscreen, through the window's own close,
// menu, button, question and file window; the Compose job is offline.
// MG-4457: and the file of a song is not written with another song that came after it.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLineEdit>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <thread>

#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "panels.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition piece(const std::string& title, int notes) {
    Composition c;
    c.title = title;
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int n = 0; n < notes; ++n) t.notes.push_back({c.allocateId(), Tick(n) * 480, 400, 60 + n % 12, 90});
    c.tracks.push_back(t);
    return c;
}

QByteArray bytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

bool write(const QString& path, const QByteArray& text) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(text) == text.size();
}

std::string fileSong(const QString& path) {
    const auto saved = loadProject(path.toStdString());
    return saved.ok() ? toJson(saved.value()).dump() : std::string("no project: ") + saved.error().message;
}

// Answers the question about the unsaved song and chooses the file, as a person does; notes how often each came.
class Person {
public:
    Person(QMessageBox::StandardButton a, const QString& f) : answer(a), file(f) {
        poll_.setInterval(5);
        QObject::connect(&poll_, &QTimer::timeout, [this] { look(); });
        poll_.start();
    }
    QMessageBox::StandardButton answer;
    QString file;  // empty: the file window is closed without a file
    int asked = 0;
    int fileWindows = 0;
    QString suggested;  // the name that the last file window came with
    std::function<void(int)> whileAsked;
    std::function<void()> whileChoosing;

private:
    void look() {
        QWidget* top = QApplication::activeModalWidget();
        if (!top || top == last_) return;
        if (auto* dialog = qobject_cast<QFileDialog*>(top)) {
            last_ = dialog;
            ++fileWindows;
            if (const auto* name = dialog->findChild<QLineEdit*>()) suggested = name->text();
            if (whileChoosing) whileChoosing();
            if (file.isEmpty()) {
                dialog->reject();
                return;
            }
            dialog->setDirectory(QFileInfo(file).absolutePath());
            if (auto* name = dialog->findChild<QLineEdit*>()) name->setText(QFileInfo(file).fileName());
            // Queued: for an existing file the window asks once more, and this timer answers that only when it is not inside its own slot.
            QMetaObject::invokeMethod(dialog, "accept", Qt::QueuedConnection);
            return;
        }
        auto* box = qobject_cast<QMessageBox*>(top);
        if (!box) return;
        last_ = box;
        if (box->button(QMessageBox::Save) && box->button(QMessageBox::Discard)) {
            ++asked;
            if (whileAsked) whileAsked(asked);
            box->button(answer)->click();
        } else if (auto* yes = box->button(QMessageBox::Yes)) {
            yes->click();  // the file window asks whether the existing file may be replaced
        }
    }
    QTimer poll_;
    QPointer<QWidget> last_;
};

enum Way { Close, New, Save };

// A window with an unsaved song of two steps that has no file.
struct Stage {
    QTemporaryDir d;
    std::unique_ptr<MainWindow> w;
    QString file, journal;
    std::string mine, before;  // the song shown, and the one Undo gives
    QByteArray journalBytes;
    std::shared_ptr<std::atomic<bool>> mayEnd;  // the running Compose job waits for it
    bool ready = false;

    Stage() {
        file = d.filePath("mine.mgproj");
        journal = d.filePath("recovery.mgj");
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = journal;
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        w = std::make_unique<MainWindow>(o);
        w->show();
        doc()->setComposition(piece("My song", 5), "Compose");
        before = shown();
        if (!edit()) return;
        mine = shown();
        if (!w->runAutosave().ok()) return;
        journalBytes = bytes(journal);
        ready = unsaved() && doc()->path().isEmpty() && !doc()->attached() && !journalBytes.isEmpty();
    }
    ~Stage() {
        if (mayEnd) mayEnd->store(true);
    }

    StudioDocument* doc() const { return w->document(); }
    std::string shown() const { return toJson(doc()->comp()).dump(); }
    bool unsaved() const { return doc()->dirty() && w->windowTitle().endsWith("*"); }
    bool edit() const {
        return doc()->apply("edit", [](Composition& c) {
            c.tracks[0].notes[0].pitch = 72;
            return okStatus();
        });
    }
    void startCompose(const std::string& title) {
        mayEnd = std::make_shared<std::atomic<bool>>(false);
        const auto gate = mayEnd;
        w->startComposeJob("Compose", [gate, title](JobContext job) -> Result<Composition> {
            while (!gate->load() && !job.cancel->load()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
            return piece(title, 3);
        });
    }
    // The running Compose job ends and its song takes the place of the one shown.
    bool composeEnds(const std::string& title) const {
        mayEnd->store(true);
        return QTest::qWaitFor([&] { return doc()->comp().title == title; }, 20000);
    }
    // The song shown is saved as `file`; then Compose puts another one in its place.
    bool composeOverSavedSong(const std::string& title) {
        if (!w->saveProjectAs(file).ok() || doc()->path() != file) return false;
        startCompose(title);
        return composeEnds(title) && unsaved();
    }
    bool go(int way) const {  // true when the way went to its end
        if (way == Close) return w->close();
        w->findChild<QAction*>(way == New ? "actionNew" : "actionSave")->trigger();
        return way == New ? doc()->comp().tracks.empty() : !doc()->dirty();
    }
    // "" when the composed song is shown, unsaved and without a file, and one Undo gives the first song.
    QString firstSongKept() {
        if (doc()->comp().title != "Composed meanwhile") return QStringLiteral("the song shown is ") + QString::fromStdString(doc()->comp().title);
        if (!unsaved()) return QStringLiteral("the song shown counts as saved");
        if (!doc()->path().isEmpty()) return QStringLiteral("the song shown has a file");
        if (QFileInfo::exists(file)) return QStringLiteral("a file was written");
        if (bytes(journal) != journalBytes) return QStringLiteral("the recovery journal changed");
        doc()->undo();
        return shown() == mine ? QString() : QStringLiteral("Undo does not give the first song");
    }
};

const QString kChanged = QStringLiteral("Not saved: the song changed while you chose the file.");
}  // namespace

class TestSaveKeepsTheSong : public QObject {
    Q_OBJECT
private slots:
    // US1: the studio stays open, nothing is written, the next close asks again, and the first song can be saved.
    void closingKeepsTheSong() {
        Stage s;
        QVERIFY(s.ready);
        s.startCompose("Composed meanwhile");
        Person person(QMessageBox::Save, s.file);
        bool ended = false;
        person.whileChoosing = [&] { ended = s.composeEnds("Composed meanwhile"); };
        QVERIFY2(!s.go(Close), "the studio closed");
        QVERIFY(ended);
        QCOMPARE(person.asked, 1);
        QCOMPARE(person.fileWindows, 1);
        QVERIFY(s.w->isVisible());
        QCOMPARE(s.w->statusText(), kChanged + " The studio stays open.");

        person.whileChoosing = {};
        person.answer = QMessageBox::Cancel;
        QVERIFY(!s.go(Close));
        QCOMPARE(person.asked, 2);  // the song shown now is unsaved too
        const QString kept = s.firstSongKept();
        QVERIFY2(kept.isEmpty(), qPrintable(kept));

        person.answer = QMessageBox::Save;
        QVERIFY(s.go(Close));
        QCOMPARE(fileSong(s.file), s.mine);
    }
    // US1: without a change Save writes the song shown, the library lists it, and the studio closes.
    void closingWithoutAChangeSaves() {
        Stage s;
        QVERIFY(s.ready);
        Person person(QMessageBox::Save, s.file);
        QVERIFY(s.go(Close));
        QCOMPARE(person.asked, 1);
        QCOMPARE(fileSong(s.file), s.mine);
        QVERIFY(!QFileInfo::exists(s.journal));
        QCOMPARE(s.w->library()->rows(), 1);
        QCOMPARE(QFileInfo(s.w->library()->pathAt(0)).canonicalFilePath(), QFileInfo(s.file).canonicalFilePath());
    }
    // US1: no file, or one that cannot be written: the studio stays open and says why.
    void closingWithoutAFileSaysWhy_data() {
        QTest::addColumn<bool>("chosen");
        QTest::newRow("no file") << false;
        QTest::newRow("a file that cannot be written") << true;
    }
    void closingWithoutAFileSaysWhy() {
        QFETCH(bool, chosen);
        Stage s;
        QVERIFY(s.ready);
        const QString plain = s.d.filePath("plain.txt");
        QVERIFY(write(plain, "a file is no folder"));
        if (chosen) s.w->setSavePathProvider([plain] { return plain + "/mine.mgproj"; });
        Person person(QMessageBox::Save, QString());
        QVERIFY(!s.go(Close));
        QCOMPARE(person.asked, 1);
        const QString said = s.w->statusText();
        QVERIFY2(said.startsWith("Not saved: ") && said.endsWith(". The studio stays open."), qPrintable(said));
        QCOMPARE(said.contains("no file was chosen"), !chosen);
        QVERIFY(s.unsaved() && s.doc()->path().isEmpty());
        QCOMPARE(s.shown(), s.mine);
        QCOMPARE(bytes(s.journal), s.journalBytes);
        s.doc()->undo();
        QCOMPARE(s.shown(), s.before);
    }
    // An existing file that was chosen is not touched when the song changed.
    void chosenFileIsNotTouched() {
        Stage s;
        QVERIFY(s.ready);
        QVERIFY(write(s.file, "an older song"));
        s.startCompose("Composed meanwhile");
        Person person(QMessageBox::Save, s.file);
        person.whileChoosing = [&] { (void)s.composeEnds("Composed meanwhile"); };
        QVERIFY(!s.go(Close));
        QCOMPARE(person.fileWindows, 1);
        QCOMPARE(s.doc()->comp().title, std::string("Composed meanwhile"));
        QCOMPARE(bytes(s.file), QByteArray("an older song"));
        QCOMPARE(s.w->statusText(), kChanged + " The studio stays open.");
    }
    // US1, US2: an answer about another song does not count; the question comes again for the song shown now, each time.
    void questionComesAgain_data() {
        QTest::addColumn<int>("way");
        QTest::addColumn<bool>("save");
        QTest::addColumn<bool>("ownFile");
        for (const bool ownFile : {false, true})
            for (const int way : {int(Close), int(New)})
                for (const bool save : {true, false})
                    QTest::addRow("%s, %s%s", way == Close ? "closing" : "File > New", save ? "Save" : "Discard", ownFile ? ", a song with a file" : "")
                        << way << save << ownFile;
    }
    void questionComesAgain() {
        QFETCH(int, way);
        QFETCH(bool, save);
        QFETCH(bool, ownFile);
        Stage s;
        QVERIFY(s.ready);
        if (ownFile) {  // the file holds the song before the last edit
            s.doc()->undo();
            QVERIFY(s.w->saveProjectAs(s.file).ok());
            QVERIFY(s.edit());
            QCOMPARE(s.shown(), s.mine);
        }
        const QByteArray inFile = bytes(s.file);
        s.startCompose("Composed first");
        Person person(save ? QMessageBox::Save : QMessageBox::Discard, s.file);
        person.whileAsked = [&](int n) {
            if (n == 1) (void)s.composeEnds("Composed first");
            if (n == 2) {
                s.startCompose("Composed second");
                (void)s.composeEnds("Composed second");
            }
            if (n == 3) person.answer = QMessageBox::Cancel;
        };
        QVERIFY(!s.go(way));
        QCOMPARE(person.asked, 3);
        QCOMPARE(person.fileWindows, 0);
        QCOMPARE(QFileInfo::exists(s.file), ownFile);
        QCOMPARE(bytes(s.file), inFile);  // the composed song is not written over the song's own file
        QVERIFY(s.w->isVisible() && s.unsaved());
        QCOMPARE(s.doc()->comp().title, std::string("Composed second"));
        s.doc()->undo();
        s.doc()->undo();
        QCOMPARE(s.shown(), s.mine);
    }

    // US2: no empty song comes, nothing is written, and the words are true.
    void newKeepsTheSong() {
        Stage s;
        QVERIFY(s.ready);
        s.startCompose("Composed meanwhile");
        Person person(QMessageBox::Save, s.file);
        person.whileChoosing = [&] { (void)s.composeEnds("Composed meanwhile"); };
        QVERIFY2(!s.go(New), "an empty song came");
        QCOMPARE(person.asked, 1);
        QCOMPARE(person.fileWindows, 1);
        QCOMPARE(s.w->statusText(), kChanged + " Nothing was replaced.");
        const QString kept = s.firstSongKept();
        QVERIFY2(kept.isEmpty(), qPrintable(kept));
    }
    void newWithoutAChangeSaves() {
        Stage s;
        QVERIFY(s.ready);
        Person person(QMessageBox::Save, s.file);
        QVERIFY(s.go(New));
        QCOMPARE(person.asked, 1);
        QCOMPARE(fileSong(s.file), s.mine);
    }

    // US3: File > Save and the button of the Compose page.
    void firstSaveKeepsTheSong_data() {
        QTest::addColumn<bool>("button");
        QTest::newRow("File > Save") << false;
        QTest::newRow("Save song on the Compose page") << true;
    }
    void firstSaveKeepsTheSong() {
        QFETCH(bool, button);
        Stage s;
        QVERIFY(s.ready);
        const auto save = [&] {
            if (button) s.w->studioShell()->composePage()->saveButton()->click();
            else (void)s.go(Save);
        };
        s.startCompose("Composed meanwhile");
        Person person(QMessageBox::Save, s.file);
        person.whileChoosing = [&] { (void)s.composeEnds("Composed meanwhile"); };
        save();
        QCOMPARE(person.fileWindows, 1);
        QCOMPARE(s.w->statusText(), kChanged);
        const QString kept = s.firstSongKept();
        QVERIFY2(kept.isEmpty(), qPrintable(kept));
        person.whileChoosing = {};
        save();
        QCOMPARE(fileSong(s.file), s.mine);
        QVERIFY(!s.doc()->dirty());
        QCOMPARE(person.asked, 0);
    }
    // A song that has a file is written there; no file window comes.
    void songWithAFileIsWrittenThere_data() {
        QTest::addColumn<int>("way");
        QTest::newRow("closing") << int(Close);
        QTest::newRow("File > New") << int(New);
        QTest::newRow("File > Save") << int(Save);
    }
    void songWithAFileIsWrittenThere() {
        QFETCH(int, way);
        Stage s;
        QVERIFY(s.ready);
        s.doc()->undo();
        QVERIFY(s.w->saveProjectAs(s.file).ok());
        QCOMPARE(fileSong(s.file), s.before);
        QVERIFY(s.edit());
        const std::string changed = s.shown();
        Person person(QMessageBox::Save, s.d.filePath("another.mgproj"));
        QVERIFY(s.go(way));
        QCOMPARE(person.fileWindows, 0);
        QCOMPARE(person.asked, way == Save ? 0 : 1);
        QCOMPARE(fileSong(s.file), changed);
    }

    // MG-4457 US1: Compose replaced a song that has a file: the composed song gets a file of its own.
    void composedSongAsksForAPlace_data() {
        QTest::addColumn<int>("way");
        QTest::newRow("closing") << int(Close);
        QTest::newRow("File > New") << int(New);
        QTest::newRow("File > Save") << int(Save);
    }
    void composedSongAsksForAPlace() {
        QFETCH(int, way);
        Stage s;
        QVERIFY(s.ready);
        QVERIFY(s.composeOverSavedSong("Composed later"));
        const QByteArray old = bytes(s.file);
        const std::string composed = s.shown();
        const QString another = s.d.filePath("another.mgproj");
        Person person(QMessageBox::Save, another);
        QVERIFY(s.go(way));
        QCOMPARE(bytes(s.file), old);
        QCOMPARE(person.fileWindows, 1);
        QCOMPARE(person.asked, way == Save ? 0 : 1);
        QCOMPARE(person.suggested, QString());
        QCOMPARE(fileSong(another), composed);
        QCOMPARE(fileSong(s.file), s.mine);
    }
    void composedSongWithoutAPlace() {
        Stage s;
        QVERIFY(s.ready);
        QVERIFY(s.composeOverSavedSong("Composed later"));
        const QByteArray old = bytes(s.file);
        Person person(QMessageBox::Save, QString());
        QVERIFY(!s.go(Save));
        QCOMPARE(person.fileWindows, 1);
        QCOMPARE(bytes(s.file), old);
        QVERIFY(s.unsaved());
    }
    // MG-4457 US2: Undo and Redo go to another song, so neither file is written with the other song.
    void undoneComposeAsksForAPlace() {
        Stage s;
        QVERIFY(s.ready);
        QVERIFY(s.composeOverSavedSong("Composed later"));
        const QByteArray old = bytes(s.file);
        const QString another = s.d.filePath("another.mgproj");
        QVERIFY(s.w->saveProjectAs(another).ok());
        const QByteArray composed = bytes(another);

        Person person(QMessageBox::Save, QString());
        s.doc()->undo();
        QCOMPARE(s.shown(), s.mine);
        QVERIFY(!s.go(Save));
        QCOMPARE(person.fileWindows, 1);
        QCOMPARE(bytes(another), composed);

        QVERIFY(s.w->saveProjectAs(s.d.filePath("third.mgproj")).ok());
        s.doc()->redo();
        QCOMPARE(s.doc()->comp().title, std::string("Composed later"));
        QVERIFY(!s.go(Save));
        QCOMPARE(person.fileWindows, 2);
        QCOMPARE(fileSong(s.d.filePath("third.mgproj")), s.mine);
        QCOMPARE(bytes(another), composed);
        QCOMPARE(bytes(s.file), old);
    }
    // MG-4457 US3: an edit, its Undo and its Redo keep the file, in the first song and in the composed one.
    void editsKeepTheFile() {
        Stage s;
        QVERIFY(s.ready);
        s.doc()->undo();
        QVERIFY(s.w->saveProjectAs(s.file).ok());
        Person person(QMessageBox::Save, s.d.filePath("never.mgproj"));
        for (const auto step : {&StudioDocument::redo, &StudioDocument::undo, &StudioDocument::redo}) {
            (s.doc()->*step)();
            QVERIFY(s.go(Save));
            QCOMPARE(fileSong(s.file), s.shown());
        }
        QVERIFY(s.composeOverSavedSong("Composed later"));
        const QString another = s.d.filePath("another.mgproj");
        QVERIFY(s.w->saveProjectAs(another).ok());
        QVERIFY(s.edit());
        QVERIFY(s.go(Save));
        QCOMPARE(fileSong(another), s.shown());
        QCOMPARE(fileSong(s.file), s.mine);
        QCOMPARE(person.fileWindows, 0);
    }
    void failedComposeKeepsTheFile() {
        Stage s;
        QVERIFY(s.ready);
        QVERIFY(s.w->saveProjectAs(s.file).ok());
        bool ended = false;
        connect(s.w->jobs(), &JobManager::jobFinished, this, [&] { ended = true; });
        s.w->startComposeJob("Compose", [](JobContext) { return Result<Composition>::fail("test.failed", "no song"); });
        QTRY_VERIFY(ended);
        QCOMPARE(s.shown(), s.mine);
        QCOMPARE(s.doc()->path(), s.file);
    }

    // FR-010: an export writes a copy; the song that came meanwhile stays unsaved and the first one is one Undo away.
    void exportsLeaveTheSongUnsaved_data() {
        QTest::addColumn<QString>("action");
        for (const char* action : {"actionExportBundle", "actionExportProductionMidi", "actionExportPlannedMidi"}) QTest::newRow(action) << QString(action);
    }
    void exportsLeaveTheSongUnsaved() {
        QFETCH(QString, action);
        Stage s;
        QVERIFY(s.ready);
        const QString out = s.d.filePath("exports");
        QVERIFY(QDir().mkpath(out));
        s.startCompose("Composed meanwhile");
        int chosen = 0;
        const auto choose = [&](const QString& where) {
            ++chosen;
            return s.composeEnds("Composed meanwhile") ? where : QString();
        };
        s.w->setExportFolderProvider([&] { return choose(out); });
        s.w->setMidiFilePathProvider([&] { return choose(out + "/song.mid"); });
        s.w->findChild<QAction*>(action)->trigger();
        QCOMPARE(chosen, 1);
        QVERIFY2(!QDir(out).isEmpty(), qPrintable(s.w->statusText()));
        const QString kept = s.firstSongKept();
        QVERIFY2(kept.isEmpty(), qPrintable(kept));
    }
};

MG_QTEST_MAIN(test_save_keeps_the_song, TestSaveKeepsTheSong)
#include "test_save_keeps_the_song.moc"
