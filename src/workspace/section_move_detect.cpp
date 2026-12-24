// Section move detection for history (MG-1643 AC-3). Contract:
// specs/1643-mg-1643-song-workspace-musician-present-part-2-of-2/contracts/recovery-and-history.md (research R3).
#include "midigenesis/workspace/section_move_detect.h"

#include <algorithm>
#include <map>
#include <numeric>
#include <optional>

namespace mg::ws {
namespace {

std::string identityOf(const Section& s) { return s.label + '\x1f' + s.type + '\x1f' + std::to_string(s.bars); }

bool sameGrid(const TimeMap& a, const TimeMap& b) {
    if (a.ppq() != b.ppq() || a.meters().size() != b.meters().size()) return false;
    for (std::size_t i = 0; i < a.meters().size(); ++i)
        if (a.meters()[i].bar != b.meters()[i].bar || a.meters()[i].numerator != b.meters()[i].numerator ||
            a.meters()[i].denominator != b.meters()[i].denominator)
            return false;
    return true;
}

// Index (in `sections`) of the section whose bars contain the bar of `tick`, or nullopt.
std::optional<std::size_t> ownerOf(const Composition& c, const std::vector<Section>& sections, Tick tick) {
    const int bar = c.timeMap.tickToBar(tick).bar;
    for (std::size_t i = 0; i < sections.size(); ++i)
        if (sections[i].bars > 0 && bar >= sections[i].startBar && bar < sections[i].startBar + sections[i].bars) return i;
    return std::nullopt;
}

}  // namespace

std::string sectionMoveText(const SectionMove& m) {
    return "Moved section '" + m.label + "' from bar " + std::to_string(m.fromBar) + " to bar " + std::to_string(m.toBar) + " (" +
           std::to_string(m.notes) + (m.notes == 1 ? " note)" : " notes)");
}

std::vector<SectionMove> detectSectionMoves(const RevisionEnvelope& from, const RevisionEnvelope& to, VersionDiff* rest) {
    const Composition& a = from.score;
    const Composition& b = to.score;
    if (a.sections.empty() || a.sections.size() != b.sections.size() || !sameGrid(a.timeMap, b.timeMap)) return {};
    std::vector<Section> sa = a.sections, sb = b.sections;
    auto byStart = [](const Section& x, const Section& y) { return x.startBar < y.startBar; };
    std::stable_sort(sa.begin(), sa.end(), byStart);
    std::stable_sort(sb.begin(), sb.end(), byStart);
    const std::size_t n = sa.size();
    // Each newer section matched to an older one of the same identity (the k-th occurrence to the k-th).
    std::map<std::string, std::vector<std::size_t>> older;
    for (std::size_t i = 0; i < n; ++i) older[identityOf(sa[i])].push_back(i);
    std::map<std::string, std::size_t> used;
    std::vector<std::size_t> order(n);  // order[j] = older index of the j-th newer section
    std::vector<std::size_t> newerOf(n);
    for (std::size_t j = 0; j < n; ++j) {
        const std::string k = identityOf(sb[j]);
        auto it = older.find(k);
        std::size_t& u = used[k];
        if (it == older.end() || u >= it->second.size()) return {};
        order[j] = it->second[u++];
        newerOf[order[j]] = j;
    }
    std::vector<std::size_t> identity(n);
    std::iota(identity.begin(), identity.end(), std::size_t{0});
    if (order == identity) return {};
    // Longest kept order (LCS of 0..n-1 and `order`); the older sections outside it are the moved ones. dp[i][j] = LCS of
    // older[i..] and order[j..]; the walk skips an older section whenever that loses nothing, so a tie names the earlier.
    std::vector<std::vector<std::size_t>> dp(n + 1, std::vector<std::size_t>(n + 1, 0));
    for (std::size_t i = n; i-- > 0;)
        for (std::size_t j = n; j-- > 0;)
            dp[i][j] = identity[i] == order[j] ? dp[i + 1][j + 1] + 1 : std::max(dp[i + 1][j], dp[i][j + 1]);
    std::vector<bool> kept(n, false);
    for (std::size_t i = 0, j = 0; i < n && j < n;) {
        if (dp[i + 1][j] == dp[i][j]) ++i;
        else if (identity[i] == order[j]) { kept[i] = true; ++i; ++j; }
        else ++j;
    }
    // The older version with every section's material shifted by that section's offset and the newer section list.
    std::vector<Tick> offset(n);
    for (std::size_t i = 0; i < n; ++i) offset[i] = b.timeMap.barToTick(sb[newerOf[i]].startBar) - a.timeMap.barToTick(sa[i].startBar);
    RevisionEnvelope moved = from;
    Composition& m = moved.score;
    std::vector<std::size_t> notesIn(n, 0);
    for (auto& t : m.tracks) {
        for (auto& note : t.notes)
            if (auto o = ownerOf(a, sa, note.start)) {
                note.start += offset[*o];
                ++notesIn[*o];
            }
        for (auto& c : t.controls)
            if (auto o = ownerOf(a, sa, c.tick)) c.tick += offset[*o];
        t.sortEvents();
    }
    for (auto& c : m.chords)
        if (auto o = ownerOf(a, sa, c.start)) c.start += offset[*o];
    std::stable_sort(m.chords.begin(), m.chords.end(), [](const ChordEvent& x, const ChordEvent& y) { return x.start < y.start; });
    for (auto& k : m.keyChanges)  // anchored to bars: shifted by the section's bar offset
        if (auto o = ownerOf(a, sa, a.timeMap.barToTick(k.bar))) k.bar += sb[newerOf[*o]].startBar - sa[*o].startBar;
    std::stable_sort(m.keyChanges.begin(), m.keyChanges.end(), [](const KeyChange& x, const KeyChange& y) { return x.bar < y.bar; });
    m.sections = b.sections;
    VersionDiff left = diffEnvelopes(moved, to);
    // Every note shift must be explained by the reorder, and the section lists must agree.
    if (left.count(DiffKind::Moved) != 0 || !left.sections.empty()) return {};
    std::vector<SectionMove> out;
    for (std::size_t i = 0; i < n; ++i)
        if (!kept[i]) out.push_back({sa[i].label, sa[i].startBar + 1, sb[newerOf[i]].startBar + 1, notesIn[i]});
    if (rest) *rest = std::move(left);
    return out;
}

}  // namespace mg::ws
