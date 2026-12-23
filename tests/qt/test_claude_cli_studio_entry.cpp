// MG-3588 T007: the provider factory accepts the Claude Code CLI backend for the studio's own entry point
// (studio_claude_cli) and keeps refusing it everywhere else (factory.cli_entry). Fake claude only; never a model.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include "claude_cli_test_util.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/provider_factory.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using namespace mg::test::cli;

namespace {
ClaudeCodeCliConfig fakeCli(const QString& record) {
    ClaudeCodeCliConfig c;
    c.run.program = fakeProgram();
    c.run.programPrefixArgs = {fakeName()};
    c.run.timeoutMs = 20000;
    c.run.idleTimeoutMs = 10000;
    c.run.environmentSource = cleanEnvironment;
    c.run.extraEnv = {{"FAKE_CLAUDE_RECORD", record.toStdString()}, {"FAKE_CLAUDE_FIXTURE", fixture("success.jsonl").toStdString()}};
    c.model = "claude-opus-5-5";
    c.support.helpNotAsked = true;  // MG-4116: the command line alone is under test
    c.fake = true;
    c.cliVersion = "0.0.0-fake (Claude Code fake)";
    c.consent = [] { return true; };
    return c;
}
}  // namespace

class TestClaudeCliStudioEntry : public QObject {
    Q_OBJECT
private slots:
    void studioEntryBuildsAndSends() {
        QTemporaryDir tmp;
        ProviderFactory f;
        std::vector<ChainRecord> seen;
        f.setObserver([&](const ChainRecord& r) { seen.push_back(r); });
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::StudioClaudeCli;
        o.claudeCli = fakeCli(tmp.filePath("r.json"));
        auto chain = f.build(std::move(o));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().code.c_str());
        QCOMPARE(seen.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(entryPointName(seen[0].entry)), QString("studio_claude_cli"));
        QVERIFY(seen[0].mockAdapter);
        StructuredRequest r;
        r.content = mg::ai::SongContent::noSong();
        r.model = "claude-opus-5-5";
        r.turns = {ChatTurn{"user", "hello", {}, {}}};
        const auto resp = chain.value()->send(r);
        QVERIFY2(resp.ok, resp.failure.code.c_str());
        QVERIFY(resp.isMock);
    }
    void otherStudioEntriesStillRefused() {
        QTemporaryDir tmp;
        ProviderFactory f;
        for (auto e : {ProviderEntryPoint::StudioComposeClaude, ProviderEntryPoint::StudioComposeLocal, ProviderEntryPoint::ComposerSession,
                       ProviderEntryPoint::ProviderStudioCheck, ProviderEntryPoint::StudioCliCritic}) {
            ProviderChainOptions o;
            o.entry = e;
            o.claudeCli = fakeCli(tmp.filePath("r.json"));
            auto c = f.build(std::move(o));
            QVERIFY(!c.ok());
            QCOMPARE(QString::fromStdString(c.error().code), QString("factory.cli_entry"));
        }
        // Nothing was started by a refused build.
        QVERIFY(!QFileInfo::exists(tmp.filePath("r.json")));
    }
    void apiAndLocalBuildsUnchanged() {
        ProviderFactory f;
        ProviderChainOptions local;
        local.entry = ProviderEntryPoint::StudioComposeLocal;
        LlmEndpointConfig lc;
        lc.baseUrl = QStringLiteral("http://127.0.0.1:1234/v1");
        lc.model = QStringLiteral("qwen/qwen3.8-27b");
        local.local = lc;
        auto c = f.build(std::move(local));
        QVERIFY2(c.ok(), c.ok() ? "" : c.error().code.c_str());
        QCOMPARE(c.value()->entry(), ProviderEntryPoint::StudioComposeLocal);
        // The studio CLI entry with an API or local configuration is not a CLI route: it builds as before (the entry
        // only lifts the CLI fence).
        ProviderChainOptions both;
        both.entry = ProviderEntryPoint::StudioClaudeCli;
        auto none = f.build(std::move(both));
        QVERIFY(!none.ok());
        QCOMPARE(QString::fromStdString(none.error().code), QString("factory.adapter_config"));
    }
};

MG_QTEST_GUILESS_MAIN(test_claude_cli_studio_entry, TestClaudeCliStudioEntry)
#include "test_claude_cli_studio_entry.moc"
