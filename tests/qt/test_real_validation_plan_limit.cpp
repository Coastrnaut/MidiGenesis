// MG-1128 plan stage output limit, bounded continuation and single stop code in the aisong command of the
// real_validation developer tool, driven in process with MOCKS ONLY: the provider adapter is the tool's scripted mock
// (installed through the provider factory's test seam), the key file holds a fake key and every spend file is a
// temporary file. Nothing is sent to any provider; every result is labelled mock and is never real evidence.
// A1: the plan limit applies to every plan request apart from the role limit (run and dry run; refused above the model
//     limit before anything is sent). A2: a cut plan gets one continuation and is proposed after 2 plan sends.
// A3: a reserve shortfall sends no continuation (budget.tokens); an uncertain continuation is never resent on resume.
// A4: a second cut gives provider.max_tokens once; result.json carries the observability fields.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include "../tools/real_validation.h"
#include "midigenesis/core/json.h"

using namespace mg;

namespace {
QString fakeKey() { return QStringLiteral("sk-ant-fake-mg1128-") + QString(32, QChar('0')); }
QString account() { return QStringLiteral("acct-mg1128") + QChar('@') + QStringLiteral("fixture.invalid"); }

Json readJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}
std::vector<Json> readWire(const QString& path, const std::string& event) {
    std::vector<Json> out;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return out;
    for (const auto& line : QString::fromUtf8(f.readAll()).split('\n', Qt::SkipEmptyParts)) {
        auto j = Json::parse(line.toStdString());
        if (j.ok() && j.value()["event"].asString() == event) out.push_back(j.value());
    }
    return out;
}
}  // namespace

class TestRealValidationPlanLimit : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void a1PlanLimitApartFromRoleLimit();
    void a1DryRunPricesPlanWithPlanLimit();
    void a1PlanLimitAboveModelRefused();
    void a2CutPlanContinuedOnce();
    void a3ReserveShortfallRefusesBeforeSend();
    void a3UncertainContinuationNotResent();
    void a4SecondCutOneCode();

private:
    QTemporaryDir dir_;
    QString keyFile_;
    int run(const QStringList& args) { return mgrv::run(QStringList{QStringLiteral("real_validation")} + args); }
    QString path(const QString& name) const { return dir_.filePath(name); }
    QStringList claude(const QString& name, const QString& script, const QString& spend = {}) const {
        return {"aisong", "--out", path(name), "--work", path(name + "-work"), "--provider", "claude", "--key-file", keyFile_, "--spend-file",
                spend.isEmpty() ? path(name + "-spend.jsonl") : spend, "--mock", "yes", "--mock-script", script, "--plan-max-tokens", "16000",
                "--max-tokens", "4096"};
    }
};

void TestRealValidationPlanLimit::initTestCase() {
    QVERIFY(dir_.isValid());
    keyFile_ = path("keys.txt");
    QFile f(keyFile_);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write((account() + "\n" + fakeKey() + "\n").toUtf8());
}

void TestRealValidationPlanLimit::a1PlanLimitApartFromRoleLimit() {
    QCOMPARE(run(claude("a1", "ok")), 0);
    const Json r = readJson(QDir(path("a1")).filePath("result.json"));
    QCOMPARE(QString::fromStdString(r["schema"].asString()), QString("mg.real.aisong/1"));
    QCOMPARE(r["plan_max_tokens"].asInt(), std::int64_t(16000));
    QCOMPARE(r["max_tokens"].asInt(), std::int64_t(4096));
    QCOMPARE(r["plan_continuations"].asInt(), std::int64_t(0));
    QCOMPARE(r["budget_tokens_refusals"].asInt(), std::int64_t(0));
    int plan = 0, roles = 0;
    for (const auto& d : readWire(QDir(path("a1")).filePath("wire.jsonl"), "dispatch")) {
        if (d["role"].asString() == "plan") {
            ++plan;
            QCOMPARE(d["max_tokens"].asInt(), std::int64_t(16000));
        } else {
            ++roles;
            QVERIFY2(d["max_tokens"].asInt() <= 4096, d.dump().c_str());
            QVERIFY(!d["role"].asString().empty());  // every role request names its role
        }
    }
    QCOMPARE(plan, 1);
    QVERIFY(roles >= 1);
    // every wire.results[] entry names its role and its granted max_tokens
    for (const auto& w : r["wire"]["results"].asArray()) {
        QVERIFY(!w["role"].asString().empty());
        QVERIFY(w["max_tokens"].asInt() > 0);
    }
    QVERIFY(!r["role_loops"].asArray().empty());
    for (const auto& l : r["role_loops"].asArray()) {
        QVERIFY(!l["role"].asString().empty());
        QVERIFY(l["turns"].asInt() >= 1);
        QCOMPARE(QString::fromStdString(l["outcome"].asString()), QString("success"));
    }
}

void TestRealValidationPlanLimit::a1DryRunPricesPlanWithPlanLimit() {
    const QString out = path("a1-dry");
    QCOMPARE(run({"aisong", "--out", out, "--provider", "claude", "--dry-run", "yes", "--mock", "yes", "--plan-max-tokens", "16000", "--max-tokens", "4096"}), 0);
    const Json r = readJson(QDir(out).filePath("dry-run.json"));
    const auto& cells = r["cells"].asArray();
    QVERIFY2(cells.size() == 2, r.dump().c_str());
    QCOMPARE(cells[0]["max_tokens"].asInt(), std::int64_t(16000));
    QCOMPARE(cells[0]["requests"].asInt(), std::int64_t(3));  // first + one continuation + one repair
    QCOMPARE(cells[1]["max_tokens"].asInt(), std::int64_t(4096));
}

void TestRealValidationPlanLimit::a1PlanLimitAboveModelRefused() {
    QStringList args = claude("a1-over", "ok");
    args[args.indexOf("16000")] = "70000";
    QCOMPARE(run(args), 2);
    QVERIFY(!QFileInfo::exists(QDir(path("a1-over")).filePath("wire.jsonl")));  // nothing was sent
}

void TestRealValidationPlanLimit::a2CutPlanContinuedOnce() {
    QCOMPARE(run(claude("a2", "plan_cut")), 0);
    const Json r = readJson(QDir(path("a2")).filePath("result.json"));
    QCOMPARE(QString::fromStdString(r["plan"]["status"].asString()), QString("proposed"));
    QCOMPARE(r["plan_continuations"].asInt(), std::int64_t(1));
    QCOMPARE(r["plan"]["provenance"]["continuationTurns"].asInt(), std::int64_t(1));
    QCOMPARE(r["plan"]["provenance"]["attempts"].asInt(), std::int64_t(2));
    int plan = 0;
    for (const auto& d : readWire(QDir(path("a2")).filePath("wire.jsonl"), "dispatch"))
        if (d["role"].asString() == "plan") {
            ++plan;
            QCOMPARE(d["max_tokens"].asInt(), std::int64_t(16000));  // the continuation carries the plan limit too
        }
    QCOMPARE(plan, 2);
}

void TestRealValidationPlanLimit::a3ReserveShortfallRefusesBeforeSend() {
    // The first plan request's worst case (from the A2 run's wire log) just fits; the continuation's does not.
    const auto dispatches = readWire(QDir(path("a2")).filePath("wire.jsonl"), "dispatch");
    QVERIFY(!dispatches.empty());
    const double worst1 = dispatches.front()["worst_usd"].asDouble();
    QVERIFY(worst1 > 0.05);
    const QString spend = path("a3-spend.jsonl");
    QFile f(spend);
    QVERIFY(f.open(QIODevice::WriteOnly));
    const double planted = mgrv::kHardCapUsd - worst1 - 0.01;
    f.write(QString("{\"event\":\"dispatch\",\"id\":\"planted#1\",\"worst_usd\":%1}\n{\"event\":\"result\",\"id\":\"planted#1\",\"charged_usd\":%1}\n")
                .arg(planted, 0, 'f', 6)
                .toUtf8());
    f.close();
    QCOMPARE(run(claude("a3", "plan_cut", spend)), 3);
    const Json r = readJson(QDir(path("a3")).filePath("result.json"));
    QCOMPARE(QString::fromStdString(r["plan"]["failure_code"].asString()), QString("budget.tokens"));
    QCOMPARE(r["mock_adapter_calls"].asInt(), std::int64_t(1));  // the continuation was never sent
    QCOMPARE(r["budget_tokens_refusals"].asInt(), std::int64_t(1));
    QCOMPARE(r["plan_continuations"].asInt(), std::int64_t(0));
}

void TestRealValidationPlanLimit::a3UncertainContinuationNotResent() {
    const QString cp = path("a3u-checkpoint.jsonl");
    QStringList first = claude("a3u-1", "plan_cut_uncertain");
    first << "--checkpoint" << cp;
    QCOMPARE(run(first), 3);
    const Json r1 = readJson(QDir(path("a3u-1")).filePath("result.json"));
    QCOMPARE(r1["mock_adapter_calls"].asInt(), std::int64_t(2));
    QCOMPARE(QString::fromStdString(r1["plan"]["failure_code"].asString()), QString("transport.timeout"));
    QStringList again = claude("a3u-2", "plan_cut");
    again << "--checkpoint" << cp;
    QCOMPARE(run(again), 3);
    const Json r2 = readJson(QDir(path("a3u-2")).filePath("result.json"));
    QCOMPARE(r2["mock_adapter_calls"].asInt(), std::int64_t(0));  // the cut reply replayed, the continuation not resent
    QCOMPARE(r2["checkpoint"]["uncertain_not_resent_this_process"].asInt(), std::int64_t(1));
    QCOMPARE(QString::fromStdString(r2["plan"]["real_path"].asString()), QString("failed"));
}

void TestRealValidationPlanLimit::a4SecondCutOneCode() {
    QCOMPARE(run(claude("a4", "plan_cut_twice")), 3);
    const Json r = readJson(QDir(path("a4")).filePath("result.json"));
    QCOMPARE(QString::fromStdString(r["plan"]["failure_code"].asString()), QString("provider.max_tokens"));
    QCOMPARE(r["mock_adapter_calls"].asInt(), std::int64_t(2));
    QVERIFY(r["plan"].dump().find("response.truncated") == std::string::npos);  // one code for the stop
}

MG_QTEST_GUILESS_MAIN(test_real_validation_plan_limit, TestRealValidationPlanLimit)
#include "test_real_validation_plan_limit.moc"
