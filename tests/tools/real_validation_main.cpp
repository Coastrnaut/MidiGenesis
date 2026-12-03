// real_validation developer tool entry point; the commands live in real_validation.cpp (library mg_real_validation).
#include "mg_test_main.h"
#include <QCoreApplication>

#include "real_validation.h"

MG_TEST_MAIN_ARGS(real_validation, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    return mgrv::run(app.arguments());
}
