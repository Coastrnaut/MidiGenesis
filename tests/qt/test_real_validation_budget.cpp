// MG-1079 money limits of the real_validation developer tool, driven in process with MOCKS ONLY: the wire probe
// (mgrv::testing::wireProbe) sends fixed fake requests through the real wire guard over a scripted mock adapter, and the
// production command runs with its scripted mock stages. No key is read, no provider is contacted, every ledger and
// spend file is a temporary file and every value is fake.
#include "mg_test_main.h"
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QCoreApplication>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtTest>
#include <cmath>

#include "../tools/real_validation.h"
#include "midigenesis/core/json.h"

using namespace mg;

namespace {
Json readJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}
QString micros(std::int64_t m) { return QString::number(static_cast<double>(m) / 1e6, 'f', 6); }
std::int64_t worstMicros(double usd) { return static_cast<std::int64_t>(std::ceil(usd * 1e6 - 1e-6)); }
// Plants spent amounts in a temporary spend file: one dispatch and one result line per entry.
void plantSpend(const QString& path, double usd, int lines = 1) {
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Append));
    for (int i = 0; i < lines; ++i) {
        const std::string id = "planted#" + std::to_string(i);
        f.write(("{\"event\":\"dispatch\",\"id\":\"" + id + "\",\"worst_usd\":" + std::to_string(usd / lines) + "}\n").c_str());
        f.write(("{\"event\":\"result\",\"id\":\"" + id + "\",\"charged_usd\":" + std::to_string(usd / lines) + "}\n").c_str());
    }
}
}  // namespace

class TestRealValidationBudget : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QVERIFY(dir_.isValid()); }
    void roomOneMicroShortIsRefused();
    void concurrentReservationsNeverPassTheCap();
    void crashAfterReservationStaysCharged();
    void cumulativeCapBelowSpend();
    void allowanceStopsTheRun();
    void limitReportOnlyWithAllowance();
    void malformedAmountsAreUsageErrors();
    void timeoutAfterDispatchIsNotResent();
    void deadlines();
    void truncatedAlbumBibleIsRefused();
    void reservationCheckIsFast();
    void twoProcessReservationsNeverPassTheCap();
    void twoProcessChild();

private:
    QTemporaryDir dir_;
    int n_ = 0;
    QString path(const QString& n) const { return dir_.filePath(n); }
    QString fresh(const QString& stem) { return path(QString("%1-%2").arg(stem).arg(++n_)); }
    QStringList base(const QString& spend, const QString& out) const { return {"--mock", "yes", "--spend-file", spend, "--out", out}; }
};

void TestRealValidationBudget::roomOneMicroShortIsRefused() {
    // (1) The worst case of the probe request, then a cap leaving room of W - 1 micro-USD: refused, nothing sent.
    const auto w = mgrv::testing::wireProbe(base(fresh("w.jsonl"), fresh("w-out")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(w[0].code), QString("ok"));
    const std::int64_t W = worstMicros(w[0].worstUsd);
    QVERIFY(W > 1);
    const QString spend = fresh("short.jsonl");
    auto r = mgrv::testing::wireProbe(base(spend, fresh("short-out")) + QStringList{"--cap", micros(W - 1)}, 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("budget.over_share"));
    QCOMPARE(r[0].adapterSends, std::int64_t(0));
    QCOMPARE(mgrv::testing::spendTotalMicrosOf(spend), std::int64_t(0));  // no reservation stays open
    QVERIFY(!QFileInfo::exists(spend));
    // Exactly the worst case fits.
    r = mgrv::testing::wireProbe(base(fresh("exact.jsonl"), fresh("exact-out")) + QStringList{"--cap", micros(W)}, 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));
    QCOMPARE(r[0].adapterSends, std::int64_t(1));
}

void TestRealValidationBudget::concurrentReservationsNeverPassTheCap() {
    // (2) Room for exactly one worst case; two threads, each with its own wire, race 100 times over one spend file.
    const auto w = mgrv::testing::wireProbe(base(fresh("cw.jsonl"), fresh("cw-out")), 1, mgrv::testing::WireProbeMode::Answer);
    const std::int64_t W = worstMicros(w[0].worstUsd);
    for (int t = 0; t < 100; ++t) {
        const QString spend = fresh("race.jsonl");
        const auto r = mgrv::testing::wireProbe(base(spend, fresh("race-out")) + QStringList{"--cap", micros(W)}, 1,
                                                mgrv::testing::WireProbeMode::Answer, 2);
        QCOMPARE(r.size(), std::size_t(2));
        const int ok = (r[0].code == "ok") + (r[1].code == "ok");
        const int refused = (r[0].code == "budget.over_share") + (r[1].code == "budget.over_share");
        QVERIFY2(ok == 1 && refused == 1, qPrintable(QString("trial %1: %2 / %3").arg(t).arg(QString::fromStdString(r[0].code), QString::fromStdString(r[1].code))));
        QVERIFY(mgrv::testing::spendTotalMicrosOf(spend) <= W);
    }
}

void TestRealValidationBudget::crashAfterReservationStaysCharged() {
    // (3) The dispatch line (the durable reservation) is written, then the process "stops": the request stays charged
    // at its worst case and the next request sees it.
    const QString spend = fresh("crash.jsonl");
    const auto r = mgrv::testing::wireProbe(base(spend, fresh("crash-out")), 1, mgrv::testing::WireProbeMode::CrashAfterDispatch);
    QCOMPARE(QString::fromStdString(r[0].code), QString("crashed"));
    const std::int64_t W = worstMicros(r[0].worstUsd);
    QCOMPARE(mgrv::testing::spendTotalMicrosOf(spend), W);
    // A cap of 2W - 1: the recovered reservation leaves room W - 1, so the next request is refused.
    const auto next = mgrv::testing::wireProbe(base(spend, fresh("crash-out2")) + QStringList{"--cap", micros(2 * W - 1)}, 1,
                                               mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(next[0].code), QString("budget.over_share"));
    QCOMPARE(next[0].adapterSends, std::int64_t(0));
}

void TestRealValidationBudget::cumulativeCapBelowSpend() {
    // (4) Share spend 100 USD and --cap 2.40: refused, the message names the cap as cumulative.
    const QString spend = fresh("hundred.jsonl");
    plantSpend(spend, 100.0);
    const auto r = mgrv::testing::wireProbe(base(spend, fresh("hundred-out")) + QStringList{"--cap", "2.40"}, 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("budget.cap_below_spent"));
    QCOMPARE(r[0].adapterSends, std::int64_t(0));
    QCOMPARE(mgrv::testing::spendTotalMicrosOf(spend), std::int64_t(100'000'000));
}

void TestRealValidationBudget::allowanceStopsTheRun() {
    // (5) An allowance of 2 worst cases. Each answer is charged its reported usage (full output, so more than half the
    // worst case): the second request fits (spent + W <= 2W), the third would pass the allowance and is refused.
    const auto w = mgrv::testing::wireProbe(base(fresh("aw.jsonl"), fresh("aw-out")), 1, mgrv::testing::WireProbeMode::Answer);
    const std::int64_t W = worstMicros(w[0].worstUsd);
    const QString spend = fresh("allow.jsonl");
    plantSpend(spend, 1.0);  // earlier runs' spend does not count against this run's allowance
    const auto r = mgrv::testing::wireProbe(base(spend, fresh("allow-out")) + QStringList{"--allowance-usd", micros(2 * W)}, 3,
                                            mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));
    QCOMPARE(QString::fromStdString(r[1].code), QString("ok"));
    QCOMPARE(QString::fromStdString(r[2].code), QString("budget.over_allowance"));
    QCOMPARE(r[2].adapterSends, std::int64_t(2));
}

void TestRealValidationBudget::limitReportOnlyWithAllowance() {
    // FR-005: the five fields only with --allowance-usd; a dry run without it has no limits object (byte-identical).
    const QString with = fresh("lim-with"), without = fresh("lim-without");
    QCOMPARE(mgrv::run({"real_validation", "fullsong", "--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--out", with, "--spend-file",
                        fresh("lim.jsonl"), "--windows", "first-window-per-track", "--allowance-usd", "1000"}),
             0);
    const Json d = readJson(QDir(with).filePath("dry-run.json"));
    for (const char* k : {"cap_cumulative_usd", "allowance_usd", "share_spent_usd", "run_spent_usd", "run_reserved_usd"}) {
        QVERIFY2(d["limits"][k].isString(), k);
        QVERIFY2(QString::fromStdString(d["limits"][k].asString()).contains(QRegularExpression("^[0-9]+\\.[0-9]{6}$")), k);
    }
    QCOMPARE(QString::fromStdString(d["limits"]["allowance_usd"].asString()), QString("1000.000000"));
    QCOMPARE(mgrv::run({"real_validation", "fullsong", "--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--out", without, "--spend-file",
                        fresh("lim2.jsonl"), "--windows", "first-window-per-track"}),
             0);
    QVERIFY(!readJson(QDir(without).filePath("dry-run.json")).contains("limits"));
    // An allowance below the run's worst case refuses the dry run.
    const QString small = fresh("lim-small");
    QCOMPARE(mgrv::run({"real_validation", "fullsong", "--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--out", small, "--spend-file",
                        fresh("lim3.jsonl"), "--windows", "first-window-per-track", "--allowance-usd", "0.000001"}),
             3);    // T026: the production preflight carries the same report with --allowance-usd and none without it (dry runs).
    const QString pw = fresh("prod-lim"), pn = fresh("prod-nolim");
    mgrv::run({"real_validation", "production", "--mock", "yes", "--dry-run", "yes", "--out", pw, "--work", fresh("prod-lim-work"), "--spend-file",
               fresh("prod-lim.jsonl"), "--allowance-usd", "1000"});
    const Json pf = readJson(QDir(pw).filePath("preflight.json"));
    QCOMPARE(QString::fromStdString(pf["limits"]["allowance_usd"].asString()), QString("1000.000000"));
    for (const char* k : {"cap_cumulative_usd", "share_spent_usd", "run_spent_usd", "run_reserved_usd"}) QVERIFY2(pf["limits"][k].isString(), k);
    mgrv::run({"real_validation", "production", "--mock", "yes", "--dry-run", "yes", "--out", pn, "--work", fresh("prod-nolim-work"), "--spend-file",
               fresh("prod-nolim.jsonl")});
    QVERIFY(QFileInfo::exists(QDir(pn).filePath("preflight.json")));
    QVERIFY(!readJson(QDir(pn).filePath("preflight.json")).contains("limits"));
}

void TestRealValidationBudget::malformedAmountsAreUsageErrors() {
    // FR-006: decimal strings with at most six fraction digits; anything else is a usage error (exit 2), nothing runs.
    for (const char* bad : {"1e2", "-1", "2.4000001", "abc", ""}) {
        const QString out = fresh("bad-out");
        QCOMPARE(mgrv::run({"real_validation", "fullsong", "--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--out", out, "--cap", bad}), 2);
        QCOMPARE(mgrv::run({"real_validation", "fullsong", "--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--out", out, "--allowance-usd", bad}),
                 2);
        QVERIFY(!QFileInfo::exists(QDir(out).filePath("dry-run.json")));
    }
}

void TestRealValidationBudget::timeoutAfterDispatchIsNotResent() {
    // (6) The transport times out after the dispatch line: charged at the worst case, exactly one send, no resend. The
    // checkpoint and campaign paths that mark such a request uncertain and never resend it on resume (7) and the
    // retry that needs the duplicate-charge acknowledgement (8) are covered by test_real_song_production
    // (heldRequestIsNeverResentAndCanBeAbandoned, resumeAfterStoredResultSendsNothingTwice) and
    // qt.real_song_resume_commits_once.
    const QString spend = fresh("timeout.jsonl");
    const auto r = mgrv::testing::wireProbe(base(spend, fresh("timeout-out")), 1, mgrv::testing::WireProbeMode::TimeoutAfterDispatch);
    QCOMPARE(QString::fromStdString(r[0].code), QString("transport.timeout"));
    QCOMPARE(r[0].adapterSends, std::int64_t(1));
    QCOMPARE(mgrv::testing::spendTotalMicrosOf(spend), worstMicros(r[0].worstUsd));
}

void TestRealValidationBudget::deadlines() {
    // (9) end - 100 s with a 300 s request deadline; (10) now = end; and an unreadable clock: refused, 0 sends.
    const std::int64_t end = 1'800'000'000'000;
    mgrv::testing::setCampaignEnd(end);
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(end - 100'000));
    auto r = mgrv::testing::wireProbe(base(fresh("dl.jsonl"), fresh("dl-out")) + QStringList{"--timeout", "300"}, 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("budget.deadline_after_end"));
    QCOMPARE(r[0].adapterSends, std::int64_t(0));
    r = mgrv::testing::wireProbe(base(fresh("dl2.jsonl"), fresh("dl2-out")) + QStringList{"--timeout", "60"}, 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(end));
    r = mgrv::testing::wireProbe(base(fresh("dl3.jsonl"), fresh("dl3-out")) + QStringList{"--timeout", "1"}, 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("budget.campaign_ended"));
    QCOMPARE(r[0].adapterSends, std::int64_t(0));
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>());
    r = mgrv::testing::wireProbe(base(fresh("dl4.jsonl"), fresh("dl4-out")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("budget.clock_unavailable"));
    QCOMPARE(r[0].adapterSends, std::int64_t(0));
    mgrv::testing::setAuthorizationClock(std::nullopt);
    mgrv::testing::setCampaignEnd(std::nullopt);
    // Without a campaign end (legacy mock route, no share) the deadline check does not apply.
    r = mgrv::testing::wireProbe(base(fresh("dl5.jsonl"), fresh("dl5-out")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));
}

void TestRealValidationBudget::truncatedAlbumBibleIsRefused() {
    // (15) The album bible stops at max_tokens: a plain cut and a cut whose text still parses as mg.album.bible/1 are
    // both refused with ab.truncated, the charge is recorded on the Claude wire and no bible is written.
    const QString keyFile = path("fake-keys.txt");
    {
        QFile f(keyFile);
        QVERIFY(f.open(QIODevice::WriteOnly));
        // Built at run time so no key-shaped literal sits in the source (fake values only).
        const QString fakeKey = QStringLiteral("sk-ant-fake-mg1079-") + QString(32, QChar('1'));
        const QString account = QStringLiteral("acct-mg1079") + QChar('@') + QStringLiteral("fixture.invalid");
        f.write((account + "\n" + fakeKey + "\n").toUtf8());
    }
    for (const char* script : {"ab-truncated", "ab-truncated-parsable"}) {
        const QString out = fresh("ab-out"), work = fresh("ab-work"), spend = fresh("ab.jsonl");
        const int rc = mgrv::run({"real_validation", "production", "--out", out, "--work", work, "--key-file", keyFile, "--spend-file", spend, "--mock",
                                  "yes", "--mock-script", script});
        QVERIFY2(rc == 0 || rc == 3, script);
        QVERIFY2(!QFileInfo::exists(QDir(out).filePath("album-bible.json")), script);
        const Json s = readJson(QDir(out).filePath("summary.json"));
        bool seen = false;
        for (const auto& t : s["truncated"].asArray())
            if (t["stage"].asString() == "AB" && t["code"].asString() == "ab.truncated") seen = true;
        QVERIFY2(seen, script);
        // The charge of the cut reply stays recorded (result line with stop reason max_tokens and a charge).
        QFile wire(QDir(out).filePath("wire-claude.jsonl"));
        QVERIFY(wire.open(QIODevice::ReadOnly));
        bool charged = false;
        for (const QByteArray& line : wire.readAll().split('\n')) {
            auto j = Json::parse(line.toStdString());
            if (j.ok() && j.value()["event"].asString() == "result" && j.value()["stop_reason"].asString() == "max_tokens" &&
                j.value()["charged_usd"].asDouble() > 0.0)
                charged = true;
        }
        QVERIFY2(charged, script);
    }
}

void TestRealValidationBudget::reservationCheckIsFast() {
    // SC-007: the reservation check (spend total in micro-USD plus the guard) with a 10,000-line spend file.
    const QString spend = fresh("big.jsonl");
    plantSpend(spend, 10.0, 5000);
    const QString out = fresh("big-out");
    (void)mgrv::testing::wireProbe(base(spend, out), 1, mgrv::testing::WireProbeMode::Answer);  // first read of the file
    QElapsedTimer t;
    t.start();
    const int sends = 5;
    const auto r = mgrv::testing::wireProbe(base(spend, out), sends, mgrv::testing::WireProbeMode::Answer);
    const double perRequestMs = static_cast<double>(t.nsecsElapsed()) / 1e6 / sends;
    for (const auto& x : r) QCOMPARE(QString::fromStdString(x.code), QString("ok"));
    qInfo("SC-007: %.3f ms per request with a 10,000-line spend file", perRequestMs);
    QVERIFY2(perRequestMs < 5.0, qPrintable(QString("%1 ms per request").arg(perRequestMs)));
}

void TestRealValidationBudget::twoProcessReservationsNeverPassTheCap() {
    // T028 (SC-001): two processes of this test program (child mode, mock wire probe only) race over one temporary spend
    // file with room for exactly one worst case; the named spend lock lets exactly one reserve and the other is refused.
    const auto w = mgrv::testing::wireProbe(base(fresh("pw.jsonl"), fresh("pw-out")), 1, mgrv::testing::WireProbeMode::Answer);
    const std::int64_t W = worstMicros(w[0].worstUsd);
    for (int t = 0; t < 5; ++t) {
        const QString spend = fresh("proc-race.jsonl");
        QProcess p[2];
        QString results[2];
        for (int i = 0; i < 2; ++i) {
            results[i] = fresh(QString("proc-result-%1.txt").arg(i));
            QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
            env.insert("MG1079_CHILD_SPEND", spend);
            env.insert("MG1079_CHILD_OUT", fresh(QString("proc-out-%1").arg(i)));
            env.insert("MG1079_CHILD_CAP", micros(W));
            env.insert("MG1079_CHILD_RESULT", results[i]);
            p[i].setProcessEnvironment(env);
            p[i].setProgram(QCoreApplication::applicationFilePath());
            // The tests run inside the multi-program runner (mg_qt_tests <program> ...) unless built standalone.
            const bool runner = QFileInfo(QCoreApplication::applicationFilePath()).baseName() != "test_real_validation_budget";
            p[i].setArguments(runner ? QStringList{"test_real_validation_budget", "twoProcessChild"} : QStringList{"twoProcessChild"});
        }
        p[0].start();
        p[1].start();
        const bool done0 = p[0].waitForFinished(120000), done1 = p[1].waitForFinished(120000);
        QVERIFY2(done0 && done1, "a child did not finish in 120 s");
        QStringList codes;
        for (int i = 0; i < 2; ++i) {
            QVERIFY2(p[i].exitCode() == 0, p[i].readAllStandardOutput().right(800).constData());
            QFile f(results[i]);
            QVERIFY(f.open(QIODevice::ReadOnly));
            codes << QString::fromUtf8(f.readAll()).trimmed();
        }
        QVERIFY2(codes.count("ok") == 1 && codes.count("budget.over_share") == 1, qPrintable(QString("trial %1: %2").arg(t).arg(codes.join(" / "))));
        QVERIFY(mgrv::testing::spendTotalMicrosOf(spend) <= W);
    }
}

void TestRealValidationBudget::twoProcessChild() {
    // Child mode of the two-process trial; a no-op in a normal run (the variables are set only by the parent above).
    const QString spend = qEnvironmentVariable("MG1079_CHILD_SPEND");
    if (spend.isEmpty()) return;
    const auto r = mgrv::testing::wireProbe(base(spend, qEnvironmentVariable("MG1079_CHILD_OUT")) + QStringList{"--cap", qEnvironmentVariable("MG1079_CHILD_CAP")},
                                            1, mgrv::testing::WireProbeMode::Answer);
    QFile f(qEnvironmentVariable("MG1079_CHILD_RESULT"));
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(r.empty() ? QByteArray("none") : QByteArray::fromStdString(r[0].code));
}

MG_QTEST_GUILESS_MAIN(test_real_validation_budget, TestRealValidationBudget)
#include "test_real_validation_budget.moc"
