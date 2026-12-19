// MG-1985: section-end cadences read in the key in force. See midigenesis/analysis/section_cadence.h.
#include "midigenesis/analysis/section_cadence.h"

#include <algorithm>
#include <optional>
#include <string>

#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/theory/checkers_harmony.h"

namespace mg::analysis {

namespace {

int pcOf(int p) { return ((p % 12) + 12) % 12; }

bool isPitched(const Track& t) {
    return t.channel != 9 && t.role != TrackRole::Drums && t.role != TrackRole::Percussion;
}

// 0 = major, 1 = minor, -1 = neither.
int modeOf(const KeySignature& k) {
    if (k.scale == "major" || k.scale == "ionian") return 0;
    if (k.scale == "minor" || k.scale == "natural_minor" || k.scale == "harmonic_minor" || k.scale == "melodic_minor" ||
        k.scale == "aeolian")
        return 1;
    return -1;
}

// Lowest (or highest) pitch of a pitched track sounding at tick t; -1 when none.
int pitchAt(const Composition& c, Tick t, bool lowest) {
    int best = -1;
    for (const auto& tr : c.tracks) {
        if (!isPitched(tr)) continue;
        for (const auto& n : tr.notes) {
            if (n.duration <= 0 || n.start > t || n.end() <= t) continue;
            if (best < 0 || (lowest ? n.pitch < best : n.pitch > best)) best = n.pitch;
        }
    }
    return best;
}

struct Window {
    Tick start = 0, end = 0;
    bool empty = true;     // nothing sounds
    bool labelled = false; // root and quality known
    int root = -1;
    std::string quality;
};

Window readWindow(const Composition& c, Tick a, Tick b, const KeySignature& key) {
    Window w;
    w.start = a;
    w.end = b;
    const theory::SpanLabel l = theory::labelSpan(c, a, b, key);
    w.empty = l.reason == "empty";
    if (l.root >= 0 && !l.quality.empty()) {
        w.labelled = true;
        w.root = l.root;
        w.quality = l.quality;
    }
    return w;
}

SectionCadenceHarmony harmonyOf(const Composition& c, const Window& w) {
    SectionCadenceHarmony h;
    h.root = w.root;
    h.quality = w.quality;
    h.start = w.start;
    h.bass = pitchAt(c, w.start, true);
    h.rootPosition = h.bass >= 0 && pcOf(h.bass) == pcOf(h.root);
    return h;
}

std::string classify(const KeySignature& key, const SectionCadenceHarmony& pen, const SectionCadenceHarmony& fin, int top) {
    const bool minor = modeOf(key) == 1;
    const int t = pcOf(key.tonic);
    const int po = pcOf(pen.root - t), fo = pcOf(fin.root - t);
    const std::string tonicQ = minor ? "min" : "maj";
    const bool finTonic = fo == 0 && fin.quality == tonicQ;
    const bool penDom = po == 7 && (pen.quality == "maj" || pen.quality == "dom7");
    const bool penLt = po == 11 && (pen.quality == "dim" || pen.quality == "dim7" || pen.quality == "hdim7");
    if (finTonic && (penDom || penLt)) {
        const bool perfect = penDom && pen.rootPosition && fin.rootPosition && top >= 0 && pcOf(top) == t;
        return perfect ? "PAC" : "IAC";
    }
    if (penDom && ((!minor && fo == 9 && fin.quality == "min") || (minor && fo == 8 && fin.quality == "maj"))) return "DC";
    if (po == 5 && pen.quality == tonicQ && finTonic) return "PC";
    if (fo == 7 && fin.quality == "maj" && fin.rootPosition) return "HC";
    return "none";
}

struct KeyAt {
    KeySignature key;
    bool known = false;
    std::string source;
};

KeyAt keyInForce(const Composition& c, int bar, const std::optional<KeySignature>& estimate) {
    KeyAt k;
    if (c.keyDeclared) {
        k.key = c.key;
        k.known = true;
        k.source = "declared";
    } else if (estimate) {
        k.key = *estimate;
        k.known = true;
        k.source = "estimated";
    }
    int best = -1;
    for (const auto& kc : c.keyChanges) {
        if (kc.bar <= bar && kc.bar >= best) {
            best = kc.bar;
            k.key = kc.key;
            k.known = true;
            k.source = "key_change";
        }
    }
    return k;
}

SectionCadence readSection(const Composition& c, const Section& s, int index, const KeyAt& k) {
    SectionCadence out;
    out.index = index;
    out.label = s.label;
    out.firstBar = s.startBar;
    out.lastBar = s.startBar + s.bars - 1;
    out.key = k.key;
    out.keyKnown = k.known;
    out.keySource = k.source;
    out.subtype = "unknown";
    if (!k.known || modeOf(k.key) < 0) {
        out.reason = "no_key";
        return out;
    }
    // Beat windows of the section, in order.
    std::vector<std::pair<Tick, Tick>> beats;
    for (int b = s.startBar; b < s.startBar + s.bars; ++b) {
        const Tick bs = c.timeMap.barToTick(b), bl = c.timeMap.ticksPerBar(b), pb = c.timeMap.ticksPerBeat(b);
        if (bl <= 0 || pb <= 0) break;
        for (Tick t = bs; t < bs + bl; t += pb) beats.emplace_back(t, std::min(t + pb, bs + bl));
    }
    if (beats.empty()) {
        out.reason = "silent";
        return out;
    }
    const Window fin = readWindow(c, beats.back().first, beats.back().second, k.key);
    if (!fin.labelled) {
        out.reason = fin.empty ? "silent" : "unlabelled";
        return out;
    }
    out.finalChord = harmonyOf(c, fin);
    out.top = pitchAt(c, fin.start, false);
    for (std::size_t i = beats.size() - 1; i-- > 0;) {
        const Window w = readWindow(c, beats[i].first, beats[i].second, k.key);
        if (w.empty) continue;
        if (!w.labelled) {
            out.reason = "unlabelled";
            return out;
        }
        if (w.root == fin.root && w.quality == fin.quality) continue;
        out.penultimate = harmonyOf(c, w);
        break;
    }
    if (!out.penultimate) {
        out.reason = "no_change";
        return out;
    }
    out.subtype = classify(k.key, *out.penultimate, *out.finalChord, out.top);
    return out;
}

SectionCadenceReport readAll(const Composition& c, const std::optional<KeySignature>& fixed) {
    SectionCadenceReport r;
    std::optional<KeySignature> estimate;
    if (!fixed && !c.keyDeclared) {
        KeyOptions o;
        o.mode = KeyMode::NotesOnly;
        if (auto e = estimateKeyWith(c, o); e.ok() && e->key) estimate = *e->key;
    }
    int index = 0;
    for (const auto& s : c.sections) {
        if (s.bars <= 0) continue;
        KeyAt k;
        if (fixed) {
            k.key = *fixed;
            k.known = true;
            k.source = "declared";
        } else {
            k = keyInForce(c, s.startBar + s.bars - 1, estimate);
        }
        r.sections.push_back(readSection(c, s, index++, k));
    }
    return r;
}

Json harmonyJson(const std::optional<SectionCadenceHarmony>& h) {
    if (!h) return Json();
    return Json(JsonObject{{"bass", Json(h->bass)},
                           {"quality", Json(h->quality)},
                           {"root", Json(h->root)},
                           {"root_position", Json(h->rootPosition)},
                           {"start", Json(h->start)}});
}

}  // namespace

std::string sectionCadenceKeyName(const KeySignature& k) {
    static const char* names[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    const int m = modeOf(k);
    return std::string(names[pcOf(k.tonic)]) + " " + (m == 0 ? "major" : m == 1 ? "minor" : k.scale);
}

SectionCadenceReport sectionCadences(const Composition& c) { return readAll(c, std::nullopt); }

SectionCadenceReport sectionCadencesInKey(const Composition& c, const KeySignature& key) { return readAll(c, key); }

namespace {

// MG-2035: the notes-only key of the notes starting inside [first bar, first bar + bars), when defined and untied.
std::optional<KeySignature> localKeyOf(const Composition& c, const Section& s) {
    const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
    Composition part = c;
    part.keyDeclared = false;
    part.keyChanges.clear();
    part.chords.clear();
    for (auto& t : part.tracks)
        t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start < a || n.start >= b; }), t.notes.end());
    KeyOptions o;
    o.mode = KeyMode::NotesOnly;
    const auto e = estimateKeyWith(part, o);
    if (!e.ok() || !e->defined || e->tied || !e->key) return std::nullopt;
    return *e->key;
}

}  // namespace

SectionCadenceReport sectionCadencesLocalKey(const Composition& c) {
    SectionCadenceReport r;
    std::optional<KeySignature> estimate;
    if (!c.keyDeclared) {
        KeyOptions o;
        o.mode = KeyMode::NotesOnly;
        if (auto e = estimateKeyWith(c, o); e.ok() && e->key) estimate = *e->key;
    }
    std::vector<Section> spans;
    for (const auto& s : c.sections)
        if (s.bars > 0) spans.push_back(s);
    if (c.sections.empty()) {
        // No sections: 8-bar windows from bar 0, the last one shorter.
        Tick end = 0;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes) end = std::max(end, n.end());
        if (end > 0) {
            const int lastBar = c.timeMap.tickToBar(end - 1).bar;
            for (int bar = 0, w = 1; bar <= lastBar; bar += 8, ++w) {
                Section s;
                s.label = "window " + std::to_string(w);
                s.startBar = bar;
                s.bars = std::min(8, lastBar + 1 - bar);
                spans.push_back(s);
            }
        }
    }
    int index = 0;
    for (const auto& s : spans) {
        KeyAt k = keyInForce(c, s.startBar + s.bars - 1, estimate);
        if (k.source != "key_change") {
            if (const auto local = localKeyOf(c, s)) {
                k.key = *local;
                k.known = true;
                k.source = "local_estimate";
            }
        }
        r.sections.push_back(readSection(c, s, index++, k));
    }
    return r;
}

bool sectionCadenceCloses(const std::string& subtype) { return subtype == "PAC" || subtype == "IAC" || subtype == "HC"; }

Json sectionCadencesJson(const SectionCadenceReport& r) {
    JsonArray arr;
    for (const auto& s : r.sections) {
        arr.push_back(Json(JsonObject{{"final", harmonyJson(s.finalChord)},
                                      {"first_bar", Json(s.firstBar)},
                                      {"index", Json(s.index)},
                                      {"key", s.keyKnown ? Json(sectionCadenceKeyName(s.key)) : Json()},
                                      {"key_source", s.keySource.empty() ? Json() : Json(s.keySource)},
                                      {"label", Json(s.label)},
                                      {"last_bar", Json(s.lastBar)},
                                      {"penultimate", harmonyJson(s.penultimate)},
                                      {"reason", Json(s.reason)},
                                      {"subtype", Json(s.subtype)},
                                      {"top", Json(s.top)}}));
    }
    return Json(JsonObject{{"schema", Json(kSectionCadenceSchema)}, {"sections", Json(std::move(arr))}});
}

}  // namespace mg::analysis
