// MG-1127 FS-A: the fullsong safe spend path. Scripted mock adapters, planted key-ring ledgers, temporary folders and
// the transport spy only (no key file, no provider, no transport). One QTest program; each ctest runs one slot:
//   fullsong.fsa_mock_route       mockRoute        US1 window scripts, both variants, spy 0
//   fullsong.fsa_dry_run_w        dryRunW          US2 real-input W per cell
//   fullsong.fsa_song_cap         songCap          US3 song cap, credit gate and start refusals
//   fullsong.fsa_strict_options   strictOptions    US4 strict option values
//   fullsong.fsa_resume_identity  resumeIdentity   US5 no resend of an uncertain request; defaults-identity golden
//   fullsong.fsa_other_program    otherProgram     MG-4756: another program changes the key ring during the run
// MG1127_WRITE_GOLDEN=1 (resumeIdentity) rewrites tests/fixtures/mg1127/defaults-identity.json; it was captured once on
// the build before this feature (fixture README).
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <string>
#include <vector>

#include "../../support/key_ring_writer.h"
#include "../../tools/real_validation.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/full_song_workflow.h"

using namespace mg;

namespace {
// MG-1079: the mock clock of a key-ring run, pinned before the ring's hard stop (ai::kKeyRingHardStopUtc,
// 2026-12-13T04:59:00Z); on the system clock every such run is refused with budget.campaign_ended after that time.
const QString kMockNowUtc = QStringLiteral("2026-12-12T12:00:00.000Z");

QByteArray readBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
Json readJson(const QString& path) {
    auto j = Json::parse(readBytes(path).toStdString());
    return j.ok() ? j.value() : Json();
}
std::vector<Json> readLines(const QString& path) {
    std::vector<Json> out;
    for (const QByteArray& line : readBytes(path).split('\n')) {
        if (line.trimmed().isEmpty()) continue;
        auto j = Json::parse(line.trimmed().toStdString());
        if (j.ok()) out.push_back(j.value());
    }
    return out;
}
bool noTransport() {
    const auto c = mgrv::transportSpy();
    return c.transportAttempts == 0 && c.hostLookups == 0 && c.networkObjects == 0;
}
bool spyZero() {
    const auto c = mgrv::transportSpy();
    return c.chainBuilds == 0 && c.adapterSends == 0 && c.wireSends == 0 && noTransport();
}
std::vector<std::string> windowKeys() {
    auto ref = orch::offlineReference();
    std::vector<std::string> keys;
    if (!ref.ok()) return keys;
    for (const auto& w : orch::studyWindows(ref.value())) keys.push_back(w.key);
    return keys;
}
QString sha(const QByteArray& b) { return QCryptographicHash::hash(b, QCryptographicHash::Sha256).toHex(); }
QString goldenPath() { return QStringLiteral(MG_FIXTURE_DIR "/mg1127/defaults-identity.json"); }

}  // namespace

class TestFsaRoute : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    int n_ = 0;
    QString path(const QString& n) const { return dir_.filePath(n); }
    QString fresh(const QString& stem) { return path(QString("%1-%2").arg(stem).arg(++n_)); }
    static int run(const QStringList& args) { return mgrv::run(QStringList{"real_validation", "fullsong"} + args); }
    // Two windows of the first track (the same window length, so request sizes are close).
    QString twoKeys() const {
        const auto k = windowKeys();
        return QString::fromStdString("keys:" + k.at(0) + "," + k.at(1));
    }
    QString oneKey() const { return QString::fromStdString("keys:" + windowKeys().at(0)); }
    QStringList localMock(const QString& out, const QString& variant, const QString& script, const QString& windows) {
        return {"--provider", "local", "--model", "fake-local-model", "--mock", "yes", "--mock-script", script, "--variant", variant, "--windows",
                windows, "--critique", "0", "--out", out, "--work", out + "-work"};
    }
    // A mock key ring in its own folder (labels and caps only; no key exists anywhere).
    QString ring(std::int64_t k1CapMicros = 200'000'000, std::int64_t k1SpentMicros = 0, bool overrideCap = false) {
        const QString d = fresh("ring");
        QDir().mkpath(d);
        ai::KeyRingLedger l;
        if (!ai::addKey(l, "k1", k1CapMicros, overrideCap).ok() || !ai::addKey(l, "k2").ok()) return {};
        for (auto& k : l.keys) k.terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-01T00:00:00.000Z"};  // MG-3528
        l.keys[0].spentMicros = k1SpentMicros;
        const QString file = QDir(d).filePath("keyring-ledger.json");
        return ai::saveKeyRingLedger(file.toStdString(), l).ok() ? file : QString();
    }
    QStringList ringMock(const QString& ledger, const QString& out, const QString& script, const QString& windows) {
        return {"--provider", "claude", "--model", "claude-opus-5-5", "--share", "research", "--key-ring-ledger", ledger, "--mock", "yes",
                "--mock-script", script, "--windows", windows, "--critique", "0", "--out", out, "--work", out + "-work", "--now-utc", kMockNowUtc};
    }
    static std::int64_t stageSum(const Json& report, const char* field) {
        std::int64_t s = 0;
        for (const auto& st : report["stages"].asArray()) s += st[field].asInt();
        return s;
    }

private slots:
    void initTestCase() { QVERIFY(dir_.isValid()); }
    void mockRoute();
    void dryRunW();
    void songCap();
    void strictOptions();
    void resumeIdentity();
    void comparison();
    void otherProgram();
};

// US1: the five window scripts on two windows, both variants; no transport, the adapter sends what the script implies.
// Also MG-1155 FR-003: result.json lists the capability fingerprints of the provider and model used.
void TestFsaRoute::mockRoute() {
    std::string planFingerprint;
    {  // P, window_ok: 2 windows accepted first time, 2 requests.
        const QString out = fresh("p-ok");
        QCOMPARE(run(localMock(out, "plan_only", "window_ok", twoKeys()) + QStringList{"--repairs", "0"}), 0);
        const Json r = readJson(out + "/result.json");
        QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(2));
        QCOMPARE(stageSum(r["report"], "quarantined") + stageSum(r["report"], "failed"), std::int64_t(0));
        QCOMPARE(r["report"]["repair_turns"].asInt(), std::int64_t(0));
        QVERIFY(noTransport());
        QVERIFY(r["mock"].asBool());
        // Both windows ask the same model with no tools, through two chains: one entry.
        QCOMPARE(r["capability_fingerprints"].size(), std::size_t(1));
        const Json& cf = r["capability_fingerprints"].asArray()[0];
        QCOMPARE(QString::fromStdString(cf["provider"].asString()), QString("scripted-local-mock"));
        QCOMPARE(QString::fromStdString(cf["model"].asString()), QString("fake-local-model"));
        planFingerprint = cf["fingerprint"].asString();
        QVERIFY(QString::fromStdString(planFingerprint).startsWith("mg.capfp/1:"));
        QCOMPARE(planFingerprint.size(), std::size_t(11 + 64));
    }
    {  // P, window_repair: one repair per window, 4 requests.
        const QString out = fresh("p-repair");
        QCOMPARE(run(localMock(out, "plan_only", "window_repair", twoKeys()) + QStringList{"--repairs", "1"}), 0);
        const Json r = readJson(out + "/result.json");
        QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(4));
        QCOMPARE(r["report"]["repair_turns"].asInt(), std::int64_t(2));
        QCOMPARE(stageSum(r["report"], "quarantined") + stageSum(r["report"], "failed"), std::int64_t(0));
        QVERIFY(noTransport());
    }
    {  // T, window_tools: one tool call then a valid answer per window.
        const QString out = fresh("t-tools");
        QCOMPARE(run(localMock(out, "tool_use", "window_tools", twoKeys()) + QStringList{"--repairs", "0"}), 0);
        const Json r = readJson(out + "/result.json");
        QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(4));
        QCOMPARE(r["report"]["tool_calls"].asInt(), std::int64_t(2));
        QCOMPARE(stageSum(r["report"], "quarantined") + stageSum(r["report"], "failed"), std::int64_t(0));
        QVERIFY(noTransport());
        // The offered tools are a capability fact, so no fingerprint of this run is the plan-only one.
        QVERIFY(r["capability_fingerprints"].size() >= 1);
        for (const auto& cf : r["capability_fingerprints"].asArray()) QVERIFY(cf["fingerprint"].asString() != planFingerprint);
    }
    {  // T, window_loop: every attempt stops at the loop bound; never more requests than the bound.
        const QString out = fresh("t-loop");
        run(localMock(out, "tool_use", "window_loop", oneKey()) + QStringList{"--repairs", "0"});
        const std::int64_t bound = ai::ToolLoopOptions{}.maxIterations;
        QVERIFY(mgrv::transportSpy().adapterSends <= bound);
        QVERIFY(mgrv::transportSpy().adapterSends >= 1);
        const Json r = readJson(out + "/result.json");
        QVERIFY(stageSum(r["report"], "failed") + stageSum(r["report"], "quarantined") >= 1);
        QVERIFY(noTransport());
    }
    {  // P under a T-only script answers validly (window_tools, window_loop).
        const QString out = fresh("p-loop");
        QCOMPARE(run(localMock(out, "plan_only", "window_loop", oneKey()) + QStringList{"--repairs", "0"}), 0);
        QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(1));
    }
    // A Claude mock run that is not a dry run needs the mock key ring; nothing is built without it.
    QCOMPARE(run({"--provider", "claude", "--mock", "yes", "--mock-script", "window_ok", "--windows", oneKey(), "--spend-file", fresh("s.jsonl"),
                  "--out", fresh("c-noring")}),
             2);
    QVERIFY(spyZero());
}

// US2: each cell's first input is the real first request's estimate plus 400; T >= P; W grows with the repairs.
void TestFsaRoute::dryRunW() {
    auto dry = [&](const QString& variant, const QString& repairs) {
        const QString out = fresh("dry-" + variant);
        const QString spend = fresh("dry-spend.jsonl");
        const int rc = run({"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--variant", variant, "--windows", twoKeys(), "--repairs", repairs,
                            "--out", out, "--spend-file", spend});
        [&] { QCOMPARE(rc, 0); }();
        [&] { QVERIFY(spyZero()); }();
        [&] { QVERIFY(!QFileInfo::exists(spend)); }();
        return readJson(out + "/dry-run.json");
    };
    const Json p = dry("plan_only", "2"), t = dry("tool_use", "2"), p0 = dry("plan_only", "0");
    QCOMPARE(p["cells"].asArray().size(), std::size_t(2));
    QCOMPARE(t["cells"].asArray().size(), std::size_t(2));
    const std::int64_t bound = ai::ToolLoopOptions{}.maxIterations;
    QCOMPARE(t["iteration_bound"].asInt(), bound);
    auto ref = orch::offlineReference();
    QVERIFY(ref.ok());
    const auto all = orch::studyWindows(ref.value());
    for (std::size_t i = 0; i < 2; ++i) {
        const Json& cp = p["cells"].asArray()[i];
        const Json& ct = t["cells"].asArray()[i];
        QCOMPARE(cp["requests"].asInt(), std::int64_t(3 * 2));  // (repairs+1) x (critique+1) x 1
        QCOMPARE(ct["requests"].asInt(), std::int64_t(3 * 2 * bound));
        // The first input is the real request's upper estimate + 400 (not the old fixed 4400), and larger in T (tools).
        QVERIFY(cp["first_input_tokens"].asInt() != 4400);
        QVERIFY(ct["first_input_tokens"].asInt() > cp["first_input_tokens"].asInt());
        // Hand arithmetic of the growth rule: sum_j (in + j*(maxTokens + 4096)) * 5e-6 + maxTokens * 25e-6 ... uses the
        // recorded price: worst = sum over requests of dryRequestUsd; checked through monotonicity and the closed form.
        const std::int64_t in = cp["first_input_tokens"].asInt(), req = cp["requests"].asInt(), mt = p["max_tokens"].asInt();
        const double inRate = p["price"]["input_per_mtok_max"].asDouble(), outRate = p["price"]["output_per_mtok"].asDouble();
        double hand = 0;
        for (std::int64_t j = 0; j < req; ++j) hand += static_cast<double>(in + j * (mt + 4096)) * inRate / 1e6 + static_cast<double>(mt) * outRate / 1e6;
        QVERIFY(std::abs(hand - cp["worst_usd"].asDouble()) < 1e-6);
        QVERIFY(ct["worst_usd"].asDouble() >= cp["worst_usd"].asDouble());
        QVERIFY(p0["cells"].asArray()[i]["worst_usd"].asDouble() < cp["worst_usd"].asDouble());
        QCOMPARE(QString::fromStdString(cp["cell"].asString()), QString::fromStdString(all[i].key));
    }
    QCOMPARE(run({"--provider", "local", "--dry-run", "maybe", "--out", fresh("dry-bad")}), 2);
    QVERIFY(spyZero());
    // A ring dry run whose W does not fit under the 800 USD credit gate is refused (nothing sent).
    const QString ledger = ring(999'995'000, 799'990'000, true);
    const QString out = fresh("dry-gate");
    QCOMPARE(run({"--provider", "claude", "--model", "claude-opus-5-5", "--share", "research", "--key-ring-ledger", ledger, "--mock", "yes", "--dry-run",
                  "yes", "--windows", twoKeys(), "--out", out}),
             3);
    const Json g = readJson(out + "/dry-run.json");
    QCOMPARE(g["caps"]["credit_gate"]["gate_usd"].asDouble(), 800.0);
    QVERIFY(g["reasons"].dump().find("budget.credit_gate") != std::string::npos);
    QVERIFY(spyZero());
}

// US3: the song cap stops the second send; the credit gate stops the first; start refusals build nothing.
void TestFsaRoute::songCap() {
    // Pass 1 (cap far above): one window, window_repair, 1 repair = 2 requests; read their worst cases from the wire log.
    const QString out1 = fresh("cap-wide");
    QCOMPARE(run(ringMock(ring(), out1, "window_repair", oneKey()) + QStringList{"--repairs", "1", "--song-cap-usd", "5"}), 0);
    std::vector<double> worst;
    for (const auto& l : readLines(out1 + "/wire.jsonl"))
        if (l["event"].asString() == "dispatch") worst.push_back(l["worst_usd"].asDouble());
    QCOMPARE(worst.size(), std::size_t(2));
    QVERIFY(worst[1] >= worst[0]);  // the repair turn is longer
    const Json r1 = readJson(out1 + "/result.json");
    QCOMPARE(QString::fromStdString(r1["stop_reason"].asString()), QString("none"));
    QCOMPARE(r1["song_cap_usd"].asDouble(), 5.0);
    QVERIFY(r1["charged_usd"].asDouble() > 0);
    QCOMPARE(r1["credit_gate_usd"].asDouble(), 800.0);
    // Pass 2: a song cap just above the first worst case: exactly one send, then real.song_cap.
    const QString ledger = ring();
    const QString out2 = fresh("cap-tight");
    const QString cap = QString::number(std::ceil(worst[0] * 1e6 + 1) / 1e6, 'f', 6);
    QCOMPARE(run(ringMock(ledger, out2, "window_repair", oneKey()) + QStringList{"--repairs", "1", "--song-cap-usd", cap}), 3);
    QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(1));
    QVERIFY(noTransport());
    const Json r2 = readJson(out2 + "/result.json");
    QCOMPARE(QString::fromStdString(r2["stop_reason"].asString()), QString("song_cap"));
    bool refused = false;
    for (const auto& l : readLines(out2 + "/wire.jsonl"))
        refused = refused || (l["event"].asString() == "refused" && l["code"].asString() == "real.song_cap");
    QVERIFY(refused);
    auto after = ai::loadKeyRingLedger(ledger.toStdString());
    QVERIFY(after.ok());
    QCOMPARE(after.value().combinedReservedMicros(), std::int64_t(0));
    // Missing song cap on a Claude ring run: usage, nothing built.
    QCOMPARE(run(ringMock(ring(), fresh("cap-missing"), "window_ok", oneKey())), 2);
    QVERIFY(spyZero());
    // A song cap above the share's room: refused before any chain.
    QCOMPARE(run(ringMock(ring(), fresh("cap-room"), "window_ok", oneKey()) + QStringList{"--song-cap-usd", "9999"}), 3);
    QVERIFY(spyZero());
    // Conflicting: a song cap on a local run.
    QCOMPARE(run(localMock(fresh("cap-local"), "plan_only", "window_ok", oneKey()) + QStringList{"--song-cap-usd", "1"}), 2);
    QVERIFY(spyZero());
    // Credit gate: the ring holds 799.99 USD; the first request's worst case crosses 800 USD: refused, nothing sent.
    const QString out3 = fresh("gate");
    QCOMPARE(run(ringMock(ring(999'995'000, 799'990'000, true), out3, "window_ok", oneKey()) + QStringList{"--song-cap-usd", "5", "--repairs", "0"}),
             3);
    QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(0));
    QVERIFY(noTransport());
    QCOMPARE(QString::fromStdString(readJson(out3 + "/result.json")["stop_reason"].asString()), QString("credit_gate"));
}

// US4: every bad value exits 2 before anything is built or written; the recorded values are accepted.
void TestFsaRoute::strictOptions() {
    const std::vector<QStringList> bad = {
        {"--repairs", "x"},       {"--repairs", "9"},        {"--critique", "-1"},      {"--workers", "0"},       {"--max-tokens", "0"},
        {"--timeout", "0"},       {"--check-draft", "maybe"}, {"--rich-tools", "1"},     {"--no-think", "on"},     {"--windows", "some"},
        {"--windows", "keys:"},   {"--windows", "keys:not-a-window"}, {"--variant", "both"}, {"--mock", "maybe"},
        {"--mock-script", "window_nope"}, {"--song-cap-usd", "0"}, {"--song-cap-usd", "1.0000001"},
        {"--rich-tools", "yes", "--variant", "plan_only"},
        // MG-3518: a comparison needs the tool-use arm, is refused with the GEN route options, and the planted script
        // exists only for comparison tests.
        {"--comparison", "maybe"}, {"--comparison", "yes"}, {"--comparison", "yes", "--variant", "tool_use", "--tool-subset", "gen-t"},
        {"--comparison", "yes", "--variant", "tool_use", "--guard-families-sha256", "aa"},
        {"--variant", "tool_use", "--mock-script", "comparison_planted"},
    };
    for (const auto& b : bad) {
        const QString out = fresh("bad");
        const QString spend = fresh("bad-spend.jsonl");
        QStringList args = {"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--out", out, "--spend-file", spend};
        if (b.contains("--mock")) args = {"--provider", "claude", "--dry-run", "yes", "--out", out, "--spend-file", spend};
        const int rc = run(args + b);
        if (rc != 2) qWarning("accepted: %s", qPrintable(b.join(' ')));
        QCOMPARE(rc, 2);
        QVERIFY(spyZero());
        QVERIFY(!QFileInfo::exists(spend));
        QVERIFY(!QFileInfo::exists(out + "/dry-run.json"));
    }
    // --key-file is not a fullsong option: refused by name, the file is never touched.
    const QString keyFile = path("never-created-key-file.txt");
    QCOMPARE(run({"--provider", "local", "--dry-run", "yes", "--key-file", keyFile, "--out", fresh("kf")}), 2);
    QVERIFY(!QFileInfo::exists(keyFile));
    QVERIFY(spyZero());
    // The values the recorded MG-375 / X38 command lines used are accepted.
    const std::vector<QStringList> good = {
        {"--repairs", "2", "--critique", "1", "--workers", "1", "--max-tokens", "3000", "--timeout", "300", "--windows", "all"},
        {"--repairs", "0", "--critique", "0", "--workers", "4", "--max-tokens", "8192", "--timeout", "900", "--windows", "first-window-per-track"},
        {"--repairs", "1", "--windows", twoKeys(), "--check-draft", "yes", "--no-think", "yes"},
        {"--variant", "tool_use", "--rich-tools", "yes", "--check-draft", "no"},
    };
    for (const auto& g : good) QCOMPARE(run(QStringList{"--provider", "local", "--dry-run", "yes", "--out", fresh("good")} + g), 0);
}

// MG-4717 FR-008: since that feature a request names its window by the track's position ("track0@1-4") and no longer by the plan's
// key. Every other byte is as it was when the golden was captured: with the old name put back the hash must still be the old one.
std::string withOldTaskNames(std::string request) {
    const auto reference = orch::offlineReference();
    if (!reference.ok()) return {};
    const Composition skeleton = orch::studySkeleton(reference.value());
    for (const auto& w : orch::studyWindows(reference.value())) {
        const std::string now = "\"task\":" + Json(orch::windowSentTask(skeleton, w)).dump(), old = "\"task\":" + Json(w.key).dump();
        for (std::size_t p = request.find(now); p != std::string::npos; p = request.find(now, p + old.size())) request.replace(p, now.size(), old);
    }
    return request;
}

// US5: (b) defaults identity against the golden captured before this feature; (a) no resend of an uncertain request.
void TestFsaRoute::resumeIdentity() {
    const bool write = qgetenv("MG1127_WRITE_GOLDEN") == "1";
    Json golden = write ? Json::object() : readJson(goldenPath());
    QVERIFY(write || golden.isObject());
    for (const char* variant : {"plan_only", "tool_use"}) {
        QString digest[2], finalHash[2];
        for (int k = 0; k < 2; ++k) {
            const QString out = fresh(QString("ident-%1").arg(variant));
            mgrv::testing::recordRequests(true);
            run({"--provider", "local", "--model", "fake-local-model", "--mock", "yes", "--variant", variant, "--windows", "first-window-per-track",
                 "--repairs", "1", "--critique", "0", "--out", out, "--work", out + "-work"});
            const auto reqs = mgrv::testing::recordedRequests();
            mgrv::testing::recordRequests(false);
            std::string joined;
            for (const auto& r : reqs) joined += withOldTaskNames(r) + "\n";
            digest[k] = sha(QByteArray::fromStdString(joined));
            finalHash[k] = QString::fromStdString(readJson(out + "/result.json")["report"]["final"]["hash"].asString());
            QVERIFY(!reqs.empty());
            QVERIFY(!finalHash[k].isEmpty());
            QVERIFY(noTransport());
        }
        QCOMPARE(digest[1], digest[0]);  // deterministic before it is frozen
        QCOMPARE(finalHash[1], finalHash[0]);
        if (write) {
            Json v = Json::object();
            v["requests_sha256"] = digest[0].toStdString();
            v["final_hash"] = finalHash[0].toStdString();
            golden[variant] = v;
        } else {
            QCOMPARE(digest[0], QString::fromStdString(golden[variant]["requests_sha256"].asString()));
            QCOMPARE(finalHash[0], QString::fromStdString(golden[variant]["final_hash"].asString()));
        }
    }
    if (write) {
        QDir().mkpath(QFileInfo(goldenPath()).absolutePath());
        QFile f(goldenPath());
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(QByteArray::fromStdString(golden.dump()));
        return;  // the capture runs on the build before the feature: part (a) needs its scripts
    }
    // (a) Both variants: request 2 times out after its dispatch; the rerun replays the first answer and never resends the
    // uncertain one.
    for (const char* variant : {"plan_only", "tool_use"}) {
        const QString cp = fresh("cp.jsonl");
        const QString out1 = fresh("unc1");
        QCOMPARE(run(localMock(out1, variant, "window_uncertain", twoKeys()) + QStringList{"--repairs", "0", "--checkpoint", cp}), 3);
        QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(2));
        const QString out2 = fresh("unc2");
        run(localMock(out2, variant, "window_ok", twoKeys()) + QStringList{"--repairs", "0", "--checkpoint", cp});
        QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(0));
        QVERIFY(noTransport());
        const Json r = readJson(out2 + "/result.json");
        QCOMPARE(r["checkpoint"]["replayed_this_process"].asInt(), std::int64_t(1));
        QCOMPARE(r["checkpoint"]["uncertain_not_resent_this_process"].asInt(), std::int64_t(1));
        bool noted = false;
        for (const auto& l : readLines(out2 + "/wire.jsonl")) noted = noted || l["event"].asString() == "uncertain_not_resent";
        QVERIFY(noted);
    }
}

// MG-3518: a comparison run offers the writer the five read-only score readers only (every request), records it, drops the
// tools-only check-draft sentence; a planted scoring tool fails every provider window before anything is sent; window
// rows count attempts that stopped at the tool limit.
void TestFsaRoute::comparison() {
    const QStringList readers = {"score_summary", "score_sections", "score_notes", "score_harmony", "score_motifs"};
    {  // window_tools under --comparison yes: one reader call then a valid answer per window.
        const QString out = fresh("cmp");
        mgrv::testing::recordRequests(true);
        QCOMPARE(run(localMock(out, "tool_use", "window_tools", twoKeys()) +
                     QStringList{"--repairs", "0", "--comparison", "yes", "--check-draft", "yes", "--rich-tools", "yes"}),
                 0);
        const auto names = mgrv::testing::recordedToolNames();
        const auto reqs = mgrv::testing::recordedRequests();
        mgrv::testing::recordRequests(false);
        QCOMPARE(names.size(), std::size_t(4));
        for (const auto& n : names) QCOMPARE(QString::fromStdString(n), readers.join(','));
        for (const auto& r : reqs) {
            QVERIFY(r.find("window_check_draft") == std::string::npos);
            QVERIFY(r.find("Before answering: draft the window, check your draft against the rules above") != std::string::npos);
        }
        QVERIFY(reqs.at(1).find("tool_call score_summary") != std::string::npos);
        const Json r = readJson(out + "/result.json");
        QVERIFY(r["comparison"].asBool());
        QStringList offered;
        for (const auto& t : r["offered_tools"].asArray()) offered << QString::fromStdString(t.asString());
        QCOMPARE(offered, readers);
        QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(4));
        QCOMPARE(stageSum(r["report"], "quarantined") + stageSum(r["report"], "failed"), std::int64_t(0));
        for (const auto& w : r["window_outcomes"].asArray()) QCOMPARE(w["stopped_at_tool_limit"].asInt(-1), std::int64_t(0));
        QVERIFY(noTransport());
    }
    {  // The dry run builds the comparison set (smaller first request than the default tool-use set); nothing is sent.
        auto first = [&](const QStringList& extra) {
            const QString out = fresh("cmp-dry");
            const QString spend = fresh("cmp-dry-spend.jsonl");
            const int rc = run(QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--variant", "tool_use", "--windows",
                                           oneKey(), "--out", out, "--spend-file", spend} + extra);
            [&] { QCOMPARE(rc, 0); }();
            [&] { QVERIFY(spyZero() && !QFileInfo::exists(spend)); }();
            return readJson(out + "/dry-run.json")["cells"].asArray().front()["first_input_tokens"].asInt();
        };
        const std::int64_t plain = first({}), cmp = first({"--comparison", "yes"});
        QVERIFY(cmp > 0 && cmp != plain);
    }
    {  // A run without --comparison records comparison false and keeps the MG-374 tools.
        const QString out = fresh("nocmp");
        mgrv::testing::recordRequests(true);
        QCOMPARE(run(localMock(out, "tool_use", "window_tools", oneKey()) + QStringList{"--repairs", "0"}), 0);
        const auto names = mgrv::testing::recordedToolNames();
        mgrv::testing::recordRequests(false);
        QVERIFY(!names.empty() && QString::fromStdString(names.front()).startsWith("evaluate_metrics"));
        QVERIFY(!readJson(out + "/result.json")["comparison"].asBool(true));
    }
    {  // Planted scoring tool: nothing is sent, every provider window is refused before sending.
        const QString out = fresh("cmp-planted");
        run(localMock(out, "tool_use", "comparison_planted", twoKeys()) + QStringList{"--repairs", "1", "--comparison", "yes"});
        QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(0));
        const Json r = readJson(out + "/result.json");
        QVERIFY(r["comparison"].asBool());
        QCOMPARE(QString::fromStdString(r["offered_tools"].asArray().back().asString()), QString("window_check_draft"));
        int provider = 0;
        for (const auto& w : r["window_outcomes"].asArray()) {
            if (w["route"].asString() != "provider") continue;
            ++provider;
            QCOMPARE(QString::fromStdString(w["class"].asString()), QString("not_sent"));
            QCOMPARE(w["tool_calls"].asInt(), std::int64_t(0));
        }
        QCOMPARE(provider, 2);
        QCOMPARE(QString::fromStdString(r["generation"]["error"].asString()), QString("comparison.scoring_tool"));
        QVERIFY(noTransport());
    }
    {  // window_loop: the attempt that ended at the loop bound is marked in its row.
        const QString out = fresh("cmp-loop");
        run(localMock(out, "tool_use", "window_loop", oneKey()) + QStringList{"--repairs", "0", "--comparison", "yes"});
        const Json r = readJson(out + "/result.json");
        std::int64_t marked = 0;
        for (const auto& w : r["window_outcomes"].asArray()) marked += w["stopped_at_tool_limit"].asInt();
        QCOMPARE(marked, std::int64_t(1));
    }
}

// MG-4756: a person lowers the cap of the key that a run is spending on. The cap stays lowered and every cost of the run
// is in the record.
void TestFsaRoute::otherProgram() {
    const QString ledger = ring(), out = fresh("other");
    ai::KeyRingChange lower;
    lower.apply = [](ai::KeyRingLedger& l) { return ai::setCap(l, "k1", 50'000'000); };
    int code = -1;
    QVERIFY(mgtest::whileAnotherProgramChanges(ledger.toStdString(), lower, [&] {
        code = run(ringMock(ledger, out, "window_repair", oneKey()) + QStringList{"--repairs", "1", "--song-cap-usd", "5"});
    }, std::chrono::milliseconds(3000)));
    QCOMPARE(code, 0);
    QVERIFY(noTransport());
    const auto l = ai::loadKeyRingLedger(ledger.toStdString());
    QVERIFY(l.ok());
    QCOMPARE(l.value().find("k1")->capMicros, std::int64_t(50'000'000));
    QVERIFY(l.value().find("k1")->spentMicros > 0);
    QCOMPARE(l.value().find("k1")->reservedMicros, std::int64_t(0));
}

MG_QTEST_GUILESS_MAIN(fsa_route, TestFsaRoute)
#include "fsa_route.moc"
