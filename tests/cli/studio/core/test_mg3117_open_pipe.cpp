// MG-3117 cli.mg3117.open_pipe: the two built programs with a request on standard input whose pipe stays open. At 10 seconds
// they still wait and have said nothing; by themselves they end after the documented 30 seconds, with exit 4 and
// ws.command.timeout, although the pipe is never closed. A complete request on an open pipe is refused in the same way, and one
// with a closed pipe runs. A program stopped from outside at 10 seconds leaves its song as it was and not in use.
// Without the direct end after a given-up read (finish() of both programs) they never end, and the test fails at 45 seconds.
// Own temporary folders; offline.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace {

const QByteArray kWhole = R"({"schema":"mg.workspace.command/1","command":"branch.list","params":{}})";
const QByteArray kHalf = R"({"schema":"mg.workspace.command/1","command":)";

struct Run {
    QString what;
    std::unique_ptr<QProcess> process = std::make_unique<QProcess>();
    qint64 ended = -1;  // milliseconds after the start of all
};

mg::Json jsonOf(const QByteArray& text) {
    auto j = mg::Json::parse(text.toStdString());
    return j.ok() ? j.value() : mg::Json();
}

}  // namespace

class TestMg3117OpenPipe : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
    QString song_ = QStringLiteral(MG_R6_SONGS_DIR "/main-01.mgl");

    QByteArray ws(const QStringList& args, int* code) {
        QProcess p;
        p.start(QStringLiteral(MG_WS_EXE), args);
        *code = p.waitForStarted(30000) && p.waitForFinished(60000) && p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -1;
        return p.readAllStandardOutput();
    }
    QString newSong(const QString& name) {
        const QString dir = tmp_.path() + "/" + name;
        int code = -1;
        ws({"import", song_, "--into", dir, "--seed", "7", "--json"}, &code);
        return code == 0 ? dir : QString();
    }
    mg::Json infoOf(const QString& dir) {
        int code = -1;
        const QByteArray said = ws({"info", dir, "--json"}, &code);
        return code == 0 ? jsonOf(said) : mg::Json();
    }

private slots:
    void openPipeEndsAfterThirtySeconds() {
        QVERIFY(tmp_.isValid());
        const QStringList dirs{newSong("half"), newSong("whole"), newSong("stopped")};
        std::vector<mg::Json> before;
        for (const QString& dir : dirs) {
            QVERIFY(!dir.isEmpty());
            before.push_back(infoOf(dir));
            QVERIFY(before.back()["latest"].isObject());
        }

        std::vector<Run> runs(4);
        QElapsedTimer clock;
        clock.start();
        const auto start = [&](Run& r, const QString& what, const QString& exe, const QStringList& args, const QByteArray& request) {
            r.what = what;
            r.process->start(exe, args);
            if (!r.process->waitForStarted(30000)) return false;
            r.process->write(request);
            return r.process->waitForBytesWritten(30000);  // the pipe stays open from here on
        };
        const QString wsExe = QStringLiteral(MG_WS_EXE), coreExe = QStringLiteral(MG_STUDIO_CORE_EXE);
        QVERIFY(start(runs[0], "midigenesis_ws command, half a request", wsExe, {"command", dirs[0], "--request", "-"}, kHalf));
        QVERIFY(start(runs[1], "midigenesis_ws command, a whole request", wsExe, {"command", dirs[1], "--request", "-"}, kWhole));
        QVERIFY(start(runs[2], "midigenesis_studio_core studio, half a request", coreExe, {"studio", "--request", "-", "--input", song_, "--json"}, kHalf));
        QVERIFY(start(runs[3], "midigenesis_ws command, stopped from outside", wsExe, {"command", dirs[2], "--request", "-"}, kHalf));

        QTest::qWait(static_cast<int>(std::max<qint64>(0, 10000 - clock.elapsed())));
        for (Run& r : runs) {
            QVERIFY2(r.process->state() == QProcess::Running, qPrintable(r.what + ": ended before 10 seconds"));
            QVERIFY2(r.process->bytesAvailable() == 0, qPrintable(r.what + ": an answer before the time limit"));
            r.process->setReadChannel(QProcess::StandardError);
            QVERIFY2(r.process->bytesAvailable() == 0, qPrintable(r.what + ": a message before the time limit"));
        }
        runs[3].process->kill();
        QVERIFY(runs[3].process->waitForFinished(30000));

        const auto running = [&] {
            bool any = false;
            for (std::size_t i = 0; i < 3; ++i) {
                if (runs[i].ended >= 0) continue;
                if (runs[i].process->state() == QProcess::NotRunning) runs[i].ended = clock.elapsed();
                else any = true;
            }
            return any;
        };
        while (running() && clock.elapsed() < 45000) QTest::qWait(50);
        for (std::size_t i = 0; i < 3; ++i) {
            Run& r = runs[i];
            const QByteArray said = r.process->readAllStandardOutput() + r.process->readAllStandardError();
            if (r.ended < 0) {
                r.process->kill();
                r.process->waitForFinished(30000);
            }
            QVERIFY2(r.ended >= 0, qPrintable(r.what + ": still running after 45 seconds"));
            QVERIFY2(r.ended >= 29000, qPrintable(r.what + ": ended after " + QString::number(r.ended) + " ms"));
            QVERIFY2(r.process->exitStatus() == QProcess::NormalExit && r.process->exitCode() == 4, qPrintable(r.what + ": " + QString::fromUtf8(said)));
            QVERIFY2(said.contains("ws.command.timeout") && said.contains("30 seconds"), qPrintable(r.what + ": " + QString::fromUtf8(said)));
        }

        for (int i = 0; i < 3; ++i) {
            const auto after = infoOf(dirs[i]);
            QCOMPARE(after["latest"].dump(), before[static_cast<std::size_t>(i)]["latest"].dump());
            QVERIFY(after["inUse"].isBool() && !after["inUse"].asBool());
        }
        // The open pipe is the cause: the same whole request runs when its pipe is closed.
        QProcess closed;
        closed.start(wsExe, {"command", dirs[1], "--request", "-"});
        QVERIFY(closed.waitForStarted(30000));
        closed.write(kWhole);
        closed.closeWriteChannel();
        QVERIFY(closed.waitForFinished(30000));
        QCOMPARE(closed.exitCode(), 0);
    }
};

MG_QTEST_GUILESS_MAIN(mg3117_open_pipe, TestMg3117OpenPipe)
#include "test_mg3117_open_pipe.moc"
