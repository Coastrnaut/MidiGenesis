// The Results v2 tables and the manuscript drift check (MG-911, Round 7 G2): evidence.py tables (MG-821) and
// drift-check (MG-824) in C++. Tables are rendered only from the result files (through the results registry), the
// experiments file, the table specs and the claims family table; drift compares a manuscript with the rendered
// fragments and inline numbers and writes nothing.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence {

inline constexpr const char* kTableSpecsDir = "docs/lab/engineering/rounds/round6/evidence-release/table-specs";
inline constexpr const char* kManuscriptFile = "docs/lab/paper/manuscript.md";

struct Rendered {
    std::map<std::string, std::string> files;  // file name -> text (every table fragment and numbers.md)
    std::size_t tables = 0;
    std::size_t numbers = 0;
};

Rendered tablesRender(const fs::path& root, const mg::Json& familyTable);
std::string renderValue(const mg::Json& v, const std::string& field, const mg::Json& places);  // evidence.render_value
mg::Json driftCheck(const std::string& manuscript, const fs::path& tables);
// evidence.table_specs ids and `entries` ("all" or a list of ids), file-name order, validated (MG-955 table list)
std::vector<std::pair<std::string, mg::Json>> tableSpecEntries(const fs::path& root);

}  // namespace mgevidence
