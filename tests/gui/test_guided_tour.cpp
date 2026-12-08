// MG-603 first-run guided tour in the Studio 2.0 shell (offscreen, keyboard only).
// - Offer: a fresh profile's start screen shows "Start a short tour" as a secondary choice (Compose with AI stays
//   focused); taking it closes the start screen without recording a start-screen choice and opens the tour at step 1.
//   Closing the start screen any other way stores "declined" and the offer never comes back.
// - Journeys (0 pointer events): Enter x7 completes the tour; Escape (or Alt+S) skips it at once; Back/Next move.
// - Never repeats unasked: after declined, skipped or completed a new window with the same profile shows no offer and
//   no tour; smoke runs never open it. Help > Guided tour... opens step 1 in every state and raises an open tour.
// - Describe only: the workspace, the online-offer mode and the song stay as they were; no network object exists.
// - Accessibility: window and controls named and described, step position in words, Tab order Back -> Next -> Skip
//   (Back skipped while disabled), mnemonics that avoid the menu-bar access keys (the tour is non-modal); token
//   palette (no style sheet).
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "accessible_naming.h"
#include "guided_tour.h"
#include "mainwindow.h"
#include "midigenesis/ai/online_offer.h"
#include "midigenesis/shell/guided_tour.h"
#include "midigenesis/shell/start_screen.h"
#include "midigenesis/shell/switcher.h"
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::TourState;

namespace {

#ifdef Q_OS_MACOS
// macOS has no Alt mnemonics (Qt turns them off there), so where Windows and Linux press Alt+letter the macOS run
// presses the same button from the keyboard: focus it, then Space. Still zero pointer events.
void pressFromKeyboard(QAbstractButton* b) {
    QVERIFY(b && b->isVisible() && b->isEnabled());
    b->setFocus(Qt::TabFocusReason);
    QTest::keyClick(b, Qt::Key_Space);
}
#endif
MainWindow::Options opts(QTemporaryDir& d) {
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

class PointerCounter : public QObject {
public:
    int count = 0;
    bool eventFilter(QObject* o, QEvent* e) override {
        switch (e->type()) {
            case QEvent::MouseButtonPress:
            case QEvent::MouseButtonRelease:
            case QEvent::MouseButtonDblClick:
            case QEvent::Wheel:
                ++count;
                break;
            default:
                break;
        }
        return QObject::eventFilter(o, e);
    }
};

QWidget* focus() { return QApplication::focusWidget(); }
QString key(std::string_view k) { return QString::fromUtf8(k.data(), int(k.size())); }
std::unique_ptr<QSettings> settingsOf(QTemporaryDir& d) { return std::make_unique<QSettings>(d.filePath("settings.ini"), QSettings::IniFormat); }
TourState storedState(QTemporaryDir& d) { return shell::parseTourState(settingsOf(d)->value(key(shell::kTourStateKey)).toString().toStdString()); }
void storeState(QTemporaryDir& d, TourState s) {
    auto st = settingsOf(d);
    st->setValue(key(shell::kTourStateKey), key(shell::tourStateText(s)));
    st->sync();
}
QPushButton* tourOffer(StartScreenDialog* s) { return s->findChild<QPushButton*>(QStringLiteral("startTour")); }

bool showWindow(MainWindow& w) {
    w.show();
    return QTest::qWaitForWindowExposed(&w);
}

StartScreenDialog* launchScreen(MainWindow& w) {
    if (!showWindow(w)) return nullptr;
    StartScreenDialog* d = w.studioShell()->showStartScreenOnLaunch(false);
    if (!d || !QTest::qWaitForWindowExposed(d)) return nullptr;
    d->activateWindow();
    if (!QTest::qWaitForWindowActive(d)) return nullptr;
    return d;
}

GuidedTourDialog* waitTour(MainWindow& w) {
    GuidedTourDialog* t = w.studioShell()->guidedTour();
    if (!t || !QTest::qWaitForWindowExposed(t)) return nullptr;
    t->activateWindow();
    if (!QTest::qWaitForWindowActive(t)) return nullptr;
    return t;
}

QAction* helpTourAction(MainWindow& w) { return w.findChild<QAction*>(QStringLiteral("actionGuidedTour")); }
}  // namespace

class TestGuidedTour : public QObject {
    Q_OBJECT
private slots:
    void offerShownOnceWithAiFocused();
    void offerOpensTourAtStepOne();
    void keyboardCompletion();
    void escapeSkips();
    void altSkipAndBackNext();
    void closingStartScreenDeclines();
    void neverRepeatsAfterAnswer();
    void smokeNeverOpens();
    void helpRestartsInEveryState();
    void describeOnly();
    void accessibleNamesAndTabOrder();
};

void TestGuidedTour::offerShownOnceWithAiFocused() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    QPushButton* offer = tourOffer(s);
    QVERIFY(offer);
    QVERIFY(offer->isVisible());
    QVERIFY(offer->text().remove(QLatin1Char('&')).contains("Start a short tour"));
    QVERIFY(offer->text().contains(QLatin1Char('&')));
    QVERIFY(!offer->isDefault());
    QTRY_COMPARE(focus(), static_cast<QWidget*>(s->composeAiButton()));  // the tour never takes the first focus
    QVERIFY(!w.studioShell()->guidedTour());  // offered, never opened by itself
}

void TestGuidedTour::offerOpensTourAtStepOne() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    PointerCounter pointer;
    qApp->installEventFilter(&pointer);
    QTRY_COMPARE(focus(), static_cast<QWidget*>(s->composeAiButton()));
#ifndef Q_OS_MACOS
    QTest::keyClick(focus(), Qt::Key_T, Qt::AltModifier);  // the offer's mnemonic
#else
    pressFromKeyboard(tourOffer(s));
#endif
    QTRY_VERIFY(!s->isVisible());
    GuidedTourDialog* t = waitTour(w);
    QVERIFY(t);
    qApp->removeEventFilter(&pointer);
    QCOMPARE(pointer.count, 0);
    QCOMPARE(t->stepIndex(), std::size_t(0));
    QCOMPARE(t->positionLabel()->text(), QString("Step 1 of 7"));
    QCOMPARE(storedState(d), TourState::NotSeen);  // nothing answered yet
    QVERIFY(!settingsOf(d)->contains(key(mg::ai::kOfferChoiceSettingKey)));  // no start-screen choice recorded
    QCOMPARE(w.studioShell()->onlineOffer().mode(), mg::ai::OfferMode::Offered);
}

void TestGuidedTour::keyboardCompletion() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    w.studioShell()->openGuidedTour();
    GuidedTourDialog* t = waitTour(w);
    QVERIFY(t);
    QTRY_COMPARE(focus(), static_cast<QWidget*>(t->nextButton()));
    PointerCounter pointer;
    qApp->installEventFilter(&pointer);
    QStringList titles;
    for (std::size_t i = 0; i < shell::kTourStepCount; ++i) {
        QCOMPARE(t->stepIndex(), i);
        QCOMPARE(t->titleLabel()->text(), QString::fromStdString(shell::tourSteps()[i].title));
        QVERIFY(!t->textLabel()->text().isEmpty() && !t->keysLabel()->text().isEmpty());
        titles << t->titleLabel()->text();
        if (i + 1 == shell::kTourStepCount) QVERIFY(t->nextButton()->text().remove(QLatin1Char('&')) == "Finish");
        QTest::keyClick(focus(), Qt::Key_Return);
    }
    qApp->removeEventFilter(&pointer);
    QCOMPARE(pointer.count, 0);
    QTRY_VERIFY(!t->isVisible());
    QCOMPARE(titles.size(), int(shell::kTourStepCount));
    QCOMPARE(storedState(d), TourState::Completed);
    qInfo("keyboard completion: %d Enter presses, %d pointer events", int(shell::kTourStepCount), pointer.count);
}

void TestGuidedTour::escapeSkips() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    w.studioShell()->openGuidedTour();
    GuidedTourDialog* t = waitTour(w);
    QVERIFY(t);
    QTRY_COMPARE(focus(), static_cast<QWidget*>(t->nextButton()));
    QTest::keyClick(focus(), Qt::Key_Return);
    QTest::keyClick(focus(), Qt::Key_Return);
    QCOMPARE(t->stepIndex(), std::size_t(2));
    QTest::keyClick(focus(), Qt::Key_Escape);
    QTRY_VERIFY(!t->isVisible());
    QCOMPARE(storedState(d), TourState::Skipped);
}

void TestGuidedTour::altSkipAndBackNext() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    w.studioShell()->openGuidedTour();
    GuidedTourDialog* t = waitTour(w);
    QVERIFY(t);
    QVERIFY(!t->backButton()->isEnabled());  // step 1: nothing to go back to
    QTRY_COMPARE(focus(), static_cast<QWidget*>(t->nextButton()));
#ifndef Q_OS_MACOS
    QTest::keyClick(focus(), Qt::Key_X, Qt::AltModifier);  // a mnemonic animates the click: wait for it
#else
    pressFromKeyboard(t->nextButton());
#endif
    QTRY_COMPARE(t->stepIndex(), std::size_t(1));
    QVERIFY(t->backButton()->isEnabled());
#ifndef Q_OS_MACOS
    QTest::keyClick(focus(), Qt::Key_B, Qt::AltModifier);
#else
    pressFromKeyboard(t->backButton());
#endif
    QTRY_COMPARE(t->stepIndex(), std::size_t(0));
#ifndef Q_OS_MACOS
    QTest::keyClick(focus(), Qt::Key_S, Qt::AltModifier);
#else
    pressFromKeyboard(t->skipButton());
#endif
    QTRY_VERIFY(!t->isVisible());
    QCOMPARE(storedState(d), TourState::Skipped);
}

void TestGuidedTour::closingStartScreenDeclines() {
    QTemporaryDir d;
    {
        MainWindow w(opts(d));
        StartScreenDialog* s = launchScreen(w);
        QVERIFY(s);
        QTRY_COMPARE(focus(), static_cast<QWidget*>(s->composeAiButton()));
        QTest::keyClick(focus(), Qt::Key_Escape);
        QTRY_VERIFY(!s->isVisible());
        QCOMPARE(storedState(d), TourState::Declined);
        QVERIFY(!w.studioShell()->guidedTour());
    }
    {  // Compose offline also counts as not taking the offer
        QTemporaryDir d2;
        MainWindow w(opts(d2));
        StartScreenDialog* s = launchScreen(w);
        QVERIFY(s);
#ifndef Q_OS_MACOS
        QTest::keyClick(s, Qt::Key_O, Qt::AltModifier);
#else
        pressFromKeyboard(s->composeOfflineButton());
#endif
        QTRY_VERIFY(!s->isVisible());
        QCOMPARE(storedState(d2), TourState::Declined);
    }
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    QAction* a = w.findChild<QAction*>(QStringLiteral("actionStartScreen"));
    QVERIFY(a);
    a->trigger();  // the start screen on request: no offer any more
    StartScreenDialog* s = w.studioShell()->startScreen();
    QVERIFY(s);
    QVERIFY(!tourOffer(s) || !tourOffer(s)->isVisible());
}

void TestGuidedTour::neverRepeatsAfterAnswer() {
    for (TourState st : {TourState::Declined, TourState::Skipped, TourState::Completed}) {
        QTemporaryDir d;
        storeState(d, st);
        MainWindow w(opts(d));
        StartScreenDialog* s = launchScreen(w);
        QVERIFY(s);
        QVERIFY2(!tourOffer(s) || !tourOffer(s)->isVisible(), shell::tourStateText(st).data());
        QTest::qWait(50);
        QVERIFY(!w.studioShell()->guidedTour());
        QTest::keyClick(focus(), Qt::Key_Escape);
        QTRY_VERIFY(!s->isVisible());
        QCOMPARE(storedState(d), st);  // closing changes nothing once answered
    }
    // Skipped, then a restart: still no tour (the R4-D02 test).
    QTemporaryDir d;
    {
        MainWindow w(opts(d));
        QVERIFY(showWindow(w));
        w.studioShell()->openGuidedTour();
        GuidedTourDialog* t = waitTour(w);
        QVERIFY(t);
        QTest::keyClick(focus(), Qt::Key_Escape);
        QTRY_VERIFY(!t->isVisible());
    }
    MainWindow w(opts(d));
    StartScreenDialog* s = launchScreen(w);
    QVERIFY(s);
    QVERIFY(!tourOffer(s) || !tourOffer(s)->isVisible());
    QVERIFY(!w.studioShell()->guidedTour());
    QVERIFY(helpTourAction(w));  // and Help still has it
}

void TestGuidedTour::smokeNeverOpens() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    QVERIFY(!w.studioShell()->showStartScreenOnLaunch(true));
    QTest::qWait(50);
    QVERIFY(!w.studioShell()->guidedTour());
    QCOMPARE(storedState(d), TourState::NotSeen);
}

void TestGuidedTour::helpRestartsInEveryState() {
    for (TourState st : {TourState::NotSeen, TourState::Declined, TourState::Skipped, TourState::Completed}) {
        QTemporaryDir d;
        storeState(d, st);
        MainWindow w(opts(d));
        QVERIFY(showWindow(w));
        QAction* a = helpTourAction(w);
        QVERIFY(a);
        QVERIFY(a->text().remove(QLatin1Char('&')).contains("Guided tour"));
        // It lives in the Help menu.
        bool inHelp = false;
        for (QAction* m : w.menuBar()->actions())
            if (m->menu() && m->text().remove(QLatin1Char('&')) == "Help" && m->menu()->actions().contains(a)) inHelp = true;
        QVERIFY(inHelp);
        a->trigger();
        GuidedTourDialog* t = waitTour(w);
        QVERIFY(t);
        QCOMPARE(t->stepIndex(), std::size_t(0));
        QTRY_COMPARE(focus(), static_cast<QWidget*>(t->nextButton()));
#ifndef Q_OS_MACOS
        QTest::keyClick(focus(), Qt::Key_X, Qt::AltModifier);
#else
        pressFromKeyboard(t->nextButton());
#endif
        QTRY_COMPARE(t->stepIndex(), std::size_t(1));
        a->trigger();  // a second request raises the open tour (no second tour)
        QCOMPARE(w.studioShell()->guidedTour(), t);
        QCOMPARE(t->stepIndex(), std::size_t(1));
        QCOMPARE(w.findChildren<GuidedTourDialog*>().size(), qsizetype(1));
        t->skipTour();
        QTRY_VERIFY(!t->isVisible());
        QCOMPARE(storedState(d), TourState::Skipped);
        // Restart after closing: step 1 again.
        a->trigger();
        GuidedTourDialog* t2 = waitTour(w);
        QVERIFY(t2);
        QCOMPARE(t2->stepIndex(), std::size_t(0));
        t2->skipTour();
    }
}

void TestGuidedTour::describeOnly() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    const auto workspace = w.studioShell()->workspace();
    const auto mode = w.studioShell()->onlineOffer().mode();
    const bool attached = w.document()->attached();
    w.studioShell()->openGuidedTour();
    GuidedTourDialog* t = waitTour(w);
    QVERIFY(t);
    QVERIFY(!t->isModal() && t->windowModality() == Qt::NonModal);
    for (std::size_t i = 0; i < shell::kTourStepCount; ++i) {
        QCOMPARE(w.studioShell()->workspace(), workspace);
        t->goNext();
    }
    QCOMPARE(w.studioShell()->workspace(), workspace);
    QCOMPARE(w.studioShell()->onlineOffer().mode(), mode);
    QVERIFY(w.studioShell()->onlineOffer().announcements().empty());
    QCOMPARE(w.document()->attached(), attached);
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
}

void TestGuidedTour::accessibleNamesAndTabOrder() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    w.studioShell()->openGuidedTour();
    GuidedTourDialog* t = waitTour(w);
    QVERIFY(t);
    QCOMPARE(t->objectName(), QString("guidedTour"));
    QVERIFY(!t->accessibleName().isEmpty());
    QVERIFY(t->accessibleDescription().startsWith("Step 1 of 7"));
    for (QPushButton* b : {t->backButton(), t->nextButton(), t->skipButton()}) {
        QVERIFY2(!b->accessibleName().isEmpty(), qPrintable(b->objectName()));
        QVERIFY2(!b->accessibleDescription().isEmpty(), qPrintable(b->objectName()));
        QVERIFY(b->text().contains(QLatin1Char('&')));
    }
    QCOMPARE(t->backButton()->objectName(), QString("guidedTourBack"));
    QCOMPARE(t->nextButton()->objectName(), QString("guidedTourNext"));
    QCOMPARE(t->skipButton()->objectName(), QString("guidedTourSkip"));
    QVERIFY(t->nextButton()->isDefault());
    for (QLabel* l : {t->positionLabel(), t->titleLabel(), t->textLabel(), t->keysLabel()})
        QVERIFY2(!l->accessibleDescription().isEmpty(), qPrintable(l->objectName()));
    const auto defects = namingDefects(t);
    QStringList found;
    for (const auto& dft : defects) found << dft.rule + " " + dft.path + " '" + dft.name + "'";
    QVERIFY2(defects.isEmpty(), qPrintable(found.join("; ")));
    // Tab order on step 2 (Back enabled): Back -> Next -> Skip -> Back.
    t->goNext();
    QVERIFY(t->accessibleDescription().startsWith("Step 2 of 7"));
    t->backButton()->setFocus();
    QStringList seen;
    for (int i = 0; i < 3; ++i) {
        QTest::keyClick(focus(), Qt::Key_Tab);
        seen << focus()->objectName();
    }
    QCOMPARE(seen, QStringList({"guidedTourNext", "guidedTourSkip", "guidedTourBack"}));
    // Mnemonics never equal a menu-bar access key: the non-modal tour shares the keyboard with the main window menus.
    QString menuKeys;
    for (QAction* m : w.menuBar()->actions()) {
        const int amp = m->text().indexOf(QLatin1Char('&'));
        if (amp >= 0 && amp + 1 < m->text().size()) menuKeys += m->text().at(amp + 1).toLower();
    }
    QVERIFY(menuKeys.size() >= 5);
    auto mnemonic = [](const QString& text) {
        const int amp = text.indexOf(QLatin1Char('&'));
        return amp >= 0 && amp + 1 < text.size() ? text.at(amp + 1).toLower() : QChar();
    };
    for (int i = 0; i < 6; ++i) t->goNext();  // the last step: Finish
    for (QPushButton* b : {t->backButton(), t->nextButton(), t->skipButton()})
        QVERIFY2(!menuKeys.contains(mnemonic(b->text())), qPrintable(b->text() + " vs " + menuKeys));
    QVERIFY(t->styleSheet().isEmpty());
    for (QWidget* c : t->findChildren<QWidget*>()) QVERIFY2(c->styleSheet().isEmpty(), qPrintable(c->objectName()));
    t->skipTour();
}

MG_QTEST_MAIN(test_guided_tour, TestGuidedTour)
#include "test_guided_tour.moc"
