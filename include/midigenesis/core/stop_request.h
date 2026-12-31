#pragma once
// MG-4674: Ctrl+C asks a long command to stop, and the command decides where. Contract:
// specs/4674-mg-4674-cli-json-limits-and-lint/contracts/stop-and-plan-reading.md
#include <atomic>

namespace mg::platform {

// From now on the first Ctrl+C sets the returned flag (Windows: also Ctrl+Break); the next one ends the program as without this call.
// The flag stays set. A program that was started with Ctrl+C switched off keeps it off.
const std::atomic<bool>& stopOnCtrlC();

}  // namespace mg::platform
