// MG-120: discovery reads manifests only; API/version mismatches are refused; nothing auto-loads.
#include "mg_test_main.h"
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/qt/extensions.h"

using namespace mg;
using namespace mg::qt;

namespace {
void writeManifest(const QString& dir, const QByteArray& json) {
    QDir().mkpath(dir);
    QFile f(dir + "/extension.json");
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(json);
}
}  // namespace

class TestExtensions : public QObject {
    Q_OBJECT
private slots:
    void discoveryValidationAndExplicitEnable() {
        QTemporaryDir root;
        QString sample = root.filePath("sample_extension");
        QDir().mkpath(sample);
        QVERIFY(QFile::copy(QString(MG_SAMPLE_EXTENSION), sample + "/sample_extension.exe"));
        QVERIFY(QFile::copy(QString(MG_FIXTURE_DIR) + "/../../plugins/sample_extension/extension.json", sample + "/extension.json"));
        writeManifest(root.filePath("future_api"), R"({"schema":"midigenesis.extension","id":"future_api","name":"F","version":"1","apiVersion":2,"license":"MIT","capabilities":["generator"],"executable":"x.exe"})");
        writeManifest(root.filePath("escape"), R"({"schema":"midigenesis.extension","id":"escape","name":"E","version":"1","apiVersion":1,"license":"MIT","capabilities":["generator"],"executable":"../../evil.exe"})");
        writeManifest(root.filePath("nolicense"), R"({"schema":"midigenesis.extension","id":"nolicense","name":"N","version":"1","apiVersion":1,"license":"","capabilities":["generator"],"executable":"n.exe"})");
        writeManifest(root.filePath("broken"), "not json");
        QElapsedTimer t; t.start();
        auto found = discoverExtensions(root.path());
        QVERIFY(t.elapsed() < 2000);  // reading manifests only
        QCOMPARE(found.size(), std::size_t(5));
        std::map<QString, ExtensionManifest> by;
        for (auto& m : found) by[m.id.isEmpty() ? m.directory : m.id] = m;
        QVERIFY(by["sample_extension"].valid);
        QVERIFY(!by["future_api"].valid);
        QVERIFY(by["future_api"].problem.contains("API"));
        QVERIFY(!by["escape"].valid);
        QVERIFY(!by["nolicense"].valid);
        ExtensionHost host;
        QVERIFY(!host.enabled("sample_extension"));  // nothing auto-loaded
        QVERIFY(!host.generate("sample_extension", 0, 1920, 60, 84).ok());  // not enabled -> refused
        QVERIFY(!host.enable(by["future_api"]).ok());  // mismatch refused
        QVERIFY(host.enable(by["sample_extension"]).ok());
        QVERIFY(host.enabled("sample_extension"));
        auto notes = host.generate("sample_extension", 0, 1920, 60, 84);
        QVERIFY2(notes.ok(), notes.ok() ? "" : notes.error().message.c_str());
        QCOMPARE(notes.value().size(), std::size_t(8));
        for (auto& n : notes.value()) { QVERIFY(n.pitch >= 60 && n.pitch <= 84); QVERIFY(n.end() <= 1920); }
        host.disable("sample_extension");
        QVERIFY(!host.enabled("sample_extension"));
    }
};

MG_QTEST_GUILESS_MAIN(test_extensions, TestExtensions)
#include "test_extensions.moc"
