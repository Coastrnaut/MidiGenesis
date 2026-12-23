// MG-3907 factory.parallel_processes: N separate `midigenesis_ws factory run --auto-usage` processes started at once over
// the fake Claude Code program (absolute path; no model, no network; every API-key and credential variable removed), each
// with its own run folder, pool, home folder and fake record file. The planted usage report reads 99% weekly, which sends since the
// weekly stop moved to 100%. Every run must finish its own cells (001..K once each, replied, attempt 1 only), with titles
// and request hashes from its own plan, no other run's tag anywhere in its folder, every JSON file whole, and its own fake
// record showing its own home folder. N = 5 only: N = 20 measured 78.5 s (over the ~60 s budget) and is a follow-up.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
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
QString tag(int k) { return QStringLiteral("RUNTAG-%1-").arg(k, 2, 10, QLatin1Char('0')); }

QString gHome;

QProcessEnvironment cleanEnv(const QStringList& add) {
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const QString& k : env.keys())  // every credential-looking variable, as the other factory tests remove them
        if (k.startsWith("ANTHROPIC_", Qt::CaseInsensitive) || k.startsWith("CLAUDE_CODE_", Qt::CaseInsensitive) ||
            k.startsWith("AWS_", Qt::CaseInsensitive) || k.startsWith("FAKE_CLAUDE_", Qt::CaseInsensitive) ||
            k.compare("MG_BUILD_TOKEN_DIR", Qt::CaseInsensitive) == 0)
            env.remove(k);
    env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
    env.insert("HOME", gHome);
    env.insert("USERPROFILE", gHome);
    env.insert("APPDATA", gHome + "/AppData/Roaming");
    env.insert("LOCALAPPDATA", gHome + "/AppData/Local");
    env.insert("MG_FACTORY_USAGE_RETRY_MS", "50");
    env.insert("MG_TEST_USAGE_LOCK_DIR", gHome);  // MG-3929: this test's own usage lock
    for (const QString& kv : add) env.insert(kv.section('=', 0, 0), kv.section('=', 1));
    return env;
}

struct Out {
    int code = -1;
    QString out, err;
};
Out runOnce(const QString& exe, const QStringList& args, const QStringList& add = {}) {
    QProcess p;
    p.setProcessEnvironment(cleanEnv(add));
    p.start(exe, args);
    if (!p.waitForFinished(180000)) {
        p.kill();
        p.waitForFinished(5000);
    }
    return {p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -2, QString::fromUtf8(p.readAllStandardOutput()),
            QString::fromUtf8(p.readAllStandardError())};
}
QString planSha(const QString& text) {
    const qsizetype at = text.indexOf("plan sha256 ");
    return at < 0 ? QString() : text.mid(at + 12, 64);
}

constexpr int kCells = 2;

// One round of n runs at once; returns the seconds it took from the first start to the last exit.
double runRound(const QString& base, int n) {
    const QString ws = QStringLiteral(MG_WS_EXE), fake = QStringLiteral(MG_FAKE_CLAUDE);
    const QString usage = base + "/usage99.txt";
    write(usage, "Usage\nCurrent session: 10% used\nCurrent week (all models): 99% used\n");
    write(base + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                              R"J("max_tokens":8192,"pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"})J");
    std::vector<QStringList> args(n);
    for (int k = 0; k < n; ++k) {
        const QString run = QStringLiteral("%1/run%2").arg(base).arg(k, 2, 10, QLatin1Char('0'));
        QString cells;
        for (int c = 1; c <= kCells; ++c)
            cells += (c == 1 ? QString() : QStringLiteral(",")) + QStringLiteral(R"({"number":)") + QString::number(c) +
                     QStringLiteral(R"(,"title":")") + tag(k) + QString::number(c) + QStringLiteral(R"(","brief":"song )") +
                     QString::number(c) + QStringLiteral(" of run ") + QString::number(k) +
                     QStringLiteral(R"(, a short funk song","seed":)") + QString::number(k * 100 + c) + QStringLiteral("}");
        write(base + QStringLiteral("/pool%1.json").arg(k), QByteArray(R"({"schema":"mg.factory.cells/1","cells":[)") + cells.toUtf8() + "]}");
        const QString pool = base + QStringLiteral("/pool%1.json").arg(k);
        Out plan = runOnce(ws, {"factory", "plan", "--arm", base + "/arm.json", "--pool", pool, "--run", run, "--auto-usage"});
        check(plan.code == 0 && plan.out.contains("nothing was sent"), "run " + std::to_string(k) + ": planned, nothing sent");
        check(runOnce(ws, {"factory", "consent", "--run", run, "--plan-sha256", planSha(plan.out)}).code == 0,
              "run " + std::to_string(k) + ": consent recorded");
        args[k] = {"factory", "run", "--arm", base + "/arm.json", "--pool", pool, "--run", run, "--fake-claude", fake, "--auto-usage"};
    }

    // All n start at once.
    std::vector<std::unique_ptr<QProcess>> procs;
    QElapsedTimer timer;
    timer.start();
    for (int k = 0; k < n; ++k) {
        auto p = std::make_unique<QProcess>();
        // Each process gets its own home folder; the fake's record shows which home it was started with (the route passes
        // only an allow-list of variables to the program, and the home folders are on it).
        const QString home = base + "/home-" + tag(k);
        QDir().mkpath(home);
        p->setProcessEnvironment(cleanEnv({"FAKE_CLAUDE_USAGE_FIXTURE=" + usage,
                                           "FAKE_CLAUDE_RECORD=" + base + QStringLiteral("/fake-record-%1.json").arg(k), "HOME=" + home,
                                           "USERPROFILE=" + home, "APPDATA=" + home + "/AppData/Roaming",
                                           "LOCALAPPDATA=" + home + "/AppData/Local"}));
        p->start(ws, args[k]);
        procs.push_back(std::move(p));
    }
    for (int k = 0; k < n; ++k) {
        QProcess& p = *procs[k];
        if (!p.waitForFinished(300000)) {
            p.kill();
            p.waitForFinished(5000);
        }
    }
    const double seconds = timer.elapsed() / 1000.0;

    const QRegularExpression anyTag(QStringLiteral("RUNTAG-(\\d\\d)-"));
    for (int k = 0; k < n; ++k) {
        const std::string who = "N=" + std::to_string(n) + " run " + std::to_string(k);
        QProcess& p = *procs[k];
        const QString out = QString::fromUtf8(p.readAllStandardOutput());
        const bool exited = p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0 && out.contains("run done");
        check(exited, who + ": exit 0, run done");
        if (!exited) std::printf("%s detail:\n%s\n%s\n", who.c_str(), out.toUtf8().constData(), p.readAllStandardError().constData());

        const QString run = QStringLiteral("%1/run%2").arg(base).arg(k, 2, 10, QLatin1Char('0'));
        const QJsonObject plan = QJsonDocument::fromJson(read(run + "/run.json")).object();
        const QJsonArray rows = plan.value("cells").toArray();
        check(rows.size() == kCells, who + ": the plan holds its own cells");
        // Cells 001..K once each, attempt 1 only, replied, from this run's own plan.
        const QStringList cellDirs = QDir(run + "/cells").entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        QStringList want;
        for (int c = 1; c <= kCells; ++c) want << QString::number(c).rightJustified(3, '0');
        check(cellDirs == want, who + ": cells numbered 001..K once each");
        for (int c = 1; c <= kCells; ++c) {
            const QString cell = run + "/cells/" + want[c - 1];
            check(QDir(cell).entryList(QDir::Dirs | QDir::NoDotAndDotDot) == QStringList{"attempt-1"}, who + ": one attempt per cell");
            const QJsonObject rec = QJsonDocument::fromJson(read(cell + "/attempt-1/record.json")).object();
            const QJsonObject row = c - 1 < rows.size() ? rows[c - 1].toObject() : QJsonObject();
            const bool own = rec.value("state").toString() == "replied" && rec.value("cell").toInt() == c &&
                             rec.value("title").toString() == tag(k) + QString::number(c) &&
                             rec.value("request_sha256").toString() == row.value("request_sha256").toString() &&
                             !rec.value("request_sha256").toString().isEmpty() && rec.value("route_actual").toString() == "cli";
            check(own, who + " cell " + std::to_string(c) + ": replied, own title and request hash, route cli");
            if (!own) std::printf("record: %s\nplan row: %s\n", QJsonDocument(rec).toJson(QJsonDocument::Compact).left(1500).constData(),
                                  QJsonDocument(row).toJson(QJsonDocument::Compact).constData());
        }
        // No other run's tag anywhere in this run's folder; every JSON file and JSON line is whole.
        int files = 0;
        bool foreign = false, broken = false;
        QDirIterator it(run, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString f = it.next();
            const QByteArray bytes = read(f);
            ++files;
            for (auto m = anyTag.globalMatch(QString::fromUtf8(bytes)); m.hasNext();)
                if (m.next().captured(1).toInt() != k) foreign = true;
            QJsonParseError e{};
            if (f.endsWith(".json")) {
                (void)QJsonDocument::fromJson(bytes, &e);
                if (e.error != QJsonParseError::NoError) broken = true;
            } else if (f.endsWith(".jsonl")) {
                for (const QByteArray& l : bytes.split('\n'))
                    if (!l.trimmed().isEmpty()) {
                        (void)QJsonDocument::fromJson(l, &e);
                        if (e.error != QJsonParseError::NoError) broken = true;
                    }
            }
            if (broken || foreign) {
                std::printf("%s: %s%s in %s\n", who.c_str(), foreign ? "foreign tag " : "", broken ? "broken JSON" : "", f.toUtf8().constData());
                break;
            }
        }
        check(files > 3 && !foreign && !broken, who + ": no other run's output, every JSON file whole");
        // The fake (never the real program) ran for this process and saw this run's environment.
        const QJsonObject fr = QJsonDocument::fromJson(read(base + QStringLiteral("/fake-record-%1.json").arg(k))).object();
        const bool fakeOk = fr.value("schema").toString() == "mg.fake_claude.record/1" &&
                            fr.value("env").toObject().value("APPDATA").toString().contains("/home-" + tag(k) + "/");
        check(fakeOk, who + ": its own fake record (no network: the fake program only)");
        if (!fakeOk) std::printf("fake record: %s\n", QJsonDocument(fr).toJson(QJsonDocument::Compact).left(800).constData());
    }
    return seconds;
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_parallel_processes, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    gHome = tmp.path() + "/home";
    QDir().mkpath(gHome);
    const double five = runRound(tmp.path() + "/n5", 5);
    std::printf("factory_parallel_processes: N=5 took %.1f s\n", five);
    // N = 20 is not run here: it measured 78.5 s on 2026-12-22, over the ~60 s budget (follow-up).
    if (failures == 0) std::printf("factory_parallel_processes: OK\n");
    return failures == 0 ? 0 : 1;
}
