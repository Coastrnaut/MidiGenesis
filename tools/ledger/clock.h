// ledger.py now() (MG-838, R6-262): the UTC time to the second as "YYYY-MM-DDTHH:MM:SS+00:00". The environment
// variable MG_LEDGER_NOW (non-empty) replaces it: the differential tests run ledger.py and mg_ledger with one fixed
// time so the written ledgers can be compared byte for byte. A run that uses it says so once on stderr. Standard C++20 (std::chrono) only.
#pragma once

#include <string>

namespace mgledger {

std::string nowIso();

}  // namespace mgledger
