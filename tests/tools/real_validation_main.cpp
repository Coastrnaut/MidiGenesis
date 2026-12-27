// mg_real_run: the paid-run client (MG-1081), its own executable, never a program of a test runner. The commands live in
// real_validation.cpp (library mg_real_validation, also driven in process by the mock-only tests).
//   mg_real_run resume|resolve|fullsong|bench|connect|aisong|production|spend-total --key value ...
// Same process set-up as the test runners' main (mg_headless.h): no critical-error, fault or abort dialogs, offscreen Qt.
#include <QCoreApplication>

#include "mg_headless.h"
#include "real_validation.h"

int main(int argc, char** argv) {
    // MG-4742: the consented paid runs. This program does not turn the live-call guard on by itself; a given value holds.
    mg::test::prepareHeadlessStart(argc, argv, mg::test::LiveCalls::AsGiven);
    QCoreApplication app(argc, argv);
    return mgrv::runPaidClient(app.arguments());
}
