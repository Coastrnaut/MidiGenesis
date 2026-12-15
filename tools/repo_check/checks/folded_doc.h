// A former reference page folded into a kept product page (owner decision 97, phase 2 wave 1, MG-1112..1114): the
// page sits under one `## <heading>` line of the kept page, with its own headings one level lower. The kept page's
// own text is everything before its first `## Reference: ` heading.
//   region(text, heading)  splits the kept page around the folded part (heading empty: around the page's own text);
//   pageText(region)       gives the part back as the page read before the fold: every heading outside code fences
//                          one level higher (so the `##` heading becomes the page's `#` title), and the lines before
//                          the part as empty lines, so line numbers still match the kept page;
//   splice(region, page)   puts a page of that form (for example a planted copy) back in its place in the kept page;
//   foldedPart(text, h, f) pageText(region(text, h)). A named heading that is not in the text is an error (nullopt;
//                          the reader reports missingPart and writes nothing), so a renamed or removed heading never
//                          widens a check to the whole kept page. Only Form::PageForm, chosen by an explicit flag for
//                          planted test roots written in the page's own form (kPageFormFlag, or an explicit
//                          --guide/--glossary file), reads such a text whole.
// Lines are split on "\n"; a "\r" before it stays part of the line.
#pragma once
#include <optional>
#include <string>
#include <vector>

namespace mg::repo_check::folded {

inline bool fenceLine(const std::string& line) {
    std::size_t i = 0;
    while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
    return line.compare(i, 3, "```") == 0 || line.compare(i, 3, "~~~") == 0;
}

inline std::string bareLine(std::string line) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
}

inline std::vector<std::string> splitKeep(const std::string& text) {  // lines with their "\n"
    std::vector<std::string> out;
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t end = text.find('\n', at);
        end = end == std::string::npos ? text.size() : end + 1;
        out.push_back(text.substr(at, end - at));
        at = end;
    }
    return out;
}

// Moves every heading outside code fences `by` levels (+1 deeper, -1 higher).
inline std::string shiftHeadings(const std::string& text, int by) {
    std::string out;
    bool inFence = false;
    for (const auto& line : splitKeep(text)) {
        if (fenceLine(line)) {
            inFence = !inFence;
            out += line;
            continue;
        }
        if (!inFence && line.compare(0, 1, "#") == 0) {
            std::size_t h = 0;
            while (h < line.size() && line[h] == '#') ++h;
            if (h < line.size() && (line[h] == ' ' || line[h] == '\t')) {
                if (by > 0) out += "#" + line;
                else out += h > 1 ? line.substr(1) : line;
                continue;
            }
        }
        out += line;
    }
    return out;
}

struct Region {
    std::string before, body, after;
    bool folded = false;  // body is a folded part (headings one level lower)
    bool found = false;
};

inline Region region(const std::string& text, const std::string& heading) {
    Region r;
    const auto lines = splitKeep(text);
    bool inFence = false;
    std::size_t start = lines.size(), stop = lines.size();
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string bare = bareLine(lines[i].back() == '\n' ? lines[i].substr(0, lines[i].size() - 1) : lines[i]);
        if (fenceLine(bare)) {
            inFence = !inFence;
            continue;
        }
        if (inFence) continue;
        if (start == lines.size()) {
            if (heading.empty() ? bare.compare(0, 14, "## Reference: ") == 0 : bare == heading) {
                if (heading.empty()) {
                    stop = i;
                    start = 0;
                    break;
                }
                start = i;
            }
        } else if (bare.compare(0, 3, "## ") == 0) {
            stop = i;
            break;
        }
    }
    if (heading.empty()) {
        start = 0;  // the page's own text: from the top to the first folded part (or the end)
        r.found = true;
    } else {
        r.found = start < lines.size();
        r.folded = r.found;
        if (!r.found) start = 0;
    }
    for (std::size_t i = 0; i < lines.size(); ++i) (i < start ? r.before : i < stop ? r.body : r.after) += lines[i];
    return r;
}

inline std::string pageText(const Region& r) {
    if (!r.folded) return r.before + r.body;
    std::string blank;
    for (const auto& line : splitKeep(r.before)) blank += (line.size() > 1 && line[line.size() - 2] == '\r') ? "\r\n" : "\n";
    return blank + shiftHeadings(r.body, -1);
}

inline std::string splice(const Region& r, const std::string& page) {
    std::string body = page;
    if (r.folded) {
        // drop the empty lines that stand for r.before
        std::size_t skip = splitKeep(r.before).size(), at = 0;
        while (skip > 0 && at < body.size() && (body[at] == '\n' || (body[at] == '\r' && at + 1 < body.size() && body[at + 1] == '\n'))) {
            at += body[at] == '\r' ? 2 : 1;
            --skip;
        }
        body = shiftHeadings(body.substr(at), +1);
    }
    if (!body.empty() && body.back() != '\n' && !r.after.empty()) body += "\n";
    return (r.folded ? r.before : std::string()) + body + r.after;
}

// How a reader takes a text that lacks the named heading.
enum class Form {
    Kept,      // the kept page: the heading must be there
    PageForm,  // a planted test root in the page's own form (explicit flag only): read whole
};

// The argument that selects Form::PageForm for planted test roots.
inline constexpr const char* kPageFormFlag = "--page-form";

inline std::optional<std::string> foldedPart(const std::string& text, const std::string& heading, Form form) {
    const Region r = region(text, heading);
    if (r.found) return pageText(r);
    if (form == Form::PageForm) return text;
    return std::nullopt;
}

// The defect line of a reader whose named part is missing.
inline std::string missingPart(const std::string& file, const std::string& heading) {
    return "FOLDED-PART-MISSING " + file + ": no '" + heading + "' heading (the folded part was renamed or removed)";
}

}  // namespace mg::repo_check::folded
