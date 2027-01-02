// MG-3782: song content rule and declared vs estimated key rows (see the header).
#include "midigenesis/shell/song_content.h"

#include <algorithm>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/key_phrase.h"

namespace mg::shell {

bool songHasContent(const Composition& song) {
    if (!song.chords.empty()) return true;
    return std::any_of(song.tracks.begin(), song.tracks.end(), [](const Track& t) { return !t.notes.empty(); });
}

bool sectionHasContent(const Composition& song, int sectionIndex) {
    if (sectionIndex < 0 || sectionIndex >= static_cast<int>(song.sections.size())) return songHasContent(song);
    const Section& s = song.sections[static_cast<std::size_t>(sectionIndex)];
    const Tick from = song.timeMap.barToTick(s.startBar), to = song.timeMap.barToTick(s.startBar + s.bars);
    const auto inside = [&](const auto& event) { return event.start >= from && event.start < to; };
    return std::any_of(song.chords.begin(), song.chords.end(), inside) ||
           std::any_of(song.tracks.begin(), song.tracks.end(),
                       [&](const Track& t) { return std::any_of(t.notes.begin(), t.notes.end(), inside); });
}

bool minorScale(const std::string& scale) {
    return scale.find("minor") != std::string::npos || scale == "aeolian" || scale == "dorian" || scale == "phrygian" ||
           scale == "locrian";
}

namespace {

KeySignature declaredAt(const Composition& song, int bar) {
    KeySignature k = song.key;
    int best = -1;
    for (const auto& kc : song.keyChanges)
        if (kc.bar <= bar && kc.bar >= best) {
            best = kc.bar;
            k = kc.key;
        }
    return k;
}

KeyRow rowFor(const Composition& song, std::string span, bool section, int startBar, int bars) {
    KeyRow r;
    r.span = std::move(span);
    r.section = section;
    r.startBar = startBar;
    r.bars = bars;
    r.declared = declaredAt(song, startBar);
    // Only the span's pitched notes: the notes-only estimate never reads chords or the declared key.
    const Composition cut = analysis::notesInBars(song, startBar, bars);
    analysis::KeyOptions o;
    o.mode = analysis::KeyMode::NotesOnly;
    auto est = analysis::estimateKeyWith(cut, o);
    if (est.ok() && est.value().defined && est.value().key) {
        r.estimated = *est.value().key;
        r.tiedKeys = est.value().tiedKeys;
        r.mismatch = std::none_of(r.tiedKeys.begin(), r.tiedKeys.end(), [&](const KeySignature& k) {
            return k.tonic == r.declared.tonic && minorScale(k.scale) == minorScale(r.declared.scale);
        });
    } else {
        r.reason = est.ok() && !est.value().reason.empty() ? est.value().reason : std::string("empty");
    }
    return r;
}

}  // namespace

std::vector<KeyRow> keyRows(const Composition& song) {
    std::vector<KeyRow> rows;
    rows.push_back(rowFor(song, "Song", false, 0, 0));
    for (const auto& s : song.sections) rows.push_back(rowFor(song, s.label, true, s.startBar, s.bars));
    return rows;
}

std::string keyRowText(const KeyRow& row) {
    std::string s = row.section ? "Section " + row.span + " (bars " + std::to_string(row.startBar + 1) + "-" +
                                      std::to_string(row.startBar + std::max(row.bars, 1)) + ")"
                                : row.span;
    s += ": declared " + analysis::adherenceKeyText(row.declared) + ", estimated ";
    if (!row.estimated)
        return s + (row.reason == "flat_distribution" ? "undefined (flat pitch-class distribution)" : "undefined (no pitched note)");
    s += analysis::keyChoiceText(row.tiedKeys);
    if (row.mismatch) s += " - MISMATCH";
    return s;
}

}  // namespace mg::shell
