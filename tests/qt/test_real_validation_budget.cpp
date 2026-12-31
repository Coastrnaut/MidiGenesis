// MG-1079 money limits of the real_validation developer tool, driven in process with MOCKS ONLY: the wire probe
// (mgrv::testing::wireProbe) sends fixed fake requests through the real wire guard over a scripted mock adapter, and the
// production command runs with its scripted mock stages. No key is read, no provider is contacted, every ledger and
// spend file is a temporary file and every value is fake.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QCoreApplication>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <cmath>
#include <optional>

#include "../support/console_capture.h"
#include "../support/lock_name_taken.h"
#include "../tools/real_validation.h"
#include "midigenesis/ai/authorization.h"
#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/json.h"
#include "midigenesis/qt/claude.h"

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
// MG-1079b: writes a budget profile (fake values) and returns its path.
QString writeProfile(const QString& path, const QString& combined, const QString& shares, const QString& end = "2027-01-31T04:59:00Z",
                     const QString& extra = QString()) {
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return QString();
    f.write(QString(R"({"schema":"mg.budget_profile/1","profile_id":"study-fake","combined_cap_usd":"%1","shares":%2,"end_utc":"%3",)"
                    R"("opening_balance_usd":"0","key_labels":["fake-a"],"ledger_name":"study-fake-ledger.jsonl"%4})")
                .arg(combined, shares, end, extra)
                .toUtf8());
    return path;
}
QByteArray readAll(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
QByteArray profileSha(const QString& path) { return QCryptographicHash::hash(readAll(path), QCryptographicHash::Sha256).toHex(); }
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
    void failureAfterTheAnswerStartedIsCharged();
    void longPromptOfALimitedPriceIsRefused();
    void deadlines();
    void truncatedAlbumBibleIsRefused();
    void reservationCheckIsFast();
    void twoProcessReservationsNeverPassTheCap();
    void profileAbsentChangesNothing();
    void profileCapsAndEnd();
    void profileOwnerOnlyShare();
    void profileShaOnDispatchLines();
    void profileAlbumBibleLimit();
    void profileRefusals();
    void twoProcessChild();
    // MG-5239
    void booksTheAnsweringModel_data();
    void booksTheAnsweringModel();
    void theRunStopsAfterAnotherModelsAnswer_data();
    void theRunStopsAfterAnotherModelsAnswer();
    void anAnswerThatCantBeUsedNamesItsModel();
    void anErrorThatIsNotFreeKeepsItsWorstCase_data();
    void anErrorThatIsNotFreeKeepsItsWorstCase();
    void aDearAnswerWhileTheKeyListIsBusy_data();
    void aDearAnswerWhileTheKeyListIsBusy();
    void anotherSharesFileCantBeRead_data();
    void anotherSharesFileCantBeRead();
    void theMoneyLockFailsInTheMiddle();
    void aCorrectionNeedsTheMoneyLock();
    void aDryRunLeavesTheMoneyFilesAlone();

private:
    QTemporaryDir dir_;
    int n_ = 0;
    QString path(const QString& n) const { return dir_.filePath(n); }
    QString fresh(const QString& stem) { return path(QString("%1-%2").arg(stem).arg(++n_)); }
    QStringList base(const QString& spend, const QString& out) const { return {"--mock", "yes", "--spend-file", spend, "--out", out}; }
    // MG-1079b: a mock key-ring route with a budget profile; the ring ledger lives in its own temporary folder.
    QString ringDir() {
        const QString d = fresh("ring");
        QDir().mkpath(d);
        return d;
    }
    QStringList profiled(const QString& ring, const QString& profile, const QString& share, const QString& out) const {
        return {"--mock", "yes", "--share", share, "--key-ring-ledger", QDir(ring).filePath("keyring-ledger.json"), "--budget-profile", profile, "--out", out};
    }
    // MG-5239: what the four books hold after a probe.
    struct Books {
        std::int64_t spendFile = 0, journal = 0, ring = 0;
        bool operator==(const Books&) const = default;
    };
    static Books booksOf(const QString& spend, const QString& ring = {}) {
        Books b;
        b.spendFile = mgrv::testing::spendTotalMicrosOf(spend);
        const auto j = ai::BudgetJournal::readTotalsNoWrite(std::filesystem::path((spend + ".journal").toStdWString()));
        b.journal = j.ok() ? j.value().global.settled + j.value().global.held + j.value().global.reserved : -1;
        if (!ring.isEmpty()) {
            const auto l = ai::loadKeyRingLedger(ring.toStdString());
            b.ring = l.ok() ? l.value().combinedSpentMicros() + l.value().combinedReservedMicros() : -1;
        }
        return b;
    }
    // A mock share with one invented key: the options of a probe that goes through the key ring.
    QStringList throughRing(const QString& ring) {
        ai::KeyRingLedger l;
        (void)ai::addKey(l, "k1", 200'000'000, false);
        l.keys.back().terms = ai::KeyTerms{"2026-11-01", "test terms", "2026-12-01T00:00:00.000Z"};
        (void)ai::saveKeyRingLedger(ring.toStdString(), l);
        return {"--mock", "yes", "--share", "research", "--key-ring-ledger", ring, "--now-utc", "2026-12-12T12:00:00.000Z", "--through-ring", "yes",
                "--out", fresh("ring-out")};
    }
    double probeWorst() {
        return mgrv::testing::wireProbe(base(fresh("pw.jsonl"), fresh("pw-out")), 1, mgrv::testing::WireProbeMode::Answer)[0].worstUsd;
    }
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

void TestRealValidationBudget::failureAfterTheAnswerStartedIsCharged() {
    // MG-1134 FR-026: an error inside a started answer holds the worst case in both files; an answer with reported usage
    // holds its cost in both, also when its failure looks like one from before the send. One send each.
    using Mode = mgrv::testing::WireProbeMode;
    for (const Mode mode : {Mode::ErrorInsideAnswer, Mode::CutOffWithUsage}) {
        const QString spend = fresh("started.jsonl");
        const auto r = mgrv::testing::wireProbe(base(spend, fresh("started-out")), 1, mode);
        QCOMPARE(r[0].adapterSends, std::int64_t(1));
        const std::int64_t booked = mgrv::testing::spendTotalMicrosOf(spend);
        if (mode == Mode::ErrorInsideAnswer) QCOMPARE(booked, worstMicros(r[0].worstUsd));
        else QVERIFY(booked > 0 && booked < worstMicros(r[0].worstUsd));
        auto journal = ai::BudgetJournal::open(std::filesystem::path((spend + ".journal").toStdWString()));
        QVERIFY(journal.ok());
        const auto totals = journal.value().readOut();
        QVERIFY(totals.ok());
        const std::int64_t held = totals.value().global.held, settled = totals.value().global.settled;
        QVERIFY2(std::abs(held + settled - booked) <= 1, qPrintable(QString("%1 + %2 / %3").arg(held).arg(settled).arg(booked)));
        QCOMPARE(held > 0, mode == Mode::ErrorInsideAnswer);
    }
}

void TestRealValidationBudget::longPromptOfALimitedPriceIsRefused() {
    // MG-1134 FR-028: the price of Claude Haiku 5.5 holds up to 100,000 prompt tokens; a longer prompt is not sent.
    using Mode = mgrv::testing::WireProbeMode;
    const QStringList haiku = {"--model", "claude-haiku-5-5"};
    const QString spend = fresh("long.jsonl");
    auto r = mgrv::testing::wireProbe(base(spend, fresh("long-out")) + haiku, 2, Mode::LongPrompt);
    QCOMPARE(QString::fromStdString(r[0].code), QString("real.prompt_over_price_limit"));
    QCOMPARE(r[0].adapterSends, std::int64_t(0));
    QVERIFY(r[1].code != "ok" && r[1].adapterSends == 0);
    QVERIFY(!QFileInfo::exists(spend) && !QFileInfo::exists(spend + ".journal"));
    r = mgrv::testing::wireProbe(base(fresh("short.jsonl"), fresh("short-out")) + haiku, 1, Mode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));
    r = mgrv::testing::wireProbe(base(fresh("long-opus.jsonl"), fresh("long-opus-out")), 1, Mode::LongPrompt);
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));  // its price has no such limit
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
    // SC-007 (MG-1079 amendment 004): the reservation check, the in-memory decision over the cached spend total in micro-USD,
    // with a 10,000-line spend file, under 5.0 ms. The durable appends of a request (journal reservation and settlement,
    // record lines) are not part of it; they are proven by the journal and kill-point tests. The end-to-end cost of a
    // request, with those appends, is printed for information and not gated.
    const QString spend = fresh("big.jsonl");
    plantSpend(spend, 10.0, 5000);
    const QString out = fresh("big-out");
    const auto first = mgrv::testing::wireProbe(base(spend, out), 1, mgrv::testing::WireProbeMode::Answer);  // first read of the file
    QCOMPARE(QString::fromStdString(first[0].code), QString("ok"));
    // The best of several timed batches: other work on the machine only ever adds time to a batch, never removes it.
    const int checks = 50, sends = 5, batches = 5;
    double checkMs = 0, requestMs = 0;
    for (int b = 0; b < batches; ++b) {
        QElapsedTimer t;
        t.start();
        for (int i = 0; i < checks; ++i) QCOMPARE(QString::fromStdString(mgrv::testing::reservationCheckOf(spend, 1000.0, first[0].worstUsd)), QString("ok"));
        const double c = static_cast<double>(t.nsecsElapsed()) / 1e6 / checks;
        checkMs = b == 0 ? c : std::min(checkMs, c);
        t.restart();
        const auto r = mgrv::testing::wireProbe(base(spend, out), sends, mgrv::testing::WireProbeMode::Answer);
        const double e = static_cast<double>(t.nsecsElapsed()) / 1e6 / sends;
        for (const auto& x : r) QCOMPARE(QString::fromStdString(x.code), QString("ok"));
        requestMs = b == 0 ? e : std::min(requestMs, e);
    }
    qInfo("SC-007: reservation check %.3f ms with a 10,000-line spend file (best of %d batches)", checkMs, batches);
    qInfo("information, not gated: %.3f ms per request end to end, durable appends included (best of %d batches)", requestMs, batches);
    QVERIFY2(checkMs < 5.0, qPrintable(QString("%1 ms per reservation check").arg(checkMs)));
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

// MG-1079b (MG-1079 FR-013 case 11): without --budget-profile nothing changes: the dispatch line has exactly the
// kWireDispatchFields, no budget-profile file or field appears, and the existing cases above run unchanged.
void TestRealValidationBudget::profileAbsentChangesNothing() {
    const QString out = fresh("noprof-out"), spend = fresh("noprof.jsonl");
    const auto r = mgrv::testing::wireProbe(base(spend, out), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));
    const QByteArray wire = readAll(QDir(out).filePath("wire-probe-0.jsonl"));
    QVERIFY(!wire.isEmpty());
    QVERIFY(!wire.contains("budget_profile_sha256"));
    for (const QByteArray& line : wire.split('\n')) {
        if (!line.contains("\"dispatch\"")) continue;
        auto j = Json::parse(line.toStdString());
        QVERIFY(j.ok());
        QCOMPARE(j.value().asObject().size(), std::size(mgrv::kWireDispatchFields));
    }
    QVERIFY(!readAll(spend).contains("budget_profile_sha256"));
    QDirIterator it(dir_.path(), QDirIterator::Subdirectories);
    while (it.hasNext()) QVERIFY2(!it.next().contains("budget-study-fake-share-"), "no profile share file without a profile");
}

// (12) The profile's share cap, its combined cap over its own share files, and its end.
void TestRealValidationBudget::profileCapsAndEnd() {
    const double worst = probeWorst();
    const std::int64_t W = worstMicros(worst);
    const QString ring = ringDir();
    // Share a: room for exactly one worst case; share b: half of one. Combined cap = the sum of the share caps.
    const QString profile = writeProfile(fresh("caps.json"), micros(W + W / 2),
                                         QString(R"({"a":{"cap_usd":"%1","owner_only":false},"b":{"cap_usd":"%2","owner_only":false}})")
                                             .arg(micros(W), micros(W / 2)));
    auto r = mgrv::testing::wireProbe(profiled(ring, profile, "a", fresh("caps-out")), 2, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));
    QCOMPARE(QString::fromStdString(r[1].code), QString("budget.over_share"));
    QVERIFY(QFileInfo::exists(QDir(ring).filePath("budget-study-fake-share-a.jsonl")));
    QVERIFY(!QFileInfo::exists(QDir(ring).filePath("r6-share-a.jsonl")));
    // Combined: share b's file holds an over-spend (an uncertain charge) of half a worst case plus 1 micro-USD, so a
    // fresh share a in a new ring folder still has share room but the profile's combined cap is passed.
    const QString ring2 = ringDir();
    plantSpend(QDir(ring2).filePath("budget-study-fake-share-b.jsonl"), static_cast<double>(W / 2 + 1) / 1e6);
    r = mgrv::testing::wireProbe(profiled(ring2, profile, "a", fresh("comb-out")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("budget.over_combined"));
    QCOMPARE(r[0].adapterSends, std::int64_t(0));
    // A 400 USD profile ending 2027-01-31T04:59:00Z: accepted before the end, refused at and after it.
    const QString p400 = writeProfile(fresh("p400.json"), "400", R"({"study":{"cap_usd":"300","owner_only":false},"reserve":{"cap_usd":"100","owner_only":true}})");
    const auto end = ai::parseUtcTimestamp("2027-01-31T04:59:00Z");
    QVERIFY(end.has_value());
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(*end - 3'600'000));
    r = mgrv::testing::wireProbe(profiled(ringDir(), p400, "study", fresh("p400-out")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(*end));
    r = mgrv::testing::wireProbe(profiled(ringDir(), p400, "study", fresh("p400-end")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("budget.campaign_ended"));
    QCOMPARE(r[0].adapterSends, std::int64_t(0));
    // The compiled hard stop (2026-12-12 23:59 EST) does not apply to a profile run that ends later.
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(*ai::parseUtcTimestamp("2026-12-20T00:00:00Z")));
    r = mgrv::testing::wireProbe(profiled(ringDir(), p400, "study", fresh("p400-after-rc1")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));
    mgrv::testing::setAuthorizationClock(std::nullopt);
}

// (13) An owner-only share is closed until the profile ledger has an opening for this share and this profile sha.
void TestRealValidationBudget::profileOwnerOnlyShare() {
    const QString profile = writeProfile(fresh("own.json"), "400", R"({"study":{"cap_usd":"300","owner_only":false},"reserve":{"cap_usd":"100","owner_only":true}})");
    const QString ring = ringDir();
    auto r = mgrv::testing::wireProbe(profiled(ring, profile, "reserve", fresh("own-closed")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("budget.owner_only_share"));
    QCOMPARE(r[0].adapterSends, std::int64_t(0));
    const QByteArray quote = "FAKE-OWNER-QUOTE-7f3a for a test only";
    auto opening = [&](const QByteArray& sha) {
        return QByteArray(R"({"schema":"mg.share_opening/1","share":"reserve","profile_sha256":")") + sha + R"(","owner_quote":")" + quote +
               R"(","quoted_utc":"2026-12-10T12:00:00Z","recorded_utc":"2026-12-10T12:01:00Z"})" + "\n";
    };
    // An opening for another profile version leaves it closed.
    QFile led(QDir(ring).filePath("study-fake-ledger.jsonl"));
    QVERIFY(led.open(QIODevice::WriteOnly));
    led.write(opening(QByteArray(64, 'a')));
    led.close();
    r = mgrv::testing::wireProbe(profiled(ring, profile, "reserve", fresh("own-other")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("budget.owner_only_share"));
    // The owner's opening for this profile's sha opens it.
    QVERIFY(led.open(QIODevice::Append));
    led.write(opening(profileSha(profile)));
    led.close();
    r = mgrv::testing::wireProbe(profiled(ring, profile, "reserve", fresh("own-open")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));
    // The quote never leaves the profile ledger: no other file of this test folder contains it.
    QDirIterator it(dir_.path(), QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString f = it.next();
        if (QFileInfo(f).fileName() == "study-fake-ledger.jsonl") continue;
        QVERIFY2(!readAll(f).contains("FAKE-OWNER-QUOTE-7f3a"), qPrintable(f));
    }
    // Editing the profile changes its sha: the share is closed again; no flag (here --cap) opens it.
    const QString edited = writeProfile(fresh("own2.json"), "399", R"({"study":{"cap_usd":"299","owner_only":false},"reserve":{"cap_usd":"100","owner_only":true}})");
    r = mgrv::testing::wireProbe(profiled(ring, edited, "reserve", fresh("own-edited")) + QStringList{"--cap", "100"}, 1,
                                 mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("budget.owner_only_share"));
}

// (14) Every dispatch line of a profile run carries the profile's SHA-256.
void TestRealValidationBudget::profileShaOnDispatchLines() {
    const QString profile = writeProfile(fresh("sha.json"), "400", R"({"study":{"cap_usd":"300","owner_only":false}})");
    const QString ring = ringDir(), out = fresh("sha-out");
    const auto r = mgrv::testing::wireProbe(profiled(ring, profile, "study", out), 2, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[1].code), QString("ok"));
    int dispatches = 0;
    for (const QByteArray& line : readAll(QDir(out).filePath("wire-probe-0.jsonl")).split('\n')) {
        if (!line.contains("\"dispatch\"")) continue;
        ++dispatches;
        auto j = Json::parse(line.toStdString());
        QVERIFY(j.ok());
        QCOMPARE(QByteArray::fromStdString(j.value()["budget_profile_sha256"].asString()), profileSha(profile));
        // the probe's requests name no role (MG-1128's optional `role` is absent), so the profile field is the one optional field
        QCOMPARE(j.value().asObject().size(), std::size(mgrv::kWireDispatchFields) + 1);
        QVERIFY(!j.value().contains("role"));
    }
    QCOMPARE(dispatches, 2);
}

// (16) The album-bible output limit comes from the profile and the preflight prices it.
void TestRealValidationBudget::profileAlbumBibleLimit() {
    auto abRow = [](const Json& pf) {
        for (const Json& st : pf["stages"].asArray())
            if (st["key"].asString() == "AB") return st;
        return Json();
    };
    const QString plain = fresh("ab-plain");
    mgrv::run({"real_validation", "production", "--mock", "yes", "--dry-run", "yes", "--out", plain, "--work", fresh("ab-plain-work"),
               "--spend-file", fresh("ab-plain.jsonl")});
    const Json p0 = readJson(QDir(plain).filePath("preflight.json"));
    QCOMPARE(abRow(p0)["max_output_tokens"].asInt(), std::int64_t(4096));
    const QString profile = writeProfile(fresh("ab.json"), "400", R"({"study":{"cap_usd":"300","owner_only":false}})", "2027-01-31T04:59:00Z",
                                         R"(,"album_bible_max_tokens":8192)");
    const QString prof = fresh("ab-prof"), ring = ringDir();
    mgrv::run({"real_validation", "production", "--mock", "yes", "--dry-run", "yes", "--out", prof, "--work", fresh("ab-prof-work"), "--share",
               "study", "--key-ring-ledger", QDir(ring).filePath("keyring-ledger.json"), "--budget-profile", profile});
    const Json p1 = readJson(QDir(prof).filePath("preflight.json"));
    QCOMPARE(abRow(p1)["max_output_tokens"].asInt(), std::int64_t(8192));
    QVERIFY2(p1["album"]["worst_usd"].asDouble() > p0["album"]["worst_usd"].asDouble(), "8192 output tokens priced above 4096");
}

// (17, tool side) Malformed or missing profile, profile without --share, unlisted share, unlisted key label: refused,
// nothing sent.
void TestRealValidationBudget::profileRefusals() {
    const QString ring = ringDir();
    const QString bad = fresh("bad.json");
    {
        QFile f(bad);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"({"schema":"mg.budget_profile/1"})");
    }
    auto r = mgrv::testing::wireProbe(profiled(ring, bad, "study", fresh("bad-out")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("budget.profile_invalid"));
    r = mgrv::testing::wireProbe(profiled(ring, fresh("missing.json"), "study", fresh("missing-out")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("budget.profile_invalid"));
    const QString profile = writeProfile(fresh("ok.json"), "400", R"({"study":{"cap_usd":"300","owner_only":false}})");
    r = mgrv::testing::wireProbe({"--mock", "yes", "--budget-profile", profile, "--out", fresh("noshare-out"), "--spend-file", fresh("ns.jsonl")}, 1,
                                 mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("usage.share"));
    r = mgrv::testing::wireProbe(profiled(ring, profile, "research", fresh("unlisted-out")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("usage.share"));
    // A usable key the profile does not list stops the run; a removed one does not.
    const QString ring2 = ringDir();
    ai::KeyRingLedger l;
    ai::RingKey other;
    other.label = "fake-other";
    other.removed = true;
    l.keys.push_back(other);
    QVERIFY(ai::saveKeyRingLedger(QDir(ring2).filePath("keyring-ledger.json").toStdString(), l).ok());
    r = mgrv::testing::wireProbe(profiled(ring2, profile, "study", fresh("removed-out")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));
    l.keys[0].removed = false;
    QVERIFY(ai::saveKeyRingLedger(QDir(ring2).filePath("keyring-ledger.json").toStdString(), l).ok());
    r = mgrv::testing::wireProbe(profiled(ring2, profile, "study", fresh("label-out")), 1, mgrv::testing::WireProbeMode::Answer);
    QCOMPARE(QString::fromStdString(r[0].code), QString("budget.profile_key_label"));
    QCOMPARE(r[0].adapterSends, std::int64_t(0));
}

namespace {
ai::StructuredResponse answered(const std::string& model, std::int64_t in, std::int64_t out, std::int64_t cacheWrite, std::int64_t cacheRead) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = "an invented answer";
    r.model = model;
    r.stopReason = ai::StopReason::EndTurn;
    r.usage = {in, out, cacheWrite, cacheRead, true};
    return r;
}
ai::StructuredResponse refused(ai::FailureKind kind, int status) {
    ai::StructuredResponse r;
    r.failure = ai::makeFailure(kind, "test.invented", "an invented error", status);
    return r;
}
Json lastResult(const QString& spend) {
    Json last;
    for (const QByteArray& line : readAll(spend).split('\n'))
        if (auto j = Json::parse(line.toStdString()); j.ok() && j.value().isObject() && j.value()["event"].asString() == "result") last = j.value();
    return last;
}
struct LockBack {  // the lock can be made again when a test ends, also after a failed check
    ~LockBack() {
        mgrv::testing::setLockThatFails(mgrv::testing::BrokenLock::None);
        mgrv::testing::setMockSendHook({});
    }
};
}  // namespace

// MG-5239 FR-001, FR-002, FR-004: the table of the spec, with amounts worked out by hand. In millionths of a dollar a token costs (input,
// output, written to the cache, read from it): Opus 4, 20, 5, 0.20; Sonnet 2, 10, 2.50, 0.10; Haiku 0.10, 0.50, 0.125, 0.01 up to 100,000
// tokens of input. The request asks for at most 1,024 tokens of output.
namespace {
constexpr std::int64_t kWorst = -1;  // each book's own worst case
// "guard": the row was right before MG-5239 and has to stay so; it turns red only with a planted fault.
struct BookingRow {
    const char* what;
    const char* asked;
    ai::StructuredResponse answer;
    std::int64_t booked;               // kWorst, or the amount
    bool priceUnknown = false;
    std::int64_t aboveWorst = 0;       // on top of kWorst
    std::int64_t ringBooked = 0;       // where the key ring can't know what the guard knows
    bool realConnection = false;       // not through the ring: it would end at the campaign's end
    const char* pricedAs = nullptr;    // the model whose worst case counts; the asked one if empty
    const char* stoppedWith = nullptr;  // the code of the run's next request; empty: the run goes on
    const char* served = nullptr;       // the model that the answer names, where `answer` came from the real reader
};
// FR-030: a whole answer of Claude with a damaged part (a tool call whose input is a text), as the program's own reader gives it.
// Its counts can still be read (MG-5240): one that is above its reserved part counts, so rows about the price alone name few tokens.
ai::StructuredResponse unusable(const char* model, std::int64_t in, std::int64_t out) {
    return qt::parseMessagesResponse(QString(R"({"type":"message","id":"m","role":"assistant","model":"%1","stop_reason":"tool_use","content":[{"type":"tool_use","id":"t","name":"x","input":"text"}],"usage":{"input_tokens":%2,"output_tokens":%3}})")
                                         .arg(model).arg(in).arg(out).toUtf8());
}
const std::vector<BookingRow>& bookingRows() {
    static const std::vector<BookingRow> rows = [] {
        const char *opus = "claude-opus-5-5", *sonnet = "claude-sonnet-5-5", *haiku = "claude-haiku-5-5", *invented = "claude-invented-9";
        const char *other = "real.other_model", *failed = "real.halted";
        const auto oneCount = [](const char* model, std::int64_t output) {  // the input count can't be read
            ai::StructuredResponse r = answered(model, 0, output, 0, 0);
            r.usage.reported = false;
            return r;
        };
        ai::StructuredResponse brokenOff = refused(ai::FailureKind::ServerError, 500);
        brokenOff.model = opus;
        return std::vector<BookingRow>{
            {"guard: the asked model", opus, answered(opus, 100, 1000, 40, 60), 20612},      // 400 + 20000 + 200 + 12
            {"a dearer model", sonnet, answered(opus, 100, 1000, 40, 60), 20612, false, 0, 0, false, nullptr, other},
            {"a cheaper model", opus, answered(sonnet, 100, 1000, 40, 60), 10306},           // 200 + 10000 + 100 + 6
            {"a model without a known price", opus, answered(invented, 100, 1000, 40, 60), kWorst, true, 0, 0, false, nullptr, other},
            {"the same with more use than the worst case", opus, answered(invented, 3000, 1000, 40, 60), 32212, true, 0, 0, false, nullptr, other},  // 12000 + 20000 + 200 + 12
            // The highest known price counts, not the asked one: 0.011 USD of worst case against 20612 at the dearest.
            {"a cheaper asked model, an answer without a known price", sonnet, answered(invented, 100, 1000, 40, 60), 20612, true, 0, 0, false, nullptr, other},
            // 100,000 tokens of input: 9986 + 500 + 5 + 1. The ring sees no price: 399440 + 20000 + 200 + 20, at the highest price.
            {"a cheap model at its limit", opus, answered(haiku, 99860, 1000, 40, 100), 10492, false, 0, 419660},
            {"a cheap model above its limit", opus, answered(haiku, 99861, 1000, 40, 100), 419664, true, 0, 0, false, nullptr, other},
            // 399480 + 20000 + 200 + 20 at the highest price; the ring knows the asked price only: 9987 + 500 + 5 + 1
            {"the asked cheap model above its limit", haiku, answered(haiku, 99870, 1000, 40, 100), 419700, true, 0, 10493, false, nullptr, other},
            {"no name, a real connection", opus, answered("", 100, 1000, 40, 60), kWorst, true, 0, 0, true, nullptr, other},
            {"no name, a real connection, more use", opus, answered("", 3000, 1000, 40, 60), 32212, true, 0, 0, true, nullptr, other},
            {"one good count above its part", opus, oneCount(opus, 5000), kWorst, false, 79520},  // (5000 - 1024) * 20
            {"guard: one good count below its part", opus, oneCount(opus, 7), kWorst},
            {"one good count, a dearer model", sonnet, oneCount(opus, 5000), kWorst, false, 79520, 0, false, opus, other},
            {"one good count, a cheaper model", opus, oneCount(sonnet, 5000), kWorst, false, 79520},
            {"one good count, a model without a known price", sonnet, oneCount(invented, 5000), kWorst, true, 79520, 0, false, opus, other},
            {"an answer of a dearer model that broke off", sonnet, brokenOff, kWorst, false, 0, 0, false, opus, other},
            {"a dearer model, its answer can't be used", sonnet, unusable(opus, 10, 1000), kWorst, false, 0, 0, false, opus, other, opus},
            {"the same with more output than was allowed", sonnet, unusable(opus, 10, 5000), kWorst, false, 79520, 0, false, opus, other, opus},  // (5000 - 1024) * 20
            {"a model without a known price, its answer can't be used", sonnet, unusable(invented, 10, 1000), kWorst, true, 0, 0, false, opus, other, invented},
            {"guard: a cheaper model, its answer can't be used", opus, unusable(sonnet, 10, 1000), kWorst, false, 0, 0, false, nullptr, failed, sonnet},
        };
    }();
    return rows;
}
}  // namespace

// MG-5239 FR-001, FR-002, FR-004: the four books of one answer, worked out by hand. Each kind of answer is a row of its own.
void TestRealValidationBudget::booksTheAnsweringModel_data() {
    QTest::addColumn<int>("number");
    for (std::size_t i = 0; i < bookingRows().size(); ++i) QTest::newRow(bookingRows()[i].what) << static_cast<int>(i);
}
void TestRealValidationBudget::booksTheAnsweringModel() {
    using Mode = mgrv::testing::WireProbeMode;
    QFETCH(int, number);
    const BookingRow& row = bookingRows()[static_cast<std::size_t>(number)];
    const auto close = [](std::int64_t a, std::int64_t b) { return std::abs(a - b) <= 1; };  // FR-002: one millionth of a dollar
    const QString ring = QDir(ringDir()).filePath("keyring-ledger.json"), priced = row.pricedAs ? row.pricedAs : row.asked;
    // Each book's own worst case at the price that counts: a request without any answer keeps it reserved.
    const QString lostRing = QDir(ringDir()).filePath("keyring-ledger.json");
    const auto lost = mgrv::testing::wireProbe(throughRing(lostRing) + QStringList{"--model", priced}, 1, Mode::TimeoutAfterDispatch);
    QCOMPARE(lost[0].adapterSends, std::int64_t(1));
    const std::int64_t worst = worstMicros(lost[0].worstUsd), ringWorst = booksOf(QFileInfo(lostRing).absolutePath() + "/r6-share-research.jsonl", lostRing).ring;
    QVERIFY(ringWorst > 0);

    mgrv::testing::setProbeAnswer(row.answer, row.realConnection);
    const auto probe = [&](int sends, const QStringList& more, QString& spend, const QString& ledger) {
        QStringList options = row.realConnection ? base(fresh("books.jsonl"), fresh("books-out")) : throughRing(ledger);
        spend = row.realConnection ? options[3] : QFileInfo(ledger).absolutePath() + "/r6-share-research.jsonl";
        return mgrv::testing::wireProbe(options + QStringList{"--model", row.asked} + more, sends, Mode::Given);
    };
    QString spend;
    const auto r = probe(1, {}, spend, ring);
    QCOMPARE(QString::fromStdString(r[0].code), row.answer.ok ? QString("ok") : QString::fromStdString(row.answer.failure.code));
    QCOMPARE(r[0].adapterSends, std::int64_t(1));
    const std::int64_t booked = row.booked == kWorst ? worst + row.aboveWorst : row.booked;
    const Books b = booksOf(spend, row.realConnection ? QString() : ring);
    const std::int64_t inRing = row.ringBooked ? row.ringBooked : row.booked == kWorst ? ringWorst + row.aboveWorst : row.booked;
    QVERIFY2(close(b.spendFile, booked) && close(b.journal, booked) && close(mgrv::testing::runSpentMicrosOf(), booked) && (row.realConnection || close(b.ring, inRing)),
             qPrintable(QString("spend file %1, journal %2, run %3, expected %4; key %5, expected %6")
                            .arg(b.spendFile).arg(b.journal).arg(mgrv::testing::runSpentMicrosOf()).arg(booked).arg(b.ring).arg(row.realConnection ? 0 : inRing)));
    QCOMPARE(mgrv::testing::spendDifferencesOf(spend), 0);  // the start check
    const Json line = lastResult(spend);
    QCOMPARE(line["price_unknown"].asBool(), row.priceUnknown);
    QCOMPARE(line["response_model"].asString(), row.served ? std::string(row.served) : row.answer.model);
    if (row.stoppedWith) {  // FR-024
        QString other;
        const auto two = probe(2, {}, other, QDir(ringDir()).filePath("keyring-ledger.json"));
        QCOMPARE(QString::fromStdString(two[1].code), QString(row.stoppedWith));
        QCOMPARE(two[1].adapterSends, std::int64_t(1));
        return;
    }
    // The run's own limit counts the same: two millionths short of what two such requests need, the second isn't sent.
    for (const bool enough : {false, true}) {
        QString other;
        const auto two = probe(2, {"--allowance-usd", micros(booked + worst - (enough ? -1 : 2))}, other, QDir(ringDir()).filePath("keyring-ledger.json"));
        QCOMPARE(QString::fromStdString(two[0].code), QString("ok"));
        QCOMPARE(QString::fromStdString(two[1].code), enough ? QString("ok") : QString("budget.over_allowance"));
    }
}

// MG-5239 FR-024, FR-025 (ruling 469): the answer is kept, no further request leaves, and the person reads both models and the amount.
void TestRealValidationBudget::theRunStopsAfterAnotherModelsAnswer_data() {
    QTest::addColumn<QString>("asked");
    QTest::addColumn<QString>("served");
    QTest::addColumn<bool>("cut");
    QTest::addColumn<QString>("says");
    const QString kept = " The answer is kept; the run was stopped";
    const QString unknown = ": cost unknown. 0.020612 USD were booked for the answer, at the highest known price or as reserved." + kept;
    QTest::newRow("a dearer model") << "claude-sonnet-5-5" << "claude-opus-5-5" << false
                                    << "this run asked for claude-sonnet-5-5, and claude-opus-5-5 answered, which costs more. 0.020612 USD were booked for the answer." + kept;
    QTest::newRow("a dearer model, cut off at the output limit") << "claude-sonnet-5-5" << "claude-opus-5-5" << true
                                    << "this run asked for claude-sonnet-5-5, and claude-opus-5-5 answered, which costs more. 0.020612 USD were booked for the answer." + kept;
    QTest::newRow("a model without a known price") << "claude-sonnet-5-5" << "claude-invented-9" << false
                                                   << "this run asked for claude-sonnet-5-5, and claude-invented-9 answered" + unknown;
    QTest::newRow("no name, a real connection") << "claude-sonnet-5-5" << "" << false << "this run asked for claude-sonnet-5-5, and the answer names no model" + unknown;
    QTest::newRow("guard: a cheaper model") << "claude-opus-5-5" << "claude-sonnet-5-5" << false << "";
    QTest::newRow("guard: the asked model with a date") << "claude-opus-5-5" << "claude-opus-5-5-20261101" << false << "";
}
void TestRealValidationBudget::theRunStopsAfterAnotherModelsAnswer() {
    QFETCH(QString, asked);
    QFETCH(QString, served);
    QFETCH(bool, cut);
    QFETCH(QString, says);
    ai::StructuredResponse answer = answered(served.toStdString(), 100, 1000, 40, 60);
    if (cut) {
        answer.ok = false;
        answer.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, "response.truncated", "invented: the output limit was reached");
    }
    mgrv::testing::setProbeAnswer(answer, served.isEmpty());
    const QString spend = fresh("other.jsonl"), printed = fresh("printed.txt");
    std::vector<mgrv::testing::WireProbeResult> r;
    {
        const mgtest::PrintedText capture(printed.toStdString());
        r = mgrv::testing::wireProbe(base(spend, fresh("other-out")) + QStringList{"--model", asked}, 3, mgrv::testing::WireProbeMode::Given);
    }
    const QByteArray text = readAll(printed);
    QCOMPARE(QString::fromStdString(r[0].code), cut ? QString("response.truncated") : QString("ok"));
    QCOMPARE(r[0].adapterSends, std::int64_t(says.isEmpty() ? 3 : 1));
    for (const int later : {1, 2}) QCOMPARE(QString::fromStdString(r[static_cast<std::size_t>(later)].code), says.isEmpty() ? QString("ok") : QString("real.other_model"));
    if (says.isEmpty()) {
        QVERIFY2(!text.contains("real.other_model"), text.constData());
        // A cheaper model doesn't stop the run, but the person reads once that another one answers.
        const bool other = served == "claude-sonnet-5-5";
        QCOMPARE(text.count("this run asked for claude-opus-5-5, and claude-sonnet-5-5 answered, which costs no more. The run goes on"), qsizetype(other ? 1 : 0));
        QCOMPARE(text.contains(" answered"), other);
        return;
    }
    QVERIFY2(text.count(says.toUtf8()) == 1, text.constData());
    QCOMPARE(text.contains("cost unknown"), says.contains("cost unknown"));
}

// MG-5239 FR-001, FR-003: only the closed list of MG-5240 books 0, and only in the journal and at the key.
namespace {
struct ErrorRow {
    const char* what;
    ai::StructuredResponse answer;
    bool free;                     // at the key
    std::int64_t aboveWorst = 0;
    bool freeInJournal = free;
};
const std::vector<ErrorRow>& errorRows() {
    static const std::vector<ErrorRow> rows = [] {
        using Kind = ai::FailureKind;
        ai::StructuredResponse counted = refused(Kind::ServerError, 500);  // an error that names 5,000 tokens of output
        counted.usage.outputTokens = counted.failure.usage.outputTokens = 5000;
        return std::vector<ErrorRow>{{"guard: 429", refused(Kind::RateLimited, 429), true},
                                     {"guard: 402", refused(Kind::SpendLimit, 402), true},
                                     {"guard: 404", refused(Kind::InvalidRequest, 404), true, 0, false},
                                     {"a rate error with 529", refused(Kind::RateLimited, 529), false},
                                     {"a spend error with 500", refused(Kind::SpendLimit, 500), false},
                                     {"guard: 500", refused(Kind::ServerError, 500), false},
                                     {"an error that names tokens", counted, false, 79520}};
    }();
    return rows;
}
}  // namespace
void TestRealValidationBudget::anErrorThatIsNotFreeKeepsItsWorstCase_data() {
    QTest::addColumn<int>("number");
    for (std::size_t i = 0; i < errorRows().size(); ++i) QTest::newRow(errorRows()[i].what) << static_cast<int>(i);
}
void TestRealValidationBudget::anErrorThatIsNotFreeKeepsItsWorstCase() {
    using Mode = mgrv::testing::WireProbeMode;
    QFETCH(int, number);
    const ErrorRow& row = errorRows()[static_cast<std::size_t>(number)];
    const QString ring = QDir(ringDir()).filePath("keyring-ledger.json"), other = QDir(ringDir()).filePath("keyring-ledger.json");
    QCOMPARE(mgrv::testing::wireProbe(throughRing(other), 1, Mode::TimeoutAfterDispatch)[0].adapterSends, std::int64_t(1));
    const std::int64_t ringWorst = booksOf(QFileInfo(other).absolutePath() + "/r6-share-research.jsonl", other).ring;
    mgrv::testing::setProbeAnswer(row.answer);
    const auto r = mgrv::testing::wireProbe(throughRing(ring), 1, Mode::Given);
    QCOMPARE(r[0].adapterSends, std::int64_t(1));
    const QString spend = QFileInfo(ring).absolutePath() + "/r6-share-research.jsonl";
    const std::int64_t worst = worstMicros(r[0].worstUsd) + row.aboveWorst, inJournal = row.freeInJournal ? 0 : worst, inRing = row.free ? 0 : ringWorst + row.aboveWorst;
    const Books b = booksOf(spend, ring);
    QVERIFY2(std::abs(b.spendFile - worst) <= 1 && std::abs(b.journal - inJournal) <= 1 && std::abs(b.ring - inRing) <= 1,
             qPrintable(QString("spend file %1, expected %2; journal %3, expected %4; key %5, expected %6").arg(b.spendFile).arg(worst).arg(b.journal).arg(inJournal).arg(b.ring).arg(inRing)));
    QCOMPARE(mgrv::testing::spendDifferencesOf(spend), 0);  // the start check
}

// MG-5239 FR-026, FR-029 (ruling 469): the answer cost more than was reserved, and the key list can't be changed at that moment.
void TestRealValidationBudget::aDearAnswerWhileTheKeyListIsBusy_data() {
    QTest::addColumn<bool>("noLock");
    QTest::newRow("another program uses it") << false;
    QTest::newRow("its lock can't be made") << true;
}
void TestRealValidationBudget::aDearAnswerWhileTheKeyListIsBusy() {
    using Mode = mgrv::testing::WireProbeMode;
    QFETCH(bool, noLock);
    const LockBack back;
    const QString ring = QDir(ringDir()).filePath("keyring-ledger.json"), spend = QFileInfo(ring).absolutePath() + "/r6-share-research.jsonl", printed = fresh("printed.txt");
    mgrv::testing::setProbeAnswer(answered("claude-opus-5-5", 100, 1000, 40, 60));  // 20612; Sonnet was asked for and reserved
    std::optional<Result<ai::HeldKeyRing>> held;
    std::optional<mgtest::LockNameTaken> taken;
    mgrv::testing::setMockSendHook([&](int) {
        if (noLock) taken.emplace(ring.toStdString());
        else held.emplace(ai::holdKeyRing(ring.toStdString()));
    });
    std::vector<mgrv::testing::WireProbeResult> r;
    {
        const mgtest::PrintedText capture(printed.toStdString());
        r = mgrv::testing::wireProbe(throughRing(ring) + QStringList{"--model", "claude-sonnet-5-5"}, 3, Mode::Given);
    }
    QVERIFY(noLock ? taken && taken->taken() : held && held->ok());
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));  // the answer is kept
    QVERIFY(r[1].code != "ok" && r[2].code != "ok");
    QCOMPARE(r[0].adapterSends, std::int64_t(1));
    const auto l = ai::loadKeyRingLedger(ring.toStdString());
    QVERIFY(l.ok() && l.value().find("k1")->spentMicros == 0);
    const std::int64_t reserved = l.value().find("k1")->reservedMicros, missing = 20612 - reserved;
    QVERIFY(reserved > 0 && missing > 0);
    QCOMPARE(mgrv::testing::spendTotalMicrosOf(spend), std::int64_t(20612));  // the share's own sum is whole, and the new line isn't added to it
    std::vector<Json> lines;
    for (const QByteArray& line : readAll(spend).split('\n'))
        if (auto j = Json::parse(line.trimmed().toStdString()); j.ok() && j.value().isObject()) lines.push_back(j.value());
    QVERIFY(!lines.empty());
    // The line about the answer holds the missing part itself, and the line about the request the key and its reservation (ruling 477).
    const auto inMicros = [](const Json& usd) { return static_cast<std::int64_t>(std::llround(usd.asDouble() * 1e6)); };
    QCOMPARE(lines.size(), std::size_t(3));
    QVERIFY(lines[0]["event"].asString() == "dispatch" && lines[1]["event"].asString() == "result" && lines[0]["id"].asString() == lines[1]["id"].asString());
    QCOMPARE(inMicros(lines[1]["key_missing_usd"]), missing);
    // The same once more in the form that version dcd82139a6 looks for, and nothing says yet that it is booked.
    QVERIFY(lines[2]["event"].asString() == "key_missing" && lines[2]["id"].asString() == lines[0]["id"].asString() && lines[2]["key"].asString() == "k1");
    QCOMPARE(inMicros(lines[2]["missing_usd"]), missing);
    QCOMPARE(lines[0]["key"].asString(), std::string("k1"));
    QCOMPARE(inMicros(lines[0]["key_worst_usd"]), reserved);
    const QByteArray text = readAll(printed), named = QString("%1 USD are not yet counted on key \"k1\"").arg(micros(missing)).toUtf8();
    QVERIFY2(text.contains(named) && !text.contains("nothing was changed"), text.constData());
    // An answer that didn't cost more than its reservation has no missing part.
    mgrv::testing::setMockSendHook({});
    const QString good = QDir(ringDir()).filePath("keyring-ledger.json"), goodSpend = QFileInfo(good).absolutePath() + "/r6-share-research.jsonl";
    mgrv::testing::setProbeAnswer(answered("claude-sonnet-5-5", 100, 1000, 40, 60));
    QCOMPARE(QString::fromStdString(mgrv::testing::wireProbe(throughRing(good) + QStringList{"--model", "claude-sonnet-5-5"}, 1, Mode::Given)[0].code), QString("ok"));
    QVERIFY(lastResult(goodSpend)["key_missing_usd"].isNull() && !readAll(goodSpend).contains("key_booked"));
}

// MG-5239 FR-025, FR-030 (ruling 477): the person reads which model answered, and not that the answer is kept.
void TestRealValidationBudget::anAnswerThatCantBeUsedNamesItsModel() {
    for (const auto& [model, cost] : {std::pair{"claude-opus-5-5", " answered, which costs more. "}, std::pair{"claude-invented-9", " answered: cost unknown. "}}) {
        mgrv::testing::setProbeAnswer(unusable(model, 100, 1000));
        const QString printed = fresh("printed.txt");
        std::vector<mgrv::testing::WireProbeResult> r;
        {
            const mgtest::PrintedText capture(printed.toStdString());
            r = mgrv::testing::wireProbe(base(fresh("unusable.jsonl"), fresh("unusable-out")) + QStringList{"--model", "claude-sonnet-5-5"}, 2, mgrv::testing::WireProbeMode::Given);
        }
        const QByteArray text = readAll(printed);
        QCOMPARE(QString::fromStdString(r[0].code), QString("response.malformed"));
        QCOMPARE(QString::fromStdString(r[1].code), QString("real.other_model"));
        QCOMPARE(r[0].adapterSends, std::int64_t(1));
        QVERIFY2(text.contains(QByteArray("this run asked for claude-sonnet-5-5, and ") + model + cost), text.constData());
        QVERIFY2(text.contains("The answer could not be used; the run was stopped") && !text.contains("is kept"), text.constData());
    }
}

// MG-5239 FR-028 (ruling 469): what another share spent isn't known, so the limit over all shares can't be checked.
void TestRealValidationBudget::anotherSharesFileCantBeRead_data() {
    QTest::addColumn<QByteArray>("bytes");
    QTest::addColumn<QString>("says");
    const QByteArray good = "{\"event\":\"dispatch\",\"id\":\"a\",\"worst_usd\":0.001}\n";
    QTest::newRow("a folder in its place") << QByteArray("folder") << "can't be read";
    QTest::newRow("a damaged line") << good + "{\"event\":\"dispatch\",\"id\":\"b\",\"wor\n" + good << "holds a damaged line (line 2)";
    QTest::newRow("a line that is no record") << good + good + "17\n" << "holds a damaged line (line 3)";
    QTest::newRow("a cut-off last line") << good + "{\"event\":\"dispatch\",\"id\":\"b\",\"worst_usd\":250" << "holds a damaged line (line 2)";
    QTest::newRow("guard: a file in order") << good + "\r\n" + good << "";
    QTest::newRow("guard: no file") << QByteArray() << "";
}
void TestRealValidationBudget::anotherSharesFileCantBeRead() {
    QFETCH(QByteArray, bytes);
    QFETCH(QString, says);
    const QString ring = ringDir(), other = QDir(ring).filePath("budget-study-fake-share-b.jsonl"), printed = fresh("printed.txt");
    const QString profile = writeProfile(fresh("damaged.json"), "5", R"({"a":{"cap_usd":"4","owner_only":false},"b":{"cap_usd":"1","owner_only":false}})");
    if (bytes == "folder") {
        QVERIFY(QDir().mkpath(other));
    } else if (!bytes.isEmpty()) {
        QFile f(other);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size());
    }
    std::vector<mgrv::testing::WireProbeResult> r;
    {
        const mgtest::PrintedText capture(printed.toStdString());
        r = mgrv::testing::wireProbe(profiled(ring, profile, "a", fresh("damaged-out")), 1, mgrv::testing::WireProbeMode::Answer);
    }
    const QByteArray text = readAll(printed);
    QCOMPARE(QString::fromStdString(r[0].code), says.isEmpty() ? QString("ok") : QString("budget.share_unreadable"));
    QCOMPARE(r[0].adapterSends, std::int64_t(says.isEmpty() ? 1 : 0));
    if (!says.isEmpty()) QVERIFY2(text.contains(("the spend file \"budget-study-fake-share-b.jsonl\" of another share " + says).toUtf8()), text.constData());
}

// MG-5239 FR-022 (ruling 466): the lock can't be made for the second request. It isn't sent, reserved or booked, and no later one is.
void TestRealValidationBudget::theMoneyLockFailsInTheMiddle() {
    const LockBack back;
    const QString ring = QDir(ringDir()).filePath("keyring-ledger.json"), spend = QFileInfo(ring).absolutePath() + "/r6-share-research.jsonl";
    const QString once = QDir(ringDir()).filePath("keyring-ledger.json"), printed = fresh("printed.txt");
    QCOMPARE(QString::fromStdString(mgrv::testing::wireProbe(throughRing(once), 1, mgrv::testing::WireProbeMode::Answer)[0].code), QString("ok"));
    mgrv::testing::setMockSendHook([](int) { mgrv::testing::setLockThatFails(mgrv::testing::BrokenLock::Money); });
    std::vector<mgrv::testing::WireProbeResult> r;
    {
        const mgtest::PrintedText capture(printed.toStdString());
        r = mgrv::testing::wireProbe(throughRing(ring), 3, mgrv::testing::WireProbeMode::Answer);
    }
    QCOMPARE(QString::fromStdString(r[0].code), QString("ok"));
    QCOMPARE(QString::fromStdString(r[1].code), QString("real.spend_lock"));
    QVERIFY(r[2].code != "ok");
    QCOMPARE(r[0].adapterSends, std::int64_t(1));
    QVERIFY(booksOf(spend, ring) == booksOf(QFileInfo(once).absolutePath() + "/r6-share-research.jsonl", once));
    const QByteArray text = readAll(printed);
    QVERIFY2(text.count("the lock that keeps two paid runs apart could not be made on this computer; this request was not sent") == 1, text.constData());
}

// MG-5239 FR-022, FR-023: a correction of the records needs both locks; without one of them no file changes and the reason is true.
void TestRealValidationBudget::aCorrectionNeedsTheMoneyLock() {
    using Lock = mgrv::testing::BrokenLock;
    const LockBack back;
    const QString spend = fresh("fix.jsonl");
    QCOMPARE(QString::fromStdString(mgrv::testing::wireProbe(base(spend, fresh("fix-out")), 1, mgrv::testing::WireProbeMode::Answer)[0].code), QString("ok"));
    {
        QFile f(spend);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Append) && f.write("{\"event\":\"dispatch\",\"id\":\"planted\",\"worst_usd\":0.5}\n") > 0);
    }
    QCOMPARE(mgrv::testing::spendDifferencesOf(spend), 1);
    const QByteArray before = readAll(spend), journal = readAll(spend + ".journal");
    const auto fix = [&](const QStringList& more, QByteArray& text) {
        const QString printed = fresh("printed.txt");
        int code = -1;
        {
            const mgtest::PrintedText capture(printed.toStdString());
            code = mgrv::run(QStringList{"real_validation", "spend-total", "--spend-file", spend, "--reconcile-spend", "unlinked"} + more);
        }
        text = readAll(printed);
        return code;
    };
    struct Row {
        Lock lock;
        QStringList more;
        const char* says;
    };
    QByteArray text;
    for (const Row& row : {Row{Lock::Money, {"--mock", "yes"}, "the lock that keeps two paid runs apart could not be made on this computer; nothing was changed or sent"},
                           Row{Lock::KeyRingRun, {}, "the lock that lets only one paid run at a time use the key list could not be made on this computer; nothing was changed"}}) {
        mgrv::testing::setLockThatFails(row.lock);
        QCOMPARE(fix(row.more, text), 3);
        QVERIFY2(text.contains(row.says), text.constData());
        QVERIFY(readAll(spend) == before && readAll(spend + ".journal") == journal);
    }
    mgrv::testing::setLockThatFails(Lock::None);
    QCOMPARE(fix({"--mock", "yes"}, text), 0);
    QCOMPARE(mgrv::testing::spendDifferencesOf(spend), 0);
}

// MG-1079 FR-016 (the tool's half of B2): a dry run beside a spend file and a journal that already hold a request sends
// nothing and writes neither of them.
void TestRealValidationBudget::aDryRunLeavesTheMoneyFilesAlone() {
    const QString spend = fresh("dry.jsonl");
    QCOMPARE(QString::fromStdString(mgrv::testing::wireProbe(base(spend, fresh("dry-before")), 1, mgrv::testing::WireProbeMode::Answer)[0].code), QString("ok"));
    const QByteArray spentBefore = readAll(spend), journalBefore = readAll(spend + ".journal");
    QVERIFY(!spentBefore.isEmpty() && !journalBefore.isEmpty());
    const Books booksBefore = booksOf(spend);
    QVERIFY(booksBefore.spendFile > 0 && booksBefore.journal > 0);
    const QString out = fresh("dry-out");
    QCOMPARE(mgrv::run(QStringList{"real_validation", "fullsong", "--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--out", out, "--work",
                                   fresh("dry-work"), "--spend-file", spend, "--windows", "first-window-per-track"}),
             0);
    const auto spy = mgrv::transportSpy();
    QCOMPARE(spy.chainBuilds, std::int64_t(0));
    QCOMPARE(spy.adapterSends, std::int64_t(0));
    QCOMPARE(spy.wireSends, std::int64_t(0));
    QCOMPARE(spy.transportAttempts, std::int64_t(0));
    QCOMPARE(spy.hostLookups, std::int64_t(0));
    QVERIFY(readJson(QDir(out).filePath("dry-run.json"))["run_worst_usd"].asDouble() > 0);  // it did count what a run may cost
    QVERIFY(readAll(spend) == spentBefore);
    QVERIFY(readAll(spend + ".journal") == journalBefore);
    QVERIFY(booksOf(spend) == booksBefore);
}

MG_QTEST_GUILESS_MAIN(test_real_validation_budget, TestRealValidationBudget)
#include "test_real_validation_budget.moc"
