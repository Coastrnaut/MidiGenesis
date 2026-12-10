// MG-1078 authorization and dry-run checks of the real_validation developer tool, driven in process with MOCKS ONLY.
// Every run here is a dry run, a mock run (--mock yes) or a refusal before any chain is built; nothing contacts a
// provider, no key file is read and every value is fake. The transport spy (mgrv::transportSpy) proves the counts.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <cmath>
#include <QtTest>

#include "../tools/real_validation.h"
#include "midigenesis/core/json.h"

using namespace mg;

namespace {
Json readJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}
bool spyZero() {
    const auto s = mgrv::transportSpy();
    return s.chainBuilds == 0 && s.adapterSends == 0 && s.wireSends == 0 && s.transportAttempts == 0 && s.hostLookups == 0 &&
           s.networkObjects == 0;
}
}  // namespace

class TestRealValidationAuthz : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QVERIFY(dir_.isValid()); }
    void dryrunFullsongSendsNothing();
    void dryrunFullsongOffline();
    void plantedSendIsCaught();

private:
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

MG_QTEST_GUILESS_MAIN(test_real_validation_authz, TestRealValidationAuthz)
#include "test_real_validation_authz.moc"
