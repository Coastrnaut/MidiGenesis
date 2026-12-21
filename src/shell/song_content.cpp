// MG-3782: song content rule and declared vs estimated key rows (see the header).
#include "midigenesis/shell/song_content.h"

#include <algorithm>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/key_estimate.h"

namespace mg::shell {

bool songHasContent(const Composition& song) {
    if (!song.chords.empty()) return true;
    return std::any_of(song.tracks.begin(), song.tracks.end(), [](const Track& t) { return !t.notes.empty(); });
}

bool minorScale(const std::string& scale) {
    return scale.find("minor") != std::string::npos || scale == "aeolian" || scale == "dorian" || scale == "phrygian" ||
           scale == "locrian";
}

namespace {

bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != 9; }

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
    const Tick a = song.timeMap.barToTick(startBar);
    const bool toEnd = bars <= 0;
    const Tick b = toEnd ? a : song.timeMap.barToTick(startBar + bars);
    Composition cut;  // only the span's pitched notes: the notes-only estimate never reads chords or the declared key
    cut.timeMap = song.timeMap;
    for (const auto& t : song.tracks) {
        if (!pitched(t)) continue;
        Track c;
        c.role = t.role;
        c.channel = t.channel;
        for (const auto& n : t.notes)
            if (n.start >= a && (toEnd || n.start < b)) c.notes.push_back(n);
        if (!c.notes.empty()) cut.tracks.push_back(std::move(c));
    }
    analysis::KeyOptions o;
    o.mode = analysis::KeyMode::NotesOnly;
    auto est = analysis::estimateKeyWith(cut, o);
    if (est.ok() && est.value().defined && est.value().key) {
        r.estimated = *est.value().key;
        r.mismatch = r.estimated->tonic != r.declared.tonic || minorScale(r.estimated->scale) != minorScale(r.declared.scale);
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
    s += analysis::adherenceKeyText(*row.estimated);
    if (row.mismatch) s += " - MISMATCH";
    return s;
}

}  // namespace mg::shell
