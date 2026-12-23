// MG-4349: every way that brings another song into the window first asks about an unsaved song that is not in a song
// folder. Offscreen, through the window's own menus, lists and buttons; the AI ways use a mock reply, nothing is sent.
// The ways: File > Open..., a library entry (project, exported bundle), Start screen > recent song (file, folder),
// File > New song..., a new AI song (Apply) and Open in the "ask for N songs" view.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <QPointer>

#include <algorithm>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <tuple>
#include <vector>

#include "ai_new_song_window.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "ai_verb_transport.h"
#include "brief_panel.h"
#include "factory_ask_view.h"
#include "mainwindow.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/start_screen.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "panels.h"
#include "quick_start_wizard.h"
#include "simple_compose_page.h"
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
std::string createReply() {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/replies/create_valid.txt", std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

class MockReply : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("Mock model"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest&) override {
        VerbSendResult r;
        r.ok = true;
        r.reply = createReply();
        return r;
    }
    void cancel() override {}
    void recordOutcome(const ai::verbs::VerbOutcome&) override {}
};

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

std::vector<std::tuple<std::string, Tick, Tick, int, int>> notesOf(const Composition& c) {
    std::vector<std::tuple<std::string, Tick, Tick, int, int>> out;
    for (const Track& t : c.tracks)
        for (const Note& n : t.notes) out.emplace_back(t.name, n.start, n.duration, n.pitch, n.velocity);
    return out;
}

QByteArray bytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
bool write(const QString& path, const std::string& text) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(text.data(), qint64(text.size())) == qint64(text.size());
}

// Answers each question with the buttons Save, Discard and Cancel, and notes what it said.
class Answers {
public:
    explicit Answers(QMessageBox::StandardButton a) : answer(a) {
        poll_.setInterval(5);
        QObject::connect(&poll_, &QTimer::timeout, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box == last_ || !box->button(QMessageBox::Save) || !box->button(QMessageBox::Discard) || !box->button(QMessageBox::Cancel)) return;
            last_ = box;
            ++asked;
            said = box->text() + QLatin1Char(' ') + box->informativeText();
            saveIsDefault = static_cast<QAbstractButton*>(box->defaultButton()) == box->button(QMessageBox::Save);
            if (whileAsked) whileAsked(asked);
            if (byEscape) QTest::keyClick(box, Qt::Key_Escape);
            else box->button(answer)->click();
        });
        poll_.start();
    }
    QMessageBox::StandardButton answer;
    bool byEscape = false;
    int asked = 0;
    QString said;
    bool saveIsDefault = false;
    std::function<void(int)> whileAsked;

private:
    QTimer poll_;
    QPointer<QMessageBox> last_;
};

const char* const kWays[] = {"File > Open", "library project", "library bundle", "recent file", "recent folder", "New song", "AI song", "factory song"};

// A window with an unsaved song of two steps, and other songs that can come in.
struct Stage {
    QTemporaryDir d, songs;
    std::unique_ptr<MainWindow> w;
    QString otherFile, otherBundle, otherFolder, journal;
    std::string mine, before;  // the song shown, and the one Undo gives
    QByteArray journalBytes;
    bool ready = false;

    // `foreign`: the journal in the folder is another window's; this window has not written one.
    explicit Stage(bool foreign = false) {
        otherFile = d.filePath("other.mgproj");
        otherBundle = d.filePath("composition.json");
        otherFolder = d.filePath("Other folder song");
        journal = d.filePath("recovery.mgj");
        const Composition other = piece("Other song", 9);
        if (!saveProject(otherFile.toStdString(), other).ok() || !write(otherBundle, toJson(other).dump())) return;
        {
            StudioDocument folder;
            if (!folder.attachWorkspace(otherFolder, "Other song").ok() || !folder.setComposition(other, "other") || !folder.shutdown().ok()) return;
        }
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = journal;
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        w = std::make_unique<MainWindow>(o);
        w->studioShell()->setNewSongFolder(songs.path());
        w->show();
        auto* doc = w->document();
        doc->setComposition(piece("My song", 5), "Compose");
        before = toJson(doc->comp()).dump();
        if (!doc->apply("edit", [](Composition& c) {
                c.tracks[0].notes[0].pitch = 72;
                return okStatus();
            }))
            return;
        mine = toJson(doc->comp()).dump();
        if (foreign ? !write(journal, "the journal of another window") : !w->runAutosave().ok()) return;
        journalBytes = bytes(journal);
        ready = doc->dirty() && !doc->attached() && !journalBytes.isEmpty() && w->windowTitle().endsWith("*");
    }
    ~Stage() {
        clearVerbRoute("api");
        FactoryAskView::setEnvSource({});
    }

    StudioDocument* doc() const { return w->document(); }
    std::string shown() const { return toJson(doc()->comp()).dump(); }

    // "" when the song in the window, its Undo, its star and its recovery journal are as before; else what changed.
    QString changedHere() {
        if (doc()->attached()) return QStringLiteral("the window shows a song folder now");
        if (shown() != mine) return QStringLiteral("the song shown is another one: ") + QString::fromStdString(doc()->comp().title);
        if (!doc()->dirty() || !w->windowTitle().endsWith("*")) return QStringLiteral("the song counts as saved");
        if (!doc()->path().isEmpty()) return QStringLiteral("the song has a file now");
        if (bytes(journal) != journalBytes) return QStringLiteral("the recovery journal changed");
        if (!doc()->canUndo()) return QStringLiteral("nothing can be undone");
        doc()->undo();
        if (shown() != before) return QStringLiteral("Undo gives another song");
        doc()->redo();
        return shown() == mine ? QString() : QStringLiteral("Redo gives another song");
    }

    // Goes the person's way to the other song. "" when the way itself could be gone (whatever the answer was).
    QString go(int way) {
        if (way == 0) return openWithDialog();
        if (way == 1 || way == 2) {
            auto* library = w->findChild<LibraryPanel*>();
            if (!library) return QStringLiteral("no library");
            emit library->openRequested(way == 1 ? otherFile : otherBundle);
            return {};
        }
        if (way == 3 || way == 4) return openRecent(way == 3 ? otherFile : otherFolder);
        if (way == 5) return newSong();
        return way == 6 ? aiSong() : factorySong();
    }
    QString openWithDialog() {
        QTimer choose;
        bool chosen = false;
        QObject::connect(&choose, &QTimer::timeout, [&] {
            auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
            if (!dialog || chosen) return;
            chosen = true;
            dialog->setDirectory(QFileInfo(otherFile).absolutePath());
            if (auto* name = dialog->findChild<QLineEdit*>()) name->setText(QFileInfo(otherFile).fileName());
            QMetaObject::invokeMethod(dialog, "accept");
        });
        choose.start(5);
        w->findChild<QAction*>("actionOpen")->trigger();
        return chosen ? QString() : QStringLiteral("no file dialog");
    }
    // The saved project file became the newest recent song; puts `folder` first again.
    bool pickRecent(const QString& folder) {
        const QStringList all = w->studioShell()->recentSongs();
        if (std::none_of(all.begin(), all.end(), [&](const QString& r) { return QFileInfo(r).canonicalFilePath() == QFileInfo(folder).canonicalFilePath(); })) return false;
        writeRecent(folder);
        return true;
    }
    void writeRecent(const QString& what) {
        QSettings recent(d.filePath("settings.recent.ini"), QSettings::IniFormat);
        shell::RecentSongs list;
        list.add(what.toStdString());
        recent.setValue(QString::fromUtf8(shell::kStartRecentKey.data(), int(shell::kStartRecentKey.size())), QString::fromStdString(list.encode()));
        recent.sync();
    }
    // Opens the first of the recent songs, as they are.
    QString openFirstRecent() {
        w->findChild<QAction*>("actionStartScreen")->trigger();
        StartScreenDialog* start = w->studioShell()->startScreen();
        if (!start || start->recentList()->count() < 1) return QStringLiteral("no recent song");
        start->recentList()->setCurrentRow(0);
        if (!start->openRecentButton()->isEnabled()) return QStringLiteral("the recent song cannot be opened");
        start->openRecentButton()->click();
        said = start->announcementLabel()->text();
        if (start->isVisible()) start->reject();
        return {};
    }
    QString openRecent(const QString& what) {
        writeRecent(what);
        return openFirstRecent();
    }
    QString newSong() {
        w->findChild<QAction*>("actionNewSong")->trigger();
        auto* wizard = w->findChild<QuickStartWizard*>();
        if (!wizard) return QStringLiteral("no wizard");
        wizard->findChild<QLineEdit*>("quickStartTitle")->setText("Morning song");
        composer::SongBrief brief;
        brief.prompt = "A bright acoustic morning song";
        wizard->briefPanel()->setBrief(brief);
        wizard->findChild<QLineEdit*>("quickStartParent")->setText(songs.path());
        wizard->findChild<QCheckBox*>("quickStartPlanNow")->setChecked(false);
        for (int i = 0; i < 3; ++i)
            if (!wizard->next()) return wizard->statusText();
        (void)wizard->createSong();
        said = wizard->statusText();
        wizard->cancelWizard();
        return {};
    }
    void chooseApi() {
        VerbRoute route;
        route.chosen = [] { return true; };
        route.transport = [] { return std::static_pointer_cast<VerbTransport>(std::make_shared<MockReply>()); };
        setVerbRoute("api", route);
    }
    QString aiSong() {
        chooseApi();
        SimpleComposePage* page = w->studioShell()->composePage();
        page->promptEdit()->setPlainText("an industrial metal song at 140 BPM");
        if (!page->create() || !w->studioShell()->newSongWindow()) return QStringLiteral("no window for the AI song");
        AiVerbPanel* panel = w->studioShell()->newSongWindow()->panel();
        if (!panel->confirmSend()) return QStringLiteral("not sent to the mock");
        if (!QTest::qWaitFor([&] { return !panel->busy() && panel->preview()->applyEnabled(); }, 10000)) return QStringLiteral("no reply");
        (void)panel->applyResult();
        return {};
    }
    QString factorySong() {
        chooseApi();
        if (!write(d.filePath("mock.json"), Json(JsonObject{{"schema", Json("mg.factory.mock/1")}, {"default", Json(JsonObject{{"text", Json(createReply())}})}}).dump()))
            return QStringLiteral("no mock file");
        const QString runs = d.filePath("runs"), base = d.path();
        FactoryAskView::setEnvSource([runs, base](QWidget*) -> std::optional<FactoryAskView::Env> {
            FactoryAskView::Env env;
            env.runsFolder = runs;
            env.arm = [base] {
                return ai::factory::parseArm(Json(JsonObject{{"schema", Json(ai::factory::kArmSchema)}, {"route", Json("mock")}, {"model", Json("maker-model")}, {"mock", Json("mock.json")}}),
                                             pathFromUtf8(base.toStdString()));
            };
            env.resolve = [](const ai::factory::Arm& arm, const std::filesystem::path&) { return ai::factory::makeMockRoute(arm); };
            return env;
        });
        SimpleComposePage* page = w->studioShell()->composePage();
        page->promptEdit()->setPlainText("make 5 funk songs");
        FactoryAskView* view = page->create() ? w->studioShell()->factoryAskView() : nullptr;
        if (!view || !view->approve() || !view->waitIdle(60000)) return QStringLiteral("no batch");
        (void)view->openDelivered(1);
        said = view->statusText();
        return {};
    }
    QString said;  // what the way's own window said at the end

    // "" when the other song of this way is in the window now.
    QString entered(int way) const {
        if (way <= 4) return doc()->comp().title == "Other song" ? QString() : QStringLiteral("the other song is not shown");
        if (!doc()->attached() || !doc()->workspaceFolder().startsWith(QDir(songs.path()).absolutePath())) return QStringLiteral("no new song folder is open");
        return way == 5 || !notesOf(doc()->comp()).empty() ? QString() : QStringLiteral("the AI's song has no notes");
    }
    QStringList newFolders() const { return QDir(songs.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot); }
    // What the person can read after the way: the way's own window and the status bar.
    QString words() const { return said + QLatin1Char('|') + w->statusText(); }
};

// A window whose song is in a song folder, with edits that wait before they are stored.
struct FolderStage {
    QTemporaryDir d;
    QString folder, other;
    std::unique_ptr<MainWindow> w;
    bool ready = false;
    FolderStage() {
        folder = d.filePath("My folder song");
        other = d.filePath("other.mgproj");
        if (!saveProject(other.toStdString(), piece("Other song", 9)).ok()) return;
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.workspaceDir = folder;
        o.autosaveDebounceMs = 2000;
        o.autosaveMs = 0;
        o.audioDevice = false;
        w = std::make_unique<MainWindow>(o);
        ready = doc()->attached() && doc()->loadSong(piece("My song", 5), "start").ok();
    }
    StudioDocument* doc() const { return w->document(); }
    std::string shown() const { return toJson(doc()->comp()).dump(); }
    bool edit() const {
        return doc()->apply("edit", [](Composition& c) {
            c.tracks[0].notes[0].pitch = 72;
            return okStatus();
        });
    }
};

// "profile / model" of the person's approval that is the song's newest version; "" when it names no AI.
QString author(const Stage& s) {
    ws::WorkspaceService* service = s.doc()->workspaceService();
    if (!service) return {};
    const auto head = service->snapshot("main");
    if (!head.ok()) return {};
    const auto meta = service->revisionMetadata(head->revision.id.str());
    if (!meta.ok() || meta->authorType != ws::ActorKind::User || !meta->provider) return {};
    return QString::fromStdString(meta->provider->profile + " / " + meta->provider->model);
}

void addWays() {
    QTest::addColumn<int>("way");
    for (int i = 0; i < int(std::size(kWays)); ++i) QTest::newRow(kWays[i]) << i;
}
}  // namespace

class TestOtherSongAsks : public QObject {
    Q_OBJECT
private slots:
    // AC-1: Cancel leaves the song, its Undo, its star and its recovery journal as they were.
    void cancelKeepsTheSong_data() { addWays(); }
    void cancelKeepsTheSong() {
        QFETCH(int, way);
        Stage s;
        QVERIFY(s.ready);
        Answers answers(QMessageBox::Cancel);
        const QString problem = s.go(way);
        QVERIFY2(problem.isEmpty(), qPrintable(problem));
        const QString changed = s.changedHere();
        QVERIFY2(changed.isEmpty(), qPrintable(changed + QStringLiteral(" (questions asked: %1)").arg(answers.asked)));
        QCOMPARE(answers.asked, 1);
        QVERIFY2(s.words().contains("Nothing was opened"), qPrintable(s.words()));
    }

    // AC-1: no question for a song without unsaved changes.
    void savedSongIsNotAsked_data() { addWays(); }
    void savedSongIsNotAsked() {
        QFETCH(int, way);
        Stage s;
        QVERIFY(s.ready);
        QVERIFY(s.w->saveProjectAs(s.d.filePath("mine.mgproj")).ok());
        Answers answers(QMessageBox::Cancel);
        const QString problem = s.go(way);
        QVERIFY2(problem.isEmpty(), qPrintable(problem));
        QCOMPARE(answers.asked, 0);
        QVERIFY2(s.entered(way).isEmpty(), qPrintable(s.entered(way)));
    }
    // AC-1: Save is the default, Escape cancels.
    void escapeKeepsTheSong() {
        Stage s;
        QVERIFY(s.ready);
        Answers answers(QMessageBox::Discard);
        answers.byEscape = true;
        QCOMPARE(s.go(0), QString());
        QCOMPARE(answers.asked, 1);
        QVERIFY(answers.saveIsDefault);
        QCOMPARE(s.changedHere(), QString());
        QVERIFY2(s.w->statusText().contains("Nothing was opened"), qPrintable(s.w->statusText()));
    }
    // AC-1: a file that cannot be read asks nothing.
    void damagedProjectIsNotAsked() {
        Stage s;
        QVERIFY(s.ready && write(s.otherFile, "{ damaged"));
        Answers answers(QMessageBox::Discard);
        for (const int way : {0, 1, 3}) QCOMPARE(s.go(way), QString());
        QCOMPARE(answers.asked, 0);
        QCOMPARE(s.changedHere(), QString());
    }
    // AC-1: Cancel in New song... makes no folder and keeps what was typed.
    void cancelledNewSongLeavesNoFolder() {
        Stage s;
        QVERIFY(s.ready);
        Answers answers(QMessageBox::Cancel);
        QCOMPARE(s.go(5), QString());
        QCOMPARE(answers.asked, 1);
        QVERIFY(s.newFolders().isEmpty());
        QVERIFY2(s.said.contains("your draft is kept"), qPrintable(s.said));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        s.w->findChild<QAction*>("actionNewSong")->trigger();
        auto* again = s.w->findChild<QuickStartWizard*>();
        QVERIFY(again);
        QCOMPARE(again->findChild<QLineEdit*>("quickStartTitle")->text(), QString("Morning song"));
        again->cancelWizard();
    }
    // AC-1: the empty song of File > New has nothing to save when the song before it was saved; an edit in it has.
    void newEmptySongAfterASavedOneIsNotAsked() {
        Stage s;
        QVERIFY(s.ready);
        QVERIFY(s.w->saveProjectAs(s.d.filePath("mine.mgproj")).ok());
        Answers answers(QMessageBox::Cancel);
        s.w->findChild<QAction*>("actionNew")->trigger();
        QVERIFY(s.doc()->comp().tracks.empty());
        QCOMPARE(s.go(0), QString());
        QCOMPARE(answers.asked, 0);
        QCOMPARE(s.entered(0), QString());
        s.w->findChild<QAction*>("actionNew")->trigger();
        s.doc()->setComposition(piece("Typed after New", 2), "Compose");
        QCOMPARE(s.go(0), QString());
        QCOMPARE(answers.asked, 1);
        QCOMPARE(s.doc()->comp().title, std::string("Typed after New"));
    }
    // AC-1: after Discard in File > New only Undo still has the song; opening another would end Undo, so it asks.
    void newEmptySongAfterDiscardIsAskedAbout() {
        Stage s;
        QVERIFY(s.ready);
        Answers answers(QMessageBox::Discard);
        s.w->findChild<QAction*>("actionNew")->trigger();
        QCOMPARE(answers.asked, 1);
        QVERIFY(s.doc()->comp().tracks.empty());
        answers.answer = QMessageBox::Cancel;
        QCOMPARE(s.go(0), QString());
        QCOMPARE(answers.asked, 2);
        s.doc()->undo();
        QCOMPARE(s.shown(), s.mine);
    }
    // AC-1: a Compose job that ends while the question is open: the answer was about another song.
    void songChangedMeanwhileIsAskedAbout() {
        Stage s;
        QVERIFY(s.ready);
        Answers answers(QMessageBox::Discard);
        answers.whileAsked = [&](int n) {
            if (n == 1) s.doc()->setComposition(piece("Composed meanwhile", 3), "Compose");
            else answers.answer = QMessageBox::Cancel;
        };
        QCOMPARE(s.go(0), QString());
        QCOMPARE(answers.asked, 2);
        QCOMPARE(s.doc()->comp().title, std::string("Composed meanwhile"));
        s.doc()->undo();
        QCOMPARE(s.shown(), s.mine);
    }

    // AC-2: Save writes the song shown, then the other song comes.
    void saveStoresTheSongFirst_data() { addWays(); }
    void saveStoresTheSongFirst() {
        QFETCH(int, way);
        Stage s;
        QVERIFY(s.ready);
        const QString file = s.d.filePath("mine.mgproj");
        s.w->setSavePathProvider([file] { return file; });
        Answers answers(QMessageBox::Save);
        const QString problem = s.go(way);
        QVERIFY2(problem.isEmpty(), qPrintable(problem));
        QCOMPARE(answers.asked, 1);
        const auto saved = loadProject(file.toStdString());
        QVERIFY(saved.ok());
        QCOMPARE(toJson(saved.value()).dump(), s.mine);
        QVERIFY2(s.entered(way).isEmpty(), qPrintable(s.entered(way)));
        QVERIFY(!QFileInfo::exists(s.journal));
    }
    // AC-2: a Save that fails, or without a file, stops the way.
    // The file to open is the file that Save writes: the song just saved is shown, not the version read before the question.
    void sameFileShowsTheSavedSong_data() {
        QTest::addColumn<int>("way");
        QTest::addColumn<bool>("ownFile");
        for (const int way : {0, 1, 3}) {
            QTest::addRow("%s, the song's own file", kWays[way]) << way << true;
            QTest::addRow("%s, the file chosen in the Save dialog", kWays[way]) << way << false;
        }
    }
    void sameFileShowsTheSavedSong() {
        QFETCH(int, way);
        QFETCH(bool, ownFile);
        Stage s;
        QVERIFY(s.ready);
        if (ownFile) {
            QVERIFY(s.doc()->save(s.otherFile).ok());
            QVERIFY(s.doc()->apply("edit", [](Composition& c) {
                c.tracks[0].notes[1].pitch = 74;
                return okStatus();
            }));
        }
        const std::string mine = s.shown();
        s.w->setSavePathProvider([&s] { return s.otherFile; });
        Answers answers(QMessageBox::Save);
        const QString problem = s.go(way);
        QVERIFY2(problem.isEmpty(), qPrintable(problem));
        QCOMPARE(answers.asked, 1);
        const auto saved = loadProject(s.otherFile.toStdString());
        QVERIFY(saved.ok());
        QCOMPARE(toJson(saved.value()).dump(), mine);
        QCOMPARE(s.shown(), mine);
        QVERIFY(!s.doc()->dirty());
        QCOMPARE(QFileInfo(s.doc()->path()).canonicalFilePath(), QFileInfo(s.otherFile).canonicalFilePath());
    }
    void fileUnreadableAfterTheQuestionKeepsTheSong() {
        for (const bool gone : {true, false}) {
            Stage s;
            QVERIFY(s.ready);
            Answers answers(QMessageBox::Discard);
            answers.whileAsked = [&](int) { QVERIFY(gone ? QFile::remove(s.otherFile) : write(s.otherFile, "{ not a project")); };
            const QString problem = s.go(0);
            QVERIFY2(problem.isEmpty(), qPrintable(problem));
            QCOMPARE(answers.asked, 1);
            const QString changed = s.changedHere();
            QVERIFY2(changed.isEmpty(), qPrintable(changed));
            QVERIFY2(s.words().contains("Could not open project"), qPrintable(s.words()));
        }
    }
    void failedSaveStopsTheWay_data() { addWays(); }
    void failedSaveStopsTheWay() {
        QFETCH(int, way);
        for (const bool chosen : {true, false}) {
            Stage s;
            QVERIFY(s.ready);
            const QString file = chosen ? s.otherBundle + "/mine.mgproj" : QString();  // a file is no folder
            s.w->setSavePathProvider([file] { return file; });
            Answers answers(QMessageBox::Save);
            const QString problem = s.go(way);
            QVERIFY2(problem.isEmpty(), qPrintable(problem));
            QCOMPARE(answers.asked, 1);
            const QString changed = s.changedHere();
            QVERIFY2(changed.isEmpty(), qPrintable(changed));
            QVERIFY2(s.words().contains("Not saved"), qPrintable(s.words()));
        }
    }
    void songChangedWhileTheFileIsChosen() {
        Stage s;
        QVERIFY(s.ready);
        const QString file = s.d.filePath("mine.mgproj");
        s.w->setSavePathProvider([&] {
            s.doc()->setComposition(piece("Composed meanwhile", 3), "Compose");
            return file;
        });
        Answers answers(QMessageBox::Save);
        QCOMPARE(s.go(0), QString());
        QCOMPARE(s.doc()->comp().title, std::string("Composed meanwhile"));
        QVERIFY2(s.w->statusText().contains("Not saved: the song changed") && s.w->statusText().contains("Nothing was opened"), qPrintable(s.w->statusText()));
        QVERIFY2(!QFileInfo::exists(file), "the answer saved the song that came meanwhile");
        QVERIFY(s.doc()->dirty() && s.doc()->path().isEmpty());
        QCOMPARE(bytes(s.journal), s.journalBytes);
        answers.answer = QMessageBox::Cancel;  // the song shown now is unsaved, so the next way asks about it
        QCOMPARE(s.go(0), QString());
        QCOMPARE(answers.asked, 2);
        s.doc()->undo();
        QCOMPARE(s.shown(), s.mine);
    }

    // AC-3: what the question says about Undo is what Undo does; the journal follows.
    void discardSaysTheTruth_data() { addWays(); }
    void discardSaysTheTruth() {
        QFETCH(int, way);
        Stage s;
        QVERIFY(s.ready);
        Answers answers(QMessageBox::Discard);
        const QString problem = s.go(way);
        QVERIFY2(problem.isEmpty(), qPrintable(problem));
        QCOMPARE(answers.asked, 1);
        QVERIFY2(s.entered(way).isEmpty(), qPrintable(s.entered(way)));
        const bool journalKept = bytes(s.journal) == s.journalBytes;
        bool undoBringsItBack = false;
        for (int i = 0; i < 20 && s.doc()->canUndo() && !undoBringsItBack; ++i) {
            s.doc()->undo();
            undoBringsItBack = s.shown() == s.mine;
        }
        QCOMPARE(undoBringsItBack, way == 2);
        QVERIFY2(answers.said.contains("Undo still brings the current song back") == undoBringsItBack, qPrintable(answers.said));
        QVERIFY2(answers.said.contains("Undo cannot bring them back") != undoBringsItBack, qPrintable(answers.said));
        QCOMPARE(journalKept, undoBringsItBack);
        QCOMPARE(QFileInfo::exists(s.journal), undoBringsItBack);
    }
    void importSaysThatUndoBringsItBack() {
        Stage s;
        QVERIFY(s.ready);
        const QString mid = s.d.filePath("idea.mid");
        QVERIFY(s.w->exportPlannedMidiTo(mid, false).ok());
        Answers answers(QMessageBox::Discard);
        QVERIFY(s.w->importMidiFile(mid).ok());
        QCOMPARE(answers.asked, 1);
        QVERIFY2(answers.said.contains("Undo still brings the current song back"), qPrintable(answers.said));
        QVERIFY(s.shown() != s.mine);
        s.doc()->undo();
        QCOMPARE(s.shown(), s.mine);
    }
    void anotherWindowsJournalStays() {
        for (const int way : {0, 4}) {
            Stage s(true);
            QVERIFY(s.ready);
            Answers answers(QMessageBox::Discard);
            QCOMPARE(s.go(way), QString());
            QCOMPARE(s.entered(way), QString());
            QCOMPARE(bytes(s.journal), s.journalBytes);
        }
    }
    // AC-3: Discard gives nothing up when the other song then cannot be opened.
    void damagedFolderAfterDiscardLosesNothing() {
        Stage s;
        QVERIFY(s.ready);
        QVERIFY(write(QDir(s.otherFolder).filePath(ws::kDatabaseFileName), std::string(8192, 'x')));
        Answers answers(QMessageBox::Discard);
        QCOMPARE(s.go(4), QString());
        QCOMPARE(answers.asked, 1);
        QCOMPARE(s.changedHere(), QString());
        QVERIFY2(s.said.contains("could not be opened"), qPrintable(s.said));
    }

    // AC-4: the AI's song is complete on disk before the question; Cancel and a failed Save leave it there.
    void keptAiSongCanBeOpened_data() {
        QTest::addColumn<int>("way");
        QTest::addColumn<bool>("saveFails");
        for (const int way : {6, 7}) {
            QTest::addRow("%s, Cancel", kWays[way]) << way << false;
            QTest::addRow("%s, Save fails", kWays[way]) << way << true;
        }
    }
    void keptAiSongCanBeOpened() {
        QFETCH(int, way);
        QFETCH(bool, saveFails);
        Stage direct;  // the same reply, opened at once
        QVERIFY(direct.ready && direct.w->saveProjectAs(direct.d.filePath("mine.mgproj")).ok());
        QCOMPARE(direct.go(way), QString());
        QCOMPARE(direct.entered(way), QString());
        const auto expected = notesOf(direct.doc()->comp());
        const auto expectedBy = author(direct);

        Stage s;
        QVERIFY(s.ready);
        bool storedBefore = false;
        s.w->setSavePathProvider([&s] { return s.otherBundle + "/mine.mgproj"; });  // a file is no folder: the save fails
        Answers answers(saveFails ? QMessageBox::Save : QMessageBox::Cancel);
        answers.whileAsked = [&](int) {
            const QStringList made = s.newFolders();
            storedBefore = made.size() == 1 && QFileInfo::exists(QDir(s.songs.filePath(made.front())).filePath(ws::kDatabaseFileName));
        };
        QCOMPARE(s.go(way), QString());
        QCOMPARE(answers.asked, 1);
        QVERIFY2(storedBefore, "the paid song was not stored when the question came");
        QCOMPARE(s.changedHere(), QString());
        const QStringList made = s.newFolders();
        QCOMPARE(made.size(), 1);
        const QString folder = QDir(s.songs.path()).filePath(made.front());
        QVERIFY2(s.words().contains(QDir::toNativeSeparators(folder)), qPrintable(s.words()));
        QCOMPARE(s.words().contains("Not saved"), saveFails);
        QVERIFY(!s.w->studioShell()->recentSongs().isEmpty());
        QCOMPARE(QFileInfo(s.w->studioShell()->recentSongs().front()).canonicalFilePath(), QFileInfo(folder).canonicalFilePath());

        QVERIFY(s.w->saveProjectAs(s.d.filePath("mine.mgproj")).ok());  // later, from the recent songs
        QVERIFY(s.pickRecent(folder));
        QCOMPARE(s.openFirstRecent(), QString());
        QVERIFY2(s.doc()->attached(), qPrintable(s.words()));
        QVERIFY(!expected.empty());
        QVERIFY(notesOf(s.doc()->comp()) == expected);
        QCOMPARE(author(s), expectedBy);
        QVERIFY2(!expectedBy.isEmpty(), "the AI's song names no model");
    }
    // AC-4: a song that cannot be stored asks nothing; the reply stays in its window.
    void aiSongThatCannotBeStoredAsksNothing() {
        Stage s;
        QVERIFY(s.ready);
        s.w->studioShell()->setNewSongFolder(s.otherBundle + "/songs");  // a file is no folder
        Answers answers(QMessageBox::Discard);
        QCOMPARE(s.go(6), QString());
        QCOMPARE(answers.asked, 0);
        QCOMPARE(s.changedHere(), QString());
        AiNewSongWindow* window = s.w->studioShell()->newSongWindow();
        QVERIFY(window && window->isVisible());
        QVERIFY2(window->statusText().contains("Nothing was saved"), qPrintable(window->statusText()));
        QVERIFY(!window->panel()->keptReplyText().isEmpty());
        window->panel()->setReplyQuestionRunner([](const QString&) { return true; });
    }

    // AC-5: a song in a song folder. Edits that wait are stored before the project file becomes a new version.
    void folderSongStoresWaitingEditsFirst() {
        FolderStage f;
        QVERIFY(f.ready);
        const auto versions = f.doc()->historyEntries().size();
        QVERIFY(f.edit());
        QVERIFY(f.doc()->hasPendingEdits());
        const std::string mine = f.shown();
        QVERIFY2(f.w->openProject(f.other).ok(), qPrintable(f.w->statusText()));
        QCOMPARE(f.doc()->comp().title, std::string("Other song"));
        QCOMPARE(f.doc()->historyEntries().size(), versions + 2);  // the edit, then the project
        f.doc()->undo();
        QCOMPARE(f.shown(), mine);
    }
    void folderSongKeepsWaitingEditsWhenTheyCannotBeStored() {
        FolderStage f;
        QVERIFY(f.ready);
        const auto versions = f.doc()->historyEntries().size();
        QVERIFY(f.edit());
        const std::string mine = f.shown();
        {
            QSqlDatabase other = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4349_lock"));
            other.setDatabaseName(QDir(f.folder).filePath(ws::kDatabaseFileName));
            QVERIFY(other.open());
            QSqlQuery q(other);
            QVERIFY(q.exec(QStringLiteral("BEGIN IMMEDIATE")));  // another program holds the song file
            QVERIFY(!f.w->openProject(f.other).ok());
            const bool shownIsMine = f.shown() == mine, waits = f.doc()->hasPendingEdits();
            const QString told = f.w->statusText();
            QVERIFY(q.exec(QStringLiteral("ROLLBACK")));
            other.close();
            QVERIFY2(shownIsMine, "the project is shown although it was not opened");
            QVERIFY2(waits, "the edit no longer waits");
            QVERIFY2(told.startsWith("Could not open project: ") && told.size() > 30, qPrintable(told));  // refused with the reason
        }
        QSqlDatabase::removeDatabase(QStringLiteral("mg4349_lock"));
        QString why;
        QVERIFY2(f.doc()->retrySave(&why), qPrintable(why));
        QCOMPARE(f.shown(), mine);
        QCOMPARE(f.doc()->historyEntries().size(), versions + 1);  // the edit only
    }
};

MG_QTEST_MAIN(test_other_song_asks, TestOtherSongAsks)
#include "test_other_song_asks.moc"
