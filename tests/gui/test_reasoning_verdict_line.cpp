// MG-3943 reasoning-setting verdict line (offscreen). The line under "Last status check" shows the core's verdict of the
// last call's own audit record (honoured | ignored | unknown; none reads "not audited", never a pass) with its reasons in
// words; all 15 combinations of setting and report follow the core; a provider studio check against a 127.0.0.1 mock
// replaces the "no call yet" line with its own record's line. Fake token only; nothing else is contacted.
#include "mg_test_main.h"
#include <QLabel>
#include <QTemporaryDir>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "mainwindow.h"
#include "midigenesis/ai/audit.h"
#include "provider_studio.h"
#include "reasoning_verdict_text.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;

namespace {
ai::AuditRecord record(const std::string& sent, bool reported, std::int64_t tokens) {
    ai::AuditRecord r;
    r.effortSent = sent;
    r.usage.reasoningReported = reported;
    r.usage.reasoningTokens = tokens;
    r.effortAccepted = ai::reasoningVerdict(sent, r.usage);
    r.model = "planted-model";
    r.requestId = "req-planted";
    r.stopReasonRaw = "PLANTED PROMPT TEXT";
    return r;
}
QString wordOf(const QString& line) {
    const QString prefix = "Reasoning setting: ";
    if (!line.startsWith(prefix)) return {};
    const QString rest = line.mid(prefix.size());
    return rest.left(rest.indexOf(". "));
}
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
QByteArray localReply() {
    return R"({"id":"c","object":"chat.completion","model":"test-model","choices":[{"index":0,"message":{"role":"assistant","content":"OK"},"finish_reason":"stop"}],"usage":{"prompt_tokens":3,"completion_tokens":1,"total_tokens":4}})";
}
}  // namespace

class TestReasoningVerdictLine : public QObject {
    Q_OBJECT
private slots:
    void wordingsMatchTheScenarios() {
        QCOMPARE(reasoningVerdictLine(record("off", true, 0)),
                 QString("Reasoning setting: honoured. Thinking was off and the local server reported 0 reasoning tokens."));
        QCOMPARE(reasoningVerdictLine(record("off", true, 812)),
                 QString("Reasoning setting: ignored. Thinking was off, but the local server reported 812 reasoning tokens."));
        QCOMPARE(reasoningVerdictLine(record("high", true, 512)),
                 QString("Reasoning setting: honoured. Reasoning was high and the local server reported 512 reasoning tokens."));
        QCOMPARE(reasoningVerdictLine(record("medium", false, 0)),
                 QString("Reasoning setting: unknown. Reasoning was medium, and the local server did not report how many "
                         "reasoning tokens it used."));
        QCOMPARE(reasoningVerdictLine(record("off", false, 0)),
                 QString("Reasoning setting: unknown. Thinking was off, and the local server did not report how many "
                         "reasoning tokens it used."));
        QCOMPARE(reasoningVerdictLine(record("low", true, 0)),
                 QString("Reasoning setting: unknown. Reasoning was low and the local server reported 0 reasoning tokens, "
                         "which does not show whether the setting was followed."));
    }

    void noVerdictIsNotAudited() {
        for (bool reported : {false, true}) {
            const QString line = reasoningVerdictLine(record("", reported, 40));
            QCOMPARE(line, QString("Reasoning setting: not audited. This call handed no reasoning setting to a local server."));
            QVERIFY(!line.contains("honoured"));
        }
        QCOMPARE(noCallYetLine(), QString("Reasoning setting: not audited. No call has been made from this window yet."));
        QVERIFY(!noCallYetLine().contains("honoured"));
    }

    void fifteenCombinationsFollowTheCore() {
        int n = 0;
        for (const char* sent : {"", "off", "low", "medium", "high"}) {
            for (int report = 0; report < 3; ++report) {
                const bool reported = report > 0;
                const std::int64_t tokens = report == 2 ? 300 : 0;
                const ai::AuditRecord r = record(sent, reported, tokens);
                const QString line = reasoningVerdictLine(r);
                const QString expected = r.effortAccepted.empty() ? QString("not audited") : QString::fromStdString(r.effortAccepted);
                QCOMPARE(wordOf(line), expected);
                if (r.effortAccepted != "honoured") QVERIFY2(!line.contains("honoured"), qPrintable(line));
                QVERIFY(!line.contains("PLANTED"));
                QVERIFY(!line.contains("req-planted"));
                ++n;
            }
        }
        QCOMPARE(n, 15);
    }

    void verdictWithoutBreakdown() {
        ai::AuditRecord r;
        r.effortSent = "off";
        r.effortAccepted = "honoured";  // read back from a saved file: the breakdown flag is not kept
        QCOMPARE(reasoningVerdictLine(r),
                 QString("Reasoning setting: honoured. Thinking was off; the record does not say what the local server reported."));
        r.effortSent = "high";
        r.effortAccepted = "ignored";
        QCOMPARE(reasoningVerdictLine(r),
                 QString("Reasoning setting: ignored. Reasoning was high; the record does not say what the local server reported."));
    }

    void checkSetsTheLine() {
        QTemporaryDir d;
        MockHttpServer srv;
        srv.body = localReply();
        MainWindow w(opts(d));
        w.models()->setNetworkMode(qt::NetworkMode::LocalOnly);
        w.models()->setProvider(qt::ProviderChoice::LocalCompatible);
        QVERIFY(w.models()->setProviderModel("test-model"));
        w.models()->setProviderEndpoint(QString("http://127.0.0.1:%1/v1").arg(srv.port()));
        auto* ps = w.providerStudio();
        ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        ps->setMode(ProviderStudio::Mode::Local);
        auto* label = ps->findChild<QLabel*>("providerReasoningVerdict");
        QVERIFY(label);
        // A label's own text is what is read out; what the label is for is its description (exposeLabelText).
        QCOMPARE(label->accessibleName(), QString());
        QCOMPARE(label->accessibleDescription(), QString("Reasoning setting verdict"));
        QCOMPARE(label->text(), noCallYetLine());
        QCOMPARE(srv.connections, 0);  // showing the line contacts nothing
        QCOMPARE(ps->checkStatus(), ProviderStudio::Outcome::Done);
        QCOMPARE(srv.connections, 1);
        QCOMPARE(ps->reasoningVerdictText(),
                 QString("Reasoning setting: not audited. This call handed no reasoning setting to a local server."));
        QCOMPARE(label->text(), ps->reasoningVerdictText());
    }
};

MG_QTEST_MAIN(test_reasoning_verdict_line, TestReasoningVerdictLine)
#include "test_reasoning_verdict_line.moc"
