// MG-3656 (proposal 3656a): join_turns, the factory's seam rule for a reply that arrived in more than one assistant turn,
// ported from the funk harness (factory.py join_turns). The raw turns are never edited; the join is a derivative with its
// own hash. Seam kinds: repeat (the next turn repeats the end of the previous one: the repeated lines are taken out),
// line_end (the seam falls at a line end), cut_line (a line was cut in two and is joined). A seam the rule cannot decide
// (a cut after a space or tab, where the harness glued text without knowing what was lost) is not joined: the cell is
// held (lead decision 2026-12-17, spec Clarifications). A turn with no text is not a seam and is left out.
#include <cctype>
#include <string_view>

#include "midigenesis/ai/factory.h"

namespace mg::ai::factory {

namespace {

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

}  // namespace

Join joinTurns(const std::vector<std::string>& all) {
    Join j;
    std::vector<std::string> turns;  // a turn with no text is not a seam (parity row 91)
    for (const auto& t : all)
        if (!blank(t)) turns.push_back(t);
    if (turns.empty()) return j;
    j.joined = turns.size() > 1;
    std::string out = turns[0];
    for (std::size_t n = 1; n < turns.size(); ++n) {
        const std::string& p = turns[n];
        const auto a = splitLines(trimEndNewlines(out));
        const auto b = splitLines(trimStartNewlines(p));
        const std::string& cut = a.back();
        // repeat: a[i..] (all but the cut last line) equals the start of b, and b's next line continues the cut line.
        std::optional<std::size_t> again;
        const std::size_t from = a.size() > 200 ? a.size() - 200 : 0;
        for (std::size_t i = from; i < a.size() && !again; ++i) {
            const std::size_t tail = a.size() - i;  // lines a[i..end]
            if (blank(a[i]) || tail > b.size()) continue;
            bool same = true;
            for (std::size_t k = 0; k + 1 < tail && same; ++k) same = a[i + k] == b[k];
            if (same && b[tail - 1].rfind(cut, 0) == 0 && joinLines(a, i, a.size()).size() >= 12) again = i;
        }
        if (again) {
            std::vector<std::string> merged(a.begin(), a.begin() + static_cast<std::ptrdiff_t>(*again));
            merged.insert(merged.end(), b.begin(), b.end());
            out = joinLines(merged, 0, merged.size());
            j.seams.push_back({"repeat", std::to_string(a.size() - *again) + " repeated lines taken out"});
        } else if ((!out.empty() && out.back() == '\n') || (!p.empty() && p.front() == '\n') || newLine(cut, b.front())) {
            out = trimEndNewlines(out) + "\n" + joinLines(b, 0, b.size());
            j.seams.push_back({"line_end", "joined at a line end; last line before it: " + cut.substr(0, 60)});
        } else if (!cut.empty() && (cut.back() == ' ' || cut.back() == '\t')) {
            j.resolved = false;
            j.unresolvedNote = "seam " + std::to_string(n) + ": the turn ends in a space inside a line; the cut cannot be read";
            j.seams.clear();
            return j;
        } else {
            out += p;
            j.seams.push_back({"cut_line", "a line cut in two was joined: " + cut.substr(cut.size() > 30 ? cut.size() - 30 : 0) +
                                               b.front().substr(0, 30)});
        }
    }
    j.text = out;
    return j;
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
