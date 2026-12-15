// jargon (MG-1169, CTest docs.jargon_check and docs.jargon_check_negative): every abbreviation in the maintained docs
// resolves to the shared glossary or to a definition at its first use, and every listed README opens with what it is
// and how to run it, with no regular-expression pattern in that opening section.
//
//   mg_repo_check jargon [--root DIR] [--list FILE] [--glossary FILE] [--allowed FILE]
//
// Defaults (relative to the root): tests/docs/jargon/maintained-docs.txt, the "## Glossary" part of docs/README.md
// (owner decision 97, phase 2 wave 1: the glossary page is folded there; a file without that heading is read whole) and
// tests/docs/jargon/allowed-words.txt. The rules are plain string steps (no regular expressions):
//   - An abbreviation is a word of two or more characters that starts with a capital letter and has no lower-case
//     letter once a trailing plural "s" or possessive "'s" is removed (EBR, MGL, X06, T6, EBRs, EBR's). One with two
//     or more capital letters must resolve; one with a single capital letter and digits (X06, T6, E32, F1) is a
//     numbered label like an id and only counts when the glossary has an entry for it.
//   - Not checked: fenced code blocks, inline code, link targets, HTML comments, web addresses, file paths and dotted
//     names (PROTOCOL.md, Microsoft.VC145.CRT), words with an underscore (code names), ids such as MG-1169 or RP-224,
//     headings with no lower-case letter, and the words of the allowed-words file.
//   - An abbreviation resolves when the glossary has a "## <Term>" heading with exactly the same text, when it is in
//     the allowed-words file, or when its first use in the doc is written "TERM (plain expansion)" or
//     "plain expansion (TERM)". A later definition does not count.
//   - A listed README's first section (the text before its second heading line) has a line starting "What this is:"
//     and a line starting "How to run it:", and no pattern: a ctest -R or -E option with an argument, or an argument
//     containing ^, a trailing $, \., .* or a [...] character class.
//   - A glossary definition has at most 40 words, no pattern and no abbreviation missing from the glossary.
// Output: "<file>:<line>: <rule>: <term>" per finding, "note: unused glossary entry: <Term>" per unused entry, then
// "jargon: <n> findings in <m> docs". Exit 0 no findings, 1 findings, 2 bad option or unreadable list, glossary or
// allowed-words file. Reads only.
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "checks/folded_doc.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

const char* const kDefaultList = "tests/docs/jargon/maintained-docs.txt";
const char* const kDefaultGlossary = "docs/README.md";
const char* const kGlossaryPart = "## Glossary";
const char* const kDefaultAllowed = "tests/docs/jargon/allowed-words.txt";
constexpr int kMaxDefinitionWords = 40;

bool isUpper(char c) { return c >= 'A' && c <= 'Z'; }
bool isLower(char c) { return c >= 'a' && c <= 'z'; }
bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isLetter(char c) { return isUpper(c) || isLower(c); }
bool isTokenChar(char c) { return isLetter(c) || isDigit(c) || c == '-' || c == '\'' || c == '_'; }
bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
bool hasLower(std::string_view s) {
    for (char c : s)
        if (isLower(c)) return true;
    return false;
}
bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
bool endsWith(std::string_view s, std::string_view p) {
    return s.size() >= p.size() && s.substr(s.size() - p.size()) == p;
}
std::string_view ltrim(std::string_view s) {
    while (!s.empty() && isSpace(s.front())) s.remove_prefix(1);
    return s;
}

struct Finding {
    std::string file;
    int line = 0;
    std::string rule, term;
};

// A word with its trailing "'s" or "s" removed; empty when it is not an abbreviation.
std::string abbreviationBase(std::string_view word) {
    std::string w(word);
    if (endsWith(w, "'s")) w.resize(w.size() - 2);
    else if (!w.empty() && w.back() == 's') w.pop_back();
    if (w.size() < 2 || !isUpper(w[0]) || hasLower(w)) return {};
    for (char c : w)
        if (!isUpper(c) && !isDigit(c)) return {};
    return w;
}

// An id: capital letters and digits, then one or more dash-separated parts that start with a digit (MG-1169,
// RP-224, CR-08, MG-869b, MG-1003..1006 is split by the dots before it gets here).
bool isId(std::string_view t) {
    const size_t dash = t.find('-');
    if (dash == std::string_view::npos || dash == 0) return false;
    for (char c : t.substr(0, dash))
        if (!isUpper(c) && !isDigit(c)) return false;
    std::string_view rest = t.substr(dash + 1);
    while (!rest.empty()) {
        const size_t next = rest.find('-');
        std::string_view part = rest.substr(0, next);
        if (part.empty() || !isDigit(part[0])) return false;
        if (next == std::string_view::npos) break;
        rest = rest.substr(next + 1);
    }
    return true;
}

// One abbreviation occurrence in a prose line: its base term and the span of the word in the line.
struct Use {
    std::string term;
    size_t begin = 0, end = 0;
    bool strong = false;  // two or more capital letters: must resolve; X06, E32 (one letter) only count when glossed
};

int letters(std::string_view s) {
    int n = 0;
    for (char c : s) n += isUpper(c) ? 1 : 0;
    return n;
}

std::vector<Use> abbreviations(const std::string& prose) {
    std::vector<Use> out;
    size_t i = 0;
    while (i < prose.size()) {
        if (!isTokenChar(prose[i])) {
            ++i;
            continue;
        }
        size_t j = i;
        while (j < prose.size() && isTokenChar(prose[j])) ++j;
        std::string_view tok(prose.data() + i, j - i);
        size_t b = i;
        while (!tok.empty() && (tok.front() == '\'' || tok.front() == '-')) tok.remove_prefix(1), ++b;
        while (!tok.empty() && (tok.back() == '-' || tok.back() == '\'')) tok.remove_suffix(1);
        if (!tok.empty() && tok.find('_') == std::string_view::npos && !isId(tok)) {
            // each dash-separated part on its own (AI-first checks AI)
            size_t p = 0;
            while (p <= tok.size()) {
                size_t q = tok.find('-', p);
                if (q == std::string_view::npos) q = tok.size();
                const std::string base = abbreviationBase(tok.substr(p, q - p));
                if (!base.empty()) out.push_back({base, b + p, b + q, letters(base) >= 2});
                p = q + 1;
            }
        }
        i = j;
    }
    return out;
}

// Prose view of a doc: each line with the parts that are not checked replaced by spaces (columns kept).
struct Prose {
    std::vector<std::string> lines;
};

void blankRunsWithAddresses(std::string& s) {
    size_t i = 0;
    while (i < s.size()) {
        if (isSpace(s[i])) {
            ++i;
            continue;
        }
        size_t j = i;
        while (j < s.size() && !isSpace(s[j])) ++j;
        const std::string_view run(s.data() + i, j - i);
        bool skip = run.find("://") != std::string_view::npos || run.find('\\') != std::string_view::npos ||
                    startsWith(run, "<") || startsWith(run, "www.");
        // a file name or dotted code name: a dot with a letter or digit on both sides (PROTOCOL.md, Microsoft.VC145.CRT)
        for (size_t k = 1; !skip && k + 1 < run.size(); ++k)
            if (run[k] == '.' && (isLetter(run[k - 1]) || isDigit(run[k - 1])) && (isLetter(run[k + 1]) || isDigit(run[k + 1])))
                skip = true;
        if (!skip && run.find('/') != std::string_view::npos) {
            // a file path: a part with a dot (name.ext) or a trailing slash (folder)
            std::string_view r = run;
            while (!r.empty() && !isLetter(r.back()) && !isDigit(r.back()) && r.back() != '/') r.remove_suffix(1);
            if (!r.empty() && r.back() == '/') skip = true;
            const size_t slash = r.rfind('/');
            if (slash != std::string_view::npos && r.find('.', slash) != std::string_view::npos) skip = true;
            if (r.find('.') != std::string_view::npos && r.find('.') < r.find('/')) skip = true;
        }
        if (skip)
            for (size_t k = i; k < j; ++k) s[k] = ' ';
        i = j;
    }
}

Prose proseOf(const std::vector<std::string>& lines) {
    Prose p;
    bool fence = false, comment = false;
    for (const auto& raw : lines) {
        std::string s = raw;
        const std::string_view t = ltrim(s);
        if (startsWith(t, "```") || startsWith(t, "~~~")) {
            fence = !fence;
            p.lines.push_back(std::string(s.size(), ' '));
            continue;
        }
        if (fence) {
            p.lines.push_back(std::string(s.size(), ' '));
            continue;
        }
        size_t i = 0;
        while (i < s.size()) {
            if (comment) {
                const size_t e = s.find("-->", i);
                const size_t stop = e == std::string::npos ? s.size() : e + 3;
                for (size_t k = i; k < stop; ++k) s[k] = ' ';
                if (e != std::string::npos) comment = false;
                i = stop;
                continue;
            }
            if (s.compare(i, 4, "<!--") == 0) {
                comment = true;
                continue;
            }
            if (s[i] == '`') {
                size_t n = 0;
                while (i + n < s.size() && s[i + n] == '`') ++n;
                const std::string ticks(n, '`');
                const size_t close = s.find(ticks, i + n);
                if (close == std::string::npos) {
                    for (size_t k = i; k < i + n; ++k) s[k] = ' ';
                    i += n;
                } else {
                    for (size_t k = i; k < close + n; ++k) s[k] = ' ';
                    i = close + n;
                }
                continue;
            }
            if (s.compare(i, 2, "](") == 0) {
                size_t depth = 0, k = i + 1;
                for (; k < s.size(); ++k) {
                    if (s[k] == '(') ++depth;
                    else if (s[k] == ')' && --depth == 0) break;
                }
                const size_t stop = k < s.size() ? k + 1 : s.size();
                for (size_t m = i + 1; m < stop; ++m) s[m] = ' ';
                i = stop;
                continue;
            }
            ++i;
        }
        blankRunsWithAddresses(s);
        // headings with no lower-case letter (all-caps headings) are not prose
        const std::string_view h = ltrim(s);
        if (startsWith(h, "#") && !hasLower(h)) s.assign(s.size(), ' ');
        p.lines.push_back(std::move(s));
    }
    return p;
}

// True when the occurrence is written "TERM (plain expansion)" or "plain expansion (TERM)".
bool definedHere(const std::string& line, const Use& u) {
    size_t after = u.end;
    // the plural or possessive ending belongs to the word
    while (after < line.size() && (line[after] == '\'' || line[after] == 's')) ++after;
    if (u.begin > 0 && line[u.begin - 1] == '(' && after < line.size() && line[after] == ')') {
        const std::string_view before = ltrim(std::string_view(line).substr(0, u.begin - 1));
        return hasLower(before);
    }
    size_t k = after;
    while (k < line.size() && line[k] == ' ') ++k;
    if (k < line.size() && line[k] == '(') {
        const size_t close = line.find(')', k);
        if (close != std::string::npos) return hasLower(std::string_view(line).substr(k, close - k));
    }
    return false;
}

std::string stripQuotes(std::string_view t) {
    const std::string_view q = "\"'`(),;:*";
    while (!t.empty() && q.find(t.front()) != std::string_view::npos) t.remove_prefix(1);
    while (!t.empty() && q.find(t.back()) != std::string_view::npos) t.remove_suffix(1);
    return std::string(t);
}

// The first regular-expression marker on a line, or empty.
std::string regexMarker(std::string_view line) {
    std::vector<std::string> toks;
    {
        std::istringstream in{std::string(line)};
        std::string w;
        while (in >> w) toks.push_back(w);
    }
    const bool ctest = line.find("ctest") != std::string_view::npos;
    for (size_t i = 0; i < toks.size(); ++i) {
        const std::string t = stripQuotes(toks[i]);
        if (ctest && (t == "-R" || t == "-E") && i + 1 < toks.size()) return t + " " + stripQuotes(toks[i + 1]);
        if (t.empty()) continue;
        const size_t caret = t.find('^');
        if (caret != std::string::npos && !(caret > 0 && t[caret - 1] == '[')) return t;
        if (t.size() > 1 && t.back() == '$') return t;
        if (t.find("\\.") != std::string::npos || t.find(".*") != std::string::npos) return t;
        const size_t open = t.find('[');
        if (open != std::string::npos) {
            const size_t close = t.find(']', open + 1);
            if (close != std::string::npos && close > open + 1) {
                const std::string inner = t.substr(open + 1, close - open - 1);
                const char next = close + 1 < t.size() ? t[close + 1] : '\0';
                const bool link = next == '(' || next == '[' || next == ':';
                // [--flag] and [-x|--y] are optional options in a usage line, not character classes
                const bool option = !inner.empty() && inner[0] == '-';
                if (!link && !option && inner != "x" && inner != "X") return t;
            }
        }
    }
    return {};
}

std::vector<std::string> plainLines(const fs::path& p, bool* ok) {
    const auto text = readText(p);
    *ok = text.has_value();
    if (!text) return {};
    std::vector<std::string> out;
    for (auto& l : splitLines(*text)) out.push_back(l);
    return out;
}

struct GlossaryEntry {
    std::string term;
    int line = 0;
    std::vector<std::pair<int, std::string>> definition;  // (line, text) without the See: line
};

std::vector<GlossaryEntry> readGlossary(const std::vector<std::string>& lines) {
    std::vector<GlossaryEntry> out;
    for (size_t i = 0; i < lines.size(); ++i) {
        const std::string& l = lines[i];
        if (startsWith(l, "## ")) {
            out.push_back({std::string(trim(std::string_view(l).substr(3))), static_cast<int>(i + 1), {}});
            continue;
        }
        if (startsWith(l, "#")) continue;
        if (out.empty() || trim(l).empty() || startsWith(ltrim(l), "See:")) continue;
        out.back().definition.push_back({static_cast<int>(i + 1), l});
    }
    return out;
}

std::set<std::string> readWordList(const std::vector<std::string>& lines) {
    std::set<std::string> out;
    for (const auto& l : lines) {
        const std::string w(trim(l));
        if (!w.empty() && w[0] != '#') out.insert(w);
    }
    return out;
}

bool isReadme(std::string_view path) {
    const size_t slash = path.rfind('/');
    return path.substr(slash == std::string_view::npos ? 0 : slash + 1) == "README.md";
}

void checkReadme(const std::string& rel, const std::vector<std::string>& lines, std::vector<Finding>& out) {
    int headings = 0;
    bool fence = false, what = false, how = false;
    size_t end = lines.size();
    for (size_t i = 0; i < lines.size(); ++i) {
        const std::string_view t = ltrim(lines[i]);
        if (startsWith(t, "```") || startsWith(t, "~~~")) fence = !fence;
        if (!fence && startsWith(lines[i], "#") && ++headings == 2) {
            end = i;
            break;
        }
    }
    for (size_t i = 0; i < end; ++i) {
        const std::string_view t = ltrim(lines[i]);
        if (startsWith(t, "What this is:")) what = true;
        if (startsWith(t, "How to run it:")) how = true;
        const std::string m = regexMarker(lines[i]);
        if (!m.empty()) out.push_back({rel, static_cast<int>(i + 1), "readme-regex", m});
    }
    if (!what) out.push_back({rel, 1, "readme-opening-missing", "What this is:"});
    if (!how) out.push_back({rel, 1, "readme-opening-missing", "How to run it:"});
}

std::string optionOr(const Context& ctx, std::string_view name, const char* fallback) {
    const std::string v = optionValue(ctx, name);
    return v.empty() ? fallback : v;
}

int run(const Context& ctx) {
    static const std::set<std::string> kOptions = {"--list", "--glossary", "--allowed"};
    for (size_t i = 0; i < ctx.args.size(); i += 2) {
        if (!kOptions.count(ctx.args[i]) || i + 1 >= ctx.args.size()) {
            std::cout << "jargon: error: bad option '" << ctx.args[i] << "' (use --list, --glossary or --allowed FILE)\n";
            return kExitError;
        }
    }
    const std::string listRel = optionOr(ctx, "--list", kDefaultList);
    const std::string glossaryRel = optionOr(ctx, "--glossary", kDefaultGlossary);
    const std::string allowedRel = optionOr(ctx, "--allowed", kDefaultAllowed);
    bool ok = false;
    const auto listLines = plainLines(ctx.root / pathFromUtf8(listRel), &ok);
    if (!ok) {
        std::cout << "jargon: error: cannot read the doc list " << listRel << "\n";
        return kExitError;
    }
    // The default glossary is the "## Glossary" part of docs/README.md and that heading must be there; only an
    // explicit --glossary FILE (planted test roots) may be a whole page in the glossary's own form.
    const bool explicitGlossary = glossaryRel != kDefaultGlossary;
    std::vector<std::string> glossaryLines;
    const auto glossaryText = readText(ctx.root / pathFromUtf8(glossaryRel));
    if (!glossaryText) {
        std::cout << "jargon: error: cannot read the glossary " << glossaryRel << "\n";
        return kExitError;
    }
    const auto glossaryPart = folded::foldedPart(*glossaryText, kGlossaryPart,
                                                 explicitGlossary ? folded::Form::PageForm : folded::Form::Kept);
    if (!glossaryPart) {
        std::cout << "jargon: error: " << folded::missingPart(glossaryRel, kGlossaryPart) << "\n";
        return kExitError;
    }
    for (auto& l : splitLines(*glossaryPart)) glossaryLines.push_back(l);
    const auto allowedLines = plainLines(ctx.root / pathFromUtf8(allowedRel), &ok);
    if (!ok) {
        std::cout << "jargon: error: cannot read the allowed words " << allowedRel << "\n";
        return kExitError;
    }
    const std::set<std::string> allowed = readWordList(allowedLines);
    const auto entries = readGlossary(glossaryLines);
    std::vector<Finding> findings;
    std::set<std::string> terms;
    for (const auto& e : entries)
        if (!terms.insert(e.term).second) findings.push_back({glossaryRel, e.line, "glossary-duplicate", e.term});

    // glossary definitions
    for (const auto& e : entries) {
        int words = 0;
        for (const auto& [ln, text] : e.definition) {
            std::istringstream in(text);
            std::string w;
            while (in >> w) ++words;
            const std::string m = regexMarker(text);
            if (!m.empty()) findings.push_back({glossaryRel, ln, "glossary-definition", "pattern " + m});
            const Prose pr = proseOf({text});
            for (const auto& u : abbreviations(pr.lines[0]))
                if (u.strong && !terms.count(u.term) && !allowed.count(u.term))
                    findings.push_back({glossaryRel, ln, "glossary-definition", "abbreviation " + u.term});
        }
        if (words == 0) findings.push_back({glossaryRel, e.line, "glossary-definition", e.term + " has no definition"});
        if (words > kMaxDefinitionWords)
            findings.push_back({glossaryRel, e.line, "glossary-definition",
                                e.term + " definition has " + std::to_string(words) + " words (at most 40)"});
    }

    std::set<std::string> used;
    std::set<std::string> listed;
    int docs = 0;
    std::string allProseLower;
    for (size_t li = 0; li < listLines.size(); ++li) {
        const std::string rel(trim(listLines[li]));
        if (rel.empty() || rel[0] == '#') continue;
        if (rel.find('*') != std::string::npos || rel.find('?') != std::string::npos) {
            std::cout << "jargon: error: " << listRel << ":" << li + 1 << ": wildcard in the doc list: " << rel << "\n";
            return kExitError;
        }
        if (!listed.insert(rel).second) {
            findings.push_back({listRel, static_cast<int>(li + 1), "duplicate-listed-path", rel});
            continue;
        }
        bool readOk = false;
        const auto lines = plainLines(ctx.root / pathFromUtf8(rel), &readOk);
        if (!readOk) {
            findings.push_back({listRel, static_cast<int>(li + 1), "missing-listed-path", rel});
            continue;
        }
        ++docs;
        const Prose pr = proseOf(lines);
        std::set<std::string> seen;
        for (size_t i = 0; i < pr.lines.size(); ++i) {
            allProseLower += asciiLower(pr.lines[i]) + "\n";
            for (const auto& u : abbreviations(pr.lines[i])) {
                if (terms.count(u.term)) used.insert(u.term);
                if (!u.strong) continue;  // a one-letter numbered label (E32, C59, F1) is an id unless glossed
                if (!seen.insert(u.term).second) continue;  // only the first use decides
                if (terms.count(u.term) || allowed.count(u.term)) continue;
                if (definedHere(pr.lines[i], u)) continue;
                findings.push_back({rel, static_cast<int>(i + 1), "undefined-abbreviation", u.term});
            }
        }
        if (isReadme(rel)) checkReadme(rel, lines, findings);
    }

    for (const auto& f : findings) std::cout << f.file << ":" << f.line << ": " << f.rule << ": " << f.term << "\n";
    for (const auto& e : entries) {
        if (used.count(e.term)) continue;
        if (abbreviationBase(e.term).empty() && allProseLower.find(asciiLower(e.term)) != std::string::npos) continue;
        std::cout << "note: unused glossary entry: " << e.term << "\n";
    }
    std::cout << "jargon: " << findings.size() << " findings in " << docs << " docs\n";
    return findings.empty() ? kExitOk : kExitDefects;
}

void selfTest(Cases& c, const Context&) {
    TempTree t("jargon");
    auto runOn = [&]() {
        Context sub;
        sub.root = t.root();
        return runCaptured(&run, sub);
    };
    // The default glossary is the "## Glossary" part of docs/README.md, its entries one level lower.
    const auto kept = [](const std::string& entries) {
        return "# Docs\n\nWhat this is: the docs.\n\n" + std::string(kGlossaryPart) + "\n\n" +
               folded::shiftHeadings(entries, +1) + "\n## Reference: Other\n\nText.\n";
    };
    t.write(kDefaultGlossary, kept("## EBR\n\nEvidence build record: the record of one build.\n\n"
                                   "## build token\n\nA permit to run one build at a time.\nSee: docs/x.md\n"));
    t.write(kDefaultAllowed, "# ordinary words\nREADME\nOK\n");
    t.write("a.md", "# Title\n\nThe EBRs and the build token are OK.\n`QZX` in code and [link](QZX.md).\n"
                    "Use the Musical Grammar Language (MGL) here; MGL again.\nMG-1169 and CR-08 are ids.\n"
                    "```\nQQQ in a fence\n```\n<!-- QQQ hidden -->\nsee tests/QQQ/file.txt and https://x.org/QQQ\n"
                    "# ALL CAPS HEADING\nNAME_OF_THING is code.\n");
    t.write("tool/README.md", "# Tool\n\nWhat this is: a tool.\nHow to run it: `ctest --preset x`.\n\n## More\n\n"
                              "ctest -R \"^later\" is below the first section.\n");
    t.write(kDefaultList, "# list\na.md\ntool/README.md\n");
    const auto ok = runOn();
    c.expect("clean tree passes", ok.exit == kExitOk && ok.contains("jargon: 0 findings in 2 docs"));
    c.expect("used entries are not notes", !ok.contains("unused glossary entry"));

    t.write("b.md", "Text with QZX first.\nThen quizzical xylophone (QZX).\n");
    t.write(kDefaultList, "a.md\ntool/README.md\nb.md\n");
    const auto undefined = runOn();
    c.expect("undefined abbreviation fails with file, line and term",
             undefined.exit == kExitDefects && undefined.contains("b.md:1: undefined-abbreviation: QZX"));

    t.write("b.md", "Text with QZX (quizzical xylophone) first.\nX06, E32 and AB2 too.\n");
    const auto x06 = runOn();
    c.expect("digits count; one-letter labels are ids", x06.contains("b.md:2: undefined-abbreviation: AB2") &&
                                                            !x06.contains("X06") && !x06.contains("E32") &&
                                                            !x06.contains("QZX"));
    t.write(kDefaultGlossary, kept("## EBR\n\nEvidence build record.\n\n## X06\n\nThe closeout step.\n\n"
                                   "## build token\n\nA permit.\n"));
    c.expect("a glossed one-letter label counts as used", !runOn().contains("unused glossary entry: X06"));

    t.write("b.md", "plain\n");
    t.write("tool/README.md", "# Tool\n\nWhat this is: a tool.\nRun `ctest -R \"^core\\.\"` to test.\n## More\n");
    const auto readme = runOn();
    c.expect("README opening with a pattern fails",
             readme.exit == kExitDefects && readme.contains("tool/README.md:4: readme-regex:") &&
                 readme.contains("tool/README.md:1: readme-opening-missing: How to run it:"));

    t.write("tool/README.md", "# Tool\n\nWhat this is: a tool.\nHow to run it: run it.\n");
    t.write(kDefaultList, "a.md\ntool/README.md\nb.md\ngone/README.md\n");
    const auto missing = runOn();
    c.expect("missing listed path fails",
             missing.exit == kExitDefects &&
                 missing.contains("tests/docs/jargon/maintained-docs.txt:4: missing-listed-path: gone/README.md"));

    t.write(kDefaultList, "b.md\n");
    const auto unused = runOn();
    c.expect("unused entry is a note only", unused.exit == kExitOk && unused.contains("note: unused glossary entry: EBR"));

    t.write(kDefaultGlossary, kept("## EBR\n\nAn XYZ thing matching ^a.*b$.\n"));
    const auto def = runOn();
    c.expect("glossary definition checked", def.exit == kExitDefects &&
                                                def.contains("glossary-definition: abbreviation XYZ") &&
                                                def.contains("glossary-definition: pattern"));

    // owner decision 97 (wave 1 review M1): a renamed glossary heading is a named error, never the whole page
    t.write(kDefaultGlossary, "# Docs\n\n## Words\n\n### EBR\n\nEvidence build record.\n");
    const auto renamed = runOn();
    c.expect("renamed glossary heading is an input error",
             renamed.exit == kExitError && renamed.contains("FOLDED-PART-MISSING docs/README.md: no '## Glossary' heading"));

    t.write(kDefaultList, "docs/*.md\n");
    c.expect("wildcard in the list is an input error", runOn().exit == kExitError);
    t.remove(kDefaultAllowed);
    c.expect("unreadable allowed words is an input error", runOn().exit == kExitError);
    Context bad;
    bad.root = t.root();
    bad.args = {"--nonsense"};
    c.expect("bad option is an input error", runCaptured(&run, bad).exit == kExitError);
}

}  // namespace

MG_REPO_CHECK(jargon, "jargon",
              "MG-1169: abbreviations in maintained docs resolve to the glossary or a first-use definition; README "
              "openings",
              run, selfTest);

}  // namespace mg::repo_check
