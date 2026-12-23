// Planted Qt test program for core.test_temp_root (MG-4426, tests/governance/temp_root_test.cmake): writes a file in its
// folder in the user's test data and names it. With MG_PROBE_DIE=1 it then ends at once, as after a kill; its next run
// must remove that folder (QtTestIsolation in tests/support/mg_test_main.h).
#include <QtTest/QtTest>

#include <cstdio>
#include <cstdlib>

#include "mg_test_main.h"

class TempRootQtProbe : public QObject {
    Q_OBJECT
private slots:
    void writesInItsDataFolder() {
        const QDir data(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
        QVERIFY(data.mkpath(QStringLiteral(".")));
        QFile file(data.filePath(QStringLiteral("probe.txt")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("left on purpose\n");
        file.close();
        std::printf("data=%s\n", qPrintable(data.path()));
        std::fflush(stdout);
        if (qEnvironmentVariableIntValue("MG_PROBE_DIE") == 1) std::_Exit(9);
    }
};

MG_QTEST_GUILESS_MAIN(temp_root_qt_probe, TempRootQtProbe)
#include "temp_root_qt_probe.moc"
