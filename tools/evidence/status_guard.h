// MG-2084: the sealed/paid guard of `mg_evidence run-all` and `mg_evidence run`
// (specs/2084-mg-2084-evidence-checks-mg-evidence-system-guard).
//
// Reads only a status records document (default: the results registry under the root; `--status-records FILE`
// names another one of the same shape). An entry is sealed when its record has status "not_run" and reason
// "holdout_sealed"; it is paid when its record has a numeric provider_spend_usd above zero. A guarded run refuses
// (exit 7, evidence.refused.sealed, else evidence.refused.paid) before it writes anything. Nothing overrides it:
// unsealing is an owner decision made in the records. A malformed named file ends with exit 3
// (evidence.io.status_records).
//
// Sealed list (research ruling, 2026-12-20): kAlwaysSealed, the ids in the dated sealed list under the root
// (kSealedListFile) and the ids in a list named with `--sealed-list FILE` are all sealed whatever the records say. A
// named list only adds ids, and no root, list or option unseals kAlwaysSealed (amendments/001.md). The guard fails closed: a missing,
// unreadable or malformed list refuses the run (exit 7, evidence.refused.sealed_list). It reads only that file and
// the status records, never a holdout path.
#pragma once

#include "midigenesis/core/json.h"

#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace mgevidence::guard {

inline constexpr const char* kStatusRecordsFile = "docs/lab/engineering/rounds/round6/results/registry.json";

inline constexpr const char* kSealedListFile = "docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json";
inline constexpr const char* kSealedListSchema = "mg.evidence.sealed_entries/1";

// Sealed in every run, whatever the files say. Changing this needs the owner's decision to unseal.
inline constexpr const char* kAlwaysSealed[] = {"E43", "E63"};

struct StatusRecord {
    bool sealed = false;
    bool paid = false;
};

using StatusRecords = std::map<std::string, StatusRecord>;

// The named file, or the default file under `root` when it exists (no records otherwise). Throws EvidenceError.
StatusRecords loadStatusRecords(const std::filesystem::path& root, const std::optional<std::filesystem::path>& named);

// kAlwaysSealed, the list under `root` and the named list together. The list under the root may be absent only when
// another is named. Fails closed: any problem throws
// EvidenceError (exit 7, evidence.refused.sealed_list).
std::set<std::string> loadSealedList(const std::filesystem::path& root, const std::optional<std::filesystem::path>& named);

// Both inputs of a guarded run: the sealed list first (fail closed), then the status records; listed ids are sealed.
StatusRecords loadGuardInputs(const std::filesystem::path& root, const std::optional<std::filesystem::path>& namedRecords,
                              const std::optional<std::filesystem::path>& namedSealedList);

// Throws EvidenceError (exit 7) when any of `ids` (listed in the given order) is sealed or paid.
void refuseSealedOrPaid(const StatusRecords& records, const std::vector<std::string>& ids, const std::string& what);

}  // namespace mgevidence::guard
