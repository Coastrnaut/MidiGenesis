// MG-3656 (proposal 3656a): join_turns, the factory's seam rule for a reply that arrived in more than one assistant turn,
// ported from the funk harness (factory.py join_turns). The raw turns are never edited; the join is a derivative with its
// own hash. Seam kinds: repeat (the next turn repeats the end of the previous one: the first copy is taken out, and
// kept in the seam),
// line_end (the seam falls at a line end), cut_line (a line was cut in two and is joined). A seam the rule cannot decide
// (a cut after a space or tab, where the harness glued text without knowing what was lost) is not joined: the cell is
// held (lead decision 2026-12-17, spec Clarifications). A turn with no text is not a seam and is left out.
#include <algorithm>
#include <cctype>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string_view>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/mgl/chart.h"

namespace mg::ai::factory {

namespace {

// MG-4253: at a join a drum row that stops inside a bar may be lost text. Every reader in this file therefore
// refuses such a row, as before that feature; a single reply's row is filled with rests.
constexpr chart::ReadOptions kJoinReading{.wholeDrumRows = true};
// The only way this file reads a chart text: nobody can forget the option (MG-4250 counts bars with it).
chart::ChartDocument readAtJoin(std::string_view text, chart::Dialect dialect) { return chart::readChart(text, dialect, kJoinReading); }

std::vector<std::string> splitLines(const std::string& s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (true) {
        auto nl = s.find('\n', start);
        if (nl == std::string::npos) { out.push_back(s.substr(start)); break; }
        out.push_back(s.substr(start, nl - start));
        start = nl + 1;
    }
    return out;
}

std::string joinLines(const std::vector<std::string>& lines, std::size_t from, std::size_t to) {
    std::string out;
    for (std::size_t i = from; i < to; ++i) {
        if (i > from) out += '\n';
        out += lines[i];
    }
    return out;
}

bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v'; }
bool isWordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

std::string trimEndNewlines(std::string s) {
    while (!s.empty() && s.back() == '\n') s.pop_back();
    return s;
}
std::string trimStartNewlines(const std::string& s) {
    std::size_t i = 0;
    while (i < s.size() && s[i] == '\n') ++i;
    return s.substr(i);
}
bool blank(const std::string& s) {
    for (char c : s)
        if (!isSpace(c) && c != '\n') return false;
    return true;
}

// Does the line begin a chart statement? (A heading "#", a keyword, or a one-letter statement "G ", "M ", "S ", "N ",
// "A ".)
bool startsStatement(std::string_view s) {
    std::size_t i = 0;
    while (i < s.size() && isSpace(s[i])) ++i;
    s = s.substr(i);
    if (!s.empty() && s[0] == '#') {
        std::size_t k = 0;
        while (k < s.size() && s[k] == '#') ++k;
        return k == s.size() || isSpace(s[k]);
    }
    for (std::string_view kw : {"SONG", "TEMPO", "METRE", "KEY", "SOUND", "LAYER", "PART", "PAT", "SECTION", "END OF"})
        if (s.substr(0, kw.size()) == kw && (s.size() == kw.size() || !isWordChar(s[kw.size()]))) return true;
    return s.size() >= 2 && std::string_view("GMSNA").find(s[0]) != std::string_view::npos && isSpace(s[1]);
}

// Does the line begin with a bar number or bar range ("12 ", "3-4 ", "5:1 ")?
bool startsBars(std::string_view s) {
    std::size_t i = 0;
    while (i < s.size() && isSpace(s[i])) ++i;
    std::size_t k = i;
    while (k < s.size() && std::isdigit(static_cast<unsigned char>(s[k]))) ++k;
    if (k == i || k == s.size()) return false;
    if (s[k] == '-' || s[k] == ':') {
        std::size_t m = k + 1;
        while (m < s.size() && (std::isdigit(static_cast<unsigned char>(s[m])) || s[m] == ':' || s[m] == '-')) ++m;
        return m > k + 1 && m < s.size() && isSpace(s[m]);
    }
    return isSpace(s[k]);
}

// Does the second part begin a new line, or go on inside the last one? ("C" + "#4 ..." goes on.)
bool newLine(const std::string& before, const std::string& after) {
    if (!before.empty() && (before.back() == ' ' || before.back() == '\t')) return false;
    return startsStatement(after) || (startsBars(after) && (startsBars(before) || before.rfind("SECTION", 0) == 0));
}

std::string firstWord(const std::string& line) {
    std::istringstream words(line);
    std::string word;
    words >> word;
    return word;
}

// MG-3912 FR-029: a drum line's shape, {bars, steps}, or {0, 0} when the line is no drum line.
bool isDrum(const std::string& word) {
    return chart::dialectInfo(chart::Dialect::Funk).drum(word) || chart::dialectInfo(chart::Dialect::Industrial).drum(word);
}
std::pair<int, int> drumShape(const std::string& line) {
    const std::string word = firstWord(line);
    if (word.empty() || !isDrum(word)) return {0, 0};
    const std::size_t at = line.find(word) + word.size();
    int bars = 1, steps = 0;
    for (std::size_t i = at; i < line.size(); ++i) {
        if (line[i] == '|') ++bars;
        else if (!isSpace(line[i])) ++steps;
    }
    return {bars, steps};
}
// Is the last line of `a` a whole drum line: as many bars and steps as the nearest lane line before it in the same pattern?
bool wholeDrumLine(const std::vector<std::string>& a) {
    const auto shape = drumShape(a.back());
    if (shape.second == 0) return false;
    for (std::size_t i = a.size() - 1; i-- > 0;) {
        if (firstWord(a[i]) == "PAT" || firstWord(a[i]) == "SECTION") return false;
        if (const auto other = drumShape(a[i]); other.second > 0) return other == shape;
    }
    return false;
}
// Does the text begin with a drum lane name followed by a grid?
bool startsDrumLane(const std::string& line) {
    const std::string word = firstWord(line);
    if (word.empty() || !isDrum(word)) return false;
    std::size_t at = line.find(word) + word.size();
    if (at >= line.size() || !isSpace(line[at])) return false;
    while (at < line.size() && isSpace(line[at])) ++at;
    return at < line.size() && std::string_view("XOxogh.-").find(line[at]) != std::string_view::npos;
}
// The number of a BAR line, 0 for any other line.
int barNumber(const std::string& line) {
    std::istringstream words(line);
    std::string word;
    int number = 0;
    return words >> word >> number && word == "BAR" ? number : 0;
}
// M, G, S and A lines are bars one after the other: the same line twice means two bars.
bool isBarOfNotes(const std::string& line) {
    const std::string word = firstWord(line);
    return word == "M" || word == "G" || word == "S" || word == "A";
}

// Does the next text repeat the end of the one before? `a` and `b` are their lines. (Research's ruling of 2026-12-22, 15:45)
struct Repeat {
    std::optional<std::size_t> from;  // the first copy is the lines from here to the end of `a`; the second copy stays
    std::string hold;                 // why only a person can decide
};
Repeat findRepeat(const std::vector<std::string>& a, const std::vector<std::string>& b, bool endsLine) {
    const std::string& cut = a.back();
    if (isBarOfNotes(cut) && cut == b.front())
        return {{}, "the whole line \"" + cut.substr(0, 60) + "\" comes again; it can be a second bar"};
    if (const int bar = barNumber(b.front()); bar > 0) {  // the last bar before the cut, written again right after it
        std::size_t from = a.size();
        while (from > 0 && barNumber(a[from - 1]) == 0 && firstWord(a[from - 1]) != "PAT") --from;
        if (from > 0 && barNumber(a[from - 1]) == bar) {
            --from;
            std::size_t end = 1;
            static const std::set<std::string> kNext{"BAR", "PAT", "SECTION", "END", "PART", "LAYER", "SONG"};
            while (end < b.size() && kNext.count(firstWord(b[end])) == 0) ++end;
            const std::string first = joinLines(a, from, a.size()) + (endsLine ? "\n" : ""), second = joinLines(b, 0, end) + "\n";
            if (second.rfind(first, 0) == 0) return {from, {}};
            return {{}, "BAR " + std::to_string(bar) + " comes again with other lines"};
        }
    }
    for (std::size_t i = a.size() > 200 ? a.size() - 200 : 0; i < a.size(); ++i) {
        const std::size_t tail = a.size() - i;  // lines a[i..end]
        if (blank(a[i]) || tail > b.size()) continue;
        const bool whole = cut == b[tail - 1];
        if (!(whole && isBarOfNotes(cut)) && joinLines(a, i, a.size()).size() < 12) continue;  // too short to be a repeat
        if (!std::equal(a.begin() + static_cast<std::ptrdiff_t>(i), a.end() - 1, b.begin())) continue;
        if (!whole && (endsLine || b[tail - 1].rfind(cut, 0) != 0)) continue;  // the last line was cut off and goes on
        for (std::size_t k = i; k < a.size(); ++k) {
            if (barNumber(a[k]) > 0) return {{}, a[k] + " and the lines around it come again"};
            if (firstWord(a[k]) == "SECTION")  // MG-4199: Verse, Chorus, Verse, Chorus with the same lines is a form, no repeat
                return {{}, "\"" + a[k].substr(0, 60) + "\" comes again; it can be the same section played a second time"};
            if (whole && isBarOfNotes(a[k])) return {{}, "the whole line \"" + a[k].substr(0, 60) + "\" comes again; it can be a second bar"};
        }
        return {i, {}};
    }
    return {};
}

}  // namespace

namespace {
// MG-4199 (research's ruling of 2026-12-22): the piece begins with the very first line of the whole reply. 1: and it holds
// a SONG line and ends with END OF SONG, a real restart; -1: it does not hold the whole song; 0: it does not begin so.
// The texts hold a CHART line and no SONG line: the song has begun, and the next text goes on with it.
bool chartLineWithoutSong(const std::vector<std::string>& texts) {
    bool chart = false;
    for (const auto& x : texts)
        for (const auto& l : splitLines(x)) {
            if (l.rfind("SONG ", 0) == 0) return false;
            chart = chart || l.rfind("CHART ", 0) == 0;
        }
    return chart;
}
int restartsReply(const std::string& first, const std::string& piece) {
    const auto lines = splitLines(piece);
    const auto firstOf = [](const std::vector<std::string>& ls) {
        const auto it = std::find_if(ls.begin(), ls.end(), [](const std::string& l) { return !blank(l); });
        return it == ls.end() ? std::string() : *it;
    };
    const std::string opening = firstOf(splitLines(first));
    if (opening.empty() || firstOf(lines) != opening) return 0;
    const bool song = std::any_of(lines.begin(), lines.end(), [](const std::string& l) { return l.rfind("SONG ", 0) == 0; });
    const auto last = std::find_if(lines.rbegin(), lines.rend(), [](const std::string& l) { return !blank(l); });
    return song && last != lines.rend() && last->rfind("END OF SONG", 0) == 0 ? 1 : -1;
}
}  // namespace

Join joinTurns(const std::vector<std::string>& all) {
    Join j;
    std::vector<std::string> turns;  // a turn with no text is not a seam (parity row 91)
    for (const auto& t : all)
        if (!blank(t)) turns.push_back(t);
    if (turns.empty()) return j;
    j.joined = turns.size() > 1;
    if (turns.size() > 1 && !chartLineWithoutSong({turns.begin(), turns.end() - 1})) {  // MG-4199: a restart of the whole reply is taken alone, before any repeat is looked for
        const int restart = restartsReply(turns[0], turns.back());
        if (restart < 0) {
            j.resolved = false;
            j.unresolvedNote = "seam " + std::to_string(turns.size() - 1) + ": the last turn starts the reply again and is not a whole song";
            return j;
        }
        if (restart > 0) {
            j.joined = false;
            j.rule = "restart";
            for (std::size_t i = 0; i + 1 < turns.size(); ++i) j.setAside.push_back(static_cast<int>(i + 1));
            j.text = turns.back();
            return j;
        }
    }
    std::string out = turns[0];
    for (std::size_t n = 1; n < turns.size(); ++n) {
        const std::string& p = turns[n];
        const auto a = splitLines(trimEndNewlines(out));
        const auto b = splitLines(trimStartNewlines(p));
        const std::string& cut = a.back();
        const Repeat repeat = findRepeat(a, b, !out.empty() && out.back() == '\n');
        if (!repeat.hold.empty()) {
            j.resolved = false;
            j.unresolvedNote = "seam " + std::to_string(n) + ": " + repeat.hold;
            j.seams.clear();
            return j;
        }
        if (repeat.from) {
            std::vector<std::string> merged(a.begin(), a.begin() + static_cast<std::ptrdiff_t>(*repeat.from));
            merged.insert(merged.end(), b.begin(), b.end());
            out = joinLines(merged, 0, merged.size());
            j.seamLines.push_back(static_cast<int>(*repeat.from) + 1);
            j.seams.push_back({"repeat", std::to_string(a.size() - *repeat.from) + " repeated lines taken out", static_cast<int>(*repeat.from) + 1,
                               joinLines(a, *repeat.from, a.size())});
        } else if ((!out.empty() && out.back() == '\n') || (!p.empty() && p.front() == '\n') || newLine(cut, b.front())) {
            out = trimEndNewlines(out) + "\n" + joinLines(b, 0, b.size());
            j.seams.push_back({"line_end", "joined at a line end; last line before it: " + cut.substr(0, 60)});
            j.seamLines.push_back(static_cast<int>(a.size()) + 1);
        } else if (wholeDrumLine(a) && startsDrumLane(b.front())) {  // FR-029: a whole drum line, then the next lane
            out = trimEndNewlines(out) + "\n" + joinLines(b, 0, b.size());
            j.seams.push_back({"line_end", "a missing line break was added after a whole drum line; last line before it: " + cut.substr(0, 60)});
            j.seamLines.push_back(static_cast<int>(a.size()) + 1);
        } else if (!cut.empty() && (cut.back() == ' ' || cut.back() == '\t')) {
            j.resolved = false;
            j.unresolvedNote = "seam " + std::to_string(n) + ": the turn ends in a space inside a line; the cut cannot be read";
            j.seams.clear();
            return j;
        } else {
            out += p;
            j.seamLines.push_back(static_cast<int>(a.size()));
            j.seams.push_back({"cut_line", "a line cut in two was joined: " + cut.substr(cut.size() > 30 ? cut.size() - 30 : 0) +
                                               b.front().substr(0, 30)});
        }
    }
    j.text = out;
    return j;
}

namespace {
// MG-4221: exactly the header line `HITS louder`. Any other HITS line is no line of a chart.
bool hitsLine(std::string_view line) {
    constexpr std::string_view kLine = "HITS louder";
    return line.substr(0, kLine.size()) == kLine && line.find_first_not_of(" \t\r", kLine.size()) == std::string_view::npos;
}
// Does the text begin with the song header? Blank lines, "#" lines, a CHART line and a HITS louder line may stand before SONG.
bool startsSong(const std::string& text) {
    for (const auto& line : splitLines(text))
        if (!blank(line) && line[0] != '#' && line.rfind("CHART ", 0) != 0 && !hitsLine(line)) return line.rfind("SONG ", 0) == 0;
    return false;
}
// Does the line begin like a line of a chart?
bool startsChartLine(const std::string& text) {
    if (startsStatement(text) || startsBars(text) || hitsLine(splitLines(text).front())) return true;
    static const std::set<std::string> words{"BAR", "BARS", "CLEAR", "DROP", "BEND", "DIP", "SWELL", "CC", "PROGRAM", "PUMP",
                                             "SEED", "SWING", "CHORDS"};
    const std::string word = text.substr(0, text.find_first_of(" \t\r\n"));
    return words.count(word) || chart::dialectInfo(chart::Dialect::Funk).drum(word) || chart::dialectInfo(chart::Dialect::Industrial).drum(word);
}

int lineAtEnd(const std::string& text) { return 1 + static_cast<int>(std::count(text.begin(), text.end(), '\n')); }

// The line on which two texts meet, joined exactly, with the seam marked.
std::string seamShown(const std::string& before, const std::string& after) {
    const std::string left = splitLines(before).back(), right = splitLines(after).front();
    return (left.size() > 200 ? left.substr(left.size() - 200) : left) + " <<SEAM>> " + right.substr(0, 200);
}

// Where the chart of a reply begins: at the SONG line, or at a CHART or HITS louder line above it with only blank and comment
// lines (and the other of the two) between them, as midi-export reads the file.
std::optional<std::size_t> chartStart(std::string_view text) {
    std::size_t at = text.rfind("SONG ", 0) == 0 ? 0 : text.find("\nSONG ");
    if (at == std::string_view::npos) return std::nullopt;
    if (text[at] == '\n') ++at;
    bool chartLine = false;
    for (std::size_t lineStart = at; lineStart > 0;) {  // lineStart - 1 is the line break that ends the line above
        const std::size_t breakBefore = lineStart >= 2 ? text.rfind('\n', lineStart - 2) : std::string_view::npos;
        const std::size_t from = breakBefore == std::string_view::npos ? 0 : breakBefore + 1;
        const std::string_view above = text.substr(from, lineStart - 1 - from);
        if ((!chartLine && above.rfind("CHART ", 0) == 0) || hitsLine(above)) {
            chartLine = chartLine || above.front() == 'C';
            at = lineStart = from;
            continue;
        }
        const bool blankOrComment = above.find_first_not_of(" \t\r") == std::string_view::npos || above.front() == '#';
        if (!blankOrComment) break;
        lineStart = from;
    }
    return at;
}

// MG-4250: how many bars the lines of the pattern have written before line `before` (both lines from 1). The program's own
// chart reader counts, so every metre, unit= and repeat is read as in the export. BARS lines only promise bars and are left
// out. 0: the reader does not know the pattern.
int barsWritten(const std::vector<std::string>& lines, const std::string& pattern, int patLine, int before, std::string_view dialect) {
    std::string text;
    for (int i = 1; i < before; ++i) {
        const std::string& line = lines[static_cast<std::size_t>(i - 1)];
        if (i < patLine || firstWord(line) != "BARS") text += line;
        text += '\n';
    }
    const auto start = chartStart(text);
    if (!start) return 0;
    int bars = 0;
    for (const auto d : {chart::Dialect::Funk, chart::Dialect::Industrial}) {
        if ((dialect == "funk" || dialect == "industrial") && dialect != chart::dialectName(d)) continue;
        const chart::ChartDocument doc = readAtJoin(std::string_view(text).substr(*start), d);
        if (!doc.patterns.empty() && doc.patterns.back().name == pattern) bars = std::max(bars, doc.patterns.back().bars);
    }
    return bars;
}

// MG-4250: does a pattern of `bars` bars fill every plain place (no once, loop, from= or skip=) evenly? No plain place: false,
// nothing confirms the length.
bool fillsItsPlaces(const std::string& text, const std::string& pattern, int bars, std::string_view dialect) {
    const auto start = chartStart(text);
    if (!start || bars < 1) return false;
    for (const auto d : {chart::Dialect::Funk, chart::Dialect::Industrial}) {
        if ((dialect == "funk" || dialect == "industrial") && dialect != chart::dialectName(d)) continue;
        const chart::ChartDocument doc = readAtJoin(std::string_view(text).substr(*start), d);
        int places = 0, filled = 0;
        for (const auto& section : doc.sections)
            for (const auto& u : section.uses)
                if (u.pattern == pattern && !u.once && !u.loop && u.start == 0 && u.skip.empty()) {
                    ++places;
                    filled += (u.b - u.a + 1) % bars == 0;
                }
        if (places > 0) return filled == places;
    }
    return false;
}

// MG-4250 FR-015: the lines at a seam that the text before the cut had already begun: the line that the cut goes through or follows, and
// every line that the next text wrote again (the second copy stands in the song, from the seam's line on).
void addCutLines(const Seam& s, std::set<int>& cutLines) {
    if (s.reading == "as_sent") cutLines.insert(s.line);
    if (s.kind != "repeat") return;
    const int lines = 1 + static_cast<int>(std::count(s.removed.begin(), s.removed.end(), '\n'));
    for (int k = 0; k < lines; ++k) cutLines.insert(s.line + k);
}

// What the BAR lines say against a join; "" when nothing does. A PAT copied from another one may leave bars out.
// Version 2 (MG-4250): bars count as the chart reader counts them, and the same BAR line may stand twice at the seam when
// nothing is on it or between the two and the pattern has all its bars: no gap, no bar too many, the length it promises.
// MG-4208: `twiceAt` (optional) gets, for each BAR line that stood twice and was let stand, the line of the empty first
// one and the line of the second.
// `cutLines`: the lines at a seam that the text before the cut had already begun (addCutLines). A PAT line among them is a cut in its
// pattern; a PAT line that only the next text has is not, since a line lost at that cut stood before it.
std::string barProblem(const std::string& text, const std::set<int>& seamLines, const std::set<int>& cutLines, std::string_view dialect,
                       std::vector<std::pair<int, int>>* twiceAt = nullptr) {
    const std::string rule = "bar rule " + std::to_string(kBarRuleVersion) + ": ";
    std::string pattern;
    bool copied = false, seam = false;
    int last = 0, length = 0, n = 0, patLine = 0;
    bool notes = false;  // the pattern has a note or drum line
    bool empty = false;  // nothing on the last BAR line and nothing but blank lines and comments since
    int twice = 0;       // the BAR that stands twice at the seam: every later BAR line and the whole length are judged; 0: none
    int lastLine = 0, lastBefore = 0;  // the last BAR line, and the BAR number before it
    bool startedBefore = false;        // a note or a BAR line stands before the last BAR line
    const auto lines = splitLines(text);
    const auto written = [&] { return std::max(last, notes ? std::max(1, barsWritten(lines, pattern, patLine, n, dialect)) : 0); };
    const auto endLost = [&] { return !pattern.empty() && seam && !copied && last < length && written() < length; };
    const auto twiceProblem = [&]() -> std::string {
        if (pattern.empty() || twice == 0) return {};
        const int bars = std::max(last, barsWritten(lines, pattern, patLine, n, dialect));
        if (length > 0 ? bars == length : fillsItsPlaces(text, pattern, bars, dialect)) return {};
        return rule + "BAR " + std::to_string(twice) + " of PAT " + pattern + " stands twice at the seam and the part has " + std::to_string(bars) +
               (bars == 1 ? " bar" : " bars") + (length > 0 ? ", not " + std::to_string(length) + " as BARS says" : std::string(", which its places don't confirm"));
    };
    for (const auto& line : lines) {
        ++n;
        seam = seam || twice > 0 || seamLines.count(n) > 0;
        std::istringstream words(line);
        std::string word, next;
        words >> word;
        if ((word == "PAT" || word == "SECTION" || word == "END") && endLost())
            return rule + "the last bar of PAT " + pattern + " may be missing at the seam before line " + std::to_string(n);
        if (word == "PAT" || word == "SECTION" || word == "END")
            if (const std::string why = twiceProblem(); !why.empty()) return why;
        if (word == "PAT") {
            words >> pattern;
            copied = false;
            while (words >> next) copied = copied || next == "=";
            last = length = lastLine = lastBefore = twice = 0;
            patLine = n;
            notes = empty = startedBefore = false;
            seam = cutLines.count(n) > 0;  // a PAT line with the cut in it or right behind it: the first BAR line of the part is judged too
        } else if (word == "SECTION" || word == "END") {
            pattern.clear();
        } else if (word == "BARS") {
            words >> length;
            empty = false;  // FR-013: only blank lines and comments may stand between the two
        } else if (word == "BAR" && !pattern.empty()) {
            int bar = 0;
            words >> bar;
            const bool bare = !(words >> next) || next[0] == '#';
            const std::string where = "BAR " + std::to_string(bar) + " of PAT " + pattern + " (line " + std::to_string(n) + ")";
            // MG-4182 (research 2026-12-22): only BAR lines at a seam are judged; the model's own text away from it is not
            if (seam && bar <= last) {
                if (bar != last || !empty || !bare) return rule + where + " repeats a bar or goes back";
                const int before = startedBefore ? std::max(lastBefore, barsWritten(lines, pattern, patLine, lastLine, dialect)) : 0;
                if (!copied && before != bar - 1)
                    return rule + where + " stands twice at the seam, after " + std::to_string(before) + (before == 1 ? " bar" : " bars");
                twice = bar;
                if (twiceAt) twiceAt->push_back({lastLine, n});
            }
            if (seam && !copied && bar > last + 1 && bar > written() + 1) return rule + "a bar may be missing at the seam before " + where;
            empty = bare && bar != twice;  // twice, not three times
            startedBefore = last > 0 || notes;
            lastBefore = last;
            last = bar;
            lastLine = n;
            seam = seamLines.count(n) > 0;  // a BAR line on the seam: the next BAR line is judged too
        } else if (!pattern.empty() && !word.empty() && word[0] != '#') {
            empty = false;
            notes = notes || isBarOfNotes(line) || word == "N" || drumShape(line).second > 0;
        }
    }
    return {};
}
// MG-4182: up to n whole UTF-8 characters at the end (or start) of a text.
std::string lastChars(const std::string& s, std::size_t n) {
    std::size_t at = s.size();
    for (std::size_t k = 0; k < n && at > 0; ++k) {
        --at;
        while (at > 0 && (static_cast<unsigned char>(s[at]) & 0xC0) == 0x80) --at;
    }
    return s.substr(at);
}
std::string firstChars(const std::string& s, std::size_t n) {
    std::size_t at = 0;
    for (std::size_t k = 0; k < n && at < s.size(); ++k) {
        ++at;
        while (at < s.size() && (static_cast<unsigned char>(s[at]) & 0xC0) == 0x80) ++at;
    }
    return s.substr(0, at);
}
bool endsSong(const std::string& text) {
    const auto lines = splitLines(text);
    const auto last = std::find_if(lines.rbegin(), lines.rend(), [](const std::string& l) { return !blank(l); });
    return last != lines.rend() && last->rfind("END OF SONG", 0) == 0;
}
}  // namespace

Join joinContinued(const std::vector<StreamReply>& replies, std::string_view dialect) {
    Join j;
    j.rule = "undecided";
    auto hold = [&j](std::string why) {
        j.resolved = false;
        j.text.clear();
        j.seams.clear();
        j.unresolvedNote = std::move(why);
        return j;
    };
    if (replies.empty() || blank(replies.back().text)) return hold("the last reply holds no text");
    std::vector<int> earlier;
    for (std::size_t i = 0; i + 1 < replies.size(); ++i)
        if (!blank(replies[i].text)) earlier.push_back(static_cast<int>(i + 1));
    // A cut between CHART and SONG is a seam, not a new start: the earlier replies hold a CHART line and no SONG line.
    std::vector<std::string> before;
    for (auto r = replies.begin(); r + 1 != replies.end(); ++r) before.push_back(r->text);
    if (chartLineWithoutSong(before)) earlier.clear();
    if (!earlier.empty() && startsSong(replies.back().text)) {  // never added to the earlier text
        if (!endsSong(replies.back().text)) return hold("the last reply starts the song again and is not a whole song");
        j.rule = "last_alone";
        j.setAside = earlier;
        j.text = replies.back().text;
        return j;
    }
    if (!earlier.empty()) {  // MG-4199: the last reply begins with the very first line of the whole reply
        const auto first = std::find_if(replies.begin(), replies.end(), [](const StreamReply& r) { return !blank(r.text); });
        const int restart = restartsReply(first->text, replies.back().text);
        if (restart < 0) return hold("the last reply starts the reply again and is not a whole song");
        if (restart > 0) {
            j.rule = "restart";
            j.setAside = earlier;
            j.text = replies.back().text;
            return j;
        }
    }
    std::string out;
    std::vector<const std::string*> texts;  // the texts in order; blank replies (only thinking) are left out
    for (const auto& r : replies)
        if (!blank(r.text)) texts.push_back(&r.text);
    bool oneReading = false;
    for (std::size_t k = 0; k < texts.size(); ++k) {
        const StreamReply r{{}, *texts[k]};
        if (out.empty()) { out = r.text; continue; }
        const std::string why = findRepeat(splitLines(trimEndNewlines(out)), splitLines(trimStartNewlines(r.text)), out.back() == '\n').hold;
        if (!why.empty()) return hold("at the seam after line " + std::to_string(lineAtEnd(trimEndNewlines(out))) + ": " + why);
        const Join two = joinTurns({out, r.text});
        const bool repeat = two.resolved && two.seams.size() == 1 && two.seams[0].kind == "repeat";
        const int line = lineAtEnd(out);
        if (repeat) {
            out = two.text;
            j.seams.push_back(two.seams[0]);
        } else if (out.back() == '\n' && startsChartLine(trimStartNewlines(r.text))) {
            out += r.text;  // exactly as they came
            j.seams.push_back({"line_end", "joined at a line end"});
        } else {
            const std::string shown = "the replies meet inside line " + std::to_string(line) + ": " + seamShown(out, r.text);
            if (dialect != "funk" && dialect != "industrial" && dialect != "mixed")
                return hold(shown + "; no dialect was given to read the cut against (funk, industrial or mixed); give --dialect at the next factory run or factory rerun, for the songs sent from then on");  // MG-4210
            // research's ruling of 2026-12-22: digits directly on both sides of the cut hold the cell (a number may be cut in two)
            if (std::isdigit(static_cast<unsigned char>(out.back())) && std::isdigit(static_cast<unsigned char>(r.text.front())))
                return hold(shown + "; digits stand on both sides of the cut, so a number may be cut in two");
            // MG-4182: both readings over the whole text, the earlier seams as decided and the later texts as sent
            std::string rest;
            for (std::size_t m = k + 1; m < texts.size(); ++m) rest += *texts[m];
            std::string left = out;
            while (!left.empty() && (left.back() == ' ' || left.back() == '\t')) left.pop_back();
            const std::string sent = out + r.text, broken = left + "\n" + r.text;
            const auto lines = splitLines(trimEndNewlines(out));
            const bool drumBreak = !lines.empty() && wholeDrumLine(lines) && startsDrumLane(splitLines(trimStartNewlines(r.text)).front());
            struct Reading {
                std::optional<std::string> midi;
                std::string why;  // why it is not clean
            };
            const auto read = [&](const std::string& text, std::set<int> at, std::set<int> in, bool breakRule) {
                Reading x;
                if (breakRule) { x.why = "a whole drum line meets the next lane (FR-029)"; return x; }
                for (const auto& s : j.seams) {
                    at.insert(s.line);
                    addCutLines(s, in);
                }
                j.barRuleVersion = kBarRuleVersion;
                if (std::string bars = barProblem(text + rest, at, in, dialect); !bars.empty()) { x.why = bars; return x; }
                x.midi = chartMidi(text + rest, dialect);
                if (!x.midi) x.why = "it does not export to MIDI";
                return x;
            };
            const Reading a = read(sent, {line}, {line}, drumBreak), b = read(broken, {line, line + 1}, {}, false);
            std::string reading, reason;
            if (a.midi && b.midi && *a.midi == *b.midi) reading = "as_sent", reason = "both readings give the same MIDI";
            else if (a.midi && b.midi) return hold(shown + "; both readings export to MIDI and the MIDI differs, so the rule cannot choose");
            else if (a.midi) reading = "as_sent", reason = "only the reading as sent reads as a song (with a break: " + b.why + ")";
            else if (b.midi) reading = "with_break", reason = "only the reading with a line break reads as a song (as sent: " + a.why + ")";
            else return hold(shown + "; neither reading reads as a song (as sent: " + a.why + "; with a break: " + b.why + ")");
            Seam s{"inside_line", "joined inside a line: " + reason};
            s.reading = reading;
            s.reason = reason;
            s.before = lastChars(out, 60);
            s.after = firstChars(r.text, 60);
            out = reading == "as_sent" ? sent : broken;
            j.seams.push_back(std::move(s));
            oneReading = true;
        }
        if (!repeat) j.seams.back().line = j.seams.back().reading == "with_break" ? line + 1 : line;
        j.joined = true;
    }
    if (j.joined) {  // the song may not start again or go on after its end
        int songs = 0;
        bool ended = false;
        for (const auto& line : splitLines(out)) {
            if (ended && !blank(line)) return hold("a reply goes on after the end of the song");
            songs += line.rfind("SONG ", 0) == 0;
            ended = ended || line.rfind("END OF SONG", 0) == 0;
        }
        if (songs > 1) return hold("a reply starts the song again");
        std::set<int> seamLines, cutLines;
        for (const auto& s : j.seams) {
            seamLines.insert(s.line);
            addCutLines(s, cutLines);
        }
        j.barRuleVersion = kBarRuleVersion;
        std::vector<std::pair<int, int>> twiceAt;
        if (const std::string problem = barProblem(out, seamLines, cutLines, dialect, &twiceAt); !problem.empty()) return hold(problem);
        for (const auto& [empty, second] : twiceAt) {  // MG-4208 FR-002: the seam names the empty BAR line it let stand
            Seam* at = nullptr;
            for (auto& s : j.seams)
                if (s.line <= second && (!at || s.line > at->line)) at = &s;
            if (!at) continue;
            const std::string said = "; an empty BAR line (line " + std::to_string(empty) + ") was written twice at the cut and counted once";
            at->note += said;
            if (at->kind == "inside_line") at->reason += said;
        }
        j.barRule = true;
        if (oneReading && !chartMidi(out, dialect))  // MG-4182 FR-005: the whole song, every seam as decided
            return hold("after every seam inside a line was decided, the whole song does not read as a song");
    }
    j.rule = !j.joined ? "one_text" : oneReading ? "one_reading" : "joined";
    j.text = out;
    return j;
}

std::optional<std::string> chartMidi(std::string_view text, std::string_view dialect) {
    std::vector<chart::Dialect> tries;
    if (dialect == "funk" || dialect == "mixed") tries.push_back(chart::Dialect::Funk);
    if (dialect == "industrial" || dialect == "mixed") tries.push_back(chart::Dialect::Industrial);
    const auto start = chartStart(text);
    if (!start) return std::nullopt;
    std::string_view part = text.substr(*start);
    if (const auto fence = part.find("\n```"); fence != std::string_view::npos) part = part.substr(0, fence);
    chart::ExpandOptions options;
    options.credit = "MG Chart";  // as midi-export of a standalone chart
    options.soundPrograms = false;
    options.wholeDrumRows = kJoinReading.wholeDrumRows;
    for (const auto d : tries) {
        auto result = chart::compileChart(part, d, options);
        if (!result) continue;
        bool error = !result.value().doc.fatal.empty();
        for (const auto& p : result.value().doc.problems) error = error || p.severity == chart::Severity::Error;
        if (error || result.value().smf.empty()) continue;
        return std::string(result.value().smf.begin(), result.value().smf.end());
    }
    return std::nullopt;
}

std::string joinedChartProblem(const Join& j, std::string_view dialect) {
    struct Found {
        int line = 0;
        std::string reason;
    };
    const auto firstError = [&](chart::Dialect d) -> std::optional<Found> {
        const chart::ChartDocument doc = readAtJoin(j.text, d);
        for (const auto& p : doc.problems)
            if (p.severity == chart::Severity::Error && p.phase == chart::Phase::Read && !p.songLevel && p.span.line > 0)
                return Found{p.span.line, p.message};
        if (!doc.fatal.empty()) return Found{0, doc.fatal};
        return std::nullopt;
    };
    if (dialect != "funk" && dialect != "industrial" && dialect != "mixed") return {};  // no dialect to read against
    std::vector<std::pair<std::string, chart::Dialect>> tries;
    if (dialect != "industrial") tries.push_back({"funk", chart::Dialect::Funk});
    if (dialect != "funk") tries.push_back({"industrial", chart::Dialect::Industrial});
    std::optional<Found> first;
    for (const auto& [name, d] : tries) {
        const auto found = firstError(d);
        if (!found) return {};
        if (!first) first = found;
    }
    std::vector<int> seams = j.seamLines;
    for (const auto& s : j.seams)
        if (s.line > 0) seams.push_back(s.line);
    bool atSeam = false;
    for (int s : seams) atSeam = atSeam || (first->line > 0 && first->line >= s - 1 && first->line <= s + 1);
    const std::string as = tries.size() == 1 ? "a " + tries[0].first + " chart" : "a funk or an industrial chart";
    const std::string where = first->line == 0 ? "the reader stopped: " + first->reason
                                               : "line " + std::to_string(first->line) + ": " + first->reason;
    return "the joined text cannot be read as " + as + "; " + where +
           (atSeam ? " (at a seam: the join made this line)" : " (away from every seam: the model's own text)");
}

namespace {
bool readsAsChart(const chart::ChartDocument& doc) {  // as joinedChartProblem reads it
    if (!doc.fatal.empty()) return false;
    return std::none_of(doc.problems.begin(), doc.problems.end(), [](const chart::Diagnostic& p) {
        return p.severity == chart::Severity::Error && p.phase == chart::Phase::Read && !p.songLevel && p.span.line > 0;
    });
}
std::string andMore(int more) { return more > 0 ? "; " + std::to_string(more) + " more in this part" : std::string(); }

// The checks drum_rows, empty_bar and line_twice read the lines `from`..`to` (from 1, both counted) of one part.
void partSigns(const std::vector<std::string>& lines, const std::string& part, int from, int to, chart::Dialect dialect, std::vector<JoinSign>& signs) {
    std::optional<JoinSign> rows, empty, twice;  // the first place of each
    int moreRows = 0, moreEmpty = 0, moreTwice = 0;
    const auto found = [](std::optional<JoinSign>& first, int& more, JoinSign s) {
        if (first) ++more;
        else first = std::move(s);
    };
    struct Row {
        std::string drum;
        int steps = 0;
    };
    std::optional<Row> length;     // the first drum row of these bars whose steps can be counted
    std::set<std::string> drums;   // the drums that have a row in these bars
    std::string lastNotes;         // the line before, when it is an N line
    int openBar = 0, openLine = 0;  // a BAR line with nothing under it so far
    const auto closeBar = [&](int next) {
        if (openLine > 0 && openBar != next) found(empty, moreEmpty, {"empty_bar", openLine, "BAR " + std::to_string(openBar) + " of part " + part + " has nothing under it"});
        openLine = 0;
    };
    for (int n = from; n <= to; ++n) {
        std::string line = lines[static_cast<std::size_t>(n - 1)];
        while (!line.empty() && isSpace(line.back())) line.pop_back();
        const std::string word = firstWord(line);
        if (word.empty() || word[0] == '#') continue;
        if (word == "BAR") {
            std::istringstream words(line);
            std::string next;
            words >> next >> next;
            const int bar = barNumber(line);
            closeBar(bar);
            if (!(words >> next) || next[0] == '#') openBar = bar, openLine = n;
            length.reset();
            drums.clear();
            lastNotes.clear();
            continue;
        }
        openLine = 0;
        if (word == "N" && line == lastNotes) found(twice, moreTwice, {"line_twice", n, "the same N line stands twice in a row in part " + part});
        lastNotes = word == "N" ? line : std::string();
        if (!chart::dialectInfo(dialect).drum(word)) continue;
        if (!drums.insert(word).second) found(twice, moreTwice, {"line_twice", n, "the drum " + word + " has two rows in the same bars of part " + part});
        if (line.find('(') != std::string::npos) continue;  // a repeat in brackets: the characters are not the steps
        const int steps = drumShape(line.substr(0, line.find('#'))).second;
        if (steps == 0) continue;
        if (!length) length = Row{word, steps};
        else if (length->steps != steps)
            found(rows, moreRows, {"drum_rows", n, "the drum rows " + length->drum + " and " + word + " of part " + part + " have " + std::to_string(length->steps) + " and " +
                                                       std::to_string(steps) + " steps in the same bars"});
    }
    closeBar(0);
    for (auto* s : {&rows, &empty, &twice})
        if (*s) {
            (*s)->note += andMore(s == &rows ? moreRows : s == &empty ? moreEmpty : moreTwice);
            signs.push_back(**s);
        }
}
}  // namespace

JoinSigns joinSigns(const Join& j, std::string_view dialect) {
    JoinSigns out;
    std::optional<chart::ChartDocument> read;
    for (const auto d : {chart::Dialect::Funk, chart::Dialect::Industrial}) {
        if (read || ((dialect == "funk" || dialect == "industrial") && dialect != chart::dialectName(d))) continue;
        chart::ChartDocument doc = readAtJoin(j.text, d);
        if (readsAsChart(doc)) read = std::move(doc);
    }
    if (!read) return out;
    out.checked = true;
    const chart::ChartDocument& doc = *read;
    const auto lines = splitLines(j.text);
    const int count = static_cast<int>(lines.size());
    const auto text = [&](int n) -> const std::string& { return lines[static_cast<std::size_t>(n - 1)]; };

    // Which part each line belongs to, and the lines of each part.
    struct Part {
        int from = 0, to = 0;
        bool judged = true;  // no BARS line, no metre or unit of its own, no copy: its length is what its lines write
    };
    std::map<std::string, Part> parts;
    std::vector<std::string> partOf(lines.size() + 1);
    std::string part;
    for (int n = 1; n <= count; ++n) {
        std::istringstream words(text(n));
        std::string word, name;
        words >> word;
        if (word == "SECTION" || word == "END") part.clear();
        if (word == "PAT" && words >> name) {
            part = name;
            parts[part] = Part{n, n, true};
            for (std::string more; words >> more;)
                if (more == "=" || more.rfind("metre=", 0) == 0 || more.rfind("unit=", 0) == 0) parts[part].judged = false;
        }
        if (part.empty()) continue;
        partOf[static_cast<std::size_t>(n)] = part;
        parts[part].to = n;
        if (word == "BARS") parts[part].judged = false;
    }

    // The parts at a seam: those of the last line with text before it and of the first one after it.
    std::set<std::string> atSeam;
    std::vector<int> sameLine;  // both lines at the seam are equal: the second one
    for (std::size_t i = 0; i < j.seams.size(); ++i) {
        const Seam& s = j.seams[i];
        const int line = s.line > 0 ? s.line : i < j.seamLines.size() ? j.seamLines[i] : 0;
        if (line < 1 || line > count) continue;
        int before = line, after = line;
        if (!(s.kind == "cut_line" || s.reading == "as_sent")) {  // the next text begins on this line
            for (--before; before > 1 && blank(text(before));) --before;
            while (after < count && blank(text(after))) ++after;
        }
        for (const int n : {before, after})
            if (n >= 1 && !partOf[static_cast<std::size_t>(n)].empty()) atSeam.insert(partOf[static_cast<std::size_t>(n)]);
        const std::string word = firstWord(text(after));
        if (before >= 1 && before != after && !word.empty() && text(before) == text(after) && !isBarOfNotes(text(after)) && word != "BAR") sameLine.push_back(after);
    }

    std::set<std::string> copiedFrom;
    std::map<std::string, int> uses;                      // every place
    std::map<std::string, std::set<int>> plain;           // the lengths of the places without once, loop, from= and skip=
    for (const auto& p : doc.patterns)
        if (!p.copiedFrom.empty()) copiedFrom.insert(p.copiedFrom);
    for (const auto& section : doc.sections)
        for (const auto& u : section.uses) {
            ++uses[u.pattern];
            if (!u.once && !u.loop && u.start == 0 && u.skip.empty()) plain[u.pattern].insert(u.b - u.a + 1);
        }

    static const std::set<int> kUsual{1, 2, 4, 8, 12, 16, 24, 32};
    for (const auto& p : doc.patterns) {  // part_length
        const auto known = parts.find(p.name);
        if (atSeam.count(p.name) == 0 || known == parts.end() || !known->second.judged || copiedFrom.count(p.name) || kUsual.count(p.bars) || p.bars < 1) continue;
        const std::set<int>& places = plain[p.name];
        if (places.empty() || std::any_of(places.begin(), places.end(), [&](int bars) { return bars % p.bars == 0; })) continue;
        std::string all;
        for (int bars : places) all += (all.empty() ? "" : ", ") + std::to_string(bars);
        out.signs.push_back({"part_length", known->second.from, "part " + p.name + " is " + std::to_string(p.bars) + " bars long and fits none of its places (" + all + " bars)"});
    }
    for (const auto& p : doc.patterns)  // unplaced_part
        if (atSeam.count(p.name) == 0 && uses.count(p.name) == 0 && copiedFrom.count(p.name) == 0)
            out.signs.push_back({"unplaced_part", p.line, "part " + p.name + " is written and never placed"});
    std::vector<JoinSign> inParts;
    for (const auto& [name, p] : parts)
        if (atSeam.count(name)) partSigns(lines, name, p.from + 1, p.to, doc.dialect, inParts);
    for (const int n : sameLine)
        if (std::none_of(inParts.begin(), inParts.end(), [&](const JoinSign& s) { return s.check == "line_twice" && s.line == n; }))
            inParts.push_back({"line_twice", n, "the two lines at the cut are the same"});
    for (const char* check : kJoinChecks)
        for (auto& s : inParts)
            if (s.check == check) out.signs.push_back(s);
    return out;
}

Join joinExactly(const std::vector<StreamReply>& replies) {
    Join j;
    for (const auto& r : replies) {
        if (r.text.empty()) continue;
        if (!j.text.empty()) {
            j.joined = true;
            j.seams.push_back({"accepted", seamShown(j.text, r.text), lineAtEnd(j.text)});
        }
        j.text += r.text;
    }
    return j;
}

StreamFacts streamFacts(std::string_view stream) {
    StreamFacts f;
    bool result = false, limitText = false, otherModel = false;
    const auto namesLimit = [](const std::string& t) {
        return t.find("exceeded") != std::string::npos && t.find("output token maximum") != std::string::npos;
    };
    for (std::size_t start = 0; start < stream.size();) {
        std::size_t nl = stream.find('\n', start);
        if (nl == std::string_view::npos) nl = stream.size();
        const auto line = stream.substr(start, nl - start);
        start = nl + 1;
        if (cliSyntheticUserLine(line)) {
            f.synthetic = true;
            if (!f.replies.empty()) f.replies.back().cutOff = true;
            continue;
        }
        if (cliRefusalRetryLine(line)) {  // MG-4119: Claude Code tries again after a safety stop; no cut, no continuation
            if (f.refusalRetries++ == 0)
                f.textBeforeRetry = std::any_of(f.replies.begin(), f.replies.end(), [](const StreamReply& r) { return !r.text.empty(); });
            continue;
        }
        auto parsed = Json::parse(line);
        if (!parsed.ok() || !parsed.value().isObject()) continue;
        const Json& ev = parsed.value();
        const std::string type = ev["type"].asString();
        if (type == "system" && ev["subtype"].asString() == "api_retry") {  // MG-4369: Claude Code repeated the request
            CliRepeatLine r;
            r.attempt = ev["attempt"].asInt();
            r.error = ev["error"].asString();
            if (ev["error_status"].isNumber()) r.status = ev["error_status"].asInt();
            f.repeatLines.push_back(std::move(r));
            continue;
        }
        if (type == "system" && ev["subtype"].asString() == "model_refusal_no_fallback") {
            if (f.safetyCategory.empty()) f.safetyCategory = ev["api_refusal_category"].asString();
            f.refusalEvent = true;
            continue;
        }
        if (type == "assistant") {
            const Json& msg = ev["message"];
            const std::string servedBy = msg["model"].asString();
            if (servedBy == kCliSyntheticModel) continue;  // Claude Code's own error text, not a reply of the model
            if (f.model.empty()) f.model = servedBy;
            if (!servedBy.empty() && servedBy != f.model) otherModel = true;
            const std::string id = msg["id"].asString();
            if (f.replies.empty() || f.replies.back().id != id) f.replies.push_back(StreamReply{id, {}, {}, {}, false});
            StreamReply& r = f.replies.back();
            if (msg["content"].isArray())
                for (const auto& c : msg["content"].asArray())
                    if (c["type"].asString() == "text") r.text += c["text"].asString();
            if (const std::string stop = msg["stop_reason"].asString(); !stop.empty()) {
                r.stopReason = stop;
                if (msg["usage"]["output_tokens"].isInt()) r.outputTokens = msg["usage"]["output_tokens"].asInt();
            }
        } else if (type == "result" && !result) {
            result = true;
            // MG-4619: neither the result line nor the last reply reported how the reply ended
            f.stopReasonInferred = ev["stop_reason"].asString().empty() && (f.replies.empty() || f.replies.back().stopReason.empty());
            f.errorText = ev["result"].asString();
            if (ev["is_error"].asBool(false) && ev["stop_reason"].asString() == "refusal") {  // MG-4119
                f.safetyStop = true;
                f.safetyTerminalReason = ev["terminal_reason"].asString();
            }
            if (ev["safety_stops"].isNumber()) f.safetyStops = ev["safety_stops"].asInt();
            limitText = ev["is_error"].asBool(false) && namesLimit(f.errorText);
            if (ev["num_turns"].isInt()) f.numTurns = ev["num_turns"].asInt();
            if (ev["usage"]["output_tokens"].isInt()) f.outputTokens = ev["usage"]["output_tokens"].asInt();
        }
    }
    f.outputLimitError = limitText && !otherModel && !f.safetyStop;
    if (!f.outputLimitError) f.errorText.clear();
    f.otherModel = otherModel;
    if (f.safetyStop && f.safetyCategory.empty()) f.safetyCategory = "unknown";
    return f;
}

Json safetyStopJson(const StreamFacts& f) {
    if (!f.safetyStop && f.refusalRetries == 0) return Json();
    return Json(JsonObject{{"stopped", Json(f.safetyStop)}, {"category", Json(f.safetyCategory)},
                           {"stop_reason", Json(f.safetyStop ? "refusal" : "")}, {"terminal_reason", Json(f.safetyTerminalReason)},
                           {"safety_stops", f.safetyStops ? Json(*f.safetyStops) : Json()},
                           {"retries", Json(static_cast<std::int64_t>(f.refusalRetries))}});
}

std::vector<std::string> continuationSigns(const StreamFacts& f, const StructuredResponse& r, int maxTokens) {
    const auto atLimit = [](StopReason s) { return s == StopReason::MaxTokens || s == StopReason::ContextWindowExceeded; };
    std::vector<std::string> signs;
    if (f.synthetic) signs.push_back("synthetic_message");
    if (f.numTurns.value_or(0) > 1) signs.push_back("num_turns");
    if (std::max(f.outputTokens.value_or(0), r.usage.reported ? r.usage.outputTokens : 0) > maxTokens) signs.push_back("output_tokens");
    if (f.replies.size() > 1) signs.push_back("message_ids");
    if (r.ok && !atLimit(r.stopReason) &&
        std::any_of(f.replies.begin(), f.replies.end(), [&](const StreamReply& x) { return atLimit(parseStopReason(x.stopReason)); }))
        signs.push_back("reply_stop_reason");
    return signs;
}

std::vector<std::string> assistantTurnTexts(std::string_view stream) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start < stream.size()) {
        std::size_t nl = stream.find('\n', start);
        if (nl == std::string_view::npos) nl = stream.size();
        const auto line = stream.substr(start, nl - start);
        start = nl + 1;
        auto ev = Json::parse(line);
        if (!ev.ok() || !ev.value().isObject() || ev.value()["type"].asString() != "assistant") continue;
        if (ev.value()["message"]["model"].asString() == kCliSyntheticModel) continue;  // MG-3912: not a turn of the model
        std::string text;
        const Json& content = ev.value()["message"]["content"];
        if (content.isArray())
            for (const auto& c : content.asArray())
                if (c["type"].asString() == "text") text += c["text"].asString();
        if (!text.empty()) out.push_back(text);
    }
    return out;
}

}  // namespace mg::ai::factory
