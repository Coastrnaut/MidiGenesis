// Ledger library (MG-837, R6-261): repository paths, byte-identical load/save, the plan parser and the round and
// amendment bookkeeping of scripts/ledger.py that `validate` needs.
#pragma once

#include "json.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace mgledger {

namespace fs = std::filesystem;

struct Paths {
    fs::path root;    // ledger.py ROOT
    fs::path ledger;  // MG_LEDGER_PATH or ROOT/ledger/ledger.json
    fs::path spec;    // MG_PLAN_PATH or ROOT/docs/lab/engineering/autocreator.md
    fs::path idMap;   // MG_ID_MAP_PATH (when non-empty) or ROOT/docs/lab/engineering/rounds/round6/id-map.json
};

// Repository layout (lead chore 2026-12-05, owner: drop .autonomy/, keep the ledger process): the tracked ledger state
// is ledger/ (ledger.json, baseline/); gate evidence is local only, under out/evidence/<feature>/<run id>/ (gitignored,
// never committed). The ledger keeps the per-check summary (command, exit code, log sha256, run id, revision).
// Records made before the move name their evidence .autonomy/evidence/<rest>; that resolves to out/evidence/<rest>.
// An evidence file that is absent locally is "local evidence not available" (not an error); a present file is still
// verified against its recorded hash.
inline constexpr const char* kLedgerRel = "ledger/ledger.json";
inline constexpr const char* kLegacyLedgerRel = ".autonomy/ledger.json";  // only for `git show REV:` of older revisions
inline constexpr const char* kEvidenceRel = "out/evidence";
inline constexpr const char* kLegacyEvidencePrefix = ".autonomy/evidence/";
// True when a recorded path names gate evidence (out/evidence/... or the legacy .autonomy/evidence/...; either slash).
bool isEvidencePath(const std::string& recorded);
// Where a recorded path lives locally: legacy evidence prefix -> ROOT/out/evidence/<rest>; absolute paths unchanged;
// any other relative path under ROOT.
fs::path resolveRecorded(const fs::path& root, const std::string& recorded);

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
// ledger.py save(): sets the top-level updated_utc to `now`, writes <ledger>.json.tmp and renames it over the ledger.
void saveLedger(const fs::path& ledger, Value& doc, bool crlf, const std::string& now);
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
