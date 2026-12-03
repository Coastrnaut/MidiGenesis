#pragma once
// real_validation as a library (MG-607): the developer tool's commands, callable in process so that the mock-only test
// (tests/qt/test_real_validation_connect.cpp) drives the very same code the lead runs against real providers. Requires
// an existing QCoreApplication. args[0] is the program name, args[1] the command, then "--key value" pairs.
#include <QStringList>

namespace mgrv {
int run(const QStringList& args);
}  // namespace mgrv
