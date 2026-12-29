// MG-3909 cli.factory_model_alias: `midigenesis_ws factory` with a cli arm that names the alias opus, over the fake
// claude (given by absolute path; every record is a mock; no model, no connection). The fake answers each start from a
// fixture sequence: cell 1 by claude-opus-5-5, later cells by claude-opus-5-6. Cases: the plan shows "model: alias:
// opus"; the fake gets --model opus; the change pauses the run with factory.model.resolved_changed and cell 3 is not
// sent; a new start sends nothing; consent records the boundary; the next run sends cell 3 only (no resend); an answer
// outside the opus family fails with cli.model_swap; and `factory models` lists a planted package's ids without starting
// anything and without reading the planted .claude folder.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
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

struct Out {
    int code = -1;
    QString out, err;
};

QString gHome;

Out run(const QString& exe, const QStringList& args, const QStringList& addEnv = {}) {
    QProcess p;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "ANTHROPIC_BEDROCK_BASE_URL",
                          "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL", "CLAUDE_CODE_OAUTH_TOKEN", "CLAUDE_CODE_USE_BEDROCK",
                          "CLAUDE_CODE_USE_VERTEX", "CLAUDE_CODE_USE_FOUNDRY", "AWS_BEARER_TOKEN_BEDROCK", "FAKE_CLAUDE_USAGE_FIXTURE",
                          "FAKE_CLAUDE_USAGE_EXIT", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_FIXTURE", "FAKE_CLAUDE_FIXTURE_SEQ",
                          "FAKE_CLAUDE_SEQ_COUNTER", "FAKE_CLAUDE_RECORD"})
        env.remove(QString::fromLatin1(k));
    env.remove(QStringLiteral("MG_BUILD_TOKEN_DIR"));  // the machine's quiet folder never holds a test run
    env.insert("MG_FACTORY_USAGE_RETRY_MS", "0");
    env.insert("HOME", gHome);
    env.insert("USERPROFILE", gHome);
    for (const QString& kv : addEnv) env.insert(kv.section('=', 0, 0), kv.section('=', 1));
    p.setProcessEnvironment(env);
    p.start(exe, args);
    if (!p.waitForFinished(180000)) {
        p.kill();
        p.waitForFinished(5000);
    }
    Out o;
    o.code = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -2;
    o.out = QString::fromUtf8(p.readAllStandardOutput());
    o.err = QString::fromUtf8(p.readAllStandardError());
    return o;
}

void write(const QString& path, const QByteArray& bytes) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) (void)f.write(bytes);
}
QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
QJsonObject json(const QString& path) { return QJsonDocument::fromJson(read(path)).object(); }
QJsonObject record(const QString& run, int cell, int attempt) {
    return json(QStringLiteral("%1/cells/%2/attempt-%3/record.json").arg(run, QString::number(cell).rightJustified(3, '0'), QString::number(attempt)));
}
QString planSha(const QString& text) {
    const qsizetype at = text.indexOf("plan sha256 ");
    return at < 0 ? QString() : text.mid(at + 12, 64);
}
int counter(const QString& path) { return QString::fromUtf8(read(path)).trimmed().toInt(); }

}  // namespace

MG_TEST_MAIN_ARGS(factory_model_alias, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString ws = QStringLiteral(MG_WS_EXE), cli = QStringLiteral(MG_CLI_EXE), fake = QStringLiteral(MG_FAKE_CLAUDE);
    const QString fx = QStringLiteral(MG_CLAUDE_CLI_FIXTURES);
    const QString d = tmp.path();
    gHome = d + "/home";
    write(gHome + "/.claude/settings.json", "{\"model\":\"claude-opus-9-9\"}\n");  // planted: never read

    write(d + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"opus","effort":"high",)"
                           R"J("max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)"})J");
    write(d + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)"
                            R"({"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                            R"({"number":2,"title":"Two","brief":"a second funk song","seed":2},)"
                            R"({"number":3,"title":"Three","brief":"a third funk song","seed":3}]})");
    write(d + "/ok.txt", "Usage\nCurrent session: 10% used\nresets 3pm\nCurrent week (all models): 20% used\n");
    const QString usage = "FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/ok.txt";
    const QString seq = "FAKE_CLAUDE_FIXTURE_SEQ=" + fx + "/success.jsonl;" + fx + "/success_opus56.jsonl";
    const QString count = d + "/count.txt";
    const QString recordFile = d + "/fake-record.json";
    const QStringList env = {usage, seq, "FAKE_CLAUDE_SEQ_COUNTER=" + count, "FAKE_CLAUDE_RECORD=" + recordFile};

    // --- plan: the alias is shown and pinned
    const QString r1 = d + "/run1";
    Out plan = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", r1});
    check(plan.code == 0 && plan.out.contains("model: alias: opus (the CLI resolves it at send time"), "the plan shows model: alias: opus");
    check(json(r1 + "/run.json").value("arm").toObject().value("model_alias").toString() == "opus", "run.json pins model_alias");
    check(!QFile::exists(count) && !QFile::exists(recordFile), "plan starts nothing");
    check(run(ws, {"factory", "consent", "--run", r1, "--plan-sha256", planSha(plan.out)}).code == 0, "consent recorded");

    // --- run: cell 1 by 5-5, cell 2 by 5-6: pause, boundary, cell 3 not sent
    const QStringList runArgs = {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", r1,
                                 "--jobs", "1", "--fake-claude", fake, "--auto-usage"};
    Out first = run(ws, runArgs, env);
    check(first.code == 4 && first.out.contains("factory.model.resolved_changed"), "the change pauses the run with its code (exit 4)");
    check(counter(count) == 2 && !QFile::exists(r1 + "/cells/003/attempt-1"), "two sends; cell 3 was not sent");
    const QJsonArray argv0 = json(recordFile).value("args").toArray();
    bool modelOpus = false;
    for (int i = 0; i + 1 < argv0.size(); ++i) modelOpus = modelOpus || (argv0[i].toString() == "--model" && argv0[i + 1].toString() == "opus");
    check(modelOpus, "the fake was started with --model opus");
    const QJsonObject c1 = record(r1, 1, 1), c2 = record(r1, 2, 1);
    check(c1.value("model_alias").toString() == "opus" && c1.value("model_resolved").toString() == "claude-opus-5-5" &&
              c1.value("state").toString() == "replied",
          "cell 1 records the alias and the answering model");
    check(c2.value("state").toString() == "replied" && c2.value("model_resolved").toString() == "claude-opus-5-6" &&
              c2.value("model_boundary").toObject().value("from").toString() == "claude-opus-5-5" &&
              c2.value("model_boundary").toObject().value("to").toString() == "claude-opus-5-6",
          "cell 2 is kept and flagged with the boundary");
    const QJsonObject state = json(r1 + "/model-resolved.json");
    check(state.value("boundaries").toArray().size() == 1 && state.value("boundaries").toArray()[0].toObject().value("accepted_at").isNull(),
          "model-resolved.json holds one pending boundary");

    // --- a new start with the boundary pending sends nothing
    Out again = run(ws, runArgs, env);
    check(again.code == 4 && again.out.contains("factory.model.resolved_changed") && counter(count) == 2, "a new start sends nothing");

    // --- consent accepts the boundary; the next run sends cell 3 only
    Out consent = run(ws, {"factory", "consent", "--run", r1, "--plan-sha256", planSha(plan.out)});
    check(consent.code == 0 && consent.out.contains("model boundary accepted: claude-opus-5-5 -> claude-opus-5-6 at cell 2"),
          "consent prints the accepted boundary");
    check(json(r1 + "/consent.json").value("model_boundaries_accepted").toArray().size() == 1, "consent.json records it");
    // --- a damaged model record stops the run and is named; the person's next consent makes it again
    write(r1 + "/model-resolved.json", "{\"schema\":\"mg.fac");
    Out unread = run(ws, runArgs, env);
    check(unread.code == 4 && unread.out.contains("factory.model.record_unreadable") && counter(count) == 2, "a damaged model record sends nothing");
    check((unread.out + unread.err).contains("model-resolved.json"), "the file is named");
    Out again2 = run(ws, {"factory", "consent", "--run", r1, "--plan-sha256", planSha(plan.out)});
    check(again2.code == 0 && again2.out.contains("it was made again from the records of the cells"), "consent says that the record was made again");
    check(read(r1 + "/model-resolved.json.unreadable-1") == "{\"schema\":\"mg.fac", "the damaged file is kept under another name");
    Out resumed = run(ws, runArgs, env);
    check(resumed.code == 0 && counter(count) == 3 && record(r1, 3, 1).value("model_resolved").toString() == "claude-opus-5-6",
          "after consent cell 3 is sent and answered by the new model");
    check(!QFile::exists(r1 + "/cells/001/attempt-2") && !QFile::exists(r1 + "/cells/002/attempt-2"), "no cell was resent");

    // --- an answer outside the alias family fails the cell with cli.model_swap
    const QString r2 = d + "/run2";
    Out plan2 = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", r2});
    check(run(ws, {"factory", "consent", "--run", r2, "--plan-sha256", planSha(plan2.out)}).code == 0, "run2 consent");
    Out swap = run(ws, {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", r2, "--jobs", "1", "--cap-cells", "1",
                        "--fake-claude", fake, "--auto-usage"},
                   {usage, "FAKE_CLAUDE_FIXTURE=" + fx + "/success_sonnet56.jsonl"});
    check(swap.code != 0 && record(r2, 1, 1).value("code").toString() == "cli.model_swap", "a sonnet answer to an opus arm is cli.model_swap");
    check(json(r2 + "/model-resolved.json").value("model").toString().isEmpty(), "a failed cell sets no resolved model");

    // --- factory models over a planted package (native install layout); nothing is started
    const QString bin = gHome + "/.local/bin/claude.exe";
    const QByteArray body = QByteArray(4096, 'z') + QByteArray(" claude-opus-5-5 claude-opus-5-6 claude-sonnet-5-6 claude-opus-4-1-20250805 ") +
                            QByteArray(4096, 'z');
    write(bin, body);
    write(gHome + "/.local/share/claude/versions/2.1.355", body);
    for (const QString& exe : {ws, cli}) {
        Out m = run(exe, {"factory", "models", "--claude", bin});
        check(m.code == 0 && m.out.contains("nothing was sent and no program was started") && m.out.contains("cli version 2.1.355") &&
                  m.out.contains("alias opus: likely claude-opus-5-6") && m.out.contains("alias sonnet: likely claude-sonnet-5-6") &&
                  !m.out.contains("claude-opus-9-9") && m.out.contains("resolves the alias at send time"),
              "factory models lists the planted ids and the version: " + QFileInfo(exe).fileName().toStdString());
        Out j = run(exe, {"factory", "models", "--claude", bin, "--json"});
        const QJsonObject o = QJsonDocument::fromJson(j.out.toUtf8()).object();
        check(j.code == 0 && o.value("schema").toString() == "mg.factory.models/1" && !o.value("started").toBool(true) &&
                  o.value("files_read").toArray().size() == 1 && o.value("likely").toObject().value("opus").toString() == "claude-opus-5-6",
              "factory models --json: one file read, nothing started");
        Out none = run(exe, {"factory", "models", "--claude", d + "/missing/claude.exe"});
        check(none.code == 0 && none.out.contains("unreadable") && none.out.contains("resolves the alias at send time"),
              "a missing package reports resolution at send time");
    }

    if (failures == 0) std::printf("factory_model_alias: OK\n");
    return failures == 0 ? 0 : 1;
}
