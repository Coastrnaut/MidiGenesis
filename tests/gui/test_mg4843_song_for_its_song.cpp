// MG-4843: a composed song takes only the place of the song it was made for. While a Compose runs (held by a flag) the person
// opens another folder, another project or a new song, switches the branch or edits; the open song stays as it is and the
// composed one is kept, named and usable. The person's way through the studio window, offscreen, in the test's own folder.
#include "mg_test_main.h"
#include <QAction>
#include <QMessageBox>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <atomic>
#include <chrono>
#include <thread>

#include "counting_key_store.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/notifications.h"
#include "midigenesis/workspace/service.h"
#include "notification_area.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition song(const char* title, int pitch) {
    Composition c;
    c.title = title;
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 8; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, pitch + i % 5, 80});
    c.tracks.push_back(t);
    return c;
}

struct Studio {
    QTemporaryDir d;
    std::unique_ptr<MainWindow> w;
    std::shared_ptr<std::atomic<bool>> mayEnd = std::make_shared<std::atomic<bool>>(false);
    int job = 0;

    explicit Studio(bool inFolder, const char* layout = "studio2") {
        open(inFolder, layout);
        doc()->setComposition(song("Mine", 60), "seed");
    }
    void open(bool inFolder, const char* layout = "studio2") {
        w.reset();
        MainWindow::Options o;
        o.credentialStore = std::make_shared<mgtest::CountingStore>();  // MG-4741: never the person's keys
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = layout;
        if (inFolder) o.workspaceDir = d.filePath("mine.mgworkspace");
        w = std::make_unique<MainWindow>(o);
        w->show();
    }
    ~Studio() { mayEnd->store(true); }
    StudioDocument* doc() const { return w->document(); }
    std::string shown() const { return toJson(doc()->comp()).dump(); }
    std::string title() const { return doc()->comp().title; }
    std::size_t versions(const char* branch = "main") const {
        auto h = doc()->workspaceService()->history(branch, ws::kMaxHistoryLimit);
        return h.ok() ? h->size() : 0;
    }
    bool edit() const {
        return doc()->apply("edit", [](Composition& c) {
            c.tracks[0].notes[0].pitch = 72;
            return okStatus();
        });
    }
    void compose() {
        job = w->startComposeJob("Compose", [gate = mayEnd](JobContext ctx) -> Result<Composition> {
            while (!gate->load() && !ctx.cancel->load()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
            return song("Composed", 72);
        });
    }
    bool ends() const {
        mayEnd->store(true);
        if (!w->jobs()->waitFor(job, 20000)) return false;
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();  // the window's own answer to the end of the job
        return w->jobs()->state(job) == QLatin1String("done");
    }
    QAction* use() const { return w->findChild<QAction*>("actionUseComposedSong"); }
    // "" when the composed song is kept and the status line, the notice and the menu say so; `why` is the reason.
    QString kept(const QString& why) const {
        if (w->keptSongJob() != std::optional<int>(job)) return QStringLiteral("the song is not kept; shown is ") + QString::fromStdString(title());
        if (w->keptSongReason() != why) return QStringLiteral("the reason is: ") + w->keptSongReason();
        if (!w->statusText().startsWith("Compose: " + why)) return QStringLiteral("the status line says: ") + w->statusText();
        if (!use()->isEnabled()) return QStringLiteral("the menu entry is off");
        auto* hub = w->findChild<NotificationHub*>();
        if (!hub) return QStringLiteral("no notices");
        for (const auto& n : hub->center().notices())
            if (n.key == "job:" + std::to_string(job))
                return !n.resolved && n.happened == why.toStdString() && n.actions.size() == 1 ? QString() : QStringLiteral("the notice says: ") + QString::fromStdString(n.happened);
        return QStringLiteral("no notice");
    }
    // The person uses the kept song: it is in place, and nothing was composed again.
    QString used() const {
        const auto jobs = w->jobs()->states().size();
        use()->trigger();
        if (title() != "Composed") return QStringLiteral("shown is ") + QString::fromStdString(title());
        if (w->keptSongJob() || use()->isEnabled()) return QStringLiteral("it is still offered");
        return w->jobs()->states().size() == jobs ? QString() : QStringLiteral("it was composed again");
    }
};

const QString kOtherSong = QStringLiteral("the song was not put in place: it was made for \"Mine\", and another song is open now.");
}  // namespace

class TestMg4843SongForItsSong : public QObject {
    Q_OBJECT
private slots:
    // A window that has a song folder keeps it (doc.ws.attached), so the Compose starts in a window without one.
    void anotherFolder() {
        Studio s(false);
        const QString folder = s.d.filePath("other.mgworkspace");
        {
            MainWindow::Options o;
            o.credentialStore = std::make_shared<mgtest::CountingStore>();  // MG-4741: never the person's keys
            o.settingsFile = s.d.filePath("other.ini");
            o.journalPath = s.d.filePath("other.mgj");
            o.libraryPath = s.d.filePath("other.sqlite");
            o.autosaveMs = 0;
            o.audioDevice = false;
            o.workspaceDir = folder;
            MainWindow other(o);
            QVERIFY(other.document()->setComposition(song("Other", 48), "seed") && other.document()->flushAutosave());
        }
        QVERIFY(s.w->saveProjectAs(s.d.filePath("mine.mgproj")).ok());  // else the window asks about the unsaved project
        s.compose();
        QVERIFY(s.w->openSongWorkspace(folder, "Other").ok());
        QCOMPARE(s.title(), std::string("Other"));
        const std::string before = s.shown();
        const auto versions = s.versions();
        QVERIFY(s.ends());
        QCOMPARE(s.shown(), before);
        QCOMPARE(s.versions(), versions);
        const QString why = s.kept(kOtherSong);
        QVERIFY2(why.isEmpty(), qPrintable(why));
        QVERIFY(!s.w->openSongWorkspace(s.d.filePath("mine.mgworkspace"), "Mine").ok());
        QCOMPARE(s.shown(), before);
    }

    // Away and back again before the job ends: the text doesn't say that another song is open.
    void sameSongOpenedAgain() {
        Studio s(false);
        const QString mine = s.d.filePath("mine.mgproj"), other = s.d.filePath("other.mgproj");
        QVERIFY(s.w->saveProjectAs(mine).ok());
        QVERIFY(saveProject(other.toStdString(), song("Other", 48)).ok());
        s.compose();
        QVERIFY(s.w->openProject(other).ok());
        QVERIFY(s.w->openProject(mine).ok());
        const std::string before = s.shown();
        QVERIFY(s.ends());
        QCOMPARE(s.shown(), before);
        const QString why = s.kept("the song was not put in place: \"Mine\" was closed and opened again while it was made.");
        QVERIFY2(why.isEmpty(), qPrintable(why));
    }

    // The project keeps its file name and its unsaved state; using the kept song asks first (MG-4349).
    void anotherProject() {
        Studio s(false);
        const QString mine = s.d.filePath("mine.mgproj"), other = s.d.filePath("other.mgproj");
        QVERIFY(s.w->saveProjectAs(mine).ok());
        QVERIFY(saveProject(other.toStdString(), song("Other", 48)).ok());
        s.compose();
        QVERIFY(s.w->openProject(other).ok());
        QVERIFY(s.edit());
        const std::string before = s.shown();
        QVERIFY(s.ends());
        QCOMPARE(s.shown(), before);
        QCOMPARE(s.doc()->path(), other);
        QVERIFY(s.doc()->dirty());
        QString why = s.kept(kOtherSong);
        QVERIFY2(why.isEmpty(), qPrintable(why));

        auto answer = QMessageBox::Cancel;
        int asked = 0;
        QTimer person;
        connect(&person, &QTimer::timeout, &person, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || !box->button(answer)) return;
            ++asked;
            box->button(answer)->click();
        });
        person.start(5);
        s.use()->trigger();
        QCOMPARE(asked, 1);
        QCOMPARE(s.shown(), before);
        QCOMPARE(s.w->keptSongJob(), std::optional<int>(s.job));
        answer = QMessageBox::Discard;
        why = s.used();
        QVERIFY2(why.isEmpty(), qPrintable(why));
        QCOMPARE(asked, 2);
        QCOMPARE(loadProject(other.toStdString())->title, std::string("Other"));
        QCOMPARE(loadProject(mine.toStdString())->title, std::string("Mine"));
    }

    void newSong() {
        Studio s(false);
        QVERIFY(s.w->saveProjectAs(s.d.filePath("mine.mgproj")).ok());
        s.compose();
        QVERIFY(s.w->newSongCommand().ok());
        QVERIFY(s.ends());
        QVERIFY(s.doc()->comp().tracks.empty());
        QString why = s.kept(kOtherSong);
        QVERIFY2(why.isEmpty(), qPrintable(why));
        why = s.used();
        QVERIFY2(why.isEmpty(), qPrintable(why));
    }

    // The new branch starts with the same version, so only the branch differs.
    void anotherBranch() {
        Studio s(true);
        QVERIFY(s.doc()->flushAutosave());  // the branch starts with this song
        QVERIFY(s.doc()->workspaceService()->createBranch("Draft", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
        s.compose();
        QString why;
        QVERIFY2(s.doc()->switchBranch("Draft", nullptr, &why), qPrintable(why));
        const auto main = s.versions(), draft = s.versions("Draft");
        QVERIFY(s.ends());
        QCOMPARE(s.title(), std::string("Mine"));
        QCOMPARE(s.versions(), main);
        QCOMPARE(s.versions("Draft"), draft);
        why = s.kept("the song was not put in place: it was made for the branch main of \"Mine\", and another branch is open now.");
        QVERIFY2(why.isEmpty(), qPrintable(why));
        why = s.used();
        QVERIFY2(why.isEmpty(), qPrintable(why));
    }

    void anEdit_data() {
        QTest::addColumn<bool>("inFolder");
        QTest::newRow("song folder") << true;
        QTest::newRow("project") << false;
    }
    void anEdit() {
        QFETCH(bool, inFolder);
        Studio s(inFolder);
        s.compose();
        QVERIFY(s.edit());
        const std::string before = s.shown();
        QVERIFY(s.ends());
        QCOMPARE(s.shown(), before);
        QString why = s.kept("the song was not put in place: \"Mine\" was changed while it was made.");
        QVERIFY2(why.isEmpty(), qPrintable(why));
        why = s.used();  // the same song: no question, and Undo brings the edit back
        QVERIFY2(why.isEmpty(), qPrintable(why));
        s.doc()->undo();
        QCOMPARE(s.shown(), before);
    }

    // Undo brings a version from before the studio was started again. That is a change of the same song, not another song.
    void undoToAVersionFromBeforeTheRestart() {
        Studio s(true);
        const std::string first = s.shown();
        QVERIFY(s.edit());
        QVERIFY(s.doc()->flushAutosave());
        s.open(true);
        QVERIFY(s.shown() != first);
        s.compose();
        s.doc()->undo();
        QCOMPARE(s.shown(), first);
        QVERIFY(s.ends());
        QCOMPARE(s.shown(), first);
        QString why = s.kept("the song was not put in place: \"Mine\" was changed while it was made.");
        QVERIFY2(why.isEmpty(), qPrintable(why));
        why = s.used();
        QVERIFY2(why.isEmpty(), qPrintable(why));
    }

    // As before: one step, no notice. A project that is only saved under a name is the same song.
    void unchangedSong() {
        for (const bool inFolder : {true, false}) {
            Studio s(inFolder);
            QVERIFY(s.edit());
            s.compose();
            if (!inFolder) QVERIFY(s.w->saveProjectAs(s.d.filePath("mine.mgproj")).ok());
            QVERIFY(!s.use()->isEnabled());
            QVERIFY(s.ends());
            QCOMPARE(s.title(), std::string("Composed"));
            QVERIFY2(s.w->statusText().startsWith("Compose done"), qPrintable(s.w->statusText()));
            QVERIFY(!s.w->keptSongJob());
            QVERIFY(!s.use()->isEnabled());
        }
    }

    void classicLayout() {
        Studio s(false, "classic");
        s.compose();
        QVERIFY(s.edit());
        const std::string before = s.shown();
        QVERIFY(s.ends());
        QCOMPARE(s.shown(), before);
        QCOMPARE(s.w->statusText(), QString("Compose: the song was not put in place: \"Mine\" was changed while it was made. The composed song is kept until "
                                            "you compose again or close the studio; Generate > \"Use the composed song\" puts it in place."));
        const QString why = s.used();
        QVERIFY2(why.isEmpty(), qPrintable(why));
    }
};

MG_QTEST_MAIN(test_mg4843_song_for_its_song, TestMg4843SongForItsSong)
#include "test_mg4843_song_for_its_song.moc"
