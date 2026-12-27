// MG-4379 through the studio window: what the person set is lost from the settings file, and nothing goes out that it stopped.
// Offscreen; the stand-in claude program is never started; a MOCK adapter stands behind the real provider chain and counts the
// requests that reach it; the key is invented; nothing is contacted. Only functions that were there before the repair are used:
// on the code before it every slot marked (red before) fails.
// Cases:
//   lostModeStartsNoClaude     (red before, row 1) the line network/mode is gone while the window is open: Claude Code is refused
//   lostLimitSendsNoPaidPlan   (red before, row 3) Compose with Claude at its own address: 0 requests, a notice names the limit
//   lostLimitSendsNoPaidCheck  (red before, row 3) the same for Check status in the Provider studio
//   freeLocalModelGoesOn       was right before: the limits are lost, a model on this computer still answers
//   lostPayloadChoiceAsks      (red before, row 5) the payload is shown before the request, and a no sends nothing
//   cutFileSendsNothing        (red before) the file is cut off in four ways: no Claude Code, no paid check
//   closingKeepsTheDamagedFile (red before, writes) a damaged file is copied byte for byte before the window writes over it
#include "mg_test_main.h"
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QPlainTextEdit>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <map>

#include "../support/mg4379_stores.h"
#include "ai_connection_wiring.h"
#include "claude_cli_test_util.h"
#include "mainwindow.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/studioprefs.h"
#include "midigenesis/shell/notifications.h"
#include "notification_area.h"
#include "panels.h"
#include "provider_studio.h"

using namespace mg;
using namespace mg::gui;
using mgtest::Store4379;

namespace {
constexpr const char* kModel = "test-model";

class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        const auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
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
    o.workspaceDir = d.filePath("song.mgworkspace");
    o.credentialStore = std::make_shared<MemoryStore>();
    o.credentialTarget = "MidiGenesis/test-mg4379-memory";
    return o;
}
void enterLimits(const QString& file, bool showPayload = false) {
    QSettings s(file, QSettings::IniFormat);
    qt::StudioProviderPrefs p;
    p.priceModel = kModel;
    p.inputPerMTok = 3.0;
    p.outputPerMTok = 15.0;
    p.budgetMaxRequests = 50;
    p.budgetMaxTotalTokens = 1000000;
    p.budgetMaxCost = 5.0;
    p.inspectPayload = showPayload;
    qt::saveStudioProviderPrefs(s, p);
}
void loseLine(const QString& file, const QString& key) {
    QSettings s(file, QSettings::IniFormat);
    QVERIFY2(s.contains(key), qPrintable("precondition: " + key + " is stored"));
    s.remove(key);
    s.sync();
}

// The settings file is cut off at the line `key` of `section`.
enum class Cut { BehindEquals, BetweenLines, ZeroBytes, SectionGone };
void cutFile(const QString& file, const char* section, const char* key, Cut how) {
    if (how == Cut::SectionGone) {
        QSettings s(file, QSettings::IniFormat);
        s.remove(section);
        s.sync();
        return;
    }
    const QByteArray text = Store4379::read(file), line = QByteArray("\n") + key + "=";
    const qsizetype at = text.indexOf(line) + 1;
    QVERIFY2(at > 0, qPrintable(QStringLiteral("precondition: %1 is stored").arg(key)));
    const QByteArray left = text.left(how == Cut::BehindEquals ? at + line.size() - 1 : at);
    Store4379::write(file, how == Cut::ZeroBytes ? left + QByteArray(text.size() - left.size(), '\0') : left);
}
// Claude Code with a stand-in program that a send would start.
std::shared_ptr<qt::CliStudioRoute> claudeCode(MainWindow& w) {
    auto* wiring = w.findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
    auto route = wiring ? wiring->cliRoute() : nullptr;
    if (!route || !route->choose(true).ok()) return nullptr;
    auto s = route->state().settings;
    s.model = "claude-opus-5-5";
    if (!route->setSettings(s).ok()) return nullptr;
    qt::CliProgram p;
    p.program = test::cli::fakeProgram();
    p.prefixArgs = {test::cli::fakeName()};
    p.cliVersion = "0.0.0-fake (Claude Code fake)";
    p.fake = true;
    p.environmentSource = test::cli::cleanEnvironment;
    route->setProgram(p);
    return route;
}

struct Mock {  // declared before the window: its jobs use it until they end
    std::atomic<int> sends{0};
    struct Adapter : ai::ModelProvider {
        Adapter(ai::ProviderCapabilities c, Mock& m) : caps(c), mock(m) {}
        std::string name() const override { return "mock"; }
        bool isMock() const override { return true; }
        ai::ProviderCapabilities capabilities() const override { return caps; }
        ai::StructuredResponse send(const ai::StructuredRequest&) override {
            ++mock.sends;
            ai::StructuredResponse r;
            r.ok = true;
            r.text = "OK";
            r.stopReason = ai::StopReason::EndTurn;
            r.model = kModel;
            r.usage.reported = true;
            r.usage.inputTokens = r.usage.outputTokens = 10;
            return r;
        }
        ai::ProviderCapabilities caps;
        Mock& mock;
    };
    void install(MainWindow& w) {
        w.providerFactory().setAdapterBuilder([this](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
            auto caps = spec.kind == ai::ProviderKind::Claude ? ai::claudeCapabilities() : ai::localCompatibleCapabilities(false);
            caps.maxOutputTokens = spec.claude ? spec.claude->maxTokens : spec.local->maxTokens;
            return std::make_unique<Adapter>(caps, *this);
        });
    }
};
// The person agrees to each consent question of the window and of the Provider studio, which asks for itself.
void agree(MainWindow& w) {
    const auto yes = [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; };
    w.setConsentPrompter(yes);
    w.providerStudio()->setConsentPrompter(yes);
}
// Claude at its own (paid) address. It is never contacted: the adapter is the MOCK.
void paidClaude(MainWindow& w) {
    ModelManager* m = w.models();
    m->setNetworkMode(qt::NetworkMode::ApprovedRemote);
    m->addKnownProvider("api.anthropic.com");
    m->setProvider(qt::ProviderChoice::Claude);
    QVERIFY(m->setProviderModel(kModel));
    QVERIFY(m->saveApiKey("sk-ant-api03-" + QString(40, QLatin1Char('F'))));  // invented
    agree(w);
    QVERIFY2(m->providerGateReason().isEmpty(), qPrintable(m->providerGateReason()));
}
void localModel(MainWindow& w) {
    ModelManager* m = w.models();
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    m->setProvider(qt::ProviderChoice::LocalCompatible);
    QVERIFY(m->setProviderModel(kModel));
    m->setProviderEndpoint("http://127.0.0.1:9/v1");
    m->setEndpoint("http://127.0.0.1:9/v1");
    m->setModelName(kModel);
    agree(w);
}
int compose(MainWindow& w) {
    CompositionWizard dialog;
    w.configureWizard(dialog);
    dialog.promptEdit()->setPlainText("synthwave at 100 bpm in E minor, 1 minute");
    dialog.applyPrompt();
    if (!dialog.llmCheck()->isEnabled()) return -1;
    dialog.llmCheck()->setChecked(true);
    const int job = w.composeFromWizard(dialog);
    if (job <= 0 || !w.jobs()->waitFor(job, 60000)) return -1;
    QTest::qWait(200);
    return job;
}
QString notices(MainWindow& w) {
    QString out;
    if (auto* hub = w.findChild<NotificationHub*>())
        for (const auto& n : hub->center().notices())
            out += QString::fromStdString(n.title + " " + n.happened + " " + n.safe + " " + n.notSaved + " " + n.details) + "\n";
    return out;
}
const std::pair<const char*, const char*> kLimits[] = {{"studio/budgetMaxRequests", "request limit"},
                                                       {"studio/budgetMaxTotalTokens", "token limit"},
                                                       {"studio/budgetMaxCost", "cost limit"}};
}  // namespace

class TestMg4379LostSettingsWindow : public QObject {
    Q_OBJECT
private slots:
    void lostModeStartsNoClaude() {
        QTemporaryDir d;
        const auto o = opts(d);
        MainWindow w(o);
        const auto route = claudeCode(w);
        QVERIFY(route);
        w.models()->setNetworkMode(qt::NetworkMode::Offline);
        const auto ask = [&route] { return route->prepare("proj-1", QString(), "ask", std::string(), "brighter chorus", ai::SongContent::noSong()); };
        QCOMPARE(QString::fromStdString(ask().error().code), QString("net.offline"));  // the person's Offline holds
        loseLine(o.settingsFile, "network/mode");
        const auto lost = ask();
        QVERIFY2(!lost.ok(), "the stored Offline was lost and Claude Code is prepared to send");
        QCOMPARE(QString::fromStdString(lost.error().code), QString("net.offline"));
        const QString why = QString::fromStdString(lost.error().message);
        QVERIFY2(why.contains("stored network mode cannot be read") && why.contains("Models > Network mode"), qPrintable(why));
        QCOMPARE(route->programStarts(), 0);
    }
    void lostLimitSendsNoPaidPlan() {
        for (const auto& [key, words] : kLimits) {
            QTemporaryDir d;
            const auto o = opts(d);
            enterLimits(o.settingsFile);
            Mock mock;
            MainWindow w(o);
            mock.install(w);
            paidClaude(w);
            if (QTest::currentTestFailed()) return;
            loseLine(o.settingsFile, key);
            QVERIFY(compose(w) > 0);
            QVERIFY2(mock.sends.load() == 0, qPrintable(QString("%1 is gone and %2 paid request(s) went out").arg(key).arg(mock.sends.load())));
            const QString told = notices(w);
            QVERIFY2(told.contains(words) && told.contains("Cost and budget") && told.contains("nothing was sent"), qPrintable(told));
        }
    }
    void lostLimitSendsNoPaidCheck() {
        for (const auto& [key, words] : kLimits) {
            QTemporaryDir d;
            const auto o = opts(d);
            enterLimits(o.settingsFile);
            loseLine(o.settingsFile, key);
            Mock mock;
            MainWindow w(o);
            mock.install(w);
            paidClaude(w);
            if (QTest::currentTestFailed()) return;
            (void)w.providerStudio()->checkStatus();
            QVERIFY2(mock.sends.load() == 0, qPrintable(QString("%1 is gone and a paid request went out").arg(key)));
            const QString said = w.providerStudio()->lastCheckText();
            QVERIFY2(said.contains(words) && said.contains("Not sent"), qPrintable(said));
        }
    }
    void freeLocalModelGoesOn() {
        QTemporaryDir d;
        const auto o = opts(d);
        enterLimits(o.settingsFile);
        loseLine(o.settingsFile, "studio/budgetMaxCost");
        Mock mock;
        MainWindow w(o);
        mock.install(w);
        localModel(w);
        if (QTest::currentTestFailed()) return;
        (void)w.providerStudio()->checkStatus();
        QCOMPARE(mock.sends.load(), 1);
    }
    void lostPayloadChoiceAsks() {
        QTemporaryDir d;
        const auto o = opts(d);
        enterLimits(o.settingsFile, true);
        loseLine(o.settingsFile, "studio/inspectPayload");
        Mock mock;
        MainWindow w(o);
        mock.install(w);
        localModel(w);
        if (QTest::currentTestFailed()) return;
        int shown = 0;
        w.providerStudio()->setPayloadInspector([&shown](const ProviderStudio::PayloadRenderer&, bool title, bool tracks) {
            ++shown;
            ProviderStudio::InspectorDecision no;
            no.send = false;
            no.shareTitle = title;
            no.shareTrackNames = tracks;
            return no;
        });
        (void)w.providerStudio()->checkStatus();
        QVERIFY2(shown == 1, "the choice 'show the payload before sending' was lost and nothing was shown");
        QCOMPARE(mock.sends.load(), 0);
    }
    void cutFileSendsNothing() {
        const std::pair<Cut, const char*> cuts[] = {{Cut::BehindEquals, "cut behind ="}, {Cut::BetweenLines, "cut between two lines"},
                                                    {Cut::ZeroBytes, "zero bytes"}, {Cut::SectionGone, "section gone"}};
        for (const auto& [how, words] : cuts) {
            {
                QTemporaryDir d;
                const auto o = opts(d);
                MainWindow w(o);
                const auto route = claudeCode(w);
                QVERIFY(route);
                w.models()->setNetworkMode(qt::NetworkMode::Offline);
                cutFile(o.settingsFile, "network", "mode", how);
                if (QTest::currentTestFailed()) return;
                const auto asked = route->prepare("proj-1", QString(), "ask", std::string(), "brighter chorus", ai::SongContent::noSong());
                QVERIFY2(!asked.ok(), qPrintable(QStringLiteral("%1: the stored Offline is lost and Claude Code is prepared to send").arg(words)));
                QCOMPARE(QString::fromStdString(asked.error().code), QString("net.offline"));
                QCOMPARE(route->programStarts(), 0);
            }
            {
                QTemporaryDir d;
                const auto o = opts(d);
                enterLimits(o.settingsFile);
                cutFile(o.settingsFile, "studio", "budgetMaxCost", how);
                if (QTest::currentTestFailed()) return;
                Mock mock;
                MainWindow w(o);
                mock.install(w);
                paidClaude(w);
                if (QTest::currentTestFailed()) return;
                (void)w.providerStudio()->checkStatus();
                QVERIFY2(mock.sends.load() == 0, qPrintable(QStringLiteral("%1: the limits are lost and a paid request went out").arg(words)));
            }
        }
    }
    void closingKeepsTheDamagedFile() {
        QTemporaryDir d;
        const auto o = opts(d);
        const QByteArray damaged = "[studio]\nversion=1\nbudgetMaxRequests=3\n\nnetwork]\nmode=offline\n";
        Store4379::write(o.settingsFile, damaged);
        {
            MainWindow w(o);
            w.saveLayout();  // what every normal close writes
        }
        bool kept = false;
        const QStringList beside = QDir(d.path()).entryList({"settings.ini.damaged-*"}, QDir::Files);
        for (const QString& name : beside) kept = kept || Store4379::read(d.filePath(name)) == damaged;
        QVERIFY2(kept, "the window wrote over the damaged settings file and kept no copy of it");
    }
};

MG_QTEST_MAIN(test_mg4379_lost_settings_window, TestMg4379LostSettingsWindow)
#include "test_mg4379_lost_settings_window.moc"
