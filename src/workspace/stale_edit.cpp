// MG-1623 warning for a part prepared against older harmony, MG-1633 the same part on the current song (see stale_edit.h).
#include "midigenesis/workspace/stale_edit.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/workspace/merge_conflicts.h"

namespace mg::ws {
namespace {

bool contains(const std::vector<StableId>& ids, StableId id) { return std::find(ids.begin(), ids.end(), id) != ids.end(); }

const Track* trackOf(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

// Clashes are compared by what they are and where, by track name: the part's new tracks have other ids on the head.
using Clash = std::tuple<std::string, Tick, std::vector<std::string>>;
Clash clashOf(const SemanticFinding& f) {
    auto names = f.trackNames;
    std::sort(names.begin(), names.end());
    return {f.kind, f.tick, names};
}

std::vector<SemanticFinding> addedClashes(const Composition& before, const Composition& after) {
    StagedMerge staged;
    staged.current.score = before;
    staged.proposed.score = after;
    return semanticFindings(staged);
}

// describeFindings() in the words of the studio: 'chords bars 3; sections bars 5; track "Lead" bars 2'.
std::string describeForPerson(const std::vector<ContextFinding>& findings, const Composition& base) {
    std::string out;
    for (const auto& f : findings) {
        if (!out.empty()) out += "; ";
        const Track* t = f.tracks.empty() ? nullptr : trackOf(base, f.tracks.front());
        if (t) out += "track \"" + t->name + "\"";
        else if (f.kind == ContextKind::Form) out += "sections";
        else out += contextKindName(f.kind);
        out += " bars ";
        const auto ranges = barRanges(f.bars);
        for (std::size_t i = 0; i < ranges.size(); ++i) out += (i ? ", " : "") + ranges[i];
    }
    return out;
}

}  // namespace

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

Result<Reapplication> prepareReapplication(const edit::ScopedProposal& stale, const std::vector<StableId>& newTracks,
                                           const std::vector<StableId>& readTracks, const Composition& head,
                                           const std::string& headToken) {
    using R = Result<Reapplication>;
    ProposalContext read;
    read.begin = stale.scope.begin;
    read.end = stale.scope.end;
    for (StableId id : stale.scope.tracks)
        if (!contains(newTracks, id)) read.scopeTracks.push_back(id);
    read.readTracks = readTracks;
    std::sort(read.scopeTracks.begin(), read.scopeTracks.end());
    std::sort(read.readTracks.begin(), read.readTracks.end());
    if (const auto changed = contextFindings(stale.base, head, read); !changed.empty())
        return R::fail("ws.proposal.context_stale", "the part was made around material that changed: " + describeForPerson(changed, stale.base));

    // The new tracks join a copy of the head under unused ids; the part's notes move with them.
    Composition base = head;
    edit::ScopedProposal moved;
    moved.scope.begin = stale.scope.begin;
    moved.scope.end = stale.scope.end;
    std::map<StableId, StableId> idOnHead;
    Reapplication out;
    for (StableId id : stale.scope.tracks) {
        const Track* part = trackOf(stale.result, id);
        if (!part) return R::fail("ws.proposal.context_stale", "one of the part's tracks is missing from the prepared notes");
        StableId now = id;
        if (contains(newTracks, id)) {
            for (const auto& t : head.tracks)
                if (t.role == part->role)
                    return R::fail("ws.proposal.context_stale", "the song now has its own track for this part: " + t.name);
            Track empty = *part;
            empty.notes.clear();
            empty.id = now = base.allocateId();
            base.tracks.push_back(std::move(empty));
            out.newTracks.push_back(now);
        } else if (const Track* t = trackOf(head, id); !t) {
            return R::fail("ws.proposal.context_stale", "a track of this part is no longer in the song: " + part->name);
        } else if (t->locked) {
            return R::fail("ws.service.locked", "a track of this part is locked now: " + t->name);
        }
        idOnHead[id] = now;
        moved.scope.tracks.push_back(now);
        moved.result.tracks.push_back(*part);
        moved.result.tracks.back().id = now;
    }
    std::sort(moved.scope.tracks.begin(), moved.scope.tracks.end());

    auto placed = placeOnHead(base, moved);
    if (!placed) return placed.error();
    std::set<Clash> known;  // what the part already had when it was first proposed
    for (const auto& f : addedClashes(stale.base, stale.result)) known.insert(clashOf(f));
    for (const auto& f : addedClashes(base, placed.value()))
        if (!known.count(clashOf(f)))
            return R::fail("ws.proposal.semantic", "the part would clash with the current song (" + f.kind + " in bar " + std::to_string(f.bar) + ")");

    auto proposal = edit::makeScopedProposal(base, headToken, std::move(placed).take(), moved.scope, stale.extraProtected);
    if (!proposal) return proposal.error();
    out.proposal = std::move(proposal).take();
    const auto inRange = [&](const Note& n) { return n.start >= stale.scope.begin && n.start < stale.scope.end; };
    for (StableId id : out.proposal.scope.tracks) {
        const auto& before = trackOf(out.proposal.base, id)->notes;
        const auto& after = trackOf(out.proposal.result, id)->notes;
        out.notesRemoved += static_cast<int>(std::count_if(before.begin(), before.end(), inRange));
        out.notesAdded += static_cast<int>(std::count_if(after.begin(), after.end(), inRange));
    }
    out.proposal.report.notesAdded = out.notesAdded;
    out.proposal.report.notesRemoved = out.notesRemoved;
    for (const auto& [id, strategy] : stale.report.strategies)
        if (const auto it = idOnHead.find(id); it != idOnHead.end()) out.proposal.report.strategies.emplace_back(it->second, strategy);
    return out;
}

}  // namespace mg::ws
