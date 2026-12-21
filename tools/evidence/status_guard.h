// MG-2084: the sealed/paid guard of `mg_evidence run-all` and `mg_evidence run`
// (specs/2084-mg-2084-evidence-checks-mg-evidence-system-guard).
//
// Reads only a status records document (default: the results registry under the root; `--status-records FILE`
// names another one of the same shape). An entry is sealed when its record has status "not_run" and reason
// "holdout_sealed"; it is paid when its record has a numeric provider_spend_usd above zero. A guarded run refuses
// (exit 7, evidence.refused.sealed, else evidence.refused.paid) before it writes anything. Nothing overrides it:
// unsealing is an owner decision made in the records. MG-3811: a run-all of the full set skips these entries and what
// depends on them instead of refusing; a named entry (--only, run --entry) is still refused. A malformed named file ends with exit 3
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
#include <utility>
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

// MG-3811: why a run of the full set leaves an entry out.
struct Skip {
    std::string reason;                     // holdout_sealed, else paid_run_of_record, else "depends on skipped <ids>"
    std::vector<std::string> dependencies;  // of an entry that is only a dependent: its direct skipped dependencies
};

// The entries a run of the full set skips: the sealed and paid ones and everything that depends on them. `order` holds
// each entry with its dependencies, dependencies first.
std::map<std::string, Skip> skipsOfFullSet(const StatusRecords& records,
                                           const std::vector<std::pair<std::string, std::vector<std::string>>>& order);

// MG-3810 (specs/3810-mg-3810-sealed-entries-equiv-prereg/data-model.md): `equiv run` and a prereg run refuse sealed
// ids only. Letter case never matters in the three text rules.

// The ids of `records` that are sealed.
std::vector<std::string> sealedIds(const StatusRecords& records);

// Throws EvidenceError (exit 7, evidence.refused.sealed) when `found` is not empty: "refused: <what> [ids]; ...".
void refuseSealed(const std::vector<std::string>& found, const std::string& what);

// The text holds the id as a whole word: no letter or digit directly before or after it.
bool holdsId(const std::string& text, const std::string& id);

// The text points to the entry's own code: experiments/<id>, experiments.<id>, import <id>, <id>/analysis, entries/<id>.
bool pointsToEntryCode(const std::string& text, const std::string& id);

// A frozen experiment names the id as its entry: in its name, in the title or a heading of prereg.md, in a field of
// prereg.md whose label begins with "Entry", or in run.py as a quoted value or after --entry. A mention in prose does not
// count.
bool preregNamesEntry(const std::string& name, const std::string& preregMd, const std::string& runPy, const std::string& id);

}  // namespace mgevidence::guard
