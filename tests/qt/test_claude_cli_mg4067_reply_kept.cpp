// MG-4067: the studio keeps a complete Claude Code reply even when the program does not end by itself. Every case goes
// through the studio's Claude Code route (CliStudioRoute) with the fake claude stand-in (never the real program):
//   ac01 the stand-in writes the whole success stream and stays alive; the idle limit (1 s) ends it: the send is ok with
//        the fixture's text, the reply file is in the provider folder, the call record says run_end idle_timeout and
//        reply_kept complete_after_end, one start;
//   ac02 Cancel after the complete stream: the send reports cancelled, the reply is saved unused (reply_kept
//        unused_after_cancel), one start; Cancel with a stream cut off before its result line stays a plain cancel;
//   ac03 a stream cut off before its result line: a failure, the raw stream saved in the provider folder, no reply file;
//   ac01 wall (reader finding, q-read-privacy.md): the total time limit (1.5 s, idle limit 20 s) ends a program that
//        stays alive after the whole success stream: the reply is kept as after the idle limit (run_end timeout);
//        a complete result line marked as an error stays a failure after that limit, with no reply kept.
// Nothing is sent again by itself in any case.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>
#include <chrono>
#include <thread>

#include "claude_cli_test_util.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/qt/cli_studio_route.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using namespace mg::test::cli;

namespace {

constexpr std::int64_t kT0 = 1800000000;

struct Rig {
    QTemporaryDir tmp;
    std::int64_t t = kT0;
    std::unique_ptr<CliStudioRoute> route;
    QString project() const { return tmp.filePath("project"); }
    QString replayedMark() const { return tmp.filePath("fake-replayed"); }
    void open(const char* fixtureName, const char* mode, int idleMs, int wallMs = 20000) {
        route = std::make_unique<CliStudioRoute>(tmp.filePath("settings/cli-route.json"), tmp.filePath("data"));
        route->setClock([this] { return t; });
        QVERIFY(route->load().ok());
        if (!route->state().chosen) QVERIFY(route->choose(true).ok());
        auto s = route->state().settings;
        if (s.model.empty()) {
            s.model = "claude-opus-5-5";
            QVERIFY(route->setSettings(s).ok());
        }
        CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_RECORD", tmp.filePath("fake-record.json").toStdString()},
                      {"FAKE_CLAUDE_FIXTURE", fixture(fixtureName).toStdString()},
                      {"FAKE_CLAUDE_MODE", mode},
                      {"FAKE_CLAUDE_REPLAYED", replayedMark().toStdString()}};
        p.timeoutMs = wallMs;
        p.idleTimeoutMs = idleMs;
        route->setProgram(p);
        QVERIFY(route->recordConsent("proj-1").ok());
    }
    CliSendPreview prepare() {
        auto p = route->prepare("proj-1", project(), "section_edit", "You edit songs.", "make the chorus brighter", mg::ai::SongContent::noSong());
        if (!p) qWarning("prepare: %s", p.error().code.c_str());
        return p.ok() ? p.value() : CliSendPreview{};
    }
    UsageReading reading() { return UsageReading{40, 30, t, "entered"}; }
    // Cancels once the fake has written and flushed its whole fixture (its FAKE_CLAUDE_REPLAYED file), not after a fixed
    // time: under load a fixed wait could cancel before the result line was written. The run drains what was written
    // when it stops, so every replayed line reaches the route. Bounded at 20 s.
    CliSendOutcome sendWithCancelAfterReplay() {
        const auto p = prepare();
        std::thread canceller([&] {
            for (int i = 0; i < 800 && !QFileInfo::exists(replayedMark()); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(25));
            route->cancel();
        });
        auto out = route->send(p, reading());
        canceller.join();
        return out;
    }
};

// The text of the fixture's result line, as the parser reads it (the reference the kept reply must equal).
std::string fixtureResultText(const char* name) {
    CliExpectations e;
    e.model = "claude-opus-5-5";
    return parseCliStream(readAll(fixture(name)).toStdString(), e, true).response.text;
}

QString fileText(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}

// MG-4610 FR-021: five tries to send with a personal limit of two calls. Per try: the decision, whether it started, its number and the
// calls left before it. With `blocked`, a file stands where the folder of the answers goes.
struct Tries {
    QStringList seen;
    int starts = 0, records = 0, notSaved = 0;
};
Tries fiveTries(bool blocked) {
    Tries out;
    Rig r;
    r.open("success.jsonl", "replay", 10000);
    auto s = r.route->state().settings;
    s.personalCallCap = 2;
    if (!r.route->setSettings(s).ok()) return out;
    const QString folder = CliStudioRoute::providerFolder(r.project());
    QFile inTheWay(folder + "/replies");
    if (blocked && !(QDir().mkpath(folder) && inTheWay.open(QIODevice::WriteOnly) && inTheWay.write("x") == 1)) return out;
    inTheWay.close();
    const auto old = r.reading();
    r.t += 5;
    // No reading, a good one, the one from before that send, a good one, and one over the limit.
    for (int i = 0; i < 5; ++i) {
        const auto p = r.prepare();
        const auto got = r.route->send(p, i == 0 ? std::optional<UsageReading>() : i == 2 ? old : r.reading());
        out.seen << QStringLiteral("%1 started=%2 number=%3 left=%4")
                        .arg(QString::fromStdString(got.decision.code)).arg(got.started ? 1 : 0).arg(got.callNumber).arg(p.callsLeft.personal.value_or(-1));
        if (got.started && got.callRecord.contains("reply_saved")) ++out.notSaved;
        r.t += 5;
    }
    out.starts = r.route->programStarts();
    out.records = static_cast<int>(readAll(folder + "/calls.jsonl").count('\n'));
    return out;
}

}  // namespace

class TestClaudeCliMg4067ReplyKept : public QObject {
    Q_OBJECT
private slots:
    void completeReplyKept() {
        Rig r;
        r.open("success.jsonl", "hang", 1000);
        const std::string expected = fixtureResultText("success.jsonl");
        QVERIFY(!expected.empty());
        const auto out = r.route->send(r.prepare(), r.reading());
        QVERIFY(out.started);
        QVERIFY2(out.response.ok, out.response.failure.code.c_str());
        QCOMPARE(QString::fromStdString(out.response.text), QString::fromStdString(expected));
        QCOMPARE(r.route->programStarts(), 1);
        QCOMPARE(QString::fromStdString(out.callRecord["run_end"].asString()), QString("idle_timeout"));
        QCOMPARE(QString::fromStdString(out.callRecord["reply_kept"].asString()), QString("complete_after_end"));
        QVERIFY(!out.replyPath.isEmpty());
        QCOMPARE(fileText(out.replyPath), QString::fromStdString(expected));
        QVERIFY(out.streamPath.isEmpty());  // a usable reply needs no stream file
        qInfo("mg4067 ac01: complete reply kept after idle_timeout, reply file %s, 1 start", qPrintable(QFileInfo(out.replyPath).fileName()));
    }
    void completeReplyKeptAtWallLimit() {
        Rig r;
        r.open("success.jsonl", "hang", 20000, 1500);
        const std::string expected = fixtureResultText("success.jsonl");
        QVERIFY(!expected.empty());
        const auto out = r.route->send(r.prepare(), r.reading());
        QVERIFY(out.started);
        QVERIFY2(out.response.ok, out.response.failure.code.c_str());
        QCOMPARE(QString::fromStdString(out.response.text), QString::fromStdString(expected));
        QCOMPARE(r.route->programStarts(), 1);
        QCOMPARE(QString::fromStdString(out.callRecord["run_end"].asString()), QString("timeout"));
        QCOMPARE(QString::fromStdString(out.callRecord["reply_kept"].asString()), QString("complete_after_end"));
        QVERIFY(!out.replyPath.isEmpty());
        QCOMPARE(fileText(out.replyPath), QString::fromStdString(expected));
        // A complete result line marked as an error is no reply to keep, after the same limit.
        Rig e;
        e.open("error_other.jsonl", "hang", 20000, 1500);
        const auto err = e.route->send(e.prepare(), e.reading());
        QVERIFY(err.started && !err.response.ok);
        QCOMPARE(QString::fromStdString(err.callRecord["run_end"].asString()), QString("timeout"));
        QVERIFY(!err.callRecord.contains("reply_kept"));
        QVERIFY(err.replyPath.isEmpty());
        QCOMPARE(e.route->programStarts(), 1);
        qInfo("mg4067 ac01 wall: complete reply kept after the total time limit; an error result stays a failure (%s)",
              err.response.failure.code.c_str());
    }
    void cancelKeepsUnused() {
        Rig r;
        r.open("success.jsonl", "hang", 10000);
        const std::string expected = fixtureResultText("success.jsonl");
        const auto out = r.sendWithCancelAfterReplay();
        QVERIFY(out.started);
        QVERIFY(!out.response.ok);  // the person asked to stop: the reply is not used
        QCOMPARE(QString::fromStdString(out.callRecord["run_end"].asString()), QString("cancelled"));
        QCOMPARE(QString::fromStdString(out.callRecord["reply_kept"].asString()), QString("unused_after_cancel"));
        QVERIFY(!out.replyPath.isEmpty());
        QCOMPARE(fileText(out.replyPath), QString::fromStdString(expected));
        QVERIFY(out.stoppedWithReply);
        QCOMPARE(r.route->programStarts(), 1);
        // MG-4046: the reply cannot be saved (a file stands where its folder goes); the outcome still says that it arrived.
        Rig b;
        b.open("success.jsonl", "hang", 10000);
        const QString folder = CliStudioRoute::providerFolder(b.project());
        QVERIFY(QDir().mkpath(folder));
        QFile block(folder + "/replies");
        QVERIFY(block.open(QIODevice::WriteOnly) && block.write("x") == 1);
        block.close();
        const auto unsaved = b.sendWithCancelAfterReplay();
        QVERIFY(unsaved.started && !unsaved.response.ok);
        QVERIFY(unsaved.replyPath.isEmpty());
        QVERIFY(unsaved.stoppedWithReply);
        QCOMPARE(QString::fromStdString(unsaved.keptReply), QString::fromStdString(expected));  // MG-4260: the studio shows it
        // MG-4610 FR-019: the record says that the text arrived and is in no file; it has no other field for it.
        QVERIFY(unsaved.callRecord["reply_saved"].isBool() && !unsaved.callRecord["reply_saved"].asBool(true));
        QVERIFY(!unsaved.callRecord.contains("reply_path"));
        QCOMPARE(b.route->programStarts(), 1);
        // The same for a send that finished; with the file written, and without any text, the field is left out.
        Rig d;
        d.open("success.jsonl", "replay", 10000);
        const QString place = CliStudioRoute::providerFolder(d.project());
        QVERIFY(QDir().mkpath(place));
        QFile inTheWay(place + "/replies");
        QVERIFY(inTheWay.open(QIODevice::WriteOnly) && inTheWay.write("x") == 1);
        inTheWay.close();
        const auto finished = d.route->send(d.prepare(), d.reading());
        QVERIFY(finished.started && finished.response.ok && finished.replyPath.isEmpty());
        QVERIFY(finished.callRecord["reply_saved"].isBool() && !finished.callRecord["reply_saved"].asBool(true));
        const auto lines = readAll(place + "/calls.jsonl");
        QVERIFY2(lines.contains("\"reply_saved\":false"), lines.constData());
        QVERIFY(!lines.contains(QByteArray::fromStdString(expected)));
        QVERIFY(QFile::remove(place + "/replies"));
        d.t += 5;  // a new reading of the usage for the second send
        const auto written = d.route->send(d.prepare(), d.reading());
        QVERIFY(written.started && !written.replyPath.isEmpty() && !written.callRecord.contains("reply_saved"));
        QCOMPARE(d.route->programStarts(), 2);
        // Cancel with a stream cut off before its result line: a plain cancel, no reply file.
        Rig c;
        c.open("truncated.jsonl", "hang", 10000);
        const auto plain = c.sendWithCancelAfterReplay();
        QVERIFY(plain.started && !plain.response.ok);
        QCOMPARE(QString::fromStdString(plain.callRecord["run_end"].asString()), QString("cancelled"));
        QVERIFY(!plain.callRecord.contains("reply_kept"));
        QVERIFY(plain.replyPath.isEmpty() && !plain.stoppedWithReply && plain.keptReply.empty());
        QVERIFY(!plain.callRecord.contains("reply_saved"));  // MG-4610: no whole text came
        QCOMPARE(c.route->programStarts(), 1);
        // MG-4610 FR-021: whether the answer could be saved changes no refusal, no limit and no count.
        const Tries saved = fiveTries(false), notSaved = fiveTries(true);
        QCOMPARE(saved.seen, (QStringList{"cli.usage.unknown started=0 number=0 left=2", "allow started=1 number=1 left=2", "cli.usage.unknown started=0 number=0 left=1",
                                          "allow started=1 number=2 left=1", "cli.calls.cap started=0 number=0 left=0"}));
        QCOMPARE(notSaved.seen, saved.seen);
        QCOMPARE(saved.starts, 2);
        QCOMPARE(notSaved.starts, 2);
        QCOMPARE(saved.records, 2);
        QCOMPARE(notSaved.records, 2);
        QCOMPARE(saved.notSaved, 0);  // the two runs do differ in what this feature writes
        QCOMPARE(notSaved.notSaved, 2);
        qInfo("mg4067 ac02: cancel after the result keeps the reply unused; cancel before it is a plain cancel");
    }
    void cutOffSavesStream() {
        Rig r;
        r.open("truncated.jsonl", "hang", 1000);
        const auto out = r.route->send(r.prepare(), r.reading());
        QVERIFY(out.started);
        QVERIFY(!out.response.ok);
        QCOMPARE(QString::fromStdString(out.response.failure.code), QString("cli.idle_timeout"));
        QVERIFY(out.replyPath.isEmpty());
        QVERIFY(!out.streamPath.isEmpty());
        QCOMPARE(fileText(out.streamPath).trimmed(), QString::fromUtf8(readAll(fixture("truncated.jsonl"))).trimmed());
        QCOMPARE(QString::fromStdString(out.callRecord["stream_path"].asString()),
                 QStringLiteral("replies/call-%1.stream.jsonl").arg(out.callNumber));
        QCOMPARE(r.route->programStarts(), 1);
        qInfo("mg4067 ac03: cut-off stream is a failure (cli.idle_timeout) and its raw stream is saved");
    }
};

MG_QTEST_MAIN(test_claude_cli_mg4067_reply_kept, TestClaudeCliMg4067ReplyKept)
#include "test_claude_cli_mg4067_reply_kept.moc"
