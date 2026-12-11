// MG-1147 US2/US3 (G6, G7): the scripted GEN mock F16 run is complete only at 16/16 within N = 3 calls per attempt and
// the input ceiling, and every GEN tool call has one receipt row. Scripted mock and transport spy only (no key, no
// provider chain, no transport). CTest: gen.mock_f16_complete.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <filesystem>
#include <map>

#include "../../tools/real_validation.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/gen_f16_mock.h"
#include "midigenesis/orchestration/gen_replay.h"

using namespace mg;

namespace {

QByteArray readBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
Json readJson(const QString& path) {
    auto j = Json::parse(readBytes(path).toStdString());
    return j.ok() ? j.value() : Json();
}
std::filesystem::path fsPath(const QString& p) { return std::filesystem::path(p.toStdWString()); }
bool spyZero() {
    const auto c = mgrv::transportSpy();
    return c.chainBuilds == 0 && c.adapterSends == 0 && c.wireSends == 0 && c.transportAttempts == 0 && c.hostLookups == 0 && c.networkObjects == 0;
}
QString guardFile() { return QStringLiteral(MG_FIXTURE_DIR "/gen1146/guard-families.json"); }
QStringList guardArgs() {
    return {"--guard-families", guardFile(), "--guard-families-sha256",
            QString(QCryptographicHash::hash(readBytes(guardFile()), QCryptographicHash::Sha256).toHex())};
}

}  // namespace

class TestGenMockF16Complete : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    QString path(const QString& n) const { return dir_.filePath(n); }
    int fullsong(const QString& out, const QStringList& extra) {
        QStringList args{"real_validation", "fullsong", "--out", out, "--variant", "tool_use", "--tool-subset", "gen-t"};
        args += guardArgs();
        args += extra;
        return mgrv::run(args);
    }
    orch::GenF16Run core(const QString& folder, orch::GenF16Options o = {}) {
        return orch::runGenF16Mock(orch::genF16SyntheticWindows(o.cellId), fsPath(path(folder)), o);
    }

private slots:
    void init() {
        qunsetenv("MG_QUIET_WINDOW");
        qunsetenv("MG_PROTECTED_ROOTS");
        QDir().mkpath(path("tokens"));
        QFile::remove(path("tokens/quiet-window"));
        QFile::remove(path("tokens/protected-roots.txt"));
        mgrv::testing::setBuildTokenDir(path("tokens"));
    }
    void cleanup() {
        mgrv::testing::setBuildTokenDir(std::nullopt);
        mgrv::testing::plantGenTools({});
    }

    // (a) gen_f16: complete 16/16, N <= 3, nothing sent, through the fullsong entry (exit 0).
    void completeRun() {
        const QString out = path("complete");
        QCOMPARE(fullsong(out, {"--mock", "yes", "--mock-script", "gen_f16"}), 0);
        const Json r = readJson(out + "/result.json");
        const Json& v = r["gen_f16"];
        QCOMPARE(QString::fromStdString(v["verdict"].asString()), QString("complete"));
        QCOMPARE(v["windows_planned"].asInt(), std::int64_t(16));
        QCOMPARE(v["windows_model_written"].asInt(), std::int64_t(16));
        QCOMPARE(v["windows_accepted"].asInt(), std::int64_t(16));
        QVERIFY(v["max_calls_per_attempt"].asInt() <= 3);
        QCOMPARE(v["sends_real"].asInt(), std::int64_t(0));
        QVERIFY(v["failed_windows"].asArray().empty());
        QVERIFY(v["worst_case_request_bytes"].asInt() > 0 && v["worst_case_request_bytes"].asInt() <= v["input_ceiling_bytes"].asInt());
        QVERIFY(r["note"].asString().find("mock") != std::string::npos);
        QVERIFY(spyZero());
    }

    // (b) gen_f16_fail_window K: incomplete, failed_windows == [K], exit 5; usage errors exit 2.
    void failWindow() {
        const QString out = path("fail");
        QCOMPARE(fullsong(out, {"--mock", "yes", "--mock-script", "gen_f16_fail_window", "--mock-fail-window", "5"}), 5);
        const Json v = readJson(out + "/result.json")["gen_f16"];
        QCOMPARE(QString::fromStdString(v["verdict"].asString()), QString("incomplete"));
        QCOMPARE(v["windows_accepted"].asInt(), std::int64_t(15));
        QCOMPARE(v["failed_windows"].asArray().size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(v["failed_windows"].asArray().front().asString()),
                 QString::fromStdString(orch::genF16SyntheticWindows("mock.gen-t")[4].id));
        const Json w = readJson(out + "/result.json")["windows"].asArray()[4];
        QCOMPARE(w["attempts"].asInt(), std::int64_t(3));  // the initial attempt and both repairs
        // Usage: no --mock yes, no GEN route, a fail window without the script or out of range.
        QCOMPARE(fullsong(path("u1"), {"--mock-script", "gen_f16"}), 2);
        QCOMPARE(mgrv::run({"real_validation", "fullsong", "--out", path("u2"), "--variant", "tool_use", "--mock", "yes", "--mock-script", "gen_f16"}), 2);
        QCOMPARE(fullsong(path("u3"), {"--mock", "yes", "--mock-script", "gen_f16", "--mock-fail-window", "3"}), 2);
        QCOMPARE(fullsong(path("u4"), {"--mock", "yes", "--mock-script", "gen_f16_fail_window", "--mock-fail-window", "17"}), 2);
        QCOMPARE(fullsong(path("u5"), {"--mock", "yes", "--mock-script", "gen_f16_fail_window"}), 2);
        QVERIFY(spyZero());
    }

    // (c) a window answered by the MG-1101 final turn counts as model-written; N stays <= 3.
    void finalTurnCounts() {
        orch::GenF16Options o;
        o.finalTurnWindow = 7;
        const auto run = core("final", o);
        QVERIFY2(run.complete, run.failure.c_str());
        QCOMPARE(run.result["gen_f16"]["max_calls_per_attempt"].asInt(), std::int64_t(3));
        QCOMPARE(run.result["windows"].asArray()[6]["tool_calls"].asInt(), std::int64_t(2));
        QVERIFY(run.result["windows"].asArray()[6]["model_written"].asBool());
    }

    // (d) planted tool definitions push the worst-case request over the ceiling: gen.input_ceiling.
    void inputCeiling() {
        orch::GenF16Options o;
        o.plantedDefinitionBytes = 300000;
        const auto run = core("ceiling", o);
        QVERIFY(!run.complete);
        QVERIFY2(run.failure.rfind("gen.input_ceiling", 0) == 0, run.failure.c_str());
        QCOMPARE(QString::fromStdString(run.result["gen_f16"]["verdict"].asString()), QString("incomplete"));
    }

    // (e) a run without the GEN route writes no gen_f16 key and no receipts.
    void nonGenUnchanged() {
        const QString out = path("offline");
        QCOMPARE(mgrv::run({"real_validation", "fullsong", "--provider", "local", "--variant", "offline", "--dry-run", "yes", "--out", out}), 0);
        QVERIFY(!QFile::exists(out + "/result.json") || readJson(out + "/result.json")["gen_f16"].isNull());
        QVERIFY(!QFile::exists(out + "/" + orch::kGenToolResultLog));
        QVERIFY(!QDir(out + "/gen-snapshots").exists());
    }

    // (f) the fullsong mock F16 entry refuses (exit 7) during a quiet window and under a protected root, before any
    // window starts.
    void entryGuard() {
        {
            QFile marker(path("tokens/quiet-window"));
            QVERIFY(marker.open(QIODevice::WriteOnly));
            marker.write("E46\n");
        }
        QCOMPARE(fullsong(path("q"), {"--mock", "yes", "--mock-script", "gen_f16"}), 7);
        QVERIFY(!QFile::exists(path("q/result.json")));
        QVERIFY(!QFile::exists(path("q/") + orch::kGenToolResultLog));
        QVERIFY(QFile::remove(path("tokens/quiet-window")));
        QDir().mkpath(path("binroot"));
        {
            QFile roots(path("tokens/protected-roots.txt"));
            QVERIFY(roots.open(QIODevice::WriteOnly));
            roots.write(QDir::toNativeSeparators(path("binroot")).toUtf8() + "\n");
        }
        QCOMPARE(fullsong(path("binroot/run"), {"--mock", "yes", "--mock-script", "gen_f16"}), 7);
        QVERIFY(!QFile::exists(path("binroot/run/") + orch::kGenToolResultLog));
        QVERIFY(spyZero());
    }

    // US3 (a)(b): receipts == tool calls per window in count and order, every row with the data-model fields.
    void receiptsMatchCalls() {
        const auto run = core("receipts");
        QVERIFY(run.complete);
        const auto rows = orch::readReceipts(fsPath(path("receipts")) / orch::kGenToolResultLog).value();
        std::map<std::string, int> perWindow;
        int last = 0;
        for (const auto& r : rows) {
            ++perWindow[r.window];
            QVERIFY(r.order > last);
            last = r.order;
            QCOMPARE(QString::fromStdString(r.outcome), QString("delivered"));
            QCOMPARE(r.outputSha256.size(), std::size_t(64));
            QCOMPARE(r.schemaSha256.size(), std::size_t(64));
            QCOMPARE(r.handlerDigest.size(), std::size_t(64));
            QCOMPARE(r.snapshotSha256.size(), std::size_t(64));
            QCOMPARE(r.argsSha256.size(), std::size_t(64));
            QVERIFY(!r.callId.empty() && r.requestIndex >= 1 && r.requestIndex <= 3);
            QCOMPARE(QString::fromStdString(r.cell), QString("mock.gen-t"));
        }
        for (const auto& w : run.result["windows"].asArray()) QCOMPARE(perWindow[w["id"].asString()], static_cast<int>(w["tool_calls"].asInt()));
        // Each raw line carries the kind and the outcome rule.
        QFile f(path("receipts/") + orch::kGenToolResultLog);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const auto first = Json::parse(f.readLine().toStdString()).value();
        for (const char* k : {"kind", "order", "cell", "window", "attempt", "request_index", "tool", "call_id", "schema_sha256", "handler_digest", "seed",
                              "snapshot_sha256", "args_sha256", "outcome", "output_sha256", "output_bytes", "output_kept"})
            QVERIFY2(!first[k].isNull(), k);
        QVERIFY(first["refusal_code"].isNull());
    }

    // US3 (c) a planted refusal writes a row with the code and no output hash and counts as a tool call; (d) a dropped
    // receipt fails the run with gen.receipt_count naming the window.
    void refusalAndDroppedReceipt() {
        orch::GenF16Options o;
        const std::string target = orch::genF16SyntheticWindows(o.cellId)[2].id;
        bool refusedOnce = false;
        o.hooks.beforeHandler = [&](const orch::GenReceipt& r) -> std::optional<ai::ToolOutcome> {
            if (r.window != target || refusedOnce) return std::nullopt;
            refusedOnce = true;
            return ai::ToolOutcome{false, "gen.not_read_only: window_pitches reached ws.store.write; nothing was changed"};
        };
        const auto run = core("refusal", o);
        QVERIFY2(run.complete, run.failure.c_str());  // the repair attempt answers
        int refused = 0;
        for (const auto& r : run.receipts)
            if (r.outcome == "refused") {
                ++refused;
                QCOMPARE(QString::fromStdString(r.refusalCode), QString("gen.not_read_only"));
                QVERIFY(r.outputSha256.empty());
            }
        QCOMPARE(refused, 1);
        QCOMPARE(run.result["windows"].asArray()[2]["tool_calls"].asInt(), std::int64_t(2));

        orch::GenF16Options d;
        d.dropReceiptWindow = orch::genF16SyntheticWindows(d.cellId)[9].id;
        const auto dropped = core("dropped", d);
        QVERIFY(!dropped.complete);
        QCOMPARE(QString::fromStdString(dropped.failure), QString::fromStdString("gen.receipt_count: window " + d.dropReceiptWindow + " has 0 receipts for 1 tool calls"));
    }

    // US3 (e) an output over the retention limit keeps hash and size, and replay still passes.
    void retentionKeepsHash() {
        const auto w = orch::genF16SyntheticWindows("mock.gen-t").front();
        const QString folder = path("retain");
        QDir().mkpath(folder);
        orch::GenSnapshotStore store(fsPath(folder));
        orch::GenDispatcher d(fsPath(folder) / orch::kGenToolResultLog, 16384);
        orch::GenCallSite site;
        site.cell = "mock.gen-t";
        site.window = w.id;
        site.snapshot = w.snapshot;
        site.snapshotSha256 = store.put(w.snapshot).value();
        const auto tools = orch::genF16Tools();
        auto span = d.clientTool(tools.back(), &site);
        Json args = Json::object();
        args["window"] = w.id;
        args["repeat"] = 300;
        const auto out = span.handler(args);
        QVERIFY(out.ok);
        QVERIFY(out.content.size() > orch::kGenReceiptKeepBytes);
        const auto rows = orch::readReceipts(fsPath(folder) / orch::kGenToolResultLog).value();
        QCOMPARE(rows.front().outputBytes, static_cast<std::int64_t>(out.content.size()));
        QCOMPARE(rows.front().outputKept.size(), orch::kGenReceiptKeepBytes);
        QVERIFY(orch::replayReceipts(rows, tools, store, 16384).ok());
    }

    // T019 (FR-008/FR-009): the real GEN route of fullsong writes one receipt per tool call and its snapshot.
    void realRouteReceipts() {
        mgrv::testing::plantGenTools([](const std::string&) {
            Json s = Json::object();
            s["type"] = "object";
            s["properties"] = Json::object();
            s["required"] = Json::array();
            s["additionalProperties"] = false;
            ai::ClientTool t{{"song_summary", "Planted song summary (read only).", s, true}, [](const Json&) { return ai::ToolOutcome{true, "{\"bars\":8}"}; }};
            t.identity = {"harness", "song_summary", 1, "read", "validated_snapshot"};
            return std::vector<ai::ClientTool>{t};
        });
        const QString out = path("real-route");
        const int rc = mgrv::run(QStringList{"real_validation", "fullsong", "--provider", "local", "--model", "fake-local-model", "--mock", "yes", "--variant",
                                             "tool_use", "--windows", "first-window-per-track", "--repairs", "0", "--critique", "0", "--out", out, "--work",
                                             path("real-route-work"), "--spend-file", path("real-route.jsonl"), "--tool-subset", "gen-t"} +
                                 guardArgs());
        mgrv::testing::plantGenTools({});
        QCOMPARE(rc, 0);
        const Json g = readJson(out + "/result.json")["gen"];
        QVERIFY(g["receipt_count"].isNull());
        const auto rows = orch::readReceipts(fsPath(out) / orch::kGenToolResultLog);
        QVERIFY(rows.ok());
        std::map<std::string, int> perWindow;
        for (const auto& r : rows.value()) {
            ++perWindow[r.window];
            QCOMPARE(QString::fromStdString(r.tool), QString("song_summary"));
            QVERIFY(QFile::exists(out + "/gen-snapshots/" + QString::fromStdString(r.snapshotSha256) + ".json"));
        }
        int total = 0;
        for (const auto& w : g["windows"].asArray()) {
            QCOMPARE(perWindow[w["id"].asString()], static_cast<int>(w["tool_calls"].asInt()));
            total += static_cast<int>(w["tool_calls"].asInt());
        }
        QVERIFY(total > 0);
        QCOMPARE(static_cast<int>(rows.value().size()), total);
        const auto c = mgrv::transportSpy();  // scripted adapters only: no transport, no host lookup, no network object
        QVERIFY(c.transportAttempts == 0 && c.hostLookups == 0 && c.networkObjects == 0);
    }

    // US3 (f) no row holds a key, credential, header or transcript text.
    void noSecretsInRows() {
        QCOMPARE(fullsong(path("scan"), {"--mock", "yes", "--mock-script", "gen_f16"}), 0);
        const QByteArray log = readBytes(path("scan/") + orch::kGenToolResultLog).toLower();
        QVERIFY(!log.isEmpty());
        for (const char* bad : {"sk-ant", "x-api-key", "authorization", "bearer", "api_key", "key_file", "transcript", "\"system\"", "\"messages\""})
            QVERIFY2(!log.contains(bad), bad);
    }
};

MG_QTEST_GUILESS_MAIN(gen_mock_f16_complete, TestGenMockF16Complete)
#include "gen_mock_f16_complete.moc"
