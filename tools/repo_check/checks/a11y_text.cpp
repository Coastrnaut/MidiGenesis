// Python-compatible text helpers of batch R6-271 (MG-847); see a11y_text.h.
#include "a11y_text.h"

#include "repo_check.h"
#include "ux_json.h"

namespace mg::repo_check::a11y {

std::vector<std::string> splitNl(std::string_view text) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (std::size_t k = 0; k <= text.size(); ++k) {
        if (k == text.size() || text[k] == '\n') {
            out.emplace_back(text.substr(start, k - start));
            start = k + 1;
        }
    }
    return out;
}

std::string joinLines(const std::vector<std::string>& lines) { return ux::join(lines, "\n"); }

Sections sections(std::string_view text) {
    Sections s;
    std::map<std::string, std::vector<std::string>> acc;
    std::string cur;
    bool have = false;
    for (const auto& ln : splitLines(text)) {
        if (ux::startsWith(ln, "## ")) {
            cur = ux::pyStrip(ln);
            have = true;
            if (!acc.count(cur)) s.order.push_back(cur);
            acc[cur].clear();
            continue;
        }
        if (have) acc[cur].push_back(ln);
    }
    for (const auto& [k, v] : acc) s.body[k] = joinLines(v);
    return s;
}

std::vector<std::string> cells(std::string_view s) {
    std::size_t b = 0, e = s.size();
    while (b < e && s[b] == '|') ++b;
    while (e > b && s[e - 1] == '|') --e;
    std::vector<std::string> out;
    std::size_t start = b;
    for (std::size_t k = b; k <= e; ++k) {
        if (k == e || s[k] == '|') {
            out.push_back(ux::pyStrip(s.substr(start, k - start)));
            start = k + 1;
        }
    }
    return out;
}

std::vector<std::vector<std::string>> tableRowsA11y(std::string_view body) {
    std::vector<std::vector<std::string>> rows;
    for (const auto& ln : splitLines(body)) {
        const std::string s = ux::pyStrip(ln);
        if (!ux::startsWith(s, "|")) continue;
        bool sep = true;
        for (char c : s)
            if (c != '|' && c != '-' && c != ':' && c != ' ') sep = false;
        if (sep) continue;
        rows.push_back(cells(s));
    }
    if (!rows.empty()) rows.erase(rows.begin());
    return rows;
}

std::vector<std::vector<std::string>> tableRowsOwner(std::string_view body) {
    std::vector<std::vector<std::string>> rows;
    for (const auto& ln : splitLines(body)) {
        const std::string s = ux::pyStrip(ln);
        if (!ux::startsWith(s, "|")) continue;
        // re.match(r"^\|[\s:|-]+\|$", s)
        bool sep = s.size() >= 3 && s.back() == '|';
        for (std::size_t k = 1; sep && k + 1 < s.size(); ++k) {
            const char c = s[k];
            if (!(ux::isSpace(c) || c == ':' || c == '|' || c == '-')) sep = false;
        }
        if (sep) continue;
        rows.push_back(cells(s));
    }
    if (!rows.empty()) rows.erase(rows.begin());
    return rows;
}

namespace {

bool endMark(char c) { return c == '.' || c == '!' || c == '?'; }

// Shared splitter: alt1 (?<=[.!?])\s+ always; owner adds \n\s*\n and \n[-*|], a11y adds a bare \n.
std::vector<std::string> splitWith(std::string_view t, bool owner) {
    std::vector<std::string> out;
    std::size_t start = 0, k = 0;
    while (k < t.size()) {
        std::size_t end = 0;  // match end (exclusive) when a split matches at k
        if (k > 0 && endMark(t[k - 1]) && ux::isSpace(t[k])) {
            end = k;
            while (end < t.size() && ux::isSpace(t[end])) ++end;
        } else if (t[k] == '\n') {
            if (!owner) {
                end = k + 1;
            } else {
                std::size_t j = k + 1;
                while (j < t.size() && ux::isSpace(t[j])) ++j;
                std::size_t lastNl = std::string_view::npos;
                for (std::size_t q = k + 1; q < j; ++q)
                    if (t[q] == '\n') lastNl = q;
                if (lastNl != std::string_view::npos) end = lastNl + 1;
                else if (k + 1 < t.size() && (t[k + 1] == '-' || t[k + 1] == '*' || t[k + 1] == '|')) end = k + 2;
            }
        }
        if (end > k) {
            out.emplace_back(t.substr(start, k - start));
            start = end;
            k = end;
        } else {
            ++k;
        }
    }
    out.emplace_back(t.substr(start));
    return out;
}

}  // namespace

std::vector<std::string> splitSentencesA11y(std::string_view text) { return splitWith(text, false); }
std::vector<std::string> splitSentencesOwner(std::string_view text) { return splitWith(text, true); }

std::string lower(std::string_view s) { return ux::pyLower(s); }
std::string strip(std::string_view s) { return ux::pyStrip(s); }

std::string head(std::string_view s, std::size_t n) {
    std::size_t cps = 0, k = 0;
    while (k < s.size()) {
        if ((static_cast<unsigned char>(s[k]) & 0xC0) != 0x80) {
            if (cps == n) break;
            ++cps;
        }
        ++k;
    }
    return std::string(s.substr(0, k));
}

std::regex compile(std::string_view py, bool icase) {
    const std::string ecma = replaceAll(std::string(py), "[\\s-]", "[-\\s]");
    auto flags = std::regex::ECMAScript;
    if (icase) flags |= std::regex::icase;
    return std::regex(ecma, flags);
}

bool search(const std::regex& re, std::string_view s) {
    return std::regex_search(s.begin(), s.end(), re);
}

bool fullmatch(const std::regex& re, std::string_view s, std::smatch* m) {
    static thread_local std::string keep;
    if (!m) return std::regex_match(s.begin(), s.end(), re);
    keep.assign(s);
    return std::regex_match(keep, *m, re);
}

std::vector<std::string> findall(const std::regex& re, std::string_view s) {
    std::vector<std::string> out;
    const std::string text(s);
    for (std::sregex_iterator it(text.begin(), text.end(), re), end; it != end; ++it) out.push_back((*it)[1].str());
    return out;
}

std::string replaceAll(std::string text, std::string_view from, std::string_view to) {
    if (from.empty()) return text;
    std::size_t pos = 0;
    while ((pos = text.find(from, pos)) != std::string::npos) {
        text.replace(pos, from.size(), to);
        pos += to.size();
    }
    return text;
}

std::string replaceFirst(std::string text, std::string_view from, std::string_view to) {
    if (from.empty()) return text;
    const auto pos = text.find(from);
    if (pos != std::string::npos) text.replace(pos, from.size(), to);
    return text;
}

std::string subLines(const std::string& text, LineEdit (*edit)(const std::string&), int count) {
    std::string out;
    std::size_t start = 0;
    int done = 0;
    while (start < text.size()) {
        std::size_t nl = text.find('\n', start);
        const std::size_t end = nl == std::string::npos ? text.size() : nl + 1;
        const std::string line = text.substr(start, end - start);
        LineEdit e;
        if (count == 0 || done < count) e = edit(line);
        if (e.matched) {
            out += e.replacement;
            ++done;
        } else {
            out += line;
        }
        start = end;
    }
    return out;
}

}  // namespace mg::repo_check::a11y
