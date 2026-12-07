// Per-table PROV-JSON lineage records (MG-910, Round 7 G2): evidence.py lineage write / query / check (MG-796) in
// C++. A record links a paper table or number through its render activity to the result files, the runs that made
// them and the runs' inputs (entry, fixture set, seeds, executables, command lines), all read from a bundle.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <string>

namespace mgevidence {

inline constexpr const char* kTableListSchema = "midigenesis.r6.table_list.v1";
inline constexpr const char* kLineageSchema = "midigenesis.r6.lineage.v1";
inline constexpr const char* kLineageCheckSchema = "midigenesis.r6.lineage_check.v1";

std::string recordName(const std::string& id);  // "<id with / as __>.prov.json"
mg::Json lineageWrite(const fs::path& bundleZip, const fs::path& tables, const fs::path& out);
mg::Json lineageCheck(const fs::path& bundleZip, const fs::path& folder);
mg::Json lineageQuery(const fs::path& folder, const std::string& id);

}  // namespace mgevidence
