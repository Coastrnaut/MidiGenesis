// MG-4369 cli.factory_cli_retries: Claude Code repeats no request by itself unnoticed. Through the real
// `midigenesis_ws factory run` path with the fake claude only (made-up streams, tests/fixtures/claude_cli/README.md): no
// model, no connection, nothing billable.
//   (a) each `system/api_retry` line is counted in the attempt record's `repeats` by error and status (two lines: 2; none: 0),
//       with the number asked for (0) and limit_confirmed false;
//   (b) the program gets CLAUDE_CODE_MAX_RETRIES=0, also when the person set a value of their own, which is not passed and
//       is named (name only) in the record; (c) a network fault, found by the stream's structure and never by its words
//       alone, is its own class and says what had come back (nothing, part of the text, usage figures), never "replied" and
//       never sent again; 429 and 529 stay refused.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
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

Out run(const QString& exe, const QStringList& args, const QStringList& addEnv = {}) {
    QProcess p;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "ANTHROPIC_BEDROCK_BASE_URL",
                          "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL", "CLAUDE_CODE_OAUTH_TOKEN", "CLAUDE_CODE_USE_BEDROCK",
                          "CLAUDE_CODE_USE_VERTEX", "CLAUDE_CODE_USE_FOUNDRY", "AWS_BEARER_TOKEN_BEDROCK", "FAKE_CLAUDE_HELP",
                          "FAKE_CLAUDE_RECORD", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_FIXTURE", "CLAUDE_CODE_MAX_RETRIES"})
        env.remove(QString::fromLatin1(k));
    env.remove(QStringLiteral("MG_BUILD_TOKEN_DIR"));
    for (const QString& kv : addEnv) env.insert(kv.section('=', 0, 0), kv.section('=', 1));
    p.setProcessEnvironment(env);
    p.start(exe, args);
    if (!p.waitForFinished(120000)) {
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
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) (void)f.write(bytes);
}
QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

struct Cell {
    int code = -1;
    QString err;
    QJsonObject env;     // the environment the fake received
    QJsonObject record;  // cells/001/attempt-1/record.json
    int attempts = 0;    // attempt folders of cell 1
    QString status, statusJson;  // `factory status` text and --json after the run
};

// One cell of one run with the stand-in stream `fixture`; `own` adds variables of the person's own to the parent.
Cell oneCell(const QString& base, const QString& name, const QString& fixture, const QStringList& own = {}) {
    const QString ws = QStringLiteral(MG_WS_EXE), fake = QStringLiteral(MG_FAKE_CLAUDE);
    const QString d = base + "/" + name;
    QDir().mkpath(d);
    write(d + "/arm.json", R"J({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)"})J");
    write(d + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a short funk song","seed":1}]})");
    const QString runDir = d + "/run";
    Out plan = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runDir});
    const qsizetype at = plan.out.indexOf("plan sha256 ");
    const QString sha = at < 0 ? QString() : plan.out.mid(at + 12, 64);
    check(plan.code == 0 && sha.size() == 64, (name + ": plan").toStdString());
    check(run(ws, {"factory", "consent", "--run", runDir, "--plan-sha256", sha}).code == 0, (name + ": consent").toStdString());
    check(run(ws, {"factory", "usage", "--run", runDir, "--five-hour", "10", "--weekly", "20"}).code == 0, (name + ": reading").toStdString());
    const QString rec = d + "/fake-record.json";
    QStringList env = {"FAKE_CLAUDE_FIXTURE=" + QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/") + fixture, "FAKE_CLAUDE_RECORD=" + rec};
    env << own;
    Out r = run(ws, {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runDir, "--fake-claude", fake}, env);
    Cell c;
    c.code = r.code;
    c.err = r.err + r.out;
    c.env = QJsonDocument::fromJson(read(rec)).object()["env"].toObject();
    c.record = QJsonDocument::fromJson(read(runDir + "/cells/001/attempt-1/record.json")).object();
    c.attempts = static_cast<int>(QDir(runDir + "/cells/001").entryList({"attempt-*"}, QDir::Dirs).size());
    c.status = run(ws, {"factory", "status", "--run", runDir}).out;
    c.statusJson = run(ws, {"factory", "status", "--run", runDir, "--json"}).out;
    return c;
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_cli_retries, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString base = tmp.path();

    // (a) two repeat lines: 2, each with its error and status; the answer itself is kept
    const Cell two = oneCell(base, "two", "api_retry_two.jsonl");
    check(two.record["state"].toString() == "replied", "two repeats: the answer is kept (" + two.err.left(300).toStdString() + ")");
    const QJsonObject rt = two.record["repeats"].toObject();
    check(rt["count"].toInt(-1) == 2, "two repeats: repeats.count 2");
    const QJsonArray lines = rt["lines"].toArray();
    check(lines.size() == 2 && lines[0].toObject()["error"].toString() == "unknown" && lines[0].toObject()["status"].isNull() &&
              lines[1].toObject()["error"].toString() == "rate_limit" && lines[1].toObject()["status"].toInt() == 429,
          "two repeats: error and status of each line");
    check(rt["limit_requested"].toInt(-1) == 0 && rt["limit_confirmed"].isBool() && !rt["limit_confirmed"].toBool(true),
          "the record names the number asked for (0), not confirmed");
    // none: 0 (measured); an old record without the field stays as it is and reads as not measured
    const Cell one = oneCell(base, "none", "success.jsonl");
    check(one.record["repeats"].toObject()["count"].toInt(-1) == 0, "no repeat line: repeats.count 0");
    // FR-007: the person sees a repeat in spite of the 0 in plain words; 0 says nothing; --json holds the block when measured
    check(two.status.contains("Claude Code repeated the request 2 times"), "status names the two repeats in words: " +
                                                                               two.status.left(400).toStdString());
    check(!one.status.contains("repeated the request"), "status says nothing for 0 repeats");
    const QJsonArray cellsJson = QJsonDocument::fromJson(two.statusJson.toUtf8()).object()["cells"].toArray();
    check(!cellsJson.isEmpty() && cellsJson[0].toObject()["repeats"].toObject()["count"].toInt(-1) == 2, "status --json holds repeats");

    // SC-005: a record from before this feature has no `repeats`. It is shown as the same song without the count, nothing is claimed
    // about repeats, and reading it doesn't change it.
    {
        const QString runDir = base + "/two/run", file = runDir + "/cells/001/attempt-1/record.json";
        QJsonObject before = two.record;
        before.remove("repeats");
        const QByteArray bytes = QJsonDocument(before).toJson();
        write(file, bytes);
        const Out text = run(QStringLiteral(MG_WS_EXE), {"factory", "status", "--run", runDir});
        const Out json = run(QStringLiteral(MG_WS_EXE), {"factory", "status", "--run", runDir, "--json"});
        QJsonObject want = cellsJson.isEmpty() ? QJsonObject() : cellsJson[0].toObject();
        const QString note = want["repeats_note"].toString();
        want.remove("repeats");
        want.remove("repeats_note");
        const QJsonArray got = QJsonDocument::fromJson(json.out.toUtf8()).object()["cells"].toArray();
        check(json.code == 0 && got.size() == 1 && got[0].toObject() == want, "an old record: every other field as before, no repeats: " +
                                                                                  json.out.left(400).toStdString());
        QString wantText = two.status;
        wantText.replace("\r\n", "\n").remove("  " + note + "\n");
        QString gotText = text.out;
        gotText.replace("\r\n", "\n");
        check(text.code == 0 && !note.isEmpty() && gotText == wantText && !gotText.contains("repeated the request"),
              "an old record: the text as before, without the sentence: " + gotText.left(400).toStdString());
        check(read(file) == bytes, "an old record is not rewritten");
    }

    // (b) the number reaches the program; the person's own value does not, and is named
    check(one.env["CLAUDE_CODE_MAX_RETRIES"].toString() == "0", "CLAUDE_CODE_MAX_RETRIES=0 reaches Claude Code");
    const Cell own = oneCell(base, "own", "success.jsonl", {"CLAUDE_CODE_MAX_RETRIES=7"});
    check(own.env["CLAUDE_CODE_MAX_RETRIES"].toString() == "0", "a value of the person's own is not passed on");
    check(own.record["repeats"].toObject()["not_passed"].toArray().contains(QStringLiteral("CLAUDE_CODE_MAX_RETRIES")),
          "the record names the variable that was not passed (name only)");
    check(!QJsonDocument(own.record).toJson().contains("CLAUDE_CODE_MAX_RETRIES=7"), "the person's value is not written");

    // (c) a network fault: its own class, what came back, one start only
    for (const auto& [file, back] : {std::pair{"net_fault_nothing.jsonl", "nothing"}, std::pair{"net_fault_text.jsonl", "text"},
                                     std::pair{"net_fault_usage.jsonl", "usage"}}) {
        const Cell n = oneCell(base, QString::fromLatin1(file).section('.', 0, 0), QString::fromLatin1(file));
        const std::string f = file;
        check(n.record["class"].toString() == "network", f + ": class network (got " + n.record["class"].toString().toStdString() + ")");
        check(n.record["state"].toString() == "uncertain", f + ": state uncertain");
        check(n.record["network"].toObject()["came_back"].toString() == back, f + ": came_back " + back);
        check(n.attempts == 1 && n.record["attempt"].toInt() == 1, f + ": one attempt, nothing sent again");
    }
    // the words alone are no network fault (no guess): the class it had before
    const Cell words = oneCell(base, "words", "net_fault_words_only.jsonl");
    check(words.record["class"].toString() != "network" && words.record["network"].isUndefined(), "words only: no network class");
    // 429 and 529 are refusals of the server (as before)
    for (const char* file : {"rate_429.jsonl", "overloaded.jsonl"}) {
        const Cell n = oneCell(base, QString::fromLatin1(file).section('.', 0, 0), QString::fromLatin1(file));
        check(n.record["state"].toString() == "refused" && n.record["class"].toString() == "rate_limit",
              std::string(file) + ": refused, class rate_limit");
    }

    if (failures == 0) std::printf("factory_cli_retries: OK\n");
    return failures == 0 ? 0 : 1;
}
