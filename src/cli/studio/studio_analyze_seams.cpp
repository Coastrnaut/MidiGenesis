// MG-891 (R6 seam route): the seams block of `studio analyze --all`. Analysis only: this is the one studio source that
// names the held-out seam report (tests/r6/seams/seam_contract_frozen.cmake lists it with exact counts). It receives
// the realised song and never the engine mode; no realisation, compile or snapshot path calls it.
#include "studio_core.h"

#include "midigenesis/analysis/seam_metrics.h"

namespace mg::studio {

// The per-boundary seam report of `score`, serialised exactly as `midigenesis analyze --all` prints it.
Json analyzeSeamsBlock(const Composition& score) { return analysis::seamReportToJson(analysis::seamReport(score)); }

}  // namespace mg::studio
