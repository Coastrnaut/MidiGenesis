// MG-3811: what a full run covered (specs/3811-mg-3811-run-all-skips-sealed-paid/data-model.md): the numbers of
// registered, run, reused and skipped entries and the skipped list. run-all writes the block `coverage` into
// summary.json when the set holds a sealed or paid entry; the bundle, the reproduction and the release copy it.
#pragma once

#include "midigenesis/core/json.h"

#include <set>
#include <string>

namespace mgevidence::coverage {

// The block for the status rows of a run; `skipped` names the rows that were left out on purpose. The numbers ran,
// reused, skipped and not_completed add up to registered.
mg::Json of(const mg::Json& statusRows, const std::set<std::string>& skipped);

// The document carries a coverage block.
bool has(const mg::Json& doc);

// The skipped ids of a document's coverage block (empty without one).
std::set<std::string> skippedIds(const mg::Json& doc);

// The reason of a skipped id in a document's coverage block ("" when it is not listed).
std::string reasonOf(const mg::Json& doc, const std::string& id);

// One line for people: "38 of 42 ran, 0 reused, 4 skipped (E43: holdout_sealed; ...)".
std::string line(const mg::Json& block);

}  // namespace mgevidence::coverage
