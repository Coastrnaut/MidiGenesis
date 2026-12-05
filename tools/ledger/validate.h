// Port of `ledger.py validate` (MG-837, R6-261): every rule and message of validate(), _validate_body(),
// dependency_rules(), round2_rules() and the wording-note rules, with the batched git prefetch.
#pragma once

#include "json.h"
#include "ledger.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace mgledger {

// The violation messages in ledger.py order (UTF-8). Throws PythonError where ledger.py raises.
// Owner 2026-12-05: .autonomy/evidence/ is local only (gitignored, not in git). A recorded evidence log or manifest that
// is absent locally is no violation (fresh clone, CI); a present file is still hash-checked. `absent` (when given)
// receives the number of absent references.
std::vector<std::string> validateLedger(const Value& d, const Paths& paths, size_t* absent = nullptr);
// The info line `validate` prints when recorded evidence files are absent locally (n > 0).
std::string absentEvidenceNote(size_t n);

// ledger.py _git_run(): exit code and stdout decoded with the locale code page and stripped (MG-838: shared with the
// wording and extend commands). Throws PythonError where Python's decoding raises.
std::pair<int, std::string> gitRunLocale(const fs::path& root, const std::vector<std::string>& args,
                                         const std::optional<std::string>& in = std::nullopt);
// doc_blob(rel): `git hash-object -- rel` of the working-tree file; nullopt when absent or git fails.
std::optional<std::string> docBlobAt(const fs::path& root, const std::string& rel);
// id_set_change(): "" when spec.md's FR-/SC- id set equals the one at the gated revision, else the description.
std::string idSetChangeAt(const fs::path& root, const std::string& sp, const std::string& rev);

}  // namespace mgledger
