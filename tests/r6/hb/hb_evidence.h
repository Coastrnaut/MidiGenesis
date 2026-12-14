// MG-970 (the platform plan HB): shared test code of the converted evidence-pipeline harnesses (MG-970..MG-973).
// Runs `mg_evidence` as a subprocess (T4) and reads its JSON stdout with the HA test-only JSON reader; never includes or
// links mg_evidence code (T1). Contract: specs/970-mg-970-convert-bundle-cleanroom-selfcheck/contracts/hb-common.md.
// Product-free: standard library, OS process API (through tests/harness) and tests/harness headers only.
#pragma once

#include "json_canon.h"
#include "subprocess.h"

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace hb {

namespace fs = std::filesystem;

// The programs a converted test drives, from `--midigenesis --studio-core --mg-evidence --python --source`.
struct Bins {
    fs::path midigenesis;
    fs::path studioCore;
    fs::path mgEvidence;
    fs::path python;
    fs::path source;    // repository root (fixtures, scripts/experiments/run_experiment.py)
    std::string error;  // non-empty when a required option is missing
};

Bins parseBins(int argc, char** argv);
// The value after `--name` (or after `--name=`), or nullopt.
std::optional<std::string> option(int argc, char** argv, const std::string& name);
bool flag(int argc, char** argv, const std::string& name);

struct EvidenceRun {
    mgh::RunResult r;
    bool hasDoc = false;  // stdout parsed as one JSON value
    mgh::JsonValue doc;
    int code() const { return r.exitCode; }
    // A string member of the parsed document, or "" (also when there is no document).
    std::string str(const std::string& key) const;
    std::string brief() const;  // exit code and the tails of stdout and stderr for a FAIL message
};

// `mg_evidence <args> --root <root>` (no --root when root is empty) in cwd. `run-all` also gets
// `--python <python> --runner <source>/scripts/experiments/run_experiment.py`, as the old harness passed them.
EvidenceRun runEvidence(const Bins& bins, std::vector<std::string> args, const fs::path& root, const fs::path& cwd,
                        double timeoutSeconds = 900.0);
// Any program with the parsed-JSON result (runner, studio CLI).
EvidenceRun runJson(const mgh::RunSpec& spec);
// The run-all command line (program and arguments) as runEvidence builds it, for detached starts.
std::vector<std::string> evidenceCommand(const Bins& bins, std::vector<std::string> args, const fs::path& root);

// The content root recorded beside a run folder's bundle (bundle-manifest.json), or nullopt.
std::optional<std::string> contentRoot(const fs::path& runFolder);

// JSON helpers on the HA reader's values.
const mgh::JsonValue* member(const mgh::JsonValue& v, const std::string& key);
std::string text(const mgh::JsonValue* v);  // string or number spelling, "" for null or absent
std::vector<std::string> strings(const mgh::JsonValue* v);  // array of strings (others skipped)
mgh::JsonValue jstring(const std::string& s);
mgh::JsonValue jnumber(const std::string& spelling);
mgh::JsonValue jarray(const std::vector<std::string>& items);
mgh::JsonValue jobject();
// Python `json.dumps(v, indent=2, sort_keys=True)` byte form (ASCII escapes for non-ASCII, as ensure_ascii does).
std::string pyDumps(const mgh::JsonValue& v, bool ensureAscii = true);  // false: UTF-8 kept, as ensure_ascii=False
// `entries[*].id -> entries[*][field]` as text, for status maps of run-all summaries and plans.
std::map<std::string, std::string> byId(const mgh::JsonValue& doc, const std::string& field);
std::string show(const std::map<std::string, std::string>& m);  // {A: x, B: y}

// Every file below a folder: relative generic path -> bytes.
std::map<std::string, std::string> snapshot(const fs::path& folder);
// Every file below a folder: relative generic path -> sha256.
std::map<std::string, std::string> digest(const fs::path& folder);
std::string readText(const fs::path& p);  // "" when unreadable
std::string tail(const std::string& s, std::size_t n);

}  // namespace hb
