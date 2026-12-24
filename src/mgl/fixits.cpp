// MG-750 (R6-170): machine-applicable fixes. See include/midigenesis/mgl/fixits.h.
#include "midigenesis/mgl/fixits.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <set>

#include "midigenesis/core/text.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/lexer.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"

namespace mg::mgl {

namespace {

bool wordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

std::string lower(std::string s) { return mg::text::asciiLower(s); }  // MG-1023: shared helper
std::string upper(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

// The k-th '...' quoted part of a message ("" when absent).
std::string quoted(const std::string& msg, int k) {
    std::size_t pos = 0;
    for (int i = 0;; ++i) {
        const auto a = msg.find('\'', pos);
        if (a == std::string::npos) return {};
        const auto b = msg.find('\'', a + 1);
        if (b == std::string::npos) return {};
        if (i == k) return msg.substr(a + 1, b - a - 1);
        pos = b + 1;
    }
}

bool isJsonText(std::string_view t) {
    std::size_t i = t.rfind("\xEF\xBB\xBF", 0) == 0 ? 3 : 0;
    while (i < t.size() && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r' || t[i] == '\n')) ++i;
    return i < t.size() && t[i] == '{';
}

// Byte offset of the start of 1-based `line` (0 when unknown).
// MG-1979: a line break is "\r\n", "\n" or a "\r" not followed by "\n" (the lexer's rule).
std::size_t lineStart(std::string_view t, int line) {
    if (line <= 1) return 0;
    int l = 1;
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (t[i] == '\r' && i + 1 < t.size() && t[i + 1] == '\n') ++i;  // one break
        else if (t[i] != '\n' && t[i] != '\r') continue;
        if (++l == line) return i + 1;
    }
    return t.size();
}

// The offset of the line break that ends the line holding `from` (its first byte, so a CRLF end excludes the "\r").
std::size_t lineEnd(std::string_view t, std::size_t from) {
    const auto e = t.find_first_of("\r\n", from);
    return e == std::string_view::npos ? t.size() : e;
}

// The start of the next line after the break at `e` (lineEnd's result).
std::size_t afterBreak(std::string_view t, std::size_t e) {
    if (e < t.size() && t[e] == '\r' && e + 1 < t.size() && t[e + 1] == '\n') return e + 2;
    return e + 1;
}

// MG-1979: the line ending a fix writes: "\r\n" when the text's first line break is "\r\n", else "\n".
std::string lineEnding(std::string_view t) {
    const auto e = t.find_first_of("\r\n");
    return e != std::string_view::npos && t[e] == '\r' && e + 1 < t.size() && t[e + 1] == '\n' ? "\r\n" : "\n";
}

// First occurrence of `word` at or after `from` as a whole word (case-insensitive when asked). With `underscorePrefix`
// the word may follow '_' (a mode inside D_LYDIAN).
std::optional<std::size_t> findWord(std::string_view t, const std::string& word, std::size_t from, bool icase,
                                    bool underscorePrefix = false) {
    if (word.empty()) return std::nullopt;
    const std::string w = icase ? lower(word) : word;
    const std::string hay = icase ? lower(std::string(t)) : std::string(t);
    for (std::size_t p = hay.find(w, from); p != std::string::npos; p = hay.find(w, p + 1)) {
        const bool beforeOk = p == 0 || !wordChar(hay[p - 1]) || (underscorePrefix && hay[p - 1] == '_');
        const bool afterOk = p + w.size() >= hay.size() || !wordChar(hay[p + w.size()]);
        if (beforeOk && afterOk) return p;
    }
    return std::nullopt;
}

// The replacement written in the case style of the source token.
std::string styled(const std::string& source, const std::string& suggestion) {
    bool anyLower = false, anyUpper = false;
    for (char c : source) {
        anyLower = anyLower || std::islower(static_cast<unsigned char>(c));
        anyUpper = anyUpper || std::isupper(static_cast<unsigned char>(c));
    }
    if (anyUpper && !anyLower) return upper(suggestion);
    if (anyLower && !anyUpper) return lower(suggestion);
    return suggestion;
}

std::string hintSuggestion(const std::string& hint) {
    const std::string p = "did you mean ";
    if (hint.rfind(p, 0) != 0 || hint.empty() || hint.back() != '?') return {};
    return hint.substr(p.size(), hint.size() - p.size() - 1);
}

Fix textFix(std::string rationale, std::size_t start, std::size_t end, std::string replacement) {
    Fix f;
    f.rationale = std::move(rationale);
    FixEdit e;
    e.start = start;
    e.end = end;
    e.replacement = std::move(replacement);
    f.edits.push_back(std::move(e));
    return f;
}

std::optional<Fix> replaceWord(const Diagnostic& d, std::string_view text, const std::string& word, const std::string& suggestion,
                               const std::string& what, bool underscorePrefix = false) {
    if (word.empty() || suggestion.empty() || lower(word) == lower(suggestion)) return std::nullopt;
    if (isJsonText(text)) {
        if (d.path.empty()) return std::nullopt;
        auto j = Json::parse(text);
        if (!j.ok()) return std::nullopt;
        // the pointer must name a string member equal to the offending word
        const Json* cur = &j.value();
        std::size_t pos = 1;
        const std::string& ptr = d.path;
        while (pos <= ptr.size() && pos > 0) {
            const auto slash = ptr.find('/', pos);
            const std::string key = ptr.substr(pos, slash == std::string::npos ? std::string::npos : slash - pos);
            if (cur->isObject()) {
                if (!cur->contains(key)) return std::nullopt;
                cur = &(*cur)[key];
            } else if (cur->isArray()) {
                char* endp = nullptr;
                const long idx = std::strtol(key.c_str(), &endp, 10);
                if (key.empty() || *endp != '\0' || idx < 0 || static_cast<std::size_t>(idx) >= cur->size()) return std::nullopt;
                cur = &cur->asArray()[static_cast<std::size_t>(idx)];
            } else {
                return std::nullopt;
            }
            if (slash == std::string::npos) break;
            pos = slash + 1;
        }
        if (!cur->isString() || lower(cur->asString()) != lower(word)) return std::nullopt;
        Fix f;
        f.rationale = "replace '" + word + "' with the " + what + " '" + suggestion + "'";
        FixEdit e;
        e.pointer = d.path;
        e.value = cur->asString() == lower(cur->asString()) ? lower(suggestion) : suggestion;
        f.edits.push_back(std::move(e));
        return f;
    }
    const auto at = findWord(text, word, lineStart(text, d.location.line), true, underscorePrefix);
    if (!at) return std::nullopt;
    const std::string src(text.substr(*at, word.size()));
    const std::string rep = styled(src, suggestion);
    return textFix("replace '" + src + "' with the " + what + " '" + rep + "'", *at, *at + word.size(), rep);
}

std::vector<std::string> roleNames() {
    std::vector<std::string> v;
    for (int r = 0; r <= static_cast<int>(TrackRole::Other); ++r) v.push_back(roleName(static_cast<TrackRole>(r)));
    return v;
}

// "allowed: a, b, c" -> {a, b, c}
std::vector<std::string> allowedList(const std::string& hint) {
    std::vector<std::string> out;
    const std::string p = "allowed: ";
    if (hint.rfind(p, 0) != 0) return out;
    std::size_t s = p.size();
    while (s < hint.size()) {
        auto c = hint.find(", ", s);
        out.push_back(hint.substr(s, c == std::string::npos ? std::string::npos : c - s));
        if (c == std::string::npos) break;
        s = c + 2;
    }
    return out;
}

// Upper-case value words of an enum hint ("use CLOSE, OPEN, DROP2 or SPREAD").
std::vector<std::string> enumWords(const std::string& hint) {
    std::vector<std::string> out;
    std::string w;
    const auto flush = [&] {
        bool hasUpper = false, ok = !w.empty();
        for (char c : w) {
            hasUpper = hasUpper || std::isupper(static_cast<unsigned char>(c));
            ok = ok && (std::isupper(static_cast<unsigned char>(c)) || std::isdigit(static_cast<unsigned char>(c)) || c == '_');
        }
        if (ok && hasUpper) out.push_back(lower(w));
        w.clear();
    };
    for (char c : hint) {
        if (wordChar(c)) w += c;
        else flush();
    }
    flush();
    return out;
}

bool parseNumber(const std::string& s, double& v) {
    if (s.empty()) return false;
    char* e = nullptr;
    v = std::strtod(s.c_str(), &e);
    return e && *e == '\0';
}

// Number token (optional sign, digits, '.', '/') at or after `from`; returns [start, end).
std::optional<std::pair<std::size_t, std::size_t>> numberAfter(std::string_view t, std::size_t from, std::size_t limit) {
    for (std::size_t i = from; i < limit && i < t.size(); ++i) {
        const char c = t[i];
        const bool sign = (c == '-' || c == '+') && i + 1 < t.size() && std::isdigit(static_cast<unsigned char>(t[i + 1]));
        if (std::isdigit(static_cast<unsigned char>(c)) || sign) {
            if (i > 0 && wordChar(t[i - 1])) continue;
            std::size_t j = i + 1;
            while (j < t.size() && (std::isdigit(static_cast<unsigned char>(t[j])) || t[j] == '.')) ++j;
            return std::make_pair(i, j);
        }
    }
    return std::nullopt;
}

// value "lo..hi" -> clamp target text (the bound as written in the diagnostic)
std::optional<std::string> clampTarget(const std::string& valueText, const std::string& range) {
    const auto dots = range.find("..");
    if (dots == std::string::npos) return std::nullopt;
    const std::string lo = range.substr(0, dots), hi = range.substr(dots + 2);
    double v = 0, a = 0, b = 0;
    if (!parseNumber(valueText, v) || !parseNumber(lo, a) || !parseNumber(hi, b)) return std::nullopt;
    if (v < a) return lo;
    if (v > b) return hi;
    return std::nullopt;
}

std::optional<Fix> fixParamRange(const Diagnostic& d, std::string_view text) {
    // "parameter 'p' = 9 is outside 1..4"
    const std::string name = quoted(d.message, 0);
    const auto eq = d.message.find("' = ");
    const auto out = d.message.find(" is outside ");
    if (name.empty() || eq == std::string::npos || out == std::string::npos || isJsonText(text)) return std::nullopt;
    const std::string value = d.message.substr(eq + 4, out - eq - 4);
    auto target = clampTarget(value, d.message.substr(out + 12));
    if (!target) return std::nullopt;
    for (auto at = findWord(text, name, lineStart(text, d.location.line), true); at; at = findWord(text, name, *at + 1, true)) {
        const auto num = numberAfter(text, *at + name.size(), lineEnd(text, *at));
        if (!num) continue;
        double a = 0, b = 0;
        if (!parseNumber(std::string(text.substr(num->first, num->second - num->first)), a) || !parseNumber(value, b) || a != b) continue;
        return textFix("set parameter '" + name + "' to the nearest allowed value " + *target, num->first, num->second, *target);
    }
    return std::nullopt;
}

std::optional<Fix> fixRange(const Diagnostic& d, std::string_view text) {
    // "<what> <value> [unit] is out of range", hint "allowed: lo..hi [unit]" (e.g. "tempo 10 BPM is out of range")
    const std::string tail = " is out of range";
    if (d.message.size() <= tail.size() || d.message.compare(d.message.size() - tail.size(), tail.size(), tail) != 0) return std::nullopt;
    std::string head = d.message.substr(0, d.message.size() - tail.size());
    auto sp = head.rfind(' ');
    if (sp == std::string::npos || d.hint.rfind("allowed: ", 0) != 0 || isJsonText(text)) return std::nullopt;
    if (double probe = 0; !parseNumber(head.substr(sp + 1), probe)) {  // a trailing unit word: the value is the word before it
        head = head.substr(0, sp);
        sp = head.rfind(' ');
        if (sp == std::string::npos) return std::nullopt;
    }
    std::string value = head.substr(sp + 1);
    std::string range = d.hint.substr(9);
    range = range.substr(0, range.find(' '));
    auto target = clampTarget(value, range);
    if (!target) return std::nullopt;
    double v = 0;
    parseNumber(value, v);
    const std::size_t from = lineStart(text, d.location.line);
    for (std::size_t p = from; p < text.size();) {
        const auto num = numberAfter(text, p, text.size());
        if (!num) break;
        double a = 0;
        if (parseNumber(std::string(text.substr(num->first, num->second - num->first)), a) && a == v &&
            (num->second >= text.size() || !wordChar(text[num->second])))
            return textFix("set " + head.substr(0, sp) + " to the nearest allowed value " + *target, num->first, num->second, *target);
        p = num->second;
    }
    return std::nullopt;
}

std::optional<Fix> fixDuplicateName(const Diagnostic& d, std::string_view text) {
    const std::string name = quoted(d.message, 0);
    if (name.empty() || isJsonText(text)) return std::nullopt;
    const auto at = findWord(text, name, lineStart(text, d.location.line), false);
    if (!at) return std::nullopt;
    for (int k = 2; k < 100; ++k) {
        const std::string candidate = name + "_" + std::to_string(k);
        if (!findWord(text, candidate, 0, true))
            return textFix("rename the later declaration '" + name + "' to the unused name '" + candidate + "'", *at, *at + name.size(), candidate);
    }
    return std::nullopt;
}

std::optional<Fix> fixUnclosed(const Diagnostic& d, std::string_view text) {
    if (isJsonText(text)) return std::nullopt;
    const std::string before = " is not closed before ";
    const auto b = d.message.find(before);
    if (b == std::string::npos) {
        const bool nl = !text.empty() && (text.back() == '\n' || text.back() == '\r');
        const std::string eol = lineEnding(text);  // MG-1979
        return textFix("close the block opened at line " + std::to_string(d.location.line) + " with '}' at the end", text.size(), text.size(),
                       nl ? "}" + eol : eol + "}");
    }
    const std::string kw = d.message.substr(b + before.size());
    for (std::size_t ls = afterBreak(text, lineEnd(text, lineStart(text, d.location.line))); ls < text.size(); ls = afterBreak(text, lineEnd(text, ls))) {
        std::size_t i = ls;
        while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) ++i;
        if (text.compare(i, kw.size(), kw) == 0 && (i + kw.size() >= text.size() || !wordChar(text[i + kw.size()])))
            return textFix("close the block opened at line " + std::to_string(d.location.line) + " before " + kw, ls, ls, "}" + lineEnding(text));
    }
    return std::nullopt;
}

// MG-1970: "title has U+200B ZERO WIDTH SPACE at column 6": deletes every copy of that code point on the title's line.
std::optional<Fix> fixInvisibleTitle(const Diagnostic& d, std::string_view text) {
    if (isJsonText(text) || d.location.line <= 0) return std::nullopt;
    const auto u = d.message.find("U+");
    if (u == std::string::npos) return std::nullopt;
    const auto sp = d.message.find(' ', u);
    char32_t c = 0;
    try {
        c = static_cast<char32_t>(std::stoul(d.message.substr(u + 2, sp - u - 2), nullptr, 16));
    } catch (...) {
        return std::nullopt;
    }
    std::string bytes;  // UTF-8 of c
    if (c < 0x80) bytes += static_cast<char>(c);
    else if (c < 0x800) bytes += {static_cast<char>(0xC0 | (c >> 6)), static_cast<char>(0x80 | (c & 0x3F))};
    else if (c < 0x10000) bytes += {static_cast<char>(0xE0 | (c >> 12)), static_cast<char>(0x80 | ((c >> 6) & 0x3F)), static_cast<char>(0x80 | (c & 0x3F))};
    else bytes += {static_cast<char>(0xF0 | (c >> 18)), static_cast<char>(0x80 | ((c >> 12) & 0x3F)), static_cast<char>(0x80 | ((c >> 6) & 0x3F)), static_cast<char>(0x80 | (c & 0x3F))};
    const std::size_t from = lineStart(text, d.location.line), to = lineEnd(text, from);
    Fix f;
    f.rationale = "delete the invisible " + d.message.substr(u, sp - u) + " from the title";
    for (std::size_t at = text.find(bytes, from); at != std::string_view::npos && at < to; at = text.find(bytes, at + bytes.size())) {
        FixEdit e;
        e.start = at;
        e.end = at + bytes.size();
        f.edits.push_back(std::move(e));
    }
    if (f.edits.empty()) return std::nullopt;
    return f;
}

std::optional<Fix> fixMissingHeader(std::string_view text) {
    if (isJsonText(text)) return std::nullopt;
    const std::size_t at = text.rfind("\xEF\xBB\xBF", 0) == 0 ? 3 : 0;
    return textFix("add the 'MGL 1' header line at the start", at, at, "MGL 1" + lineEnding(text));  // MG-1979
}

std::optional<Fix> fixDuplicateStatement(const Diagnostic& d, std::string_view text) {
    if (isJsonText(text) || d.location.line <= 1) return std::nullopt;
    const auto sp = d.message.find(' ');
    const std::string kw = d.message.substr(0, sp);
    const std::size_t s = lineStart(text, d.location.line);
    std::size_t i = s;
    while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) ++i;
    if (text.compare(i, kw.size(), kw) != 0) return std::nullopt;
    const std::size_t e = lineEnd(text, s);
    // the line holds this one statement only (no ';' or '{' after it)
    const std::string_view line = text.substr(s, e - s);
    if (line.find(';') != std::string_view::npos || line.find('{') != std::string_view::npos) return std::nullopt;
    return textFix("remove the repeated " + kw + " statement on line " + std::to_string(d.location.line), s, e < text.size() ? afterBreak(text, e) : e, "");
}

std::optional<Fix> fixChannelConflict(const Diagnostic& d, std::string_view text) {
    // "tracks 'A' and 'B' share MIDI channel N with different programs"
    const std::string second = quoted(d.message, 1);
    if (second.empty() || isJsonText(text)) return std::nullopt;
    std::set<int> used;
    for (auto at = findWord(text, "CHANNEL", 0, true); at; at = findWord(text, "CHANNEL", *at + 1, true)) {
        const auto num = numberAfter(text, *at + 7, lineEnd(text, *at));
        if (num) used.insert(std::atoi(std::string(text.substr(num->first, num->second - num->first)).c_str()));
    }
    int freeCh = 0;
    for (int c = 1; c <= 16 && !freeCh; ++c)
        if (c != 10 && !used.count(c)) freeCh = c;
    if (!freeCh) return std::nullopt;
    for (auto t = findWord(text, "TRACK", 0, true); t; t = findWord(text, "TRACK", *t + 1, true)) {
        std::size_t i = *t + 5;
        while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) ++i;
        if (text.compare(i, second.size(), second) != 0 || (i + second.size() < text.size() && wordChar(text[i + second.size()]))) continue;
        const auto next = findWord(text, "TRACK", i, true);
        const std::size_t limit = next ? *next : text.size();
        const auto ch = findWord(text, "CHANNEL", i, true);
        if (!ch || *ch >= limit) return std::nullopt;
        const auto num = numberAfter(text, *ch + 7, limit);
        if (!num) return std::nullopt;
        const std::string n = std::to_string(freeCh);
        return textFix("move track '" + second + "' to the unused MIDI channel " + n, num->first, num->second, n);
    }
    return std::nullopt;
}


// MG-2243: more melodic tracks without CHANNEL than free MIDI channels. The hint asks for CHANNELS REPEAT above the
// tracks (MG-3546); the fix writes that statement on its own line right before the first TRACK line. MGL text only (a
// JSON pointer fix must name an existing member), and never when the plan already has a CHANNELS statement.
std::optional<Fix> fixTooManyTracks(std::string_view text) {
    if (isJsonText(text)) return std::nullopt;
    auto firstWord = [&](std::size_t s) {
        std::size_t i = s;
        while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) ++i;
        std::size_t e = i;
        while (e < text.size() && (std::isalnum(static_cast<unsigned char>(text[e])) || text[e] == '_')) ++e;
        return std::string(text.substr(i, e - i));
    };
    std::optional<std::size_t> track;
    for (std::size_t s = 0; s <= text.size();) {
        const std::string w = firstWord(s);
        if (w == "CHANNELS") return std::nullopt;
        if (w == "TRACK" && !track) track = s;
        const std::size_t nl = text.find('\n', s);
        if (nl == std::string_view::npos) break;
        s = nl + 1;
    }
    if (!track) return std::nullopt;
    return textFix("write CHANNELS REPEAT above the tracks, so the later melodic tracks share channels (for a file that a DAW plays)",
                   *track, *track, "CHANNELS REPEAT\n");
}
// MG-1412: conflicts of one item with an earlier one. The repair always removes the later item and keeps the first.
class ItemText {
public:
    explicit ItemText(std::string_view text) : text_(text), tokens_(lex(text).tokens) {
        if (!tokens_.empty() && tokens_.back().kind == TokenKind::EndOfInput) tokens_.pop_back();
    }

    std::optional<std::size_t> tokenAt(std::size_t offset) const {
        for (std::size_t i = 0; i < tokens_.size(); ++i)
            if (tokens_[i].loc.offset == offset) return i;
        return std::nullopt;
    }
    bool is(std::size_t i, const char* word) const {
        return i < tokens_.size() && (tokens_[i].kind == TokenKind::Keyword || tokens_[i].kind == TokenKind::Identifier) && tokens_[i].text == word;
    }

    // The '{' of the last `statement` block (TRACK, HARMONY) that starts at or before `offset`.
    std::optional<std::size_t> blockOf(const char* statement, std::size_t offset) const {
        std::optional<std::size_t> open;
        for (std::size_t i = 0; i < tokens_.size() && tokens_[i].loc.offset <= offset; ++i) {
            if (!is(i, statement)) continue;
            for (std::size_t j = i + 1; j <= i + 2; ++j)  // the name is optional for HARMONY
                if (kind(j, TokenKind::LBrace)) open = j;
        }
        return open;
    }

    // The keyword of the n-th (from 0) item `word` directly inside the block opened at token `open`.
    std::optional<std::size_t> item(std::size_t open, const char* word, std::size_t n) const {
        int depth = 0;
        for (std::size_t i = open; i < tokens_.size(); ++i) {
            if (kind(i, TokenKind::LBrace)) ++depth;
            if (kind(i, TokenKind::RBrace) && --depth == 0) return std::nullopt;
            if (depth == 1 && is(i, word) && n-- == 0) return i;
        }
        return std::nullopt;
    }

    // Removes the item that starts at token `first`, with its ';' and with its line when nothing else is on it.
    Fix removal(std::size_t first, std::string rationale) const {
        std::size_t last = first;
        int depth = 0;
        for (std::size_t i = first + 1; i < tokens_.size(); ++i) {
            if (depth == 0 && (kind(i, TokenKind::RBrace) || startsItem(i))) break;
            last = i;
            if (kind(i, TokenKind::LBrace) || kind(i, TokenKind::LBracket)) ++depth;
            if (kind(i, TokenKind::RBrace) || kind(i, TokenKind::RBracket)) --depth;
            if (depth == 0 && kind(i, TokenKind::Semicolon)) break;
        }
        std::size_t start = tokens_[first].loc.offset, end = endOf(last);
        std::size_t before = start, after = end;
        // MG-1979: spaces and tabs around the statement; a line break is "\r\n", "\n" or a lone "\r".
        const auto spaceTab = [](char c) { return c == ' ' || c == '\t'; };
        while (before > 0 && spaceTab(text_[before - 1])) --before;
        while (after < text_.size() && spaceTab(text_[after])) ++after;
        const bool lineStarts = before == 0 || text_[before - 1] == '\n' || text_[before - 1] == '\r';
        const bool lineEnds = after == text_.size() || text_[after] == '\n' || text_[after] == '\r';
        if (lineStarts && lineEnds) {
            start = before;
            end = after == text_.size() ? after : after + (text_[after] == '\r' && after + 1 < text_.size() && text_[after + 1] == '\n' ? 2 : 1);
        } else {
            end = after;
        }
        return textFix(std::move(rationale), start, end, "");
    }

private:
    std::string_view text_;
    std::vector<Token> tokens_;

    bool kind(std::size_t i, TokenKind k) const { return i < tokens_.size() && tokens_[i].kind == k; }

    // ';' is optional between items, so the next item's keyword ends an item too. After AT and KEY_CHANGE the same words
    // are values (AT BAR 2, KEY_CHANGE FOLLOW).
    bool startsItem(std::size_t i) const {
        static const std::set<std::string> words = {
            "TYPE",   "ENERGY",     "TENSION",  "HARMONY", "VELOCITY", "BAR",      "BARS",       "ENDING", "MOTIF",   "RHYTHM",
            "DEVELOPMENT", "INTERVALS", "TRANSFORM", "METER", "PICKUP", "ENGINE",  "ROLE",       "FOLLOW", "REGISTER", "THEME",
            "VARIATION", "PARAM",   "SECTIONS", "CHANNEL", "PROGRAM",  "INSTRUMENT", "DENSITY",  "IN",     "MUTE",    "CC",
            "ANCHOR", "DRUM_MAP",   "MAX_LEAP", "KEY_CHANGE", "VOICING", "CADENCE", "MODULATE",  "LOCK"};
        const TokenKind k = tokens_[i].kind;
        return (k == TokenKind::Keyword || k == TokenKind::Identifier) && words.count(tokens_[i].text) > 0 && !is(i - 1, "AT") && !is(i - 1, "KEY_CHANGE");
    }

    std::size_t endOf(std::size_t i) const {
        const Token& t = tokens_[i];
        const std::size_t limit = i + 1 < tokens_.size() ? tokens_[i + 1].loc.offset : text_.size();
        switch (t.kind) {
            case TokenKind::LBrace: case TokenKind::RBrace: case TokenKind::LBracket: case TokenKind::RBracket:
            case TokenKind::Semicolon: case TokenKind::Comma: case TokenKind::Pipe: case TokenKind::Equals: return t.loc.offset + 1;
            case TokenKind::DotDot: return t.loc.offset + 2;
            case TokenKind::String: return std::min(text_.rfind('"', limit - 1) + 1, limit);
            default: return t.loc.offset + t.text.size();
        }
    }
};

// The number after `/<field>/` of a JSON path ("/tracks/0/overrides/2", "overrides" -> 2).
std::optional<std::size_t> pathIndex(const std::string& path, const std::string& field) {
    const auto at = path.find("/" + field + "/");
    if (at == std::string::npos) return std::nullopt;
    const std::string rest = path.substr(at + field.size() + 2);
    if (rest.empty() || !std::isdigit(static_cast<unsigned char>(rest[0]))) return std::nullopt;
    return static_cast<std::size_t>(std::strtoul(rest.c_str(), nullptr, 10));
}

// A repair of a conflict is offered only when the plan reads with fewer syntax errors, or with none.
std::optional<Fix> checked(const Fix& fix, std::string_view text) {
    const auto errors = [](std::string_view s) {
        std::size_t n = 0;
        for (const auto& x : parseText(s).diagnostics) n += x.severity == Severity::Error ? 1 : 0;
        return n;
    };
    const auto repaired = applyFix(text, fix);
    if (!repaired.ok()) return std::nullopt;
    const std::size_t after = errors(repaired.value());
    return after == 0 || after < errors(text) ? std::optional<Fix>(fix) : std::nullopt;
}

std::optional<Fix> fixDuplicateItem(const Diagnostic& d, std::string_view text) {
    if (isJsonText(text)) return std::nullopt;
    const ItemText plan(text);
    auto at = plan.tokenAt(d.location.offset);
    if (!at) return std::nullopt;
    std::string what = d.message.substr(0, d.message.find(' '));  // "KEY may appear only once in a block"
    if (what == "parameter") {                                    // "parameter 'p' is set twice": the name follows PARAM
        if (*at == 0 || !plan.is(--*at, "PARAM")) return std::nullopt;
        what = "PARAM " + quoted(d.message, 0);
    }
    return checked(plan.removal(*at, "remove the repeated " + what + " on line " + std::to_string(d.location.line) + " and keep the first one"), text);
}

std::optional<Fix> fixDuplicateOverride(const Diagnostic& d, std::string_view text) {
    if (isJsonText(text)) return std::nullopt;
    const ItemText plan(text);
    const auto track = plan.blockOf("TRACK", d.location.offset);
    const auto index = pathIndex(d.path, "overrides");
    const auto in = track && index ? plan.item(*track, "IN", *index) : std::nullopt;
    if (!in) return std::nullopt;
    const auto curve = pathIndex(d.path, "controllers");
    if (!curve)  // "section 'A' is overridden twice"
        return checked(plan.removal(*in, "remove the later IN " + quoted(d.message, 0) + " block and keep the first one"), text);
    const auto cc = plan.item(*in + 2, "CC", *curve);  // IN <section> {
    if (!cc) return std::nullopt;
    const std::string number = d.message.substr(0, d.message.find(" is set twice"));  // "controller 11 is set twice in ..."
    return checked(plan.removal(*cc, "remove the later curve of " + number + " in section " + quoted(d.message, 0) + " and keep the first one"), text);
}

std::optional<Fix> fixDuplicateModulation(const Diagnostic& d, std::string_view text) {
    if (isJsonText(text)) return std::nullopt;
    const ItemText plan(text);
    const auto harmony = plan.blockOf("HARMONY", d.location.offset);
    const auto index = pathIndex(d.path, "modulations");
    const auto at = harmony && index ? plan.item(*harmony, "MODULATE", *index) : std::nullopt;
    if (!at) return std::nullopt;
    const std::string bar = d.message.substr(d.message.rfind(' ') + 1);
    return checked(plan.removal(*at, "remove the later MODULATE at harmony bar " + bar + " and keep the first one"), text);
}

}  // namespace

const std::vector<std::string>& fixedCodes() {
    static const std::vector<std::string> v = [] {
        std::vector<std::string> c = {"mgl.sem.duplicate_name",   "mgl.sem.unknown_engine",     "mgl.sem.unknown_param",
                                      "mgl.arr.unknown_instrument", "mgl.sem.unknown_reference", "mgl.parse.unclosed_block",
                                      "mgl.sem.param_range",      "mgl.sem.range",              "mgl.arr.channel_conflict",
                                      "mgl.sem.unknown_role",     "mgl.sem.unknown_scale",      "mgl.parse.missing_header",
                                      "mgl.parse.duplicate_statement", "mgl.parse.bad_enum",
                                      "mgl.arr.too_many_tracks",
                                      "mgl.parse.duplicate_item",  "mgl.arr.duplicate_override", "mgl.motif.duplicate_name",  // MG-1412
                                      "mgl.harm.duplicate_modulation"};
        std::sort(c.begin(), c.end());
        return c;
    }();
    return v;
}

std::optional<Fix> computeFix(const Diagnostic& d, std::string_view text) {
    const std::string& c = d.code;
    if (c == "mgl.sem.unknown_engine") return replaceWord(d, text, quoted(d.message, 0), hintSuggestion(d.hint), "registered engine");
    if (c == "mgl.sem.unknown_reference") return replaceWord(d, text, quoted(d.message, 0), hintSuggestion(d.hint), "declared name");
    if (c == "mgl.arr.unknown_instrument") return replaceWord(d, text, quoted(d.message, 0), hintSuggestion(d.hint), "catalog instrument");
    // MG-2695: "unknown scale 'nosuchmode' in KEY D_NOSUCHMODE": quote 0 is the stored (lowercase) scale; the statement
    // that follows it is unquoted, so the parse stays on quote 0 and the fix matches the source case-insensitively.
    if (c == "mgl.sem.unknown_scale") return replaceWord(d, text, quoted(d.message, 0), hintSuggestion(d.hint), "scale", true);
    if (c == "mgl.sem.unknown_role") {
        const std::string w = quoted(d.message, 0);
        auto s = nearestName(w, roleNames());
        return s ? replaceWord(d, text, w, *s, "track role") : std::nullopt;
    }
    if (c == "mgl.sem.unknown_param") {
        const std::string w = quoted(d.message, 1);
        auto s = nearestName(w, allowedList(d.hint));
        if (!s || isJsonText(text)) return std::nullopt;  // a JSON parameter name is a member key, not a value
        return replaceWord(d, text, w, *s, "engine parameter");
    }
    if (c == "mgl.parse.bad_enum") {
        const std::string w = quoted(d.message, 0);
        auto s = nearestName(w, enumWords(d.hint));
        return s ? replaceWord(d, text, w, *s, "allowed value") : std::nullopt;
    }
    if (c == "mgl.sem.duplicate_name" || c == "mgl.motif.duplicate_name") return fixDuplicateName(d, text);
    if (c == "mgl.parse.duplicate_item") return fixDuplicateItem(d, text);
    if (c == "mgl.arr.duplicate_override") return fixDuplicateOverride(d, text);
    if (c == "mgl.harm.duplicate_modulation") return fixDuplicateModulation(d, text);
    if (c == "mgl.parse.unclosed_block") return fixUnclosed(d, text);
    if (c == "mgl.parse.missing_header") return fixMissingHeader(text);
    if (c == "mgl.name.invisible_code_point") return fixInvisibleTitle(d, text);  // MG-1970
    if (c == "mgl.parse.duplicate_statement") return fixDuplicateStatement(d, text);
    if (c == "mgl.sem.param_range") return fixParamRange(d, text);
    if (c == "mgl.sem.range") return fixRange(d, text);
    if (c == "mgl.arr.channel_conflict") return fixChannelConflict(d, text);
    if (c == "mgl.arr.too_many_tracks") return fixTooManyTracks(text);
    return std::nullopt;
}

void attachFixes(std::vector<Diagnostic>& ds, std::string_view text) {
    for (auto& d : ds) {
        if (d.code == "mgl.too_many_diagnostics") break;
        d.fixes.clear();
        if (auto f = computeFix(d, text)) d.fixes.push_back(std::move(*f));
    }
}

Result<std::string> applyFix(std::string_view text, const Fix& fix) {
    if (fix.edits.empty()) return Error{"fix.form", "the fix has no edit"};
    std::vector<const FixEdit*> edits;
    for (const auto& e : fix.edits) {
        if (!e.pointer.empty()) return Error{"fix.form", "a pointer edit cannot be applied to text"};
        if (e.start > e.end || e.end > text.size()) return Error{"fix.range", "an edit lies outside the text"};
        edits.push_back(&e);
    }
    std::stable_sort(edits.begin(), edits.end(), [](const FixEdit* a, const FixEdit* b) { return a->start < b->start; });
    for (std::size_t i = 1; i < edits.size(); ++i)
        if (edits[i]->start < edits[i - 1]->end || (edits[i]->start == edits[i - 1]->start && edits[i]->start == edits[i]->end &&
                                                     edits[i - 1]->start == edits[i - 1]->end))
            return Error{"fix.overlap", "two edits overlap"};
    std::string out;
    std::size_t pos = 0;
    for (const auto* e : edits) {
        out.append(text.substr(pos, e->start - pos));
        out += e->replacement;
        pos = e->end;
    }
    out.append(text.substr(pos));
    return out;
}

Result<Json> applyFixJson(const Json& doc, const Fix& fix) {
    if (fix.edits.empty()) return Error{"fix.form", "the fix has no edit"};
    Json out = doc;
    for (const auto& e : fix.edits) {
        if (e.pointer.empty() || e.pointer[0] != '/') return Error{"fix.form", "a text edit cannot be applied to JSON"};
        Json* cur = &out;
        std::size_t pos = 1;
        while (true) {
            const auto slash = e.pointer.find('/', pos);
            const std::string key = e.pointer.substr(pos, slash == std::string::npos ? std::string::npos : slash - pos);
            Json* next = nullptr;
            if (cur->isObject()) {
                auto& o = cur->mutObject();
                auto it = o.find(key);
                if (it == o.end()) return Error{"fix.range", "no member " + e.pointer};
                next = &it->second;
            } else if (cur->isArray()) {
                char* endp = nullptr;
                const long idx = std::strtol(key.c_str(), &endp, 10);
                auto& a = cur->mutArray();
                if (key.empty() || *endp != '\0' || idx < 0 || static_cast<std::size_t>(idx) >= a.size())
                    return Error{"fix.range", "no element " + e.pointer};
                next = &a[static_cast<std::size_t>(idx)];
            } else {
                return Error{"fix.range", "no member " + e.pointer};
            }
            cur = next;
            if (slash == std::string::npos) break;
            pos = slash + 1;
        }
        *cur = Json(e.value);
    }
    return out;
}

Json fixesToJson(const Diagnostic& d) {
    Json a = Json::array();
    for (const auto& f : d.fixes) {
        Json fj = Json::object();
        fj["rationale"] = f.rationale;
        Json edits = Json::array();
        for (const auto& e : f.edits) {
            Json ej = Json::object();
            if (!e.pointer.empty()) {
                ej["pointer"] = e.pointer;
                ej["value"] = e.value;
            } else {
                ej["start"] = Json(static_cast<std::uint64_t>(e.start));
                ej["end"] = Json(static_cast<std::uint64_t>(e.end));
                ej["replacement"] = e.replacement;
            }
            edits.push(ej);
        }
        fj["edits"] = edits;
        a.push(fj);
    }
    return a;
}

}  // namespace mg::mgl
