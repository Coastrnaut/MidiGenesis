// MG-4310, MG-5030: see metre_words.h. A plain scan over the words of the text, without regular expressions.
#include "metre_words.h"

#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <string_view>
#include <vector>

#include "midigenesis/ai/ai.h"

namespace mg::ai::detail {
namespace {

// What stands between a word and the one before it. A comma, a full stop, a dash or a bracket ends a clause.
enum class Gap { Space, Hyphen, Clause };

struct Word {
    std::string text;  // lower case
    std::size_t from = 0, to = 0;
    Gap before = Gap::Clause;
};

using Words = std::vector<Word>;

bool letter(char ch) {
    const auto c = static_cast<unsigned char>(ch);
    return std::isalnum(c) || c >= 0x80;
}

std::vector<Word> split(std::string_view s) {
    std::vector<Word> out;
    std::size_t i = 0;
    Gap gap = Gap::Clause;
    while (i < s.size()) {
        if (s.substr(i, 2) == "\xE2\x80") {  // a dash, a typographic quote or an ellipsis is no letter
            gap = Gap::Clause;
            i += 3;
            continue;
        }
        if (!letter(s[i])) {
            const bool blank = s[i] == ' ' || s[i] == '\t';
            if (s[i] == '-' && i > 0 && letter(s[i - 1]) && i + 1 < s.size() && letter(s[i + 1])) gap = Gap::Hyphen;
            else if (!blank) gap = Gap::Clause;
            ++i;
            continue;
        }
        Word w;
        w.from = i;
        while (i < s.size() && letter(s[i]) && s.substr(i, 2) != "\xE2\x80")
            w.text += static_cast<char>(std::tolower(static_cast<unsigned char>(s[i++])));
        w.to = i;
        w.before = out.empty() ? Gap::Clause : gap;
        out.push_back(std::move(w));
        gap = Gap::Space;
    }
    return out;
}

bool in(std::initializer_list<std::string_view> list, std::string_view w) { return std::find(list.begin(), list.end(), w) != list.end(); }

int numberWord(std::string_view w) {  // 0: no number from two to sixteen
    static constexpr std::string_view names[] = {"two", "three", "four", "five", "six", "seven", "eight", "nine",
                                                 "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen"};
    for (int i = 0; i < 15; ++i)
        if (names[i] == w) return i + 2;
    return 0;
}
int numberOrDigits(std::string_view w) {
    if (const int n = numberWord(w)) return n;
    if (w.size() == 1 && w[0] >= '2' && w[0] <= '9') return w[0] - '0';
    if (w.size() == 2 && w[0] == '1' && w[1] >= '0' && w[1] <= '6') return 10 + (w[1] - '0');
    return 0;
}
int beatNumber(std::string_view w) { return w == "two" ? 2 : w == "four" ? 4 : w == "eight" ? 8 : w == "sixteen" ? 16 : 0; }
int beatName(std::string_view w) {
    return in({"quarter", "quarters"}, w) ? 4 : in({"eighth", "eighths"}, w) ? 8 : in({"sixteenth", "sixteenths"}, w) ? 16 : 0;
}
bool metreNoun(std::string_view w) { return in({"time", "metre", "meter"}, w); }

// A word that is counted: the number before it says how many of them there are.
bool counted(std::string_view w) {
    if (in({"bar", "bars", "beat", "beats", "measure", "measures", "part", "parts", "section", "sections", "phrase", "phrases", "times",
            "minute", "minutes", "second", "seconds", "hour", "hours", "note", "notes", "chord", "chords", "voice", "voices", "track",
            "tracks", "layer", "layers", "verse", "verses", "chorus", "choruses"}, w))
        return true;
    for (const auto& [name, role] : instrumentWords())
        if (w == name || w == name + "s") return true;
    return false;
}

struct Text {
    const std::string& raw;
    const Words& words;
    // The word k places after the first of `i`, when it belongs to the same clause.
    const Word* next(std::size_t i) const { return i < words.size() && words[i].before != Gap::Clause ? &words[i] : nullptr; }
    const Word* before(std::size_t i) const { return i > 0 && words[i].before != Gap::Clause ? &words[i - 1] : nullptr; }
    std::string quote(std::size_t first, std::size_t last) const {
        return raw.substr(words[first].from, words[last].to - words[first].from);
    }
};

// "not a waltz", "no waltz", "not a slow waltz": where the refusal starts, or the word itself.
std::size_t refusalStart(const Text& t, std::size_t at) {
    std::size_t i = at;
    bool described = false, article = false;  // "not a slow waltz"; but not "no drums in waltz time"
    while (t.before(i)) {
        --i;
        const std::string& w = t.words[i].text;
        if (in({"not", "no", "never", "without"}, w)) return i;
        if (!article && in({"a", "an", "the", "any", "in"}, w)) article = true;
        else if (!article && !described && !counted(w)) described = true;
        else return at;
    }
    return at;
}

enum class Pair { None, Metre, Unread };

// The two words at i and i+1 as a metre ("three-four", "in six eight", "three-quarter time").
Pair pairAt(const Text& t, std::size_t i, std::pair<int, int>& meter) {
    const auto& w = t.words;
    const int upper = numberWord(w[i].text);
    if (!upper || i + 1 >= w.size() || w[i + 1].before == Gap::Clause) return Pair::None;
    const int byNumber = beatNumber(w[i + 1].text), byName = beatName(w[i + 1].text);
    if (!byNumber && !byName) return Pair::None;
    meter = {upper, byNumber ? byNumber : byName};
    const Word* after = t.next(i + 2);
    const Word* before = t.before(i);
    const bool hyphen = w[i + 1].before == Gap::Hyphen;
    const bool noun = after && metreNoun(after->text);
    if (byName) {
        if (noun) return Pair::Metre;
        const bool speaksOfMetre = !after || in({"feel", "groove"}, after->text);
        return speaksOfMetre && before && in({"in", "a", "an"}, before->text) ? Pair::Unread : Pair::None;
    }
    if (after && hyphen && after->text == "beat" && after->before == Gap::Space) return Pair::Unread;  // "a three-four beat"
    if (after && (counted(after->text) || numberWord(after->text))) return Pair::None;                 // "three four-bar phrases"
    if (after && after->before == Gap::Hyphen && !noun) return Pair::None;                              // "three four-piece bands"
    if (before && (numberWord(before->text) || before->text == "one")) return Pair::None;              // "one two three four"
    if (noun || (after && in({"feel", "groove"}, after->text)) || (before && before->text == "in")) return Pair::Metre;
    if (!hyphen) return Pair::None;  // two counts side by side
    if (!after || (before && in({"a", "an"}, before->text))) return Pair::Metre;
    return Pair::Unread;
}

// "in seven", "in seven with a heavy bass"; "in two parts" and "in four and a half minutes" say nothing about the metre. From five up
// every word that isn't counted leaves it a metre ("in seven swing"); "in two languages" is too common for that.
bool loneNumber(const Text& t, std::size_t i) {
    if (!t.before(i) || t.words[i - 1].text != "in" || t.words[i].before != Gap::Space) return false;
    const Word* after = t.next(i + 1);
    if (!after) return true;
    if (after->before == Gap::Hyphen) return false;
    if (after->text == "and") return !(t.next(i + 2) && t.words[i + 2].text == "a" && t.next(i + 3) && t.words[i + 3].text == "half");
    if (numberWord(t.words[i].text) >= 5) {
        return !counted(after->text) && !numberWord(after->text) &&
               !in({"to", "or", "different", "more", "octave", "octaves", "key", "keys", "step", "steps", "movement", "movements", "day",
                    "days", "week", "weeks", "year", "years", "language", "languages"}, after->text);
    }
    return metreNoun(after->text) ||
           in({"with", "at", "for", "on", "by", "but", "over", "feel", "groove", "please", "throughout"}, after->text);
}

// "three beats to the bar", "4 beats per bar", "two beats in a bar": the number of words it takes, or 0.
std::size_t beatsToTheBar(const Text& t, std::size_t i) {
    const auto word = [&](std::size_t k, std::initializer_list<std::string_view> list) {
        return t.next(i + k) && in(list, t.words[i + k].text);
    };
    if (!numberOrDigits(t.words[i].text) || !word(1, {"beats"})) return 0;
    if (word(2, {"per", "a", "every"}) && word(3, {"bar", "measure"})) return 4;
    if (word(2, {"to", "in"}) && word(3, {"the", "a", "each", "every"}) && word(4, {"bar", "measure"})) return 5;
    return 0;
}

}  // namespace

MetreWords metreWords(const std::string& prompt) {
    const Words words = split(prompt);
    const Text t{prompt, words};
    MetreWords out;
    std::string waltz;
    const auto unread = [&](std::size_t first, std::size_t last) {
        if (out.unread.empty()) out.unread = t.quote(first, last);
    };
    for (std::size_t i = 0; i < words.size(); ++i) {
        const std::string& w = words[i].text;
        const Word* after = t.next(i + 1);
        if (const std::size_t taken = beatsToTheBar(t, i)) {
            const int beats = numberOrDigits(w);
            if (beats > 4) unread(i, i + taken - 1);
            else if (!out.meter) {
                out.meter = std::make_pair(beats, 4);
                out.text = t.quote(i, i + taken - 1);
            }
            i += taken - 1;
            continue;
        }
        std::pair<int, int> meter;
        if (const Pair p = pairAt(t, i, meter); p != Pair::None) {
            const std::size_t first = t.before(i) && words[i - 1].text == "in" ? i - 1 : i;
            if (p == Pair::Unread) unread(first, i + 1);
            else if (!out.meter) {
                out.meter = meter;
                out.text = t.quote(i, i + 1);
            }
            if (t.next(i + 2) && metreNoun(words[i + 2].text)) ++i;
            ++i;
            continue;
        }
        if (after && after->text == "time" && in({"common", "cut"}, w)) {
            if (!out.meter) {
                out.meter = w == "common" ? std::make_pair(4, 4) : std::make_pair(2, 2);
                out.text = t.quote(i, i + 1);
            }
            ++i;
            continue;
        }
        if (w == "waltz" || w == "waltzes") {
            const std::size_t from = refusalStart(t, i);
            if (from == i) {
                waltz = "waltz";
            } else if (out.refused.empty()) {
                out.refused = t.quote(from, i);
                out.refusedAt = words[from].from;
            }
            continue;
        }
        if (numberWord(w) && loneNumber(t, i)) {
            unread(i - 1, i);
            continue;
        }
        const bool described = i > 0 && t.before(i) &&
                               in({"odd", "compound", "triple", "duple", "irregular", "changing", "mixed", "free"}, words[i - 1].text);
        if (w == "metre" || w == "meter") unread(described ? i - 1 : i, i);
        else if (w == "time" && after && in({"signature", "signatures"}, after->text)) unread(i, i + 1);
        else if (w == "time" && described && in({"odd", "compound", "triple"}, words[i - 1].text)) unread(i - 1, i);
    }
    if (!out.meter && !waltz.empty()) {
        out.meter = std::make_pair(3, 4);
        out.text = waltz;
        out.genreWord = true;
    }
    return out;
}

bool oneBeatMetreAt(const std::string& prompt, std::size_t end) {
    const Words rest = split(std::string_view(prompt).substr(end));
    if (rest.empty() || !in({"time", "metre", "meter", "signature"}, rest[0].text)) return false;
    for (std::size_t i = end; i < end + rest[0].from; ++i)
        if (prompt[i] != ' ' && prompt[i] != '\t' && prompt[i] != '-') return false;  // the next clause
    return !(rest.size() > 1 && rest[1].before != Gap::Clause && rest[1].text == "feel");
}

}  // namespace mg::ai::detail
