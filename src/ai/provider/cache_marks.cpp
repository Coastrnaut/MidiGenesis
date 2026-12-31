#include "midigenesis/ai/cache_marks.h"

namespace mg::ai {
std::vector<std::string> cacheBreakpoints(const StructuredRequest& req) {
    std::vector<std::string> out;
    if (!req.cachePrefix) return out;
    if (!req.system.empty()) out.push_back("system");
    if (!req.tools.empty()) out.push_back("tools");
    if (req.stableContextTurn && *req.stableContextTurn < req.turns.size()) out.push_back("turn:" + std::to_string(*req.stableContextTurn));
    return out;
}
}  // namespace mg::ai
