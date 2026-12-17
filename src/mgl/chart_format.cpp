// MG-3594 (design v2 F5): MG Chart format preview, diff only (include/midigenesis/mgl/chart_format.h).
//
// Steps: refuse text that is not UTF-8 or holds nothing; ask F1 chart_check (MG-3593) whether the source has a blocking
// problem (an error finding) and refuse with F1's codes when it has; find the five rules of FR-004 per statement line
// (inside the statement span; trailing spaces directly after it); build the formatted text by replacing only those byte
// spans (every line keeps its own ending); prove that it expands to the same score as the source (mid-canon/1 listing of
// the SMF plus the score's note event IDs, FR-005); when the joint proof fails, prove each change alone, demote failing
// ones to proposals (expansion_changed) and prove the rest again.
#include "midigenesis/mgl/chart_format.h"

#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <utility>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf_canon.h"
#include "midigenesis/mgl/chart_text.h"

namespace mg::chart {

namespace {

constexpr const char* kBracketChord = "funk.n_bracket_chord/1";
constexpr const char* kMarkAfterLength = "funk.m_mark_after_length/1";
constexpr const char* kDrumO = "funk.drum_o/1";
constexpr const char* kTrailingSpace = "text.trailing_space/1";
constexpr const char* kInnerSpace = "text.inner_space/1";

// Strict UTF-8 (no overlongs, no surrogates, at most U+10FFFF): the reader replaces anything else, so the formatter
// could not promise untouched bytes.
bool validUtf8(std::string_view s) {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            ++i;
            continue;
        }
        int n = 0;
        unsigned lo = 0x80, hi = 0xBF;
        if (c >= 0xC2 && c <= 0xDF) n = 1;
        else if (c == 0xE0) n = 2, lo = 0xA0;
        else if (c >= 0xE1 && c <= 0xEC) n = 2;
        else if (c == 0xED) n = 2, hi = 0x9F;
        else if (c >= 0xEE && c <= 0xEF) n = 2;
        else if (c == 0xF0) n = 3, lo = 0x90;
        else if (c >= 0xF1 && c <= 0xF3) n = 3;
        else if (c == 0xF4) n = 3, hi = 0x8F;
        else return false;
        if (i + static_cast<std::size_t>(n) >= s.size()) return false;
        for (int k = 1; k <= n; ++k) {
            const auto b = static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]);
            if (b < (k == 1 ? lo : 0x80u) || b > (k == 1 ? hi : 0xBFu)) return false;
        }
        i += static_cast<std::size_t>(n) + 1;
    }
    return true;
}

// One raw line: its bytes without the ending, and the ending as written.
struct RawLine {
    std::string body;
    std::string ending;
};

// The line boundaries of str.splitlines() on the decoded text (decoding turns "\r\n" and "\r" into "\n"), kept with
// their own bytes so a line's ending is copied unchanged.
std::vector<RawLine> rawLines(std::string_view s) {
    std::vector<RawLine> out;
    RawLine cur;
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        std::size_t len = 0;
        if (c == '\r') len = (i + 1 < s.size() && s[i + 1] == '\n') ? 2 : 1;
        else if (c == '\n' || c == 0x0B || c == 0x0C || c == 0x1C || c == 0x1D || c == 0x1E) len = 1;
        else if (c == 0xC2 && i + 1 < s.size() && static_cast<unsigned char>(s[i + 1]) == 0x85) len = 2;  // U+0085
        else if (c == 0xE2 && i + 2 < s.size() && static_cast<unsigned char>(s[i + 1]) == 0x80 &&
                 (static_cast<unsigned char>(s[i + 2]) == 0xA8 || static_cast<unsigned char>(s[i + 2]) == 0xA9))
            len = 3;  // U+2028, U+2029
        if (len == 0) {
            cur.body += s[i++];
            continue;
        }
        cur.ending = std::string(s.substr(i, len));
        out.push_back(std::move(cur));
        cur = RawLine{};
        i += len;
    }
    if (!cur.body.empty()) out.push_back(std::move(cur));
    return out;
}

bool isMark(char c) { return c == '!' || c == '~' || c == '/' || c == '\\' || c == '\''; }
bool blank(char c) { return c == ' ' || c == '\t'; }

// One token of re.findall(r"\[[^\]]*\]\S*|\S+", text), with its byte offsets in `text`.
struct Tok {
    std::size_t at = 0, end = 0;
    std::string text;
};
std::vector<Tok> tokensAt(std::string_view s) {
    std::vector<Tok> out;
    std::size_t i = 0;
    while (i < s.size()) {
        if (const std::size_t w = py::spaceAt(s, i)) {
            i += w;
            continue;
        }
        const std::size_t at = i;
        if (s[i] == '[') {
            const auto close = s.find(']', i + 1);
            if (close != std::string_view::npos) i = close + 1;
            else ++i;
        }
        while (i < s.size() && py::spaceAt(s, i) == 0) ++i;
        out.push_back({at, i, std::string(s.substr(at, i - at))});
    }
    return out;
}

std::string markWords(const std::string& marks) {
    std::vector<std::string> w;
    if (marks.find('\\') != std::string::npos) w.push_back("a fall");
    if (marks.find('/') != std::string::npos) w.push_back("a scoop up into the note");
    if (marks.find('~') != std::string::npos) w.push_back("vibrato");
    if (marks.find('!') != std::string::npos) w.push_back("an accent");
    if (marks.find('\'') != std::string::npos) w.push_back("a shorter note");
    std::string s;
    for (std::size_t i = 0; i < w.size(); ++i) s += (i == 0 ? "" : i + 1 == w.size() ? " and " : ", ") + w[i];
    return s.empty() ? "a mark" : s;
}

// The rules of FR-004 over the statement lines of a read document.
std::vector<FormatChange> findChanges(const ChartDocument& doc, const std::vector<RawLine>& raw) {
    std::vector<FormatChange> out;
    const DialectInfo& info = dialectInfo(doc.dialect);
    const bool funk = info.funk();
    static const std::set<std::string> patternWords = {"BAR", "BARS", "CLEAR", "DROP", "G", "M", "S", "A", "N",
                                                       "BEND", "DIP", "SWELL", "CC", "PROGRAM", "PUMP"};
    const Pattern* pat = nullptr;  // the pattern the line belongs to, as the reader tracks it
    for (std::size_t i = 0; i < raw.size(); ++i) {
        const int n = static_cast<int>(i) + 1;
        const std::string& body = raw[i].body;
        const std::string code = py::strip(py::cutComment(body));
        if (code.empty() || code.rfind("```", 0) == 0 || code[0] == '#') continue;  // blank, comment or fence line
        std::string up = code;
        for (auto& c : up)
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        if (up == "END OF SONG") break;  // the reader stops here; the rest is not chart text
        const Span span = statementSpan(doc, n);
        const std::size_t base = static_cast<std::size_t>(span.col - 1);
        if (body.compare(base, code.size(), code) != 0) continue;  // defensive: the span must hold the code
        const std::string word = py::partition(code, " ").head;
        if (doc.version >= 2 && (word == "CHART" || word == "CHORDS")) continue;  // MG-3599: no rule touches these lines
        if (word == "PAT") {
            pat = nullptr;
            for (const auto& p : doc.patterns)
                if (p.line == n) pat = &p;
        } else if (word == "SECTION") {
            pat = nullptr;
        }
        const std::size_t restAt = word.size() < code.size() ? word.size() + 1 : code.size();  // after "WORD "
        std::vector<std::pair<std::size_t, std::size_t>> taken;  // code offsets of funk changes (no inner_space there)
        const auto add = [&](std::size_t a, std::size_t b, const char* kind, const char* rule, std::string newText) {
            FormatChange c;
            c.line = n;
            c.col = static_cast<int>(base + a) + 1;
            c.endCol = static_cast<int>(base + b) + 1;
            c.kind = kind;
            c.rule = rule;
            c.oldText = code.substr(a, b - a);
            c.newText = std::move(newText);
            out.push_back(std::move(c));
            return &out.back();
        };
        if (funk && pat && word == "N") {
            // N 11:0.4:[E3 A3 C#4]:56 -> E3,A3,C#4: exactly the reader's own replacement (DECISIONS 12)
            std::size_t k = restAt;
            while (k < code.size()) {
                const auto close = code[k] == '[' ? code.find(']', k + 1) : std::string::npos;
                if (close == std::string::npos) {
                    ++k;
                    continue;
                }
                std::string joined;
                for (const auto& x : py::split(std::string_view(code).substr(k + 1, close - k - 1))) joined += (joined.empty() ? "" : ",") + x;
                add(k, close + 1, "variant", kBracketChord, joined);
                taken.emplace_back(k, close + 1);
                k = close + 1;
            }
        } else if (funk && pat && word == "M" && code.find_first_of("()", restAt) == std::string::npos) {
            // A4 4\ -> A4\ 4 (DECISIONS 12). Lines with repeats are left alone: the reader pairs tokens after expanding them.
            std::string rest = code.substr(restAt);
            std::replace(rest.begin(), rest.end(), '|', ' ');
            const auto toks = tokensAt(rest);
            std::size_t k = 0;
            while (k < toks.size()) {
                if (toks[k].text[0] == '@') {
                    ++k;
                    continue;
                }
                if (k + 1 >= toks.size()) break;
                const Tok& note = toks[k];
                const Tok& len = toks[k + 1];
                std::size_t t = len.text.size();
                while (t > 0 && isMark(len.text[t - 1])) --t;
                if (t > 0 && t < len.text.size()) {
                    const std::string tail = len.text.substr(t);
                    const std::string canonical = note.text + tail + " " + len.text.substr(0, t);
                    const std::size_t a = restAt + note.at, b = restAt + len.end;
                    if (note.text[0] != '[') {
                        add(a, b, "variant", kMarkAfterLength, canonical);
                    } else {
                        FormatChange* c = add(a, b, "proposal", kMarkAfterLength, canonical);
                        c->reason = "mark_ignored_by_builder";
                        c->effect = "writing '" + tail + "' on the chord " + note.text + " would add " + markWords(tail) +
                                    " that the source does not play: the builder ignores a mark after the length of a bracketed chord";
                    }
                    taken.emplace_back(a, b);
                }
                k += 2;
            }
        } else if (funk && pat && pat->kind == "drums" && !patternWords.count(word) && info.drum(word)) {
            for (std::size_t k = restAt; k < code.size(); ++k)
                if (code[k] == 'O') add(k, k + 1, "kept", kDrumO, "");
        }
        // text.inner_space: a run of spaces or tabs between words becomes one space. Not in the header title (SONG
        // line), not inside double quotes, not inside a funk change.
        if (word != "SONG") {
            bool quoted = false;
            std::size_t k = 0;
            while (k < code.size()) {
                if (code[k] == '"') quoted = !quoted;
                if (quoted || !blank(code[k])) {
                    ++k;
                    continue;
                }
                std::size_t e = k;
                while (e < code.size() && blank(code[e])) ++e;
                const bool inside = std::any_of(taken.begin(), taken.end(), [&](const auto& r) { return k < r.second && e > r.first; });
                if (!inside && code.substr(k, e - k) != " ") add(k, e, "normalisation", kInnerSpace, " ");
                k = e;
            }
        }
        // text.trailing_space: spaces or tabs at the end of a statement line (no comment after the statement).
        const std::size_t after = base + code.size();
        if (after < body.size() && py::cutComment(body) == body &&
            std::all_of(body.begin() + static_cast<std::ptrdiff_t>(after), body.end(), blank)) {
            FormatChange c;
            c.line = n;
            c.col = static_cast<int>(after) + 1;
            c.endCol = static_cast<int>(body.size()) + 1;
            c.kind = "normalisation";
            c.rule = kTrailingSpace;
            c.oldText = body.substr(after);
            out.push_back(std::move(c));
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const FormatChange& a, const FormatChange& b) {
        return a.line != b.line ? a.line < b.line : a.col < b.col;
    });
    return out;
}

bool applied(const FormatChange& c) { return c.kind == "normalisation" || c.kind == "variant"; }

// The text with the given changes applied (spans on one line are disjoint); every line keeps its own ending.
std::string applyChanges(const std::vector<RawLine>& raw, const std::vector<FormatChange*>& changes) {
    std::map<int, std::vector<const FormatChange*>> byLine;
    for (const auto* c : changes) byLine[c->line].push_back(c);
    std::string out;
    for (std::size_t i = 0; i < raw.size(); ++i) {
        const auto it = byLine.find(static_cast<int>(i) + 1);
        if (it == byLine.end()) {
            out += raw[i].body;
        } else {
            auto list = it->second;
            std::stable_sort(list.begin(), list.end(), [](const auto* a, const auto* b) { return a->col < b->col; });
            std::size_t at = 0;
            for (const auto* c : list) {
                const auto a = static_cast<std::size_t>(c->col - 1), b = static_cast<std::size_t>(c->endCol - 1);
                out += raw[i].body.substr(at, a - at);
                out += c->newText;
                at = b;
            }
            out += raw[i].body.substr(at);
        }
        out += raw[i].ending;
    }
    return out;
}

// The score under design v2 equality (FR-005): the canonical listing of the builder's SMF (lanes in order including
// empty ones, note ticks, pitches and loudness after swing and seeded timing, controller and bend order, tempo in
// microseconds, metre, section markers) and the score's notes with their event IDs, in order.
struct Expansion {
    bool ok = false;
    std::string why;  // when !ok
    std::string listing;
    std::string notes;
    bool written = false;
};
Expansion expansionOf(std::string_view text, Dialect dialect) {
    Expansion e;
    ChartDocument doc = readChart(text, dialect);
    if (!doc.fatal.empty()) {
        e.why = "chart.fatal";
        return e;
    }
    auto built = expandChart(doc, {});
    if (!built.ok()) {
        e.why = built.error().code;
        return e;
    }
    const BuiltSong& song = built.value();
    if (!song.written) {  // nothing to write: the builder's NOTHING WRITTEN (refused as chart.format.nothing)
        e.ok = true;
        return e;
    }
    const auto canon = midi::canon::decodeCanonical(writeSmf(song));
    if (!canon.ok) {
        e.why = "canonical listing: " + canon.reason;
        return e;
    }
    e.listing = canon.text();
    const Composition score = toComposition(song, doc);
    for (std::size_t t = 0; t < score.tracks.size(); ++t) {
        e.notes += "track " + std::to_string(t) + "\n";
        for (const auto& n : score.tracks[t].notes)
            e.notes += std::to_string(n.id) + " " + std::to_string(n.start) + " " + std::to_string(n.duration) + " " + std::to_string(n.pitch) +
                       " " + std::to_string(n.velocity) + " " + std::to_string(static_cast<int>(n.articulation)) + " " + n.motifId + "\n";
    }
    if (doc.version >= 2) {  // MG-3599: the declared chords are part of the score under the equality
        e.notes += "chords\n";
        for (const auto& ch : score.chords)
            e.notes += std::to_string(ch.start) + " " + std::to_string(ch.duration) + " " + ch.symbol + "\n";
    }
    e.written = song.written;
    e.ok = true;
    return e;
}

bool same(const Expansion& a, const Expansion& b) { return a.ok && b.ok && a.listing == b.listing && a.notes == b.notes; }

std::string firstDifference(const Expansion& src, const Expansion& fmt) {
    if (!fmt.ok) return "the formatted text does not build (" + fmt.why + ")";
    if (src.listing != fmt.listing) {
        std::size_t i = 0;
        while (i < src.listing.size() && i < fmt.listing.size() && src.listing[i] == fmt.listing[i]) ++i;
        const std::size_t line = static_cast<std::size_t>(std::count(src.listing.begin(), src.listing.begin() + static_cast<std::ptrdiff_t>(i), '\n')) + 1;
        return "the MIDI listing differs from its line " + std::to_string(line);
    }
    return "the notes' event IDs differ";
}

std::string unifiedDiff(const std::vector<RawLine>& src, const std::vector<RawLine>& fmt) {
    std::string d;
    for (std::size_t i = 0; i < src.size() && i < fmt.size(); ++i) {
        if (src[i].body == fmt[i].body) continue;
        const std::string n = std::to_string(i + 1);
        d += "@@ -" + n + " +" + n + " @@\n-" + src[i].body + "\n+" + fmt[i].body + "\n";
    }
    return d.empty() ? d : "--- source\n+++ formatted\n" + d;
}

void refuse(FormatPreview& p, std::string_view text, std::string code) {
    p.verdict = "refused";
    p.refusals.push_back(std::move(code));
    p.changes.clear();
    p.formatted = std::string(text);
    p.formattedSha256 = p.sourceSha256;
    p.diff.clear();
}

}  // namespace

Result<FormatPreview> detail::previewFormatPlanted(std::string_view text, Dialect dialect, const std::vector<FormatChange>& planted) {
    FormatPreview p;
    p.dialect = dialect;
    p.sourceSha256 = sha256Hex(std::string(text));
    p.formatted = std::string(text);
    p.formattedSha256 = p.sourceSha256;
    if (!validUtf8(text)) {
        refuse(p, text, "chart.format.encoding");
        return p;
    }
    if (py::strip(py::decodeText(text)).empty()) {
        refuse(p, text, "chart.format.nothing");
        return p;
    }
    p.check = checkChart(text, dialect);  // F1: its findings are the diagnostics, an error blocks (FR-009)
    if (!p.check.accepted) {
        p.verdict = "refused";
        for (const auto& f : p.check.findings)
            if (f.severity == Severity::Error && std::find(p.refusals.begin(), p.refusals.end(), f.code) == p.refusals.end())
                p.refusals.push_back(f.code);
        return p;
    }
    const Expansion src = expansionOf(text, dialect);
    if (!src.ok) {  // F1 accepted it, so this is an internal fault
        return Result<FormatPreview>::fail("chart.format.internal", "the accepted chart does not build: " + src.why);
    }
    if (!src.written) {
        refuse(p, text, "chart.format.nothing");
        return p;
    }
    const ChartDocument doc = readChart(text, dialect);
    const auto raw = rawLines(text);
    bool linesAgree = raw.size() == doc.lines.size();
    for (std::size_t i = 0; linesAgree && i < raw.size(); ++i) linesAgree = raw[i].body == doc.lines[i];
    if (linesAgree) {
        p.changes = findChanges(doc, raw);
        for (const auto& c : planted) p.changes.push_back(c);
        std::stable_sort(p.changes.begin(), p.changes.end(), [](const FormatChange& a, const FormatChange& b) {
            return a.line != b.line ? a.line < b.line : a.col < b.col;
        });
    }
    // Prove (FR-005); demote what fails (plan decision 2), then prove the rest again.
    const auto candidates = [&]() {
        std::vector<FormatChange*> v;
        for (auto& c : p.changes)
            if (applied(c)) v.push_back(&c);
        return v;
    };
    const auto demote = [&](FormatChange* c, const std::string& why) {
        auto& m = *c;
        m.effect = "applying it would change the expanded score: " + why;
        m.kind = "proposal";
        m.reason = "expansion_changed";
    };
    for (;;) {
        const auto all = candidates();
        if (all.empty()) break;
        const Expansion fmt = expansionOf(applyChanges(raw, all), dialect);
        if (same(src, fmt)) break;
        bool demoted = false;
        for (FormatChange* c : all) {
            const Expansion one = expansionOf(applyChanges(raw, std::vector<FormatChange*>{c}), dialect);
            if (!same(src, one)) demote(c, firstDifference(src, one)), demoted = true;
        }
        if (!demoted)  // each change is fine alone but not together: none is applied
            for (FormatChange* c : all) demote(c, firstDifference(src, fmt) + " (together with the other changes)");
    }
    p.formatted = applyChanges(raw, candidates());
    if (!linesAgree) p.formatted = std::string(text);
    p.formattedSha256 = sha256Hex(p.formatted);
    p.diff = unifiedDiff(raw, rawLines(p.formatted));
    p.verdict = "identical";
    return p;
}

Result<FormatPreview> previewFormat(std::string_view text, Dialect dialect) { return detail::previewFormatPlanted(text, dialect, {}); }

Json toJson(const FormatPreview& p) {
    Json j = Json::object();
    j["schema"] = kFormatSchema;
    j["rules"] = kFormatRules;
    j["dialect"] = dialectName(p.dialect);
    j["verdict"] = p.verdict;
    j["source_sha256"] = p.sourceSha256;
    j["formatted_sha256"] = p.formattedSha256;
    Json changes = Json::array();
    for (const auto& c : p.changes) {
        Json o = Json::object();
        o["line"] = c.line;
        o["col"] = c.col;
        o["end_col"] = c.endCol;
        o["kind"] = c.kind;
        o["rule"] = c.rule;
        o["old"] = c.oldText;
        o["new"] = c.newText;
        if (c.kind == "proposal") {
            o["reason"] = c.reason;
            o["effect"] = c.effect;
        }
        changes.push(std::move(o));
    }
    j["changes"] = std::move(changes);
    j["diff"] = p.diff;
    j["diagnostics"] = checkJson(p.check)["findings"];  // F1's diagnostics as F1 writes them
    Json refusals = Json::array();
    for (const auto& r : p.refusals) refusals.push(Json(r));
    j["refusals"] = std::move(refusals);
    return j;
}

}  // namespace mg::chart
