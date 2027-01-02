// Version diff (MG-383). See include/midigenesis/workspace/version_diff.h.
#include "midigenesis/workspace/version_diff.h"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>
#include <tuple>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

std::string_view diffKindName(DiffKind k) {
    switch (k) {
        case DiffKind::Added: return "added";
        case DiffKind::Removed: return "removed";
        case DiffKind::Modified: return "modified";
        case DiffKind::Moved: return "moved";
    }
    return "modified";
}

std::string_view lockSubjectName(LockSubject s) {
    switch (s) {
        case LockSubject::Note: return "note";
        case LockSubject::Track: return "track";
        case LockSubject::Chord: return "chord";
        case LockSubject::Section: return "section";
        case LockSubject::Region: return "region";
    }
    return "note";
}

namespace {

struct NoteAt {
    const Note* note = nullptr;
    StableId track = 0;
};

std::map<StableId, NoteAt> notesOf(const Composition& c) {
    std::map<StableId, NoteAt> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out[n.id] = NoteAt{&n, t.id};
    return out;
}

int releaseOf(const Note& n) { return n.releaseVelocity == 0 ? 64 : n.releaseVelocity; }

// MG-4161: the same note in every way but its number.
bool sameContent(const NoteChange& removed, const NoteChange& added) {
    const Note& x = *removed.before;
    const Note& y = *added.after;
    return removed.fromTrack == added.toTrack && x.start == y.start && x.duration == y.duration && x.pitch == y.pitch &&
           x.velocity == y.velocity && releaseOf(x) == releaseOf(y) && x.articulation == y.articulation && x.motifId == y.motifId &&
           x.locked == y.locked;
}

std::vector<std::string> trackFields(const Track& a, const Track& b) {
    std::vector<std::string> f;
    if (a.channel != b.channel) f.push_back("channel");
    if (a.controls != b.controls) f.push_back("controls");
    if (a.engine != b.engine) f.push_back("engine");
    if (a.group != b.group) f.push_back("group");
    if (a.sourcePort != b.sourcePort || a.sourceChannel != b.sourceChannel || a.sourceTrack != b.sourceTrack) f.push_back("source");  // MG-3582, MG-2177
    if (a.muted != b.muted) f.push_back("muted");
    if (a.name != b.name) f.push_back("name");
    if (a.program != b.program) f.push_back("program");
    if (a.role != b.role) f.push_back("role");
    if (a.solo != b.solo) f.push_back("solo");
    return f;
}

std::vector<std::string> chordFields(const ChordEvent& a, const ChordEvent& b) {
    std::vector<std::string> f;
    if (a.bass != b.bass) f.push_back("bass");
    if (a.duration != b.duration) f.push_back("duration");
    if (a.estimated != b.estimated) f.push_back("estimated");
    if (a.pitchClasses != b.pitchClasses) f.push_back("pitch_classes");
    if (a.roman != b.roman) f.push_back("roman");
    if (a.root != b.root) f.push_back("root");
    if (a.symbol != b.symbol) f.push_back("symbol");
    return f;
}

std::vector<std::string> sectionFields(const Section& a, const Section& b) {
    std::vector<std::string> f;
    if (a.bars != b.bars) f.push_back("bars");
    if (a.energy != b.energy) f.push_back("energy");
    if (a.label != b.label) f.push_back("label");
    if (a.tension != b.tension) f.push_back("tension");
    if (a.type != b.type) f.push_back("type");
    return f;
}

std::vector<std::string> constraintFields(const orch::IntentConstraint& a, const orch::IntentConstraint& b) {
    std::vector<std::string> f;
    if (a.hard != b.hard) f.push_back("hard");
    if (a.kind != b.kind) f.push_back("kind");
    if (a.owner != b.owner) f.push_back("owner");
    if (a.rationale != b.rationale) f.push_back("rationale");
    if (a.value != b.value) f.push_back("value");
    return f;
}

template <class K, class V, class Fields, class Out>
void diffKeyed(const std::map<K, V>& a, const std::map<K, V>& b, Fields fields, Out out) {
    std::set<K> keys;
    for (const auto& [k, v] : a) keys.insert(k);
    for (const auto& [k, v] : b) keys.insert(k);
    for (const auto& k : keys) {
        auto ia = a.find(k);
        auto ib = b.find(k);
        if (ia == a.end()) out(k, DiffKind::Added, nullptr, &ib->second, std::vector<std::string>{});
        else if (ib == b.end()) out(k, DiffKind::Removed, &ia->second, nullptr, std::vector<std::string>{});
        else if (auto f = fields(ia->second, ib->second); !f.empty()) out(k, DiffKind::Modified, &ia->second, &ib->second, std::move(f));
    }
}

void lockChange(std::vector<LockChange>& out, LockSubject s, std::string id, bool a, bool b) {
    if (a != b) out.push_back(LockChange{s, std::move(id), a, b});
}

bool sameKey(const KeySignature& a, const KeySignature& b) { return a == b; }

std::string planHash(const RevisionEnvelope& e) {
    auto enc = encodeEnvelope(e);
    if (!enc.ok() || !enc->plan) return {};
    return enc->plan->hash;
}

}  // namespace

bool VersionDiff::empty() const {
    return notes.empty() && tracks.empty() && chords.empty() && sections.empty() && constraints.empty() && locks.empty() && !plan &&
           song.empty() && renumbered.empty();
}

std::size_t VersionDiff::count(DiffKind k) const {
    return static_cast<std::size_t>(std::count_if(notes.begin(), notes.end(), [k](const NoteChange& c) { return c.kind == k; }));
}

std::string VersionDiff::summary() const {
    if (empty()) return "No differences.";
    std::ostringstream s;
    s << "Notes: " << count(DiffKind::Added) << " added, " << count(DiffKind::Removed) << " removed, " << count(DiffKind::Moved)
      << " moved, " << count(DiffKind::Modified) << " changed. Tracks: " << tracks.size() << " changed. Chords: " << chords.size()
      << " changed. Sections: " << sections.size() << " changed. Constraints: " << constraints.size()
      << " changed. Locks: " << locks.size() << " changed.";
    if (plan) s << " Plan changed.";
    if (!song.empty()) s << " Song settings changed: " << song.size() << ".";
    if (!renumbered.empty()) s << " Renumbered: " << renumbered.size() << ".";  // MG-4161
    return s.str();
}

std::vector<std::string> changedNoteFields(const Note& x, StableId trackA, const Note& y, StableId trackB) {
    std::vector<std::string> f;
    if (x.articulation != y.articulation) f.push_back("articulation");
    if (x.duration != y.duration) f.push_back("duration");
    if (x.motifId != y.motifId) f.push_back("motif");
    if (x.pitch != y.pitch) f.push_back("pitch");
    if (releaseOf(x) != releaseOf(y)) f.push_back("release_velocity");  // MG-4161 (MG-3955: 0 is written as 64)
    if (x.start != y.start) f.push_back("start");
    if (trackA != trackB) f.push_back("track");
    if (x.velocity != y.velocity) f.push_back("velocity");
    return f;
}

VersionDiff diffEnvelopes(const RevisionEnvelope& from, const RevisionEnvelope& to) {
    VersionDiff d;
    auto ha = encodeEnvelope(from);
    auto hb = encodeEnvelope(to);
    if (ha.ok()) d.fromHash = ha->contentHash();
    if (hb.ok()) d.toHash = hb->contentHash();
    const Composition& a = from.score;
    const Composition& b = to.score;

    // Notes by stable id.
    const auto na = notesOf(a), nb = notesOf(b);
    std::set<StableId> noteIds;
    for (const auto& [id, v] : na) noteIds.insert(id);
    for (const auto& [id, v] : nb) noteIds.insert(id);
    for (StableId id : noteIds) {
        auto ia = na.find(id);
        auto ib = nb.find(id);
        NoteChange c;
        c.note = id;
        if (ia == na.end()) {
            c.kind = DiffKind::Added;
            c.toTrack = ib->second.track;
            c.after = *ib->second.note;
        } else if (ib == nb.end()) {
            c.kind = DiffKind::Removed;
            c.fromTrack = ia->second.track;
            c.before = *ia->second.note;
        } else {
            c.fields = changedNoteFields(*ia->second.note, ia->second.track, *ib->second.note, ib->second.track);
            lockChange(d.locks, LockSubject::Note, std::to_string(id), ia->second.note->locked, ib->second.note->locked);
            if (c.fields.empty()) continue;
            const bool moved = ia->second.note->start != ib->second.note->start || ia->second.track != ib->second.track;
            c.kind = moved ? DiffKind::Moved : DiffKind::Modified;
            c.fromTrack = ia->second.track;
            c.toTrack = ib->second.track;
            c.before = *ia->second.note;
            c.after = *ib->second.note;
        }
        d.notes.push_back(std::move(c));
    }
    // MG-4161: a removed note and an added note of equal content are one note with a new number, not a removal and an
    // addition. Removed notes in number order, each with the first unpaired added note.
    {
        std::vector<bool> paired(d.notes.size(), false);
        for (std::size_t r = 0; r < d.notes.size(); ++r) {
            if (d.notes[r].kind != DiffKind::Removed) continue;
            for (std::size_t a2 = 0; a2 < d.notes.size(); ++a2) {
                if (paired[a2] || d.notes[a2].kind != DiffKind::Added || !sameContent(d.notes[r], d.notes[a2])) continue;
                paired[r] = paired[a2] = true;
                d.renumbered.emplace_back(d.notes[r].note, d.notes[a2].note);
                break;
            }
        }
        // Into a new list: moving an entry onto itself (keep == i) empties its fields on some standard libraries.
        std::vector<NoteChange> kept;
        kept.reserve(d.notes.size());
        for (std::size_t i = 0; i < d.notes.size(); ++i)
            if (!paired[i]) kept.push_back(std::move(d.notes[i]));
        d.notes = std::move(kept);
    }

    // Tracks by stable id.
    std::map<StableId, Track> ta, tb;
    for (const auto& t : a.tracks) ta[t.id] = t;
    for (const auto& t : b.tracks) tb[t.id] = t;
    diffKeyed(ta, tb, trackFields, [&](StableId id, DiffKind k, const Track* x, const Track* y, std::vector<std::string> f) {
        d.tracks.push_back(TrackChange{id, k, y ? y->name : x->name, std::move(f), x ? x->controls.size() : 0, y ? y->controls.size() : 0});
    });
    for (const auto& [id, t] : ta)
        if (auto it = tb.find(id); it != tb.end()) lockChange(d.locks, LockSubject::Track, std::to_string(id), t.locked, it->second.locked);

    // Chords by start tick, sections by start bar.
    std::map<Tick, ChordEvent> ca, cb;
    for (const auto& c : a.chords) ca[c.start] = c;
    for (const auto& c : b.chords) cb[c.start] = c;
    diffKeyed(ca, cb, chordFields, [&](Tick start, DiffKind k, const ChordEvent* x, const ChordEvent* y, std::vector<std::string> f) {
        ChordChange c{start, k, std::move(f), std::nullopt, std::nullopt};
        if (x) c.before = *x;
        if (y) c.after = *y;
        d.chords.push_back(std::move(c));
    });
    for (const auto& [start, c] : ca)
        if (auto it = cb.find(start); it != cb.end()) lockChange(d.locks, LockSubject::Chord, std::to_string(start), c.locked, it->second.locked);
    std::map<int, Section> sa, sb;
    for (const auto& s : a.sections) sa[s.startBar] = s;
    for (const auto& s : b.sections) sb[s.startBar] = s;
    diffKeyed(sa, sb, sectionFields, [&](int bar, DiffKind k, const Section* x, const Section* y, std::vector<std::string> f) {
        SectionChange c{bar, k, std::move(f), std::nullopt, std::nullopt};
        if (x) c.before = *x;
        if (y) c.after = *y;
        d.sections.push_back(std::move(c));
    });
    for (const auto& [bar, s] : sa)
        if (auto it = sb.find(bar); it != sb.end()) lockChange(d.locks, LockSubject::Section, std::to_string(bar), s.locked, it->second.locked);

    // Region locks: entries of the lock summaries.
    std::set<std::string> ra(from.locks.regions.begin(), from.locks.regions.end());
    std::set<std::string> rb(to.locks.regions.begin(), to.locks.regions.end());
    for (const auto& r : ra)
        if (!rb.count(r)) d.locks.push_back(LockChange{LockSubject::Region, r, true, false});
    for (const auto& r : rb)
        if (!ra.count(r)) d.locks.push_back(LockChange{LockSubject::Region, r, false, true});

    // Constraints by id.
    std::map<std::string, orch::IntentConstraint> ka, kb;
    for (const auto& c : from.constraints) ka[c.id] = c;
    for (const auto& c : to.constraints) kb[c.id] = c;
    diffKeyed(ka, kb, constraintFields,
              [&](const std::string& id, DiffKind k, const orch::IntentConstraint*, const orch::IntentConstraint*, std::vector<std::string> f) {
                  d.constraints.push_back(ConstraintChange{id, k, std::move(f)});
              });

    // Plan (never compiled).
    const std::string pa = planHash(from), pb = planHash(to);
    if (from.planState != to.planState || pa != pb || from.detachReason != to.detachReason) {
        PlanChange p;
        p.before = from.planState;
        p.after = to.planState;
        if (!pa.empty()) p.beforeHash = pa;
        if (!pb.empty()) p.afterHash = pb;
        p.detachReasonChanged = from.detachReason != to.detachReason;
        d.plan = p;
    }

    // Song settings.
    if (!sameKey(a.key, b.key)) d.song.push_back("key");
    if (a.keyChanges != b.keyChanges) d.song.push_back("key_changes");
    {
        const auto& ma = a.timeMap.meters();
        const auto& mb = b.timeMap.meters();
        bool same = ma.size() == mb.size();
        for (std::size_t i = 0; same && i < ma.size(); ++i)
            same = ma[i].bar == mb[i].bar && ma[i].numerator == mb[i].numerator && ma[i].denominator == mb[i].denominator;
        if (!same) d.song.push_back("meters");
    }
    if (a.timeMap.ppq() != b.timeMap.ppq()) d.song.push_back("ppq");
    // MG-4161: the song settings, by the rule of the merge (MG-4159, selective_merge.cpp): every stored entry except the ones
    // kept by their own rules (engine records, preview sounds, region locks, merge numbers, the plan copy, the project id).
    {
        auto isSetting = [](const std::string& k) {
            return k.rfind("engines.bars.", 0) != 0 && k.rfind("preview.sound.", 0) != 0 && k != kRegionLocksKey && k != kMergeNumbersKey &&
                   k != kPlanMirrorKey && k != kProjectIdMetadataKey;
        };
        std::set<std::string> keys;
        for (const Composition* song : {&a, &b})
            for (const auto& [k, v] : song->metadata)
                if (isSetting(k)) keys.insert(k);
        for (const auto& key : keys) {
            const auto x = a.metadata.find(key), y = b.metadata.find(key);
            const bool inA = x != a.metadata.end(), inB = y != b.metadata.end();
            if (inA != inB || (inA && x->second != y->second)) d.song.push_back("setting:" + key);
        }
    }
    {
        const auto& ta2 = a.timeMap.tempos();
        const auto& tb2 = b.timeMap.tempos();
        bool same = ta2.size() == tb2.size();
        for (std::size_t i = 0; same && i < ta2.size(); ++i)
            same = ta2[i].tick == tb2[i].tick && ta2[i].microsPerQuarter == tb2[i].microsPerQuarter;
        if (!same) d.song.push_back("tempos");
    }
    if (a.title != b.title) d.song.push_back("title");

    // Locks ordered by subject, then identity (numeric identities numerically).
    std::sort(d.locks.begin(), d.locks.end(), [](const LockChange& x, const LockChange& y) {
        if (x.subject != y.subject) return x.subject < y.subject;
        if (x.subject != LockSubject::Region && x.identity.size() != y.identity.size()) return x.identity.size() < y.identity.size();
        return x.identity < y.identity;
    });
    return d;
}

Result<Snapshot> resolveVersionRef(WorkspaceService& service, std::string_view what) {
    if (what.rfind("rev_", 0) == 0) {
        auto s = service.snapshotAt(what);
        if (s.ok()) return s;
        if (s.error().code != "ws.service.revision") return s.error();
    }
    auto branches = service.branches();
    if (!branches.ok()) return branches.error();
    for (const auto& b : branches.value())
        if (b.name == what || b.id.str() == what) return service.snapshot(b.id.str());
    auto named = service.snapshotNamed(what);
    if (named.ok()) return named;
    if (named.error().code != "ws.version.unknown" && named.error().code != "ws.version.name") return named.error();
    return Error{"ws.diff.unknown", "no version, branch or named version '" + std::string(what.substr(0, 128)) + "'"};
}

Result<VersionDiff> diffVersions(WorkspaceService& service, std::string_view from, std::string_view to) {
    auto a = resolveVersionRef(service, from);
    if (!a.ok()) return a.error();
    auto b = resolveVersionRef(service, to);
    if (!b.ok()) return b.error();
    return diffEnvelopes(a->envelope, b->envelope);
}

std::vector<BarMatch> barMatches(const Composition& from, const Composition& to) {
    using Key = std::tuple<StableId, Tick, int>;  // track id, onset tick, pitch
    const TimeMap& map = to.timeMap;
    auto barOf = [&](Tick t) { return map.positionAt(t < 0 ? 0 : t).bar + 1; };
    // --from is the older side, --to the newer: bars are counted on the --to time map. Notes of a longer --from song past
    // the end of the --to song are listed in further bars counted on --from's own time map (clarification 2026-12-23).
    const Tick end = to.endTick();
    const int toLastBar = end > 0 ? barOf(end - 1) : 0;
    auto ownBar = [&](Tick t) { return from.timeMap.positionAt(t < 0 ? 0 : t).bar; };
    const int ownEndBar = ownBar(end);
    std::map<int, std::map<Key, std::size_t>> fromBars, toBars;
    int last = 0;
    for (const auto& tr : from.tracks)
        for (const auto& n : tr.notes) {
            const int bar = n.start >= end ? toLastBar + 1 + (ownBar(n.start) - ownEndBar) : barOf(n.start);
            ++fromBars[bar][Key{tr.id, n.start, n.pitch}];
            last = std::max(last, bar);
        }
    for (const auto& tr : to.tracks)
        for (const auto& n : tr.notes) {
            const int bar = barOf(n.start);
            ++toBars[bar][Key{tr.id, n.start, n.pitch}];
            last = std::max(last, bar);
        }
    last = std::max(last, toLastBar);
    std::vector<BarMatch> rows;
    rows.reserve(static_cast<std::size_t>(last));
    for (int bar = 1; bar <= last; ++bar) {
        BarMatch m;
        m.bar = bar;
        const auto& a = fromBars[bar];
        const auto& b = toBars[bar];
        for (const auto& [k, n] : a) m.fromNotes += n;
        for (const auto& [k, n] : b) {
            m.toNotes += n;
            const auto it = a.find(k);
            if (it != a.end()) m.matched += std::min(n, it->second);
        }
        const std::size_t total = m.fromNotes + m.toNotes;
        m.f1 = total == 0 ? 1.0 : 2.0 * static_cast<double>(m.matched) / static_cast<double>(total);
        rows.push_back(m);
    }
    return rows;
}

}  // namespace mg::ws
