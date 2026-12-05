// ux-glossary (CTest ux.glossary, ux.glossary_negative): MG-310 glossary and label-consistency check for
// docs/lab/engineering/rounds/round3/ux. Port of scripts/ux_glossary_check.py (MG-846, R6-270) with the same parsing,
// order, messages and exit codes: terms with Label/Definition/Not/Avoid/Related, "Today's labels", "Relationships",
// "Sample workflows", and the label contexts of every ux/*.md scanned for the glossary's avoided words.
//   mg_repo_check ux-glossary [--root DIR] [--self-test]
// Output: one 'ERROR <class> <where>: <reason>' line per defect, then
// 'glossary: <have>/17 terms, <w> workflows, <f> files scanned, <n> defects'. Exit 0 ok, 1 defects, 2 unreadable.
// The self-test plants the 16 cases of the former tests/scripts/test_ux_glossary_check.py on temporary copies.
#include "ux_glossary.h"

#include <algorithm>
#include <iostream>
#include <set>

#include "pystyle.h"
#include "repo_check.h"

namespace mg::repo_check::glossary {

namespace {

const std::vector<std::string> kRequired = {"Song",     "Draft",    "Accepted",  "Version",   "Branch",   "Alternative",
                                            "Proposal", "Candidate", "Role",     "Provider",  "Session",  "Task",
                                            "Revision", "Saved",     "Saving",   "Not saved", "Save failed"};
const std::vector<std::string> kSupporting = {"Lock", "Uncertain"};
const std::vector<std::string> kFields = {"Label", "Definition", "Not", "Avoid", "Related"};
constexpr int kMaxDefWords = 40;
constexpr std::size_t kMinWorkflows = 6;
constexpr std::size_t kMinWorkflowTerms = 3;
const std::set<std::string> kLabelHeaders = {"Labels", "Label", "States shown", "Studio 2.0 label"};
constexpr const char* kUxDir = "docs/lab/engineering/rounds/round3/ux";

struct Sec {
    std::string head;
    std::string body;
    int line = 0;
};

// Heading text of `^#{level} (?!#)(.+)$`, stripped; nullopt when the line is not such a heading.
std::optional<std::string> heading(const std::string& line, std::size_t level) {
    if (line.size() < level + 2) return std::nullopt;
    for (std::size_t i = 0; i < level; ++i)
        if (line[i] != '#') return std::nullopt;
    if (line[level] != ' ' || line[level + 1] == '#') return std::nullopt;
    return pyt::strip(std::string_view(line).substr(level + 1));
}

// `^#{1,max} (?!#)`.
bool closes(const std::string& line, std::size_t maxLevel) {
    std::size_t h = 0;
    while (h < line.size() && line[h] == '#') ++h;
    if (h < 1 || h > maxLevel || h >= line.size() || line[h] != ' ') return false;
    return !(h + 1 < line.size() && line[h + 1] == '#');
}

std::vector<Sec> sections(const std::string& text, std::size_t level) {
    std::vector<Sec> out;
    bool open = false;
    Sec cur;
    std::vector<std::string> body;
    int n = 0;
    const auto flush = [&] {
        cur.body = pyt::join(body, "\n");
        out.push_back(cur);
    };
    for (const auto& line : splitLines(text)) {
        ++n;
        if (const auto h = heading(line, level)) {
            if (open) flush();
            open = true;
            cur = Sec{*h, "", n};
            body.clear();
        } else if (open) {
            if (level > 2 && closes(line, level - 1)) {
                flush();
                open = false;
                body.clear();
            } else {
                body.push_back(line);
            }
        }
    }
    if (open) flush();
    return out;
}

// re.compile(r"(?<![A-Za-z0-9])" + re.escape(phrase) + r"(?![A-Za-z0-9])", re.I).search(text)
bool phraseIn(std::string_view text, std::string_view phrase) {
    if (phrase.empty()) return true;
    const std::string low = asciiLower(text), p = asciiLower(phrase);
    for (std::size_t pos = low.find(p); pos != std::string::npos; pos = low.find(p, pos + 1)) {
        const bool before = pos == 0 || !pyt::isAlnum(low[pos - 1]);
        const std::size_t end = pos + p.size();
        const bool after = end >= low.size() || !pyt::isAlnum(low[end]);
        if (before && after) return true;
    }
    return false;
}

// CODE.sub("", text) with CODE = `[^`]*`
std::string removeCode(std::string_view text) {
    std::string out;
    std::size_t i = 0;
    while (i < text.size()) {
        if (text[i] == '`') {
            const auto close = text.find('`', i + 1);
            if (close != std::string_view::npos) {
                i = close + 1;
                continue;
            }
        }
        out.push_back(text[i++]);
    }
    return out;
}

// QUOTE.finditer: "([^"\n]+)"
std::vector<std::string> quotes(std::string_view s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < s.size()) {
        if (s[i] == '"') {
            std::size_t j = i + 1;
            while (j < s.size() && s[j] != '"' && s[j] != '\n') ++j;
            if (j < s.size() && s[j] == '"' && j > i + 1) {
                out.emplace_back(s.substr(i + 1, j - i - 1));
                i = j + 1;
                continue;
            }
        }
        ++i;
    }
    return out;
}

// BOLD.finditer: \*\*([^*]+)\*\*
std::vector<std::string> bolds(std::string_view s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i + 1 < s.size()) {
        if (s[i] == '*' && s[i + 1] == '*') {
            std::size_t j = i + 2;
            while (j < s.size() && s[j] != '*') ++j;
            if (j > i + 2 && j + 1 < s.size() && s[j + 1] == '*') {
                out.emplace_back(s.substr(i + 2, j - i - 2));
                i = j + 2;
                continue;
            }
        }
        ++i;
    }
    return out;
}

int countWords(std::string_view s) {
    int n = 0;
    std::size_t i = 0;
    const auto inWord = [](char c) { return pyt::isAlnum(c) || c == '\'' || c == '-'; };
    while (i < s.size()) {
        if (inWord(s[i])) {
            ++n;
            while (i < s.size() && inWord(s[i])) ++i;
        } else {
            ++i;
        }
    }
    return n;
}

bool contains(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

std::set<std::string> termNames(const std::vector<Term>& terms) {
    std::set<std::string> names;
    for (const auto& t : terms) {
        names.insert(asciiLower(t.name));
        names.insert(asciiLower(t.field("Label")));
    }
    return names;
}

std::string avoidedMsg(const Avoided& a) { return "avoided word '" + a.word + "'"; }

}  // namespace

const Section* Parsed::section(std::string_view name) const {
    for (const auto& [h, s] : top)
        if (h == name) return &s;
    return nullptr;
}

Parsed parseGlossary(const std::string& text) {
    Parsed p;
    for (const auto& s : sections(text, 2)) {
        bool found = false;
        for (auto& [h, sec] : p.top)
            if (h == s.head) {
                sec = Section{s.body, s.line};
                found = true;
            }
        if (!found) p.top.emplace_back(s.head, Section{s.body, s.line});
    }
    const Section* tbody = p.section("Terms");
    if (!tbody) {
        p.errors.push_back("ERROR term glossary: missing '## Terms' section");
        return p;
    }
    for (const auto& s : sections("## Terms\n" + tbody->body, 3)) {
        Term term{s.head, {}};
        const std::string& b = s.body;
        std::size_t i = 0;
        while (i < b.size()) {
            const bool lineStart = i == 0 || b[i - 1] == '\n';
            bool matched = false;
            if (lineStart && b.compare(i, 2, "- ") == 0) {
                for (const auto& key : kFields) {
                    const std::string pre = "- " + key + ":";
                    if (b.compare(i, pre.size(), pre) != 0) continue;
                    std::size_t j = i + pre.size();
                    while (j < b.size() && pyt::isSpace(b[j])) ++j;
                    std::size_t e = b.find('\n', j);
                    if (e == std::string::npos) e = b.size();
                    term.fields[key] = pyt::strip(std::string_view(b).substr(j, e - j));
                    i = e;
                    matched = true;
                    break;
                }
            }
            if (!matched) ++i;
        }
        bool replaced = false;
        for (auto& t : p.terms)
            if (t.name == term.name) {
                t = term;
                replaced = true;
            }
        if (!replaced) p.terms.push_back(term);
    }
    const auto find = [&](const std::string& n) -> const Term* {
        for (const auto& t : p.terms)
            if (t.name == n) return &t;
        return nullptr;
    };
    std::vector<std::string> all = kRequired;
    all.insert(all.end(), kSupporting.begin(), kSupporting.end());
    for (const auto& t : all) {
        const Term* term = find(t);
        if (!term) {
            p.errors.push_back("ERROR term " + t + ": not defined in '## Terms'");
            continue;
        }
        for (const auto& k : kFields)
            if (term->field(k).empty()) p.errors.push_back("ERROR term " + t + ": missing field '" + k + "'");
    }
    for (const auto& t : p.terms)
        if (!contains(all, t.name)) p.errors.push_back("ERROR term " + t.name + ": not a required or supporting term");
    return p;
}

std::vector<Avoided> avoided(const std::vector<Term>& terms) {
    std::vector<Avoided> out;
    for (const auto& t : terms)
        for (const auto& raw : pyt::split(t.field("Avoid"), ',')) {
            const std::string w = pyt::stripChars(pyt::strip(raw), ".");
            if (!w.empty() && asciiLower(w) != "none") out.push_back(Avoided{w, t.name});
        }
    return out;
}

std::vector<Avoided> findAvoided(const std::string& text, const std::vector<Avoided>& avoid) {
    const std::string clean = removeCode(text);
    std::vector<Avoided> out;
    for (const auto& a : avoid)
        if (phraseIn(clean, a.word)) out.push_back(a);
    return out;
}

namespace {

std::vector<std::string> checkTerms(const std::vector<Term>& terms, const std::vector<Avoided>& avoid) {
    std::vector<std::string> errs;
    const auto names = termNames(terms);
    for (const auto& t : terms) {
        const std::string d = t.field("Definition");
        const int n = countWords(d);
        if (n > kMaxDefWords)
            errs.push_back("ERROR length " + t.name + ": definition has " + std::to_string(n) + " words (max " +
                           std::to_string(kMaxDefWords) + ")");
        for (const auto& a : findAvoided(d, avoid))
            errs.push_back("ERROR jargon " + t.name + ": definition uses " + avoidedMsg(a) + " (use '" + a.owner + "')");
        for (const auto& raw : pyt::split(t.field("Related"), ',')) {
            const std::string r = pyt::stripChars(pyt::strip(raw), ".");
            if (!r.empty() && !names.count(asciiLower(r)))
                errs.push_back("ERROR related " + t.name + ": '" + r + "' is not a glossary term");
        }
    }
    return errs;
}

std::vector<std::string> checkMapping(const Parsed& p) {
    std::vector<std::string> errs;
    const Section* sec = p.section("Today's labels");
    if (!sec) return {"ERROR mapping glossary: missing '## Today's labels' section"};
    std::vector<std::string> labels;
    for (const auto& t : p.terms) {
        const std::string l = t.field("Label");
        labels.push_back(asciiLower(l.empty() ? t.name : l));
    }
    for (const auto& t : p.terms) labels.push_back(asciiLower(t.name));
    int rows = 0, n = sec->line;
    for (const auto& line : splitLines(sec->body)) {
        ++n;
        if (!pyt::startsWith(pyt::strip(line), "|")) continue;
        const auto c = pyt::cells(line);
        if (c.size() != 3 || c[0] == "Today's label") continue;
        if (std::all_of(c[0].begin(), c[0].end(), [](char ch) { return ch == '-' || ch == ':'; })) continue;
        ++rows;
        const std::string nw = asciiLower(c[1]);
        bool hit = nw.find("(unchanged)") != std::string::npos;
        for (const auto& lb : labels)
            if (!hit && !lb.empty() && phraseIn(nw, lb)) hit = true;
        if (!hit)
            errs.push_back("ERROR mapping glossary.md:" + std::to_string(n) + ": '" + c[1] +
                           "' contains no glossary label (or '(unchanged)')");
        if (c[2].empty()) errs.push_back("ERROR mapping glossary.md:" + std::to_string(n) + ": missing reason");
    }
    if (rows == 0) errs.push_back("ERROR mapping glossary: no rows in '## Today's labels'");
    return errs;
}

std::vector<std::string> checkRelationships(const Parsed& p) {
    const Section* sec = p.section("Relationships");
    if (!sec) return {"ERROR term glossary: missing '## Relationships' section"};
    std::vector<std::string> errs;
    for (const auto& t : kRequired)
        if (!phraseIn(sec->body, t) && !phraseIn(sec->body, t + "s"))
            errs.push_back("ERROR term " + t + ": not mentioned in '## Relationships'");
    return errs;
}

std::vector<std::string> checkWorkflows(const Parsed& p, const std::vector<Avoided>& avoid, std::size_t& nflows) {
    nflows = 0;
    const Section* sec = p.section("Sample workflows");
    if (!sec) return {"ERROR workflow glossary: missing '## Sample workflows' section"};
    std::vector<std::string> errs;
    std::vector<Sec> flows;
    for (const auto& s : sections("## x\n" + sec->body, 4))
        if (pyt::startsWith(asciiLower(s.head), "workflow")) flows.push_back(s);
    nflows = flows.size();
    if (flows.size() < kMinWorkflows)
        errs.push_back("ERROR workflow glossary: " + std::to_string(flows.size()) + " workflows, at least " +
                       std::to_string(kMinWorkflows) + " required");
    const auto names = termNames(p.terms);
    for (const auto& f : flows) {
        std::set<std::string> used;
        for (const auto& g : bolds(f.body)) {
            const std::string w = asciiLower(pyt::strip(g));
            std::string base = w;
            if (pyt::endsWith(w, "s") && names.count(w.substr(0, w.size() - 1))) base = w.substr(0, w.size() - 1);
            if (!names.count(base))
                errs.push_back("ERROR workflow " + f.head + ": bold '" + g + "' is not a glossary term");
            else
                used.insert(base);
        }
        if (used.size() < kMinWorkflowTerms)
            errs.push_back("ERROR workflow " + f.head + ": uses " + std::to_string(used.size()) +
                           " glossary terms in bold, at least " + std::to_string(kMinWorkflowTerms) + " required");
        for (const auto& a : findAvoided(f.head + "\n" + f.body, avoid))
            errs.push_back("ERROR workflow " + f.head + ": " + avoidedMsg(a) + " (use '" + a.owner + "')");
    }
    return errs;
}

struct Snippet {
    int line;
    std::string text;
};

std::vector<Snippet> labelContexts(const std::string& name, const std::string& text) {
    std::vector<Snippet> out;
    const bool isMap = name == "capability-map.md", isGloss = name == "glossary.md";
    bool inToday = false;
    std::vector<std::size_t> labelCols;
    int n = 0;
    for (const auto& line : splitLines(text)) {
        ++n;
        const std::string s = pyt::strip(line);
        if (pyt::startsWith(s, "## ")) inToday = isGloss && s == "## Today's labels";
        if (pyt::startsWith(s, "|")) {
            std::vector<std::string> c;
            for (const auto& x : pyt::split(pyt::stripChars(removeCode(s), "|"), '|')) c.push_back(pyt::strip(x));
            const bool header = std::any_of(c.begin(), c.end(), [](const std::string& x) { return kLabelHeaders.count(x) > 0; });
            if (header) {
                labelCols.clear();
                for (std::size_t i = 0; i < c.size(); ++i)
                    if (kLabelHeaders.count(c[i])) labelCols.push_back(i);
            } else if (!std::all_of(s.begin(), s.end(), [](char ch) { return ch == '|' || ch == '-' || ch == ':' || ch == ' '; })) {
                for (auto i : labelCols)
                    if (i < c.size()) out.push_back(Snippet{n, c[i]});
            }
        } else {
            labelCols.clear();
        }
        if (pyt::startsWith(s, "Today:") || pyt::startsWith(s, "- Avoid:") || pyt::startsWith(s, "- Not:")) continue;
        std::string clean = removeCode(line);
        if (inToday && pyt::startsWith(s, "|")) {
            auto parts = pyt::split(pyt::stripChars(pyt::strip(clean), "|"), '|');
            parts.erase(parts.begin());
            clean = pyt::join(parts, "|");
        }
        for (const auto& q : quotes(clean)) out.push_back(Snippet{n, q});
        if (isMap && pyt::startsWith(s, "| `")) {
            const auto c = pyt::split(pyt::stripChars(s, "|"), '|');
            if (c.size() >= 6) out.push_back(Snippet{n, pyt::strip(c[5])});
        }
    }
    return out;
}

int run(const Context& ctx) {
    const fs::path ux = ctx.root / pathFromUtf8(kUxDir);
    const auto text = pyt::readText(ux / "glossary.md");
    if (!text) {
        std::cout << "ERROR cannot read glossary: " << utf8(ux / "glossary.md") << "\n";
        return kExitError;
    }
    const Parsed p = parseGlossary(*text);
    const auto avoid = avoided(p.terms);
    std::vector<std::string> errs = p.errors;
    const auto add = [&](const std::vector<std::string>& more) { errs.insert(errs.end(), more.begin(), more.end()); };
    add(checkTerms(p.terms, avoid));
    add(checkMapping(p));
    add(checkRelationships(p));
    std::size_t nflows = 0;
    add(checkWorkflows(p, avoid, nflows));
    std::vector<std::string> files;
    std::error_code ec;
    for (fs::directory_iterator it(ux, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file() && pySuffix(utf8(it->path().filename())) == ".md") files.push_back(utf8(it->path().filename()));
    std::sort(files.begin(), files.end());
    for (const auto& f : files) {
        const auto body = pyt::readText(ux / pathFromUtf8(f));
        if (!body) {
            std::cout << "ERROR cannot read glossary: " << f << "\n";
            return kExitError;
        }
        for (const auto& sn : labelContexts(f, *body))
            for (const auto& a : findAvoided(sn.text, avoid))
                errs.push_back("ERROR label " + f + ":" + std::to_string(sn.line) + ": " + avoidedMsg(a) + " in label \"" +
                               sn.text + "\" (use '" + a.owner + "')");
    }
    int have = 0;
    for (const auto& t : kRequired)
        if (std::any_of(p.terms.begin(), p.terms.end(), [&](const Term& x) { return x.name == t; })) ++have;
    for (const auto& e : errs) std::cout << e << "\n";
    std::cout << "glossary: " << have << "/" << kRequired.size() << " terms, " << nflows << " workflows, " << files.size()
              << " files scanned, " << errs.size() << " defects\n";
    return errs.empty() ? kExitOk : kExitDefects;
}

// ---- planted cases (the former tests/scripts/test_ux_glossary_check.py) ----

std::size_t atLineStart(const std::string& t, std::string_view needle, std::size_t from = 0) {
    for (std::size_t pos = t.find(needle, from); pos != std::string::npos; pos = t.find(needle, pos + 1))
        if (pos == 0 || t[pos - 1] == '\n') return pos;
    return std::string::npos;
}

// re.sub(r"^<head>\n[\s\S]*?(?=^<next>)", repl, count=1, flags=re.M)
std::optional<std::string> replaceBlock(const std::string& t, const std::string& head, const std::string& next,
                                        const std::string& repl) {
    const auto p = atLineStart(t, head + "\n");
    if (p == std::string::npos) return std::nullopt;
    const auto q = atLineStart(t, next, p + head.size() + 1);
    if (q == std::string::npos) return std::nullopt;
    return t.substr(0, p) + repl + t.substr(q);
}

// re.sub(r"(^<head>\n(?:.*\n)*?<prefix>)", r"\1" + insert, count=1, flags=re.M)
std::optional<std::string> insertAfterPrefix(const std::string& t, const std::string& head, const std::string& prefix,
                                             const std::string& insert) {
    const auto p = atLineStart(t, head + "\n");
    if (p == std::string::npos) return std::nullopt;
    const auto q = atLineStart(t, prefix, p + head.size() + 1);
    if (q == std::string::npos) return std::nullopt;
    std::string out = t;
    out.insert(q + prefix.size(), insert);
    return out;
}

void selfTest(Cases& c, const Context& ctx) {
    const fs::path src = ctx.root / pathFromUtf8(kUxDir);
    const auto fresh = [&](TempTree& tree) {
        std::error_code ec;
        fs::create_directories(tree.root() / pathFromUtf8(kUxDir), ec);
        fs::copy(src, tree.root() / pathFromUtf8(kUxDir), fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
        return !ec;
    };
    const auto runOn = [](const TempTree& tree) {
        Context planted;
        planted.root = tree.root();
        return runCaptured(&run, planted);
    };
    const std::string gl = std::string(kUxDir) + "/glossary.md";
    const std::string ia = std::string(kUxDir) + "/information-architecture.md";
    const std::string cm = std::string(kUxDir) + "/capability-map.md";
    using Mut = std::function<std::optional<std::string>(const std::string&)>;
    struct Plant {
        const char* name;
        std::string file;
        Mut mutate;
        std::string needle;
    };
    const auto append = [](std::string s) { return Mut([s](const std::string& t) { return std::optional<std::string>(t + s); }); };
    const std::vector<Plant> plants = {
        {"missing_term", gl, [](const std::string& t) { return replaceBlock(t, "### Branch", "### ", ""); },
         "ERROR term Branch: not defined"},
        {"missing_field", gl,
         [](const std::string& t) -> std::optional<std::string> {
             const auto p = atLineStart(t, "### Role\n");
             if (p == std::string::npos) return std::nullopt;
             const auto q = atLineStart(t, "- Not:", p + 9);
             if (q == std::string::npos) return std::nullopt;
             const auto e = t.find('\n', q);
             if (e == std::string::npos) return std::nullopt;
             return t.substr(0, q) + t.substr(e + 1);
         },
         "ERROR term Role: missing field 'Not'"},
        {"definition_too_long", gl,
         [](const std::string& t) {
             std::string very;
             for (int i = 0; i < 45; ++i) very += "very ";
             return insertAfterPrefix(t, "### Song", "- Definition: ", very);
         },
         "ERROR length Song"},
        {"avoided_word_in_definition", gl,
         [](const std::string& t) { return insertAfterPrefix(t, "### Draft", "- Definition: ", "Each suggestion is "); },
         "ERROR jargon Draft: definition uses avoided word 'suggestion'"},
        {"unknown_related", gl, [](const std::string& t) { return insertAfterPrefix(t, "### Session", "- Related: ", "Mixer, "); },
         "ERROR related Session: 'Mixer'"},
        {"avoided_word_in_quoted_label", ia, append("\nThe button reads \"Accept suggestion\".\n"),
         "ERROR label information-architecture.md"},
        {"avoided_word_in_discovery_path", cm,
         [](const std::string& t) -> std::optional<std::string> {
             const auto p = atLineStart(t, "| `dockJobs` |");
             if (p == std::string::npos) return std::nullopt;
             std::size_t j = p + 14;
             for (int k = 0; k < 4; ++k) {
                 j = t.find('|', j);
                 if (j == std::string::npos) return std::nullopt;
                 ++j;
             }
             if (j >= t.size() || t[j] != ' ') return std::nullopt;
             std::string out = t;
             out.insert(j + 1, "Jobs list; ");
             return out;
         },
         "ERROR label capability-map.md"},
        {"avoided_word_in_label_table", ia,
         [](const std::string& t) -> std::optional<std::string> {
             const std::string from = "| Saved, Saving, Not saved, Save failed (MG-313 labels) |";
             if (t.find(from) == std::string::npos) return std::nullopt;
             return pyt::replaceFirst(t, from, "| Saved, Syncing, Not saved, Save failed (MG-313 labels) |");
         },
         "ERROR label information-architecture.md"},
        {"mapping_without_glossary_label", gl,
         [](const std::string& t) -> std::optional<std::string> {
             const auto p = atLineStart(t, "## Today's labels\n");
             if (p == std::string::npos) return std::nullopt;
             const auto q = atLineStart(t, "|---|---|---|\n", p + 18);
             if (q == std::string::npos) return std::nullopt;
             std::string out = t;
             out.insert(q + 14, "| Gizmo | Widget | no reason |\n");
             return out;
         },
         "ERROR mapping glossary.md"},
        {"relationship_missing_term", gl,
         [](const std::string& t) { return replaceBlock(t, "## Relationships", "## ", "## Relationships\n\nA song has versions.\n\n"); },
         "not mentioned in '## Relationships'"},
        {"workflow_avoided_word", gl,
         [](const std::string& t) -> std::optional<std::string> {
             const auto p = atLineStart(t, "#### Workflow 1");
             if (p == std::string::npos) return std::nullopt;
             const auto e = t.find('\n', p);
             if (e == std::string::npos) return std::nullopt;
             std::string out = t;
             out.insert(e + 1, "The agent writes a patch.\n");
             return out;
         },
         "ERROR workflow Workflow 1"},
        {"workflow_unknown_bold", gl,
         [](const std::string& t) -> std::optional<std::string> {
             const auto p = atLineStart(t, "#### Workflow 2");
             if (p == std::string::npos) return std::nullopt;
             const auto e = t.find('\n', p);
             if (e == std::string::npos) return std::nullopt;
             std::string out = t;
             out.insert(e + 1, "Open the **mixer**.\n");
             return out;
         },
         "bold 'mixer' is not a glossary term"},
        {"too_few_workflows", gl,
         [](const std::string& t) -> std::optional<std::string> {
             const auto p = atLineStart(t, "#### Workflow 6");
             if (p == std::string::npos) return std::nullopt;
             return t.substr(0, p);
         },
         "at least 6 required"},
    };
    {
        TempTree tree("glossary_base");
        const bool ok = fresh(tree);
        const auto o = runOn(tree);
        c.expect("baseline_passes", ok && o.exit == 0 && o.contains("17/17 terms"), "unmodified copy did not pass");
    }
    for (const auto& p : plants) {
        TempTree tree("glossary_plant");
        fresh(tree);
        const auto text = pyt::readText(tree.root() / pathFromUtf8(p.file));
        const auto mutated = text ? p.mutate(*text) : std::nullopt;
        if (!mutated || *mutated == *text) {
            c.expect(p.name, false, "fixture text not found");
            continue;
        }
        pyt::writeText(tree.root() / pathFromUtf8(p.file), *mutated);
        const auto o = runOn(tree);
        c.expect(p.name, o.exit == 1 && o.contains(p.needle), "expected exit 1 and: " + p.needle);
    }
    {
        TempTree tree("glossary_exempt");
        fresh(tree);
        const auto text = pyt::readText(tree.root() / pathFromUtf8(ia));
        pyt::writeText(tree.root() / pathFromUtf8(ia),
                      text.value_or("") + "\nToday: the dock is called \"Jobs\".\nIdentifier `\"Jobs\"` stays.\n");
        c.expect("today_line_and_code_span_exempt", runOn(tree).exit == 0, "exempt Today line or code span was flagged");
    }
    {
        TempTree tree("glossary_unreadable");
        fresh(tree);
        tree.remove(gl);
        c.expect("unreadable", runOn(tree).exit == 2, "missing glossary did not exit 2");
    }
}

}  // namespace

MG_REPO_CHECK(ux_glossary, "ux-glossary", "MG-310 glossary terms and label consistency in round3/ux", run, selfTest);

}  // namespace mg::repo_check::glossary
