// MG-3656 cli.factory_cli_route: `midigenesis_ws factory` over the Claude Code CLI route with the fake claude (given by
// absolute path; every record is a mock; no model, no connection), and `midigenesis factory` refusing the cli route.
// Cases: plan sends nothing; consent required; no reading and a stale reading pause before any start; one fresh
// reading allows one send (the reading is not valid after a send); a usage-limit reply stops the run; a two-turn reply
// is flagged and joined; the Qt-free program names the host of the cli route (exit 7).
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QJsonArray>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QThread>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "../../qt/claude_cli_test_util.h"
#include "midigenesis/ai/call_identity.h"
#include "midigenesis/ai/factory.h"
#include "factory_host.h"
#include "midigenesis/qt/factory_cli_route.h"
#include "midigenesis/qt/private_work_folder.h"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <csignal>
#include <sys/types.h>
#endif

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

Out run(const QString& exe, const QStringList& args, const QString& fixture = {}, const QString& mode = {},
        const QString& childPidFile = {}, const QStringList& addEnv = {}) {
    QProcess p;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    // The send guard refuses to start while an API-key variable is set (cli.api_key_env); the developer's shell may
    // carry one, so the fake runs start without them.
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "ANTHROPIC_BEDROCK_BASE_URL",
                          "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL", "CLAUDE_CODE_OAUTH_TOKEN", "CLAUDE_CODE_USE_BEDROCK",
                          "CLAUDE_CODE_USE_VERTEX", "CLAUDE_CODE_USE_FOUNDRY", "AWS_BEARER_TOKEN_BEDROCK"})
        env.remove(QString::fromLatin1(k));
    env.remove(QStringLiteral("MG_BUILD_TOKEN_DIR"));  // MG-3675: the machine's quiet folder never holds a test run
    if (!fixture.isEmpty()) env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/") + fixture);
    if (!mode.isEmpty()) env.insert("FAKE_CLAUDE_MODE", mode);
    if (!childPidFile.isEmpty()) env.insert("FAKE_CLAUDE_CHILD_PID", childPidFile);
    for (const QString& kv : addEnv) env.insert(kv.section('=', 0, 0), kv.section('=', 1));  // MG-3719: planted variables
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
QJsonObject record(const QString& run, int cell, int attempt) {
    return QJsonDocument::fromJson(read(QStringLiteral("%1/cells/%2/attempt-%3/record.json")
                                            .arg(run, QString::number(cell).rightJustified(3, '0'), QString::number(attempt))))
        .object();
}

bool alive(long long pid) {
#ifdef _WIN32
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
    if (!h) return false;
    DWORD code = 0;
    const bool running = GetExitCodeProcess(h, &code) && code == STILL_ACTIVE;
    CloseHandle(h);
    return running;
#else
    return ::kill(static_cast<pid_t>(pid), 0) == 0;
#endif
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_cli_route, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString ws = QStringLiteral(MG_WS_EXE), cli = QStringLiteral(MG_CLI_EXE), fake = QStringLiteral(MG_FAKE_CLAUDE);
    const QString d = tmp.path();
    write(d + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                           R"J("max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)"})J");
    write(d + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)"
                            R"({"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                            R"({"number":2,"title":"Two","brief":"a second funk song","seed":2},)"
                            R"({"number":3,"title":"Three","brief":"a third funk song","seed":3}]})");
    const QString run1 = d + "/run1";
    const QStringList base = {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", run1,
                              "--jobs", "2", "--fake-claude", fake};

    // the Qt-free program names the host of the cli route
    Out q = run(cli, {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", d + "/qtfree"});
    check(q.code == 7 && q.err.contains("factory.route_unavailable") && q.err.contains("midigenesis_ws"), "midigenesis: cli route exit 7");

    Out plan = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", run1});
    check(plan.code == 0 && plan.out.contains("nothing was sent") && !QDir(run1 + "/cells/001/attempt-1").exists(), "plan sends nothing");
    auto planSha = [](const QString& text) {
        const qsizetype at = text.indexOf("plan sha256 ");
        return at < 0 ? QString() : text.mid(at + 12, 64);
    };
    const QString sha = planSha(plan.out);
    check(sha.size() == 64, "plan prints the plan sha256");

    Out noConsent = run(ws, base, "success.jsonl");
    check(noConsent.code == 2 && noConsent.err.contains("consent.required"), "no consent: refused");
    check(run(ws, {"factory", "consent", "--run", run1, "--plan-sha256", sha}).code == 0, "consent recorded");

    Out unknown = run(ws, base, "success.jsonl");
    check(unknown.code == 4 && unknown.out.contains("factory.usage_unknown") && !QDir(run1 + "/cells/001/attempt-1").exists(),
          "no reading: paused before any start");

    check(run(ws, {"factory", "usage", "--run", run1, "--five-hour", "10", "--weekly", "20"}).code == 0, "reading recorded");
    Out one = run(ws, base, "success.jsonl");
    const QJsonObject r1 = record(run1, 1, 1);
    check(one.code == 4 && (one.out.contains("factory.usage_stale") || one.out.contains("factory.usage_unsettled")),
          "one typed-in reading, one send; the parallel start is refused stale (MG-3675: by send count)");
    check(!r1.value("budget").toObject().value("settled").toBool(true), "the receipt records settled false");
    {  // a normal record has no empty keys for a limit, an error or a safety stop that never came
        const QJsonObject cell = r1.value("send_identity").toObject().value("cell").toObject(), stream = cell.value("stream").toObject();
        check(!stream.isEmpty() && stream.contains("cost_estimate_usd") && !cell.contains("cost_estimate_usd") && !stream.contains("limit") && !stream.contains("error_key") &&
                  !r1.contains("limit_text") && !r1.contains("safety_stop") && !r1.contains("limit"),
              "the record of a normal song names no limit, no error and no safety stop: " + QJsonDocument(r1).toJson(QJsonDocument::Compact).toStdString());
    }
    check(r1.value("state").toString() == "replied" && r1.value("mock").toBool() && r1.value("route_actual").toString() == "cli",
          "cell 1 replied through the cli route, recorded as a mock");
    check(!QDir(run1 + "/cells/002/attempt-1").exists(), "cell 2 not started on the stale reading");
    check(QFile::exists(run1 + "/cells/001/attempt-1/stream.jsonl"), "the stream is kept in the attempt folder");
    {  // MG-1228 T016: the paid batch's one send left one call identity record in the run folder, written before the start;
       // the refused parallel start left none. No brief text and no path in it.
        const QString logFile = run1 + "/provider-calls.jsonl";
        auto log = mg::ai::CallIdentityLog(std::filesystem::path(logFile.toStdWString())).readAll();
        check(log.ok() && log->records.size() == 1 && log->badLines.empty(), "one call identity record in the run folder");
        if (log.ok() && log->records.size() == 1) {
            const auto& rec = log->records.front();
            check(rec.call == 1 && rec.model == "claude-opus-5-5" && rec.maxTokens.requested && rec.maxTokens.value == 8192 &&
                      !rec.temperature.requested && !rec.runtimeName.known && !rec.runtimeName.reason.empty(),
                  "the record holds the model, max tokens 8192, provider defaults and an unavailable runtime with its reason");
        }
        const QByteArray raw = read(logFile);
        check(!raw.contains("funk song") && !raw.contains(d.toUtf8()), "the record holds no brief text and no path");
    }

    QThread::msleep(1100);  // a reading must be newer than the last send's start (whole seconds)
    check(run(ws, {"factory", "usage", "--run", run1, "--five-hour", "10", "--weekly", "20"}).code == 0, "second reading");
    Out limit = run(ws, base, "usage_limit.jsonl");
    check(limit.code == 5 && limit.out.contains("factory.spend_refusal"), "usage-limit reply stops the run");
    check(record(run1, 2, 1).value("state").toString() == "refused" && !QDir(run1 + "/cells/003/attempt-1").exists(),
          "cell 2 refused, cell 3 never started");
    // MG-4047: the wordings of today's Claude Code. The planted fault, the old three wordings, would start the next cell.
    {
        struct Limit {
            const char* fixture;
            const char* kind;
            const char* code;
            int exitCode;
            const char* resets;
        };
        for (const Limit& l : {Limit{"limit_session.jsonl", "session", "factory.session_limit", 4, "3:45pm"},
                               Limit{"limit_weekly.jsonl", "weekly", "factory.weekly_limit", 5, "Mon 12:00am"},
                               Limit{"limit_model.jsonl", "model", "factory.model_limit", 5, "3:45pm"},
                               Limit{"limit_credit.jsonl", "credit", "factory.credit_limit", 5, ""},
                               Limit{"limit_event.jsonl", "session", "factory.session_limit", 4, ""}}) {
            const QString runL = d + "/run-" + QString(l.fixture).section('.', 0, 0);
            Out p = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runL});
            (void)run(ws, {"factory", "consent", "--run", runL, "--plan-sha256", planSha(p.out)});
            (void)run(ws, {"factory", "usage", "--run", runL, "--five-hour", "10", "--weekly", "20"});
            QStringList args = base;
            args[args.indexOf(run1)] = runL;
            args[args.indexOf("--jobs") + 1] = "1";
            const Out o = run(ws, args, l.fixture);
            const QJsonObject rec = record(runL, 1, 1);
            check(o.code == l.exitCode && o.out.contains(l.code) && rec.value("state").toString() == "refused" &&
                      rec.value("limit").toObject().value("kind").toString() == l.kind &&
                      rec.value("limit").toObject().value("reset_text").toString() == l.resets && !QDir(runL + "/cells/002/attempt-1").exists(),
                  std::string(l.kind) + " limit: named, and cell 2 never starts: " + o.out.toStdString() + o.err.toStdString());
        }
        for (const Limit& l : {Limit{"login_ended.jsonl", "login", "factory.login", 5, ""}, Limit{"overloaded.jsonl", "overload", "factory.overload", 4, ""}}) {
            const QString runE = d + "/run-end-" + l.kind;
            Out p = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runE});
            (void)run(ws, {"factory", "consent", "--run", runE, "--plan-sha256", planSha(p.out)});
            (void)run(ws, {"factory", "usage", "--run", runE, "--five-hour", "10", "--weekly", "20"});
            QStringList args = base;
            args[args.indexOf(run1)] = runE;
            args[args.indexOf("--jobs") + 1] = "1";
            const Out o = run(ws, args, l.fixture);
            check(o.code == l.exitCode && o.out.contains(l.code) && record(runE, 1, 1).value("state").toString() == "refused" &&
                      !QDir(runE + "/cells/002/attempt-1").exists(),
                  std::string(l.kind) + ": named, and cell 2 never starts: " + o.out.toStdString() + o.err.toStdString());
        }
        // An error that no rule knows: its key is in the send's facts, not its words.
        const QString runU = d + "/run-error-unknown";
        Out p = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runU});
        (void)run(ws, {"factory", "consent", "--run", runU, "--plan-sha256", planSha(p.out)});
        (void)run(ws, {"factory", "usage", "--run", runU, "--five-hour", "10", "--weekly", "20"});
        QStringList args = base;
        args[args.indexOf(run1)] = runU;
        args[args.indexOf("--jobs") + 1] = "1";
        (void)run(ws, args, "error_unknown.jsonl");
        const QJsonObject facts = record(runU, 1, 1).value("send_identity").toObject().value("cell").toObject().value("stream").toObject();
        check(record(runU, 1, 1).value("state").toString() == "failed" && facts.value("error_key").toString().size() == 64,
              "an unknown error keeps today's state and has a key");
    }

    write(d + "/pool1.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a short funk song","seed":1}]})");
    // MG-3675: consent that no longer matches the running program is refused before any start; a bad age limit is refused
    {
        const QString runC = d + "/runC";
        Out planC = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool1.json", "--run", runC});
        (void)run(ws, {"factory", "consent", "--run", runC, "--plan-sha256", planSha(planC.out)});
        (void)run(ws, {"factory", "usage", "--run", runC, "--five-hour", "10", "--weekly", "20"});
        QJsonObject c = QJsonDocument::fromJson(read(runC + "/consent.json")).object();
        check(c.value("binary_sha256").toString().size() == 64 && c.contains("cli_version") && c.contains("accepted_at"),
              "consent pins the program's sha256, the CLI version and the time");
        c.insert("binary_sha256", QString(64, QLatin1Char('0')));
        write(runC + "/consent.json", QJsonDocument(c).toJson(QJsonDocument::Compact));
        const QStringList runCArgs = {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool1.json", "--run", runC, "--fake-claude", fake};
        Out stale = run(ws, runCArgs, "success.jsonl");
        check(stale.code == 4 && stale.out.contains("consent.stale") && stale.out.contains("(binary)") &&
                  !QDir(runC + "/cells/001/attempt-1").exists(), "consent for another program: paused, nothing sent");
        Out attC = run(ws, {"factory", "status", "--run", runC, "--attention"});
        check(attC.out.contains("the consent no longer covers this run") && attC.out.contains("factory consent"),
              "the attention list names the stale consent and the consent command");
        Out age = run(ws, QStringList(runCArgs) << "--consent-max-age-hours" << "0", "success.jsonl");
        check(age.code == 2 && age.err.contains("--consent-max-age-hours is 1..168"), "an age limit outside 1..168 is refused");
    }

    // MG-3656 amendment 002: the USD-eq cap with the fake claude. Typed-in readings never settle, so each send counts at
    // the worst case (1): under a cap of 2 two cells are sent and the third is refused before it starts.
    {
        const QString runU = d + "/runU";
        const QStringList capArgs = {"--cap-usd-eq", "2", "--cell-worst-usd-eq", "1"};
        Out bad = run(ws, QStringList{"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", d + "/runBad",
                                      "--cap-usd-eq", "2"});
        check(bad.code == 2 && bad.err.contains("factory.cap_usd") && !QDir(d + "/runBad").exists(), "a cap without its worst case: refused");
        Out planU = run(ws, QStringList{"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runU} + capArgs);
        const QJsonObject pinU = QJsonDocument::fromJson(read(runU + "/run.json")).object();
        check(planU.code == 0 && planU.out.contains("cap usd-eq 2.0 (worst case 1.0 per cell)") &&
                  pinU.value("caps").toObject().value("usd_eq").toDouble() == 2, "plan prints and pins the cap");
        const QString shaU = planSha(planU.out);
        check(shaU.size() == 64 && run(ws, {"factory", "consent", "--run", runU, "--plan-sha256", shaU}).code == 0 &&
                  QJsonDocument::fromJson(read(runU + "/consent.json")).object().value("caps").toObject().value("cell_worst_usd_eq").toDouble() == 1,
              "the consent records the plan with its cap");
        const QStringList runUArgs = {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runU, "--jobs", "1",
                                      "--fake-claude", fake};
        Out other = run(ws, QStringList(runUArgs) << "--cap-usd-eq" << "9" << "--cell-worst-usd-eq" << "1", "success.jsonl");
        check(other.code == 2 && other.err.contains("factory.cap_usd") && !QDir(runU + "/cells/001/attempt-1").exists(),
              "a run naming another cap: refused, nothing sent");
        for (int i = 0; i < 2; ++i) {
            QThread::msleep(1100);
            (void)run(ws, {"factory", "usage", "--run", runU, "--five-hour", "10", "--weekly", "20"});
            Out sent = run(ws, runUArgs, "success.jsonl");
            check(sent.code == 4 && sent.out.contains("factory.usage_unsettled"), "a typed-in send: unsettled, paused");
        }
        const QJsonObject ru = record(runU, 1, 1);
        check(ru.value("cost_usd_eq").toDouble() == 0.0012 && !ru.value("budget").toObject().value("settled").toBool(true),
              "the record holds the reported cost and an unsettled receipt");
        QThread::msleep(1100);
        (void)run(ws, {"factory", "usage", "--run", runU, "--five-hour", "10", "--weekly", "20"});
        Out capped = run(ws, runUArgs, "success.jsonl");
        check(capped.code == 4 && capped.out.contains("factory.cap_usd") && !QDir(runU + "/cells/003/attempt-1").exists(),
              "two worst-case sends reach the cap of 2: the third is refused before it starts (exit 4)");
        Out replan = run(ws, QStringList{"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runU,
                                         "--cap-usd-eq", "3", "--cell-worst-usd-eq", "1"});
        check(replan.code == 0 && planSha(replan.out) != shaU, "a re-planned cap is a new plan sha256");
        Out stale = run(ws, runUArgs, "success.jsonl");
        check(stale.code == 4 && stale.out.contains("consent.stale") && !QDir(runU + "/cells/003/attempt-1").exists(),
              "the old consent does not cover the new cap; nothing sent");
        Out planN = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", d + "/runN"});
        check(!QJsonDocument::fromJson(read(d + "/runN/run.json")).object().contains("caps") && planSha(planN.out) == sha,
              "no cap: nothing pinned and the plan sha256 is the one planned before");
    }

    // MG-3912: cut off with text, cut off without text.
    write(d + "/arm-more.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                                R"J("max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)","allow_continuation":true})J");
    QString planText, consentText;
    auto oneSong = [&](const QString& name, const QString& stream, const QString& armFile = QStringLiteral("/arm.json"),
                       const QStringList& addEnv = {}) {
        const QString folder = d + "/" + name;
        const QStringList base = {"--arm", d + armFile, "--pool", d + "/pool1.json", "--run", folder};
        Out plan = run(ws, QStringList{"factory", "plan"} + base);
        planText = plan.out;
        consentText = run(ws, {"factory", "consent", "--run", folder, "--plan-sha256", planSha(plan.out)}).out;
        (void)run(ws, {"factory", "usage", "--run", folder, "--five-hour", "10", "--weekly", "20"});
        (void)run(ws, QStringList{"factory", "run"} + base + QStringList{"--fake-claude", fake}, stream, {}, {}, addEnv);
        return record(folder, 1, 1);
    };
    const QJsonObject cut = oneSong("runCut", "factory_truncated.jsonl"), cutEmpty = oneSong("runCutEmpty", "factory_truncated_empty.jsonl");
    for (const QJsonObject& c : {cut, cutEmpty})
        check(c.value("state").toString() == "held" && c.value("class").toString() == "truncated" &&
                  c.value("code").toString() == "factory.reply_truncated" && c.value("stop_reason").toString() == "max_tokens" &&
                  c.value("next_action").toString().contains("factory rerun --cell 1"),
              "a cut-off reply is held with its stop reason and the rerun command");
    check(read(d + "/runCut/cells/001/attempt-1/reply.txt") == "SONG \"Cut\"\nTEMPO 100\n" && !cut.value("reply_sha256").toString().isEmpty(),
          "the text that came is kept");
    check(!QFile::exists(d + "/runCutEmpty/cells/001/attempt-1/reply.txt") && !cutEmpty.contains("reply_sha256"), "no text: nothing is kept as a reply");
    // MG-3912: a reply that Claude Code continued by itself. Every last stop reason below is end_turn, so a build that reads
    // only that one would call the cells replied.
    auto attempt = [&](const QString& name) { return d + "/" + name + "/cells/001/attempt-1"; };
    auto heldContinued = [&](const QJsonObject& c) {
        return c.value("state").toString() == "held" && c.value("class").toString() == "continued" &&
               c.value("code").toString() == "factory.cli_continued" && !c.contains("joined") &&
               c.value("next_action").toString().contains("factory rerun --cell 1") &&
               c.value("bench").toObject().value("state").toString() == "stopped" &&
               !c.value("continuation").toObject().value("allowed").toBool(true);
    };
    for (const char* stream : {"factory_truncated_continued.jsonl", "factory_two_turns.jsonl"}) {  // no synthetic message
        const QString name = QStringLiteral("runSeen-") + QString::fromLatin1(stream).section('.', 0, 0);
        const QJsonObject c = oneSong(name, QString::fromLatin1(stream));
        const QJsonObject facts = c.value("continuation").toObject();
        check(heldContinued(c) && c.value("stop_reason").toString() == "end_turn" && facts.value("num_turns").toInt() == 2 &&
                  !facts.value("ended_by_factory").toBool(true) && facts.value("replies").toArray().size() == 2 &&
                  facts.value("kept").toInt() == 2 && facts.value("rule").toString() == "not_allowed" &&
                  QFile::exists(attempt(name) + "/reply-1.txt") && QFile::exists(attempt(name) + "/reply-2.txt") && QFile::exists(attempt(name) + "/reply.txt") && QFile::exists(attempt(name) + "/stream.jsonl"),
              std::string(stream) + ": two turns are held although the last one ended normally");
    }
    for (const char* stream : {"factory_continued_thinking.jsonl", "factory_continued_line_end.jsonl"}) {
        const QString name = QStringLiteral("runEnded-") + QString::fromLatin1(stream).section('.', 0, 0), second = d + "/" + name + ".second";
        const QJsonObject c = oneSong(name, QString::fromLatin1(stream), "/arm.json", {"FAKE_CLAUDE_SECOND_REPLY=" + second});
        QThread::msleep(4000);  // the stand-in waits 3 s before its second reply
        const QJsonObject facts = c.value("continuation").toObject();
        const bool text = QByteArray(stream).contains("line_end");
        check(heldContinued(c) && !QFile::exists(second) && facts.value("ended_by_factory").toBool() && facts.value("num_turns").isNull() &&
                  facts.value("replies").toArray().size() == 1 && facts.value("replies").toArray()[0].toObject().value("cut_off").toBool() &&
                  c.value("send_identity").toObject().value("cell").toObject().value("run_end").toString() == "continued" &&
                  read(attempt(name) + "/stream.jsonl").contains("isSynthetic") && QFile::exists(attempt(name) + "/reply.txt") == text &&
                  (!text || read(attempt(name) + "/reply.txt") == "SONG \"Planted\"\nTEMPO 100\n"),
              std::string(stream) + ": ended at the synthetic message, held, what came is kept");
    }
    {
        const QString folder = d + "/runEnded-factory_continued_thinking";
        QThread::msleep(1100);
        (void)run(ws, {"factory", "usage", "--run", folder, "--five-hour", "10", "--weekly", "20"});
        (void)run(ws, {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool1.json", "--run", folder, "--fake-claude", fake},
                  "factory_one_reply.jsonl");
        check(!QDir(folder + "/cells/001/attempt-2").exists(), "a continued cell is not sent again");
    }
    const QJsonObject oneReply = oneSong("runOneReply", "factory_one_reply.jsonl");
    check(oneReply.value("state").toString() == "replied" && oneReply.value("class").toString() == "ok" && !oneReply.contains("continuation") &&
              !oneReply.contains("joined") && oneReply.value("turns").toInt() == 1,
          "one reply in two lines is a normal reply without new fields");
    check(!planText.contains("continuation") && !consentText.contains("continuation"), "an arm without the setting shows nothing new");
    const QString plainPlan = planSha(planText);

    // FR-027: effort max without the setting is warned about at the plan and the dry run; nothing else changes. "Without the
    // warning" is the same plan made by the library, which shows no words.
    {
        write(d + "/arm-max.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"max",)"
                                   R"J("max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)"})J");
        write(d + "/arm-max-more.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"max",)"
                                        R"J("max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)","allow_continuation":true})J");
        auto planOf = [&](const QString& armFile, const QString& folder, const QStringList& more = {"plan"}) {
            return run(ws, QStringList{"factory"} + more + QStringList{"--arm", d + armFile, "--pool", d + "/pool1.json", "--run", d + folder});
        };
        const Out shown = planOf("/arm-max.json", "/runMax"), again = planOf("/arm-max.json", "/runMax", {"run", "--dry-run"});
        for (const Out& o : {shown, again})
            check(o.code == 0 && o.err.contains("warning: effort max") && o.err.contains("\"allow_continuation\": true") && !o.out.contains("warning"),
                  "effort max without the setting: plan and dry run warn and go on");
        check(!planOf("/arm-max-more.json", "/runMaxMore").err.contains("warning") && !planOf("/arm.json", "/runHigh").err.contains("warning"),
              "with the setting or another effort: no warning");
        namespace fac = mg::ai::factory;
        const auto file = [&](const QString& name) { return std::filesystem::path((d + name).toStdWString()); };
        const auto pool = fac::parsePool(mg::Json::parse(read(d + "/pool1.json").toStdString()).value());
        fac::RunOptions quiet;
        quiet.runDir = file("/runMaxQuiet");
        quiet.dryRun = true;
        const auto silent = fac::runFactory(fac::readArm(file("/arm-max.json")).value(), pool.value(),
                                            QCryptographicHash::hash(read(d + "/pool1.json"), QCryptographicHash::Sha256).toHex().toStdString(), {}, quiet);
        check(silent.ok() && QString::fromStdString(silent.value().planSha256) == planSha(shown.out) && planSha(again.out) == planSha(shown.out) &&
                  !read(d + "/runMax/run.json").isEmpty() && read(d + "/runMax/run.json") == read(d + "/runMaxQuiet/run.json") &&
                  read(d + "/runMax/cells/001/request.txt") == read(d + "/runMaxQuiet/cells/001/request.txt"),
              "the same run.json, request and plan hash with and without the warning");
    }

    // the setting (owner decision 364): not ended; replied only when the song needs no guess
    const QString more = QStringLiteral("/arm-more.json");
    const QJsonObject think = oneSong("runMoreThinking", "factory_continued_thinking.jsonl", more);
    check(planText.contains("continuation: allowed") && consentText.contains("continuation: allowed") && planSha(planText) != plainPlan,
          "plan and consent show the setting; it is part of the plan hash");
    const QJsonObject thinkFacts = think.value("continuation").toObject();
    check(think.value("state").toString() == "replied" && think.value("class").toString() == "ok" && thinkFacts.value("allowed").toBool() &&
              thinkFacts.value("num_turns").toInt() == 2 && thinkFacts.value("output_tokens").toInt() == 16000 && thinkFacts.value("rule").toString() == "one_text" && !think.contains("joined") &&
              read(attempt("runMoreThinking") + "/reply.txt") == "SONG \"Planted\"\nTEMPO 100\nSECTION A\nEND OF SONG\n",
          "allowed: a first reply with thinking only, then the song: replied");
    const QJsonObject lineEnd = oneSong("runMoreLineEnd", "factory_continued_line_end.jsonl", more);
    check(lineEnd.value("state").toString() == "replied" && lineEnd.value("joined").toObject().value("resolved").toBool() &&
              lineEnd.value("joined").toObject().value("bar_rule").toBool() && lineEnd.value("joined").toObject().value("bar_rule_version").toInt() == 3 &&
              read(attempt("runMoreLineEnd") + "/joined.txt") == "SONG \"Planted\"\nTEMPO 100\nSECTION A\nEND OF SONG\n",
          "allowed: a song split at a line end is joined");
    check(run(ws, {"factory", "status", "--run", d + "/runMoreLineEnd"}).out.contains("  (seam judged by the BAR rule, version 3)\n") &&
              !run(ws, {"factory", "status", "--run", d + "/runMoreThinking"}).out.contains("BAR rule"),
          "factory status names the version of the BAR rule, and only for a judged song");
    check(read(d + "/runMoreLineEnd/events.log").count("\tcontinuation\t1\t1\tsending\tcontinuation 1") == 1 &&
              !read(d + "/runOneReply/events.log").contains("continuation"),
          "events.log has one line for the continuation, and none for one reply");
    const QJsonObject inLine = oneSong("runMoreInLine", "factory_continued_in_line.jsonl", more);
    check(inLine.value("state").toString() == "held" && inLine.value("code").toString() == "factory.seam_unresolved" &&
              !QFile::exists(attempt("runMoreInLine") + "/joined.txt"),
          "allowed: a song split inside a line is held");
    const QJsonObject restart = oneSong("runMoreRestart", "factory_continued_restart.jsonl", more);
    const QJsonObject restartFacts = restart.value("continuation").toObject();
    check(restart.value("state").toString() == "replied" && restartFacts.value("rule").toString() == "last_alone" &&
              restartFacts.value("set_aside").toArray() == QJsonArray{1} && !restart.contains("joined") &&
              read(attempt("runMoreRestart") + "/reply.txt") == "SONG \"Planted\"\nTEMPO 100\nSECTION A\nEND OF SONG\n" &&
              read(attempt("runMoreRestart") + "/reply-1.txt") == "SONG \"Planted\"\nTEMPO 90\n",
          "allowed: a second reply that starts the song again is used alone and never added to the first");
    const QJsonObject again = oneSong("runMoreCutAgain", "factory_continued_cut_again.jsonl", more);
    check(again.value("state").toString() == "held" && again.value("code").toString() == "factory.reply_truncated", "allowed: a last reply that is cut off is held");
    // the output limit error: failed with its own code, never replied, and no offer to send the same again
    auto limitCell = [&](const QJsonObject& c, int replies, int tokens, bool text) {
        const QJsonObject l = c.value("limit_reached").toObject();
        const QString next = c.value("next_action").toString();
        return c.value("state").toString() == "failed" && c.value("class").toString() == "limit_reached" &&
               c.value("code").toString() == "factory.reply_limit_reached" && l.value("replies").toInt() == replies &&
               l.value("output_tokens").toInt() == tokens && l.value("text").toBool() == text && next.contains("lower effort than high") &&
               !next.contains("rerun") && !c.contains("joined") && c.value("bench").toObject().value("state").toString() == "stopped";
    };
    const QJsonObject limitOne = oneSong("runLimitOne", "factory_limit_error.jsonl");
    check(limitCell(limitOne, 1, 8192, true) && read(attempt("runLimitOne") + "/reply.txt") == "SONG \"Planted\"\n",
          "one reply and the limit error: failed with its own code, its text is kept");
    const Out limitPost = run(cli, {"factory", "post", attempt("runLimitOne") + "/reply.txt", "--dialect", "funk", "--song", d + "/limitSong"});
    check(limitPost.code != 0 && limitPost.err.contains("factory.reply_incomplete") && !QDir(d + "/limitSong").exists(), "its text is not built");
    const QJsonObject limitMore = oneSong("runLimitMore", "factory_limit_error_continued.jsonl", more);
    const QJsonObject limitFacts = limitMore.value("continuation").toObject();
    check(limitCell(limitMore, 2, 16384, true) && limitFacts.value("num_turns").toInt() == 2 && limitFacts.value("replies").toArray().size() == 2 &&
              limitFacts.value("rule").toString() == "limit_reached" && read(attempt("runLimitMore") + "/reply.txt") == "TEMPO 100\n",
          "a continued answer and the limit error: two replies in the record, no model swap");
    // the shape of the real streams of 2026-12-22: four replies, thinking only, then the error
    const QJsonObject limitThink = oneSong("runLimitThink", "factory_limit_error_thinking.jsonl", more);
    for (const char* name : {"runLimitOne", "runLimitMore", "runLimitThink"})  // Claude Code's error message is no reply
        for (int n = 1; n <= 5; ++n)
            check(!read(attempt(name) + "/reply-" + QString::number(n) + ".txt").contains("API Error"), std::string(name) + ": the error text is in no reply file");
    check(limitThink.value("continuation").toObject().value("replies").toArray().size() == 4 && !QFile::exists(attempt("runLimitThink") + "/reply-5.txt") &&
              limitThink.value("limit_reached").toObject().value("message").toString().contains("output token maximum") &&
              limitOne.value("turns").toInt() == 1,
          "four replies, not five; the error text is only the reason");
    check(limitCell(limitThink, 4, 512000, false) && !QFile::exists(attempt("runLimitThink") + "/reply.txt"),
          "four replies with thinking only and the limit error: their facts are named, no text and no model swap");
    check(heldContinued(oneSong("runLimitHeld", "factory_limit_error_continued.jsonl")), "the same without the setting: held as continued");

    // MG-4047 FR-017: the throttle line of limit_wordings.jsonl through factory run pauses (exit 4), never a spend stop.
    {
        QByteArray line;
        for (const QByteArray& l : read(QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/limit_wordings.jsonl")).split('\n'))
            if (line.isEmpty() && l.contains("\"kind\":\"throttle\"")) line = l;  // the first: the words of FR-017
        const QString text = QJsonDocument::fromJson(line).object().value("text").toString();
        check(text.contains("not your usage limit"), "the throttle line is in the fixture");
        QJsonObject msg{{"type", "assistant"}, {"message", QJsonObject{{"id", "m"}, {"model", "<synthetic>"},
                                                                       {"content", QJsonArray{QJsonObject{{"type", "text"}, {"text", text}}}}}}};
        QJsonObject end{{"type", "result"}, {"subtype", "success"}, {"is_error", true}, {"num_turns", 1}, {"result", text}};
        const QByteArray init = read(QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl")).split('\n').first();
        write(d + "/throttle.jsonl", init + "\n" + QJsonDocument(msg).toJson(QJsonDocument::Compact) + "\n" + QJsonDocument(end).toJson(QJsonDocument::Compact) + "\n");
        const QString folder = d + "/runThrottle";
        const QStringList b = {"--arm", d + "/arm.json", "--pool", d + "/pool1.json", "--run", folder};
        (void)run(ws, {"factory", "consent", "--run", folder, "--plan-sha256", planSha(run(ws, QStringList{"factory", "plan"} + b).out)});
        (void)run(ws, {"factory", "usage", "--run", folder, "--five-hour", "10", "--weekly", "20"});
        const Out o = run(ws, QStringList{"factory", "run"} + b + QStringList{"--fake-claude", fake}, "success.jsonl", {}, {},
                          {"FAKE_CLAUDE_FIXTURE=" + d + "/throttle.jsonl"});
        const QJsonObject c = record(folder, 1, 1);
        check(o.code == 4 && o.out.contains("factory.rate_limited") && !o.out.contains("factory.spend_refusal") &&
                  c.value("code").toString() == "cli.rate_limited" && c.value("next_action").toString().startsWith("wait a while"),
              "a temporary server limit pauses the run with factory.rate_limited (exit 4): " + o.out.toStdString());
    }

    // MG-4119: Claude's safety check through the fake Claude Code.
    {
        const QJsonObject stop = oneSong("runSafety", "safety_stop_text.jsonl");
        check(stop.value("state").toString() == "held" && stop.value("class").toString() == "safety_stop" && stop.value("code").toString() == "cli.safety_stop" &&
                  stop.value("safety_stop").toObject().value("category").toString() == "fake_category" &&
                  stop.value("safety_stop").toObject().value("incomplete").toBool() && read(attempt("runSafety") + "/reply.txt") == "SONG \"Planted\"\nTEMPO 90\n",
              "a safety stop is held and named; the text before it is kept as incomplete");
        const QStringList rerunArgs = {"factory", "rerun", "--arm", d + "/arm.json", "--pool", d + "/pool1.json", "--run", d + "/runSafety", "--cell", "1",
                                   "--fake-claude", fake};
        const Out rerun = run(ws, rerunArgs, "success.jsonl");
        check(rerun.code != 0 && (rerun.out + rerun.err).contains("factory.safety_stop_unchanged") && !QDir(d + "/runSafety/cells/001/attempt-2").exists(),
              "factory rerun refuses it and sends nothing: " + (rerun.out + rerun.err).toStdString());
        const Out post = run(cli, {"factory", "post", attempt("runSafety") + "/reply.txt", "--dialect", "funk", "--song", d + "/safetySong"});
        check(post.code != 0 && post.err.contains("factory.reply_incomplete") && !QDir(d + "/safetySong").exists(), "its text is not built");
        const Out st = run(ws, {"factory", "status", "--run", d + "/runSafety"});
        check(st.out.contains("Claude's safety check"), "status names it: " + st.out.toStdString());
        const QJsonObject retried = oneSong("runRetryText", "safety_stop_retry_text.jsonl", more);
        check(retried.value("state").toString() == "held" && retried.value("code").toString() == "factory.safety_retried", "text before the stop: held");
        const Out early = run(cli, {"factory", "post", attempt("runRetryText") + "/reply.txt", "--dialect", "funk", "--song", d + "/retrySong"});
        check(early.code != 0 && early.err.contains("factory.safety_retry_unaccepted") && !QDir(d + "/retrySong").exists(), "post waits for a person");
        const QString replySha = retried.value("reply_sha256").toString();
        const Out wrong = run(ws, {"factory", "accept-retry", "--run", d + "/runRetryText", "--cell", "1", "--author", "Person", "--reply-sha256", QString(64, 'a')});
        check(wrong.code != 0 && wrong.err.contains("factory.accept_retry") && !QFile::exists(attempt("runRetryText") + "/acceptance.json"), "a wrong sha256 is refused");
        const Out yes = run(ws, {"factory", "accept-retry", "--run", d + "/runRetryText", "--cell", "1", "--author", "Person", "--reply-sha256", replySha});
        check(yes.code == 0 && QFile::exists(attempt("runRetryText") + "/acceptance.json"), "a person accepts it: " + (yes.out + yes.err).toStdString());
        const Out later = run(cli, {"factory", "post", attempt("runRetryText") + "/reply.txt", "--dialect", "funk", "--song", d + "/retrySong"});
        check(!later.err.contains("factory.safety_retry_unaccepted"), "after acceptance post no longer waits for a person");
        check(oneSong("runRetryHeld", "safety_stop_retry_held.jsonl").value("code").toString() == "factory.safety_retried", "no continuation allowed: held");
        const QJsonObject marked = oneSong("runRetryMarked", "safety_stop_retry_ok.jsonl", more);
        check(marked.value("state").toString() == "replied" && marked.value("safety_stop").toObject().value("retries").toInt() == 1 &&
                  marked.value("bench").toObject().value("safety_stop").toBool(), "continuation allowed, no text before: an answer with a mark");
    }

    // MG-3668: one run folder, three cells: a model refusal (held, run goes on), a malformed stream (failed, run goes on)
    // and a hung call that starts a child of its own, ended at a 2 s wall limit with that child (uncertain, timeout).
    const QString run3 = d + "/run3";
    const QStringList three = {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", run3, "--jobs", "1",
                               "--fake-claude", fake, "--fake-wall-limit-ms", "2000"};
    Out plan3 = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", run3});
    (void)run(ws, {"factory", "consent", "--run", run3, "--plan-sha256", planSha(plan3.out)});
    auto fresh = [&] {
        QThread::msleep(1100);
        (void)run(ws, {"factory", "usage", "--run", run3, "--five-hour", "10", "--weekly", "20"});
    };
    fresh();
    (void)run(ws, three, "factory_refusal.jsonl");
    check(record(run3, 1, 1).value("class").toString() == "refused_by_model" && record(run3, 1, 1).value("state").toString() == "held",
          "model refusal: class refused_by_model, cell held");
    fresh();
    (void)run(ws, three, "malformed.jsonl");
    check(record(run3, 2, 1).value("class").toString() == "malformed" && record(run3, 2, 1).value("state").toString() == "failed",
          "malformed stream: class malformed, cell failed");
    fresh();
    const QString pidFile = d + "/child.pid";
    (void)run(ws, three, {}, "hang_tree", pidFile);
    const QJsonObject r3 = record(run3, 3, 1);
    check(r3.value("class").toString() == "timeout" && r3.value("state").toString() == "uncertain", "hung call: class timeout, uncertain");
    const long long child = read(pidFile).trimmed().toLongLong();
    for (int i = 0; i < 100 && child > 0 && alive(child); ++i) QThread::msleep(100);
    check(child > 0 && !alive(child), "the hung call's own child was ended with it");
    Out status = run(ws, {"factory", "status", "--run", run3});
    check(status.out.contains("next: write the brief differently in a new plan, or leave this song out") && status.out.contains("factory rerun --cell 3") &&
              status.out.contains(" class refused_by_model") && status.out.contains(" class malformed"),
          "status prints each cell's class and next action");
    fresh();
    (void)run(ws, three, "success.jsonl");
    check(!QDir(run3 + "/cells/003/attempt-2").exists(), "the timed-out cell is not resent without factory rerun");

    // MG-4200: a send that has written nothing for the limit (5 minutes; here less) is named once and nothing else happens.
    {
        const QStringList files = {"--arm", d + "/arm.json", "--pool", d + "/pool.json"};
        const auto silentRun = [&](const QString& name, const QString& mode, const QString& limitMs, const QString& wallMs) {
            const QString folder = d + "/" + name;
            const Out planned = run(ws, QStringList{"factory", "plan"} + files + QStringList{"--run", folder});
            (void)run(ws, {"factory", "consent", "--run", folder, "--plan-sha256", planSha(planned.out)});
            (void)run(ws, {"factory", "usage", "--run", folder, "--five-hour", "10", "--weekly", "20"});
            return run(ws, QStringList{"factory", "run"} + files + QStringList{"--run", folder, "--jobs", "1", "--cap-cells", "1", "--fake-claude", fake,
                                                                                "--fake-no-output-ms", limitMs, "--fake-wall-limit-ms", wallMs},
                       "factory_one_reply.jsonl", mode);
        };
        const QString nothing = "cell 1: Claude Code has written nothing for 0 min since its start. The request may have gone out; nothing is sent again by itself.";
        const QString came = "cell 1: output has come, 0 min after the start.";
        for (const char* mode : {"silent_hang", "stderr_hang"}) {  // planted: a start that never writes a line; text on the error channel is no output
            const QString name = QString("runSilent_") + mode;
            const Out o = silentRun(name, mode, "500", "4000");
            const QByteArray events = read(d + "/" + name + "/events.log");
            check(o.out.count(nothing) == 1 && !o.out.contains(came) && events.count("\tno_output\t1\t1\tsending\tfactory.no_output") == 1 &&
                      !events.contains("first_output"),
                  std::string("a silent send is named once: ") + mode + " " + (o.out + o.err).left(900).toStdString());
            const QJsonObject r = record(d + "/" + name, 1, 1);
            check(o.out.contains("(sends 1)") && !QDir(d + "/" + name + "/cells/001/attempt-2").exists() && r.value("class").toString() == "timeout" &&
                      r.value("state").toString() == "uncertain",
                  std::string("the time limit still ends it as before and nothing is sent again: ") + mode);
            check(!o.out.contains("a short funk song") && !events.contains("a short funk song"), "the message holds no text of the prompt");
        }
        const Out late = silentRun("runLate", "slow:3000", "500", "60000");
        const QByteArray lateEvents = read(d + "/runLate/events.log");
        check(late.out.count(nothing) == 1 && late.out.count(came) == 1 && late.out.indexOf(nothing) < late.out.indexOf(came) &&
                  lateEvents.count("\tno_output\t1\t1\t") == 1 && lateEvents.count("\tfirst_output\t1\t1\tsending\t") == 1 &&
                  record(d + "/runLate", 1, 1).value("state").toString() == "replied",
              "output after the message is named once and the song is delivered: " + (late.out + late.err).left(900).toStdString());
        const Out early = silentRun("runEarly", "hang", "10000", "14000");  // all lines at once, then silence for longer than the limit
        const QByteArray earlyEvents = read(d + "/runEarly/events.log");
        check(earlyEvents.contains("\tstart\t1\t1\t") && !earlyEvents.contains("no_output") && !earlyEvents.contains("first_output") &&
                  !early.out.contains("written nothing"),
              "a send that wrote before the limit is never named: " + (early.out + early.err).left(900).toStdString());
        // The message changes nothing that is sent: the same song with it (runLate) and without it (runEarly).
        const auto argvSha = [&](const char* name) {
            return record(d + "/" + name, 1, 1).value("send_identity").toObject().value("cell").toObject().value("argv_sha256").toString();
        };
        const QByteArray request = read(d + "/runEarly/cells/001/request.txt");
        check(!request.isEmpty() && read(d + "/runLate/cells/001/request.txt") == request && argvSha("runEarly").size() == 64 && argvSha("runLate") == argvSha("runEarly"),
              "the request and the arguments are the same with and without the message: " + (argvSha("runLate") + " " + argvSha("runEarly")).toStdString());
    }

    // MG-3689: the fake claude's attempt record imports into a version 2 song record with the model the stream reported;
    // a model swap never becomes an ok result, so it cannot be imported.
    {
        const QString h64(64, QLatin1Char('a'));
        const QString song = d + "/song-v2";
        const QString a1 = run1 + "/cells/001/attempt-1";
        write(d + "/h2.json", QStringLiteral(R"({"schema":"mg.factory.song/2","run_id":"run1","cell":1,"purpose":"smoke","mock":true,)"
                                             R"("build":{"version":"0","commit":"0","binary_sha256":"%1","gated":false},)"
                                             R"("brief":{"sha256":"%1","seed":"1"},"prompt":{"schema":"mg.factory.prompt/1","sha256":"%1"},)"
                                             R"("arm":{"label":"cli x fake","route":"cli","model":"claude-opus-5-5","effort":"high","tools":"none"},)"
                                             R"("cli":{"version":"0.0.0-fake","flags":[],"argv_sha256":"%1","auth_mode":"subscription"},)"
                                             R"("consent":"consent-fake","protocol_sha256":null})")
                                      .arg(h64)
                                      .toUtf8());
        write(d + "/send.json", QStringLiteral(R"({"attempt":"first","user_sha256":"%1","system_sha256":"absent"})").arg(h64).toUtf8());
        const QStringList tool = {"--author-kind", "tool", "--author", "midigenesis", "--author-version", "0"};
        check(run(cli, {"factory", "record", "init", song, "--header", d + "/h2.json"}).code == 0, "v2: record init");
        check(run(cli, QStringList{"factory", "record", "event", song, "--kind", "send", "--data", d + "/send.json"} + tool).code == 0, "v2: send");
        write(song + "/reply.txt", read(a1 + "/reply.txt"));
        Out imp = run(cli, QStringList{"factory", "record", "event", song, "--kind", "result", "--attempt", a1 + "/record.json", "--file", "reply.txt"} + tool);
        const QByteArray log = read(song + "/events.jsonl");
        const QString served = r1.value("model_served").toString();
        check(imp.code == 0 && !served.isEmpty() && log.contains(QStringLiteral("\"served_model\":\"%1\"").arg(served).toUtf8()) &&
                  log.contains("\"served_by\":\"cli\""),
              "v2: the fake claude's served model is imported as the stream reported it");
        check(run(cli, {"factory", "record", "check", song}).code == 0, "v2: the record checks clean");

        const QString runSwap = d + "/run-v2swap";
        QStringList swapArgs = {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool1.json", "--run", runSwap, "--fake-claude", fake};
        Out planSwap = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool1.json", "--run", runSwap});
        (void)run(ws, {"factory", "consent", "--run", runSwap, "--plan-sha256", planSha(planSwap.out)});
        (void)run(ws, {"factory", "usage", "--run", runSwap, "--five-hour", "10", "--weekly", "20"});
        (void)run(ws, swapArgs, "model_swap.jsonl");
        const QJsonObject r4 = record(runSwap, 1, 1);
        check(!r4.isEmpty() && r4.value("reply_sha256").toString().isEmpty(), "model swap: no reply is kept as ok");
        const QString song2 = d + "/song-v2-swap";
        (void)run(cli, {"factory", "record", "init", song2, "--header", d + "/h2.json"});
        (void)run(cli, QStringList{"factory", "record", "event", song2, "--kind", "send", "--data", d + "/send.json"} + tool);
        write(song2 + "/reply.txt", "x");
        Out swap = run(cli, QStringList{"factory", "record", "event", song2, "--kind", "result", "--attempt",
                                        runSwap + "/cells/001/attempt-1/record.json", "--file", "reply.txt"} + tool);
        check(swap.code == 5 && swap.err.contains("factory.record_attempt"), "v2: a model swap attempt is refused for import");
        write(song2 + "/reply.txt", read(d + "/runCut/cells/001/attempt-1/reply.txt"));  // MG-3912
        Out cutImport = run(cli, QStringList{"factory", "record", "event", song2, "--kind", "result", "--attempt",
                                             d + "/runCut/cells/001/attempt-1/record.json", "--file", "reply.txt"} + tool);
        check(cutImport.code == 5 && cutImport.err.contains("factory.record_attempt") && cutImport.err.contains("cut off"),
              "v2: a cut-off attempt is refused for import");
        const QString contDir = d + "/runEnded-factory_continued_line_end/cells/001/attempt-1";
        write(song2 + "/reply.txt", read(contDir + "/reply.txt"));
        Out contImport = run(cli, QStringList{"factory", "record", "event", song2, "--kind", "result", "--attempt", contDir + "/record.json",
                                              "--file", "reply.txt"} + tool);
        check(contImport.code == 5 && contImport.err.contains("factory.record_attempt") && contImport.err.contains("continued"),
              "v2: a continued attempt is refused for import");
    }

    // MG-3912: the import of a joined attempt needs the joined text
    {
        const QString a = d + "/runMoreLineEnd/cells/001/attempt-1", song = d + "/song-v2-joined";
        const QStringList tool = {"--author-kind", "tool", "--author", "midigenesis", "--author-version", "0"};
        (void)run(cli, {"factory", "record", "init", song, "--header", d + "/h2.json"});
        (void)run(cli, QStringList{"factory", "record", "event", song, "--kind", "send", "--data", d + "/send.json"} + tool);
        const QStringList result = QStringList{"factory", "record", "event", song, "--kind", "result", "--attempt", a + "/record.json", "--file", "reply.txt"} + tool;
        write(song + "/reply.txt", read(a + "/reply.txt"));
        const Out part = run(cli, result);
        check(part.code == 5 && part.err.contains("factory.record_attempt_mismatch") && part.err.contains("joined.txt"), "v2: the last part alone is refused");
        write(song + "/reply.txt", read(a + "/joined.txt"));
        check(run(cli, result).code == 0 && read(song + "/events.jsonl").contains("\"joined_reply\":true"), "v2: the joined text is imported and marked");
    }

    // MG-4119 FR-016: only a finished answer is filed as an ok result. One attempt of the runner for each other class, then a class
    // that this program does not know and a record that never ended.
    {
        const QStringList tool = {"--author-kind", "tool", "--author", "midigenesis", "--author-version", "0"};
        QByteArray atMax = read(QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/safety_stop_retry_text.jsonl")).trimmed();  // the retry, then the output maximum
        atMax = atMax.left(atMax.lastIndexOf('\n') + 1) +
                read(QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/factory_limit_error.jsonl")).trimmed().split('\n').last().replace("fake-limit-error", "fake-safety-retry-text") + "\n";
        write(d + "/retryLimit.jsonl", atMax);
        (void)oneSong("runRetryLimit", "success.jsonl", more, {"FAKE_CLAUDE_FIXTURE=" + d + "/retryLimit.jsonl"});
        const QString whole = attempt("runRetryMarked");
        for (const QString& name : {QStringLiteral("newClass"), QStringLiteral("noClass")}) {
            check(QDir().mkpath(d + "/" + name), "a folder for a changed copy");
            QJsonObject rec = QJsonDocument::fromJson(read(whole + "/record.json")).object();
            if (name == "newClass") rec["class"] = "a_new_class"; else rec.remove("class");
            write(d + "/" + name + "/record.json", QJsonDocument(rec).toJson());
            write(d + "/" + name + "/reply.txt", read(whole + "/reply.txt"));
        }
        // The program's answer to the import of one attempt into a new song folder.
        const auto fileAttempt = [&](const QString& dir, const QString& song) {
            (void)run(cli, {"factory", "record", "init", song, "--header", d + "/h2.json"});
            (void)run(cli, QStringList{"factory", "record", "event", song, "--kind", "send", "--data", d + "/send.json"} + tool);
            write(song + "/reply.txt", QFile::exists(dir + "/reply.txt") ? read(dir + "/reply.txt") : QByteArray("x"));
            return run(cli, QStringList{"factory", "record", "event", song, "--kind", "result", "--attempt", dir + "/record.json", "--file", "reply.txt"} + tool);
        };
        struct Stopped {
            const char* cls;
            QString dir;
        };
        const Stopped stopped[] = {{"safety_stop", attempt("runSafety")},
                                   {"safety_retry_limit_reached", attempt("runRetryLimit")},
                                   {"safety_retried", attempt("runRetryHeld")},
                                   {"limit_reached", attempt("runLimitOne")},
                                   {"truncated", attempt("runCut")},
                                   {"continued", attempt("runEnded-factory_continued_line_end")},
                                   {"refused_by_model", run3 + "/cells/001/attempt-1"},
                                   {"malformed", run3 + "/cells/002/attempt-1"},
                                   {"timeout", run3 + "/cells/003/attempt-1"},
                                   {"other", d + "/run-v2swap/cells/001/attempt-1"},
                                   {"rate_limit", attempt("runThrottle")},
                                   {"spend", run1 + "/cells/002/attempt-1"},
                                   {"a_new_class", d + "/newClass"},
                                   {"", d + "/noClass"}};
        for (const Stopped& s : stopped) {
            const std::string name = *s.cls ? s.cls : "no class";
            const QString song = d + "/song-class-" + (*s.cls ? s.cls : "none");
            check(QJsonDocument::fromJson(read(s.dir + "/record.json")).object().value("class").toString() == s.cls, name + ": the attempt has this class");
            const Out no = fileAttempt(s.dir, song);
            check(no.code == 5 && no.err.contains("factory.record_attempt") && no.err.contains(*s.cls ? "class " + QString(s.cls) + ":" : QString("no class")) &&
                      read(song + "/events.jsonl").count("\"kind\":\"send\"") == 1 && !read(song + "/events.jsonl").contains("\"kind\":\"result\""),
                  name + ": refused by name, nothing is filed: " + no.err.toStdString());
        }
        const Out post = run(cli, {"factory", "post", d + "/newClass/reply.txt", "--dialect", "funk", "--song", d + "/newClassSong"});
        check(post.code != 0 && post.err.contains("factory.reply_incomplete") && post.err.contains("a_new_class") && !QDir(d + "/newClassSong").exists(),
              "a class that is not known is not built either: " + post.err.toStdString());

        const Out accepted = fileAttempt(attempt("runRetryText"), d + "/song-accepted"), marked = fileAttempt(whole, d + "/song-marked");
        const QByteArray filed = read(d + "/song-accepted/events.jsonl"), other = read(d + "/song-marked/events.jsonl");
        check(accepted.code == 0 && filed.contains("\"outcome\":\"ok\"") && filed.contains("\"accepted_by\":\"Person\"") && filed.contains("\"retries\":1"),
              "a second try that a person accepted is filed and keeps its mark: " + accepted.err.toStdString());
        check(marked.code == 0 && other.contains("\"retries\":1") && !other.contains("accepted_by"), "a marked answer keeps its mark, with no person's name");
        check(run(cli, {"factory", "record", "check", d + "/song-accepted"}).code == 0, "the filed record checks clean");
    }

    // MG-3912 T021: the marks of a joined song on its whole way: run, import, post, delivery and the index row. The runner writes
    // the attempts over the fake program. They are mock records, which the import refuses, so this test clears that one field in its
    // own copy; everything else in the record is the runner's.
    {
        const QString p = d + "/marks", fixtures = QStringLiteral(MG_CLAUDE_CLI_FIXTURES);
        check(QDir().mkpath(p), "the folder of the marks test");
        const QString sheetSha = QJsonDocument::fromJson(run(cli, {"factory", "sheets", "--show", "funk-chart3@1"}).out.toUtf8()).object().value("sha256").toString();
        write(p + "/arm.json", QStringLiteral(R"J({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high","max_tokens":8192,)J"
                                              R"J("cli_version":"0.0.0-fake (Claude Code)","allow_continuation":true,"sheet":"funk-chart3@1","sheet_sha256":"%1"})J")
                                   .arg(sheetSha).toUtf8());
        check(run(cli, {"factory", "pool", "--profile", "funk", "--count", "1", "--seed", "5", "--out", p + "/pool.json"}).code == 0, "a pool of one brief");
        const QString chart = QString::fromUtf8(read(fixtures + "/../chart/funk-002.mgchart").replace("\r\n", "\n"));
        const qsizetype endOfLine = chart.indexOf("PAT hornS"), inNote = chart.indexOf("M r 8 A5'") + 7;  // before a line; between "A" and "5'"
        check(endOfLine > 60 && inNote > 60 + 7 && chart.at(endOfLine - 1) == '\n' && chart.at(inNote) == '5', "the two cuts of the marks test");
        struct Case {
            const char* name;
            qsizetype cut;  // 0: one reply
            QString warning;
            qsizetype next;  // where the second reply begins
        };
        const qsizetype refrain = chart.indexOf("SECTION \"Refrain 1\""), verse = chart.indexOf("SECTION \"Verse 1\"");
        check(verse > 0 && refrain > verse, "the two sections of the marks test");
        const Case cases[] = {
            {"one", 0, "", 0},
            {"line_end", endOfLine, QStringLiteral("joined at a line end after line %1 of joined.txt").arg(chart.left(endOfLine).count('\n')), endOfLine},
            {"inside_line", inNote, QStringLiteral("joined inside line %1 (as sent)").arg(chart.left(inNote).count('\n') + 1), inNote},
            {"section_again", refrain, "", verse}};  // MG-4199 T017: the second reply begins with the section that the first ended with
        for (const Case& c : cases) {
            const std::string name = c.name;
            const QString folder = p + "/" + c.name, stream = p + "/" + c.name + ".jsonl", song = folder + "/songs/001";
            QByteArray lines;  // the fake program's stream with this chart in place of its own text
            int replies = 0;
            for (const QByteArray& line : read(fixtures + (c.cut ? "/factory_continued_in_line.jsonl" : "/factory_one_reply.jsonl")).split('\n')) {
                QJsonObject o = QJsonDocument::fromJson(line).object();
                if (o.isEmpty()) continue;
                QJsonObject message = o.value("message").toObject();
                QJsonArray content = message.value("content").toArray();
                const QString text = c.cut && replies == 0 ? chart.left(c.cut) : chart.mid(c.next);
                if (o.value("type").toString() == "assistant" && content.at(0).toObject().value("type").toString() == "text") {
                    content[0] = QJsonObject{{"type", "text"}, {"text", text}};
                    message["content"] = content;
                    o["message"] = message;
                    ++replies;
                }
                if (o.value("type").toString() == "result") o["result"] = chart.mid(c.next);
                lines += QJsonDocument(o).toJson(QJsonDocument::Compact) + "\n";
            }
            write(stream, lines);
            const QStringList planned = {"--arm", p + "/arm.json", "--pool", p + "/pool.json", "--run", folder};
            const Out planOut = run(ws, QStringList{"factory", "plan"} + planned);
            (void)run(ws, {"factory", "consent", "--run", folder, "--plan-sha256", planSha(planOut.out)});
            (void)run(ws, {"factory", "usage", "--run", folder, "--five-hour", "10", "--weekly", "20"});
            const Out sent = run(ws, QStringList{"factory", "run"} + planned + QStringList{"--fake-claude", fake}, "factory_one_reply.jsonl", {}, {},
                                 {"FAKE_CLAUDE_FIXTURE=" + stream});
            QJsonObject rec = record(folder, 1, 1);
            const QJsonObject joined = rec.value("joined").toObject(), seam = joined.value("seams").toArray().at(0).toObject();
            const std::string shown = (sent.out + sent.err + planOut.err).left(600).toStdString() + QJsonDocument(joined).toJson().left(600).toStdString();
            if (c.next != c.cut) {  // MG-4199: held with the section's name; every reply is kept, and a person can accept both copies
                const QString dir = folder + "/cells/001/attempt-1";
                const QByteArray kept = read(dir + "/stream.jsonl");
                check(rec.value("state").toString() == "held" && rec.value("code").toString() == "factory.seam_unresolved" &&
                          joined.value("note").toString().contains("SECTION \"Verse 1\"") && !QFile::exists(dir + "/joined.txt"),
                      name + ": a section that comes again holds the song: " + shown);
                check(read(dir + "/reply.txt") == chart.mid(c.next).toUtf8() && kept.count("\"type\":\"assistant\"") == lines.count("\"type\":\"assistant\""),
                      name + ": both replies are stored as they came");
                const QStringList accept = {"factory", "accept-join", "--run", folder, "--cell", "1"};
                const QByteArray both = (chart.left(c.cut) + chart.mid(c.next)).toUtf8();
                const QString bothSha = QString::fromLatin1(QCryptographicHash::hash(both, QCryptographicHash::Sha256).toHex());
                const Out yes = run(cli, accept + QStringList{"--author", "Person", "--joined-sha256", bothSha});
                check(yes.code == 0 && read(dir + "/joined.txt") == both, name + ": an accepted join holds the section twice: " + (yes.out + yes.err).toStdString());
                check(!QDir(folder + "/cells/001/attempt-2").exists(), name + ": nothing is sent again");
                continue;
            }
            check(rec.value("state").toString() == "replied" && rec.contains("joined") == (c.cut > 0), name + ": the runner takes the song: " + shown);
            if (c.cut) {
                check(seam.value("kind").toString() == c.name && read(attempt("marks/" + QString(c.name)) + "/joined.txt") == chart.toUtf8(),
                      name + ": the record names the kind of the seam and joined.txt is the whole song: " + shown);
            }
            if (c.cut == inNote) {
                const QString before = seam.value("before").toString(), after = seam.value("after").toString();
                check(before == chart.mid(inNote - 60, 60) && after == chart.mid(inNote, 60) && !seam.value("reason").toString().isEmpty(),
                      name + ": the attempt's record holds the 60 characters on each side: " + shown);
            }
            check(rec.value("mock").toBool(), name + ": a run over the fake program is a mock record");
            rec["mock"] = false;
            write(folder + "/cells/001/attempt-1/record.json", QJsonDocument(rec).toJson());

            const Out taken = run(cli, {"factory", "record", "from-cell", "--run", folder, "--cell", "1", "--song", song});
            check(taken.code == 0, name + ": imported: " + taken.err.toStdString());
            const QJsonObject from = QJsonDocument::fromJson(read(song + "/record.json")).object().value("from_cell").toObject();
            const QString kept = from.value("text").toObject().value("warnings").toArray().at(0).toString();
            check(from.value("joined_reply").toBool() == (c.cut > 0) && kept.contains(c.warning) && kept.isEmpty() == (c.cut == 0) &&
                      kept.contains("accepted by the BAR rule, version 3, not by a person") == (c.cut > 0) && taken.err.contains("warning: joined") == (c.cut > 0),
                  name + ": the song's header says how it was joined: " + kept.toStdString());
            check(QJsonDocument::fromJson(read(song + "/record.json")).object().value("schema").toString() == "mg.factory.song/2" &&
                      read(song + "/events.jsonl").contains("\"joined_reply\":true") == (c.cut > 0),
                  name + ": the song's result event has the mark");

            const Out post = run(cli, {"factory", "post", song + "/reply.txt", "--dialect", "funk", "--song", song, "--json"});
            const QJsonObject posted = QJsonDocument::fromJson(read(song + "/attempt-1/post.json")).object();
            check((post.code == 0 || post.code == 5) && posted.value("joined_reply").toBool() == (c.cut > 0) &&
                      posted.value("first_pass").toBool() == (c.cut == 0) && post.err.contains(c.warning),
                  name + ": the post has the mark: " + post.err.left(600).toStdString());
            const QJsonObject held = QJsonDocument::fromJson(run(cli, {"factory", "state", song, "--json"}).out.toUtf8()).object();
            for (const QJsonValue& reason : held.value("reasons").toArray()) {  // the judge's verdict on this chart is not under test
                write(p + "/override.json", QJsonDocument(QJsonObject{{"rule", reason.toObject().value("code")}, {"attempt", 1}}).toJson());
                (void)run(cli, {"factory", "record", "event", song, "--kind", "override", "--author-kind", "person", "--author", "dev", "--reason",
                                "test fixture", "--data", p + "/override.json"});
            }
            write(folder + "/index.csv", "sha256,path,note,bars\n");
            check(QDir().mkpath(folder + "/album"), "the album folder");
            const Out delivered = run(cli, {"factory", "deliver", song, "--album", folder + "/album", "--run", folder, "--idea", "Dev funk", "--index",
                                            folder + "/index.csv", "--index-root", folder, "--json"});
            const QString row = QString::fromUtf8(read(folder + "/index.csv")).section('\n', 1, 1);
            check(delivered.code == 0 && row.contains("not listened to") && row.contains("from several replies") == (c.cut > 0),
                  name + ": the index note says it: " + (row + delivered.err).toStdString());

            if (c.cut == 0) continue;  // MG-3912 FR-023: a person accepts a join that the runner made, at a line end or inside a line
            const QByteArray untouched = read(folder + "/cells/001/attempt-1/record.json");
            const QStringList accept = {"factory", "accept-join", "--run", folder, "--cell", "1"};
            const Out seen = run(cli, accept);
            const QString joinedSha = joined.value("sha256").toString();
            check(seen.code == 0 && seen.out.contains("<<SEAM>>") && seen.out.contains(joinedSha) && !QFile::exists(folder + "/cells/001/attempt-1/acceptance.json"),
                  name + ": the join is shown with its seam: " + (seen.out + seen.err).toStdString());
            check(run(cli, accept + QStringList{"--author", "Person", "--joined-sha256", QString(64, 'a')}).code != 0 &&
                      !QFile::exists(folder + "/cells/001/attempt-1/acceptance.json"),
                  name + ": another sha256 accepts nothing");
            const Out yes = run(cli, accept + QStringList{"--author", "Person", "--joined-sha256", joinedSha});
            const QString second = folder + "/songs/002";
            const Out accepted = run(cli, {"factory", "record", "from-cell", "--run", folder, "--cell", "1", "--song", second});
            const QJsonObject text = QJsonDocument::fromJson(read(second + "/record.json")).object().value("from_cell").toObject().value("text").toObject();
            const QString want = QStringLiteral("joined at line %1 of joined.txt, accepted by Person").arg(chart.left(c.cut).count('\n') + 1);
            check(yes.code == 0 && accepted.code == 0 && text.value("accepted_by").toString() == "Person" && text.value("sha256").toString() == joinedSha &&
                      text.value("warnings").toArray().at(0).toString() == want && accepted.err.contains(want) && !accepted.err.contains("not by a person"),
                  name + ": an accepted join names the person at the import: " + (yes.err + accepted.err).toStdString());
            check(read(folder + "/cells/001/attempt-1/record.json") == untouched, name + ": the acceptance leaves the attempt's record as it was");
        }

        // MG-4210: a cell list, the dialect given once at factory plan, and a song that is cut inside a line
        write(p + "/list-arm.json", R"J({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high","max_tokens":8192,)J"
                                    R"J("cli_version":"0.0.0-fake (Claude Code)","allow_continuation":true})J");
        write(p + "/list.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a short funk song","seed":1}]})");
        const QString plannedRun = p + "/planned";
        const QStringList list = {"--arm", p + "/list-arm.json", "--pool", p + "/list.json", "--run", plannedRun};
        const Out planFunk = run(ws, QStringList{"factory", "plan"} + list + QStringList{"--dialect", "funk"});
        check(planFunk.code == 0 && planFunk.out.contains("\ndialect funk\n") &&
                  QJsonDocument::fromJson(read(plannedRun + "/run.json")).object().value("dialect").toString() == "funk",
              "factory plan writes the dialect into the plan and prints it: " + planFunk.err.toStdString());
        (void)run(ws, {"factory", "consent", "--run", plannedRun, "--plan-sha256", planSha(planFunk.out)});
        (void)run(ws, {"factory", "usage", "--run", plannedRun, "--five-hour", "10", "--weekly", "20"});
        const QStringList go = QStringList{"factory", "run"} + list + QStringList{"--fake-claude", fake};
        for (const QStringList& extra : {QStringList{}, QStringList{"--detach"}}) {
            const Out other = run(ws, go + QStringList{"--dialect", "industrial"} + extra, "factory_one_reply.jsonl", {}, {},
                                  {"FAKE_CLAUDE_FIXTURE=" + p + "/inside_line.jsonl"});
            check(other.code == 2 && other.err.contains("factory.dialect_changed") && other.err.contains("dialect funk, not industrial") &&
                      !QDir(plannedRun + "/cells/001/attempt-1").exists(),
                  "another dialect than the approved one is refused before anything is sent: " + (other.out + other.err).toStdString());
        }
        const Out joinedRun = run(ws, go, "factory_one_reply.jsonl", {}, {}, {"FAKE_CLAUDE_FIXTURE=" + p + "/inside_line.jsonl"});
        const QJsonObject listRec = record(plannedRun, 1, 1);
        check(joinedRun.code == 4 && joinedRun.out.contains("factory.usage_unsettled") && listRec.value("state").toString() == "replied" && read(plannedRun + "/cells/001/attempt-1/joined.txt") == chart.toUtf8(),
              "factory run without --dialect joins the cut song in the planned dialect: " + (joinedRun.out + joinedRun.err).left(600).toStdString() +
                  QJsonDocument(listRec.value("joined").toObject()).toJson().left(600).toStdString());

        // MG-4251: the plan names the checks that hold a joined song; the held text is shown with the reason and a person accepts it
        {
            const QString folder = p + "/signs", dir = folder + "/cells/001/attempt-1", first = "SONG \"Signs\"\nTEMPO 100\nMETRE 4/4\n\nPAT bassA BASS\nBAR 1\nM @90 A1 16\n",
                          second = "BAR 2\nM @88 C2 16\nBAR 3\nM @92 D2 16\n\nSECTION \"A\" bars=4\n1-4 bassA\n\nEND OF SONG\n";
            QByteArray lines;
            int replies = 0;
            for (const QByteArray& line : read(fixtures + "/factory_continued_in_line.jsonl").split('\n')) {
                QJsonObject o = QJsonDocument::fromJson(line).object();
                if (o.isEmpty()) continue;
                QJsonObject message = o.value("message").toObject();
                QJsonArray content = message.value("content").toArray();
                if (o.value("type").toString() == "assistant" && content.at(0).toObject().value("type").toString() == "text") {
                    content[0] = QJsonObject{{"type", "text"}, {"text", replies++ == 0 ? first : second}};
                    message["content"] = content;
                    o["message"] = message;
                }
                if (o.value("type").toString() == "result") o["result"] = second;
                lines += QJsonDocument(o).toJson(QJsonDocument::Compact) + "\n";
            }
            write(p + "/signs.jsonl", lines);
            write(p + "/signs-arm.json", read(p + "/list-arm.json").replace("\"allow_continuation\":true", "\"allow_continuation\":true,\"join_checks\":[\"part_length\",\"drum_rows\"]"));
            const QStringList planned = {"--arm", p + "/signs-arm.json", "--pool", p + "/list.json", "--run", folder};
            const QString shown = "join checks that hold a song: part_length, drum_rows\n";
            const Out planOut = run(ws, QStringList{"factory", "plan"} + planned + QStringList{"--dialect", "funk"});
            const Out consent = run(ws, {"factory", "consent", "--run", folder, "--plan-sha256", planSha(planOut.out)});
            check(planOut.code == 0 && consent.code == 0 && planOut.out.contains(shown) && consent.out.contains(shown) && !planFunk.out.contains("join checks"),
                  "plan and consent name the checks that hold a song: " + (planOut.out + planOut.err + consent.out).toStdString());
            (void)run(ws, {"factory", "usage", "--run", folder, "--five-hour", "10", "--weekly", "20"});
            const Out sent = run(ws, QStringList{"factory", "run"} + planned + QStringList{"--fake-claude", fake}, "factory_one_reply.jsonl", {}, {},
                                 {"FAKE_CLAUDE_FIXTURE=" + p + "/signs.jsonl"});
            const QJsonObject rec = record(folder, 1, 1), joined = rec.value("joined").toObject();
            const QByteArray whole = (first + second).toUtf8();
            check(rec.value("state").toString() == "held" && rec.value("code").toString() == "factory.seam_unresolved" && read(dir + "/joined-held.txt") == whole &&
                      joined.value("note").toString().contains("join check part_length, line 5"),
                  "a part of 3 bars on 4 holds the song: " + (sent.out + sent.err).left(600).toStdString() + QJsonDocument(joined).toJson().left(900).toStdString());
            const QStringList accept = {"factory", "accept-join", "--run", folder, "--cell", "1"};
            const Out seen = run(cli, accept);
            const QString heldSha = QString::fromLatin1(QCryptographicHash::hash(whole, QCryptographicHash::Sha256).toHex());
            check(seen.code == 0 && seen.out.startsWith("held: a line may be missing or doubled at the cut (join check part_length") && seen.out.contains(heldSha),
                  "accept-join says why it is held: " + (seen.out + seen.err).toStdString());
            const Out yes = run(cli, accept + QStringList{"--author", "Person", "--joined-sha256", heldSha});
            check(run(cli, {"factory", "record", "init", folder + "/songs/001", "--header", d + "/h2.json"}).code == 0, "a song folder for the held song");
            const Out post = run(cli, {"factory", "post", dir + "/reply.txt", "--dialect", "funk", "--song", folder + "/songs/001"});
            check(post.err.contains("warning: join check part_length, line 5") && post.err.contains("accepted by Person"),
                  "factory post still names the sign, beside the person: " + (post.out + post.err).left(600).toStdString());
            check(yes.code == 0 && read(dir + "/joined.txt") == whole && !QDir(folder + "/cells/001/attempt-2").exists(), "accepted as shown, nothing is sent again: " + yes.err.toStdString());
            for (const Out* o : {&consent, &sent, &seen, &yes, &post})  // the plan prints the request itself, which may use the word
                check(!(o->out + o->err).contains("complete"), "no command says that a joined song is complete: " + (o->out + o->err).left(900).toStdString());
        }

        // MG-4119 FR-016: an answer of Claude Code's own second try becomes a song only after a person accepts it, and keeps its mark.
        {
            const QString folder = p + "/retried", dir = folder + "/cells/001/attempt-1", song = folder + "/songs/001";
            const QByteArray quoted = QJsonDocument(QJsonArray{chart}).toJson(QJsonDocument::Compact);
            write(p + "/retried.jsonl", read(fixtures + "/safety_stop_retry_text.jsonl")
                                            .replace(R"("SONG \"Planted\"\nTEMPO 100\nSECTION A\nEND OF SONG\n")", quoted.mid(1, quoted.size() - 2)));
            const QStringList planned = {"--arm", p + "/arm.json", "--pool", p + "/pool.json", "--run", folder};
            (void)run(ws, {"factory", "consent", "--run", folder, "--plan-sha256", planSha(run(ws, QStringList{"factory", "plan"} + planned).out)});
            (void)run(ws, {"factory", "usage", "--run", folder, "--five-hour", "10", "--weekly", "20"});
            (void)run(ws, QStringList{"factory", "run"} + planned + QStringList{"--fake-claude", fake}, "factory_one_reply.jsonl", {}, {},
                      {"FAKE_CLAUDE_FIXTURE=" + p + "/retried.jsonl"});
            QJsonObject rec = record(folder, 1, 1);
            check(rec.value("class").toString() == "safety_retried" && read(dir + "/reply.txt") == chart.toUtf8(), "the second try holds the whole song");
            rec["mock"] = false;
            write(dir + "/record.json", QJsonDocument(rec).toJson());
            const QStringList take = {"factory", "record", "from-cell", "--run", folder, "--cell", "1", "--song", song};
            const Out early = run(cli, take);
            check(early.code == 5 && early.err.contains("factory.from_cell_refused") && early.err.contains("class safety_retried") && !QDir(song).exists(),
                  "from-cell refuses it before a person accepts it: " + early.err.toStdString());
            const Out yes = run(cli, {"factory", "accept-retry", "--run", folder, "--cell", "1", "--author", "Person", "--reply-sha256", rec.value("reply_sha256").toString()});
            const Out taken = run(cli, take);
            const QJsonObject mark = QJsonDocument::fromJson(read(song + "/record.json")).object().value("from_cell").toObject().value("safety_stop").toObject();
            check(yes.code == 0 && taken.code == 0 && mark.value("accepted_by").toString() == "Person" && mark.value("retries").toInt() == 1 &&
                      read(song + "/events.jsonl").contains("\"accepted_by\":\"Person\"") && read(song + "/reply.txt") == chart.toUtf8(),
                  "after it the song is imported and keeps its mark: " + (yes.err + taken.err).toStdString());
            const Out post = run(cli, {"factory", "post", song + "/reply.txt", "--dialect", "funk", "--song", song, "--json"});
            check((post.code == 0 || post.code == 5) && QFile::exists(song + "/attempt-1/post.json"), "and it is built: " + post.err.left(600).toStdString());
        }
    }

    // MG-3669: --detach (mock route): the command returns at once and the runner finishes the run on its own.
    write(d + "/mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"m\"\nEND OF SONG\n"}})");
    write(d + "/mockarm.json", R"({"schema":"mg.factory.arm/1","route":"mock","model":"m","mock":"mock.json"})");
    const QString run4 = d + "/run4";
    const QStringList four = {"factory", "run", "--arm", d + "/mockarm.json", "--pool", d + "/pool.json", "--run", run4, "--detach"};
    QElapsedTimer started;
    started.start();
    Out det = run(ws, four);
    check(det.code == 0 && det.out.contains("runner pid ") && det.out.contains("factory watch --run") && started.elapsed() < 5000,
          "--detach returns at once with the runner's process number and the watch command");
    auto stateOf = [&](const QString& r) {
        return QJsonDocument::fromJson(read(r + "/status.json")).object().value("state").toString();
    };
    for (int i = 0; i < 600 && stateOf(run4) != "done"; ++i) QThread::msleep(100);
    check(stateOf(run4) == "done" && record(run4, 3, 1).value("state").toString() == "replied", "the detached runner finished the run");
    Out w4 = run(ws, {"factory", "watch", "--run", run4, "--once"});
    check(w4.code == 0 && w4.out.contains("counts: replied 3") && w4.out.contains("\trunner_end\t"), "watch --once: done (exit 0)");
    check(w4.out.contains("completion: delivered 3 of 3 (100%); target 80% unattended: met"),
          "decision 207: the detached run is unattended (80% target) and met");
    Out nodetach = run(cli, {"factory", "run", "--arm", d + "/mockarm.json", "--pool", d + "/pool.json", "--run", d + "/run5", "--detach"});
    check(nodetach.code == 7 && nodetach.err.contains("midigenesis_ws"), "the Qt-free program refuses --detach (exit 7)");
    // Lead decision: an MG-3653 brief pool (mg.factory.pool/1) is read as cells; any other schema is refused by name.
    Out bp = run(cli, {"factory", "pool", "--profile", "funk", "--count", "3", "--seed", "7", "--out", d + "/briefs.json"});
    check(bp.code == 0, "MG-3653 writes a brief pool");
    Out bplan = run(cli, {"factory", "plan", "--arm", d + "/mockarm.json", "--pool", d + "/briefs.json", "--run", d + "/runB"});
    const QJsonObject pinB = QJsonDocument::fromJson(read(d + "/runB/run.json")).object();
    const QString fileSha = QString::fromLatin1(QCryptographicHash::hash(read(d + "/briefs.json"), QCryptographicHash::Sha256).toHex());
    check(bplan.code == 0 && pinB.value("pool_schema").toString() == "mg.factory.pool/1" &&
              pinB.value("pool_sha256").toString() == fileSha && pinB.value("cells").toArray().size() == 3 &&
              read(d + "/runB/cells/001/request.txt").contains("Every field below is binding."),
          "a brief pool becomes 3 cells; the run pins its schema and file sha256");
    write(d + "/odd.json", R"({"schema":"mg.factory.something/9","cells":[]})");
    Out odd = run(cli, {"factory", "plan", "--arm", d + "/mockarm.json", "--pool", d + "/odd.json", "--run", d + "/runOdd"});
    check(odd.code == 2 && odd.err.contains("factory.pool_schema") && !QDir(d + "/runOdd").exists(), "an unknown pool schema is refused by name");
    Out att = run(ws, {"factory", "status", "--run", run4, "--attention"});
    check(att.code == 0 && att.out.contains("nothing needs a person"), "a finished run: nothing needs a person");

    // MG-3669: a hung call (silent) in a detached runner: watch reports one stall (exit 6) and changes nothing.
    const QString run6 = d + "/run6";
    Out plan6 = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool1.json", "--run", run6});
    (void)run(ws, {"factory", "consent", "--run", run6, "--plan-sha256", planSha(plan6.out)});
    QThread::msleep(1100);
    (void)run(ws, {"factory", "usage", "--run", run6, "--five-hour", "10", "--weekly", "20"});
    Out det6 = run(ws, {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool1.json", "--run", run6, "--fake-claude", fake,
                        "--fake-wall-limit-ms", "15000", "--fake-no-output-ms", "500", "--detach"},
                   {}, "silent_hang");
    check(det6.code == 0, "the hung run is detached");
    for (int i = 0; i < 100 && !QDir(run6 + "/cells/001/attempt-1").exists(); ++i) QThread::msleep(100);
    QThread::msleep(4000);
    Out w6 = run(ws, {"factory", "watch", "--run", run6, "--once", "--stall-seconds", "3"});
    check(w6.code == 6 && w6.out.split("STALL ").size() == 2, "watch: one STALL line, exit 6");
    Out a6 = run(ws, {"factory", "status", "--run", run6, "--attention", "--stall-seconds", "3"});
    check(a6.out.contains("no attempt started or ended"), "attention lists the stall");
    // MG-4200 T012: the message is there (the stall above ignores its entry), and `factory status` ends with 0 as before. The start is set
    // back by 370 s in the attempt's record, because the command reads the real clock.
    {
        QJsonObject back = record(run6, 1, 1);
        back["started_at"] = back.value("started_at").toInteger() - 370;
        write(run6 + "/cells/001/attempt-1/record.json", QJsonDocument(back).toJson());
        const Out told = run(ws, {"factory", "status", "--run", run6});
        const Out toldJson = run(ws, {"factory", "status", "--run", run6, "--json"});
        const QJsonObject c = QJsonDocument::fromJson(toldJson.out.toUtf8()).object().value("cells").toArray().at(0).toObject();
        check(read(run6 + "/events.log").count("\tno_output\t1\t1\t") == 1 && told.code == 0 && toldJson.code == 0 &&
                  told.out.contains("1 sending (live)") && told.out.contains("no output for 6 min since the start") &&
                  c.value("state").toString() == "sending" && c.value("no_output_seconds").toInteger() >= 370,
              "factory status names the silent send and ends with 0: " + (told.out + told.err + toldJson.out).left(900).toStdString());
    }
    for (int i = 0; i < 300 && stateOf(run6) == "running"; ++i) QThread::msleep(100);  // the wall limit ends the call
    check(record(run6, 1, 1).value("class").toString() == "timeout" && !QDir(run6 + "/cells/001/attempt-2").exists(),
          "the hung call ended at its wall limit as uncertain; nothing resent");

    // MG-3719: a sheet arm whose cells carry a system text (the X3/X4 shape). The program receives the system text, a
    // blank line and the request; the factory route's transmit check composes its expected bytes the same way.
    {
        Out sheets = run(cli, {"factory", "sheets"});
        QString sheetName, sheetSha;
        for (const QString& line : sheets.out.split('\n')) {
            const QStringList f = line.trimmed().split(' ', Qt::SkipEmptyParts);  // name dialect chart N placement sha256
            if (f.size() == 6 && f[1] == "funk" && f[4] == "system") {
                sheetName = f[0];
                sheetSha = f[5];
                break;
            }
        }
        check(!sheetName.isEmpty() && sheetSha.size() == 64, "a built-in funk sheet with a system placement is listed");
        Out shown = run(cli, {"factory", "sheets", "--show", sheetName});
        const QString systemText = QJsonDocument::fromJson(shown.out.toUtf8()).object().value("system").toString();
        check(!systemText.isEmpty(), "the sheet carries a system text");
        write(d + "/sheetarm.json", QString::fromUtf8(R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                                                   R"J("max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)","sheet":"%1","sheet_sha256":"%2"})J")
                                        .arg(sheetName, sheetSha)
                                        .toUtf8());
        check(run(cli, {"factory", "pool", "--profile", "funk", "--count", "2", "--seed", "11", "--out", d + "/sheetpool.json"}).code == 0,
              "a two-brief pool for the sheet arm");
        const QString runS = d + "/runS";
        Out planS = run(ws, {"factory", "plan", "--arm", d + "/sheetarm.json", "--pool", d + "/sheetpool.json", "--run", runS});
        const QByteArray sys1 = read(runS + "/cells/001/system.txt");
        check(planS.code == 0 && !sys1.isEmpty() && sys1 == systemText.toUtf8(), "the plan freezes the sheet's system text per cell");
        // AC-4: the dry run prints the system text, exactly, between marker lines, before the outbound request block.
        // Text-mode output on Windows turns each line end into CR LF; compare with LF line ends on both sides.
        const QString sheetPlanText = QString(planS.out).replace("\r\n", "\n");
        const QString sysBlock = QStringLiteral("cell 1 system text (exact bytes, between the lines):\n-----\n") +
                                 QString::fromUtf8(sys1).replace("\r\n", "\n") + "\n-----\n";
        const qsizetype sysAt = sheetPlanText.indexOf(sysBlock), reqAt = sheetPlanText.indexOf("cell 1 outbound text");
        check(sysAt >= 0 && reqAt > sysAt, "AC-4: the plan prints cell 1's system text before its request text");
        check(!plan.out.contains("system text (exact bytes"), "a plan without system text prints no system block");
        (void)run(ws, {"factory", "consent", "--run", runS, "--plan-sha256", planSha(planS.out)});
        (void)run(ws, {"factory", "usage", "--run", runS, "--five-hour", "10", "--weekly", "20"});
        const QStringList runSArgs = {"factory", "run", "--arm", d + "/sheetarm.json", "--pool", d + "/sheetpool.json", "--run", runS,
                                      "--jobs", "1", "--fake-claude", fake};
        Out sent = run(ws, runSArgs, "success.jsonl");
        const QJsonObject rs = record(runS, 1, 1);
        check(!sent.out.contains("factory.transmit_mismatch") && rs.value("state").toString() == "replied",
              "AC-1: a cell with a system text reaches the program and completes");
        check(rs.value("bench").toObject().value("reached_model").toBool(false) && !rs.value("model_served").toString().isEmpty(),
              "AC-1: reached_model true and the served model the stream reported");
        // AC-3: an API-key variable refuses before the start; the record claims no model, no served model and no tokens.
        QThread::msleep(1100);
        (void)run(ws, {"factory", "usage", "--run", runS, "--five-hour", "10", "--weekly", "20"});
        Out keyed = run(ws, runSArgs, "success.jsonl", {}, {}, {"ANTHROPIC_API_KEY=sk-test-not-a-key"});
        const QJsonObject rk = record(runS, 2, 1);
        check(rk.value("code").toString() == "cli.api_key_env", "AC-3: an API-key variable refuses the send (cli.api_key_env)");
        check(!rk.value("bench").toObject().value("reached_model").toBool(true) && rk.value("model_served").toString().isEmpty() &&
                  rk.value("usage").toObject().value("input_tokens").toInt(-1) == 0 && rk.value("usage").toObject().value("output_tokens").toInt(-1) == 0,
              "AC-3: a preflight refusal records reached_model false, no model_served and 0 tokens");
        (void)keyed;
    }

    // MG-3719 AC-2 / AC-3 (in process): inside a run the route builds both sides from the same pinned request, so a
    // changed system text or request is reached at the invoker with the route's own check built from the plan.
    {
        using namespace mg::test::cli;
        mg::ai::StructuredRequest planned;
        planned.model = "claude-opus-5-5";
        planned.system = "SYSTEM S\n";
        planned.content = mg::ai::SongContent::noSong();  // MG-4338: words of this test
        planned.turns.push_back(mg::ai::ChatTurn{"user", "USER U", {}, {}, {}});
        mg::qt::ClaudeCliConfig cliBase;
        cliBase.program = fakeProgram();
        cliBase.programPrefixArgs = {fakeName()};
        cliBase.timeoutMs = 20000;
        cliBase.idleTimeoutMs = 10000;
        cliBase.environmentSource = cleanEnvironment;
        cliBase.extraEnv = {{"FAKE_CLAUDE_FIXTURE", fixture("success.jsonl").toStdString()}};
        auto invoke = [&](const std::string& system, const std::string& user) {
            mg::qt::ClaudeCliConfig c = cliBase;
            c.checkTransmitted = mg::qt::makeFactoryTransmitCheck(planned);
            mg::ai::CliInvocation inv;
            inv.model = "claude-opus-5-5";
            inv.systemPrompt = system;
            inv.support.helpNotAsked = true;  // MG-4116: no help is asked in this test
            return mg::qt::runClaudeCli(c, inv, user, nullptr);
        };
        const auto same = invoke("SYSTEM S\n", "USER U");
        check(same.started && same.failure.kind == mg::ai::FailureKind::None, "AC-2: the planned system text and request pass the check and start");
        const auto sysChanged = invoke("SYSTEM S2\n", "USER U");
        check(!sysChanged.started && sysChanged.failure.code == "factory.transmit_mismatch",
              "AC-2: a changed system text is refused with factory.transmit_mismatch before the start");
        const auto userChanged = invoke("SYSTEM S\n", "USER U2");
        check(!userChanged.started && userChanged.failure.code == "factory.transmit_mismatch", "AC-2: a changed request is refused before the start");
        const auto sysDropped = invoke("", "USER U");
        check(!sysDropped.started && sysDropped.failure.code == "factory.transmit_mismatch", "AC-2: a dropped system text is refused before the start");
        check(mg::ai::cliTransmittedText("", "U") == "U" && mg::ai::cliTransmittedText("S\n", "U") == "S\n\n\nU",
              "the composition rule: no system text, the request alone; otherwise system, blank line, request, no trimming");

        // AC-3 at the provider: a transmit mismatch claims no start, no served model and no tokens; a started run names
        // the model its stream reported.
        auto provider = [&](const mg::ai::StructuredRequest& plan) {
            mg::qt::ClaudeCodeCliConfig pc;
            pc.run = cliBase;
            pc.run.checkTransmitted = mg::qt::makeFactoryTransmitCheck(plan);
            pc.model = QStringLiteral("claude-opus-5-5");
            pc.support.helpNotAsked = true;  // MG-4116: no help is asked in this test
            pc.consent = [] { return true; };
            pc.fake = true;
            return pc;
        };
        mg::ai::StructuredRequest other = planned;
        other.system = "SYSTEM OTHER";
        mg::qt::ClaudeCodeCliProvider refused(provider(other));
        const auto rr = refused.send(planned);
        check(rr.failure.code == "factory.transmit_mismatch" && !refused.lastStarted() && refused.lastStreamModel().empty() &&
                  rr.usage.inputTokens == 0 && rr.usage.outputTokens == 0,
              "AC-3: a transmit mismatch: not started, no served model, 0 tokens");
        mg::qt::ClaudeCodeCliProvider ok(provider(planned));
        const auto ro = ok.send(planned);
        check(ro.ok && ok.lastStarted() && !ok.lastStreamModel().empty(), "a started send names the model its stream reported");

        // MG-3930: stream.jsonl cannot be written (a folder stands there): the replies come from memory, none is lost.
        mg::qt::FactoryCliRouteFacts f;
        f.program.program = fake;
        f.program.prefixArgs = cliBase.programPrefixArgs;
        f.program.fake = true;
        f.program.cliVersion = "0.0.0-fake (Claude Code)";
        f.program.environmentSource = cliBase.environmentSource;
        f.program.extraEnv = cliBase.extraEnv;
        f.program.extraEnv["FAKE_CLAUDE_FIXTURE"] = std::string(MG_CLAUDE_CLI_FIXTURES) + "/factory_continued_line_end.jsonl";
        f.model = "claude-opus-5-5";
        f.timeoutMs = 60000;
        f.allowContinuation = true;
        auto route = mg::qt::makeFactoryCliRoute(std::move(f));
        auto sender = route->makeSender();
        std::vector<int> seen;
        sender->onContinuation = [&](int n) { seen.push_back(n); };
        for (const bool blocked : {true, false}) {
            const QString folder = d + (blocked ? "/blocked" : "/free");
            check(QDir().mkpath(blocked ? folder + "/stream.jsonl" : folder), "a planted folder");
            const auto sent = sender->send(planned, std::filesystem::path(folder.toStdWString()));
            check(sent.response.ok && sent.streamUnsaved == blocked && sent.turns.size() == 2 && sent.facts && sent.facts->replies.size() == 2,
                  std::string(blocked ? "a stream that cannot be stored: both replies are still known" : "a stored stream: the same facts") + ": " +
                      sent.response.failure.code + " " + sent.response.failure.message);
        }
        check(seen == std::vector<int>{1, 1}, "each call reports its continuation once");

        // MG-3930 T005: the same failure in a whole run: both replies are joined from memory, the cell is held, the run stops
        namespace fac = mg::ai::factory;
        struct Blocked : fac::RouteSender {  // a folder stands where the route must write stream.jsonl
            std::unique_ptr<fac::RouteSender> inner;
            fac::SendOutcome send(const mg::ai::StructuredRequest& req, const std::filesystem::path& dir) override {
                std::filesystem::create_directories(dir / "stream.jsonl");
                return inner->send(req, dir);
            }
        };
        struct BlockedRoute : fac::Route {  // without the subscription guard: consent and usage are not under test
            fac::Route& inner;
            explicit BlockedRoute(fac::Route& r) : inner(r) {}
            std::string name() const override { return inner.name(); }
            bool isMock() const override { return inner.isMock(); }
            bool usesSubscriptionGuard() const override { return false; }
            mg::Json identity() const override { return inner.identity(); }
            std::unique_ptr<fac::RouteSender> makeSender() override {
                auto s = std::make_unique<Blocked>();
                s->inner = inner.makeSender();
                return s;
            }
        };
        const auto arm = fac::parseArm(mg::Json::parse(read(d + "/arm-more.json").toStdString()).value(), std::filesystem::path());
        const auto cells = fac::parsePool(mg::Json::parse(read(d + "/pool.json").toStdString()).value());
        fac::RunOptions o;
        o.runDir = std::filesystem::path((d + "/runBlocked").toStdWString());
        o.jobs = 1;
        const auto res = fac::runFactory(arm.value(), cells.value(), "pool-sha",
                                         [&](const fac::Arm&, const std::filesystem::path&) -> mg::Result<std::unique_ptr<fac::Route>> {
                                             return std::unique_ptr<fac::Route>(new BlockedRoute(*route));
                                         }, o);
        const QJsonObject rec = record(d + "/runBlocked", 1, 1);
        const QJsonObject lost = rec.value("unsaved").toArray().at(0).toObject();
        const std::string shown = QJsonDocument(rec).toJson().left(1500).toStdString();
        check(rec.value("joined").toObject().value("resolved").toBool() &&
                  read(d + "/runBlocked/cells/001/attempt-1/joined.txt") == "SONG \"Planted\"\nTEMPO 100\nSECTION A\nEND OF SONG\n",
              "stream.jsonl cannot be stored: both replies are joined from memory: " + shown);
        check(rec.value("state").toString() == "held" && rec.value("code").toString() == "factory.reply_unsaved" && rec.value("unsaved").toArray().size() == 1 &&
                  lost.value("file").toString() == "stream.jsonl" && lost.value("replies").toArray().size() == 2,
              "and the cell is held with the text of both replies in its record: " + shown);
        check(res.ok() && res.value().state == "stopped" && res.value().code == "factory.reply_unsaved" && !QDir(d + "/runBlocked/cells/002/attempt-1").exists(),
              "and the run stops before the next song");

        // MG-4116: Claude Code updates itself between two songs of one run, and the new program does not list a needed flag:
        // the song after the update is refused by name before the program starts, and the run stops there.
        // MG-4369: the new program's help is read from helpFile (FAKE_CLAUDE_HELP_FILE): --help runs with the child
        // environment of a send, so a variable of this process would not reach it.
        const QString helpFile = d + "/update-help.txt";
        struct Updating : fac::RouteSender {
            std::unique_ptr<fac::RouteSender> inner;
            QString program, helpFile;
            int sends = 0;
            fac::SendOutcome send(const mg::ai::StructuredRequest& req, const std::filesystem::path& dir) override {
                if (++sends == 2) {  // other bytes under the same path
                    QFile f(program);
                    if (f.open(QIODevice::Append)) (void)f.write("updated");
                    QFile h(helpFile);
                    if (h.open(QIODevice::WriteOnly | QIODevice::Truncate)) (void)h.write("no_flag:--no-session-persistence");
                }
                return inner->send(req, dir);
            }
        };
        struct UpdatingRoute : fac::Route {
            fac::Route& inner;
            QString program, helpFile;
            UpdatingRoute(fac::Route& r, QString p, QString h) : inner(r), program(std::move(p)), helpFile(std::move(h)) {}
            std::string name() const override { return inner.name(); }
            bool isMock() const override { return inner.isMock(); }
            bool usesSubscriptionGuard() const override { return false; }
            mg::Json identity() const override { return inner.identity(); }
            std::unique_ptr<fac::RouteSender> makeSender() override {
                auto s = std::make_unique<Updating>();
                s->inner = inner.makeSender();
                s->program = program;
                s->helpFile = helpFile;
                return s;
            }
        };
        const QString copy = d + "/claude-copy.exe", starts = d + "/update-starts.txt";
        check(QFile::copy(fake, copy), "a copy of the stand-in");
        (void)QFile(copy).setPermissions(QFile(copy).permissions() | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        mg::qt::FactoryCliRouteFacts u;
        u.program.program = copy;
        u.program.prefixArgs = cliBase.programPrefixArgs;
        u.program.fake = true;
        u.program.cliVersion = "0.0.0-fake (Claude Code)";
        u.program.environmentSource = cliBase.environmentSource;
        u.program.extraEnv = cliBase.extraEnv;
        u.program.extraEnv["FAKE_CLAUDE_COUNT"] = starts.toStdString();  // one line per send; --help and --version write none
        u.program.extraEnv["FAKE_CLAUDE_HELP_FILE"] = helpFile.toStdString();
        u.model = "claude-opus-5-5";
        u.timeoutMs = 60000;
        auto updatingInner = mg::qt::makeFactoryCliRoute(std::move(u));
        const auto threeSongs = fac::parsePool(mg::Json::parse(R"({"schema":"mg.factory.cells/1","cells":[)"
                                                          R"({"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                                                          R"({"number":2,"title":"Two","brief":"a second funk song","seed":2},)"
                                                          R"({"number":3,"title":"Three","brief":"a third funk song","seed":3}]})")
                                              .value());
        o.runDir = std::filesystem::path((d + "/runUpdated").toStdWString());
        const auto updated = fac::runFactory(arm.value(), threeSongs.value(), "pool-sha",
                                             [&](const fac::Arm&, const std::filesystem::path&) -> mg::Result<std::unique_ptr<fac::Route>> {
                                                 return std::unique_ptr<fac::Route>(new UpdatingRoute(*updatingInner, copy, helpFile));
                                             }, o);
        const QJsonObject second = record(d + "/runUpdated", 2, 1);
        check(record(d + "/runUpdated", 1, 1).value("state").toString() == "replied" && read(starts).count('\n') == 1,
              "the song before the update is answered; the program was started for it alone");
        check(second.value("code").toString() == "cli.flags_missing" && second.value("state").toString() == "refused",
              "the song after the update is refused with cli.flags_missing: " + QJsonDocument(second).toJson().left(1200).toStdString());
        check(updated.ok() && updated.value().state == "stopped" && updated.value().code == "factory.claude_check" &&
                  !QDir(d + "/runUpdated/cells/003/attempt-1").exists(),
              "the run stops there: no further song is tried");

        // MG-4852: Stop while the route still checks its program (the attempt is on record, Claude Code has not started): the
        // route's last look sees it, for the request of the window and for the STOP file, and no program starts. The same for a
        // Pause (MG-4562 FR-009).
        struct Late : fac::RouteSender {
            std::unique_ptr<fac::RouteSender> inner;
            std::function<void()> press;
            fac::SendOutcome send(const mg::ai::StructuredRequest& req, const std::filesystem::path& dir) override {
                press();
                inner->lastLook = lastLook;
                return inner->send(req, dir);
            }
        };
        struct LateRoute : fac::Route {
            fac::Route& inner;
            std::function<void()> press;
            LateRoute(fac::Route& r, std::function<void()> p) : inner(r), press(std::move(p)) {}
            std::string name() const override { return inner.name(); }
            bool isMock() const override { return inner.isMock(); }
            bool usesSubscriptionGuard() const override { return false; }
            mg::Json identity() const override { return inner.identity(); }
            std::unique_ptr<fac::RouteSender> makeSender() override {
                auto s = std::make_unique<Late>();
                s->inner = inner.makeSender();
                s->press = press;
                return s;
            }
        };
        for (const QString how : {"stop_asked", "stop_file", "pause_asked"}) {
            const QString folder = d + "/runLate-" + how, lateStarts = d + "/late-" + how + ".txt";
            mg::qt::FactoryCliRouteFacts l;
            l.program.program = fake;
            l.program.prefixArgs = cliBase.programPrefixArgs;
            l.program.fake = true;
            l.program.cliVersion = "0.0.0-fake (Claude Code)";
            l.program.environmentSource = cliBase.environmentSource;
            l.program.extraEnv = cliBase.extraEnv;
            l.program.extraEnv["FAKE_CLAUDE_COUNT"] = lateStarts.toStdString();
            l.model = "claude-opus-5-5";
            l.timeoutMs = 60000;
            auto lateInner = mg::qt::makeFactoryCliRoute(std::move(l));
            auto control = std::make_shared<fac::RunControl>();
            fac::RunOptions lo;
            lo.runDir = std::filesystem::path(folder.toStdWString());
            lo.jobs = 1;
            lo.control = control;
            const auto press = [&] {
                if (how == "stop_asked") control->stop = true;
                else if (how == "pause_asked") control->pause = true;
                else write(folder + "/STOP", "stop\n");
            };
            const auto late = fac::runFactory(arm.value(), threeSongs.value(), "pool-sha",
                                              [&](const fac::Arm&, const std::filesystem::path&) -> mg::Result<std::unique_ptr<fac::Route>> {
                                                  return std::unique_ptr<fac::Route>(new LateRoute(*lateInner, press));
                                              }, lo);
            const QJsonObject first = record(folder, 1, 1);
            const bool pauses = how == "pause_asked";
            const std::string text = how.toStdString() + ": " + QJsonDocument(first).toJson().left(1200).toStdString();
            check((QFile::exists(lateStarts) ? read(lateStarts).count('\n') : 0) == 0, "programs started, " + text);
            check(first.value("state").toString() == "refused" && first.value("code").toString() == "factory.run_stopping",
                  "the song's record says it, " + text);
            check(late.ok() && late.value().state == (pauses ? "paused" : "stopped") && late.value().code == "factory." + how.toStdString() &&
                      control->going == 0 && !QDir(folder + "/cells/002/attempt-1").exists(),
                  "the run ends there, no other song is tried and none is counted as going, " + text);
        }
        // MG-1228 (Music's review): the run folder's AI call log cannot be written (a folder stands in its place). The first
        // song is refused before its program starts, the run stops, the other songs stay unstarted; zero sends, nothing booked.
        {
            const QString runNoLog = d + "/runNoLog", noLogStarts = d + "/nolog-starts.txt";
            o.runDir = std::filesystem::path(runNoLog.toStdWString());
            o.dryRun = true;  // plans the folder (the runner refuses a folder that is not the run's own: factory.mixed); sends nothing
            (void)fac::runFactory(arm.value(), threeSongs.value(), "pool-sha",
                                  [](const fac::Arm&, const std::filesystem::path&) -> mg::Result<std::unique_ptr<fac::Route>> {
                                      return mg::Result<std::unique_ptr<fac::Route>>::fail("test.no_route", "a dry run builds no route");
                                  }, o);
            o.dryRun = false;
            check(QDir().mkpath(runNoLog + "/provider-calls.jsonl"), "a folder in the call log's place");
            mg::qt::FactoryCliRouteFacts n;
            n.program.program = fake;
            n.program.prefixArgs = cliBase.programPrefixArgs;
            n.program.fake = true;
            n.program.cliVersion = "0.0.0-fake (Claude Code)";
            n.program.environmentSource = cliBase.environmentSource;
            n.program.extraEnv = cliBase.extraEnv;
            n.program.extraEnv["FAKE_CLAUDE_COUNT"] = noLogStarts.toStdString();  // one line per send
            n.model = "claude-opus-5-5";
            n.timeoutMs = 60000;
            auto noLogRoute = mg::qt::makeFactoryCliRoute(std::move(n));
            o.runDir = std::filesystem::path(runNoLog.toStdWString());
            const auto stopped = fac::runFactory(arm.value(), threeSongs.value(), "pool-sha",
                                                 [&](const fac::Arm&, const std::filesystem::path&) -> mg::Result<std::unique_ptr<fac::Route>> {
                                                     // no login here, so neither an approval nor a usage reading is asked for, as above
                                                     return std::unique_ptr<fac::Route>(new LateRoute(*noLogRoute, [] {}));
                                                 }, o);
            const QJsonObject first = record(runNoLog, 1, 1);
            const std::string noLogShown = QJsonDocument(first).toJson().left(1500).toStdString();
            check(first.value("state").toString() == "refused" && first.value("code").toString() == "identity.write_failed",
                  "an unwritable call log: the first song is refused with identity.write_failed: " + noLogShown);
            check(!QFile::exists(noLogStarts) && !QFile::exists(runNoLog + "/cells/001/attempt-1/reply.txt") &&
                      first.value("cost_usd_eq").toDouble(-1) == 0 && first.value("sent") == QJsonValue(false),
                  "zero sends and nothing booked: no program start, no reply, no cost: " + noLogShown);
            check(stopped.ok() && stopped.value().state == "stopped" && stopped.value().code == "factory.call_log_unwritable" &&
                      !QDir(runNoLog + "/cells/002/attempt-1").exists() && !QDir(runNoLog + "/cells/003/attempt-1").exists(),
                  "the run stops; songs 2 and 3 stay unstarted");
            check(stopped.ok() && stopped.value().message.find("in the run folder") != std::string::npos &&
                      stopped.value().message.find("song library") == std::string::npos,
                  "the message names the run folder, not the song library: " + (stopped.ok() ? stopped.value().message : std::string()));
            if (!stopped.ok()) std::printf("FAIL runNoLog: %s: %s\n", stopped.error().code.c_str(), stopped.error().message.c_str());
        }
    }

    {  // MG-4816: `factory run` without a private folder: the reason, not "not found". Planted fault: 4816-command-says-not-found.
        QTemporaryDir t;
        const QString place = QFileInfo(t.path()).canonicalFilePath() + "/common", program = t.filePath("claude-planted.cmd");
        QFile f(program);
        check(QDir().mkpath(place + "/.claude") && f.open(QIODevice::WriteOnly) && f.write("@echo started> \"%~dp0started.txt\"\r\n") > 0, "planted script");
        f.close();
        const QByteArray before = qgetenv("MG_NO_LIVE_CALLS");
        qunsetenv("MG_NO_LIVE_CALLS");  // the planted script only; never the real program
        mg::qt::PrivateWorkFolder::setCommonPlaceForTest(place);
        mg::ai::factory::Arm a;
        a.route = "cli";
        a.model = "claude-opus-5-5";
        const auto r = mg::wscli::factoryHostRoutes()(a, {}, {{"--claude", program.toStdString()}});
        mg::qt::PrivateWorkFolder::setCommonPlaceForTest({});
        if (!before.isEmpty()) qputenv("MG_NO_LIVE_CALLS", before);
        check(!r.ok() && r.error().code == "cli.private_folder" && r.error().message.find("found but not started") != std::string::npos,
              "the missing folder is named: " + (r.ok() ? std::string("a route") : r.error().code + " " + r.error().message));
        check(!QFileInfo::exists(t.filePath("started.txt")), "the program is not started");
    }

    if (failures == 0) std::printf("factory_cli_route: OK\n");
    else std::printf("last stderr: %s\n", limit.err.toStdString().c_str());
    return failures == 0 ? 0 : 1;
}
