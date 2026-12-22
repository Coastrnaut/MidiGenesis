// MG-3656 (proposal 3656a): join_turns, the factory's seam rule for a reply that arrived in more than one assistant turn,
// ported from the funk harness (factory.py join_turns). The raw turns are never edited; the join is a derivative with its
// own hash. Seam kinds: repeat (the next turn repeats the end of the previous one: the repeated lines are taken out),
// line_end (the seam falls at a line end), cut_line (a line was cut in two and is joined). A seam the rule cannot decide
// (a cut after a space or tab, where the harness glued text without knowing what was lost) is not joined: the cell is
// held (lead decision 2026-12-17, spec Clarifications). A turn with no text is not a seam and is left out.
#include <algorithm>
#include <cctype>
#include <string_view>

#include "midigenesis/ai/claude_cli.h"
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

namespace {
// Does the text begin with the song header? Blank lines and "#" lines may stand before it.
bool startsSong(const std::string& text) {
    for (const auto& line : splitLines(text))
        if (!blank(line) && line[0] != '#') return line.rfind("SONG ", 0) == 0;
    return false;
}
bool endsSong(const std::string& text) {
    const auto lines = splitLines(text);
    const auto last = std::find_if(lines.rbegin(), lines.rend(), [](const std::string& l) { return !blank(l); });
    return last != lines.rend() && last->rfind("END OF SONG", 0) == 0;
}
}  // namespace

Join joinContinued(const std::vector<StreamReply>& replies) {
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
    if (!earlier.empty() && startsSong(replies.back().text)) {  // never added to the earlier text
        if (!endsSong(replies.back().text)) return hold("the last reply starts the song again and is not a whole song");
        j.rule = "last_alone";
        j.setAside = earlier;
        j.text = replies.back().text;
        return j;
    }
    std::string out;
    for (const auto& r : replies) {
        if (blank(r.text)) continue;  // only thinking
        if (out.empty()) { out = r.text; continue; }
        const Join two = joinTurns({out, r.text});
        const std::string next = trimStartNewlines(r.text);
        const bool repeat = two.resolved && two.seams.size() == 1 && two.seams[0].kind == "repeat";
        const bool lineEnd = two.resolved && out.back() == '\n' && (startsStatement(next) || startsBars(next));
        if (!repeat && !lineEnd) return hold("the replies meet inside a line or at a place that cannot be read");
        out = two.text;
        j.seams.push_back(two.seams[0]);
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
    }
    j.rule = j.joined ? "joined" : "one_text";
    j.text = out;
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
        auto parsed = Json::parse(line);
        if (!parsed.ok() || !parsed.value().isObject()) continue;
        const Json& ev = parsed.value();
        const std::string type = ev["type"].asString();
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
            f.errorText = ev["result"].asString();
            limitText = ev["is_error"].asBool(false) && namesLimit(f.errorText);
            if (ev["num_turns"].isInt()) f.numTurns = ev["num_turns"].asInt();
            if (ev["usage"]["output_tokens"].isInt()) f.outputTokens = ev["usage"]["output_tokens"].asInt();
        }
    }
    f.outputLimitError = limitText && !otherModel;
    if (!f.outputLimitError) f.errorText.clear();
    return f;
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
