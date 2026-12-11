// MG-1147 US1 (G5): every logged GEN tool call replays byte for byte from its receipt; GEN dispatch has no output cache
// (a planted cache hit across cells is caught by the replay); the census replays byte for byte. Fixture sets
// tests/fixtures/mg1147/set-a and set-b, the scripted GEN mock and the transport spy only (no key, no provider chain, no
// transport). CTest: gen.replay_no_cache.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <filesystem>
#include <map>
#include <set>

#include "../../tools/real_validation.h"
#include "midigenesis/ai/gen_census.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/gen_f16_mock.h"
#include "midigenesis/orchestration/gen_replay.h"

using namespace mg;

namespace {

QByteArray readBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
std::vector<orch::GenF16Window> fixtureSet(const char* name) {
    auto j = Json::parse(readBytes(QStringLiteral(MG_FIXTURE_DIR "/mg1147/set-") + name + "/windows.json").toStdString());
    std::vector<orch::GenF16Window> out;
    if (!j.ok()) return out;
    for (const auto& s : j.value()["snapshots"].asArray()) out.push_back({s["window"].asString(), s.dump()});
    return out;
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

class TestGenReplayNoCache : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    QString path(const QString& n) const { return dir_.filePath(n); }
    orch::GenF16Run runSet(const char* set, const QString& folder, const orch::GenDispatchHooks& hooks = {}) {
        orch::GenF16Options o;
        o.cellId = std::string("fixture.set-") + set;
        o.hooks = hooks;
        return orch::runGenF16Mock(fixtureSet(set), fsPath(path(folder)), o);
    }
    orch::GenReplayRecord replay(const QString& folder, std::vector<orch::GenReplayTool> tools = orch::genF16Tools()) {
        auto rows = orch::readReceipts(fsPath(path(folder)) / orch::kGenToolResultLog);
        if (!rows.ok()) return {};
        return orch::replayReceipts(rows.value(), tools, orch::GenSnapshotStore(fsPath(path(folder))), 16384);
    }

private slots:
    void init() {
        qunsetenv("MG_QUIET_WINDOW");
        qunsetenv("MG_PROTECTED_ROOTS");
        QDir().mkpath(path("tokens"));
        QFile::remove(path("tokens/quiet-window"));
        QFile::remove(path("tokens/protected-roots.txt"));
        mgrv::testing::setBuildTokenDir(path("tokens"));
        mgrv::testing::plantGenTools({});
    }
    void cleanup() {
        mgrv::testing::plantGenTools({});
        mgrv::testing::setBuildTokenDir(std::nullopt);
    }

    // (a) every receipt of a mock run replays byte for byte on set A and on set B; (b) the sets share no snapshot.
    void replayBothSets() {
        const auto a = fixtureSet("a"), b = fixtureSet("b");
        QCOMPARE(a.size(), std::size_t(16));
        QCOMPARE(b.size(), std::size_t(16));
        std::set<std::string> shas;
        for (const auto& w : a) shas.insert(sha256Hex(w.snapshot));
        for (const auto& w : b) QVERIFY2(!shas.count(sha256Hex(w.snapshot)), w.id.c_str());
        for (const char* set : {"a", "b"}) {
            const QString folder = QString("run-") + set;
            const auto run = runSet(set, folder);
            QVERIFY2(run.complete, run.failure.c_str());
            const auto rec = replay(folder);
            QCOMPARE(rec.receipts, 16);
            QCOMPARE(rec.equal, 16);
            QVERIFY(rec.ok());
        }
        QVERIFY(spyZero());
    }

    // (c) a planted cache that answers set B's call with set A's output is caught by the replay.
    void plantedCacheCaught() {
        std::map<std::string, std::string> cacheA;  // window -> set A output of the same arguments
        const auto tools = orch::genF16Tools();
        orch::GenF16Options oa;
        oa.cellId = "fixture.set-a";
        int i = 0;
        for (const auto& w : fixtureSet("a")) {
            Json args = Json::object();
            args["window"] = w.id;
            cacheA[w.id] = tools.front().run(w.snapshot, args, oa.seed * 1000003ULL + static_cast<std::uint64_t>(i++)).content;
        }
        orch::GenDispatchHooks hooks;
        hooks.beforeHandler = [&cacheA](const orch::GenReceipt& r) -> std::optional<ai::ToolOutcome> {
            auto it = cacheA.find(r.window);
            if (it == cacheA.end() || r.tool != "window_pitches") return std::nullopt;
            return ai::ToolOutcome{true, it->second};
        };
        (void)runSet("b", "run-cached", hooks);
        const auto rec = replay("run-cached");
        QVERIFY(!rec.ok());
        QVERIFY(!rec.mismatches.empty());
        QCOMPARE(QString::fromStdString(rec.mismatches.front().second), QString("gen.replay_mismatch"));
        QCOMPARE(rec.mismatches.front().first, 1);  // the order number of the first planted hit
        QVERIFY(spyZero());
    }

    // (d) a deleted or altered snapshot; (e) a changed handler digest.
    void snapshotAndDigestRefusals() {
        QVERIFY(runSet("a", "run-d").complete);
        auto rows = orch::readReceipts(fsPath(path("run-d")) / orch::kGenToolResultLog).value();
        const QString first = path("run-d/gen-snapshots/" + QString::fromStdString(rows.front().snapshotSha256) + ".json");
        QVERIFY(QFile::remove(first));
        auto rec = replay("run-d");
        QCOMPARE(QString::fromStdString(rec.mismatches.front().second), QString("gen.replay_snapshot_missing"));
        QCOMPARE(rec.mismatches.front().first, rows.front().order);
        const QString second = path("run-d/gen-snapshots/" + QString::fromStdString(rows.back().snapshotSha256) + ".json");
        {
            QFile f(second);
            QVERIFY(f.open(QIODevice::Append));
            f.write(" ");
        }
        rec = replay("run-d");
        bool altered = false;
        for (const auto& [order, code] : rec.mismatches) altered = altered || (order == rows.back().order && code == "gen.replay_snapshot_missing");
        QVERIFY(altered);

        QVERIFY(runSet("a", "run-e").complete);
        auto tools = orch::genF16Tools();
        tools.front().handlerDigest = ai::handlerDigest("core_song_tool", "window_pitches", 2);  // a new behaviour version
        rec = replay("run-e", tools);
        QCOMPARE(QString::fromStdString(rec.mismatches.front().second), QString("gen.replay_digest_mismatch"));
    }

    // (f) a refused receipt replays by repeating its code.
    void refusedReceiptRepeats() {
        const auto set = fixtureSet("a");
        const QString folder = path("run-f");
        QDir().mkpath(folder);
        orch::GenSnapshotStore store(fsPath(folder));
        orch::GenDispatcher d(fsPath(folder) / orch::kGenToolResultLog, 64);  // a small result bound refuses window_span
        orch::GenCallSite site;
        site.cell = "fixture.set-a";
        site.window = set.front().id;
        site.snapshot = set.front().snapshot;
        site.snapshotSha256 = store.put(site.snapshot).value();
        const auto tools = orch::genF16Tools();
        auto span = d.clientTool(tools.back(), &site);
        Json args = Json::object();
        args["window"] = site.window;
        args["repeat"] = 50;
        const auto out = span.handler(args);
        QVERIFY(!out.ok);
        QVERIFY2(out.content.rfind("gen.result_too_large", 0) == 0, out.content.c_str());
        auto rows = orch::readReceipts(fsPath(folder) / orch::kGenToolResultLog).value();
        QCOMPARE(QString::fromStdString(rows.front().outcome), QString("refused"));
        auto rec = orch::replayReceipts(rows, tools, store, 64);
        QVERIFY(rec.ok());
        QCOMPARE(rec.refusedSkipped, 1);
        rec = orch::replayReceipts(rows, tools, store, 1 << 20);  // the refusal no longer repeats
        QVERIFY(!rec.ok());
    }

    // (g) the census built twice on one build and one planted tool set is byte-equal (FR-004, SC-004).
    void censusReplay() {
        auto planted = [](const std::string&) {
            Json s = Json::object();
            s["type"] = "object";
            s["properties"] = Json::object();
            s["required"] = Json::array();
            s["additionalProperties"] = false;
            ai::ClientTool t{{"reader", "Planted reader (read only).", s, true}, [](const Json&) { return ai::ToolOutcome{true, "{}"}; }};
            t.identity = {"harness", "reader", 1, "read", "validated_snapshot"};
            return std::vector<ai::ClientTool>{t};
        };
        mgrv::testing::plantGenTools(planted);
        for (const char* n : {"c1.json", "c2.json"}) QCOMPARE(mgrv::run(QStringList{"real_validation", "gen-census", "--out", path(n)} + guardArgs()), 0);
        const QByteArray one = readBytes(path("c1.json"));
        QVERIFY(!one.isEmpty());
        QCOMPARE(one, readBytes(path("c2.json")));
        QVERIFY(spyZero());
    }

    // (h) the same call twice inside one attempt runs the handler twice (no memo table within a cell).
    void noCacheWithinCell() {
        const auto set = fixtureSet("a");
        const QString folder = path("run-h");
        QDir().mkpath(folder);
        orch::GenDispatcher d(fsPath(folder) / orch::kGenToolResultLog, 16384);
        orch::GenCallSite site;
        site.cell = "fixture.set-a";
        site.window = set.front().id;
        site.snapshot = set.front().snapshot;
        int runs = 0;
        orch::GenReplayTool counting = orch::genF16Tools().front();
        const auto inner = counting.run;
        counting.run = [&runs, inner](const std::string& s, const Json& a, std::uint64_t seed) {
            ++runs;
            return inner(s, a, seed);
        };
        auto tool = d.clientTool(counting, &site);
        Json args = Json::object();
        args["window"] = site.window;
        const auto x = tool.handler(args), y = tool.handler(args);
        QCOMPARE(runs, 2);
        QCOMPARE(QString::fromStdString(x.content), QString::fromStdString(y.content));
        QCOMPARE(d.receipts().size(), std::size_t(2));
    }

    // (i) the gen-replay entry refuses (exit 7) during a quiet window and for a run folder under a protected root,
    // before reading any receipt; it replays a good run (exit 0) and reports a mismatch (exit 5); usage (exit 2).
    void replayEntryGuard() {
        QVERIFY(runSet("a", "run-i").complete);
        QCOMPARE(mgrv::run({"real_validation", "gen-replay"}), 2);
        QCOMPARE(mgrv::run({"real_validation", "gen-replay", "--run", path("run-i"), "--key-file", "x"}), 2);
        QCOMPARE(mgrv::run({"real_validation", "gen-replay", "--run", path("run-i"), "--out", path("replay.json")}), 0);
        QCOMPARE(QString::fromStdString(Json::parse(readBytes(path("replay.json")).toStdString()).value()["verdict"].asString()), QString("equal"));
        {
            QFile marker(path("tokens/quiet-window"));
            QVERIFY(marker.open(QIODevice::WriteOnly));
            marker.write("E46\n");
        }
        QCOMPARE(mgrv::run({"real_validation", "gen-replay", "--run", path("run-i"), "--out", path("replay-q.json")}), 7);
        QVERIFY(!QFile::exists(path("replay-q.json")));
        QVERIFY(QFile::remove(path("tokens/quiet-window")));
        {
            QFile roots(path("tokens/protected-roots.txt"));
            QVERIFY(roots.open(QIODevice::WriteOnly));
            roots.write(QDir::toNativeSeparators(path("run-i")).toUtf8() + "\n");
        }
        QCOMPARE(mgrv::run({"real_validation", "gen-replay", "--run", path("run-i"), "--out", path("replay-p.json")}), 7);
        QVERIFY(QFile::remove(path("tokens/protected-roots.txt")));
        QVERIFY(QFile::remove(path("run-i/gen-snapshots/" + QString::fromStdString(orch::readReceipts(fsPath(path("run-i")) / orch::kGenToolResultLog).value().front().snapshotSha256) + ".json")));
        QCOMPARE(mgrv::run({"real_validation", "gen-replay", "--run", path("run-i"), "--out", path("replay-m.json")}), 5);
        QCOMPARE(mgrv::run({"real_validation", "gen-replay", "--run", path("absent"), "--out", path("replay-u.json")}), 7);  // unreadable log
        QVERIFY(spyZero());
    }
};

MG_QTEST_GUILESS_MAIN(gen_replay_no_cache, TestGenReplayNoCache)
#include "gen_replay_no_cache.moc"
