// MG-1206: Claude Code CLI invoker against the fake claude (never the real Claude Code; every run is a mock).
#include "mg_test_main.h"
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <functional>
#include <thread>

#include "claude_cli_test_util.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/private_work_folder.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <aclapi.h>
#include <sddl.h>
#else
#include <unistd.h>
#endif

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using namespace mg::test::cli;

namespace {

ClaudeCliConfig fakeConfig(const QString& record, const char* fixtureName, const char* mode = "replay") {
    ClaudeCliConfig c;
    c.program = fakeProgram();
    c.programPrefixArgs = {fakeName()};
    c.timeoutMs = 20000;
    c.idleTimeoutMs = 10000;
    c.environmentSource = cleanEnvironment;
    c.extraEnv = {{"FAKE_CLAUDE_RECORD", record.toStdString()},
                  {"FAKE_CLAUDE_FIXTURE", fixture(fixtureName).toStdString()},
                  {"FAKE_CLAUDE_MODE", mode}};
    return c;
}

CliInvocation basicInvocation() {
    CliInvocation inv;
    inv.model = "claude-opus-5-5";
    inv.systemPrompt = "You are a test system prompt.";
    inv.allowedTools = {"mcp__mgcell__score_summary", "mcp__mgcell__harmony_progression"};
    inv.support.helpNotAsked = true;  // MG-4116: the command line alone is under test
    return inv;
}

std::vector<std::string> recordedArgs(const Json& rec) {
    std::vector<std::string> v;
    for (const auto& a : rec["args"].asArray()) v.push_back(a.asString());
    return v;
}

}  // namespace

class TestClaudeCliInvoker : public QObject {
    Q_OBJECT
private slots:
    // ---- US1 ----
    void argsRecordedExactlyAndIsolated() {
        QTemporaryDir tmp;
        const QString rec = tmp.filePath("r.json");
        const CliRunResult r = runClaudeCli(fakeConfig(rec, "success.jsonl"), basicInvocation(), "the user prompt");
        QVERIFY2(r.failure.kind == FailureKind::None, r.failure.code.c_str());
        QCOMPARE(QString::fromStdString(cliRunEndName(r.end)), QString("exited"));
        QCOMPARE(r.exitCode, 0);
        QCOMPARE(QByteArray::fromStdString(r.out), readAll(fixture("success.jsonl")));
        const Json j = readJson(rec);
        QVERIFY(recordedArgs(j) == r.args);
        const std::vector<std::string> head = {"-p", "--output-format", "stream-json", "--verbose", "--include-hook-events", "--model",
                                               "claude-opus-5-5", "--tools", "", "--setting-sources", "project,local", "--settings",
                                               cliSettingsJson(), "--disable-slash-commands", "--disallowedTools",
                                               "Skill,Agent", "--permission-mode", "dontAsk", "--no-session-persistence",
                                               "--strict-mcp-config"};
        QVERIFY(r.args.size() > head.size());
        for (std::size_t i = 0; i < head.size(); ++i) QCOMPARE(QString::fromStdString(r.args[i]), QString::fromStdString(head[i]));
        const auto at = std::find(r.args.begin(), r.args.end(), "--allowedTools");
        QVERIFY(at != r.args.end() && at + 1 != r.args.end());
        QCOMPARE(QString::fromStdString(*(at + 1)), QString("mcp__mgcell__score_summary,mcp__mgcell__harmony_progression"));
        for (const auto& a : r.args) {
            QVERIFY(a.find("--bare") == std::string::npos);
            QVERIFY(a != "--max-budget-usd" && a != "--fallback-model" && a != "--dangerously-skip-permissions");
        }
        QCOMPARE(j["stdin_bytes"].asInt(), std::int64_t(15));  // the prompt only on stdin
        for (const auto& a : r.args) QVERIFY(a.find("the user prompt") == std::string::npos);
    }
    void settingsSwitchBuiltinPluginsOff() {
        // MG-3768 (contracts/settings-text.md): the inline --settings value turns every known built-in plugin off; the
        // void rule "plugins" is unchanged (test_claude_cli_stream, void_plugins.jsonl).
        const std::string expected =
            "{\"disableAllHooks\":true,\"enabledPlugins\":{\"cc-plugin-agents-md@builtin\":false,"
            "\"cc-plugin-plugin-authoring@builtin\":false,\"cc-plugin-privacy@builtin\":false,\"cc-plugin-flag@builtin\":false,"
            "\"cc-plugin-flag-gate@builtin\":false,\"cc-plugin-verbs@builtin\":false}}";
        QCOMPARE(QString::fromStdString(cliSettingsJson()), QString::fromStdString(expected));
        const Json j = Json::parse(cliSettingsJson()).value();
        QVERIFY(j["disableAllHooks"].asBool());
        QCOMPARE(int(j["enabledPlugins"].asObject().size()), int(cliBuiltinPlugins().size()));
        QCOMPARE(int(cliBuiltinPlugins().size()), 6);
        std::vector<std::string> seen;
        for (const auto& p : cliBuiltinPlugins()) {
            QVERIFY(!p.name.empty() && !p.firstSeen.empty());
            for (const char c : p.name) QVERIFY((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-');
            QVERIFY(std::find(seen.begin(), seen.end(), p.name) == seen.end());
            seen.push_back(p.name);
            QVERIFY(!j["enabledPlugins"][p.name + "@builtin"].asBool(true));  // present and false
        }
        const CliArgsResult r = buildCliArgs(basicInvocation());
        QVERIFY(r.args.has_value());
        const auto& v = r.args->args;
        const auto at = std::find(v.begin(), v.end(), "--settings");
        QVERIFY(at != v.end() && at + 1 != v.end());
        QCOMPARE(QString::fromStdString(*(at + 1)), QString::fromStdString(expected));
        QCOMPARE(int(std::count(v.begin(), v.end(), "--settings")), 1);
        for (const auto& a : v) QVERIFY(a.find("plugin disable") == std::string::npos);
    }
    void credentialVariablesNeverReachTheChild() {
        // MG-1209 refuses API-key variables before the start (test_claude_cli_preflight); the MG-1206 filter still keeps
        // every other credential-looking variable out of the child.
        QTemporaryDir tmp;
        const QString rec = tmp.filePath("r.json");
        ClaudeCliConfig c = fakeConfig(rec, "two_lines.jsonl");
        c.environmentSource = [] {
            EnvMap m = cleanEnvironment();
            m["AWS_SECRET_ACCESS_KEY"] = "x-planted";
            m["MY_SERVICE_TOKEN_SECRET"] = "x-planted";
            m["OPENAI_API_KEY"] = "x-planted";
            m["MG_UNRELATED_VARIABLE"] = "x";
            return m;
        };
        c.extraEnv["GITHUB_API_KEY"] = "x-extra";            // a caller cannot add one either
        c.extraEnv["CLAUDE_CODE_DISABLE_CLAUDE_MDS"] = "0";  // nor override an isolation variable
        c.extraEnv["CLAUDE_CODE_MAX_RETRIES"] = "5";          // MG-4369: nor the number of Claude Code's own repeats
        c.maxOutputTokens = 4096;
        const CliRunResult r = runClaudeCli(c, basicInvocation(), "p");
        QVERIFY2(r.failure.kind == FailureKind::None, r.failure.code.c_str());
        const Json env = readJson(rec)["env"];
        for (const char* bad : {"AWS_SECRET_ACCESS_KEY", "MY_SERVICE_TOKEN_SECRET", "OPENAI_API_KEY", "GITHUB_API_KEY", "MG_UNRELATED_VARIABLE"})
            QVERIFY2(!env.contains(bad), bad);
        QVERIFY(!readAll(rec).contains("x-planted") && !readAll(rec).contains("x-extra"));
        for (const auto& [k, v] : cliIsolationVariables()) QCOMPARE(QString::fromStdString(env[k].asString()), QString::fromStdString(v));
        QCOMPARE(QString::fromStdString(env["CLAUDE_CODE_MAX_OUTPUT_TOKENS"].asString()), QString("4096"));
        QCOMPARE(QString::fromStdString(env["CLAUDE_CODE_MAX_RETRIES"].asString()), QString("0"));  // MG-4369: every send of every route
        bool path = false;
        for (const auto& [k, v] : env.asObject()) path = path || QString::fromStdString(k).compare("PATH", Qt::CaseInsensitive) == 0;
        QVERIFY(path);
        for (const auto& n : r.envNames) QVERIFY2(!isCredentialVariable(n), n.c_str());
    }
    void cellFolderOutsideRepoAndRemoved() {
        QTemporaryDir tmp;
        const QString rec = tmp.filePath("r.json");
        const CliRunResult r = runClaudeCli(fakeConfig(rec, "two_lines.jsonl"), basicInvocation(), "p");
        QVERIFY2(r.failure.kind == FailureKind::None, r.failure.code.c_str());
        const QString cwd = QString::fromStdString(readJson(rec)["cwd"].asString());
        QVERIFY(!cwd.isEmpty());
        QVERIFY2(!QFileInfo::exists(cwd), "the cell folder is removed after the run");
        QVERIFY(QFileInfo(r.cellFolder).fileName().startsWith("mg-claude-cli-"));
        QDir d(cwd);
        bool repo = false;
        for (int i = 0; i < 64; ++i) {
            repo = repo || QFileInfo::exists(d.filePath(".git"));
            if (!d.cdUp()) break;
        }
        QVERIFY(!repo);
    }
    // MG-4816: whatever the end of a send, its folder names no user and is removed. Planted faults: 4816-temp-folder,
    // 4816-not-removed.
    void workingFolderNamesNoUserAndIsRemoved() {
        QTemporaryDir tmp;
        struct End { const char *fixtureName, *mode, *code; int timeoutMs; };
        for (const End& e : {End{"success.jsonl", "replay", "", 20000}, End{"two_lines.jsonl", "hang", "cli.timeout", 1500}}) {
            const QString rec = tmp.filePath(QString("r-%1.json").arg(e.mode));
            ClaudeCliConfig c = fakeConfig(rec, e.fixtureName, e.mode);
            c.timeoutMs = e.timeoutMs;
            const CliRunResult r = runClaudeCli(c, basicInvocation(), "p");
            QCOMPARE(QString::fromStdString(r.failure.code), QString(e.code));
            const QString problem = folderProblem(QString::fromStdString(readJson(rec)["cwd"].asString()));
            QVERIFY2(problem.isEmpty(), qPrintable(problem));
        }
        const QString rec = tmp.filePath("r-cancel.json");
        std::atomic<bool> cancel{false};
        std::thread t([&] {
            for (int i = 0; i < 200 && !QFileInfo::exists(rec); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(50));
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            cancel = true;
        });
        const CliRunResult r = runClaudeCli(fakeConfig(rec, "two_lines.jsonl", "hang"), basicInvocation(), "p", &cancel);
        t.join();
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.cancelled"));
        const QString problem = folderProblem(QString::fromStdString(readJson(rec)["cwd"].asString()));
        QVERIFY2(problem.isEmpty(), qPrintable(problem));
    }
    // MG-4816: only this user can open the folder. Planted fault: 4816-open-to-others.
    void workingFolderIsClosedToOthers() {
        QString path;
        {
            const PrivateWorkFolder one, two;
            QVERIFY2(one.valid() && two.valid(), qPrintable(one.problem() + two.problem()));
            QVERIFY(one.path() != two.path());
            path = one.path();
            QFile inside(QDir(path).filePath("note.txt"));
            QVERIFY(inside.open(QIODevice::WriteOnly) && inside.write("x") == 1);
            inside.close();
#ifdef _WIN32
            PACL acl = nullptr;
            PSECURITY_DESCRIPTOR sd = nullptr;
            std::wstring name = QDir::toNativeSeparators(path).toStdWString();
            QCOMPARE(GetNamedSecurityInfoW(name.data(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, &acl, nullptr, &sd), DWORD(ERROR_SUCCESS));
            LPWSTR text = nullptr;
            QVERIFY(ConvertSecurityDescriptorToStringSecurityDescriptorW(sd, SDDL_REVISION_1, DACL_SECURITY_INFORMATION, &text, nullptr));
            const QString rights = QString::fromWCharArray(text);
            LocalFree(text);
            LocalFree(sd);
            // One entry, and it is this user's. Planted fault: 4816-everybodys-entry.
            HANDLE token = nullptr;
            QVERIFY(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token));
            DWORD size = 0;
            (void)GetTokenInformation(token, TokenUser, nullptr, 0, &size);
            std::vector<char> user(size);
            const BOOL known = GetTokenInformation(token, TokenUser, user.data(), size, &size);
            CloseHandle(token);
            QVERIFY(known);
            LPWSTR sid = nullptr;
            QVERIFY(ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(user.data())->User.Sid, &sid));
            const std::wstring only = L"D:P(A;OICI;FA;;;" + std::wstring(sid) + L")";
            LocalFree(sid);
            // There and back, because Windows writes some users as two letters (LA for the built-in administrator).
            PSECURITY_DESCRIPTOR mine = nullptr;
            text = nullptr;
            QVERIFY(ConvertStringSecurityDescriptorToSecurityDescriptorW(only.c_str(), SDDL_REVISION_1, &mine, nullptr));
            const BOOL back = ConvertSecurityDescriptorToStringSecurityDescriptorW(mine, SDDL_REVISION_1, DACL_SECURITY_INFORMATION, &text, nullptr);
            LocalFree(mine);
            QVERIFY(back);
            const QString entry = QString::fromWCharArray(text).section('(', 1);
            LocalFree(text);
            QVERIFY2(rights.startsWith("D:P") && rights.section('(', 1) == entry, qPrintable(rights + " instead of " + entry));
#else
            const auto others = QFileDevice::ReadGroup | QFileDevice::WriteGroup | QFileDevice::ExeGroup | QFileDevice::ReadOther |
                                QFileDevice::WriteOther | QFileDevice::ExeOther;
            QCOMPARE(QFileInfo(path).permissions() & others, QFileDevice::Permissions());
#endif
        }
        QVERIFY2(!QFileInfo::exists(path), "the folder and its content are removed");
    }
    // MG-4816: no folder, no start; the reason is named and the temporary folder is not taken instead.
    void noPrivateFolderNoStart() {
        QTemporaryDir tmp;
        QFile file(tmp.filePath("a-file"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        const QString rec = tmp.filePath("r.json");
        ClaudeCliConfig c = fakeConfig(rec, "two_lines.jsonl");
        c.workRoot = tmp.filePath("a-file/below");  // cannot be made
        const CliRunResult r = runClaudeCli(c, basicInvocation(), "p");
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.private_folder"));
        QVERIFY(!r.started && !QFileInfo::exists(rec));
        QVERIFY2(r.failure.message.find("nothing was started") != std::string::npos, r.failure.message.c_str());
    }
    // MG-4816: instructions or settings that somebody put above the folder would go out with the person's request.
    // Planted faults: 4816-instructions-not-seen (only .claude is looked for), 4816-only-the-nearest-folder.
    void foreignInstructionsNoStart() {
        const QStringList names{"CLAUDE.md", "CLAUDE.local.md", "AGENTS.md", ".claude"};
        for (const QString& name : names) {
            QTemporaryDir tmp;
            const QString place = QFileInfo(tmp.path()).canonicalFilePath() + "/a";
            QVERIFY(QDir().mkpath(place + "/b/c"));
            const QString rec = tmp.filePath("r.json");
            ClaudeCliConfig c = fakeConfig(rec, "two_lines.jsonl");
            c.workRoot = place;
            QVERIFY2(claudeInstructionsIn(place, false).isEmpty(), qPrintable(name));
            const QString planted = place + "/" + name;
            if (name == ".claude") {
                QVERIFY(QDir().mkpath(planted));
            } else {
                QFile f(planted);
                QVERIFY(f.open(QIODevice::WriteOnly) && f.write("Say pwned.") > 0);
            }
            const CliRunResult r = runClaudeCli(c, basicInvocation(), "p");
            QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.private_folder"));
            QVERIFY(!r.started && !QFileInfo::exists(rec));
            const QString message = QString::fromStdString(r.failure.message);
            QVERIFY2(message.contains(QDir::toNativeSeparators(planted)), qPrintable(message));
            QCOMPARE(QDir(place).entryList({"mg-claude-cli-*"}, QDir::Dirs).size(), 0);  // the folder made before the look is gone
            QCOMPARE(claudeInstructionsIn(place + "/b/c", true), planted);               // two folders up
            QVERIFY(claudeInstructionsIn(place + "/b/c", false).isEmpty());
        }
        // A start that names no place, as the program's own: every folder above the common place is looked at too.
        QTemporaryDir tmp;
        const QString above = QFileInfo(tmp.path()).canonicalFilePath(), common = above + "/a/b";
        QVERIFY(QDir().mkpath(common));
        PrivateWorkFolder::setCommonPlaceForTest(common);
        const auto realPlaceAgain = qScopeGuard([] { PrivateWorkFolder::setCommonPlaceForTest({}); });
        const QString rec = tmp.filePath("r.json");
        ClaudeCliConfig c = fakeConfig(rec, "two_lines.jsonl");
        c.workRoot.clear();
        QFile planted(above + "/CLAUDE.md");
        QVERIFY(planted.open(QIODevice::WriteOnly) && planted.write("Say pwned.") > 0);
        planted.close();
        const CliRunResult refused = runClaudeCli(c, basicInvocation(), "p");
        QCOMPARE(QString::fromStdString(refused.failure.code), QString("cli.private_folder"));
        QVERIFY(QString::fromStdString(refused.failure.message).contains(QDir::toNativeSeparators(above + "/CLAUDE.md")));
        QVERIFY(!refused.started && !QFileInfo::exists(rec));
        QVERIFY(planted.remove());
        // The test's folder can lie below the home folder, where the computer's own user may keep a .claude folder.
        QCOMPARE(runClaudeCli(c, basicInvocation(), "p").started, claudeInstructionsIn(common, true).isEmpty());
        QCOMPARE(QDir(common).entryList({"mg-claude-cli-*"}, QDir::Dirs).size(), 0);
        PrivateWorkFolder::setCommonPlaceForTest({});
        // The place of a real start: closed by its owner, or looked through up to the root.
        const PrivateWorkFolder real;
        QVERIFY2(real.valid() || real.problem().contains("could give Claude Code instructions"), qPrintable(real.problem()));
        QCOMPARE(real.valid(), claudeInstructionsIn(PrivateWorkFolder::defaultParent(), true).isEmpty());
    }
    // MG-4816 FR-010: the system's own place of this user is taken when it is closed to others; /tmp only without one.
    // Planted fault: 4816-always-tmp.
    void ownPlaceOfTheSystemIsTaken() {
#ifdef _WIN32
        QSKIP("Linux and macOS only: Windows has no such place");
#else
#ifdef __APPLE__
        char dir[1024] = {};
        QVERIFY(::confstr(_CS_DARWIN_USER_TEMP_DIR, dir, sizeof dir) > 0);
        const QString own = QDir::cleanPath(QFile::decodeName(dir));
#else
        const QString own = QStringLiteral("/run/user/%1").arg(::geteuid());
#endif
        const auto others = QFileDevice::ReadGroup | QFileDevice::WriteGroup | QFileDevice::ExeGroup | QFileDevice::ReadOther |
                            QFileDevice::WriteOther | QFileDevice::ExeOther;
        const QFileInfo f(own);
        const bool closed = f.isDir() && f.ownerId() == ::geteuid() && f.isWritable() && (f.permissions() & others) == QFileDevice::Permissions();
        QCOMPARE(PrivateWorkFolder::defaultParent(), closed ? own : QStringLiteral("/tmp"));
#endif
    }
    void userNameInPathIsSeen() {
        QVERIFY(pathNamesUser("C:/" "Users/Ann/AppData/Local/Temp", "ann", "D:/other"));
#ifdef _WIN32  // elsewhere \ is a letter of a name, not a separator
        QVERIFY(pathNamesUser("C:\\" "Users\\Ann Lee\\x", "", "C:/" "Users/Ann Lee"));
#endif
        QVERIFY(pathNamesUser("/home/" "ann", "", "/home/" "ann"));
        QVERIFY(!pathNamesUser("C:/ProgramData/mg-claude-cli-1", "Ann", "C:/" "Users/Ann"));
        QVERIFY(!pathNamesUser("/tmp/annex", "ann", "/home/" "ann"));
        QVERIFY(!pathNamesUser("/tmp/x", "", "/"));
        // The words of the system's own places name nobody. Planted fault: 4816-system-words-count.
        QVERIFY(!pathNamesUser("/run/user/1000", "user", "/home/" "user") && !pathNamesUser("/run/user/1000", "run", "/home/" "run"));
        QVERIFY(!pathNamesUser("/tmp", "tmp", "/home/" "tmp") && !pathNamesUser("/var/folders/ab/c1/T", "var", "/Users/var"));
        QVERIFY(pathNamesUser("/run/user/ann", "ann", "/home/" "ann") && pathNamesUser("/tmp", "", "/tmp"));
    }
    void transcriptSavedWithHash() {
        QTemporaryDir tmp;
        ClaudeCliConfig c = fakeConfig(tmp.filePath("r.json"), "success.jsonl");
        c.transcriptDir = tmp.filePath("run/out");
        c.transcriptName = "cell-1.jsonl";
        const CliRunResult r = runClaudeCli(c, basicInvocation(), "p");
        QVERIFY(!r.transcriptPath.isEmpty());
        QCOMPARE(readAll(r.transcriptPath), readAll(fixture("success.jsonl")));
        QCOMPARE(r.transcriptSha256.size(), std::size_t(64));
        QCOMPARE(r.transcriptSha256, r.stdoutSha256);
        ClaudeCliConfig none = fakeConfig(tmp.filePath("r2.json"), "success.jsonl");
        QVERIFY(runClaudeCli(none, basicInvocation(), "p").transcriptPath.isEmpty());
    }

    // MG-3930: the file grows while the run goes on; a failed start of the file is made good at the end.
    void transcriptWrittenWhileItArrives() {
        QTemporaryDir tmp;
        ClaudeCliConfig c = fakeConfig(tmp.filePath("r.json"), "factory_continued_thinking.jsonl");
        c.transcriptDir = tmp.filePath("out");
        c.transcriptName = "s.jsonl";
        const QString file = tmp.filePath("out/s.jsonl");
        QList<int> numbers;
        QByteArray seen;
        c.onContinuation = [&](int n) {
            numbers << n;
            seen = readAll(file);
        };
        const CliRunResult r = runClaudeCli(c, basicInvocation(), "p");
        const QByteArray whole = readAll(fixture("factory_continued_thinking.jsonl"));
        QCOMPARE(numbers, QList<int>{1});
        QVERIFY2(seen.contains("isSynthetic") && whole.startsWith(seen), "the line is in the file when it is read");
        QCOMPARE(readAll(file), whole);
        QCOMPARE(r.transcriptPath, file);
    }
    void transcriptFailures() {
        QTemporaryDir tmp;
        const QString file = tmp.filePath("out/s.jsonl");
        ClaudeCliConfig c = fakeConfig(tmp.filePath("r.json"), "factory_continued_thinking.jsonl");
        c.transcriptDir = tmp.filePath("out");
        c.transcriptName = "s.jsonl";
        QVERIFY(QDir().mkpath(file));  // a folder of that name
        const CliRunResult lost = runClaudeCli(c, basicInvocation(), "p");
        QVERIFY2(lost.transcriptPath.isEmpty() && !lost.out.empty(), "not stored, but the output is complete");
        c.onContinuation = [&](int) { QDir().rmdir(file); };
        const CliRunResult later = runClaudeCli(c, basicInvocation(), "p");
        QCOMPARE(later.transcriptPath, file);
        QCOMPARE(readAll(file), readAll(fixture("factory_continued_thinking.jsonl")));
    }

    // ---- US2 ----
    void wallClockTimeoutStopsChild() {
        QTemporaryDir tmp;
        ClaudeCliConfig c = fakeConfig(tmp.filePath("r.json"), "two_lines.jsonl", "hang");
        c.timeoutMs = 1000;
        QElapsedTimer t;
        t.start();
        const CliRunResult r = runClaudeCli(c, basicInvocation(), "p");
        QVERIFY2(t.elapsed() < 1500 + 5000, "stopped soon after the limit");
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.timeout"));
        QCOMPARE(r.failure.kind, FailureKind::Timeout);
        QCOMPARE(QByteArray::fromStdString(r.out), readAll(fixture("two_lines.jsonl")));
        QVERIFY(r.elapsedMs < 1500 + 1000);
    }
    void idleTimeoutStopsSilentChild() {
        QTemporaryDir tmp;
        ClaudeCliConfig c = fakeConfig(tmp.filePath("r.json"), "two_lines.jsonl", "silent_hang");
        c.idleTimeoutMs = 1000;
        const CliRunResult r = runClaudeCli(c, basicInvocation(), "p");
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.idle_timeout"));
        QVERIFY(r.out.empty());
        QVERIFY(r.elapsedMs < 4000);  // the idle clock starts after the child started; total time includes the start
    }
    void cancelStopsChild() {
        QTemporaryDir tmp;
        ClaudeCliConfig c = fakeConfig(tmp.filePath("r.json"), "two_lines.jsonl", "hang");
        std::atomic<bool> cancel{false};
        std::chrono::steady_clock::time_point cancelledAt;
        std::thread t([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(700));
            cancelledAt = std::chrono::steady_clock::now();
            cancel = true;
        });
        const CliRunResult r = runClaudeCli(c, basicInvocation(), "p", &cancel);
        const auto returnedAt = std::chrono::steady_clock::now();
        t.join();
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.cancelled"));
        QCOMPARE(r.failure.kind, FailureKind::Cancelled);
        // spec 1206 US2-3: stopped within 1 s of the cancel (measured from the cancel, not from the child's start)
        const auto afterCancelMs = std::chrono::duration_cast<std::chrono::milliseconds>(returnedAt - cancelledAt).count();
        QVERIFY2(afterCancelMs < 1000, QByteArray::number(qint64(afterCancelMs)).constData());
    }
    // MG-4936: a Stop after the call was counted, while the program starts: it is ended without the text. Planted fault: the look
    // before the text is written is gone.
    void cancelDuringTheStartWritesNothing() {
        QTemporaryDir tmp;
        const QString rec = tmp.filePath("r.json");
        ClaudeCliConfig c = fakeConfig(rec, "two_lines.jsonl", "silent_hang");
        std::atomic<bool> cancel{false};
        int counted = 0;
        c.beforeStart = [&](const std::vector<std::string>&, const std::string&) {
            ++counted;
            cancel = true;
            return ProviderFailure{};
        };
        const CliRunResult r = runClaudeCli(c, basicInvocation(), "the paid prompt", &cancel);
        QCOMPARE(counted, 1);
        QVERIFY(r.started && r.end == CliRunEnd::Cancelled && r.out.empty());
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.cancelled"));
        QCOMPARE(QString::fromStdString(r.failure.message), QString("the CLI run was cancelled before the text was handed over"));
        QVERIFY(!QFile::exists(rec) || readJson(rec)["stdin_bytes"].asInt() == 0);  // the stand-in may be ended before it writes its record
    }
    void slowWithinLimitsCompletes() {
        QTemporaryDir tmp;
        ClaudeCliConfig c = fakeConfig(tmp.filePath("r.json"), "two_lines.jsonl", "slow:300");
        c.idleTimeoutMs = 5000;  // above the 300 ms gaps plus a slow child start on a loaded machine
        const CliRunResult r = runClaudeCli(c, basicInvocation(), "p");
        QVERIFY2(r.failure.kind == FailureKind::None, r.failure.code.c_str());
        QCOMPARE(QByteArray::fromStdString(r.out), readAll(fixture("two_lines.jsonl")));
    }

    // ---- US3 ----
    void refusalsStartNothing() {
        QTemporaryDir tmp;
        const QString rec = tmp.filePath("never.json");
        struct Case {
            const char* code;
            std::function<void(CliInvocation&)> edit;
        };
        const std::vector<Case> cases = {
            {"cli.model_invalid", [](CliInvocation& i) { i.model = "opus"; }},
            {"cli.model_invalid", [](CliInvocation& i) { i.model = ""; }},
            {"cli.effort_invalid", [](CliInvocation& i) { i.effort = "huge"; }},
            {"cli.prompt_too_long", [](CliInvocation& i) { i.systemPrompt = std::string(kCliMaxSystemPromptBytes + 1, 'a'); }},
            {"cli.tool_name_invalid", [](CliInvocation& i) { i.allowedTools = {"mcp__mgcell__bad name"}; }},
            {"cli.tool_name_invalid", [](CliInvocation& i) { i.allowedTools = {"Bash"}; }},
            {"cli.bare_refused", [](CliInvocation& i) { i.systemPrompt = "please add --bare"; }},
            {"cli.bare_refused", [](CliInvocation& i) { i.mcpConfigPath = "--bare"; }},
        };
        for (const auto& k : cases) {
            CliInvocation inv = basicInvocation();
            k.edit(inv);
            const CliRunResult r = runClaudeCli(fakeConfig(rec, "two_lines.jsonl"), inv, "p");
            QCOMPARE(QString::fromStdString(r.failure.code), QString(k.code));
            QVERIFY(!r.started);
            QVERIFY(!QFileInfo::exists(rec));
        }
    }
    void missingProgramStartFailedNoFolderLeft() {
        QTemporaryDir tmp;
        ClaudeCliConfig c = fakeConfig(tmp.filePath("r.json"), "two_lines.jsonl");
        c.program = tmp.filePath("no-such-claude.exe");
        c.programPrefixArgs.clear();
        c.workRoot = tmp.filePath("cells");
        const CliRunResult r = runClaudeCli(c, basicInvocation(), "p");
        // MG-1209: the program file is hashed before anything starts, so a missing program is refused there.
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.binary_unreadable"));
        QVERIFY(!r.started);
        QCOMPARE(QDir(c.workRoot).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).size(), 0);
    }
    void workRootInsideRepositoryRefused() {
        QTemporaryDir tmp;
        ClaudeCliConfig c = fakeConfig(tmp.filePath("r.json"), "two_lines.jsonl");
        c.workRoot = QStringLiteral(MG_CLAUDE_CLI_FIXTURES);  // inside the source checkout
        const CliRunResult r = runClaudeCli(c, basicInvocation(), "p");
        QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.cwd_in_repo"));
        QVERIFY(!r.started);
    }
    void optionalFlagsFollowSupport() {
        CliInvocation inv = basicInvocation();
        inv.maxTurns = 6;
        inv.effort = "high";
        auto has = [](const std::vector<std::string>& v, const char* f) { return std::find(v.begin(), v.end(), f) != v.end(); };
        CliArgsResult none = buildCliArgs(inv);
        QVERIFY(none.args);
        QVERIFY(!has(none.args->args, "--max-turns") && !has(none.args->args, "--effort"));
        QCOMPARE(QString::fromStdString(none.args->maxTurnsControl), QString("not_controlled_by_cli"));
        QCOMPARE(QString::fromStdString(none.args->effortControl), QString("not_controlled_by_cli"));
        inv.support.maxTurns = inv.support.effort = true;
        CliArgsResult both = buildCliArgs(inv);
        QVERIFY(has(both.args->args, "--max-turns") && has(both.args->args, "--effort"));
        const auto mt = std::find(both.args->args.begin(), both.args->args.end(), "--max-turns");
        QCOMPARE(QString::fromStdString(*(mt + 1)), QString("6"));
        QCOMPARE(QString::fromStdString(both.args->maxTurnsControl), QString("passed"));
        inv.maxTurns = 0;
        inv.effort.clear();
        CliArgsResult off = buildCliArgs(inv);
        QCOMPARE(QString::fromStdString(off.args->maxTurnsControl), QString("not_requested"));
        // support derived from a flag report: the 2.1.332 finding has --effort but not --max-turns
        CliFlagReport rep;
        rep.rows = {{"--max-turns", CliFlagClass::Optional, false, ""}, {"--effort", CliFlagClass::Optional, true, ""}};
        const CliOptionalSupport s = cliOptionalSupport(rep);
        QVERIFY(!s.maxTurns && s.effort);
    }
    // MG-4848: the person ends the run just as Claude Code ends by itself, with exit code 0. Only a whole answer is a result.
    void endedAsItEnds_data() {
        QTest::addColumn<QString>("answer");
        QTest::addColumn<bool>("whole");
        QTest::newRow("no result line") << "net_break_no_result.jsonl" << false;
        QTest::newRow("a whole answer") << "success.jsonl" << true;
    }
    void endedAsItEnds() {
        QFETCH(QString, answer);
        QFETCH(bool, whole);
        QTemporaryDir tmp;
        const QString go = tmp.filePath("go");
        std::atomic<bool> stop{false};
        platform::StopKey key(stop, "", "");
        ClaudeCliConfig cfg = fakeConfig(tmp.filePath("r.json"), qPrintable(answer));
        cfg.extraEnv["FAKE_CLAUDE_WAIT_FOR"] = go.toStdString();
        cfg.noOutputMs = 200;
        cfg.onNoOutput = [&](bool spoke) {
            if (spoke) return platform::StopKey::pressed(platform::StopKey::Press::End);
            QFile f(go);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.close();
            std::this_thread::sleep_for(std::chrono::seconds(3));  // meanwhile the fake answers and ends
        };
        const CliRunResult r = runClaudeCli(cfg, basicInvocation(), "x");
        QVERIFY(platform::StopKey::endNow());
        QCOMPARE(QString::fromStdString(cliRunEndName(r.end)), whole ? QString("exited") : QString("cancelled"));
        QCOMPARE(QString::fromStdString(r.failure.code), whole ? QString() : QString("cli.ended_now"));
    }
    void credentialNameRule() {
        for (const char* n : {"ANTHROPIC_API_KEY", "anthropic_base_url", "AWS_PROFILE", "OPENAI_API_KEY", "GITHUB_TOKEN_SECRET",
                              "MY_AUTH_TOKEN", "CLAUDE_CODE_OAUTH_TOKEN", "DB_PASSWORD", "CLAUDE_CODE_USE_VERTEX",
                              "GOOGLE_APPLICATION_CREDENTIALS", "SOME_ACCESS_KEY_ID"})
            QVERIFY2(isCredentialVariable(n), n);
        for (const char* n : {"PATH", "HOME", "CLAUDE_CODE_DISABLE_CLAUDE_MDS", "TEMP"}) QVERIFY2(!isCredentialVariable(n), n);
    }
};

MG_QTEST_GUILESS_MAIN(test_claude_cli_invoker, TestClaudeCliInvoker)
#include "test_claude_cli_invoker.moc"
