// MG-3588 T013 (offscreen): the Claude Code send preview and the AI settings section. The preview shows the exact
// outbound bytes, the model and version, the calls left and the readings with source and age; consent is asked before
// the first send; each refusal shows its code and starts nothing; a send runs only on Send. The settings section is
// opt-in and announces "Claude Code (subscription) <version>". Fake claude only; never a real call.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLabel>
#include <QCryptographicHash>
#include <map>
#include <QPushButton>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "ai_settings_page.h"
#include "claude_cli_test_util.h"
#include "cli_route_settings_panel.h"
#include "cli_send_preview.h"
#include "connection_status_indicator.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using namespace mg::gui;
using namespace mg::test::cli;

namespace {
// An in-memory credential store, so the AI settings page never touches the system's credential store.
class MemoryStore : public CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "memory (test)"; }
};

CliProgram fakeProgramFor(const QString& record, bool fake = true) {
    CliProgram p;
    p.program = fakeProgram();
    p.prefixArgs = {fakeName()};
    p.cliVersion = "0.0.0-fake (Claude Code fake)";
    p.fake = fake;
    p.environmentSource = cleanEnvironment;
    p.extraEnv = {{"FAKE_CLAUDE_RECORD", record.toStdString()}, {"FAKE_CLAUDE_FIXTURE", fixture("success.jsonl").toStdString()}};
    p.timeoutMs = 20000;
    p.idleTimeoutMs = 10000;
    return p;
}
}  // namespace

class TestCliSendPreview : public QObject {
    Q_OBJECT
private slots:
    void previewShowsExactBytesAndGuards() {
        QTemporaryDir tmp;
        CliStudioRoute route(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        QVERIFY(route.choose(true).ok());
        {
            auto m = route.state().settings;
            m.model = "claude-opus-5-5";  // entered by the person; the product holds no model id
            QVERIFY(route.setSettings(m).ok());
        }
        route.setProgram(fakeProgramFor(tmp.filePath("rec.json")));
        const std::string system = "You edit songs.\nKeep the bar count.";
        const std::string user = "Section edit: chorus 2, bars 17-24.\r\nMake it brighter. \xC3\xA9";
        auto p = route.prepare("proj-1", tmp.filePath("project"), "section_edit", system, user, mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        int asked = 0;
        bool allow = false;
        CliSendPreviewDialog dlg(route, p.value(), nullptr, [&](const QString& wording) {
            ++asked;
            return allow && wording.contains("Claude Code (subscription)");
        });
        dlg.setSynchronous(true);
        dlg.setAutoUsageRead(false);  // MG-3662: this row checks hand readings
        QCOMPARE(dlg.outboundText().toStdString(), system + "\n\n" + user.substr(0, user.find('\r')) + "\n" + user.substr(user.find('\n') + 1));
        QVERIFY(dlg.callsLeftText().contains("No personal call cap"));
        QVERIFY(dlg.readingText().contains("No usage reading"));
        // Consent refused: nothing started.
        QCOMPARE(dlg.pressSend(), QString("consent.required"));
        QCOMPARE(asked, 1);
        QVERIFY(!QFileInfo::exists(tmp.filePath("rec.json")));
        // Consent accepted, but no reading: cli.usage.unknown, nothing started, the code is shown.
        allow = true;
        QCOMPARE(dlg.pressSend(), QString("cli.usage.unknown"));
        QCOMPARE(asked, 2);
        QVERIFY(dlg.statusText().startsWith("cli.usage.unknown"));
        QVERIFY(!QFileInfo::exists(tmp.filePath("rec.json")));
        // Weekly 100: stop (MG-3907: the stop moved from 79% to 100%; the preview names it).
        dlg.enterReading(10, 100);
        QVERIFY(dlg.readingText().contains("entered") && dlg.readingText().contains("stop at 100% weekly"));
        QCOMPARE(dlg.pressSend(), QString("cli.usage.weekly_stop"));
        // Five-hour at the limit: pause.
        dlg.enterReading(95, 20);
        QCOMPARE(dlg.pressSend(), QString("cli.usage.five_hour_pause"));
        QVERIFY(!QFileInfo::exists(tmp.filePath("rec.json")));
        QCOMPARE(route.programStarts(), 0);
        // Valid reading: the send runs once.
        dlg.enterReading(40, 30);
        QCOMPARE(dlg.pressSend(), QString("allow"));
        QVERIFY(dlg.outcome() && dlg.outcome()->started);
        QCOMPARE(route.programStarts(), 1);
        QVERIFY(dlg.readingText().contains("No usage reading"));  // invalid after the send
        QCOMPARE(dlg.pressSend(), QString("cli.busy"));          // one send per preview, never resent
        QCOMPARE(route.programStarts(), 1);
        // The program received exactly the user text shown (CR LF kept on stdin).
        const Json rec = readJson(tmp.filePath("rec.json"));
        QCOMPARE(QString::fromStdString(rec["stdin_sha256"].asString()),
                 QString(QCryptographicHash::hash(QByteArray::fromStdString(user), QCryptographicHash::Sha256).toHex()));
        QCOMPARE(dlg.outcome()->callRecord["outbound_sha256"].asString(), p.value().outboundSha256);
    }
    // MG-3662: no fresh reading at Send -> Claude Code's usage report is read first; a failed reading refuses with its
    // code and starts nothing; a valid one is used (source shown) and the send runs once.
    void sendReadsUsageAutomatically() {
        QTemporaryDir tmp;
        CliStudioRoute route(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        QVERIFY(route.choose(true).ok());
        auto m = route.state().settings;
        m.model = "claude-opus-5-5";
        QVERIFY(route.setSettings(m).ok());
        CliProgram bad = fakeProgramFor(tmp.filePath("rec.json"));
        bad.extraEnv["FAKE_CLAUDE_USAGE_FIXTURE"] = fixture("usage_malformed.txt").toStdString();
        route.setProgram(bad);
        auto p = route.prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        CliSendPreviewDialog dlg(route, p.value(), nullptr, [](const QString&) { return true; });
        dlg.setSynchronous(true);
        QCOMPARE(dlg.pressSend(), QString("cli.usage.reader_failed"));
        QVERIFY(dlg.statusText().startsWith("cli.usage.reader_failed"));
        QCOMPARE(route.programStarts(), 0);
        CliProgram good = fakeProgramFor(tmp.filePath("rec.json"));
        good.extraEnv["FAKE_CLAUDE_USAGE_FIXTURE"] = fixture("usage_ok.txt").toStdString();
        route.setProgram(good);
        QCOMPARE(dlg.pressSend(), QString("allow"));
        QCOMPARE(route.programStarts(), 1);
        QFile log(route.usageLogFile());
        QVERIFY(log.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(log.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts).size(), 2);
    }
    void proofRunCallsLeftAndPersonalCap() {
        QTemporaryDir tmp;
        CliStudioRoute route(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        QVERIFY(route.choose(true).ok());
        {
            auto m = route.state().settings;
            m.model = "claude-opus-5-5";  // entered by the person; the product holds no model id
            QVERIFY(route.setSettings(m).ok());
        }
        route.setProgram(fakeProgramFor(tmp.filePath("rec.json")));
        auto s = route.state().settings;
        s.proofRun = ProofRun::D;
        s.personalCallCap = 2;
        QVERIFY(route.setSettings(s).ok());
        auto p = route.prepare("proj-1", tmp.filePath("project"), "create", "", "a song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        CliSendPreviewDialog dlg(route, p.value(), nullptr, [](const QString&) { return true; });
        QVERIFY(dlg.callsLeftText().contains("Calls left under your cap: 2"));
        QVERIFY(dlg.callsLeftText().contains("Proof D sends left: 4"));
    }
    void settingsSectionOptInAndAnnounced() {
        QTemporaryDir tmp;
        auto route = std::make_shared<CliStudioRoute>(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        int finds = 0;
        CliRouteSettingsPanel panel(route, [&](const QString&) -> std::optional<CliProgram> {
            ++finds;
            return fakeProgramFor(tmp.filePath("rec.json"));
        });
        QVERIFY(!panel.chosenBox()->isChecked());  // never on by default
        {  // MG-3907: the fixed weekly stop row reads 100%; no label names the old 79%
            bool hundred = false, old = false;
            for (const QLabel* l : panel.findChildren<QLabel*>()) {
                hundred = hundred || l->text() == QStringLiteral("100% (fixed)");
                old = old || l->text().contains(QStringLiteral("79%"));
            }
            QVERIFY(hundred && !old);
        }
        QCOMPARE(finds, 0);                        // nothing looked for until the person asks
        panel.chosenBox()->setChecked(true);
        QVERIFY(route->state().chosen);
        QCOMPARE(finds, 1);
        QVERIFY(panel.announcementText().contains("Claude Code (subscription) 0.0.0-fake"));
        // Missing program: the not-connected text.
        CliRouteSettingsPanel missing(route, [](const QString&) -> std::optional<CliProgram> { return std::nullopt; });
        missing.findProgram();
        QVERIFY(missing.statusText().contains("No AI connected. Connect Claude Code or choose local generation"));
        // Status line.
        ConnectionStatusIndicator ind({});
        ind.announceCliRoute("0.0.0-fake (Claude Code fake)", "claude-opus-5-5");
        QVERIFY2(ind.text().contains("Claude Code (subscription) 0.0.0-fake"), qPrintable(ind.text()));
        // The AI settings page shows the section only when given the route.
        AiSettingsDeps deps;
        deps.settingsFile = tmp.filePath("providers.ini");
        deps.detectOnOpen = false;
        deps.store = std::make_shared<MemoryStore>();
        deps.cliRoute = route;
        AiSettingsPage page(deps);
        QVERIFY(page.cliPanel());
        AiSettingsDeps plain;
        plain.settingsFile = tmp.filePath("providers.ini");
        plain.detectOnOpen = false;
        plain.store = std::make_shared<MemoryStore>();
        AiSettingsPage without(plain);
        QVERIFY(!without.cliPanel());
    }
};

MG_QTEST_MAIN(test_cli_send_preview, TestCliSendPreview)
#include "test_cli_send_preview.moc"
