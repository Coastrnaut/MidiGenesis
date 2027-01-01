// MG-4745 cli.factory_limit_wait: `midigenesis_ws factory` over the fake claude (given by absolute path; every record is a
// mock; no model, no connection). A usage limit is named in every form, with a pinned and an alias arm; the ended
// continuation takes it from the cell's record of the stream, as the real command does; an answer that came after a rejected
// event is never called refused; the advice is to wait and names no rerun; a new start does not send the song again; older
// records get a note, and no byte of their folder changes.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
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
    std::string all() const { return (out + err).toStdString(); }
};

Out run(const QStringList& args, const QString& fixture = {}, const QString& mode = {}) {
    QProcess p;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "ANTHROPIC_BEDROCK_BASE_URL",
                          "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL", "CLAUDE_CODE_OAUTH_TOKEN", "CLAUDE_CODE_USE_BEDROCK",
                          "CLAUDE_CODE_USE_VERTEX", "CLAUDE_CODE_USE_FOUNDRY", "AWS_BEARER_TOKEN_BEDROCK", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_FIXTURE",
                          "FAKE_CLAUDE_COUNT", "FAKE_CLAUDE_ONE_WRITE"})
        env.remove(QString::fromLatin1(k));
    env.remove(QStringLiteral("MG_BUILD_TOKEN_DIR"));  // the machine's quiet folder never holds a test run
    if (!fixture.isEmpty()) env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/") + fixture);
    if (!mode.isEmpty()) {
        env.insert("FAKE_CLAUDE_MODE", mode);
        env.insert("FAKE_CLAUDE_ONE_WRITE", "1");  // the limit is in the output before the factory ends the program
    }
    p.setProcessEnvironment(env);
    p.start(QStringLiteral(MG_WS_EXE), args);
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
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size()) check(false, "the test could not write " + path.toStdString());
}
QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
QString attempt(const QString& folder, int cell) { return QStringLiteral("%1/cells/00%2/attempt-1").arg(folder).arg(cell); }
QJsonObject record(const QString& folder, int cell) { return QJsonDocument::fromJson(read(attempt(folder, cell) + "/record.json")).object(); }

QByteArray hashOf(const QString& folder) {  // every file's name and bytes
    QStringList files;
    for (QDirIterator it(folder, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext();) files << it.next();
    files.sort();
    QCryptographicHash h(QCryptographicHash::Sha256);
    for (const QString& f : files) {
        h.addData(f.toUtf8());
        h.addData(read(f));
    }
    return h.result();
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_limit_wait, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString d = tmp.path(), fake = QStringLiteral(MG_FAKE_CLAUDE);
    const auto arm = [&](const QString& name, const QByteArray& model, bool continues) {
        write(d + "/" + name, R"({"schema":"mg.factory.arm/1","route":"cli","model":")" + model + R"(","effort":"high","max_tokens":8192,)" +
                                  (continues ? R"("allow_continuation":true,)" : "") + R"x("cli_version":"0.0.0-fake (Claude Code)"})x");
    };
    arm("pinned.json", "claude-opus-5-5", true);
    arm("alias.json", "opus", true);
    arm("pinned-stops.json", "claude-opus-5-5", false);
    arm("alias-stops.json", "opus", false);
    write(d + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)"
                            R"({"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                            R"({"number":2,"title":"Two","brief":"a second funk song","seed":2}]})");
    const auto argsOf = [&](const QString& armFile, const QString& folder) {
        return QStringList{"--arm", d + "/" + armFile, "--pool", d + "/pool.json", "--run", folder};
    };
    const auto usage = [&](const QString& folder) { (void)run({"factory", "usage", "--run", folder, "--five-hour", "10", "--weekly", "20"}); };
    const auto start = [&](const QString& armFile, const QString& folder, const QString& fixture, const QString& mode = {}) {
        const Out plan = run(QStringList{"factory", "plan"} + argsOf(armFile, folder));
        const qsizetype at = plan.out.indexOf("plan sha256 ");
        check(at >= 0 && run({"factory", "consent", "--run", folder, "--plan-sha256", plan.out.mid(at + 12, 64)}).code == 0, "the plan is approved: " + plan.all());
        usage(folder);
        return run(QStringList{"factory", "run"} + argsOf(armFile, folder) + QStringList{"--jobs", "1", "--fake-claude", fake}, fixture, mode);
    };
    const QString wait = "Wait until 2098-12-31 19:00 EST. The weekly usage limit resets then.";

    // Every form of a limit. "hang": the stand-in never ends by itself, so with an arm that allows no continuation the factory
    // ends it there, and the limit can come only from the cell's record of the stream.
    struct Case {
        const char* fixture;
        const char* mode;
        bool stops;           // the arm allows no continuation
        int answers;
        const char* came;
    };
    const Case cases[] = {
        {"usage_stop_first.jsonl", "", false, 0, "Claude refused the request before it answered."},
        {"usage_stop_no_result.jsonl", "", false, 0, "Claude refused the request before it answered."},
        {"usage_stop_thinking.jsonl", "", false, 1, "One answer came before the limit, without song text."},
        {"usage_stop_text.jsonl", "", false, 1, "Text came before the limit: reply-1.txt. It is incomplete."},
        {"usage_stop_continued.jsonl", "hang", true, 1, "One answer came before the limit, without song text."},
        {"usage_stop_text.jsonl", "hang", true, 1, "Text came before the limit: reply-1.txt. It is incomplete."},
    };
    int n = 0;
    for (const char* who : {"pinned", "alias"})
        for (const Case& c : cases) {
            const std::string what = std::string(who) + " " + c.fixture + (c.stops ? " (ended by the factory)" : "") + ": ";
            const QString folder = d + "/run" + QString::number(++n);
            const QString armFile = QString::fromLatin1(who) + (c.stops ? "-stops.json" : ".json");
            const Out o = start(armFile, folder, c.fixture, c.mode);
            const QJsonObject r = record(folder, 1);
            const QString next = r.value("next_action").toString();
            check(r.value("code").toString() == "cli.weekly_limit" && r.value("state").toString() == "refused" && r.value("class").toString() == "spend",
                  what + "the record names the limit: " + r.value("code").toString().toStdString());
            check(o.code == 5 && o.out.contains("factory.weekly_limit") && !QDir(attempt(folder, 2)).exists(), what + "the run stops, cell 2 never starts: " + o.all());
            check(r.value("limit").toObject().value("kind").toString() == "weekly" && r.value("limit_answers").toInt(-1) == c.answers, what + "the limit and the answers before it");
            const bool known = QString(c.fixture) != "usage_stop_no_result.jsonl";
            check(next.startsWith(known ? wait : QStringLiteral("Wait until the weekly usage limit resets.")) && next.contains(c.came) && !next.contains("rerun"), what + next.toStdString());
            check(next.contains("uses allowance again") == (c.answers > 0), what + "the cost of a second send");
            check(o.out.contains("stays open") && !(o.out + o.err).contains("factory rerun"), what + "the run's message names no rerun: " + o.all());
            const bool text = QString(c.fixture) == "usage_stop_text.jsonl";
            check(QFile::exists(attempt(folder, 1) + "/reply-1.txt") == text && !QFile::exists(attempt(folder, 1) + "/reply.txt") && r.contains("limit_text") == text,
                  what + "only text that came is kept");
            if (text) check(r.value("limit_text").toObject().value("files").toArray().size() == 1, what + "the text is listed once");
            const Out status = run({"factory", "status", "--run", folder});
            check(status.out.contains("The weekly usage limit") == known && status.out.contains("Wait until") && !status.out.contains("rerun"), what + status.all());

            if (n > 1) continue;
            // a new start sends the other song only; the refused one stays, and the closing message names no rerun for it
            usage(folder);
            const Out again = run(QStringList{"factory", "run"} + argsOf(armFile, folder) + QStringList{"--jobs", "1", "--fake-claude", fake}, "success.jsonl");
            check(!(again.out + again.err).contains("factory rerun"), what + again.all());
            // MG-3675 FR-004 (kept by FR-009): the send of cell 2 waits for its after-send usage reading; with it the next start ends the run.
            usage(folder);
            const Out last = run(QStringList{"factory", "run"} + argsOf(armFile, folder) + QStringList{"--jobs", "1", "--fake-claude", fake}, "success.jsonl");
            check(last.code == 3 && last.out.contains("1 cell was stopped by a usage limit and stays open") && !(last.out + last.err).contains("factory rerun"), what + last.all());
            check(!QDir(folder + "/cells/001/attempt-2").exists() && QFile::exists(attempt(folder, 2) + "/record.json"), what + "only the song that was not sent goes on");
        }

    // An answer after the rejected event: never refused. With a good result line it is an answer; without one nothing is known.
    for (const char* fixture : {"usage_event_answer.jsonl", "usage_event_answer_no_result.jsonl", "usage_event_extra_no_result.jsonl"}) {
        const QString folder = d + "/answer" + QString::number(++n);
        const Out o = start("pinned.json", folder, fixture);
        const QJsonObject r = record(folder, 1);
        const bool whole = QString(fixture) == "usage_event_answer.jsonl", answered = QString(fixture) != "usage_event_extra_no_result.jsonl";
        const std::string what = std::string(fixture) + ": ";
        check(!r.value("state").toString().isEmpty() && r.value("state").toString() != "refused" && !r.value("code").toString().endsWith("_limit") && !r.contains("limit") &&
                  !(o.out + o.err).contains("Claude refused"),
              what + "a request that may be charged is not called refused: " + QJsonDocument(r).toJson(QJsonDocument::Compact).toStdString());
        if (whole) check(r.value("state").toString() == "replied", what + "an answer is an answer: " + r.value("state").toString().toStdString());
        else
            check(r.value("failure").toObject().value("message").toString().endsWith("; the weekly usage limit was named before the last answer") == answered,
                  what + r.value("failure").toObject().value("message").toString().toStdString());
    }

    // Older records: today's reader decides over the stored stream; only a note and the advice are new.
    struct Old {
        const char* code;
        const char* fixture;  // "" : no stream file
        bool note;
        const char* armFile;
    };
    const Old olds[] = {{"cli.model_swap", "usage_stop_thinking.jsonl", true, "pinned.json"},
                        {"cli.model_swap", "usage_stop_text.jsonl", true, "alias.json"},
                        {"cli.error_result", "usage_stop_first.jsonl", true, "pinned.json"},
                        {"factory.cli_continued", "usage_stop_continued.jsonl", true, "pinned.json"},
                        {"cli.uncertain", "usage_stop_no_result.jsonl", true, "pinned.json"},
                        {"cli.network", "usage_stop_no_result.jsonl", true, "pinned.json"},
                        {"cli.model_swap", "usage_stop_other_model.jsonl", false, "pinned.json"},
                        {"cli.uncertain", "usage_event_answer_no_result.jsonl", false, "pinned.json"},
                        {"cli.model_swap", "", false, "pinned.json"}};
    for (const Old& old : olds) {
        const QString folder = d + "/old" + QString::number(++n);
        const std::string what = std::string("old ") + old.code + " " + old.fixture + ": ";
        check(run(QStringList{"factory", "plan"} + argsOf(old.armFile, folder)).code == 0, what + "planned");
        const QString recordedAdvice = "read the record, then factory rerun --cell 1";
        write(attempt(folder, 1) + "/record.json",
              QJsonDocument(QJsonObject{{"schema", "mg.factory.attempt/1"}, {"state", "failed"}, {"class", "other"}, {"code", old.code}, {"next_action", recordedAdvice}}).toJson());
        if (*old.fixture) write(attempt(folder, 1) + "/stream.jsonl", read(QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/") + old.fixture));
        const QByteArray before = hashOf(folder);
        const Out status = run({"factory", "status", "--run", folder}), json = run({"factory", "status", "--run", folder, "--json"}),
                  attention = run({"factory", "status", "--run", folder, "--attention"});
        check(hashOf(folder) == before, what + "no byte of the folder changes");
        const QJsonObject cell = QJsonDocument::fromJson(json.out.toUtf8()).object().value("cells").toArray().at(0).toObject();
        const QString note = QStringLiteral("cell 1 was stopped by the weekly usage limit (recorded as %1)").arg(old.code);
        check(status.out.contains(note) == old.note && attention.out.contains(note) == old.note, what + status.all() + attention.all());
        check(cell.value("state").toString() == "failed" && cell.value("code").toString() == old.code, what + "it counts as recorded: " + json.all());
        check(cell.contains("limit_recorded_as") == old.note &&
                  (old.note ? cell.value("next_action").toString().startsWith("Wait until") && !cell.value("next_action").toString().contains("rerun")
                            : cell.value("next_action").toString() == recordedAdvice),
              what + "the advice: " + cell.value("next_action").toString().toStdString());
    }

    if (failures == 0) std::printf("factory_limit_wait: OK\n");
    return failures == 0 ? 0 : 1;
}
