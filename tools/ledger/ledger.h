// Ledger library (MG-837): repository paths, byte-identical load/save, the plan parser and the round and
// amendment bookkeeping of scripts/ledger.py that `validate` needs.
#pragma once

#include "json.h"

#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mgledger {

namespace fs = std::filesystem;

struct Paths {
    fs::path root;    // ledger.py ROOT
    fs::path ledger;  // MG_LEDGER_PATH or ROOT/.autonomy/ledger.json
    fs::path spec;    // MG_PLAN_PATH or ROOT/docs/lab/engineering/autocreator.md
    fs::path idMap;   // MG_ID_MAP_PATH (when non-empty) or ROOT/docs/lab/engineering/rounds/round6/id-map.json
    // MG-3434: the text to read in place of backlogPlanFile(), to check a plan before it is written
    std::optional<std::string> backlogPlanText;
};

// root: --root value, else the first folder upwards from the working directory that holds a `.git` entry.
std::optional<Paths> resolvePaths(const std::optional<fs::path>& root);

fs::path pathFromUtf8(const std::string& s);
std::string pathToUtf8(const fs::path& p);

struct LoadedLedger {
    Value doc;
    bool crlf = false;  // the input's line ending form, kept on save (plan A1)
};

// Reads like ledger.py load() (strict UTF-8, json.loads); throws PythonError when Python would raise.
LoadedLedger loadLedger(const fs::path& p);
// json.dumps(doc, indent=2) + "\n" with the given line ending form.
std::string serializeLedger(const Value& doc, bool crlf);
// ledger.py save(): sets the top-level updated_utc to `now` and puts the new file in place with writeFileAtomic, under
// the ledger's lock. Refused when the ledger is not the one that was loaded (checked first, and again just before every
// attempt to replace it).
void saveLedger(const fs::path& ledger, Value& doc, bool crlf, const std::string& now);
// MG-3434: takes this ledger's lock for the rest of the process (at once when this process already holds it). The system
// releases it when the process ends, also after a crash. Writing commands call it before they load; saveLedger calls it
// for any that did not. Waits up to 10 minutes for another run, then throws; throws at once when the system cannot create
// the lock. Also refuses test switches without marker.
void holdLedgerLock(const fs::path& ledger);
// Writes `bytes` to a new file named after this process in p's folder and puts it in place of p in one step, so p is
// always the old or the new file. Another program that has p open can make Windows refuse the step; it is tried again for
// about two seconds. `beforeReplace` runs just before every attempt; when it throws, p is left alone. Throws PythonError
// on failure, with p left alone.
void writeFileAtomic(const fs::path& p, std::string_view bytes, const std::function<void()>& beforeReplace = {});
// MG-4880 (the ledger itself): like writeFileAtomic, but the old file is moved aside before `check` runs on it (the path
// given, empty when there was none) and the new file is given the name without replacing anything
// (mg::platform::checkedPlace), so a file another writer put there after the check is never replaced: then throws
// "stale ledger: the ledger changed during the save; ..." naming the files, and the other writer's file is kept.
void writeLedgerFile(const fs::path& p, std::string_view bytes, const std::function<void(const fs::path&)>& check);
// The bytes of p, nullopt when it does not exist. A file another program has locked is tried for about two seconds, then
// PythonError.
std::optional<std::string> readIfPresent(const fs::path& p);
// A test-only environment switch: "" when it is not set. Throws when the folder of `target` (the file the switch acts
// on) does not hold the marker file mg_ledger_test_copy, so a switch set by accident never touches a real file.
std::string testSwitch(const char* name, const fs::path& target);
// str(Path(s)) for a relative or absolute path text: platform separators, "." and empty parts dropped.
std::string pyPathStr(const std::string& s);

struct PlanFeature {
    std::string id;
    std::string name;                  // heading text after " — ", stripped
    std::optional<std::string> phase;  // the last "### Phase — " heading before it (None before the first)
    bool hasPredecessors = false;      // the dependency line matched ("predecessors" in the entry)
    std::vector<std::string> predecessors;
    std::string slug, scope, acceptance;  // from the dependency line (only when hasPredecessors)
};
// parse_spec(): every plan document in ID order; throws PythonError on a missing or non-UTF-8 required document.
std::vector<PlanFeature> parseSpec(const Paths& paths);

// The plan file `mg_ledger allocate` appends to: the backlog plan, or the MG_PLAN_PATH plan.
fs::path backlogPlanFile(const Paths& paths);
// MG-3434: the problem when a plan entry from the first backlog id on has no ledger record (a run ended between the plan
// and the ledger, or a merge dropped the records): the ids and the repair. "" when there is none, or when the ledger holds no backlog records at all.
std::string planIdsWithoutRecord(const Value& doc, const std::vector<PlanFeature>& plan, const Paths& paths);
// The same state also shows for a moment while another run allocates (the plan is written first). When it shows, this
// takes the ledger's lock for the rest of the process, so that run has ended, and loads the ledger again. The caller reads
// the plan after it. Does nothing otherwise.
void settlePlanAndLedger(const Paths& paths, LoadedLedger& loaded);

struct Amendment {
    std::string name;
    std::vector<std::string> ids;
};
// round6_amendments() of the id map (an unreadable id map has none); throws PythonError where the import would fail.
std::vector<Amendment> round6Amendments(const Paths& paths);
// span_ids("MG-828..MG-835")
std::vector<std::string> spanIds(const std::string& span);
// declared_total(d); nullopt without a round block.
std::optional<long long> declaredTotal(const Value& d, const std::vector<Amendment>& amendments);

}  // namespace mgledger
