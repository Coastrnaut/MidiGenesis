// Owner preference loop (MG-632). See include/midigenesis/analysis/preference_loop.h. (red-phase stub)
#include "midigenesis/analysis/preference_loop.h"

namespace mg::pref {
namespace {
Error notImplemented() { return Error{"pref.loop.not_implemented", "not implemented"}; }
}  // namespace
std::string LoopPackage::clipName(int, char) const { return {}; }
Result<LoopPackage> planListeningPackage(const LoopDesign&) { return notImplemented(); }
Json loopKeyJson(const LoopPackage&) { return Json::object(); }
Result<LoopPackage> parseLoopKey(std::string_view) { return notImplemented(); }
std::string blankSheetCsv(const LoopPackage&) { return {}; }
Status writeListeningPackage(const LoopPackage&, const std::string&, const std::string&) { return notImplemented(); }
bool pathInsideFolder(const std::string&, const std::string&) { return false; }
std::size_t ListeningSheet::rated() const { return 0; }
Result<ListeningSheet> parseListeningSheet(const LoopPackage&, std::string_view) { return notImplemented(); }
std::string syntheticSheetCsv(const LoopPackage&, const std::map<std::string, double>&, std::uint64_t) { return {}; }
Result<LoopResult> rankListeningSheet(const LoopPackage&, const ListeningSheet&, const FitOptions&) { return notImplemented(); }
std::vector<Comparison> sheetComparisons(const LoopPackage&, const ListeningSheet&) { return {}; }
Json loopResultJson(const LoopResult&) { return Json::object(); }
std::string loopResultText(const LoopResult&) { return {}; }
}  // namespace mg::pref
