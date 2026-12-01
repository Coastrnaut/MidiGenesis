// MG-437 section editing (see include/midigenesis/arrange/section_edit.h). Qt-free.
#include "midigenesis/arrange/section_edit.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <utility>

#include "midigenesis/timeline/hierarchy.h"

namespace mg::arrange {

std::string_view sectionOpName(SectionOp op) {
    switch (op) {
        case SectionOp::Move: return "move";
        case SectionOp::Duplicate: return "duplicate";
        case SectionOp::Resize: return "resize";
        case SectionOp::Split: return "split";
    }
    return "move";
}

std::string_view contentPolicyName(ContentPolicy p) { return p == ContentPolicy::FollowSection ? "follow" : "stay"; }

namespace {

constexpr int kNoBar = std::numeric_limits<int>::min();

std::string sectionLine(const Section& s) {
    return "'" + s.label + "': bars " + std::to_string(s.startBar + 1) + "-" + std::to_string(s.startBar + s.bars);
}

// Indices of song.sections in start-bar order (stable), after validating sizes and overlap.
Result<std::vector<std::size_t>> orderedSections(const Composition& song) {
    std::vector<std::size_t> order(song.sections.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    for (const auto& s : song.sections)
        if (s.bars < 1 || s.startBar < 0)
            return Result<std::vector<std::size_t>>::fail("section.bad_size", "section '" + s.label + "' has an invalid bar range");
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return song.sections[a].startBar < song.sections[b].startBar; });
    for (std::size_t i = 1; i < order.size(); ++i) {
        const auto& p = song.sections[order[i - 1]];
        const auto& q = song.sections[order[i]];
        if (p.startBar + p.bars > q.startBar)
            return Result<std::vector<std::size_t>>::fail("section.overlap", "sections '" + p.label + "' and '" + q.label + "' overlap; bar ownership would be ambiguous");
    }
    return order;
}

// The bar plan of one operation: bars >= firstBar are uniform; shift(bar) gives the bar delta for owned material,
// [copyBegin, copyEnd) is copied by copyDelta, [removeBegin, removeEnd) is deleted time.
struct BarPlan {
    int firstBar = 0;
    int moveA0 = 0, moveA1 = 0, moveADelta = 0;  // [A0, A1) shifts by ADelta
    int moveB0 = 0, moveB1 = 0, moveBDelta = 0;  // [B0, B1) shifts by BDelta
    int tailFrom = std::numeric_limits<int>::max(), tailDelta = 0;  // bars >= tailFrom shift by tailDelta
    int copyBegin = 0, copyEnd = 0, copyDelta = 0;
    int removeBegin = 0, removeEnd = 0;
    int shift(int bar) const {
        if (bar >= moveA0 && bar < moveA1) return moveADelta;
        if (bar >= moveB0 && bar < moveB1) return moveBDelta;
        if (bar >= tailFrom) return tailDelta;
        return 0;
    }
    bool removed(int bar) const { return bar >= removeBegin && bar < removeEnd; }
    bool copied(int bar) const { return bar >= copyBegin && bar < copyEnd; }
};

struct Locks {
    std::vector<std::string> items;
    void add(std::string s) {
        if (std::find(items.begin(), items.end(), s) == items.end()) items.push_back(std::move(s));
    }
};

class Mapper {
public:
    Mapper(const TimeMap& tm, const BarPlan& p) : plan_(p), tickA_(tm.barToTick(p.firstBar)), len_(tm.ticksPerBar(p.firstBar)) {}
    // Bar of a tick for ticks in the uniform region; kNoBar (unaffected) before it.
    int barOf(Tick t) const { return t < tickA_ ? kNoBar : plan_.firstBar + static_cast<int>((t - tickA_) / len_); }
    Tick tickOfBar(int bar) const { return tickA_ + static_cast<Tick>(bar - plan_.firstBar) * len_; }
    Tick len() const { return len_; }
    int shift(Tick t) const { const int b = barOf(t); return b == kNoBar ? 0 : plan_.shift(b); }
    bool removed(Tick t) const { const int b = barOf(t); return b != kNoBar && plan_.removed(b); }
    bool copied(Tick t) const { const int b = barOf(t); return b != kNoBar && plan_.copied(b); }
    Tick removedOverlap(Tick start, Tick end) const {
        if (plan_.removeEnd <= plan_.removeBegin) return 0;
        const Tick r0 = tickOfBar(plan_.removeBegin), r1 = tickOfBar(plan_.removeEnd);
        return std::max<Tick>(0, std::min(end, r1) - std::max(start, r0));
    }
    const BarPlan& plan() const { return plan_; }

private:
    BarPlan plan_;
    Tick tickA_;
    Tick len_;
};

std::string trackName(const Track& t) { return "'" + t.name + "' (track " + std::to_string(t.id) + ")"; }

void applyNotes(const Composition& in, Composition& out, const Mapper& m, SectionEditSummary& sum, Locks& locks) {
    for (std::size_t ti = 0; ti < in.tracks.size(); ++ti) {
        const Track& src = in.tracks[ti];
        Track& dst = out.tracks[ti];
        dst.notes.clear();
        dst.controls.clear();
        bool trackChanged = false;
        std::vector<Note> copies;
        for (const Note& n : src.notes) {
            const bool locked = n.locked || src.locked;
            if (m.copied(n.start)) {
                Note c = n;
                c.id = 0;  // assigned below in a deterministic order
                c.locked = false;
                c.start = n.start + static_cast<Tick>(m.plan().copyDelta) * m.len();
                copies.push_back(c);
                ++sum.notesCopied;
                trackChanged = true;
            }
            if (m.removed(n.start)) {
                ++sum.notesRemoved;
                trackChanged = true;
                if (locked) locks.add(n.locked ? "locked note " + std::to_string(n.id) + " on " + trackName(src) : "locked track " + trackName(src));
                continue;
            }
            Note r = n;
            const Tick cut = m.removedOverlap(n.start, n.end());
            if (cut > 0) {
                r.duration -= cut;
                ++sum.notesShortened;
            }
            const int d = m.shift(n.start);
            if (d != 0) {
                r.start += static_cast<Tick>(d) * m.len();
                ++sum.notesMoved;
            }
            if (cut > 0 || d != 0) {
                trackChanged = true;
                if (locked) locks.add(n.locked ? "locked note " + std::to_string(n.id) + " on " + trackName(src) : "locked track " + trackName(src));
            }
            dst.notes.push_back(r);
        }
        for (const ControlEvent& e : src.controls) {
            if (m.copied(e.tick)) {
                ControlEvent c = e;
                c.tick = e.tick + static_cast<Tick>(m.plan().copyDelta) * m.len();
                dst.controls.push_back(c);
                ++sum.controlsCopied;
                trackChanged = true;
            }
            if (m.removed(e.tick)) {
                ++sum.controlsRemoved;
                trackChanged = true;
                continue;
            }
            ControlEvent r = e;
            const int d = m.shift(e.tick);
            if (d != 0) {
                r.tick += static_cast<Tick>(d) * m.len();
                ++sum.controlsMoved;
                trackChanged = true;
            }
            dst.controls.push_back(r);
        }
        if (src.locked && trackChanged) locks.add("locked track " + trackName(src));
        for (Note& c : copies) {
            c.id = out.allocateId();
            dst.notes.push_back(c);
        }
        if (trackChanged) dst.sortEvents();
    }
}

void applyHarmony(const Composition& in, Composition& out, const Mapper& m, SectionEditSummary& sum, Locks& locks) {
    out.chords.clear();
    std::vector<ChordEvent> copies;
    for (std::size_t i = 0; i < in.chords.size(); ++i) {
        const ChordEvent& ch = in.chords[i];
        const std::string name = "locked chord " + std::to_string(i + 1) + " '" + ch.symbol + "'";
        if (m.copied(ch.start)) {
            ChordEvent c = ch;
            c.locked = false;
            c.start = ch.start + static_cast<Tick>(m.plan().copyDelta) * m.len();
            copies.push_back(c);
            ++sum.chordsCopied;
        }
        if (m.removed(ch.start)) {
            ++sum.chordsRemoved;
            if (ch.locked) locks.add(name);
            continue;
        }
        ChordEvent r = ch;
        const Tick cut = m.removedOverlap(ch.start, ch.start + ch.duration);
        if (cut > 0) {
            r.duration -= cut;
            ++sum.chordsShortened;
        }
        const int d = m.shift(ch.start);
        if (d != 0) {
            r.start += static_cast<Tick>(d) * m.len();
            ++sum.chordsMoved;
        }
        if ((cut > 0 || d != 0) && ch.locked) locks.add(name);
        out.chords.push_back(r);
    }
    for (auto& c : copies) out.chords.push_back(c);
    std::stable_sort(out.chords.begin(), out.chords.end(), [](const ChordEvent& a, const ChordEvent& b) { return a.start < b.start; });

    out.keyChanges.clear();
    std::vector<KeyChange> keyCopies;
    const BarPlan& p = m.plan();
    for (const KeyChange& k : in.keyChanges) {
        const bool affected = k.bar >= p.firstBar;
        if (affected && p.copied(k.bar)) {
            KeyChange c = k;
            c.bar += p.copyDelta;
            keyCopies.push_back(c);
            ++sum.keyChangesCopied;
        }
        if (affected && p.removed(k.bar)) {
            ++sum.keyChangesRemoved;
            continue;
        }
        KeyChange r = k;
        const int d = affected ? p.shift(k.bar) : 0;
        if (d != 0) {
            r.bar += d;
            ++sum.keyChangesMoved;
        }
        out.keyChanges.push_back(r);
    }
    for (auto& c : keyCopies) out.keyChanges.push_back(c);
    std::stable_sort(out.keyChanges.begin(), out.keyChanges.end(), [](const KeyChange& a, const KeyChange& b) { return a.bar < b.bar; });
}

int songEndBar(const Composition& c) {
    Tick end = c.endTick();
    for (const auto& ch : c.chords) end = std::max(end, ch.start + ch.duration);
    int bars = c.totalBars();
    if (end > 0) {
        const auto pos = c.timeMap.tickToBar(end);
        bars = std::max(bars, pos.bar + (pos.tickInBar > 0 ? 1 : 0));
    }
    for (const auto& k : c.keyChanges) bars = std::max(bars, k.bar + 1);
    return bars;
}

std::string quoteLabel(const Section& s) { return "'" + s.label + "'"; }

}  // namespace

std::string sectionEditLabel(const Composition& song, const SectionEditRequest& r) {
    if (r.section >= song.sections.size()) return "Edit section";
    const Section& s = song.sections[r.section];
    switch (r.op) {
        case SectionOp::Move: {
            if (r.value >= 0 && static_cast<std::size_t>(r.value) < song.sections.size())
                return "Move section " + quoteLabel(s) + " before " + quoteLabel(song.sections[static_cast<std::size_t>(r.value)]);
            return "Move section " + quoteLabel(s) + " to the end";
        }
        case SectionOp::Duplicate: return "Duplicate section " + quoteLabel(s);
        case SectionOp::Resize: return "Resize section " + quoteLabel(s) + " to " + std::to_string(r.value) + " bars";
        case SectionOp::Split: return "Split section " + quoteLabel(s) + " after bar " + std::to_string(r.value) + " of " + std::to_string(s.bars);
    }
    return "Edit section";
}

std::string SectionEditPreview::text() const {
    const SectionEditSummary& s = summary;
    std::string t = label + "\n";
    t += "Notes: " + std::to_string(s.notesMoved) + " moved, " + std::to_string(s.notesCopied) + " copied, " +
         std::to_string(s.notesRemoved) + " removed, " + std::to_string(s.notesShortened) + " shortened\n";
    t += "Controller events: " + std::to_string(s.controlsMoved) + " moved, " + std::to_string(s.controlsCopied) + " copied, " +
         std::to_string(s.controlsRemoved) + " removed\n";
    t += "Chords: " + std::to_string(s.chordsMoved) + " moved, " + std::to_string(s.chordsCopied) + " copied, " +
         std::to_string(s.chordsRemoved) + " removed, " + std::to_string(s.chordsShortened) + " shortened\n";
    t += "Key changes: " + std::to_string(s.keyChangesMoved) + " moved, " + std::to_string(s.keyChangesCopied) + " copied, " +
         std::to_string(s.keyChangesRemoved) + " removed\n";
    t += "Sections before:";
    for (const auto& l : s.sectionsBefore) t += " " + l + ";";
    t += "\nSections after:";
    for (const auto& l : s.sectionsAfter) t += " " + l + ";";
    t += "\n";
    for (const auto& n : s.notices) t += "Note: " + n + "\n";
    return t;
}

Result<SectionEditPreview> previewSectionEdit(const Composition& song, const SectionEditRequest& r) {
    using R = Result<SectionEditPreview>;
    if (r.section >= song.sections.size())
        return R::fail("section.bad_index", "section " + std::to_string(r.section) + " does not exist (" + std::to_string(song.sections.size()) + " sections)");
    auto ordered = orderedSections(song);
    if (!ordered) return ordered.error();
    const Section& sec = song.sections[r.section];
    const int s = sec.startBar, e = sec.startBar + sec.bars;

    BarPlan plan;
    std::vector<Section> sections = song.sections;
    switch (r.op) {
        case SectionOp::Move: {
            if (r.value < 0 || static_cast<std::size_t>(r.value) > song.sections.size())
                return R::fail("section.bad_target", "destination " + std::to_string(r.value) + " is not a section index or the end");
            int dest = 0;
            if (static_cast<std::size_t>(r.value) == song.sections.size()) {
                const auto& last = song.sections[ordered->back()];
                dest = last.startBar + last.bars;
            } else {
                dest = song.sections[static_cast<std::size_t>(r.value)].startBar;
            }
            if (dest >= s && dest <= e)
                return R::fail("section.bad_target", "moving " + quoteLabel(sec) + " there would not change the song");
            if (dest < s) {
                plan.firstBar = dest;
                plan.moveA0 = s, plan.moveA1 = e, plan.moveADelta = -(s - dest);
                plan.moveB0 = dest, plan.moveB1 = s, plan.moveBDelta = e - s;
            } else {
                plan.firstBar = s;
                plan.moveA0 = s, plan.moveA1 = e, plan.moveADelta = dest - e;
                plan.moveB0 = e, plan.moveB1 = dest, plan.moveBDelta = -(e - s);
            }
            for (auto& x : sections) x.startBar += plan.shift(x.startBar);
            break;
        }
        case SectionOp::Duplicate: {
            plan.firstBar = s;
            plan.tailFrom = e, plan.tailDelta = e - s;
            plan.copyBegin = s, plan.copyEnd = e, plan.copyDelta = e - s;
            for (auto& x : sections) x.startBar += plan.shift(x.startBar);
            Section copy = sec;
            copy.label = sec.label + " (copy)";
            copy.startBar = e;
            copy.locked = false;
            sections.push_back(copy);
            break;
        }
        case SectionOp::Resize: {
            if (r.value < 1) return R::fail("section.bad_size", "a section needs at least 1 bar");
            const int d = r.value - sec.bars;
            if (d == 0) return R::fail("section.bad_size", quoteLabel(sec) + " already has " + std::to_string(sec.bars) + " bars");
            plan.firstBar = s;
            plan.tailFrom = e, plan.tailDelta = d;
            if (d < 0) plan.removeBegin = e + d, plan.removeEnd = e;
            for (std::size_t i = 0; i < sections.size(); ++i) {
                if (i == r.section) sections[i].bars = r.value;
                else sections[i].startBar += plan.shift(sections[i].startBar);
            }
            break;
        }
        case SectionOp::Split: {
            if (r.value < 1 || r.value >= sec.bars)
                return R::fail("section.bad_split", "split offset must be 1.." + std::to_string(sec.bars - 1) + " bars into " + quoteLabel(sec));
            Section second = sec;
            second.label = sec.label + " (2)";
            second.startBar = s + r.value;
            second.bars = sec.bars - r.value;
            sections[r.section].bars = r.value;
            sections.push_back(second);
            plan.firstBar = s;  // no content mapping (identity plan)
            break;
        }
    }

    SectionEditPreview pv;
    pv.baseFingerprint = tl::songFingerprint(song);
    pv.label = sectionEditLabel(song, r);
    for (std::size_t i : ordered.value()) pv.summary.sectionsBefore.push_back(sectionLine(song.sections[i]));

    Locks locks;
    // Section locks: a locked section whose bars change (or that is split).
    for (std::size_t i = 0; i < song.sections.size(); ++i) {
        const Section& o = song.sections[i];
        const Section& n = sections[i];
        const bool split = r.op == SectionOp::Split && i == r.section;
        if (o.locked && (split || o.startBar != n.startBar || o.bars != n.bars)) locks.add("locked section " + quoteLabel(o));
    }

    pv.result = song;
    const bool contentFollows = r.op != SectionOp::Split &&
                                (r.notes == ContentPolicy::FollowSection || r.harmony == ContentPolicy::FollowSection);
    if (contentFollows) {
        // Uniform bar length from the first affected bar to the end of the song (before and after the edit).
        const Tick len = song.timeMap.ticksPerBar(plan.firstBar);
        const int limit = songEndBar(song) + std::max(0, plan.tailDelta) + std::max(0, plan.copyDelta) + 1;
        for (const auto& mc : song.timeMap.meters())
            if (mc.bar > plan.firstBar && mc.bar < limit && song.timeMap.ticksPerBar(mc.bar) != len)
                return R::fail("section.meter_varies", "the meter changes at bar " + std::to_string(mc.bar + 1) +
                                                           "; section edits need bars of one length from bar " + std::to_string(plan.firstBar + 1) +
                                                           " to the end of the song (or choose 'stay in place' for notes and harmony)");
        const Tick tickA = song.timeMap.barToTick(plan.firstBar);
        for (const auto& tc : song.timeMap.tempos())
            if (tc.tick > tickA) {
                pv.summary.notices.push_back("tempo changes after bar " + std::to_string(plan.firstBar + 1) + " stay at their positions");
                break;
            }
        const Mapper m(song.timeMap, plan);
        if (r.notes == ContentPolicy::FollowSection) applyNotes(song, pv.result, m, pv.summary, locks);
        if (r.harmony == ContentPolicy::FollowSection) applyHarmony(song, pv.result, m, pv.summary, locks);
    }
    if (!locks.items.empty()) {
        std::string msg = "refused: the edit would change locked material: ";
        for (std::size_t i = 0; i < locks.items.size() && i < kMaxLockedItemsListed; ++i) msg += (i ? "; " : "") + locks.items[i];
        if (locks.items.size() > kMaxLockedItemsListed) msg += "; and " + std::to_string(locks.items.size() - kMaxLockedItemsListed) + " more";
        return R::fail("section.locked", msg);
    }
    std::stable_sort(sections.begin(), sections.end(), [](const Section& a, const Section& b) { return a.startBar < b.startBar; });
    pv.result.sections = sections;
    for (const auto& x : pv.result.sections) pv.summary.sectionsAfter.push_back(sectionLine(x));
    if (r.notes == ContentPolicy::StayInPlace) pv.summary.notices.push_back("notes and controller events stay in place");
    if (r.harmony == ContentPolicy::StayInPlace) pv.summary.notices.push_back("chords and key changes stay in place");
    return pv;
}

Status commitSectionEdit(Composition& song, const SectionEditRequest& r, const std::string& expectedFingerprint) {
    if (tl::songFingerprint(song) != expectedFingerprint)
        return Status::fail("section.stale_preview", "the song changed after the preview; preview the edit again");
    auto pv = previewSectionEdit(song, r);
    if (!pv) return pv.error();
    song = std::move(pv).take().result;
    return okStatus();
}

}  // namespace mg::arrange
