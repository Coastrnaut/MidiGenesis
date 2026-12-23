// MG-021 scales/modes/spelling and MG-022 chord vocabulary.
#include <algorithm>
#include <array>
#include <cstdlib>

#include "midigenesis/theory/theory.h"

namespace mg::theory {

const std::vector<Scale>& builtinScales() {
    static const std::vector<Scale> s = {
        {"chromatic", {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}},
        {"major", {0, 2, 4, 5, 7, 9, 11}},
        {"ionian", {0, 2, 4, 5, 7, 9, 11}},
        {"minor", {0, 2, 3, 5, 7, 8, 10}},
        {"aeolian", {0, 2, 3, 5, 7, 8, 10}},
        {"harmonic_minor", {0, 2, 3, 5, 7, 8, 11}},
        {"melodic_minor", {0, 2, 3, 5, 7, 9, 11}},
        {"dorian", {0, 2, 3, 5, 7, 9, 10}},
        {"phrygian", {0, 1, 3, 5, 7, 8, 10}},
        {"lydian", {0, 2, 4, 6, 7, 9, 11}},
        {"mixolydian", {0, 2, 4, 5, 7, 9, 10}},
        {"locrian", {0, 1, 3, 5, 6, 8, 10}},
        {"phrygian_dominant", {0, 1, 4, 5, 7, 8, 10}},
        {"lydian_dominant", {0, 2, 4, 6, 7, 9, 10}},
        {"hungarian_minor", {0, 2, 3, 6, 7, 8, 11}},
        {"major_pentatonic", {0, 2, 4, 7, 9}},
        {"minor_pentatonic", {0, 3, 5, 7, 10}},
        {"blues", {0, 3, 5, 6, 7, 10}},
        {"whole_tone", {0, 2, 4, 6, 8, 10}},
        {"octatonic_hw", {0, 1, 3, 4, 6, 7, 9, 10}},
        {"octatonic_wh", {0, 2, 3, 5, 6, 8, 9, 11}},
        {"hirajoshi", {0, 2, 3, 7, 8}},
        {"in_sen", {0, 1, 5, 7, 10}},
    };
    return s;
}

Result<Scale> findScale(const std::string& name) {
    for (const auto& s : builtinScales())
        if (s.name == name) return s;
    return Result<Scale>::fail("theory.unknown_scale", "unknown scale '" + name + "'");
}

bool minorThirdOnly(const std::string& scale) {
    const auto found = findScale(scale);
    if (!found) return false;
    const auto& in = found.value().intervals;
    return std::find(in.begin(), in.end(), 3) != in.end() && std::find(in.begin(), in.end(), 4) == in.end();
}

Result<Scale> makeUserScale(const std::string& name, std::vector<int> iv) {
    if (name.empty()) return Result<Scale>::fail("theory.bad_scale", "user scale needs a name");
    if (iv.empty() || iv.front() != 0) return Result<Scale>::fail("theory.bad_scale", "user scale must start at 0");
    for (std::size_t i = 0; i < iv.size(); ++i) {
        if (iv[i] < 0 || iv[i] > 11) return Result<Scale>::fail("theory.bad_scale", "intervals must be within 0..11");
        if (i && iv[i] <= iv[i - 1]) return Result<Scale>::fail("theory.bad_scale", "intervals must be strictly ascending");
    }
    return Scale{name, std::move(iv)};
}

std::vector<int> scalePitchClasses(int tonic, const Scale& s) {
    std::vector<int> out;
    for (int i : s.intervals) out.push_back(pc(tonic + i));
    return out;
}

int degreeOf(int pitch, int tonic, const Scale& s) {
    int rel = pc(pitch - tonic);
    for (std::size_t i = 0; i < s.intervals.size(); ++i)
        if (s.intervals[i] == rel) return static_cast<int>(i);
    return -1;
}

bool inScale(int pitch, int tonic, const Scale& s) { return degreeOf(pitch, tonic, s) >= 0; }

int degreeToPitch(int degree, int tonicPitch, const Scale& s) {
    int n = static_cast<int>(s.intervals.size());
    int oct = degree >= 0 ? degree / n : -((-degree + n - 1) / n);
    int idx = degree - oct * n;
    return tonicPitch + 12 * oct + s.intervals[static_cast<std::size_t>(idx)];
}

int snapToScale(int pitch, int tonic, const Scale& s) {
    for (int d = 0; d <= 6; ++d) {
        if (pitch - d >= 0 && inScale(pitch - d, tonic, s)) return pitch - d;
        if (pitch + d <= 127 && inScale(pitch + d, tonic, s)) return pitch + d;
    }
    return pitch;
}

// ---------------- spelling ----------------
namespace {
constexpr std::array<char, 7> kLetters = {'C', 'D', 'E', 'F', 'G', 'A', 'B'};
constexpr std::array<int, 7> kNatural = {0, 2, 4, 5, 7, 9, 11};
int letterIndex(char c) {
    for (int i = 0; i < 7; ++i)
        if (kLetters[static_cast<std::size_t>(i)] == c) return i;
    return -1;
}
std::string accidentalString(int acc) {
    if (acc > 0) return std::string(static_cast<std::size_t>(acc), '#');
    if (acc < 0) return std::string(static_cast<std::size_t>(-acc), 'b');
    return {};
}
}  // namespace

Result<int> pitchClassFromName(const std::string& name) {
    if (name.empty()) return Result<int>::fail("theory.bad_note", "empty note name");
    int li = letterIndex(name[0]);
    if (li < 0) return Result<int>::fail("theory.bad_note", "invalid note letter in '" + name + "'");
    int acc = 0;
    for (std::size_t i = 1; i < name.size(); ++i) {
        if (name[i] == '#') ++acc;
        else if (name[i] == 'b') --acc;
        else return Result<int>::fail("theory.bad_note", "invalid accidental in '" + name + "'");
    }
    if (std::abs(acc) > 2) return Result<int>::fail("theory.bad_note", "more than two accidentals in '" + name + "'");
    return pc(kNatural[static_cast<std::size_t>(li)] + acc);
}

std::string spellPitchClass(int p, bool preferFlats) {
    static const char* sharps[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    static const char* flats[12] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
    return preferFlats ? flats[pc(p)] : sharps[pc(p)];
}

bool keyPrefersFlats(int tonic, const std::string& scaleName) {
    int offset = 0;  // semitones from the relative major tonic to this mode's tonic
    if (scaleName == "dorian") offset = 2;
    else if (scaleName == "phrygian" || scaleName == "phrygian_dominant") offset = 4;
    else if (scaleName == "lydian" || scaleName == "lydian_dominant") offset = 5;
    else if (scaleName == "mixolydian") offset = 7;
    else if (scaleName == "minor" || scaleName == "aeolian" || scaleName == "harmonic_minor" || scaleName == "melodic_minor" ||
             scaleName == "minor_pentatonic" || scaleName == "blues" || scaleName == "hungarian_minor") offset = 9;
    else if (scaleName == "locrian") offset = 11;
    int rel = pc(tonic - offset);
    return rel == 5 || rel == 10 || rel == 3 || rel == 8 || rel == 1 || rel == 6;
}

Result<std::vector<std::string>> spellScale(const std::string& tonicName, const Scale& s) {
    auto tpc = pitchClassFromName(tonicName);
    if (!tpc) return tpc.error();
    std::vector<std::string> out;
    if (s.heptatonic()) {
        int li = letterIndex(tonicName[0]);
        for (std::size_t i = 0; i < 7; ++i) {
            int letter = (li + static_cast<int>(i)) % 7;
            int target = pc(tpc.value() + s.intervals[i]);
            int acc = target - kNatural[static_cast<std::size_t>(letter)];
            if (acc > 6) acc -= 12;
            if (acc < -6) acc += 12;
            if (std::abs(acc) > 2) return Result<std::vector<std::string>>::fail("theory.unspellable", "scale needs more than double accidentals");
            out.push_back(std::string(1, kLetters[static_cast<std::size_t>(letter)]) + accidentalString(acc));
        }
        return out;
    }
    bool flats = tonicName.find('b') != std::string::npos || keyPrefersFlats(tpc.value(), s.name);
    for (int p : scalePitchClasses(tpc.value(), s)) out.push_back(spellPitchClass(p, flats));
    out[0] = tonicName;
    return out;
}

// ---------------- chords ----------------
const std::vector<ChordQuality>& chordQualities() {
    static const std::vector<ChordQuality> q = {
        {"", {0, 4, 7}, "major"}, {"m", {0, 3, 7}, "minor"}, {"dim", {0, 3, 6}, "diminished"}, {"aug", {0, 4, 8}, "augmented"},
        {"sus2", {0, 2, 7}, "suspended second"}, {"sus4", {0, 5, 7}, "suspended fourth"}, {"5", {0, 7}, "power chord"},
        {"6", {0, 4, 7, 9}, "major sixth"}, {"m6", {0, 3, 7, 9}, "minor sixth"}, {"6/9", {0, 4, 7, 9, 14}, "six-nine"},
        {"7", {0, 4, 7, 10}, "dominant seventh"}, {"maj7", {0, 4, 7, 11}, "major seventh"}, {"m7", {0, 3, 7, 10}, "minor seventh"},
        {"m7b5", {0, 3, 6, 10}, "half-diminished"}, {"dim7", {0, 3, 6, 9}, "diminished seventh"}, {"m(maj7)", {0, 3, 7, 11}, "minor-major seventh"},
        {"aug7", {0, 4, 8, 10}, "augmented seventh"}, {"7sus4", {0, 5, 7, 10}, "dominant seventh suspended fourth"}, {"7b5", {0, 4, 6, 10}, "dominant seventh flat five"},
        {"add9", {0, 4, 7, 14}, "added ninth"}, {"madd9", {0, 3, 7, 14}, "minor added ninth"},
        {"9", {0, 4, 7, 10, 14}, "dominant ninth"}, {"maj9", {0, 4, 7, 11, 14}, "major ninth"}, {"m9", {0, 3, 7, 10, 14}, "minor ninth"},
        {"11", {0, 7, 10, 14, 17}, "dominant eleventh"}, {"m11", {0, 3, 7, 10, 14, 17}, "minor eleventh"},
        {"13", {0, 4, 7, 10, 14, 21}, "dominant thirteenth"}, {"maj13", {0, 4, 7, 11, 14, 21}, "major thirteenth"}, {"m13", {0, 3, 7, 10, 14, 21}, "minor thirteenth"},
        {"7b9", {0, 4, 7, 10, 13}, "dominant flat nine"}, {"7#9", {0, 4, 7, 10, 15}, "dominant sharp nine"}, {"7#11", {0, 4, 7, 10, 18}, "dominant sharp eleven"},
    };
    return q;
}

namespace {
const std::vector<std::pair<std::string, std::string>>& aliases() {
    static const std::vector<std::pair<std::string, std::string>> a = {
        {"M", ""}, {"maj", ""}, {"min", "m"}, {"-", "m"}, {"\xC2\xB0", "dim"}, {"o", "dim"}, {"+", "aug"}, {"M7", "maj7"},
        {"\xCE\x94", "maj7"}, {"\xCE\x94" "7", "maj7"}, {"min7", "m7"}, {"-7", "m7"}, {"\xC3\xB8", "m7b5"}, {"\xC3\xB8" "7", "m7b5"},
        {"\xC2\xB0" "7", "dim7"}, {"o7", "dim7"}, {"mMaj7", "m(maj7)"}, {"mM7", "m(maj7)"}, {"minmaj7", "m(maj7)"}, {"sus", "sus4"},
        {"+7", "aug7"}, {"7+", "aug7"}, {"min9", "m9"}, {"M9", "maj9"}};
    return a;
}
}  // namespace

Result<Chord> makeChord(int root, const std::string& suffix, int bass) {
    std::string s = suffix;
    for (const auto& [from, to] : aliases())
        if (s == from) { s = to; break; }
    if (s == "2") return Result<Chord>::fail("theory.ambiguous_chord", "ambiguous chord suffix '2': write sus2 or add9");
    for (const auto& q : chordQualities())
        if (q.symbol == s) return Chord{pc(root), q, bass < 0 ? -1 : pc(bass)};
    return Result<Chord>::fail("theory.unknown_chord", "unknown chord quality '" + suffix + "'");
}

Result<Chord> parseChordSymbol(const std::string& sym) {
    using R = Result<Chord>;
    if (sym.empty()) return R::fail("theory.bad_chord", "empty chord symbol");
    if (letterIndex(sym[0]) < 0) return R::fail("theory.bad_chord", "chord symbol must start with a note letter A-G: '" + sym + "'");
    std::size_t p = 1;
    if (p < sym.size() && (sym[p] == '#' || sym[p] == 'b')) {
        // 'b' directly after the root is an accidental unless the remainder is a known quality starting with 'b' (none exist).
        ++p;
    }
    auto root = pitchClassFromName(sym.substr(0, p));
    if (!root) return root.error();
    std::string rest = sym.substr(p);
    std::string quality = rest;
    int bass = -1;
    std::size_t slash = std::string::npos;
    if (rest.rfind("6/9", 0) == 0) slash = rest.find('/', 3);
    else slash = rest.find('/');
    if (slash != std::string::npos) {
        quality = rest.substr(0, slash);
        std::string b = rest.substr(slash + 1);
        if (b.empty()) return R::fail("theory.bad_chord", "missing bass note after '/' in '" + sym + "'");
        auto bp = pitchClassFromName(b);
        if (!bp) return R::fail("theory.bad_chord", "invalid bass note '" + b + "' in '" + sym + "'");
        bass = bp.value();
    }
    auto c = makeChord(root.value(), quality, bass);
    if (!c) return R::fail(c.error().code, c.error().message + " in '" + sym + "'");
    return c;
}

std::vector<int> Chord::pitchClasses() const {
    std::vector<int> out;
    for (int iv : quality.intervals) {
        int p = pc(root + iv);
        if (std::find(out.begin(), out.end(), p) == out.end()) out.push_back(p);
    }
    return out;
}

std::string Chord::symbol(bool preferFlats) const {
    std::string s = spellPitchClass(root, preferFlats) + quality.symbol;
    if (bass >= 0 && bass != root) s += "/" + spellPitchClass(bass, preferFlats);
    return s;
}

std::vector<int> realizeChord(const Chord& c, int basePitch, int inversion) {
    std::vector<int> offsets;
    for (int iv : c.quality.intervals) {
        int o = iv % 12;
        if (std::find(offsets.begin(), offsets.end(), o) == offsets.end()) offsets.push_back(o);
    }
    std::sort(offsets.begin(), offsets.end());
    std::vector<int> out;
    if (c.bass >= 0 && c.bass != c.root) {
        int bassPitch = basePitch + pc(c.bass - basePitch);
        int rootPitch = bassPitch + 1 + pc(c.root - bassPitch - 1);
        out.push_back(bassPitch);
        for (int o : offsets) out.push_back(rootPitch + o);
        return out;
    }
    int rootPitch = basePitch + pc(c.root - basePitch);
    for (int o : offsets) out.push_back(rootPitch + o);
    int inv = out.empty() ? 0 : inversion % static_cast<int>(out.size());
    for (int i = 0; i < inv; ++i) {
        out.push_back(out.front() + 12);
        out.erase(out.begin());
    }
    return out;
}

}  // namespace mg::theory
