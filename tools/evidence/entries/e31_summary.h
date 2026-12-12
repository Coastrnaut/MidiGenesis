// E31 summary means without a false zero (MG-1136, research rulings section 46, proposal b63 P3). Before MG-1136 the
// E31 analysis averaged each arm's values with a helper that pushed a 0 into an empty list, so "no data" was written
// as a measured 0 (for example A's order percentile when no A decision log could be read). meanOrNull writes JSON null
// for an empty list and records the field in a NoSource list; a non-empty list gives exactly Json(mean(values)) as
// before, so results with no empty field are byte-identical. The list is written as secondary.no_source only when it is
// not empty. Qt-free, header-only.
#pragma once

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/json.h"

#include <cstdint>
#include <string>
#include <vector>

namespace mgevidence::entries::e31summary {

inline const char* const kNoSourceReason = "no values for this arm";

// The no-source entries of one result, in write order: {"field": <dotted path below secondary>, "n": 0, "reason"}.
class NoSource {
public:
    // The mean of `values` as JSON, or null (and an entry for `field`) when there are none.
    mg::Json meanOrNull(const std::string& field, const std::vector<double>& values) {
        if (!values.empty()) return mg::Json(mg::xstats::mean(values));
        mg::Json e = mg::Json::object();
        e["field"] = mg::Json(field);
        e["n"] = mg::Json(static_cast<std::int64_t>(0));
        e["reason"] = mg::Json(kNoSourceReason);
        entries_.push(e);
        return mg::Json();
    }
    bool empty() const { return entries_.asArray().empty(); }
    const mg::Json& entries() const { return entries_; }
    // Adds secondary.no_source when at least one field had no values; leaves `secondary` untouched otherwise.
    void writeInto(mg::Json& secondary) const {
        if (!empty()) secondary["no_source"] = entries_;
    }

private:
    mg::Json entries_ = mg::Json::array();
};

}  // namespace mgevidence::entries::e31summary
