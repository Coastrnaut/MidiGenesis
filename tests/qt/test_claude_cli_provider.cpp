// MG-1208: the Claude Code CLI model provider through the provider factory, against the fake claude only (every
// response and record is a mock, never evidence).
#include "mg_test_main.h"
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>
#include <memory>

#include "claude_cli_test_util.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/provider_factory.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using namespace mg::test::cli;

namespace {

ClaudeCodeCliConfig fakeCli(const QString& record, const char* fixtureName = "success.jsonl", bool consent = true) {
    ClaudeCodeCliConfig c;
    c.run.program = fakeProgram();
    c.run.programPrefixArgs = {fakeName()};
    c.run.timeoutMs = 20000;
    c.run.idleTimeoutMs = 10000;
    c.run.environmentSource = cleanEnvironment;
    c.run.extraEnv = {{"FAKE_CLAUDE_RECORD", record.toStdString()},
                      {"FAKE_CLAUDE_FIXTURE", fixture(fixtureName).toStdString()},
                      {"FAKE_CLAUDE_MODE", "replay"}};
    c.model = "claude-opus-5-5";
    c.support.helpNotAsked = true;  // MG-4116: the command line alone is under test
    c.maxTurns = 4;
    c.fake = true;
    c.authMode = "subscription (no API-key variables set)";
    c.cliVersion = "0.0.0-fake (Claude Code fake)";
    if (consent) c.consent = [] { return true; };
    return c;
}

StructuredRequest single(const std::string& text = "write a plan") {
    StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.model = "claude-opus-5-5";
    r.system = "You are a test system prompt.";
    r.turns = {ChatTurn{"user", text, {}, {}}};
    r.maxTokens = 512;
    return r;
}

ProviderChainOptions cliOptions(ClaudeCodeCliConfig cfg, ProviderEntryPoint entry = ProviderEntryPoint::ExperimentCli) {
    ProviderChainOptions o;
    o.entry = entry;
    o.claudeCli = std::move(cfg);
    return o;
}

}  // namespace

class TestClaudeCliProvider : public QObject {
    Q_OBJECT
private slots:
    // ---- US1 ----
    void singleTurnThroughFactory() {
        QTemporaryDir tmp;
        ProviderFactory f;
        std::vector<ChainRecord> seen;
        f.setObserver([&](const ChainRecord& r) { seen.push_back(r); });
        auto chain = f.build(cliOptions(fakeCli(tmp.filePath("r.json"))));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().code.c_str());
        const std::vector<std::string> layers = {"audit", "validation", "private_gate", "privacy", "budget", "private_check", "adapter"};
        QVERIFY(chain.value()->layers() == layers);
        QCOMPARE(seen.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(entryPointName(seen[0].entry)), QString("experiment_cli"));
        QVERIFY(seen[0].mockAdapter && seen[0].consentRequired);
        QCOMPARE(QString::fromStdString(seen[0].consentSource), QString("embedded"));

        const StructuredResponse resp = chain.value()->send(single("hello stdin"));
        QVERIFY2(resp.ok, resp.failure.code.c_str());
        QCOMPARE(QString::fromStdString(resp.text), QString("Fake plan text for tests."));
        QCOMPARE(resp.providerKind, ProviderKind::Claude);
        QVERIFY(resp.isMock);
        QCOMPARE(resp.usage.inputTokens, std::int64_t(120));

        // the fake saw the user text on stdin only and the turn cap was not passed (the fake help lacks nothing, but
        // support is off by default: not_controlled_by_cli)
        const Json fakeRec = readJson(tmp.filePath("r.json"));
        QCOMPARE(fakeRec["stdin_bytes"].asInt(), std::int64_t(11));
        auto* cli = dynamic_cast<ClaudeCodeCliProvider*>(&chain.value()->adapter());
        QVERIFY(cli);
        const Json rec = cli->lastCellRecord();
        QCOMPARE(QString::fromStdString(rec["schema"].asString()), QString("mg.claude_cli.cell_record/1"));
        QCOMPARE(QString::fromStdString(rec["backend"].asString()), QString("cli"));
        QCOMPARE(QString::fromStdString(rec["arm_backend"].asString()), QString("cli"));
        QVERIFY(rec["mock"].asBool());
        QCOMPARE(QString::fromStdString(rec["cli_version"].asString()), QString("0.0.0-fake (Claude Code fake)"));
        QCOMPARE(QString::fromStdString(rec["auth_mode"].asString()), QString("subscription (no API-key variables set)"));
        QCOMPARE(rec["isolation"]["flags"].size(), std::size_t(10));
        QCOMPARE(rec["isolation"]["variables"].size(), std::size_t(4));
        // MG-4369: beside isolation, the repeats asked for and seen; confirmed only after a real, approved start has shown it
        QCOMPARE(rec["repeats"]["limit_requested"].asInt(-1), std::int64_t(0));
        QVERIFY(rec["repeats"]["limit_confirmed"].isBool() && !rec["repeats"]["limit_confirmed"].asBool(true));
        QCOMPARE(rec["repeats"]["count"].asInt(-1), std::int64_t(0));
        QCOMPARE(rec["argv_sha256"].asString().size(), std::size_t(64));
        QCOMPARE(rec["stdout_sha256"].asString().size(), std::size_t(64));
        QCOMPARE(QString::fromStdString(rec["max_turns_control"].asString()), QString("not_controlled_by_cli"));
        QCOMPARE(rec["attempt"].asInt(), std::int64_t(1));
        QVERIFY(!rec["void"].asBool());
        QCOMPARE(QString::fromStdString(rec["stream"]["backend"].asString()), QString("cli"));
        const std::string dumped = rec.dump();
        QVERIFY(dumped.find("Fake plan text") == std::string::npos);
        QVERIFY(dumped.find("hello stdin") == std::string::npos);
        QVERIFY(dumped.find("test system prompt") == std::string::npos);
    }
    void transcriptHashed() {
        QTemporaryDir tmp;
        ClaudeCodeCliConfig c = fakeCli(tmp.filePath("r.json"));
        c.run.transcriptDir = tmp.filePath("out/run-1");
        c.run.transcriptName = "cell-007.jsonl";
        ClaudeCodeCliProvider p(c);
        QVERIFY(p.send(single()).ok);
        const Json rec = p.lastCellRecord();
        QCOMPARE(QString::fromStdString(rec["transcript_file"].asString()), QString("cell-007.jsonl"));
        QCOMPARE(rec["transcript_sha256"].asString(), rec["stdout_sha256"].asString());
        QCOMPARE(readAll(tmp.filePath("out/run-1/cell-007.jsonl")), readAll(fixture("success.jsonl")));
    }
    void recordFallsBackToPreflightValues() {
        // MG-1209 FR-006: with nothing configured, the record carries the run's preflight auth mode and program hash.
        QTemporaryDir tmp;
        ClaudeCodeCliConfig c = fakeCli(tmp.filePath("r.json"));
        c.authMode.clear();
        c.binarySha256.clear();
        ClaudeCodeCliProvider p(c);
        QVERIFY(p.send(single()).ok);
        const Json rec = p.lastCellRecord();
        QCOMPARE(QString::fromStdString(rec["auth_mode"].asString()), QString("subscription (no API-key variables set)"));
        QCOMPARE(QString::fromStdString(rec["binary_sha256"].asString()), QString::fromStdString(cliBinarySha256(fakeProgram())));
        QCOMPARE(rec["binary_sha256"].asString().size(), std::size_t(64));
    }
    // MG-3020: once Claude Code has run, its request counts as sent, whatever the kind of the failure. The same code can
    // also come before the start (cli.api_key_source), so the fact decides and not the code.
    void afterTheStartARequestCountsAsSent() {
        for (const auto& [name, want] : {std::pair<const char*, const char*>{"max_turns.jsonl", "cli.max_turns"}, {"max_budget.jsonl", "cli.max_budget"},
                                         {"void_tools.jsonl", "cli.isolation_void"}, {"api_key_source.jsonl", "cli.api_key_source"},
                                         {"model_swap.jsonl", "cli.model_swap"}}) {
            QTemporaryDir tmp;
            ClaudeCodeCliProvider p(fakeCli(tmp.filePath("r.json"), name));
            const StructuredResponse r = p.send(single());
            QCOMPARE(QString::fromStdString(r.failure.code), QString(want));
            QVERIFY(p.lastStarted());
            QVERIFY2(!failedBeforeSending(r.failure), want);
        }
        QTemporaryDir tmp;
        ClaudeCodeCliProvider refused(fakeCli(tmp.filePath("r.json"), "success.jsonl", false));
        const StructuredResponse r = refused.send(single());
        QCOMPARE(QString::fromStdString(r.failure.code), QString("consent.required"));
        QVERIFY(failedBeforeSending(r.failure));
        QVERIFY(!QFileInfo::exists(tmp.filePath("r.json")));
    }
    // Every recorded ending of Claude Code: the send's own look at the start and the mark in its failure say the same. A new way to
    // end that forgets the mark fails here. The program's end by a time limit, by its size or by the person is among them.
    void everyEndingAfterTheStartIsMarked() {
        const QStringList endings = QDir(QStringLiteral(MG_CLAUDE_CLI_FIXTURES)).entryList({"*.jsonl"}, QDir::Files);
        QVERIFY(endings.size() > 40);
        int failed = 0;
        for (const QString& name : endings) {
            QTemporaryDir tmp;
            ClaudeCodeCliProvider p(fakeCli(tmp.filePath("r.json"), name.toUtf8().constData()));
            const StructuredResponse r = p.send(single());
            QVERIFY2(p.lastStarted(), qPrintable(name));
            if (r.ok) continue;
            ++failed;
            QVERIFY2(r.failure.requestLeft && !failedBeforeSending(r.failure), qPrintable(name));
        }
        QVERIFY(failed > 15);
        QTemporaryDir tmp;
        ClaudeCodeCliConfig slow = fakeCli(tmp.filePath("slow.json"), "truncated.jsonl");
        slow.run.extraEnv["FAKE_CLAUDE_MODE"] = "hang";
        slow.run.timeoutMs = 1500;
        ClaudeCodeCliProvider late(slow);
        const StructuredResponse t = late.send(single());
        QCOMPARE(QString::fromStdString(t.failure.code), QString("cli.timeout"));
        QVERIFY(t.failure.requestLeft);
        slow.run.timeoutMs = 20000;
        slow.run.extraEnv["FAKE_CLAUDE_RECORD"] = tmp.filePath("stopped.json").toStdString();
        ClaudeCodeCliProvider stopped(slow);
        std::thread person([&] {
            for (int i = 0; i < 400 && !QFileInfo::exists(tmp.filePath("stopped.json")); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(25));
            stopped.cancel();
        });
        const StructuredResponse c = stopped.send(single());
        person.join();
        QCOMPARE(QString::fromStdString(c.failure.code), QString("cli.cancelled"));
        QVERIFY(c.failure.requestLeft);
        // A program that can't be started: nothing left.
        ClaudeCodeCliConfig none = fakeCli(tmp.filePath("none.json"));
        none.run.program = tmp.filePath("no-such-program.exe");
        ClaudeCodeCliProvider absent(none);
        const StructuredResponse n = absent.send(single());
        QVERIFY(!n.ok && !absent.lastStarted() && !n.failure.requestLeft);
        QVERIFY2(failedBeforeSending(n.failure), n.failure.code.c_str());
    }
    void voidCellMarked() {
        QTemporaryDir tmp;
        ClaudeCodeCliProvider p(fakeCli(tmp.filePath("r.json"), "void_tools.jsonl"));
        const StructuredResponse r = p.send(single());
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.isolation_void"));
        QVERIFY(p.lastCellRecord()["void"].asBool());
        QCOMPARE(QString::fromStdString(p.lastCellRecord()["failure_code"].asString()), QString("cli.isolation_void"));
        QVERIFY(r.isMock);
    }

    // MG-4369 FR-009 (B): the stream began, part of a reply came, there is no result line and the program ended by itself
    // with a non-zero exit: a broken connection (cli.network, shape no_result, came_back text). The same stream from a
    // program that ended with 0 keeps today's outcome (cli.uncertain): the shape decides, not a guess.
    // MG-4369 R15 (SC-001): the cell record the studio, the factory and the lanes read names both of Claude Code's own
    // repeats (attempt, error word, status) from a stream with two api_retry lines; the reply itself arrives once.
    void cellRecordNamesTwoRepeats() {
        QTemporaryDir tmp;
        ProviderFactory f;
        auto chain = f.build(cliOptions(fakeCli(tmp.filePath("r.json"), "api_retry_two.jsonl")));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().code.c_str());
        const StructuredResponse resp = chain.value()->send(single());
        QVERIFY2(resp.ok, resp.failure.code.c_str());
        QCOMPARE(QString::fromStdString(resp.text), QString("Fake plan text for tests."));
        auto* cli = dynamic_cast<ClaudeCodeCliProvider*>(&chain.value()->adapter());
        QVERIFY(cli);
        const Json rec = cli->lastCellRecord();
        const Json& rep = rec["repeats"];
        QCOMPARE(rep["count"].asInt(-1), std::int64_t(2));
        QCOMPARE(rep["lines"].size(), std::size_t(2));
        QCOMPARE(rep["lines"].asArray()[0]["attempt"].asInt(), std::int64_t(1));
        QCOMPARE(QString::fromStdString(rep["lines"].asArray()[0]["error"].asString()), QString("unknown"));
        QVERIFY(rep["lines"].asArray()[0]["status"].isNull());
        QCOMPARE(rep["lines"].asArray()[1]["attempt"].asInt(), std::int64_t(2));
        QCOMPARE(QString::fromStdString(rep["lines"].asArray()[1]["error"].asString()), QString("rate_limit"));
        QCOMPARE(rep["lines"].asArray()[1]["status"].asInt(), std::int64_t(429));
        QCOMPARE(rep["limit_requested"].asInt(-1), std::int64_t(0));
        QVERIFY(!rep["limit_confirmed"].asBool(true));
        QCOMPARE(rec["stream"]["repeats"]["count"].asInt(-1), std::int64_t(2));
        // SC-005: a cell record from before the count has no `repeats`: nothing is said about it, neither a number nor "0 times".
        QVERIFY(!cliRepeatsSentence(cliRepeatLinesFromJson(rep)).empty());
        const Json old = Json(JsonObject{{"model", rec["model"]}});
        QVERIFY(cliRepeatLinesFromJson(old["repeats"]).empty());
        QVERIFY(cliRepeatsSentence(cliRepeatLinesFromJson(old["repeats"])).empty());
    }
    void noResultBreakIsNetwork() {
        QTemporaryDir tmp;
        ClaudeCodeCliConfig cfg = fakeCli(tmp.filePath("r.json"), "net_break_no_result.jsonl");
        cfg.run.extraEnv["FAKE_CLAUDE_MODE"] = "exit:1";
        ClaudeCodeCliProvider broke(cfg);
        const StructuredResponse r = broke.send(single());
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.network"));
        QVERIFY(!r.failure.retryable);
        const Json& n = broke.lastCellRecord()["stream"]["network"];
        QCOMPARE(QString::fromStdString(n["shape"].asString()), QString("no_result"));
        QCOMPARE(QString::fromStdString(n["came_back"].asString()), QString("text"));
        ClaudeCodeCliProvider ended(fakeCli(tmp.filePath("r2.json"), "net_break_no_result.jsonl"));
        const StructuredResponse u = ended.send(single());
        QCOMPARE(QString::fromStdString(u.failure.code), QString("cli.uncertain"));
        QVERIFY(ended.lastCellRecord()["stream"]["network"].isNull());
        // research ruling 262: a stream the program itself stopped (here its time limit) keeps that outcome
        ClaudeCodeCliConfig slow = fakeCli(tmp.filePath("r3.json"), "net_break_no_result.jsonl");
        slow.run.extraEnv["FAKE_CLAUDE_MODE"] = "hang";
        slow.run.timeoutMs = 1500;
        ClaudeCodeCliProvider stopped(slow);
        const StructuredResponse t = stopped.send(single());
        QCOMPARE(QString::fromStdString(t.failure.code), QString("cli.timeout"));
        QVERIFY(stopped.lastCellRecord()["stream"]["network"].isNull());
    }

    // ---- US2 ----
    void refusalsStartNothing() {
        QTemporaryDir tmp;
        const QString rec = tmp.filePath("never.json");
        struct Case {
            const char* code;
            std::function<void(StructuredRequest&)> edit;
        };
        const std::vector<Case> cases = {
            {"cli.unsupported_request", [](StructuredRequest& r) { r.turns.push_back(ChatTurn{"assistant", "x", {}, {}}); }},
            {"cli.unsupported_request", [](StructuredRequest& r) { r.tools.push_back(ToolDefinition{"score_summary", "d", Json::object(), true}); }},
            {"cli.unsupported_request", [](StructuredRequest& r) { r.outputSchema = Json::object(); }},
            {"cli.unsupported_request", [](StructuredRequest& r) { r.turns[0].toolResults.push_back(ToolResult{"t", "c", false}); }},
            {"cli.model_invalid", [](StructuredRequest& r) { r.model = "claude-sonnet-5"; }},
        };
        for (const auto& k : cases) {
            ClaudeCodeCliProvider p(fakeCli(rec));
            StructuredRequest req = single();
            k.edit(req);
            QCOMPARE(QString::fromStdString(p.send(req).failure.code), QString(k.code));
            QVERIFY(!QFileInfo::exists(rec));
            QVERIFY(p.lastCellRecord().isNull());
        }
        ClaudeCodeCliProvider noConsent(fakeCli(rec, "success.jsonl", false));
        QCOMPARE(QString::fromStdString(noConsent.send(single()).failure.code), QString("consent.required"));
        ClaudeCodeCliConfig denied = fakeCli(rec);
        denied.consent = [] { return false; };
        QCOMPARE(QString::fromStdString(ClaudeCodeCliProvider(denied).send(single()).failure.code), QString("consent.required"));
        ClaudeCodeCliProvider cancelled(fakeCli(rec));
        cancelled.cancel();
        QCOMPARE(QString::fromStdString(cancelled.send(single()).failure.code), QString("cli.cancelled"));
        QVERIFY(!QFileInfo::exists(rec));
        cancelled.resetCancel();
        QVERIFY(cancelled.send(single()).ok);  // a reset provider runs again; nothing was resent automatically
    }

    // ---- US3 ----
    void otherEntryPointsRefused() {
        QTemporaryDir tmp;
        ProviderFactory f;
        const ProviderEntryPoint others[] = {ProviderEntryPoint::StudioComposeClaude, ProviderEntryPoint::StudioComposeLocal,
                                             ProviderEntryPoint::ComposerSession,     ProviderEntryPoint::ProviderStudioCheck,
                                             ProviderEntryPoint::ModelsConnectionTest, ProviderEntryPoint::SmokeTool,
                                             ProviderEntryPoint::HybridRunTool,       ProviderEntryPoint::PairwiseJudge,
                                             ProviderEntryPoint::StudioCliCritic};
        for (auto e : others) {
            auto c = f.build(cliOptions(fakeCli(tmp.filePath("r.json")), e));
            QVERIFY(!c.ok());
            QCOMPARE(QString::fromStdString(c.error().code), QString("factory.cli_entry"));
        }
        QVERIFY(f.build(cliOptions(fakeCli(tmp.filePath("r.json")), ProviderEntryPoint::Test)).ok());
    }
    void combinedAndApiOnlyOptionsRefused() {
        QTemporaryDir tmp;
        ProviderFactory f;
        ProviderChainOptions both = cliOptions(fakeCli(tmp.filePath("r.json")));
        both.claude = ClaudeConfig{};
        QCOMPARE(QString::fromStdString(f.build(both).error().code), QString("factory.adapter_config"));
        ProviderChainOptions acc = cliOptions(fakeCli(tmp.filePath("r.json")));
        acc.accounts = std::make_shared<AccountPool>();
        QCOMPARE(QString::fromStdString(f.build(acc).error().code), QString("factory.cli_options"));
        ProviderChainOptions pay = cliOptions(fakeCli(tmp.filePath("r.json")));
        pay.payloadApproval = std::make_shared<PayloadApproval>();
        QCOMPARE(QString::fromStdString(f.build(pay).error().code), QString("factory.cli_options"));
        ProviderChainOptions ring = cliOptions(fakeCli(tmp.filePath("r.json")));
        ring.keyRing = std::make_shared<KeyRingSession>(KeyRingLedger{}, [](const KeyRingLedger&) { return okStatus(); });
        QCOMPARE(QString::fromStdString(f.build(ring).error().code), QString("factory.cli_options"));
        QCOMPARE(QString::fromStdString(f.build(cliOptions(fakeCli(tmp.filePath("r.json"), "success.jsonl", false))).error().code),
                 QString("factory.consent_missing"));
    }
    void previewNamesTheLocalProgram() {
        QTemporaryDir tmp;
        ProviderFactory f;
        auto chain = f.build(cliOptions(fakeCli(tmp.filePath("r.json"))));
        QVERIFY(chain.ok());
        const PayloadPreview p = chain.value()->previewPayload(single());
        QVERIFY(p.leavesComputer);
        QVERIFY(p.body.isEmpty() && p.url.isEmpty());
        QCOMPARE(p.provider, QString("claude-code-cli"));
        QCOMPARE(p.model, QString("claude-opus-5-5"));
        QVERIFY(p.destination.contains("Claude Code CLI"));
        QVERIFY(!QFileInfo::exists(tmp.filePath("r.json")));  // a preview starts nothing
    }
};

MG_QTEST_GUILESS_MAIN(test_claude_cli_provider, TestClaudeCliProvider)
#include "test_claude_cli_provider.moc"
