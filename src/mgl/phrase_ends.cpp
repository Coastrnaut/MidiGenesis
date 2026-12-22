// MG-1966: see include/midigenesis/mgl/phrase_ends.h.
#include "midigenesis/mgl/phrase_ends.h"

#include <algorithm>
#include <map>
#include <numeric>
#include <optional>

#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/motif.h"

namespace mg::mgl {

namespace {

const TrackStmt* trackStmt(const Document& doc, const std::string& name) {
    for (const auto& t : doc.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

const Track* songTrack(const Composition& song, const std::string& name) {
    for (const auto& t : song.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

// The PHRASE a track plays in a section, if any: the section override's THEME first, then the track's own THEME.
std::optional<std::string> phraseIn(const TrackStmt& t, const std::string& section, const MotifResolution& motifs) {
    std::optional<std::string> material;
    bool plays = t.sections.empty() || std::find(t.sections.begin(), t.sections.end(), section) != t.sections.end();
    for (const auto& o : t.overrides) {
        if (o.section != section) continue;
        if (o.mute) return std::nullopt;
        if (o.theme) {
            material = o.theme;
            plays = true;
        }
    }
    if (!material && plays) material = t.theme;
    if (!material || !plays || !motifs.phrases.count(*material)) return std::nullopt;
    return material;
}

Tick phraseTicks(const ResolvedPhrase& p, int ppq) {
    Rational whole(0, 1);
    for (const auto& n : p.notes) whole = whole + n.length;
    if (whole.num <= 0 || whole.den <= 0) return 0;
    return static_cast<Tick>(whole.num * 4 * ppq / whole.den);
}

std::string beatText(Tick inBar, Tick beat) {
    const Tick g = std::gcd(inBar, beat);
    const Tick n = inBar / g + beat / g, d = beat / g;  // beat from 1
    return d == 1 ? std::to_string(n) : std::to_string(n) + "/" + std::to_string(d);
}

PhraseFlag longNote(const Composition& song, const std::string& trackName, Tick at) {
    const Track* t = songTrack(song, trackName);
    if (!t) return {false, "no note"};
    const Note* last = nullptr;
    const Note* next = nullptr;
    for (const auto& n : t->notes) {
        if (n.start < at && (!last || n.start > last->start || (n.start == last->start && n.duration > last->duration))) last = &n;
        if (n.start >= at && (!next || n.start < next->start || (n.start == next->start && n.duration < next->duration))) next = &n;
    }
    if (!last) return {false, "no note"};
    const int bar = song.timeMap.tickToBar(last->start).bar;
    const double beats = static_cast<double>(last->duration) / static_cast<double>(song.timeMap.ticksPerBeat(bar));
    std::string len = std::to_string(beats);
    len.erase(len.find_last_not_of('0') + 1);
    if (!len.empty() && len.back() == '.') len.pop_back();
    if (beats < kPhraseLongNoteBeats) return {false, "last note " + len + " beats, under 1.25"};
    if (next && next->duration >= last->duration) return {false, "last note " + len + " beats, the next note is not shorter"};
    return {true, "last note " + len + " beats" + (next ? ", the next note is shorter" : ", no next note")};
}

PhraseFlag arrival(const Composition& song, Tick at) {
    const int tonic = song.key.tonic % 12, dominant = (tonic + 7) % 12;
    const ChordEvent* now = nullptr;  // the chord sounding at the boundary
    for (const auto& c : song.chords)
        if (c.start <= at && at < c.start + c.duration) now = &c;
    const Tick until = now ? now->start : at;
    const ChordEvent* before = nullptr;  // the last chord that starts before it
    for (const auto& c : song.chords)
        if (c.start < until && (!before || c.start > before->start)) before = &c;
    if (!now) {
        // At the end of the song nothing sounds at the boundary: the last chord before it is the arrival.
        if (before && before->root == tonic) return {true, "tonic chord " + before->symbol + " at the end"};
        return {false, "no chord at the boundary"};
    }
    if (now->root != tonic) return {false, "chord " + now->symbol + " is not the tonic"};
    if (before && before->root == dominant) return {true, "V-I: " + before->symbol + " to " + now->symbol};
    return {true, "tonic chord " + now->symbol};
}

}  // namespace

std::vector<PhraseEnd> phraseEnds(const Document& doc, const Composition& song) {
    std::vector<PhraseEnd> out;
    const MotifResolution motifs = resolveMotifs(doc);
    const int ppq = song.timeMap.ppq();
    std::vector<std::string> names;
    for (const auto& t : doc.tracks) names.push_back(t.name);
    for (const auto& s : song.sections) {
        const Tick from = song.timeMap.barToTick(s.startBar);
        const Tick to = song.timeMap.barToTick(s.startBar + s.bars);
        bool anyPhrase = false;
        std::vector<PhraseEnd> sectionEnds;
        for (const auto& name : names) {
            const TrackStmt* t = trackStmt(doc, name);
            if (!t) continue;
            const auto phrase = phraseIn(*t, s.label, motifs);
            if (!phrase) continue;
            const Tick period = phraseTicks(motifs.phrases.at(*phrase), ppq);
            if (period <= 0) continue;
            anyPhrase = true;
            for (Tick end = from + period; end <= to; end += period) {
                PhraseEnd e;
                e.section = s.label;
                e.track = name;
                e.phrase = *phrase;
                e.tick = end;
                out.push_back(e);
            }
        }
        if (anyPhrase) continue;
        for (const auto& name : names) {
            const TrackStmt* t = trackStmt(doc, name);
            if (!t || !songTrack(song, name)) continue;
            bool plays = t->sections.empty() || std::find(t->sections.begin(), t->sections.end(), s.label) != t->sections.end();
            for (const auto& o : t->overrides)
                if (o.section == s.label && o.mute) plays = false;
            if (!plays) continue;
            PhraseEnd e;
            e.section = s.label;
            e.track = name;
            e.tick = to;
            out.push_back(e);
        }
    }
    for (auto& e : out) {
        const BarPosition at = song.timeMap.tickToBar(e.tick);  // the boundary: where the next phrase or section starts
        e.bar = at.bar + 1;
        e.beat = beatText(at.tickInBar, song.timeMap.ticksPerBeat(at.bar));
        e.longNote = longNote(song, e.track, e.tick);
        e.arrival = arrival(song, e.tick);
    }
    std::stable_sort(out.begin(), out.end(), [](const PhraseEnd& a, const PhraseEnd& b) {
        if (a.tick != b.tick) return a.tick < b.tick;
        return a.track < b.track;
    });
    return out;
}

std::string phraseEndsText(const std::vector<PhraseEnd>& ends) {
    std::string out;
    for (const auto& e : ends)
        out += e.section + " bar " + std::to_string(e.bar) + " beat " + e.beat + " " + e.track + ": long_note " + (e.longNote.value ? "yes" : "no") +
               " (" + e.longNote.reason + "); arrival " + (e.arrival.value ? "yes" : "no") + " (" + e.arrival.reason + ")\n";
    return out;
}

Json phraseEndsJson(const std::vector<PhraseEnd>& ends) {
    Json out = Json::object();
    out["schema"] = Json(kPhraseEndsSchema);
    Json list = Json::array();
    for (const auto& e : ends) {
        Json o = Json::object();
        o["section"] = Json(e.section);
        o["bar"] = Json(e.bar);
        o["beat"] = Json(e.beat);
        o["track"] = Json(e.track);
        o["phrase"] = Json(e.phrase);
        Json ln = Json::object();
        ln["value"] = Json(e.longNote.value);
        ln["reason"] = Json(e.longNote.reason);
        o["long_note"] = std::move(ln);
        Json ar = Json::object();
        ar["value"] = Json(e.arrival.value);
        ar["reason"] = Json(e.arrival.reason);
        o["arrival"] = std::move(ar);
        list.push(std::move(o));
    }
    out["ends"] = std::move(list);
    Json sources = Json::array();
    sources.push(Json("Lerdahl, F. and Jackendoff, R. (1983) A Generative Theory of Tonal Music, GPR 2b and 3d (phrase-final lengthening)"));
    sources.push(Json("Caplin, W. E. (1998) Classical Form (cadential arrival)"));
    sources.push(Json("the 1.25-beat threshold is the ledger's value; no corpus fit is claimed"));
    out["sources"] = std::move(sources);
    return out;
}

}  // namespace mg::mgl
