// MG-1385 section values. See section_trajectory.h.
#include "midigenesis/analysis/section_trajectory.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "midigenesis/analysis/calibration.h"

namespace mg::analysis {

Composition sectionCut(const Composition& song, const Section& section) {
    const int firstBar = section.startBar, endBar = section.startBar + section.bars;
    const Tick begin = song.timeMap.barToTick(firstBar), end = song.timeMap.barToTick(endBar);
    Composition cut = song;

    // Tempo and time signature in force at the start, then the changes inside the section.
    cut.timeMap = TimeMap(song.timeMap.ppq());
    cut.timeMap.setTempoMicros(0, song.timeMap.microsAt(begin));
    for (const auto& t : song.timeMap.tempos())
        if (t.tick > begin && t.tick < end) cut.timeMap.setTempoMicros(t.tick - begin, t.microsPerQuarter);
    const MeterChange meter = song.timeMap.meterAtBar(firstBar);
    cut.timeMap.setMeter(0, meter.numerator, meter.denominator);
    for (const auto& m : song.timeMap.meters())
        if (m.bar > firstBar && m.bar < endBar) cut.timeMap.setMeter(m.bar - firstBar, m.numerator, m.denominator);

    cut.keyChanges.clear();
    for (KeyChange k : song.keyChanges) {
        if (k.bar <= firstBar) {
            cut.key = k.key;
        } else if (k.bar < endBar) {
            k.bar -= firstBar;
            cut.keyChanges.push_back(k);
        }
    }

    Section own = section;
    own.startBar = 0;
    cut.sections = {own};

    cut.chords.clear();
    for (ChordEvent c : song.chords) {  // a chord that sounds into the section counts from its start
        const Tick from = std::max(c.start, begin), to = std::min(c.start + c.duration, end);
        if (to <= from) continue;
        c.start = from - begin;
        c.duration = to - from;
        cut.chords.push_back(std::move(c));
    }

    for (auto& track : cut.tracks) {
        std::vector<Note> notes;
        for (Note n : track.notes) {
            if (n.start < begin || n.start >= end) continue;
            n.duration = std::min(n.duration, end - n.start);
            n.start -= begin;
            notes.push_back(std::move(n));
        }
        track.notes = std::move(notes);
        std::vector<ControlEvent> controls;
        for (ControlEvent e : track.controls) {
            if (e.tick < begin || e.tick >= end) continue;
            e.tick -= begin;
            controls.push_back(std::move(e));
        }
        track.controls = std::move(controls);
    }
    return cut;
}

std::map<std::string, SectionValue> measureSection(const Composition& song, const Section& section) {
    std::map<std::string, SectionValue> out;
    const Composition cut = sectionCut(song, section);
    const bool silent = std::all_of(cut.tracks.begin(), cut.tracks.end(), [](const Track& t) { return t.notes.empty(); });
    for (const auto& m : computeSymbolicMetrics(cut)) {
        SectionValue v;
        if (silent) {
            v.reason = kNoNotesInSection;
        } else if (m.unknown || !std::isfinite(m.value) || !std::isfinite(m.raw)) {
            v.reason = m.explanation.empty() ? "this metric can't be measured here" : m.explanation;
        } else {
            v.measured = true;
            v.raw = m.raw;
            v.value = m.value;
            v.confidence = m.confidence;
        }
        out.emplace(m.id, std::move(v));
    }
    return out;
}

}  // namespace mg::analysis
