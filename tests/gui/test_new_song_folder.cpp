// MG-5250: one setting says where new songs are saved: by the page New song, by New song with AI and by a song opened from an AI batch.
// Offscreen, a stand-in for the AI, invented folders in a temporary place; nothing is written in the person's Documents.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <fstream>
#include <sstream>

#include "../support/mg5234_stand_in_person.h"
#include "ai_new_song_window.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "ai_verb_transport.h"
#include "brief_panel.h"
#include "document.h"
#include "factory_ask_view.h"
#include "mainwindow.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/song_location.h"
#include "midigenesis/qt/studio_profile.h"
#include "midigenesis/qt/usersettings.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "new_song_folder.h"
#include "quick_start_wizard.h"
#include "settings_window.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
namespace fac = mg::ai::factory;

namespace {
QString native(const QString& p) { return QDir::toNativeSeparators(QDir::cleanPath(p)); }

MainWindow::Options opts(const QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}

std::string chartReply() {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/replies/create_valid.txt", std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

class ReplyStub : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("Claude API stub"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest& r) override {
        ++sends;
        sent += r.text;
        VerbSendResult out;
        out.ok = true;
        out.reply = chartReply();
        return out;
    }
    void cancel() override {}
    void recordOutcome(const ai::verbs::VerbOutcome&) override {}
    std::atomic<int> sends{0};
    std::string sent;
};

struct Route {
    std::shared_ptr<ReplyStub> stub = std::make_shared<ReplyStub>();
    void use() const {  // after the window is made: it sets its own route
        VerbRoute r;
        r.chosen = [] { return true; };
        r.transport = [s = stub] { return std::static_pointer_cast<VerbTransport>(s); };
        setVerbRoute("api", r);
    }
    ~Route() { clearVerbRoute("api"); }
};

QStringList songsIn(const QString& folder) { return QDir(folder).entryList(QDir::Dirs | QDir::NoDotAndDotDot); }

// The page in Settings > Advanced, found by the search as a person would, with the system's folder window answered by `answer`.
NewSongFolderPage* folderPage(MainWindow& w, QString* answer) {
    auto* sw = installSettingsWindow(&w);
    if (!sw->search(QStringLiteral("folder for new songs")).contains(QStringLiteral("advanced.newSongs"))) return nullptr;
    if (!sw->openEntry(QStringLiteral("advanced.newSongs"))) return nullptr;
    auto* page = qobject_cast<NewSongFolderPage*>(sw->page(QStringLiteral("newSongFolder")));
    if (page && answer) page->setPicker([answer](const QString&) { return *answer; });
    return page;
}

template <typename T>
T* part(QWidget* in, const char* name) {
    return in->findChild<T*>(QLatin1String(name));
}

void pressByKey(QPushButton* b) {
    b->setFocus();
    QTest::keyClick(b, Qt::Key_Space);
}

// New song with AI up to the preview of what will be sent.
AiNewSongWindow* prepared(MainWindow& w, const Route& route) {
    route.use();
    SimpleComposePage* p = w.studioShell()->composePage();
    p->promptEdit()->setPlainText(QStringLiteral("an industrial metal song at 140 BPM"));
    return p->create() ? w.studioShell()->newSongWindow() : nullptr;
}

bool answered(AiNewSongWindow* win) {
    if (!win->panel()->confirmSend()) return false;
    return QTest::qWaitFor([win] { return !win->panel()->busy() && win->panel()->preview()->applyEnabled(); }, 10000);
}

QString placeText(AiNewSongWindow* win) {
    auto* line = part<QLabel>(win, "aiNewSongPlace");
    return line ? line->text() : QString();
}
}  // namespace

class TestNewSongFolder : public QObject {
    Q_OBJECT
private slots:
    void allThreeWaysUseTheSetting_data();
    void allThreeWaysUseTheSetting();
    void defaultStays();
    void syncedFolderIsNamed();
    void ownProfileNamesNothingOfThePerson();
    void unusableFolderCostsNothing();
    void keptDraftFollows();
    void changeByAnotherProgramIsSeen();
    void otherReasonOffersNoSave();
};

void TestNewSongFolder::allThreeWaysUseTheSetting_data() {
    QTest::addColumn<int>("way");
    QTest::newRow("page New song") << 0;
    QTest::newRow("New song with AI") << 1;
    QTest::newRow("a song of an AI batch") << 2;
}

void TestNewSongFolder::allThreeWaysUseTheSetting() {
    QFETCH(int, way);
    QTemporaryDir d, before, chosen;
    const QString old = QDir(before.path()).filePath("Old song");
    QVERIFY(QDir().mkpath(old));
    {
        QFile f(QDir(old).filePath("workspace.sqlite"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("an old song");
    }
    Route route;
    {
        MainWindow w(opts(d));
        w.studioShell()->setNewSongFolder(before.path());
        AiNewSongWindow* win = nullptr;
        if (way == 1) {  // open before the change: it follows
            win = prepared(w, route);
            QVERIFY(win);
            QVERIFY2(placeText(win).contains(native(before.path())), qPrintable(placeText(win)));
        }
        QString answer = chosen.path();
        NewSongFolderPage* page = folderPage(w, &answer);
        QVERIFY(page);
        pressByKey(part<QPushButton>(page, "newSongFolderChoose"));
        QCOMPARE(part<QLabel>(page, "newSongFolderPath")->text(), native(chosen.path()));
        if (win) QVERIFY2(placeText(win).contains(native(chosen.path())), qPrintable(placeText(win)));
        QVERIFY(songsIn(chosen.path()).isEmpty());
        if (way == 1) {
            QVERIFY(answered(win));
            QVERIFY2(win->panel()->applyResult(), qPrintable(win->panel()->statusText()));
            QCOMPARE(songsIn(chosen.path()).size(), 1);
            QCOMPARE(route.stub->sends.load(), 1);
            QVERIFY(route.stub->sent.find(QFileInfo(chosen.path()).fileName().toStdString()) == std::string::npos);
        }
    }
    MainWindow w(opts(d));  // a new start
    QCOMPARE(w.studioShell()->newSongFolder(), native(chosen.path()));
    if (way == 0) {
        auto* wizard = qobject_cast<QuickStartWizard*>(w.studioShell()->openNewSongWizard());
        QVERIFY(wizard);
        QCOMPARE(part<QLineEdit>(wizard, "quickStartParent")->text(), native(chosen.path()));
        part<QLineEdit>(wizard, "quickStartTitle")->setText(QStringLiteral("Morning song"));
        part<QPlainTextEdit>(wizard, "briefPrompt")->setPlainText(QStringLiteral("A bright acoustic morning song"));
        for (int i = 0; i < 3; ++i) QVERIFY2(wizard->next(), qPrintable(wizard->statusText()));
        QVERIFY2(wizard->createSong(), qPrintable(wizard->statusText()));
    } else if (way == 2) {
        QFile mock(d.filePath("mock.json"));
        QVERIFY(mock.open(QIODevice::WriteOnly));
        mock.write(QByteArray::fromStdString(Json(JsonObject{{"schema", Json("mg.factory.mock/1")}, {"default", Json(JsonObject{{"text", Json(chartReply())}})}}).dump()));
        mock.close();
        FactoryAskView::setEnvSource([base = d.path()](QWidget*) -> std::optional<FactoryAskView::Env> {
            FactoryAskView::Env env;
            env.runsFolder = base + QStringLiteral("/runs");
            env.arm = [base]() -> Result<fac::Arm> {
                Json j(JsonObject{{"schema", Json(fac::kArmSchema)}, {"route", Json("mock")}, {"model", Json("mock")}, {"mock", Json("mock.json")}});
                return fac::parseArm(j, pathFromUtf8(base.toStdString()));
            };
            env.resolve = [](const fac::Arm& arm, const std::filesystem::path&) { return fac::makeMockRoute(arm); };
            return env;
        });
        const auto reset = qScopeGuard([] { FactoryAskView::setEnvSource({}); });
        route.use();
        SimpleComposePage* p = w.studioShell()->composePage();
        p->promptEdit()->setPlainText(QStringLiteral("make 5 funk songs"));
        QVERIFY(p->create());
        FactoryAskView* v = w.studioShell()->factoryAskView();
        QVERIFY(v && v->approve());
        QVERIFY(v->waitIdle(60000));
        QVERIFY2(v->openDelivered(1), qPrintable(v->statusText()));
    }
    QCOMPARE(songsIn(chosen.path()).size(), 1);
    QCOMPARE(songsIn(before.path()), QStringList{QStringLiteral("Old song")});
    QCOMPARE(QDir(old).entryList(QDir::Files), QStringList{QStringLiteral("workspace.sqlite")});
    QFile f(QDir(old).filePath("workspace.sqlite"));
    QVERIFY(f.open(QIODevice::ReadOnly));
    QCOMPARE(f.readAll(), QByteArray("an old song"));
}

// Without a value every way names Documents\MidiGenesis. No song is made there: it would be the person's own folder.
void TestNewSongFolder::defaultStays() {
    QTemporaryDir d, other;
    const QString documents = native(QDir(qt::studioDocumentsFolder()).filePath("MidiGenesis"));
    Route route;
    MainWindow w(opts(d));
    QCOMPARE(native(w.studioShell()->newSongFolder()), documents);
    AiNewSongWindow* win = prepared(w, route);
    QVERIFY(win);
    QVERIFY2(placeText(win).contains(documents), "New song with AI names no folder before Send");
    auto* wizard = qobject_cast<QuickStartWizard*>(w.studioShell()->openNewSongWizard());
    QVERIFY(wizard);
    QCOMPARE(part<QLineEdit>(wizard, "quickStartParent")->text(), documents);

    // A value that is no full path, for example after an edit by hand: the default, and the page says so.
    auto settings = qt::openUserSettings(d.filePath("settings.ini"));
    settings->setValue(QLatin1String(kNewSongFolderKey), QStringLiteral("my songs"));
    settings->sync();
    QCOMPARE(w.studioShell()->newSongFolder(), documents);
    QString answer = other.path();
    NewSongFolderPage* page = folderPage(w, &answer);
    QVERIFY(page);
    auto* path = part<QLabel>(page, "newSongFolderPath");
    auto* standard = part<QPushButton>(page, "newSongFolderDefault");
    QCOMPARE(path->text(), documents);
    QVERIFY(part<QLabel>(page, "newSongFolderNote")->text().contains(QStringLiteral("my songs")));
    pressByKey(part<QPushButton>(page, "newSongFolderChoose"));
    QCOMPARE(path->text(), native(other.path()));
    pressByKey(standard);  // back to the default: the value is gone
    QCOMPARE(path->text(), documents);
    QVERIFY(!standard->isEnabled());
    settings->sync();
    QVERIFY(!settings->contains(QLatin1String(kNewSongFolderKey)));
    QCOMPARE(route.stub->sends.load(), 0);
}

void TestNewSongFolder::syncedFolderIsNamed() {
    QTemporaryDir d, plain;
    const QString synced = d.filePath("OneDrive - Company/Documents/MidiGenesis");
    const QString place = native(QDir::home().filePath("MidiGenesis Songs"));
    const bool homeIsPlain = !locationRisk(place.toStdString());
    QCOMPARE(suggestedSongFolder(synced), homeIsPlain ? place : QString());
    QCOMPARE(suggestedSongFolder(synced, d.filePath("OneDrive")), QString());  // the user folder is synced as well
    QCOMPARE(suggestedSongFolder(plain.path()), QString());

    Route route;
    MainWindow w(opts(d));
    w.studioShell()->setNewSongFolder(synced);
    AiNewSongWindow* win = prepared(w, route);
    QVERIFY(win);
    QVERIFY2(placeText(win).contains(native(synced)) && placeText(win).contains(QStringLiteral("Warning: ")) &&
                 placeText(win).contains(QStringLiteral("Settings > Advanced > Folder for new songs")),
             qPrintable(placeText(win)));
    QCOMPARE(route.stub->sends.load(), 0);

    auto* wizard = qobject_cast<QuickStartWizard*>(w.studioShell()->openNewSongWizard());
    QVERIFY(wizard);
    auto* parent = part<QLineEdit>(wizard, "quickStartParent");
    auto* fill = part<QPushButton>(wizard, "quickStartSuggest");
    QVERIFY(!part<QLabel>(wizard, "quickStartLocationNotes")->text().isEmpty());
    QCOMPARE(!fill->isHidden(), homeIsPlain);
    if (homeIsPlain) {
        fill->click();
        QCOMPARE(parent->text(), place);
        QVERIFY(fill->isHidden());
        QCOMPARE(w.studioShell()->newSongFolder(), native(synced));  // for this song only
    }
    wizard->close();

    NewSongFolderPage* page = folderPage(w, nullptr);
    QVERIFY(page);
    auto* note = part<QLabel>(page, "newSongFolderNote");
    auto* suggest = part<QPushButton>(page, "newSongFolderSuggest");
    QVERIFY2(note->text().contains(QStringLiteral("Warning: ")), qPrintable(note->text()));
    QCOMPARE(!suggest->isHidden(), homeIsPlain);
    if (homeIsPlain) {
        const bool there = QFileInfo::exists(place);
        QVERIFY(suggest->text().contains(place));
        pressByKey(suggest);
        QCOMPARE(w.studioShell()->newSongFolder(), place);
        QVERIFY(note->isHidden() && suggest->isHidden());
        QVERIFY2(!placeText(win).contains(QStringLiteral("Warning")), qPrintable(placeText(win)));
        QCOMPARE(QFileInfo::exists(place), there);  // setting a folder makes none
    }
    w.studioShell()->setNewSongFolder(synced);
    NewSongFolderPage syncedHome(d.filePath("settings.ini"), nullptr, d.filePath("OneDrive"));
    QVERIFY(part<QLabel>(&syncedHome, "newSongFolderNote")->text().contains(QStringLiteral("Warning: ")));
    QVERIFY(part<QPushButton>(&syncedHome, "newSongFolderSuggest")->isHidden());
    QVERIFY(!QFileInfo::exists(synced));
}

// FR-013: with a profile of its own in a synced folder, neither the settings nor the page New song proposes the person's user folder.
void TestNewSongFolder::ownProfileNamesNothingOfThePerson() {
    mgtest::StandInPerson person;
    QTemporaryDir d;
    // The folder and the proposal of the page New song, then those of the settings; a hidden button proposes nothing.
    const auto shown = [&d](const QString& settingsFile) {
        MainWindow::Options o = opts(d);
        o.settingsFile = settingsFile;
        MainWindow w(o);
        auto* wizard = qobject_cast<QuickStartWizard*>(w.studioShell()->openNewSongWizard());
        NewSongFolderPage* page = folderPage(w, nullptr);
        if (!wizard || !page) return QStringList{QStringLiteral("a page is missing")};
        const auto proposed = [](const QPushButton* b) { return b->isHidden() ? QString() : b->text(); };
        const QStringList out{part<QLineEdit>(wizard, "quickStartParent")->text(), proposed(part<QPushButton>(wizard, "quickStartSuggest")),
                              part<QLabel>(page, "newSongFolderPath")->text(), proposed(part<QPushButton>(page, "newSongFolderSuggest"))};
        wizard->close();
        return out;
    };

    // Without one: as before.
    const QString persons = d.filePath("settings.ini"), synced = native(d.filePath("OneDrive/songs"));
    {
        QSettings settings(persons, QSettings::IniFormat);
        QVERIFY(setNewSongFolder(settings, synced).ok());
    }
    const QString place = native(QDir::home().filePath("MidiGenesis Songs"));
    const QString use = locationRisk(place.toStdString()) ? QString() : QStringLiteral("Use ") + place;
    const QStringList before{synced, use, synced, use};
    QCOMPARE(shown(persons), before);

    const auto own = qt::openStudioProfile(d.filePath("OneDrive/profile"));
    QVERIFY2(own.ok(), own.ok() ? "" : own.error().message.c_str());
    qt::useStudioProfile(own.value());
    const QString songs = native(QDir(own.value().songsDir).filePath("MidiGenesis"));
    QVERIFY(!folderWarning(songs).isEmpty());  // it is synced, so a proposal would be due
    QCOMPARE(shown(own.value().settingsFile), (QStringList{songs, QString(), songs, QString()}));

    qt::clearStudioProfileForTests();
    QCOMPARE(shown(persons), before);
}

void TestNewSongFolder::unusableFolderCostsNothing() {
    QTemporaryDir d, good;
    QFile file(d.filePath("a file"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();
    const QString bad = d.filePath("a file/songs");
    QVERIFY(QDir().mkpath(d.filePath("Song")));
    QFile db(d.filePath("Song/") + QLatin1String(ws::kDatabaseFileName));
    QVERIFY(db.open(QIODevice::WriteOnly));
    db.close();

    Route route;
    MainWindow w(opts(d));
    w.studioShell()->setNewSongFolder(good.path());
    QString answer;
    NewSongFolderPage* page = folderPage(w, &answer);
    QVERIFY(page);
    auto* choose = part<QPushButton>(page, "newSongFolderChoose");
    for (const QString& no : {bad, d.filePath("Song"), d.filePath("Song/takes"), QStringLiteral("songs"), QString()}) {
        answer = no;
        pressByKey(choose);
        QCOMPARE(w.studioShell()->newSongFolder(), native(good.path()));  // the earlier folder stays
        if (!no.isEmpty()) QVERIFY2(part<QLabel>(page, "newSongFolderNote")->text().contains(native(no)), qPrintable(no));
    }

    w.studioShell()->setNewSongFolder(bad);  // it could be used when it was set, and now it can't
    AiNewSongWindow* win = prepared(w, route);
    QVERIFY(win);
    QVERIFY2(placeText(win).contains(native(bad)) && placeText(win).contains(QStringLiteral("can't be saved")), qPrintable(placeText(win)));
    QCOMPARE(route.stub->sends.load(), 0);
    QVERIFY(answered(win));
    (void)win->panel()->applyResult();
    auto* save = part<QPushButton>(win, "aiNewSongSave");
    QVERIFY(win->isVisible() && !save->isHidden());
    QVERIFY(win->savedFolder().isEmpty());
    save->click();  // still not possible: it stays
    QVERIFY(win->isVisible() && !save->isHidden());

    answer = good.path();
    pressByKey(choose);
    QVERIFY2(placeText(win).contains(native(good.path())), qPrintable(placeText(win)));
    save->click();
    QVERIFY2(!win->savedFolder().isEmpty(), qPrintable(win->statusText()));
    QCOMPARE(songsIn(good.path()).size(), 1);
    QCOMPARE(route.stub->sends.load(), 1);
}

void TestNewSongFolder::keptDraftFollows() {
    QTemporaryDir d, first, second, own;
    QSettings settings(d.filePath("s.ini"), QSettings::IniFormat);
    // Leaves a draft with the title `title`, and the location `typed` when there is one; then says which location a new page shows.
    const auto kept = [&](const QString& typed) {
        StudioDocument doc;
        QuickStartWizard w(&doc, settings, {});
        part<QLineEdit>(&w, "quickStartTitle")->setText(QStringLiteral("Kept"));
        if (!typed.isEmpty()) part<QLineEdit>(&w, "quickStartParent")->setText(typed);
        w.cancelWizard();
    };
    const auto shown = [&] {
        StudioDocument doc;
        QuickStartWizard w(&doc, settings, {});
        return part<QLineEdit>(&w, "quickStartParent")->text();
    };
    QVERIFY(setNewSongFolder(settings, first.path()).ok());
    kept({});
    QCOMPARE(shown(), native(first.path()));
    QVERIFY(setNewSongFolder(settings, second.path()).ok());
    QCOMPARE(shown(), native(second.path()));  // only filled in: it follows
    kept(own.path());
    QVERIFY(setNewSongFolder(settings, first.path()).ok());
    QCOMPARE(native(shown()), native(own.path()));  // chosen: it stays
    QCOMPARE(newSongFolder(settings).path, native(first.path()));

    kept(defaultNewSongFolder());  // a draft from before this setting
    settings.remove(QStringLiteral("quickstart/filledFolder"));
    QCOMPARE(shown(), native(first.path()));
}

// FR-009: another studio changed the folder; the line is right when the person is back in this window.
void TestNewSongFolder::changeByAnotherProgramIsSeen() {
    QTemporaryDir d, first, second;
    Route route;
    MainWindow w(opts(d));
    w.studioShell()->setNewSongFolder(first.path());
    AiNewSongWindow* win = prepared(w, route);
    QVERIFY(win);
    QVERIFY2(placeText(win).contains(native(first.path())), qPrintable(placeText(win)));
    {  // the file is written over, as by another program
        QSettings now(d.filePath("settings.ini"), QSettings::IniFormat), other(d.filePath("other.ini"), QSettings::IniFormat);
        for (const QString& key : now.allKeys()) other.setValue(key, now.value(key));
        QVERIFY(setNewSongFolder(other, second.path()).ok());
        other.sync();
    }
    QFile from(d.filePath("other.ini")), to(d.filePath("settings.ini"));
    QVERIFY(from.open(QIODevice::ReadOnly) && to.open(QIODevice::WriteOnly | QIODevice::Truncate));
    to.write(from.readAll());
    to.close();
    QEvent back(QEvent::WindowActivate);
    QApplication::sendEvent(win, &back);
    QVERIFY2(placeText(win).contains(native(second.path())), qPrintable(placeText(win)));
}

// FR-010: a song folder was opened meanwhile. Another folder for new songs can't help, so neither the advice nor the button comes.
void TestNewSongFolder::otherReasonOffersNoSave() {
    QTemporaryDir d, songs;
    Route route;
    MainWindow w(opts(d));
    w.studioShell()->setNewSongFolder(songs.path());
    AiNewSongWindow* win = prepared(w, route);
    QVERIFY(win && answered(win));
    QVERIFY(w.document()->attachWorkspace(d.filePath("Open song"), "Open song").ok());
    (void)win->panel()->applyResult();
    QVERIFY2(win->isVisible() && win->savedFolder().isEmpty() && win->statusText().contains("already open"), qPrintable(win->statusText()));
    QVERIFY2(!win->statusText().contains("Save the song"), qPrintable(win->statusText()));
    auto* save = part<QPushButton>(win, "aiNewSongSave");
    QVERIFY(save && save->isHidden());
    QVERIFY(!win->panel()->keptReplyText().isEmpty());  // the answer is still kept
    QCOMPARE(songsIn(songs.path()).size(), 0);
}

MG_QTEST_MAIN(test_new_song_folder, TestNewSongFolder)
#include "test_new_song_folder.moc"
