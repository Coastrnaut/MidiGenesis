// MG-1524 text notation (see include/midigenesis/export/notation_text.h). Qt-free; no network, no clock.
#include "midigenesis/export/notation_text.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/theory/theory.h"

namespace mg::exporter {

namespace {

using Units = long long;  // sixteenth notes

struct GridNote {
    Units start = 0, end = 0;
    int pitch = 60;
};
struct Voice {
    std::string name;
    bool bass = false;
    std::vector<GridNote> notes;  // sorted, never overlapping
};
struct Bar {
    Units start = 0, length = 0;
    int numerator = 4, denominator = 4;
    bool meterChange = false;
    int bpm = 0;  // > 0: the tempo set at the start of this bar
};
// A piece of a voice inside one bar: a rest (pitch < 0) or a note, tied to the next piece when the note goes on.
struct Piece {
    Units length = 0;
    int pitch = -1;
    bool tie = false;
};

bool isDrum(const Track& t) { return t.channel == 9 || t.role == TrackRole::Drums || t.role == TrackRole::Percussion; }

Units toUnits(Tick t, int ppq) {  // nearest sixteenth, halves up
    return (static_cast<Units>(t) * 8 + ppq) / (2 * static_cast<Units>(ppq));
}

std::string trackName(const Track& t) { return t.name.empty() ? roleName(t.role) : t.name; }

// The key as written: tonic and one of major, minor, dorian, phrygian, lydian, mixolydian, locrian.
struct WrittenKey {
    int tonic = 0;
    std::string mode = "major";
    bool changed = false;
};
WrittenKey writtenKey(const KeySignature& k) {
    WrittenKey w;
    w.tonic = ((k.tonic % 12) + 12) % 12;
    const std::string s = k.scale;
    if (s == "major" || s == "ionian") return w;
    if (s == "minor" || s == "aeolian" || s == "natural_minor") {
        w.mode = "minor";
        return w;
    }
    for (const char* m : {"dorian", "phrygian", "lydian", "mixolydian", "locrian"})
        if (s == m) {
            w.mode = m;
            return w;
        }
    // Another scale: written with the key of its third.
    w.changed = true;
    const auto scale = theory::findScale(s);
    const bool minorThird = scale.ok() && std::find(scale.value().intervals.begin(), scale.value().intervals.end(), 3) != scale.value().intervals.end() &&
                            std::find(scale.value().intervals.begin(), scale.value().intervals.end(), 4) == scale.value().intervals.end();
    w.mode = minorThird || (!scale.ok() && s.find("minor") != std::string::npos) ? "minor" : "major";
    return w;
}

// ---------------- ABC ----------------
std::string abcPitch(int p) {
    static const char* letters[12] = {"=C", "^C", "=D", "^D", "=E", "=F", "^F", "=G", "^G", "=A", "^A", "=B"};
    const int octave = p / 12 - 1;
    std::string n = letters[p % 12];
    if (octave >= 5) {
        n[1] = static_cast<char>(n[1] - 'A' + 'a');
        n += std::string(static_cast<std::size_t>(octave - 5), '\'');
    } else {
        n += std::string(static_cast<std::size_t>(4 - octave), ',');
    }
    return n;
}
std::string abcLength(Units u) { return u == 1 ? std::string() : std::to_string(u); }
std::string abcKey(const WrittenKey& k) {
    static const char* major[12] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    static const char* minor[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "G#", "A", "Bb", "B"};
    if (k.mode == "major") return major[k.tonic];
    if (k.mode == "minor") return std::string(minor[k.tonic]) + "m";
    return std::string(minor[k.tonic]) + " " + k.mode;
}

// ---------------- LilyPond ----------------
std::string lyPitch(int p) {
    static const char* names[12] = {"c", "cis", "d", "dis", "e", "f", "fis", "g", "gis", "a", "ais", "b"};
    const int marks = p / 12 - 1 - 3;  // c' is middle C
    std::string n = names[p % 12];
    n += marks > 0 ? std::string(static_cast<std::size_t>(marks), '\'') : std::string(static_cast<std::size_t>(-marks), ',');
    return n;
}
// A length in sixteenths as LilyPond durations, longest first.
std::vector<std::string> lyDurations(Units u) {
    static const std::pair<Units, const char*> table[] = {{16, "1"}, {12, "2."}, {8, "2"}, {6, "4."}, {4, "4"}, {3, "8."}, {2, "8"}, {1, "16"}};
    std::vector<std::string> out;
    for (const auto& [len, text] : table)
        while (u >= len) {
            out.push_back(text);
            u -= len;
        }
    return out;
}
std::string lyText(const std::string& s) {
    std::string out;
    for (char ch : s) {
        if (ch == '"' || ch == '\\') out += '\\';
        if (ch == '\n' || ch == '\r') ch = ' ';
        out += ch;
    }
    return out;
}

// The pieces of one voice in one bar.
std::vector<Piece> barPieces(const Voice& v, const Bar& b) {
    std::vector<Piece> out;
    Units cursor = b.start;
    const Units end = b.start + b.length;
    for (const auto& n : v.notes) {
        if (n.end <= b.start || n.start >= end) continue;
        const Units s = std::max(n.start, b.start), e = std::min(n.end, end);
        if (s > cursor) out.push_back({s - cursor, -1, false});
        out.push_back({e - s, n.pitch, n.end > end});
        cursor = e;
    }
    if (cursor < end) out.push_back({end - cursor, -1, false});
    return out;
}

}  // namespace

Result<TextNotation> toTextNotation(const Composition& c) {
    using R = Result<TextNotation>;
    TextNotation out;
    const int ppq = c.timeMap.ppq();
    // Voices of every pitched part.
    std::vector<Voice> voices;
    Units songEnd = 0;
    for (const auto& t : c.tracks) {
        if (t.notes.empty()) continue;
        if (isDrum(t)) {
            ++out.drumsLeftOut;
            continue;
        }
        std::vector<GridNote> notes;
        long long pitchSum = 0;
        for (const auto& n : t.notes) {
            GridNote g{toUnits(n.start, ppq), toUnits(n.end(), ppq), n.pitch};
            if (g.end <= g.start) g.end = g.start + 1;
            if (static_cast<Tick>(g.start) * ppq != static_cast<Tick>(n.start) * 4 || static_cast<Tick>(g.end) * ppq != static_cast<Tick>(n.end()) * 4) ++out.movedToGrid;
            notes.push_back(g);
            pitchSum += n.pitch;
            songEnd = std::max(songEnd, g.end);
        }
        std::sort(notes.begin(), notes.end(), [](const GridNote& a, const GridNote& b) {
            if (a.start != b.start) return a.start < b.start;
            return a.pitch != b.pitch ? a.pitch > b.pitch : a.end < b.end;
        });
        const bool bass = pitchSum < 60LL * static_cast<long long>(notes.size());
        std::vector<Voice> mine;
        for (const auto& n : notes) {
            auto it = std::find_if(mine.begin(), mine.end(), [&](const Voice& v) { return v.notes.back().end <= n.start; });
            if (it == mine.end()) {
                Voice v;
                v.name = trackName(t) + (mine.empty() ? std::string() : " " + std::to_string(mine.size() + 1));
                v.bass = bass;
                mine.push_back(v);
                it = mine.end() - 1;
            }
            it->notes.push_back(n);
        }
        voices.insert(voices.end(), mine.begin(), mine.end());
    }
    if (voices.empty()) return R::fail("notation.empty", "the song has no pitched notes to write as notation");
    out.voices = static_cast<int>(voices.size());

    // Bars up to the song end, with their metre and tempo.
    std::vector<Bar> bars;
    Units at = 0;
    for (int b = 0; at < songEnd || b == 0; ++b) {
        const auto m = c.timeMap.meterAtBar(b);
        const Tick ticks = c.timeMap.ticksPerBar(b);
        if ((static_cast<long long>(ticks) * 4) % ppq != 0)
            return R::fail("notation.meter", "bar " + std::to_string(b + 1) + " (" + std::to_string(m.numerator) + "/" + std::to_string(m.denominator) +
                                                 ") is not a whole number of sixteenth notes");
        Bar bar;
        bar.start = at;
        bar.length = static_cast<Units>(ticks) * 4 / ppq;
        bar.numerator = m.numerator;
        bar.denominator = m.denominator;
        bar.meterChange = b > 0 && (bars.back().numerator != m.numerator || bars.back().denominator != m.denominator);
        bars.push_back(bar);
        at += bar.length;
    }
    for (const auto& tc : c.timeMap.tempos()) {
        const auto pos = c.timeMap.tickToBar(tc.tick);
        if (pos.bar >= static_cast<int>(bars.size())) continue;
        if (pos.tickInBar != 0) ++out.movedToGrid;
        bars[static_cast<std::size_t>(pos.bar)].bpm = std::max(1, static_cast<int>(std::lround(tc.bpm())));
    }
    if (bars[0].bpm == 0) bars[0].bpm = std::max(1, static_cast<int>(std::lround(c.timeMap.bpmAt(0))));
    const WrittenKey key = writtenKey(c.key);
    out.keyChanged = key.changed;
    const std::string note = "MidiGenesis text notation: pitches and rhythm only (dynamics and articulations are in score.musicxml)";

    // ABC.
    std::string& a = out.abc;
    a += "%abc-2.1\n% " + note + "\nX:1\n";
    std::string title = c.title;
    std::replace(title.begin(), title.end(), '\n', ' ');
    std::replace(title.begin(), title.end(), '\r', ' ');
    a += "T:" + title + "\n";
    a += "M:" + std::to_string(bars[0].numerator) + "/" + std::to_string(bars[0].denominator) + "\nL:1/16\n";
    a += "Q:1/4=" + std::to_string(bars[0].bpm) + "\n";
    a += "K:" + abcKey(key) + "\n";
    for (std::size_t vi = 0; vi < voices.size(); ++vi) {
        const Voice& v = voices[vi];
        std::string vname = v.name;
        std::replace(vname.begin(), vname.end(), '"', '\'');
        a += "V:" + std::to_string(vi + 1) + " name=\"" + vname + "\" clef=" + (v.bass ? "bass" : "treble") + "\n";
        for (std::size_t bi = 0; bi < bars.size(); ++bi) {
            const Bar& b = bars[bi];
            if (b.meterChange) a += "[M:" + std::to_string(b.numerator) + "/" + std::to_string(b.denominator) + "] ";
            if (bi > 0 && b.bpm > 0) a += "[Q:1/4=" + std::to_string(b.bpm) + "] ";
            for (const auto& p : barPieces(v, b)) a += (p.pitch < 0 ? std::string("z") : abcPitch(p.pitch)) + abcLength(p.length) + (p.tie ? "-" : "") + " ";
            a += "|";
            a += (bi + 1) % 4 == 0 || bi + 1 == bars.size() ? "\n" : " ";
        }
    }

    // LilyPond.
    std::string& l = out.ly;
    static const char* lyTonic[12] = {"c", "cis", "d", "dis", "e", "f", "fis", "g", "gis", "a", "ais", "b"};
    l += "\\version \"2.24.0\"\n% " + note + "\n";
    l += "\\header { title = \"" + lyText(c.title) + "\" tagline = ##f }\n";
    l += "\\score {\n  <<\n";
    for (const auto& v : voices) {
        l += "    \\new Staff \\with { instrumentName = \"" + lyText(v.name) + "\" } {\n";
        l += std::string("      \\clef ") + (v.bass ? "bass" : "treble") + " \\key " + lyTonic[key.tonic] + " \\" + key.mode + "\n";
        for (std::size_t bi = 0; bi < bars.size(); ++bi) {
            const Bar& b = bars[bi];
            l += "      ";
            if (bi == 0 || b.meterChange) l += "\\time " + std::to_string(b.numerator) + "/" + std::to_string(b.denominator) + " ";
            if (b.bpm > 0) l += "\\tempo 4 = " + std::to_string(b.bpm) + " ";
            for (const auto& p : barPieces(v, b)) {
                const auto parts = lyDurations(p.length);
                for (std::size_t i = 0; i < parts.size(); ++i) {
                    if (p.pitch < 0) {
                        l += "r" + parts[i] + " ";
                    } else {
                        l += lyPitch(p.pitch) + parts[i];
                        l += (i + 1 < parts.size() || p.tie) ? "~ " : " ";
                    }
                }
            }
            l += "|\n";
        }
        l += "    }\n";
    }
    l += "  >>\n  \\layout { }\n}\n";
    return out;
}

}  // namespace mg::exporter
