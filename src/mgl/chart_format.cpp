// MG-3594 (design v2 F5): MG Chart format preview, diff only (include/midigenesis/mgl/chart_format.h).
#include "midigenesis/mgl/chart_format.h"

namespace mg::chart {

Result<FormatPreview> previewFormat(std::string_view, Dialect dialect) {
    FormatPreview p;
    p.dialect = dialect;
    return p;  // stub: refused until the rules land
}

Json toJson(const FormatPreview&) { return Json::object(); }

}  // namespace mg::chart
