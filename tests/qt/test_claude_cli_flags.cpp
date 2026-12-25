// MG-1205: fake claude executable and the help-text flag check of the Claude Code CLI backend. Every run starts the
// fake test program, never the real Claude Code; every report made from it carries mock: true (mocks are never evidence).
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <algorithm>
#include <map>
#include <set>
#include <QDir>
#include <QDirIterator>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtTest>

#include "claude_cli_test_util.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/cli_studio_route.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::test::cli;

namespace {

QString fakeHelp() {
    const FakeRun r = runFake({"--help"}, QProcessEnvironment::systemEnvironment(), {});
    return QString::fromUtf8(r.out);
}

// Removes every whole-token occurrence of `flag` (replaced by a neutral word) from a help text.
std::string withoutFlag(std::string text, const std::string& flag) {
    std::size_t pos = 0;
    while ((pos = text.find(flag, pos)) != std::string::npos) {
        const bool left = pos == 0 || text[pos - 1] == ' ' || text[pos - 1] == ',' || text[pos - 1] == '\n';
        const std::size_t end = pos + flag.size();
        const bool right = end >= text.size() || std::string(" ,=<[\r\n").find(text[end]) != std::string::npos;
        if (left && right) text.replace(pos, flag.size(), "removed");
        else pos = end;
    }
    return text;
}

int requiredCount() {
    int n = 0;
    for (const auto& f : cliBackendFlags()) n += f.cls == CliFlagClass::Required ? 1 : 0;
    return n;
}

// MG-4116 FR-006: the flags of a built command line ("-p" read as --print) against a flag table, both ways: every flag on
// the line is a required or optional row, and every required and optional row is on the line.
bool tableMatchesLine(const std::vector<CliFlag>& table, const std::vector<std::string>& args) {
    std::set<std::string> onLine, inTable;
    for (const auto& a : args)
        if (a.size() > 1 && a[0] == '-') onLine.insert(a == "-p" ? std::string("--print") : a);
    for (const auto& f : table)
        if (f.cls != CliFlagClass::Forbidden) inTable.insert(f.name);
    return onLine == inTable;
}

CliInvocation fullestInvocation() {
    CliInvocation inv;
    inv.model = "claude-opus-5-5";
    inv.systemPrompt = "system";
    inv.maxTurns = 3;
    inv.effort = "high";
    inv.allowedTools = {"mcp__midigenesis__score_summary"};
    inv.mcpConfigPath = "mcp.json";
    inv.support.maxTurns = inv.support.effort = true;
    inv.support.helpNotAsked = true;
    return inv;
}

// MG-4116: how often each source file holds `call`, a call or a declaration (comments left out). Folders are relative to `root`.
std::map<QString, int> placesOf(const QString& root, const QStringList& folders, const QString& call) {
    const QRegularExpression re(call);
    std::map<QString, int> found;
    for (const QString& folder : folders) {
        QDirIterator it(QDir(root).filePath(folder), {"*.cpp", "*.h"}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            int n = 0;
            for (const QByteArray& line : readAll(path).split('\n')) {
                const qsizetype comment = line.indexOf("//");
                const QString code = QString::fromUtf8(comment < 0 ? line : line.left(comment));
                for (auto m = re.globalMatch(code); m.hasNext(); m.next()) ++n;
            }
            if (n) found[QDir(root).relativeFilePath(path)] = n;
        }
    }
    return found;
}
QString shown(const std::map<QString, int>& places) {
    QStringList l;
    for (const auto& [file, n] : places) l << QStringLiteral("%1 x%2").arg(file).arg(n);
    return l.join(QStringLiteral(", "));
}
constexpr const char* kQtProgramStart = R"(\bQProcess\s+\w+\s*;|make_unique<QProcess>|\bnew QProcess\b|QProcess::(startDetached|execute)\b)";

}  // namespace

class TestClaudeCliFlags : public QObject {
    Q_OBJECT
private slots:
    // ---- US1: fake claude ----
    void fakeReplaysFixtureByteForByte() {
        for (const char* name : {"success.jsonl", "two_lines.jsonl"}) {
            auto env = QProcessEnvironment::systemEnvironment();
            env.insert("FAKE_CLAUDE_FIXTURE", fixture(name));
            const FakeRun r = runFake({"-p", "--output-format", "stream-json"}, env, "prompt");
            QVERIFY(r.finished);
            QCOMPARE(r.exitCode, 0);
            QCOMPARE(r.out, readAll(fixture(name)));
        }
    }
    void fakeRecordsArgsCwdEnvAndStdin() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString rec = tmp.filePath("record.json");
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("FAKE_CLAUDE_RECORD", rec);
        env.insert("FAKE_CLAUDE_FIXTURE", fixture("two_lines.jsonl"));
        env.insert("MG_TEST_PLAIN_VALUE", "visible");
        env.insert("MG_TEST_API_KEY", "must-not-appear");
        const QStringList args{"-p", "--model", "claude-opus-5-5", "--tools", ""};
        const FakeRun r = runFake(args, env, "hello prompt");
        QVERIFY(r.finished);
        const Json j = readJson(rec);
        QCOMPARE(QString::fromStdString(j["schema"].asString()), QString("mg.fake_claude.record/1"));
        QCOMPARE(j["args"].size(), std::size_t(5));
        for (int i = 0; i < args.size(); ++i) QCOMPARE(QString::fromStdString(j["args"].asArray()[static_cast<std::size_t>(i)].asString()), args[i]);
        QCOMPARE(j["stdin_bytes"].asInt(), std::int64_t(12));
        QVERIFY(!j["cwd"].asString().empty());
        QCOMPARE(QString::fromStdString(j["env"]["MG_TEST_PLAIN_VALUE"].asString()), QString("visible"));
        QCOMPARE(QString::fromStdString(j["env"]["MG_TEST_API_KEY"].asString()), QString("[redacted]"));
        QVERIFY(!readAll(rec).contains("must-not-appear"));
    }
    void fakeExitCodeMode() {
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("FAKE_CLAUDE_FIXTURE", fixture("two_lines.jsonl"));
        env.insert("FAKE_CLAUDE_MODE", "exit:7");
        const FakeRun r = runFake({"-p"}, env, {});
        QVERIFY(r.finished);
        QCOMPARE(r.exitCode, 7);
        QCOMPARE(r.out, readAll(fixture("two_lines.jsonl")));
    }
    void fakeSlowMode() {
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("FAKE_CLAUDE_FIXTURE", fixture("two_lines.jsonl"));
        env.insert("FAKE_CLAUDE_MODE", "slow:150");
        QElapsedTimer t;
        t.start();
        const FakeRun r = runFake({"-p"}, env, {});
        QVERIFY(r.finished);
        QVERIFY2(t.elapsed() >= 300, "two lines at 150 ms each");
        QCOMPARE(r.out, readAll(fixture("two_lines.jsonl")));
    }
    void fakeHangModesWaitAndLeaveRecord() {
        QTemporaryDir tmp;
        const QString rec = tmp.filePath("hang.json");
        for (const char* mode : {"hang", "silent_hang"}) {
            auto env = QProcessEnvironment::systemEnvironment();
            env.insert("FAKE_CLAUDE_FIXTURE", fixture("two_lines.jsonl"));
            env.insert("FAKE_CLAUDE_MODE", mode);
            env.insert("FAKE_CLAUDE_RECORD", rec);
            QFile::remove(rec);
            const FakeRun r = runFake({"-p"}, env, {}, 1500);
            QVERIFY2(!r.finished, mode);  // killed by the helper after the wait
            QVERIFY(QFile::exists(rec));
            if (QByteArray(mode) == "hang") QCOMPARE(r.out, readAll(fixture("two_lines.jsonl")));
            else QVERIFY(r.out.isEmpty());
        }
    }
    void fakeMissingFixtureExits3() {
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("FAKE_CLAUDE_FIXTURE", fixture("does_not_exist.jsonl"));
        const FakeRun r = runFake({"-p"}, env, {});
        QVERIFY(r.finished);
        QCOMPARE(r.exitCode, 3);
        QVERIFY(r.err.contains("fixture not found"));
    }
    void fakeHelpAndVersionWriteNoRecord() {
        QTemporaryDir tmp;
        const QString rec = tmp.filePath("none.json");
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("FAKE_CLAUDE_RECORD", rec);
        const FakeRun v = runFake({"--version"}, env, {});
        QCOMPARE(QString::fromUtf8(v.out).trimmed(), QString("0.0.0-fake (Claude Code fake)"));
        const FakeRun h = runFake({"--help"}, env, {});
        QVERIFY(h.out.contains("--no-session-persistence"));
        QVERIFY(!QFile::exists(rec));
    }
    // MG-4369 T021 (FR-004, US2 scenario 1): the studio's --version and --help get the child environment of a send:
    // CLAUDE_CODE_MAX_RETRIES=0 even when the person's own environment and the test seam give another value, and no
    // credential-named variable.
    void questionsGetTheSendEnvironment() {
        QTemporaryDir tmp;
        const QString asked = tmp.filePath("asked.txt");
        mg::qt::CliProgram prog;
        prog.program = fakeProgram();
        prog.prefixArgs = {fakeName()};
        prog.fake = true;
        prog.cliVersion = "0.0.0-fake (Claude Code fake)";
        prog.environmentSource = [] {
            mg::ai::EnvMap e = cleanEnvironment();
            e["CLAUDE_CODE_MAX_RETRIES"] = "7";  // the person's own value: never passed
            e["MG_TEST_API_KEY"] = "planted";
            return e;
        };
        prog.extraEnv = {{"FAKE_CLAUDE_QUESTION_ENV", asked.toStdString()}, {"CLAUDE_CODE_MAX_RETRIES", "5"}, {"MG_TEST_API_KEY", "planted"}};
        prog.helpProbed = true;
        prog.support.programSha256 = std::string(64, '0');  // planted: the file changed, so the version and the help are asked
        (void)mg::qt::CliStudioRoute::confirmProgram(prog, false);
        const QStringList lines = QString::fromUtf8(readAll(asked)).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        QVERIFY2(lines.contains(QStringLiteral("--version 0 credentials=0")), qPrintable(lines.join(" | ")));
        QVERIFY2(lines.contains(QStringLiteral("--help 0 credentials=0")), qPrintable(lines.join(" | ")));
        for (const QString& l : lines) QVERIFY2(l.endsWith(QStringLiteral(" 0 credentials=0")), qPrintable(l));
    }

    // ---- US2: flag check ----
    void fakeHelpPassesWithMock() {
        const CliFlagReport rep = checkCliHelp(fakeHelp().toStdString(), true, "0.0.0-fake (Claude Code fake)");
        QVERIFY(rep.ok);
        QCOMPARE(requiredCount(), 16);
        int present = 0;
        for (const auto& r : rep.rows) present += (r.cls == CliFlagClass::Required && r.present) ? 1 : 0;
        QCOMPARE(present, 16);
        const Json j = flagReportJson(rep);
        QCOMPARE(QString::fromStdString(j["schema"].asString()), QString("mg.claude_cli.flag_report/1"));
        QVERIFY(j["mock"].asBool());
        QVERIFY(j["ok"].asBool());
        QCOMPARE(j["missing_required"].size(), std::size_t(0));
    }
    void eachMissingRequiredFlagFails() {
        const std::string help = fakeHelp().toStdString();
        for (const auto& f : cliBackendFlags()) {
            if (f.cls != CliFlagClass::Required) continue;
            std::string text = withoutFlag(help, f.name);
            if (f.name == "--print") text = withoutFlag(text, "-p");
            const CliFlagReport rep = checkCliHelp(text, true);
            QVERIFY2(!rep.ok, f.name.c_str());
            QCOMPARE(rep.missingRequired.size(), std::size_t(1));
            QCOMPARE(QString::fromStdString(rep.missingRequired[0]), QString::fromStdString(f.name));
        }
    }
    void helpWithoutMaxTurnsPasses() {
        // Like Claude Code 2.1.332 (2026-12-11 capture): every required flag, no --max-turns.
        const std::string text = withoutFlag(fakeHelp().toStdString(), "--max-turns");
        const CliFlagReport rep = checkCliHelp(text, true);
        QVERIFY(rep.ok);
        QVERIFY(!rep.mayPass("--max-turns"));
        QVERIFY(rep.mayPass("--effort"));
    }
    void bareIsForbiddenAndNeverChangesResult() {
        const std::string help = fakeHelp().toStdString();
        QVERIFY(cliHelpListsFlag(help, "--bare"));
        const CliFlagReport with = checkCliHelp(help, true);
        const CliFlagReport without = checkCliHelp(withoutFlag(help, "--bare"), true);
        QVERIFY(with.ok && without.ok);
        QVERIFY(!with.mayPass("--bare"));
        bool listed = false;
        for (const auto& r : with.rows)
            if (r.flag == "--bare") listed = r.present && r.cls == CliFlagClass::Forbidden;
        QVERIFY(listed);
    }
    void emptyHelpFailsAll() {
        const CliFlagReport rep = checkCliHelp("", false);
        QVERIFY(!rep.ok);
        QCOMPARE(rep.missingRequired.size(), std::size_t(16));
        QVERIFY(!flagReportJson(rep)["mock"].asBool());
    }
    void crlfEqualsLf() {
        std::string lf = fakeHelp().toStdString();
        lf.erase(std::remove(lf.begin(), lf.end(), '\r'), lf.end());
        std::string crlf;
        for (char c : lf) {
            if (c == '\n') crlf += '\r';
            crlf += c;
        }
        QCOMPARE(flagReportJson(checkCliHelp(lf, true)).dump(), flagReportJson(checkCliHelp(crlf, true)).dump());
    }
    void wholeTokenOnly() {
        QVERIFY(!cliHelpListsFlag("  --max-turns-foo <n>  something\n", "--max-turns"));
        QVERIFY(!cliHelpListsFlag("  Limits the max turns of a session\n", "--max-turns"));
        QVERIFY(!cliHelpListsFlag("  ---max-turns\n", "--max-turns"));
        QVERIFY(cliHelpListsFlag("  --max-turns <n>  cap\n", "--max-turns"));
        QVERIFY(cliHelpListsFlag("  --allowedTools, --allowed-tools <tools...>\n", "--allowedTools"));
        QVERIFY(cliHelpListsFlag("  --effort=high\n", "--effort"));
        QVERIFY(cliHelpListsFlag("  -p, --print  print\n", "-p"));
        QVERIFY(!cliHelpListsFlag("  --permission-mode <mode>\n", "-p"));
    }

    // ---- US3: optional flags ----
    void mayPassFollowsReport() {
        const std::string text = withoutFlag(fakeHelp().toStdString(), "--max-turns");
        const CliFlagReport rep = checkCliHelp(text, true);
        std::vector<std::string> passable;
        for (const auto& f : cliBackendFlags())
            if (f.cls == CliFlagClass::Optional && rep.mayPass(f.name)) passable.push_back(f.name);
        QCOMPARE(passable.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(passable[0]), QString("--effort"));
        QVERIFY(!rep.mayPass("--bare"));
        QVERIFY(!rep.mayPass("--not-in-table"));
    }

    // ---- MG-4116 ----
    // FR-001/FR-003/FR-004: the refusal of a call from the help report.
    void flagsRefusalFollowsTheReport() {
        CliOptionalSupport full = cliOptionalSupport(checkCliHelp(fakeHelp().toStdString(), true));
        QVERIFY(full.helpRead && full.missingRequired.empty());
        QVERIFY(!cliFlagsRefusal(full, true));
        QVERIFY(!cliFlagsRefusal(full, false));
        // one every-call flag missing: named
        CliOptionalSupport one = cliOptionalSupport(checkCliHelp(withoutFlag(fakeHelp().toStdString(), "--no-session-persistence"), true));
        auto r1 = cliFlagsRefusal(one, false);
        QVERIFY(r1);
        QCOMPARE(QString::fromStdString(r1->code), QString("cli.flags_missing"));
        QVERIFY2(QString::fromStdString(r1->message).contains("does not list --no-session-persistence, which this call needs"),
                 r1->message.c_str());
        // two missing: in table order
        std::string two = withoutFlag(withoutFlag(fakeHelp().toStdString(), "--setting-sources"), "--verbose");
        auto r2 = cliFlagsRefusal(cliOptionalSupport(checkCliHelp(two, true)), false);
        QVERIFY(r2 && QString::fromStdString(r2->message).contains("--verbose, --setting-sources"));
        // US2: a tool-only flag counts only for a call with tools
        CliOptionalSupport tools = cliOptionalSupport(checkCliHelp(withoutFlag(fakeHelp().toStdString(), "--allowedTools"), true));
        QVERIFY(cliFlagsRefusal(tools, true));
        QVERIFY(!cliFlagsRefusal(tools, false));
        // no help read (lead ruling 2026-12-23): every needed flag is named as not confirmed, tool flags only with tools
        CliOptionalSupport none;
        none.helpProblem = "ended with code 3";
        auto r3 = cliFlagsRefusal(none, false);
        QVERIFY(r3);
        const QString m3 = QString::fromStdString(r3->message);
        QVERIFY2(m3.contains("could not be read twice (ended with code 3)") && m3.contains("--no-session-persistence") &&
                     m3.contains("could not be confirmed") && !m3.contains("--allowedTools"),
                 qPrintable(m3));
        QVERIFY(QString::fromStdString(cliFlagsRefusal(none, true)->message).contains("--allowedTools"));
    }
    // FR-008: the builder's last check, only with a help report.
    void builderRefusesAMissingFlag() {
        CliInvocation inv;
        inv.model = "claude-opus-5-5";
        inv.support = cliOptionalSupport(checkCliHelp(withoutFlag(fakeHelp().toStdString(), "--no-session-persistence"), true));
        const CliArgsResult r = buildCliArgs(inv);
        QVERIFY(!r.args);
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.flags_missing"));
        // No report: a caller that forgot the check is refused, the flags named; one that says openly that it asked for no
        // help (mg_real_run without --cli-help) gets its line.
        inv.support = CliOptionalSupport{};
        const CliArgsResult forgotten = buildCliArgs(inv);
        QVERIFY(!forgotten.args);
        QCOMPARE(QString::fromStdString(forgotten.failure.code), QString("cli.flags_missing"));
        QVERIFY(QString::fromStdString(forgotten.failure.message).contains("--no-session-persistence"));
        inv.support.helpNotAsked = true;
        QVERIFY(buildCliArgs(inv).args);
        // US2: a help without --allowedTools builds a call without tools and refuses one with tools
        inv.support = cliOptionalSupport(checkCliHelp(withoutFlag(fakeHelp().toStdString(), "--allowedTools"), true));
        QVERIFY(buildCliArgs(inv).args);
        inv.allowedTools = {"mcp__midigenesis__score_summary"};
        QVERIFY(!buildCliArgs(inv).args);
        // a help without --system-prompt: refused only when there is a system prompt
        inv.allowedTools.clear();
        inv.support = cliOptionalSupport(checkCliHelp(withoutFlag(fakeHelp().toStdString(), "--system-prompt"), true));
        QVERIFY(buildCliArgs(inv).args);
        inv.systemPrompt = "system";
        QVERIFY(!buildCliArgs(inv).args);
    }
    // The last look before the start: a report made from another program file starts nothing.
    void reportOfAnotherFileStartsNothing() {
        QTemporaryDir tmp;
        const QString rec = tmp.filePath("rec.json");
        mg::qt::ClaudeCliConfig c;
        c.program = fakeProgram();
        c.programPrefixArgs = {fakeName()};
        c.timeoutMs = 20000;
        c.environmentSource = cleanEnvironment;
        c.extraEnv = {{"FAKE_CLAUDE_RECORD", rec.toStdString()}, {"FAKE_CLAUDE_FIXTURE", fixture("success.jsonl").toStdString()}};
        CliInvocation inv;
        inv.model = "claude-opus-5-5";
        inv.support = cliOptionalSupport(checkCliHelp(fakeHelp().toStdString(), true));
        for (const std::string& sha : {std::string(), std::string(64, '0')}) {
            inv.support.programSha256 = sha;
            const mg::qt::CliRunResult r = mg::qt::runClaudeCli(c, inv, "hello");
            QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.flags_missing"));
            QVERIFY2(QString::fromStdString(r.failure.message).contains("--no-session-persistence"), r.failure.message.c_str());
            QVERIFY(!r.started && !QFile::exists(rec));
        }
        inv.support.programSha256 = mg::qt::cliBinarySha256(c.program);
        const mg::qt::CliRunResult ok = mg::qt::runClaudeCli(c, inv, "hello");
        QVERIFY2(ok.started, ok.failure.message.c_str());
    }
    // Every place that starts Claude Code, or makes something that starts it, and the check it makes. A new place turns this
    // red: add it here only together with its check (CliStudioRoute::confirmProgram or qt::makeCheckedFactoryCliRoute).
    void everyPlaceThatStartsClaudeCodeIsKnown() {
        const QString root = QDir::cleanPath(QStringLiteral(MG_CLAUDE_CLI_FIXTURES) + "/../../..");
        const QStringList product = {"src", "include"}, all = {"src", "include", "tests/tools"};
        using Places = std::map<QString, int>;
        struct Row {
            const char* what;
            QString call;
            QStringList where;
            Places expected;
        };
        const std::vector<Row> rows = {
            {"programs started through Qt", QString::fromLatin1(kQtProgramStart), all,
             {{"src/qt/claude_cli.cpp", 1},        // runClaudeCli, every send: buildCliArgs refuses without a report, and the
                                                   // report must be of this program file
              {"src/qt/cli_studio_route.cpp", 2},  // --version and --help (the check itself); `-p /usage` (checkUsageReportArgs)
              {"tests/tools/cli_bridge/cli_tool_loop.cpp", 1},  // tool loops of mg_real_run: the flags of its --cli-help file
              {"src/qt/self_detach.cpp", 1}, {"src/qt/worker.cpp", 1},  // our own programs, never Claude Code
              {"tests/tools/cli_bridge/bridge_fake_cli.cpp", 1}, {"tests/tools/studio_baseline.cpp", 1},
              {"tests/tools/workspace_fault_fixture.cpp", 1},  // starts itself for a run with nothing read before (MG-4303)
              {"tests/tools/workspace_scale_bench.cpp", 1}}},
            {"callers of runClaudeCli", R"(\brunClaudeCli\()", all,
             {{"src/qt/claude_cli.cpp", 1}, {"include/midigenesis/qt/claude_cli.h", 1}, {"src/qt/claude_cli_provider.cpp", 1}}},
            {"makers of a Claude Code sender", R"(\bClaudeCodeCliConfig\s+\w+\s*;)", {"src", "tests/tools"},
             {{"src/qt/cli_studio_route.cpp", 1}, {"src/qt/factory_cli_route.cpp", 1}, {"tests/tools/real_validation.cpp", 1}}},
            {"the check itself", R"(\bconfirmProgram\()", product,
             {{"include/midigenesis/qt/cli_studio_route.h", 1},
              {"src/qt/cli_studio_route.cpp", 3},      // its body, prepare and send
              {"src/qt/factory_cli_route.cpp", 1}}},   // factoryProgramRefusal
            {"the factory's check", R"(\bfactoryProgramRefusal\()", product,
             {{"include/midigenesis/qt/factory_cli_route.h", 1},
              {"src/qt/factory_cli_route.cpp", 3},     // its body, the making of a route and every song
              {"src/gui/factory_ask_view.cpp", 1}}},   // before a plan
            {"the factory's checked route", R"(\bmakeCheckedFactoryCliRoute\()", product,
             {{"include/midigenesis/qt/factory_cli_route.h", 1}, {"src/qt/factory_cli_route.cpp", 1},
              {"src/cli_ws/factory_host.cpp", 1},      // midigenesis_ws factory run, rerun and interleave
              {"src/gui/studio_shell.cpp", 1},         // the Run page
              {"src/gui/factory_ask_view.cpp", 1}}},   // the Ask view
            {"the unchecked route", R"(\bmakeFactoryCliRoute\()", product,
             {{"include/midigenesis/qt/factory_cli_route.h", 1}, {"src/qt/factory_cli_route.cpp", 2}}},
            {"callers that ask for no help", R"(\bhelpNotAsked\s*=\s*true)", all, {{"src/ai/factory/factory_run.cpp", 1},  // MG-4574: the plan makes the command line without starting the program; a send whose line differs is refused
                                                                                      {"tests/tools/real_validation.cpp", 1}}},
        };
        for (const Row& row : rows) {
            const Places found = placesOf(root, row.where, row.call);
            QVERIFY2(found == row.expected, qPrintable(QStringLiteral("%1\n found:    %2\n expected: %3")
                                                           .arg(QString::fromLatin1(row.what), shown(found), shown(row.expected))));
        }
        // The search sees a new place, and not one in a comment.
        QTemporaryDir tmp;
        QVERIFY(QDir(tmp.path()).mkpath("src/gui"));
        QFile f(tmp.filePath("src/gui/new_page.cpp"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("// QProcess old;\nvoid go() {\n    QProcess p;\n    p.start(\"claude\", {\"-p\"});\n}\n");
        f.close();
        QCOMPARE(shown(placesOf(tmp.path(), {"src"}, QString::fromLatin1(kQtProgramStart))), QString("src/gui/new_page.cpp x1"));
    }
    // FR-006 / SC-003: the fullest line and the table agree both ways; a table with one row removed does not.
    void fullestLineMatchesTheTable() {
        const CliArgsResult r = buildCliArgs(fullestInvocation());
        QVERIFY(r.args);
        QVERIFY(tableMatchesLine(cliBackendFlags(), r.args->args));
        std::vector<CliFlag> planted = cliBackendFlags();
        planted.erase(std::find_if(planted.begin(), planted.end(), [](const CliFlag& f) { return f.name == "--strict-mcp-config"; }));
        QVERIFY(!tableMatchesLine(planted, r.args->args));
        std::vector<std::string> shortLine = r.args->args;  // and a line without a table flag fails the other way
        shortLine.erase(std::find(shortLine.begin(), shortLine.end(), "--verbose"));
        QVERIFY(!tableMatchesLine(cliBackendFlags(), shortLine));
    }
};

MG_QTEST_GUILESS_MAIN(test_claude_cli_flags, TestClaudeCliFlags)
#include "test_claude_cli_flags.moc"
