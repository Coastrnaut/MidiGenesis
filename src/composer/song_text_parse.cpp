// MG-3545: see song_text_parse.h. Each function here has its counterpart of the same purpose in `build_song.py`; where
// the order of two checks decides what stays in the song after a mistake, the order is kept.
#include "song_text_parse.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>

namespace mg::songtext {

namespace {

using Kind = Mistake::Kind;
[[noreturn]] void wrong(std::string what) { throw Mistake{Kind::Rule, std::move(what)}; }
[[noreturn]] void badValue(std::string what) { throw Mistake{Kind::Value, std::move(what)}; }

constexpr int kLongestPattern = 64;    // bars that BAR and BARS accept
constexpr int kLongestSection = 200;   // bars
constexpr int kMostRepeats = 64;       // of one repetition
constexpr int kDeepestRepeats = 100;   // repetitions inside repetitions
constexpr int kLargestMetre = 64;      // beats of one bar, the limit of the score
constexpr double kLongest = 100'000;   // steps of a note, a gesture or a unit; far more than any song has
constexpr std::size_t kRemarkWork = 1'000, kNoteWork = 10;  // steps that one remark, or one written-out note, counts for

// ---------------------------------------------------------------- text helpers

bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\v' || c == '\f' || c == '\r' || c == '\n'; }
bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isLetter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool startsWith(std::string_view s, std::string_view head) { return s.substr(0, head.size()) == head; }

std::string_view strip(std::string_view s) {
    while (!s.empty() && isSpace(s.front())) s.remove_prefix(1);
    while (!s.empty() && isSpace(s.back())) s.remove_suffix(1);
    return s;
}
std::string_view stripQuotes(std::string_view s) {
    while (!s.empty() && s.front() == '"') s.remove_prefix(1);
    while (!s.empty() && s.back() == '"') s.remove_suffix(1);
    return s;
}
std::vector<std::string> words(std::string_view s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && isSpace(s[i])) ++i;
        const std::size_t from = i;
        while (i < s.size() && !isSpace(s[i])) ++i;
        if (i > from) out.emplace_back(s.substr(from, i - from));
    }
    return out;
}
std::vector<std::string> splitAt(std::string_view s, char at) {
    std::vector<std::string> out(1);
    for (char c : s) {
        if (c == at) out.emplace_back();
        else out.back() += c;
    }
    return out;
}
// The text before and after the first `mark`; `found` says whether it is there.
struct Halves {
    std::string_view before, after;
    bool found = false;
};
Halves cutAt(std::string_view s, std::string_view mark) {
    const auto at = s.find(mark);
    if (at == std::string_view::npos) return {s, {}, false};
    return {s.substr(0, at), s.substr(at + mark.size()), true};
}
std::string replaced(std::string_view s, char from, char to) {
    std::string out(s);
    std::replace(out.begin(), out.end(), from, to);
    return out;
}
std::string without(std::string_view s, std::string_view leaveOut) {
    std::string out;
    for (char c : s)
        if (leaveOut.find(c) == std::string_view::npos) out += c;
    return out;
}
bool onlyFrom(std::string_view s, std::string_view allowed) { return s.find_first_not_of(allowed) == std::string_view::npos; }
std::string shortNumber(double v) {
    char buffer[40];
    std::snprintf(buffer, sizeof buffer, "%g", v);
    return buffer;
}
bool allDigits(std::string_view s) { return !s.empty() && std::all_of(s.begin(), s.end(), isDigit); }

int wholeNumber(std::string_view text) {
    std::string_view s = strip(text);
    const bool negative = !s.empty() && s.front() == '-';
    if (!s.empty() && (s.front() == '-' || s.front() == '+')) s.remove_prefix(1);
    if (!allDigits(s) || s.size() > 8) badValue("not a whole number: " + std::string(text));
    int v = 0;
    for (char c : s) v = v * 10 + (c - '0');
    return negative ? -v : v;
}

// Reads digits from `s` at `i`; false when there is none.
bool digitsAt(std::string_view s, std::size_t& i) {
    const std::size_t from = i;
    while (i < s.size() && isDigit(s[i])) ++i;
    return i > from;
}

// "3", "0.5" or "4/3"
double number(std::string_view s) {
    std::size_t i = !s.empty() && s[0] == '-' ? 1 : 0;
    bool good = digitsAt(s, i);
    if (good && i < s.size() && s[i] == '.') good = digitsAt(s, ++i);
    const std::size_t top = i;
    if (good && i < s.size() && s[i] == '/') good = digitsAt(s, ++i);
    if (!good || i != s.size() || s.size() > 40) wrong("not a number: " + std::string(s));
    const double a = std::strtod(std::string(s.substr(0, top)).c_str(), nullptr);
    const double b = top == s.size() ? 1.0 : std::strtod(std::string(s.substr(top + 1)).c_str(), nullptr);
    if (b == 0) throw Mistake{Kind::Division, "a number divided by 0: " + std::string(s)};
    return a / b;
}

// A length in steps or a unit: above 0 and not longer than any song.
double lengthOf(std::string_view s, const char* name) {
    const double v = number(s);
    if (v <= 0) wrong(std::string(name) + " must be above 0");
    if (v > kLongest) wrong(std::string(name) + " is too long: " + std::string(s) + " (at most " + shortNumber(kLongest) + ")");
    return v;
}

using Options = std::map<std::string, std::string>;
Options options(const std::vector<std::string>& from, const std::set<std::string>& allowed) {
    Options out;
    for (const auto& w : from) {
        const Halves h = cutAt(w, "=");
        if (!h.found || !allowed.count(std::string(h.before))) {
            std::string known;
            for (const auto& a : allowed) known += (known.empty() ? "" : " ") + a;
            wrong("unknown option '" + w + "' (known: " + known + ")");
        }
        out[std::string(h.before)] = std::string(h.after);
    }
    return out;
}
std::string optionOr(const Options& o, const std::string& key, const std::string& otherwise) {
    const auto it = o.find(key);
    return it == o.end() ? otherwise : it->second;
}

Metre metreOf(std::string_view x) {
    if (x.find('+') != std::string_view::npos) {  // 5/8+6/8 is one bar of 11/8
        int sum = 0;
        bool even = true;
        for (const auto& part : splitAt(x, '+')) {
            const int steps = stepsIn(metreOf(part));
            sum += steps;
            even = even && steps % 2 == 0;
            if (sum > 2 * kLargestMetre) wrong("a bar of more than 64 beats: " + std::string(x));
        }
        const Metre m = even ? Metre{sum / 2, 8} : Metre{sum, 16};
        if (m.first > kLargestMetre) wrong("a bar of more than 64 beats: " + std::string(x));
        return m;
    }
    const Halves h = cutAt(x, "/");
    const bool lower = h.after == "2" || h.after == "4" || h.after == "8" || h.after == "16";
    if (!allDigits(h.before) || !lower) wrong("a metre looks like 7/8: " + std::string(x));
    const int beats = h.before.size() > 3 ? 0 : wholeNumber(h.before);
    if (beats < 1 || beats > kLargestMetre) wrong("a bar has 1 to 64 beats: " + std::string(x));
    return {beats, wholeNumber(h.after)};
}

// ---------------------------------------------------------------- repetitions

// Writes out every innermost "(A B)x3" once; "(A B)" without a number counts once. Between the copies stands `between`.
std::string repeatOnce(std::string_view s, std::string_view between, std::size_t maxBytes, Work& work) {
    std::string out;
    const auto tooLong = [&] {
        work.add(out.size());
        wrong("the line is too long when its repetitions are written out");
    };
    std::size_t i = 0;
    while (i < s.size()) {
        const auto close = s[i] == '(' ? s.find_first_of("()", i + 1) : std::string_view::npos;
        if (close != std::string_view::npos && s[close] == ')') {
            std::size_t x = close + 1;
            while (x < s.size() && isSpace(s[x])) ++x;
            std::size_t end = x + 1;
            int times = 1;
            if (x < s.size() && s[x] == 'x' && digitsAt(s, end)) {
                const auto digits = s.substr(x + 1, end - x - 1);
                times = digits.size() > 3 ? kMostRepeats : std::min(kMostRepeats, wholeNumber(digits));
            } else {
                end = close + 1;
            }
            const auto inner = s.substr(i + 1, close - i - 1);
            for (int n = 0; n < times; ++n) {
                if (n > 0) out += between;
                out += inner;
                if (out.size() > maxBytes) tooLong();
            }
            i = end;
            continue;
        }
        out += s[i++];
        if (out.size() > maxBytes) tooLong();
    }
    work.add(out.size());
    return out;
}
// All repetitions, from the inside out.
std::string expand(std::string_view text, std::size_t maxBytes, Work& work) {
    std::string now(text);
    for (int depth = 0; depth < kDeepestRepeats; ++depth) {
        std::string next = repeatOnce(now, " ", maxBytes, work);
        if (next == now) return now;
        now = std::move(next);
    }
    wrong("too many repetitions inside each other");
}

// ---------------------------------------------------------------- notes

constexpr int kNoNote = -1000;

// "Eb2" at the start of `s`, or kNoNote. `end` is the place after it.
int pitchAt(std::string_view s, std::size_t& end) {
    static constexpr int kNatural[] = {9, 11, 0, 2, 4, 5, 7};  // A to G
    if (s.empty() || s[0] < 'A' || s[0] > 'G') return kNoNote;
    int p = kNatural[s[0] - 'A'];
    std::size_t i = 1;
    if (i < s.size() && (s[i] == '#' || s[i] == 'b')) p += s[i++] == '#' ? 1 : -1;
    const bool below = i < s.size() && s[i] == '-';
    if (below) ++i;
    if (i >= s.size() || !isDigit(s[i])) return kNoNote;
    const int octave = below ? -(s[i] - '0') : s[i] - '0';
    end = i + 1;
    return 12 * (octave + 1) + p;
}
int checkedPitch(int p, std::string_view name) {
    if (p == kNoNote) wrong("cannot read note '" + std::string(name) + "'");
    if (p < 0 || p > 127) wrong("note out of range: " + std::string(name));
    return p;
}
int onePitch(std::string_view name) {
    std::size_t end = 0;
    const int p = pitchAt(name, end);
    return checkedPitch(end == name.size() ? p : kNoNote, name);
}

constexpr std::string_view kMarks = "!~/\\'";

struct NoteWord {
    bool rest = false;
    std::vector<int> pitches;
    std::string marks;
};

NoteWord noteWord(std::string_view word) {
    NoteWord out;
    out.rest = word == "." || word == "r";
    if (out.rest) return out;
    if (startsWith(word, "[")) {
        const auto close = word.find(']');
        if (close == std::string_view::npos || !onlyFrom(word.substr(close + 1), kMarks)) wrong("cannot read " + std::string(word));
        for (const auto& name : words(word.substr(1, close - 1))) out.pitches.push_back(onePitch(name));
        out.marks = word.substr(close + 1);
        return out;
    }
    struct Shape {
        const char* name;
        std::vector<int> above;
    };
    static const std::vector<Shape> kShapes = {{"++", {0, 7, 12}}, {"+", {0, 7}}, {"t", {0, 6}}, {"o", {0, 12}},
                                               {"f", {0, 5}},      {"m", {0, 3, 7}}, {"M", {0, 4, 7}}, {"", {0}}};
    std::size_t end = 0;
    const int root = pitchAt(word, end);
    const std::string_view tail = word.substr(end);
    const auto shape = std::find_if(kShapes.begin(), kShapes.end(), [&](const Shape& s) { return startsWith(tail, s.name); });
    const std::string_view marks = tail.substr(std::string_view(shape->name).size());
    if (root == kNoNote || !onlyFrom(marks, kMarks)) wrong("cannot read note '" + std::string(word) + "'");
    checkedPitch(root, word);
    for (int above : shape->above) out.pitches.push_back(root + above);
    out.marks = marks;
    return out;
}

// Words; a chord in square brackets is one word although it holds spaces.
std::vector<std::string> noteTokens(std::string_view s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < s.size()) {
        if (isSpace(s[i])) {
            ++i;
            continue;
        }
        const std::size_t from = i;
        const auto close = s[i] == '[' ? s.find(']', i) : std::string_view::npos;
        if (close != std::string_view::npos) i = close + 1;
        while (i < s.size() && !isSpace(s[i])) ++i;
        out.emplace_back(s.substr(from, i - from));
    }
    return out;
}

// Note names, also [D3 A3 F4] and D2*4.
std::vector<NoteWord> noteWords(std::string_view text, std::size_t maxBytes, Work& work) {
    std::vector<NoteWord> out;
    for (const auto& token : noteTokens(expand(text, maxBytes, work))) {
        const Halves h = cutAt(token, "*");
        const NoteWord one = noteWord(h.before);
        std::size_t times = 1;
        if (h.found) {
            if (!allDigits(h.after)) wrong("cannot read " + token);
            times = h.after.size() > 8 ? maxBytes + 1 : static_cast<std::size_t>(wholeNumber(h.after));
        }
        if (out.size() + times > maxBytes) wrong("too many notes in one line");
        work.add(times * (kNoteWork + one.pitches.size()));
        out.insert(out.end(), times, one);
    }
    return out;
}

int accents(std::string_view marks) { return 10 * static_cast<int>(std::count(marks.begin(), marks.end(), '!')); }

// ---------------------------------------------------------------- drums and parts

enum : int { Kick, Snare, Hats, Cymbals, Toms, Machine, Metal, Impact };
struct Drum {
    const char* name;
    int pitch;
    int lane;
};
constexpr Drum kDrums[] = {
    {"kick", 36, Kick},        {"kick2", 35, Kick},      {"snare", 38, Snare},        {"snare2", 40, Snare},
    {"rim", 37, Snare},        {"clap", 39, Snare},      {"hat", 42, Hats},           {"pedal", 44, Hats},
    {"open", 46, Hats},        {"crash", 49, Cymbals},   {"crash2", 57, Cymbals},     {"china", 52, Cymbals},
    {"ride", 51, Cymbals},     {"ridebell", 53, Cymbals}, {"splash", 55, Cymbals},    {"tom1", 50, Toms},
    {"tom2", 48, Toms},        {"tom3", 47, Toms},       {"tom4", 45, Toms},          {"tom5", 43, Toms},
    {"tom6", 41, Toms},        {"cowbell", 56, Machine}, {"tri", 80, Machine},        {"triopen", 81, Machine},
    {"agogo", 67, Machine},    {"agogolow", 68, Machine}, {"block", 76, Machine},     {"blocklow", 77, Machine},
    {"cabasa", 69, Machine},   {"shaker", 70, Machine},  {"tamb", 54, Machine},       {"vibra", 58, Machine}};
int drumPitch(std::string_view name) {
    for (const auto& d : kDrums)
        if (name == d.name) return d.pitch;
    return -1;
}
int drumLoudness(char c) { return c == 'X' ? 120 : c == 'x' ? 94 : c == 'o' ? 72 : c == 'g' ? 40 : 0; }
int noteLoudness(char c) { return c == 'X' ? 112 : c == 'O' ? 104 : c == 'x' ? 90 : c == 'o' ? 72 : 46; }

std::string kindOfPart(std::string_view part) {
    if (part == "KIT" || isDrumLane(laneIndex(part))) return "drums";
    if (part == "ANVIL") return "anvil";
    return startsWith(part, "GT") ? "guitar" : "notes";
}

// Two-letter lane names of the older format; empty when `name` is none.
std::string olderLaneName(const std::string& name) {
    static const std::map<std::string, std::string> kOlder = {
        {"KT", "KIT"},   {"MT", "ANVIL"}, {"BA", "BASS"},    {"SB", "SUB"},   {"SQ", "SEQ"},   {"GL", "GTL"},  {"GR", "GTR"},
        {"GW", "GTW"},   {"GS", "GTS"},   {"GC", "CLEAN"},   {"LD", "LEAD"},  {"LH", "LEAD2"}, {"AR", "ARP"},  {"ST", "STAB"},
        {"PD", "PAD"},   {"CH", "CHOIR"}, {"SR", "STRINGS"}, {"PB", "PIANO"}, {"DR", "DRONE"}, {"RI", "RISE"}};
    return optionOr(kOlder, name, "");
}

// The lanes that suit a General MIDI sound, the best one first (older format).
std::vector<std::string> lanesForSound(int sound) {
    struct Row {
        int from, to;
        const char* lanes;
    };
    static constexpr Row kRows[] = {
        {24, 28, "CLEAN GTS"},     {29, 31, "GTS GTW CLEAN"},     {32, 37, "BASS SUB"},          {38, 39, "SEQ SUB"},
        {80, 87, "LEAD LEAD2 STAB ARP"}, {52, 54, "CHOIR PAD STRINGS"}, {91, 91, "CHOIR PAD STRINGS"}, {48, 51, "STRINGS PAD"},
        {40, 45, "STRINGS LEAD2"}, {88, 95, "PAD DRONE ARP"},     {96, 103, "ARP DRONE PIANO"},  {0, 23, "PIANO ARP CLEAN"},
        {55, 63, "STAB LEAD2 LEAD"}, {119, 122, "RISE DRONE"},    {112, 118, "METAL IMPACT"}};
    std::vector<std::string> out = {"LEAD2", "STAB", "ARP"};
    const auto row = std::find_if(std::begin(kRows), std::end(kRows), [&](const Row& r) { return sound >= r.from && sound <= r.to; });
    if (row != std::end(kRows)) out = words(row->lanes);
    for (const auto& l : lanes())
        if (kindOfPart(l.code) == "notes") out.push_back(l.code);
    return out;
}

int pitchClassOfName(const std::string& name) {
    static const std::map<std::string, int> kNames = {
        {"C", 0},  {"B#", 0}, {"C#", 1}, {"Db", 1}, {"D", 2},  {"D#", 3}, {"Eb", 3},  {"E", 4},   {"Fb", 4}, {"F", 5},  {"E#", 5},
        {"F#", 6}, {"Gb", 6}, {"G", 7},  {"G#", 8}, {"Ab", 8}, {"A", 9},  {"A#", 10}, {"Bb", 10}, {"B", 11}, {"Cb", 11}};
    const auto it = kNames.find(name);
    return it == kNames.end() ? -1 : it->second;
}

// Whole bars that `steps` fill, at least one. Compared in thousandths of a step.
int barsFilled(double steps, int size) {
    const auto used = static_cast<long long>(std::nearbyint(steps * 1000));
    const long long bar = static_cast<long long>(size) * 1000;
    return static_cast<int>(std::max<long long>(1, (used + bar - 1) / bar));
}

// ---------------------------------------------------------------- the reader

class Parser {
public:
    Parser(Sheet& sheet, const Limits& limits) : sheet_(sheet), limits_(limits) {}

    void readAll() {
        bool finished = false;
        for (std::size_t i = 0; i < sheet_.lines.size() && !finished; ++i) {
            const int n = static_cast<int>(i) + 1;
            const std::string_view line = withoutComment(sheet_.lines[i]);
            if (line.empty() || startsWith(line, "```") || line[0] == '#') continue;
            finished = isEnd(line);
            if (finished) continue;
            try {
                if (line.size() > limits_.maxLineBytes) wrong("the line is too long");
                readLine(n, line);
                ++sheet_.statements;
            } catch (const Mistake& m) {
                sheet_.say(n, true, m.what);
            }
        }
        if (!finished) sheet_.say(0, false, "no END OF SONG line: the text may be cut off");
    }

private:
    static bool isEnd(std::string_view line) {
        std::string upper(line);
        for (char& c : upper)
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        return upper == "END OF SONG";
    }
    // A comment starts with //, ; or "# " at the start of the line or after a space.
    static std::string_view withoutComment(std::string_view s) {
        for (std::size_t i = 0; i < s.size(); ++i) {
            if (i > 0 && !isSpace(s[i - 1])) continue;
            const bool hash = s[i] == '#' && i + 1 < s.size() && isSpace(s[i + 1]);
            if (startsWith(s.substr(i), "//") || s[i] == ';' || hash) return strip(s.substr(0, i));
        }
        return strip(s);
    }

    void readLine(int n, std::string_view line) {
        const Halves h = cutAt(line, " ");
        const std::string word(h.before);
        const std::string_view rest = strip(h.after);
        if (word == "SONG") sheet_.title = stripQuotes(rest);
        else if (word == "TEMPO" && !inSection_) sheet_.tempo = speed(rest);
        else if (word == "METRE" && !inSection_) sheet_.metre = metreOf(rest);
        else if (word == "SEED") readSeed(rest);
        else if (word == "KEY") readKey(n, rest);
        else if (word == "PART") readOlderPart(n, rest);
        else if (word == "SOUND") readSound(n, rest);
        else if (word == "LAYER") readLayer(n, rest);
        else if (word == "PAT" || word == "SECTION") {
            inPattern_ = inSection_ = false;
            if (word == "PAT") readPattern(n, rest);
            else readSection(rest);
        } else if (inSection_) sectionLine(n, word, rest);
        else if (inPattern_) patternLine(n, word, rest);
        else wrong("line outside a PAT or SECTION");
    }

    // ------------------------------------------------ header

    static double speed(std::string_view text) {
        const double v = number(text);
        if (v < 20 || v > 400) wrong("the tempo must be 20 to 400");
        return v;
    }
    void readSeed(std::string_view rest) {
        std::string_view digits = rest;
        if (startsWith(digits, "-") || startsWith(digits, "+")) digits.remove_prefix(1);  // the sign makes no difference
        if (!allDigits(digits) || digits.size() > 18) badValue("SEED needs a whole number of at most 18 digits");
        sheet_.seed = 0;
        for (char c : digits) sheet_.seed = sheet_.seed * 10 + static_cast<std::uint64_t>(c - '0');
    }
    void readKey(int n, std::string_view rest) {
        std::set<int> scale;
        const auto names = words(rest);
        for (const auto& name : names) scale.insert(pitchClassOfName(name));
        if (names.size() < 5 || scale.count(-1)) {
            sheet_.say(n, true, "KEY needs the notes of the scale, for example KEY D Eb F G A Bb C");
            return;
        }
        sheet_.scale.assign(scale.begin(), scale.end());
        sheet_.tonic = pitchClassOfName(names[0]);
        sheet_.keyLine = n;
    }
    void readSound(int n, std::string_view rest) {
        const auto w = words(rest);
        if (w.empty()) badValue("SOUND needs a lane and a sound");
        if (laneIndex(w[0]) < 0 && w[0] != "KIT") wrong("unknown lane " + w[0]);
        std::map<std::string, int> values;
        std::size_t next = 1;
        if (w.size() > 1 && w[1].find('=') == std::string::npos) {
            values["program"] = wholeNumber(w[1]);
            next = 2;
        }
        for (const auto& [key, value] : options({w.begin() + static_cast<std::ptrdiff_t>(next), w.end()}, {"vol", "pan", "rev", "cho"}))
            values[key] = wholeNumber(value);
        for (const auto& [key, value] : values)
            if (value < 0 || value > 127) wrong("values go from 0 to 127");
        if (values.erase("rev") + values.erase("cho") > 0) sheet_.say(n, false, "rev and cho are only for the preview of the text tools; the song does not hold them");
        setSound(lanesOf(w[0]), values);
    }
    void setSound(const std::vector<int>& where, const std::map<std::string, int>& values) {
        for (int lane : where)
            for (const auto& [key, value] : values) sheet_.sounds[lane][key] = value;
    }
    // Songs in the older format name their own parts; each is put on the closest free lane.
    void readOlderPart(int n, std::string_view rest) {
        const auto w = words(rest);
        if (w.size() < 2) badValue("PART needs a name and a kind");
        const std::string &name = w[0], &kind = w[1];
        Options o;
        for (std::size_t i = 2; i < w.size(); ++i) {
            const Halves h = cutAt(w[i], "=");
            if (h.found) o[std::string(h.before)] = std::string(h.after);
        }
        const int sound = wholeNumber(optionOr(o, "program", optionOr(o, "open", "81")));
        const int pan = wholeNumber(optionOr(o, "pan", "64"));
        std::string lane = olderParts_.count(name) ? olderParts_[name] : olderLaneName(name);
        if (lane.empty()) {
            lane = freeLane(kind, sound, pan);
            if (lane.empty()) wrong("no free lane for the part " + name);
            sheet_.say(n, false, "own part " + name + " goes to lane " + lane);
        }
        olderParts_[name] = lane;
        olderKinds_[name] = kind;
        if (kind == "anvil") return;
        const bool kit = kind == "drums";
        std::map<std::string, int> values;
        for (const char* key : {"vol", "pan"}) {
            const std::string text = optionOr(o, key, "");
            if (!kit && allDigits(text) && text.size() < 4 && wholeNumber(text) < 128) values[key] = wholeNumber(text);
        }
        const int program = kit ? wholeNumber(optionOr(o, "kit", "16")) : kind == "guitar" ? wholeNumber(optionOr(o, "open", "30")) : sound;
        if (program >= 0 && program < 128) values["program"] = program;
        setSound(lanesOf(kit ? "KIT" : lane), values);
    }
    std::string freeLane(const std::string& kind, int sound, int pan) const {
        std::vector<std::string> want;
        if (kind == "drums") want = {"KIT"};
        else if (kind == "anvil") want = {"ANVIL"};
        else if (kind == "guitar") want = words(pan > 70 ? "GTR GTW GTS GTL" : "GTL GTW GTS GTR");
        else want = lanesForSound(sound);
        std::set<std::string> taken;
        for (const auto& [part, lane] : olderParts_) {
            taken.insert(lane);
            if (lane == "ANVIL") taken.insert({"METAL", "IMPACT"});
        }
        for (const auto& lane : want)
            if (!taken.count(lane)) return lane;
        return {};
    }
    // LAYER SUB from BASS up=-12 min=2 in "Chorus 1" "End"
    void readLayer(int n, std::string_view rest) {
        const Halves h = cutAt(rest, " in ");
        Layer layer;
        layer.line = n;
        std::string_view s = strip(h.after);
        while (!s.empty()) {
            const auto close = s[0] == '"' ? s.find('"', 1) : std::string_view::npos;
            if (close != std::string_view::npos) {
                layer.sections.emplace_back(s.substr(1, close - 1));
                s.remove_prefix(close + 1);
            } else {
                std::size_t end = 0;
                while (end < s.size() && !isSpace(s[end])) ++end;
                layer.sections.emplace_back(s.substr(0, end));
                s.remove_prefix(end);
            }
            s = strip(s);
        }
        if (layer.sections.size() == 1 && layer.sections[0] == "all") layer.sections.clear();
        layer.everywhere = layer.sections.empty();
        layer.derived = derivedLane(h.before);
        sheet_.layers.push_back(std::move(layer));
    }
    Derived derivedLane(std::string_view text) const {
        const auto w = words(text);
        if (w.size() < 3 || w[1] != "from" || laneIndex(w[0]) < 0 || laneIndex(w[2]) < 0) wrong("a derived lane looks like: SUB from BASS up=-12 min=2");
        Derived d;
        d.to = laneIndex(w[0]);
        d.from = laneIndex(w[2]);
        const auto o = options({w.begin() + 3, w.end()}, {"up", "steps", "min", "max", "vel", "later", "len", "top"});
        if (o.count("steps") && sheet_.scale.empty()) wrong("steps= needs a KEY line with the scale");
        for (const auto& [key, value] : o) {
            const double v = number(value);
            if (std::abs(v) > kLongest) wrong("the value is too large: " + key + "=" + value);
            d.options[key] = v;
        }
        return d;
    }

    // ------------------------------------------------ patterns

    void countNotes(std::size_t more) {
        patternNotes_ += more;
        if (patternNotes_ > limits_.maxEvents) throw TooMuch{"the patterns hold more than " + std::to_string(limits_.maxEvents) + " notes"};
    }
    void growTo(Pattern& p, int bars) const {
        if (bars > limits_.maxBars) throw TooMuch{"a pattern has more than " + std::to_string(limits_.maxBars) + " bars"};
        p.bars = std::max(p.bars, bars);
    }
    void checkReach(double steps, int size) const {
        if (steps > static_cast<double>(size) * limits_.maxBars) throw TooMuch{"a pattern has more than " + std::to_string(limits_.maxBars) + " bars"};
    }

    void readPattern(int n, std::string_view rest) {
        const Halves h = cutAt(rest, " = ");
        auto w = words(h.before);
        std::string ownKind;
        if (!h.found && w.size() > 1) {
            ownKind = optionOr(olderKinds_, w[1], "");
            const std::string older = olderLaneName(w[1]);
            if (olderParts_.count(w[1])) w[1] = olderParts_[w[1]];
            else if (olderParts_.empty() && !older.empty()) w[1] = older;
        }
        if (w.empty()) badValue("PAT needs a name and a lane");
        if (patternOf_.count(w[0])) wrong("pattern " + w[0] + " exists already");
        Pattern p;
        std::vector<std::string> given;
        if (h.found) {
            const auto base = words(h.after);
            if (base.empty()) badValue("PAT needs the name of a pattern after =");
            const auto from = patternOf_.find(base[0]);
            if (from == patternOf_.end()) wrong("no pattern called " + std::string(h.after));
            const Pattern& old = sheet_.patterns[from->second];
            countNotes(old.notes.size() + old.controls.size());
            p = old;
            p.bar = 0;
            given.assign(w.begin() + 1, w.end());
            given.insert(given.end(), base.begin() + 1, base.end());
        } else {
            if (w.size() < 2 || !isPart(w[1])) wrong("PAT needs a name and a known lane");
            p.part = w[1];
            p.kind = ownKind.empty() ? kindOfPart(w[1]) : ownKind;
            p.metre = sheet_.metre;
            given.assign(w.begin() + 2, w.end());
        }
        p.name = w[0];
        p.line = n;
        const auto o = options(given, {"metre", "unit", "vel", "len"});
        if (o.count("metre")) p.metre = metreOf(o.at("metre"));
        if (o.count("unit")) p.unit = lengthOf(o.at("unit"), "unit");
        if (o.count("vel")) p.vel = wholeNumber(o.at("vel"));
        if (o.count("len")) p.length = lengthOf(o.at("len"), "len");
        current_ = sheet_.patterns.size();
        patternOf_[p.name] = current_;
        sheet_.patterns.push_back(std::move(p));
        inPattern_ = true;
    }

    // Every line starts on a bar; a wrong length is reported, and the next line still starts on a bar.
    void advance(int n, Pattern& p, double steps, const std::string& what) {
        const int size = p.size();
        const double used = steps * p.unit;
        checkReach(used, size);
        const int bars = barsFilled(used, size);
        if (std::abs(used - bars * size) > 0.01)
            sheet_.say(n, false, what + " is " + shortNumber(steps) + " steps long, bars here have " + shortNumber(size / p.unit));
        p.bar += bars;
        growTo(p, p.bar);
    }
    void put(Pattern& p, double pos, double length, std::vector<int> pitches, int vel, std::string voice, std::string marks) {
        pos = pos * p.unit;
        const int size = p.size();
        checkReach(pos, size);
        const double barsBefore = std::nearbyint((pos - std::fmod(pos, size)) / size);
        PatternNote e;
        e.bar = p.bar + static_cast<int>(barsBefore);
        e.step = pos - (e.bar - p.bar) * size;
        e.length = length * p.unit;
        e.pitches = std::move(pitches);
        e.loudness = std::clamp(vel + p.vel, 1, 127);
        e.voice = std::move(voice);
        e.marks = std::move(marks);
        countNotes(1);
        growTo(p, e.bar + 1);
        p.notes.push_back(std::move(e));
    }

    void patternLine(int n, const std::string& word, std::string_view rest) {
        Pattern& p = sheet_.patterns[current_];
        if (word == "BAR") {
            const int bar = wholeNumber(rest) - 1;
            p.bar = std::min(bar, limits_.maxBars / 2);  // lines after a wrong BAR stay there, as in build_song.py
            if (bar < 0 || bar >= kLongestPattern) wrong("the bar must be 1 to 64");
            growTo(p, p.bar + 1);
        } else if (word == "BARS") {
            const int bars = wholeNumber(rest);
            if (bars < 1 || bars > kLongestPattern) wrong("BARS must be 1 to 64");
            p.bars = bars;
            sheet_.work.add(p.notes.size());
            std::erase_if(p.notes, [&](const PatternNote& e) { return e.bar >= bars; });
        } else if (word == "CLEAR") {
            const Place c = place(rest, p.bars, p.size() / p.unit);
            sheet_.work.add(p.notes.size());
            std::erase_if(p.notes, [&](const PatternNote& e) {
                return c.first <= e.bar && e.bar <= c.last && c.fromStep * p.unit <= e.step + .001 && e.step + .001 < c.toStep * p.unit;
            });
        } else if (word == "DROP") {
            for (const auto& name : words(rest)) {
                const int pitch = drumPitch(name);
                if (pitch < 0) wrong("unknown drum " + name);
                sheet_.work.add(p.notes.size());
                std::erase_if(p.notes, [&](const PatternNote& e) { return e.pitches.size() == 1 && e.pitches[0] == pitch && e.voice == "main"; });
            }
        } else if (word == "G") grid(n, p, rest);
        else if (word == "M") melody(n, p, rest);
        else if (word == "S") stream(n, p, rest);
        else if (word == "A") factoryHits(n, p, rest);
        else if (word == "N") exactNotes(n, p, rest);
        else if (word == "BEND" || word == "DIP" || word == "SWELL" || word == "CC") control(p, word, rest);
        else if (word == "PROGRAM") sheet_.say(n, true, "sound changes inside a pattern are not used");
        else if (word == "PUMP") {
            p.pump = wholeNumber(rest);
            if (*p.pump < 0 || *p.pump > 127) wrong("PUMP is 0 to 127");
        } else if (p.kind == "drums") drumRow(n, p, word, rest);
        else wrong("unknown pattern line '" + word + "'");
    }

    void control(Pattern& p, const std::string& word, std::string_view rest) {
        std::vector<double> v;
        for (const auto& x : words(replaced(rest, '>', ' '))) {
            v.push_back(number(x));
            if (std::abs(v.back()) > kLongest) wrong("a number is too large: " + x);
        }
        const std::size_t need = word == "CC" ? 5 : word == "DIP" ? 3 : 4;
        if (v.size() != need) wrong(word + " needs " + std::to_string(need) + " numbers");
        if (word == "CC") {
            std::swap(v[0], v[1]);  // the step first
            if (v[1] < 0 || v[1] >= 128) wrong("a controller number is 0 to 127");
        }
        PatternControl c;
        c.bar = p.bar;
        c.step = (v[0] - 1) * p.unit;
        c.kind = word;
        c.values.assign(v.begin() + 1, v.end());
        c.values.back() *= p.unit;
        countNotes(1);
        p.controls.push_back(std::move(c));
    }

    void drumRow(int n, Pattern& p, const std::string& word, std::string_view rest) {
        const int pitch = drumPitch(word);
        if (pitch < 0) wrong("unknown drum '" + word + "'");
        const std::string g = without(expand(rest, limits_.maxLineBytes, sheet_.work), " |");
        if (!onlyFrom(g, "Xxog.-")) wrong("drum grids use only X x o g .");
        const int size = p.size();
        const double used = static_cast<double>(g.size()) * p.unit;
        if (used > size * 64.0) wrong("the drum row is too long");
        for (std::size_t i = 0; i < g.size(); ++i)
            if (drumLoudness(g[i]) > 0) put(p, static_cast<double>(i), 0.5, {pitch}, drumLoudness(g[i]), "main", "");
        if (std::fmod(used, size) > .01 && used > size)
            sheet_.say(n, false, "drum row has " + std::to_string(g.size()) + " steps, not whole bars of " + shortNumber(size / p.unit));
        growTo(p, p.bar + std::max(1, (static_cast<int>(used) + size - 1) / size));
    }

    // Steps that ring on after place `i`.
    static int ringing(const std::string& g, std::size_t i) {
        const auto end = g.find_first_not_of('-', i + 1);
        return static_cast<int>((end == std::string::npos ? g.size() : end) - i - 1);
    }

    void grid(int n, Pattern& p, std::string_view rest) {
        const bool guitar = p.kind == "guitar";
        if (!guitar && p.kind != "notes") wrong("G lines are for guitar and notes parts");
        const Halves h = cutAt(rest, ":");
        if (!h.found) wrong("G needs 'grid : notes'");
        const std::string g = without(repeatOnce(h.before, "", limits_.maxLineBytes, sheet_.work), " |");
        const std::string allowed = guitar ? "XxO-." : "XxOog-.";
        if (!onlyFrom(g, allowed)) wrong("this grid uses only " + allowed);
        auto notes = noteWords(replaced(h.after, '|', ' '), limits_.maxLineBytes, sheet_.work);
        std::vector<std::size_t> hits;
        for (std::size_t i = 0; i < g.size(); ++i)
            if (g[i] != '-' && g[i] != '.') hits.push_back(i);
        if (std::any_of(notes.begin(), notes.end(), [](const NoteWord& w) { return w.rest; })) wrong("no rests in the note list of a grid");
        if (!hits.empty() && notes.empty()) wrong("no notes given");
        if (notes.size() == 1) notes = std::vector<NoteWord>(hits.size(), notes[0]);
        if (notes.size() != hits.size())
            sheet_.say(n, true, std::to_string(hits.size()) + " hits but " + std::to_string(notes.size()) + " notes; what has no partner is left out");
        for (std::size_t k = 0; k < std::min(hits.size(), notes.size()); ++k) {
            const std::size_t i = hits[k];
            const auto at = static_cast<double>(i);
            const int ring = ringing(g, i), extra = accents(notes[k].marks);
            if (guitar && g[i] != 'O') {
                const double size = g[i] == 'X' ? .55 : .44;
                put(p, at, p.unit > 1 ? size / p.unit : size, notes[k].pitches, (g[i] == 'X' ? 112 : 86) + extra, "mute", "");
            } else if (guitar) {
                put(p, at, ring + 0.85, notes[k].pitches, 108 + extra, "open", notes[k].marks);
            } else {
                put(p, at, ring + (ring > 0 ? 0.85 : p.length), notes[k].pitches, noteLoudness(g[i]) + extra, "main", notes[k].marks);
            }
        }
        advance(n, p, static_cast<double>(g.size()), "the grid");
    }

    void melody(int n, Pattern& p, std::string_view rest) {
        if (p.kind != "guitar" && p.kind != "notes") wrong("M lines are for guitar and notes parts");
        const auto w = noteTokens(expand(replaced(rest, '|', ' '), limits_.maxLineBytes, sheet_.work));
        int vel = 100;
        double at = 0.0;
        for (std::size_t k = 0; k < w.size();) {
            if (w[k][0] == '@') {
                vel = wholeNumber(std::string_view(w[k]).substr(1));
                ++k;
                continue;
            }
            if (k + 1 >= w.size()) wrong("the last note has no length");
            const auto one = noteWords(w[k], limits_.maxLineBytes, sheet_.work);
            const double length = lengthOf(w[k + 1], "the length");
            if (one.empty()) badValue("cannot read " + w[k]);
            if (!one[0].rest) {
                const bool shortNote = one[0].marks.find('\'') != std::string::npos;
                put(p, at, shortNote ? length * .4 : std::max(length * .6, length - .15), one[0].pitches, vel + accents(one[0].marks),
                    p.kind == "guitar" ? "open" : "main", one[0].marks);
            }
            at += length;
            k += 2;
        }
        advance(n, p, at, "the melody");
    }

    // N 1:0.7:D2:118   step : length : notes : loudness, counted from the current BAR line
    void exactNotes(int n, Pattern& p, std::string_view rest) {
        for (const auto& x : words(expand(rest, limits_.maxLineBytes, sheet_.work))) {
            try {
                exactNote(p, splitAt(x, ':'));
            } catch (const Mistake& m) {
                if (m.kind == Kind::Division) throw;
                sheet_.say(n, true, "cannot read the note " + x + ": " + m.what);
            }
        }
    }
    void exactNote(Pattern& p, const std::vector<std::string>& part) {
        if (part.size() != 4) badValue("not four values");
        const double at = number(part[0]) - 1, length = lengthOf(part[1], "the length");
        if (at < 0 || at > kLongest) wrong("the step must be 1 to " + shortNumber(kLongest));
        std::vector<int> pitches;
        std::string marks;
        bool first = true;
        for (const auto& name : splitAt(part[2], ',')) {
            if (p.kind == "drums") {
                pitches.push_back(drumPitch(name) >= 0 ? drumPitch(name) : onePitch(name));
                continue;
            }
            const auto got = noteWords(name, limits_.maxLineBytes, sheet_.work);
            if (got.empty() || got[0].rest) badValue("no note");
            pitches.insert(pitches.end(), got[0].pitches.begin(), got[0].pitches.end());
            if (first) marks = got[0].marks;
            first = false;
        }
        const char* voice = p.kind != "guitar" ? "main" : length * p.unit < 0.9 ? "mute" : "open";
        put(p, at, length, std::move(pitches), wholeNumber(part[3]), voice, marks);
    }

    void stream(int n, Pattern& p, std::string_view rest) {
        if (p.kind != "notes") wrong("S lines are for notes parts");
        const auto notes = noteWords(replaced(rest, '|', ' '), limits_.maxLineBytes, sheet_.work);
        for (std::size_t i = 0; i < notes.size(); ++i) {
            if (notes[i].rest) continue;
            const bool beat = std::fmod(static_cast<double>(i) * p.unit, 4) == 0;
            put(p, static_cast<double>(i), p.length, notes[i].pitches, 84 + (beat ? 16 : 0) + accents(notes[i].marks), "main", notes[i].marks);
        }
        advance(n, p, static_cast<double>(notes.size()), "the stream");
    }

    void factoryHits(int n, Pattern& p, std::string_view rest) {
        if (p.kind != "anvil") wrong("A lines are for an anvil part");
        const std::string g = without(expand(rest, limits_.maxLineBytes, sheet_.work), " |");
        if (!onlyFrom(g, "Aaf.-")) wrong("anvil grids use only A a f .");
        for (std::size_t i = 0; i < g.size(); ++i)
            if (g[i] != '.' && g[i] != '-')
                put(p, static_cast<double>(i), 1, {}, 100, g[i] == 'A' ? "large" : g[i] == 'a' ? "small" : "far", "");
        advance(n, p, static_cast<double>(g.size()), "the anvil grid");
    }

    // "3", "3-6", "8:9-16", "8:5": bars and steps
    static Place place(std::string_view text, int bars, double size) {
        const Halves h = cutAt(text, ":");
        const Halves bar = cutAt(h.before, "-"), step = cutAt(h.after, "-");
        auto good = [](std::string_view s, bool needed) { return needed ? allDigits(s) && s.size() < 8 : s.empty(); };
        if (!good(bar.before, true) || !good(bar.after, bar.found) || !good(step.before, h.found) || !good(step.after, step.found))
            wrong("cannot read the place '" + std::string(text) + "'");
        const int a = wholeNumber(bar.before), b = bar.found ? wholeNumber(bar.after) : a;
        if (a < 1 || a > b || b > bars) wrong("bars " + std::to_string(a) + "-" + std::to_string(b) + ", but there are only " + std::to_string(bars));
        Place p;
        p.first = a - 1;
        p.last = b - 1;
        p.fromStep = h.found ? wholeNumber(step.before) - 1 : 0;
        p.toStep = step.found ? wholeNumber(step.after) : h.found ? 999 : size;
        return p;
    }

    // ------------------------------------------------ sections

    void readSection(std::string_view rest) {
        std::size_t end = startsWith(rest, "\"") ? rest.find('"', 1) : std::string_view::npos;
        const bool quoted = end != std::string_view::npos && end + 1 < rest.size() && isSpace(rest[end + 1]);
        if (quoted) ++end;
        else {
            end = 0;
            while (end < rest.size() && !isSpace(rest[end])) ++end;
        }
        if (end == 0 || end >= rest.size()) wrong("SECTION needs \"name\" bars=8");
        const auto o = options(words(rest.substr(end)), {"bars", "metre"});
        if (!o.count("bars")) badValue("SECTION needs bars=");
        SectionText s;
        s.bars = wholeNumber(o.at("bars"));
        if (s.bars < 1 || s.bars > kLongestSection) wrong("a section has 1 to 200 bars");
        s.name = stripQuotes(rest.substr(0, end));
        s.metres.assign(static_cast<std::size_t>(s.bars), o.count("metre") ? metreOf(o.at("metre")) : sheet_.metre);
        songBars_ += s.bars;
        if (songBars_ > limits_.maxBars) throw TooMuch{"the song has more than " + std::to_string(limits_.maxBars) + " bars"};
        sheet_.sections.push_back(std::move(s));
        inSection_ = true;
    }

    // The parts of a section line: a comma before a letter parts them, the one in skip=4,8 does not.
    static std::vector<std::string> partsOf(std::string_view s) {
        std::vector<std::string> out(1);
        for (std::size_t i = 0; i < s.size(); ++i) {
            std::size_t next = i + 1;
            while (s[i] == ',' && next < s.size() && isSpace(s[next])) ++next;
            if (s[i] == ',' && next < s.size() && (isLetter(s[next]) || s[next] == '_')) {
                out.emplace_back();
                i = next - 1;
            } else {
                out.back() += s[i];
            }
        }
        return out;
    }

    void sectionLine(int n, const std::string& word, std::string_view rest) {
        SectionText& s = sheet_.sections.back();
        if (word == "TEMPO") {
            const Halves h = cutAt(rest, " ");
            const Place at = place(h.before, s.bars, 16);
            TempoLine t{at.first, at.last, {}};
            for (const auto& x : words(replaced(h.after, '>', ' '))) t.speeds.push_back(speed(x));
            if (t.speeds.empty() || t.speeds.size() > 2) wrong("TEMPO needs a bar and a speed, or TEMPO 3-4 148 > 74");
            s.tempo.push_back(std::move(t));
            return;
        }
        if (word == "METRE") {
            const Halves h = cutAt(rest, " ");
            const Place at = place(h.before, s.bars, 16);
            const Metre m = metreOf(strip(h.after));
            for (int i = at.first; i <= at.last; ++i) s.metres[static_cast<std::size_t>(i)] = m;
            return;
        }
        const Place at = place(word, s.bars, 999);
        const auto w = words(rest);
        if (w.empty()) wrong("nothing to play");
        if (w[0] == "mute") return muteLine(s, at, w);
        const auto several = partsOf(rest);
        if (several.size() > 1) {
            for (const auto& one : several) {
                try {
                    sectionLine(n, word, strip(one));
                } catch (const Mistake& m) {
                    if (m.kind != Kind::Rule) throw;
                    sheet_.say(n, true, m.what);
                }
            }
            return;
        }
        if (w.size() > 1 && w[1] == "from") s.derived.push_back({at.first, at.last, derivedLane(rest), n});
        else useLine(n, s, at, w);
    }

    void muteLine(SectionText& s, const Place& at, const std::vector<std::string>& w) const {
        Mute m;
        m.place = at;
        for (std::size_t i = 1; i < w.size(); ++i) {
            const std::string who = optionOr(olderParts_, w[i], w[i]);
            if (!isPart(who) && who != "ALL" && who != "ring") wrong("unknown lane " + who);
            m.who.push_back(who);
        }
        s.mutes.push_back(std::move(m));
    }

    void useLine(int n, SectionText& s, const Place& at, const std::vector<std::string>& w) {
        const auto found = patternOf_.find(w[0]);
        if (found == patternOf_.end()) wrong("no pattern called '" + w[0] + "'");
        Use u;
        u.place = at;
        u.pattern = found->second;
        u.line = n;
        std::vector<std::string> given;
        for (std::size_t i = 1; i < w.size(); ++i) {
            if (w[i].find('=') != std::string::npos) given.push_back(w[i]);
            else if (w[i] == "over") u.over = true;
            else if (w[i] == "loop") u.loop = true;
            else if (w[i] == "once") u.once = true;
            else wrong("unknown word: " + w[i]);
        }
        const auto o = options(given, {"up", "vel", "fade", "from", "skip"});
        if (o.count("fade")) {
            std::vector<double> values;
            for (const auto& x : splitAt(o.at("fade"), '>')) {
                values.push_back(number(x));
                if (std::abs(values.back()) > kLongest) wrong("a number is too large: " + x);
            }
            if (values.size() != 2) wrong("fade looks like fade=50>110");
            u.fadeFrom = values[0];
            u.fadeTo = values[1];
        }
        for (const auto& x : splitAt(optionOr(o, "skip", ""), ',')) {
            if (x.empty()) continue;
            const Place skip = place(x, s.bars, 16);
            sheet_.work.add(static_cast<std::size_t>(skip.last - skip.first + 1) * kNoteWork);
            for (int i = skip.first; i <= skip.last; ++i) u.skip.insert(i);
        }
        u.up = wholeNumber(optionOr(o, "up", "0"));
        u.vel = wholeNumber(optionOr(o, "vel", "0"));
        u.start = wholeNumber(optionOr(o, "from", "1")) - 1;
        s.uses.push_back(std::move(u));
    }

    Sheet& sheet_;
    const Limits& limits_;
    std::map<std::string, std::string> olderParts_, olderKinds_;  // own part name -> lane, kind
    std::map<std::string, std::size_t> patternOf_;
    std::size_t current_ = 0, patternNotes_ = 0;
    int songBars_ = 0;
    bool inPattern_ = false, inSection_ = false;
};

}  // namespace

// ---------------------------------------------------------------- lanes

const std::array<Lane, kLanes>& lanes() {
    using R = TrackRole;
    static const std::array<Lane, kLanes> k = {{
        {"KICK", "01 Kick", 16, 100, 64, 0, R::Drums},
        {"SNARE", "02 Snare", 16, 100, 64, 1, R::Drums},
        {"HATS", "03 Hats", 16, 96, 70, 2, R::Drums},
        {"CYM", "04 Cymbals", 16, 88, 60, 2, R::Drums},
        {"TOMS", "05 Toms", 16, 104, 64, 2, R::Drums},
        {"MACH", "06 Machine percussion", 24, 92, 44, 0, R::Percussion},
        {"METAL", "07 Metal hits", 113, 124, 84, 0, R::Other},
        {"IMPACT", "08 Big impacts", 116, 110, 64, 0, R::Other},
        {"BASS", "09 Picked bass", 34, 102, 64, 3, R::Bass},
        {"SUB", "10 Sub bass", 39, 84, 64, 0, R::Bass},
        {"SEQ", "11 Sequenced synth bass", 38, 100, 58, 0, R::Bass},
        {"GTL", "12 Guitar left chug", 30, 102, 20, 3, R::Guitar},
        {"GTR", "13 Guitar right chug", 29, 100, 108, 3, R::Guitar},
        {"GTW", "14 Guitar wide chords", 30, 84, 64, 3, R::Guitar},
        {"GTS", "15 Guitar lead and squeals", 30, 84, 76, 3, R::Guitar},
        {"CLEAN", "16 Clean guitar", 27, 88, 40, 3, R::Guitar},
        {"LEAD", "17 Lead synth", 81, 90, 64, 2, R::Lead},
        {"LEAD2", "18 Lead double or harmony", 63, 82, 84, 2, R::Other},
        {"ARP", "19 Arpeggio", 90, 80, 36, 0, R::Arpeggio},
        {"STAB", "20 Stabs", 62, 84, 92, 0, R::Chords},
        {"PAD", "21 Dark pad", 95, 84, 64, 0, R::Pad},
        {"CHOIR", "22 Choir", 52, 88, 64, 0, R::Pad},
        {"STRINGS", "23 Strings", 48, 78, 50, 2, R::Strings},
        {"PIANO", "24 Piano and bells", 0, 92, 56, 2, R::Piano},
        {"DRONE", "25 Drone", 94, 72, 64, 0, R::Pad},
        {"RISE", "26 Risers and reverse effects", 119, 104, 64, 0, R::Other},
    }};
    return k;
}

int laneIndex(std::string_view code) {
    for (int i = 0; i < kLanes; ++i)
        if (code == lanes()[static_cast<std::size_t>(i)].code) return i;
    return -1;
}
bool isDrumLane(int lane) { return lane >= Kick && lane <= Machine; }
std::vector<int> lanesOf(std::string_view part) {
    if (part == "KIT") return {Kick, Snare, Hats, Cymbals, Toms, Machine};
    if (part == "ANVIL") return {Metal, Impact};
    return {laneIndex(part)};
}
bool isPart(std::string_view name) { return name == "KIT" || name == "ANVIL" || laneIndex(name) >= 0; }
int drumLaneOfPitch(int pitch) {
    for (const auto& d : kDrums)
        if (d.pitch == pitch) return d.lane;
    return Machine;
}
int stepsIn(Metre m) { return m.first * 16 / m.second; }

void Sheet::say(int line, bool leftOut, std::string what) {
    work.add(kRemarkWork);
    std::string_view text;
    if (line > 0) text = strip(lines[static_cast<std::size_t>(line) - 1]);
    std::size_t end = std::min<std::size_t>(text.size(), 90);
    while (end > 0 && end < text.size() && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80) --end;  // not inside a letter
    notes.push_back({line, leftOut, std::move(what), std::string(text.substr(0, end))});
}

Sheet parseSheet(std::string_view text, const Limits& limits) {
    Sheet sheet;
    std::string line;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '\n' && text[i] != '\r') {
            line += text[i];
            continue;
        }
        if (text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n') ++i;
        sheet.lines.push_back(std::move(line));
        line.clear();
    }
    if (!line.empty()) sheet.lines.push_back(std::move(line));
    Parser(sheet, limits).readAll();
    return sheet;
}

}  // namespace mg::songtext
