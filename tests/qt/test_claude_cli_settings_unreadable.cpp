// MG-4793: while cli-route.json cannot be read, Claude Code cannot be turned on and nothing writes the file. The refusal names the
// file. Before the repair, turning Claude Code on wrote the default settings over the file: no call cap, 0 calls started.
// Fake claude only; every file lies in the test's own temporary folder.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>
#include <mutex>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "claude_cli_test_util.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/qt/cli_studio_route.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using namespace mg::test::cli;

namespace {
constexpr std::int64_t kT0 = 1800000000;
const QString kUnreadable = QStringLiteral("cli.settings.unreadable");

struct Rig {
    QTemporaryDir tmp;
    std::int64_t t = kT0;
    std::unique_ptr<CliStudioRoute> route;
    QString file() const { return tmp.filePath("settings/cli-route.json"); }

    // The route as the studio opens it at a start.
    Status start() {
        route = std::make_unique<CliStudioRoute>(file(), tmp.filePath("data"));
        route->setClock([this] { return t; });
        const Status read = route->load();
        CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_RECORD", tmp.filePath("record.json").toStdString()},
                      {"FAKE_CLAUDE_FIXTURE", fixture("success.jsonl").toStdString()},
                      {"FAKE_CLAUDE_MODE", "replay"}};
        p.timeoutMs = 20000;
        p.idleTimeoutMs = 10000;
        route->setProgram(p);
        return read;
    }
    // A person who chose Claude Code, set a cap of `cap` calls and gave the consent.
    bool setUp(int cap) {
        if (!start().ok() || !route->choose(true).ok()) return false;
        auto s = route->state().settings;
        s.model = "claude-opus-5-5";
        s.personalCallCap = cap;
        return route->setSettings(s).ok() && route->recordConsent("proj-1").ok();
    }
    Result<CliSendPreview> prepare() {
        return route->prepare("proj-1", tmp.filePath("project"), "section_edit", "You edit songs.", "make the chorus brighter", SongContent::noSong());
    }
    CliSendOutcome send(const CliSendPreview& p) { return route->send(p, UsageReading{40, 30, t, "entered"}); }
    bool write(const QByteArray& b) const {
        QFile f(file());
        return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(b) == b.size();
    }
};

QString codeOf(const Status& s) { return s.ok() ? QStringLiteral("ok") : QString::fromStdString(s.error().code); }
QByteArray replaced(QByteArray text, const char* from, const char* to) {
    if (text.count(from) != 1) return {};
    return text.replace(from, to);
}
}  // namespace

class TestClaudeCliSettingsUnreadable : public QObject {
    Q_OBJECT
private slots:
    void refusedAndKept_data() {
        QTest::addColumn<QByteArray>("from");
        QTest::addColumn<QByteArray>("to");
        QTest::addColumn<QString>("why");
        auto row = [](const char* name, const char* from, const char* to, const char* why) {
            QTest::newRow(name) << QByteArray(from) << QByteArray(to) << QString::fromUtf8(why);
        };
        row("newer version", "mg.studio_cli_route/1", "mg.studio_cli_route/2", "a newer version of MidiGenesis wrote it");
        row("cut off", "", "", "it is damaged");  // half of the bytes
        row("pause limit 100", "\"pause_limit_percent\": 95", "\"pause_limit_percent\": 100", "the five-hour pause limit");
        row("cap is a text", "\"personal_call_cap\": 5", "\"personal_call_cap\": \"5\"", "personal_call_cap");
        row("count is a text", "\"personal_calls_started\": 1", "\"personal_calls_started\": \"1\"", "personal_calls_started");
        // A value that guards money, or says whether Claude Code was chosen, is not guessed when it is missing.
        row("count is missing", "\"personal_calls_started\"", "\"personal_calls\"", "the value of personal_calls_started is missing");
        row("cap is missing", "\"personal_call_cap\"", "\"call_cap\"", "the value of personal_call_cap is missing");
        row("proof run is missing", "\"proof_run\"", "\"proof\"", "the value of proof_run is missing");
        row("pause limit is missing", "\"pause_limit_percent\"", "\"pause_limit\"", "the value of pause_limit_percent is missing");
        row("chosen is missing", "\"chosen\"", "\"picked\"", "the value of chosen is missing");
        row("unknown proof run", "\"proof_run\": \"none\"", "\"proof_run\": \"Z\"", "proof_run");
        row("withdrawn is a text", "\"withdrawn\": false", "\"withdrawn\": \"no\"", "consents");
    }
    // Every way to write the file is refused by name, no program is started, and the bytes stay.
    void refusedAndKept() {
        QFETCH(QByteArray, from);
        QFETCH(QByteArray, to);
        QFETCH(QString, why);
        Rig r;
        QVERIFY(r.setUp(5));
        const auto shown = r.prepare();
        QVERIFY2(shown.ok(), shown.ok() ? "" : shown.error().code.c_str());
        QVERIFY(r.send(shown.value()).started);
        const QByteArray good = readAll(r.file());
        const QByteArray bad = from.isEmpty() ? good.left(good.size() / 2) : replaced(good, from.constData(), to.constData());
        QVERIFY2(!bad.isEmpty(), "precondition: the value is stored once");
        QVERIFY(r.write(bad));

        const Status read = r.start();
        QCOMPARE(codeOf(read), kUnreadable);
        const QString text = QString::fromStdString(read.error().message);
        QVERIFY2(text.contains(QDir::toNativeSeparators(r.file())) && text.contains(why), qPrintable(text));
        QVERIFY(r.route->settingsProblem().has_value());
        QCOMPARE(r.route->announcement(), text);
        QCOMPARE(codeOf(r.route->choose(true)), kUnreadable);
        QVERIFY(!r.route->state().chosen);
        QCOMPARE(codeOf(r.route->choose(false)), kUnreadable);
        CliRouteSettings s;
        s.model = "claude-opus-5-5";
        QCOMPARE(codeOf(r.route->setSettings(s)), kUnreadable);
        QCOMPARE(codeOf(r.route->recordConsent("proj-1")), kUnreadable);
        QCOMPARE(codeOf(r.route->withdrawAllConsent()), kUnreadable);
        const auto p = r.prepare();
        QVERIFY(!p.ok());
        QCOMPARE(QString::fromStdString(p.error().code), kUnreadable);
        const auto out = r.send(shown.value());  // a preview from before
        QVERIFY(!out.started);
        QCOMPARE(QString::fromStdString(out.decision.code), kUnreadable);
        QCOMPARE(r.route->programStarts(), 0);
        QCOMPARE(readAll(r.file()), bad);

        // The person puts the file back: it counts at once, with its cap and its count.
        QVERIFY(r.write(good));
        QCOMPARE(codeOf(r.route->choose(true)), QString("ok"));
        QVERIFY(!r.route->settingsProblem());
        QCOMPARE(r.route->state().settings.personalCallCap.value_or(-1), 5);
        QCOMPARE(r.route->state().personalCallsStarted, std::int64_t(1));
    }
    // The money case: a cap of 1 call that is used up still holds after a newer version wrote the file and it was put back.
    void aUsedUpCapStillHolds() {
        Rig r;
        QVERIFY(r.setUp(1));
        const auto p = r.prepare();
        QVERIFY(p.ok() && r.send(p.value()).started);
        const QByteArray good = readAll(r.file());
        QVERIFY(r.write(replaced(good, "mg.studio_cli_route/1", "mg.studio_cli_route/2")));
        QCOMPARE(codeOf(r.start()), kUnreadable);
        (void)r.route->choose(true);
        QVERIFY(r.write(good));
        QCOMPARE(codeOf(r.start()), QString("ok"));
        r.t += 10;
        const auto out = r.send(p.value());
        QVERIFY(!out.started);
        QCOMPARE(QString::fromStdString(out.decision.code), QString("cli.calls.cap"));
    }
    // A second program (a newer version) writes the file while this route is open: this route does not write over it and starts
    // nothing, because the call could not be counted.
    void writtenByANewerProgramMeanwhile() {
        Rig r;
        QVERIFY(r.setUp(5));
        const auto p = r.prepare();
        QVERIFY(p.ok());
        const QByteArray newer = replaced(readAll(r.file()), "mg.studio_cli_route/1", "mg.studio_cli_route/2");
        QVERIFY(r.write(newer));
        const auto out = r.send(p.value());
        QCOMPARE(QString::fromStdString(out.decision.code), kUnreadable);
        QCOMPARE(r.route->programStarts(), 0);
        QVERIFY(!QFile::exists(r.tmp.filePath("record.json")));
        CliRouteSettings s = r.route->state().settings;
        s.personalCallCap = 50;
        QCOMPARE(codeOf(r.route->setSettings(s)), kUnreadable);
        QCOMPARE(readAll(r.file()), newer);
    }
    // The money case with the window left open: after the refused send the person puts back a file whose cap is used up. The window
    // still remembers fewer calls; the file counts, for a preview made before as for a new one, and its count is not lowered.
    void aRepairedFileCountsInTheOpenWindow() {
        for (const bool refusedSend : {true, false}) {
            Rig r;
            QVERIFY(r.setUp(5));
            const auto p = r.prepare();
            QVERIFY(p.ok() && r.send(p.value()).started);  // this window: 1 of 5
            const QByteArray one = readAll(r.file());
            const QByteArray usedUp = replaced(one, "\"personal_calls_started\": 1", "\"personal_calls_started\": 5");
            QVERIFY(!usedUp.isEmpty());
            r.t += 10;
            if (refusedSend) {
                QVERIFY(r.write(replaced(one, "mg.studio_cli_route/1", "mg.studio_cli_route/2")));
                QCOMPARE(QString::fromStdString(r.send(p.value()).decision.code), kUnreadable);
            }
            QVERIFY(r.write(usedUp));
            const auto out = r.send(p.value());
            QVERIFY(!out.started);
            QCOMPARE(QString::fromStdString(out.decision.code), QString("cli.calls.cap"));
            QCOMPARE(readAll(r.file()), usedUp);
            const auto again = r.prepare();
            QVERIFY(again.ok());
            QCOMPARE(QString::fromStdString(r.send(again.value()).decision.code), QString("cli.calls.cap"));
            QCOMPARE(r.route->programStarts(), 1);
            QCOMPARE(r.route->state().personalCallsStarted, std::int64_t(5));
        }
    }
    // An older copy put back while the window is open does not take calls back: the next call is counted from the higher number.
    void theCountNeverGoesDown() {
        Rig r;
        QVERIFY(r.setUp(2));
        const QByteArray none = readAll(r.file());
        const auto p = r.prepare();
        QVERIFY(p.ok() && r.send(p.value()).started);
        QVERIFY(r.write(none));  // 0 calls
        r.t += 10;
        const auto second = r.send(p.value());
        QVERIFY2(second.started, second.decision.code.c_str());
        QCOMPARE(second.callNumber, std::int64_t(2));
        QCOMPARE(readJson(r.file())["personal_calls_started"].asInt(), std::int64_t(2));
        QVERIFY(r.write(none));
        QVERIFY(r.route->choose(true).ok());
        QCOMPARE(readJson(r.file())["personal_calls_started"].asInt(), std::int64_t(2));
    }
    // The file becomes unreadable after Send was pressed and before the program starts: the call cannot be counted, so nothing starts.
    void unreadableBetweenSendAndStart() {
        Rig r;
        QVERIFY(r.setUp(5));
        const auto p = r.prepare();
        QVERIFY(p.ok());
        const QByteArray newer = replaced(readAll(r.file()), "mg.studio_cli_route/1", "mg.studio_cli_route/2");
        std::mutex m;
        int asked = 0;
        r.route->setOfflineCheck([&] {  // asked at Send, right before the start, and by the watch on its own thread
            const std::lock_guard lock(m);
            if (++asked == 2) (void)r.write(newer);
            return NetworkHold();
        });
        const auto out = r.send(p.value());
        r.route->setOfflineCheck({});
        QVERIFY(asked >= 2);
        QCOMPARE(QString::fromStdString(out.decision.code), kUnreadable);
        QVERIFY(!out.started && r.route->programStarts() == 0);
        QVERIFY(!QFile::exists(r.tmp.filePath("record.json")));
        QCOMPARE(readAll(r.file()), newer);
    }
    // Another program chose another model after the preview: the send does not start with a model the person was not shown.
    void anotherModelThanThePreview() {
        Rig r;
        QVERIFY(r.setUp(5));
        const auto p = r.prepare();
        QVERIFY(p.ok());
        {
            CliStudioRoute second(r.file(), r.tmp.filePath("data"));
            QVERIFY(second.load().ok());
            CliRouteSettings s = second.state().settings;
            s.model = "claude-sonnet-5";
            QVERIFY(second.setSettings(s).ok());
            second.setProgram(r.route->program());
            QVERIFY(second.recordConsent("proj-1").ok());
        }
        const auto out = r.send(p.value());
        QVERIFY(!out.started);
        QCOMPARE(QString::fromStdString(out.decision.code), QString("cli.preview_mismatch"));
        QCOMPARE(r.route->programStarts(), 0);
    }
    // A file that cannot be opened (here a folder has its name) is named with its own way out.
    void cannotBeOpened() {
        Rig r;
        QVERIFY(QDir().mkpath(r.file()));
        const Status read = r.start();
        QCOMPARE(codeOf(read), kUnreadable);
        const QString text = QString::fromStdString(read.error().message);
        QVERIFY2(text.contains("it is not a file"), qPrintable(text));
        QCOMPARE(codeOf(r.route->choose(true)), kUnreadable);
        QVERIFY(QFileInfo(r.file()).isDir());
#ifdef _WIN32
        Rig held;  // another program holds the file and lets nobody read it
        QVERIFY(held.setUp(5));
        const HANDLE h = CreateFileW(reinterpret_cast<const wchar_t*>(held.file().utf16()), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        QVERIFY(h != INVALID_HANDLE_VALUE);
        const Status locked = held.start();
        const QString why = locked.ok() ? QString() : QString::fromStdString(locked.error().message);
        const QString chosen = codeOf(held.route->choose(true));
        CloseHandle(h);
        QVERIFY2(why.contains("it can't be opened") && why.contains("Close other programs"), qPrintable(why));
        QCOMPARE(chosen, kUnreadable);
        QCOMPARE(codeOf(held.route->choose(true)), QString("ok"));  // it counts again as soon as the other program lets go
        QCOMPARE(held.route->state().settings.personalCallCap.value_or(-1), 5);
#endif
    }
    // The values the person sees while the file cannot be read are defaults: Apply never writes them into the repaired file.
    void applyAfterARepairAsksAgain() {
        Rig r;
        QVERIFY(r.setUp(5));
        const QByteArray good = readAll(r.file());
        QVERIFY(r.write("{"));
        QCOMPARE(codeOf(r.start()), kUnreadable);
        const CliRouteSettings seen = r.route->state().settings;
        QVERIFY(!seen.personalCallCap);
        QVERIFY(r.write(good));
        QCOMPARE(codeOf(r.route->setSettings(seen)), QString("cli.settings.read_again"));
        QCOMPARE(readAll(r.file()), good);
        QCOMPARE(r.route->state().settings.personalCallCap.value_or(-1), 5);
    }
    // MG-4833: the way out the message names. The decision is recorded, the unreadable file is kept, and new settings count.
    void newSettingsOnlyByTheDecision() {
        for (const bool gone : {false, true}) {
            Rig r;
            QVERIFY(r.setUp(5));
            QVERIFY(gone ? QFile::remove(r.file()) : r.write("{"));
            // Nothing else than the decision makes new settings: the file was seen in this window.
            QCOMPARE(codeOf(r.route->choose(true)), kUnreadable);
            QCOMPARE(codeOf(r.route->recordConsent("proj-1")), kUnreadable);
            QCOMPARE(QFile::exists(r.file()), !gone);
            QCOMPARE(codeOf(r.route->startNewSettings()), QString("ok"));
            QVERIFY(!r.route->settingsProblem() && !r.route->state().chosen);
            QVERIFY(!r.route->state().settings.personalCallCap && r.route->state().consents.empty());
            QCOMPARE(readAll(r.file() + ".unreadable-1"), gone ? QByteArray() : QByteArray("{"));
            const QByteArray decisions = readAll(r.file() + ".decisions.jsonl");
            QVERIFY2(decisions.count('\n') == 1 && decisions.contains("start_new_settings") && decisions.contains(gone ? "missing" : "unreadable"),
                     decisions.constData());
            QCOMPARE(codeOf(r.start()), QString("ok"));  // the next start has no problem
            QCOMPARE(codeOf(r.route->choose(true)), QString("ok"));
        }
    }
    // MG-4833: the new settings keep the lines that show that a proof run was chosen, from the damaged file or from this window.
    void newSettingsKeepTheProofLines() {
        for (const QString how : {"damaged, next start", "gone, same window"}) {
            Rig r;
            QVERIFY(r.setUp(5));
            CliRouteSettings s = r.route->state().settings;
            s.proofRun = ProofRun::B;
            QCOMPARE(codeOf(r.route->setSettings(s)), QString("ok"));
            QVERIFY(readAll(r.file()).contains(" proof run "));
            if (how.startsWith("gone")) {
                QVERIFY(QFile::remove(r.file()));
            } else {
                QVERIFY(r.write("#" + readAll(r.file())));
                QCOMPARE(codeOf(r.start()), kUnreadable);
            }
            QCOMPARE(codeOf(r.route->startNewSettings()), QString("ok"));
            QVERIFY2(readAll(r.file()).count(" proof run ") == 1, qPrintable(how));
            QVERIFY(r.route->state().settings.proofRun == ProofRun::None);
        }
    }
    // MG-4833: a file that can be read after all is never replaced by the decision.
    void theDecisionReadsAgain() {
        Rig r;
        QVERIFY(r.setUp(5));
        const QByteArray good = readAll(r.file());
        QVERIFY(r.write("{"));
        QCOMPARE(codeOf(r.start()), kUnreadable);
        QVERIFY(r.write(good));
        QCOMPARE(codeOf(r.route->startNewSettings()), QString("cli.settings.read_again"));
        QCOMPARE(readAll(r.file()), good);
        QVERIFY(!QFile::exists(r.file() + ".decisions.jsonl"));
    }
    // MG-4833: at a start, a file that is gone counts as gone when any record of the studio shows an earlier use.
    void goneWithEarlierRecords_data() {
        QTest::addColumn<QString>("record");
        QTest::addColumn<bool>("used");
        QTest::newRow("usage log") << "data/usage-log.jsonl" << true;
        QTest::newRow("proof budget") << "data/proof-budget.jsonl" << true;
        QTest::newRow("a call of a song") << "data/projects/song-1/provider/claude-cli/calls.jsonl" << true;
        QTest::newRow("another file") << "data/projects/song-1/notes.txt" << false;
        QTest::newRow("nothing") << "" << false;
    }
    void goneWithEarlierRecords() {
        QFETCH(QString, record);
        QFETCH(bool, used);
        Rig r;
        if (!record.isEmpty()) {
            const QString path = r.tmp.filePath(record);
            QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write("{}\n") == 3);
        }
        const Status read = r.start();
        QCOMPARE(codeOf(read), used ? kUnreadable : QString("ok"));
        if (used) {
            const QString text = QString::fromStdString(read.error().message);
            QVERIFY2(text.contains("is missing, although earlier records show that it was there") && text.contains("Start with new settings"), qPrintable(text));
            QVERIFY(r.route->chosenOrUnknown());
        }
        QCOMPARE(codeOf(r.route->choose(true)), used ? kUnreadable : QString("ok"));
        QCOMPARE(QFile::exists(r.file()), !used);
    }
    // MG-4833: another program takes the file away after Send was pressed: nothing starts and no new file with a count of 1 appears.
    void goneBetweenSendAndStart() {
        Rig r;
        QVERIFY(r.setUp(5));
        const auto p = r.prepare();
        QVERIFY(p.ok());
        std::mutex m;
        int asked = 0;
        r.route->setOfflineCheck([&] {
            const std::lock_guard lock(m);
            if (++asked == 2) (void)QFile::remove(r.file());
            return NetworkHold();
        });
        const auto out = r.send(p.value());
        r.route->setOfflineCheck({});
        QCOMPARE(QString::fromStdString(out.decision.code), kUnreadable);
        QVERIFY(!out.started && r.route->programStarts() == 0);
        QVERIFY(!QFile::exists(r.file()));
    }
    // No other AI takes the place of a Claude Code that may be chosen. "Off" counts in a file of this version with one bad value; in
    // a newer version's file it is not known what the word means, so it holds the others back too.
    void chosenOrUnknown() {
        Rig r;
        QVERIFY(r.setUp(5));
        const QByteArray newer = replaced(readAll(r.file()), "mg.studio_cli_route/1", "mg.studio_cli_route/2");
        QVERIFY(r.write(newer));
        (void)r.start();
        QVERIFY(!r.route->state().chosen && r.route->chosenOrUnknown());
        const QByteArray newerOff = replaced(newer, "\"chosen\": true", "\"chosen\": false");
        QVERIFY(r.write(newerOff));
        (void)r.start();
        QVERIFY(r.route->chosenOrUnknown());
        QVERIFY(r.write(replaced(replaced(newerOff, "mg.studio_cli_route/2", "mg.studio_cli_route/1"), "\"proof_run\": \"none\"", "\"proof_run\": \"Z\"")));
        QCOMPARE(codeOf(r.start()), kUnreadable);
        QVERIFY(!r.route->chosenOrUnknown());
    }
    // A stored consent counts only when it says "not withdrawn": without that value the next send asks again.
    void aConsentWithoutItsAnswerDoesNotCount() {
        Rig r;
        QVERIFY(r.setUp(5));
        QVERIFY(r.route->hasConsent("proj-1"));
        Json j = readJson(r.file());
        j["consents"]["proj-1"].mutObject().erase("withdrawn");
        QVERIFY(r.write(QByteArray::fromStdString(j.dump(2) + "\n")));
        QVERIFY(r.start().ok());
        QVERIFY(!r.route->hasConsent("proj-1"));
        const auto p = r.prepare();
        QVERIFY(p.ok());
        QCOMPARE(QString::fromStdString(r.send(p.value()).decision.code), QString("consent.required"));
        QCOMPARE(r.route->programStarts(), 0);
    }
    // A file that can be read is written back byte for byte, and a first start has no problem.
    void readableFilesAreUnchanged() {
        Rig r;
        QVERIFY(r.start().ok() && !r.route->settingsProblem() && !r.route->chosenOrUnknown());
        QVERIFY(!QFile::exists(r.file()));
        QVERIFY(r.setUp(5));
        const QByteArray good = readAll(r.file());
        QVERIFY(r.start().ok());
        QVERIFY(r.route->setSettings(r.route->state().settings).ok());
        QCOMPARE(readAll(r.file()), good);
    }
};

MG_QTEST_GUILESS_MAIN("test_claude_cli_settings_unreadable", TestClaudeCliSettingsUnreadable)
#include "test_claude_cli_settings_unreadable.moc"
