// MG-1623 warning for a part prepared against older harmony (see stale_edit.h).
#include "midigenesis/workspace/stale_edit.h"

#include <algorithm>
#include <map>
#include <tuple>

namespace mg::ws {

std::optional<std::pair<Tick, Tick>> changedRange(const Composition& base, const Composition& prepared) {
    using Key = std::tuple<StableId, Tick, Tick, int, int, int>;  // track, start, duration, pitch, velocity, articulation
    std::map<Key, int> count;
    auto add = [&](const Composition& c, int step) {
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes) count[{t.id, n.start, n.duration, n.pitch, n.velocity, static_cast<int>(n.articulation)}] += step;
    };
    add(base, 1);
    add(prepared, -1);
    std::optional<std::pair<Tick, Tick>> out;
    for (const auto& [key, n] : count) {
        if (n == 0) continue;
        const Tick begin = std::get<1>(key), end = begin + std::max<Tick>(std::get<2>(key), 1);
        if (!out) out = {begin, end};
        else out = {std::min(out->first, begin), std::max(out->second, end)};
    }
    return out;
}

std::vector<ContextFinding> harmonyFindings(const Composition& base, const Composition& head, Tick begin, Tick end) {
    ProposalContext range;  // no tracks: only the song-wide kinds are compared
    range.begin = begin;
    range.end = end;
    const int firstBar = head.timeMap.tickToBar(begin).bar + 1;
    std::vector<ContextFinding> out;
    for (auto& f : contextFindings(base, head, range)) {
        if (f.kind != ContextKind::Chords && f.kind != ContextKind::Key) continue;
        // A changed key is also reported for the bars before the part, which the part does not play in.
        std::erase_if(f.bars, [&](int bar) { return bar < firstBar; });
        if (!f.bars.empty()) out.push_back(std::move(f));
    }
    return out;
}

std::string harmonyWarning(const Composition& base, const Composition& head, Tick begin, Tick end) {
    const auto findings = harmonyFindings(base, head, begin, end);
    return findings.empty() ? std::string() : "The harmony under this part changed after it was prepared: " + describeFindings(findings) + ".";
}

std::string harmonyWarning(const Composition& base, const Composition& head, const Composition& prepared) {
    const auto range = changedRange(base, prepared);
    return range ? harmonyWarning(base, head, range->first, range->second) : std::string();
}

}  // namespace mg::ws
