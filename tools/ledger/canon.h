// Compact JSON forms of ledger.py (MG-838, R6-262): canon() = json.dumps(obj, sort_keys=True, separators=(",", ":"),
// ensure_ascii=False) and the id-map proposal notes = json.dumps(v, ensure_ascii=False, separators=(",", ":")).
#pragma once

#include "json.h"

#include <string>

namespace mgledger {

std::string dumpCompact(const Value& v, bool sortKeys, bool ensureAscii);
inline std::string canon(const Value& v) { return dumpCompact(v, true, false); }

}  // namespace mgledger
