#pragma once
// MG-252 catalog integration rules (Qt-free): metadata completeness, closed category vocabulary, id/parameter-name
// patterns shared with the MCP strategy schemas, and the round-2 count target. Pure function over a registry;
// fixture runs, MGL reachability and genre-profile references are checked by `catalog_tool integration-check`.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen {

inline constexpr std::size_t kCatalogStrategyTarget = 250;  // constitution: >= 250 distinct runnable strategies

struct CatalogGap {
    std::string id;      // strategy id, or "*" for catalog-wide gaps
    std::string kind;    // metadata | vocabulary | parameter | count | duplicate (+ run | fixture | mgl | profile in the tool)
    std::string detail;  // human-readable
};

// Closed, sorted category vocabulary; adding a category is an explicit edit here plus documentation.
const std::vector<std::string>& catalogCategoryVocabulary();
bool isCatalogId(const std::string& s);         // ^[a-z][a-z0-9_]{0,63}$
bool isCatalogParamName(const std::string& s);  // ^[a-z][a-z0-9_]{0,31}$

// Every gap of every entry (disabled entries included), plus a "count" gap when fewer than `target` entries exist.
std::vector<CatalogGap> validateCatalogMetadata(const GeneratorRegistry& registry, std::size_t target = kCatalogStrategyTarget);

}  // namespace mg::gen
