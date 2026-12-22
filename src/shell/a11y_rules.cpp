// MG-2787: reading order over a Tab cycle and accessibility-tree rules (see a11y_rules.h).
#include "midigenesis/shell/a11y_rules.h"

#include <algorithm>

namespace mg::shell {

int readingOrderUpMoves(const std::vector<TabStop>& cycle, int tolerance) {
    if (cycle.size() < 2) return 0;
    int up = 0;
    for (std::size_t i = 0; i < cycle.size(); ++i)
        if (cycle[(i + 1) % cycle.size()].y < cycle[i].y - tolerance) ++up;
    return up;
}

namespace {
bool blank(const std::string& s) {
    return std::all_of(s.begin(), s.end(), [](char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; });
}
}  // namespace

std::vector<A11yFinding> uiaRuleFindings(const std::vector<UiaElement>& tree) {
    std::vector<A11yFinding> out;
    for (std::size_t i = 0; i < tree.size(); ++i) {
        const UiaElement& e = tree[i];
        if (!e.name.empty() && blank(e.name))
            out.push_back({"uia.name_whitespace", e.path, "the name is only white space"});
        if (e.name.size() > kUiaMaxNameLength)
            out.push_back({"uia.name_length", e.path, "the name has " + std::to_string(e.name.size()) + " characters (over 512)"});
        if (!e.name.empty() && !blank(e.name) && e.help == e.name)
            out.push_back({"uia.help_equals_name", e.path, "the help text repeats the name '" + e.name + "'"});
        if (!e.visible) continue;
        if (e.w <= 0 || e.h <= 0) {
            out.push_back({"uia.bounds_empty", e.path,
                           "bounds " + std::to_string(e.w) + "x" + std::to_string(e.h) + " for a visible element"});
            continue;
        }
        if (e.parent < 0 || std::size_t(e.parent) >= tree.size()) continue;
        const UiaElement& p = tree[std::size_t(e.parent)];
        if (!p.visible || p.clipsChildren || p.w <= 0 || p.h <= 0) continue;
        if (e.x < p.x - 1 || e.y < p.y - 1 || e.x + e.w > p.x + p.w + 1 || e.y + e.h > p.y + p.h + 1)
            out.push_back({"uia.bounds_outside_parent", e.path,
                           "bounds (" + std::to_string(e.x) + "," + std::to_string(e.y) + " " + std::to_string(e.w) + "x" +
                               std::to_string(e.h) + ") outside the parent " + p.path});
    }
    return out;
}

}  // namespace mg::shell
