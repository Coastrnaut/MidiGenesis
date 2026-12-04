// Markdown helpers shared by the docs checks (MG-836): inline links outside code, GitHub-style heading anchors,
// explicit <a id> anchors, table rows and a broken-link finder. Deliberately small: inline links only (reference
// definitions and autolinks are not links here), escaped pipes inside table cells are not split.
#include <cctype>
#include <map>
#include <regex>
#include <system_error>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

bool isFence(std::string_view line) {
    std::size_t i = 0;
    while (i < line.size() && i < 3 && line[i] == ' ') ++i;
    return line.substr(i).rfind("```", 0) == 0 || line.substr(i).rfind("~~~", 0) == 0;
}

// Replaces the content of code spans (matching backtick runs) with spaces so links inside them are not found.
std::string blankCodeSpans(std::string_view line) {
    std::string out(line);
    std::size_t i = 0;
    while (i < out.size()) {
        if (out[i] != '`') {
            ++i;
            continue;
        }
        std::size_t run = 0;
        while (i + run < out.size() && out[i + run] == '`') ++run;
        const std::string fence(run, '`');
        const std::size_t close = out.find(fence, i + run);
        if (close == std::string::npos) break;
        for (std::size_t k = i; k < close + run; ++k) out[k] = ' ';
        i = close + run;
    }
    return out;
}

std::string stripHeading(std::string_view line) {
    std::size_t i = 0;
    while (i < line.size() && line[i] == '#') ++i;
    std::string text = trim(line.substr(i));
    while (!text.empty() && text.back() == '#') text.pop_back();
    return trim(text);
}

bool isHeading(std::string_view line) {
    std::size_t i = 0;
    while (i < line.size() && i < 3 && line[i] == ' ') ++i;
    std::size_t h = 0;
    while (i + h < line.size() && line[i + h] == '#') ++h;
    return h >= 1 && h <= 6 && (i + h == line.size() || line[i + h] == ' ' || line[i + h] == '\t');
}

std::string percentDecode(std::string_view s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size() && std::isxdigit(static_cast<unsigned char>(s[i + 1])) &&
            std::isxdigit(static_cast<unsigned char>(s[i + 2]))) {
            out.push_back(static_cast<char>(std::stoi(std::string(s.substr(i + 1, 2)), nullptr, 16)));
            i += 2;
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

bool hasScheme(std::string_view t) {
    static const std::regex scheme(R"(^[A-Za-z][A-Za-z0-9+.\-]*:)");
    return std::regex_search(std::string(t), scheme);
}

}  // namespace

std::vector<Link> markdownLinks(std::string_view text) {
    static const std::regex link(R"((!?)\[([^\]]*)\]\(\s*(<[^>]*>|[^)\s]+)(?:\s+(?:"[^"]*"|'[^']*'))?\s*\))");
    std::vector<Link> out;
    bool fenced = false;
    int n = 0;
    for (const auto& raw : splitLines(text)) {
        ++n;
        if (isFence(raw)) {
            fenced = !fenced;
            continue;
        }
        if (fenced) continue;
        const std::string line = blankCodeSpans(raw);
        for (std::sregex_iterator it(line.begin(), line.end(), link), end; it != end; ++it) {
            std::string target = (*it)[3].str();
            if (target.size() >= 2 && target.front() == '<' && target.back() == '>')
                target = target.substr(1, target.size() - 2);
            out.push_back(Link{target, n, (*it)[1].length() > 0});
        }
    }
    return out;
}

std::string headingAnchor(std::string_view heading) {
    std::string out;
    for (char ch : asciiLower(heading)) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c >= 0x80)
            out.push_back(ch);
        else if (c == ' ')
            out.push_back('-');
    }
    return out;
}

std::vector<std::string> markdownAnchors(std::string_view text) {
    static const std::regex explicitAnchor(R"(<a\s+(?:id|name)\s*=\s*["']([^"']+)["'])", std::regex::icase);
    std::vector<std::string> out;
    std::map<std::string, int> seen;
    bool fenced = false;
    for (const auto& line : splitLines(text)) {
        if (isFence(line)) {
            fenced = !fenced;
            continue;
        }
        if (fenced) continue;
        if (isHeading(line)) {
            const std::string base = headingAnchor(stripHeading(trim(line)));
            const int k = seen[base]++;
            out.push_back(k == 0 ? base : base + "-" + std::to_string(k));
        }
        for (std::sregex_iterator it(line.begin(), line.end(), explicitAnchor), end; it != end; ++it)
            out.push_back((*it)[1].str());
    }
    return out;
}

std::vector<TableRow> markdownTableRows(std::string_view text) {
    static const std::regex separator(R"(^\|?\s*:?-+:?\s*(\|\s*:?-+:?\s*)*\|?$)");
    std::vector<TableRow> out;
    int n = 0;
    for (const auto& raw : splitLines(text)) {
        ++n;
        const std::string line = trim(raw);
        if (line.empty() || line.front() != '|') continue;
        if (std::regex_match(line, separator)) continue;
        std::string inner = line;
        while (!inner.empty() && inner.front() == '|') inner.erase(inner.begin());
        while (!inner.empty() && inner.back() == '|') inner.pop_back();
        TableRow row{n, {}};
        std::size_t start = 0;
        while (true) {
            const std::size_t bar = inner.find('|', start);
            row.cells.push_back(trim(std::string_view(inner).substr(start, bar - start)));
            if (bar == std::string::npos) break;
            start = bar + 1;
        }
        out.push_back(std::move(row));
    }
    return out;
}

std::vector<Defect> brokenLinks(const fs::path& root, const std::string& pageRel) {
    std::vector<Defect> out;
    const fs::path page = root / pathFromUtf8(pageRel);
    const auto text = readText(page);
    if (!text) {
        out.push_back(Defect{pageRel, 0, "cannot read the page"});
        return out;
    }
    std::map<std::string, std::vector<std::string>> anchorCache;
    const auto anchorsOf = [&](const fs::path& p) -> const std::vector<std::string>& {
        const std::string key = utf8(p);
        auto it = anchorCache.find(key);
        if (it == anchorCache.end()) {
            const auto t = readText(p);
            it = anchorCache.emplace(key, t ? markdownAnchors(*t) : std::vector<std::string>{}).first;
        }
        return it->second;
    };
    for (const auto& l : markdownLinks(*text)) {
        if (l.target.empty() || hasScheme(l.target)) continue;
        const auto hash = l.target.find('#');
        const std::string pathPart = percentDecode(l.target.substr(0, hash));
        const std::string anchor = hash == std::string::npos ? std::string() : l.target.substr(hash + 1);
        fs::path target = page;
        if (!pathPart.empty()) {
            target = pathPart.front() == '/' ? root / pathFromUtf8(pathPart.substr(1))
                                             : page.parent_path() / pathFromUtf8(pathPart);
            target = target.lexically_normal();
            std::error_code ec;
            if (!fs::exists(target, ec)) {
                out.push_back(Defect{pageRel, l.line, "broken link " + l.target + " (no such file)"});
                continue;
            }
        }
        if (!anchor.empty() && pySuffix(utf8(target)) == ".md") {
            const auto& anchors = anchorsOf(target);
            bool found = false;
            for (const auto& a : anchors) found = found || a == anchor;
            if (!found) out.push_back(Defect{pageRel, l.line, "broken link " + l.target + " (no such anchor)"});
        }
    }
    return out;
}

}  // namespace mg::repo_check
