// MG-278 crossover catalog: unit-aligned recombination of two parents with repair and note-level provenance.
#include "midigenesis/evolution/crossover_catalog.h"

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"

namespace mg::evo {

namespace {

using theory::pc;

bool pitchedRole(TrackRole r) { return r != TrackRole::Drums && r != TrackRole::Percussion; }
bool harmonicRole(TrackRole r) {
    return r == TrackRole::Piano || r == TrackRole::Pad || r == TrackRole::Chords || r == TrackRole::Strings || r == TrackRole::Guitar || r == TrackRole::Bass;
}
int shortestTranspose(int fromTonic, int toTonic) { int d = ((toTonic - fromTonic) % 12 + 12) % 12; return d > 5 ? d - 12 : d; }

struct Unit {            // a contiguous run of A bars
    std::string label;
    int startBar = 0, bars = 0;
};

struct Inserted { Note note; NoteOrigin origin; };

class Builder {
public:
    Builder(const Composition& a, const Composition& b, CrossoverChild& out, int earlyNotes) : a_(a), b_(b), out_(out), earlyNotes_(earlyNotes) {
        out_.child = a;
        transpose_ = shortestTranspose(b.key.tonic, a.key.tonic);
        out_.transpose = transpose_;
        aBars_ = std::max(1, a.totalBars());
        bBars_ = std::max(1, b.totalBars());
        // track pairing by role, in order
        std::vector<bool> used(b.tracks.size(), false);
        for (const auto& t : a.tracks) {
            int p = -1;
            for (std::size_t j = 0; j < b.tracks.size(); ++j)
                if (!used[j] && b.tracks[j].role == t.role) { used[j] = true; p = static_cast<int>(j); break; }
            partner_.push_back(p);
        }
        // section mapping: same label first unused, else same index
        std::vector<bool> usedS(b.sections.size(), false);
        for (std::size_t i = 0; i < a.sections.size(); ++i) {
            int m = -1;
            for (std::size_t j = 0; j < b.sections.size(); ++j)
                if (!usedS[j] && b.sections[j].label == a.sections[i].label) { usedS[j] = true; m = static_cast<int>(j); break; }
            if (m < 0 && i < b.sections.size()) m = static_cast<int>(i);
            secMap_.push_back(m);
        }
        if (auto sc = theory::findScale(a.key.scale)) { hasScale_ = true; scale_ = sc.value(); }
        if (a.key.scale != b.key.scale) out_.repairs.push_back("scales differ (" + a.key.scale + " vs " + b.key.scale + "): only the tonic was aligned");
        for (std::size_t k = 0; k < a.chords.size(); ++k) chords_.push_back({a.chords[k], ChordOrigin{0, 'A', k, 0}});
    }

    int partner(int ti) const { return partner_[static_cast<std::size_t>(ti)]; }
    int transpose() const { return transpose_; }
    const std::vector<int>& partners() const { return partner_; }

    int bBar(int aBar) const {
        for (std::size_t i = 0; i < a_.sections.size(); ++i) {
            const auto& s = a_.sections[i];
            if (aBar >= s.startBar && aBar < s.startBar + s.bars && secMap_[i] >= 0) {
                const auto& bs = b_.sections[static_cast<std::size_t>(secMap_[i])];
                if (bs.bars > 0) return bs.startBar + (aBar - s.startBar) % bs.bars;
            }
        }
        return aBar % bBars_;
    }
    Tick aBarTick(int bar) const { return a_.timeMap.barToTick(bar); }
    Tick bBarTick(int bar) const { return b_.timeMap.barToTick(bar); }
    bool lockedBar(int aBar) const { return inLockedSection(a_, aBarTick(aBar)); }

    std::vector<Unit> sectionUnits() const {
        std::vector<Unit> u;
        for (const auto& s : a_.sections) u.push_back({"section " + s.label, s.startBar, s.bars});
        if (u.empty()) u.push_back({"section piece", 0, aBars_});
        return u;
    }

    bool editableA(const Track& t, const Note& n) const { return !t.locked && !n.locked && !noteInLockedSection(a_, n, earlyNotes_); }
    // MG-5404: which notes belong to a unit of A, or to a bar of B
    OwnedBars owned(const Unit& u) const { return ownedBars(a_, aBarTick(u.startBar), aBarTick(u.startBar + u.bars), earlyNotes_); }
    OwnedBars ownedB(int bar) const { return ownedBars(b_, bBarTick(bar), bBarTick(bar + 1), earlyNotes_); }
    int barOf(const Composition& c, const Note& n) const {
        const int bar = c.timeMap.tickToBar(n.start).bar;
        return earlyNotes_ >= kEarlyNotesRule && bar + 1 < c.totalBars() && startsEarlyFor(n.start, n.end(), c.timeMap.barToTick(bar + 1)) ? bar + 1 : bar;
    }
    // B notes on track tj inside the B bar aligned with A bar `bar`
    std::vector<const Note*> bNotesFor(int tj, int bar) const {
        std::vector<const Note*> v;
        const OwnedBars bars = ownedB(bBar(bar));
        for (const auto& n : b_.tracks[static_cast<std::size_t>(tj)].notes) if (bars.contains(n)) v.push_back(&n);
        std::stable_sort(v.begin(), v.end(), [](const Note* x, const Note* y) { return x->start != y->start ? x->start < y->start : x->pitch < y->pitch; });
        return v;
    }
    bool bHasNotes(int tj, const Unit& u) const {
        for (int bar = u.startBar; bar < u.startBar + u.bars; ++bar) if (!lockedBar(bar) && !bNotesFor(tj, bar).empty()) return true;
        return false;
    }
    bool aHasEditable(int ti, const Unit& u) const {
        const Track& t = a_.tracks[static_cast<std::size_t>(ti)];
        const OwnedBars bars = owned(u);
        for (const auto& n : t.notes) if (bars.contains(n) && editableA(t, n)) return true;
        return false;
    }
    bool aHasNotes(int ti, const Unit& u) const {
        const Track& t = a_.tracks[static_cast<std::size_t>(ti)];
        const OwnedBars bars = owned(u);
        for (const auto& n : t.notes) if (bars.contains(n)) return true;
        return false;
    }
    std::vector<std::size_t> bChordsFor(int bar) const {
        std::vector<std::size_t> v;
        int bb = bBar(bar);
        Tick s0 = bBarTick(bb), s1 = bBarTick(bb + 1);
        for (std::size_t k = 0; k < b_.chords.size(); ++k) if (b_.chords[k].start >= s0 && b_.chords[k].start < s1) v.push_back(k);
        return v;
    }
    bool bHasChords(const Unit& u) const {
        for (int bar = u.startBar; bar < u.startBar + u.bars; ++bar) if (!lockedBar(bar) && !bChordsFor(bar).empty()) return true;
        return false;
    }
    bool aHasEditableChord(const Unit& u) const {
        Tick s0 = aBarTick(u.startBar), s1 = aBarTick(u.startBar + u.bars);
        bool any = false;
        for (const auto& e : a_.chords) {
            if (e.start < s0 || e.start >= s1) continue;
            any = true;
            if (!e.locked && !inLockedSection(a_, e.start)) return true;
        }
        return !any;  // no A chord in the unit: B chords may be added
    }

    // removes A's editable notes of track ti in the bars of u (outside locked bars); returns them in onset order
    std::vector<Note> removeEditable(int ti, const Unit& u) {
        Track& t = out_.child.tracks[static_cast<std::size_t>(ti)];
        const Track& at = a_.tracks[static_cast<std::size_t>(ti)];
        const OwnedBars bars = owned(u);
        std::vector<Note> gone, kept;
        for (const auto& n : t.notes) {
            if (bars.contains(n) && editableA(at, n)) gone.push_back(n); else kept.push_back(n);
        }
        t.notes = std::move(kept);
        std::stable_sort(gone.begin(), gone.end(), [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.pitch < y.pitch; });
        return gone;
    }

    // folds into the A track's role range, clips at unitEnd; returns whether anything changed
    bool repairNote(int ti, Note& n, Tick unitEnd) {
        bool changed = false;
        const Track& target = a_.tracks[static_cast<std::size_t>(ti)];
        const auto& inst = theory::roleRangeInSong(a_, target.role, target.program);  // MG-3547
        int p = n.pitch;
        while (p < inst.low && p + 12 <= 127) p += 12;
        while (p > inst.high && p - 12 >= 0) p -= 12;
        p = std::clamp(p, 0, 127);
        if (p != n.pitch) { n.pitch = p; changed = true; ++folded_; }
        if (n.start + n.duration > unitEnd) { n.duration = std::max<Tick>(1, unitEnd - n.start); changed = true; ++clipped_; }
        int v = std::clamp(n.velocity, 1, 127);
        if (v != n.velocity) { n.velocity = v; changed = true; }
        return changed;
    }

    void insert(int ti, Note n, NoteOrigin o, int bar, Tick unitEnd) {
        n.locked = false;
        n.motifId.clear();
        if (repairNote(ti, n, unitEnd)) o.repaired = true;
        const Tick line = aBarTick(bar);
        if (n.start < line) {  // MG-5404: an early first note keeps its lead where there is room before the line
            if (bar == 0 || inLockedSection(a_, n.start)) {
                n.duration = n.end() - line;
                n.start = line;
            }
            std::vector<Note> one{n};
            fitBesideKept(one, out_.child.tracks[static_cast<std::size_t>(ti)].notes, OwnedBars{line, unitEnd, true, false});
            n = one.front();
            if (n.start == line) o.repaired = true;
        }
        inserted_[ti].push_back({n, o});
    }

    // replaces A's editable notes of pair (ti, tj) in the unit's bars with aligned B notes (transposed)
    void replaceBars(int ti, int tj, const Unit& u) {
        removeEditable(ti, u);
        Tick unitEnd = aBarTick(u.startBar + u.bars);
        for (int bar = u.startBar; bar < u.startBar + u.bars; ++bar) {
            if (lockedBar(bar)) continue;
            Tick shift = aBarTick(bar) - bBarTick(bBar(bar));
            for (const Note* s : bNotesFor(tj, bar)) {
                Note n = *s;
                n.start += shift;
                n.pitch += transpose_;
                insert(ti, n, NoteOrigin{0, 'B', s->id, 0, transpose_, shift, false}, bar, unitEnd);
            }
        }
    }

    ChordEvent transposeChord(const ChordEvent& s, int t) const {
        ChordEvent e = s;
        e.locked = false;
        e.root = pc(s.root + t);
        for (auto& p : e.pitchClasses) p = pc(p + t);
        if (e.bass >= 0) e.bass = pc(e.bass + t);
        if (auto parsed = theory::parseChordSymbol(s.symbol)) {
            if (auto ch = theory::makeChord(e.root, parsed.value().quality.symbol, e.bass >= 0 && e.bass != e.root ? e.bass : -1))
                e.symbol = ch.value().symbol(theory::keyPrefersFlats(a_.key.tonic, a_.key.scale));
        }
        return e;
    }

    void replaceChords(const Unit& u) {
        Tick s0 = aBarTick(u.startBar), s1 = aBarTick(u.startBar + u.bars);
        std::vector<std::pair<ChordEvent, ChordOrigin>> kept;
        for (auto& c : chords_) {
            const auto& e = c.first;
            bool editable = e.start >= s0 && e.start < s1 && !e.locked && !inLockedSection(a_, e.start);
            if (!(c.second.parent == 'A' && editable)) kept.push_back(c);
        }
        chords_ = std::move(kept);
        for (int bar = u.startBar; bar < u.startBar + u.bars; ++bar) {
            if (lockedBar(bar)) continue;
            Tick shift = aBarTick(bar) - bBarTick(bBar(bar));
            for (std::size_t k : bChordsFor(bar)) {
                ChordEvent e = transposeChord(b_.chords[k], transpose_);
                e.start += shift;
                e.duration = std::max<Tick>(1, std::min(e.duration, s1 - e.start));
                chords_.push_back({e, ChordOrigin{0, 'B', k, transpose_}});
            }
        }
    }

    // harmonic repair: unlocked notes of harmonic-role tracks in the unit move to the nearest chord tone
    void harmonicRepair(const Unit& u) {
        const OwnedBars bars = owned(u);
        for (std::size_t ti = 0; ti < out_.child.tracks.size(); ++ti) {
            Track& t = out_.child.tracks[ti];
            const Track& at = a_.tracks[ti];
            if (!harmonicRole(t.role)) continue;
            for (auto& n : t.notes) {
                if (!bars.contains(n) || !editableA(at, n)) continue;
                const Tick at0 = std::max(n.start, aBarTick(barOf(a_, n)));  // an early first note sounds over the chord of its own bar
                const ChordEvent* ch = nullptr;
                for (const auto& c : chords_) if (c.first.start <= at0 && at0 < c.first.start + c.first.duration) ch = &c.first;
                if (!ch || ch->pitchClasses.empty()) continue;
                auto isCt = [&](int p) { return std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), pc(p)) != ch->pitchClasses.end(); };
                if (isCt(n.pitch)) continue;
                for (int d = 1; d < 12; ++d) {
                    if (n.pitch - d >= 0 && isCt(n.pitch - d)) { n.pitch -= d; break; }
                    if (n.pitch + d <= 127 && isCt(n.pitch + d)) { n.pitch += d; break; }
                }
                repairedA_.insert(n.id);
                ++snapped_;
            }
        }
    }

    int snapA(int p) const { return hasScale_ ? theory::snapToScale(p, a_.key.tonic, scale_) : p; }
    std::map<int, std::vector<Inserted>>& inserted() { return inserted_; }

    Status finish(const std::string& kindName, const std::string& idA, const std::string& idB) {
        Composition& c = out_.child;
        std::size_t overlaps = 0;
        for (auto& [ti, list] : inserted_) {
            Track& t = c.tracks[static_cast<std::size_t>(ti)];
            for (auto& ins : list) ins.note.id = c.allocateId();
            // same-pitch overlap repair among inserted notes vs every later same-pitch onset on the track
            std::vector<Inserted> keep;
            for (auto& ins : list) {
                Tick next = -1;
                auto consider = [&](const Note& o) { if (o.id != ins.note.id && o.pitch == ins.note.pitch && o.start >= ins.note.start && (o.start > ins.note.start || o.id < ins.note.id) && (next < 0 || o.start < next)) next = o.start; };
                for (const auto& o : t.notes) consider(o);
                for (const auto& o : list) consider(o.note);
                if (next >= 0 && ins.note.start + ins.note.duration > next) {
                    if (next - ins.note.start <= 0) { ++overlaps; continue; }
                    ins.note.duration = next - ins.note.start;
                    ins.origin.repaired = true;
                    ++overlaps;
                }
                keep.push_back(ins);
            }
            for (auto& ins : keep) { ins.origin.childNoteId = ins.note.id; t.notes.push_back(ins.note); origins_[ins.note.id] = ins.origin; }
            t.sortEvents();
        }
        std::stable_sort(chords_.begin(), chords_.end(), [](const auto& x, const auto& y) { return x.first.start < y.first.start; });
        c.chords.clear();
        for (std::size_t i = 0; i < chords_.size(); ++i) {
            c.chords.push_back(chords_[i].first);
            ChordOrigin o = chords_[i].second;
            o.childChordIndex = i;
            out_.chordOrigins.push_back(o);
        }
        std::size_t total = 0;
        for (const auto& t : c.tracks) {
            total += t.notes.size();
            for (const auto& n : t.notes) {
                auto it = origins_.find(n.id);
                if (it != origins_.end()) out_.noteOrigins.push_back(it->second);
                else out_.noteOrigins.push_back(NoteOrigin{n.id, 'A', n.id, 0, 0, 0, repairedA_.count(n.id) > 0});
            }
        }
        if (total > kMaxCrossoverNotes) return Status::fail("crossover.size_limit", "child would hold " + std::to_string(total) + " notes");
        if (clipped_) out_.repairs.push_back(std::to_string(clipped_) + " inserted notes clipped at the unit end");
        if (folded_) out_.repairs.push_back(std::to_string(folded_) + " inserted notes folded by octaves into the role range");
        if (overlaps) out_.repairs.push_back(std::to_string(overlaps) + " same-pitch overlaps shortened or dropped");
        if (snapped_) out_.repairs.push_back(std::to_string(snapped_) + " notes snapped (harmonic chord tones or motif scale)");
        keepImportOrigin(c, b_);  // MG-4036: a child always has material of B (crossover.no_material otherwise)
        c.metadata["lineage"] = "crossover." + kindName + "(" + idA + "," + idB + ")";
        std::string spans;
        for (const auto& s : out_.spans)
            spans += s.unit + " bars " + std::to_string(s.startBar) + "+" + std::to_string(s.bars) + " from " + std::string(1, s.parent) + ":" + s.parentId +
                     " bar " + std::to_string(s.sourceStartBar) + (s.track >= 0 ? " track " + std::to_string(s.track) : "") + "\n";
        c.metadata["crossover.spans"] = spans;
        auto diags = validateComposition(c);
        if (hasErrors(diags)) return Status::fail("crossover.invalid_result", "internal: child fails validation: " + formatDiagnostics(diags));
        return okStatus();
    }

    void snappedInc() { ++snapped_; }

private:
    const Composition& a_;
    const Composition& b_;
    CrossoverChild& out_;
    int earlyNotes_ = kEarlyNotesRule;
    int transpose_ = 0, aBars_ = 1, bBars_ = 1;
    std::vector<int> partner_, secMap_;
    bool hasScale_ = false;
    theory::Scale scale_;
    std::vector<std::pair<ChordEvent, ChordOrigin>> chords_;
    std::map<int, std::vector<Inserted>> inserted_;
    std::map<StableId, NoteOrigin> origins_;
    std::set<StableId> repairedA_;
    std::size_t clipped_ = 0, folded_ = 0, snapped_ = 0;
};

Status failNoUnit(bool lockedOnly, const std::string& what) {
    return lockedOnly ? Status::fail("crossover.locked", "all of parent A's " + what + " is locked")
                      : Status::fail("crossover.no_material", "no " + what + " with aligned material in parent B");
}

// candidate tracks: paired (and pitched when required); option track validated
Result<std::vector<int>> candidateTracks(const Composition& a, const Builder& bld, const CrossoverOptions& opt, bool pitched) {
    using R = Result<std::vector<int>>;
    if (opt.track >= 0) {
        if (opt.track >= static_cast<int>(a.tracks.size())) return R::fail("crossover.bad_options", "track " + std::to_string(opt.track) + " out of range");
        if (bld.partner(opt.track) < 0) return R::fail("crossover.bad_options", "track '" + a.tracks[static_cast<std::size_t>(opt.track)].name + "' has no role partner in parent B");
        if (pitched && !pitchedRole(a.tracks[static_cast<std::size_t>(opt.track)].role)) return R::fail("crossover.bad_options", "this kind needs a pitched track");
        return std::vector<int>{opt.track};
    }
    if (opt.track < -1) return R::fail("crossover.bad_options", "track must be -1 or a track index");
    std::vector<int> v;
    for (std::size_t i = 0; i < a.tracks.size(); ++i)
        if (bld.partner(static_cast<int>(i)) >= 0 && (!pitched || pitchedRole(a.tracks[i].role))) v.push_back(static_cast<int>(i));
    return v;
}

template <class T>
const T& pick(RandomStream& rng, const std::vector<T>& v) { return v[static_cast<std::size_t>(rng.below(v.size()))]; }

}  // namespace

std::string crossoverKindName(CrossoverKind k) {
    switch (k) {
        case CrossoverKind::Section: return "section";
        case CrossoverKind::Phrase: return "phrase";
        case CrossoverKind::Rhythm: return "rhythm";
        case CrossoverKind::Harmonic: return "harmonic";
        default: return "motif";
    }
}

const std::vector<CrossoverKind>& crossoverKinds() {
    static const std::vector<CrossoverKind> v = {CrossoverKind::Section, CrossoverKind::Phrase, CrossoverKind::Rhythm, CrossoverKind::Harmonic, CrossoverKind::Motif};
    return v;
}

Result<CrossoverKind> crossoverKindFromName(const std::string& name) {
    for (auto k : crossoverKinds()) if (crossoverKindName(k) == name) return k;
    return Result<CrossoverKind>::fail("crossover.unknown_kind", "unknown crossover kind '" + name + "'");
}

Result<CrossoverChild> crossoverWithProvenance(const Composition& a, const std::string& idA, const Composition& b, const std::string& idB,
                                               CrossoverKind kind, RandomStream& rng, const CrossoverOptions& opt) {
    using R = Result<CrossoverChild>;
    if (a.timeMap.ppq() != b.timeMap.ppq()) return R::fail("crossover.incompatible", "parents use different ticks per quarter");
    int maxBars = std::max(std::max(1, a.totalBars()), std::max(1, b.totalBars()));
    for (int bar = 0; bar < maxBars; ++bar) {
        auto ma = a.timeMap.meterAtBar(bar), mb = b.timeMap.meterAtBar(bar);
        if (ma.numerator != mb.numerator || ma.denominator != mb.denominator) return R::fail("crossover.incompatible", "parents differ in meter at bar " + std::to_string(bar));
    }
    CrossoverChild out;
    out.kind = kind;
    Builder bld(a, b, out, opt.earlyNotes);
    const std::string kindName = crossoverKindName(kind);
    auto span = [&](const Unit& u, int track) { out.spans.push_back({u.label, u.startBar, u.bars, 'B', idB, track, bld.bBar(u.startBar)}); };

    switch (kind) {
        case CrossoverKind::Section: {
            if (opt.track < -1 || opt.track >= static_cast<int>(a.tracks.size())) return R::fail("crossover.bad_options", "track option out of range");
            auto units = bld.sectionUnits();
            std::vector<std::size_t> elig;
            bool lockedOnly = false;
            for (std::size_t i = 0; i < units.size(); ++i) {
                const auto& u = units[i];
                bool bMat = bld.bHasChords(u), ok = bld.bHasChords(u) && bld.aHasEditableChord(u) && !bld.lockedBar(u.startBar);
                for (std::size_t ti = 0; ti < a.tracks.size(); ++ti) {
                    int tj = bld.partner(static_cast<int>(ti));
                    if (tj < 0 || !bld.bHasNotes(tj, u)) continue;
                    bMat = true;
                    if (!a.tracks[ti].locked && !bld.lockedBar(u.startBar)) ok = true;
                }
                bool anyUnlockedBar = false;
                for (int bar = u.startBar; bar < u.startBar + u.bars; ++bar) if (!bld.lockedBar(bar)) anyUnlockedBar = true;
                if (!anyUnlockedBar) ok = false;
                if (ok) elig.push_back(i); else if (bMat) lockedOnly = true;
            }
            if (elig.empty()) { auto s = failNoUnit(lockedOnly, "section material"); return R::fail(s.error().code, s.error().message); }
            std::vector<bool> fromB(units.size(), false);
            for (std::size_t i : elig) fromB[i] = rng.chance(0.5);
            if (std::none_of(fromB.begin(), fromB.end(), [](bool v) { return v; })) fromB[pick(rng, elig)] = true;
            if (units.size() >= 2 && std::all_of(fromB.begin(), fromB.end(), [](bool v) { return v; })) fromB[pick(rng, elig)] = false;
            for (std::size_t i = 0; i < units.size(); ++i) {
                if (!fromB[i]) continue;
                const auto& u = units[i];
                for (std::size_t ti = 0; ti < a.tracks.size(); ++ti) {
                    int tj = bld.partner(static_cast<int>(ti));
                    if (tj < 0 || a.tracks[ti].locked) continue;
                    bld.replaceBars(static_cast<int>(ti), tj, u);
                }
                bld.replaceChords(u);
                span(u, -1);
            }
            break;
        }
        case CrossoverKind::Phrase: {
            auto tracks = candidateTracks(a, bld, opt, false);
            if (!tracks) return R::fail(tracks.error().code, tracks.error().message);
            std::vector<std::pair<int, Unit>> elig;
            bool lockedOnly = false;
            const Tick beat = a.timeMap.ppq();
            for (int ti : tracks.value()) {
                const Track& t = a.tracks[static_cast<std::size_t>(ti)];
                std::vector<Note> ns = t.notes;
                std::stable_sort(ns.begin(), ns.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
                int phrase = 0;
                std::size_t i = 0;
                while (i < ns.size()) {
                    Tick end = ns[i].end();
                    std::size_t j = i + 1;
                    while (j < ns.size() && ns[j].start - end < beat) { end = std::max(end, ns[j].end()); ++j; }
                    int b0 = bld.barOf(a, ns[i]), b1 = std::max(b0, bld.barOf(a, ns[j - 1])) + 1;
                    Unit u{"phrase " + std::to_string(phrase++), b0, b1 - b0};
                    if (bld.bHasNotes(bld.partner(ti), u)) {
                        if (bld.aHasEditable(ti, u)) elig.push_back({ti, u}); else lockedOnly = true;
                    }
                    i = j;
                }
            }
            if (elig.empty()) { auto s = failNoUnit(lockedOnly, "phrase material"); return R::fail(s.error().code, s.error().message); }
            auto [ti, u] = pick(rng, elig);
            bld.replaceBars(ti, bld.partner(ti), u);
            span(u, ti);
            break;
        }
        case CrossoverKind::Rhythm: {
            auto tracks = candidateTracks(a, bld, opt, true);
            if (!tracks) return R::fail(tracks.error().code, tracks.error().message);
            std::vector<std::pair<int, Unit>> elig;
            bool lockedOnly = false;
            for (int ti : tracks.value())
                for (const auto& u : bld.sectionUnits()) {
                    if (!bld.bHasNotes(bld.partner(ti), u) || !bld.aHasNotes(ti, u)) continue;
                    if (bld.aHasEditable(ti, u)) elig.push_back({ti, u}); else lockedOnly = true;
                }
            if (elig.empty()) { auto s = failNoUnit(lockedOnly, "rhythm material"); return R::fail(s.error().code, s.error().message); }
            auto [ti, u] = pick(rng, elig);
            int tj = bld.partner(ti);
            auto pitchesA = bld.removeEditable(ti, u);
            Tick unitEnd = bld.aBarTick(u.startBar + u.bars);
            std::size_t k = 0;
            for (int bar = u.startBar; bar < u.startBar + u.bars; ++bar) {
                if (bld.lockedBar(bar)) continue;
                Tick shift = bld.aBarTick(bar) - bld.bBarTick(bld.bBar(bar));
                for (const Note* s : bld.bNotesFor(tj, bar)) {
                    const Note& src = pitchesA[k++ % pitchesA.size()];
                    Note n = *s;
                    n.start += shift;
                    n.pitch = src.pitch;
                    bld.insert(ti, n, NoteOrigin{0, 'B', s->id, src.id, 0, shift, false}, bar, unitEnd);
                }
            }
            span(u, ti);
            break;
        }
        case CrossoverKind::Harmonic: {
            if (opt.track < -1 || opt.track >= static_cast<int>(a.tracks.size())) return R::fail("crossover.bad_options", "track option out of range");
            std::vector<Unit> elig;
            bool lockedOnly = false;
            for (const auto& u : bld.sectionUnits()) {
                if (!bld.bHasChords(u)) continue;
                bool anyUnlockedBar = false;
                for (int bar = u.startBar; bar < u.startBar + u.bars; ++bar) if (!bld.lockedBar(bar)) anyUnlockedBar = true;
                if (anyUnlockedBar && bld.aHasEditableChord(u)) elig.push_back(u); else lockedOnly = true;
            }
            if (elig.empty()) { auto s = failNoUnit(lockedOnly, "chords"); return R::fail(s.error().code, s.error().message); }
            const Unit u = pick(rng, elig);
            bld.replaceChords(u);
            bld.harmonicRepair(u);
            span(u, -1);
            break;
        }
        case CrossoverKind::Motif: {
            auto tracks = candidateTracks(a, bld, opt, true);
            if (!tracks) return R::fail(tracks.error().code, tracks.error().message);
            std::vector<std::pair<int, int>> elig;  // (track, A bar)
            bool lockedOnly = false;
            std::map<int, int> motifBar;            // A track -> B bar holding the motif
            for (int ti : tracks.value()) {
                const Track& bt = b.tracks[static_cast<std::size_t>(bld.partner(ti))];
                if (bt.notes.empty()) continue;
                int first = bld.barOf(b, bt.notes.front());
                for (const auto& n : bt.notes) first = std::min(first, bld.barOf(b, n));
                motifBar[ti] = first;
                for (int bar = 0; bar < std::max(1, a.totalBars()); ++bar) {
                    Unit u{"bar " + std::to_string(bar), bar, 1};
                    if (!bld.aHasNotes(ti, u)) continue;
                    if (!bld.lockedBar(bar) && bld.aHasEditable(ti, u)) elig.push_back({ti, bar}); else lockedOnly = true;
                }
            }
            if (elig.empty()) { auto s = failNoUnit(lockedOnly, "motif material"); return R::fail(s.error().code, s.error().message); }
            auto [ti, bar] = pick(rng, elig);
            int tj = bld.partner(ti), mb = motifBar.at(ti);
            Unit u{"bar " + std::to_string(bar), bar, 1};
            auto removed = bld.removeEditable(ti, u);
            std::vector<const Note*> motif;
            const Tick m0 = b.timeMap.barToTick(mb);
            const OwnedBars motifBars = bld.ownedB(mb);
            for (const auto& n : b.tracks[static_cast<std::size_t>(tj)].notes) if (motifBars.contains(n)) motif.push_back(&n);
            std::stable_sort(motif.begin(), motif.end(), [](const Note* x, const Note* y) { return x->start != y->start ? x->start < y->start : x->pitch < y->pitch; });
            int t = removed.front().pitch - motif.front()->pitch;
            Tick shift = bld.aBarTick(bar) - m0, unitEnd = bld.aBarTick(bar + 1);
            for (const Note* s : motif) {
                Note n = *s;
                n.start += shift;
                n.pitch = s->pitch + t;
                int snapped = bld.snapA(n.pitch);
                bool rep = snapped != n.pitch;
                if (rep) { n.pitch = snapped; bld.snappedInc(); }
                bld.insert(ti, n, NoteOrigin{0, 'B', s->id, 0, t, shift, rep}, bar, unitEnd);
            }
            out.spans.push_back({u.label, bar, 1, 'B', idB, ti, mb});
            break;
        }
    }
    if (auto st = bld.finish(kindName, idA, idB); !st) return R::fail(st.error().code, st.error().message);
    return out;
}

}  // namespace mg::evo
