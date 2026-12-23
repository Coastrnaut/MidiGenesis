// MG-4110: while no network mode is stored, the Models panel shows Offline but Claude Code still goes online (MG-4104's old
// route), so the panel and the Claude Code send preview say so; picking the Offline entry already shown stores it, also after a
// restart; adding or removing a host or a LAN server stores no mode. Offscreen; the stand-in claude program only, never
// started; no key; no network.
// Cases:
//   notesWhileUnchosen   fresh settings file: the panel note is shown and the preview carries its line; the old route goes on
//   pickStoresOffline    picking the shown Offline stores it, the notes go away and Claude Code refuses net.offline with 0
//                        programs started; a second window on the same file (restart) keeps it
//   listEditsStoreNoMode adding and removing a host and a LAN server stores no mode; the note stays; the old route goes on
//   storedModeNoNotes    a stored mode shows neither note
//   tooltipsNameTheBatchThatGoesOn (MG-4438)  the list is opened and the pointer rests on Offline and on Local only: the tooltip shown says
//                        what the studio stops and names the song batch from the command line that goes on
// Planted faults (scratchpad patch, environment variables): MG_PLANT_4110_NO_NOTE fails notesWhileUnchosen,
// MG_PLANT_4110_PICK_NOT_STORED fails pickStoresOffline, MG_PLANT_4110_SAVE_ALL fails listEditsStoreNoMode.
#include "mg_test_main.h"
#include <QAbstractItemView>
#include <QComboBox>
#include <QHelpEvent>
#include <QLabel>
#include <QSettings>
#include <QTemporaryDir>
#include <QToolTip>
#include <QtTest>

#include "ai_connection_wiring.h"
#include "claude_cli_test_util.h"
#include "cli_send_preview.h"
#include "mainwindow.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/netpolicy.h"
#include "panels.h"

using namespace mg;
using namespace mg::qt;
using namespace mg::gui;
using namespace mg::test::cli;

namespace {

class MemoryStore : public CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "memory (test)"; }
};

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("unchosen.mgworkspace");
    o.credentialStore = std::make_shared<MemoryStore>();
    return o;
}
bool modeInFile(QTemporaryDir& d) {
    QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
    return s.contains(QStringLiteral("network/mode"));
}
CliProgram stand_in(const QString& record) {
    CliProgram p;
    p.program = fakeProgram();
    p.prefixArgs = {fakeName()};
    p.cliVersion = "0.0.0-fake (Claude Code fake)";
    p.fake = true;
    p.environmentSource = cleanEnvironment;
    p.extraEnv = {{"FAKE_CLAUDE_RECORD", record.toStdString()}, {"FAKE_CLAUDE_FIXTURE", fixture("success.jsonl").toStdString()},
                  {"FAKE_CLAUDE_MODE", "replay"}};
    return p;
}
std::shared_ptr<CliStudioRoute> connectRoute(MainWindow& w, QTemporaryDir& d) {
    auto* wiring = w.findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
    if (!wiring) return nullptr;
    auto route = wiring->cliRoute();
    if (!route || !route->choose(true).ok()) return nullptr;
    auto s = route->state().settings;
    s.model = "claude-opus-5-5";
    if (!route->setSettings(s).ok()) return nullptr;
    route->setProgram(stand_in(d.filePath("rec.json")));
    return route;
}
Result<CliSendPreview> prepare(CliStudioRoute& r) { return r.prepare("proj-1", QString(), "ask", std::string(), "brighter chorus"); }
QLabel* panelNote(MainWindow& w) { return w.findChild<QLabel*>(QStringLiteral("networkModeUnchosen")); }
// MG-4438: what a person reads when the pointer rests on an entry of the open list.
QString tooltipOf(QComboBox& box, NetworkMode m) {
    box.showPopup();
    auto* view = box.view();
    const QPoint at = view->visualRect(view->model()->index(box.findData(int(m)), box.modelColumn())).center();
    QHelpEvent rest(QEvent::ToolTip, at, view->viewport()->mapToGlobal(at));
    QCoreApplication::sendEvent(view->viewport(), &rest);
    const QString text = QToolTip::text();
    QToolTip::hideText();
    box.hidePopup();
    return text;
}
bool previewHasLine(CliStudioRoute& route, const CliSendPreview& p) {
    CliSendPreviewDialog dlg(route, p);
    auto* line = dlg.findChild<QLabel*>(QStringLiteral("cliPreviewNetworkMode"));
    return line && line->text().contains(QStringLiteral("goes online"));
}

}  // namespace

class TestUnchosenNetworkMode : public QObject {
    Q_OBJECT
private slots:
    void notesWhileUnchosen() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* note = panelNote(w);
        QVERIFY(note);
        QVERIFY2(!note->isHidden(), "the Models panel does not say that no mode was chosen");
        QVERIFY(note->text().contains(QStringLiteral("Claude Code still goes online")));
        auto route = connectRoute(w, d);
        QVERIFY(route);
        auto p = prepare(*route);  // the old route goes on (AC-3)
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().code.c_str());
        QVERIFY(!p.value().networkModeChosen);
        QVERIFY2(previewHasLine(*route, p.value()), "the send preview does not say that no mode was chosen");
        QCOMPARE(route->programStarts(), 0);
    }
    void pickStoresOffline() {
        QTemporaryDir d;
        {
            MainWindow w(opts(d));
            auto route = connectRoute(w, d);
            QVERIFY(route);
            auto* box = w.findChild<QComboBox*>(QStringLiteral("networkMode"));
            QVERIFY(box);
            QCOMPARE(box->currentData().toInt(), int(NetworkMode::Offline));
            emit box->activated(box->currentIndex());  // the person picks the Offline already shown
            QVERIFY2(modeInFile(d), "picking the shown Offline stored nothing");
            QVERIFY(panelNote(w)->isHidden());
            auto p = prepare(*route);
            QVERIFY(!p.ok());
            QCOMPARE(QString::fromStdString(p.error().code), QString("net.offline"));
            // FR-007: the refusal uses the panel's names and no longer says that host or LAN edits store the mode shown.
            const QString msg = QString::fromStdString(p.error().message);
            QVERIFY2(msg.contains(QStringLiteral("Models > Network mode")), qPrintable(msg));
            QVERIFY2(!msg.contains(QStringLiteral("LAN server")), qPrintable(msg));
            QCOMPARE(route->programStarts(), 0);
        }
        MainWindow again(opts(d));  // restart on the same settings file
        QVERIFY(panelNote(again)->isHidden());
        auto route = connectRoute(again, d);
        QVERIFY(route);
        auto p = prepare(*route);
        QVERIFY(!p.ok());
        QCOMPARE(QString::fromStdString(p.error().code), QString("net.offline"));
        QCOMPARE(route->programStarts(), 0);
    }
    void listEditsStoreNoMode() {
        QTemporaryDir d;
        {
            MainWindow w(opts(d));
            ModelManager* m = w.models();
            QVERIFY(m->addCustomHost(QStringLiteral("api.example.test")));
            QVERIFY(m->addLocalProfile(QStringLiteral("192.168.1.20"), 1234, QStringLiteral("LAN box")));
            QVERIFY2(!modeInFile(d), "adding a host or a LAN server stored the Offline shown");
            m->removeAllowlistEntry(0);
            m->removeLocalProfile(0);
            QVERIFY2(!modeInFile(d), "removing a host or a LAN server stored the Offline shown");
            QVERIFY(!panelNote(w)->isHidden());
        }
        MainWindow again(opts(d));  // restart: still unchosen, the old route goes on
        QVERIFY(!panelNote(again)->isHidden());
        auto route = connectRoute(again, d);
        QVERIFY(route);
        auto p = prepare(*route);
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().code.c_str());
    }
    void storedModeNoNotes() {
        QTemporaryDir d;
        {
            QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
            NetworkSettings n;
            n.mode = NetworkMode::ApprovedRemote;  // MG-4279: Local only refuses Claude Code
            saveNetworkSettings(s, n);
            s.sync();
        }
        MainWindow w(opts(d));
        QVERIFY(panelNote(w)->isHidden());
        auto route = connectRoute(w, d);
        QVERIFY(route);
        auto p = prepare(*route);
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().code.c_str());
        QVERIFY(p.value().networkModeChosen);
        QVERIFY(!previewHasLine(*route, p.value()));
    }
    void tooltipsNameTheBatchThatGoesOn() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.show();
        auto* box = w.findChild<QComboBox*>(QStringLiteral("networkMode"));
        QVERIFY(box);
        for (QWidget* p = box->parentWidget(); p; p = p->parentWidget()) p->show();
        const QString goesOn = QStringLiteral("A song batch that was started from the command line goes on sending to Anthropic; to stop it, "
                                              "run factory stop with its run folder.");
        QCOMPARE(tooltipOf(*box, NetworkMode::Offline),
                 QStringLiteral("The studio sends nothing, and work that is already running in it is stopped. A model on this computer can still "
                                "be found when you look for it. ") + goesOn);
        QCOMPARE(tooltipOf(*box, NetworkMode::LocalOnly),
                 QStringLiteral("Only a model on this computer or on an approved local server is used. Claude Code is refused, and stopped when "
                                "it is running, because it sends to Anthropic. ") + goesOn);
        for (int i = 0; i < box->count(); ++i)
            QVERIFY2(!box->itemData(i, Qt::ToolTipRole).toString().contains(QStringLiteral("nothing leaves"), Qt::CaseInsensitive),
                     qPrintable(box->itemText(i)));
    }
};

MG_QTEST_MAIN(test_unchosen_network_mode, TestUnchosenNetworkMode)
#include "test_unchosen_network_mode.moc"
