// The way of a person who stops a compose, through the real programs (MG-3028 SC-005, MG-3020 SC-006). A longer song is composed
// until the stop finds it at work, so no test depends on the speed of the machine.
//   key    Ctrl+C in `midigenesis_ws compose`, sent to the console of the program: exit code 5 and the shown text
//   kill   Ctrl+C, then the program is ended before it has answered. The song is opened again: the finished stage is there with its
//          notes, a new compose runs to its end and the drafts of the first one are as they were
//   limit  `compose --time-limit 1`: exit code 9 and the shown text
//   tool   the compose tool of midigenesis_ws_mcp: cancelled by notifications/cancelled, and stopped by time_limit_seconds; a
//          request sent behind it is answered after it
// Offline: neither program asks an AI service here, so nothing can be sent twice; the counted case is
// backlog.mg_3028.ac01_cancel_lets_sent_parts_finish.
#include "mg_test_main.h"
#include "console_key.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <cstdio>
#include <functional>
#include <string>

namespace {
int failures = 0;
bool check(bool ok, const QString& what) {
    if (!ok) {
        std::printf("FAIL %s\n", qPrintable(what));
        ++failures;
    }
    return ok;
}
QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
struct Done {
    int code = -1;
    QString out, err;
    QJsonObject json() const { return QJsonDocument::fromJson(out.toUtf8()).object(); }
};
Done ws(const QStringList& args) {
    QProcess p;
    p.start(QStringLiteral(MG_WS_EXE), args);
    if (!p.waitForFinished(300000)) return {};
    return {p.exitCode(), QString::fromUtf8(p.readAllStandardOutput()), QString::fromUtf8(p.readAllStandardError())};
}
// 1, 2, 4, ... times 128 bars.
QString longForm(int doublings) {
    QString form = "A:32,B:32,C:32,D:32";
    for (int i = 0; i < doublings; ++i) form += "," + form;
    return form;
}
constexpr int kSizes = 5;  // the last one is the longest song there may be, 2048 bars
QString newSong(const QString& root, const QString& name) {
    const QString dir = root + "/" + name;
    const Done d = ws({"import", QStringLiteral(MG_SONG), "--into", dir, "--json"});
    check(d.code == 0, name + ": the song is made: " + d.out + d.err);
    return dir;
}
QStringList composeArgs(const QString& dir, int size) {
    return {"compose", dir, "--preset", "progressive_trance", "--form", longForm(size), "--rounds", "1", "--progress"};
}

// What the text after a stop says; else what is wrong. Planted texts below are refused by it.
QString textFault(const QString& out, const QString& first, const QString& review) {
    if (!out.startsWith(first)) return "it doesn't begin with the reason";
    const qsizetype listed = out.count("\n  section ");
    if (listed == 0 || !out.contains(QStringLiteral("remaining parts (%1):\n").arg(listed))) return "the list and its number differ";
    if (!out.contains(QStringLiteral(" accepted, 0 attempted, %1 never attempted").arg(listed))) return "the counts differ from the list";
    if (!out.contains("NOT COMPLETE, only the written parts of ") || !out.contains(review)) return "it reads as complete";
    if (!out.contains("proposal on draft branch ") || !out.contains("; main unchanged; no provider was contacted")) return "it doesn't name the draft";
    return {};
}
QString draftOf(const QString& out) { return out.section("proposal on draft branch ", 1).section(' ', 0, 0); }
void opens(const QString& dir, const QString& branch, const QString& what) {
    const QString midi = dir + "-" + QString::number(qHash(branch)) + ".mid";
    const Done d = ws({"export", dir, "--branch", branch, "--out", midi});
    check(d.code == 0 && QFileInfo(midi).size() > 200, what + ": the draft " + branch + " opens and has notes: " + d.out + d.err);
}

// Starts a compose and presses Ctrl+C when its rhythm stage starts. False: this song was finished before.
bool cancelled(QProcess& p, const QString& dir, int size, QByteArray& err) {
    testkey::ownConsole(p);
    p.start(QStringLiteral(MG_WS_EXE), composeArgs(dir, size));
    check(p.waitForStarted(30000), "the program starts");
    p.setReadChannel(QProcess::StandardError);
    QElapsedTimer t;
    for (t.start(); t.elapsed() < 300000 && !err.contains("rhythm: running") && p.state() != QProcess::NotRunning;) {
        p.waitForReadyRead(50);
        err += p.readAllStandardError();
    }
    check(err.contains("rhythm: running"), "the rhythm stage starts: " + QString::fromUtf8(err.right(400)));
    if (p.state() == QProcess::NotRunning || !testkey::send(p, testkey::Key::CtrlC)) return false;
    for (t.restart(); t.elapsed() < 30000 && !err.contains("Stopping: no further part starts.") && p.state() != QProcess::NotRunning;) {
        p.waitForReadyRead(20);
        err += p.readAllStandardError();
    }
    err += p.readAllStandardError();
    return err.contains("Stopping: no further part starts.");
}

void keyMode(const QString& root) {
    for (int size = 0; size < kSizes; ++size) {
        const QString dir = newSong(root, QStringLiteral("key%1").arg(size));
        QProcess p;
        QByteArray err;
        const bool pressed = cancelled(p, dir, size, err);
        check(p.waitForFinished(300000), "the program ends");
        if (!pressed || p.exitCode() == 0) continue;
        const QString out = QString::fromUtf8(p.readAllStandardOutput());
        check(p.exitCode() == 5, "exit code 5: " + QString::number(p.exitCode()));
        const QString fault = textFault(out, "cancelled: ", "critique stop: skipped_cancel");
        check(fault.isEmpty(), fault + ":\n" + out);
        check(!err.contains("review: running"), "no review ran");
        opens(dir, draftOf(out), "after Ctrl+C");
        // planted: a part tried in vain, a part left out, a whole song
        QString tried = out, fewer = out, whole = out;
        tried.replace(" accepted, 0 attempted, ", " accepted, 1 attempted, ");
        const qsizetype at = fewer.indexOf("\n  section ");
        fewer.remove(at, fewer.indexOf('\n', at + 1) - at);
        whole.replace("NOT COMPLETE, only the written parts of ", "composed ");
        for (const QString& planted : {tried, fewer, whole})
            check(!textFault(planted, "cancelled: ", "critique stop: skipped_cancel").isEmpty(), "a planted text is refused");
        return;
    }
    check(false, "no song was long enough to be cancelled");
}

QJsonObject drafts(const QString& dir) {  // name -> the whole record of the branch
    const Done d = ws({"info", dir, "--json"});
    check(d.code == 0, "the song opens again: " + d.out + d.err);
    QJsonObject out;
    for (const auto& b : d.json()["branches"].toArray())
        if (b.toObject()["name"].toString() != "main") out[b.toObject()["name"].toString()] = b;
    return out;
}
void killMode(const QString& root) {
    for (int size = 1; size < kSizes; ++size) {
        const QString dir = newSong(root, QStringLiteral("kill%1").arg(size));
        QProcess p;
        QByteArray err;
        const bool pressed = cancelled(p, dir, size, err);
        const bool alive = p.state() != QProcess::NotRunning;
        p.kill();  // only the program this test started
        check(p.waitForFinished(30000), "the program is ended");
        if (!pressed || !alive || p.exitStatus() != QProcess::CrashExit) {
#ifdef _WIN32
            if (!pressed || !alive || p.exitCode() == 0 || p.exitCode() == 5) continue;  // it had answered before the kill
#else
            continue;
#endif
        }
        check(p.readAllStandardOutput().isEmpty(), "it was ended before its answer");
        const QJsonObject kept = drafts(dir);
        QString written;  // a draft with finished parts, not only the plan
        for (const QString& name : kept.keys())
            if (name.contains("parallel/batch")) written = name;
        if (!check(!written.isEmpty(), "the drafts of the finished parts are there: " + kept.keys().join(", "))) return;
        opens(dir, written, "after the kill");
        const Done again = ws({"compose", dir, "--preset", "progressive_trance", "--form", "A:8,B:8", "--rounds", "0", "--json"});
        check(again.code == 0 && again.json()["complete"].toBool() && again.json()["provider_calls"].toInt(-1) == 0, "a new compose runs to its end: " + again.out.left(400) + again.err);
        const QJsonObject after = drafts(dir);
        for (const QString& name : kept.keys()) check(after[name] == kept[name], "the draft " + name + " is as it was");
        return;
    }
    check(false, "no song was long enough to be ended at work");
}

void limitMode(const QString& root) {
    for (int size = 0; size < kSizes; ++size) {
        const QString dir = newSong(root, QStringLiteral("limit%1").arg(size));
        const Done d = ws(composeArgs(dir, size) << "--time-limit" << "1");
        if (d.code == 0) continue;
        check(d.code == 9, "exit code 9: " + QString::number(d.code) + d.err);
        const QString fault = textFault(d.out, "time limit: ", "critique stop: skipped_time_stop");
        check(fault.isEmpty(), fault + ":\n" + d.out);
        return;
    }
    check(false, "every song was finished within a second");
}

QByteArray message(const QJsonObject& o) { return QJsonDocument(o).toJson(QJsonDocument::Compact) + "\n"; }
QByteArray composeCall(int id, int size, int limit) {
    QJsonObject args{{"preset", "progressive_trance"}, {"form", longForm(size)}, {"critique_rounds", 1}};
    if (limit > 0) args["time_limit_seconds"] = limit;
    return message({{"jsonrpc", "2.0"}, {"id", id}, {"method", "tools/call"}, {"params", QJsonObject{{"name", "song.compose_draft"}, {"arguments", args}}}});
}
QString noteFault(const QJsonObject& a, const QString& reason, const QString& words) {
    qsizetype never = 0;
    for (const auto& w : a["windows"].toArray()) {
        const QString state = w.toObject()["attempt_state"].toString();
        if (state == "never_attempted" && w.toObject()["not_sent_reason"].toString() == reason) ++never;
        else if (state != "accepted") return "a part is neither written nor stopped";
    }
    const QString note = a["note"].toString();
    if (a["complete"].toBool(true) || never == 0 || never != a["missing_parts"].toArray().size()) return "it reads as complete";
    if (!note.contains(QStringLiteral(" accepted, 0 attempted, %1 never attempted").arg(never)) || note.count("\nnever attempted: ") != never) return "the text lacks a part";
    if (note.count(": " + words) < never) return "the text lacks the reason";
    return {};
}
void toolMode(const QString& root) {
    bool cancel = false, limit = false;
    for (int size = 0; size < kSizes && !(cancel && limit); ++size) {
        const QString dir = newSong(root, QStringLiteral("tool%1").arg(size));
        QProcess host;
        host.start(QStringLiteral(MG_WS_MCP_EXE), {"--workspace", dir, "--grant-propose"});
        check(host.waitForStarted(30000), "the host starts");
        QByteArray out;
        const auto answers = [&](qsizetype n) {
            QElapsedTimer t;
            for (t.start(); t.elapsed() < 300000 && out.count('\n') < n && host.state() != QProcess::NotRunning;) {
                host.waitForReadyRead(100);
                out += host.readAllStandardOutput();
            }
            return check(out.count('\n') >= n, "the host answers: " + QString::fromUtf8(host.readAllStandardError()));
        };
        host.write(message({{"jsonrpc", "2.0"}, {"id", 1}, {"method", "initialize"},
                            {"params", QJsonObject{{"protocolVersion", "2025-11-25"}, {"capabilities", QJsonObject{}}, {"clientInfo", QJsonObject{{"name", "t"}, {"version", "1"}}}}}}));
        if (!answers(1)) return;
        host.write(message({{"jsonrpc", "2.0"}, {"method", "notifications/initialized"}}));
        host.write(composeCall(2, size, 0));
        host.write(message({{"jsonrpc", "2.0"}, {"id", 3}, {"method", "ping"}}));
        host.write(message({{"jsonrpc", "2.0"}, {"method", "notifications/cancelled"}, {"params", QJsonObject{{"requestId", 3}}}}));  // of another request
        host.waitForBytesWritten(5000);
        host.waitForReadyRead(300);  // some parts are written
        host.write(message({{"jsonrpc", "2.0"}, {"method", "notifications/cancelled"}, {"params", QJsonObject{{"requestId", 2}}}}));
        host.write(composeCall(4, size, 1));
        if (!answers(4)) return;
        host.closeWriteChannel();
        host.waitForFinished(30000);
        const QList<QByteArray> lines = out.split('\n');
        const auto answer = [&](int i) { return QJsonDocument::fromJson(lines[i]).object(); };
        check(answer(1)["id"].toInt() == 2 && answer(2)["id"].toInt() == 3 && answer(3)["id"].toInt() == 4, "the answers come in the order of the requests");
        const QJsonObject first = answer(1)["result"].toObject()["structuredContent"].toObject(), second = answer(3)["result"].toObject()["structuredContent"].toObject();
        check(!first.isEmpty() && !second.isEmpty(), "both composes have an answer: " + QString::fromUtf8(out.left(1500)));
        if (!cancel && first["cancelled"].toBool() && !first["complete"].toBool(true)) {
            cancel = true;
            const QString fault = noteFault(first, "cancel", "cancelled");
            check(fault.isEmpty(), fault + ":\n" + first["note"].toString());
        }
        check(!second.contains("cancelled"), "the cancel of the first compose isn't one of the second");
        if (!limit && second["time_stop"].toBool()) {
            limit = true;
            const QString fault = noteFault(second, "time_stop", "the time limit was reached");
            check(fault.isEmpty(), fault + ":\n" + second["note"].toString());
        }
    }
    check(cancel, "a compose of the tool was cancelled at work");
    check(limit, "a compose of the tool was stopped by its time limit");
}
}  // namespace

MG_TEST_MAIN_ARGS(compose_stop_path, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const QString mode = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QString();
    QTemporaryDir tmp;
    if (!check(tmp.isValid(), "a folder of its own")) return 1;
    if (mode == "key") keyMode(tmp.path());
    else if (mode == "kill") killMode(tmp.path());
    else if (mode == "limit") limitMode(tmp.path());
    else if (mode == "tool") toolMode(tmp.path());
    else {
        std::printf("usage: compose_stop_path key|kill|limit|tool\n");
        return 2;
    }
    if (failures == 0) std::printf("compose_stop_path: OK %s\n", qPrintable(mode));
    return failures == 0 ? 0 : 1;
}
