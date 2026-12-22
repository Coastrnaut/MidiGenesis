// MG-2382: tools on versus tools off, compared on the accepted events (see tool_arm_compare.h).
#include "midigenesis/orchestration/tool_arm_compare.h"

#include <algorithm>
#include <iterator>
#include <optional>
#include <tuple>

#include "midigenesis/workspace/stale_edit.h"

namespace mg::orch {
namespace {

using Event = std::tuple<std::string, int, Tick, Tick, int>;  // track name, pitch, start, length, velocity

std::vector<Event> eventsIn(const Composition& c, Tick begin, Tick end) {
    std::vector<Event> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.start >= begin && n.start < end) out.emplace_back(t.name, n.pitch, n.start, n.duration, n.velocity);
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<Event> minus(const std::vector<Event>& a, const std::vector<Event>& b) {  // multiset a - b, both sorted
    std::vector<Event> out;
    std::set_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(out));
    return out;
}

std::string line(const char* side, const Event& e) {
    return std::string(side) + ": track " + std::get<0>(e) + ", pitch " + std::to_string(std::get<1>(e)) + ", start " +
           std::to_string(std::get<2>(e)) + ", length " + std::to_string(std::get<3>(e)) + ", velocity " +
           std::to_string(std::get<4>(e));
}

std::string barsOf(const TimeMap& tm, Tick begin, Tick end) {
    const int a = tm.tickToBar(begin).bar + 1, b = tm.tickToBar(std::max(begin, end - 1)).bar + 1;
    return a == b ? "bar " + std::to_string(a) : "bars " + std::to_string(a) + "-" + std::to_string(b);
}

}  // namespace

ToolArmComparison compareToolArms(const Composition& base, const Composition& toolsOn, const Composition& toolsOff) {
    ToolArmComparison r;
    const auto on = ws::changedRange(base, toolsOn), off = ws::changedRange(base, toolsOff);
    if (!on && !off) r.stagedNothing = "both";
    else if (!on) r.stagedNothing = "tools on";
    else if (!off) r.stagedNothing = "tools off";
    if (on || off) {
        r.begin = std::min(on ? on->first : off->first, off ? off->first : on->first);
        r.end = std::max(on ? on->second : off->second, off ? off->second : on->second);
        const auto& tm = base.timeMap;
        r.barText = barsOf(tm, r.begin, r.end);
        if (on) r.onBarText = barsOf(tm, on->first, on->second);
        if (off) r.offBarText = barsOf(tm, off->first, off->second);
    }
    const auto eb = eventsIn(base, r.begin, r.end), eOn = eventsIn(toolsOn, r.begin, r.end),
               eOff = eventsIn(toolsOff, r.begin, r.end);
    r.addedOn = static_cast<int>(minus(eOn, eb).size());
    r.removedOn = static_cast<int>(minus(eb, eOn).size());
    r.addedOff = static_cast<int>(minus(eOff, eb).size());
    r.removedOff = static_cast<int>(minus(eb, eOff).size());
    std::vector<std::string> diff;
    for (const auto& e : minus(eOn, eOff)) diff.push_back(line("tools on only", e));
    for (const auto& e : minus(eOff, eOn)) diff.push_back(line("tools off only", e));
    r.identical = r.stagedNothing.empty() && diff.empty();
    const std::size_t total = diff.size();
    if (total > kToolArmDifferenceLines) {
        diff.resize(kToolArmDifferenceLines);
        diff.push_back("and " + std::to_string(total - kToolArmDifferenceLines) + " more");
    }
    r.differences = std::move(diff);

    std::string& t = r.report;
    if (r.stagedNothing == "both") {
        t = "Tool arms compared: neither arm changed a note; no verdict.";
        return r;
    }
    t = "Tool arms compared on " + r.barText + " (ticks " + std::to_string(r.begin) + "-" + std::to_string(r.end) +
        "): tools on +" + std::to_string(r.addedOn) + " -" + std::to_string(r.removedOn) + " events, tools off +" +
        std::to_string(r.addedOff) + " -" + std::to_string(r.removedOff) + " events; identical: " +
        (r.identical ? "yes" : "no") + ".";
    // the spec's edge case: each arm's own range is named beside the union
    t += " Tools on changed " + (r.onBarText.empty() ? std::string("no bar") : r.onBarText) + "; tools off changed " +
         (r.offBarText.empty() ? std::string("no bar") : r.offBarText) + ".";
    if (!r.stagedNothing.empty()) {
        t += " The " + r.stagedNothing + " arm changed no note; no verdict.";
    } else if (r.identical) {
        t += " Tool use changed no event in " + r.barText + "; tool activity is not counted as an improvement.";
    }
    for (const auto& d : r.differences) t += "\n" + d;
    return r;
}

}  // namespace mg::orch
