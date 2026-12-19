// MG-1472 harmony overlay view model (see harmony_overlay.h).
#include "midigenesis/analysis/harmony_overlay.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <set>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/generators/chord_fit.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel; }

KeySignature keyAtBar(const Composition& song, int bar) {
    KeySignature key = song.key;
    int at = -1;
    for (const auto& k : song.keyChanges)
        if (k.bar <= bar && k.bar >= at) {
            key = k.key;
            at = k.bar;
        }
    return key;
}

bool sounds(const Composition& song, Tick a, Tick b) {
    for (const auto& t : song.tracks) {
        if (!pitched(t)) continue;
        for (const auto& n : t.notes)
            if (n.start < b && std::max(n.start + n.duration, n.start + 1) > a) return true;
    }
    return false;
}

constexpr std::array<char, 7> kLetters = {'C', 'D', 'E', 'F', 'G', 'A', 'B'};
constexpr std::array<int, 7> kNatural = {0, 2, 4, 5, 7, 9, 11};

// The degree (1..7) of a roman numeral such as "bVI", "#iv7", "V/V"; 0 when there is none.
int romanDegree(const std::string& roman) {
    std::size_t i = 0;
    while (i < roman.size() && (roman[i] == 'b' || roman[i] == '#')) ++i;
    std::string numeral;
    while (i < roman.size() && std::string("IViv").find(roman[i]) != std::string::npos) numeral += static_cast<char>(std::toupper(roman[i++]));
    static const std::array<const char*, 7> kNumerals = {"I", "II", "III", "IV", "V", "VI", "VII"};
    for (std::size_t d = 0; d < kNumerals.size(); ++d)
        if (numeral == kNumerals[d]) return static_cast<int>(d) + 1;
    return 0;
}

}  // namespace

HarmonyOverlay harmonyOverlay(const Composition& song, int firstBar, int bars) {
    HarmonyOverlay o;
    const int total = song.totalBars();
    const int from = std::max(0, firstBar);
    const int to = bars < 0 ? total : std::min(total, firstBar + bars);
    std::set<std::size_t> excluded;
    for (std::size_t i = 0; i < song.tracks.size(); ++i)
        if (!pitched(song.tracks[i])) excluded.insert(i);
    for (int b = 0; b < total; ++b) {
        OverlayBar row;
        row.bar = b + 1;
        const Tick a = song.timeMap.barToTick(b), e = song.timeMap.barToTick(b + 1);
        for (const auto& c : song.chords)
            if (c.start >= a && c.start < e) row.authored.push_back(c);
        if (b < from || b >= to) {
            row.state = BarHarmonyState::Unanalysed;
        } else if (!sounds(song, a, e)) {
            row.state = BarHarmonyState::NoChordData;
        } else {
            auto ev = gen::estimateBarChords(song, b, 1, excluded, keyAtBar(song, b), song.timeMap);
            if (ev.empty()) {
                row.state = BarHarmonyState::NoChordData;
            } else {
                ChordEvent c = ev.front();
                c.start = a;
                c.duration = e - a;
                c.estimated = true;
                c.locked = false;
                row.analysed = c;
                row.state = BarHarmonyState::Analysed;
            }
        }
        o.bars.push_back(std::move(row));
    }
    return o;
}

Status chooseAnalysedChord(Composition& song, const HarmonyOverlay& overlay, int bar) {
    if (bar < 1 || bar > static_cast<int>(overlay.bars.size()))
        return Status::fail("harmony.bad_bar", "bar " + std::to_string(bar) + " is not in the overlay");
    const OverlayBar& row = overlay.bars[static_cast<std::size_t>(bar - 1)];
    if (!row.analysed) return Status::fail("harmony.no_analysis", "bar " + std::to_string(bar) + " has no analysed chord (" + harmonyStateName(row.state) + ")");
    const Tick a = song.timeMap.barToTick(bar - 1), e = song.timeMap.barToTick(bar);
    song.chords.erase(std::remove_if(song.chords.begin(), song.chords.end(), [&](const ChordEvent& c) { return c.start >= a && c.start < e; }),
                      song.chords.end());
    song.chords.push_back(*row.analysed);
    std::stable_sort(song.chords.begin(), song.chords.end(), [](const ChordEvent& x, const ChordEvent& y) { return x.start < y.start; });
    return okStatus();
}

LabelMark labelMark(const ChordEvent& chord) { return chord.estimated ? LabelMark::Inferred : LabelMark::Authored; }

std::string labelMarkName(LabelMark m) { return m == LabelMark::Inferred ? "inferred" : "authored"; }

SpellingExplanation explainSpelling(const ChordEvent& chord, const KeySignature& key) {
    SpellingExplanation x;
    const int root = ((chord.root % 12) + 12) % 12;
    const bool flats = theory::keyPrefersFlats(key.tonic, key.scale);
    x.keySignature = theory::spellPitchClass(root, flats);
    x.scaleDegree = "none";
    bool usable = false;
    if (const int degree = romanDegree(chord.roman); degree > 0) {
        const char tonicLetter = theory::spellPitchClass(key.tonic, flats)[0];
        const auto ti = static_cast<std::size_t>(std::find(kLetters.begin(), kLetters.end(), tonicLetter) - kLetters.begin());
        const std::size_t li = (ti + static_cast<std::size_t>(degree - 1)) % 7;
        int acc = ((root - kNatural[li]) % 12 + 12) % 12;
        if (acc > 6) acc -= 12;
        x.scaleDegree = std::string(1, kLetters[li]);
        if (acc == 1) x.scaleDegree += "#";
        else if (acc == -1) x.scaleDegree += "b";
        else if (acc == 2) x.scaleDegree += "##";
        else if (acc == -2) x.scaleDegree += "bb";
        else if (acc != 0) x.scaleDegree += acc > 0 ? "(+" + std::to_string(acc) + ")" : "(" + std::to_string(acc) + ")";
        usable = acc >= -1 && acc <= 1;
    }
    x.conflict = x.scaleDegree != "none" && x.scaleDegree != x.keySignature;
    if (usable) {
        x.chosen = x.scaleDegree;
        x.rule = "scale degree";
    } else {
        x.chosen = x.keySignature;
        x.rule = "key signature";
    }
    x.text = x.conflict ? "key signature: " + x.keySignature + "; scale degree: " + x.scaleDegree + "; chosen " + x.chosen + " (" + x.rule + ")"
                        : "rules agree: " + x.chosen;
    return x;
}

std::string harmonyTooltip() {
    const MetricSpec* spec = findMetricSpec("harmony.chord_tone_ratio");
    return spec ? metricCardText(spec->card) : std::string();
}

std::string harmonyStateName(BarHarmonyState s) {
    switch (s) {
        case BarHarmonyState::Analysed: return "analysed";
        case BarHarmonyState::NoChordData: return "no chord data";
        case BarHarmonyState::Unanalysed: return "unanalysed";
    }
    return "unanalysed";
}

std::vector<HarmonyPassage> harmonyPassages(const HarmonyOverlay& overlay) {
    std::vector<HarmonyPassage> out;
    for (const auto& row : overlay.bars) {
        if (!out.empty() && out.back().state == row.state) ++out.back().bars;
        else out.push_back({row.state, row.bar, 1});
    }
    return out;
}

std::string harmonyPassageText(const std::vector<HarmonyPassage>& passages) {
    std::string out;
    for (const auto& p : passages)
        out += harmonyStateName(p.state) + ": bar " + std::to_string(p.firstBar) + " (" + std::to_string(p.bars) + (p.bars == 1 ? " bar)\n" : " bars)\n");
    return out;
}

}  // namespace mg::analysis
