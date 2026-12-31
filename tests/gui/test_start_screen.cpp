// MG-586 start screen in the Studio 2.0 shell (offscreen). Mock connection flows are labelled MOCK: they never contact
// a provider and are not evidence of a real model connection.
// - Launch: shown with no song open, Compose with AI focused and marked "(recommended)" in words; not shown with a song
//   open, with "don't show again" stored, or in smoke runs. File > Start screen... always opens it.
// - Journeys (keyboard only, every key press counted, 0 pointer events): AI path with a MOCK flow that needs one confirm
//   reaches the composing state (dialog closed, Compose workspace, song description focused) in <= 3 actions; offline
//   in 1 action (Alt+O) or 2 (Tab, Enter). The offline choice is announced (MG-585) and stored per user.
// - Failures: a failing MOCK flow and the default "not available" flow keep the dialog open with the announced fallback
//   and focus on Compose offline; a cancelled flow changes nothing. Escape records nothing.
// - Recent: seeded recent songs open by keyboard (a real temporary song workspace); a missing entry cannot be opened;
//   an empty list says so; attaching a song workspace records it first.
// - Accessibility: every named control has an accessible name and description; Tab order; colours from the token
//   palette (no style sheet) in light, dark and high contrast. No network object is created.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>
#include <memory>

#include "accessible_naming.h"
#include "ai_connection_flow.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/ai/online_offer.h"
#include "midigenesis/shell/start_screen.h"
#include "midigenesis/shell/switcher.h"
#include "online_offer_store.h"
#include "simple_compose_page.h"
#include "start_screen.h"
#include "studio_shell.h"
#include "theme_palette.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = workspace;
    return o;
}

class PointerCounter : public QObject {
public:
    int count = 0;
    bool eventFilter(QObject* o, QEvent* e) override {
        switch (e->type()) {
            case QEvent::MouseButtonPress:
            case QEvent::MouseButtonRelease:
            case QEvent::MouseButtonDblClick:
            case QEvent::Wheel:
            case QEvent::TouchBegin:
            case QEvent::TouchEnd:
                ++count;
                break;
            default:
                break;
        }
        return QObject::eventFilter(o, e);
    }
};

// MOCK connection flow: connects (after one confirm), fails or is cancelled. Contacts nothing.
class MockFlow final : public AiConnectionFlow {
public:
    enum class Mode { ConnectOnConfirm, Fail, Cancel };
    explicit MockFlow(Mode m) : mode(m) {}
    Mode mode;
    int starts = 0;
    mg::ai::OnlineOfferPolicy* policy = nullptr;
    std::function<void(const ConnectionOutcome&)> pending;
    QString name() const override { return QStringLiteral("mock"); }
    void start(QWidget*, mg::ai::OnlineOfferPolicy& p, std::function<void(const ConnectionOutcome&)> done) override {
        ++starts;
        policy = &p;
        ConnectionOutcome o;
        if (mode == Mode::Fail) {
            o.kind = ConnectionOutcome::Kind::Failed;
            o.reason = mg::ai::FallbackReason::ConnectionFailed;
            done(o);
        } else if (mode == Mode::Cancel) {
            o.kind = ConnectionOutcome::Kind::Cancelled;
            done(o);
        } else {
            pending = std::move(done);  // waits for the person's confirm
        }
    }
    // The person's one confirm in the (mock) connection flow.
    void confirm() {
        const mg::ai::ProviderTarget t{"mock", mg::ai::ProviderKind::Mock, false};
        QVERIFY(policy->accept(t).ok());
        QVERIFY(policy->mayContact(t, false).allowed);  // contact only now, after acceptance
        ConnectionOutcome o;
        o.kind = ConnectionOutcome::Kind::Connected;
        o.target = t;
        o.isMock = true;
        auto d = std::move(pending);
        pending = nullptr;
        d(o);
    }
};

QWidget* focus() { return QApplication::focusWidget(); }

QString composingState(MainWindow& w) {
    StudioShell* s = w.studioShell();
    return QString("dialog visible=%1 workspace=%2 focus=%3")
        .arg(s->startScreen() && s->startScreen()->isVisible())
        .arg(int(s->workspace()))
        .arg(focus() ? focus()->objectName() + "/" + focus()->metaObject()->className() : QString("none"));
}

bool composing(MainWindow& w) {
    StudioShell* s = w.studioShell();
    return (!s->startScreen() || !s->startScreen()->isVisible()) && s->workspace() == shell::Workspace::Compose &&
           focus() == static_cast<QWidget*>(s->composePage()->promptEdit());
}

StartScreenDialog* launchScreen(MainWindow& w) {
    w.show();
    if (!QTest::qWaitForWindowExposed(&w)) return nullptr;
    StartScreenDialog* d = w.studioShell()->showStartScreenOnLaunch(false);
    if (!d) return nullptr;
    if (!QTest::qWaitForWindowExposed(d)) return nullptr;
    d->activateWindow();
    if (!QTest::qWaitForWindowActive(d)) return nullptr;
    return d;
}

std::unique_ptr<QSettings> settingsOf(QTemporaryDir& d) { return std::make_unique<QSettings>(d.filePath("settings.ini"), QSettings::IniFormat); }
QString canon(const QString& p) { return QFileInfo(p).canonicalFilePath().toLower(); }
QString key(std::string_view k) { return QString::fromUtf8(k.data(), int(k.size())); }
}  // namespace

class TestStartScreen : public QObject {
    Q_OBJECT
private slots:
    void shownOnLaunchWithAiFocused();
    void aiJourneyWithinThreeActions();
    void offlineJourneyOneAction();
    void offlineJourneyTabEnter();
    void failingFlowAnnouncesAndStays();
    void unavailableFlowAnnounces();
    void cancelledFlowChangesNothing();
    void escapeRecordsNothing();
    void dontShowAgainRemembered();
    void notShownWithSongOrSmoke();
    void recentSongs();
    void accessibleNamesAndTabOrder();
    void themeTokens();
};

void TestStartScreen::shownOnLaunchWithAiFocused() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    QCOMPARE(s->objectName(), QString("startScreen"));
    QVERIFY(s->isModal() || s->windowModality() != Qt::NonModal);
    QTRY_COMPARE(focus(), static_cast<QWidget*>(s->composeAiButton()));
    const QString aiText = s->composeAiButton()->text().remove(QLatin1Char('&'));  // mnemonic markers aside
    QVERIFY(aiText.contains("Compose with AI") && aiText.contains("(recommended)"));
    QVERIFY(s->composeOfflineButton()->text().remove(QLatin1Char('&')).contains("Compose offline"));
    QVERIFY(s->composeAiButton()->text().contains(QLatin1Char('&')) && s->composeOfflineButton()->text().contains(QLatin1Char('&')));
    QVERIFY(s->stateLabel()->text().contains("Not connected"));
    QCOMPARE(w.studioShell()->onlineOffer().mode(), mg::ai::OfferMode::Offered);
    QVERIFY(!w.studioShell()->onlineOffer().mayContact({"claude@api.anthropic.com", mg::ai::ProviderKind::Claude, true}, true).allowed);
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
}

void TestStartScreen::aiJourneyWithinThreeActions() {
    QTemporaryDir d;
    PointerCounter pointer;
    qApp->installEventFilter(&pointer);
    MainWindow w(opts(d));
    auto mock = std::make_unique<MockFlow>(MockFlow::Mode::ConnectOnConfirm);
    MockFlow* flow = mock.get();
    w.studioShell()->setConnectionFlow(std::move(mock));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    QTRY_COMPARE(focus(), static_cast<QWidget*>(s->composeAiButton()));
    shell::ActionJourney j;
    j.act("Enter");
    QTest::keyClick(focus(), Qt::Key_Return);
    QCOMPARE(flow->starts, 1);
    QVERIFY(s->flowRunning());
    j.act("confirm in the MOCK connection flow");
    flow->confirm();
    QTRY_VERIFY2(composing(w), qPrintable(composingState(w)));
    j.reachedComposing();
    qApp->removeEventFilter(&pointer);
    QVERIFY2(j.actionsToComposing() >= 1 && j.actionsToComposing() <= shell::kMaxActionsToCompose, qPrintable(QString::fromStdString(j.summary())));
    QCOMPARE(pointer.count, 0);
    QCOMPARE(w.studioShell()->onlineOffer().mode(), mg::ai::OfferMode::Connected);
    QCOMPARE(loadOfferChoice(*settingsOf(d)), mg::ai::OfferChoice::Ai);
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
    qInfo("AI journey (MOCK flow): %s", j.summary().c_str());
}

void TestStartScreen::offlineJourneyOneAction() {
#ifdef Q_OS_MACOS
    QSKIP("macOS has no Alt mnemonics (Qt turns them off), so the one-action Alt+O path does not exist there; "
          "offlineJourneyTabEnter covers the keyboard path. A one-key macOS path is a UX decision (MAC-TEST-026 A).");
#endif
    QTemporaryDir d;
    PointerCounter pointer;
    qApp->installEventFilter(&pointer);
    MainWindow w(opts(d));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    QTRY_COMPARE(focus(), static_cast<QWidget*>(s->composeAiButton()));
    shell::ActionJourney j;
    j.act("Alt+O");
    QTest::keyClick(focus(), Qt::Key_O, Qt::AltModifier);
    QTRY_VERIFY2(composing(w), qPrintable(composingState(w)));
    j.reachedComposing();
    qApp->removeEventFilter(&pointer);
    QCOMPARE(j.actionsToComposing(), 1);
    QCOMPARE(pointer.count, 0);
    QCOMPARE(w.studioShell()->onlineOffer().mode(), mg::ai::OfferMode::Offline);
    QCOMPARE(loadOfferChoice(*settingsOf(d)), mg::ai::OfferChoice::Offline);
    QVERIFY(w.statusBar()->currentMessage().contains("offline", Qt::CaseInsensitive));  // announced, never silent
    QCOMPARE(w.studioShell()->onlineOffer().announcements().size(), std::size_t(1));
    qInfo("offline journey: %s", j.summary().c_str());
}

void TestStartScreen::offlineJourneyTabEnter() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    QTRY_COMPARE(focus(), static_cast<QWidget*>(s->composeAiButton()));
    shell::ActionJourney j;
    j.act("Tab");
    QTest::keyClick(focus(), Qt::Key_Tab);
    QCOMPARE(focus(), static_cast<QWidget*>(s->composeOfflineButton()));
    j.act("Enter");
    QTest::keyClick(focus(), Qt::Key_Return);
    QTRY_VERIFY2(composing(w), qPrintable(composingState(w)));
    j.reachedComposing();
    QCOMPARE(j.actionsToComposing(), 2);
    qInfo("offline journey (Tab, Enter): %s", j.summary().c_str());
}

void TestStartScreen::failingFlowAnnouncesAndStays() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.studioShell()->setConnectionFlow(std::make_unique<MockFlow>(MockFlow::Mode::Fail));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    QTRY_COMPARE(focus(), static_cast<QWidget*>(s->composeAiButton()));
    QTest::keyClick(focus(), Qt::Key_Return);
    QVERIFY(s->isVisible());
    QCOMPARE(w.studioShell()->onlineOffer().mode(), mg::ai::OfferMode::Fallback);
    QVERIFY(s->announcementLabel()->isVisible());
    QVERIFY(s->announcementLabel()->text().contains("could not be reached"));
    QVERIFY(s->stateLabel()->text().contains("Offline"));
    QTRY_COMPARE(focus(), static_cast<QWidget*>(s->composeOfflineButton()));
    QCOMPARE(loadOfferChoice(*settingsOf(d)), mg::ai::OfferChoice::Undecided);  // a failure is not the person's choice
}

void TestStartScreen::unavailableFlowAnnounces() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    // Round 4 integration: the shell installs the real "studio" flow; clearing it restores the "not available" default.
    QCOMPARE(w.studioShell()->connectionFlow()->name(), QString("studio"));
    w.studioShell()->setConnectionFlow(nullptr);
    QCOMPARE(w.studioShell()->connectionFlow()->name(), QString("unavailable"));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    QTRY_COMPARE(focus(), static_cast<QWidget*>(s->composeAiButton()));
    QTest::keyClick(focus(), Qt::Key_Return);
    QVERIFY(s->isVisible());
    const auto& a = w.studioShell()->onlineOffer().announcements();
    QCOMPARE(a.size(), std::size_t(1));
    QCOMPARE(QString::fromStdString(a.back().reasonId), QString("not_configured"));
    QVERIFY(s->announcementLabel()->text().contains("No AI provider is set up"));
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
}

void TestStartScreen::cancelledFlowChangesNothing() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.studioShell()->setConnectionFlow(std::make_unique<MockFlow>(MockFlow::Mode::Cancel));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    QTRY_COMPARE(focus(), static_cast<QWidget*>(s->composeAiButton()));
    QTest::keyClick(focus(), Qt::Key_Return);
    QVERIFY(s->isVisible());
    QVERIFY(!s->flowRunning());
    QCOMPARE(w.studioShell()->onlineOffer().mode(), mg::ai::OfferMode::Offered);
    QVERIFY(w.studioShell()->onlineOffer().announcements().empty());
    QVERIFY(!s->announcementLabel()->isVisible());
}

void TestStartScreen::escapeRecordsNothing() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    QTRY_COMPARE(focus(), static_cast<QWidget*>(s->composeAiButton()));
    QTest::keyClick(focus(), Qt::Key_Escape);
    QTRY_VERIFY(!s->isVisible());
    QCOMPARE(w.studioShell()->onlineOffer().mode(), mg::ai::OfferMode::Offered);
    QVERIFY(w.studioShell()->onlineOffer().announcements().empty());
    QVERIFY(!settingsOf(d)->contains(key(mg::ai::kOfferChoiceSettingKey)));
    QVERIFY(!shell::parseDontShow(settingsOf(d)->value(key(shell::kStartDontShowKey)).toString().toStdString()));
    QCOMPARE(w.studioShell()->workspace(), shell::Workspace::Compose);
}

void TestStartScreen::dontShowAgainRemembered() {
    QTemporaryDir d;
    {
        MainWindow w(opts(d));
        StartScreenDialog* s = launchScreen(w);
        QVERIFY(s);
        s->dontShowBox()->setFocus();
        QTest::keyClick(focus(), Qt::Key_Space);
        QVERIFY(s->dontShowBox()->isChecked());
        QTest::keyClick(focus(), Qt::Key_Escape);
        QTRY_VERIFY(!s->isVisible());
        QCOMPARE(settingsOf(d)->value(key(shell::kStartDontShowKey)).toString(), QString("true"));
    }
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(!w.studioShell()->showStartScreenOnLaunch(false));
    QAction* a = w.findChild<QAction*>(QStringLiteral("actionStartScreen"));
    QVERIFY(a);
    QVERIFY(a->text().remove(QLatin1Char('&')).contains("Start screen"));
    a->trigger();
    QVERIFY(w.studioShell()->startScreen());
    QTRY_VERIFY(w.studioShell()->startScreen()->isVisible());
    QVERIFY(w.studioShell()->startScreen()->dontShowBox()->isChecked());  // shows the stored choice; untick to undo
}

void TestStartScreen::notShownWithSongOrSmoke() {
    QTemporaryDir d, ws;
    {
        MainWindow w(opts(d, ws.path()));
        QVERIFY(w.document()->attached());
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(w.studioShell()->songOpen());
        QVERIFY(!w.studioShell()->showStartScreenOnLaunch(false));
    }
    QTemporaryDir d2;
    MainWindow w(opts(d2));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(!w.studioShell()->songOpen());
    QVERIFY(!w.studioShell()->showStartScreenOnLaunch(true));  // smoke runs never show it on their own
}

void TestStartScreen::recentSongs() {
    QTemporaryDir d, songDir, gone;
    const QString missing = gone.filePath("deleted-song");
    QVERIFY(StudioDocument::writeSongFolder(songDir.path(), "Recent", [](ws::WorkspaceService&) { return okStatus(); }).ok());
    {
        auto s = settingsOf(d);
        shell::RecentSongs r;
        r.add(missing.toStdString());
        r.add(songDir.path().toStdString());  // newest first
        s->setValue(key(shell::kStartRecentKey), QString::fromStdString(r.encode()));
    }
    MainWindow w(opts(d));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    QCOMPARE(s->recentList()->count(), 2);
    QVERIFY(s->recentList()->item(1)->text().contains("missing"));
    s->recentList()->setFocus();
    s->recentList()->setCurrentRow(1);
    QVERIFY(!s->openRecentButton()->isEnabled());  // a missing song cannot be opened
    QVERIFY(!s->openSelectedRecent());
    s->recentList()->setCurrentRow(0);
    QVERIFY(s->openRecentButton()->isEnabled());
    QTest::keyClick(focus(), Qt::Key_Return);  // Enter in the list opens the selected song
    QTRY_VERIFY(w.document()->attached());
    QTRY_VERIFY(!s->isVisible());
    QCOMPARE(canon(w.document()->workspaceFolder()), canon(songDir.path()));
    // Attaching recorded it first; the list is stored per user.
    QTRY_VERIFY(!w.studioShell()->recentSongs().isEmpty());
    QCOMPARE(canon(w.studioShell()->recentSongs().front()), canon(songDir.path()));
    // An empty list says so.
    QTemporaryDir e;
    MainWindow w2(opts(e));
    StartScreenDialog* s2 = launchScreen(w2);
    QVERIFY(s2);
    QCOMPARE(s2->recentList()->count(), 1);
    QVERIFY(s2->recentList()->item(0)->text().contains("No recent songs"));
    QVERIFY(!s2->openRecentButton()->isEnabled());
}

void TestStartScreen::accessibleNamesAndTabOrder() {
    QTemporaryDir d, song;
    {
        auto st = settingsOf(d);  // one existing recent song, so Open is available and in the Tab order
        st->setValue(key(shell::kStartRecentKey), song.path());
    }
    MainWindow w(opts(d));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    QVERIFY(!s->accessibleName().isEmpty() && !s->windowTitle().isEmpty());
    const QList<QWidget*> named{s->composeAiButton(), s->composeOfflineButton(), s->recentList(), s->openRecentButton(),
                                s->dontShowBox(), s->closeButton(), s->stateLabel(), s->announcementLabel()};
    const QStringList names{"startComposeAi", "startComposeOffline", "startRecentList", "startOpenRecent", "startDontShow",
                            "startClose", "startConnectionState", "startAnnouncement"};
    for (int i = 0; i < named.size(); ++i) {
        QVERIFY(named[i]);
        QCOMPARE(named[i]->objectName(), names[i]);
        QVERIFY2(!named[i]->accessibleDescription().isEmpty(), qPrintable(names[i]));
        // MG-529 label policy: text labels speak their live text (no explicit name); controls carry a name.
        if (!qobject_cast<QLabel*>(named[i])) QVERIFY2(!named[i]->accessibleName().isEmpty(), qPrintable(names[i]));
    }
    QVERIFY(s->stateLabel()->accessibleDescription().startsWith("Connection state"));
    QVERIFY(spokenName(s->stateLabel()).contains("Not connected"));  // the state itself is what a screen reader says
    const auto defects = namingDefects(s);
    QStringList found;
    for (const auto& dft : defects) found << dft.rule + " " + dft.path + " '" + dft.name + "'";
    QVERIFY2(defects.isEmpty(), qPrintable(found.join("; ")));
    // Tab order: AI -> offline -> recent list -> Open -> Don't show again -> Close (Open is skipped while disabled).
    QVERIFY(s->openRecentButton()->isEnabled());
    QTRY_COMPARE(focus(), static_cast<QWidget*>(s->composeAiButton()));
    QStringList seen;
    for (int i = 0; i < 5; ++i) {
        QTest::keyClick(focus(), Qt::Key_Tab);
        seen << focus()->objectName();
    }
    QCOMPARE(seen, QStringList({"startComposeOffline", "startRecentList", "startOpenRecent", "startDontShow", "startClose"}));
}

void TestStartScreen::themeTokens() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    QVERIFY(s->styleSheet().isEmpty());
    for (QWidget* c : s->findChildren<QWidget*>()) QVERIFY2(c->styleSheet().isEmpty(), qPrintable(c->objectName()));
    struct T { mg::shell::ThemeChoice choice; const char* name; };
    for (const T& t : {T{mg::shell::ThemeChoice::Light, "light"}, T{mg::shell::ThemeChoice::Dark, "dark"},
                       T{mg::shell::ThemeChoice::HighContrast, "high-contrast"}}) {
        w.setThemeChoice(t.choice, false);
        QApplication::processEvents();
        const QPalette want = tokenPalette(QString::fromLatin1(t.name));
        QCOMPARE(s->palette().color(QPalette::Window), want.color(QPalette::Window));
        QCOMPARE(s->palette().color(QPalette::WindowText), want.color(QPalette::WindowText));
        QCOMPARE(s->composeAiButton()->palette().color(QPalette::ButtonText), want.color(QPalette::ButtonText));
    }
}

MG_QTEST_MAIN(test_start_screen, TestStartScreen)
#include "test_start_screen.moc"
