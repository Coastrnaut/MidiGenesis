#pragma once
// Session audit file reader shared by `studio audit export` (MG-677) and `--provider replay:<audit>` (MG-685): a raw
// session audit JSON file or an `MGAUDIT1 plain <sha256>` file (at most 64 MiB); an `MGAUDIT1 dpapi` file is refused
// (decrypting it is a per-user act of the Qt layer). Errors: studio.io.audit, studio.io.audit_encrypted (3),
// studio.parse.audit (4). Qt-free.
#include <string>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/core/result.h"

namespace mg::studio {

Result<ai::SessionAudit> readAuditFile(const std::string& path);

// The person's prices as `params.prices`: an array of {model, input_per_mtok, output_per_mtok, cache_write_per_mtok,
// cache_read_per_mtok}; null gives an empty table. Error: studio.usage.prices (2). Also used by `role run` (MG-1319).
Result<ai::PriceTable> readPrices(const Json& prices);

}  // namespace mg::studio
