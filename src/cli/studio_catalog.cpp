// Studio command catalog (MG-684, R6-062): stub, implemented in the next step (test-first).
#include "studio_catalog.h"

namespace mg::studio {

Json catalogJson(const Registry&, const HostInfo&) { return Json::object(); }
Result<Json> catalogForWords(const Registry&, const HostInfo&, const std::vector<std::string>&) { return Json::object(); }
int catalogMinor(const Registry&) { return 0; }
std::vector<std::string> catalogDefects(const Registry&) { return {}; }
std::vector<std::string> entryProblems(const CommandRow&) { return {}; }
std::string catalogMarkdown(const Registry&) { return {}; }
Status validateParams(const CommandRow&, const Json&) { return okStatus(); }

}  // namespace mg::studio
