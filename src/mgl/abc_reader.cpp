// ABC notation reader for the song import (MG-1600). It reads one tune into the note table: the supported notation, what
// is left out with a count and what is refused are listed in
// specs/1600-mg-1600-song-import-musician-create-cap-0220/contracts/import.md. Integer arithmetic only.
//
// Steps: header fields -> music symbols per voice (notes with final pitch, bar lines) -> play order with repeats written
// out -> note table. Time is counted in fine ticks so that tuplets stay exact, then scaled to the coarsest usual PPQ.
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <limits>
#include <map>
#include <numeric>
#include <string>
#include <utility>

#include "note_table.h"

namespace mg::mgl {
namespace {

constexpr std::int64_t kFinePerQuarter = 480 * 63;  // 63 = 7 x 9: septuplets and nonuplets stay whole
constexpr std::int64_t kFinePerWhole = 4 * kFinePerQuarter;
constexpr std::int64_t kMaxNumber = 10000;          // largest number accepted in the text
constexpr std::int64_t kMaxLength = 1000000 * kFinePerWhole;  // of a note, a rest and a whole voice
constexpr std::size_t kMaxNotes = 100000;           // all voices together, every note of a chord counted; as written and as played
constexpr std::size_t kMaxChordNotes = 128;

struct SymbolNote {
    int pitch = 0;
    std::int64_t length = 0;
    bool tied = false;
    SourcePlace place;
};

// One note, chord or rest (notes empty), or one bar line / ending mark.
struct Symbol {
    bool isBar = false;
    std::vector<SymbolNote> notes;
    std::int64_t length = 0;
    bool line = false;         // a bar line (an ending mark "[1" alone is none)
    bool maySplitBar = false;  // double bars and repeats may stand inside a bar
    bool startRepeat = false, endRepeat = false;
    int ending = 0;
    SourcePlace place;
};

using Degree = std::pair<int, int>;  // letter (C = 0 .. B = 6), octave

struct Voice {
    std::string id, name;
    SourcePlace place;
    std::vector<Symbol> symbols;
    std::int64_t unit = 0;
    std::array<int, 7> signature{};     // accidental per letter
    std::map<Degree, int> accidentals;  // until the next bar line
    std::map<Degree, int> tiedPitch;    // notes held by "-" keep their pitch over the bar line
    std::vector<std::pair<Degree, int>> lastNotes;  // letters and pitches of the last note or chord
    bool canBreak = false;              // the last symbol is a note, chord or rest
    int brokenNext = 0;                 // the next note is shortened (> 0) or lengthened (< 0) by this many steps
    int tupletLeft = 0;
    std::int64_t tupletP = 1, tupletQ = 1;
};

constexpr std::string_view kLetters = "CDEFGAB";
constexpr std::array<int, 7> kSemitones = {0, 2, 4, 5, 7, 9, 11};

bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isLetter(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0; }
bool isNoteLetter(char c) { return (c >= 'A' && c <= 'G') || (c >= 'a' && c <= 'g'); }

std::string trimmed(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r')) s.remove_suffix(1);
    return std::string(s);
}

std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

// Blanks separate; "quoted text" stays together.
std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> out;
    std::string word;
    bool quoted = false;
    for (char c : s) {
        if (c == '"') quoted = !quoted;
        if ((c == ' ' || c == '\t') && !quoted) {
            if (!word.empty()) out.push_back(word);
            word.clear();
        } else {
            word += c;
        }
    }
    if (!word.empty()) out.push_back(word);
    return out;
}

// Reads digits at `i`; false when there are none or the number is too large.
bool number(std::string_view s, std::size_t& i, std::int64_t& value) {
    const std::size_t first = i;
    value = 0;
    while (i < s.size() && isDigit(s[i])) {
        value = value * 10 + (s[i++] - '0');
        if (value > kMaxNumber) return false;
    }
    return i > first;
}

// The whole text is "n/d" with both above 0.
bool fraction(std::string_view s, std::int64_t& n, std::int64_t& d) {
    std::size_t i = 0;
    if (!number(s, i, n) || i >= s.size() || s[i] != '/') return false;
    ++i;
    return number(s, i, d) && i == s.size() && n > 0 && d > 0;
}

enum class Scaled { Ok, Inexact, TooLong };

// length x n / d (n and d above 0); Inexact when that is not a whole number of fine ticks. The length is unchanged unless Ok.
Scaled scale(std::int64_t& length, std::int64_t n, std::int64_t d) {
    if (length > std::numeric_limits<std::int64_t>::max() / n) return Scaled::TooLong;  // the product would overflow
    const std::int64_t product = length * n;
    if (product / d > kMaxLength) return Scaled::TooLong;
    if (product % d != 0) return Scaled::Inexact;
    length = product / d;
    return Scaled::Ok;
}

Scaled scaleSymbol(Symbol& symbol, std::int64_t n, std::int64_t d) {
    Scaled result = scale(symbol.length, n, d);
    for (SymbolNote& note : symbol.notes)
        if (result == Scaled::Ok) result = scale(note.length, n, d);
    return result;
}

// Broken rhythm: steps > 0 gives the short note (1/2, 1/4, 1/8), steps < 0 the long one (3/2, 7/4, 15/8).
Scaled breakRhythm(Symbol& symbol, int steps) {
    const std::int64_t parts = std::int64_t{1} << std::abs(steps);
    return scaleSymbol(symbol, steps > 0 ? 1 : 2 * parts - 1, parts);
}

struct Mode {
    std::string_view word;   // the first three letters decide
    const char* scale;       // MGL scale name
    int fifths;              // signature change against major
};
constexpr std::array<Mode, 9> kModes = {{{"maj", "major", 0},       {"ion", "ionian", 0},  {"min", "minor", -3},
                                         {"aeo", "aeolian", -3},    {"dor", "dorian", -2}, {"mix", "mixolydian", -1},
                                         {"phr", "phrygian", -4},   {"lyd", "lydian", 1},  {"loc", "locrian", -5}}};

const Mode* findMode(const std::string& word) {
    if (word.empty()) return &kModes[0];
    if (word == "m") return &kModes[2];
    for (const Mode& m : kModes)
        if (word.compare(0, 3, m.word) == 0) return &m;
    return nullptr;
}

// Clef and layout words that do not change pitches.
bool isLayoutWord(std::string word) {
    if (word.rfind("clef=", 0) == 0) word = word.substr(5);
    static constexpr std::array<std::string_view, 6> kClefs = {"treble", "bass", "alto", "tenor", "perc", "none"};
    return std::find(kClefs.begin(), kClefs.end(), std::string_view(word)) != kClefs.end() || word.rfind("middle=", 0) == 0 ||
           word.rfind("stafflines=", 0) == 0 || word.rfind("stem=", 0) == 0;
}

class AbcReader {
public:
    AbcReader(NoteTable& table, DiagnosticSink& sink) : table_(table), sink_(sink) {}

    bool read(std::string_view text) {
        bool inTune = false;
        while (!text.empty()) {
            const std::size_t end = text.find('\n');
            std::string_view row = text.substr(0, end);
            text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
            ++line_;
            column_ = 1;
            if (line_ == 1 && row.substr(0, 3) == "\xEF\xBB\xBF") row.remove_prefix(3);
            if (trimmed(row).empty()) {  // nothing but spaces, tabs or a carriage return; a comment line is not empty
                if (inTune && !tuneEnd_) tuneEnd_ = here();
                continue;
            }
            if (row.substr(0, 2) == "%%") {
                countLeftOut("formatting line(s)");
                continue;
            }
            row = row.substr(0, row.find('%'));
            if (trimmed(row).empty()) continue;
            if (tuneEnd_) {  // text after the tune is never read as music; a second tune is refused
                if (row.size() > 1 && row[0] == 'X' && row[1] == ':') return field('X', trimmed(row.substr(2)), true);
                countLeftOut("line(s) of text after the tune");
                continue;
            }
            // "G:|" or "z:|" at the start of a line of music is a note or rest and a repeat sign, not a field.
            const bool musicAndRepeat = inTune && row.size() > 2 && (isNoteLetter(row[0]) || std::string_view("zZxy").find(row[0]) != std::string_view::npos) &&
                                        (row[2] == '|' || row[2] == ':');
            if (row.size() > 1 && row[1] == ':' && (isLetter(row[0]) || row[0] == '+') && !musicAndRepeat) {
                if (!field(row[0], trimmed(row.substr(2)), inTune)) return false;
                if (row[0] == 'K') inTune = true;
                continue;
            }
            if (!inTune) return refuse("expected an ABC field such as T:, M: or K: before the music");
            if (!music(row)) return false;
        }
        if (!inTune) return refuse("the tune has no K: field");
        return finish();
    }

private:
    NoteTable& table_;
    DiagnosticSink& sink_;
    int line_ = 0, column_ = 1;
    std::optional<SourcePlace> tuneEnd_;  // MG-4063: the first empty line after K:; it ends the tune (ABC 2.1 section 2.2)
    std::int64_t barLength_ = kFinePerWhole;
    std::int64_t unit_ = 0;  // 0: not stated yet
    bool compound_ = false;
    std::optional<double> tempoNumber_;
    std::int64_t tempoBeat_ = 0;  // 0: the unit length
    std::array<int, 7> signature_{};
    std::vector<Voice> voices_;
    std::size_t current_ = 0;
    std::size_t written_ = 0, played_ = 0;  // notes so far, all voices: in the text, and with repeats written out
    std::map<std::string, std::pair<std::size_t, int>> leftOut_;  // what -> count, first line

    SourcePlace here() const {
        SourcePlace p;
        p.label = "line " + std::to_string(line_) + ", column " + std::to_string(column_);
        p.at.line = line_;
        p.at.column = column_;
        return p;
    }
    bool refuseAt(const SourcePlace& place, const std::string& why) {
        sink_.error("mgl.import.abc", place.label + ": " + why, {}, place.at, "the ABC notation the import reads is listed under mgl import in the MGL reference");
        return false;
    }
    bool refuse(const std::string& why) { return refuseAt(here(), why); }
    // True when the length was scaled; otherwise refused with the reason.
    bool scaledAt(const SourcePlace& place, Scaled result) {
        if (result == Scaled::TooLong) return refuseTooLong(place);
        return result == Scaled::Ok || refuseAt(place, "the note length has no exact note value");
    }
    bool refuseTooLong(const SourcePlace& place) {
        return refuseAt(place, "the music is too long; a note, a rest and a voice may last at most " + std::to_string(kMaxLength / kFinePerWhole) + " whole notes");
    }
    // Counts one note, rest or bar line of the text before it is stored.
    bool countWritten() {
        return ++written_ <= kMaxNotes || refuse("more than " + std::to_string(kMaxNotes) + " notes, rests and bar lines; import a shorter tune");
    }
    void countLeftOut(const std::string& what) {
        auto& entry = leftOut_[what];
        if (entry.first++ == 0) entry.second = line_;
    }

    // ---- fields ----
    bool field(char name, const std::string& value, bool inTune) {
        switch (name) {
        case 'X': return inTune ? refuse("a second tune starts here; import one tune per file") : true;
        case 'T':
            if (table_.title.empty() && !inTune) table_.title = value;
            else countLeftOut("further title(s)");
            return true;
        case 'M':
            if (inTune) return refuse("a metre change inside the tune is not supported");
            table_.meterPlace = here();  // MG-4064
            return metre(value);
        case 'Q':
            if (inTune) return refuse("a tempo change inside the tune is not supported");
            table_.tempoPlace = here();
            return tempo(value);
        case 'L': return unitLength(value, inTune);
        case 'K':
            if (!inTune) table_.keyPlace = here();
            return key(value, inTune);
        case 'V': return voice(value);
        case 'P':
            if (!inTune) return refuse("a play order of parts (P:) is not supported; write the parts out");
            countLeftOut("part label(s)");
            return true;
        case 'm': return refuse("macros (m:) are not supported");
        case 'w':
        case 'W': countLeftOut("line(s) of words"); return true;
        default: countLeftOut("information field(s)"); return true;
        }
    }

    bool metre(const std::string& value) {
        std::int64_t n = 4, d = 4;
        if (value == "C|") n = d = 2;
        else if (value != "C" && !fraction(value, n, d)) return refuse("cannot read the metre '" + value + "'; write for example M:3/4");
        std::int64_t length = kFinePerWhole;
        if (scale(length, n, d) != Scaled::Ok) return refuse("the metre " + value + " has no exact note value");
        barLength_ = length;
        compound_ = n % 3 == 0 && n > 3 && d >= 8;
        table_.meterNumerator = n;
        table_.meterDenominator = d;
        return true;
    }

    bool unitLength(const std::string& value, bool inTune) {
        std::int64_t n = 0, d = 0, unit = kFinePerWhole;
        if (!fraction(value, n, d) || scale(unit, n, d) != Scaled::Ok) return refuse("cannot read the unit length '" + value + "'; write for example L:1/8");
        if (inTune) active().unit = unit;
        else unit_ = unit;
        return true;
    }

    // "120", "1/4=120", each with optional "quoted text".
    bool tempo(const std::string& value) {
        std::string rest;
        bool quoted = false;
        for (char c : value) {
            if (c == '"') quoted = !quoted;
            else if (!quoted) rest += c;
        }
        rest = trimmed(rest);
        if (rest.empty()) {
            countLeftOut("tempo text(s)");
            return true;
        }
        const std::string advice = "cannot read the tempo '" + value + "'; write for example Q:1/4=120";
        if (const std::size_t equals = rest.find('='); equals != std::string::npos) {
            std::int64_t n = 0, d = 0;
            tempoBeat_ = kFinePerWhole;
            if (!fraction(trimmed(std::string_view(rest).substr(0, equals)), n, d) || scale(tempoBeat_, n, d) != Scaled::Ok) return refuse(advice);
            rest = trimmed(std::string_view(rest).substr(equals + 1));
        }
        std::size_t i = 0;
        std::int64_t perMinute = 0;
        if (!number(rest, i, perMinute) || i != rest.size() || perMinute == 0) return refuse(advice);
        tempoNumber_ = static_cast<double>(perMinute);
        return true;
    }

    // "G", "F#m", "D dorian", "none", with optional clef words.
    bool key(const std::string& value, bool inTune) {
        const std::vector<std::string> parts = words(value);
        std::array<int, 7> signature{};
        std::string tonic = "C";
        const Mode* mode = &kModes[0];
        std::size_t next = parts.empty() ? 0 : 1;
        if (!parts.empty() && lower(parts[0]) != "none") {
            const std::string& first = parts[0];
            const std::size_t letter = kLetters.find(first[0]);
            if (letter == std::string_view::npos) return refuse("cannot read the key '" + value + "'");
            static constexpr std::array<int, 7> kFifths = {0, 2, 4, -1, 1, 3, 5};  // signature of C D E F G A B major
            int fifths = kFifths[letter];
            tonic = first.substr(0, 1);
            std::size_t i = 1;
            if (i < first.size() && (first[i] == '#' || first[i] == 'b')) {
                fifths += first[i] == '#' ? 7 : -7;
                tonic += first[i++];
            }
            std::string modeWord = lower(first.substr(i));
            if (modeWord.empty() && parts.size() > 1 && findMode(lower(parts[1]))) modeWord = lower(parts[next++]);
            mode = findMode(modeWord);
            if (!mode) return refuse("cannot read the key '" + value + "'");
            fifths += mode->fifths;
            if (fifths < -7 || fifths > 7) return refuse("the key '" + value + "' needs more than seven accidentals");
            static constexpr std::array<std::size_t, 7> kSharpOrder = {3, 0, 4, 1, 5, 2, 6};  // F C G D A E B
            for (int k = 0; k < fifths; ++k) signature[kSharpOrder[static_cast<std::size_t>(k)]] = 1;
            for (int k = 0; k < -fifths; ++k) signature[kSharpOrder[static_cast<std::size_t>(6 - k)]] = -1;
        }
        for (; next < parts.size(); ++next)
            if (!isLayoutWord(parts[next])) return refuse("'" + parts[next] + "' in the key is not supported");
        if (inTune) {
            active().signature = signature;
            countLeftOut("key change(s) of the plan's KEY (the notes follow them)");
            return true;
        }
        signature_ = signature;
        table_.key = std::make_pair(tonic, std::string(mode->scale));
        if (unit_ == 0) unit_ = barLength_ * 4 < kFinePerWhole * 3 ? kFinePerWhole / 16 : kFinePerWhole / 8;
        for (Voice& v : voices_) {
            v.signature = signature_;
            v.unit = unit_;
        }
        return true;
    }

    bool voice(const std::string& value) {
        const std::vector<std::string> parts = words(value);
        if (parts.empty()) return refuse("V: needs a voice name");
        std::size_t index = 0;
        while (index < voices_.size() && voices_[index].id != parts[0]) ++index;
        if (index == kMaxImportVoices) return refuse("more than " + std::to_string(kMaxImportVoices) + " voices; an import reads at most that many");
        if (index == voices_.size()) voices_.push_back(newVoice(parts[0]));
        for (std::size_t i = 1; i < parts.size(); ++i) {
            // MG-4064: a clef that sounds an octave away (treble-8, clef=treble-8, bass+8, any case) is refused in both
            // spellings; a bare clef name is allowed by ABC 2.1 section 4.6 and would otherwise be dropped silently.
            if (const std::string word = lower(parts[i]);
                (word.find('=') == std::string::npos || word.rfind("clef=", 0) == 0) && word.size() > 2 &&
                (word.ends_with("+8") || word.ends_with("-8")))
                return refuse("'" + parts[i] + "' changes the octave the voice sounds in and is not supported");
            const std::size_t equals = parts[i].find('=');
            const std::string option = parts[i].substr(0, equals);
            if (equals != std::string::npos && (option == "name" || option == "nm")) {
                std::string name = parts[i].substr(equals + 1);
                std::erase(name, '"');
                if (!name.empty()) voices_[index].name = name;
            } else if (option == "octave" || option == "transpose" || option == "score" || option == "sound" || option == "shift" ||
                       (option == "clef" && !isLayoutWord(parts[i]))) {
                return refuse("'" + parts[i] + "' can change the pitch of the voice and is not supported");
            } else if (!isLayoutWord(parts[i])) {
                countLeftOut("voice setting(s)");
            }
        }
        current_ = index;
        return true;
    }
    Voice newVoice(const std::string& id) const {
        Voice v;
        v.id = v.name = id;
        v.place = here();
        v.signature = signature_;
        v.unit = unit_;
        return v;
    }
    Voice& active() {
        if (voices_.empty()) voices_.push_back(newVoice("TUNE"));
        return voices_[current_];
    }

    // ---- music ----
    bool music(std::string_view s) {
        std::size_t i = 0;
        while (i < s.size()) {
            column_ = static_cast<int>(i) + 1;
            const char c = s[i];
            const char next = i + 1 < s.size() ? s[i + 1] : '\0';
            bool read = true;
            if (c == ' ' || c == '\t' || c == '\r' || c == '`' || c == '$' || c == '\\') ++i;  // layout only
            else if (c == 'y') while (++i < s.size() && isDigit(s[i])) {}  // a gap in the printed music, "y" or "y20"
            else if (c == '"') read = skipTo(s, i, '"', "chord name(s) or text(s)");
            else if (c == '!') read = skipTo(s, i, '!', "decoration(s)");
            else if (c == '{') read = skipTo(s, i, '}', "group(s) of grace notes");
            else if (c == '(' && isDigit(next)) read = tuplet(s, i);
            else if (c == '(') { countLeftOut("slur(s)"); ++i; }
            else if (c == ')') ++i;
            else if (c == '[' && isLetter(next) && i + 2 < s.size() && s[i + 2] == ':') read = inlineField(s, i);
            else if (c == '|' || c == ':' || (c == '[' && (next == '|' || isDigit(next)))) read = bar(s, i);
            else if (c == '>' || c == '<') read = broken(s, i);
            else if (c == '-') { read = tie(); ++i; }
            else if (c == 'z' || c == 'x' || c == 'Z') read = rest(s, i);
            else if (c == '[' || c == '^' || c == '_' || c == '=' || isNoteLetter(c)) read = group(s, i);
            else if (c == '&') read = refuse("voice overlays (&) are not supported");
            else if (c == '.' || c == '~' || (c >= 'H' && c <= 'W') || (c >= 'h' && c <= 'w')) { countLeftOut("decoration(s)"); ++i; }
            else read = refuse(std::string("'") + c + "' is not ABC notation this import reads");
            if (!read) return false;
        }
        return true;
    }

    bool skipTo(std::string_view s, std::size_t& i, char close, const char* what) {
        const std::size_t end = s.find(close, i + 1);
        if (end == std::string_view::npos) return refuse(std::string("the sign ") + s[i] + " has no matching " + close);
        countLeftOut(what);
        i = end + 1;
        return true;
    }

    bool inlineField(std::string_view s, std::size_t& i) {
        const std::size_t end = s.find(']', i);
        if (end == std::string_view::npos) return refuse("a field in the music without ']'");
        if (!field(s[i + 1], trimmed(s.substr(i + 3, end - i - 3)), true)) return false;
        i = end + 1;
        return true;
    }

    // What follows a note: "2", "/", "//", "/4", "3/2". Scales `length`.
    bool lengthSuffix(std::string_view s, std::size_t& i, std::int64_t& length) {
        std::int64_t n = 1, d = 1;
        if (i < s.size() && isDigit(s[i]) && (!number(s, i, n) || n == 0)) return refuse("cannot read the note length");
        if (i < s.size() && s[i] == '/') {
            ++i;
            if (i < s.size() && isDigit(s[i])) {
                if (!number(s, i, d) || d == 0) return refuse("cannot read the note length");
            } else {
                d = 2;
                while (i < s.size() && s[i] == '/' && d <= kMaxNumber) { d *= 2; ++i; }
            }
        }
        return scaledAt(here(), scale(length, n, d));
    }

    // One note letter with accidental, octave marks and length.
    bool note(std::string_view s, std::size_t& i, Voice& v, SymbolNote& out) {
        std::optional<int> accidental;
        for (; i < s.size() && (s[i] == '^' || s[i] == '_' || s[i] == '='); ++i) {
            const int step = s[i] == '^' ? 1 : s[i] == '_' ? -1 : 0;
            if (accidental && (step == 0 || *accidental != step)) return refuse("cannot read the accidental");
            accidental = accidental.value_or(0) + step;
        }
        if (accidental && i < s.size() && (isDigit(s[i]) || s[i] == '/')) return refuse("microtones are not supported");
        if (i >= s.size() || !isNoteLetter(s[i])) return refuse("expected a note letter");
        const bool high = s[i] >= 'a';
        const std::size_t letter = kLetters.find(high ? static_cast<char>(s[i] - 'a' + 'A') : s[i]);
        ++i;
        int octave = high ? 5 : 4;
        for (; i < s.size() && (s[i] == '\'' || s[i] == ',') && std::abs(octave) < 20; ++i) octave += s[i] == '\'' ? 1 : -1;
        const Degree degree(static_cast<int>(letter), octave);
        const int natural = (octave + 1) * 12 + kSemitones[letter];
        if (accidental) v.accidentals[degree] = *accidental;
        const auto inBar = v.accidentals.find(degree);
        const auto held = v.tiedPitch.find(degree);
        if (inBar != v.accidentals.end()) out.pitch = natural + inBar->second;
        else if (held != v.tiedPitch.end()) out.pitch = held->second;
        else out.pitch = natural + v.signature[letter];
        v.lastNotes.emplace_back(degree, out.pitch);
        out.length = v.unit;
        return lengthSuffix(s, i, out.length);
    }

    // A note or a [chord]. A chord lasts as long as its first note.
    bool group(std::string_view s, std::size_t& i) {
        Voice& v = active();
        Symbol symbol;
        symbol.place = here();
        v.lastNotes.clear();
        const bool chord = s[i] == '[';
        if (chord) ++i;
        do {
            column_ = static_cast<int>(i) + 1;
            if (!countWritten()) return false;
            if (symbol.notes.size() == kMaxChordNotes) return refuse("a chord of more than " + std::to_string(kMaxChordNotes) + " notes");
            SymbolNote n;
            n.place = here();
            if (!note(s, i, v, n)) return false;
            if (chord && i < s.size() && s[i] == '-') { n.tied = true; ++i; }
            symbol.notes.push_back(std::move(n));
        } while (chord && i < s.size() && s[i] != ']');
        if (chord) {
            if (i >= s.size()) return refuse("a chord without ']'");
            const std::size_t suffix = ++i;
            for (SymbolNote& n : symbol.notes) {
                i = suffix;
                if (!lengthSuffix(s, i, n.length)) return false;
            }
        }
        symbol.length = symbol.notes.front().length;
        v.tiedPitch.clear();
        for (std::size_t k = 0; k < symbol.notes.size(); ++k)
            if (symbol.notes[k].tied) v.tiedPitch[v.lastNotes[k].first] = v.lastNotes[k].second;
        return add(v, std::move(symbol));
    }

    bool rest(std::string_view s, std::size_t& i) {
        if (!countWritten()) return false;
        Voice& v = active();
        Symbol symbol;
        symbol.place = here();
        const bool wholeBars = s[i++] == 'Z';
        symbol.length = wholeBars ? barLength_ : v.unit;
        if (!lengthSuffix(s, i, symbol.length)) return false;
        v.tiedPitch.clear();
        if (!wholeBars) return add(v, std::move(symbol));
        v.symbols.push_back(std::move(symbol));  // whole bars take no tuplet or broken rhythm
        v.canBreak = false;
        return true;
    }

    bool add(Voice& v, Symbol symbol) {
        Scaled result = Scaled::Ok;
        if (v.tupletLeft > 0) {
            --v.tupletLeft;
            result = scaleSymbol(symbol, v.tupletQ, v.tupletP);
        }
        if (v.brokenNext != 0 && result == Scaled::Ok) result = breakRhythm(symbol, v.brokenNext);
        v.brokenNext = 0;
        if (!scaledAt(symbol.place, result)) return false;
        v.symbols.push_back(std::move(symbol));
        v.canBreak = true;
        return true;
    }

    bool broken(std::string_view s, std::size_t& i) {
        const char c = s[i];
        int steps = 0;
        for (; i < s.size() && s[i] == c; ++i) ++steps;
        Voice& v = active();
        if (!v.canBreak || steps > 3) return refuse("broken rhythm needs a note on both sides and at most three marks");
        if (!scaledAt(here(), breakRhythm(v.symbols.back(), c == '>' ? -steps : steps))) return false;
        v.brokenNext = c == '>' ? steps : -steps;
        v.canBreak = false;
        return true;
    }

    bool tie() {
        Voice& v = active();
        if (!v.canBreak || v.symbols.back().notes.empty()) return refuse("a tie needs a note in front");
        std::vector<SymbolNote>& notes = v.symbols.back().notes;
        if (std::all_of(notes.begin(), notes.end(), [](const SymbolNote& n) { return n.tied; })) return true;  // a repeated "-" adds nothing
        for (SymbolNote& n : notes) n.tied = true;
        for (const auto& [degree, pitch] : v.lastNotes) v.tiedPitch[degree] = pitch;
        return true;
    }

    // "(3", "(3:2", "(3:2:4": p notes in the time of q, for the next r notes.
    bool tuplet(std::string_view s, std::size_t& i) {
        ++i;
        std::int64_t p = 0;
        if (!number(s, i, p) || p < 2 || p > 9) return refuse("a tuplet needs 2 to 9 notes");
        static constexpr std::array<std::int64_t, 10> kInTimeOf = {0, 0, 3, 2, 3, 0, 2, 0, 3, 0};  // 5, 7 and 9 follow the metre
        std::int64_t q = kInTimeOf[static_cast<std::size_t>(p)], r = p;
        if (q == 0) q = compound_ ? 3 : 2;
        for (std::int64_t* value : {&q, &r}) {
            if (i >= s.size() || s[i] != ':') break;
            ++i;
            if (i < s.size() && isDigit(s[i]) && (!number(s, i, *value) || *value == 0)) return refuse("cannot read the tuplet");
        }
        Voice& v = active();
        v.tupletP = p;
        v.tupletQ = q;
        v.tupletLeft = static_cast<int>(r);
        return true;
    }

    // Bar lines, repeats and endings: "|", "||", "|]", "[|", "|:", ":|", "::", ":|2", "[1".
    bool bar(std::string_view s, std::size_t& i) {
        if (!countWritten()) return false;
        Symbol symbol;
        symbol.isBar = true;
        symbol.place = here();
        std::string line;
        if (s[i] == '[') {
            ++i;
            if (s[i] == '|') line = "[";
        }
        while (i < s.size() && (s[i] == '|' || s[i] == ':' || (s[i] == ']' && !line.empty()))) line += s[i++];
        symbol.line = !line.empty();
        if (line == "::") {
            symbol.endRepeat = symbol.startRepeat = true;
        } else if (symbol.line) {
            const std::size_t first = line.find_first_not_of(':'), last = line.find_last_not_of(':');
            if (first == std::string::npos) return refuse("cannot read the bar line '" + line + "'");
            if (first > 1 || line.size() - 1 - last > 1) return refuse("repeats of more than two times are not supported");
            symbol.endRepeat = first == 1;
            symbol.startRepeat = last + 1 < line.size();
        }
        symbol.maySplitBar = line != "|";
        if (i < s.size() && isDigit(s[i])) {
            std::int64_t n = 0;
            if (!number(s, i, n) || n < 1 || n > 2 || (i < s.size() && (s[i] == ',' || s[i] == '-'))) return refuse("only the endings 1 and 2 are supported");
            symbol.ending = static_cast<int>(n);
        }
        Voice& v = active();
        if (v.brokenNext != 0) return refuse("broken rhythm needs a note on both sides");
        if (symbol.line) v.accidentals.clear();
        v.canBreak = false;
        v.symbols.push_back(std::move(symbol));
        return true;
    }

    // ---- play order ----
    struct Played {
        std::int64_t start = 0, length = 0;
        const SymbolNote* note = nullptr;
    };

    // The short first bar: the music before the first bar line, when it is shorter than the metre and more follows.
    std::int64_t pickupLength() const {
        for (const Voice& v : voices_) {
            std::int64_t time = 0;
            for (std::size_t i = 0; i < v.symbols.size(); ++i) {
                const Symbol& symbol = v.symbols[i];
                if (!symbol.isBar) time = std::min(time + symbol.length, barLength_);  // only "shorter than a bar" matters
                if (!symbol.isBar || !symbol.line || time == 0) continue;
                const bool more = std::any_of(v.symbols.begin() + static_cast<std::ptrdiff_t>(i), v.symbols.end(), [](const Symbol& x) { return !x.isBar; });
                return time < barLength_ && more ? time : 0;
            }
        }
        return 0;
    }

    // Writes the voice out in play order: repeats twice, endings 1 and 2, tied notes joined, bars checked. A ":|" without a
    // "|:" goes back to the last repeat sign or double bar (ABC 2.1, section 4.8). A second ending lasts to "||", ":|",
    // "|]" or "[|" (section 4.10) or to a new first ending, not to a plain "|". A ":|" that closes it repeats nothing.
    bool play(const Voice& v, std::int64_t pickup, std::vector<Played>& out) {
        const std::vector<Symbol>& symbols = v.symbols;
        std::size_t last = 0;  // the last note, chord or rest; the bar after it may be short
        for (std::size_t i = 0; i < symbols.size(); ++i)
            if (!symbols[i].isBar) last = i;
        std::map<int, std::size_t> held;  // pitch -> index in out of a note tied to the next one
        std::int64_t time = 0;
        std::size_t i = 0, repeatStart = 0;
        bool secondTime = false, opened = false, inSecondEnding = false;
        while (i < symbols.size()) {
            const Symbol& symbol = symbols[i];
            if (!symbol.isBar) {
                played_ += std::max<std::size_t>(1, symbol.notes.size());  // a rest counts as one
                if (played_ > kMaxNotes)
                    return refuseAt(symbol.place, "more than " + std::to_string(kMaxNotes) + " notes and rests when the repeats are written out");
                if (symbol.length > kMaxLength - time) return refuseTooLong(symbol.place);
                std::map<int, std::size_t> heldNext;
                for (const SymbolNote& n : symbol.notes) {
                    const auto from = held.find(n.pitch);
                    std::size_t index = out.size();
                    if (from != held.end() && out[from->second].start + out[from->second].length == time) {
                        index = from->second;
                        if (n.length > kMaxLength - out[index].length) return refuseTooLong(n.place);
                        out[index].length += n.length;
                    } else {
                        out.push_back({time, n.length, &n});
                    }
                    if (n.tied) heldNext[n.pitch] = index;
                }
                held = std::move(heldNext);
                time += symbol.length;
                ++i;
                continue;
            }
            if (symbol.line && !symbol.maySplitBar && time > 0 && (time - pickup) % barLength_ != 0 && i < last)
                return refuseAt(symbol.place, "the bar before this line does not fill the metre " + std::to_string(table_.meterNumerator) + "/" +
                                                  std::to_string(table_.meterDenominator));
            if (symbol.endRepeat && !secondTime && !inSecondEnding) {
                secondTime = true;
                i = repeatStart;
                continue;
            }
            if (symbol.ending == 1 && secondTime) {
                ++i;
                while (i < symbols.size() && !symbols[i].endRepeat) ++i;
                if (i == symbols.size()) return refuseAt(symbol.place, "the first ending has no repeat sign at its end");
                secondTime = false;
                inSecondEnding = symbols[i].ending == 2;
                opened = symbols[i].startRepeat;
                repeatStart = ++i;
                continue;
            }
            ++i;
            const bool doubleBar = symbol.line && symbol.maySplitBar;  // repeat signs too
            if (symbol.ending == 2) inSecondEnding = true;
            else if (doubleBar || symbol.ending == 1) inSecondEnding = false;
            if (symbol.endRepeat || symbol.startRepeat || (doubleBar && !secondTime && !opened)) {
                secondTime = false;
                opened = symbol.startRepeat;
                repeatStart = i;
            }
        }
        return true;
    }

    bool finish() {
        const std::int64_t pickup = pickupLength();
        std::vector<std::vector<Played>> played;
        std::int64_t shared = std::gcd(kFinePerQuarter, pickup);  // divides every start and length
        std::size_t notes = 0;
        for (const Voice& v : voices_) {
            std::vector<Played> events;
            if (v.brokenNext != 0 || v.tupletLeft > 0) return refuseAt(v.place, "voice " + v.id + " ends inside a tuplet or broken rhythm");
            if (!play(v, pickup, events)) return false;
            for (const Played& e : events) shared = std::gcd(std::gcd(shared, e.start), e.length);
            notes += events.size();
            played.push_back(std::move(events));
        }
        if (notes == 0) return refuseAt(tuneEnd_ ? *tuneEnd_ : here(), "the tune has no notes");

        for (std::int64_t ppq : {480, 1440, 3360, 4320, 30240}) {  // the coarsest grid that holds the tune; MGL refuses the last
            table_.ppq = ppq;
            if (shared % (kFinePerQuarter / ppq) == 0) break;
        }
        const std::int64_t perTick = kFinePerQuarter / table_.ppq;
        table_.pickup = pickup / perTick;
        if (tempoNumber_)
            table_.quartersPerMinute = *tempoNumber_ * static_cast<double>(tempoBeat_ != 0 ? tempoBeat_ : unit_) / static_cast<double>(kFinePerQuarter);
        for (std::size_t i = 0; i < voices_.size(); ++i) {
            TableVoice voice;
            voice.name = voices_[i].name;
            voice.place = voices_[i].place;
            for (const Played& e : played[i]) {
                TableNote n;
                n.start = e.start / perTick;
                n.length = e.length / perTick;
                n.pitch = e.note->pitch;
                n.place = e.note->place;
                voice.notes.push_back(std::move(n));
            }
            table_.voices.push_back(std::move(voice));
        }
        for (const auto& [what, entry] : leftOut_) {
            Diagnostic d;
            d.severity = Severity::Note;
            d.code = "mgl.import.left_out";
            d.message = std::to_string(entry.first) + " " + what + " left out, first in line " + std::to_string(entry.second);
            d.location.line = entry.second;
            d.location.column = 1;
            sink_.report(std::move(d));
        }
        return true;
    }
};

}  // namespace

bool readAbc(std::string_view text, NoteTable& table, DiagnosticSink& sink) { return AbcReader(table, sink).read(text); }

}  // namespace mg::mgl
