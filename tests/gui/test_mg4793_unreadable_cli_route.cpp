// MG-4793 through the studio window: a cli-route.json that cannot be read is named when the window starts and in the Claude Code
// settings, the check box does not stay on, the Claude API does not take Claude Code's place, and the file keeps its bytes.
// Offscreen; no Claude program and no provider is started; every file lies in the test's own temporary folder.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>

#include "accessible_alerts.h"
#include "ai_connection_wiring.h"
#include "ai_verb_transport.h"
#include "cli_route_settings_panel.h"
#include "factory_ask_view.h"
#include "mainwindow.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/midi_devices.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
const QByteArray kNewer = "{\"schema\": \"mg.studio_cli_route/2\", \"chosen\": true, \"personal_call_cap\": 5, \"personal_calls_started\": 5}\n";

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    o.shell = QStringLiteral("studio2");
    return o;
}
QString routeFile(const QTemporaryDir& d) { return d.filePath("claude-cli/cli-route.json"); }
bool put(const QString& path, const QByteArray& b) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(b) == b.size();
}
QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
bool named(MainWindow& w, const QString& file) {
    const auto& h = w.alertCenter()->history();
    return std::any_of(h.begin(), h.end(), [&](const Alert& a) {
        return a.level == AlertLevel::Assertive && a.text.contains(QDir::toNativeSeparators(file)) && a.text.contains("Claude Code stays off");
    });
}
}  // namespace

class TestMg4793UnreadableCliRoute : public QObject {
    Q_OBJECT
private slots:
    void theWindowNamesTheFile() {
        QTemporaryDir d;
        QVERIFY(put(routeFile(d), kNewer));
        {
            MainWindow w(opts(d));
            QTRY_VERIFY_WITH_TIMEOUT(named(w, routeFile(d)), 10000);
            auto* wiring = w.findChild<AiConnectionWiring*>("aiConnectionWiring", Qt::FindDirectChildrenOnly);
            QVERIFY(wiring && wiring->cliRoute()->settingsProblem());
            QCOMPARE(QString::fromStdString(chosenVerbRoute()), QString("cli"));  // the API does not take its place
            QVERIFY(!currentVerbTransport());
            // Create and a song batch refuse with the same words.
            SimpleComposePage* page = w.studioShell()->composePage();
            page->promptEdit()->setPlainText(QStringLiteral("a funk song at 100 BPM"));
            QVERIFY(!page->create());
            QVERIFY2(page->stateLabel()->text().contains(QDir::toNativeSeparators(routeFile(d))), qPrintable(page->stateLabel()->text()));
            const auto arm = FactoryAskView::cliEnv(wiring->cliRoute()).arm();
            QVERIFY(!arm.ok());
            QCOMPARE(QString::fromStdString(arm.error().code), QString("cli.settings.unreadable"));
            CliRouteSettingsPanel panel(wiring->cliRoute(), [](const QString&) -> std::optional<qt::CliProgram> { return std::nullopt; });
            QVERIFY(!panel.chosenBox()->isChecked());
            QVERIFY2(panel.announcementText().contains(QDir::toNativeSeparators(routeFile(d))), qPrintable(panel.announcementText()));
            panel.chosenBox()->setChecked(true);
            QVERIFY(!panel.chosenBox()->isChecked());
            QVERIFY2(panel.statusText().contains("cli.settings.unreadable") && panel.statusText().contains(QDir::toNativeSeparators(routeFile(d))),
                     qPrintable(panel.statusText()));
            (void)panel.applySettings();
            (void)panel.withdrawConsent();
            QVERIFY(w.close());
        }
        QCOMPARE(read(routeFile(d)), kNewer);
    }
    // MG-4833: in the Claude Code settings the first press says what is lost and changes nothing; the second one starts new settings.
    void startWithNewSettings() {
        QTemporaryDir d;
        QVERIFY(put(routeFile(d), kNewer));
        MainWindow w(opts(d));
        auto* wiring = w.findChild<AiConnectionWiring*>("aiConnectionWiring", Qt::FindDirectChildrenOnly);
        QVERIFY(wiring && wiring->cliRoute()->settingsProblem());
        CliRouteSettingsPanel panel(wiring->cliRoute(), [](const QString&) -> std::optional<qt::CliProgram> { return std::nullopt; });
        auto* button = panel.findChild<QPushButton*>("cliRouteStartNew");
        QVERIFY(button && !button->isHidden());
        button->click();
        QCOMPARE(read(routeFile(d)), kNewer);
        QVERIFY2(panel.statusText().contains("call count starts again") && button->text().startsWith("Yes"), qPrintable(panel.statusText()));
        (void)panel.applySettings();  // anything else takes the question back
        QVERIFY(!button->text().startsWith("Yes"));
        button->click();
        button->click();
        QVERIFY(!wiring->cliRoute()->settingsProblem() && button->isHidden());
        QCOMPARE(read(routeFile(d) + ".unreadable-1"), kNewer);
        QVERIFY(read(routeFile(d) + ".decisions.jsonl").contains("start_new_settings"));
    }
    void nothingIsSaidWithoutAProblem() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        QCoreApplication::processEvents();
        QVERIFY(!named(w, routeFile(d)));
        QVERIFY(chosenVerbRoute() != "cli");
        QVERIFY(!QFile::exists(routeFile(d)));
    }
};

MG_QTEST_MAIN("test_mg4793_unreadable_cli_route", TestMg4793UnreadableCliRoute)
#include "test_mg4793_unreadable_cli_route.moc"
