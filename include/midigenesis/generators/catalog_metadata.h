#pragma once
// MG-3611 (F04 registration census) and MG-3617 (F10 versioned capability interface). Qt-free, no I/O.
// One native authority for the catalogue's public metadata: every registered strategy (disabled ones included) with
// its identity, version, family, roles, seed policy, parameter contracts (unit, bounds, default, integer, opt-in) and
// the existing-part surfaces that reach it (performance profile, policy selector, policy action). The committed
// snapshot tests/catalog/metadata.json is derived from catalogMetadata() and checked by compareCatalogMetadata().
// Contract: specs/3617-mg-3617-mgchart-versioned-capability-interface/contracts/catalog-metadata.md
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/math.h"

namespace mg::gen {

inline constexpr const char* kCatalogMetadataSchema = "midigenesis.catalog-metadata";
// Readers accept the same major version and ignore unknown fields; a new major refuses.
inline constexpr int kCatalogMetadataSchemaVersion = 1;

// Primary census class of an id: profile (existing-part performance adapter), action (policy action with two integer
// arguments), selector (policy match.catalogue selector) or other (generation only). One class per id; a profile
// that is also a selector or action stays a profile and carries the other surfaces as flags.
std::string catalogClass(const std::string& id);

// Unit of a parameter from the audited unit table (MG-3615). "unspecified" when the table has no entry.
std::string paramUnit(const std::string& strategyId, const std::string& paramName);

// The note fields (duration, onset, pitch, velocity, count) a parameter is declared to change on the generator
// surface; empty when the contract declares none. catalog --control and MCP generator control use it when the
// request gives no declaration.
std::set<std::string> declaredControlEffects(const std::string& strategyId, const std::string& paramName);

// MG-3692: the catalogue's version digest, sha256 of `id@version;` over every registered strategy (disabled ones
// included) in registry order. The reproducibility manifest's catalog.sha256 and the edit trace's catalogue_sha256.
std::string catalogueSha256(const GeneratorRegistry& registry);

// The versioned snapshot: {schema, schema_version, unknown_fields:"ignore", count, entries:[...]} sorted by id.
Json catalogMetadata(const GeneratorRegistry& registry);

// F04 census against a historical id list (for example tests/catalog/fixtures.json).
struct CatalogCensus {
    std::vector<std::string> added;       // registered now, not historical
    std::vector<std::string> removed;     // historical, not registered now
    std::vector<std::string> duplicates;  // registered more than once, or duplicated in the historical list
    std::vector<std::string> disabled;    // registered but disabled (kept as census rows)
    std::size_t registered = 0;
    std::size_t historical = 0;
    bool ok() const { return removed.empty() && duplicates.empty(); }
};
CatalogCensus censusAgainst(const GeneratorRegistry& registry, const std::vector<std::string>& historicalIds);
// The same check over a metadata snapshot (duplicate ids in the snapshot are reported as duplicates).
CatalogCensus censusOfSnapshot(const Json& snapshot, const std::vector<std::string>& historicalIds);

// F10 compatibility: breaking differences between an accepted snapshot and a candidate one. A removed id, a removed
// parameter, a changed unit, bound, default or integer flag, a lost surface (profile, selector, action) or a changed
// class is breaking unless `migrations` (array of {id, param?, kind, reason}) declares it. Additions and unknown
// fields are not breaking. A candidate with another schema name or a different major version is refused outright.
struct CatalogChange {
    std::string id;
    std::string param;  // empty for entry-level changes
    std::string kind;   // removed | param_removed | unit | bounds | default | integer | surface | class | schema | version
    std::string detail;
};
std::vector<CatalogChange> compareCatalogMetadata(const Json& accepted, const Json& candidate, const Json& migrations);

}  // namespace mg::gen
