// MG-1209: auth preflight of the Claude Code CLI backend. Every run starts the fake claude (never the real Claude Code);
// results are mocks. Planted values are dummies and must never appear in any output.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>

#include "claude_cli_test_util.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/qt/claude_cli.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using namespace mg::test::cli;

namespace {

const char* const kNamed[] = {"ANTHROPIC_API_KEY",         "ANTHROPIC_AUTH_TOKEN",      "ANTHROPIC_BASE_URL",
                              "ANTHROPIC_BEDROCK_BASE_URL", "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL",
                              "CLAUDE_CODE_OAUTH_TOKEN",   "CLAUDE_CODE_USE_BEDROCK",   "CLAUDE_CODE_USE_VERTEX",
                              "CLAUDE_CODE_USE_FOUNDRY",   "AWS_BEARER_TOKEN_BEDROCK"};

ClaudeCliConfig fakeConfig(const QString& record, std::function<EnvMap()> env = cleanEnvironment) {
    ClaudeCliConfig c;
    c.program = fakeProgram();
    c.programPrefixArgs = {fakeName()};
    c.timeoutMs = 20000;
    c.idleTimeoutMs = 10000;
    c.environmentSource = std::move(env);
    c.cliVersion = "0.0.0-fake (Claude Code fake)";
    c.extraEnv = {{"FAKE_CLAUDE_RECORD", record.toStdString()},
                  {"FAKE_CLAUDE_FIXTURE", fixture("two_lines.jsonl").toStdString()},
                  {"FAKE_CLAUDE_MODE", "replay"}};
    return c;
}

CliInvocation inv() {
    CliInvocation i;
    i.model = "claude-opus-5-5";
    i.support.helpNotAsked = true;  // MG-4116: the command line alone is under test
    return i;
}

}  // namespace

class TestClaudeCliPreflight : public QObject {
    Q_OBJECT
private slots:
    // ---- US1: refuse when an API-key variable is set ----
    void eachNamedVariableRefusedBeforeStart() {
        for (const char* name : kNamed) {
            QTemporaryDir tmp;
            const QString rec = tmp.filePath("r.json");
            const std::string n = name;
            const CliRunResult r = runClaudeCli(fakeConfig(rec, [n] {
                                                    EnvMap m = cleanEnvironment();
                                                    m[n] = "x-planted-value";
                                                    return m;
                                                }),
                                                inv(), "p");
            QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.api_key_env"));
            QVERIFY(r.failure.kind == FailureKind::PolicyRefused);
            QVERIFY2(r.failure.message.find(name) != std::string::npos, name);
            QVERIFY(r.failure.message.find("x-planted") == std::string::npos);
            QVERIFY(r.preflightLog.find("x-planted") == std::string::npos);
            QVERIFY(!r.started);
            QVERIFY(r.cellFolder.isEmpty());
            QVERIFY2(!QFileInfo::exists(rec), "the fake must not have been started");
            QVERIFY(r.authMode.empty());
        }
    }
    void patternCaseAndLowercaseRefused() {
        QVERIFY(isApiKeyVariable("ANTHROPIC_CUSTOM_KEY"));
        QVERIFY(isApiKeyVariable("anthropic_other_token"));
        QVERIFY(isApiKeyVariable("anthropic_api_key"));
        QVERIFY(!isApiKeyVariable("ANTHROPIC_LOG"));
        QVERIFY(!isApiKeyVariable("MY_TOOL_KEYBOARD"));
        QVERIFY(!isApiKeyVariable("OPENAI_API_KEY"));  // filtered by MG-1206, not an auth route of Claude Code
        QTemporaryDir tmp;
        const CliRunResult r = runClaudeCli(fakeConfig(tmp.filePath("r.json"), [] {
                                                EnvMap m = cleanEnvironment();
                                                m["ANTHROPIC_CUSTOM_KEY"] = "x-planted-value";
                                                return m;
                                            }),
                                            inv(), "p");
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.api_key_env"));
        QVERIFY(!r.started);
    }
    void severalNamedSortedAndEmptyValueCounts() {
        EnvMap parent = {{"PATH", "x"}, {"CLAUDE_CODE_USE_VERTEX", ""}, {"ANTHROPIC_API_KEY", ""}};
        EnvMap extra = {{"anthropic_auth_token", "x-planted-value"}, {"ANTHROPIC_API_KEY", "x-planted-value"}};
        const CliPreflight p = cliAuthPreflight(parent, extra, "v", "h");
        QVERIFY(!p.ok);
        const std::vector<std::string> want = {"ANTHROPIC_API_KEY", "anthropic_auth_token", "CLAUDE_CODE_USE_VERTEX"};
        QVERIFY(p.offending == want);
        QVERIFY(p.failure.message.find("ANTHROPIC_API_KEY, anthropic_auth_token, CLAUDE_CODE_USE_VERTEX") != std::string::npos);
        QVERIFY(p.failure.message.find("x-planted") == std::string::npos);
        QVERIFY(p.logLine.find("x-planted") == std::string::npos);
    }
    void callerExtraVariableRefusedToo() {
        QTemporaryDir tmp;
        const QString rec = tmp.filePath("r.json");
        ClaudeCliConfig c = fakeConfig(rec);
        c.extraEnv["ANTHROPIC_API_KEY"] = "x-planted-value";
        const CliRunResult r = runClaudeCli(c, inv(), "p");
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.api_key_env"));
        QVERIFY(!r.started && !QFileInfo::exists(rec));
    }

    // ---- US2: log the auth mode and identity when clean ----
    void cleanEnvironmentPassesAndLogs() {
        QTemporaryDir tmp;
        const QString rec = tmp.filePath("r.json");
        const CliRunResult r = runClaudeCli(fakeConfig(rec), inv(), "p");
        QVERIFY2(r.failure.kind == FailureKind::None, r.failure.code.c_str());
        QVERIFY(r.started);
        QCOMPARE(QString::fromStdString(r.authMode), QString(kCliAuthSubscription));
        QCOMPARE(r.binarySha256.size(), std::size_t(64));
        QCOMPARE(QString::fromStdString(r.binarySha256), QString::fromStdString(cliBinarySha256(fakeProgram())));
        const std::string want = std::string("claude-cli preflight: auth=") + kCliAuthSubscription +
                                 "; cli_version=0.0.0-fake (Claude Code fake); binary_sha256=" + r.binarySha256 + "; api_key_variables=none";
        QCOMPARE(QString::fromStdString(r.preflightLog), QString::fromStdString(want));
    }
    void binaryHashMatchesFileAndUnreadableRefused() {
        QTemporaryDir tmp;
        const QString f = tmp.filePath("prog.bin");
        {
            QFile o(f);
            QVERIFY(o.open(QIODevice::WriteOnly));
            o.write("abc");
        }
        const QString abc = QString::fromLatin1(QCryptographicHash::hash("abc", QCryptographicHash::Sha256).toHex());
        QCOMPARE(QString::fromStdString(cliBinarySha256(f)), abc);
        QCOMPARE(QString::fromStdString(cliBinarySha256(f)), abc);  // cached, same answer
        QVERIFY(cliBinarySha256(tmp.filePath("missing.exe")).empty());
        ClaudeCliConfig c = fakeConfig(tmp.filePath("r.json"));
        c.program = tmp.filePath("missing.exe");
        const CliRunResult r = runClaudeCli(c, inv(), "p");
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.binary_unreadable"));
        QVERIFY(!r.started);
    }

    // ---- US3: never touch stored credentials ----
    void sourcesNameNoCredentialLocation() {
        const QString root = QStringLiteral(MG_CLAUDE_CLI_FIXTURES) + "/../../..";
        const QStringList files = {"include/midigenesis/ai/claude_cli.h",     "include/midigenesis/qt/claude_cli.h",
                                   "src/ai/provider/claude_cli_flags.cpp",    "src/ai/provider/claude_cli_args.cpp",
                                   "src/ai/provider/claude_cli_stream.cpp",   "src/ai/provider/claude_cli_preflight.cpp",
                                   "src/qt/claude_cli.cpp",                   "src/qt/claude_cli_provider.cpp"};
        // The forbidden words are assembled so that this test file itself does not name them literally.
        const QStringList forbidden = {QString(".creden") + "tials.json", QString(".claude") + ".json", QString("claude-api") + ".txt",
                                       QString("Cred") + "Read", QString("Sec") + "KeychainFind", QString("lib") + "secret"};
        for (const QString& rel : files) {
            const QByteArray text = readAll(QDir(root).filePath(rel));
            QVERIFY2(!text.isEmpty(), qPrintable(rel));
            for (const QString& w : forbidden) QVERIFY2(!text.contains(w.toUtf8()), qPrintable(rel + ": " + w));
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_claude_cli_preflight, TestClaudeCliPreflight)
#include "test_claude_cli_preflight.moc"
