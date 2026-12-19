// MG-2022 AC-1: extensions run isolated with no network on macOS and Linux. A probe extension, enabled through the real
// ExtensionHost, tries to open IPv4 and IPv6 sockets when asked to generate; on Linux and macOS every attempt must be
// refused while the extension still returns its notes. With isolation forced unavailable (MG_TEST_NET_ISOLATION) the
// extension is refused. Fails when an extension opens a socket on Linux (or macOS). Windows is outside the acceptance:
// the case reports the extension as not isolated and skips.
// Contract: specs/2022-mg-2022-evaluation-form-and-tension-system-create/contracts/no-network-launch.md
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/core/net_isolation.h"
#include "midigenesis/qt/extensions.h"

using namespace mg;
using namespace mg::qt;

namespace {

ExtensionManifest probe(const QTemporaryDir& root) {
    const QString dir = root.filePath("net_probe");
    QDir().mkpath(dir);
#ifdef _WIN32
    const QString exe = "net_probe_extension.exe";
#else
    const QString exe = "net_probe_extension";
#endif
    if (!QFile::copy(QString(MG_NET_PROBE_EXTENSION), dir + "/" + exe)) return {};
    QFile::setPermissions(dir + "/" + exe, QFile::permissions(QString(MG_NET_PROBE_EXTENSION)));
    QFile f(dir + "/extension.json");
    if (!f.open(QIODevice::WriteOnly)) return {};
    f.write(QByteArray(R"({"schema":"midigenesis.extension","id":"net_probe","name":"Net probe","version":"1.0.0","apiVersion":1,)"
                       R"("license":"MIT","capabilities":["generator"],"executable":")") + exe.toUtf8() + "\"}");
    f.close();
    for (const auto& m : discoverExtensions(root.path()))
        if (m.id == "net_probe") return m;
    return {};
}

}  // namespace

class ExtensionIsolationCheck : public QObject {
    Q_OBJECT
private slots:
    void extensionHasNoNetwork() {
        QTemporaryDir root;
        const auto m = probe(root);
        QVERIFY2(m.valid, qPrintable(m.problem));
        const auto launch = platform::noNetworkLaunch("x", {});
        ExtensionHost host;
        auto st = host.enable(m);
        QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
        auto notes = host.generate("net_probe", 0, 1920, 60, 84);
        QVERIFY2(notes.ok(), notes.ok() ? "" : notes.error().message.c_str());
        QCOMPARE(notes.value().size(), std::size_t(3));
        const bool v4 = notes.value()[0].pitch == 61, v6 = notes.value()[1].pitch == 61, unixSocket = notes.value()[2].pitch == 61;
        std::printf("platform %s, mechanism %s: isolated %d; IPv4 socket %s, IPv6 socket %s, Unix socket %s\n",
                    launch.required ? "requires isolation" : "outside the acceptance", launch.mechanism.c_str(), host.networkIsolated("net_probe") ? 1 : 0,
                    v4 ? "OPENED" : "refused", v6 ? "OPENED" : "refused", unixSocket ? "opened" : "refused");
        if (!launch.required) {
            QVERIFY(!host.networkIsolated("net_probe"));
            host.disable("net_probe");
            std::printf("extension_isolation_check: OK (not applicable on this platform)\n");
            QSKIP("extensions are isolated on Linux and macOS only (MG-2022)");
        }
        QVERIFY(host.networkIsolated("net_probe"));
        QVERIFY2(!v4, "an extension opened an IPv4 socket");
        QVERIFY2(!v6, "an extension opened an IPv6 socket");
        host.disable("net_probe");

        // fail closed: isolation unavailable -> the extension is refused (one case, so OK prints only when all passed)
        qputenv("MG_TEST_NET_ISOLATION", "unavailable");
        ExtensionHost refused;
        auto st2 = refused.enable(m);
        qunsetenv("MG_TEST_NET_ISOLATION");
        QVERIFY(!st2.ok());
        QCOMPARE(st2.error().code, std::string("worker.isolation"));
        QVERIFY(!refused.enabled("net_probe"));
        std::printf("extension_isolation_check: OK\n");
    }
};

MG_QTEST_GUILESS_MAIN(extension_isolation_check, ExtensionIsolationCheck)
#include "extension_isolation_check.moc"
