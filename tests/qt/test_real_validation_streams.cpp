// Reserve lane v2 (owner 2026-12-10, PM session: "Build it now (Recommended)", "Parallel after the check (Recommended)"):
// the parallel optimised stream of real_validation. Mock adapters and temporary ledgers only; nothing is sent.
//   - --stream optimised / --keys usage refusals, the run mutex names, the --share optimised owner cap file;
//   - THE PARALLEL GATE: two real_validation processes (ring-stress) charging one temporary key-ring ledger at once lose
//     no update (exact totals) and leave no damaged file;
//   - the joint cap: two v2 processes on one ledger near the combined cap never overrun it;
//   - a key subset never rolls onto a key outside it;
//   - the optimised stream's own ledger folder (stream-seed, the main-ledger fence) and THE TWO-LEDGER TEST: an old-binary
//     simulation on the main ledger beside v2 --stream optimised on its own ledger, no cross-writes, exact joint total.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <map>
#include <memory>
#include <set>

#include "../tools/real_validation.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

using namespace mg;

namespace {
Json readJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}
QStringList readLines(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    return QString::fromUtf8(f.readAll()).split('\n', Qt::SkipEmptyParts);
}
// The scripted adapter answers every ring-stress request with 100 input and 20 output tokens: at the claude-opus-5-5
// price (4 / 20 USD per million) that is 0.0008 USD = 800 micros, charged by the key ring and the wire guard alike.
constexpr std::int64_t kChargeMicros = 800;
// One line of r6-share-optimised-cap.jsonl.
QByteArray capEntry(const char* capUsd, const char* source, const char* note) {
    return QByteArray("{\"cap_usd\":") + capUsd + ",\"source\":\"" + source + "\",\"date\":\"2026-12-10\",\"note\":\"" + note + "\"}\n";
}

struct SpendFileCheck {
    bool allParse = true;
    std::map<std::string, std::int64_t> dispatches, results;  // per target
    std::int64_t switches = 0;  // target changes between consecutive dispatch lines (proof the processes overlapped)
    double chargedUsd = 0;
};
SpendFileCheck checkSpendFile(const QString& path) {
    SpendFileCheck c;
    std::string last;
    for (const auto& line : readLines(path)) {
        auto p = Json::parse(line.toStdString());
        if (!p.ok() || !p.value().isObject()) {
            c.allParse = false;
            continue;
        }
        const Json& o = p.value();
        const std::string target = o["target"].asString();
        if (o["event"].asString() == "dispatch") {
            ++c.dispatches[target];
            if (!last.empty() && last != target) ++c.switches;
            last = target;
        } else if (o["event"].asString() == "result") {
            ++c.results[target];
            c.chargedUsd += o["charged_usd"].asDouble();
        }
    }
    return c;
}
}  // namespace

class TestRealValidationStreams : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void runLockNames();
    void streamAndKeysUsage();
    void optimisedShareCapFile();
    void twoProcessesLoseNoUpdate();
    void jointCapTwoStreamsNeverOverrun();
    void keySubsetNeverLeavesItsKeys();
    void streamSeed();
    void twoLedgersNoCrossWrites();
    void p1StreamBesideOptimised();

private:
    QTemporaryDir dir_;
    QString path(const QString& name) const { return dir_.filePath(name); }
    int run(const QStringList& args) { return mgrv::run(QStringList{QStringLiteral("real_validation")} + args); }
    // A ledger with keys key-1..key-5 (caps in micros), optional planted spend, and a combined cap.
    QString plantLedger(const QString& folder, const std::vector<std::int64_t>& caps, std::int64_t combinedCap,
                        const std::map<std::string, std::int64_t>& spent = {}) {
        QDir().mkpath(path(folder));
        ai::KeyRingLedger l;
        for (std::size_t i = 0; i < caps.size(); ++i)
            if (!ai::addKey(l, "key-" + std::to_string(i + 1), caps[i]).ok()) return {};
        for (const auto& [label, m] : spent) l.find(label)->spentMicros = m;
        l.combinedCapMicros = combinedCap;
        const QString file = QDir(path(folder)).filePath("keyring-ledger.json");
        return ai::saveKeyRingLedger(file.toStdString(), l).ok() ? file : QString();
    }
    // The optimised stream's own ledger beside a main ledger, and seeding it (mock: a per-ledger test run lock).
    static QString optLedger(const QString& mainLedger) { return QDir(QFileInfo(mainLedger).absolutePath()).filePath("optimised/keyring-ledger.json"); }
    int seed(const QString& mainLedger, const QString& keys, const QStringList& extra = {}) {
        return run(QStringList{"stream-seed", "--mock", "yes", "--key-ring-ledger", mainLedger, "--stream", "optimised", "--keys", keys} + extra);
    }
    static QString optimisedCapFileName(const QString& ledger) { return QDir(QFileInfo(ledger).absolutePath()).filePath("r6-share-optimised-cap.jsonl"); }
    static QByteArray fileBytes(const QString& p) {
        QFile f(p);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    bool writeOptimisedCap(const QString& ledger, const QByteArray& lines) {
        QFile f(QDir(QFileInfo(ledger).absolutePath()).filePath("r6-share-optimised-cap.jsonl"));
        if (!f.open(QIODevice::WriteOnly)) return false;
        return f.write(lines) == lines.size();
    }
    QStringList stress(const QString& ledger, const QString& share, const QString& out, int sends, const QString& target, const QStringList& extra = {}) {
        return QStringList{"ring-stress", "--mock", "yes", "--share", share, "--key-ring-ledger", ledger, "--out", out, "--sends", QString::number(sends),
                           "--target", target} +
               extra;
    }
    // Starts every argument list as its own real_validation process at once and waits for all (own children only).
    std::vector<int> runProcesses(const std::vector<QStringList>& lists, const QProcessEnvironment& env = QProcessEnvironment::systemEnvironment(),
                                  const std::vector<QProcessEnvironment>& perProcess = {}) {
        std::vector<std::unique_ptr<QProcess>> ps;
        for (std::size_t i = 0; i < lists.size(); ++i) {
            auto p = std::make_unique<QProcess>();
            p->setProgram(QCoreApplication::applicationFilePath());
            p->setArguments(QStringList{"real_validation"} + lists[i]);
            p->setProcessEnvironment(i < perProcess.size() ? perProcess[i] : env);
            p->setProcessChannelMode(QProcess::MergedChannels);
            ps.push_back(std::move(p));
        }
        for (auto& p : ps) p->start();
        std::vector<int> codes;
        for (auto& p : ps) {
            if (!p->waitForFinished(600'000)) {
                p->kill();
                p->waitForFinished(10'000);
                codes.push_back(-1);
                continue;
            }
            codes.push_back(p->exitStatus() == QProcess::NormalExit ? p->exitCode() : -2);
        }
        return codes;
    }
};

void TestRealValidationStreams::initTestCase() { QVERIFY(dir_.isValid()); }

void TestRealValidationStreams::runLockNames() {
    QCOMPARE(QString::fromStdString(mgrv::ringRunLockName("")), QString("MidiGenesisRealKeyRingRun"));  // unchanged default
    QCOMPARE(QString::fromStdString(mgrv::ringRunLockName("optimised")), QString("MidiGenesisRealKeyRingRun-optimised"));
}

void TestRealValidationStreams::streamAndKeysUsage() {
    const QString ledger = plantLedger("usage", {200'000'000, 200'000'000, 200'000'000, 200'000'000, 200'000'000}, ai::kCombinedCapMicros);
    QVERIFY(!ledger.isEmpty());
    const QStringList ring{"--provider", "claude", "--share", "engineering", "--key-ring-ledger", ledger, "--mock", "yes"};
    // Without --share (no key ring) both are usage errors; nothing runs.
    QCOMPARE(run({"aisong", "--out", path("u0"), "--work", path("u0w"), "--provider", "local", "--mock", "yes", "--stream", "optimised", "--keys", "key-4"}), 2);
    QCOMPARE(run({"aisong", "--out", path("u1"), "--work", path("u1w"), "--provider", "local", "--mock", "yes", "--keys", "key-4"}), 2);
    QVERIFY(!QFileInfo::exists(QDir(path("u0")).filePath("result.json")) && !QFileInfo::exists(QDir(path("u1")).filePath("result.json")));
    // --stream takes only "optimised", and needs --keys.
    for (const char* s : {"main", "", "Optimised", "optimised2"})
        QCOMPARE(run(QStringList{"aisong", "--out", path("u2"), "--work", path("u2w")} + ring + QStringList{"--stream", s, "--keys", "key-4"}), 2);
    QCOMPARE(run(QStringList{"aisong", "--out", path("u3"), "--work", path("u3w")} + ring + QStringList{"--stream", "optimised"}), 2);
    // --keys: distinct valid labels, comma-separated.
    for (const char* k : {"", "key-4,key-4", "key-4,,key-5", "sk-ant-x", "key 4", "key-4;key-5"})
        QCOMPARE(run(QStringList{"aisong", "--out", path("u4"), "--work", path("u4w")} + ring + QStringList{"--keys", k}), 2);
    QVERIFY(!QFileInfo::exists(QDir(path("u2")).filePath("result.json")) && !QFileInfo::exists(QDir(path("u4")).filePath("wire.jsonl")));
    // A label that is not in the ring blocks the run before any send (exit 3, keyring.unknown_label); the ledger is unchanged.
    const QByteArray before = [&] {
        QFile f(ledger);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }();
    QCOMPARE(run(stress(ledger, "engineering", path("u5"), 3, "u5", {"--keys", "key-4,key-9"})), 3);
    const Json r5 = readJson(QDir(path("u5")).filePath("result.json"));
    QVERIFY2(QString::fromStdString(r5["error"].asString()).contains("keyring.unknown_label"), r5.dump().c_str());
    QCOMPARE(r5["mock_adapter_calls"].asInt(), std::int64_t(0));
    QFile f(ledger);
    QVERIFY(f.open(QIODevice::ReadOnly));
    QCOMPARE(f.readAll(), before);
    // ring-stress itself is mock only.
    QCOMPARE(run({"ring-stress", "--share", "engineering", "--out", path("u6"), "--sends", "1"}), 2);
    // --share optimised belongs to the optimised stream's own ledger: without --stream optimised it is a usage error.
    QCOMPARE(run(stress(ledger, "optimised", path("u9"), 1, "u9", {"--keys", "key-4,key-5"})), 2);
    // --stream optimised before its ledger folder is seeded: blocked (exit 3), nothing sent, nothing created.
    QCOMPARE(run(QStringList{"aisong", "--out", path("u10"), "--dry-run", "yes"} + ring + QStringList{"--stream", "optimised", "--keys", "key-4,key-5"}), 3);
    QVERIFY(!QFileInfo::exists(optLedger(ledger)));
    QCOMPARE(seed(ledger, "key-4,key-5"), 0);
    // A dry run records the stream, the keys and their room (in the stream's own ledger); a subset without room refuses.
    QCOMPARE(run(QStringList{"aisong", "--out", path("u7"), "--dry-run", "yes"} + ring + QStringList{"--stream", "optimised", "--keys", "key-4,key-5"}), 0);
    const Json d7 = readJson(QDir(path("u7")).filePath("dry-run.json"));
    QCOMPARE(QString::fromStdString(d7["caps"]["stream"].asString()), QString("optimised"));
    QCOMPARE(d7["caps"]["keys"].asArray().size(), std::size_t(2));
    QCOMPARE(d7["caps"]["keys_room_usd"].asDouble(), 400.0);
    const QString tight = plantLedger("usage-tight", {200'000'000, 200'000'000, 200'000'000, 1'000, 1'000}, ai::kCombinedCapMicros);
    QCOMPARE(run({"aisong", "--out", path("u8"), "--dry-run", "yes", "--provider", "claude", "--share", "engineering", "--key-ring-ledger", tight, "--mock",
                  "yes", "--keys", "key-4,key-5"}),
             3);
    QVERIFY(readJson(QDir(path("u8")).filePath("dry-run.json"))["reasons"].dump().find("room of its keys") != std::string::npos);
}

void TestRealValidationStreams::optimisedShareCapFile() {
    const QString mainLedger = plantLedger("opt", {200'000'000, 200'000'000, 200'000'000, 200'000'000, 200'000'000}, ai::kCombinedCapMicros);
    QVERIFY(!mainLedger.isEmpty());
    QCOMPARE(seed(mainLedger, "key-4,key-5"), 0);
    const QString ledger = optLedger(mainLedger);  // the stream's own ledger: its cap file and spend file live beside it
    // No cap file: cap 0, every request refused before it is billed (the reservation is released).
    QCOMPARE(run(stress(mainLedger, "optimised", path("o1"), 5, "o1", {"--stream", "optimised", "--keys", "key-4,key-5"})), 3);
    const Json r1 = readJson(QDir(path("o1")).filePath("result.json"));
    QVERIFY2(!r1["refused_code"].asString().empty() && r1["sends_ok"].asInt() == 0, r1.dump().c_str());
    QCOMPARE(r1["mock_adapter_calls"].asInt(), std::int64_t(0));
    auto l = ai::loadKeyRingLedger(ledger.toStdString());
    QVERIFY(l.ok());
    QCOMPARE(l.value().combinedSpentMicros() + l.value().combinedReservedMicros(), std::int64_t(0));
    // A malformed entry blocks the run (exit 3) before anything is built.
    QVERIFY(writeOptimisedCap(ledger, capEntry("-1", "x", "n")));
    QCOMPARE(run(stress(mainLedger, "optimised", path("o2"), 5, "o2", {"--stream", "optimised", "--keys", "key-4,key-5"})), 3);
    QVERIFY(!QFileInfo::exists(QDir(path("o2")).filePath("result.json")));
    QVERIFY(writeOptimisedCap(ledger, capEntry("1001", "x", "n")));
    QCOMPARE(run(stress(mainLedger, "optimised", path("o3"), 5, "o3", {"--stream", "optimised", "--keys", "key-4,key-5"})), 3);
    // A valid entry (the last one counts) sets the cap; the spend goes to r6-share-optimised.jsonl and spend-total lists it.
    QVERIFY(writeOptimisedCap(ledger, capEntry("0", "seed", "none yet") + capEntry("5", "owner 2026-12-10 (test)", "test cap")));
    QCOMPARE(run(stress(mainLedger, "optimised", path("o4"), 10, "o4", {"--stream", "optimised", "--keys", "key-4,key-5"})), 0);
    QCOMPARE(readJson(QDir(path("o4")).filePath("result.json"))["sends_ok"].asInt(), std::int64_t(10));
    const SpendFileCheck sc = checkSpendFile(QDir(QFileInfo(ledger).absolutePath()).filePath("r6-share-optimised.jsonl"));
    QVERIFY(sc.allParse);
    QCOMPARE(sc.dispatches.at("o4"), std::int64_t(10));
    QCOMPARE(run({"spend-total", "--key-ring-ledger", ledger, "--out", path("o-total.json")}), 0);
    const Json t = readJson(path("o-total.json"));
    QCOMPARE(t["shares"]["optimised"]["cap_usd"].asDouble(), 5.0);
    QVERIFY(std::abs(t["shares"]["optimised"]["spent_usd"].asDouble() - 10 * 0.0008) < 1e-9);
    // Without any optimised file spend-total lists the three shares only (its output before v2).
    const QString plain = plantLedger("opt-plain", {200'000'000}, ai::kCombinedCapMicros);
    QCOMPARE(run({"spend-total", "--key-ring-ledger", plain, "--out", path("o-plain.json")}), 0);
    QVERIFY(!readJson(path("o-plain.json"))["shares"].contains("optimised"));
}

// THE PARALLEL GATE. Two processes each send N requests through the real key-ring chain against ONE temporary ledger at
// the same time. Round 1: both on the same share without a subset (they share the ledger's active key and one spend
// file). Round 2: disjoint key subsets on the same ledger (key-1..3 and key-4,5). (The optimised stream itself now charges
// its own ledger folder: twoLedgersNoCrossWrites.) Every send must be counted exactly once in the ledger and in the spend files, and no file may be damaged.
void TestRealValidationStreams::twoProcessesLoseNoUpdate() {
    constexpr int kSends = 400;
    const std::vector<std::int64_t> caps(5, 200'000'000);
    for (int round = 1; round <= 2; ++round) {
        const QString folder = QStringLiteral("gate-%1").arg(round);
        const QString ledger = plantLedger(folder, caps, ai::kCombinedCapMicros);
        QVERIFY(!ledger.isEmpty());
        std::vector<QStringList> lists;
        if (round == 1) {
            lists = {stress(ledger, "engineering", path(folder + "/A"), kSends, "A"), stress(ledger, "engineering", path(folder + "/B"), kSends, "B")};
        } else {
            lists = {stress(ledger, "engineering", path(folder + "/A"), kSends, "A", {"--keys", "key-1,key-2,key-3"}),
                     stress(ledger, "engineering", path(folder + "/B"), kSends, "B", {"--keys", "key-4,key-5"})};
        }
        const auto codes = runProcesses(lists);
        const Json ra = readJson(path(folder + "/A/result.json")), rb = readJson(path(folder + "/B/result.json"));
        QVERIFY2(codes == (std::vector<int>{0, 0}), (std::to_string(codes[0]) + "/" + std::to_string(codes[1]) + " A " + ra.dump().substr(0, 600) +
                                                     " B " + rb.dump().substr(0, 600)).c_str());
        QCOMPARE(ra["sends_ok"].asInt(), std::int64_t(kSends));
        QCOMPARE(rb["sends_ok"].asInt(), std::int64_t(kSends));
        // The ledger parses and holds every charge exactly once; nothing stays reserved.
        auto l = ai::loadKeyRingLedger(ledger.toStdString());
        QVERIFY2(l.ok(), "the ledger is damaged");
        const std::int64_t spent = l.value().combinedSpentMicros(), reserved = l.value().combinedReservedMicros();
        QCOMPARE(reserved, std::int64_t(0));
        QCOMPARE(spent, std::int64_t(2 * kSends) * kChargeMicros);
        QVERIFY(!QFileInfo::exists(ledger + ".partial"));
        // The spend files: every line parses, one dispatch and one result line per send, charges exact.
        const QString dir = QFileInfo(ledger).absolutePath();
        SpendFileCheck a, b;
        a = b = checkSpendFile(QDir(dir).filePath("r6-share-engineering.jsonl"));
        QVERIFY(a.allParse && b.allParse);
        QCOMPARE(a.dispatches["A"], std::int64_t(kSends));
        QCOMPARE(a.results["A"], std::int64_t(kSends));
        QCOMPARE(b.dispatches["B"], std::int64_t(kSends));
        QCOMPARE(b.results["B"], std::int64_t(kSends));
        const double charged = a.chargedUsd;
        QVERIFY2(std::abs(charged - 2 * kSends * 0.0008) < 1e-9, std::to_string(charged).c_str());
        if (round == 2) {
            std::int64_t s123 = 0, s45 = 0;
            for (const auto& k : l.value().keys) (k.label == "key-4" || k.label == "key-5" ? s45 : s123) += k.spentMicros;
            QCOMPARE(s123, std::int64_t(kSends) * kChargeMicros);
            QCOMPARE(s45, std::int64_t(kSends) * kChargeMicros);
        }
        // Evidence that the two processes really ran at the same time: in round 1 their dispatch lines interleave in the
        // shared spend file. Logged for the report.
        if (round == 1) QVERIFY2(a.switches > 0, "the two processes did not overlap; the test proved nothing");
        qInfo("PARALLEL GATE round %d: A %lld ok, B %lld ok, ledger spent %lld micros (expected %lld), reserved %lld, spend-file lines all parse, "
              "dispatch interleavings %lld",
              round, static_cast<long long>(ra["sends_ok"].asInt()), static_cast<long long>(rb["sends_ok"].asInt()), static_cast<long long>(spent),
              static_cast<long long>(2 * kSends * kChargeMicros), static_cast<long long>(reserved), static_cast<long long>(a.switches));
    }
    // Control (reported, not asserted: losses depend on timing): the same round 1 with the v2 disk sync switched off in
    // both processes, i.e. the 8555d5e46 behaviour of one in-memory ledger per process.
    const QString ledger = plantLedger("gate-control", caps, ai::kCombinedCapMicros);
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("MG_RINGSTRESS_NO_SYNC", "1");
    const auto codes = runProcesses({stress(ledger, "engineering", path("gate-control/A"), kSends, "A"), stress(ledger, "engineering", path("gate-control/B"), kSends, "B")},
                                    env);
    auto l = ai::loadKeyRingLedger(ledger.toStdString());
    const Json ca = readJson(path("gate-control/A/result.json")), cbr = readJson(path("gate-control/B/result.json"));
    const std::int64_t okc = ca["sends_ok"].asInt() + cbr["sends_ok"].asInt();
    qInfo("PARALLEL GATE control without disk sync: exit %d/%d, A %lld ok (stop '%s'), B %lld ok (stop '%s'), ledger %s, spent %lld micros of %lld "
          "charged by the answered sends (lost %lld)",
          codes[0], codes[1], static_cast<long long>(ca["sends_ok"].asInt()), ca["refused_code"].asString().c_str(),
          static_cast<long long>(cbr["sends_ok"].asInt()), cbr["refused_code"].asString().c_str(), l.ok() ? "parses" : "DAMAGED",
          l.ok() ? static_cast<long long>(l.value().combinedSpentMicros()) : -1LL, static_cast<long long>(okc * kChargeMicros),
          l.ok() ? static_cast<long long>(okc * kChargeMicros - l.value().combinedSpentMicros()) : -1LL);
}

// Two v2 processes (disjoint key subsets, two shares) on one ledger against a combined cap with 0.1 USD of room: both stop with keyring.combined_cap and the ring never goes
// over the cap (spent + reserved <= cap at the end; every charge counted).
void TestRealValidationStreams::jointCapTwoStreamsNeverOverrun() {
    constexpr std::int64_t kCap = 1'000'000, kPlanted = 900'000;
    const QString ledger = plantLedger("joint", std::vector<std::int64_t>(5, 200'000'000), kCap, {{"key-1", kPlanted}});
    QVERIFY(!ledger.isEmpty());
    const auto codes = runProcesses({stress(ledger, "engineering", path("joint/A"), 1000, "A", {"--keys", "key-1,key-2,key-3"}),
                                     stress(ledger, "reserve", path("joint/B"), 1000, "B", {"--keys", "key-4,key-5"})});
    QCOMPARE(codes, (std::vector<int>{3, 3}));
    const Json ra = readJson(path("joint/A/result.json")), rb = readJson(path("joint/B/result.json"));
    QCOMPARE(QString::fromStdString(ra["refused_code"].asString()), QString("keyring.combined_cap"));
    QCOMPARE(QString::fromStdString(rb["refused_code"].asString()), QString("keyring.combined_cap"));
    const std::int64_t okA = ra["sends_ok"].asInt(), okB = rb["sends_ok"].asInt();
    auto l = ai::loadKeyRingLedger(ledger.toStdString());
    QVERIFY(l.ok());
    const std::int64_t spent = l.value().combinedSpentMicros(), reserved = l.value().combinedReservedMicros();
    QCOMPARE(reserved, std::int64_t(0));
    QCOMPARE(spent, kPlanted + (okA + okB) * kChargeMicros);
    QVERIFY2(spent + reserved <= kCap, "the combined cap was overrun");
    QVERIFY(okA + okB > 0);
    // The refusal came only when the next worst case no longer fitted: less than one request's worst case was left.
    QVERIFY2(kCap - spent < 20'000, std::to_string(kCap - spent).c_str());
    qInfo("JOINT CAP: cap %lld micros, planted %lld, A %lld ok, B %lld ok, final spent %lld, reserved %lld, left %lld; both refused keyring.combined_cap",
          static_cast<long long>(kCap), static_cast<long long>(kPlanted), static_cast<long long>(okA), static_cast<long long>(okB),
          static_cast<long long>(spent), static_cast<long long>(reserved), static_cast<long long>(kCap - spent));
}

// A key subset key-4,key-5 with little room, beside a subset key-1..3 on the same ledger: it stops with
// keyring.all_keys_exhausted when its two keys are used up and never charges, activates or rolls onto key-1..3; each key
// stays within its cap; the ledger's active key stays the engineering stream's.
void TestRealValidationStreams::keySubsetNeverLeavesItsKeys() {
    const QString ledger = plantLedger("subset", {200'000'000, 200'000'000, 200'000'000, 20'000, 20'000}, ai::kCombinedCapMicros);
    QVERIFY(!ledger.isEmpty());
    const auto codes = runProcesses({stress(ledger, "engineering", path("subset/A"), 200, "A", {"--keys", "key-1,key-2,key-3"}),
                                     stress(ledger, "reserve", path("subset/B"), 1000, "B", {"--keys", "key-4,key-5"})});
    QCOMPARE(codes, (std::vector<int>{0, 3}));
    const Json ra = readJson(path("subset/A/result.json")), rb = readJson(path("subset/B/result.json"));
    QCOMPARE(QString::fromStdString(rb["refused_code"].asString()), QString("keyring.all_keys_exhausted"));
    const std::int64_t okA = ra["sends_ok"].asInt(), okB = rb["sends_ok"].asInt();
    QCOMPARE(okA, std::int64_t(200));
    QVERIFY(okB > 0);
    auto l = ai::loadKeyRingLedger(ledger.toStdString());
    QVERIFY(l.ok());
    std::int64_t s123 = 0, s45 = 0;
    for (const auto& k : l.value().keys) {
        QVERIFY2(k.spentMicros + k.reservedMicros <= k.capMicros, k.label.c_str());
        (k.label == "key-4" || k.label == "key-5" ? s45 : s123) += k.spentMicros;
    }
    QCOMPARE(s123, okA * kChargeMicros);
    QCOMPARE(s45, okB * kChargeMicros);
    const std::set<std::string> streamKeys{"key-4", "key-5", ""};
    bool sawSubsetRollover = false;
    for (const auto& r : l.value().rollovers) {
        const bool fromSubset = r.from == "key-4" || r.from == "key-5";
        if (fromSubset) {
            sawSubsetRollover = true;
            QVERIFY2(streamKeys.count(r.to), ("rolled out of the subset: " + r.from + " -> " + r.to).c_str());
        }
    }
    QVERIFY(sawSubsetRollover);  // key-4 -> key-5, then the stop
    QVERIFY2(l.value().active == "key-1", l.value().active.c_str());  // the subset stream never wrote the ledger's active key
    qInfo("KEY SUBSET: B (key-4,key-5) %lld ok then keyring.all_keys_exhausted, spent on key-4/5 %lld micros; A (key-1..3) %lld ok, %lld micros; "
          "rollovers %zu, ledger active '%s'",
          static_cast<long long>(okB), static_cast<long long>(s45), static_cast<long long>(okA), static_cast<long long>(s123), l.value().rollovers.size(),
          l.value().active.c_str());
}

// stream-seed: usage refusals; refused while the default-stream run lock is held (exit 4) and when a key is missing, with
// nothing created; a seed copies exactly the named keys' figures into <main folder>/optimised/, records them, copies the
// opening balance, and with --fence-main yes marks them exhausted in the main ledger (amounts untouched); never overwrites.
void TestRealValidationStreams::streamSeed() {
    const QString mainLedger = plantLedger("seed", std::vector<std::int64_t>(5, 200'000'000), ai::kCombinedCapMicros,
                                           {{"key-1", 1'000}, {"key-4", 5'000}, {"key-5", 7'000}});
    QVERIFY(!mainLedger.isEmpty());
    const QString balance = QDir(QFileInfo(mainLedger).absolutePath()).filePath("r6-opening-balance.jsonl");
    {
        QFile f(balance);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{\"test\":\"opening balance bytes\"}\n");
    }
    const QByteArray before = fileBytes(mainLedger);
    QCOMPARE(run({"stream-seed", "--key-ring-ledger", mainLedger, "--stream", "optimised", "--keys", "key-4"}), 2);  // a test ledger needs --mock yes
    QCOMPARE(run({"stream-seed", "--mock", "yes", "--stream", "optimised", "--keys", "key-4"}), 2);                 // mock needs a ledger
    QCOMPARE(seed(mainLedger, "key-4,key-4"), 2);
    QCOMPARE(run({"stream-seed", "--mock", "yes", "--key-ring-ledger", mainLedger, "--stream", "other", "--keys", "key-4"}), 2);
    QCOMPARE(seed(mainLedger, "key-4", {"--fence-main", "maybe"}), 2);
    QCOMPARE(seed(mainLedger, "key-4,key-9"), 3);
    QVERIFY(!QFileInfo::exists(optLedger(mainLedger)));
    {
        mg::platform::NamedProcessLock held(mgrv::seedRunLockName(mainLedger, true));
        QVERIFY(held.acquire(false));
        // In a child process (a Windows mutex is re-entrant for the thread that holds it).
        QCOMPARE(runProcesses({QStringList{"stream-seed", "--mock", "yes", "--key-ring-ledger", mainLedger, "--stream", "optimised", "--keys", "key-4,key-5", "--fence-main", "yes"}}),
                 std::vector<int>{4});  // a default-stream run holds its own copy of the main ledger
    }
    QVERIFY(!QFileInfo::exists(optLedger(mainLedger)));
    QCOMPARE(fileBytes(mainLedger), before);
    QCOMPARE(QString::fromStdString(mgrv::seedRunLockName(mainLedger, false)), QString("MidiGenesisRealKeyRingRun"));
    QCOMPARE(seed(mainLedger, "key-4,key-5", {"--fence-main", "yes", "--out", path("seed.json")}), 0);
    auto o = ai::loadKeyRingLedger(optLedger(mainLedger).toStdString());
    QVERIFY(o.ok());
    QCOMPARE(o.value().keys.size(), std::size_t(2));
    QCOMPARE(QString::fromStdString(o.value().keys[0].label), QString("key-4"));
    QCOMPARE(o.value().keys[0].spentMicros, std::int64_t(5'000));
    QCOMPARE(o.value().keys[1].spentMicros, std::int64_t(7'000));
    QCOMPARE(o.value().keys[0].capMicros, std::int64_t(200'000'000));
    QVERIFY(!o.value().keys[0].exhausted && !o.value().keys[1].exhausted);
    QCOMPARE(QString::fromStdString(o.value().active), QString("key-4"));
    const Json rec = readJson(QDir(QFileInfo(optLedger(mainLedger)).absolutePath()).filePath("r6-stream-seed.json"));
    QCOMPARE(rec["seed_total_micros"].asInt(), std::int64_t(12'000));
    QVERIFY(rec["fenced_main"].asBool());
    QCOMPARE(fileBytes(QDir(QFileInfo(optLedger(mainLedger)).absolutePath()).filePath("r6-opening-balance.jsonl")), fileBytes(balance));
    auto m = ai::loadKeyRingLedger(mainLedger.toStdString());
    QVERIFY(m.ok());
    for (const auto& k : m.value().keys) QCOMPARE(k.exhausted, k.label == "key-4" || k.label == "key-5");
    QCOMPARE(m.value().combinedSpentMicros(), std::int64_t(13'000));  // amounts untouched
    // Never overwritten.
    const QByteArray seeded = fileBytes(optLedger(mainLedger));
    QCOMPARE(seed(mainLedger, "key-4,key-5"), 3);
    QCOMPARE(fileBytes(optLedger(mainLedger)), seeded);
}

// THE TWO-LEDGER TEST. A seeded and fenced optimised folder; then at the same time: A, an old-binary simulation (v2 disk
// sync off: one in-memory ledger per process, saved whole, as 8555d5e46 and 3190b5597 do) on the main ledger, and B, v2
// --stream optimised --share optimised --keys key-4,key-5 on its own ledger. Neither writes the other's files; each ledger
// holds exactly its own charges; spend-total --also-ledger gives the exact joint total. Then the fence: an old-binary
// simulation whose key-1..3 are used up stops with keyring.all_keys_exhausted instead of rolling onto key-4/5, while the
// same run on an unfenced copy does roll onto key-4 (so the fence is what keeps it off).
void TestRealValidationStreams::twoLedgersNoCrossWrites() {
    constexpr int kSends = 400;
    const QString mainLedger = plantLedger("two", std::vector<std::int64_t>(5, 200'000'000), ai::kCombinedCapMicros,
                                           {{"key-1", 3'000}, {"key-4", 5'000}, {"key-5", 7'000}});
    QVERIFY(!mainLedger.isEmpty());
    QCOMPARE(seed(mainLedger, "key-4,key-5", {"--fence-main", "yes"}), 0);
    const QString opt = optLedger(mainLedger);
    const QString mainDir = QFileInfo(mainLedger).absolutePath(), optDir = QFileInfo(opt).absolutePath();
    QVERIFY(writeOptimisedCap(opt, capEntry("50", "owner 2026-12-10 (test)", "test cap")));
    auto m0 = ai::loadKeyRingLedger(mainLedger.toStdString());
    QVERIFY(m0.ok());
    const ai::RingKey k4 = *m0.value().find("key-4"), k5 = *m0.value().find("key-5");
    const QByteArray optCapBytes = fileBytes(optimisedCapFileName(opt));
    QProcessEnvironment oldEnv = QProcessEnvironment::systemEnvironment();
    oldEnv.insert("MG_RINGSTRESS_NO_SYNC", "1");
    const auto codes = runProcesses({stress(mainLedger, "engineering", path("two/A"), kSends, "A"),
                                     stress(mainLedger, "optimised", path("two/B"), kSends, "B", {"--stream", "optimised", "--keys", "key-4,key-5"})},
                                    QProcessEnvironment::systemEnvironment(), {oldEnv, QProcessEnvironment::systemEnvironment()});
    const Json ra = readJson(path("two/A/result.json")), rb = readJson(path("two/B/result.json"));
    QVERIFY2(codes == (std::vector<int>{0, 0}), (std::to_string(codes[0]) + "/" + std::to_string(codes[1]) + " A " + ra.dump().substr(0, 600) + " B " +
                                                 rb.dump().substr(0, 600)).c_str());
    QCOMPARE(ra["sends_ok"].asInt(), std::int64_t(kSends));
    QCOMPARE(rb["sends_ok"].asInt(), std::int64_t(kSends));
    // Main ledger: only A's charges, on key-1..3; key-4/5 exactly as seeded (fenced, amounts untouched).
    auto m = ai::loadKeyRingLedger(mainLedger.toStdString());
    QVERIFY2(m.ok(), "the main ledger is damaged");
    std::int64_t s123 = 0;
    for (const auto& k : m.value().keys)
        if (k.label != "key-4" && k.label != "key-5") s123 += k.spentMicros;
    QCOMPARE(s123, 3'000 + std::int64_t(kSends) * kChargeMicros);
    QCOMPARE(m.value().combinedReservedMicros(), std::int64_t(0));
    for (const ai::RingKey* was : {&k4, &k5}) {
        const ai::RingKey* now = m.value().find(was->label);
        QVERIFY(now && now->exhausted);
        QCOMPARE(now->spentMicros, was->spentMicros);
        QCOMPARE(now->reservedMicros, was->reservedMicros);
    }
    // Stream ledger: exactly key-4/5, the seeded figures plus B's charges.
    auto o = ai::loadKeyRingLedger(opt.toStdString());
    QVERIFY2(o.ok(), "the stream ledger is damaged");
    QCOMPARE(o.value().keys.size(), std::size_t(2));
    QCOMPARE(o.value().combinedSpentMicros(), 12'000 + std::int64_t(kSends) * kChargeMicros);
    QCOMPARE(o.value().combinedReservedMicros(), std::int64_t(0));
    // Spend files: each stream's in its own folder only.
    SpendFileCheck a = checkSpendFile(QDir(mainDir).filePath("r6-share-engineering.jsonl"));
    SpendFileCheck b = checkSpendFile(QDir(optDir).filePath("r6-share-optimised.jsonl"));
    QVERIFY(a.allParse && b.allParse);
    QCOMPARE(a.dispatches["A"], std::int64_t(kSends));
    QCOMPARE(a.results["A"], std::int64_t(kSends));
    QCOMPARE(b.dispatches["B"], std::int64_t(kSends));
    QCOMPARE(b.results["B"], std::int64_t(kSends));
    QVERIFY(!a.dispatches.count("B") && !b.dispatches.count("A"));
    QVERIFY(!QFileInfo::exists(QDir(mainDir).filePath("r6-share-optimised.jsonl")));
    QVERIFY(!QFileInfo::exists(QDir(optDir).filePath("r6-share-engineering.jsonl")));
    QCOMPARE(fileBytes(optimisedCapFileName(opt)), optCapBytes);
    QVERIFY(!QFileInfo::exists(mainLedger + ".partial") && !QFileInfo::exists(opt + ".partial"));
    // The joint bound: main ring + stream ring - seeded figures (counted once), and both folders' shares.
    QCOMPARE(run({"spend-total", "--key-ring-ledger", mainLedger, "--also-ledger", opt, "--out", path("two-total.json")}), 0);
    const Json t = readJson(path("two-total.json"));
    const std::int64_t expectJoint = 3'000 + 12'000 + 2 * std::int64_t(kSends) * kChargeMicros;
    QVERIFY2(std::abs(t["joint"]["ring_total_usd"].asDouble() - static_cast<double>(expectJoint) / 1e6) < 1e-9, t["joint"].dump().c_str());
    QVERIFY(std::abs(t["joint"]["shares_spent_usd"].asDouble() - 2 * kSends * 0.0008) < 1e-9);
    QVERIFY(t["also_ledger"]["seed_recorded"].asBool());
    QVERIFY(std::abs(t["also_ledger"]["seed_total_usd"].asDouble() - 0.012) < 1e-12);
    // Without --also-ledger the output has neither block (unchanged before v2).
    QCOMPARE(run({"spend-total", "--key-ring-ledger", mainLedger, "--out", path("two-total-main.json")}), 0);
    const Json tm = readJson(path("two-total-main.json"));
    QVERIFY(!tm.contains("joint") && !tm.contains("also_ledger"));
    qInfo("TWO LEDGERS: A (old-binary simulation, main) %lld ok, B (v2 optimised, own ledger) %lld ok; main key-1..3 %lld micros, key-4/5 untouched "
          "and fenced; stream ledger %lld micros (seed 12000); joint %lld micros exact; no cross-writes",
          static_cast<long long>(ra["sends_ok"].asInt()), static_cast<long long>(rb["sends_ok"].asInt()), static_cast<long long>(s123),
          static_cast<long long>(o.value().combinedSpentMicros()), static_cast<long long>(expectJoint));

    // The fence. key-1..3 nearly used up; the old-binary simulation must stop rather than roll onto key-4/5.
    for (const bool fenced : {true, false}) {
        const QString folder = fenced ? QStringLiteral("fence-on") : QStringLiteral("fence-off");
        const QString ml = plantLedger(folder, {20'000, 20'000, 20'000, 200'000'000, 200'000'000}, ai::kCombinedCapMicros);
        QVERIFY(!ml.isEmpty());
        QCOMPARE(seed(ml, "key-4,key-5", {"--fence-main", fenced ? "yes" : "no"}), 0);
        const auto c = runProcesses({stress(ml, "engineering", path(folder + "/A"), 1000, "A")}, oldEnv);
        const Json r = readJson(path(folder + "/A/result.json"));
        auto l = ai::loadKeyRingLedger(ml.toStdString());
        QVERIFY(l.ok());
        const std::int64_t on45 = l.value().find("key-4")->spentMicros + l.value().find("key-5")->spentMicros;
        if (fenced) {
            QCOMPARE(c, std::vector<int>{3});
            QCOMPARE(QString::fromStdString(r["refused_code"].asString()), QString("keyring.all_keys_exhausted"));
            QCOMPARE(on45, std::int64_t(0));
        } else {
            QVERIFY2(on45 > 0, "without the fence the old-binary simulation did not reach key-4; the fence test proves nothing");
        }
        qInfo("FENCE %s: old-binary simulation %lld ok, stop '%s', charged to key-4/5 %lld micros", fenced ? "on" : "off",
              static_cast<long long>(r["sends_ok"].asInt()), r["refused_code"].asString().c_str(), static_cast<long long>(on45));
    }
}

// k4/p1-stream: a second named stream (p1) beside optimised. Each has its own folder, ledger, cap file and run mutex; seeding p1
// fences its keys in the main ledger without touching optimised's fence; the two streams charge at once without crossing ledgers.
void TestRealValidationStreams::p1StreamBesideOptimised() {
    constexpr int kSends = 200;
    QCOMPARE(QString::fromStdString(mgrv::ringRunLockName("p1")), QString("MidiGenesisRealKeyRingRun-p1"));
    const QString mainLedger = plantLedger("p1", std::vector<std::int64_t>(5, 200'000'000), ai::kCombinedCapMicros, {{"key-3", 2'000}});
    QVERIFY(!mainLedger.isEmpty());
    const QString mainDir = QFileInfo(mainLedger).absolutePath();
    const QString opt = QDir(mainDir).filePath("optimised/keyring-ledger.json"), p1 = QDir(mainDir).filePath("p1/keyring-ledger.json");
    QCOMPARE(run({"stream-seed", "--mock", "yes", "--key-ring-ledger", mainLedger, "--stream", "other", "--keys", "key-4"}), 2);
    QCOMPARE(seed(mainLedger, "key-5", {"--fence-main", "yes"}), 0);
    QCOMPARE(run({"stream-seed", "--mock", "yes", "--key-ring-ledger", mainLedger, "--stream", "p1", "--keys", "key-4", "--fence-main", "yes"}), 0);
    QCOMPARE(run({"stream-seed", "--mock", "yes", "--key-ring-ledger", mainLedger, "--stream", "p1", "--keys", "key-4", "--fence-main", "yes"}), 3);
    QCOMPARE(QString::fromStdString(readJson(QDir(mainDir).filePath("p1/r6-stream-seed.json"))["stream"].asString()), QString("p1"));
    auto m0 = ai::loadKeyRingLedger(mainLedger.toStdString());
    QVERIFY(m0.ok());
    QVERIFY(m0.value().find("key-4")->exhausted && m0.value().find("key-5")->exhausted && !m0.value().find("key-3")->exhausted);
    QVERIFY(writeOptimisedCap(opt, capEntry("50", "owner 2026-12-10 (test)", "test cap")));
    QVERIFY(writeOptimisedCap(p1, capEntry("50", "owner 2026-12-10 (test)", "test cap")));
    const auto codes = runProcesses({stress(mainLedger, "optimised", path("p1/O"), kSends, "O", {"--stream", "optimised", "--keys", "key-5"}),
                                     stress(mainLedger, "optimised", path("p1/P"), kSends, "P", {"--stream", "p1", "--keys", "key-4"}),
                                     stress(mainLedger, "engineering", path("p1/D"), kSends, "D")});
    QCOMPARE(codes, (std::vector<int>{0, 0, 0}));
    auto m = ai::loadKeyRingLedger(mainLedger.toStdString());
    auto o = ai::loadKeyRingLedger(opt.toStdString());
    auto p = ai::loadKeyRingLedger(p1.toStdString());
    QVERIFY(m.ok() && o.ok() && p.ok());
    QCOMPARE(m.value().find("key-4")->spentMicros, std::int64_t(0));
    QCOMPARE(m.value().find("key-5")->spentMicros, std::int64_t(0));
    QCOMPARE(m.value().combinedSpentMicros(), 2'000 + std::int64_t(kSends) * kChargeMicros);
    QCOMPARE(o.value().keys.size(), std::size_t(1));
    QCOMPARE(QString::fromStdString(o.value().keys[0].label), QString("key-5"));
    QCOMPARE(o.value().combinedSpentMicros(), std::int64_t(kSends) * kChargeMicros);
    QCOMPARE(p.value().keys.size(), std::size_t(1));
    QCOMPARE(QString::fromStdString(p.value().keys[0].label), QString("key-4"));
    QCOMPARE(p.value().combinedSpentMicros(), std::int64_t(kSends) * kChargeMicros);
    SpendFileCheck so = checkSpendFile(QDir(mainDir).filePath("optimised/r6-share-optimised.jsonl"));
    SpendFileCheck sp = checkSpendFile(QDir(mainDir).filePath("p1/r6-share-optimised.jsonl"));
    QVERIFY(so.allParse && sp.allParse);
    QCOMPARE(so.dispatches["O"], std::int64_t(kSends));
    QCOMPARE(sp.dispatches["P"], std::int64_t(kSends));
    QVERIFY(!so.dispatches.count("P") && !sp.dispatches.count("O"));
}

MG_QTEST_GUILESS_MAIN(test_real_validation_streams, TestRealValidationStreams)
#include "test_real_validation_streams.moc"
