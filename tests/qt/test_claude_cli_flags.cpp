// MG-1205: fake claude executable and the help-text flag check of the Claude Code CLI backend. Every run starts the
// fake test program, never the real Claude Code; every report made from it carries mock: true (mocks are never evidence).
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <algorithm>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include "claude_cli_test_util.h"
#include "midigenesis/ai/claude_cli.h"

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
};

MG_QTEST_GUILESS_MAIN(test_claude_cli_flags, TestClaudeCliFlags)
#include "test_claude_cli_flags.moc"
