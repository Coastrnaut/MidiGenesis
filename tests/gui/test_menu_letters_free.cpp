// MG-3837, gui.menu_letters_free: Alt and an underlined menu letter open that menu on every page and with every dock shown;
// a field that lost its letter is still reached with Tab and keeps its spoken name. Offscreen window, offline song.
// Planted failures: a page field keeps the letter of the View menu; a label loses its field.
#include "mg_test_main.h"
#include <QAction>
#include <QDialog>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QFormLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QShortcut>
#include <QTemporaryDir>
#include <QWindow>
#include <QtTest>
#include <functional>
#include <utility>

#include "accessible_naming.h"
#include "focus_traversal.h"
#include "mainwindow.h"
#include "studio_shell.h"
#include "midigenesis/generators/song.h"

using namespace mg;
using namespace mg::gui;

namespace {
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

bool song(MainWindow& w) {
    gen::ComposeRequest q;
    q.sections = {{"verse", "verse", 4, 0.8}, {"chorus", "chorus", 4, 0.8}};
    q.seed = 3;
    const int job = w.composeAsync(q);
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < 60000 && !(job >= 0 && w.jobs()->state(job) == QLatin1String("done") && !w.document()->comp().tracks.empty())) QTest::qWait(10);
    return !w.document()->comp().tracks.empty();
}

QChar letterOf(const QString& text) {
    const QString key = QKeySequence::mnemonic(text).toString(QKeySequence::PortableText);
    return key.isEmpty() ? QChar() : key.back().toUpper();
}

// The visible controls of the window that have the letter, for the failure text.
QString owners(MainWindow& w, QChar letter) {
    QStringList out;
    for (QWidget* c : w.findChildren<QWidget*>()) {
        if (!c->isVisible()) continue;
        QString text;
        if (auto* b = qobject_cast<QAbstractButton*>(c)) text = b->text();
        else if (auto* l = qobject_cast<QLabel*>(c); l && l->buddy()) text = l->text();
        if (letterOf(text) == letter) out << text + QStringLiteral(" (") + c->objectName() + QLatin1Char(')');
    }
    for (QShortcut* s : w.findChildren<QShortcut*>())
        if (s->key() == QKeySequence(Qt::ALT | static_cast<Qt::Key>(letter.unicode()))) out << QStringLiteral("shortcut of ") + s->parent()->objectName();
    return out.join(QStringLiteral(", "));
}

// Presses Alt with every menu letter; "" when each menu opened at the first press, else what went wrong.
QString pressAll(MainWindow& w, const QString& where) {
    for (QAction* a : w.menuBar()->actions()) {
        const QChar letter = letterOf(a->text());
        if (letter.isNull()) return a->text() + QStringLiteral(" has no letter");
        // The offscreen platform keeps a closed menu as the active window; a desktop gives the window its focus back.
        w.activateWindow();
        if (!QTest::qWaitForWindowActive(&w)) return where + QStringLiteral(": the window did not become active");
        QTest::keyClick(w.windowHandle(), static_cast<Qt::Key>(letter.unicode()), Qt::AltModifier);
        // A desktop theme may roll or fade a menu in (Qt::UI_AnimateMenu on Linux): it is shown when the effect ends, so
        // the menu gets the time a person waits for it. A letter that reaches no menu still fails after that time.
        const bool open = QTest::qWaitFor([&] { return a->menu()->isVisible(); }, 2000);
        const QString who = open ? QString() : owners(w, letter);
        for (int i = 0; i < 4 && QApplication::activePopupWidget(); ++i) QTest::keyClick(QApplication::activePopupWidget(), Qt::Key_Escape);
        if (w.menuBar()->activeAction()) QTest::keyClick(w.menuBar(), Qt::Key_Escape);  // leaves the menu bar as a person does
        if (!open) return where + QStringLiteral(": Alt+") + letter + QStringLiteral(" did not open ") + a->text() + QStringLiteral("; also used by: ") + who;
    }
    return {};
}
}  // namespace

class TestMenuLettersFree : public QObject {
    Q_OBJECT
private slots:
    void menusOpenOnEveryPageAndDock();
    void fieldsStayUsable();
    void laterTextsDocksAndDialogs();
};

void TestMenuLettersFree::menusOpenOnEveryPageAndDock() {
#ifdef Q_OS_MACOS
    QSKIP("macOS has no access letters");
#endif
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.resize(1600, 1000);
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    QVERIFY(song(w));
    QVERIFY(w.studioShell()->setLevel(shell::Level::Professional));
    QStringList wrong;
    const auto look = [&](const QString& where) {
        QCoreApplication::processEvents();
        if (const QString s = pressAll(w, where); !s.isEmpty()) wrong << s;
    };
    for (const auto page : {shell::Workspace::Compose, shell::Workspace::Edit, shell::Workspace::Arrange, shell::Workspace::Analyze, shell::Workspace::History}) {
        QVERIFY(w.studioShell()->switchTo(page));
        look(w.studioShell()->workspaceStatus());
    }
    QVERIFY(w.studioShell()->switchTo(shell::Workspace::Edit));
    int docks = 0;
    for (QDockWidget* dock : w.findChildren<QDockWidget*>()) {
        if (!dock->widget()) continue;
        ++docks;
        const bool shown = dock->isVisible();
        w.showPanel(dock->objectName());
        look(dock->objectName());
        // With the focus inside the dock: its own panel shortcuts count now.
        for (QWidget* c : dock->findChildren<QWidget*>())
            if (c->isVisible() && c->isEnabled() && (c->focusPolicy() & Qt::TabFocus)) {
                c->setFocus();
                look(dock->objectName() + QStringLiteral(" with the focus on ") + c->objectName());
                break;
            }
        if (!shown) dock->hide();
    }
    QVERIFY(docks > 10);
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(QLatin1Char('\n'))));
}

void TestMenuLettersFree::fieldsStayUsable() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.resize(1600, 1000);
    w.show();
    QVERIFY(song(w));
    QVERIFY(w.studioShell()->setLevel(shell::Level::Professional));
    QVERIFY(w.studioShell()->switchTo(shell::Workspace::Edit));
    auto* panel = w.findChild<QWidget*>("sectionEditPanel");
    QVERIFY(panel);
    QDockWidget* dock = nullptr;
    for (QWidget* p = panel; p && !dock; p = p->parentWidget()) dock = qobject_cast<QDockWidget*>(p);
    QVERIFY(dock);
    w.showPanel(dock->objectName());
    auto* navigator = w.findChild<FocusNavigator*>();
    QVERIFY(navigator);
    navigator->freeMenuLetters();
    for (const auto& [name, words] : {std::pair<const char*, QString>{"sectionEditHarmonyPolicy", "Harmony"},
                                      {"sectionEditNotePolicy", "Notes"},
                                      {"sectionEditShortenTarget", "Shorten to bars"}}) {
        auto* field = panel->findChild<QWidget*>(QString::fromLatin1(name));
        QVERIFY2(field, name);
        QLabel* label = nullptr;
        for (QLabel* l : panel->findChildren<QLabel*>())
            if (l->text().remove(QLatin1Char('&')) == words) label = l;
        QVERIFY2(label && label->buddy() == field, qPrintable(words + QStringLiteral(": the label has no field")));
        QCOMPARE(label->text(), words);  // the letter is gone, the words are not
        QVERIFY2(!spokenName(field).isEmpty(), name);
        QVERIFY2(!spokenName(field).contains(QLatin1Char('&')), name);
        field->setEnabled(true);
        QVERIFY2(field->isVisible() && navigator->tabSequence().contains(field), qPrintable(words + QStringLiteral(" is not reached with Tab")));
    }
}

void TestMenuLettersFree::laterTextsDocksAndDialogs() {
#ifdef Q_OS_MACOS
    QSKIP("macOS has no access letters");
#endif
    QTemporaryDir d;
    MainWindow w(opts(d));
    auto* dock = new QDockWidget(QStringLiteral("Planted"), &w);
    dock->setObjectName("dockPlanted");
    auto* body = new QWidget(dock);
    auto* form = new QFormLayout(body);
    auto* later = new QPushButton(QStringLiteral("Quiet"), body);
    auto* apart = new QPushButton(QStringLiteral("&Venue"), body);
    apart->setShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_F9));
    auto* kept = new QPushButton(QStringLiteral("&Quick"), body);
    form->addRow(QStringLiteral("&Voice"), later);
    form->addRow(apart);
    form->addRow(kept);
    dock->setWidget(body);
    w.addDockWidget(Qt::RightDockWidgetArea, dock);
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    dock->show();
    dock->raise();
    QCoreApplication::processEvents();
    auto* label = qobject_cast<QLabel*>(form->labelForField(later));
    QCOMPARE(label->text(), QStringLiteral("Voice"));
    QCOMPARE(apart->text(), QStringLiteral("Venue"));
    QCOMPARE(apart->shortcut(), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_F9));
    QCOMPARE(kept->text(), QStringLiteral("&Quick"));  // no menu letter
    later->setText(QStringLiteral("&Fade && hold (soft)"));  // a text that is set later
    QCOMPARE(pressAll(w, QStringLiteral("a later text")), QString());
    QCOMPARE(later->text(), QStringLiteral("Fade && hold (soft)"));
    dock->setFloating(true);
    label->setText(QStringLiteral("&Voice"));
    later->setText(QStringLiteral("Hold (&H)"));
    w.findChild<FocusNavigator*>()->freeMenuLetters();
    QCOMPARE(label->text(), QStringLiteral("Voice"));
    QCOMPARE(later->text(), QStringLiteral("Hold"));
    QDialog dialog(&w);
    auto* inDialog = new QPushButton(QStringLiteral("&View"), &dialog);
    dialog.show();
    QCoreApplication::processEvents();
    w.findChild<FocusNavigator*>()->freeMenuLetters();
    QCOMPARE(inDialog->text(), QStringLiteral("&View"));
}

MG_QTEST_MAIN(test_menu_letters_free, TestMenuLettersFree)
#include "test_menu_letters_free.moc"
