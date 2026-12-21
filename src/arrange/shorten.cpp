// MG-3778 shorten preview (see include/midigenesis/arrange/shorten.h). Qt-free.
#include "midigenesis/arrange/shorten.h"

#include <algorithm>

#include "midigenesis/arrange/section_edit.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::arrange {

namespace {
std::string spanText(const BarSpan& s) {
    return s.first == s.last ? "bar " + std::to_string(s.first) : "bars " + std::to_string(s.first) + "-" + std::to_string(s.last);
}
std::string rangeText(const BarSpan& s) {
    return s.first == s.last ? std::to_string(s.first) : std::to_string(s.first) + "-" + std::to_string(s.last);
}
Error err(const char* code, std::string msg) { return Error{code, std::move(msg)}; }
}  // namespace

int songLengthBars(const Composition& song) {
    int bars = 1;
    for (const auto& s : song.sections) bars = std::max(bars, s.startBar + s.bars);
    Tick end = 0;
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes) end = std::max(end, n.end());
    if (end > 0) bars = std::max(bars, song.timeMap.tickToBar(end - 1).bar + 1);
    return bars;
}

std::optional<std::size_t> defaultPeak(const Composition& song) {
    if (song.sections.empty()) return std::nullopt;
    std::size_t best = 0;
    for (std::size_t i = 1; i < song.sections.size(); ++i)
        if (song.sections[i].energy > song.sections[best].energy) best = i;
    return best;
}

std::string ShortenPreview::label() const { return "Shorten to " + std::to_string(barsAfter) + " bars"; }

std::string ShortenPreview::text() const {
    std::string s = "Shorten from " + std::to_string(barsBefore) + " to " + std::to_string(barsAfter) + " bars (peak: " + peakText + ").\n";
    s += "Removed bars: ";
    for (std::size_t i = 0; i < removedBars.size(); ++i) s += (i ? ", " : "") + rangeText(removedBars[i]);
    s += ".\nRemoved sections: ";
    for (std::size_t i = 0; i < removedSections.size(); ++i)
        s += (i ? ", " : "") + removedSections[i].label + " (" + spanText(removedSections[i].bars) + ")";
    s += ".\nNotes removed: ";
    if (trackLosses.empty()) s += "none";
    for (std::size_t i = 0; i < trackLosses.size(); ++i)
        s += (i ? ", " : "") + trackLosses[i].name + " (" + trackLosses[i].role + "): " + std::to_string(trackLosses[i].notes);
    s += ".\n";
    return s;
}

Result<ShortenPreview> previewShorten(const Composition& song, const ShortenRequest& r) {
    if (song.sections.empty()) return err("shorten.no_sections", "The song has no sections to remove.");
    if (r.targetBars < 1) return err("shorten.bad_target", "The target length must be at least 1 bar.");
    const std::optional<std::size_t> peak = r.peak ? r.peak : defaultPeak(song);
    if (!peak || *peak >= song.sections.size())
        return err("shorten.bad_peak", "The chosen peak section does not exist.");
    const int before = songLengthBars(song);
    if (r.targetBars >= before)
        return err("shorten.already_short", "The song is " + std::to_string(before) + " bars long, not longer than " + std::to_string(r.targetBars) + ".");

    // Candidates by original start; repeats of an earlier label first (latest first), then the rest (latest first).
    std::vector<std::size_t> order(song.sections.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return song.sections[a].startBar < song.sections[b].startBar; });
    // A locked section may not move (section.locked), so only sections after the last locked one can go.
    int lastLocked = -1;
    for (const auto& s : song.sections)
        if (s.locked) lastLocked = std::max(lastLocked, s.startBar);
    std::vector<std::size_t> repeats, others;
    for (std::size_t k = 0; k < order.size(); ++k) {
        const std::size_t i = order[k];
        if (i == *peak || song.sections[i].locked || song.sections[i].startBar < lastLocked) continue;
        bool repeat = false;
        for (std::size_t j = 0; j < k; ++j) repeat = repeat || song.sections[order[j]].label == song.sections[i].label;
        (repeat ? repeats : others).push_back(i);
    }
    std::reverse(repeats.begin(), repeats.end());
    std::reverse(others.begin(), others.end());
    std::vector<std::size_t> candidates = repeats;
    candidates.insert(candidates.end(), others.begin(), others.end());
    int removable = 0;
    for (std::size_t i : candidates) removable += song.sections[i].bars;
    if (before - removable > r.targetBars)
        return err("shorten.cannot_reach", "Keeping the peak, the song can be at most shortened to " + std::to_string(before - removable) +
                                           " bars; choose another peak or a longer target.");

    ShortenPreview p;
    p.baseFingerprint = tl::songFingerprint(song);
    p.peak = *peak;
    const Section& pk = song.sections[*peak];
    p.peakText = pk.label + ", " + spanText({pk.startBar + 1, pk.startBar + pk.bars});
    p.barsBefore = before;
    Composition work = song;
    std::vector<std::size_t> removed;
    for (std::size_t i : candidates) {
        if (songLengthBars(work) <= r.targetBars) break;
        const Section& s = song.sections[i];
        int shift = 0;
        for (std::size_t j : removed)
            if (song.sections[j].startBar < s.startBar) shift += song.sections[j].bars;
        const int now = s.startBar - shift;
        std::size_t at = work.sections.size();
        for (std::size_t k = 0; k < work.sections.size(); ++k)
            if (work.sections[k].startBar == now && work.sections[k].label == s.label) at = k;
        if (at == work.sections.size()) return err("shorten.cannot_reach", "Section '" + s.label + "' could not be found after earlier removals.");
        SectionEditRequest del;
        del.op = SectionOp::Delete;
        del.section = at;
        auto pv = previewSectionEdit(work, del);
        if (!pv.ok()) return pv.error();
        work = std::move(pv).take().result;
        removed.push_back(i);
    }
    // The list, in the original song's bars.
    std::vector<BarSpan> spans;
    std::sort(removed.begin(), removed.end(), [&](std::size_t a, std::size_t b) { return song.sections[a].startBar < song.sections[b].startBar; });
    for (std::size_t i : removed) {
        const Section& s = song.sections[i];
        const BarSpan b{s.startBar + 1, s.startBar + s.bars};
        p.removedSections.push_back({s.label, b});
        if (!spans.empty() && spans.back().last + 1 >= b.first) spans.back().last = std::max(spans.back().last, b.last);
        else spans.push_back(b);
    }
    p.removedBars = spans;
    for (const auto& t : song.tracks) {
        int lost = 0;
        for (const auto& n : t.notes) {
            const int bar = song.timeMap.tickToBar(n.start).bar + 1;
            for (const auto& b : spans) lost += (bar >= b.first && bar <= b.last) ? 1 : 0;
        }
        if (lost > 0) p.trackLosses.push_back({t.id, t.name, roleName(t.role), lost});
    }
    p.barsAfter = songLengthBars(work);
    p.result = std::move(work);
    return p;
}

Status commitShorten(Composition& song, const ShortenRequest& r, const std::string& expectedFingerprint) {
    if (tl::songFingerprint(song) != expectedFingerprint)
        return Status::fail("shorten.stale_preview", "The song changed after the preview; preview the shortening again.");
    auto p = previewShorten(song, r);
    if (!p.ok()) return p.error();
    song = std::move(p).take().result;
    return okStatus();
}

}  // namespace mg::arrange
