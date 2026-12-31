// MG-1134 FS-C: fullsong records and resume. Scripted mock adapters, planted stops and checkpoints, planted key-ring
// ledgers and temporary folders only (no key file, no paid provider). One QTest program; each ctest runs one slot:
//   fullsong.fsc_resume          resume         US1 settings line, planted kill, no resend, refusals
//   fullsong.fsc_result_fields   resultFields   US2 the aisong-shaped blocks beside the earlier fields
//   fullsong.fsc_kept_song       keptSong       US3 the kept .mid and its index row
//   fullsong.fsc_qualify_mock    qualifyMock    US4 one song per variant with a planted stop, mock adapter
//   fullsong.fsc_qualify_local   qualifyLocal   US4 the same on a loopback model; skipped (77) unless the operator asks
//   fullsong.fsc_tool_log        toolLog        US5 one row per tool call
//   fullsong.fsc_lineage         lineage        US6 the records folder and one record per exported note
//   fullsong.fsc_usage_rows      usageRows      US7 one usage row per Claude request
//   fullsong.fsc_pause           pause          US8 the pause file
//   fullsong.fsc_summary         summary        US9 the batch summary, file checks and rebuild
//   fullsong.fsc_write_failures  writeFailures  a planted write failure per file, before a send and after an answer
//   fullsong.fsc_start_check     startCheck     cut-off checkpoint lines, the spend file against its budget journal
//   fullsong.fsc_reconcile       reconcile      each planted difference of the two, and the command that settles it
//   fullsong.fsc_money_lock      moneyLock      MG-5239: the lock of paid runs can't be made, before a run and in the middle of one
//   fullsong.fsc_other_model     otherModel     MG-5239: a dearer model answers a run
//   fullsong.fsc_missing_amount  missingAmount  MG-5239: an earlier answer's cost is missing on its key
//   fullsong.fsc_missing_damaged  missingAfterADamagedLine  MG-5239: the same when the answer's line was cut off
//   fullsong.fsc_missing_lost  missingAfterALostLine  MG-5239: the same when the answer's line was never written, in the files of two shares
//   fullsong.fsc_missing_old     missingInOldRecords  MG-5239: the same in the records of version dcd82139a6, whole and damaged
//   fullsong.fsc_damaged_share   damagedShare   MG-5239: another share's spend file can't be read
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "../../support/console_capture.h"
#include "../../tools/real_validation.h"
#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/json.h"
#include "midigenesis/midi/smf.h"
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
bool writeBytes(const QString& path, const QByteArray& bytes) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(bytes) == bytes.size();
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
int countEvents(const QString& path, const char* event) {
    int n = 0;
    for (const auto& l : readLines(path)) n += l["event"].asString() == event ? 1 : 0;
    return n;
}
QString sha(const QByteArray& b) { return QCryptographicHash::hash(b, QCryptographicHash::Sha256).toHex(); }
QString strOf(const Json& j) { return QString::fromStdString(j.asString()); }
bool noTransport() {
    const auto c = mgrv::transportSpy();
    return c.transportAttempts == 0 && c.hostLookups == 0 && c.networkObjects == 0;
}
bool spyZero() {
    const auto c = mgrv::transportSpy();
    return c.chainBuilds == 0 && c.adapterSends == 0 && c.wireSends == 0 && noTransport();
}
std::int64_t sends() { return mgrv::transportSpy().adapterSends; }
std::vector<std::string> windowKeys() {
    auto ref = orch::offlineReference();
    std::vector<std::string> keys;
    if (!ref.ok()) return keys;
    // The windows whose reference part has notes, none of them cut at the section end. The mock answers a window with the
    // reference's notes, and the reference song has no piano in its intro (bars 1-16; piano@9-16 holds only three notes of
    // bar 17 played early, cut to 1-2 ticks): an empty answer changes nothing, is not merged (MG-373) and leaves the run
    // partial, so such a window cannot stand for an answered window.
    for (const auto& w : orch::studyWindows(ref.value())) {
        int clipped = 0;
        if (!orch::windowPatch(ref.value(), w, &clipped).add.empty() && clipped == 0) keys.push_back(w.key);
    }
    return keys;
}
std::string typeName(const Json& j) {
    switch (j.type()) {
        case Json::Type::Null: return "null";
        case Json::Type::Bool: return "boolean";
        case Json::Type::Int: return "integer";
        case Json::Type::Double: return "number";
        case Json::Type::String: return "string";
        case Json::Type::Array: return "array";
        case Json::Type::Object: return "object";
    }
    return "unknown";
}
// The first field of `want` (name -> type) that `have` lacks or holds with another type; empty when all fit.
QString missingField(const Json& have, const Json& want) {
    for (const auto& [name, type] : want.asObject())
        if (!have.contains(name) || typeName(have[name]) != type.asString()) return QString::fromStdString(name);
    return {};
}
// Plants one write failure for the time of a run and takes it back when the run did not reach it.
struct PlantedFault {
    PlantedFault(const QString& file, const char* event, platform::AppendFault fault) { mgrv::testing::plantRecordFault(file, event, fault); }
    ~PlantedFault() { mgrv::testing::plantRecordFault({}, {}, platform::AppendFault::None); }
    PlantedFault(const PlantedFault&) = delete;
    PlantedFault& operator=(const PlantedFault&) = delete;
};
// Deletes the hook when a slot ends, also after a failed check.
struct HookGuard {
    explicit HookGuard(std::function<void(int)> hook) { mgrv::testing::setMockSendHook(std::move(hook)); }
    ~HookGuard() { mgrv::testing::setMockSendHook({}); }
    HookGuard(const HookGuard&) = delete;
    HookGuard& operator=(const HookGuard&) = delete;
};
// Whether a model server answers on the loopback address the local provider uses.
bool localServerAnswers() {
    QTcpSocket s;
    s.connectToHost("127.0.0.1", 1234);
    if (!s.waitForConnected(2000)) return false;
    s.write("GET /v1/models HTTP/1.1\r\nHost: 127.0.0.1:1234\r\nConnection: close\r\n\r\n");
    return s.waitForReadyRead(5000) && s.readAll().startsWith("HTTP/1.1 200");
}

}  // namespace

class TestFscRecords : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    int n_ = 0;
    QString path(const QString& n) const { return dir_.filePath(n); }
    QString fresh(const QString& stem) { return path(QString("%1-%2").arg(stem).arg(++n_)); }
    static int run(const QStringList& args, const QString& command = "fullsong") { return mgrv::run(QStringList{"real_validation", command} + args); }
    // The same command in its own process (a planted kill stops the process); returns its exit code, -1 when it hung.
    static int runChild(const QStringList& args) {
        QProcess child;
        child.setProcessChannelMode(QProcess::MergedChannels);
        child.start(QStringLiteral(MG_FSC_CHILD), QStringList{QStringLiteral(MG_FSC_CHILD_PROGRAM)} + args);
        if (!child.waitForFinished(120000)) {
            child.kill();
            child.waitForFinished(10000);
            return -1;
        }
        return child.exitCode();
    }
    static QString key(std::size_t i) { return QString::fromStdString(windowKeys().at(i)); }
    static QString oneKey() { return "keys:" + key(0); }
    static QString twoKeys() { return "keys:" + key(0) + "," + key(1); }
    static QStringList localMock(const QString& out, const QString& variant, const QString& script, const QString& windows) {
        return {"--provider", "local", "--model", "fake-local-model", "--mock", "yes", "--mock-script", script, "--variant", variant, "--windows",
                windows, "--repairs", "1", "--critique", "0", "--out", out, "--work", out + "-work"};
    }
    // A mock key ring in its own folder (labels and caps only; no key exists anywhere).
    QString ring() {
        const QString d = fresh("ring");
        QDir().mkpath(d);
        ai::KeyRingLedger l;
        if (!ai::addKey(l, "k1", 200'000'000, false).ok() || !ai::addKey(l, "k2").ok()) return {};
        for (auto& k : l.keys) k.terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-01T00:00:00.000Z"};  // MG-3528
        const QString file = QDir(d).filePath("keyring-ledger.json");
        return ai::saveKeyRingLedger(file.toStdString(), l).ok() ? file : QString();
    }
    static QStringList ringMock(const QString& ledger, const QString& out, const QString& script, const QString& windows, const QString& cap) {
        return {"--provider", "claude", "--model", "claude-opus-5-5", "--share", "research", "--key-ring-ledger", ledger, "--mock", "yes",
                "--mock-script", script, "--windows", windows, "--repairs", "1", "--critique", "0", "--song-cap-usd", cap, "--out", out,
                "--work", out + "-work", "--now-utc", kMockNowUtc};
    }
    // The same options with one value changed: real_validation refuses an option given twice (real.duplicate_option).
    static QStringList setOption(QStringList args, const QString& name, const QString& value) {
        const auto at = args.indexOf(name);
        if (at >= 0 && at + 1 < args.size()) args[at + 1] = value;
        else args << name << value;
        return args;
    }
    static QString spendOf(const QString& ledger) { return QFileInfo(ledger).absolutePath() + "/r6-share-research.jsonl"; }
    static QString songsRoot(const QString& out) { return out + "/experiments"; }  // the default of a mock run
    static QString midOf(const QString& out, const Json& result) { return songsRoot(out) + "/" + strOf(result["final"]["song_file"]); }
    void checkKeptSong(const QString& mid, const QString& songsFolder, const Json& result);
    void checkRecords(const QString& out, const Json& result);

private slots:
    void initTestCase() {
        QVERIFY(dir_.isValid());
        QVERIFY(windowKeys().size() > 2);
        // The Claude Code CLI checks refuse API-key variables first (MG-1209, cli.api_key_env); a developer machine or an agent
        // session may have one set. This test process never sends (as in test_real_validation_cli).
        for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "CLAUDE_CODE_USE_BEDROCK", "CLAUDE_CODE_USE_VERTEX"})
            qunsetenv(k);
    }
    void resume();
    void resultFields();
    void keptSong();
    void qualifyMock();
    void qualifyLocal();
    void toolLog();
    void lineage();
    void windowNames();
    void usageRows();
    void pause();
    void summary();
    void writeFailures();
    void startCheck();
    void reconcile();
    void moneyLock();
    void otherModel();
    void missingAmount();
    void missingAfterADamagedLine();
    void missingAfterALostLine_data();
    void missingAfterALostLine();
    void missingInOldRecords();
    void damagedShare();
    void indexFailureNamesSong();
    void sameSecondFolders();
};

// The kept .mid exists with the recorded hash, one index row names it, and it imports with the song's note count.
void TestFscRecords::checkKeptSong(const QString& mid, const QString& songsFolder, const Json& result) {
    QVERIFY(result["final"]["song_kept"].asBool());
    const QByteArray bytes = readBytes(mid);
    QVERIFY2(bytes.startsWith("MThd") && bytes.at(9) == 1, qPrintable(mid));
    QCOMPARE(sha(bytes), strOf(result["final"]["song_sha256"]));
    int rows = 0;
    for (const QByteArray& line : readBytes(songsFolder + "/index.csv").split('\n'))
        if (line.contains(",midi,") && line.contains(sha(bytes).toUtf8())) ++rows;
    QCOMPARE(rows, 1);
    const auto smf = midi::readSmf(std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
    QVERIFY(smf.ok());
    midi::ImportReport report;
    const auto song = midi::smfToComposition(smf.value(), report);
    QVERIFY(song.ok());
    std::int64_t notes = 0;
    for (const auto& t : song.value().tracks) notes += static_cast<std::int64_t>(t.notes.size());
    QCOMPARE(notes, result["report"]["notes"].asInt());
}

// The records folder is complete: every file has its recorded hash, and the song's notes have one current record each.
void TestFscRecords::checkRecords(const QString& out, const Json& result) {
    const QString folder = out + "/" + strOf(result["records"]["folder"]);
    const QByteArray manifestBytes = readBytes(folder + "/manifest.json");
    QCOMPARE(sha(manifestBytes), strOf(result["records"]["manifest_sha256"]));
    QVERIFY(!result["records"].contains("error"));
    const Json manifest = readJson(folder + "/manifest.json");
    QCOMPARE(strOf(manifest["cell_id"]), strOf(result["cell_id"]));
    QVERIFY(!manifest["files"].asArray().empty());
    for (const auto& f : manifest["files"].asArray()) QCOMPARE(sha(readBytes(folder + "/" + strOf(f["path"]))), strOf(f["sha256"]));
    const auto notes = readLines(folder + "/sidecar.jsonl");
    QCOMPARE(static_cast<std::int64_t>(notes.size()), result["report"]["notes"].asInt());
    std::set<std::string> ids;
    std::int64_t unattributed = 0;
    for (const auto& n : notes) {
        ids.insert(n["note_id"].asString());
        QCOMPARE(strOf(n["state"]), QString("current"));
        const bool none = n["origin"].asString() == "unattributed";
        unattributed += none ? 1 : 0;
        QCOMPARE(n["cause_ref"].asString().empty(), none);
    }
    QCOMPARE(ids.size(), notes.size());
    QCOMPARE(result["records"]["unattributed_notes"].asInt(), unattributed);
}

// US1 (FR-001..FR-003, FR-008a).
void TestFscRecords::resume() {
    for (const QString variant : {"plan_only", "tool_use"}) {
        const QString whole = fresh("whole");
        QCOMPARE(run(localMock(whole, variant, "window_ok", twoKeys()) + QStringList{"--checkpoint", fresh("whole.jsonl")}), 0);
        const std::int64_t wholeSends = sends();
        QCOMPARE(wholeSends, std::int64_t(2));
        const QString wholeHash = strOf(readJson(whole + "/result.json")["final"]["score_hash"]);
        QVERIFY(!wholeHash.isEmpty());

        // Killed right after the first saved answer: the rerun replays it and sends the rest.
        const QString cp = fresh("kill.jsonl");
        const QString out = fresh("kill");
        const QStringList same = localMock(out, variant, "window_ok", twoKeys()) + QStringList{"--checkpoint", cp};
        QCOMPARE(runChild(same + QStringList{"--kill-send", "1", "--kill-ms", "0"}), 99);
        const auto lines = readLines(cp);
        QVERIFY(lines.size() >= 3);
        QCOMPARE(strOf(lines[0]["event"]), QString("settings"));
        QCOMPARE(strOf(lines[0]["schema"]), QString("mg.fullsong_checkpoint/1"));
        QCOMPARE(strOf(lines[0]["variant"]), variant);
        QVERIFY(lines[0]["song_cap_usd"].type() == Json::Type::Null);
        QVERIFY2(!readBytes(cp).split('\n').first().contains(dir_.path().toUtf8()), "the settings line holds no path");
        QCOMPARE(countEvents(cp, "dispatch"), 1);
        const QString again = fresh("kill-again");
        QCOMPARE(run(localMock(again, variant, "window_ok", twoKeys()) + QStringList{"--checkpoint", cp}), 0);
        QCOMPARE(sends(), wholeSends - 1);
        const Json r = readJson(again + "/result.json");
        QCOMPARE(r["generation"]["replayed"].asInt(), std::int64_t(1));
        QCOMPARE(strOf(r["final"]["score_hash"]), wholeHash);
        QCOMPARE(countEvents(cp, "settings"), 1);

        // Killed with the request outstanding: the rerun never resends it.
        const QString cp2 = fresh("out.jsonl");
        QCOMPARE(runChild(localMock(fresh("out"), variant, "window_ok", twoKeys()) +
                          QStringList{"--checkpoint", cp2, "--kill-send", "1", "--kill-ms", "20"}),
                 99);
        const QString after = fresh("out-again");
        run(localMock(after, variant, "window_ok", twoKeys()) + QStringList{"--checkpoint", cp2});
        QCOMPARE(sends(), wholeSends - 1);
        const Json r2 = readJson(after + "/result.json");
        QCOMPARE(r2["generation"]["uncertain"].asInt(), std::int64_t(1));
        QCOMPARE(strOf(r2["generation"]["status"]), QString("partial"));
        QCOMPARE(strOf(r2["generation"]["error"]), QString("real.uncertain"));

        // A timeout after the dispatch (MG-1127's script).
        const QString cp3 = fresh("unc.jsonl");
        run(localMock(fresh("unc"), variant, "window_uncertain", twoKeys()) + QStringList{"--checkpoint", cp3});
        const QString unc = fresh("unc-again");
        run(localMock(unc, variant, "window_ok", twoKeys()) + QStringList{"--checkpoint", cp3});
        QCOMPARE(sends(), std::int64_t(0));
        QCOMPARE(readJson(unc + "/result.json")["generation"]["uncertain"].asInt(), std::int64_t(1));
        QVERIFY(noTransport());
    }

    // Every changed setting is refused by name before anything is built or written; the checkpoint keeps its bytes.
    const QString cp = fresh("settings.jsonl");
    QCOMPARE(run(localMock(fresh("base"), "tool_use", "window_ok", oneKey()) + QStringList{"--checkpoint", cp}), 0);
    const QByteArray before = readBytes(cp);
    auto refused = [&](const QStringList& args, const QString& file) {
        const QString out = fresh("refused");
        const int rc = run(args + QStringList{"--out", out, "--work", out + "-work", "--checkpoint", file});
        return rc == 2 && spyZero() && !QFileInfo::exists(out) && !QFileInfo::exists(out + "-work");
    };
    const QStringList base = {"--provider", "local", "--mock", "yes", "--critique", "0"};
    const std::vector<std::pair<QString, QStringList>> changed = {
        {"variant", {"--model", "fake-local-model", "--variant", "plan_only", "--windows", oneKey(), "--repairs", "1"}},
        {"model", {"--model", "another-model", "--variant", "tool_use", "--windows", oneKey(), "--repairs", "1"}},
        {"windows", {"--model", "fake-local-model", "--variant", "tool_use", "--windows", twoKeys(), "--repairs", "1"}},
        {"repairs", {"--model", "fake-local-model", "--variant", "tool_use", "--windows", oneKey(), "--repairs", "2"}},
        {"tool_turns", {"--model", "fake-local-model", "--variant", "tool_use", "--windows", oneKey(), "--repairs", "1", "--tool-turns", "3"}},
        {"max_tokens", {"--model", "fake-local-model", "--variant", "tool_use", "--windows", oneKey(), "--repairs", "1", "--max-tokens", "4000"}},
        {"effort", {"--model", "fake-local-model", "--variant", "tool_use", "--windows", oneKey(), "--repairs", "1", "--effort", "high"}},
    };
    for (const auto& [name, args] : changed) {
        QVERIFY2(refused(base + args, cp), qPrintable(name));
        QCOMPARE(readBytes(cp), before);
    }
    // A changed song cap on a Claude mock run.
    const QString cap = fresh("cap.jsonl");
    QCOMPARE(run(ringMock(ring(), fresh("cap"), "window_ok", oneKey(), "5") + QStringList{"--checkpoint", cap}), 0);
    QCOMPARE(strOf(readLines(cap).at(0)["song_cap_usd"]), QString("5.000000"));
    const QByteArray capBefore = readBytes(cap);
    const QString ledger = ring();
    const QByteArray ledgerBefore = readBytes(ledger);
    QCOMPARE(run(ringMock(ledger, fresh("cap2"), "window_ok", oneKey(), "6") + QStringList{"--checkpoint", cap}), 2);
    QVERIFY(spyZero());
    QCOMPARE(readBytes(cap), capBefore);
    QCOMPARE(readBytes(ledger), ledgerBefore);

    // Planted checkpoints: no settings line, a torn first line, two settings lines.
    const QByteArray first = before.left(before.indexOf('\n') + 1);
    const std::vector<std::pair<QString, QByteArray>> planted = {
        {"missing", before.mid(first.size())}, {"torn", first.left(first.size() / 2)}, {"unterminated", first.trimmed()}, {"twice", first + first}};
    const QStringList good = base + QStringList{"--model", "fake-local-model", "--variant", "tool_use", "--windows", oneKey(), "--repairs", "1"};
    for (const auto& [name, bytes] : planted) {
        const QString file = fresh(name);
        QVERIFY(writeBytes(file, bytes));
        QVERIFY2(refused(good, file), qPrintable(name));
        QCOMPARE(readBytes(file), bytes);
    }
    // The planted stop needs a mock run and a checkpoint.
    // Without --mock the run is a real one: its authorization record is asked for first (MG-1078 FR-005, auth.missing, exit 3),
    // and nothing is sent.
    QCOMPARE(run({"--provider", "local", "--checkpoint", fresh("k.jsonl"), "--kill-send", "1", "--out", fresh("k")}), 3);
    QCOMPARE(run(localMock(fresh("k"), "plan_only", "window_ok", oneKey()) + QStringList{"--kill-send", "1"}), 2);
    QCOMPARE(run(localMock(fresh("k"), "plan_only", "window_ok", oneKey()) + QStringList{"--kill-ms", "1", "--checkpoint", fresh("k.jsonl")}), 2);
    QVERIFY(spyZero());
}

// US2 (FR-004, FR-005).
void TestFscRecords::resultFields() {
    const Json fields = readJson(QStringLiteral(MG_FIXTURE_DIR "/mg1134/aisong-fields.json"));
    QVERIFY(fields["generation"].isObject() && fields["final"].isObject());
    const QString song = fresh("aisong");
    QCOMPARE(run({"--out", song, "--work", song + "-work", "--provider", "local", "--mock", "yes"}, "aisong"), 0);
    const Json ai = readJson(song + "/result.json");
    QCOMPARE(missingField(ai["generation"], fields["generation"]), QString());
    QCOMPARE(missingField(ai["generation"]["usage"], fields["generation_usage"]), QString());
    QCOMPARE(missingField(ai["final"], fields["final"]), QString());
    for (const QString variant : {"plan_only", "tool_use"}) {
        const QString out = fresh("fields");
        QCOMPARE(run(localMock(out, variant, "window_ok", twoKeys())), 0);
        const Json r = readJson(out + "/result.json");
        const Json& g = r["generation"];
        QCOMPARE(missingField(g, fields["generation"]), QString());
        QCOMPARE(missingField(g["usage"], fields["generation_usage"]), QString());
        QCOMPARE(missingField(r["final"], fields["final"]), QString());
        QCOMPARE(missingField(g, fields["fullsong_generation"]), QString());
        QCOMPARE(missingField(g["usage"], fields["fullsong_usage"]), QString());
        QCOMPARE(missingField(r, fields["fullsong_before"]), QString());
        QCOMPARE(strOf(g["status"]), QString("completed"));
        QVERIFY(!g.contains("error"));
        QCOMPARE(g["provider_calls"].asInt(), std::int64_t(2));
        QCOMPARE(g["usage"]["input_tokens"].asInt(), std::int64_t(200));
        QCOMPARE(g["usage"]["output_tokens"].asInt(), std::int64_t(40));
        QCOMPARE(strOf(g["effort"]), QString("provider_default"));
        QCOMPARE(strOf(r["cell_id"]), QString("fullsong/fullsong/s0/%1").arg(variant == "plan_only" ? QString("P+") : variant));
        int accepted = 0;
        for (const auto& w : r["window_outcomes"].asArray())
            if (w["route"].asString() == "provider") {
                QCOMPARE(strOf(w["status"]), QString("complete"));
                QCOMPARE(strOf(w["class"]), QString("accepted"));
                ++accepted;
            }
        QCOMPARE(accepted, 2);
    }
    // A song cap that stops the run before its first send: no song, and the error names the cap.
    const QString capped = fresh("capped");
    QCOMPARE(run(ringMock(ring(), capped, "window_ok", oneKey(), "0.000001")), 3);
    QCOMPARE(sends(), std::int64_t(0));
    const Json r = readJson(capped + "/result.json");
    QCOMPARE(strOf(r["generation"]["status"]), QString("failed"));
    QCOMPARE(strOf(r["generation"]["error"]), QString("real.song_cap"));
    QVERIFY(r["final"]["revision"].type() == Json::Type::Null);
}

// US3 (FR-006, FR-007).
void TestFscRecords::keptSong() {
    for (const QString variant : {"plan_only", "tool_use"}) {
        const QString root = fresh("songs");
        QStringList folders;
        for (int k = 0; k < 2; ++k) {  // the second run gets its own folder
            const QString out = fresh("kept");
            QCOMPARE(run(localMock(out, variant, "window_ok", twoKeys()) + QStringList{"--songs-root", root}), 0);
            const Json r = readJson(out + "/result.json");
            const QString folder = strOf(r["final"]["songs_folder"]);
            QVERIFY(!QDir::isAbsolutePath(folder));
            folders << folder;
            checkKeptSong(root + "/" + strOf(r["final"]["song_file"]), root + "/" + folder, r);
            const QString stem = root + "/" + folder + "/" + variant + "/fullsong_s0";
            for (const char* ext : {".mid", ".mgproj", ".mgl", ".records.json"}) QVERIFY2(QFileInfo::exists(stem + ext), ext);
            QCOMPARE(readBytes(stem + ".records.json"), readBytes(out + "/records/manifest.json"));
        }
        QVERIFY(folders[0] != folders[1]);
    }
    // No accepted window: nothing is written to the songs folder; the rejected answer is still in the records.
    const QString none = fresh("none");
    const QString noneRoot = fresh("none-songs");
    run(setOption(localMock(none, "plan_only", "window_repair", oneKey()), "--repairs", "0") + QStringList{"--songs-root", noneRoot});
    const Json r = readJson(none + "/result.json");
    QCOMPARE(strOf(r["generation"]["status"]), QString("failed"));
    QVERIFY(!r["final"]["song_kept"].asBool());
    QVERIFY(!QFileInfo::exists(noneRoot));
    QVERIFY(!QFileInfo::exists(none + "/records/song.mid"));
    QCOMPARE(readLines(none + "/records/answers.jsonl").size(), std::size_t(1));
    QVERIFY(readBytes(none + "/records/sidecar.jsonl").isEmpty());
    // A songs root that cannot be written (it is a file): exit 3, and the file is untouched.
    const QString blocked = fresh("blocked");
    QVERIFY(writeBytes(blocked, "not a folder"));
    const QString out = fresh("blocked-run");
    QCOMPARE(run(localMock(out, "plan_only", "window_ok", oneKey()) + QStringList{"--songs-root", blocked}), 3);
    const Json b = readJson(out + "/result.json");
    QVERIFY(!b["final"]["song_kept"].asBool());
    QCOMPARE(strOf(b["generation"]["error"]), QString("real.record_write"));
    QCOMPARE(readBytes(blocked), QByteArray("not a folder"));
}

// US4 (FR-008, FR-008a): the whole path per variant on the mock adapter.
void TestFscRecords::qualifyMock() {
    for (const QString variant : {"plan_only", "tool_use"}) {
        const QString cp = fresh("qualify.jsonl");
        const QString out = fresh("qualify");
        const QStringList args = localMock(out, variant, variant == "tool_use" ? "window_tools" : "window_repair", twoKeys()) + QStringList{"--checkpoint", cp};
        QCOMPARE(runChild(args + QStringList{"--kill-send", "1", "--kill-ms", "0"}), 99);
        QCOMPARE(run(args), 0);  // the same folder and command
        QCOMPARE(sends(), std::int64_t(3));  // two requests per window, the first one replayed
        QVERIFY(noTransport());
        const Json r = readJson(out + "/result.json");
        QCOMPARE(strOf(r["generation"]["status"]), QString("completed"));
        QCOMPARE(r["generation"]["replayed"].asInt(), std::int64_t(1));
        checkKeptSong(midOf(out, r), songsRoot(out) + "/" + strOf(r["final"]["songs_folder"]), r);
        checkRecords(out, r);
    }
}

// US4 on a local model (operator step). The planted stop is a pause file set while the first window is being answered:
// the kill hook is for mock runs only.
void TestFscRecords::qualifyLocal() {
    const QString model = qEnvironmentVariable("MG1134_LOCAL_MODEL");
    for (const QString variant : {"plan_only", "tool_use"}) {
        const QString cp = fresh("local.jsonl");
        const QString marker = fresh("local-pause");
        const QString out = fresh("local");
        QStringList args = {"--provider", "local", "--variant", variant, "--windows", twoKeys(), "--repairs", "1", "--critique", "0", "--out", out,
                            "--work", out + "-work", "--songs-root", songsRoot(out), "--checkpoint", cp, "--pause-file", marker};
        if (!model.isEmpty()) args += QStringList{"--model", model};
        std::atomic<bool> stop{false};
        std::thread pauser([&] {
            while (!stop && countEvents(cp, "dispatch") == 0) std::this_thread::sleep_for(std::chrono::milliseconds(50));
            if (!stop) writeBytes(marker, "pause");
        });
        const int paused = run(args);
        stop = true;
        pauser.join();
        QCOMPARE(paused, 3);
        QVERIFY(QFile::remove(marker));
        const int dispatched = countEvents(cp, "dispatch");
        run(args);
        const Json r = readJson(out + "/result.json");
        QVERIFY(r["generation"]["replayed"].asInt() + r["generation"]["uncertain"].asInt() >= 1);
        std::map<std::string, int> perKey;  // no request was dispatched twice
        for (const auto& l : readLines(cp))
            if (l["event"].asString() == "dispatch") ++perKey[l["key"].asString()];
        for (const auto& [k, n] : perKey) QVERIFY2(n == 1, k.c_str());
        QVERIFY(static_cast<int>(perKey.size()) >= dispatched);
        QCOMPARE(strOf(r["provider"]), QString("local"));
        if (r["final"]["song_kept"].asBool()) checkKeptSong(midOf(out, r), songsRoot(out) + "/" + strOf(r["final"]["songs_folder"]), r);
        else QCOMPARE(strOf(r["generation"]["status"]), QString("failed"));
    }
}

// US5 (FR-010).
void TestFscRecords::toolLog() {
    const QString out = fresh("tools");
    const QString log = out + "/tool-results.jsonl";
    QCOMPARE(run(localMock(out, "tool_use", "window_tools", twoKeys())), 0);
    const Json r = readJson(out + "/result.json");
    const auto rows = readLines(log);
    QCOMPARE(rows.size(), std::size_t(2));
    QCOMPARE(r["generation"]["tool_calls"].asInt(), std::int64_t(2));
    std::map<std::string, std::int64_t> perWindow;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const Json& row = rows[i];
        QCOMPARE(strOf(row["kind"]), QString("tool_result"));
        QCOMPARE(row["order"].asInt(), static_cast<std::int64_t>(i) + 1);
        QCOMPARE(strOf(row["cell"]), strOf(r["cell_id"]));
        QCOMPARE(row["attempt"].asInt(), std::int64_t(0));
        QCOMPARE(sha(QByteArray::fromStdString(row["args"].asString())), strOf(row["args_sha256"]));
        if (row["outcome"].asString() == "delivered") {
            const std::string kept = row["output_kept"].asString();
            QVERIFY(kept.size() <= 4096);
            if (row["output_bytes"].asInt() <= 4096) QCOMPARE(sha(QByteArray::fromStdString(kept)), strOf(row["output_sha256"]));
        } else {
            QVERIFY(!row["refusal_code"].asString().empty());
        }
        ++perWindow[row["window"].asString()];
    }
    for (const auto& w : r["window_outcomes"].asArray()) QCOMPARE(w["tool_calls"].asInt(), perWindow[w["window"].asString()]);
    // A second run in the same folder: the earlier log keeps its bytes under the next free name.
    const QByteArray first = readBytes(log);
    QCOMPARE(run(localMock(out, "tool_use", "window_tools", oneKey())), 0);
    QCOMPARE(readBytes(out + "/tool-results-1.jsonl"), first);
    QCOMPARE(readLines(log).size(), std::size_t(1));
    QCOMPARE(readLines(log)[0]["order"].asInt(), std::int64_t(1));
    // No tools, no log.
    const QString plan = fresh("plan");
    QCOMPARE(run(localMock(plan, "plan_only", "window_ok", oneKey())), 0);
    QVERIFY(!QFileInfo::exists(plan + "/tool-results.jsonl"));
}

// US6 (FR-011..FR-013).
void TestFscRecords::lineage() {
    for (const QString variant : {"plan_only", "tool_use"}) {
        const QString out = fresh("lineage");
        QCOMPARE(run(localMock(out, variant, variant == "tool_use" ? "window_tools" : "window_repair", twoKeys())), 0);
        const Json r = readJson(out + "/result.json");
        checkRecords(out, r);
        QCOMPARE(r["records"]["unattributed_notes"].asInt(), std::int64_t(0));
        const QString folder = out + "/records/";
        std::set<std::string> acceptedIds, resultIds, modelTracks;
        for (const auto& a : readLines(folder + "answers.jsonl"))
            if (a["accepted"].asBool()) acceptedIds.insert(a["request_id"].asString());
        QCOMPARE(acceptedIds.size(), std::size_t(2));
        for (const auto& row : readLines(folder + "receipts.jsonl")) resultIds.insert(row["result_id"].asString());
        std::int64_t model = 0;
        for (const auto& n : readLines(folder + "sidecar.jsonl")) {
            const std::string origin = n["origin"].asString(), cause = n["cause_ref"].asString();
            if (origin == "model_direct") {
                QVERIFY(acceptedIds.count(cause));
                ++model;
            } else if (origin == "model_selected_tool") {
                QVERIFY(resultIds.count(cause));
                ++model;
            } else {
                QCOMPARE(origin, std::string("native_autonomous"));
            }
            QCOMPARE(strOf(n["run_label"]), QString("mock"));
        }
        std::int64_t added = 0;
        for (const auto& w : r["window_outcomes"].asArray())
            if (w["route"].asString() == "provider") added += w["notes_added"].asInt();
        QVERIFY(added > 0);
        QCOMPARE(model, added);
        QCOMPARE(readBytes(folder + "song.mid"), readBytes(midOf(out, r)));
    }
}

// MG-4717 (FR-008): the model reads "track<i>@<bars>", and every record of the run still names the window as the plan does, so each
// accepted note leads to the request of its own window, and no request and no tool answer falls to window 0.
void TestFscRecords::windowNames() {
    const auto keys = windowKeys();
    const std::set<std::string> known{keys[0], keys[1]};
    for (const QString variant : {"plan_only", "tool_use"}) {
        const QString out = fresh("names"), cp = fresh("names.jsonl"), folder = out + "/records/";
        QCOMPARE(run(localMock(out, variant, variant == "tool_use" ? "window_tools" : "window_repair", twoKeys()) + QStringList{"--checkpoint", cp}), 0);
        const Json r = readJson(out + "/result.json");
        checkRecords(out, r);
        // the windows of the song, and the request whose answer was accepted for each
        std::map<std::int64_t, Json> windowOf;
        const Json song = readJson(folder + "song.json");
        for (const auto& w : song["windows"].asArray())
            if (w["route"].asString() == "provider") windowOf[w["window"].asInt()] = w;
        QCOMPARE(windowOf.size(), std::size_t(2));
        std::map<std::string, std::int64_t> windowOfRequest, acceptedRequest, windowOfResult;
        const auto wire = readLines(folder + "wire.jsonl");
        QVERIFY(wire.size() >= 2);
        for (const auto& q : wire) {
            QVERIFY2(windowOf.count(q["window"].asInt()), qPrintable("a request without its window: " + strOf(q["window_key"])));
            QCOMPARE(strOf(q["window_key"]), strOf(windowOf[q["window"].asInt()]["key"]));
            windowOfRequest[q["request_id"].asString()] = q["window"].asInt();
        }
        for (const auto& a : readLines(folder + "answers.jsonl")) {
            QCOMPARE(windowOfRequest.count(a["request_id"].asString()), std::size_t(1));
            QCOMPARE(windowOfRequest[a["request_id"].asString()], a["window"].asInt());
            if (a["accepted"].asBool()) acceptedRequest[a["request_id"].asString()] = a["window"].asInt();
        }
        QCOMPARE(acceptedRequest.size(), std::size_t(2));
        for (const auto& t : readLines(folder + "receipts.jsonl")) {
            QVERIFY2(windowOf.count(t["window"].asInt()), "a tool answer without its window");
            windowOfResult[t["result_id"].asString()] = t["window"].asInt();
        }
        QCOMPARE(windowOfResult.empty(), variant == "plan_only");
        // every note that an answer added lies in the window whose request or tool answer it names
        int named = 0;
        for (const auto& n : readLines(folder + "sidecar.jsonl")) {
            const std::string origin = n["origin"].asString(), cause = n["cause_ref"].asString();
            if (origin == "native_autonomous") continue;
            const auto& from = origin == "model_direct" ? acceptedRequest : windowOfResult;
            QVERIFY2(from.count(cause), qPrintable(strOf(n["note_id"]) + " names \"" + strOf(n["cause_ref"]) + "\""));
            const Json& w = windowOf[from.at(cause)];
            const std::string role = n["tuple"].asArray()[0].asString();
            QCOMPARE(w["key"].asString().substr(0, role.size() + 1), role + "@");
            ++named;
        }
        QVERIFY(named > 0);
        // one form of a window's name in every file of the run
        const auto names = [&](const QString& file, const char* field) {
            std::set<std::string> found;
            for (const auto& l : readLines(file)) {
                std::string k = l[field].asString();
                if (k.rfind("loop:", 0) == 0) k.erase(0, 5);
                if (!k.empty()) found.insert(k.substr(0, k.find('#')));
            }
            return found;
        };
        QVERIFY(names(cp, "key") == known);
        QVERIFY(names(out + "/wire.jsonl", "window") == known);
        if (variant == "tool_use") QVERIFY(names(out + "/tool-results.jsonl", "window") == known);
    }

    // A checkpoint says which request text its run sent. One from before this change doesn't say it, and one of a later text says another:
    // both are refused before anything is sent, also when one window was not started yet (its request would hold the new text).
    const QString cp = fresh("before.jsonl");
    QCOMPARE(run(localMock(fresh("before"), "plan_only", "window_ok", twoKeys()) + QStringList{"--checkpoint", cp}), 0);
    const QByteArray version = "window_request_text_sha256";
    const Json settings = readLines(cp).at(0);
    QCOMPARE(settings[version.toStdString()].asString().size(), std::size_t(64));
    QByteArray started;  // the lines of the first window only
    for (const auto& l : readLines(cp))
        if (l["key"].asString().rfind(keys[0] + "#", 0) == 0) started += QByteArray::fromStdString(l.dump()) + "\n";
    QVERIFY(started.contains("\"dispatch\"") && started.contains("\"answer\""));
    Json without = Json::object(), another = settings;
    for (const auto& [name, value] : settings.asObject())
        if (name != version.toStdString()) without[name] = value;
    another[version.toStdString()] = std::string(64, 'a');
    for (const Json& line : {without, another}) {
        const QByteArray bytes = QByteArray::fromStdString(line.dump()) + "\n" + started;
        const QString old = fresh("other-text.jsonl"), out = fresh("other-text");
        QVERIFY(writeBytes(old, bytes));
        QCOMPARE(run(localMock(out, "plan_only", "window_ok", twoKeys()) + QStringList{"--checkpoint", old}), 2);
        QVERIFY(spyZero() && noTransport());
        QVERIFY(!QFileInfo::exists(out) && !QFileInfo::exists(out + "-work"));
        QCOMPARE(readBytes(old), bytes);
    }
    // With the same request text the run goes on: the first window is replayed, the second is sent.
    const QString same = fresh("same-text.jsonl");
    QVERIFY(writeBytes(same, QByteArray::fromStdString(settings.dump()) + "\n" + started));
    QCOMPARE(run(localMock(fresh("same-text"), "plan_only", "window_ok", twoKeys()) + QStringList{"--checkpoint", same}), 0);
    QCOMPARE(sends(), std::int64_t(1));

    // The second guard, should a request differ all the same: a saved answer to another request isn't used, an open request stays open,
    // and neither is sent a second time.
    QByteArray older;
    for (const QByteArray& line : readBytes(cp).split('\n')) {
        auto j = Json::parse(line.trimmed().toStdString());
        if (!j.ok()) continue;
        Json l = j.value();
        const bool second = l["key"].asString().rfind(keys[1] + "#", 0) == 0;
        if (l["event"].asString() == "answer" && second) continue;  // the second request was still open
        if (l.contains("request_hash")) l["request_hash"] = std::string(64, 'a');
        older += QByteArray::fromStdString(l.dump()) + "\n";
    }
    QVERIFY(writeBytes(cp, older));
    const QString later = fresh("after");
    run(localMock(later, "plan_only", "window_ok", twoKeys()) + QStringList{"--checkpoint", cp});
    QCOMPARE(sends(), std::int64_t(0));
    QCOMPARE(readJson(later + "/result.json")["generation"]["uncertain"].asInt(), std::int64_t(1));
}

// US7 (FR-014).
void TestFscRecords::usageRows() {
    const QByteArray header =
        "request_id\tlane\tbound_version\te_micro_usd\tinput\tcache_read\tcache_write_5m\tcache_write_1h\toutput\tsize_tier\tservice_tier\tpriority_"
        "tier\tbatch_tier\tfees";
    const QString out = fresh("usage"), cp = fresh("usage.jsonl"), file = out + "/usage.tsv";
    QCOMPARE(run(ringMock(ring(), out, "window_ok", twoKeys(), "5") + QStringList{"--checkpoint", cp}), 0);
    const QByteArray written = readBytes(file);
    QList<QByteArray> rows = written.trimmed().split('\n');
    QCOMPARE(rows.size(), 3);
    QCOMPARE(rows[0], header);
    std::vector<std::int64_t> worst;
    for (const auto& l : readLines(out + "/wire.jsonl"))
        if (l["event"].asString() == "dispatch") worst.push_back(static_cast<std::int64_t>(std::ceil(l["worst_usd"].asDouble() * 1e6 - 1e-6)));
    QCOMPARE(worst.size(), std::size_t(2));
    std::set<QByteArray> ids;
    for (int i = 1; i < 3; ++i) {
        const auto cells = rows[i].split('\t');
        QCOMPARE(cells.size(), 14);
        ids.insert(cells[0]);
        QCOMPARE(cells[1], QByteArray("fullsong"));
        QCOMPARE(cells[3].toLongLong(), static_cast<qlonglong>(worst[static_cast<std::size_t>(i) - 1]));
        QCOMPARE(cells[4], QByteArray("100"));
        QCOMPARE(cells[8], QByteArray("20"));
        QCOMPARE(cells[10], QByteArray("standard"));
    }
    QCOMPARE(ids.size(), std::size_t(2));
    // The rerun replays both answers: no new row, the earlier rows stay.
    QCOMPARE(run(ringMock(ring(), out, "window_ok", twoKeys(), "5") + QStringList{"--checkpoint", cp}), 0);
    QCOMPARE(sends(), std::int64_t(0));
    QCOMPARE(readBytes(file), written);
    // A request that timed out reports nothing: its cells are "-", never 0.
    const QString timedOut = fresh("usage-timeout");
    run(setOption(ringMock(ring(), timedOut, "window_uncertain", twoKeys(), "5"), "--repairs", "0"));
    rows = readBytes(timedOut + "/usage.tsv").trimmed().split('\n');
    QCOMPARE(rows.size(), 3);
    const auto cells = rows[2].split('\t');
    QCOMPARE(cells.size(), 14);
    QVERIFY(cells[3].toLongLong() > 0);
    for (int i = 4; i < 14; ++i) QCOMPARE(cells[i], QByteArray("-"));
    // A process stopped with the request outstanding left only its dispatch line (planted here): the next run in the
    // folder adds its row with the reserved bound and no reported usage.
    const QString stopped = fresh("usage-stopped");
    QVERIFY(QDir().mkpath(stopped));
    QVERIFY(writeBytes(stopped + "/wire.jsonl", "{\"event\":\"dispatch\",\"id\":\"run#1@planted\",\"worst_usd\":0.012345}\n"));
    QCOMPARE(run(ringMock(ring(), stopped, "window_ok", oneKey(), "5")), 0);
    rows = readBytes(stopped + "/usage.tsv").trimmed().split('\n');
    QCOMPARE(rows.size(), 3);
    QCOMPARE(rows[0], header);
    QCOMPARE(rows[1], QByteArray("run#1@planted\tfullsong\twire-worst/1\t12345\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-"));
    // A local run has no price and no usage file.
    const QString local = fresh("usage-local");
    QCOMPARE(run(localMock(local, "plan_only", "window_ok", oneKey())), 0);
    QVERIFY(!QFileInfo::exists(local + "/usage.tsv"));
}

// US8 (FR-015).
void TestFscRecords::pause() {
    const QString whole = fresh("pause-whole");
    QCOMPARE(run(localMock(whole, "plan_only", "window_ok", twoKeys())), 0);
    const QString wholeHash = strOf(readJson(whole + "/result.json")["final"]["score_hash"]);
    const QString cp = fresh("pause.jsonl"), marker = fresh("pause-marker");
    auto args = [&](const QString& out) { return localMock(out, "plan_only", "window_ok", twoKeys()) + QStringList{"--checkpoint", cp, "--pause-file", marker}; };

    // The file exists before the start: nothing is sent.
    QVERIFY(writeBytes(marker, "pause"));
    const QString out1 = fresh("pause-before");
    QCOMPARE(run(args(out1)), 3);
    QCOMPARE(sends(), std::int64_t(0));
    Json r = readJson(out1 + "/result.json");
    QCOMPARE(strOf(r["generation"]["error"]), QString("real.paused"));
    QVERIFY(r["pause"]["paused"].asBool());
    QCOMPARE(strOf(r["pause"]["restart_window"]), key(0));
    QCOMPARE(r["pause"]["windows_done"].asInt(), std::int64_t(0));
    QCOMPARE(countEvents(cp, "dispatch"), 0);
    QVERIFY(QFile::remove(marker));

    // The file appears while the first window is being answered: that answer is saved, the next window does not start.
    {
        const HookGuard hook([&](int n) {
            if (n == 1) writeBytes(marker, "pause");
        });
        const QString out2 = fresh("pause-during");
        QCOMPARE(run(args(out2)), 3);
        QCOMPARE(sends(), std::int64_t(1));
        r = readJson(out2 + "/result.json");
        QCOMPARE(strOf(r["generation"]["status"]), QString("partial"));
        QCOMPARE(strOf(r["pause"]["restart_window"]), key(1));
        QCOMPARE(r["pause"]["windows_done"].asInt(), std::int64_t(1));
        QCOMPARE(countEvents(cp, "paused"), 2);  // one per paused run
        QCOMPARE(countEvents(cp, "answer"), 1);
    }
    // While the file exists a rerun sends nothing; once it is gone the song is the uninterrupted one.
    QCOMPARE(run(args(fresh("pause-still"))), 3);
    QCOMPARE(sends(), std::int64_t(0));
    QVERIFY(QFile::remove(marker));
    const QString out3 = fresh("pause-continued");
    QCOMPARE(run(args(out3)), 0);
    QCOMPARE(sends(), std::int64_t(1));
    r = readJson(out3 + "/result.json");
    QVERIFY(!r["pause"]["paused"].asBool());
    QCOMPARE(strOf(r["final"]["score_hash"]), wholeHash);

    // An uncertain request stays uncertain through a pause.
    const QString cp2 = fresh("pause-unc.jsonl");
    auto uncertain = [&](const QString& script) {
        return localMock(fresh("pause-unc"), "plan_only", script, twoKeys()) + QStringList{"--checkpoint", cp2, "--pause-file", marker};
    };
    run(uncertain("window_uncertain"));
    const int dispatched = countEvents(cp2, "dispatch");
    QVERIFY(writeBytes(marker, "pause"));
    run(uncertain("window_ok"));
    QCOMPARE(sends(), std::int64_t(0));
    QVERIFY(QFile::remove(marker));
    run(uncertain("window_ok"));
    QCOMPARE(sends(), std::int64_t(0));
    QCOMPARE(countEvents(cp2, "dispatch"), dispatched);

    // Refused without a checkpoint and on the Claude Code CLI backend.
    QCOMPARE(run(localMock(fresh("pause-no-cp"), "plan_only", "window_ok", oneKey()) + QStringList{"--pause-file", marker}), 2);
    QVERIFY(spyZero());
    const QString cli = fresh("pause-cli");
    QCOMPARE(run({"--provider", "claude", "--mock", "yes", "--backend", "cli", "--cli-program", QStringLiteral(MG_FAKE_CLAUDE),
                  "--cli-program-args", QStringLiteral(MG_FAKE_CLAUDE_PROGRAM), "--cli-version", "0.0.0-fake (test)", "--windows", oneKey(), "--checkpoint",
                  fresh("pause-cli.jsonl"), "--pause-file", marker, "--out", cli}),
             2);
    QVERIFY(spyZero());
    QVERIFY(!QFileInfo::exists(cli + "/result.json"));
}

// US9 (FR-016..FR-018).
void TestFscRecords::summary() {
    const QString root = fresh("summary-songs");
    const QString a = fresh("cell-a"), b = fresh("cell-b"), cp = fresh("cell-b.jsonl");
    const QStringList runB = localMock(b, "tool_use", "window_tools", twoKeys()) + QStringList{"--songs-root", root, "--checkpoint", cp};
    QCOMPARE(run(localMock(a, "plan_only", "window_ok", twoKeys()) + QStringList{"--songs-root", root}), 0);
    QCOMPARE(run(runB), 0);
    const QString cells = fresh("cells.tsv"), file = fresh("summary.json");
    QVERIFY(writeBytes(cells, ("a\tlocal\t" + a + "\nb\tlocal\t" + b + "\nc\tlocal\t" + fresh("never-run") + "\n").toUtf8()));
    const QStringList args = {"--cells", cells, "--out", file, "--songs-root", root};
    QCOMPARE(run(args, "fullsong-summary"), 0);
    QVERIFY(spyZero());
    Json s = readJson(file);
    QCOMPARE(s["cells"].asArray().size(), std::size_t(3));
    QCOMPARE(s["unrun"].asInt(), std::int64_t(1));
    QCOMPARE(strOf(s["cells"].asArray()[2]["status"]), QString("unrun"));
    QCOMPARE(s["routes"]["local"]["planned"].asInt(), std::int64_t(3));
    QCOMPARE(s["routes"]["local"]["qualified"].asInt(), std::int64_t(2));
    QCOMPARE(s["routes"]["local"]["completion_rate"].asDouble(), 2.0 / 3.0);

    // One changed byte in the kept song of cell b.
    const Json before = readJson(b + "/result.json");
    const QString mid = root + "/" + strOf(before["final"]["song_file"]);
    QByteArray bytes = readBytes(mid);
    QVERIFY(!bytes.isEmpty());
    bytes.back() = static_cast<char>(bytes.back() ^ 1);
    QVERIFY(writeBytes(mid, bytes));
    QCOMPARE(run(args, "fullsong-summary"), 5);
    s = readJson(file);
    QCOMPARE(strOf(s["cells"].asArray()[1]["check"]), QString("sha256_mismatch"));
    QCOMPARE(s["routes"]["local"]["qualified"].asInt(), std::int64_t(1));

    // The songs folder is lost: the saved answers rebuild the same song with nothing sent.
    QVERIFY(QDir(root).removeRecursively());
    QCOMPARE(run(runB), 0);
    QCOMPARE(sends(), std::int64_t(0));
    const Json again = readJson(b + "/result.json");
    QCOMPARE(strOf(again["final"]["song_sha256"]), strOf(before["final"]["song_sha256"]));
    QCOMPARE(sha(readBytes(root + "/" + strOf(again["final"]["song_file"]))), strOf(before["final"]["song_sha256"]));

    // A bad list writes nothing.
    const QString bad = fresh("bad.tsv"), unwritten = fresh("unwritten.json");
    QVERIFY(writeBytes(bad, "a\tlocal\n"));
    QCOMPARE(run({"--cells", bad, "--out", unwritten}, "fullsong-summary"), 2);
    QCOMPARE(run({"--cells", fresh("no-list.tsv"), "--out", unwritten}, "fullsong-summary"), 2);
    QVERIFY(!QFileInfo::exists(unwritten));
}

// FR-019, FR-020, FR-023: a planted failure in each file. Every run has two windows, so 2 requests without a failure.
void TestFscRecords::writeFailures() {
    using Fault = platform::AppendFault;
    auto args = [](const QString& ledger, const QString& out, const QString& cp) {
        return ringMock(ledger, out, "window_ok", twoKeys(), "5") + QStringList{"--checkpoint", cp};
    };
    auto stopped = [](const QString& out) {
        const Json r = readJson(out + "/result.json");
        return r["stop_reason"].asString() == "real.record_write" && r["generation"]["error"].asString() == "real.record_write";
    };
    // Before the send: one of the three dispatch lines fails, nothing is sent. When the line is known not to have led to
    // a send, the next run sends both requests; a cut-off checkpoint line may have been sent and is never sent again.
    for (const QString file : {"checkpoint", "wire.jsonl", "r6-share-research.jsonl"})
        for (const Fault fault : {Fault::Open, Fault::ShortWrite, Fault::Flush, Fault::DiskFull}) {
            const QByteArray name = QString("%1, fault %2").arg(file).arg(static_cast<int>(fault)).toUtf8();
            const QString ledger = ring(), out = fresh("before"), cp = fresh("checkpoint");
            {
                const PlantedFault planted(file, "dispatch", fault);
                QVERIFY2(run(args(ledger, out, cp)) == 3, name.constData());
            }
            QVERIFY2(sends() == 0, name.constData());
            QVERIFY2(stopped(out), name.constData());
            QVERIFY2(!QFileInfo::exists(out + "/usage.tsv"), name.constData());
            QVERIFY2(mgrv::testing::spendTotalMicrosOf(spendOf(ledger)) == 0, name.constData());
            const int again = run(args(ledger, out, cp));
            if (file == "checkpoint" && (fault == Fault::ShortWrite || fault == Fault::Flush)) {  // the line may be on disk
                QVERIFY2(sends() <= 1, name.constData());
            } else {
                QVERIFY2(again == 0, name.constData());
                QVERIFY2(sends() == 2, name.constData());
            }
        }
    // After the first answer: the other files are still written and the second request is not sent.
    const std::vector<std::pair<QString, const char*>> after = {
        {"checkpoint", "answer"}, {"wire.jsonl", "result"}, {"r6-share-research.jsonl", "result"}, {"usage.tsv", ""}};
    for (const auto& [file, event] : after) {
        const QByteArray name = file.toUtf8();
        const QString ledger = ring(), out = fresh("after"), cp = fresh("checkpoint"), spend = spendOf(ledger);
        {
            const PlantedFault planted(file, event, Fault::DiskFull);
            QVERIFY2(run(args(ledger, out, cp)) == 3, name.constData());
        }
        QVERIFY2(sends() == 1, name.constData());
        QVERIFY2(stopped(out), name.constData());
        QCOMPARE(countEvents(cp, "answer"), file == "checkpoint" ? 0 : 1);
        QCOMPARE(countEvents(out + "/wire.jsonl", "result"), file == "wire.jsonl" ? 0 : 1);
        QCOMPARE(countEvents(spend, "result"), file == "r6-share-research.jsonl" ? 0 : 1);
        QCOMPARE(QFileInfo::exists(out + "/usage.tsv"), file != "usage.tsv");
        QCOMPARE(readLines(out + "/records/answers.jsonl").size(), std::size_t(1));
        const QByteArray earlier = readBytes(out + "/result.json"), spendBytes = readBytes(spend);
        const int again = run(args(ledger, out, cp));
        if (file == "r6-share-research.jsonl") {  // the spend file holds the worst case, the journal the charge
            QCOMPARE(again, 3);
            QCOMPARE(sends(), std::int64_t(0));
            QCOMPARE(readBytes(spend), spendBytes);
            QCOMPARE(readBytes(out + "/result.json"), earlier);
            continue;
        }
        QCOMPARE(sends(), std::int64_t(1));  // the second request only
        QCOMPARE(readBytes(out + "/result-1.json"), earlier);
        QCOMPARE(readJson(out + "/result.json")["generation"]["uncertain"].asInt(), std::int64_t(file == "checkpoint" ? 1 : 0));
        const QList<QByteArray> rows = readBytes(out + "/usage.tsv").trimmed().split('\n');
        QCOMPARE(rows.size(), 3);  // the header and one row per request; a lost row is filled from the request log
        for (int i = 1; i < 3; ++i) {
            QCOMPARE(rows[i].split('\t').at(4), QByteArray("100"));
            QCOMPARE(rows[i].split('\t').at(8), QByteArray("20"));
        }
    }
    // A new usage file cut off in its header is taken away; a cut-off row is followed by a complete one.
    {
        const QString ledger = ring(), out = fresh("short-row"), cp = fresh("checkpoint");
        {
            const PlantedFault planted("usage.tsv", "", Fault::ShortWrite);
            QCOMPARE(run(args(ledger, out, cp)), 3);
        }
        QVERIFY(!QFileInfo::exists(out + "/usage.tsv"));
        QCOMPARE(run(args(ledger, out, cp)), 0);
        const QByteArray rows = readBytes(out + "/usage.tsv");
        QCOMPARE(rows.trimmed().split('\n').size(), 3);
        QVERIFY(writeBytes(out + "/usage.tsv", rows.left(rows.size() - 8)));
        QCOMPARE(run(args(ledger, out, cp)), 0);
        QCOMPARE(sends(), std::int64_t(0));
        int whole = 0;
        for (const QByteArray& row : readBytes(out + "/usage.tsv").split('\n')) whole += row.count('\t') == 13 && !row.startsWith("request_id") ? 1 : 0;
        QCOMPARE(whole, 2);
    }
    // The kept song and result.json: every request was answered, the exit code says what is missing, and the next run
    // writes the files from the saved answers.
    for (const QString file : {".mid", "result.json"}) {
        const QString ledger = ring(), out = fresh("files"), cp = fresh("checkpoint");
        {
            const PlantedFault planted(file, "", Fault::DiskFull);
            QCOMPARE(run(args(ledger, out, cp)), 3);
        }
        QCOMPARE(sends(), std::int64_t(2));
        if (file == ".mid") {
            QVERIFY(stopped(out));
            QVERIFY(!readJson(out + "/result.json")["final"]["song_kept"].asBool());
        } else {
            QVERIFY(!QFileInfo::exists(out + "/result.json"));
        }
        QCOMPARE(run(args(ledger, out, cp)), 0);
        QCOMPARE(sends(), std::int64_t(0));
        QVERIFY(readJson(out + "/result.json")["final"]["song_kept"].asBool());
    }
    QVERIFY(noTransport());
}

// MG-5372 US2: a kept song, or its records file, that can't be entered in the songs index stays on the disk and is named, at
// once and in the last line of the run.
void TestFscRecords::indexFailureNamesSong() {
    using Fault = platform::AppendFault;
    const auto only = [](const QString& root, const QString& pattern) {  // the one file of that name under root
        QStringList found;
        QDirIterator it(root, QStringList{pattern}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) found << it.next();
        return found.size() == 1 ? found.front() : QString();
    };
    // A run without a failure: how many requests it sends, and the bytes of its song.
    const QString whole = fresh("whole");
    int wanted = 0;
    {
        const HookGuard counting([&wanted](int) { ++wanted; });
        QCOMPARE(run(localMock(whole, "plan_only", "window_ok", twoKeys())), 0);
    }
    const QByteArray song = readBytes(only(songsRoot(whole), "*.mid"));
    QVERIFY(wanted > 0 && song.startsWith("MThd"));
    struct Case { const char* event; Fault fault; const char* code; };
    for (const Case& c : {Case{"song", Fault::DiskFull, "io.disk_full"}, Case{"song", Fault::Open, "io.open"}, Case{"song", Fault::ShortWrite, "io.write"},
                          Case{"source", Fault::DiskFull, "io.disk_full"}}) {
        const QByteArray name = QByteArray(c.event) + " " + c.code;
        const bool songRow = QByteArray(c.event) == "song";
        const QString out = fresh("index"), printed = fresh("printed");
        int code = -1, sent = 0, late = 0;  // late: requests after the song's file is there, so after the failure too
        {
            const HookGuard counting([&](int) {
                ++sent;
                if (QDirIterator(songsRoot(out), {"*.mid"}, QDir::Files, QDirIterator::Subdirectories).hasNext()) ++late;
            });
            const PlantedFault planted("index.csv", c.event, c.fault);
            const mgtest::PrintedText capture(printed.toStdString());
            code = run(localMock(out, "plan_only", "window_ok", twoKeys()));
        }
        const QByteArray text = readBytes(printed);
        QVERIFY2(code == 3, (name + ": " + text).constData());
        const QString mid = only(songsRoot(out), "*.mid"), records = only(songsRoot(out), "*.records.json");
        QVERIFY2(!mid.isEmpty() && readBytes(mid) == song, name.constData());
        QCOMPARE(late, 0);
        QCOMPARE(sent, wanted);
        QVERIFY2(only(songsRoot(out), "*.mgproj").size() > 0 && records.isEmpty() == songRow, name.constData());
        const QString named = songRow ? mid : records;
        const QByteArray place = (QFileInfo(named).dir().dirName() + "/" + QFileInfo(named).fileName()).toUtf8();
        const QByteArray what = songRow ? "song " : "file ";
        QVERIFY2(text.contains("real.record_write: index.csv: could not be written (" + QByteArray(c.code) + "); the " + what + place +
                               " is kept but not listed"), (name + ": " + text).constData());
        QVERIFY2(text.contains("real.record_write: not written: index.csv (" + what + place + "); no further request was sent after that"),
                 (name + ": " + text).constData());
        QCOMPARE(readJson(out + "/result.json")["final"]["song_kept"].asBool(), !songRow);
    }
    // The songs folder can't be made: said once, with the song that isn't kept.
    const QString blocked = fresh("blocked"), out = fresh("blocked-run"), printed = fresh("printed");
    QVERIFY(writeBytes(blocked, "not a folder"));
    int code = -1;
    {
        const mgtest::PrintedText capture(printed.toStdString());
        code = run(localMock(out, "plan_only", "window_ok", oneKey()) + QStringList{"--songs-root", blocked});
    }
    const QByteArray text = readBytes(printed);
    QCOMPARE(code, 3);
    QVERIFY2(text.count("the songs folder could not be made; the song ") == 1 && text.contains(".mid is not kept"), text.constData());
    QVERIFY(noTransport());
}

// MG-5372 US3: runs of one experiment that start in the same second and take their folder at the same moment have one each.
void TestFscRecords::sameSecondFolders() {
    constexpr int kStarts = 8;
    const QString utc = "20261201T000000Z";
    for (int round = 0; round < 50; ++round) {
        const QString root = fresh("same-second");
        std::atomic<int> ready{0};
        std::vector<QString> folders(kStarts);
        std::vector<std::thread> starts;
        for (int i = 0; i < kStarts; ++i)
            starts.emplace_back([&, i] {
                ++ready;
                while (ready < kStarts) std::this_thread::yield();
                folders[static_cast<std::size_t>(i)] = mgrv::testing::songsRunFolder(root, "fullsong", utc);
            });
        for (auto& t : starts) t.join();
        std::set<QString> own;
        for (const QString& f : folders) {
            QVERIFY2(QFileInfo(f).isDir(), qPrintable(f));
            own.insert(QFileInfo(f).fileName());
        }
        QVERIFY2(own.size() == static_cast<std::size_t>(kStarts), qPrintable(QString("round %1: %2 folders for %3 starts").arg(round).arg(own.size()).arg(kStarts)));
        QVERIFY(own.count(utc) && own.count(utc + "-2"));
    }
    // Two runs start together, and none of the folders above theirs is there yet: each makes them, and each has its own.
    for (int round = 0; round < 200; ++round) {
        const QString root = fresh("two-starts") + "/a/b/c";
        std::atomic<int> ready{0};
        QString folders[2];
        std::thread other([&] {
            ++ready;
            while (ready < 2) std::this_thread::yield();
            folders[1] = mgrv::testing::songsRunFolder(root, "fullsong", utc);
        });
        ++ready;
        while (ready < 2) std::this_thread::yield();
        folders[0] = mgrv::testing::songsRunFolder(root, "fullsong", utc);
        other.join();
        QVERIFY2(QFileInfo(folders[0]).isDir() && QFileInfo(folders[1]).isDir() && folders[0] != folders[1],
                 qPrintable(QString("round %1: '%2' and '%3'").arg(round).arg(folders[0], folders[1])));
    }
    // A folder that is there stays as it is, and the run gets the next number.
    const QString root = fresh("taken");
    QVERIFY(QDir().mkpath(root + "/fullsong/" + utc) && writeBytes(root + "/fullsong/" + utc + "/index.csv", "earlier"));
    QCOMPARE(QFileInfo(mgrv::testing::songsRunFolder(root, "fullsong", utc)).fileName(), utc + "-2");
    QCOMPARE(readBytes(root + "/fullsong/" + utc + "/index.csv"), QByteArray("earlier"));
    // No folder can be made there: an answer, no endless search.
    const QString file = fresh("file");
    QVERIFY(writeBytes(file, "not a folder"));
    QVERIFY(mgrv::testing::songsRunFolder(file, "fullsong", utc).isEmpty());
}

// FR-019 (cut-off checkpoint lines) and FR-021 (the spend file against its budget journal).
void TestFscRecords::startCheck() {
    // A process stopped with its first request outstanding, and the dispatch line cut off at several places. The request
    // is never sent again; when its name cannot be read, no request is.
    const QString cp = fresh("cut.jsonl");
    QCOMPARE(runChild(localMock(fresh("cut"), "plan_only", "window_ok", twoKeys()) + QStringList{"--checkpoint", cp, "--kill-send", "1", "--kill-ms", "20"}), 99);
    const QByteArray whole = readBytes(cp).trimmed();
    const qsizetype start = whole.lastIndexOf('\n') + 1;
    const QByteArray head = whole.left(start), line = whole.mid(start);
    QVERIFY(line.startsWith("{\"event\":\"dispatch\",\"key\":\""));
    const qsizetype name = line.indexOf("\"key\":\"") + 7;
    const QString sent = line.mid(name).startsWith(key(0).toUtf8()) ? key(0) : key(1);
    const std::string otherKey = QString((sent == key(0) ? key(1) : key(0)) + "#1").toStdString();
    for (const qsizetype length : {qsizetype(1), qsizetype(10), name, name + 3, name + sent.size(), line.size() - 1}) {
        const QString file = fresh("cut-line.jsonl");
        QVERIFY(writeBytes(file, head + line.left(length)));
        run(localMock(fresh("cut-run"), "plan_only", "window_ok", twoKeys()) + QStringList{"--checkpoint", file});
        QVERIFY2(sends() <= (length > name ? 1 : 0), qPrintable(QString::number(length)));
        for (const auto& l : readLines(file))
            if (l["event"].asString() == "dispatch") QCOMPARE(l["key"].asString(), otherKey);
    }
    // An earlier version wrote the next line right behind the cut-off one: both requests are uncertain.
    const QString glued = fresh("glued.jsonl");
    QVERIFY(writeBytes(glued, head + line.left(name + sent.size()) + "{\"event\":\"dispatch\",\"key\":\"" + QByteArray::fromStdString(otherKey) + "\"}\n"));
    run(localMock(fresh("glued-run"), "plan_only", "window_ok", twoKeys()) + QStringList{"--checkpoint", glued});
    QCOMPARE(sends(), std::int64_t(0));

    // The spend file and the journal of one run agree. With one more charge in the spend file the next run is refused
    // before anything is built, and neither file changes.
    const QString ledger = ring(), spend = spendOf(ledger);
    QCOMPARE(run(ringMock(ledger, fresh("agree"), "window_ok", oneKey(), "5")), 0);
    QCOMPARE(run(ringMock(ledger, fresh("agree"), "window_ok", oneKey(), "5")), 0);
    const QByteArray spendBytes = readBytes(spend), journalBytes = readBytes(spend + ".journal");
    QVERIFY(!journalBytes.isEmpty());
    const QByteArray changed = spendBytes + "{\"event\":\"dispatch\",\"id\":\"planted\",\"worst_usd\":0.5}\n";
    QVERIFY(writeBytes(spend, changed));
    const QString refused = fresh("disagree");
    QCOMPARE(run(ringMock(ledger, refused, "window_ok", oneKey(), "5")), 3);
    QVERIFY(spyZero());
    QVERIFY(!QFileInfo::exists(refused + "/result.json"));
    QCOMPARE(readBytes(spend), changed);
    QCOMPARE(readBytes(spend + ".journal"), journalBytes);
    // The same when the result line is missing, so that the spend file still counts the worst case.
    const QString behind = ring();
    QCOMPARE(run(ringMock(behind, fresh("behind"), "window_ok", oneKey(), "5")), 0);
    const QByteArray full = readBytes(spendOf(behind)).trimmed();
    QVERIFY(writeBytes(spendOf(behind), full.left(full.lastIndexOf('\n') + 1)));
    QCOMPARE(run(ringMock(behind, fresh("behind"), "window_ok", oneKey(), "5")), 3);
    QVERIFY(spyZero());
}

void TestFscRecords::reconcile() {
    const auto openJournal = [](const QString& spend) { return ai::BudgetJournal::open(std::filesystem::path((spend + ".journal").toStdWString())); };
    const auto journalMicros = [&](const QString& spend) -> std::int64_t {
        auto journal = openJournal(spend);
        const auto totals = journal.ok() ? journal.value().readOut() : Result<ai::JournalReadOut>(journal.error());
        return totals.ok() ? totals.value().global.settled + totals.value().global.held + totals.value().global.reserved : -1;
    };
    const auto book = [](const QString& spend, const QString& request) {
        return run({"--mock", "yes", "--spend-file", spend, "--reconcile-spend", request}, "spend-total");
    };
    const auto paid = [&](const QString& ledger) { return run(ringMock(ledger, fresh("reconcile"), "window_ok", oneKey(), "5")); };
    // The names on the journal's reservation lines, in order.
    const auto names = [](const QString& spend) {
        QStringList out;
        for (const auto& l : readLines(spend + ".journal"))
            if (l["event"].asString() == "reserve") out << strOf(l["request"]);
        return out;
    };
    // One planted difference: the start is refused and changes nothing; a wrong name changes nothing; the named command
    // adds lines only, both files then hold `expected`, the command finds nothing more and the next start is accepted.
    const auto check = [&](const QString& ledger, const QStringList& requests, std::int64_t expected) {
        const QString spend = spendOf(ledger);
        const QByteArray spendBefore = readBytes(spend), journalBefore = readBytes(spend + ".journal");
        const bool existed = QFileInfo::exists(spend);
        QCOMPARE(paid(ledger), 3);
        QVERIFY(spyZero());
        QCOMPARE(book(spend, "no-such-request"), 3);
        QCOMPARE(QFileInfo::exists(spend), existed);
        QCOMPARE(readBytes(spend), spendBefore);
        QCOMPARE(readBytes(spend + ".journal"), journalBefore);
        for (const QString& request : requests) QCOMPARE(book(spend, request), 0);
        QVERIFY(readBytes(spend).startsWith(spendBefore));
        QVERIFY(readBytes(spend + ".journal").startsWith(journalBefore));
        QCOMPARE(mgrv::testing::spendTotalMicrosOf(spend), expected);
        QCOMPARE(journalMicros(spend), expected);
        QCOMPARE(book(spend, requests.first()), 3);
        QCOMPARE(paid(ledger), 0);
    };
    const auto withoutLastLines = [](const QByteArray& bytes, int lines) {
        QByteArray rest = bytes.trimmed();
        for (int i = 0; i < lines; ++i) rest = rest.left(rest.lastIndexOf('\n')).trimmed();
        return rest + "\n";
    };

    // 1. The result line was lost: the spend file holds the worst case, the journal the charge.
    const QString lost = ring(), lostSpend = spendOf(lost);
    QCOMPARE(paid(lost), 0);
    QVERIFY(!names(lostSpend).isEmpty() && !names(lostSpend).last().isEmpty());
    QVERIFY(writeBytes(lostSpend, withoutLastLines(readBytes(lostSpend), 1)));
    const std::int64_t worst = mgrv::testing::spendTotalMicrosOf(lostSpend);
    QVERIFY(worst > journalMicros(lostSpend));
    check(lost, {names(lostSpend).last()}, worst);

    // 2. Stopped between the two reservations: the journal holds a request the spend file never heard of.
    const QString early = ring(), earlySpend = spendOf(early);
    QCOMPARE(paid(early), 0);
    const std::int64_t before = mgrv::testing::spendTotalMicrosOf(earlySpend);
    auto journal = openJournal(earlySpend);
    QVERIFY(journal.ok());
    QVERIFY(journal.value().reserveAndDispatch("share", 1234, ai::PriceStamp{}, std::nullopt, "planted#1").ok());
    check(early, {"planted#1"}, before + 1234);

    // 3. The spend file is gone: never a start from 0. Each request is booked by its name.
    const QString gone = ring(), goneSpend = spendOf(gone);
    QCOMPARE(paid(gone), 0);
    const std::int64_t spent = journalMicros(goneSpend);
    QVERIFY(spent > 0 && QFile::remove(goneSpend));
    check(gone, names(goneSpend), spent);

    // 4. Lines without a name, in either file.
    const QString older = ring(), olderSpend = spendOf(older);
    QCOMPARE(paid(older), 0);
    const std::int64_t sum = mgrv::testing::spendTotalMicrosOf(olderSpend);
    QVERIFY(writeBytes(olderSpend, readBytes(olderSpend) + "{\"event\":\"dispatch\",\"id\":\"planted\",\"worst_usd\":0.5}\n"));
    check(older, {"unlinked"}, sum + 500000);
    const QString more = ring(), moreSpend = spendOf(more);
    QCOMPARE(paid(more), 0);
    const std::int64_t base = mgrv::testing::spendTotalMicrosOf(moreSpend);
    auto moreJournal = openJournal(moreSpend);
    QVERIFY(moreJournal.ok() && moreJournal.value().bookMore("share", 700).ok());
    check(more, {"unlinked"}, base + 700);

    // 5. No journal file: nothing to settle and nothing written; the next run starts a new one from the spend file's sum.
    const QString bare = ring(), bareSpend = spendOf(bare);
    QCOMPARE(paid(bare), 0);
    const std::int64_t known = mgrv::testing::spendTotalMicrosOf(bareSpend);
    const QByteArray bareBytes = readBytes(bareSpend);
    QVERIFY(known > 0 && QFile::remove(bareSpend + ".journal"));
    QCOMPARE(book(bareSpend, "unlinked"), 3);
    QCOMPARE(readBytes(bareSpend), bareBytes);
    QVERIFY(!QFileInfo::exists(bareSpend + ".journal"));
    QCOMPARE(paid(bare), 0);
    QCOMPARE(journalMicros(bareSpend), mgrv::testing::spendTotalMicrosOf(bareSpend));
    QVERIFY(journalMicros(bareSpend) > known);

    // 6. Both values are needed, and the option belongs to this command only.
    QCOMPARE(run({"--mock", "yes", "--reconcile-spend", "planted#1"}, "spend-total"), 2);
    QCOMPARE(run(ringMock(more, fresh("other"), "window_ok", oneKey(), "5") + QStringList{"--reconcile-spend", "unlinked"}), 2);
}

// MG-5239 FR-021, FR-022 (ruling 466): without the lock a run ends with 3, before its start or after its first request.
void TestFscRecords::moneyLock() {
    using Lock = mgrv::testing::BrokenLock;
    const auto back = qScopeGuard([] { mgrv::testing::setLockThatFails(Lock::None); });
    const QString ledger = ring();
    mgrv::testing::setLockThatFails(Lock::Money);
    QString out = fresh("lock");
    const QByteArray ringBefore = readBytes(ledger);
    QCOMPARE(run(ringMock(ledger, out, "window_ok", twoKeys(), "5")), 3);
    QVERIFY(spyZero() && readBytes(ledger) == ringBefore && !QFileInfo::exists(spendOf(ledger)) && !QFileInfo::exists(out + "/result.json"));
    mgrv::testing::setLockThatFails(Lock::None);
    out = fresh("lock");
    {
        const HookGuard hook([](int) { mgrv::testing::setLockThatFails(Lock::Money); });
        QCOMPARE(run(ringMock(ledger, out, "window_ok", twoKeys(), "5")), 3);
    }
    QCOMPARE(sends(), std::int64_t(1));
    QCOMPARE(countEvents(spendOf(ledger), "dispatch"), 1);
    const auto l = ai::loadKeyRingLedger(ledger.toStdString());
    QVERIFY(l.ok() && l.value().combinedSpentMicros() > 0 && l.value().combinedReservedMicros() == 0);
    // With the lock the next run goes on.
    mgrv::testing::setLockThatFails(Lock::None);
    {  // The key list is taken by another program after the first request: the whole run ends with 3 as well (T016).
        const QString taken = ring();
        std::optional<Result<ai::HeldKeyRing>> held;
        const HookGuard hook([&](int) { if (!held) held.emplace(ai::holdKeyRing(taken.toStdString())); });
        QCOMPARE(run(ringMock(taken, fresh("lock"), "window_ok", twoKeys(), "5")), 3);
        QVERIFY(held && held->ok());
        QCOMPARE(sends(), std::int64_t(1));
    }
    QCOMPARE(run(ringMock(ledger, fresh("lock"), "window_ok", twoKeys(), "5")), 0);
}

// MG-5239 FR-024, FR-025 (ruling 469): Sonnet was asked for. After a dearer model's answer nothing more is sent, the answer is kept, and the
// run ends with 3, also when it was the last one.
void TestFscRecords::otherModel() {
    const auto back = qScopeGuard([] { mgrv::testing::setMockAnswerModel({}); });
    QByteArray text;
    const auto go = [&](const QString& asked, const char* answers, const QString& windows, QString& out) {
        mgrv::testing::setMockAnswerModel(answers);
        out = fresh("other");
        const QString printed = fresh("printed");
        int code = -1;
        {
            const mgtest::PrintedText capture(printed.toStdString());
            code = run(setOption(ringMock(ring(), out, "window_ok", windows, "5"), "--model", asked));
        }
        text = readBytes(printed);
        return code;
    };
    QString out;
    QCOMPARE(go("claude-sonnet-5-5", "", twoKeys(), out), 0);
    const std::int64_t whole = sends();
    QVERIFY(whole > 1);
    QCOMPARE(go("claude-sonnet-5-5", "claude-opus-5-5", twoKeys(), out), 3);
    QCOMPARE(sends(), std::int64_t(1));
    QVERIFY2(text.count("this run asked for claude-sonnet-5-5, and claude-opus-5-5 answered, which costs more. ") == 1, text.constData());
    QCOMPARE(go("claude-sonnet-5-5", "claude-invented-9", twoKeys(), out), 3);
    QCOMPARE(sends(), std::int64_t(1));
    QVERIFY2(text.count("claude-invented-9 answered: cost unknown. ") == 1, text.constData());
    // One window needs one request: the song is there, and still the run ends with 3.
    QCOMPARE(go("claude-sonnet-5-5", "", oneKey(), out), 0);
    QCOMPARE(sends(), std::int64_t(1));
    QCOMPARE(go("claude-sonnet-5-5", "claude-opus-5-5", oneKey(), out), 3);
    QVERIFY(QFileInfo::exists(midOf(out, readJson(out + "/result.json"))));
    // A cheaper model: each next request is reserved at the higher price that was asked for, so the run goes on.
    QCOMPARE(go("claude-opus-5-5", "claude-sonnet-5-5", twoKeys(), out), 0);
    QCOMPARE(sends(), whole);
}

// MG-5239 FR-027 (ruling 469): amounts that earlier runs couldn't book on their keys, in the files of two shares. The next run books
// them once, before anything else, or it doesn't start.
void TestFscRecords::missingAmount() {
    const QString ledger = ring(), control = ring(), folder = QFileInfo(ledger).absolutePath();
    const auto spent = [](const QString& file, const char* label) {
        const auto l = ai::loadKeyRingLedger(file.toStdString());
        return l.ok() && l.value().find(label) ? l.value().find(label)->spentMicros : std::int64_t(-1);
    };
    // A request that went out on `key`: the client's own worst case is a little above what was reserved on the key.
    const auto sent = [](const char* id, const char* key) {
        return QByteArray(R"({"event":"dispatch","id":")") + id + R"(","worst_usd":0.011,"key":")" + key + "\",\"key_worst_usd\":0.01}\n";
    };
    const auto result = [](const char* id, const char* rest) { return QByteArray(R"({"event":"result","id":")") + id + "\"," + rest + "}\n"; };
    const QByteArray own = sent("m1", "k1") + result("m1", R"("charged_usd":0.51,"key_missing_usd":0.5)") + R"({"event":"key_booked","id":"m1","key":"k1","booked_usd":0.5})" + "\n" +
                           sent("m2", "k1") + result("m2", R"("charged_usd":0.26,"key_missing_usd":0.25)") +
                           sent("m5", "k1") + result("m5", R"("charged_usd":0.04,"reconciled":true)") +  // a person's correction: 0.03 above the key's reservation
                           sent("m6", "k1") + result("m6", R"("charged_usd":0.011)") +                    // the client's own worst case: nothing is missing
                           sent("m7", "k1") +                                                              // no answer: the key keeps the reservation
                           sent("m8", "k1") + result("m8", R"("charged_usd":0.21,"key_missing_usd":0.2)") + R"({"event":"key_booked","id":"m8","key":"k1","booked_usd":0.15})" + "\n";
    const QByteArray other = sent("m3", "k2") + result("m3", R"("charged_usd":0.135001,"key_missing_usd":0.125001)");
    const QString engineering = folder + "/r6-share-engineering.jsonl";
    QVERIFY(writeBytes(spendOf(ledger), own) && writeBytes(engineering, other));
    QByteArray text;
    const auto go = [&](const QString& file) {
        const QString printed = fresh("printed");
        int code = -1;
        {
            const mgtest::PrintedText capture(printed.toStdString());
            code = run(ringMock(file, fresh("missing"), "window_ok", oneKey(), "5"));
        }
        text = readBytes(printed);
        return code;
    };
    {
        const auto held = ai::holdKeyRing(ledger.toStdString());
        QVERIFY(held.ok());
        QCOMPARE(go(ledger), 3);
        QVERIFY(spyZero());
        QVERIFY2(text.contains("real.key_amount_missing: ") && text.contains("USD that an earlier answer cost are not yet counted on key \"k") &&
                     text.contains("another program is using the key list. No key was read and nothing was sent"), text.constData());
        QVERIFY(readBytes(spendOf(ledger)) == own && readBytes(engineering) == other);
    }
    // A dry run sends nothing and books nothing.
    run(ringMock(ledger, fresh("missing"), "window_ok", oneKey(), "5") + QStringList{"--dry-run", "yes"});
    QVERIFY(spent(ledger, "k1") == 0 && readBytes(engineering) == other);
    for (int i = 0; i < 2; ++i) {  // booked at the first start, not again at the second
        QCOMPARE(go(control), 0);
        QCOMPARE(go(ledger), 0);
        QCOMPARE(spent(ledger, "k1"), spent(control, "k1") + 330'000);  // m2, m5 and the rest of m8
        QCOMPARE(spent(ledger, "k2"), spent(control, "k2") + 125'001);
    }
    QCOMPARE(countEvents(spendOf(ledger), "key_booked"), 5);
    QCOMPARE(countEvents(engineering, "key_booked"), 1);
    // A key that the list doesn't hold: nobody can book it, so nothing starts.
    QVERIFY(writeBytes(engineering, sent("m4", "k9") + result("m4", R"("charged_usd":0.010007,"key_missing_usd":0.000007)")));
    QCOMPARE(go(ledger), 3);
    QVERIFY2(spyZero() && text.contains("0.000007 USD that an earlier answer cost are not yet counted on key \"k9\""), text.constData());
}

namespace {
// One request of a run that asks for Sonnet, through the key ring. Opus answers with 100 tokens of input and `output` of output.
std::string dearAnswer(const QString& ledger, const char* share, std::int64_t output) {
    ai::StructuredResponse dear;
    dear.ok = true;
    dear.text = "an invented answer";
    dear.model = "claude-opus-5-5";
    dear.stopReason = ai::StopReason::EndTurn;
    dear.usage = {100, output, 0, 0, true};
    mgrv::testing::setProbeAnswer(dear);
    return mgrv::testing::wireProbe({"--mock", "yes", "--model", "claude-sonnet-5-5", "--share", share, "--key-ring-ledger", ledger, "--now-utc", kMockNowUtc, "--through-ring", "yes",
                                     "--out", QFileInfo(ledger).absolutePath() + "/first-out"}, 1, mgrv::testing::WireProbeMode::Given)[0].code;
}
// The key k1 as it is while a request is under way.
bool onlyReserved(const QString& ledger, std::int64_t micros) {
    auto file = ai::holdKeyRing(ledger.toStdString());
    if (!file.ok()) return false;
    file.value().ledger.find("k1")->spentMicros = 0;
    file.value().ledger.find("k1")->reservedMicros = micros;
    return ai::saveKeyRingLedger(ledger.toStdString(), file.value().ledger).ok();
}
}  // namespace

// MG-5239 FR-027 (ruling 477): the program ended before a dear answer was on its key, and the line about the answer was cut off. The next
// start stops, a person corrects the records, and the run after that books the missing part, once.
void TestFscRecords::missingAfterADamagedLine() {
    const auto go = [&](const QString& ledger) { return run(ringMock(ledger, fresh("cut"), "window_ok", oneKey(), "5")); };
    const auto spent = [](const QString& file) {
        const auto l = ai::loadKeyRingLedger(file.toStdString());
        return l.ok() ? l.value().find("k1")->spentMicros : std::int64_t(-1);
    };
    const QString ledger = ring(), spend = spendOf(ledger), control = ring();
    QCOMPARE(dearAnswer(ledger, "research", 5000), std::string("ok"));  // more output than was reserved
    const std::int64_t whole = spent(ledger);
    Json request, result, booked;
    for (const Json& line : readLines(spend)) {
        const std::string event = line["event"].asString();
        if (event == "dispatch") request = line;
        if (event == "result") result = line;
        if (event == "key_booked") booked = line;
    }
    const auto micros = [](const Json& usd) { return static_cast<std::int64_t>(std::llround(usd.asDouble() * 1e6)); };
    const std::int64_t held = micros(request["key_worst_usd"]), missing = micros(result["key_missing_usd"]);
    QVERIFY(held > 0 && missing > 0 && held + missing == whole);
    QVERIFY(request["key"].asString() == "k1" && booked["id"].asString() == result["id"].asString() && micros(booked["booked_usd"]) == missing);

    // As the program would have left it: the key holds the reservation only, and the answer's line is cut off.
    const QByteArray bytes = readBytes(spend);
    const qsizetype at = bytes.indexOf("{\"event\":\"result\"") >= 0 ? bytes.indexOf("{\"event\":\"result\"") : bytes.indexOf('\n') + 1;
    QVERIFY(writeBytes(spend, bytes.left(at) + bytes.mid(at, 40)));
    QVERIFY(onlyReserved(ledger, held));
    QCOMPARE(go(ledger), 3);
    QVERIFY(spyZero() && spent(ledger) == 0);
    QCOMPARE(run({"--mock", "yes", "--spend-file", spend, "--reconcile-spend", strOf(request["id"])}, "spend-total"), 0);
    for (int i = 0; i < 2; ++i) {
        QCOMPARE(go(control), 0);
        QCOMPARE(go(ledger), 0);
        QCOMPARE(spent(ledger), spent(control) + missing);
    }
}

// MG-5239 FR-027: the program ended between the journal and the line about the answer, so no line is damaged. The answer cost more than was
// reserved on the key and less than the client reserved for itself. A start stops, whichever share's file it is, and after the correction the
// key holds at least what the answer cost.
void TestFscRecords::missingAfterALostLine_data() {
    QTest::addColumn<QString>("share");
    QTest::newRow("the run's own file") << "research";
    QTest::newRow("another share's file") << "engineering";
}
void TestFscRecords::missingAfterALostLine() {
    QFETCH(QString, share);
    const auto spent = [](const QString& file) {
        const auto l = ai::loadKeyRingLedger(file.toStdString());
        return l.ok() ? l.value().find("k1")->spentMicros : std::int64_t(-1);
    };
    const auto micros = [](const Json& usd) { return static_cast<std::int64_t>(std::llround(usd.asDouble() * 1e6)); };
    const QString ledger = ring(), control = ring(), spend = QFileInfo(ledger).absolutePath() + "/r6-share-" + share + ".jsonl";
    QCOMPARE(dearAnswer(ledger, qPrintable(share), 512), std::string("ok"));
    const std::int64_t whole = spent(ledger);
    const Json request = readLines(spend).at(0);
    const std::int64_t held = micros(request["key_worst_usd"]), worst = micros(request["worst_usd"]);
    QVERIFY2(request["event"].asString() == "dispatch" && 0 < held && held < whole && whole < worst, qPrintable(share));
    const QByteArray bytes = readBytes(spend);
    QVERIFY(writeBytes(spend, bytes.left(bytes.indexOf('\n') + 1)) && onlyReserved(ledger, held));

    const auto go = [&](const QString& file) { return run(ringMock(file, fresh("lost"), "window_ok", oneKey(), "5")); };  // a run of "research"
    const QString printed = fresh("printed");
    int code = -1;
    {
        const mgtest::PrintedText capture(printed.toStdString());
        code = go(ledger);
    }
    const QByteArray text = readBytes(printed);
    QVERIFY2(code == 3 && spyZero() && spent(ledger) == 0, qPrintable(share));
    QVERIFY2(text.contains("budget.records_disagree: ") && text.contains("r6-share-" + share.toUtf8() + ".jsonl"), text.constData());
    QCOMPARE(run({"--mock", "yes", "--spend-file", spend, "--reconcile-spend", strOf(request["id"])}, "spend-total"), 0);
    for (int i = 0; i < 2; ++i) {
        QCOMPARE(go(control), 0);
        QCOMPARE(go(ledger), 0);
        QCOMPARE(spent(ledger), spent(control) + worst - held);  // the correction books the client's own worst case
    }
}

// MG-5239 FR-027 (ruling 477): version dcd82139a6 wrote a missing amount in a line of its own only. Such records are still read, and a
// damaged line that can have been one stops the start.
void TestFscRecords::missingInOldRecords() {
    QByteArray text;
    const auto go = [&](const QString& ledger) {
        const QString printed = fresh("printed");
        int code = -1;
        {
            const mgtest::PrintedText capture(printed.toStdString());
            code = run(ringMock(ledger, fresh("old"), "window_ok", oneKey(), "5"));
        }
        text = readBytes(printed);
        return code;
    };
    const auto spent = [](const QString& file) {
        const auto l = ai::loadKeyRingLedger(file.toStdString());
        return l.ok() ? l.value().find("k1")->spentMicros : std::int64_t(-1);
    };
    const QByteArray sent = R"({"event":"dispatch","id":"a","worst_usd":0.01})", answer = R"({"cache_creation_tokens":0,"charged_usd":0.26,"event":"result","id":"a"})",
                     missing = R"({"event":"key_missing","id":"missing#1@2026-12-27T20:00:00Z","key":"k1","missing_usd":0.25,"utc":"2026-12-27T20:00:00Z"})",
                     booked = R"({"event":"key_booked","id":"missing#1@2026-12-27T20:00:00Z","key":"k1","utc":"2026-12-27T20:00:01Z"})",
                     newSent = R"({"event":"dispatch","id":"a","key":"k1","key_worst_usd":0.01,"worst_usd":0.011})",
                     newAnswer = R"({"cache_creation_tokens":0,"charged_usd":0.26,"event":"result","id":"a","key_missing_usd":0.25})",
                     newMissing = R"({"event":"key_missing","id":"a","key":"k1","missing_usd":0.25,"utc":"2026-12-28T06:00:00Z"})", nl = "\n";
    const QString control = ring();
    QCOMPARE(go(control), 0);
    const std::int64_t one = spent(control);
    struct Row {
        const char* what;
        QByteArray bytes;
        std::int64_t extra;  // what the start books on the key; -1: it stops
        int line = 0;        // the damaged one that is named
    };
    const QByteArray before = sent + nl + answer + nl;
    for (const Row& row : {Row{"an old missing amount", before + missing + nl, 250'000}, Row{"an old one that was booked", before + missing + nl + booked + nl, 0},
                           Row{"an old one, damaged", before + missing.left(40) + nl, -1, 3}, Row{"an old one, cut off at the end of the file", before + missing.left(40), -1, 3},
                           Row{"a line of which nothing can be read", before + "x" + nl, -1, 3},
                           Row{"a damaged line about a request", before + sent.left(30) + nl, 0}, Row{"a damaged line about an answer", before + answer.left(30) + nl, 0},
                           Row{"a damaged line about a booking", before + missing + nl + booked.left(30) + nl, 250'000},
                           Row{"both forms", newSent + nl + newAnswer + nl + newMissing + nl, 250'000},
                           Row{"both forms, booked by the old version", newSent + nl + newAnswer + nl + newMissing + nl + R"({"event":"key_booked","id":"a","key":"k1"})" + nl, 0},
                           Row{"both forms, the second damaged", newSent + nl + newAnswer + nl + newMissing.left(30) + nl, 250'000}}) {
        const QString ledger = ring(), spend = spendOf(ledger);
        QVERIFY(writeBytes(spend, row.bytes));
        if (row.extra < 0) {
            QVERIFY2(go(ledger) == 3 && spyZero(), row.what);
            QVERIFY2(readBytes(spend) == row.bytes && spent(ledger) == 0, row.what);
            QVERIFY2(text.contains("real.key_amount_missing: the spend file \"" + QFileInfo(spend).fileName().toUtf8() + "\" holds a damaged line (line " + QByteArray::number(row.line) + ") that may name an amount not yet counted on a key") &&
                         text.contains("No key was read and nothing was sent"), text.constData());
            continue;
        }
        if (row.extra > 0) {
            const auto held = ai::holdKeyRing(ledger.toStdString());
            QVERIFY(held.ok());
            QVERIFY2(go(ledger) == 3 && spyZero() && readBytes(spend) == row.bytes, row.what);
        }
        for (int i = 1; i <= 2; ++i) {  // booked at the first start, not again at the second
            QVERIFY2(go(ledger) == 0, (row.what + QByteArray(": ") + text).constData());
            QVERIFY2(spent(ledger) == one * i + row.extra, row.what);
        }
    }
}

// MG-5239 FR-028 (ruling 469): another share's spend file that can't be read doesn't count as 0. Nothing starts, and the file is named.
void TestFscRecords::damagedShare() {
    const QByteArray good = "{\"event\":\"dispatch\",\"id\":\"a\",\"worst_usd\":0.001}\n";
    struct Row {
        QString name;
        QByteArray bytes;  // empty: a folder stands in its place
        QString says;
    };
    for (const Row& row : {Row{"r6-share-engineering.jsonl", good + "{\"event\":\"disp\n", "holds a damaged line (line 2)"},
                           Row{"r6-share-engineering.jsonl", good + "{\"event\":\"disp", "holds a damaged line (line 2)"},
                           Row{"r6-share-engineering.jsonl", {}, "can't be read"}, Row{"budget-older-share-b.jsonl", "x\n" + good, "holds a damaged line (line 1)"}}) {
        const QString ledger = ring(), file = QFileInfo(ledger).absolutePath() + "/" + row.name, says = "the spend file \"" + row.name + "\" of another share " + row.says;
        QVERIFY(row.bytes.isEmpty() ? QDir().mkpath(file) : writeBytes(file, row.bytes));
        for (const bool dry : {false, true}) {
            const QString out = fresh("damaged"), printed = fresh("printed");
            int code = -1;
            {
                const mgtest::PrintedText capture(printed.toStdString());
                code = run(ringMock(ledger, out, "window_ok", oneKey(), "5") + (dry ? QStringList{"--dry-run", "yes"} : QStringList{}));
            }
            const QByteArray text = readBytes(printed);
            QVERIFY2(code == 3 && spyZero(), qPrintable(QString("%1, exit %2").arg(says).arg(code)));
            QVERIFY2(text.contains("budget.share_unreadable: ") && text.contains(says.toUtf8()), text.constData());
            QVERIFY2(text.contains("How to repair it: cli-backend-runbook.md, \"A damaged spend file of another share\""), text.constData());
        }
        if (!row.name.startsWith("r6-")) continue;  // the overview shows the shares of today
        const QString printed = fresh("printed");
        {
            const mgtest::PrintedText capture(printed.toStdString());
            run({"--key-ring-ledger", ledger}, "spend-total");
        }
        const QByteArray text = readBytes(printed);
        QVERIFY2(text.contains(("ERROR: the spend file " + row.says + ", so more may be spent").toUtf8()), text.constData());
    }
}

// As MG_QTEST_GUILESS_MAIN, with the skip code of the operator's local slot (never counted as passed).
MG_TEST_MAIN_ARGS(fsc_records, int argc, char** argv) {
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication app(argc, argv);
    if (app.arguments().contains("qualifyLocal")) {
        if (qgetenv("MG1134_LOCAL_QUALIFY") != "1") {
            std::printf("skipped: set MG1134_LOCAL_QUALIFY=1 to drive the local model\n");
            return 77;
        }
        if (!localServerAnswers()) {
            std::printf("skipped: no model server answers on 127.0.0.1:1234\n");
            return 77;
        }
    }
    TestFscRecords tc;
    QTEST_SET_MAIN_SOURCE_PATH
    return QTest::qExec(&tc, argc, argv);
}
#include "fsc_records.moc"
