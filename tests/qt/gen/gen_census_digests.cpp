// MG-1145 US1 (G1): `real_validation gen-census` lists every tool the T arm offers per (role, stage) with the digests of
// the request as serialized for the wire, deterministically, with nothing sent (contract
// specs/1145-mg-1145-gen-adapter-a-g1-census-g2-caps/contracts/gen-census.md). In process, planted tool sets and the
// transport spy only: no key file, no provider chain, no transport.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include <set>

#include "../../tools/real_validation.h"
#include "midigenesis/core/json.h"
#include "midigenesis/qt/claude.h"

using namespace mg;

namespace {

// A planted strict tool: `optional` optional string parameters, `unions` required union-typed parameters, one required.
ai::ClientTool planted(const std::string& name, int optional = 0, int unions = 0, int version = 1, const std::string& snapshot = "validated_snapshot",
                       const std::string& description = "Planted test tool (read only).") {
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
    ai::ClientTool t{{name, description, s, true}, [](const Json&) { return ai::ToolOutcome{true, "{}"}; }};
    t.identity = {"harness", name, version, "read", snapshot};
    return t;
}

Json readJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}
QByteArray readBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
bool spyZero() {
    const auto c = mgrv::transportSpy();
    return c.chainBuilds == 0 && c.adapterSends == 0 && c.wireSends == 0 && c.transportAttempts == 0 && c.hostLookups == 0 && c.networkObjects == 0;
}
// Tool rows by name over every entry: name -> {field -> value}.
std::map<std::string, Json> rowsByName(const Json& doc) {
    std::map<std::string, Json> m;
    for (const auto& e : doc["entries"].asArray())
        for (const auto& t : e["tools"].asArray()) m[e["role"].asString() + "/" + e["stage"].asString() + "/" + t["name"].asString()] = t;
    return m;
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

class TestGenCensusDigests : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    QString path(const QString& n) const { return dir_.filePath(n); }
    int census(const QString& out, const QStringList& extra = {}) {
        QStringList args{"real_validation", "gen-census", "--out", out};
        args += guardArgs();
        args += extra;
        return mgrv::run(args);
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
        qunsetenv("MG_QUIET_WINDOW");
        qunsetenv("MG_PROTECTED_ROOTS");
    }

    // (a) every (role, stage) of the real T arm, each tool with every Tool-row field; (f) nothing sent.
    void realArmCensusListsEveryTool() {
        const QString out = path("arm/gen-census.json");
        QCOMPARE(census(out), 0);
        QVERIFY(spyZero());
        const Json doc = readJson(out);
        QCOMPARE(QString::fromStdString(doc["schema"].asString()), QString("mg.gen.census/1"));
        QCOMPARE(doc["binary_sha256"].asString().size(), std::size_t(64));
        QCOMPARE(doc["census_sha256"].asString().size(), std::size_t(64));
        QVERIFY(doc["failed_conditions"].asArray().empty());
        QVERIFY(doc["not_offerable"].asArray().empty());
        std::set<std::string> roles, stages;
        for (const auto& e : doc["entries"].asArray()) {
            roles.insert(e["role"].asString());
            stages.insert(e["stage"].asString());
            QCOMPARE(e["counts"]["tools"].asInt(), std::int64_t(e["tools"].size()));
            QCOMPARE(e["tools"].size(), std::size_t(6));  // MG-1146: the harness window tools without metrics_catalog
            for (const auto& t : e["tools"].asArray()) {
                for (const char* k : {"name", "source", "handler_entry", "behaviour_version", "projected_schema_sha256", "description_sha256",
                                      "handler_digest", "side_effect", "snapshot_read", "required_parameters", "optional_parameters", "union_parameters"})
                    QVERIFY2(t.contains(k), (t["name"].asString() + ": " + k).c_str());
                const std::string src = t["source"].asString();
                QVERIFY2(src == "harness", t["name"].asString().c_str());
                QCOMPARE(QString::fromStdString(t["snapshot_read"].asString()), QString("validated_snapshot"));
                QVERIFY(t["metric_families"].asArray().empty());
                QVERIFY(t["behaviour_version"].asInt() >= 1);
            }
        }
        QCOMPARE(stages, (std::set<std::string>{"critique", "draft", "repair"}));
        QCOMPARE(doc["entries"].size(), roles.size() * 3);
        QVERIFY(roles.size() >= 2);
    }

    // (b) each projected-schema digest is over bytes that occur verbatim in the serialized body of that request.
    void schemaDigestIsOverWireBytes() {
        mgrv::testing::plantGenTools([](const std::string&) { return std::vector<ai::ClientTool>{planted("alpha", 2), planted("beta", 0, 1)}; });
        const QString out = path("wire/gen-census.json");
        QCOMPARE(census(out), 0);
        const Json doc = readJson(out);
        ai::StructuredRequest req;
        req.model = "claude-opus-5-5";
        req.maxTokens = 3000;
        req.turns = {{"user", "x", {}, {}}};
        for (const auto& t : {planted("alpha", 2), planted("beta", 0, 1)}) req.tools.push_back(t.definition);
        const QByteArray body = qt::buildMessagesBody(req, "claude-opus-5-5", false, "low");
        const QJsonArray tools = QJsonDocument::fromJson(body).object().value("tools").toArray();
        QCOMPARE(tools.size(), 2);
        for (const auto& e : doc["entries"].asArray())
            for (std::size_t i = 0; i < 2; ++i) {
                const QByteArray schema = QJsonDocument(tools[static_cast<qsizetype>(i)].toObject().value("input_schema").toObject()).toJson(QJsonDocument::Compact);
                QVERIFY(body.contains(schema));
                QCOMPARE(QString::fromStdString(e["tools"].asArray()[i]["projected_schema_sha256"].asString()),
                         QString(QCryptographicHash::hash(schema, QCryptographicHash::Sha256).toHex()));
            }
    }

    // (c) two runs are byte-equal and hold no timestamp or path.
    void deterministicNoPaths() {
        QCOMPARE(census(path("det1/c.json")), 0);
        QCOMPARE(census(path("det2/c.json")), 0);
        const QByteArray a = readBytes(path("det1/c.json")), b = readBytes(path("det2/c.json"));
        QVERIFY(!a.isEmpty());
        QCOMPARE(a, b);
        QVERIFY(!a.contains(dir_.path().toUtf8()));
        QVERIFY(!a.contains(QDir::toNativeSeparators(dir_.path()).toUtf8()));
        QVERIFY(!a.contains("\"utc\"") && !a.contains("timestamp"));
        QVERIFY(!a.contains("You are the"));  // no prompt text (FR-013)
        QVERIFY(a.endsWith("}\n"));
    }

    // (d) a planted schema change on one tool changes only that tool's schema digest and the census hash;
    // (e) a planted behaviour-version change changes only that tool's handler digest.
    void plantedDriftChangesOneDigest() {
        auto set = [](int alphaOptional, int betaVersion) {
            return [=](const std::string&) { return std::vector<ai::ClientTool>{planted("alpha", alphaOptional), planted("beta", 0, 0, betaVersion)}; };
        };
        mgrv::testing::plantGenTools(set(1, 1));
        QCOMPARE(census(path("d0.json")), 0);
        mgrv::testing::plantGenTools(set(2, 1));
        QCOMPARE(census(path("d1.json")), 0);
        mgrv::testing::plantGenTools(set(1, 2));
        QCOMPARE(census(path("d2.json")), 0);
        const Json d0 = readJson(path("d0.json")), d1 = readJson(path("d1.json")), d2 = readJson(path("d2.json"));
        QVERIFY(d0["census_sha256"].asString() != d1["census_sha256"].asString());
        QVERIFY(d0["census_sha256"].asString() != d2["census_sha256"].asString());
        const auto r0 = rowsByName(d0), r1 = rowsByName(d1), r2 = rowsByName(d2);
        for (const auto& [key, row] : r0) {
            const bool alpha = key.size() > 6 && key.substr(key.size() - 6) == "/alpha";
            QCOMPARE(row["projected_schema_sha256"] == r1.at(key)["projected_schema_sha256"], !alpha);
            QCOMPARE(row["handler_digest"].asString(), r1.at(key)["handler_digest"].asString());
            QCOMPARE(row["description_sha256"].asString(), r1.at(key)["description_sha256"].asString());
            QCOMPARE(row["handler_digest"] == r2.at(key)["handler_digest"], alpha);
            QCOMPARE(row["projected_schema_sha256"].asString(), r2.at(key)["projected_schema_sha256"].asString());
        }
    }

    // (g) a non-projectable tool and a duplicate name are listed as not offerable with a reason: exit 5, file written.
    void notOfferableListedExit5() {
        mgrv::testing::plantGenTools([](const std::string&) {
            auto bad = planted("gamma");
            Json x = Json::object();
            x["type"] = "integer";
            x["minimum"] = 0;
            bad.definition.inputSchema["properties"]["x"] = x;
            return std::vector<ai::ClientTool>{planted("alpha"), planted("alpha"), bad};
        });
        const QString out = path("noff.json");
        QCOMPARE(census(out), 5);
        const Json doc = readJson(out);
        std::set<std::string> reasons;
        for (const auto& n : doc["not_offerable"].asArray()) {
            QVERIFY(!n["role"].asString().empty() && !n["stage"].asString().empty());
            reasons.insert(n["name"].asString() + ":" + n["reason"].asString().substr(0, 14));
        }
        QVERIFY(reasons.count("alpha:duplicate_name"));
        QVERIFY(reasons.count("gamma:not_projectabl"));
        bool listed = false;
        for (const auto& f : doc["failed_conditions"].asArray()) listed = listed || f["code"].asString() == "gen.not_offerable";
        QVERIFY(listed);
        for (const auto& e : doc["entries"].asArray()) QCOMPARE(e["tools"].size(), std::size_t(1));
    }

    // (h) quiet window: the marker file, and separately the test override, refuse with exit 7 and write nothing.
    void quietWindowRefuses() {
        {
            QFile m(path("tokens/quiet-window"));
            QVERIFY(m.open(QIODevice::WriteOnly));
            m.write("E46\n");
        }
        QCOMPARE(census(path("qw1.json")), 7);
        QVERIFY(!QFile::exists(path("qw1.json")));
        QFile::remove(path("tokens/quiet-window"));
        qputenv("MG_QUIET_WINDOW", "E46");
        QCOMPARE(census(path("qw2.json")), 7);
        QVERIFY(!QFile::exists(path("qw2.json")));
        qunsetenv("MG_QUIET_WINDOW");
        QCOMPARE(census(path("qw3.json")), 0);
        QVERIFY(spyZero());
    }

    // (i) --out under a protected root (protected-roots.txt, and separately the test override) refuses with exit 7.
    void protectedPathRefuses() {
        QDir().mkpath(path("frozen"));
        {
            QFile f(path("tokens/protected-roots.txt"));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("# protected roots (test)\n\n" + QDir(path("frozen")).absolutePath().toUtf8() + "\n");
        }
        QCOMPARE(census(path("frozen/sub/c.json")), 7);
        QVERIFY(!QFile::exists(path("frozen/sub/c.json")));
        QCOMPARE(census(path("free/c.json")), 0);
        QFile::remove(path("tokens/protected-roots.txt"));
        qputenv("MG_PROTECTED_ROOTS", QDir(path("other")).absolutePath().toUtf8() + ";" + QDir(path("frozen2")).absolutePath().toUtf8());
        QCOMPARE(census(path("frozen2/c.json")), 7);
        QVERIFY(!QFile::exists(path("frozen2/c.json")));
        qunsetenv("MG_PROTECTED_ROOTS");
    }

    // (j) key, share, provider, mock and dry-run options are not options of gen-census (exit 2, nothing written).
    void forbiddenOptionsRefused() {
        const std::vector<QStringList> cases = {{"--key-file", path("unreadable.key")}, {"--share", "research"}, {"--provider", "claude"},
                                                {"--mock", "yes"}, {"--dry-run", "yes"}};
        int i = 0;
        for (const auto& c : cases) {
            const QString out = path(QString("forbid-%1.json").arg(i++));
            QCOMPARE(census(out, c), 2);
            QVERIFY(!QFile::exists(out));
            QVERIFY(spyZero());
        }
        QVERIFY(!QFile::exists(path("unreadable.key")));
        QCOMPARE(census(path("forbid-bad.json"), {"--tool-result-bytes", "1023"}), 2);
        QCOMPARE(census(path("forbid-bad.json"), {"--tool-subset", "other"}), 2);
    }

    // (k) a workspace-session reader is listed with its snapshot read; MG-1146 (FR-001) makes it not offerable on the GEN
    // route (reason snapshot_read: workspace_session), so the census names it and exits 5 instead of refusing to run.
    void workspaceSessionReaderListed() {
        mgrv::testing::plantGenTools([](const std::string&) {
            return std::vector<ai::ClientTool>{planted("session_reader", 0, 0, 3, "workspace_session"), planted("reader", 0, 0, 3)};
        });
        const QString out = path("ws.json");
        QCOMPARE(census(out), 5);
        const Json doc = readJson(out);
        QVERIFY(!doc["not_offerable"].asArray().empty());
        QCOMPARE(QString::fromStdString(doc["not_offerable"].asArray().front()["reason"].asString()), QString("snapshot_read: workspace_session"));
        const Json& t = doc["entries"].asArray().front()["tools"].asArray().front();
        QCOMPARE(QString::fromStdString(t["snapshot_read"].asString()), QString("validated_snapshot"));
        QCOMPARE(QString::fromStdString(t["handler_digest"].asString()), QString::fromStdString(ai::handlerDigest("harness", "reader", 3)));
    }
};

MG_QTEST_GUILESS_MAIN(gen_census_digests, TestGenCensusDigests)
#include "gen_census_digests.moc"
