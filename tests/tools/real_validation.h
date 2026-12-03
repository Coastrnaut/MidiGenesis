#pragma once
// real_validation as a library (MG-607): the developer tool's commands, callable in process so that the mock-only tests
// (tests/qt/test_real_validation_connect.cpp, tests/qt/test_real_song_production.cpp) drive the very same code the lead
// runs against real providers. Requires an existing QCoreApplication. args[0] is the program name, args[1] the command,
// then "--key value" pairs.
#include <QStringList>

namespace mgrv {
// Hard total Claude spend cap of every real run of this tool across the shared spend ledger, in USD. Owner approval
// 2026-12-03 (MG-642 and the Round 5 prompt A/Bs): another 20 USD on top of the earlier 71.711733 USD cap. Any --cap is
// clamped to it.
inline constexpr double kHardCapUsd = 91.711733;
int run(const QStringList& args);
}  // namespace mgrv
