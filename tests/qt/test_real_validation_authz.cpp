// MG-1078 authorization and dry-run checks of the real_validation developer tool, driven in process with MOCKS ONLY.
// Every run here is a dry run, a mock run (--mock yes) or a refusal before any chain is built; nothing contacts a
// provider, no key file is read and every value is fake. The transport spy (mgrv::transportSpy) proves the counts.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QUrl>
#include <algorithm>
#include <cmath>
#include <QtTest>
#include <functional>
#include <QRegularExpression>

#include "../tools/real_validation.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/core/json.h"
#include "../support/console_capture.h"
#include "../support/counting_key_store.h"

using namespace mg;

namespace {
Json readJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}
// A fake mg.auth/1 record for a local-model fullsong run (no money); fields overridden by `edit`.
QByteArray record(const std::function<void(Json&)>& edit = {}) {
    Json j = Json::object();
    j["schema"] = "mg.auth/1";
    j["authorization_id"] = "auth-fake-local";
    j["mode"] = "local_model";
    j["provider"] = "local";
    j["model"] = "fake-local-model";
    j["share"] = "none";
    j["cap_usd"] = "0";
    Json c = Json::array();
    c.mutArray().push_back(Json("fullsong"));
    j["commands"] = c;
    j["not_before_utc"] = "2026-12-01T00:00:00Z";
    j["not_after_utc"] = "2026-12-12T00:00:00Z";
    j["approved_by"] = "owner";
    j["approval_quote"] = "FAKE quote for a test";
    j["approved_utc"] = "2026-12-01T00:00:00Z";
    if (edit) edit(j);
    return QByteArray::fromStdString(j.dump());
}
bool spyZero() {
    const auto s = mgrv::transportSpy();
    return s.chainBuilds == 0 && s.adapterSends == 0 && s.wireSends == 0 && s.transportAttempts == 0 && s.hostLookups == 0 &&
           s.networkObjects == 0;
}
// A server on this computer that counts who connects and closes at once. It is a registered stand-in: with
// MG_NO_LIVE_CALLS=1 (every CTest run) the program could reach it, so a count of 0 means that nobody tried.
class CountingServer {
public:
    CountingServer() {
        QObject::connect(&server_, &QTcpServer::newConnection, &server_, [this] {
            while (auto* s = server_.nextPendingConnection()) {
                ++count_;
                s->abort();
            }
        });
    }
    bool start() { return server_.listen(QHostAddress::LocalHost) && ai::registerPlantedStandInPort(server_.serverPort()); }
    QString url() const { return QStringLiteral("http://127.0.0.1:%1").arg(server_.serverPort()); }
    int connections() {
        QCoreApplication::processEvents();
        return count_;
    }

private:
    QTcpServer server_;
    int count_ = 0;
};
}  // namespace

class TestRealValidationAuthz : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QVERIFY2(mg::ai::noLiveCalls(), "run this test through CTest: MG_NO_LIVE_CALLS=1 is not set");
        QVERIFY(dir_.isValid());
        mgrv::testing::setCredentialStore(keys_);
        mgrv::testing::setRealRunBarrier(true);  // no run of this program without stand-ins gets past the checks
    }
    void cleanupTestCase() {
        QCOMPARE(mgrv::testing::realRunsStopped(), barrierRuns_);  // only those that a test here counted
        mgrv::testing::setRealRunBarrier(false);
        mgrv::testing::setCredentialStore(nullptr);
    }
    void theBarrierStopsARunWithoutStandIns();
    void dryrunFullsongSendsNothing();
    void dryrunFullsongOffline();
    void plantedSendIsCaught();
    void records();
    void options();
    void consentAndPin();
    void paidRunsNeedACheckpoint();
    void resultRecordsCarrySpy();
    void optionTableIsComplete();
    void optionRowsPerCommand();
    void dryrunBenchAndAisongSendNothing();
    void overShareRecordThroughTool();
    void failingLocalNeverFallsBackToClaude();
    // MG-4538
    void productionNeedsAPaidRecordForItsModel();
    void productionCapIsNeverAboveTheRecord();
    void deniedStopsProductionAndConnect();
    void connectCountsAsClaude();
    void unreadOptionsCannotSwitchTheCheckOff();
    void sharedOptionsPerCommand();
    void mockOnlyOptionsNeedMock();
    void resolveAsksByItsChoice();
    void everyCommandAsksAndNoDryRunSends();
    void theCountingKeyStoreIsTheOneThatIsRead();
    void switchesTakeYesOrNoOnly_data();
    void switchesTakeYesOrNoOnly();
    void aNumberThatCannotBeReadIsRefused();
    void aMissingValueNeverHidesTheNextOption();
    void aSecondSongNeverDeletesTheFirst();
    void practiceAndRealRunsNeverShareAFolder();
    void everyCommandOfTheProgramIsKnownHere();
    // MG-5239: no command line that looks safe reaches a key without a record.
    void noSafeLookingOptionReachesAKey_data();
    void noSafeLookingOptionReachesAKey();
    void theCommandsThatContactNobodyReadNoKey();
    void everyOptionIsSortedHere();
    void withoutTheMoneyLockNoKeyIsRead();  // ruling 466
    // MG-5229: a dry run beside a live lane.
    void dryRunTakesNoLock();
    void dryRunOpensNoLiveRecord();
    void dryRunSaysWhatItDidNotRead();
    void dryRunRefusesASongCapAboveTheShare();
    void dryRunLeavesTheRecordOfARunAlone();
    void anyDryRunLeavesTheRecordOfARunAlone();
    void practiceDryRunKeepsToPracticeFolders();
    void practiceDryRunAddsNothingToAResult();

private:
    std::shared_ptr<mgtest::CountingStore> keys_ = std::make_shared<mgtest::CountingStore>();
    int barrierRuns_ = 0;
    // A fake paid record for `command`; fields overridden by `edit`.
    QString paidRecord(const QString& name, const std::string& command, const std::function<void(Json&)>& edit = {}) const {
        QFile f(path(name));
        if (!f.open(QIODevice::WriteOnly)) return {};
        f.write(record([&](Json& j) {
            j["authorization_id"] = "auth-fake-paid";
            j["mode"] = "paid";
            j["provider"] = "claude";
            j["model"] = "claude-opus-5-5";
            j["share"] = "engineering";
            j["cap_usd"] = "2.00";
            Json c = Json::array();
            c.mutArray().push_back(Json(command));
            j["commands"] = c;
            if (edit) edit(j);
        }));
        return path(name);
    }
    // A repository folder with two fake test prompts, for the dry runs of bench and aisong.
    QString mockRepo() const {
        const QString repo = path("mock-repo");
        (void)QDir().mkpath(repo + "/docs/lab/engineering/protocol/prompts");
        {
            QFile f(repo + "/docs/lab/engineering/protocol/prompts/tuning.json");
            if (!f.open(QIODevice::WriteOnly)) return {};
            f.write(R"({"schema":"midigenesis.prompts","set":"tuning","note":"FAKE prompts for a test","prompts":[)"
                    R"({"id":"P001","text":"A fake test brief in C major","hints":{"genre":"pop","tempo":100}},)"
                    R"({"id":"P002","text":"Another fake test brief in A minor","hints":{"genre":"ambient","tempo":70}}]})");
        }
        return repo;
    }
    QString refusal(const QString& out, const char* key) const {
        return QString::fromStdString(readJson(QDir(out).filePath("authorization-refused.json"))[key].asString());
    }
    // MG-5229: the four real dry runs with a share, without --out and --work.
    std::vector<std::pair<const char*, QStringList>> dryRuns() const {
        return {{"fullsong", {"--provider", "claude", "--windows", "first-window-per-track"}},
                {"bench", {"--provider", "claude", "--arms", "claude-direct-mgl", "--seeds", "1", "--repo", mockRepo()}},
                {"aisong", {"--provider", "claude", "--brief-id", "P002", "--repo", mockRepo()}},
                {"production", {}}};
    }
    struct Dry {
        int code = -1;
        Json plan;
        QString text;
    };
    // One of them as the person starts it: the studio's folder is one of the test, and MG_NO_LIVE_CALLS isn't set, since with it no live
    // record is known. Nothing can be sent: it is a dry run, the safety stop for real runs is on, and no lock with a real name is made.
    // The fixed stop day of the compiled shares has passed, so the budget is one of a profile that ends in 2099.
    Dry dryRun(const char* cmd, QStringList args, const QString& name, const QString& studio, bool profile = true) {
        if (profile) {
            QFile f(path("dry-profile.json"));
            if (f.open(QIODevice::WriteOnly))
                f.write(R"({"schema":"mg.budget_profile/1","profile_id":"dry-fake","combined_cap_usd":"500","shares":{"engineering":{"cap_usd":"400","owner_only":false}},)"
                        R"("end_utc":"2099-01-01T00:00:00Z","opening_balance_usd":"0","key_labels":["fake-a"],"ledger_name":"dry-fake-ledger.jsonl"})");
            args << "--budget-profile" << f.fileName();
        }
        const QByteArray before = qgetenv("LOCALAPPDATA");
        const auto restore = qScopeGuard([&] {
            qputenv("MG_NO_LIVE_CALLS", "1");
            qputenv("LOCALAPPDATA", before);
            mgrv::testing::setLockThatFails(mgrv::testing::BrokenLock::None);
        });
        qputenv("LOCALAPPDATA", studio.toUtf8());
        qunsetenv("MG_NO_LIVE_CALLS");
        mgrv::testing::setLockThatFails(mgrv::testing::BrokenLock::KeyRingRun);
        Dry d;
        args << "--dry-run" << "yes" << "--share" << "engineering" << "--out" << path(name);
        if (mgrv::optionNamesFor(cmd).count("work")) args << "--work" << path(name + "-work");
        {
            const mgtest::PrintedText capture(path(name + ".txt").toStdString());
            d.code = run(cmd, args);
        }
        QFile f(path(name + ".txt"));
        if (f.open(QIODevice::ReadOnly)) d.text = QString::fromUtf8(f.readAll());
        d.plan = readJson(QDir(path(name)).filePath(QString(cmd) == "production" ? "preflight.json" : "dry-run.json"));
        return d;
    }
    // MG-5356: every file of a made-up output folder with its bytes.
    QMap<QString, QByteArray> filesOf(const QString& name) const {
        QMap<QString, QByteArray> m;
        for (const QFileInfo& i : QDir(path(name)).entryInfoList(QDir::Files | QDir::Hidden)) {
            QFile f(i.filePath());
            m[i.fileName()] = f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("(unreadable)");
        }
        return m;
    }
    bool put(const QString& name, const QString& file, const QByteArray& bytes) const {
        QFile f(path(name) + "/" + file);
        return QDir().mkpath(path(name)) && f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
    }
    // A dry run without a share, or with practice answers; `more` goes last.
    Dry plainDryRun(const char* cmd, QStringList args, const QString& name, bool practice, const QStringList& more = {}) {
        args << "--dry-run" << "yes" << "--out" << path(name) << "--spend-file" << path("plain-spend.jsonl");
        if (practice) args << "--mock" << "yes";
        if (mgrv::optionNamesFor(cmd).count("work")) args << "--work" << path(name + "-work");
        Dry d;
        {
            const mgtest::PrintedText capture(path(name + ".txt").toStdString());
            d.code = run(cmd, args + more);
        }
        QFile f(path(name + ".txt"));
        if (f.open(QIODevice::ReadOnly)) d.text = QString::fromUtf8(f.readAll());
        return d;
    }
    QTemporaryDir dir_;
    QString path(const QString& n) const { return dir_.filePath(n); }
    int run(const QString& cmd, const QStringList& args) { return mgrv::run(QStringList{"real_validation", cmd} + args); }
};

void TestRealValidationAuthz::dryrunFullsongSendsNothing() {
    const QString out = path("fs-out"), work = path("fs-work"), spend = path("fs-spend.jsonl");
    QCOMPARE(run("fullsong", {"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--out", out, "--work", work, "--spend-file", spend,
                              "--windows", "first-window-per-track"}),
             0);
    QVERIFY(spyZero());
    const Json d = readJson(QDir(out).filePath("dry-run.json"));
    QCOMPARE(QString::fromStdString(d["schema"].asString()), QString("mg.real.dry_run/1"));
    QCOMPARE(QString::fromStdString(d["verdict"].asString()), QString("accepted"));
    QVERIFY(!d["cells"].asArray().empty());
    double sum = 0;
    for (const auto& c : d["cells"].asArray()) {
        QVERIFY(c["worst_usd"].asDouble() > 0.0);
        sum += c["worst_usd"].asDouble();
    }
    QVERIFY(std::abs(sum - d["run_worst_usd"].asDouble()) < 1e-6);
    for (const char* k : {"chain_builds", "adapter_sends", "wire_sends", "transport_attempts", "host_lookups", "network_objects"})
        QCOMPARE(d["transport_spy"][k].asInt(), std::int64_t(0));
    // Nothing durable was made: no spend file, workspace store, checkpoint or wire log.
    QVERIFY(!QFileInfo::exists(spend));
    QVERIFY(!QFileInfo::exists(QDir(work).filePath("study.sqlite")));
    QVERIFY(!QFileInfo::exists(QDir(out).filePath("wire.jsonl")));
}

void TestRealValidationAuthz::dryrunFullsongOffline() {
    const QString out = path("off-out");
    QCOMPARE(run("fullsong", {"--provider", "local", "--variant", "offline", "--dry-run", "yes", "--out", out}), 0);
    QVERIFY(spyZero());
    const Json d = readJson(QDir(out).filePath("dry-run.json"));
    QCOMPARE(d["cells"].asArray().size(), std::size_t(0));
    QCOMPARE(d["run_worst_usd"].asDouble(), 0.0);
}

void TestRealValidationAuthz::plantedSendIsCaught() {
    mgrv::testing::plantDryRunSend(true);
    const QString out = path("plant-out");
    const int rc = run("fullsong", {"--provider", "local", "--dry-run", "yes", "--out", out});
    mgrv::testing::plantDryRunSend(false);
    QCOMPARE(rc, 3);
    QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(1));
    const Json d = readJson(QDir(out).filePath("dry-run.json"));
    QCOMPARE(QString::fromStdString(d["code"].asString()), QString("real.dry_run_send"));
    QCOMPARE(QString::fromStdString(d["verdict"].asString()), QString("refused"));
}

void TestRealValidationAuthz::records() {
    // Clock inside the record's window: 2026-12-05T00:00:00Z.
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(1796428800000LL));
    struct Case { const char* name; QByteArray bytes; const char* code; };
    const std::vector<Case> cases = {
        {"malformed", "{not json", "auth.malformed"},
        {"unknown", record([](Json& j) { j["extra"] = "x"; }), "auth.unknown_field"},
        {"missing_field", record([](Json& j) { j.mutObject().erase("model"); }), "auth.missing_field"},
        {"wrong_provider", record([](Json& j) { j["model"] = "other-model"; }), "auth.mismatch"},
        {"wrong_command", record([](Json& j) { Json c = Json::array(); c.mutArray().push_back(Json("bench")); j["commands"] = c; }), "auth.mismatch"},
        {"expired", record([](Json& j) { j["not_after_utc"] = "2026-12-02T00:00:00Z"; }), "auth.expired"},
        {"not_yet", record([](Json& j) { j["not_before_utc"] = "2026-12-06T00:00:00Z"; }), "auth.not_yet_valid"},
    };
    for (const auto& c : cases) {
        const QString file = path(QString("auth-%1.json").arg(c.name)), out = path(QString("auth-out-%1").arg(c.name));
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(c.bytes);
        f.close();
        const int rc = run("fullsong", {"--provider", "local", "--model", "fake-local-model", "--mock", "yes", "--require-authorization", "yes",
                                         "--authorization", file, "--dry-run", "yes", "--out", out});
        QVERIFY2(rc == 3, c.name);
        QVERIFY2(spyZero(), c.name);
        const Json r = readJson(QDir(out).filePath("authorization-refused.json"));
        QCOMPARE(QString::fromStdString(r["code"].asString()), QString(c.code));
        QVERIFY(!QFile(QDir(out).filePath("authorization-refused.json")).readAll().contains("FAKE quote"));
    }
    // Missing record when required (mock with --require-authorization yes).
    QCOMPARE(run("fullsong", {"--provider", "local", "--mock", "yes", "--require-authorization", "yes", "--out", path("auth-none")}), 3);
    QCOMPARE(QString::fromStdString(readJson(QDir(path("auth-none")).filePath("authorization-refused.json"))["code"].asString()), QString("auth.missing"));
    // Clock unavailable.
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>());
    const QString okFile = path("auth-ok.json");
    {
        QFile f(okFile);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(record());
    }
    QCOMPARE(run("fullsong", {"--provider", "local", "--model", "fake-local-model", "--mock", "yes", "--require-authorization", "yes", "--authorization",
                              okFile, "--dry-run", "yes", "--out", path("auth-clock")}),
             3);
    // A valid record with a dry run is validated, reported and nothing is sent.
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(1796428800000LL));
    QCOMPARE(run("fullsong", {"--provider", "local", "--model", "fake-local-model", "--mock", "yes", "--require-authorization", "yes", "--authorization",
                              okFile, "--dry-run", "yes", "--out", path("auth-ok-out")}),
             0);
    QVERIFY(spyZero());
    const Json d = readJson(QDir(path("auth-ok-out")).filePath("dry-run.json"));
    QCOMPARE(QString::fromStdString(d["authorization"]["verdict"].asString()), QString("accepted"));
    QCOMPARE(QString::fromStdString(d["authorization"]["authorization_id"].asString()), QString("auth-fake-local"));
    QCOMPARE(d["authorization"]["sha256"].asString().size(), std::size_t(64));
    mgrv::testing::setAuthorizationClock(std::nullopt);
}

void TestRealValidationAuthz::options() {
    for (const char* cmd : {"resume", "resolve", "fullsong", "bench", "connect", "aisong", "production", "spend-total"}) {
        const QString out = path(QString("opt-%1").arg(cmd));
        QCOMPARE(run(cmd, {"--out", out, "--dry-rnu", "yes"}), 2);
        QVERIFY(spyZero());
        QVERIFY(!QFileInfo::exists(out));
    }
    QCOMPARE(run("fullsong", {"--out", path("opt-dup"), "--dry-run", "yes", "--dry-run", "no"}), 2);
    QVERIFY(!QFileInfo::exists(path("opt-dup")));
}

void TestRealValidationAuthz::consentAndPin() {
    const QString out = path("consent-out");
    QCOMPARE(run("fullsong", {"--provider", "claude", "--mock", "yes", "--consent", "denied", "--out", out, "--spend-file", path("c-spend.jsonl")}), 3);
    QVERIFY(spyZero());
    QCOMPARE(QString::fromStdString(readJson(QDir(out).filePath("authorization-refused.json"))["code"].asString()), QString("consent.denied"));
    QCOMPARE(run("fullsong", {"--provider", "claude", "--consent", "maybe", "--checkpoint", path("consent-cp.jsonl"), "--out", out}), 2);
    // A local run with consent denied is unaffected (dry run: nothing sent, no cloud chain).
    QCOMPARE(run("fullsong", {"--provider", "local", "--consent", "denied", "--dry-run", "yes", "--out", path("consent-local")}), 0);
    QVERIFY(spyZero());
    // Provider pin of the wire guard.
    QVERIFY(!mgrv::testing::providerPinRefuses("claude", "m1", true, "m1"));
    QVERIFY(mgrv::testing::providerPinRefuses("claude", "m1", true, "m2"));
    QVERIFY(mgrv::testing::providerPinRefuses("local", "q1", true, "q1"));  // a local run reaching Claude
    QVERIFY(!mgrv::testing::providerPinRefuses("local", "q1", false, ""));
}

void TestRealValidationAuthz::paidRunsNeedACheckpoint() {
    // MG-1134 FR-022: without --checkpoint a paid run is a usage error before anything is made. With one the same command
    // gets as far as the authorization, which it does not have; so nothing is ever built or sent here.
    for (const QString cmd : {"fullsong", "bench", "aisong"}) {
        const QString out = path("cp-" + cmd);
        const QStringList paid = {"--provider", "claude", "--out", out};
        QCOMPARE(run(cmd, paid), 2);
        QVERIFY(spyZero());
        QVERIFY(!QFileInfo::exists(out));
        const QString checkpoint = path("cp-" + cmd + ".jsonl");
        QCOMPARE(run(cmd, paid + QStringList{"--checkpoint", checkpoint}), 3);
        QVERIFY(spyZero());
        QCOMPARE(QString::fromStdString(readJson(QDir(out).filePath("authorization-refused.json"))["code"].asString()), QString("auth.missing"));
        QVERIFY(!QFileInfo::exists(checkpoint));
        // A local run and a mock run are asked for nothing new: both reach the authorization without a checkpoint.
        for (const QStringList& unpaid : {QStringList{"--provider", "local"}, QStringList{"--provider", "claude", "--mock", "yes"}}) {
            QCOMPARE(run(cmd, unpaid + QStringList{"--require-authorization", "yes", "--out", path("cp-free-" + cmd)}), 3);
            QVERIFY(spyZero());
        }
    }
}

void TestRealValidationAuthz::resultRecordsCarrySpy() {
    // Every dry-run record carries the spy (bench and production have their own dry-run paths).
    const QString out = path("prod-dry");
    QCOMPARE(mgrv::run({"real_validation", "production", "--dry-run", "yes", "--out", out, "--work", path("prod-work"), "--spend-file", path("p-spend.jsonl")}), 0);
    QVERIFY(spyZero());
}

void TestRealValidationAuthz::optionTableIsComplete() {
    // Every option name the tool reads must be in its one table, or a real option would be refused as unknown.
    QFile f(QStringLiteral(MG_RV_SOURCE));
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QString src = QString::fromUtf8(f.readAll());
    const QRegularExpression re(QStringLiteral(R"re((?:\b(?:a|wa)\.(?:get|num|dbl)\(|\.v\.count\(|strictYesNo\(a, )"([a-z0-9-]+)")re"));
    int seen = 0;
    for (auto it = re.globalMatch(src); it.hasNext();) {
        const std::string name = it.next().captured(1).toStdString();
        ++seen;
        QVERIFY2(mgrv::optionNames().count(name), name.c_str());
    }
    QVERIFY(seen > 50);
}

void TestRealValidationAuthz::optionRowsPerCommand() {
    // T026: each command accepts only the common names and its own row; a name of another command is refused (exit 2)
    // before anything runs.
    QVERIFY(mgrv::optionNamesFor("connect").count("pin-model"));
    QVERIFY(!mgrv::optionNamesFor("fullsong").count("pin-model"));
    QCOMPARE(run("fullsong", {"--pin-model", "yes", "--dry-run", "yes", "--out", path("row-fs")}), 2);
    QVERIFY(!QFileInfo::exists(path("row-fs")));
    QCOMPARE(run("resolve", {"--windows", "first-window-per-track", "--out", path("row-rs")}), 2);
    QCOMPARE(run("spend-total", {"--brief", "x"}), 2);
    QVERIFY(spyZero());
    QVERIFY(mgrv::optionNamesFor("no-such-command").empty());
    // Every name a command's own body reads (direct reads; helpers are covered by the union check above) is in its row.
    QFile f(QStringLiteral(MG_RV_SOURCE));
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QString src = QString::fromUtf8(f.readAll()).remove(QLatin1Char('\r'));
    const QRegularExpression re(QStringLiteral(R"re((?:\b(?:a|wa)\.(?:get|num|dbl)\(|\.v\.count\(|strictYesNo\(a, )"([a-z0-9-]+)")re"));
    const std::vector<std::pair<const char*, const char*>> fns = {{"resume", "cmdResume"},   {"resolve", "cmdResolve"}, {"fullsong", "cmdFullSong"},
                                                                  {"bench", "cmdBench"},     {"connect", "cmdConnect"}, {"aisong", "cmdAiSong"},
                                                                  {"production", "cmdProduction"}, {"spend-total", "cmdSpendTotal"}};
    for (const auto& [cmd, fn] : fns) {
        const qsizetype at = src.indexOf(QStringLiteral("\nint %1(const Args& a").arg(QLatin1String(fn)));
        QVERIFY2(at >= 0, fn);
        const qsizetype end = src.indexOf(QStringLiteral("\n}\n"), at);
        QVERIFY2(end > at, fn);
        const QString body = src.mid(at, end - at);
        const auto row = mgrv::optionNamesFor(cmd);
        for (auto it = re.globalMatch(body); it.hasNext();) {
            const std::string name = it.next().captured(1).toStdString();
            QVERIFY2(row.count(name), (std::string(cmd) + ": " + name).c_str());
        }
    }
}

void TestRealValidationAuthz::dryrunBenchAndAisongSendNothing() {
    // T027 (SC-001): the bench and aisong dry runs price their cells from a mock prompt file and send nothing.
    const QString repo = mockRepo();
    QVERIFY(!repo.isEmpty());
    for (const char* provider : {"claude", "local"}) {
        const QString out = path(QString("bench-dry-%1").arg(provider));
        const QString arms = QString(provider) == "claude" ? "claude-direct-mgl,claude-tools" : "local-llm,local-llm-tools";
        QCOMPARE(run("bench", {"--provider", provider, "--mock", "yes", "--dry-run", "yes", "--arms", arms, "--repo", repo, "--seeds", "1,2", "--out", out}), 0);
        QVERIFY(spyZero());
        const Json d = readJson(QDir(out).filePath("dry-run.json"));
        QCOMPARE(QString::fromStdString(d["command"].asString()), QString("bench"));
        QCOMPARE(d["cells"].asArray().size(), std::size_t(2 * 2 * 2));
        for (const char* k : {"chain_builds", "adapter_sends", "wire_sends", "transport_attempts", "host_lookups", "network_objects"})
            QCOMPARE(d["transport_spy"][k].asInt(), std::int64_t(0));
        QVERIFY(!QFileInfo::exists(QDir(out).filePath("wire.jsonl")));
    }
    for (const char* provider : {"claude", "local"}) {
        const QString out = path(QString("aisong-dry-%1").arg(provider));
        QCOMPARE(run("aisong", {"--provider", provider, "--mock", "yes", "--dry-run", "yes", "--brief-id", "P002", "--repo", repo, "--out", out}), 0);
        QVERIFY(spyZero());
        const Json d = readJson(QDir(out).filePath("dry-run.json"));
        QCOMPARE(QString::fromStdString(d["command"].asString()), QString("aisong"));
        QCOMPARE(d["cells"].asArray().size(), std::size_t(2));
        for (const char* k : {"chain_builds", "adapter_sends", "wire_sends", "transport_attempts", "host_lookups", "network_objects"})
            QCOMPARE(d["transport_spy"][k].asInt(), std::int64_t(0));
        QVERIFY(!QFileInfo::exists(QDir(out).filePath("wire.jsonl")));
    }
}

void TestRealValidationAuthz::overShareRecordThroughTool() {
    // T029 (SC-003): a paid record whose cap is one micro-USD above the research share (500 USD) is refused by the tool
    // with auth.over_share, exit 3, before the share, the ledger or any chain (mock; temporary spend file; fake record).
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(1796428800000LL));
    const QString file = path("auth-over-share.json"), out = path("auth-out-over-share"), spend = path("over-share-spend.jsonl");
    {
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(record([](Json& j) {
            j["mode"] = "paid";
            j["provider"] = "claude";
            j["model"] = "claude-opus-5-5";
            j["share"] = "research";
            j["cap_usd"] = "500.000001";
        }));
    }
    const int rc = run("fullsong", {"--provider", "claude", "--model", "claude-opus-5-5", "--share", "research", "--mock", "yes",
                                    "--require-authorization", "yes", "--authorization", file, "--spend-file", spend, "--windows",
                                    "first-window-per-track", "--out", out});
    mgrv::testing::setAuthorizationClock(std::nullopt);
    QCOMPARE(rc, 3);
    QVERIFY(spyZero());
    const Json r = readJson(QDir(out).filePath("authorization-refused.json"));
    QCOMPARE(QString::fromStdString(r["code"].asString()), QString("auth.over_share"));
    QCOMPARE(QString::fromStdString(r["field"].asString()), QString("cap_usd"));
    QVERIFY(!QFileInfo::exists(spend));
}

void TestRealValidationAuthz::failingLocalNeverFallsBackToClaude() {
    // T030 (SC-005, FR-010): a mock fullsong run whose local provider fails every request builds no Claude chain and
    // sends nothing to a cloud adapter; no transport is touched (scripted adapters only).
    QCOMPARE(run("fullsong", {"--provider", "local", "--mock", "yes", "--mock-script", "no-such-script", "--out", path("lf-bad")}), 2);
    QCOMPARE(run("fullsong", {"--provider", "local", "--mock-script", "local_fail", "--out", path("lf-nomock")}), 2);
    const QString out = path("lf-out");
    run("fullsong", {"--provider", "local", "--model", "fake-local-model", "--mock", "yes", "--mock-script", "local_fail", "--windows",
                     "first-window-per-track", "--repairs", "0", "--critique", "0", "--out", out, "--work", path("lf-work"), "--spend-file",
                     path("lf-spend.jsonl")});
    const auto s = mgrv::transportSpy();
    QVERIFY(s.adapterSends > 0);  // the local mock was asked and failed
    QCOMPARE(s.cloudChainBuilds, std::int64_t(0));
    QCOMPARE(s.cloudAdapterSends, std::int64_t(0));
    QCOMPARE(s.transportAttempts, std::int64_t(0));
    QCOMPARE(s.hostLookups, std::int64_t(0));
    QCOMPARE(s.networkObjects, std::int64_t(0));
    QVERIFY(QFileInfo::exists(QDir(out).filePath("result.json")));
    QFile rf(QDir(out).filePath("result.json"));
    QVERIFY(rf.open(QIODevice::ReadOnly));
    const QByteArray bytes = rf.readAll();
    QVERIFY(!bytes.contains("scripted-claude-mock"));
    QCOMPARE(QString::fromStdString(readJson(QDir(out).filePath("result.json"))["provider"].asString()), QString("local"));
}

void TestRealValidationAuthz::productionNeedsAPaidRecordForItsModel() {
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(1796428800000LL));
    // A record for the free local model: its default model, no share, cap 0, command production.
    const QString local = path("prod-local.json");
    {
        QFile f(local);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(record([](Json& j) {
            j["model"] = "qwen/qwen3.8-27b";
            Json c = Json::array();
            c.mutArray().push_back(Json("production"));
            j["commands"] = c;
        }));
    }
    const QString paid = paidRecord("prod-paid.json", "production");
    struct Case { const char* name; QString file; QStringList more; const char* code; const char* field; };
    const std::vector<Case> cases = {
        {"local", local, {}, "auth.mismatch", "mode"},
        {"local-share", local, {"--share", "engineering"}, "auth.mismatch", "mode"},
        {"other-model", paid, {"--share", "engineering", "--claude-model", "claude-sonnet-5"}, "auth.mismatch", "model"},
        {"other-share", paid, {"--share", "research"}, "auth.mismatch", "share"},
        {"no-share", paid, {}, "auth.mismatch", "share"},
        {"other-command", paidRecord("prod-other-cmd.json", "aisong"), {"--share", "engineering"}, "auth.mismatch", "command"},
        {"none", QString(), {}, "auth.missing", ""},
        {"none-retry", QString(), {"--resolve", "held-1", "--choice", "retry"}, "auth.missing", ""},
        {"none-finish-offline", QString(), {"--finish-offline", "yes"}, "auth.missing", ""},
    };
    for (const auto& c : cases) {
        const QString out = path(QString("prod-out-%1").arg(c.name)), work = path(QString("prod-work-%1").arg(c.name));
        QStringList args{"--mock", "yes", "--require-authorization", "yes", "--out", out, "--work", work, "--key-ring-ledger",
                         path(QString("prod-ring-%1/keyring-ledger.json").arg(c.name))};
        if (!c.file.isEmpty()) args << "--authorization" << c.file;
        QVERIFY2(run("production", args + c.more) == 3, c.name);
        QVERIFY2(spyZero(), c.name);
        QVERIFY2(refusal(out, "code") == c.code, qPrintable(QString(c.name) + ": " + refusal(out, "code")));
        QVERIFY2(refusal(out, "field") == c.field, qPrintable(QString(c.name) + ": " + refusal(out, "field")));
        // Before the share, the key ring and every file of the campaign.
        QVERIFY2(!QFileInfo::exists(work) && !QFileInfo::exists(QDir(out).filePath("preflight.json")), c.name);
        QVERIFY2(!QFileInfo::exists(path(QString("prod-ring-%1").arg(c.name))), c.name);
    }
    mgrv::testing::setAuthorizationClock(std::nullopt);
}

void TestRealValidationAuthz::productionCapIsNeverAboveTheRecord() {
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(1796428800000LL));
    const QString file = paidRecord("cap-paid.json", "production");  // 2.00 USD
    QVERIFY(QDir().mkpath(path("cap-ring")));
    struct Case { const char* name; QStringList more; double cap; };
    for (const Case& c : {Case{"none", {}, 2.0}, Case{"higher", {"--cap", "400"}, 2.0}, Case{"lower", {"--cap", "1.5"}, 1.5}}) {
        // A budget too small for the song stops the run at its preflight: the accepted record is reported, no lane is built.
        const QString out = path(QString("cap-out-%1").arg(c.name));
        QVERIFY2(run("production", QStringList{"--mock", "yes", "--require-authorization", "yes", "--authorization", file, "--share", "engineering",
                                               "--key-ring-ledger", path("cap-ring/keyring-ledger.json"), "--budget", "0.01", "--out", out, "--work",
                                               path("cap-work"), "--qwen-model", "fake-local-model"} + c.more) == 3,
                 c.name);
        QVERIFY2(spyZero(), c.name);
        const Json s = readJson(QDir(out).filePath("summary.json"));
        QVERIFY2(s["authorization"]["verdict"].asString() == "accepted", c.name);
        QVERIFY2(s["authorization"]["local_model"].asString() == "fake-local-model", c.name);
        QVERIFY2(std::abs(s["cap_usd"].asDouble() - c.cap) < 1e-9, qPrintable(QString("%1: %2").arg(c.name).arg(s["cap_usd"].asDouble())));
    }
    // The case that would really send: a fitting record, and a safe option misspelled. It is refused all the same.
    for (const QStringList& wrong : {QStringList{"--preflight", "Yes"}, QStringList{"--dry-run", "YES"}, QStringList{"--finish-offline", ""}}) {
        const QString out = path("cap-out-misspelled");
        QCOMPARE(run("production", QStringList{"--mock", "yes", "--require-authorization", "yes", "--authorization", file, "--share", "engineering",
                                               "--key-ring-ledger", path("cap-ring/keyring-ledger.json"), "--budget", "0.01", "--out", out, "--work",
                                               path("cap-work")} + wrong), 2);
        QVERIFY(spyZero() && !QFileInfo::exists(out));
    }
    mgrv::testing::setAuthorizationClock(std::nullopt);
}

void TestRealValidationAuthz::deniedStopsProductionAndConnect() {
    const QString out = path("denied-prod"), work = path("denied-prod-work");
    for (const QStringList& more : {QStringList{}, QStringList{"--finish-offline", "yes"}}) {
        QCOMPARE(run("production", QStringList{"--mock", "yes", "--consent", "denied", "--out", out, "--work", work, "--spend-file", path("d-spend.jsonl")} + more), 3);
        QVERIFY(spyZero());  // neither lane, no request to either model
        QCOMPARE(refusal(out, "code"), QString("consent.denied"));
        QVERIFY(!QFileInfo::exists(work) && !QFileInfo::exists(QDir(out).filePath("summary.json")));  // no song, not even offline
    }
    // connect: --local no and a missing key file, so that a passed check could not reach anything either.
    const QStringList c{"--mock", "yes", "--local", "no", "--key-file", path("no-such-key-file.txt"), "--consent", "denied"};
    QCOMPARE(run("connect", c + QStringList{"--out", path("denied-conn")}), 3);
    QCOMPARE(refusal(path("denied-conn"), "code"), QString("consent.denied"));
    QVERIFY(!QFileInfo::exists(QDir(path("denied-conn")).filePath("result.json")));
    // Without Claude the answer does not concern it: the command goes on (and here has nothing to do).
    QCOMPARE(run("connect", c + QStringList{"--claude", "no", "--out", path("denied-conn-local")}), 0);
    QVERIFY(QFileInfo::exists(QDir(path("denied-conn-local")).filePath("result.json")));
    QVERIFY(spyZero());
}

void TestRealValidationAuthz::connectCountsAsClaude() {
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(1796428800000LL));
    const QString local = path("conn-local.json");
    {
        QFile f(local);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(record([](Json& j) {
            j["model"] = "qwen/qwen3.8-27b";
            Json c = Json::array();
            c.mutArray().push_back(Json("connect"));
            j["commands"] = c;
        }));
    }
    const QString newest = paidRecord("conn-newest.json", "connect", [](Json& j) { j["model"] = "newest-opus"; });
    const QStringList base{"--mock", "yes", "--local", "no", "--require-authorization", "yes", "--share", "engineering", "--key-ring-ledger",
                           path("conn-ring/keyring-ledger.json"), "--key-file", path("no-such-key-file.txt")};
    QCOMPARE(run("connect", base + QStringList{"--authorization", local, "--out", path("conn-a")}), 3);
    QCOMPARE(refusal(path("conn-a"), "field"), QString("mode"));
    QCOMPARE(run("connect", base + QStringList{"--authorization", newest, "--pin-model", "claude-opus-5-5", "--out", path("conn-b")}), 3);
    QCOMPARE(refusal(path("conn-b"), "field"), QString("model"));
    // The fitting records pass the check; the command then refuses a key file beside a share (exit 2) before any contact.
    QCOMPARE(run("connect", base + QStringList{"--authorization", newest, "--out", path("conn-c")}), 2);
    QVERIFY(!QFileInfo::exists(QDir(path("conn-c")).filePath("authorization-refused.json")));
    QCOMPARE(run("connect", base + QStringList{"--authorization", paidRecord("conn-pin.json", "connect"), "--pin-model", "claude-opus-5-5", "--out", path("conn-d")}), 2);
    QVERIFY(!QFileInfo::exists(QDir(path("conn-d")).filePath("authorization-refused.json")));
    QVERIFY(spyZero());
    mgrv::testing::setAuthorizationClock(std::nullopt);
}

void TestRealValidationAuthz::unreadOptionsCannotSwitchTheCheckOff() {
    // Were an option accepted, no provider could be asked either: resume and resolve stop without --db, the others run with
    // stand-ins. The local address leads to a server of this test that counts who connects.
    CountingServer server;
    QVERIFY(server.start());
    const QString url = server.url();
    const std::vector<std::pair<const char*, QStringList>> rows = {
        {"production", {"--provider", "claude"}}, {"production", {"--provider", "local"}},      {"production", {"--model", "claude-opus-5-5"}},
        {"production", {"--variant", "offline"}}, {"resume", {"--dry-run", "yes"}},             {"resume", {"--variant", "offline"}},
        {"resume", {"--mock", "yes"}},            {"resume", {"--experiment", "x"}},            {"resolve", {"--dry-run", "yes"}},
        {"resolve", {"--variant", "offline"}},    {"resolve", {"--mock", "yes"}},               {"resolve", {"--retry", "yes"}},
        {"connect", {"--dry-run", "yes"}},        {"connect", {"--variant", "offline"}},        {"connect", {"--provider", "local"}},
        {"connect", {"--model", "claude-opus-5-5"}}, {"bench", {"--variant", "offline"}},       {"aisong", {"--variant", "offline"}},
        {"fullsong", {"--retry", "yes"}},         {"spend-total", {"--dry-run", "yes"}},        {"spend-total", {"--share", "research"}}};
    int i = 0;
    for (const auto& [cmd, option] : rows) {
        const QString out = path(QString("unread-%1").arg(++i)), name = QString(cmd) + " " + option.join(' ');
        QVERIFY2(!mgrv::optionNamesFor(cmd).count(option[0].mid(2).toStdString()), qPrintable(name));
        QStringList args{"--out", out};
        if (mgrv::optionNamesFor(cmd).count("mock")) args << "--mock" << "yes";
        if (mgrv::optionNamesFor(cmd).count("local-url")) args << "--local-url" << url;
        if (QString(cmd) == "connect") args << "--claude" << "no";
        if (QString(cmd) == "spend-total") args << "--key-ring-ledger" << path("unread-ledger.json");
        const int code = run(cmd, args + option);
        QVERIFY2(code == 2, qPrintable(name));
        QVERIFY2(spyZero() && server.connections() == 0 && !QFileInfo::exists(out), qPrintable(name));
    }
    // The commands that read them keep them.
    for (const char* cmd : {"fullsong", "bench", "aisong", "production"}) QVERIFY2(mgrv::optionNamesFor(cmd).count("dry-run"), cmd);
    QVERIFY(mgrv::optionNamesFor("fullsong").count("variant"));
    // A misspelled provider is not a local one.
    for (const char* cmd : {"fullsong", "bench", "aisong", "resume"}) {
        const QString out = path(QString("typo-%1").arg(cmd));
        QVERIFY2(run(cmd, QStringList{"--provider", "Claude", "--out", out} + (QString(cmd) == "resume" ? QStringList{} : QStringList{"--mock", "yes"})) == 2, cmd);
        QVERIFY2(spyZero(), cmd);
    }
}

void TestRealValidationAuthz::sharedOptionsPerCommand() {
    // The whole table of the names that more than one command takes. A name joins a command here only with the code that reads it.
    const std::set<std::string> approval = {"allowance-usd", "authorization", "backend", "budget-profile", "cap", "consent", "out", "preflight",
                                            "require-authorization", "share", "spend-file", "spend-records"};
    const std::set<std::string> mock = {"key-ring-ledger", "mock", "now-utc", "vault-prefix"}, model = {"model", "provider"},
                                song = {"dry-run", "experiment", "songs-root"}, variant = {"variant"};
    auto join = [](const std::vector<std::set<std::string>>& groups) {
        std::set<std::string> all;
        for (const auto& g : groups) all.insert(g.begin(), g.end());
        return all;
    };
    const std::set<std::string> shared = join({approval, mock, model, song, variant});
    const std::vector<std::pair<const char*, std::set<std::string>>> expected = {
        {"resume", join({approval, model})},
        {"resolve", join({approval, model})},
        {"connect", join({approval, mock})},
        {"bench", join({approval, mock, model, song})},
        {"aisong", join({approval, mock, model, song})},
        {"fullsong", join({approval, mock, model, song, variant})},
        {"production", join({approval, mock, song})},
        {"spend-total", {"key-ring-ledger", "mock", "out", "spend-file"}},
        {"gen-census", {"model", "out"}},
        {"gen-replay", {"out"}},
        {"fullsong-summary", {"out", "songs-root"}},
        {"dry-compare", {"out"}}};
    for (const auto& [cmd, want] : expected) {
        std::set<std::string> have;
        for (const auto& n : mgrv::optionNamesFor(cmd))
            if (shared.count(n)) have.insert(n);
        std::string text(cmd);
        for (const auto& n : have) text += " " + n;
        QVERIFY2(have == want, text.c_str());
    }
    QVERIFY(!mgrv::optionNames().count("retry"));  // no command acts on it
}

void TestRealValidationAuthz::theBarrierStopsARunWithoutStandIns() {
    // A fitting invented record for the local model, no stand-ins, and the counting server as the model server: every check lets
    // it pass, and it still ends before anything is opened. Without the barrier it would reach the counting server.
    CountingServer server;
    QVERIFY(server.start());
    const QString file = path("barrier-local.json"), out = path("barrier"), work = path("barrier-work");
    {
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(record([](Json& j) {
            j["model"] = "qwen/qwen3.8-27b";
            Json c = Json::array();
            c.mutArray().push_back(Json("aisong"));
            j["commands"] = c;
        }));
    }
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(1796428800000LL));
    const int before = mgrv::testing::realRunsStopped(), reads = keys_->reads;
    const int code = run("aisong", {"--provider", "local", "--local-url", server.url(), "--authorization", file, "--out", out, "--work", work});
    mgrv::testing::setAuthorizationClock(std::nullopt);
    QCOMPARE(code, mgrv::testing::kStoppedAtBarrier);
    QCOMPARE(mgrv::testing::realRunsStopped(), before + 1);
    ++barrierRuns_;
    QVERIFY(spyZero() && keys_->reads == reads && server.connections() == 0);
    QVERIFY(!QFileInfo::exists(out) && !QFileInfo::exists(work));
}

void TestRealValidationAuthz::mockOnlyOptionsNeedMock() {
    // Passed over by a real run, they would mislead: a clock, a test vault, a ledger that is not the one charged.
    const std::vector<QStringList> options = {{"--now-utc", "2026-12-12T12:00:00.000Z"}, {"--vault-prefix", "MidiGenesis/test/x/"}, {"--key-ring-ledger", path("m-ledger.json")}};
    int i = 0;
    for (const char* cmd : {"fullsong", "bench", "aisong", "production", "connect"})
        for (const auto& o : options) {
            const QString out = path(QString("mock-only-%1").arg(++i));
            QVERIFY2(run(cmd, QStringList{"--out", out} + o) == 2, qPrintable(QString(cmd) + " " + o[0]));
            QVERIFY2(spyZero() && !QFileInfo::exists(out), qPrintable(QString(cmd) + " " + o[0]));
        }
}

void TestRealValidationAuthz::resolveAsksByItsChoice() {
    // resolve sends nothing itself: "retry", its default, lets the request be sent again and needs the record; "abandon" does not.
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(1796428800000LL));
    int i = 0;
    for (const QStringList& more : {QStringList{}, QStringList{"--choice", "retry"}}) {
        const QString out = path(QString("resolve-ask-%1").arg(++i));
        QCOMPARE(run("resolve", QStringList{"--provider", "claude", "--out", out} + more), 3);
        QCOMPARE(refusal(out, "code"), QString("auth.missing"));
    }
    // A paid record for another command does not fit.
    const QString other = path("resolve-ask-other");
    QCOMPARE(run("resolve", {"--provider", "claude", "--share", "engineering", "--authorization", paidRecord("resolve-other.json", "aisong"), "--out", other}), 3);
    QCOMPARE(refusal(other, "field"), QString("command"));
    // Giving up passes without a record, also after a "no" for the cloud; here it stops at the missing --db (exit 2).
    for (const QStringList& more : {QStringList{}, QStringList{"--consent", "denied"}}) {
        const QString out = path(QString("resolve-ask-%1").arg(++i));
        QCOMPARE(run("resolve", QStringList{"--provider", "claude", "--choice", "abandon", "--out", out} + more), 2);
        QVERIFY(!QFileInfo::exists(out));
    }
    // An expired record left on the command line does not block giving up either.
    const QString old = paidRecord("resolve-old.json", "resolve", [](Json& j) { j["not_after_utc"] = "2026-12-02T00:00:00Z"; });
    QCOMPARE(run("resolve", {"--provider", "claude", "--choice", "abandon", "--authorization", old, "--out", path("resolve-ask-old")}), 2);
    QVERIFY(!QFileInfo::exists(path("resolve-ask-old")));
    // production takes both options or neither, and only the two words, before any lane.
    for (const QStringList& bad : {QStringList{"--resolve", "held-1", "--choice", "giveup"}, QStringList{"--resolve", "held-1"}, QStringList{"--choice", "abandon"}}) {
        const QString out = path(QString("resolve-ask-%1").arg(++i));
        QCOMPARE(run("production", QStringList{"--mock", "yes", "--out", out, "--work", out + "-work"} + bad), 2);
        QVERIFY(!QFileInfo::exists(out) && !QFileInfo::exists(out + "-work"));
    }
    // Another word is not taken for "retry".
    QCOMPARE(run("resolve", {"--provider", "claude", "--choice", "giveup", "--out", path("resolve-ask-word")}), 2);
    QVERIFY(!QFileInfo::exists(path("resolve-ask-word")));
    QVERIFY(spyZero());
    mgrv::testing::setAuthorizationClock(std::nullopt);
}

void TestRealValidationAuthz::everyCommandAsksAndNoDryRunSends() {
    // Every command that can send, once per provider: without an approval it stops, and its dry run sends nothing. Stand-ins
    // everywhere; where a command takes a local address, it leads to a server of this test, on this computer only, that
    // counts who connects.
    CountingServer server;
    QVERIFY(server.start());
    const QString url = server.url(), repo = mockRepo();
    QVERIFY(!repo.isEmpty());
    struct Row { const char* cmd; QStringList args; };
    const std::vector<Row> rows = {
        {"fullsong", {"--provider", "claude", "--variant", "plan_only"}},
        {"fullsong", {"--provider", "claude", "--variant", "tool_use", "--repairs", "0", "--critique", "0"}},  // below the cap
        {"fullsong", {"--provider", "claude", "--variant", "plan_feedback", "--repairs", "0", "--critique", "0"}},
        {"fullsong", {"--provider", "local", "--variant", "plan_only"}},
        {"fullsong", {"--provider", "local", "--variant", "tool_use"}},
        {"fullsong", {"--provider", "local", "--variant", "plan_feedback"}},
        {"bench", {"--provider", "claude", "--arms", "claude-direct-mgl", "--repo", repo}},
        {"bench", {"--provider", "local", "--arms", "local-llm", "--repo", repo}},
        {"aisong", {"--provider", "claude", "--brief-id", "P002", "--repo", repo}},
        {"aisong", {"--provider", "local", "--brief-id", "P002", "--repo", repo}},
        {"production", {}},
        {"connect", {"--claude", "yes"}},
        {"connect", {"--claude", "no"}},
        {"resume", {"--provider", "claude"}},
        {"resume", {"--provider", "local"}},
        {"resolve", {"--provider", "claude"}},
        {"resolve", {"--provider", "local"}}};
    int i = 0, dryRuns = 0;
    for (const auto& r : rows) {
        const std::set<std::string> takes = mgrv::optionNamesFor(r.cmd);
        const QString name = QString(r.cmd) + " " + r.args.join(' ');
        QStringList base = r.args;
        if (takes.count("mock")) base << "--mock" << "yes";  // resume and resolve have none; they get no --db
        if (takes.count("local-url")) base << "--local-url" << url;
        if (takes.count("windows")) base << "--windows" << "first-window-per-track";
        auto nothingSent = [&](const QString& out) {
            return spyZero() && server.connections() == 0 && !QFileInfo::exists(QDir(out).filePath("wire.jsonl"));
        };
        const QString out = path(QString("every-%1").arg(++i));
        QStringList ask = base + QStringList{"--require-authorization", "yes", "--out", out};
        if (takes.count("work")) ask << "--work" << out + "-work";
        QVERIFY2(run(r.cmd, ask) == 3, qPrintable(name));
        QVERIFY2(refusal(out, "code") == "auth.missing", qPrintable(name));
        QVERIFY2(nothingSent(out), qPrintable(name));
        if (!takes.count("dry-run")) continue;
        const QString dry = out + "-dry";
        QStringList plan = base + QStringList{"--dry-run", "yes", "--out", dry, "--spend-file", dry + "-spend.jsonl"};
        if (takes.count("work")) plan << "--work" << dry + "-work";
        QVERIFY2(run(r.cmd, plan) == 0, qPrintable(name + " (dry run)"));
        QVERIFY2(nothingSent(dry) && !QFileInfo::exists(dry + "-spend.jsonl"), qPrintable(name + " (dry run)"));
        ++dryRuns;
    }
    const int counted = server.connections();
    // The counter works: a run that may ask the local address does reach it.
    run("connect", {"--mock", "yes", "--claude", "no", "--local-url", url, "--out", path("every-control")});
    const int reached = server.connections();
    std::printf("control: %d connections when asking is allowed\n", reached);
    QVERIFY(reached > 0);
    std::printf("every command: %d of %d rows without an approval, %d dry runs, %d connections\n", i, int(rows.size()), dryRuns, counted);
    QCOMPARE(i, int(rows.size()));
    QCOMPARE(dryRuns, 11);
}

void TestRealValidationAuthz::theCountingKeyStoreIsTheOneThatIsRead() {
    // The counter works: "--preflight yes" looks for the key of the invented key ring, in the store of this test. With
    // "Yes" the same command line is refused and nothing is looked for.
    ai::KeyRingLedger l;
    QVERIFY(ai::addKey(l, "k1", 200'000'000).ok());
    for (auto& k : l.keys) k.terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-01T00:00:00.000Z"};
    const QString ledger = path("count-ring/keyring-ledger.json");
    QVERIFY(QDir().mkpath(path("count-ring")) && ai::saveKeyRingLedger(ledger.toStdString(), l).ok());
    for (const char* cmd : {"fullsong", "bench", "aisong", "production", "connect"}) {
        auto probe = [&](const char* word) {
            QStringList args{"--preflight", word, "--mock", "yes", "--share", "research", "--key-ring-ledger", ledger, "--vault-prefix",
                             "MidiGenesis/test/mg-4538/", "--now-utc", "2026-12-08T00:00:00.000Z", "--out", path(QString("count-") + cmd)};
            if (QString(cmd) == "connect") args << "--local" << "no";  // else it asks 127.0.0.1:1234 for its model list
            return run(cmd, args);
        };
        int before = keys_->reads;
        QVERIFY2(probe("Yes") == 2 && keys_->reads == before, cmd);
        QVERIFY2(probe("yes") == 3, cmd);  // no key is there
        QVERIFY2(keys_->reads > before && spyZero(), cmd);
    }
}

void TestRealValidationAuthz::switchesTakeYesOrNoOnly_data() {
    QTest::addColumn<QString>("cmd");
    QTest::addColumn<QString>("option");
    for (const char* cmd : {"resume", "production", "bench", "aisong", "connect", "fullsong", "resolve"})
        for (const char* option : {"dry-run", "mock", "preflight", "variant", "require-authorization", "claude", "local", "consent",
                                   "finish-offline", "album", "ack", "billable", "a4", "acknowledge-duplicate-charge"})
            QTest::newRow(qPrintable(QString("%1 --%2").arg(cmd, option))) << QString(cmd) << QString(option);
}

void TestRealValidationAuthz::switchesTakeYesOrNoOnly() {
    // "--preflight Yes" was read as "no". Only the exact word counts; every other spelling, and an option the command does not
    // have, is refused. Stand-ins where the command has them; no row has an approval, so none could send.
    QFETCH(QString, cmd);
    QFETCH(QString, option);
    CountingServer server;
    QVERIFY(server.start());
    const std::set<std::string> takes = mgrv::optionNamesFor(cmd.toStdString());
    const bool has = takes.count(option.toStdString()) != 0;
    static const std::map<QString, QStringList> kGood = {{"variant", {"offline"}}, {"consent", {"granted", "denied"}}, {"album", {"auto", "no"}},
                                                         {"ack", {"yes", "no"}},   {"billable", {"yes", "no"}},       {"a4", {"yes", "no"}},
                                                         {"acknowledge-duplicate-charge", {"yes", "no"}}};
    const auto own = kGood.find(option);
    const QStringList good = own == kGood.end() ? QStringList{"yes"} : own->second;
    QStringList words{"yes", "Yes", "YES", "true", "1", "", "maybe"};
    if (own != kGood.end())
        for (const QString& g : good) words << g << g.toUpper() << g.left(1).toUpper() + g.mid(1);
    if (option == "finish-offline") words << "no";
    words.removeDuplicates();
    int n = 0;
    for (const QString& word : words) {
        const QString out = path(QString("switch-%1-%2-%3").arg(cmd, option).arg(++n)), name = QString("%1 --%2 '%3'").arg(cmd, option, word);
        QStringList args{"--out", out, "--" + option, word};
        if (takes.count("mock") && option != "mock") args << "--mock" << "yes";
        if (option != "require-authorization") args << "--require-authorization" << "yes";
        if (takes.count("local-url")) args << "--local-url" << server.url();
        if (option == "consent" && takes.count("provider")) args << "--provider" << "claude";  // a local run ignores the answer
        // The exact word: the run goes on to the approval, which is missing (3). resume and resolve have no stand-ins; there too
        // "--preflight yes" needs an approval, since it reads the real key (MG-5239).
        const int want = has && good.contains(word) ? 3 : 2;
        if (takes.count("key-file")) args << "--key-file" << path("no-such-key-file.txt");
        const int reads = keys_->reads, files = mgrv::testing::keyFilesOpened();
        QVERIFY2(run(cmd, args) == want, qPrintable(name));
        QVERIFY2(keys_->reads == reads && mgrv::testing::keyFilesOpened() == files, qPrintable(name + ": a key was read"));
        QVERIFY2(spyZero() && server.connections() == 0, qPrintable(name));
        if (want == 2) QVERIFY2(!QFileInfo::exists(out), qPrintable(name));
        if (option == "consent" && want == 3) QCOMPARE(refusal(out, "code"), QString(word == "denied" ? "consent.denied" : "auth.missing"));
    }
}

void TestRealValidationAuthz::aNumberThatCannotBeReadIsRefused() {
    // "--prompts 1O" (a letter) meant all prompts, "--max-calls x" 32 calls, "--budget x" 3 USD.
    const std::vector<std::pair<const char*, QStringList>> options = {
        {"resume", {"max-tokens", "timeout", "max-iterations", "kill-send", "kill-ms", "kill-tool"}},
        {"bench", {"prompts", "repairs", "max-tokens", "tool-iterations", "critique-budget", "timeout", "seeds"}},
        {"aisong", {"max-calls", "max-tokens", "plan-max-tokens", "timeout", "duration"}},
        {"production", {"budget", "duration", "seeds", "timeout", "local-timeout", "mock-claude-limit-usd"}}};
    int n = 0;
    for (const auto& [cmd, names] : options)
        for (const QString& option : names) {
            QVERIFY2(mgrv::optionNamesFor(cmd).count(option.toStdString()), qPrintable(option));
            for (const char* word : {"1O", "x", "", "-1", "nan", "1,x"}) {
                const QString out = path(QString("number-%1").arg(++n)), name = QString("%1 --%2 '%3'").arg(cmd, option, word);
                QStringList args{"--out", out, "--require-authorization", "yes", "--" + option, word};
                if (mgrv::optionNamesFor(cmd).count("mock")) args << "--mock" << "yes";
                const int reads = keys_->reads;
                QVERIFY2(run(cmd, args) == 2, qPrintable(name));
                QVERIFY2(spyZero() && keys_->reads == reads && !QFileInfo::exists(out), qPrintable(name));
            }
        }
    // Good values still reach the approval, which is missing here.
    QCOMPARE(run("bench", {"--mock", "yes", "--require-authorization", "yes", "--prompts", "1", "--seeds", "7,8", "--out", path("number-ok-b")}), 3);
    QCOMPARE(run("production", {"--mock", "yes", "--require-authorization", "yes", "--budget", "0.5", "--seeds", "2", "--out", path("number-ok-p")}), 3);
}

void TestRealValidationAuthz::aMissingValueNeverHidesTheNextOption() {
    // An even count of words: "--preflight" would be the value of --target, and the safe option would be gone.
    // Stand-ins, so that this test does not rest on the approval check alone.
    for (const char* safe : {"--preflight", "--dry-run", "--consent", "--cap", "--variant"}) {  // --variant: an option of fullsong
        const QString out = path("swallow");
        QVERIFY2(run("bench", {"--out", out, "--mock", "yes", "--require-authorization", "yes", "--target", safe}) == 2, safe);
        QVERIFY2(spyZero() && !QFileInfo::exists(out), safe);
    }
    // resume has no practice run at all: "--target --dry-run" is refused as a missing value, not as a missing approval (3).
    for (const char* safe : {"--dry-run", "--mock"}) QVERIFY2(run("resume", {"--target", safe}) == 2 && spyZero(), safe);
    // A value that starts with dashes and is no option of any command is still a value.
    QCOMPARE(run("bench", {"--out", path("dashes"), "--require-authorization", "yes", "--mock", "yes", "--target", "--my-label"}), 3);
}

namespace {
QByteArray bytesOf(const QString& file) {
    QFile f(file);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("(no file)");
}
bool putBytes(const QString& file, const QByteArray& bytes) {
    (void)QDir().mkpath(QFileInfo(file).absolutePath());
    QFile f(file);
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
}
}  // namespace

void TestRealValidationAuthz::aSecondSongNeverDeletesTheFirst() {
    // aisong removed the aisong.sqlite in --work at every start, whoever had made it. Stand-ins only.
    const QString work = path("song-work"), project = work + "/aisong.sqlite", cp = path("song-cp.jsonl");
    int n = 0;
    auto song = [&](const QStringList& more) {
        return run("aisong", QStringList{"--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes", "--work", work, "--out",
                                         path(QString("song-out-%1").arg(++n))} + more);
    };
    QCOMPARE(song({"--checkpoint", cp}), 0);
    const QByteArray first = bytesOf(project);
    QVERIFY(first.size() > 100);
    const QString other = path("song-other-cp.jsonl"), gone = path("song-gone-cp.jsonl");
    QVERIFY(putBytes(other, bytesOf(cp)));
    for (const QStringList& more : {QStringList{}, QStringList{"--checkpoint", other}, QStringList{"--checkpoint", gone},
                                    QStringList{"--checkpoint", cp, "--seed", "9"}, QStringList{"--checkpoint", cp, "--brief", "Another song"}}) {
        QVERIFY2(song(more) == 2, qPrintable(more.isEmpty() ? QString("no checkpoint") : more.join(' ')));
        QVERIFY(spyZero());
        QVERIFY(bytesOf(project) == first);
        QVERIFY(!QFileInfo::exists(path(QString("song-out-%1").arg(n))));
    }
    // A folder of an older program has no mark: nobody knows whose project it is.
    const QByteArray mark = bytesOf(work + "/aisong.run-mark.json");
    QVERIFY(QFile::remove(work + "/aisong.run-mark.json"));
    QCOMPARE(song({"--checkpoint", cp}), 2);
    QVERIFY(bytesOf(project) == first);
    // The run's own checkpoint continues it: every answer is replayed, none is asked again.
    QVERIFY(putBytes(work + "/aisong.run-mark.json", mark));
    QCOMPARE(song({"--checkpoint", cp}), 0);
    const Json again = readJson(path(QString("song-out-%1/result.json").arg(n)));
    QCOMPARE(again["mock_adapter_calls"].asInt(), std::int64_t(0));
    // The result names the record of this run (none here), never an approval of an earlier day.
    QCOMPARE(QString::fromStdString(again["approval"].asString()), QString("none: this run was started without an approval record"));
}

void TestRealValidationAuthz::practiceAndRealRunsNeverShareAFolder() {
    // Invented answers must never get into a paid song, nor be served as real ones. A folder without a practice mark is a real one.
    struct Case {
        const char* cmd;
        QString file;          // what the earlier run left
        QByteArray real, practice;
        QStringList args;
        QByteArray mark = {};  // study.run-mark.json beside it, when the earlier run left one
    };
    const QByteArray sent = R"({"event":"dispatch","key":"single#1","utc":"2026-12-02T00:00:00Z"})";
    const QByteArray practiceLine = R"({"event":"practice_run","utc":"2026-12-02T00:00:00Z"})";
    const std::vector<Case> cases = {
        {"aisong", "cp.jsonl", sent, practiceLine + "\n" + sent, {"--checkpoint", "@/cp.jsonl", "--work", "@/new-work"}},
        {"bench", "cp.jsonl", sent, practiceLine + "\n" + sent, {"--checkpoint", "@/cp.jsonl"}},
        {"bench", "run/cells.jsonl", R"({"arm":"x"})", R"({"arm":"x","mock":true})", {}},
        {"production", "work/production.json", R"({"campaign":"c"})", R"({"campaign":"c","mock":true})", {"--work", "@/work"}},
        {"production", "work/production.json", R"({"campaign":"c"})", R"({"campaign":"c","mock":true})",
         {"--work", "@/work", "--resolve", "req-1", "--choice", "retry"}},
        {"production", "work/production.json", R"({"campaign":"c"})", R"({"campaign":"c","mock":true})",
         {"--work", "@/work", "--resolve", "req-1", "--choice", "abandon"}},
        {"production", "work/song.sqlite", "a real campaign", {}, {"--work", "@/work"}},
        {"fullsong", "work/study.sqlite", "a real study", {}, {"--work", "@/work"}},
        {"fullsong", "work/study.sqlite", "a real study", {}, {"--work", "@/work"}, R"({"schema":"mg.real.run_mark/1","mock":false})"},
    };
    int n = 0;
    for (const Case& c : cases)
        for (const bool mock : {true, false}) {
            const QByteArray left = mock ? c.real : c.practice;
            if (left.isEmpty()) continue;
            const QString root = path(QString("mix-%1").arg(++n)), out = root + "/run", file = root + "/" + c.file;
            QVERIFY(putBytes(file, left));
            if (!c.mark.isEmpty()) QVERIFY(putBytes(root + "/work/study.run-mark.json", c.mark));
            const bool outThere = QFileInfo::exists(out);
            QStringList args{"--out", out};
            for (QString arg : c.args) args << arg.replace("@", root);
            if (mock) args << "--mock" << "yes";
            const QString name = QString("%1 %2 %3").arg(c.cmd, c.file, mock ? "practice on real" : "real on practice");
            const int reads = keys_->reads;
            QVERIFY2(run(c.cmd, args) == 2, qPrintable(name));  // without the check: 3 (no approval) or a run
            QVERIFY2(spyZero() && keys_->reads == reads, qPrintable(name));
            QVERIFY2(bytesOf(file) == left && QFileInfo::exists(out) == outThere, qPrintable(name));
        }
}

void TestRealValidationAuthz::everyCommandOfTheProgramIsKnownHere() {
    // A command that is added to the program must be added here too: to those that ask (and to the rows of
    // everyCommandAsksAndNoDryRunSends) or to those that contact nobody.
    const std::set<QString> asks = {"resume", "resolve", "fullsong", "bench", "connect", "aisong", "production"},
                            nobody = {"spend-total", "gen-census", "gen-replay", "fullsong-summary", "dry-compare"}, special = {"--help", "tool-bridge"};
    QFile f(QStringLiteral(MG_RV_SOURCE));
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QString src = QString::fromUtf8(f.readAll()).remove(QLatin1Char('\r'));
    const qsizetype at = src.indexOf(QStringLiteral("\nint run(const QStringList& args) {")), end = src.indexOf(QStringLiteral("\n}\n"), at);
    QVERIFY(at >= 0 && end > at);
    const QString body = src.mid(at, end - at);
    QVERIFY(body.indexOf(QStringLiteral("a.v.count(name) && !words.contains")) > 0);
    // The switches are checked before anything of the command runs: no key, file or provider is touched for a wrong word.
    const qsizetype check = body.indexOf(QStringLiteral("strictYesNo(a, k, false)")), variant = body.indexOf(QStringLiteral("a.v.count(\"variant\")"));
    QVERIFY(check >= 0 && variant > check);
    for (const char* first : {"cmdSpendTotal(", "parseBackend(", "paidCheckpointGate(", "authorizationGate(", "resolveShare("})
        QVERIFY2(body.indexOf(QLatin1String(first)) > variant, first);
    std::set<QString> found;
    const QRegularExpression re("\\b(?:cmd|command) == \"([^\"]+)\"");
    for (auto it = re.globalMatch(body); it.hasNext();) found.insert(it.next().captured(1));
    std::set<QString> known = asks;
    known.insert(nobody.begin(), nobody.end());
    known.insert(special.begin(), special.end());
    for (const auto& c : found) QVERIFY2(known.count(c), qPrintable("a command this test does not know: " + c));
    for (const auto& c : known) QVERIFY2(found.count(c), qPrintable("not in the program any more: " + c));
    for (const auto& c : asks) QVERIFY2(!mgrv::contactsNobody(c.toStdString()), qPrintable(c));
    for (const auto& c : nobody) QVERIFY2(mgrv::contactsNobody(c.toStdString()), qPrintable(c));
    QVERIFY(!mgrv::contactsNobody("a-new-command"));  // unknown means: ask
}

namespace {
// MG-5239: the options that a person can take for "this sends nothing" or "this costs nothing", each with the value that says so.
// "--resolve ID --choice abandon" gives up a held request of production; resolve has --choice alone.
struct SafeLooking {
    std::set<std::string> names;
    QStringList words;
};
const std::vector<SafeLooking>& safeLooking() {
    static const std::vector<SafeLooking> k = {
        {{"dry-run"}, {"--dry-run", "yes"}},
        {{"preflight"}, {"--preflight", "yes"}},
        {{"consent"}, {"--consent", "denied"}},
        {{"variant"}, {"--variant", "offline"}},
        {{"provider"}, {"--provider", "local"}},
        {{"claude", "local"}, {"--claude", "no", "--local", "no"}},
        {{"choice"}, {"--choice", "abandon"}},
        {{"resolve", "choice"}, {"--resolve", "held-1", "--choice", "abandon"}},
        {{"finish-offline"}, {"--finish-offline", "yes"}},
        {{"require-authorization"}, {"--require-authorization", "no"}},
        {{"billable"}, {"--billable", "no"}},
        {{"acknowledge-duplicate-charge"}, {"--acknowledge-duplicate-charge", "no"}},
        {{"cap"}, {"--cap", "0"}},
        {{"allowance-usd"}, {"--allowance-usd", "0"}},
        {{"budget"}, {"--budget", "0"}}};
    return k;
}
}  // namespace

void TestRealValidationAuthz::noSafeLookingOptionReachesAKey_data() {
    QTest::addColumn<QString>("cmd");
    QTest::addColumn<QStringList>("own");  // what the command needs, so that it gets as far as it can
    QTest::newRow("resume") << "resume" << QStringList{};
    QTest::newRow("resolve") << "resolve" << QStringList{};
    QTest::newRow("connect") << "connect" << QStringList{};
    QTest::newRow("fullsong") << "fullsong" << QStringList{"--windows", "first-window-per-track", "--song-cap-usd", "1.00"};
    QTest::newRow("bench") << "bench" << QStringList{"--arms", "claude-direct-mgl"};
    QTest::newRow("aisong") << "aisong" << QStringList{"--brief-id", "P002"};
    QTest::newRow("production") << "production" << QStringList{};
}

void TestRealValidationAuthz::noSafeLookingOptionReachesAKey() {
    // Every safe-looking option of the command, alone and in pairs, with and without a share; no record and NO stand-ins. A key can
    // only be reached through the key store or a key file, and both count here. The safety stop of this program (99) must not be
    // what ends a run: it would hide a way to a key that a person still has.
    QFETCH(QString, cmd);
    QFETCH(QStringList, own);
    CountingServer server;
    QVERIFY(server.start());
    const std::set<std::string> takes = mgrv::optionNamesFor(cmd.toStdString());
    const QString keyFile = path("invented-key-file.txt");
    {
        QFile f(keyFile);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("nobody@example.invalid invented-text-not-a-key\n") > 0);
    }
    std::vector<SafeLooking> mine{{{}, {}}};  // the first one: no safe-looking option at all
    for (const SafeLooking& s : safeLooking())
        if (std::all_of(s.names.begin(), s.names.end(), [&](const std::string& n) { return takes.count(n) != 0; }) &&
            !(cmd == "production" && s.names == std::set<std::string>{"choice"}))  // there it goes with --resolve only
            mine.push_back(s);
    int runs = 0, checks = 0;
    for (std::size_t i = 0; i < mine.size(); ++i)
        for (std::size_t j = i == 0 ? 0 : i; j < mine.size(); ++j) {  // i == j: one option alone
            if (i == 0 && j != 0) continue;
            QStringList words = mine[i].words;
            if (j != i) {
                const auto& other = mine[j].names;
                if (std::any_of(other.begin(), other.end(), [&](const std::string& n) { return mine[i].names.count(n) != 0; })) continue;
                words += mine[j].words;
            }
            for (const bool share : {true, false}) {  // with a share first: that is the line that would get as far as a key
                const QString out = path(QString("safe-%1-%2").arg(cmd).arg(++runs)), name = cmd + " " + words.join(' ') + (share ? " (share)" : "");
                QStringList args = words + own + QStringList{"--out", out};
                if (takes.count("provider") && !words.contains("--provider")) args << "--provider" << "claude";
                if (takes.count("checkpoint")) args << "--checkpoint" << out + "-cp.jsonl";
                if (takes.count("work")) args << "--work" << out + "-work";
                if (takes.count("repo")) args << "--repo" << mockRepo();
                if (takes.count("local-url")) args << "--local-url" << server.url();
                if (takes.count("key-file")) args << "--key-file" << keyFile;
                if (share) args << "--share" << "research";
                const int reads = keys_->reads, files = mgrv::testing::keyFilesOpened(), stopped = mgrv::testing::realRunsStopped();
                const int code = run(cmd, args);
                QVERIFY2(keys_->reads == reads && mgrv::testing::keyFilesOpened() == files, qPrintable(name + ": a key was read"));
                QVERIFY2(spyZero() && server.connections() == 0, qPrintable(name + ": a request or a connection was made"));
                QVERIFY2(code != mgrv::testing::kStoppedAtBarrier && mgrv::testing::realRunsStopped() == stopped,
                         qPrintable(name + ": only the safety stop of this test ended it"));
                if (words.contains("--preflight")) {  // the key check reads the real key: always a record, whatever stands beside it
                    QVERIFY2(code == 3, qPrintable(QString("%1: exit %2").arg(name).arg(code)));
                    const QString why = refusal(out, "code");
                    QVERIFY2(why == "auth.missing" || (words.contains("denied") && why == "consent.denied"), qPrintable(name + ": " + why));
                    ++checks;
                }
                // Only what needs no key may end well without a record.
                if (code == 0)
                    QVERIFY2(words.contains("--dry-run") || words.contains("offline") || words.contains("abandon"), qPrintable(name + ": exit 0"));
                else
                    QVERIFY2(code == 2 || code == 3 || code == 4, qPrintable(QString("%1: exit %2").arg(name).arg(code)));
            }
        }
    std::printf("%s: %d command lines, %d of them with a key check, 0 keys read, 0 connections\n", qPrintable(cmd), runs, checks);
    QCOMPARE(checks, 2 * (int(mine.size()) - 1));  // alone and beside every other option, each with and without a share
    // Both counters count: the invented file is opened by a practice run without a share, and the server hears a caller.
    if (cmd == "aisong") {
        const int files = mgrv::testing::keyFilesOpened();
        run("aisong", {"--provider", "claude", "--mock", "yes", "--brief-id", "P002", "--repo", mockRepo(), "--key-file", keyFile, "--out",
                       path("safe-control"), "--work", path("safe-control-work")});
        QVERIFY(mgrv::testing::keyFilesOpened() > files);
        QTcpSocket caller;
        caller.connectToHost(QHostAddress::LocalHost, static_cast<quint16>(QUrl(server.url()).port()));
        QVERIFY(caller.waitForConnected(5000));
        QTRY_VERIFY(server.connections() > 0);
    }
}

void TestRealValidationAuthz::theCommandsThatContactNobodyReadNoKey() {
    const int reads = keys_->reads, files = mgrv::testing::keyFilesOpened(), stopped = mgrv::testing::realRunsStopped();
    for (const char* cmd : {"spend-total", "gen-census", "gen-replay", "fullsong-summary", "dry-compare", "tool-bridge", "--help"})
        for (const QStringList& more : {QStringList{}, QStringList{"--preflight", "yes"}, QStringList{"--dry-run", "yes"}, QStringList{"--help"}}) {
            const int code = run(cmd, more);
            const QString name = QString(cmd) + " " + more.join(' ');
            QVERIFY2(more.isEmpty() || code == 2, qPrintable(QString("%1: exit %2").arg(name).arg(code)));  // none of them has these options
            QVERIFY2(spyZero(), qPrintable(name));
        }
    for (const char* cmd : {"resume", "resolve", "fullsong", "bench", "connect", "aisong", "production"}) QVERIFY2(run(cmd, {"--help"}) == 2, cmd);
    QVERIFY(keys_->reads == reads && mgrv::testing::keyFilesOpened() == files && mgrv::testing::realRunsStopped() == stopped);
}

void TestRealValidationAuthz::everyOptionIsSortedHere() {
    // A new option makes this test fail until somebody has decided whether a person can take it for "sends nothing". If so, it goes
    // into safeLooking() above; if not, into this list.
    static const std::set<std::string> others = {
        "a4", "accept-on-check", "ack", "actor", "album", "arms", "attempt", "authorization", "backend", "brief", "brief-file", "brief-id", "brief-sha256",
        "budget-profile", "cell-time-cap", "cells", "check-draft", "check-draft-metric", "checkpoint", "claude-model", "cli-bridge-args", "cli-bridge-program",
        "cli-help", "cli-loop-program", "cli-loop-program-args", "cli-program", "cli-program-args", "cli-version", "comparison", "critique", "critique-budget",
        "db", "dry", "duration", "effort", "experiment", "guard-families", "guard-families-sha256", "hints", "issue-text-sha256", "keep-copy", "key-file",
        "key-ring-ledger", "kill-ms", "kill-send", "kill-tool", "label", "local-timeout", "local-url", "loop-turn-budget", "max-calls", "max-iterations",
        "max-tokens", "mock", "mock-claude-limit-usd", "mock-fail-window", "mock-script", "model", "no-think", "now-utc", "out", "pause-file", "pin-model",
        "plan-max-tokens", "prompts", "qwen-model", "reconcile-spend", "repair-turn-location", "repairs", "repo", "request-bytes", "rich-tools", "run", "seed",
        "seeds", "share", "song-cap-usd", "songs-root", "spend-file", "spend-records", "stop-at", "target", "timeout", "tool-iterations", "tool-result-bytes",
        "tool-subset", "tool-turns", "unstated-values", "usage-file", "usage-start", "vault-prefix", "windows", "work", "workers"};
    std::set<std::string> safe, all;
    for (const SafeLooking& s : safeLooking()) safe.insert(s.names.begin(), s.names.end());
    for (const char* cmd : {"resume", "resolve", "fullsong", "bench", "connect", "aisong", "production", "spend-total", "gen-census", "gen-replay", "fullsong-summary",
                            "dry-compare"})
        for (const std::string& n : mgrv::optionNamesFor(cmd)) all.insert(n);
    for (const auto& n : all) QVERIFY2(safe.count(n) + others.count(n) == 1, qPrintable("sort this option: --" + QString::fromStdString(n)));
    for (const auto& n : safe) QVERIFY2(all.count(n), qPrintable("not an option any more: --" + QString::fromStdString(n)));
    for (const auto& n : others) QVERIFY2(all.count(n), qPrintable("not an option any more: --" + QString::fromStdString(n)));
}

void TestRealValidationAuthz::withoutTheMoneyLockNoKeyIsRead() {
    // FR-021, SC-007: a fitting record and no stand-ins; the money lock can't be made. Each line ends with 3 and its reason before the
    // key ring, a key file or the key store. With a lock the same line gets further: to the safety stop of this program.
    using Lock = mgrv::testing::BrokenLock;
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(1796428800000LL));
    const auto back = qScopeGuard([] {
        mgrv::testing::setLockThatFails(Lock::None);
        mgrv::testing::setAuthorizationClock(std::nullopt);
    });
    CountingServer server;
    QVERIFY(server.start());
    int n = 0;
    QByteArray text;
    const auto go = [&](const QString& cmd, const QStringList& args, bool lock) {
        const QString printed = path(QString("lock-printed-%1.txt").arg(++n));
        mgrv::testing::setLockThatFails(lock ? Lock::None : Lock::Money);
        int code = -1;
        {
            const mgtest::PrintedText capture(printed.toStdString());
            code = run(cmd, args);
        }
        QFile f(printed);
        text = f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        return code;
    };
    const char* kNoLock = "the lock that keeps two paid runs apart could not be made on this computer; no key was read and nothing was sent";
    const auto newest = [](Json& j) { j["model"] = "newest-opus"; };
    struct Line {
        const char* cmd;
        QStringList args;
        std::function<void(Json&)> edit = {};
        int withLock = mgrv::testing::kStoppedAtBarrier;
    };
    const QStringList song{"--provider", "claude", "--brief-id", "P002", "--repo", mockRepo()};
    const std::vector<Line> lines = {
        {"fullsong", {"--provider", "claude", "--windows", "first-window-per-track", "--song-cap-usd", "1.00"}},
        {"bench", {"--provider", "claude", "--arms", "claude-direct-mgl", "--repo", mockRepo()}},
        {"aisong", song},
        {"production", {}},
        {"connect", {"--local", "no"}, newest},
        {"resume", {"--provider", "claude"}},
        {"resolve", {"--provider", "claude"}, {}, 2},  // it can't send, so it has no safety stop: here no key ring is known
        {"fullsong", {"--provider", "claude", "--preflight", "yes"}},
        {"aisong", song + QStringList{"--preflight", "yes", "--dry-run", "yes"}},
        {"connect", {"--claude", "no", "--local", "no", "--preflight", "yes"}, newest},
        {"production", {"--preflight", "yes", "--resolve", "held-1", "--choice", "abandon"}},
    };
    for (const Line& line : lines) {
        const std::set<std::string> takes = mgrv::optionNamesFor(line.cmd);
        const QString name = QString(line.cmd) + " " + line.args.join(' '), record = paidRecord(QString("lock-%1.json").arg(++n), line.cmd, line.edit);
        for (const bool lock : {false, true}) {
            const QString out = path(QString("lock-out-%1").arg(++n));
            QStringList args = line.args + QStringList{"--share", "engineering", "--authorization", record, "--out", out};
            if (takes.count("checkpoint")) args << "--checkpoint" << out + "-cp.jsonl";
            if (takes.count("work")) args << "--work" << out + "-work";
            if (takes.count("local-url")) args << "--local-url" << server.url();
            const int reads = keys_->reads, files = mgrv::testing::keyFilesOpened(), stopped = mgrv::testing::realRunsStopped();
            const int code = go(line.cmd, args, lock);
            const int atStop = mgrv::testing::realRunsStopped() - stopped;
            barrierRuns_ += atStop;
            QVERIFY2(keys_->reads == reads && mgrv::testing::keyFilesOpened() == files && spyZero() && server.connections() == 0, qPrintable(name));
            QVERIFY2(code == (lock ? line.withLock : 3), qPrintable(QString("%1, %2: exit %3 %4").arg(name, lock ? "lock" : "no lock").arg(code).arg(QString::fromUtf8(text))));
            QVERIFY2(atStop == (lock && line.withLock == mgrv::testing::kStoppedAtBarrier ? 1 : 0), qPrintable(name));
            QVERIFY2(text.contains("real.spend_lock") == !lock && text.contains(kNoLock) == !lock, qPrintable(name + ": " + QString::fromUtf8(text)));
        }
    }
    // A practice run that books like a paid one needs the lock too.
    const QString spend = path("lock-spend.jsonl");
    QCOMPARE(go("aisong", song + QStringList{"--mock", "yes", "--spend-file", spend, "--out", path("lock-mock"), "--work", path("lock-mock-work")}, false), 3);
    QVERIFY2(text.contains(kNoLock), text.constData());
    QVERIFY(spyZero() && !QFileInfo::exists(spend));
    // What may not use Claude goes on without it: a dry run, the offline variant, the local model and giving up.
    QCOMPARE(go("aisong", song + QStringList{"--mock", "yes", "--dry-run", "yes", "--out", path("lock-dry"), "--work", path("lock-dry-work")}, false), 0);
    QCOMPARE(go("fullsong", {"--provider", "claude", "--mock", "yes", "--variant", "offline", "--dry-run", "yes", "--out", path("lock-off")}, false), 0);
    QCOMPARE(go("aisong", {"--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes", "--out", path("lock-local"), "--work", path("lock-local-work")}, false), 0);
    QCOMPARE(go("resolve", {"--provider", "claude", "--choice", "abandon", "--out", path("lock-abandon")}, false), 2);  // as today: no --db
    QVERIFY2(!text.contains("real.spend_lock"), text.constData());
}

// MG-5229 AC-1, AC-2: the lock for one paid run at a time can't be had, as beside a live lane; the plan is printed all the same and no
// lock was asked for. A run that isn't dry still needs the lock.
void TestRealValidationAuthz::dryRunTakesNoLock() {
    for (const auto& [cmd, args] : dryRuns()) {
        const int asked = mgrv::testing::locksAskedFor();
        const Dry d = dryRun(cmd, args, QString("nolock-") + cmd, path("nolock-studio"));
        QVERIFY2(d.code == 0 && d.plan["verdict"].asString() == "accepted" && d.text.contains("verdict: accepted (what is already spent was not checked)"), qPrintable(QString("%1: exit %2 %3").arg(cmd).arg(d.code).arg(d.text)));
        QCOMPARE(mgrv::testing::locksAskedFor(), asked);
        QVERIFY(spyZero());
    }
    const QByteArray before = qgetenv("LOCALAPPDATA");
    const auto restore = qScopeGuard([&] {
        qputenv("MG_NO_LIVE_CALLS", "1");
        qputenv("LOCALAPPDATA", before);
        mgrv::testing::setLockThatFails(mgrv::testing::BrokenLock::None);
    });
    qputenv("LOCALAPPDATA", path("nolock-studio").toUtf8());
    qunsetenv("MG_NO_LIVE_CALLS");
    mgrv::testing::setLockThatFails(mgrv::testing::BrokenLock::KeyRingRun);
    const int asked = mgrv::testing::locksAskedFor();
    QCOMPARE(run("fullsong", {"--provider", "local", "--variant", "offline", "--share", "engineering", "--out", path("nolock-real")}), 3);
    QCOMPARE(mgrv::testing::locksAskedFor(), asked + 1);
}

// US1 scenario 3: with damaged live records the plan is the same as with none. No cost record file is written either.
void TestRealValidationAuthz::dryRunOpensNoLiveRecord() {
    const QString bad = path("damaged-studio"), records = bad + "/MidiGenesis/MidiGenesis Studio";
    QVERIFY(QDir().mkpath(records + "/r6-share-research.jsonl"));  // a folder in the place of another share's file
    for (const char* name : {"keyring-ledger.json", "r6-share-engineering.jsonl", "r6-opening-balance.jsonl", "dry-fake-ledger.jsonl", "budget-dry-fake-share-engineering.jsonl"}) {
        QFile f(QDir(records).filePath(name));
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("{\"damag") > 0);
    }
    const auto plain = [](Json j) {
        j["utc"] = "";
        return QString::fromStdString(j.dump());
    };
    for (const auto& [cmd, args] : dryRuns()) {
        const Dry none = dryRun(cmd, args, QString("rec-none-") + cmd, path("no-studio")), damaged = dryRun(cmd, args, QString("rec-bad-") + cmd, bad);
        QVERIFY2(none.code == 0 && damaged.code == 0, qPrintable(QString("%1: %2 %3 %4").arg(cmd).arg(none.code).arg(damaged.code).arg(damaged.text)));
        QCOMPARE(plain(damaged.plan), plain(none.plan));
    }
    QVERIFY(!QFileInfo::exists(path("no-studio")));
    const QString costs = path("rec-costs") + "/costs.jsonl";
    QCOMPARE(dryRun("fullsong", dryRuns().front().second + QStringList{"--spend-records", costs}, "rec-costs", bad).code, 0);
    QVERIFY(!QFileInfo::exists(costs));
    QCOMPARE(dryRun("fullsong", dryRuns().front().second + QStringList{"--spend-records", path("elsewhere.jsonl")}, "rec-costs-2", bad).code, 2);
}

// US2: the plan names what it didn't read, gives no amount as spent or left, and still refuses a run that alone is above a cap.
void TestRealValidationAuthz::dryRunSaysWhatItDidNotRead() {
    const QString note = "what is already spent was not read, a real run checks it before its first request";
    for (const auto& [cmd, args] : dryRuns()) {
        const bool production = QString(cmd) == "production";
        const Dry d = dryRun(cmd, args + QStringList{"--allowance-usd", "400"}, QString("say-") + cmd, path("say-studio"));
        QVERIFY2(d.code == 0 && d.text.contains(note), qPrintable(d.text));
        const Json& caps = production ? d.plan : d.plan["caps"];
        QCOMPARE(caps["recorded_amounts"].asString(), std::string("not_read"));
        QCOMPARE(QString::fromStdString(caps["note"].asString()), note + ", and whether the share is open and the keys belong to the budget profile");
        QCOMPARE(d.plan["limits"]["share_spent_usd"].asString(), std::string("not read"));
        const std::string written = d.plan.dump();
        for (const char* amount : {"committed_usd", "room_usd", "combined_used_usd", "combined_room_usd", "used_usd", "profile_used_usd", "remaining_usd"})
            QVERIFY2(written.find(std::string("\"") + amount + "\"") == std::string::npos, amount);
        QVERIFY2(!d.text.contains("committed") && !d.text.contains("remaining") && !d.text.contains("room "), qPrintable(d.text));

        const Dry over = dryRun(cmd, args + QStringList{"--cap", "0.000001"}, QString("say-over-") + cmd, path("say-studio"));
        QVERIFY2(over.code == 3 && over.plan["verdict"].asString() == "refused" && over.text.contains(" USD alone exceeds the "), qPrintable(over.text));
        const Dry little = dryRun(cmd, args + QStringList{"--allowance-usd", "0.000001"}, QString("say-little-") + cmd, path("say-studio"));
        QVERIFY2(little.code == 3 && little.text.contains("budget.over_allowance: "), qPrintable(little.text));

        // Without a profile: the fixed stop day has passed, which needs no record to know, and the note says nothing of a profile.
        const Dry fixed = dryRun(cmd, args, QString("say-fixed-") + cmd, path("say-studio"), false);
        QVERIFY2(fixed.code == 3 && fixed.text.contains("keyring.hard_stop: ") && fixed.text.contains(note) && !fixed.text.contains("budget profile"), qPrintable(fixed.text));
        if (QString(cmd) == "fullsong") QVERIFY(fixed.plan["caps"]["credit_gate"]["gate_usd"].asDouble() > 0);
        if (!production) continue;
        // What production takes from the money left is an upper limit here, in print and in the written plan.
        QVERIFY2(d.text.contains("run allowance at most ") && d.text.contains(" USD, stop line (80%) at most ") && d.text.contains(" USD; less when less is left in the share"), qPrintable(d.text));
        QCOMPARE(d.plan["allowance_note"].asString(), std::string("at most; less when less is left in the share"));
        QVERIFY(d.plan["album"]["included"].asBool());
        QVERIFY2(d.text.contains("included: fits under the stop line and the hard cap, if enough is left in the share"), qPrintable(d.text));
    }
}

// US2: a song cap above the share's cap is refused, and the reason names the share's cap, since what is left of it was not read.
void TestRealValidationAuthz::dryRunRefusesASongCapAboveTheShare() {
    const QStringList args = dryRuns().front().second + QStringList{"--variant", "plan_only", "--song-cap-usd"};
    const Dry equal = dryRun("fullsong", args + QStringList{"400"}, "songcap-equal", path("songcap-studio"));
    QVERIFY2(equal.code == 0 && equal.plan["verdict"].asString() == "accepted" && !equal.text.contains("budget.song_cap_over_room"), qPrintable(equal.text));
    const Dry above = dryRun("fullsong", args + QStringList{"400.000001"}, "songcap-above", path("songcap-studio"));
    QVERIFY2(above.code == 3 && above.plan["verdict"].asString() == "refused", qPrintable(above.text));
    QCOMPARE(above.plan["song_cap_usd"].asDouble(), 400.000001);
    QCOMPARE(int(above.plan["reasons"].asArray().size()), 1);
    QCOMPARE(QString::fromStdString(above.plan["reasons"].asArray()[0].asString()),
             QString("budget.song_cap_over_room: the song cap is above the share's cap of 400.000000 USD"));
    QVERIFY(spyZero());
    QVERIFY(!QFileInfo::exists(path("songcap-studio")));
}

// A folder that holds a run is refused before anything is written there. The plan of an earlier dry run is no run.
void TestRealValidationAuthz::dryRunLeavesTheRecordOfARunAlone() {
    for (const auto& [cmd, args] : dryRuns()) {
        for (const char* record : {"result.json", "summary.json", "wire.jsonl", "cells.jsonl", "preflight.json"}) {
            const QString name = QString("held-%1-%2").arg(cmd, record), file = path(name) + "/" + record;
            QVERIFY(QDir().mkpath(path(name)));
            const QByteArray bytes = R"({"schema":"a.run/1","committed_usd":1.5})";
            {
                QFile f(file);
                QVERIFY(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size());
            }
            const Dry d = dryRun(cmd, args, name, path("held-studio"));
            QVERIFY2(d.code == 2 && d.text.contains("real.out_holds_run: ") && d.text.contains(record), qPrintable(d.text));
            QFile f(file);
            QVERIFY(f.open(QIODevice::ReadOnly));
            QCOMPARE(f.readAll(), bytes);
            QCOMPARE(QDir(path(name)).entryList(QDir::Files).size(), 1);
        }
        const QString again = QString("again-") + cmd;
        QCOMPARE(dryRun(cmd, args, again, path("held-studio")).code, 0);
        QCOMPARE(dryRun(cmd, args, again, path("held-studio")).code, 0);
    }
}

// MG-5356: the same without a share and with practice answers, which had no check of their folder before.
void TestRealValidationAuthz::anyDryRunLeavesTheRecordOfARunAlone() {
    const QByteArray real = R"({"schema":"a.run/1","committed_usd":1.5})";
    int n = 0;
    for (const auto& [cmd, args] : dryRuns())
        for (const bool practice : {false, true})
            for (const char* record : {"result.json", "summary.json", "stages.json", "preflight.json", "cells.jsonl", "cli-cells.jsonl",
                                       "cli-usage.jsonl", "study.sqlite", "aisong.sqlite", "wire.jsonl", "wire-claude.jsonl", "wire-qwen.jsonl"}) {
                const QString name = QString("real-out-%1").arg(++n);
                QVERIFY(put(name, record, real));
                const auto before = filesOf(name);
                const Dry d = plainDryRun(cmd, args, name, practice);
                QVERIFY2(d.code == 2 && d.text.contains("real.out_holds_run: ") && d.text.contains(record), qPrintable(QString("%1 %2: %3").arg(cmd, record, d.text)));
                QCOMPARE(filesOf(name), before);
            }
    // A key check beside the dry run writes result.json: it is refused in a folder with any record, also one of practice.
    for (const auto& [cmd, args] : dryRuns())
        for (const char* mark : {"false", "true"})
            for (const char* record : {"result.json", "wire.jsonl"}) {
                const QString name = QString("real-out-%1").arg(++n);
                QVERIFY(put(name, record, QByteArray(R"({"schema":"a.run/1","mock":)") + mark + "}"));
                const auto held = filesOf(name);
                const Dry k = plainDryRun(cmd, args, name, true, {"--preflight", "yes"});
                QVERIFY2(k.code == 2 && k.text.contains("real.out_holds_run: ") && k.text.contains(record), qPrintable(QString("%1 %2: %3").arg(cmd, record, k.text)));
                QCOMPARE(filesOf(name), held);
            }
    // A refused authorization writes a file into the folder, so the folder is looked at first.
    QVERIFY(put("real-auth", "result.json", real) && put("real-auth-record", "auth.json", "{not json"));
    const auto before = filesOf("real-auth");
    const Dry d = plainDryRun("fullsong", {"--provider", "local", "--model", "fake-local-model"}, "real-auth", true,
                              {"--require-authorization", "yes", "--authorization", path("real-auth-record") + "/auth.json"});
    QVERIFY2(d.code == 2 && d.text.contains("real.out_holds_run: "), qPrintable(d.text));
    QCOMPARE(filesOf("real-auth"), before);
}

// The folder of a practice run is free for a dry run with practice answers only; one real record among them is enough to refuse.
void TestRealValidationAuthz::practiceDryRunKeepsToPracticeFolders() {
    const QByteArray practice = "{\"schema\":\"a.run/1\",\"mock\":true}\n", real = "{\"schema\":\"a.run/1\",\"mock\":false}\n";
    for (const auto& [cmd, args] : dryRuns()) {
        const QString own = QString("mock-own-") + cmd, mixed = QString("mock-mixed-") + cmd, plan = QString("mock-plan-") + cmd;
        for (const QString& name : {own, mixed})
            QVERIFY(put(name, "result.json", practice) && put(name, "cells.jsonl", name == mixed ? real : practice) && put(name, "wire.jsonl", "{}\n") &&
                    put(name, "cli-cells.jsonl", practice) && put(name, "cli-usage.jsonl", practice) &&
                    put(name, "study.sqlite", "x") && put(name, "study.run-mark.json", practice));
        const auto before = filesOf(own), mixedBefore = filesOf(mixed);
        const Dry refused = plainDryRun(cmd, args, own, false);
        QVERIFY2(refused.code == 2 && refused.text.contains("real.out_holds_run: "), qPrintable(refused.text));
        QCOMPARE(filesOf(own), before);
        const Dry d = plainDryRun(cmd, args, own, true);
        QVERIFY2(!d.text.contains("real.out_holds_run"), qPrintable(d.text));
        const auto after = filesOf(own);
        QVERIFY2(after.contains(QString(cmd) == "production" ? "preflight.json" : "dry-run.json"), cmd);  // it ran to its end
        for (auto it = before.begin(); it != before.end(); ++it) QCOMPARE(after.value(it.key()), it.value());
        const Dry m = plainDryRun(cmd, args, mixed, true);
        QVERIFY2(m.code == 2 && m.text.contains("cells.jsonl of a run"), qPrintable(m.text));
        QCOMPARE(filesOf(mixed), mixedBefore);
        // The plan of an earlier dry run is no run, with and without practice answers.
        for (const bool again : {false, false, true, true, false}) {
            const Dry p = plainDryRun(cmd, args, plan, again);
            QVERIFY2(!p.text.contains("real.out_holds_run"), qPrintable(QString("%1: %2").arg(cmd, p.text)));
        }
        if (QString(cmd) == "production") QVERIFY(readJson(path(plan) + "/preflight.json")["dry_run"].asBool());
    }
}

// A practice result written in the folder of a practice dry run just now is another run's and stays byte for byte.
void TestRealValidationAuthz::practiceDryRunAddsNothingToAResult() {
    for (const auto& [cmd, args] : dryRuns()) {
        const QString out = path(QString("practice-") + cmd);
        QVERIFY(QDir().mkpath(out));
        const QByteArray bytes = R"({"schema":"a.run/1","mock":true,"ok":true})";
        for (const char* record : {"result.json", "summary.json"}) {
            QFile f(QDir(out).filePath(record));
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size());
        }
        QStringList all = args + QStringList{"--mock", "yes", "--dry-run", "yes", "--out", out};
        if (mgrv::optionNamesFor(cmd).count("work")) all << "--work" << out + "-work";
        (void)run(cmd, all);
        QVERIFY2(QFileInfo::exists(QDir(out).filePath(QString(cmd) == "production" ? "preflight.json" : "dry-run.json")), cmd);  // it ran to its end
        for (const char* record : {"result.json", "summary.json"}) {
            QFile f(QDir(out).filePath(record));
            QVERIFY(f.open(QIODevice::ReadOnly));
            QCOMPARE(f.readAll(), bytes);
        }
    }
}

MG_QTEST_GUILESS_MAIN(test_real_validation_authz, TestRealValidationAuthz)
#include "test_real_validation_authz.moc"
