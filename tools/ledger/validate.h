// Port of `ledger.py validate` (MG-837, R6-261): every rule and message of validate(), _validate_body(),
// dependency_rules(), round2_rules() and the wording-note rules, with the batched git prefetch.
#pragma once

#include "json.h"
#include "ledger.h"

#include <string>
#include <vector>

namespace mgledger {

// The violation messages in ledger.py order (UTF-8). Throws PythonError where ledger.py raises.
std::vector<std::string> validateLedger(const Value& d, const Paths& paths);

}  // namespace mgledger
