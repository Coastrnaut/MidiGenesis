// Ledger library (MG-837, R6-261): repository paths, byte-identical load/save, the plan parser and the round and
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
// the ledger's lock. Refused when the ledger is not the one that was loaded (checked twice, the last time just before
// the replace).
void saveLedger(const fs::path& ledger, Value& doc, bool crlf, const std::string& now);
// MG-3434: takes this ledger's lock for the rest of the process (at once when this process already holds it). The system
// releases it when the process ends, also after a crash. Writing commands call it before they load; saveLedger calls it
// for any that did not. Waits up to 10 minutes for another run, then throws. Also refuses test switches without marker.
void holdLedgerLock(const fs::path& ledger);
// Writes `bytes` to a new file named after this process in p's folder and puts it in place of p in one step, so p is
// always the old or the new file. `beforeReplace` runs just before that step; when it throws, p stays as it was. Throws
// PythonError on failure, with p as it was.
void writeFileAtomic(const fs::path& p, std::string_view bytes, const std::function<void()>& beforeReplace = {});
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
// and the ledger): the ids and the repair. "" when there is none, or when the ledger holds no backlog records at all.
std::string planIdsWithoutRecord(const Value& doc, const std::vector<PlanFeature>& plan, const Paths& paths);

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
