// MG-1145 US2 (G2): the GEN caps are checked on the serialized request. Planted tool sets, the scripted mock adapter and
// the transport spy only (no key, no transport, no paid or provider command). Contract:
// specs/1145-mg-1145-gen-adapter-a-g1-census-g2-caps/contracts/gen-census.md.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "../../tools/real_validation.h"
#include "midigenesis/ai/gen_census.h"
#include "midigenesis/core/json.h"

using namespace mg;

namespace {

Json schemaWith(int optional, int unions) {
    Json props = Json::object();
    Json req = Json::array();
    Json x = Json::object();
    x["type"] = "string";
    props["x"] = x;
    req.push(Json("x"));
    for (int i = 0; i < optional; ++i) {
        Json o = Json::object();
        o["type"] = "string";
        props["o" + std::to_string(i)] = o;
    }
    for (int i = 0; i < unions; ++i) {
        Json u = Json::object();
        Json t = Json::array();
        t.push(Json("string"));
        t.push(Json("null"));
        u["type"] = t;
        props["u" + std::to_string(i)] = u;
        req.push(Json("u" + std::to_string(i)));
    }
    Json s = Json::object();
    s["type"] = "object";
    s["properties"] = props;
    s["required"] = req;
    s["additionalProperties"] = false;
    return s;
}
ai::ClientTool planted(const std::string& name, int optional = 0, int unions = 0) {
    ai::ClientTool t{{name, "Planted test tool (read only).", schemaWith(optional, unions), true}, [](const Json&) { return ai::ToolOutcome{true, "{}"}; }};
    t.identity = {"harness", name, 1, "read", "validated_snapshot"};
    return t;
}
std::vector<ai::ClientTool> plantedSet(int tools, int optionalTotal, int unionTotal) {
    std::vector<ai::ClientTool> v;
    for (int i = 0; i < tools; ++i) {
        // spread the parameters so that no single schema is over the provider's per-schema limits
        const int o = optionalTotal / tools + (i < optionalTotal % tools ? 1 : 0);
        const int u = unionTotal / tools + (i < unionTotal % tools ? 1 : 0);
        v.push_back(planted("t" + std::to_string(i), o, u));
    }
    return v;
}
// A serialized-body stand-in: `strict` strict tools with the given schemas (only what checkGenRequest reads).
Json bodyWith(int strict, int optionalPerTool, int unionPerTool) {
    Json tools = Json::array();
    for (int i = 0; i < strict; ++i) {
        Json t = Json::object();
        t["name"] = "t" + std::to_string(i);
        t["strict"] = true;
        t["input_schema"] = schemaWith(optionalPerTool, unionPerTool);
        tools.push(t);
    }
    Json b = Json::object();
    b["tools"] = tools;
    return b;
}
Json readJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}

QString guardFile() { return QStringLiteral(MG_FIXTURE_DIR "/gen1146/guard-families.json"); }
QString fileSha256(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QString(QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex());
}
// MG-1146: the GEN route and the census need the pinned guard-family list.
QStringList guardArgs() { return {"--guard-families", guardFile(), "--guard-families-sha256", fileSha256(guardFile())}; }

}  // namespace

class TestGenSerializedCaps : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    QString path(const QString& n) const { return dir_.filePath(n); }
    int fullsong(const QString& name, const QStringList& extra) {
        QStringList args{"real_validation", "fullsong", "--provider", "local", "--model", "fake-local-model", "--mock", "yes", "--variant", "tool_use",
                         "--windows", "first-window-per-track", "--repairs", "0", "--critique", "0", "--out", path(name), "--work", path(name + "-work"),
                         "--spend-file", path(name + ".jsonl")};
        args += extra;
        if (extra.contains("--tool-subset")) args += guardArgs();
        return mgrv::run(args);
    }

private slots:
    void init() {
        qunsetenv("MG_QUIET_WINDOW");
        qunsetenv("MG_PROTECTED_ROOTS");
        QDir().mkpath(path("tokens"));
        mgrv::testing::setBuildTokenDir(path("tokens"));
        mgrv::testing::plantGenTools({});
    }
    void cleanup() {
        mgrv::testing::plantGenTools({});
        mgrv::testing::setBuildTokenDir(std::nullopt);
    }

    // (a) exactly at the caps passes; (b) one over each cap is refused naming limit, count, role and stage.
    void capsOnSerializedBody() {
        ai::GenCaps wide;  // tools-per-role widened so the strict-tool cap is checked on its own
        wide.toolsPerRole = 32;
        QVERIFY(!ai::checkGenRequest(bodyWith(16, 0, 0), 100, ai::GenCaps{}, "r", "draft", 1));
        QVERIFY(!ai::checkGenRequest(bodyWith(20, 0, 0), 100, wide, "r", "draft", 1));
        QVERIFY(!ai::checkGenRequest(bodyWith(8, 3, 2), 100, ai::GenCaps{}, "r", "draft", 1));  // 24 optional, 16 union
        struct Case {
            Json body;
            ai::GenCaps caps;
            const char* limit;
        };
        const std::vector<Case> over = {{bodyWith(17, 0, 0), ai::GenCaps{}, "tools_per_role 17 > cap 16"},
                                        {bodyWith(21, 0, 0), wide, "strict_tools 21 > cap 20"},
                                        {bodyWith(5, 5, 0), ai::GenCaps{}, "optional_parameters 25 > cap 24"},
                                        {bodyWith(17, 0, 1), wide, "union_parameters 17 > cap 16"}};
        for (const auto& c : over) {
            const auto f = ai::checkGenRequest(c.body, 100, c.caps, "melody_writer", "repair", 1);
            QVERIFY2(f, c.limit);
            QCOMPARE(QString::fromStdString(f->code), QString("gen.cap_exceeded"));
            QVERIFY2(f->message.find(c.limit) != std::string::npos, f->message.c_str());
            QVERIFY(f->message.find("role melody_writer, stage repair") != std::string::npos);
        }
    }

    // (b) a GEN run whose fixed tool set breaks a cap stops before its first send with exit 7 (no retry); the census
    // of the same set is written with the failure (exit 5). 16 tools, 24 optional and 16 union parameters pass.
    void runStopsBeforeFirstSend() {
        struct Case {
            int tools, optional, unions;
            const char* limit;
        };
        for (const Case c : {Case{17, 0, 0, "tools_per_role"}, Case{2, 25, 0, "optional_parameters"}, Case{2, 0, 17, "union_parameters"}}) {
            mgrv::testing::plantGenTools([c](const std::string&) { return plantedSet(c.tools, c.optional, c.unions); });
            const QString name = QString("over-%1").arg(c.limit);
            QCOMPARE(fullsong(name, {"--tool-subset", "gen-t"}), 7);
            QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(0));
            QCOMPARE(mgrv::transportSpy().chainBuilds, std::int64_t(0));
            const Json r = readJson(QDir(path(name)).filePath("result.json"));
            QCOMPARE(QString::fromStdString(r["error"].asString()), QString("gen.cap_exceeded"));
            QCOMPARE(QString::fromStdString(r["gen"]["failed_conditions"].asArray().front()["limit"].asString()), QString(c.limit));
            QCOMPARE(mgrv::run(QStringList{"real_validation", "gen-census", "--out", path(name + ".census.json")} + guardArgs()), 5);
        }
        mgrv::testing::plantGenTools([](const std::string&) { return plantedSet(16, 24, 16); });
        QCOMPARE(mgrv::run(QStringList{"real_validation", "gen-census", "--out", path("at-caps.census.json")} + guardArgs()), 0);
    }

    // (c) an over-bound result reaches the model as is_error gen.result_too_large with size and bound; the loop goes on.
    void resultOverBoundIsRefusalNotClip() {
        const auto p = mgrv::testing::genGateProbe(ai::GenCaps{}, 2, 16384, 16385, 100);
        QCOMPARE(p.innerSends, std::int64_t(2));
        QCOMPARE(QString::fromStdString(p.code), QString("tool.loop_limit"));
        QCOMPARE(p.toolResults.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(p.toolResults.front()), QString("error: gen.result_too_large: 16385 bytes > bound 16384"));
        const auto at = mgrv::testing::genGateProbe(ai::GenCaps{}, 2, 16384, 16384, 100);
        QCOMPARE(at.toolResults.size(), std::size_t(1));
        QVERIFY(at.toolResults.front().rfind("ok: rrr", 0) == 0);
    }

    // (d) --tool-result-bytes outside 1024..65536 is a usage error; GEN options without --tool-subset too.
    void resultBoundOptionStrict() {
        QCOMPARE(fullsong("rb-low", {"--tool-subset", "gen-t", "--tool-result-bytes", "1023"}), 2);
        QCOMPARE(fullsong("rb-high", {"--tool-subset", "gen-t", "--tool-result-bytes", "65537"}), 2);
        QCOMPARE(fullsong("rb-noroute", {"--request-bytes", "4096"}), 2);  // MG-1133: --tool-turns alone is the general T bound
        QCOMPARE(mgrv::run({"real_validation", "fullsong", "--provider", "local", "--mock", "yes", "--variant", "plan_only", "--tool-subset", "gen-t",
                            "--out", path("rb-variant")}),
                 2);
        QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(0));
    }

    // (e) request N + 1 of one attempt is refused gen.turn_bound before the send.
    void turnBound() {
        ai::GenCaps caps;
        caps.turnBound = 3;
        const auto p = mgrv::testing::genGateProbe(caps, 6, 16384, 10, 100);
        QCOMPARE(QString::fromStdString(p.code), QString("gen.turn_bound"));
        QCOMPARE(p.innerSends, std::int64_t(3));
        QCOMPARE(p.requests, 4);
    }

    // (f) a body one byte over the request-byte bound is refused before the send.
    void requestBytes() {
        ai::GenCaps caps;
        caps.requestBytes = 4096;
        const auto fits = mgrv::testing::genGateProbe(caps, 1, 16384, 10, 100);
        QCOMPARE(fits.innerSends, std::int64_t(1));
        caps.requestBytes = 1024;
        const auto p = mgrv::testing::genGateProbe(caps, 1, 16384, 10, 2000);
        QCOMPARE(QString::fromStdString(p.code), QString("gen.request_bytes"));
        QCOMPARE(p.innerSends, std::int64_t(0));
        // exactly at the bound passes, one byte over fails (bound taken from the serialized size of the request)
        const Json b = Json::object();
        caps.requestBytes = 500;
        QVERIFY(!ai::checkGenRequest(b, 500, caps, "r", "draft", 1));
        const auto f = ai::checkGenRequest(b, 501, caps, "r", "draft", 1);
        QVERIFY(f);
        QCOMPARE(QString::fromStdString(f->code), QString("gen.request_bytes"));
    }

    // (g) options absent: no gate, planted sets have no effect and the requests are byte-equal; on the GEN route the run
    // goes through with its settings recorded.
    void optionsAbsentUnchanged() {
        mgrv::testing::recordRequests(true);
        fullsong("plain-1", {});
        const auto first = mgrv::testing::recordedRequests();
        mgrv::testing::plantGenTools([](const std::string&) { return plantedSet(17, 0, 0); });
        mgrv::testing::recordRequests(true);
        fullsong("plain-2", {});
        const auto second = mgrv::testing::recordedRequests();
        mgrv::testing::recordRequests(false);
        QVERIFY(!first.empty());
        QVERIFY(first == second);
        const Json r = readJson(QDir(path("plain-2")).filePath("result.json"));
        QVERIFY(r.isObject());
        QVERIFY(!r.contains("gen"));
        mgrv::testing::plantGenTools({});
        const int code = fullsong("gen-ok", {"--tool-subset", "gen-t", "--tool-turns", "4", "--tool-result-bytes", "2048"});
        QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
        const Json g = readJson(QDir(path("gen-ok")).filePath("result.json"));
        QCOMPARE(g["gen"]["settings"]["tool_turns"].asInt(), std::int64_t(4));
        QCOMPARE(g["gen"]["settings"]["tool_result_bytes"].asInt(), std::int64_t(2048));
        QCOMPARE(g["gen"]["census_sha256"].asString().size(), std::size_t(64));
        QVERIFY(g["gen"]["refusals"].isArray());
        QVERIFY(mgrv::transportSpy().adapterSends > 0);
        QCOMPARE(mgrv::transportSpy().transportAttempts, std::int64_t(0));
    }
};

MG_QTEST_GUILESS_MAIN(gen_serialized_caps, TestGenSerializedCaps)
#include "gen_serialized_caps.moc"
