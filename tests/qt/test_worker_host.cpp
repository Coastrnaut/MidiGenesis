// MG-068 worker protocol against the mock worker (no model is involved and no inference is claimed) and
// MG-138 manifest listing: only general-purpose LLM entries are supported after the round-2 removal.
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/generators/song.h"
#include "midigenesis/qt/worker.h"

using namespace mg;
using namespace mg::qt;

namespace {
QString worker() { return QString(MG_MOCK_WORKER); }
QString manifests() { return QString(MG_FIXTURE_DIR) + "/../../models/manifests"; }
}  // namespace

class TestWorkerHost : public QObject {
    Q_OBJECT
private slots:
    void handshakeAndRequest() {
        WorkerHost h;
        auto info = h.start(worker(), {QStringLiteral(MG_MOCK_WORKER_PROGRAM), "normal"});
        QVERIFY2(info.ok(), info.ok() ? "" : info.error().message.c_str());
        QCOMPARE(info.value().name, QString("mock-worker"));
        QVERIFY(info.value().capabilities.contains("infill"));
        auto r = h.request("infill", {{"start", 0}, {"end", 1920}});
        QVERIFY(r.ok());
        QVERIFY(r.value()["notes"].toArray().size() > 0);
        h.stop();
        QVERIFY(!h.running());
    }
    void protocolMismatchRefused() {
        WorkerHost h;
        auto info = h.start(worker(), {QStringLiteral(MG_MOCK_WORKER_PROGRAM), "wrongversion"});
        QVERIFY(!info.ok());
        QVERIFY(QString::fromStdString(info.error().message).contains("protocol"));
        QVERIFY(!h.running());
    }
    void crashTimeoutBadJson() {
        WorkerHost crash;
        QVERIFY(crash.start(worker(), {QStringLiteral(MG_MOCK_WORKER_PROGRAM), "crash"}).ok());
        auto rc = crash.request("infill", {{"start", 0}, {"end", 1920}});
        QVERIFY(!rc.ok());
        QCOMPARE(QString::fromStdString(rc.error().code), QString("worker.crashed"));
        WorkerHost hang;
        WorkerLimits lim; lim.requestTimeoutMs = 500;
        QVERIFY(hang.start(worker(), {QStringLiteral(MG_MOCK_WORKER_PROGRAM), "hang"}, lim).ok());
        QElapsedTimer t; t.start();
        auto rh = hang.request("infill", {{"start", 0}, {"end", 1920}});
        QVERIFY(!rh.ok());
        QCOMPARE(QString::fromStdString(rh.error().code), QString("worker.timeout"));
        QVERIFY(t.elapsed() < 5000);
        QVERIFY(!hang.running());  // killed
        WorkerHost bad;
        QVERIFY(bad.start(worker(), {QStringLiteral(MG_MOCK_WORKER_PROGRAM), "badjson"}).ok());
        auto rb = bad.request("infill", {{"start", 0}, {"end", 1920}});
        QVERIFY(!rb.ok());
        QCOMPARE(QString::fromStdString(rb.error().code), QString("worker.bad_message"));
        WorkerHost missing;
        QVERIFY(!missing.start("Z:/definitely/missing/worker.exe", {}).ok());
    }
    void cancellation() {
        WorkerHost h;
        QVERIFY(h.start(worker(), {QStringLiteral(MG_MOCK_WORKER_PROGRAM), "hang"}).ok());
        h.cancelAfter(200);
        QElapsedTimer t; t.start();
        auto r = h.request("infill", {{"start", 0}, {"end", 1920}});
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QString("worker.cancelled"));
        QVERIFY(t.elapsed() < 3000);
    }
    // MG-138: specialized neural adapters were removed; the manifest only carries general-purpose LLM entries.
    void shippedManifestHasOnlyGeneralLlm() {
        auto entries = listManifestEntries(manifests());
        QCOMPARE(entries.size(), std::size_t(1));
        QCOMPARE(entries[0].kind, QString("general-llm-planner"));
        QVERIFY(entries[0].supported);
        QVERIFY(!entries[0].approved);  // blocked until the owner approves a concrete model
        QVERIFY(!checkManifest(manifests(), entries[0].name).approved);
    }
    void removedModelKindsAreNeverSupported() {
        QTemporaryDir d;
        QFile f(d.filePath("user.json"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"({"schema":"midigenesis.model-manifest","entries":[
            {"name":"Old symbolic model","kind":"text-to-midi","approval":{"status":"approved","approver":"someone"}},
            {"name":"Old infill","kind":"symbolic-infilling","approval":{"status":"approved","approver":"someone"}},
            {"name":"Local planner","kind":"general-llm-planner","approval":{"status":"blocked","approver":null}}]})");
        f.close();
        auto entries = listManifestEntries(d.path());
        QCOMPARE(entries.size(), std::size_t(3));
        int unsupported = 0;
        for (const auto& e : entries) {
            if (e.kind != "general-llm-planner") {
                QVERIFY(!e.supported);
                QVERIFY(e.reason.contains("removed"));
                ++unsupported;
            }
        }
        QCOMPARE(unsupported, 2);
    }
};

MG_QTEST_GUILESS_MAIN(test_worker_host, TestWorkerHost)
#include "test_worker_host.moc"
