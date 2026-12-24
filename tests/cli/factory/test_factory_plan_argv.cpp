// MG-4574 the plan shows the command line, and a send whose command line differs from the approved plan starts nothing.
// Through `midigenesis_ws factory plan|consent|usage|run` with the fake claude only (every record a mock; no model, no network).
//   plan      cli.factory_plan_argv: each cell line shows `argv_sha256 <64 hex>`; cell 1's command line is printed between two
//             lines and hashes (arguments joined by NUL) to cell 1's hash; another effort gives other hashes and another plan
//             hash; a mock arm shows `argv_sha256 -`; after a send the record's argv_sha256 is the planned one and the run
//             label's flags field is cell 1's hash.
//   mismatch  cli.factory_argv_mismatch: after consent the fake route's test-only extra argument (--fake-extra-arg) changes
//             the command line: exit 4, factory.argv_mismatch with both hashes, the fake never starts; run again: the same;
//             NOT: without the change the cell is sent once. A cli run.json without argv_sha256: factory.plan_without_argv, exit 4.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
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
    QString out;
};
QStringList usageEnv;  // added to every invocation (the mismatch mode's planted usage report)
Out run(const QStringList& args, const QStringList& addEnv = {}) {
    QProcess p;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "ANTHROPIC_BEDROCK_BASE_URL",
                          "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL", "CLAUDE_CODE_OAUTH_TOKEN", "CLAUDE_CODE_USE_BEDROCK",
                          "CLAUDE_CODE_USE_VERTEX", "CLAUDE_CODE_USE_FOUNDRY", "AWS_BEARER_TOKEN_BEDROCK", "FAKE_CLAUDE_HELP",
                          "FAKE_CLAUDE_RECORD", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_FIXTURE", "FAKE_CLAUDE_USAGE_FIXTURE", "FAKE_CLAUDE_USAGE_ONCE",
                          "FAKE_CLAUDE_USAGE_DELAY_MS", "FAKE_CLAUDE_COUNT", "MG_TEST_USAGE_SHARE_DIR"})
        env.remove(QString::fromLatin1(k));
    env.remove(QStringLiteral("MG_BUILD_TOKEN_DIR"));
    env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
    for (const QString& kv : usageEnv + addEnv) env.insert(kv.section('=', 0, 0), kv.section('=', 1));
    p.setProcessEnvironment(env);
    p.start(QStringLiteral(MG_WS_EXE), args);
    if (!p.waitForFinished(120000)) {
        p.kill();
        p.waitForFinished(5000);
    }
    Out o;
    o.code = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -2;
    o.out = QString::fromUtf8(p.readAllStandardOutput()) + QString::fromUtf8(p.readAllStandardError());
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
QString planSha(const QString& text) {
    const qsizetype at = text.indexOf("plan sha256 ");
    return at < 0 ? QString() : text.mid(at + 12, 64);
}
QString cellArgv(const QString& text, int cell) {
    const auto m = QRegularExpression(QStringLiteral("cell %1 request_sha256 [0-9a-f]{64} argv_sha256 (\\S+)  ").arg(cell)).match(text);
    return m.hasMatch() ? m.captured(1) : QString();
}
// The printed command line of cell 1, one argument per line between the two lines of dashes.
QStringList printedArgs(const QString& text) {
    const QString head = "cell 1 command line (arguments after the program, between the lines):\n-----\n";
    const qsizetype at = text.indexOf(head);
    if (at < 0) return {};
    const qsizetype end = text.indexOf("\n-----\n", at + head.size() - 1);
    if (end < 0) return {};
    return text.mid(at + head.size(), end - at - head.size()).split('\n');
}
QString nulSha(const QStringList& args) {
    QByteArray joined;
    for (int i = 0; i < args.size(); ++i) {
        if (i) joined.append('\0');
        joined.append(args[i].toUtf8());
    }
    return QString::fromLatin1(QCryptographicHash::hash(joined, QCryptographicHash::Sha256).toHex());
}
void findKey(const QJsonValue& v, const QString& key, QStringList& found) {
    if (v.isObject()) {
        const QJsonObject o = v.toObject();
        for (auto it = o.begin(); it != o.end(); ++it) {
            if (it.key() == key && it.value().isString()) found << it.value().toString();
            findKey(it.value(), key, found);
        }
    } else if (v.isArray()) {
        for (const auto& x : v.toArray()) findKey(x, key, found);
    }
}
QString arm(const QString& route, const QString& effort) {
    return QStringLiteral(R"J({"schema":"mg.factory.arm/1","route":"%1","model":"claude-opus-5-5",%2"max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)"})J")
        .arg(route, effort.isEmpty() ? QString() : QStringLiteral(R"("effort":"%1",)").arg(effort));
}
const char* kPool = R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                    R"({"number":2,"title":"Two","brief":"a second funk song","seed":2}]})";

int modePlan(const QString& d) {
    const QString fake = QStringLiteral(MG_FAKE_CLAUDE);
    write(d + "/pool.json", kPool);
    write(d + "/high.json", arm("cli", "high").toUtf8());
    write(d + "/medium.json", arm("cli", "medium").toUtf8());
    write(d + "/mock.json", R"({"schema":"mg.factory.arm/1","route":"mock","model":"m","mock":"script.json"})");
    write(d + "/script.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
    const Out high = run({"factory", "plan", "--arm", d + "/high.json", "--pool", d + "/pool.json", "--run", d + "/high"});
    const QString h1 = cellArgv(high.out, 1), h2 = cellArgv(high.out, 2);
    check(high.code == 0 && h1.size() == 64 && h2.size() == 64, "plan: each cell line shows argv_sha256 <64 hex>:\n" + high.out.toStdString());
    const QStringList args = printedArgs(high.out);
    check(!args.isEmpty() && args.contains("--effort") && args.contains("high") && args.contains("--model"), "plan: cell 1's command line is printed");
    check(nulSha(args) == h1, "plan: the printed command line hashes (joined by NUL) to cell 1's argv_sha256");
    check(high.out.indexOf("command line (arguments") < high.out.indexOf("outbound text (exact bytes"), "plan: the command line before the outbound text");
    const QJsonObject pin = QJsonDocument::fromJson(read(d + "/high/run.json")).object();
    check(pin["cells"].toArray().at(0).toObject()["argv_sha256"].toString() == h1, "plan: run.json pins cell 1's argv_sha256");
    const Out medium = run({"factory", "plan", "--arm", d + "/medium.json", "--pool", d + "/pool.json", "--run", d + "/medium"});
    check(medium.code == 0 && cellArgv(medium.out, 1).size() == 64 && cellArgv(medium.out, 1) != h1 && planSha(medium.out) != planSha(high.out),
          "plan: effort medium gives another command-line hash and another plan hash");
    const Out mock = run({"factory", "plan", "--arm", d + "/mock.json", "--pool", d + "/pool.json", "--run", d + "/mock"});
    check(mock.code == 0 && cellArgv(mock.out, 1) == "-" && !mock.out.contains("command line (arguments"), "plan: a mock arm shows argv_sha256 -:\n" + mock.out.toStdString());
    // the send: the record's argv_sha256 is the planned one; the label's flags is cell 1's planned hash
    const QString r = d + "/high";
    check(run({"factory", "consent", "--run", r, "--plan-sha256", planSha(high.out)}).code == 0, "consent");
    check(run({"factory", "usage", "--run", r, "--five-hour", "10", "--weekly", "20"}).code == 0, "reading");
    const Out sent = run({"factory", "run", "--arm", d + "/high.json", "--pool", d + "/pool.json", "--run", r, "--fake-claude", fake, "--cap-cells", "1"});
    QStringList recorded;
    findKey(QJsonDocument::fromJson(read(r + "/cells/001/attempt-1/record.json")).object(), "argv_sha256", recorded);
    check(!recorded.isEmpty() && recorded.front() == h1, "send: the record's argv_sha256 is the planned one:\n" + sent.out.toStdString());
    QStringList flags;
    findKey(QJsonDocument::fromJson(read(r + "/envelope.json")).object(), "flags", flags);
    check(flags.contains(h1), "the run label's flags field is cell 1's planned argv_sha256");
    return 0;
}

int modeMismatch(const QString& d) {
    const QString fake = QStringLiteral(MG_FAKE_CLAUDE);
    write(d + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                            R"({"number":2,"title":"Two","brief":"a second funk song","seed":2},{"number":3,"title":"Three","brief":"a third funk song","seed":3}]})");
    // the route opens stream.jsonl right after the program starts: no such file means the program never started for that cell
    auto started = [&](const QString& run, int cell) { return QFile::exists(QStringLiteral("%1/cells/00%2/attempt-1/stream.jsonl").arg(run).arg(cell)); };
    write(d + "/arm.json", arm("cli", "high").toUtf8());
    const QString r = d + "/run";
    const Out plan = run({"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", r, "--auto-usage"});
    const QString h1 = cellArgv(plan.out, 1);
    check(plan.code == 0 && run({"factory", "consent", "--run", r, "--plan-sha256", planSha(plan.out)}).code == 0, "plan and consent");
    const QString rec = d + "/fake-record.json";
    // the usage is read from the fake's planted report before each send (no shared reading, so every read is fresh)
    write(d + "/usage.txt", "Usage\nCurrent session: 10% used\nresets 3pm\nCurrent week (all models): 20% used\n");
    QDir().mkpath(d + "/home");
    usageEnv = {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/usage.txt", "MG_TEST_USAGE_LOCK_DIR=" + d + "/home", "MG_FACTORY_USAGE_RETRY_MS=50",
                "HOME=" + d + "/home", "USERPROFILE=" + d + "/home"};
    const QStringList args = {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", r, "--fake-claude", fake,
                              "--auto-usage", "--jobs", "1"};
    for (int i = 0; i < 2; ++i) {  // the second time: kill and run again gives the same (for the next cell; a refused one waits for rerun)
        const Out m = run(QStringList(args) << "--fake-extra-arg" << "--planted-extra", {"FAKE_CLAUDE_RECORD=" + rec});
        const QString planned = i == 0 ? h1 : cellArgv(plan.out, 2);
        check(m.code == 4 && m.out.contains("factory.argv_mismatch") &&
                  m.out.contains(QStringLiteral("cell %1: the command line differs from the approved plan (planned ").arg(i + 1) + planned + ", now ") &&
                  m.out.contains("read the plan and approve it again with `factory consent --run DIR --plan-sha256 SHA`; nothing was sent"),
              "mismatch " + std::to_string(i + 1) + ": exit 4, factory.argv_mismatch, both hashes: exit " + std::to_string(m.code) + "\n" + m.out.toStdString());
        check(!started(r, i + 1) && !QDir(QStringLiteral("%1/cells/00%2/attempt-1").arg(r).arg(i + 2)).exists(),
              "mismatch: the program never started for the cell, and no later cell was tried");
    }
    // NOT: the same plan without the change sends the next cell (3), once
    const Out ok = run(QStringList(args) << "--cap-cells" << "1", {"FAKE_CLAUDE_RECORD=" + rec});
    check(started(r, 3) && !QDir(r + "/cells/003/attempt-2").exists() && !QDir(r + "/cells/001/attempt-2").exists(),
          "NOT: without the change cell 3 is sent once:\n" + ok.out.toStdString());
    // An older cli plan (no argv_sha256) is refused before anything starts
    const QString o = d + "/old";
    const Out p2 = run({"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", o, "--auto-usage"});
    QJsonObject pin = QJsonDocument::fromJson(read(o + "/run.json")).object();
    QJsonArray cells = pin["cells"].toArray();
    for (int i = 0; i < cells.size(); ++i) {
        QJsonObject c = cells[i].toObject();
        c.remove("argv_sha256");
        c.remove("argv");
        cells[i] = c;
    }
    pin["cells"] = cells;
    write(o + "/run.json", QJsonDocument(pin).toJson(QJsonDocument::Compact));
    const Out old = run({"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", o, "--fake-claude", fake, "--auto-usage"},
                        {"FAKE_CLAUDE_RECORD=" + rec});
    check(p2.code == 0 && old.code == 4 && old.out.contains("factory.plan_without_argv") &&
              old.out.contains("this run folder was planned before command lines were pinned; plan again in a new run folder; nothing was sent") &&
              !QDir(o + "/cells/001/attempt-1").exists(),
          "old plan: factory.plan_without_argv, exit 4, nothing started: exit " + std::to_string(old.code) + "\n" + old.out.toStdString());
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(factory_plan_argv, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString mode = argc > 1 ? QString::fromLatin1(argv[1]) : QString();
    if (mode == "plan") modePlan(tmp.path());
    else if (mode == "mismatch") modeMismatch(tmp.path());
    else check(false, "mode is plan or mismatch");
    if (failures == 0) std::printf("factory_plan_argv: OK %s\n", qPrintable(mode));
    return failures == 0 ? 0 : 1;
}
