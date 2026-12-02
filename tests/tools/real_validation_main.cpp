// real_validation developer tool entry point; the commands live in real_validation.cpp (library mg_real_validation).
#include <QCoreApplication>

#include "real_validation.h"

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    return mgrv::run(app.arguments());
}
