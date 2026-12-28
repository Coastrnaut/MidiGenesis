// MG-4279: accepting a model on this computer changes the network mode only as the question said it would. While the mode is
// Offline (or none was chosen) the model needs "Local only", and Claude Code is not used under it: the question says so, and a
// person who has turned Claude Code on is asked which one they want.
// The real connection flow in an offscreen studio window; the local detection is a scripted runner (no socket), no key, and
// Claude Code is only turned on, never started (no program is set).
// Cases:
//   saysThatItSetsLocalOnly  nothing stored, and Offline stored: the question names "Local only" and Claude Code; Cancel stores
//                            nothing, the model stores "Local only"
//   claudeCodeUsersAsked     Claude Code turned on: two answers, neither the default; the question and Cancel store nothing
//   eachAnswerStored         "only" stores "Local only", "and Claude Code" stores Approved remote; the model is used by both
//   otherModesKept           "Local only" or Approved remote stored: no word about the mode, which stays
//   turnedOnWhileOpen        Claude Code turned on (or Offline chosen) while the question is open: asked again, nothing stored
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>
#include <optional>

#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "mainwindow.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/providersettings.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::qt::NetworkMode;

namespace {

class MemoryStore : public qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "memory (test)"; }
};

qt::LocalModelOffer scriptedOffer() {
    qt::LocalModelOffer offer;
    offer.model.id = QStringLiteral("test/mock-local-27b");
    offer.model.displayName = QStringLiteral("Mock Local 27B");
    offer.model.type = QStringLiteral("llm");
    offer.model.loaded = true;
    offer.model.loadedKnown = true;
    offer.model.loadedContextTokens = 32768;
    offer.model.baseUrl = QStringLiteral("http://127.0.0.1:1234/v1");
    offer.model.source = qt::ListSource::NativeV1;
    offer.params = qt::deriveLocalParameters(offer.model);
    offer.label = QStringLiteral("Use local model Mock Local 27B");
    return offer;
}

struct Studio {
    QTemporaryDir d;
    std::unique_ptr<MainWindow> w;

    void store(NetworkMode m) const {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        qt::NetworkSettings n = qt::loadNetworkSettings(s);
        n.mode = m;
        qt::saveNetworkSettings(s, n);
        s.sync();
    }
    // The stored mode; unset when none is stored.
    std::optional<NetworkMode> stored() const {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        if (!qt::networkModeStored(s)) return std::nullopt;
        return qt::loadNetworkSettings(s).mode;
    }
    QString storedModel() const {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        return qt::loadProviderSettings(s).localModel;
    }
    bool turnOnClaudeCode() const {
        auto* wiring = w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
        return wiring && wiring->cliRoute() && wiring->cliRoute()->choose(true).ok();
    }
    bool open(std::optional<NetworkMode> mode, bool claudeCode) {
        if (mode) store(*mode);
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.credentialStore = std::make_shared<MemoryStore>();
        w = std::make_unique<MainWindow>(o);
        StudioAiConnection* conn = findStudioAiConnection(w.get());
        if (!conn || (claudeCode && !turnOnClaudeCode())) return false;
        conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
        conn->setDetectRunner([](const qt::LocalDetectOptions& opt, const std::atomic<bool>&) {  // scripted: no socket
            qt::LocalDetectResult r;
            r.trigger = opt.trigger;
            r.state = qt::DetectState::Found;
            r.offer = scriptedOffer();
            return r;
        });
        w->show();
        return QTest::qWaitForWindowExposed(w.get());
    }
    LocalModelOfferDialog* shown() const {
        for (int i = 0; i < 300; ++i) {
            for (auto* dlg : w->findChildren<LocalModelOfferDialog*>())
                if (dlg->isVisible()) return dlg;
            QTest::qWait(20);
        }
        return nullptr;
    }
    // File > Connect AI...: the question about the model on this computer.
    LocalModelOfferDialog* ask() const { return w->studioShell()->connectAi() ? shown() : nullptr; }
};

QString textOf(const LocalModelOfferDialog* dlg) {
    QString all;
    for (const auto* l : dlg->findChildren<QLabel*>()) all += l->text() + QLatin1Char('\n');
    return all;
}
QPushButton* both(const LocalModelOfferDialog* dlg) { return dlg->findChild<QPushButton*>(QStringLiteral("localModelOfferBoth")); }

}  // namespace

class TestLocalOfferAsksFirst : public QObject {
    Q_OBJECT
private slots:
    void saysThatItSetsLocalOnly() {
        for (const std::optional<NetworkMode> mode : {std::optional<NetworkMode>(), std::optional<NetworkMode>(NetworkMode::Offline)}) {
            Studio s;
            QVERIFY(s.open(mode, false));
            QPointer<LocalModelOfferDialog> dlg = s.ask();
            QVERIFY(dlg);
            const QString text = textOf(dlg);
            QVERIFY2(text.contains("sets the network mode to \"Local only\""), qPrintable(text));
            QVERIFY2(text.contains("Claude Code is not used until you allow it"), qPrintable(text));
            QVERIFY(!both(dlg) || !both(dlg)->isVisible());
            QCOMPARE(s.stored(), mode);  // asking stores nothing
            dlg->cancelButton()->click();
            QTest::qWait(50);
            QCOMPARE(s.stored(), mode);
            QVERIFY(s.storedModel().isEmpty());
            dlg = s.ask();
            QVERIFY(dlg);
            dlg->useButton()->click();
            QTRY_COMPARE(s.stored(), std::optional<NetworkMode>(NetworkMode::LocalOnly));
            QCOMPARE(s.storedModel(), QString("test/mock-local-27b"));
        }
    }
    void claudeCodeUsersAsked() {
        for (const std::optional<NetworkMode> mode : {std::optional<NetworkMode>(), std::optional<NetworkMode>(NetworkMode::Offline)}) {
            Studio s;
            QVERIFY(s.open(mode, true));
            QPointer<LocalModelOfferDialog> dlg = s.ask();
            QVERIFY(dlg);
            QVERIFY2(both(dlg) && both(dlg)->isVisible(), "the person who uses Claude Code is not asked which one they want");
            const QString text = textOf(dlg);
            QVERIFY2(text.contains("You have turned on Claude Code") && text.contains("Local only") && text.contains("Approved remote"),
                     qPrintable(text));
            // Said before the person agrees: a song that Claude Code is making ends with the first answer.
            QVERIFY2(text.contains("song or request that Claude Code is running then ends") && text.contains("may be charged"), qPrintable(text));
            // Neither answer may be given by pressing Enter without reading.
            QVERIFY(!dlg->useButton()->isDefault() && !dlg->useButton()->autoDefault());
            QVERIFY(!both(dlg)->isDefault() && !both(dlg)->autoDefault());
            QVERIFY(!both(dlg)->accessibleName().isEmpty() && both(dlg)->accessibleName() != dlg->useButton()->accessibleName());
            QCOMPARE(s.stored(), mode);
            QTest::keyClick(dlg, Qt::Key_Return);
            QTest::qWait(50);
            QCOMPARE(s.stored(), mode);
            QVERIFY(s.storedModel().isEmpty());
        }
    }
    // MG-4793: with a settings file that cannot be read it is not known whether Claude Code is on: the person is asked too.
    void unknownClaudeCodeAsked() {
        Studio s;
        QVERIFY(QDir(s.d.path()).mkpath("claude-cli"));
        {
            QFile f(s.d.filePath("claude-cli/cli-route.json"));
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write("{\"schema\": \"mg.studio_cli_route/2\", \"chosen\": false}") > 0);
        }
        QVERIFY(s.open(std::nullopt, false));
        QPointer<LocalModelOfferDialog> dlg = s.ask();
        QVERIFY(dlg);
        QVERIFY(both(dlg) && both(dlg)->isVisible());
        QVERIFY2(textOf(dlg).contains("You may have turned on Claude Code"), qPrintable(textOf(dlg)));
        QCOMPARE(s.stored(), std::optional<NetworkMode>());
        dlg->cancelButton()->click();
    }
    void eachAnswerStored() {
        for (const bool keepClaudeCode : {false, true}) {
            Studio s;
            QVERIFY(s.open(std::nullopt, true));
            QPointer<LocalModelOfferDialog> dlg = s.ask();
            QVERIFY(dlg && both(dlg));
            (keepClaudeCode ? both(dlg) : dlg->useButton())->click();
            QTRY_COMPARE(s.stored(), std::optional<NetworkMode>(keepClaudeCode ? NetworkMode::ApprovedRemote : NetworkMode::LocalOnly));
            QCOMPARE(s.storedModel(), QString("test/mock-local-27b"));
        }
    }
    void otherModesKept() {
        for (const NetworkMode mode : {NetworkMode::LocalOnly, NetworkMode::ApprovedRemote}) {
            Studio s;
            QVERIFY(s.open(mode, true));
            QPointer<LocalModelOfferDialog> dlg = s.ask();
            QVERIFY(dlg);
            QVERIFY2(!textOf(dlg).contains("network mode"), qPrintable(textOf(dlg)));
            QVERIFY(!both(dlg) || !both(dlg)->isVisible());
            dlg->useButton()->click();
            QTRY_COMPARE(s.storedModel(), QString("test/mock-local-27b"));
            QCOMPARE(s.stored(), std::optional<NetworkMode>(mode));
        }
    }
    void turnedOnWhileOpen() {
        for (const bool offlineInstead : {false, true}) {
            Studio s;
            // Asked without a word about Claude Code (or about the mode at all); that is no longer true when the person answers.
            QVERIFY(s.open(offlineInstead ? NetworkMode::ApprovedRemote : NetworkMode::Offline, offlineInstead));
            QPointer<LocalModelOfferDialog> first = s.ask();
            QVERIFY(first);
            if (offlineInstead) s.store(NetworkMode::Offline);
            else QVERIFY(s.turnOnClaudeCode());
            first->useButton()->click();
            QTest::qWait(50);
            QCOMPARE(s.stored(), std::optional<NetworkMode>(NetworkMode::Offline));
            QVERIFY(s.storedModel().isEmpty());
            QPointer<LocalModelOfferDialog> again = s.shown();
            QVERIFY2(again && again != first && both(again) && both(again)->isVisible(), "the person was not asked again");
            both(again)->click();
            QTRY_COMPARE(s.stored(), std::optional<NetworkMode>(NetworkMode::ApprovedRemote));
        }
    }
};

MG_QTEST_MAIN(test_local_offer_asks_first, TestLocalOfferAsksFirst)
#include "test_local_offer_asks_first.moc"
