// MG-4110, MG-4436: while no network mode is stored, the Models panel shows "Not chosen yet" and Claude Code still goes online
// (MG-4104's old route), so the panel and the Claude Code send preview say so; the first pick stores and shows a mode, also after
// a restart; adding or removing a host or a LAN server stores no mode. Offscreen; the stand-in claude program only, never
// started; no key; no network.
// Cases:
//   notesWhileUnchosen   fresh settings file: the panel note is shown and the preview carries its line; the old route goes on
//   listSaysNotChosenYet (MG-4436)  the list shows "Not chosen yet", which is no entry; opening and closing it stores nothing
//   messagesNameNoMode (MG-4436)    no text of the panel and no reason says that the mode is Offline before it is chosen
//   localOfferNeedsAnAgreedMode (MG-4436)  a found local model isn't taken before a mode was agreed to; nothing is stored
//   otherChangeDoesNotSayOffline (MG-4436)  a composer run that ends because the settings changed doesn't name Offline
//   firstPickIsStoredAndShown (MG-4436)  each mode is picked with the keyboard, stored and shown, also after a restart
//   pickStoresOffline    picking Offline stores it, the notes go away and Claude Code refuses net.offline with 0
//                        programs started; a second window on the same file (restart) keeps it
//   listEditsStoreNoMode adding and removing a host and a LAN server stores no mode; the note stays; the old route goes on
//   storedModeNoNotes    a stored mode shows neither note
//   tooltipsNameTheBatchThatGoesOn (MG-4438)  the list is opened and the pointer rests on Offline and on Local only: the tooltip shown says
//                        what the studio stops and names the song batch from the command line that goes on
// Planted faults (scratchpad patch, environment variables): the no-note plant fails notesWhileUnchosen,
// the pick-not-stored plant fails pickStoresOffline, the save-all plant fails listEditsStoreNoMode.
#include "mg_test_main.h"
#include <QAbstractItemView>
#include <QComboBox>
#include <QHelpEvent>
#include <QLabel>
#include <QSettings>
#include <QTemporaryDir>
#include <QToolTip>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <thread>

#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "claude_cli_test_util.h"
#include "cli_send_preview.h"
#include "composer_session.h"
#include "mainwindow.h"
#include "midigenesis/ai/provider.h"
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

// Scripted MOCK: a request waits until it is cancelled or released (at most 30 s).
class HoldingMock : public ai::ModelProvider {
public:
    std::atomic<bool> entered{false}, released{false}, cancelled{false};
    std::string name() const override { return "mock-holding"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = false;
        c.requiresConsent = false;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        entered = true;
        for (int i = 0; i < 6000 && !released && !cancelled; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Cancelled, "mock.cancelled", "cancelled (mock)"));
    }
    void cancel() override { cancelled = true; }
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
Result<CliSendPreview> prepare(CliStudioRoute& r) { return r.prepare("proj-1", QString(), "ask", std::string(), "brighter chorus", mg::ai::SongContent::noSong()); }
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
QComboBox* modeList(MainWindow& w) { return w.findChild<QComboBox*>(QStringLiteral("networkMode")); }
// MG-4436: what a person reads in the closed list, and what a screen reader adds to its name.
void compareNotChosen(MainWindow& w) {
    auto* box = modeList(w);
    QVERIFY(box);
    QCOMPARE(box->currentIndex(), -1);
    QVERIFY2(box->currentText().isEmpty(), qPrintable("the list shows " + box->currentText()));
    QCOMPARE(box->placeholderText(), QStringLiteral("Not chosen yet"));
    QCOMPARE(box->accessibleDescription(), QStringLiteral("Not chosen yet"));
    QCOMPARE(box->count(), 3);
    QCOMPARE(box->findText(QStringLiteral("Not chosen yet")), -1);  // nobody can pick it
    QVERIFY(!panelNote(w)->isHidden());
}
// The list with the keyboard, as a person uses it: open it, go to the entry, press Return.
void pickWithKeys(QComboBox& box, int row) {
    box.showPopup();
    auto* view = box.view();
    QTest::keyClick(view, Qt::Key_Home);
    for (int i = 0; i < row; ++i) QTest::keyClick(view, Qt::Key_Down);
    QCOMPARE(view->currentIndex().row(), row);
    QTest::keyClick(view, Qt::Key_Return);
}
void showWithParents(MainWindow& w, QWidget& box) {
    w.show();
    for (QWidget* p = box.parentWidget(); p; p = p->parentWidget()) p->show();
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
    void listSaysNotChosenYet() {
        QTemporaryDir d;
        {
            MainWindow w(opts(d));
            compareNotChosen(w);
            showWithParents(w, *modeList(w));
            modeList(w)->showPopup();
            QTest::keyClick(modeList(w)->view(), Qt::Key_Escape);
            compareNotChosen(w);
            QVERIFY(w.models()->addCustomHost(QStringLiteral("api.example.test")));
            compareNotChosen(w);
            w.models()->removeAllowlistEntry(0);
            compareNotChosen(w);
            QVERIFY2(!modeInFile(d), "a mode was stored that nobody chose");
        }
        MainWindow again(opts(d));
        compareNotChosen(again);
        auto route = connectRoute(again, d);
        QVERIFY(route);
        const auto p = prepare(*route);  // FR-005: works as before
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().code.c_str());
        QCOMPARE(route->programStarts(), 0);
    }
    void localOfferNeedsAnAgreedMode() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* conn = findStudioAiConnection(&w);
        QVERIFY(conn);
        LocalModelOffer offer;
        offer.model.id = QStringLiteral("test-local-model");
        for (const auto agreed : {std::optional<NetworkMode>(), std::optional(NetworkMode::Offline)}) {
            const auto r = conn->useLocalOffer(offer, agreed);
            QVERIFY(!r.ok());
            QCOMPARE(r.error().code, std::string("connect.network_mode"));
            QCOMPARE(r.error().message, std::string("the network mode is Offline or was not chosen yet, and no other mode was agreed to; nothing was changed"));
        }
        QVERIFY(!modeInFile(d));
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        QVERIFY(loadProviderSettings(s).localModel != offer.model.id);
        compareNotChosen(w);
    }
    void otherChangeDoesNotSayOffline() {
        QTemporaryDir d;
        auto mock = std::make_shared<HoldingMock>();
        MainWindow w(opts(d));
        auto* session = w.composerSession();
        QVERIFY(session && w.models());
        ComposerSessionService::StartParams p;
        p.useProvider = true;
        QVERIFY(session->service()->startFromPlanText(
            QStringLiteral("MGL 1\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
                           "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n"),
            p, mock));
        const bool going = QTest::qWaitFor([&] { return mock->entered.load(); }, 20000);
        const bool added = w.models()->addCustomHost(QStringLiteral("api.example.test"));
        const QString status = session->statusText();
        const bool cancelled = mock->cancelled;
        mock->released = true;  // never leave the run waiting on the mock
        QTRY_VERIFY_WITH_TIMEOUT(!session->isRunning(), 30000);
        QVERIFY(going && added && cancelled);
        QVERIFY2(status.startsWith(QStringLiteral("The network settings changed while the run was going.")), qPrintable(status));
        QVERIFY2(!status.contains(QStringLiteral("Offline")), qPrintable(status));
        QVERIFY(!modeInFile(d));
    }
    void messagesNameNoMode() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        ModelManager* m = w.models();
        m->setEndpoint(QStringLiteral("http://127.0.0.1:1234/v1"));
        QCOMPARE(m->endpointStatus(), QStringLiteral("Endpoint accepted (loopback). Not contacted: no network mode was chosen yet."));
        QCOMPARE(m->llmGateReason(), QStringLiteral("no network mode was chosen yet; choose Local only in the Models panel"));
        m->setProvider(ProviderChoice::Claude);
        QVERIFY(m->setProviderModel(QStringLiteral("test-model")));
        QCOMPARE(m->providerGateReason(), QStringLiteral("no network mode was chosen yet; choose a network mode first"));
        const auto refused = evaluateEndpoint(QStringLiteral("https://api.example.test/v1"), m->networkSettings());
        QVERIFY(!refused.allowed);
        QCOMPARE(refused.reason, QStringLiteral("the network mode is Offline or was not chosen yet; choose a network mode in the Models panel"));
        for (const auto* l : m->findChildren<QLabel*>())
            for (const char* claim : {"etworking is off", "ffline mode", "mode is Offline"})
                QVERIFY2(!l->text().contains(QLatin1String(claim)), qPrintable(l->text()));
        showWithParents(w, *modeList(w));
        pickWithKeys(*modeList(w), 0);  // a chosen Offline: the words of before
        QCOMPARE(m->llmGateReason(), QStringLiteral("networking is off (offline mode); choose Local only in the Models panel"));
        QCOMPARE(m->providerGateReason(), QStringLiteral("networking is off (offline network mode); choose a network mode first"));
        QVERIFY(m->endpointStatus().contains(QStringLiteral("networking is off")));
    }
    void firstPickIsStoredAndShown_data() {
        QTest::addColumn<int>("mode");
        QTest::addColumn<QString>("stored");
        QTest::newRow("offline") << int(NetworkMode::Offline) << "offline";
        QTest::newRow("local only") << int(NetworkMode::LocalOnly) << "local";
        QTest::newRow("approved remote") << int(NetworkMode::ApprovedRemote) << "remote";
    }
    void firstPickIsStoredAndShown() {
        QFETCH(int, mode);
        QFETCH(QString, stored);
        QTemporaryDir d;
        const auto shows = [mode](MainWindow& w) {
            QCOMPARE(modeList(w)->currentData().toInt(), mode);
            QVERIFY(modeList(w)->accessibleDescription().isEmpty());
            QVERIFY(panelNote(w)->isHidden());
        };
        {
            MainWindow w(opts(d));
            compareNotChosen(w);
            showWithParents(w, *modeList(w));
            pickWithKeys(*modeList(w), modeList(w)->findData(mode));
            shows(w);
            QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
            QCOMPARE(s.value(QStringLiteral("network/mode")).toString(), stored);
        }
        MainWindow again(opts(d));
        shows(again);
        auto route = connectRoute(again, d);
        QVERIFY(route);
        const auto p = prepare(*route);  // only Approved remote lets Claude Code send
        QCOMPARE(p.ok(), mode == int(NetworkMode::ApprovedRemote));
        QCOMPARE(route->programStarts(), 0);
    }
    void pickStoresOffline() {
        QTemporaryDir d;
        {
            MainWindow w(opts(d));
            auto route = connectRoute(w, d);
            QVERIFY(route);
            auto* box = modeList(w);
            QVERIFY(box);
            compareNotChosen(w);
            showWithParents(w, *box);
            pickWithKeys(*box, box->findData(int(NetworkMode::Offline)));
            QVERIFY2(modeInFile(d), "picking Offline stored nothing");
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
            QVERIFY2(!modeInFile(d), "adding a host or a LAN server stored a mode");
            m->removeAllowlistEntry(0);
            m->removeLocalProfile(0);
            QVERIFY2(!modeInFile(d), "removing a host or a LAN server stored a mode");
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
        auto* box = modeList(w);
        QVERIFY(box);
        showWithParents(w, *box);
        const QString goesOn = QStringLiteral("A song batch that was started from the command line goes on sending to Anthropic; to stop it, "
                                              "run factory stop with its run folder.");
        QCOMPARE(tooltipOf(*box, NetworkMode::Offline),
                 QStringLiteral("The studio sends nothing, and work that is already running in it is stopped. Only Connect AI and Compose with AI "
                                "can still look for a model on this computer, and they ask you first. ") + goesOn);  // MG-5361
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
