// MG-445 timeline comparison (see include/midigenesis/arrange/timeline_compare.h). Qt-free, read only.
#include "midigenesis/arrange/timeline_compare.h"

#include <algorithm>
#include <iterator>
#include <tuple>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/timeline/hierarchy.h"

namespace mg::arrange {

namespace {

std::string fixed2(double v) {
    std::ostringstream os;
    os.setf(std::ios::fixed);
    os.precision(2);
    os << v;
    return os.str();
}

std::string barsText(int a, int b) { return "bars " + std::to_string(a + 1) + "-" + std::to_string(b); }

// Cell spans of the "after" version: its sections in start-bar order, plus the gaps up to `totalBars`.
std::vector<std::pair<std::pair<int, int>, std::string>> spans(const Composition& c, int totalBars) {
    std::vector<std::pair<std::pair<int, int>, std::string>> out;
    std::vector<const Section*> secs;
    for (const auto& s : c.sections)
        if (s.bars > 0) secs.push_back(&s);
    std::stable_sort(secs.begin(), secs.end(), [](const Section* a, const Section* b) { return a->startBar < b->startBar; });
    int bar = 0;
    for (const auto* s : secs) {
        if (s->startBar > bar) out.push_back({{bar, s->startBar}, barsText(bar, s->startBar)});
        if (s->startBar + s->bars > bar) {
            out.push_back({{std::max(bar, s->startBar), s->startBar + s->bars}, s->label});
            bar = s->startBar + s->bars;
        }
    }
    if (bar < totalBars) out.push_back({{bar, totalBars}, barsText(bar, totalBars)});
    return out;
}

bool sameTrackProps(const Track& a, const Track& b) {
    return a.name == b.name && a.role == b.role && a.channel == b.channel && a.program == b.program && a.muted == b.muted &&
           a.solo == b.solo && a.locked == b.locked;
}

int barOf(const Composition& c, Tick t) { return c.timeMap.tickToBar(std::max<Tick>(t, 0)).bar; }

// Bars covered by sections or material, whichever is longer (Composition::totalBars ignores notes when sections exist).
int barsOf(const Composition& c) {
    int bars = c.totalBars();
    const Tick end = c.endTick();
    if (end > 0) {
        const auto pos = c.timeMap.tickToBar(end);
        bars = std::max(bars, pos.bar + (pos.tickInBar > 0 ? 1 : 0));
    }
    return bars;
}

}  // namespace

bool TimelineComparison::identical() const { return beforeFingerprint == afterFingerprint; }

std::string TimelineComparison::text() const {
    std::ostringstream os;
    os << "Before: " << beforeLabel << " (" << beforeBars << " bars). After: " << afterLabel << " (" << afterBars << " bars).";
    if (identical()) {
        os << "\nThe two versions are identical.";
        return os.str();
    }
    for (const auto& t : tracks) {
        os << "\nTrack " << t.name << ": ";
        if (t.presence == TrackPresence::BeforeOnly) os << "only before (removed)";
        else if (t.presence == TrackPresence::AfterOnly) os << "only after (added)";
        else os << "+" << t.added << " -" << t.removed << " ~" << t.changed << " notes, " << t.unchanged << " unchanged";
        if (t.propertiesChanged) os << ", settings changed";
    }
    for (const auto& s : sections) os << "\nSection " << s.label << ": " << s.what;
    for (const auto& c : cells)
        os << "\n" << tracks[c.track].name << " in " << c.label << " (" << barsText(c.startBar, c.endBar) << "): +" << c.added << " -"
           << c.removed << " ~" << c.changed;
    if (chordsAdded || chordsRemoved) os << "\nChords: +" << chordsAdded << " -" << chordsRemoved;
    if (keyChanged) os << "\nKey or key changes differ.";
    if (tempoChanged) os << "\nTempo map differs.";
    if (meterChanged) os << "\nMetre map differs.";
    return os.str();
}

TimelineComparison compareTimelines(const Composition& before, const Composition& after, std::string beforeLabel, std::string afterLabel) {
    TimelineComparison r;
    r.beforeLabel = std::move(beforeLabel);
    r.afterLabel = std::move(afterLabel);
    r.beforeFingerprint = tl::songFingerprint(before);
    r.afterFingerprint = tl::songFingerprint(after);
    r.beforeBars = barsOf(before);
    r.afterBars = barsOf(after);
    const int total = std::max(r.beforeBars, r.afterBars);
    const auto cellSpans = spans(after, total);
    auto spanOf = [&](int bar) -> std::size_t {
        for (std::size_t i = 0; i < cellSpans.size(); ++i)
            if (bar >= cellSpans[i].first.first && bar < cellSpans[i].first.second) return i;
        return cellSpans.size();  // beyond: grouped in a trailing span
    };
    std::map<std::pair<std::size_t, std::size_t>, CompareCell> cells;
    auto bump = [&](std::size_t track, int bar, int what) {
        const std::size_t s = spanOf(bar);
        auto& c = cells[{track, s}];
        c.track = track;
        if (s < cellSpans.size()) {
            c.startBar = cellSpans[s].first.first;
            c.endBar = cellSpans[s].first.second;
            c.label = cellSpans[s].second;
        } else {
            c.startBar = total;
            c.endBar = std::max(total, bar + 1);
            c.label = barsText(c.startBar, c.endBar);
        }
        (what == 0 ? c.added : what == 1 ? c.removed : c.changed)++;
    };
    std::map<StableId, const Track*> afterTracks;
    for (const auto& t : after.tracks) afterTracks[t.id] = &t;
    std::set<StableId> seenTracks;
    for (const auto& bt : before.tracks) {
        CompareTrack ct;
        ct.id = bt.id;
        ct.name = bt.name;
        auto f = afterTracks.find(bt.id);
        const std::size_t ti = r.tracks.size();
        if (f == afterTracks.end()) {
            ct.presence = TrackPresence::BeforeOnly;
            ct.removed = static_cast<int>(bt.notes.size());
            r.tracks.push_back(ct);
            for (const auto& n : bt.notes) bump(ti, barOf(before, n.start), 1);
            continue;
        }
        seenTracks.insert(bt.id);
        const Track& at = *f->second;
        ct.propertiesChanged = !sameTrackProps(bt, at);
        if (at.name != bt.name) ct.name = bt.name + " -> " + at.name;
        std::map<StableId, const Note*> an;
        for (const auto& n : at.notes) an[n.id] = &n;
        std::set<StableId> seen;
        r.tracks.push_back(ct);
        for (const auto& n : bt.notes) {
            auto g = an.find(n.id);
            if (g == an.end()) {
                ++r.tracks[ti].removed;
                bump(ti, barOf(before, n.start), 1);
            } else {
                seen.insert(n.id);
                if (*g->second == n) ++r.tracks[ti].unchanged;
                else {
                    ++r.tracks[ti].changed;
                    bump(ti, barOf(after, g->second->start), 2);
                }
            }
        }
        for (const auto& [id, n] : an)
            if (!seen.count(id)) {
                ++r.tracks[ti].added;
                bump(ti, barOf(after, n->start), 0);
            }
    }
    for (const auto& at : after.tracks) {
        if (seenTracks.count(at.id)) continue;
        CompareTrack ct;
        ct.id = at.id;
        ct.name = at.name;
        ct.presence = TrackPresence::AfterOnly;
        ct.added = static_cast<int>(at.notes.size());
        const std::size_t ti = r.tracks.size();
        r.tracks.push_back(ct);
        for (const auto& n : at.notes) bump(ti, barOf(after, n.start), 0);
    }
    for (auto& [k, c] : cells) r.cells.push_back(c);
    // sections by label
    std::map<std::string, const Section*> bs, as;
    for (const auto& s : before.sections) bs[s.label] = &s;
    for (const auto& s : after.sections) as[s.label] = &s;
    for (const auto& [l, s] : bs) {
        auto f = as.find(l);
        if (f == as.end()) {
            r.sections.push_back({l, "removed (was " + barsText(s->startBar, s->startBar + s->bars) + ")"});
            continue;
        }
        const Section* a = f->second;
        if (a->startBar != s->startBar && a->bars == s->bars)
            r.sections.push_back({l, "moved " + barsText(s->startBar, s->startBar + s->bars) + " -> " + barsText(a->startBar, a->startBar + a->bars)});
        else if (a->bars != s->bars || a->startBar != s->startBar)
            r.sections.push_back({l, "resized " + barsText(s->startBar, s->startBar + s->bars) + " -> " + barsText(a->startBar, a->startBar + a->bars)});
        if (a->energy != s->energy) r.sections.push_back({l, "energy " + fixed2(s->energy) + " -> " + fixed2(a->energy)});
        if (a->type != s->type) r.sections.push_back({l, "type " + s->type + " -> " + a->type});
        if (a->locked != s->locked) r.sections.push_back({l, a->locked ? "locked" : "unlocked"});
    }
    for (const auto& [l, a] : as)
        if (!bs.count(l)) r.sections.push_back({l, "added (" + barsText(a->startBar, a->startBar + a->bars) + ")"});
    std::multiset<std::string> bc, ac;
    auto ck = [](const ChordEvent& c) {
        return std::to_string(c.start) + "/" + std::to_string(c.duration) + "/" + c.symbol + "/" + c.roman + "/" + std::to_string(c.root) + "/" +
               std::to_string(c.bass);
    };
    for (const auto& c : before.chords) bc.insert(ck(c));
    for (const auto& c : after.chords) ac.insert(ck(c));
    {
        std::multiset<std::string> onlyA, onlyB;
        std::set_difference(ac.begin(), ac.end(), bc.begin(), bc.end(), std::inserter(onlyA, onlyA.begin()));
        std::set_difference(bc.begin(), bc.end(), ac.begin(), ac.end(), std::inserter(onlyB, onlyB.begin()));
        r.chordsAdded = static_cast<int>(onlyA.size());
        r.chordsRemoved = static_cast<int>(onlyB.size());
    }
    r.keyChanged = !(before.key == after.key) || !(before.keyChanges == after.keyChanges);
    auto tempos = [](const Composition& c) {
        std::vector<std::pair<Tick, std::uint32_t>> v;
        for (const auto& t : c.timeMap.tempos()) v.push_back({t.tick, t.microsPerQuarter});
        return v;
    };
    auto meters = [](const Composition& c) {
        std::vector<std::tuple<int, int, int>> v;
        for (const auto& m : c.timeMap.meters()) v.push_back({m.bar, m.numerator, m.denominator});
        return v;
    };
    r.tempoChanged = tempos(before) != tempos(after);
    r.meterChanged = meters(before) != meters(after);
    return r;
}

Result<VersionRef> readVersion(ws::WorkspaceService& service, std::string_view ref) {
    const bool isRevision = ref.rfind("rev_", 0) == 0;
    auto snap = isRevision ? service.snapshotAt(ref) : service.snapshot(ref);
    if (!snap.ok()) return snap.error();
    VersionRef v;
    v.ref = std::string(ref);
    v.token = snap->token.str();
    v.label = (isRevision ? std::string("version ") + std::string(ref) : snap->branch.name) + " @ " + v.token;
    v.score = std::move(snap->envelope.score);
    return v;
}

Result<TimelineComparison> compareVersions(ws::WorkspaceService& service, std::string_view beforeRef, std::string_view afterRef) {
    auto a = readVersion(service, beforeRef);
    if (!a.ok()) return a.error();
    auto b = readVersion(service, afterRef);
    if (!b.ok()) return b.error();
    return compareTimelines(a->score, b->score, a->label, b->label);
}

}  // namespace mg::arrange
