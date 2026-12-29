// MG-2635 (extends MG-670) backlog.r8_362.ac01: `midigenesis_ws studio reproduce` names the decision that saved the
// replayed plan (result.plan_saved_by). A song imported from main-02 with a seed has one version: it saved its plan. A
// second plan (main-01) applied with `studio plan apply` saves a new plan: reproducing the head names the apply version,
// reproducing the first version with --revision still names the import version. A plan file has no plan_saved_by. The
// same version reproduced twice names the same decision. In-process (mg_ws_cli), offline: no provider.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <sstream>

#include "midigenesis/core/json.h"
#include "ws_cli.h"

namespace {
constexpr const char* kSeed = "20261203";

std::string song(const char* name) { return std::string(MG_R6_SONGS_DIR) + "/" + name + ".mgl"; }

struct Out {
    int code = -1;
    std::string out;
    mg::Json result() const {
        auto j = mg::Json::parse(out);
        return j.ok() ? j.value()["result"] : mg::Json();
    }
};

Out ws(std::vector<std::string> args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str() + e.str();
    return r;
}
}  // namespace

class TestMg2635PlanSavedBy : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;

private slots:
    void namesTheSavingDecision() {
        QVERIFY(tmp_.isValid());
        const std::string dir = (tmp_.path() + "/ws").toStdString();
        auto im = ws({"import", song("main-02"), "--into", dir, "--seed", kSeed, "--json"});
        QVERIFY2(im.code == 0, im.out.c_str());

        // One version: it saved its own plan.
        auto first = ws({"studio", "reproduce", "--project", dir, "--json"});
        QVERIFY2(first.code == 0, first.out.c_str());
        const mg::Json r1 = first.result();
        const std::string importRev = r1["revision"].asString();
        QVERIFY(!importRev.empty());
        const mg::Json s1 = r1["plan_saved_by"];
        QVERIFY2(s1.isObject(), first.out.c_str());
        QCOMPARE(s1["revision"].asString(), importRev);
        QCOMPARE(s1["carried_forward"].asBool(), false);
        QCOMPARE(s1["complete"].asBool(), true);
        QVERIFY(!s1["plan_hash"].asString().empty());
        QVERIFY(!s1["operation"].asString().empty() && s1["operation"].asString() != "unknown");
        QVERIFY(s1["sequence"].asInt() >= 1);
        QVERIFY(!s1["author"].asString().empty());

        // The same version twice: the same decision.
        QCOMPARE(ws({"studio", "reproduce", "--project", dir, "--json"}).result()["plan_saved_by"].dump(), s1.dump());

        // A second plan applied on top saves a new plan.
        auto ap = ws({"studio", "plan", "apply", "--mgl", song("main-01"), "--seed", kSeed, "--base-revision", importRev, "--project", dir, "--json"});
        QVERIFY2(ap.code == 0, ap.out.c_str());
        const std::string applyRev = ap.result()["revision"].asString();
        QVERIFY(!applyRev.empty() && applyRev != importRev);
        auto head = ws({"studio", "reproduce", "--project", dir, "--json"});
        QVERIFY2(head.code == 0, head.out.c_str());
        const mg::Json s2 = head.result()["plan_saved_by"];
        QCOMPARE(head.result()["revision"].asString(), applyRev);
        QCOMPARE(s2["revision"].asString(), applyRev);
        QCOMPARE(s2["carried_forward"].asBool(), false);
        QVERIFY(s2["plan_hash"].asString() != s1["plan_hash"].asString());
        QVERIFY(s2["sequence"].asInt() > s1["sequence"].asInt());

        // The older version still names the import decision, not the head.
        auto old = ws({"studio", "reproduce", "--project", dir, "--revision", importRev, "--json"});
        QVERIFY2(old.code == 0, old.out.c_str());
        QCOMPARE(old.result()["plan_saved_by"]["revision"].asString(), importRev);
        QCOMPARE(old.result()["plan_saved_by"].dump(), s1.dump());

        // Two later versions that keep the plan (a licence declaration changes neither plan nor notes): the head's plan was
        // carried forward, and the search goes back over both to the version that saved it.
        for (const char* name : {"Made-up study 1", "Made-up study 2"}) {
            const auto listed = mg::Json::parse(ws({"reference", dir, "--json"}).out);
            QVERIFY(listed.ok());
            auto kept = ws({"reference", dir, "--add", "--base", listed.value()["token"].asString(), "--reference", name, "--licence", "CC-BY-4.0",
                            "--declared-by", "Test Person", "--url", "https://example.org/licence", "--date", "2026-01-02", "--json"});
            QVERIFY2(kept.code == 0, kept.out.c_str());
        }
        auto later = ws({"studio", "reproduce", "--project", dir, "--json"});
        QVERIFY2(later.code == 0, later.out.c_str());
        const mg::Json s3 = later.result()["plan_saved_by"];
        QVERIFY(later.result()["revision"].asString() != applyRev);
        QCOMPARE(s3["revision"].asString(), applyRev);
        QCOMPARE(s3["sequence"].asInt(), s2["sequence"].asInt());
        QCOMPARE(s3["carried_forward"].asBool(), true);
        QCOMPARE(s3["complete"].asBool(), true);

        // A plan file: no saving decision.
        auto file = ws({"studio", "reproduce", "--mgl", song("main-02"), "--seed", kSeed, "--json"});
        QVERIFY2(file.code == 0, file.out.c_str());
        QVERIFY(file.result()["plan_saved_by"].isNull());
        qInfo("plan_saved_by: import %s, apply %s (operation %s)", importRev.c_str(), applyRev.c_str(), s2["operation"].asString().c_str());
    }
};

MG_QTEST_GUILESS_MAIN(mg2635_plan_saved_by, TestMg2635PlanSavedBy)
#include "test_mg2635_plan_saved_by.moc"
