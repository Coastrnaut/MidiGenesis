// MG-4499: a recording belongs to its song. Another song is opened only after the person has decided about the recording, no track of
// it is armed by itself, and Keep never writes into it (real window, mock MIDI input, offscreen; the AI way uses a mock reply).
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <algorithm>
#include <fstream>
#include <memory>
#include <sstream>

#include "../support/make_song_folder.h"
#include "ai_new_song_window.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "ai_verb_transport.h"
#include "brief_panel.h"
#include "mainwindow.h"
#include "midi_recorder.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/qt/midi_devices.h"
#include "midigenesis/shell/start_screen.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "notification_area.h"
#include "panels.h"
#include "quick_start_wizard.h"
#include "simple_compose_page.h"
#include "start_screen.h"
#include "studio_shell.h"
#include "take_review_dialog.h"

using namespace mg;
using namespace mg::gui;
using mg::qt::MockMidiInputPort;

namespace {
class MockReply : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("Mock model"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest&) override {
        std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/replies/create_valid.txt", std::ios::binary);
        std::ostringstream s;
        s << f.rdbuf();
        VerbSendResult r;
        r.ok = true;
        r.reply = s.str();
        return r;
    }
    void cancel() override {}
    void recordOutcome(const ai::verbs::VerbOutcome&) override {}
};

// Every song has the same numbers of tracks.
Composition piece(const std::string& title, double bpm = 120, int ppq = 480) {
    Composition c;
    c.title = title;
    c.timeMap = TimeMap{ppq};
    c.timeMap.setTempo(0, bpm);
    for (const char* name : {"Piano", "Bass"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.channel = static_cast<int>(c.tracks.size());
        t.notes.push_back({c.allocateId(), 0, 240, 48, 80});
        c.tracks.push_back(t);
    }
    return c;
}
std::string dump(const Composition& c) { return toJson(c).dump(); }
bool write(const QString& path, const QByteArray& bytes) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
}

// Answers the questions of the window: the one about the recording with `take`, the one about an unsaved song with Discard.
struct Person {
    QString take = QStringLiteral("Go back");
    QMessageBox::StandardButton unsaved = QMessageBox::Discard;
    QStringList asked;  // "take: ..." or "song: ...", in the order in which they came
    QPointer<QMessageBox> answered;
    QTimer watch;
    Person() {
        QObject::connect(&watch, &QTimer::timeout, &watch, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || !box->isVisible() || box == answered) return;
            answered = box;
            const bool aboutTake = box->objectName() == QLatin1String("recordedTakeDropBox");
            asked << (aboutTake ? QStringLiteral("take: ") : QStringLiteral("song: ")) + box->text();
            if (aboutTake && take == QLatin1String("Escape")) {
                QTest::keyClick(box, Qt::Key_Escape);
                return;
            }
            if (!aboutTake)
                if (auto* empty = box->findChild<QAbstractButton*>("newEmptyThisSongButton")) return empty->click();
            for (QAbstractButton* b : box->buttons())
                if (b->text().remove('&') == take && aboutTake) return b->click();
            if (QAbstractButton* discard = aboutTake ? nullptr : box->button(unsaved)) return discard->click();
            asked << QStringLiteral("no answer to: ") + box->text();
            box->reject();
        });
        watch.start(10);
    }
    int takes() const { return int(asked.filter(QStringLiteral("take: ")).size()); }
};

const char* const kWays[] = {"project file", "recent song", "library", "import MIDI", "song text", "New", "New song", "AI song", "composed song", "song folder"};
constexpr int kProjectFile = 0, kNew = 5, kComposed = 8, kFolder = 9;

struct Studio {
    QTemporaryDir d, songs;
    bool inFolder;
    MockMidiInputPort* mock = nullptr;
    std::shared_ptr<qt::MockMidiOutputPort::Log> sent;
    std::int64_t outputMs = 0;  // the clock of the MIDI output
    Person person;
    std::unique_ptr<MainWindow> w;

    explicit Studio(bool folder = false, const QString& shell = QStringLiteral("studio2")) : inFolder(folder) {
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = shell;
        if (folder) o.workspaceDir = d.filePath("Morning song");
        o.midiInputPortFactory = [this] {
            auto p = std::make_unique<MockMidiInputPort>();
            p->setDevices({"Keys A"});
            mock = p.get();
            return std::unique_ptr<qt::MidiInputPort>(std::move(p));
        };
        o.midiOutputPortFactory = [this] {
            auto p = std::make_unique<qt::MockMidiOutputPort>();
            p->setDevices({"Module"});
            p->setClock([this] { return outputMs; });
            sent = p->log();
            return std::unique_ptr<qt::MidiOutputPort>(std::move(p));
        };
        w = std::make_unique<MainWindow>(o);
        w->midiOutput()->setClock([this] { return outputMs; });
        if (w->studioShell()) w->studioShell()->setNewSongFolder(songs.path());
        w->show();
        (void)doc()->loadSong(piece("Morning song"), "test");
        if (!folder) (void)doc()->save(d.filePath("morning.mgproj"));
        w->setNewSongDecider([] { return 1; });  // unsaved: go on without saving
        (void)w->midiInput()->choose("Keys A");
        other(piece("Other song", 60));
    }
    ~Studio() { clearVerbRoute("api"); }

    void other(const Composition& c) {
        (void)saveProject(d.filePath("other.mgproj").toStdString(), c);
        (void)write(d.filePath("composition.json"), QByteArray::fromStdString(dump(c)));
    }
    StudioDocument* doc() const { return w->document(); }
    MidiRecorder* rec() const { return w->midiRecorder(); }
    StableId track(int i) const { return doc()->comp().tracks[std::size_t(i)].id; }
    const std::vector<Note>& notes(int i) const { return doc()->comp().tracks[std::size_t(i)].notes; }
    QString title() const { return QString::fromStdString(doc()->comp().title); }
    QString status() const { return w->statusBar()->currentMessage(); }
    void press(const char* action) { w->findChild<QAction*>(QLatin1String(action))->trigger(); }
    void arm(int i) {
        if (rec()->armed()) press("actionRecordArm");
        w->pianoRoll()->setTrack(track(i));
        press("actionRecordArm");
    }
    void note(int pitch, int on, int off) {
        const auto o = rec()->originMs();
        mock->inject(midi::live::packShort(0x90, pitch, 100), o + on);
        mock->inject(midi::live::packShort(0x80, pitch, 0), o + off);
    }
    void playThree() {
        press("actionRecord");
        note(60, 0, 400);
        note(62, 500, 900);
        note(64, 1000, 1400);
        QCoreApplication::processEvents();
    }
    void take() {
        arm(0);
        playThree();
        press("actionRecord");
    }
    bool threeWait() const { return rec()->pendingTake().size() == 3; }
    void click(const char* button) { w->takeReviewDialog()->findChild<QPushButton*>(QLatin1String(button))->click(); }
    QString reviewSays() {
        QStringList all;
        for (const QLabel* l : w->takeReviewDialog()->findChildren<QLabel*>()) all << l->text();
        return all.join(QLatin1Char('\n'));
    }
    // "start+length" of the notes of a track, without the one it had at first.
    QString played(int i) const {
        QStringList out;
        for (std::size_t n = 1; n < notes(i).size(); ++n) out << QStringLiteral("%1+%2").arg(notes(i)[n].start).arg(notes(i)[n].duration);
        return out.join(QLatin1Char(' '));
    }

    int compose(const std::string& name) {
        return w->startComposeJob("Compose", [name](JobContext) -> Result<Composition> { return piece(name, 60); });
    }
    bool ended(int job) {
        const bool done = QTest::qWaitFor([&] { return w->jobs()->state(job) == QLatin1String("done"); }, 10000);
        QCoreApplication::processEvents();
        return done;
    }

    void go(int way) {
        switch (way) {
            case 0: (void)w->openProject(d.filePath("other.mgproj")); return;
            case 1: return openRecent(d.filePath("other.mgproj"));
            case 2: emit w->findChild<LibraryPanel*>()->openRequested(d.filePath("composition.json")); return;
            case 3: {
                const auto bytes = midi::writeSmf(midi::compositionToSmf(piece("Other song", 60)));
                (void)write(d.filePath("tune.mid"), QByteArray(reinterpret_cast<const char*>(bytes.data()), qsizetype(bytes.size())));
                (void)w->importMidiFile(d.filePath("tune.mid"));
                return;
            }
            case 4:
                (void)write(d.filePath("tune.txt"), "SONG \"Other song\"\nTEMPO 60\nPAT beat KIT\nkick X...X...X...X...\nSECTION \"A\" bars=2\n1-2 beat\nEND OF SONG\n");
                (void)w->importSongText(d.filePath("tune.txt"));
                return;
            case 5: press("actionNew"); return;
            case 6: return newSong();
            case 7: return aiSong();
            case 8: (void)w->useComposedSong(); return;
            default:
                (void)mgtest::newSongFolder(d.filePath("Other folder"), "Other song");
                (void)w->openSongWorkspace(d.filePath("Other folder"), "Other song");
                return;
        }
    }
    void openRecent(const QString& what) {
        QSettings recent(d.filePath("settings.recent.ini"), QSettings::IniFormat);
        shell::RecentSongs list;
        list.add(what.toStdString());
        recent.setValue(QString::fromUtf8(shell::kStartRecentKey.data(), int(shell::kStartRecentKey.size())), QString::fromStdString(list.encode()));
        recent.sync();
        press("actionStartScreen");
        StartScreenDialog* start = w->studioShell()->startScreen();
        start->recentList()->setCurrentRow(0);
        start->openRecentButton()->click();
        if (start->isVisible()) start->reject();
    }
    void newSong() {
        press("actionNewSong");
        auto* wizard = w->findChild<QuickStartWizard*>();
        wizard->findChild<QLineEdit*>("quickStartTitle")->setText("Evening song");
        composer::SongBrief brief;
        brief.prompt = "A calm song";
        wizard->briefPanel()->setBrief(brief);
        wizard->findChild<QLineEdit*>("quickStartParent")->setText(songs.path());
        wizard->findChild<QCheckBox*>("quickStartPlanNow")->setChecked(false);
        for (int i = 0; i < 3; ++i) (void)wizard->next();
        (void)wizard->createSong();
        wizard->cancelWizard();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);  // a second wizard is another one
    }
    void aiSong() {
        VerbRoute route;
        route.chosen = [] { return true; };
        route.transport = [] { return std::static_pointer_cast<VerbTransport>(std::make_shared<MockReply>()); };
        setVerbRoute("api", route);
        SimpleComposePage* page = w->studioShell()->composePage();
        page->promptEdit()->setPlainText("an industrial metal song at 140 BPM");
        (void)page->create();
        AiVerbPanel* panel = w->studioShell()->newSongWindow()->panel();
        (void)panel->confirmSend();
        (void)QTest::qWaitFor([&] { return !panel->busy() && panel->preview()->applyEnabled(); }, 10000);
        (void)panel->applyResult();
    }
};

void ways() {
    QTest::addColumn<int>("way");
    for (int i = 0; i < int(std::size(kWays)); ++i) QTest::newRow(kWays[i]) << i;
}
}  // namespace

class TestRecordingBelongsToSong : public QObject {
    Q_OBJECT
private slots:
    // ---- US1: opening asks first ----
    void everyWayAsksAboutTheTake_data() { ways(); }
    void everyWayAsksAboutTheTake() {  // FR-001, FR-004, SC-001
        QFETCH(int, way);
        Studio s;
        if (way == kComposed) {  // made while the person changed the song, so it is kept
            const int job = s.compose("Composed song");
            QVERIFY(s.doc()->apply("edit", [](Composition& c) { c.tracks[1].notes[0].pitch = 50; return okStatus(); }));
            QVERIFY(s.ended(job));
            QCOMPARE(s.w->keptSongJob(), std::optional<int>(job));
            QVERIFY(s.doc()->save(s.d.filePath("morning.mgproj")).ok());
        }
        s.take();
        QVERIFY(s.threeWait());
        const std::string before = dump(s.doc()->comp());
        s.go(way);
        QCOMPARE(s.person.takes(), 1);
        QCOMPARE(dump(s.doc()->comp()), before);
        QVERIFY(s.threeWait() && !s.doc()->attached());
        QVERIFY(s.w->takeReviewDialog()->isVisible());
        s.person.take = QStringLiteral("Discard recording");
        s.go(way);
        QCOMPARE(s.person.takes(), 2);
        QVERIFY(dump(s.doc()->comp()) != before);
        QVERIFY(!s.rec()->hasPendingTake());
    }

    void keptTakeThenSongQuestion() {  // FR-001 (order), US1-1
        Studio s;
        s.take();
        s.person.take = QStringLiteral("Keep recording");
        s.go(3);  // Undo brings the first song back afterwards
        QCOMPARE(s.person.asked.size(), 2);
        QVERIFY2(s.person.asked[0].startsWith("take: ") && s.person.asked[1].startsWith("song: "), qPrintable(s.person.asked.join('\n')));
        QVERIFY(s.title() != "Morning song");
        s.doc()->undo();
        QCOMPARE(s.title(), QStringLiteral("Morning song"));
        QCOMPARE(s.played(0), QStringLiteral("0+384 480+384 960+384"));
        s.doc()->undo();
        QCOMPARE(s.notes(0).size(), std::size_t(1));
    }

    void theQuestionNamesNotesAndTrack() {  // FR-002
        {
            Studio s;
            s.take();
            s.go(kProjectFile);
            QCOMPARE(s.person.asked.size(), 1);
            const QString said = s.person.asked[0];
            QVERIFY2(said.contains("3 recorded notes for the track Piano are only in this window") && said.contains("open another song") && !said.contains("close the studio"), qPrintable(said));
            QVERIFY2(s.status().contains("Nothing was opened: a recording waits"), qPrintable(s.status()));
        }
        Studio one;  // decision 476: one note has a sentence of its own
        one.arm(0);
        one.press("actionRecord");
        one.note(60, 0, 400);
        QCoreApplication::processEvents();
        one.press("actionRecord");
        one.go(kProjectFile);
        QCOMPARE(one.person.asked.size(), 1);
        QVERIFY2(one.person.asked[0].contains("1 recorded note for the track Piano is only in this window. If you open another song now without keeping it, it is lost."),
                 qPrintable(one.person.asked[0]));
    }

    void goBackOpensNothing_data() {
        QTest::addColumn<bool>("folder");
        QTest::addColumn<QString>("answer");
        for (const char* answer : {"Go back", "Escape"}) {
            QTest::addRow("song file, %s", answer) << false << QString::fromLatin1(answer);
            QTest::addRow("song folder, %s", answer) << true << QString::fromLatin1(answer);
        }
    }
    void goBackOpensNothing() {  // FR-004; a song in a song folder is asked about, too
        QFETCH(bool, folder);
        QFETCH(QString, answer);
        Studio s(folder);
        s.take();
        s.w->takeReviewDialog()->close();
        const std::string before = dump(s.doc()->comp());
        s.person.take = answer;
        s.go(kProjectFile);
        QCOMPARE(s.person.takes(), 1);
        QCOMPARE(dump(s.doc()->comp()), before);
        QVERIFY(s.threeWait() && s.rec()->armed());
        QVERIFY(s.w->takeReviewDialog()->isVisible());
        s.click("takeKeep");
        QCOMPARE(s.played(0), QStringLiteral("0+384 480+384 960+384"));
    }

    void refusedKeepOpensNothing() {  // FR-004
        Studio s(true);
        s.take();
        QVERIFY(s.doc()->apply("lock", [](Composition& c) { c.tracks[0].locked = true; return okStatus(); }));
        s.person.take = QStringLiteral("Keep recording");
        s.go(kProjectFile);
        QCOMPARE(s.person.takes(), 1);
        QCOMPARE(s.title(), QStringLiteral("Morning song"));
        QVERIFY(s.threeWait());
        QVERIFY2(s.status().contains("Nothing was opened") && s.status().contains("locked"), qPrintable(s.status()));
    }

    void runningTakeStopsThenAsks() {  // FR-003, US1-4
        Studio s;
        s.arm(0);
        s.playThree();
        s.go(kProjectFile);
        QCOMPARE(s.person.takes(), 1);
        QVERIFY(!s.rec()->recording() && s.threeWait());
        QCOMPARE(s.title(), QStringLiteral("Morning song"));
    }

    void emptyTakeAsksNothing() {  // FR-003: no note, and the count-in
        for (const bool countIn : {false, true}) {
            Studio s;
            s.arm(0);
            if (countIn) s.press("actionCountIn1");
            s.press("actionRecord");
            QVERIFY(s.rec()->recording());
            s.go(kProjectFile);
            QCOMPARE(s.person.asked.size(), 0);
            QVERIFY(!s.rec()->recording());
            QCOMPARE(s.title(), QStringLiteral("Other song"));
        }
    }

    void noQuestionWhenNothingCanOpen() {  // edge cases: a damaged file, and a second song folder in one window
        Studio s(true);
        s.take();
        QVERIFY(write(s.d.filePath("other.mgproj"), "damaged"));
        s.go(kProjectFile);
        s.go(kFolder);
        QCOMPARE(s.person.asked.size(), 0);
        QVERIFY(s.threeWait());
    }

    void noTakeAsksAsBefore_data() {  // the composed song: MG-4843's own tests
        QTest::addColumn<int>("way");
        for (int i = 0; i <= kFolder; ++i)
            if (i != kComposed) QTest::newRow(kWays[i]) << i;
    }
    void noTakeAsksAsBefore() {  // FR-009
        QFETCH(int, way);
        Studio s;
        s.arm(0);
        s.go(way);
        QCOMPARE(s.person.asked.size(), 0);
        QVERIFY(s.title() != "Morning song");
    }

    // ---- US2: the arm ----
    void otherSongEndsTheArm_data() {
        QTest::addColumn<bool>("folder");
        QTest::addColumn<int>("way");
        QTest::newRow("open") << false << kProjectFile;
        QTest::newRow("import") << false << 3;
        QTest::newRow("New") << false << kNew;
        QTest::newRow("open in a song folder") << true << kProjectFile;
        QTest::newRow("open a song folder") << false << kFolder;
    }
    void otherSongEndsTheArm() {  // FR-005, SC-002
        QFETCH(bool, folder);
        QFETCH(int, way);
        Studio s(folder);
        s.arm(0);
        QVERIFY(s.rec()->armed());
        s.go(way);
        QVERIFY(s.title() != "Morning song");
        QVERIFY(!s.rec()->armed());
        QVERIFY(!s.w->findChild<QAction*>("actionRecordArm")->isChecked());
        QTRY_VERIFY2(s.status().contains("Record arm ended: another song is shown."), qPrintable(s.status()));
        s.press("actionRecord");
        QVERIFY(!s.rec()->recording());
        QVERIFY2(s.status().contains("Arm a track first"), qPrintable(s.status()));
    }

    void undoToAnotherSongEndsTheArm() {  // FR-005: Undo and Redo
        for (const bool folder : {false, true}) {
            Studio s(folder);
            QVERIFY(s.doc()->loadSong(piece("Other song", 60), "open").ok());
            s.arm(0);
            s.doc()->undo();
            QCOMPARE(s.title(), QStringLiteral("Morning song"));
            QVERIFY(!s.rec()->armed());
            s.arm(0);
            s.doc()->redo();
            QCOMPARE(s.title(), QStringLiteral("Other song"));
            QVERIFY(!s.rec()->armed());
        }
    }

    void branchWithAnotherSongEndsTheArm_data() {
        QTest::addColumn<bool>("composed");
        QTest::addColumn<bool>("running");
        QTest::newRow("armed") << false << false;
        QTest::newRow("recording") << false << true;
        QTest::newRow("branch of a composed song, armed") << true << false;
        QTest::newRow("branch of a composed song, recording") << true << true;
    }
    void branchWithAnotherSongEndsTheArm() {  // FR-005
        QFETCH(bool, composed);
        QFETCH(bool, running);
        Studio s(true);
        QString other = QStringLiteral("second");
        if (composed) {
            s.take();
            QVERIFY(s.ended(s.compose("Other song")));
            s.rec()->discard();
            const auto branches = s.doc()->workspaceService()->branches();
            QVERIFY(branches.ok());
            for (const auto& b : branches.value())
                if (b.name != "main") other = QString::fromStdString(b.name);
        } else {
            QVERIFY(s.doc()->flushAutosave());
            QVERIFY(s.doc()->workspaceService()->createBranch("second", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
            QVERIFY(s.doc()->switchBranch("second"));
            QVERIFY(s.doc()->loadSong(piece("Other song", 60), "open").ok());
            QVERIFY(s.doc()->flushAutosave());
            QVERIFY(s.doc()->switchBranch("main"));
        }
        QCOMPARE(s.title(), QStringLiteral("Morning song"));
        s.arm(0);
        if (running) s.playThree();
        QVERIFY(s.doc()->switchBranch(other));
        QCOMPARE(s.title(), QStringLiteral("Other song"));
        QVERIFY(!s.rec()->armed() && !s.rec()->recording());
        QVERIFY(!s.w->findChild<QAction*>("actionRecordArm")->isChecked());
        QTRY_VERIFY2(s.status().contains("another song is shown"), qPrintable(s.status()));
        if (!running) return;
        QVERIFY(s.threeWait());
        s.click("takeKeep");
        QVERIFY(s.threeWait());
        QVERIFY(s.doc()->switchBranch("main"));
        s.click("takeKeep");
        QCOMPARE(s.played(0), QStringLiteral("0+384 480+384 960+384"));
    }

    void sameSongKeepsTheArm() {  // US2-3
        for (const bool folder : {false, true}) {
            Studio s(folder);
            s.arm(0);
            const auto transpose = [&](int pitch) {
                return s.doc()->apply("edit", [pitch](Composition& c) { c.tracks[1].notes[0].pitch = pitch; return okStatus(); });
            };
            QVERIFY(transpose(50));
            s.doc()->undo();
            s.doc()->redo();
            QVERIFY(s.rec()->armed());
            QVERIFY(s.doc()->save(s.d.filePath("saved.mgproj")).ok());
            QVERIFY(s.rec()->armed());
            if (!folder) continue;
            QVERIFY(s.doc()->flushAutosave());
            auto* service = s.doc()->workspaceService();
            QVERIFY(service->createBranch("second", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
            QVERIFY(s.doc()->switchBranch("second"));
            QVERIFY(s.rec()->armed());
            QVERIFY(transpose(52));
            QVERIFY(s.doc()->switchBranch("main"));
            QVERIFY(s.rec()->armed());
        }
    }

    // ---- US3: Keep and the tempo ----
    void keepNeverWritesIntoAnotherSong() {  // FR-006, SC-003
        for (const bool folder : {false, true}) {
            Studio s(folder);
            QVERIFY(s.doc()->loadSong(piece("Other song", 60), "open").ok());
            s.take();
            s.doc()->undo();
            QCOMPARE(s.title(), QStringLiteral("Morning song"));
            const std::string before = dump(s.doc()->comp());
            s.click("takeKeep");
            QCOMPARE(dump(s.doc()->comp()), before);
            QVERIFY(s.threeWait());
            QVERIFY2(s.reviewSays().contains("Other song"), qPrintable(s.reviewSays()));
            s.doc()->redo();
            s.click("takeKeep");
            QVERIFY2(!s.rec()->hasPendingTake(), qPrintable(s.reviewSays()));
            QCOMPARE(s.played(0), QStringLiteral("0+192 240+192 480+192"));  // 60 bpm
            QVERIFY(!s.rec()->armed());
        }
    }

    // A version of an earlier session, with the same track numbers: nobody can tell that it is the song of the recording.
    void versionOfAnEarlierSessionIsAnotherSong() {  // FR-006
        Studio s(true);
        QVERIFY(s.doc()->loadSong(piece("Evening song"), "open").ok());
        QVERIFY(s.doc()->flushAutosave());
        const QString folder = s.d.filePath("Morning song");
        s.w.reset();
        MainWindow::Options o;
        o.settingsFile = s.d.filePath("settings.ini");
        o.journalPath = s.d.filePath("recovery.mgj");
        o.libraryPath = s.d.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.workspaceDir = folder;
        o.midiInputPortFactory = [&s] {
            auto p = std::make_unique<MockMidiInputPort>();
            p->setDevices({"Keys A"});
            s.mock = p.get();
            return std::unique_ptr<qt::MidiInputPort>(std::move(p));
        };
        s.w = std::make_unique<MainWindow>(o);
        s.w->show();
        QVERIFY(s.w->midiInput()->choose("Keys A"));
        QCOMPARE(s.title(), QStringLiteral("Evening song"));
        s.take();
        QVERIFY(s.threeWait());
        QVERIFY(s.doc()->canUndo());
        s.doc()->undo();
        QCOMPARE(s.title(), QStringLiteral("Morning song"));
        const std::string before = dump(s.doc()->comp());
        s.click("takeKeep");
        QCOMPARE(dump(s.doc()->comp()), before);
        QVERIFY(s.threeWait());
        s.doc()->redo();
        s.click("takeKeep");
        QVERIFY2(!s.rec()->hasPendingTake(), qPrintable(s.reviewSays()));
        QCOMPARE(s.notes(0).size(), std::size_t(4));
    }

    void notesFollowTheirOwnTempo_data() {
        QTest::addColumn<double>("bpm");
        QTest::addColumn<int>("ppq");
        QTest::addColumn<bool>("sameTrack");
        QTest::newRow("half the tempo") << 60.0 << 480 << true;
        QTest::newRow("other ticks for a beat") << 120.0 << 960 << true;
        QTest::newRow("no such track") << 60.0 << 480 << false;
    }
    void notesFollowTheirOwnTempo() {  // FR-007: the other song comes while the recording runs
        QFETCH(double, bpm);
        QFETCH(int, ppq);
        QFETCH(bool, sameTrack);
        Studio s;
        Composition next = piece("Other song", bpm, ppq);
        if (!sameTrack) next.tracks.erase(next.tracks.begin());
        QVERIFY(s.doc()->loadSong(next, "open").ok());
        s.doc()->undo();
        s.arm(0);
        s.playThree();
        s.doc()->redo();
        QCOMPARE(s.title(), QStringLiteral("Other song"));
        QVERIFY(!s.rec()->recording() && !s.rec()->armed());
        QVERIFY(s.threeWait());
        QTRY_VERIFY2(s.status().contains("Recording stopped: another song is shown.") && s.status().contains("Morning song"), qPrintable(s.status()));
        s.doc()->undo();
        s.click("takeKeep");
        QCOMPARE(s.played(0), QStringLiteral("0+384 480+384 960+384"));
    }

    void tempoEditOfTheSameSongCounts() {  // as before: the notes keep their seconds
        Studio s;
        s.arm(0);
        s.playThree();
        QVERIFY(s.doc()->apply("tempo", [](Composition& c) { c.timeMap.setTempo(0, 60); return okStatus(); }));
        s.press("actionRecord");
        s.click("takeKeep");
        QCOMPARE(s.played(0), QStringLiteral("0+192 240+192 480+192"));
    }

    // FR-007: what the person hears while recording. The MIDI output goes on with the song and the tempo it was started with, on every way;
    // the player in the window stops. Neither changes over to the tempo of the song that is shown now.
    void whatIsHeardKeepsItsTempo_data() {
        QTest::addColumn<QString>("way");
        for (const char* way : {"open", "Undo", "Redo", "History", "tempo edit"}) QTest::newRow(way) << way;
    }
    void whatIsHeardKeepsItsTempo() {
        QFETCH(QString, way);
        const auto backing = [](const std::string& title, double bpm) {
            Composition c = piece(title, bpm);
            for (Tick beat : {480, 960, 1440}) c.tracks[1].notes.push_back({c.allocateId(), beat, 240, 48, 80});
            return c;
        };
        for (const bool external : {true, false}) {
            Studio s(way == "History");
            s.other(backing("Other song", 60));
            s.doc()->setOtherSongQuestion({});  // the question would end the recording before the other song comes
            QVERIFY(s.doc()->loadSong(backing(way == "Undo" || way == "History" ? "Other song" : "Morning song", way == "Undo" || way == "History" ? 60 : 120), "first").ok());
            const QString first = way == "History" ? s.doc()->historyEntries(0).at(0).revision : QString();
            if (way == "Undo" || way == "History") QVERIFY(s.doc()->loadSong(backing("Morning song", 120), "second").ok());
            if (way == "Redo") {
                QVERIFY(s.doc()->loadSong(backing("Other song", 60), "second").ok());
                s.doc()->undo();
            }
            QCOMPARE(s.title(), QStringLiteral("Morning song"));
            QVERIFY(s.w->midiOutput()->choose("Module").ok());
            if (external) QVERIFY(s.w->playExternal().ok());
            else s.w->togglePlayback();
            s.arm(0);
            s.playThree();
            QCOMPARE(s.w->transport()->isPlaying(), !external);
            s.outputMs = 600;
            s.w->midiOutput()->pump();
            if (way == "open") QVERIFY(s.doc()->load(s.d.filePath("other.mgproj")).ok());
            else if (way == "Undo") s.doc()->undo();
            else if (way == "Redo") s.doc()->redo();
            else if (way == "History") QVERIFY(s.doc()->restoreVersion(first));
            else QVERIFY(s.doc()->apply("tempo", [](Composition& c) { c.timeMap.setTempo(0, 60); return okStatus(); }));
            QCOMPARE(s.title(), way == "tempo edit" ? QStringLiteral("Morning song") : QStringLiteral("Other song"));
            QVERIFY(!s.w->transport()->isPlaying());
            if (!external) continue;
            for (; s.outputMs < 5000; s.outputMs += 10) s.w->midiOutput()->pump();
            QStringList at;
            for (const auto& m : s.sent->sent)
                if ((m.packed & 0xF0u) == 0x90u && (m.packed >> 16)) at << QString::number(m.atMs);
            // The first two notes before the change, two after it: half a second apart, as at 120.
            QCOMPARE(at.join(' '), QStringLiteral("0 0 600 1000 1500"));
        }
    }

    // ---- FR-008: a composition ends while a recording runs or waits ----
    void composedSongWaitsForTheTake_data() {
        QTest::addColumn<bool>("folder");
        QTest::addColumn<bool>("running");
        QTest::addColumn<QString>("shell");
        QTest::newRow("song folder, waits") << true << false << "studio2";
        QTest::newRow("song folder, runs") << true << true << "studio2";
        QTest::newRow("song file, waits") << false << false << "studio2";
        QTest::newRow("song file, runs") << false << true << "studio2";
        QTest::newRow("classic window") << false << true << "classic";
    }
    void composedSongWaitsForTheTake() {
        QFETCH(bool, folder);
        QFETCH(bool, running);
        QFETCH(QString, shell);
        Studio s(folder, shell);
        s.arm(0);
        s.playThree();
        if (!running) s.press("actionRecord");
        const std::string before = dump(s.doc()->comp());
        const int job = s.compose("Composed song");
        QVERIFY(s.ended(job));
        QCOMPARE(dump(s.doc()->comp()), before);
        QCOMPARE(s.rec()->recording(), running);
        QCOMPARE(s.w->keptSongJob(), std::optional<int>(job));
        QString said = s.status();
        if (auto* hub = s.w->findChild<NotificationHub*>()) {
            const auto* n = hub->center().find("job:" + std::to_string(job));
            QVERIFY(n);
            said = QString::fromStdString(n->happened + " " + n->safe);
        }
        QVERIFY2(said.contains(running ? "a recording is running" : "a recording waits for your decision"), qPrintable(said));
        if (folder) {  // stored beside the song shown
            QVERIFY2(said.contains("song folder") && !said.contains("only in this window"), qPrintable(said));
            QCOMPARE(s.doc()->activeBranch(), QStringLiteral("main"));
            const auto branches = s.doc()->workspaceService()->branches();
            QVERIFY(branches.ok());
            QCOMPARE(branches->size(), std::size_t(2));
            for (const auto& b : branches.value())
                if (b.name != "main") {
                    QVERIFY2(said.contains(QString::fromStdString(b.name)), qPrintable(said));
                    QCOMPARE(s.doc()->workspaceService()->snapshot(b.id.str())->envelope.score.title, std::string("Composed song"));
                }
        } else {
            QVERIFY2(said.contains("only in this window"), qPrintable(said));
        }

        // A second one is refused before anything starts, so it can't take the place of the first.
        QCOMPARE(s.compose("Second song"), -1);
        QVERIFY2(s.status().contains(running ? "Not composed: a composed song waits already, and a recording is running. Stop the recording first, then keep or discard it."
                                             : "Not composed: a composed song waits already, and a recording waits for your decision. Keep or discard the recording first."),
                 qPrintable(s.status()));
        QCOMPARE(s.w->keptSongJob(), std::optional<int>(job));

        // The button asks about the recording.
        s.person.take = QStringLiteral("Go back");
        QVERIFY(!s.w->useComposedSong().ok());
        QCOMPARE(s.person.takes(), 1);
        QCOMPARE(dump(s.doc()->comp()), before);
        s.person.take = QStringLiteral("Keep recording");
        QVERIFY(s.w->useComposedSong().ok());
        QCOMPARE(s.title(), QStringLiteral("Composed song"));
        s.doc()->undo();
        QCOMPARE(s.played(0), QStringLiteral("0+384 480+384 960+384"));
    }

    void secondComposeWhileOneIsMade() {  // FR-008: the first isn't there yet
        Studio s;
        s.arm(0);
        s.playThree();
        const int first = s.w->startComposeJob("Compose", [](JobContext) -> Result<Composition> {
            QThread::msleep(300);
            return piece("Composed song");
        });
        QCOMPARE(s.compose("Second song"), -1);
        QVERIFY(s.ended(first));
        QCOMPARE(s.w->keptSongJob(), std::optional<int>(first));
    }

    void twoUnderWayAreBothKept_data() {
        QTest::addColumn<bool>("folder");
        QTest::newRow("song file") << false;
        QTest::newRow("song folder") << true;
    }
    void twoUnderWayAreBothKept() {  // FR-008: both were started before the recording
        QFETCH(bool, folder);
        Studio s(folder);
        const auto slow = [&](const std::string& name, int ms) {
            return s.w->startComposeJob("Compose", [name, ms](JobContext) -> Result<Composition> {
                QThread::msleep(static_cast<unsigned long>(ms));
                return piece(name);
            });
        };
        const int first = slow("First composed", 300), second = slow("Second composed", 600);
        QVERIFY(first >= 0 && second >= 0);
        s.arm(0);
        s.playThree();
        QVERIFY(s.ended(first) && s.ended(second));
        QCOMPARE(s.title(), QStringLiteral("Morning song"));
        auto* hub = s.w->findChild<NotificationHub*>();
        for (const int job : {first, second}) {
            const auto* n = hub->center().find("job:" + std::to_string(job));
            QVERIFY(n && !n->resolved);
        }
        s.press("actionRecord");
        s.person.take = QStringLiteral("Keep recording");
        hub->runAction("useComposedSong", hub->center().find("job:" + std::to_string(first))->id);
        QCOMPARE(s.title(), QStringLiteral("First composed"));
        QCOMPARE(s.w->keptSongJob(), std::optional<int>(second));
        QVERIFY(hub->center().find("job:" + std::to_string(first))->resolved);
        QVERIFY(s.w->useComposedSong().ok());
        QCOMPARE(s.title(), QStringLiteral("Second composed"));
        QVERIFY(!s.w->keptSongJob());
    }

    void lockedTrackStillSaysWhereTheSongIs() {  // FR-008: whatever the locks of the song shown make of it, the notice is true
        Studio s(true);
        QVERIFY(s.doc()->apply("lock", [](Composition& c) { c.tracks[1].locked = true; return okStatus(); }));
        s.take();
        const int job = s.compose("Composed song");
        QVERIFY(s.ended(job));
        QCOMPARE(s.w->keptSongJob(), std::optional<int>(job));
        const QString said = QString::fromStdString(s.w->findChild<NotificationHub*>()->center().find("job:" + std::to_string(job))->safe);
        const auto branches = s.doc()->workspaceService()->branches();
        QVERIFY(branches.ok());
        QCOMPARE(said.contains("only in this window"), branches->size() == 1);
        qInfo().noquote() << said;
    }

    void keptThenCancelDoesntSayUnchanged() {  // the kept notes are in the song
        for (const int way : {kProjectFile, 3}) {
            Studio s;
            s.take();
            s.person.take = QStringLiteral("Keep recording");
            s.person.unsaved = QMessageBox::Cancel;
            s.go(way);
            QCOMPARE(s.title(), QStringLiteral("Morning song"));
            QCOMPARE(s.played(0), QStringLiteral("0+384 480+384 960+384"));
            QCOMPARE(s.status(), QStringLiteral("Nothing was opened."));
        }
    }

    void folderThatCantBeWrittenSaysSo() {  // FR-008
        Studio s(true);
        QVERIFY(s.doc()->flushAutosave());
        s.take();
        auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&s.doc()->workspaceService()->store());
        QVERIFY(sql);
        const int job = s.compose("Composed song");
        sql->setStatementHookForTest([](const ws::StatementInfo& i) -> std::optional<Error> {
            if (i.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "database or disk is full"};
            return std::nullopt;
        });
        QVERIFY(s.ended(job));
        sql->setStatementHookForTest({});
        QCOMPARE(s.w->keptSongJob(), std::optional<int>(job));
        const auto* n = s.w->findChild<NotificationHub*>()->center().find("job:" + std::to_string(job));
        QVERIFY(n);
        QVERIFY2(QString::fromStdString(n->safe).contains("only in this window"), n->safe.c_str());
        QCOMPARE(s.title(), QStringLiteral("Morning song"));
        QVERIFY(s.threeWait());
    }
};

MG_QTEST_MAIN(test_recording_belongs_to_song, TestRecordingBelongsToSong)
#include "test_recording_belongs_to_song.moc"
