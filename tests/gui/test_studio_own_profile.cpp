// MG-5234: a start of the studio with its own profile leaves the person's things alone. The start is the program's own
// (runStudio, src/gui/studio_start.cpp), the person is a stand-in (tests/support/mg5234_stand_in_person.h): their files are
// compared before and after by name, size, time and SHA-256, and their key store counts every question.
//   leavesThePersonAlone: every kind of start, with a song folder where the start takes one.
//   seesAStartWithoutTheSwitch: the control. The same start without the switch changes the person's files and asks for the key.
//   noteAndOwnContent, songsComeBackKeysDoNot: what the person sees, and the second start.
//   keyTextsNameTheStoreInUse: no text says that a key is kept in the computer's key store when it is kept in memory.
//   refusals: no window, exit code 2, the reason on the error output, the person's places as they were.
// Only smoke starts, so nothing waits for a person and nothing looks for a local model. No provider, no network.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStatusBar>
#include <QtTest>

#include "../support/mg5234_stand_in_person.h"
#include "../support/make_song_folder.h"
#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "connect_claude_dialog.h"
#include "guided_tour.h"
#include "mainwindow.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/qt/ai_account.h"
#include "panels.h"
#include "provider_studio.h"
#include "start_screen.h"
#include "studio_shell.h"
#include "studio_start.h"

using namespace mg;
using namespace mg::gui;
using mgtest::contents;
using mgtest::differences;
using mgtest::StandInPerson;

namespace {
// Every text of a window, its parts and its menus that a person can read or hear, one line for each.
QStringList textsOf(QWidget& window) {
    QStringList out;
    const auto take = [&](const QObject* o) {
        for (const char* what : {"text", "plainText", "placeholderText", "title", "toolTip", "statusTip", "whatsThis", "accessibleName", "accessibleDescription"})
            if (const QString t = o->property(what).toString(); !t.isEmpty()) out << o->objectName() + "." + what + ": " + t;
        if (const auto* box = qobject_cast<const QComboBox*>(o))
            for (int i = 0; i < box->count(); ++i) out << o->objectName() + ": " + box->itemText(i);
    };
    take(&window);
    for (const QObject* o : window.findChildren<QObject*>()) take(o);
    return out;
}
}  // namespace

class TestStudioOwnProfile : public QObject {
    Q_OBJECT
    std::unique_ptr<StandInPerson> person_;
    std::unique_ptr<QTemporaryDir> scratch_;
    QMap<QString, QString> before_;

    QString at(const QString& name) const { return QDir(scratch_->path()).filePath(name); }
    QStringList profile() const { return {"--profile", at("own")}; }

    struct Started {
        int code = -1;
        int windows = 0;
        QString told;       // the refusal
        bool inABox = false;  // and whether the person is shown it in a message box
    };
    static Started start(const QStringList& arguments, const std::function<void(MainWindow&)>& look = {}) {
        Started s;
        StudioStartHooks hooks;
        hooks.opened = [&](MainWindow& w) { ++s.windows; if (look) look(w); };
        hooks.refused = [&](const QString& text, bool messageBox) { s.told = text; s.inABox = messageBox; };
        s.code = runStudio(*qApp, QStringList{"midigenesis_studio"} + arguments, hooks);
        return s;
    }
    QString personsChanges() const { return differences(before_, contents(person_->root())); }

private slots:
    // The stand-in person has used the studio before: settings, app data and one song in the recent songs.
    void init() {
        person_ = std::make_unique<StandInPerson>();
        scratch_ = std::make_unique<QTemporaryDir>();
        QVERIFY(scratch_->isValid());
        QVERIFY(mgtest::newSongFolder(person_->at("documents/their song")) && mgtest::newSongFolder(at("song")));
        const Started s = start({"--smoke-test", "--workspace", person_->at("documents/their song")});
        QCOMPARE(s.code, 0);
        QCOMPARE(s.windows, 1);
        QVERIFY(QFileInfo::exists(person_->at("local/MidiGenesis/MidiGenesis Studio/library.sqlite")));
        before_ = contents(person_->root());
        QVERIFY(before_.size() > 5);
        person_->keys->calls = 0;
    }
    void cleanup() {
        person_.reset();
        scratch_.reset();
    }

    void leavesThePersonAlone_data() {
        QTest::addColumn<QStringList>("arguments");
        QTest::newRow("smoke test") << QStringList{"--smoke-test"};
        QTest::newRow("classic layout") << QStringList{"--smoke-test", "--shell=classic"};
        QTest::newRow("unknown layout") << QStringList{"--smoke-test", "--shell=unknown"};
        QTest::newRow("a song folder") << QStringList{"--smoke-test", "--workspace", "SCRATCH/song"};
        QTest::newRow("window check with a song") << QStringList{"--smoke-window", "--workspace", "SCRATCH/song"};
        QTest::newRow("offer pending") << QStringList{"--smoke-offer-pending"};
        QTest::newRow("monitor") << QStringList{"--smoke-test", "--monitor", "SCRATCH/runs"};
    }
    void leavesThePersonAlone() {
        QFETCH(QStringList, arguments);
        QVERIFY(QDir().mkpath(at("runs")));
        arguments.replaceInStrings("SCRATCH", scratch_->path());
        const Started s = start(arguments + profile());
        QCOMPARE(s.code, 0);
        QCOMPARE(s.windows, arguments.contains("--monitor") ? 0 : 1);
        QCOMPARE(personsChanges(), QString());
        QCOMPARE(person_->keys->calls, 0);
        QVERIFY2(QFileInfo(at("own")).isDir(), "the profile was not used");
        if (!arguments.contains("--monitor")) QVERIFY(QFileInfo::exists(at("own/data/library.sqlite")));
    }

    void seesAStartWithoutTheSwitch() {
        const Started s = start({"--smoke-test", "--workspace", at("song")});
        QCOMPARE(s.code, 0);
        const QString changes = personsChanges();
        QVERIFY2(changes.contains("recent"), qPrintable(changes));
        QVERIFY2(changes.count('\n') >= 1, qPrintable(changes));
        QVERIFY(person_->keys->calls > 0);
        QVERIFY(!QFileInfo::exists(at("own")));
    }

    void noteAndOwnContent() {
        QString note, tip, described, title;
        QStringList songs;
        bool shown = false;
        (void)start(QStringList{"--smoke-test"} + profile(), [&](MainWindow& w) {
            title = w.windowTitle();
            songs = w.studioShell()->recentSongs();
            if (const auto* label = w.statusBar()->findChild<QLabel*>("ownProfileNote")) {
                note = label->text();
                tip = label->toolTip();
                described = label->accessibleDescription();
                shown = label->isVisibleTo(&w);
            }
        });
        QCOMPARE(songs, QStringList());  // not the person's song
        QCOMPARE(note, QStringLiteral("Own profile: own. Keys are forgotten when the studio closes."));
        QVERIFY(shown);
        QCOMPARE(QDir(tip), QDir(at("own")));
        QCOMPARE(QDir(described), QDir(at("own")));
        QVERIFY2(!title.contains("rofile"), qPrintable(title));

        mg::qt::clearStudioProfileForTests();
        person_->settingsHere();
        bool noteThere = true;
        (void)start({"--smoke-test"}, [&](MainWindow& w) { noteThere = w.statusBar()->findChild<QLabel*>("ownProfileNote") != nullptr; });
        QVERIFY(!noteThere);
    }

    void songsComeBackKeysDoNot() {
        const QString target = "MidiGenesis/test/mg5234";
        (void)start(QStringList{"--smoke-test", "--workspace", at("song")} + profile(), [&](MainWindow&) {
            QVERIFY(mg::qt::makePlatformCredentialStore()->write(target, mgtest::kInventedKey).ok());
        });
        for (const QString& name : contents(at("own")).keys()) {
            QFile f(at("own/" + name));
            if (f.open(QIODevice::ReadOnly)) QVERIFY2(!f.readAll().contains("FAKE-invented"), qPrintable(name));
        }
        QStringList songs;
        std::optional<QString> key = "not asked";
        (void)start(QStringList{"--smoke-test"} + profile(), [&](MainWindow& w) {
            songs = w.studioShell()->recentSongs();
            key = mg::qt::makePlatformCredentialStore()->read(target);
        });
        QCOMPARE(songs, QStringList{QDir::toNativeSeparators(at("song"))});
        QVERIFY(!key);
        QCOMPARE(personsChanges(), QString());
        QCOMPARE(person_->keys->calls, 0);
    }

    // The same places with and without the switch: what they say about where a key is kept.
    static QStringList keyTexts(MainWindow& w, QStringList* named) {
        QStringList all;
        ModelManager* models = w.findChild<ModelManager*>();
        ProviderStudio* studio = w.providerStudio();
        auto* wiring = w.findChild<AiConnectionWiring*>("aiConnectionWiring");
        if (!models || !studio || !wiring) return {"a panel of the test is missing"};
        models->setProvider(qt::ProviderChoice::Claude);
        if (!models->saveApiKey(mgtest::kInventedKey)) return {"the key was not saved"};
        studio->setMode(ProviderStudio::Mode::Claude);
        all += textsOf(w);
        studio->setMode(ProviderStudio::Mode::Local);
        all += textsOf(*studio);
        QWidget host;
        AiSettingsPage* page = wiring->createAiSettingsPage(&host);  // not shown, so it looks for no local model
        all += textsOf(host);
        all << page->replaceKey(mgtest::kInventedKey) << page->removeKey() << qt::keyStateText(qt::KeyState::Stored);
        // The stored key is chosen and then gone: the note of the Models panel names the store too.
        if (!models->saveApiKey(mgtest::kInventedKey) || !models->switchAccount(QString(mg::ai::kCredentialManagerAccount))) return {"the key was not chosen"};
        all += textsOf(*models);
        models->removeApiKey();
        all += textsOf(*models);
        GuidedTourDialog tour(nullptr, {});
        for (int i = 0; i < 40 && all.last() != tour.textLabel()->text(); ++i) {
            all << textsOf(tour) << tour.textLabel()->text();
            if (tour.nextButton()->text().contains("inish")) break;
            tour.goNext();
        }
        const auto part = [&](const char* name, const char* what) {
            const QObject* o = w.findChild<QObject*>(name);
            if (!o) o = host.findChild<QObject*>(name);
            return QString(name) + ": " + (o ? o->property(what).toString() : QStringLiteral("missing"));
        };
        *named << part("apiKeyField", "placeholderText") << part("saveApiKey", "accessibleName") << part("saveAccountToCredentialManager", "accessibleName")
               << part("saveAccountToCredentialManager", "text") << part("aiKeyReplace", "accessibleName") << part("aiKeyRemove", "accessibleName")
               << qt::keyStateText(qt::KeyState::Stored);
        return all;
    }
    void keyTextsNameTheStoreInUse() {
        const QString computers = "Credential Manager", memory = "this studio's memory (forgotten when it closes)";
        QStringList all, named;
        QString agreed;  // what the person agrees to in the Connect Claude window
        (void)start(QStringList{"--smoke-test"} + profile(), [&](MainWindow& w) { all = keyTexts(w, &named), agreed = ConnectClaudeDialog::consentStatement(); });
        QVERIFY(!agreed.contains(computers));
        QVERIFY2(all.size() > 100, qPrintable(all.join('\n')));
        for (const QString& text : all)
            QVERIFY2(!text.contains(computers) && !text.contains("credential-manager"), qPrintable(text));
        QCOMPARE(named.size(), 7);
        named << agreed;
        for (const QString& text : named) QVERIFY2(text.contains(memory), qPrintable(text));
        QVERIFY2(all.filter("the selected key in " + memory + " is not stored any more").size() > 0, "the note about the chosen key");
        QVERIFY2(all.filter("Switched to the key in " + memory).size() > 0, "the notice of the choice");
        QVERIFY2(all.filter("key in " + memory).size() >= 2, "the lists of accounts");
        QVERIFY2(all.filter("Guided", Qt::CaseInsensitive).size() > 0 && all.filter("keeps it in " + memory).size() > 0, "the guided tour");
        QVERIFY2(all.filter("bearer token is read from " + memory).size() > 0, "the local server's token");
        QCOMPARE(person_->keys->calls, 0);

        // Without the switch every one of them is byte for byte as before this feature (copied from main 06b817af03).
        mg::qt::clearStudioProfileForTests();
        person_->settingsHere();
        named.clear();
        (void)start({"--smoke-test"}, [&](MainWindow& w) { all = keyTexts(w, &named); });
        const QString stored = "A Claude key is stored in Windows Credential Manager. It is never shown.";
        const QStringList asBefore{"apiKeyField: paste your API key; it is stored only in Windows Credential Manager",
                                   "saveApiKey: Save the API key to Windows Credential Manager",
                                   "saveAccountToCredentialManager: Save the account key to Windows Credential Manager",
                                   "saveAccountToCredentialManager: Save to Credential Manager",
                                   "aiKeyReplace: Store the pasted key in Windows Credential Manager",
                                   "aiKeyRemove: Delete the stored key from Windows Credential Manager", stored};
        QCOMPARE(named, asBefore);
        QVERIFY(all.filter(memory).isEmpty());
        for (const QString& text :
             {QStringLiteral("Credential Manager key"), QStringLiteral("Windows Credential Manager key"), QStringLiteral("Credential source: credential-manager."),
              QStringLiteral(" Active key: Windows Credential Manager (stored there; never shown)."),
              QStringLiteral("Switched to the Credential Manager key by your choice."),
              QStringLiteral("Local server: an optional bearer token is read from the Windows Credential Manager when configured; LM Studio needs none by default."),
              QStringLiteral("For Claude, paste your Anthropic API key: the studio checks it, keeps it in Windows Credential Manager and picks the newest Opus model. Use is "
                             "billed to your key.")})
            QVERIFY2(!all.filter(text).isEmpty(), qPrintable(text));
        // Texts that need a state the stand-in's store never has: the words pass through unchanged.
        for (const QString& text :
             {QStringLiteral("the Credential Manager key is chosen in the Models panel, but there is no API key stored; nothing was sent and no other key was used. "
                             "Store the key again or choose an account of the key file there"),
              QStringLiteral("the selected Credential Manager key is not stored any more"),
              QStringLiteral("the stored key is still present after the delete; remove it in Windows Credential Manager"), QStringLiteral("credential-manager"),
              QStringLiteral("The connection could not be saved securely (Windows Credential Manager or settings). Nothing was changed.")})
            QCOMPARE(mg::qt::keyStoreWords(text), text);
        QCOMPARE(ConnectClaudeDialog::consentStatement(),
                 QStringLiteral("Connect sends this key to the official Claude API (api.anthropic.com, secure connection) to check it and to list "
                                "the models it can use; MidiGenesis then picks the newest Opus model, or the model pinned in the settings. After "
                                "connecting, your prompts and the "
                                "musical context you choose are sent to Claude only when you ask for AI work. Anthropic bills that use to your "
                                "account. The key is kept only in Windows Credential Manager, never in settings, projects or logs. Pressing "
                                "Connect allows this; you can disconnect or revoke consent later."));
    }

    // An acceptance stored by an earlier session is read and doesn't allow contact before this session's yes. The bytes are
    // those that release.offline_pre_acceptance writes for the real program.
    void anEarlierAcceptanceIsNoYesNow() {
        const QString name = QCoreApplication::organizationName() + "/" + QCoreApplication::applicationName() + ".ini";
        mgtest::writeFile(at("own/" + name), "[ai]\nonlineOffer\\choice=ai\n");
        std::string state;
        ai::OfferChoice choice = ai::OfferChoice::Undecided;
        (void)start(QStringList{"--smoke-offer-pending"} + profile(), [&](MainWindow& w) {
            choice = w.studioShell()->onlineOffer().choice();
            state = w.studioShell()->onlineOffer().stateLine();
        });
        QVERIFY(choice == ai::OfferChoice::Ai);
        QVERIFY2(state.find(" contact=refused ") != std::string::npos, state.c_str());
    }

    // The offer at the start reads its settings without a file name: they are the profile's by then.
    void settingsWithoutANameAreTheProfiles() {
        QString file;
        (void)start(QStringList{"--smoke-offer-pending"} + profile(), [&](MainWindow&) { file = QSettings().fileName(); });
        QVERIFY2(file.startsWith(at("own") + '/'), qPrintable(file));
    }

    void refusals_data() {
        QTest::addColumn<QStringList>("arguments");
        QTest::addColumn<QString>("code");
        QTest::newRow("no folder") << QStringList{"--profile"} << "profile.arguments";
        QTest::newRow("misspelt") << QStringList{"--profiles", "SCRATCH/own"} << "profile.arguments";
        QTest::newRow("twice") << QStringList{"--profile", "SCRATCH/own", "--profile=SCRATCH/own"} << "profile.arguments";
        QTest::newRow("a file") << QStringList{"--profile", "SCRATCH/file"} << "profile.folder";
        QTest::newRow("the person's place") << QStringList{"--profile", "PERSON/roaming"} << "profile.persons_place";
    }
    void refusals() {
        QFETCH(QStringList, arguments);
        QFETCH(QString, code);
        mgtest::writeFile(at("file"), "a file");
        arguments.replaceInStrings("SCRATCH", scratch_->path()).replaceInStrings("PERSON", person_->root());
        for (const QStringList& way : {QStringList{"--smoke-test"}, QStringList{"--smoke-test", "--monitor", scratch_->path()}, QStringList{}}) {
            // A start that is not refused would wait for a person: end it.
            const Started s = start(way + arguments, [](MainWindow&) { QTimer::singleShot(0, qApp, &QApplication::quit); });
            QCOMPARE(s.code, 2);
            QCOMPARE(s.windows, 0);
            QVERIFY2(s.told.startsWith("midigenesis_studio: ") && s.told.endsWith("[" + code + "]"), qPrintable(s.told));
            QCOMPARE(s.inABox, way.isEmpty());  // a smoke start never waits for a click
            QVERIFY(!mg::qt::studioProfile());
            QCOMPARE(personsChanges(), QString());
            QCOMPARE(person_->keys->calls, 0);
            QVERIFY(!QFileInfo::exists(at("own")));
        }
    }

    // MG-586 FR-001: the program itself, started without a song and without a check's switch, shows the start screen; with a
    // song folder it doesn't.
    void plainStartShowsTheStartScreen() {
        for (const bool withSong : {false, true}) {
            QStringList arguments = profile();
            if (withSong) arguments << "--workspace" << at("song");
            bool shown = false, ran = false;
            (void)start(arguments, [&](MainWindow& w) {
                auto* poll = new QTimer(&w);
                QElapsedTimer clock;
                clock.start();
                QObject::connect(poll, &QTimer::timeout, &w, [&, clock] {
                    ran = true;
                    const StartScreenDialog* s = w.studioShell()->startScreen();
                    shown = s && s->isVisible();
                    // With a song: the launch line runs in the first round of the event loop, before this timer.
                    if (shown || withSong || clock.elapsed() > 10000) QApplication::quit();
                });
                poll->start(200);
            });
            QVERIFY(ran);
            QCOMPARE(shown, !withSong);
        }
        QCOMPARE(personsChanges(), QString());
        QCOMPARE(person_->keys->calls, 0);
    }
};

MG_QTEST_MAIN(test_studio_own_profile, TestStudioOwnProfile)
#include "test_studio_own_profile.moc"
