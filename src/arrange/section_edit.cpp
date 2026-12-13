// MG-437 section editing (see include/midigenesis/arrange/section_edit.h). Qt-free.
#include "midigenesis/arrange/section_edit.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <map>
#include <optional>
#include <utility>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::arrange {

std::string_view sectionOpName(SectionOp op) {
    switch (op) {
        case SectionOp::Move: return "move";
        case SectionOp::Duplicate: return "duplicate";
        case SectionOp::Resize: return "resize";
        case SectionOp::Split: return "split";
        case SectionOp::Delete: return "delete";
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

// ---- Bars that go: settings that later music relies on move to the cut ----
// Controllers that only work together form one group: bank select with the program, parameter number with data entry.
// One-shot messages (key pressure, controllers 120..127) are not settings: -1.
int settingGroup(const ControlEvent& e) {
    if (e.type == ControlType::PolyPressure || (e.type == ControlType::ControlChange && e.a >= 120)) return -1;
    if (e.type == ControlType::ProgramChange || (e.type == ControlType::ControlChange && (e.a == 0 || e.a == 32))) return 1;
    if (e.type == ControlType::ControlChange) return e.a == 6 || e.a == 38 || (e.a >= 96 && e.a <= 101) ? 2 : 100 + e.a;
    return e.type == ControlType::PitchBend ? 3 : 4;
}
// One setting: its type and, for controllers, the controller number.
std::pair<int, int> settingKey(const ControlEvent& e) {
    return {static_cast<int>(e.type), e.type == ControlType::ControlChange ? e.a : 0};
}

// The settings of `track` made in [s, e) that the music from e on still needs. `track` is sorted by tick.
struct KeptSettings {
    std::vector<ControlEvent> first;  // at the cut, before the events the later bars have there: parameter numbers and data
    std::vector<ControlEvent> last;   // after them: every other setting; a bank is one tick before the program that needs it
    std::size_t size() const { return first.size() + last.size(); }
};

KeptSettings keptSettings(const Track& track, Tick s, Tick e) {
    const auto isProgram = [](const ControlEvent& c) { return c.type == ControlType::ProgramChange; };
    const auto isBank = [&](const ControlEvent& c) { return settingGroup(c) == 1 && !isProgram(c); };
    const ControlEvent program{0, ControlType::ProgramChange, track.program, 0};
    std::map<std::pair<int, int>, ControlEvent> before{{settingKey(program), program}};
    std::vector<ControlEvent> inside, atCut;                   // in time order
    std::vector<std::pair<int, int>> dataBefore, dataInside;  // (controller, value) of the parameter group
    for (const ControlEvent& c : track.controls) {
        if (settingGroup(c) < 0 || c.tick > e) continue;
        if (c.tick < s) before[settingKey(c)] = c;
        else (c.tick < e ? inside : atCut).push_back(c);
        if (settingGroup(c) == 2 && c.tick < e) (c.tick < s ? dataBefore : dataInside).push_back({c.a, c.b});
    }
    const auto setsAtCut = [&](const ControlEvent& c) {
        return std::any_of(atCut.begin(), atCut.end(), [&](const ControlEvent& x) { return settingKey(x) == settingKey(c); });
    };
    const auto changes = [&](const ControlEvent& c) {
        const auto it = before.find(settingKey(c));
        return it == before.end() || it->second.a != c.a || it->second.b != c.b;
    };
    // The last event of each setting in inside[from, to), in order, at tick `at`.
    const auto lastOfEach = [&](std::size_t from, std::size_t to, Tick at, const auto& wanted) {
        std::vector<ControlEvent> found;
        for (std::size_t i = from; i < to; ++i) {
            if (!wanted(inside[i])) continue;
            std::erase_if(found, [&](const ControlEvent& x) { return settingKey(x) == settingKey(inside[i]); });
            found.push_back(inside[i]);
            found.back().tick = at;
        }
        return found;
    };
    KeptSettings kept;

    // Parameter numbers and data only mean something in their order, so the whole sequence stays, unless the bars before
    // the cut end with the same one.
    if (!dataInside.empty() && !(dataBefore.size() >= dataInside.size() && std::equal(dataInside.rbegin(), dataInside.rend(), dataBefore.rbegin())))
        for (ControlEvent c : inside)
            if (settingGroup(c) == 2) {
                c.tick = s;
                kept.first.push_back(c);
            }

    // Instrument: a program takes the bank set before it, and at one tick the program is sent first. So the bank goes one
    // tick before the cut. At tick 0 the export itself sends the bank first; a bank after the program then waits one tick.
    std::size_t split = 0;  // the banks before it belong to the program at the cut
    const bool programAtCut = std::any_of(atCut.begin(), atCut.end(), isProgram);
    if (programAtCut) split = inside.size();
    else
        for (std::size_t i = 0; i < inside.size(); ++i)
            if (isProgram(inside[i])) split = i + 1;
    auto banks = lastOfEach(0, split, std::max<Tick>(0, s - 1), isBank);
    std::erase_if(banks, [&](const ControlEvent& c) { return !changes(c); });
    if (!programAtCut && split > 0) {
        ControlEvent last = inside[split - 1];
        last.tick = s;
        if (!banks.empty() || changes(last)) kept.last.push_back(last);
    }
    for (const ControlEvent& c : banks) {
        kept.last.push_back(c);
        before[settingKey(c)] = c;
    }
    for (const ControlEvent& c : lastOfEach(split, inside.size(), s == 0 && split > 0 ? 1 : s, isBank))
        if (changes(c) && !setsAtCut(c)) kept.last.push_back(c);

    for (const ControlEvent& c : lastOfEach(0, inside.size(), s, [&](const ControlEvent& x) { return settingGroup(x) > 2; }))
        if (changes(c) && !setsAtCut(c)) kept.last.push_back(c);
    return kept;
}

// Tracks with a pickup into bar `bar`: a note starts in the last beat before it, none in the rest of that bar, and one on
// the bar line.
int pickupsInto(const Composition& song, int bar) {
    if (bar <= 0) return 0;
    const Tick line = song.timeMap.barToTick(bar), barStart = song.timeMap.barToTick(bar - 1);
    const Tick beat = line - song.timeMap.ticksPerBeat(bar - 1);
    if (beat <= barStart) return 0;
    int tracks = 0;
    for (const Track& t : song.tracks) {
        if (t.role == TrackRole::Drums || t.channel == kPercussionChannel) continue;
        const auto startsIn = [&](Tick from, Tick to) {
            return std::any_of(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= from && n.start < to; });
        };
        if (startsIn(beat, line) && !startsIn(barStart, beat) && startsIn(line, line + 1)) ++tracks;
    }
    return tracks;
}

// The controller settings of the removed bars that later music needs, at the cut. Returns how many.
int keepControls(const Composition& in, Composition& out, const Mapper& m, bool later, SectionEditSummary& sum) {
    if (!later) return 0;
    int kept = 0;
    for (std::size_t i = 0; i < in.tracks.size(); ++i) {
        Track sorted = in.tracks[i];
        sorted.sortEvents();
        // Later music may be on another track: two tracks can share one channel.
        const auto keep = keptSettings(sorted, m.tickOfBar(m.plan().removeBegin), m.tickOfBar(m.plan().removeEnd));
        if (keep.size() == 0) continue;
        auto& controls = out.tracks[i].controls;
        controls.insert(controls.begin(), keep.first.begin(), keep.first.end());
        controls.insert(controls.end(), keep.last.begin(), keep.last.end());
        out.tracks[i].sortEvents();
        kept += static_cast<int>(keep.size());
    }
    sum.controlsRemoved -= kept;
    sum.controlsMoved += kept;
    return kept;
}

// The key in force at the end of the removed bars, at the cut. Returns 1 when a change made in them stays.
int keepKey(const Composition& in, Composition& out, const Mapper& m, bool later, SectionEditSummary& sum) {
    const int s = m.plan().removeBegin, e = m.plan().removeEnd;
    int kept = 0;
    // Key: applyHarmony() removed the changes inside the bars and moved the later ones.
    KeySignature before = in.key;
    std::optional<KeySignature> key;
    int beforeBar = -1, keyBar = -1;  // of the changes found so far; the list need not be sorted
    bool keyAtCut = false;
    for (const auto& k : in.keyChanges) {
        if (k.bar < s) {
            if (k.bar >= beforeBar) before = k.key, beforeBar = k.bar;
        } else if (k.bar < e) {
            if (k.bar >= keyBar) key = k.key, keyBar = k.bar;
        } else if (k.bar == e) {
            keyAtCut = true;
        }
    }
    const auto atStart = [&](const KeyChange& k) { return k.bar == 0; };
    if (later && s == 0 && keyAtCut) {
        // The song now begins with the change of bar e: it is the song's own key. One of several there: the last, as in keyAtBar.
        for (const KeyChange& k : out.keyChanges)
            if (atStart(k)) out.key = k.key;
        std::erase_if(out.keyChanges, atStart);
        out.keyDeclared = true;
    } else if (later && s == 0 && key && !(*key == in.key)) {
        out.key = *key;
        out.keyDeclared = true;
        kept = 1;
        --sum.keyChangesRemoved;
        ++sum.keyChangesMoved;
    } else if (later && key && !keyAtCut && !(*key == before)) {
        const auto at = std::find_if(out.keyChanges.begin(), out.keyChanges.end(), [&](const KeyChange& k) { return k.bar >= s; });
        out.keyChanges.insert(at, KeyChange{s, *key});
        kept = 1;
        --sum.keyChangesRemoved;
        ++sum.keyChangesMoved;
    }
    return kept;
}

// What a delete does beyond the shared mapping: kept settings, tempo, metre and key at the cut, and notices.
void closeGap(const Composition& in, Composition& out, const Mapper& m, int songEnd, SectionEditSummary& sum) {
    const int s = m.plan().removeBegin, e = m.plan().removeEnd;
    const Tick s0 = m.tickOfBar(s), e0 = m.tickOfBar(e), gap = e0 - s0;
    const bool later = songEnd > e;
    int kept = keepControls(in, out, m, later, sum), longNotes = 0, longChords = 0;
    for (const Track& t : in.tracks)
        for (const Note& n : t.notes)
            if (n.start >= s0 && n.start < e0 && n.end() > e0) ++longNotes;
    for (const auto& c : in.chords)
        if (c.start >= s0 && c.start < e0 && c.start + c.duration > e0) ++longChords;

    // Tempo and metre: a fresh map without the bars.
    TimeMap tm(in.timeMap.ppq());
    tm.setTempoMicros(0, in.timeMap.tempos().front().microsPerQuarter);
    std::optional<std::uint32_t> tempo;
    bool tempoAtCut = false;
    int tempoGone = 0;
    for (const auto& t : in.timeMap.tempos()) {
        if (t.tick < s0) {
            tm.setTempoMicros(t.tick, t.microsPerQuarter);
        } else if (t.tick < e0) {
            tempo = t.microsPerQuarter;
            if (t.tick > 0) ++tempoGone;
        } else if (later) {
            tm.setTempoMicros(t.tick - gap, t.microsPerQuarter);
            if (t.tick == e0) tempoAtCut = true;
        }
    }
    if (later && tempo && !tempoAtCut && tm.microsAt(s0) != *tempo) {
        tm.setTempoMicros(s0, *tempo);
        ++kept;
        if (tempoGone > 0) --tempoGone;
    }
    const MeterChange first = in.timeMap.meters().front();
    tm.setMeter(0, first.numerator, first.denominator);
    std::optional<MeterChange> meter;
    bool meterAtCut = false;
    int meterGone = 0;
    for (const auto& c : in.timeMap.meters()) {
        if (c.bar < s) {
            tm.setMeter(c.bar, c.numerator, c.denominator);
        } else if (c.bar < e) {
            meter = c;
            if (c.bar > 0) ++meterGone;
        } else if (later) {
            tm.setMeter(c.bar - (e - s), c.numerator, c.denominator);
            if (c.bar == e) meterAtCut = true;
        }
    }
    if (later && meter && !meterAtCut) {
        const MeterChange now = tm.meterAtBar(s);
        if (now.numerator != meter->numerator || now.denominator != meter->denominator) {
            tm.setMeter(s, meter->numerator, meter->denominator);
            ++kept;
            if (meterGone > 0) --meterGone;
        }
    }
    // A song whose first tempo now comes from a later bar states it itself.
    if (tm.microsAt(0) != in.timeMap.microsAt(0)) out.tempoDeclared = true;
    out.timeMap = std::move(tm);

    kept += keepKey(in, out, m, later, sum);

    const auto say = [&](int n, const char* one, const char* many) {
        if (n > 0) sum.notices.push_back(std::to_string(n) + " " + (n == 1 ? one : many));
    };
    say(kept, "setting made in the deleted bars stays for the music after them", "settings made in the deleted bars stay for the music after them");
    say(tempoGone, "tempo change goes with the deleted bars", "tempo changes go with the deleted bars");
    say(meterGone, "metre change goes with the deleted bars", "metre changes go with the deleted bars");
    say(longNotes, "deleted note sounded past the deleted bars", "deleted notes sounded past the deleted bars");
    say(longChords, "deleted chord lasted past the deleted bars", "deleted chords lasted past the deleted bars");
    const bool stays = pickupsInto(in, s) > 0, goes = later && pickupsInto(in, e) > 0;
    if (stays && goes) sum.notices.push_back("the pickup into the deleted section stays before the cut, and the pickup into the next section goes with the deleted bars");
    else if (stays) sum.notices.push_back("the pickup into the deleted section stays before the cut");
    else if (goes) sum.notices.push_back("the pickup into the next section goes with the deleted bars");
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
        case SectionOp::Delete: return "Delete section " + quoteLabel(s);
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
        case SectionOp::Delete: {
            if (song.sections.size() == 1)
                return R::fail("section.last_section", quoteLabel(sec) + " is the only section; a song keeps at least one");
            if (r.notes != ContentPolicy::FollowSection || r.harmony != ContentPolicy::FollowSection)
                return R::fail("section.bad_policy", "deleting a section always removes its notes and chords; nothing can stay in place");
            plan.firstBar = s;
            plan.removeBegin = s, plan.removeEnd = e;
            plan.tailFrom = e, plan.tailDelta = -(e - s);
            for (auto& x : sections) x.startBar += plan.shift(x.startBar);  // the section itself goes after the lock check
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
    // Section locks: a locked section whose bars change (or that is split or deleted).
    for (std::size_t i = 0; i < song.sections.size(); ++i) {
        const Section& o = song.sections[i];
        const Section& n = sections[i];
        const bool itself = (r.op == SectionOp::Split || r.op == SectionOp::Delete) && i == r.section;
        if (o.locked && (itself || o.startBar != n.startBar || o.bars != n.bars)) locks.add("locked section " + quoteLabel(o));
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
                                                           " to the end of the song" +
                                                           (r.op == SectionOp::Delete ? "" : " (or choose 'stay in place' for notes and harmony)"));
        const Tick tickA = song.timeMap.barToTick(plan.firstBar);
        for (const auto& tc : song.timeMap.tempos())
            if (tc.tick > tickA && r.op != SectionOp::Delete) {
                pv.summary.notices.push_back("tempo changes after bar " + std::to_string(plan.firstBar + 1) + " stay at their positions");
                break;
            }
        const Mapper m(song.timeMap, plan);
        if (r.notes == ContentPolicy::FollowSection) applyNotes(song, pv.result, m, pv.summary, locks);
        if (r.harmony == ContentPolicy::FollowSection) applyHarmony(song, pv.result, m, pv.summary, locks);
        if (r.op == SectionOp::Delete) {
            closeGap(song, pv.result, m, songEndBar(song), pv.summary);
            // Locked ranges: the comparison the workspace makes at commit.
            const auto ranges = regionLockViolations(song, pv.result);
            if (!ranges.empty()) locks.add("locked range " + describeLockViolations(song, ranges));
        } else if (r.op == SectionOp::Resize && plan.removeEnd > plan.removeBegin) {
            const bool later = songEndBar(song) > plan.removeEnd;
            int kept = 0;
            if (r.notes == ContentPolicy::FollowSection) kept += keepControls(song, pv.result, m, later, pv.summary);
            if (r.harmony == ContentPolicy::FollowSection) kept += keepKey(song, pv.result, m, later, pv.summary);
            if (kept > 0)
                pv.summary.notices.push_back(std::to_string(kept) + (kept == 1 ? " setting made in the removed bars stays" : " settings made in the removed bars stay") +
                                             " for the music after them");
        }
    }
    if (r.op == SectionOp::Delete) sections.erase(sections.begin() + static_cast<std::ptrdiff_t>(r.section));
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
