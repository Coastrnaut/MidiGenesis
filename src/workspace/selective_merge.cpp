// Selective merge (MG-384). See include/midigenesis/workspace/selective_merge.h.
#include "midigenesis/workspace/selective_merge.h"

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/engine_coverage.h"
#include "midigenesis/workspace/scope_check.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/version_diff.h"

namespace mg::ws {

std::string_view mergeItemKindName(MergeItemKind k) {
    switch (k) {
        case MergeItemKind::Track: return "track";
        case MergeItemKind::Note: return "note";
        case MergeItemKind::Chord: return "chord";
        case MergeItemKind::Section: return "section";
        case MergeItemKind::Constraint: return "constraint";
        case MergeItemKind::Plan: return "plan";
    }
    return "note";
}

bool MergeValue::present() const {
    return note.has_value() || track.has_value() || chord.has_value() || section.has_value() || constraint.has_value() ||
           (planHash.has_value() && !planHash->empty());
}

Status validateMergeScope(const MergeScope& s) {
    if (s.tracks.size() > kMaxMergeScopeTracks) return Status::fail("ws.merge.scope", "at most 256 tracks can be merged at once");
    if (s.begin.has_value() != s.end.has_value()) return Status::fail("ws.merge.scope", "a region needs both a start and an end");
    if (s.begin && (*s.begin < 0 || *s.end <= *s.begin)) return Status::fail("ws.merge.scope", "the region must be a non-empty tick range");
    return okStatus();
}

namespace {

Track header(const Track& t) {
    Track h = t;
    h.notes.clear();
    return h;
}

struct Side {
    std::map<StableId, Track> tracks;  // headers
    std::map<StableId, std::pair<Note, StableId>> notes;
    std::map<Tick, ChordEvent> chords;
    std::map<int, Section> sections;
    std::map<std::string, orch::IntentConstraint> constraints;
};

Side sideOf(const RevisionEnvelope& e) {
    Side s;
    for (const auto& t : e.score.tracks) {
        s.tracks[t.id] = header(t);
        for (const auto& n : t.notes) s.notes[n.id] = {n, t.id};
    }
    for (const auto& c : e.score.chords) s.chords[c.start] = c;
    for (const auto& x : e.score.sections) s.sections[x.startBar] = x;
    for (const auto& c : e.constraints) s.constraints[c.id] = c;
    return s;
}

template <class M, class K>
const typename M::mapped_type* find(const M& m, const K& k) {
    auto it = m.find(k);
    return it == m.end() ? nullptr : &it->second;
}

MergeValue noteValue(const Side& s, StableId id) {
    MergeValue v;
    if (auto* p = find(s.notes, id)) {
        v.note = p->first;
        v.noteTrack = p->second;
    }
    return v;
}
MergeValue trackValue(const Side& s, StableId id) {
    MergeValue v;
    if (auto* p = find(s.tracks, id)) v.track = *p;
    return v;
}
MergeValue chordValue(const Side& s, Tick t) {
    MergeValue v;
    if (auto* p = find(s.chords, t)) v.chord = *p;
    return v;
}
MergeValue sectionValue(const Side& s, int bar) {
    MergeValue v;
    if (auto* p = find(s.sections, bar)) v.section = *p;
    return v;
}
MergeValue constraintValue(const Side& s, const std::string& id) {
    MergeValue v;
    if (auto* p = find(s.constraints, id)) v.constraint = *p;
    return v;
}

std::string reasonFor(const MergeValue& b, const MergeValue& c, const MergeValue& i) {
    if (!b.present() && c.present() && i.present()) return "add_add";
    if (!c.present() || !i.present()) return "delete_modify";
    return "both_changed";
}

}  // namespace

// ---------------- applying one item value to a score (shared with MG-385 resolution) ----------------
Status applyMergeValue(RevisionEnvelope& e, MergeItemKind kind, const std::string& identity, const MergeValue& value) {
    Composition& s = e.score;
    switch (kind) {
        case MergeItemKind::Track: {
            const StableId id = std::stoull(identity);
            auto it = std::find_if(s.tracks.begin(), s.tracks.end(), [&](const Track& t) { return t.id == id; });
            if (!value.track) {
                if (it != s.tracks.end()) s.tracks.erase(it);
                return okStatus();
            }
            if (it == s.tracks.end()) {
                Track t = *value.track;
                t.notes.clear();
                s.tracks.push_back(std::move(t));
            } else {
                std::vector<Note> notes = std::move(it->notes);
                *it = *value.track;
                it->notes = std::move(notes);
            }
            return okStatus();
        }
        case MergeItemKind::Note: {
            const StableId id = std::stoull(identity);
            Track* holder = nullptr;
            std::size_t index = 0;
            for (auto& t : s.tracks)
                for (std::size_t k = 0; k < t.notes.size(); ++k)
                    if (t.notes[k].id == id) {
                        holder = &t;
                        index = k;
                    }
            if (!value.note) {
                if (holder) holder->notes.erase(holder->notes.begin() + static_cast<std::ptrdiff_t>(index));
                return okStatus();
            }
            Track* target = s.findTrack(value.noteTrack);
            if (!target) return Status::fail("ws.merge.track", "track " + std::to_string(value.noteTrack) + " of note " + identity + " is not in the result");
            if (holder == target) {
                holder->notes[index] = *value.note;
                return okStatus();
            }
            if (holder) holder->notes.erase(holder->notes.begin() + static_cast<std::ptrdiff_t>(index));
            auto pos = std::upper_bound(target->notes.begin(), target->notes.end(), *value.note,
                                        [](const Note& a, const Note& b) { return a.start < b.start; });
            target->notes.insert(pos, *value.note);
            return okStatus();
        }
        case MergeItemKind::Chord: {
            const Tick t = std::stoll(identity);
            auto it = std::find_if(s.chords.begin(), s.chords.end(), [&](const ChordEvent& c) { return c.start == t; });
            if (!value.chord) {
                if (it != s.chords.end()) s.chords.erase(it);
            } else if (it != s.chords.end()) {
                *it = *value.chord;
            } else {
                auto pos = std::upper_bound(s.chords.begin(), s.chords.end(), *value.chord,
                                            [](const ChordEvent& a, const ChordEvent& b) { return a.start < b.start; });
                s.chords.insert(pos, *value.chord);
            }
            return okStatus();
        }
        case MergeItemKind::Section: {
            const int bar = std::stoi(identity);
            auto it = std::find_if(s.sections.begin(), s.sections.end(), [&](const Section& x) { return x.startBar == bar; });
            if (!value.section) {
                if (it != s.sections.end()) s.sections.erase(it);
            } else if (it != s.sections.end()) {
                *it = *value.section;
            } else {
                auto pos = std::upper_bound(s.sections.begin(), s.sections.end(), *value.section,
                                            [](const Section& a, const Section& b) { return a.startBar < b.startBar; });
                s.sections.insert(pos, *value.section);
            }
            return okStatus();
        }
        case MergeItemKind::Constraint: {
            auto it = std::find_if(e.constraints.begin(), e.constraints.end(), [&](const orch::IntentConstraint& c) { return c.id == identity; });
            if (!value.constraint) {
                if (it != e.constraints.end()) e.constraints.erase(it);
            } else if (it != e.constraints.end()) {
                *it = *value.constraint;
            } else {
                e.constraints.push_back(*value.constraint);
                std::sort(e.constraints.begin(), e.constraints.end(),
                          [](const orch::IntentConstraint& a, const orch::IntentConstraint& b) { return a.id < b.id; });
            }
            return okStatus();
        }
        case MergeItemKind::Plan: return okStatus();  // never applied from another version
    }
    return okStatus();
}

namespace {

bool inRegion(const MergeScope& sc, Tick t) { return !sc.begin || (t >= *sc.begin && t < *sc.end); }
bool trackInScope(const MergeScope& sc, StableId id) {
    return sc.tracks.empty() || std::find(sc.tracks.begin(), sc.tracks.end(), id) != sc.tracks.end();
}

// Locked material of the current version that an incoming change would touch.
struct CurrentLocks {
    const Composition* score = nullptr;
    std::vector<RegionLock> regions;
    std::vector<RegionLock> sections;  // MG-655: locked-section spans (note grain shared with the commit path)
    bool trackLocked(StableId id) const {
        for (const auto& t : score->tracks)
            if (t.id == id) return t.locked;
        return false;
    }
    bool regionCovers(StableId track, Tick t, std::uint8_t kind) const {
        for (const auto& r : regions)
            if ((r.kinds & kind) && regionLockCovers(r, track) && t >= r.start && t < r.end) return true;
        return false;
    }
    bool noteLocked(const MergeValue& v) const {
        if (!v.note) return false;
        return v.note->locked || trackLocked(v.noteTrack) || regionCovers(v.noteTrack, v.note->start, kRegionNotes) ||
               noteInLockedSection(sections, *v.note);
    }
};

const Track* trackOf(const Composition& song, StableId id) {
    for (const Track& t : song.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

// MG-3552: whether the sound of a track is only for listening here stands in the metadata of the song, not in the track. A change of
// it in the other version counts when the current version left the sound as it was in the common version. Returns the changed tracks.
std::vector<StableId> mergePreviewSounds(Composition& merged, const Composition& base, const Composition& current, const Composition& incoming,
                                         const MergeScope& scope) {
    std::vector<StableId> changed;
    for (const Track& track : merged.tracks) {
        const Track* before = trackOf(base, track.id);
        const Track* ours = trackOf(current, track.id);
        const Track* theirs = trackOf(incoming, track.id);
        if (!theirs || !trackInScope(scope, track.id)) continue;
        if (ours) {
            const bool soundUnchanged =
                before && before->program == ours->program && hasOnlyPreviewSound(base, *before) == hasOnlyPreviewSound(current, *ours);
            if (!soundUnchanged || ours->locked) continue;
        }
        const bool onlyHeard = hasOnlyPreviewSound(incoming, *theirs);
        if (hasOnlyPreviewSound(merged, track) == onlyHeard) continue;
        if (onlyHeard) markPreviewSound(merged, track);
        else forgetPreviewSound(merged, track);
        changed.push_back(track.id);
    }
    return changed;
}

std::string engineInBar(const std::vector<EngineBars>& bars, int bar) {
    for (const EngineBars& b : bars)
        if (bar >= b.from && bar <= b.to) return b.engine;
    return {};
}

// MG-2232: which engine wrote which bars stands in the plan and in the metadata of the song, not in the track. A bar that only the
// other version changed gets the engine of that version.
void mergeEngineBars(Composition& merged, const RevisionEnvelope& base, const RevisionEnvelope& current, const RevisionEnvelope& incoming,
                     const MergeScope& scope) {
    if (!base.plan || !current.plan || !incoming.plan) return;
    for (const Track& track : merged.tracks) {
        const Track* before = trackOf(base.score, track.id);
        const Track* ours = trackOf(current.score, track.id);
        const Track* theirs = trackOf(incoming.score, track.id);
        if (!theirs || !trackInScope(scope, track.id) || (ours && ours->locked)) continue;
        std::optional<std::vector<EngineBars>> was = std::vector<EngineBars>{}, now = was;
        if (before) was = mgl::engineBars(*base.plan, base.score, *before);
        if (ours) now = mgl::engineBars(*current.plan, current.score, *ours);
        const auto other = mgl::engineBars(*incoming.plan, incoming.score, *theirs);
        if (!was || !now || !other) continue;  // a record that cannot be read
        std::vector<EngineBars> result;
        bool changed = false;
        for (int bar = 1; bar <= merged.totalBars(); ++bar) {
            std::string engine = engineInBar(*now, bar);
            const std::string old = engineInBar(*was, bar), fresh = engineInBar(*other, bar);
            if (fresh != old && engine == old && inRegion(scope, merged.timeMap.barToTick(bar - 1))) {
                engine = fresh;
                changed = true;
            }
            if (!engine.empty()) appendEngineBars(result, {engine, bar, bar});
        }
        if (changed) mgl::setEngineBars(*current.plan, merged, track, result);
    }
}

void sortConflicts(std::vector<MergeConflict>& c) {
    std::sort(c.begin(), c.end(), [](const MergeConflict& a, const MergeConflict& b) {
        if (a.kind != b.kind) return a.kind < b.kind;
        if (a.identity.size() != b.identity.size() && a.kind != MergeItemKind::Constraint) return a.identity.size() < b.identity.size();
        return a.identity < b.identity;
    });
}

}  // namespace

Result<StagedMerge> mergeEnvelopes(const RevisionEnvelope* base, const RevisionEnvelope& current, const RevisionEnvelope& incoming,
                                   const MergeScope& scope) {
    if (auto s = validateMergeScope(scope); !s.ok()) return s.error();
    if (!base) return Error{"ws.merge.no_ancestor", "the common ancestor of the two versions is not available; nothing can be merged"};
    StagedMerge out;
    out.scope = scope;
    const Side B = sideOf(*base), C = sideOf(current), I = sideOf(incoming);
    RevisionEnvelope R = current;
    R.score.nextId = std::max(current.score.nextId, incoming.score.nextId);
    CurrentLocks locks;
    locks.score = &current.score;
    if (auto rl = regionLocksOf(current.score); rl.ok()) locks.regions = rl.value();
    locks.sections = lockedSectionRegions(current.score);

    // Decides one item: apply incoming, keep, or conflict.
    auto decide = [&](MergeItemKind kind, const std::string& id, const MergeValue& b, const MergeValue& c, const MergeValue& i,
                      bool lockedInCurrent) -> Status {
        if (i == b || c == i) return okStatus();  // nothing new from incoming, or already identical
        if (c == b) {
            if (lockedInCurrent) {
                out.conflicts.push_back(MergeConflict{kind, id, "locked", b, c, i});
                return okStatus();
            }
            if (auto s = applyMergeValue(R, kind, id, i); !s.ok()) {
                out.conflicts.push_back(MergeConflict{kind, id, "missing_track", b, c, i});
                return okStatus();
            }
            out.applied.push_back(std::string(mergeItemKindName(kind)) + ":" + id);
            return okStatus();
        }
        out.conflicts.push_back(MergeConflict{kind, id, lockedInCurrent ? "locked" : reasonFor(b, c, i), b, c, i});
        return okStatus();
    };

    // 1. Track headers (additions and changes; removals after the notes).
    std::set<StableId> trackIds;
    for (const auto* side : {&B, &C, &I})
        for (const auto& [id, t] : side->tracks) trackIds.insert(id);
    std::vector<StableId> removeTracks;
    for (StableId id : trackIds) {
        if (!trackInScope(scope, id)) continue;
        const MergeValue b = trackValue(B, id), c = trackValue(C, id), i = trackValue(I, id);
        if (b.track && c == b && !i.track) {  // incoming removed the track: only when current kept it unchanged
            removeTracks.push_back(id);
            continue;
        }
        const bool controlsLocked = c.track && i.track && !(c.track->controls == i.track->controls) &&
                                    [&] {
                                        for (const auto& r : locks.regions)
                                            if ((r.kinds & kRegionControls) && regionLockCovers(r, id)) return true;
                                        return false;
                                    }();
        if (auto s = decide(MergeItemKind::Track, std::to_string(id), b, c, i, (c.track && c.track->locked) || controlsLocked); !s.ok())
            return s.error();
    }
    // 2. Notes (in scope: track in scope and start inside the region on any side).
    std::set<StableId> noteIds;
    for (const auto* side : {&B, &C, &I})
        for (const auto& [id, n] : side->notes) noteIds.insert(id);
    for (StableId id : noteIds) {
        const MergeValue b = noteValue(B, id), c = noteValue(C, id), i = noteValue(I, id);
        bool in = false;
        for (const MergeValue* v : {&b, &c, &i})
            if (v->note && trackInScope(scope, v->noteTrack) && inRegion(scope, v->note->start)) in = true;
        if (!in) continue;
        // Independently created notes that share an id after the fork: the incoming one gets a new id.
        if (!b.note && c.note && i.note && !(c == i)) {
            MergeValue moved = i;
            moved.note->id = R.score.allocateId();
            if (applyMergeValue(R, MergeItemKind::Note, std::to_string(moved.note->id), moved).ok()) {
                out.renumbered.emplace_back(id, moved.note->id);
                out.applied.push_back("note:" + std::to_string(moved.note->id));
            } else {
                out.conflicts.push_back(MergeConflict{MergeItemKind::Note, std::to_string(id), "missing_track", b, c, i});
            }
            continue;
        }
        const bool locked = locks.noteLocked(c) ||
                            (i.note && (locks.trackLocked(i.noteTrack) || locks.regionCovers(i.noteTrack, i.note->start, kRegionNotes) ||
                                        noteInLockedSection(locks.sections, *i.note)));
        if (auto s = decide(MergeItemKind::Note, std::to_string(id), b, c, i, locked); !s.ok()) return s.error();
    }
    // Track removals: a track whose notes are all gone or unchanged from the base.
    for (StableId id : removeTracks) {
        const Track* t = R.score.findTrack(id);
        bool keptWork = false;
        if (t)
            for (const auto& n : t->notes) {
                auto* bn = find(B.notes, n.id);
                if (!bn || !(bn->first == n)) keptWork = true;
            }
        const MergeValue b = trackValue(B, id), c = trackValue(C, id), i = trackValue(I, id);
        if (keptWork || (c.track && c.track->locked)) {
            out.conflicts.push_back(MergeConflict{MergeItemKind::Track, std::to_string(id), c.track && c.track->locked ? "locked" : "delete_modify", b, c, i});
            continue;
        }
        if (t) forgetPreviewSound(R.score, *t);  // MG-3552
        R.score.metadata.erase(engineRecordKey(id));  // MG-2232
        (void)applyMergeValue(R, MergeItemKind::Track, std::to_string(id), MergeValue{});
        out.applied.push_back("track:" + std::to_string(id));
    }
    // 3. Chords and sections in the region.
    if (scope.chords) {
        std::set<Tick> keys;
        for (const auto* side : {&B, &C, &I})
            for (const auto& [t, c] : side->chords) keys.insert(t);
        for (Tick t : keys) {
            if (!inRegion(scope, t)) continue;
            const MergeValue b = chordValue(B, t), c = chordValue(C, t), i = chordValue(I, t);
            const bool locked = (c.chord && c.chord->locked) || locks.regionCovers(0, t, kRegionChords);
            if (auto s = decide(MergeItemKind::Chord, std::to_string(t), b, c, i, locked); !s.ok()) return s.error();
        }
    }
    if (scope.sections) {
        std::set<int> keys;
        for (const auto* side : {&B, &C, &I})
            for (const auto& [bar, x] : side->sections) keys.insert(bar);
        for (int bar : keys) {
            if (!inRegion(scope, current.score.timeMap.barToTick(bar))) continue;
            const MergeValue b = sectionValue(B, bar), c = sectionValue(C, bar), i = sectionValue(I, bar);
            if (auto s = decide(MergeItemKind::Section, std::to_string(bar), b, c, i, c.section && c.section->locked); !s.ok()) return s.error();
        }
    }
    if (scope.constraints) {
        std::set<std::string> keys;
        for (const auto* side : {&B, &C, &I})
            for (const auto& [id, x] : side->constraints) keys.insert(id);
        for (const auto& id : keys) {
            const MergeValue b = constraintValue(B, id), c = constraintValue(C, id), i = constraintValue(I, id);
            if (auto s = decide(MergeItemKind::Constraint, id, b, c, i, false); !s.ok()) return s.error();
        }
    }
    for (StableId id : mergePreviewSounds(R.score, base->score, current.score, incoming.score, scope)) {
        const std::string item = "track:" + std::to_string(id);
        if (std::find(out.applied.begin(), out.applied.end(), item) == out.applied.end()) out.applied.push_back(item);
    }
    mergeEngineBars(R.score, *base, current, incoming, scope);
    // 4. The plan is never merged.
    auto planOf = [](const RevisionEnvelope& e) {
        MergeValue v;
        auto enc = encodeEnvelope(e);
        v.planHash = std::string(planStateName(e.planState)) + ":" + (enc.ok() && enc->plan ? enc->plan->hash : std::string());
        return v;
    };
    const MergeValue pb = planOf(*base), pc = planOf(current), pi = planOf(incoming);
    if (!(pi == pb) && !(pi == pc)) out.conflicts.push_back(MergeConflict{MergeItemKind::Plan, "plan", "plan_not_merged", pb, pc, pi});
    // 5. Envelope: the merged music on top of the current version (an attached plan is detached when the music changed;
    // MG-328 rules); constraints as merged. Region-lock violations that remain are reported as lock conflicts.
    auto env = envelopeWithScore(current, R.score, "merge of " + std::to_string(out.applied.size()) + " change(s)");
    if (!env.ok()) return env.error();
    if (scope.constraints) {
        auto with = withConstraints(env.value(), R.constraints);
        if (!with.ok()) return with.error();
        out.proposed = std::move(with).take();
    } else {
        out.proposed = std::move(env).take();
    }
    if (auto v = orch::lockViolations(current.score, out.proposed.score); !v.empty())
        return Error{"ws.merge.locked", "the merge would change locked material: " + v.front()};
    // MG-655: the merge scope is the merge's declared scope (shared check); notes of tracks the merge removed are a
    // track-level item and not counted.
    {
        auto outside = outOfScopeNoteIds(current.score, out.proposed.score, DeclaredScope{scope.tracks, scope.begin, scope.end});
        std::erase_if(outside, [&](StableId id) {
            for (const auto& t : current.score.tracks)
                for (const auto& n : t.notes)
                    if (n.id == id) return !out.proposed.score.findTrack(t.id);
            return false;
        });
        if (!outside.empty())
            return Error{"ws.merge.out_of_scope", "the merge would change " + std::to_string(outside.size()) +
                                                      " note(s) outside its scope: " + describeNoteIds(outside)};
    }
    for (const auto& c : out.conflicts)
        if (c.kind == MergeItemKind::Note && c.reason == "locked") out.droppedNotes.push_back(std::stoull(c.identity));
    std::sort(out.droppedNotes.begin(), out.droppedNotes.end());
    out.droppedNotes.erase(std::unique(out.droppedNotes.begin(), out.droppedNotes.end()), out.droppedNotes.end());
    out.current = current;
    std::sort(out.applied.begin(), out.applied.end());
    sortConflicts(out.conflicts);
    return out;
}


Result<StagedMerge> stageMerge(WorkspaceService& service, std::string_view target, std::string_view incoming, const MergeScope& scope) {
    if (auto s = validateMergeScope(scope); !s.ok()) return s.error();
    auto branches = service.branches();
    if (!branches.ok()) return branches.error();
    std::optional<BranchRecord> tb;
    for (const auto& b : branches.value())
        if (b.name == target || b.id.str() == target) tb = b;
    if (!tb) return Error{"ws.merge.unknown", "no branch named '" + std::string(target.substr(0, 128)) + "'"};
    auto cur = service.snapshot(tb->id.str());
    if (!cur.ok()) return cur.error();
    auto inc = resolveVersionRef(service, incoming);
    if (!inc.ok()) {
        if (inc.error().code == "ws.diff.unknown") return Error{"ws.merge.unknown", inc.error().message};
        return inc.error();
    }
    auto graph = service.graph();
    if (!graph.ok()) return graph.error();
    const RevisionId& c = cur->revision.id;
    const RevisionId& i = inc->revision.id;
    if (graph->isAncestor(i, c)) return Error{"ws.merge.nothing", "the chosen version is already part of branch '" + tb->name + "'"};
    const auto nca = graph->nearestCommonAncestor(c, i);
    std::optional<Snapshot> base;
    if (nca) {
        auto b = service.snapshotAt(nca->str());
        if (b.ok()) base = std::move(b).take();
    }
    auto merged = mergeEnvelopes(base ? &base->envelope : nullptr, cur->envelope, inc->envelope, scope);
    if (!merged.ok()) return merged.error();
    StagedMerge out = std::move(merged).take();
    out.target = *tb;
    out.baseRevision = base->revision.id;  // set: mergeEnvelopes refuses without a base
    out.currentRevision = c;
    out.incomingRevision = i;
    out.currentToken = cur->token.str();
    return out;
}

Result<CommitResult> commitMerge(DocumentBridge& person, const StagedMerge& staged, std::string label, const MergeCommitOptions& options) {
    if (!staged.clean())
        return Error{"ws.merge.conflicts", std::to_string(staged.conflicts.size()) + " conflict(s) must be resolved before merging"};
    // MG-745: semantic findings hold the merge unless the caller approves them explicitly (never prompted).
    const auto findings = semanticFindings(staged);
    std::string scope = "merge";
    if (!findings.empty()) {
        std::string keys;
        for (std::size_t i = 0; i < findings.size(); ++i) keys += (i ? ", " : "") + findings[i].key;
        if (!options.acceptSemantic) {
            std::string msg = std::to_string(findings.size()) + " semantic finding(s) need explicit approval (accept_semantic): " + keys;
            if (msg.size() > kMaxReasonBytes) msg.resize(kMaxReasonBytes);
            return Error{"ws.merge.semantic", msg};
        }
        scope = "merge; accept_semantic=" + std::to_string(findings.size()) + ": " + keys;
        if (scope.size() > kMaxScopeBytes) scope.resize(kMaxScopeBytes);
    }
    return person.merge(staged.proposed, staged.currentToken, {staged.incomingRevision}, std::move(label), staged.target.id,
                        std::move(scope));
}

}  // namespace mg::ws
