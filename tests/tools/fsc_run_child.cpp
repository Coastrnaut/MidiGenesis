// MG-1134: runs one fullsong command in its own process, for the planted stops of tests/qt/fs/fsc_records.cpp
// (--kill-send ends the whole process). Usage: fsc_run_child --key value ...  Mock runs only: anything else is refused.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QStandardPaths>
#include <QStringList>

#include <cstdio>

#include "real_validation.h"

MG_TEST_MAIN_ARGS(fsc_run_child, int argc, char** argv) {
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments().mid(1);
    const auto mock = args.indexOf("--mock");
    if (mock < 0 || args.value(mock + 1) != "yes") {
        std::fprintf(stderr, "fsc_run_child: needs --mock yes\n");
        return 2;
    }
    return mgrv::run(QStringList{"real_validation", "fullsong"} + args);
}
