// MG-1623 warning for a part prepared against older harmony, MG-1633 the same part on the current song, MG-2169 the check of an
// older whole-song proposal (see stale_edit.h).
#include "midigenesis/workspace/stale_edit.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/core/engine_record.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/workspace/answer_source.h"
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

// The first clash of `placed` that neither `head` nor the part on its first base (`prepared` against `base`) had.
std::optional<SemanticFinding> newClash(const Composition& base, const Composition& prepared, const Composition& head,
                                        const Composition& placed) {
    std::set<Clash> known;
    for (const auto& f : addedClashes(base, prepared)) known.insert(clashOf(f));
    for (auto& f : addedClashes(head, placed))
        if (!known.count(clashOf(f))) return std::move(f);
    return std::nullopt;
}

// The song without its notes and without what is not music: two songs with the same text differ in notes only.
std::string withoutNotes(Composition c) {
    for (auto& t : c.tracks) {
        t.notes.clear();
        t.engine.clear();
    }
    c.metadata.clear();
    c.seed = 0;
    c.nextId = 1;
    return toJson(c).dump();
}

// describeFindings() in the words of the studio: 'chords bars 3; sections bars 5; track "Lead" bars 2'.
// `tempoLeftOut`: the comparison did not count the tempo (MG-4156), so a meter finding is the metre alone.
std::string describeForPerson(const std::vector<ContextFinding>& findings, const Composition& base, bool tempoLeftOut = false) {
    std::string out;
    for (const auto& f : findings) {
        if (!out.empty()) out += "; ";
        std::string moved;  // MG-4967
        for (const std::string& m : f.moved) moved += (moved.empty() ? "" : "; ") + m;
        if (f.onlyMoved) {
            out += moved;
            continue;
        }
        const Track* t = f.tracks.empty() ? nullptr : trackOf(base, f.tracks.front());
        if (t) out += "track \"" + t->name + "\"";
        else if (f.kind == ContextKind::Form) out += "sections";
        else if (f.kind == ContextKind::Meter) out += tempoLeftOut ? "meter" : "meter or tempo";  // one kind holds both
        else out += contextKindName(f.kind);
        out += " bars ";
        const auto ranges = barRanges(f.bars);
        for (std::size_t i = 0; i < ranges.size(); ++i) out += (i ? ", " : "") + ranges[i];
        if (!moved.empty()) out += "; " + moved;
    }
    return out;
}

// MG-4156: every tempo change of two versions is the same: they play at the same tempo everywhere.
bool sameTempoList(const Composition& a, const Composition& b) {
    const auto &x = a.timeMap.tempos(), &y = b.timeMap.tempos();
    return a.timeMap.ppq() == b.timeMap.ppq() &&
           std::equal(x.begin(), x.end(), y.begin(), y.end(),
                      [](const TempoChange& p, const TempoChange& q) { return p.tick == q.tick && p.microsPerQuarter == q.microsPerQuarter; });
}
// The tempo as MG-3563 compares it: the list and whether a tempo was declared.
bool sameTempo(const Composition& a, const Composition& b) { return a.tempoDeclared == b.tempoDeclared && sameTempoList(a, b); }
// MG-4156: `song` with the tempo of `from` and its own metre. Notes are kept in ticks and the bars come from the metre only, so
// comparing against this copy leaves out the tempo and nothing else.
Composition withTempoOf(const Composition& song, const Composition& from) {
    Composition out = song;
    TimeMap map(song.timeMap.ppq());
    map.setMeters(song.timeMap.meters());
    map.setTempos(from.timeMap.tempos());
    out.timeMap = std::move(map);
    out.tempoDeclared = from.tempoDeclared;
    return out;
}
// "100 bpm", "92.5 bpm", "92.25 bpm": a tempo with the fewest decimals (up to 6) that give back exactly the stored tempo when typed in (TempoChange::microsFromBpm), so two different tempos never read
// the same and the person can set the one shown (reader's finding 2026-12-22: 92.25 was shown as 92.3).
std::string bpmText(std::uint32_t micros, int maxDecimals = 6) {
    const double bpm = 60'000'000.0 / static_cast<double>(micros);
    char buf[48];
    for (int decimals = 0; decimals <= maxDecimals; ++decimals) {
        std::snprintf(buf, sizeof buf, "%.*f", decimals, bpm);
        if (TempoChange::microsFromBpm(std::strtod(buf, nullptr)) == micros) break;
    }
    return std::string(buf) + " bpm";
}
// "bar 5", "bar 5 beat 3", "bar 5 beat 3 tick 60": a place of the song, in the bars of `bars`.
std::string placeText(const TimeMap& bars, Tick tick) {
    const MusicalPosition p = bars.positionAt(tick);
    std::string out = "bar " + std::to_string(p.bar + 1);
    if (p.beat > 0 || p.tick > 0) out += " beat " + std::to_string(p.beat + 1);
    if (p.tick > 0) out += " tick " + std::to_string(p.tick);
    return out;
}
constexpr std::size_t kTempoChangesShown = 8;  // later changes written out per version; a slow-down can hold one per bar
std::vector<TempoChange> laterTempos(const Composition& c) {
    std::vector<TempoChange> later;
    for (const TempoChange& t : c.timeMap.tempos())
        if (t.tick > 0) later.push_back(t);
    return later;
}
// "100 bpm", "100 bpm with 92.5 bpm from bar 3", "100 bpm with 92.5 bpm from bar 3, 90 bpm from bar 5 and 4 more changes": the tempo
// at the start of the song and where it changes, so the person can set it (reader II, 2026-12-23: only the number of later changes
// was shown, and two different lists read the same).
std::string tempoText(const Composition& c, const TimeMap& bars) {
    std::string out = bpmText(c.timeMap.microsAt(0));
    const auto later = laterTempos(c);
    const std::size_t shown = std::min(later.size(), kTempoChangesShown), more = later.size() - shown;
    for (std::size_t i = 0; i < shown; ++i) {
        const bool last = i + 1 == shown && more == 0;
        out += i == 0 ? " with " : last ? " and " : ", ";
        out += bpmText(later[i].microsPerQuarter) + " from " + placeText(bars, later[i].tick);
    }
    if (more > 0) out += " and " + std::to_string(more) + (more == 1 ? " more change" : " more changes");
    return out;
}
// Under 8 bpm 6 decimals no longer tell two stored tempos apart (a step of a microsecond is less than 0.000001 bpm).
bool hasSlowTempo(const Composition& c) {
    const auto& tempos = c.timeMap.tempos();
    return std::any_of(tempos.begin(), tempos.end(), [](const TempoChange& t) { return t.microsPerQuarter > 60'000'000 / 8; });
}
// "; they first differ at bar 20: the song 90 bpm, the proposal no change" when a list is too long to be written out or holds a
// tempo under 8 bpm, which the list may show like another one (here it has the decimals it takes); else "".
std::string firstTempoDifference(const Composition& song, const Composition& proposal) {
    const bool allShown = std::max(laterTempos(song).size(), laterTempos(proposal).size()) <= kTempoChangesShown;
    if (allShown && !hasSlowTempo(song) && !hasSlowTempo(proposal)) return {};
    std::map<Tick, std::pair<std::uint32_t, std::uint32_t>> places;  // 0: no change there
    for (const TempoChange& t : song.timeMap.tempos()) places[t.tick].first = t.microsPerQuarter;
    for (const TempoChange& t : proposal.timeMap.tempos()) places[t.tick].second = t.microsPerQuarter;
    const auto text = [](std::uint32_t micros) { return micros ? bpmText(micros, 12) : std::string("no change"); };
    for (const auto& [tick, at] : places)
        if (at.first != at.second)
            return "; they first differ at " + placeText(song.timeMap, tick) + ": the song " + text(at.first) + ", the proposal " + text(at.second);
    return {};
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
                                           const std::string& headToken, const std::optional<edit::RegenScope>& source) {
    using R = Result<Reapplication>;
    if (source)
        if (const std::string changed = changedAnswerSource(stale.base, head, *source); !changed.empty())
            return R::fail("ws.proposal.context_stale", changed);
    ProposalContext read;
    read.begin = stale.scope.begin;
    read.end = stale.scope.end;
    for (StableId id : stale.scope.tracks)
        if (!contains(newTracks, id)) read.scopeTracks.push_back(id);
    read.readTracks = readTracks;
    read.earlyNotes = stale.earlyNotes;  // MG-5404
    std::sort(read.scopeTracks.begin(), read.scopeTracks.end());
    std::sort(read.readTracks.begin(), read.readTracks.end());
    if (const auto changed = contextFindings(stale.base, head, read); !changed.empty())
        return R::fail("ws.proposal.context_stale", "the part was made around material that changed: " + describeForPerson(changed, stale.base));

    // The new tracks join a copy of the head under unused ids; the part's notes move with them.
    Composition base = head;
    edit::ScopedProposal moved;
    moved.scope.begin = stale.scope.begin;
    moved.scope.end = stale.scope.end;
    moved.earlyNotes = stale.earlyNotes;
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
    if (const auto f = newClash(stale.base, stale.result, base, placed.value()))
        return R::fail("ws.proposal.semantic", "the part would clash with the current song (" + f->kind + " in bar " + std::to_string(f->bar) + ")");

    const int firstBar = base.timeMap.tickToBar(moved.scope.begin).bar + 1, lastBar = base.timeMap.tickToBar(moved.scope.end - 1).bar + 1;
    for (const auto& [id, strategy] : stale.report.strategies)  // MG-2232
        if (const auto it = idOnHead.find(id); it != idOnHead.end()) noteEngineBars(placed.value(), it->second, firstBar, lastBar, strategy.id);

    auto proposal = edit::makeScopedProposal(base, headToken, std::move(placed).take(), moved.scope, stale.extraProtected, stale.earlyNotes);
    if (!proposal) return proposal.error();
    out.proposal = std::move(proposal).take();
    const OwnedBars bars = ownedBars(base, stale.scope.begin, stale.scope.end, stale.earlyNotes);
    const auto inRange = [&](const Note& n) { return bars.contains(n); };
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

Status checkStaleCandidate(const Composition& base, const Composition& candidate, const Composition& head, const Composition& merged) {
    ProposalContext read;
    Composition common = candidate;  // without the tracks the candidate adds
    std::erase_if(common.tracks, [&](const Track& t) { return !trackOf(base, t.id); });
    const auto range = changedRange(base, candidate);
    if (range && withoutNotes(base) == withoutNotes(common)) {
        read.begin = range->first;
        read.end = range->second;
        for (const auto& t : common.tracks)
            if (trackOf(base, t.id)->notes != t.notes) read.scopeTracks.push_back(t.id);
    } else {
        read.end = std::max({base.endTick(), candidate.endTick(), head.endTick(), Tick(1)});
        for (const auto& t : base.tracks) read.scopeTracks.push_back(t.id);
    }
    std::sort(read.scopeTracks.begin(), read.scopeTracks.end());
    // MG-4156: a tempo change of the song moves no note, so the head is compared with the common version's tempo.
    if (const auto changed = contextFindings(base, withTempoOf(head, base), read); !changed.empty())
        return Error{"ws.proposal.context_stale", "the proposal was made around material that changed: " + describeForPerson(changed, base, true)};
    for (const auto& added : candidate.tracks) {
        if (trackOf(base, added.id)) continue;
        for (const auto& t : head.tracks)
            if (t.role == added.role && !trackOf(base, t.id))
                return Error{"ws.proposal.context_stale", "the song now has another new track for the part of " + added.name + ": " + t.name};
    }
    // MG-4156: both changed the tempo, to different lists: the person chooses which one counts. The merge window has no tempo choice, so
    // the message names the two ways that exist. Both start with accepting on the newest version, which keeps the song's tempo (a tempo
    // both changed is left out there) and asks nothing more; the proposal's tempo is then an ordinary edit. Setting it first and
    // accepting again was refused once more unless every later change was set to the tick (reader II, 2026-12-23). A proposal that only
    // declares the tempo it was made on has not changed it.
    if (!sameTempoList(candidate, base) && !sameTempo(head, base) && !sameTempoList(candidate, head))
        return Error{"ws.merge.conflicts", "the song and the proposal both changed the tempo (the song " + tempoText(head, head.timeMap) +
                                               ", the proposal " + tempoText(candidate, head.timeMap) + firstTempoDifference(head, candidate) +
                                               "); to keep the song's tempo, accept the proposal on the newest version of the song; to take the "
                                               "proposal's, accept it the same way and then change the song's tempo to it"};
    if (const auto f = newClash(base, candidate, head, merged)) {
        std::string names;
        for (const auto& n : f->trackNames) names += (names.empty() ? "" : ", ") + n;
        return Error{"ws.proposal.semantic",
                     "the proposal would clash with the current song (" + f->kind + " in bar " + std::to_string(f->bar) + ": " + names + ")"};
    }
    return okStatus();
}

}  // namespace mg::ws
