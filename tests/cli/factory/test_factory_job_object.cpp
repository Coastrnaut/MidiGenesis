// MG-4698 part 1: a factory call whose job object cannot be made is ended before the request and refused.
// Through `midigenesis_ws factory plan|consent|run|rerun` with the fake claude only (every record a mock; no model, no network).
// The fake writes FAKE_CLAUDE_REQUESTS: "start" at each start, "request <sha256>" once it has read a request to its end.
//   refused       cli.factory_job_object_refused: 10 songs, the job step of song 3 fails (--fake-job-fail 3). Songs 1-2 answered;
//                 song 3 refused cli.job_object, not started, model not reached, "nothing was sent", next step naming the
//                 rerun; the run paused; songs 4-10 without an attempt; 2 requests. Started again (same seam):
//                 song 3 untouched (no attempt-2), songs 4-10 sent. `factory rerun --cell 3` sends song 3 once.
//   ended_itself  cli.factory_job_object_ended_itself: the fake exits 7 before reading (exit_now:7), the runner waits for
//                 that, then the job step fails (--fake-job-fail-after-exit 1): the program's own result, never cli.job_object.
//   unchanged     cli.factory_job_object_unchanged: the same 10 songs without a seam: all answered, 10 starts, 10 requests,
//                 no job_object anywhere.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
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
    QString out;
};
QStringList baseEnv;  // added to every invocation
Out run(const QStringList& args, const QStringList& addEnv = {}) {
    QProcess p;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "ANTHROPIC_BEDROCK_BASE_URL",
                          "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL", "CLAUDE_CODE_OAUTH_TOKEN", "CLAUDE_CODE_USE_BEDROCK",
                          "CLAUDE_CODE_USE_VERTEX", "CLAUDE_CODE_USE_FOUNDRY", "AWS_BEARER_TOKEN_BEDROCK", "FAKE_CLAUDE_HELP",
                          "FAKE_CLAUDE_RECORD", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_FIXTURE", "FAKE_CLAUDE_USAGE_FIXTURE", "FAKE_CLAUDE_USAGE_ONCE",
                          "FAKE_CLAUDE_USAGE_DELAY_MS", "FAKE_CLAUDE_COUNT", "FAKE_CLAUDE_REQUESTS", "MG_TEST_USAGE_SHARE_DIR"})
        env.remove(QString::fromLatin1(k));
    env.remove(QStringLiteral("MG_BUILD_TOKEN_DIR"));
    env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
    for (const QString& kv : baseEnv + addEnv) env.insert(kv.section('=', 0, 0), kv.section('=', 1));
    p.setProcessEnvironment(env);
    p.start(QStringLiteral(MG_WS_EXE), args);
    if (!p.waitForFinished(300000)) {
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
QString attempt(const QString& r, int cell, int k) { return QStringLiteral("%1/cells/%2/attempt-%3").arg(r).arg(cell, 3, 10, QLatin1Char('0')).arg(k); }
QJsonObject record(const QString& r, int cell, int k) { return QJsonDocument::fromJson(read(attempt(r, cell, k) + "/record.json")).object(); }
bool answered(const QJsonObject& rec) { return rec.value("state").toString() == "replied" || rec.value("state").toString() == "held"; }
// "start" and "request" lines of the fake's requests file
struct Lines {
    int starts = 0, requests = 0;
};
Lines lines(const QString& path) {
    Lines l;
    for (const QByteArray& line : read(path).split('\n')) {
        if (line == "start") ++l.starts;
        if (line.startsWith("request ")) ++l.requests;
    }
    return l;
}
QByteArray pool(int n) {
    QByteArray s = R"({"schema":"mg.factory.cells/1","cells":[)";
    for (int i = 1; i <= n; ++i)
        s += QStringLiteral(R"(%1{"number":%2,"title":"Song %2","brief":"funk song number %2","seed":%2})").arg(i > 1 ? "," : "").arg(i).toUtf8();
    return s + "]}";
}

// Plans and approves a run of n songs in d/run; returns the run folder and the factory run arguments.
QStringList prepare(const QString& d, int n, QString& r) {
    write(d + "/pool.json", pool(n));
    write(d + "/arm.json",
          R"J({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high","max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)"})J");
    // the usage is read from the fake's planted report before each send (no shared reading, so every read is fresh)
    write(d + "/usage.txt", "Usage\nCurrent session: 10% used\nresets 3pm\nCurrent week (all models): 20% used\n");
    QDir().mkpath(d + "/home");
    baseEnv = {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/usage.txt", "MG_TEST_USAGE_LOCK_DIR=" + d + "/home", "MG_FACTORY_USAGE_RETRY_MS=50",
               "HOME=" + d + "/home", "USERPROFILE=" + d + "/home", "FAKE_CLAUDE_REQUESTS=" + d + "/requests.txt"};
    r = d + "/run";
    const Out plan = run({"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", r, "--auto-usage"});
    check(plan.code == 0 && run({"factory", "consent", "--run", r, "--plan-sha256", planSha(plan.out)}).code == 0,
          "plan and consent:\n" + plan.out.toStdString());
    return {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", r, "--fake-claude", QStringLiteral(MG_FAKE_CLAUDE),
            "--auto-usage", "--jobs", "1"};
}
QString status(const QString& r) { return QJsonDocument::fromJson(read(r + "/status.json")).object().value("state").toString(); }

int modeRefused(const QString& d) {
    QString r;
    const QStringList args = prepare(d, 10, r);
    const QString req = d + "/requests.txt";
    const Out first = run(QStringList(args) << "--fake-job-fail" << "3");
    const std::string said = first.out.toStdString();
    check(first.code != 0, "refused: the run does not end as done: exit " + std::to_string(first.code) + "\n" + said);
    check(answered(record(r, 1, 1)) && answered(record(r, 2, 1)), "refused: songs 1 and 2 answered before the failure:\n" + said);
    const QJsonObject rec = record(r, 3, 1);
    check(rec.value("state").toString() == "refused" && rec.value("code").toString() == "cli.job_object" &&
              rec.value("class").toString() == "job_object",
          "refused: song 3 refused, code cli.job_object, class job_object: " + QJsonDocument(rec).toJson(QJsonDocument::Compact).toStdString());
    check(!rec.value("bench").toObject().value("reached_model").toBool(true), "refused: song 3 counts as model not reached");
    const QString next = rec.value("next_action").toString();
    check(next.contains("nothing was sent") && next.contains("factory rerun --cell 3"), "refused: the next step says nothing was sent and names the rerun: " +
                                                                                             next.toStdString());
    check(first.out.contains("nothing was sent") && first.out.contains("The batch pauses. Start it again to send the songs that are left."), "refused: the person reads \"nothing was sent\":\n" + said);
    check(status(r) == "paused", "refused: the run is paused (status " + status(r).toStdString() + ")");
    bool untouched = true;
    for (int c = 4; c <= 10; ++c) untouched = untouched && !QDir(attempt(r, c, 1)).exists();
    check(untouched, "refused: songs 4 to 10 have no attempt");
    const Lines l1 = lines(req);
    // song 3's program is ended right after its start, so its "start" line may or may not have been written by then
    check((l1.starts == 2 || l1.starts == 3) && l1.requests == 2, "refused: 2 requests (song 3 got nothing): starts " +
                                                  std::to_string(l1.starts) + ", requests " + std::to_string(l1.requests));
    // started again by the person, the same seam option: song 3 stays refused and is never sent; songs 4-10 are sent
    const Out again = run(QStringList(args) << "--fake-job-fail" << "3");
    const Lines l2 = lines(req);
    bool sent = true;
    for (int c = 4; c <= 10; ++c) sent = sent && answered(record(r, c, 1));
    check(!QDir(attempt(r, 3, 2)).exists() && record(r, 3, 1) == rec && sent && l2.starts == l1.starts + 7 && l2.requests == 9,
          "refused: the restart leaves song 3 untouched and sends songs 4-10 once each: starts " + std::to_string(l2.starts) +
              ", requests " + std::to_string(l2.requests) + "\n" + again.out.toStdString());
    // only factory rerun sends song 3, once
    const Out re = run({"factory", "rerun", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", r, "--cell", "3",
                        "--fake-claude", QStringLiteral(MG_FAKE_CLAUDE), "--auto-usage"});
    const Lines l3 = lines(req);
    check(answered(record(r, 3, 2)) && l3.starts == l2.starts + 1 && l3.requests == 10,
          "refused: factory rerun --cell 3 sends song 3 once: starts " + std::to_string(l3.starts) + ", requests " + std::to_string(l3.requests) +
              "\n" + re.out.toStdString());
    return 0;
}

int modeEndedItself(const QString& d) {
    QString r;
    const QStringList args = prepare(d, 1, r);
    const Out o = run(QStringList(args) << "--fake-job-fail-after-exit" << "1", {"FAKE_CLAUDE_MODE=exit_now:7"});
    const QJsonObject rec = record(r, 1, 1);
    const std::string all = QJsonDocument(rec).toJson(QJsonDocument::Compact).toStdString() + "\n" + o.out.toStdString();
    check(!rec.isEmpty() && rec.value("code").toString() != "cli.job_object" && rec.value("class").toString() != "job_object" &&
              !o.out.contains("cli.job_object"),
          "ended_itself: the program that ended by itself is never refused as cli.job_object:\n" + all);
    check(QJsonDocument(rec).toJson(QJsonDocument::Compact).contains("\"exit_code\":7"), "ended_itself: its own exit code 7 is kept:\n" + all);
    const Lines l = lines(d + "/requests.txt");
    check(l.starts == 1 && l.requests == 0, "ended_itself: one start, no request read");
    return 0;
}

int modeUnchanged(const QString& d) {
    QString r;
    const QStringList args = prepare(d, 10, r);
    const Out o = run(args);
    bool all = true, noJob = true;
    for (int c = 1; c <= 10; ++c) {
        const QJsonObject rec = record(r, c, 1);
        all = all && answered(rec);
        noJob = noJob && rec.value("code").toString() != "cli.job_object" && rec.value("class").toString() != "job_object";
    }
    const Lines l = lines(d + "/requests.txt");
    check(o.code == 0 && all && noJob && l.starts == 10 && l.requests == 10 && !o.out.contains("job_object"),
          "unchanged: without a seam all 10 songs are sent once and answered: starts " + std::to_string(l.starts) + ", requests " +
              std::to_string(l.requests) + "\n" + o.out.toStdString());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_job_object, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString mode = argc > 1 ? QString::fromLatin1(argv[1]) : QString();
    if (mode == "refused") modeRefused(tmp.path());
    else if (mode == "ended_itself") modeEndedItself(tmp.path());
    else if (mode == "unchanged") modeUnchanged(tmp.path());
    else check(false, "mode is refused, ended_itself or unchanged");
    if (failures == 0) std::printf("factory_job_object: OK %s\n", qPrintable(mode));
    return failures == 0 ? 0 : 1;
}
