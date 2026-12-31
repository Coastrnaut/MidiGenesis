// MG-5375: what the song factory says and counts when the planned command line has changed. Through `midigenesis_ws factory` with the fake
// claude only (every record a mock; no model, no network).
//   pause       the pause names the unsent songs, never advises to approve again, and a song that was sent once stays off the list
//   advice      the advice followed (MG-5386: factory plan --unsent-from): each song is started once in all, nothing before the new approval,
//               and the old folder refuses the taken songs
//   old_folder  run, rerun and plan in a folder whose command lines alone have changed: the true reason; every other difference as before
//   count       a refused attempt counts 0, the song's earlier attempts keep their amount, and a lost record counts at the worst case
//   failed      a song that started and then failed stays off the unsent list and never counts 0
//   covers      plan and consent say whether the approval covers the command lines
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QProcess>
#include <QTemporaryDir>
#include <QDirIterator>
#include <cstdio>
#include <functional>
#include <ostream>
#include <sstream>
#include <streambuf>
#include <string>
#include <utility>
#include <vector>

#include "../cli/factory_batch_cli.h"
#include "midigenesis/ai/factory.h"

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
QStringList usageEnv;  // added to every invocation (the planted usage report)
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
QString arm(const QString& route, const QString& effort) {
    return QStringLiteral(R"J({"schema":"mg.factory.arm/1","route":"%1","model":"claude-opus-5-5",%2"max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)"})J")
        .arg(route, effort.isEmpty() ? QString() : QStringLiteral(R"("effort":"%1",)").arg(effort));
}
const QString kFake = QStringLiteral(MG_FAKE_CLAUDE);
const char* kNoHelp = "Approving this plan again does not help, because it keeps the old command line.";
const char* kList = "Plan the unsent songs (2-3) in a new run folder with `factory plan --unsent-from` and approve that plan. From then on this folder doesn't "
                    "send them any more. Only this run folder was looked at; songs that were sent from another one can't be seen here. If there are such songs, "
                    "don't approve the new plan and don't run this folder again, because both would send them again.";

QByteArray pool(const std::vector<int>& songs, const QByteArray& more = {}) {
    QByteArray out = "{\"schema\":\"mg.factory.cells/1\"," + more + "\"cells\":[";
    for (std::size_t i = 0; i < songs.size(); ++i) {
        const QByteArray n = QByteArray::number(songs[i]);
        out += (i ? "," : "") + QByteArray("{\"number\":") + n + ",\"title\":\"Song " + n + "\",\"brief\":\"funk song number " + n + "\",\"seed\":" + n + "}";
    }
    return out + "]}";
}
// The usage is read from the fake's planted report before each send.
void plantUsage(const QString& d) {
    write(d + "/usage.txt", "Usage\nCurrent session: 10% used\nresets 3pm\nCurrent week (all models): 20% used\n");
    QDir().mkpath(d + "/home");
    usageEnv = {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/usage.txt", "MG_TEST_USAGE_LOCK_DIR=" + d + "/home", "MG_FACTORY_USAGE_RETRY_MS=50",
                "HOME=" + d + "/home", "USERPROFILE=" + d + "/home"};
}
struct Batch {
    QString d, pool, run;
    QStringList args(const QString& command, const QStringList& more = {}) const {
        return QStringList{"factory", command, "--arm", d + "/arm.json", "--pool", pool, "--run", run, "--auto-usage"} + more;
    }
    Out send(const QString& command, const QStringList& more = {}, const QStringList& env = {}) const {
        return ::run(args(command, QStringList{"--fake-claude", kFake, "--jobs", "1"} + more), env);
    }
    Out other(const QString& command, const QStringList& more = {}) const { return send(command, QStringList(more) << "--fake-extra-arg" << "--planted-extra"); }
    QString attempt(int song, int k) const { return QStringLiteral("%1/cells/%2/attempt-%3").arg(run).arg(song, 3, 10, QLatin1Char('0')).arg(k); }
};
int starts(const QString& run) {  // the route opens stream.jsonl right after the program starts
    int n = 0;
    for (QDirIterator it(run + "/cells", {"stream.jsonl"}, QDir::Files, QDirIterator::Subdirectories); it.hasNext(); ++n) it.next();
    return n;
}
// Three songs, planned and approved; song 1 is sent.
Batch oneSent(const QString& d, const QStringList& planMore = {}) {
    plantUsage(d);
    write(d + "/arm.json", arm("cli", "high").toUtf8());
    write(d + "/pool.json", pool({1, 2, 3}));
    const Batch b{d, d + "/pool.json", d + "/run"};
    const Out plan = run(b.args("plan", planMore));
    check(plan.code == 0 && run({"factory", "consent", "--run", b.run, "--plan-sha256", planSha(plan.out)}).code == 0, "plan and consent:\n" + plan.out.toStdString());
    const Out one = b.send("run", {"--cap-cells", "1"});
    check(starts(b.run) == 1 && QFile::exists(b.attempt(1, 1) + "/reply.txt"), "song 1 is sent:\n" + one.out.toStdString());
    return b;
}
bool saysToApproveAgain(const QString& text) { return text.contains("approve it again") || text.contains("Approve this plan again"); }

void modePause(const QString& d) {
    const Batch b = oneSent(d);
    const Out m = b.other("run");
    check(m.code == 4 && m.out.contains("factory.argv_mismatch") && m.out.contains("cell 2: the command line differs from the approved plan (planned ") &&
              m.out.contains("nothing was sent now. " + QString(kNoHelp) + " " + kList) && !m.out.contains("Not known whether") && !saysToApproveAgain(m.out),
          "the pause names songs 2-3 and what helps: exit " + std::to_string(m.code) + "\n" + m.out.toStdString());
    check(starts(b.run) == 1 && !QDir(b.attempt(3, 1)).exists(), "nothing was started, and song 3 was not tried");
    const Out st = run({"factory", "status", "--run", b.run});
    check(st.out.contains(kList) && st.out.contains("nothing was sent now; approving this plan again does not help; plan the unsent songs with factory plan --unsent-from") &&
              !saysToApproveAgain(st.out),
          "the state of the run and the song's next step say the same:\n" + st.out.toStdString());
    // Song 1 was sent. That its rerun is refused doesn't make it unsent: planned again, it would be paid twice.
    const Out again = b.other("rerun", {"--cell", "1"});
    check(again.code == 4 && QFile::exists(b.attempt(1, 2) + "/record.json") && again.out.contains("cell 1: the command line differs") && again.out.contains(kList),
          "a refused rerun of the sent song 1 leaves it off the list: exit " + std::to_string(again.code) + "\n" + again.out.toStdString());
    check(starts(b.run) == 1, "the rerun started nothing");
}

// Text goes in here; right before the first character `first` runs.
struct FirstWrite : std::streambuf {
    std::function<void()> first;
    std::string text;
    int_type overflow(int_type c) override {
        if (first) std::exchange(first, nullptr)();
        if (!traits_type::eq_int_type(c, traits_type::eof())) text += traits_type::to_char_type(c);
        return traits_type::not_eof(c);
    }
};

void modeAdvice(const QString& d) {
    const Batch b = oneSent(d);
    const Out m = b.other("run");
    check(m.out.contains(kList), "the message names the command:\n" + m.out.toStdString());
    const Batch rest{d, b.pool, d + "/new"};  // the same song list
    const Out plan = run(rest.args("plan", {"--unsent-from", b.run}));
    check(plan.code == 0 && plan.out.contains(": songs 2-3. Approving this plan stops ") && !plan.out.contains("cell 1 request_sha256") && plan.out.contains("cell 3 request_sha256") &&
              plan.out.contains(mg::ai::factory::kTakeOverLimits),
          "the plan takes songs 2-3:\n" + plan.out.toStdString());
    const Out early = rest.send("run");
    check(early.code != 0 && starts(rest.run) == 0, "nothing is sent before the new plan is approved:\n" + early.out.toStdString());
    const Out yes = run({"factory", "consent", "--run", rest.run, "--plan-sha256", planSha(plan.out)});
    check(yes.code == 0 && yes.out.contains("doesn't send songs 2-3 any more"), "the new plan is approved:\n" + yes.out.toStdString());
    check(!QFile::exists(b.run + "/consent.json") && QFile::exists(b.run + "/consent.before-taken-over-1.json"), "the old approval is withdrawn");
    for (const Out& o : {b.send("run"), run(b.args("run", {"--fake-claude", kFake, "--jobs", "2"}))})
        check(o.code != 0 && o.out.contains("factory.songs_taken_over") && starts(b.run) == 1, "the old folder refuses them:\n" + o.out.toStdString());
    for (const Out& o : {b.send("rerun", {"--cell", "2"})})
        check(o.code != 0 && o.out.contains("factory.songs_taken_over") && starts(b.run) == 1, "the old folder refuses them:\n" + o.out.toStdString());
    const Out st = run({"factory", "status", "--run", b.run});
    check(st.out.contains("songs 2-3 are in the plan ") && st.out.contains("this folder doesn't send them any more"), "its status names the new plan:\n" + st.out.toStdString());
    const Out done = rest.send("run");
    check(starts(b.run) == 1 && starts(rest.run) == 2 && QFile::exists(rest.attempt(2, 1) + "/stream.jsonl") && QFile::exists(rest.attempt(3, 1) + "/stream.jsonl"),
          "each song was started once in all:\n" + done.out.toStdString());
    const QByteArray note = read(b.run + "/taken-over.json");
    write(b.run + "/taken-over.json", "{");
    const Out bad = run({"factory", "status", "--run", b.run});
    check(bad.code == 0 && bad.out.contains("taken-over.json can't be read, so it isn't known which songs of this folder are in another plan; nothing is sent from it. Put back its copy, "),
          "its status with a damaged note: exit " + std::to_string(bad.code) + "\n" + bad.out.toStdString());
    {   // The note is whole again while the status is being printed: the status says what it read, and asks nobody a second time.
        FirstWrite sink;
        sink.first = [&] { write(b.run + "/taken-over.json", note); };
        std::ostream out(&sink);
        std::ostringstream err;
        const int code = mg::cli::runFactoryCommand({"status", "--run", b.run.toStdString()}, out, err, mg::cli::mockOnlyRoutes());
        check(!sink.first && read(b.run + "/taken-over.json") == note, "the note was put back during the status");
        check(code == 0 && sink.text.find("can't be read, so it isn't known which songs of this folder are in another plan; nothing is sent from it") != std::string::npos,
              "a note that is whole again in between: exit " + std::to_string(code) + "\n" + sink.text + err.str());
    }
    const Out wrong = run(b.args("run", {"--unsent-from", rest.run}));
    check(wrong.code == 2 && wrong.out.contains("--unsent-from belongs to factory plan"), "only plan takes the option:\n" + wrong.out.toStdString());
}

QMap<QString, QByteArray> snapshot(const QString& dir) {
    QMap<QString, QByteArray> out;
    for (QDirIterator it(dir, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext();) {
        const QString p = it.next();
        out[p] = it.fileInfo().isFile() ? read(p) : QByteArray("folder");
    }
    return out;
}

void modeOldFolder(const QString& d) {
    const Batch b = oneSent(d);
    QJsonObject pin = QJsonDocument::fromJson(read(b.run + "/run.json")).object();
    QJsonArray cells = pin["cells"].toArray();
    for (int i = 0; i < cells.size(); ++i) {
        QJsonObject c = cells[i].toObject();
        c["argv_sha256"] = QString(64, QLatin1Char('a'));
        cells[i] = c;
    }
    pin["cells"] = cells;
    write(b.run + "/run.json", QJsonDocument(pin).toJson(QJsonDocument::Compact));
    const auto before = snapshot(b.run);
    const QString reason = "this MidiGenesis builds other command lines than the plan in this folder has; nothing was written or sent. " + QString(kNoHelp) + " ";
    const auto refusal = [&](const std::string& what, const Out& o, const QString& code, const QString& text) {
        check(o.code != 0 && o.out.contains(code) && o.out.contains(text) && !saysToApproveAgain(o.out), what + ": exit " + std::to_string(o.code) + "\n" + o.out.toStdString());
        check(snapshot(b.run) == before, what + ": no file is changed and nothing is sent");
    };
    refusal("run", b.send("run"), "factory.argv_mismatch", reason + kList);
    refusal("rerun", b.send("rerun", {"--cell", "1"}), "factory.argv_mismatch", reason + kList);
    refusal("plan", run(b.args("plan")), "factory.argv_mismatch", reason + kList);

    const QString mixed = "this run folder belongs to another factory arm label or pool; runs never pool";
    Batch changed = b;
    changed.pool = d + "/other-pool.json";
    write(changed.pool, pool({1, 2}));
    refusal("another pool", run(changed.args("plan")), "factory.mixed", mixed);
    write(d + "/arm.json", arm("cli", "medium").toUtf8());
    refusal("another arm", run(b.args("plan")), "factory.mixed", mixed);
    write(d + "/arm.json", arm("cli", "high").toUtf8());

    // A run on another computer still holds the folder: no list.
    const QByteArray now = QByteArray::number(QDateTime::currentSecsSinceEpoch());
    write(b.run + "/runner.lock", "{\"pid\":1,\"start_time\":\"s\",\"host\":\"another-host\",\"owner\":\"1-1\",\"epoch\":9,\"started_at\":" + now + ",\"heartbeat_at\":" + now + "}");
    const Out busy = run(b.args("plan"));
    check(busy.code != 0 && busy.out.contains(reason + "This run folder is in use now, so its unsent songs can't be listed.") && !busy.out.contains("Plan the unsent songs"),
          "a folder in use gets no list:\n" + busy.out.toStdString());
}

void modeCount(const QString& d) {
    using mg::ai::factory::spendSoFar;
    const Batch b = oneSent(d, {"--cap-usd-eq", "50", "--cell-worst-usd-eq", "7"});
    const std::filesystem::path folder(b.run.toStdWString());
    const auto near = [](double a, double x) { return a - x < 1e-9 && x - a < 1e-9; };
    const auto paid = spendSoFar(folder, 7);
    check(paid.atWorst + paid.atReported == 1 && paid.usdEq > 0, "song 1 has its amount");
    (void)b.other("run");
    const auto refused = spendSoFar(folder, 7);
    check(QFile::exists(b.attempt(2, 1) + "/record.json") && near(refused.usdEq, paid.usdEq) && refused.atWorst == paid.atWorst, "the refused song 2 counts 0");
    (void)b.other("rerun", {"--cell", "1"});
    const auto twice = spendSoFar(folder, 7);
    check(QFile::exists(b.attempt(1, 2) + "/record.json") && near(twice.usdEq, paid.usdEq) && twice.atWorst == paid.atWorst,
          "attempt 1 of song 1 keeps its amount, and its refused attempt 2 counts 0");
    const QString record = b.attempt(1, 2) + "/record.json";
    const QByteArray kept = read(record);
    write(record, "{\"schema\":");
    check(near(spendSoFar(folder, 7).usdEq, paid.usdEq + 7), "a record that can't be read counts at the worst case");
    QFile::remove(record);
    check(near(spendSoFar(folder, 7).usdEq, paid.usdEq + 7), "a missing record counts at the worst case");
    QJsonObject open = QJsonDocument::fromJson(kept).object();
    open["state"] = "sending";
    open.remove("cost_usd_eq");
    QJsonObject budget = open["budget"].toObject();
    budget["settled"] = false;
    open["budget"] = budget;
    write(record, QJsonDocument(open).toJson());
    check(near(spendSoFar(folder, 7).usdEq, paid.usdEq + 7), "a start without an end counts at the worst case");
}

void modeFailed(const QString& d) {
    using mg::ai::factory::spendSoFar;
    struct Case {
        const char* fixture;  // neither reports an amount
        const char* code;
    };
    for (const Case& c : {Case{"max_turns", "cli.max_turns"}, Case{"net_fault_nothing", "cli.network"}}) {
        const Batch b = oneSent(d + "/" + c.fixture, {"--cap-usd-eq", "50", "--cell-worst-usd-eq", "7"});
        const std::filesystem::path folder(b.run.toStdWString());
        const double paid = spendSoFar(folder, 7).usdEq;
        const Out m = b.send("run", {"--cap-cells", "1"}, {QStringLiteral("FAKE_CLAUDE_FIXTURE=" MG_CLAUDE_CLI_FIXTURES "/%1.jsonl").arg(c.fixture)});
        check(read(b.attempt(2, 1) + "/record.json").contains(c.code) && starts(b.run) == 2, std::string(c.fixture) + ": song 2 started and failed, and song 3 waits:\n" + m.out.toStdString());
        const double added = spendSoFar(folder, 7).usdEq - paid;
        check(added > 7 - 1e-9 && added < 7 + 1e-9, std::string(c.fixture) + ": the failed song counts at the worst case, not " + std::to_string(added));
        const Out next = b.other("run");
        check(next.out.contains("Plan the unsent songs (3)"), std::string(c.fixture) + ": only song 3 is named as unsent:\n" + next.out.toStdString());
    }
}

void modeCovers(const QString& d) {
    plantUsage(d);
    write(d + "/arm.json", arm("cli", "high").toUtf8());
    const QString yes = "your approval of this plan covers the command lines too\n",
                  no = "your approval doesn't cover the command lines; each one is compared with the plan right before its song is sent\n";
    const auto both = [&](const char* name, const QByteArray& version, const QString& said, const QString& other) {
        const Batch b{d, d + "/" + name + ".json", d + "/" + name};
        write(b.pool, pool({1}, version));
        Out plan = run(b.args("plan"));
        plan.out.remove('\r');
        const QString sha = planSha(plan.out);
        check(plan.code == 0 && plan.out.contains(said) && !plan.out.contains(other), std::string(name) + ": the plan says it:\n" + plan.out.toStdString());
        Out yesOut = run({"factory", "consent", "--run", b.run, "--plan-sha256", sha});
        yesOut.out.remove('\r');
        check(yesOut.code == 0 && yesOut.out.contains(said) && !yesOut.out.contains(other), std::string(name) + ": the approval says it:\n" + yesOut.out.toStdString());
        check(planSha(run(b.args("plan")).out) == sha, std::string(name) + ": the plan keeps its sha256");
    };
    both("v2", "\"plan_version\":2,", yes, no);
    both("v1", "", no, yes);
    write(d + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"mock","model":"m","mock":"script.json"})");
    write(d + "/script.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
    const Out mock = run({"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/v1.json", "--run", d + "/mock"});
    check(mock.code == 0 && !mock.out.contains("the command lines"), "a mock arm has no command lines to speak of:\n" + mock.out.toStdString());
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_way_on, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString mode = argc > 1 ? QString::fromLatin1(argv[1]) : QString();
    if (mode == "pause") modePause(tmp.path());
    else if (mode == "advice") modeAdvice(tmp.path());
    else if (mode == "old_folder") modeOldFolder(tmp.path());
    else if (mode == "count") modeCount(tmp.path());
    else if (mode == "failed") modeFailed(tmp.path());
    else if (mode == "covers") modeCovers(tmp.path());
    else check(false, "mode is pause, advice, old_folder, count, failed or covers");
    if (failures == 0) std::printf("factory_way_on: OK %s\n", qPrintable(mode));
    return failures == 0 ? 0 : 1;
}
