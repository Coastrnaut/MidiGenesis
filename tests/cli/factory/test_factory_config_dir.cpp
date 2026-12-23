// MG-3911 cli.factory_config_dir: CLAUDE_CONFIG_DIR through the real `midigenesis_ws factory` commands over the fake Claude
// Code program (absolute path; every record a mock; no model, no network). The folder is planted with a credentials file
// that must stay unread, unchanged and absent from every output and record. The rules are in core.factory_config_dir.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>
#include <cstdio>
#include <string>

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
const char* const kCanary = "planted-canary-3911-not-a-token";
QString gOutput;  // every program output

QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
void write(const QString& path, const QByteArray& bytes) {
    QDir().mkpath(QFileInfo(path).path());
    QFile f(path);
    check(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size(), "write " + path.toStdString());
}

struct Rig {
    QString dir;
    // Runs a factory command with CLAUDE_CONFIG_DIR = configDir ("" = not set); returns "<exit code>\n<output>".
    QString command(const QString& configDir, const QStringList& args, const QString& apiKey = {}) const {
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        for (const QString& k : env.keys())  // a developer's shell may carry credentials; none reach the runner
            if (k.startsWith("ANTHROPIC_", Qt::CaseInsensitive) || k.startsWith("CLAUDE_", Qt::CaseInsensitive) ||
                k.startsWith("AWS_", Qt::CaseInsensitive) || k.startsWith("FAKE_CLAUDE_", Qt::CaseInsensitive))
                env.remove(k);
        env.remove("MG_BUILD_TOKEN_DIR");
        env.insert("HOME", dir);
        env.insert("USERPROFILE", dir);
        env.insert("MG_FACTORY_USAGE_RETRY_MS", "50");
        env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
        env.insert("FAKE_CLAUDE_USAGE_FIXTURE", dir + "/report.txt");
        env.insert("FAKE_CLAUDE_COUNT", dir + "/starts.txt");
        env.insert("FAKE_CLAUDE_RECORD", dir + "/received.json");
        if (!configDir.isEmpty()) env.insert("CLAUDE_CONFIG_DIR", configDir);
        if (!apiKey.isEmpty()) env.insert("ANTHROPIC_API_KEY", apiKey);
        QProcess p;
        p.setProcessEnvironment(env);
        p.start(QStringLiteral(MG_WS_EXE), QStringList{"factory"} + args);
        p.waitForFinished(120000);
        const QString out = QString::number(p.exitCode()) + "\n" + p.readAllStandardOutput() + p.readAllStandardError();
        gOutput += out;
        return out;
    }
    QStringList files(const QString& run) const {
        return {"--arm", dir + "/arm.json", "--pool", dir + "/pool.json", "--run", run};
    }
    QStringList send(const QString& run) const {
        return QStringList{"run"} + files(run) + QStringList{"--fake-claude", QStringLiteral(MG_FAKE_CLAUDE), "--auto-usage"};
    }
    // Plans a new run folder and returns the arguments of its approval.
    QStringList planned(const QString& run) const {
        const QString out = command({}, QStringList{"plan"} + files(run));
        return {"consent", "--run", run, "--plan-sha256", out.mid(out.indexOf("plan sha256 ") + 12, 64)};
    }
    QByteArray starts() const { return read(dir + "/starts.txt"); }
};
QJsonObject json(const QString& path) { return QJsonDocument::fromJson(read(path)).object(); }
}  // namespace

MG_TEST_MAIN_ARGS(factory_config_dir, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const Rig r{tmp.path()};
    write(r.dir + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                               R"J("max_tokens":8192,"pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"})J");
    write(r.dir + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"Song 1","brief":"funk song","seed":1}]})");
    write(r.dir + "/report.txt", "Current session: 10%\nCurrent week (all models): 10%\n");
    const QString second = r.dir + "/second login", other = r.dir + "/other login";
    const QString secret = second + "/.credentials.json";
    const QByteArray secretBytes = QByteArray("{\"accessToken\":\"") + kCanary + "\"}\n";
    write(secret, secretBytes);
    const QDateTime secretTime = QFileInfo(secret).lastModified();

    {  // the second login: named at consent, received by the program, named in the attempt
        const QString run = r.dir + "/runA";
        const QString approved = r.command(second, r.planned(run));
        check(approved.startsWith("0\n") && approved.contains("Claude Code config folder: " + second), "consent prints the folder");
        check(json(run + "/consent.json").value("claude_config_dir").toString() == second, "consent.json names the folder");
        for (const QString& wrong : {QString(), other}) {
            const QString said = r.command(wrong, r.send(run));
            check(said.startsWith("2\n") && said.contains("factory.config_dir_changed") && said.contains("nothing was sent"), "another login is refused");
            const QString detached = r.command(wrong, r.send(run) << "--detach");
            check(detached.startsWith("2\n") && detached.contains("factory.config_dir_changed") && !detached.contains("runner pid"),
                  "another login is refused before a background runner starts");
        }
        check(r.starts().isEmpty(), "no program was started for a refused run");
        const QString sent = r.command(second, r.send(run));
        check(sent.startsWith("0\n") && sent.contains("run done"), "the approved login sends");
        check(json(r.dir + "/received.json").value("env").toObject().value("CLAUDE_CONFIG_DIR").toString() == second, "the program received the folder");
        check(json(run + "/cells/001/attempt-1/record.json").value("claude_config_dir").toString() == second, "the attempt names the folder");
        // the same through `factory rerun`: another login is refused, a new approval lets it send
        const QByteArray before = r.starts();
        const QStringList again = QStringList{"rerun"} + r.send(run).mid(1) + QStringList{"--cell", "1"};
        for (const QString& wrong : {QString(), other}) {
            const QString said = r.command(wrong, again);
            check(said.startsWith("2\n") && said.contains("factory.config_dir_changed"), "rerun: another login is refused");
        }
        check(r.starts() == before && !QDir(run + "/cells/001/attempt-2").exists(), "rerun: nothing was started or written");
        check(r.command(other, r.planned(run)).startsWith("0\n") && r.command(other, again).startsWith("0\n"), "rerun: approved for the other login, it sends");
        check(json(run + "/cells/001/attempt-2/record.json").value("claude_config_dir").toString() == other &&
                  json(run + "/cells/001/attempt-1/record.json").value("claude_config_dir").toString() == second,
              "rerun: each attempt names its own login");
    }
    {  // without the variable: no new field, and the program does not receive it
        const QString run = r.dir + "/runB";
        const QString approved = r.command({}, r.planned(run));
        check(approved.startsWith("0\n") && !approved.contains("config folder"), "not set: consent prints what it did before");
        const QString refused = r.command(second, r.send(run));
        check(refused.startsWith("2\n") && refused.contains("factory.config_dir_changed"), "approved without it, run with it: refused");
        QFile::remove(r.dir + "/received.json");
        check(r.command({}, r.send(run)).startsWith("0\n"), "not set: the run is as before");
        const QJsonObject env = json(r.dir + "/received.json").value("env").toObject();
        check(!env.isEmpty() && !env.contains("CLAUDE_CONFIG_DIR"), "not set: not passed");
        check(!read(run + "/consent.json").contains("claude_config_dir") && !read(run + "/run.json").contains("claude_config_dir") &&
                  !read(run + "/cells/001/attempt-1/record.json").contains("claude_config_dir"),
              "not set: no new field");
    }
    {  // an API-key variable still refuses, with the folder set
        const QString run = r.dir + "/runC";
        check(r.command(second, r.planned(run)).startsWith("0\n"), "consent");
        const QByteArray before = r.starts();
        const QString said = r.command(second, r.send(run), "planted-not-a-key");
        check(!said.startsWith("0\n") && r.starts() == before && !QDir(run + "/cells/001/attempt-1").exists(), "an API-key variable refuses the run");
        check(!said.contains("planted-not-a-key"), "its value is not printed");
    }
    {  // a relative path
        const QString run = r.dir + "/runD";
        const QString said = r.command("second login", r.planned(run));
        check(said.startsWith("2\n") && said.contains("factory.config_dir_invalid") && !QFile::exists(run + "/consent.json"), "a relative path is refused");
    }
    {  // interleave: a wrong folder of the second run is found before the first run sends
        write(r.dir + "/il.json", R"({"schema":"mg.factory.interleave/1","order_seed":7,"runs":[)"
                                  R"({"name":"a","arm":"arm.json","pool":"pool.json","run":"ilA"},)"
                                  R"({"name":"b","arm":"arm.json","pool":"pool.json","run":"ilB"}]})");
        const QStringList il = {"interleave", "--plan", r.dir + "/il.json", "--out", r.dir + "/ilOut", "--fake-claude",
                                QStringLiteral(MG_FAKE_CLAUDE), "--auto-usage"};
        int approvals = 0;
        for (const QString& line : r.command(second, QStringList(il) << "--dry-run").split('\n')) {
            if (!line.startsWith("run ")) continue;
            const QString name = line.section(' ', 1, 1).toUpper();
            const QStringList approve = {"consent", "--run", r.dir + "/il" + name, "--plan-sha256", line.mid(line.indexOf("plan sha256 ") + 12, 64)};
            approvals += r.command(name == "A" ? second : other, approve).startsWith("0\n");
        }
        const QByteArray before = r.starts();
        const QString said = r.command(second, il);
        check(approvals == 2 && said.startsWith("2\n") && said.contains("factory.config_dir_changed") && said.contains("run b"), "interleave names the run");
        check(r.starts() == before, "interleave: nothing was started");
    }

    // The folder's contents: unchanged, nothing added, in no output and in no other file.
    check(read(secret) == secretBytes && QFileInfo(secret).lastModified() == secretTime, "the credentials file is unchanged");
    check(QDir(second).entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot) == QStringList{".credentials.json"} &&
              !QDir(other).exists(),
          "nothing was added to a login folder and none was created");
    check(!gOutput.contains(QLatin1String(kCanary)), "the credentials text is in no output");
    int scanned = 0;
    for (QDirIterator it(r.dir, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext();) {
        const QString f = it.next();
        if (f == secret) continue;
        ++scanned;
        check(!read(f).contains(kCanary), "the credentials text is in " + f.toStdString());
    }
    check(scanned > 15, "the run files were scanned");

    if (failures == 0) std::printf("factory_config_dir: OK\n");
    return failures == 0 ? 0 : 1;
}
