// MG-1649: see dead_sections.h.
#include "midigenesis/analysis/dead_sections.h"

#include <algorithm>
#include <string>

#include "midigenesis/core/time.h"

namespace mg::analysis {

DeadSections deadSections(const Composition& c) {
    DeadSections d;
    Tick last = -1;  // the last sounding tick
    for (const auto& t : c.tracks) {
        if (t.muted) continue;
        for (const auto& n : t.notes)
            if (n.velocity > 0 && n.duration > 0) last = std::max(last, n.start + n.duration - 1);
    }
    if (last < 0) return d;
    d.barsExamined = c.timeMap.tickToBar(last).bar + 1;
    std::vector<bool> alive(static_cast<std::size_t>(d.barsExamined), false);
    for (const auto& t : c.tracks) {
        if (t.muted) continue;
        for (const auto& n : t.notes) {
            if (n.velocity <= 0 || n.duration <= 0) continue;
            const int first = c.timeMap.tickToBar(std::max<Tick>(0, n.start)).bar;
            const int end = c.timeMap.tickToBar(n.start + n.duration - 1).bar;
            for (int b = first; b <= end && b < d.barsExamined; ++b) alive[static_cast<std::size_t>(b)] = true;
        }
    }
    for (int b = 0; b < d.barsExamined;) {
        if (alive[static_cast<std::size_t>(b)]) { ++b; continue; }
        int e = b;
        while (e < d.barsExamined && !alive[static_cast<std::size_t>(e)]) ++e;
        const int bars = e - b;
        Finding f;
        f.code = kDeadSectionCode;
        f.severity = FindingSeverity::Advisory;
        f.status = FindingStatus::Violated;
        f.requested = "a sounding part";
        f.actual = "no part sounds";
        f.evidence = "notes";
        f.location = locateNotes(c, -1, {}, c.timeMap.barToTick(b), c.timeMap.barToTick(e));
        f.message = "bars " + std::to_string(b + 1) + ".." + std::to_string(e) + " (" + std::to_string(bars) +
                    (bars == 1 ? " bar" : " bars") + "): no part sounds";
        f.extra["first_bar"] = Json(b + 1);
        f.extra["bars"] = Json(bars);
        d.findings.push_back(std::move(f));
        b = e;
    }
    return d;
}

Json deadSectionsJson(const DeadSections& d) {
    Json j = findingsJson(d.findings);
    j["bars_examined"] = d.barsExamined;
    j["outcome"] = d.findings.empty() ? "none" : "dead_sections";
    j["note"] = "whole bars where no unmuted part sounds; a rest in one part while others play is not dead; a description, not a judgement";
    return j;
}

}  // namespace mg::analysis
