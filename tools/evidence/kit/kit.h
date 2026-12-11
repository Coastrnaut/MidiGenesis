// MG-1042 (Round 8 F46 KIT-01): typed kit experiment definitions for mg_evidence (contract:
// specs/1042-mg-1042-kit-definitions/contracts/cli.md). A definition (mg.kit.definition/1) is a data file; operation
// ids and brief sets resolve only through two explicit catalog files. Every refusal exits 5 with a code from the closed
// evidence.kit.* set and a message that starts with the JSON field path of the fault ("$" for the whole document).
// Inputs are read through mg::readLimited (MG-1025), parsed with the strict MG-1024 limits, ids are checked with the
// MG-1032 grammar (mg::ids::isSimpleName) and helper errors map through fromHelperError (MG-1023). Outputs are written
// with mg::saveAtomic and an existing output is refused. Nothing here opens a file that was not named on the command
// line, starts a process or opens a connection.
#pragma once

#include "cli.h"
#include "midigenesis/core/json.h"

#include <cstdint>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence::kit {

inline constexpr const char* kDefinitionSchema = "mg.kit.definition/1";
inline constexpr const char* kOperationsSchema = "mg.kit.operations/1";
inline constexpr const char* kBriefSetsSchema = "mg.kit.brief_sets/1";
inline constexpr const char* kDifferencesSchema = "mg.kit.differences/1";
inline constexpr const char* kSuccessorSchema = "mg.kit.successor/1";
inline constexpr const char* kKitVersion = "kit/1 (MG-1042)";
inline constexpr std::size_t kMaxInputBytes = 1024u * 1024u;          // definitions, catalogs, differences
inline constexpr std::size_t kMaxRegistryBytes = 8u * 1024u * 1024u;  // the legacy registry copy
inline constexpr int kMaxDepth = 16;

// The closed refusal set of FR-002 (each is used as evidence.kit.<code>).
inline const std::set<std::string>& codes() {
    static const std::set<std::string> c = {"missing_field",     "unknown_field",  "type",        "range",
                                            "duplicate_id",      "duplicate_key",  "version_unknown",
                                            "operation_unknown", "brief_set_unknown", "path",     "mode_budget",
                                            "too_large",         "encoding",       "draft",       "equivalence_unsigned",
                                            "legacy_unknown",    "differences_empty", "exists"};
    return c;
}

// Throws EvidenceError(5, "evidence.kit.<code>", "<path>: <message>").
[[noreturn]] void refuse(const std::string& code, const std::string& path, const std::string& message);

// The files a command opened, in order (canonical absolute generic paths); written by --trace-opens FILE.
std::vector<std::string>& openTrace();

// Reads one named input (recorded in the trace): io failures exit 3 (MG-1023 mapping), a larger file is too_large,
// a byte-order mark or invalid UTF-8 is encoding. Then parses with depth <= 16 and the strict integer and UTF-8 rules;
// duplicate keys are duplicate_key, an integer outside int64 is range, any other parse failure is type (path "$").
struct Input {
    std::string file;   // as given
    std::string bytes;  // exact file bytes
    mg::Json doc;
    // Key order of every object in the input bytes, by field path ("" is the root).
    std::map<std::string, std::vector<std::string>> keyOrder;
};
Input readInput(const std::string& file, std::size_t maxBytes = kMaxInputBytes);

// sha256 of the bytes with CRLF folded to LF (one value for LF and CRLF checkouts).
std::string lfSha256(const std::string& bytes);

struct Catalogs {
    std::vector<std::pair<std::string, std::int64_t>> operations;  // file order
    std::vector<std::pair<std::string, std::int64_t>> briefSets;   // file order
    std::vector<std::string> briefSetHashes;                       // sha256 of each brief set, same order (MG-1043)
    std::string operationsSha256, briefSetsSha256;
    bool hasOperation(const std::string& id, std::int64_t v) const;
    bool hasBriefSet(const std::string& id, std::int64_t v) const;
    std::string briefSetHash(const std::string& id, std::int64_t v) const;  // "" when not listed
};
Catalogs loadCatalogs(const std::string& operationsFile, const std::string& briefSetsFile);

struct Definition {
    std::string file, id, canonical, sha256;
    mg::Json doc;
};
// Validates one definition (FR-001..FR-008, FR-015, FR-016) against the catalogs.
Definition validateDefinition(const Input& in, const Catalogs& cat);

// The reader's field table (mg.kit.describe/1): per object, each field with type, required, bounds and enumeration.
mg::Json describe();

// Legacy registry (kit migrate, kit map; migrate.cpp).
struct Legacy {
    std::string registrySha256;
    mg::Json entry;  // the one entry
    std::string id, entrySha256;
};
Legacy readLegacy(const std::string& registryFile, const std::string& entryId);
mg::Json dispositionRows(const Legacy& legacy);  // one row per legacy field, fixed order (FR-009)
mg::Json migrationDraft(const Legacy& legacy);
mg::Json readDifferences(const std::string& file);  // the person-written rows (non-empty)

// Refuses an existing output (exists), then writes atomically; nothing is written on a refusal.
void refuseExisting(const std::string& out);
void writeNew(const std::string& out, const std::string& bytes);

// Simple-id check of FR-003 at a field path: a path-like value is path, any other bad value is range.
void requireSimpleId(const mg::Json& v, const std::string& path);

std::string toolVersion();

}  // namespace mgevidence::kit
