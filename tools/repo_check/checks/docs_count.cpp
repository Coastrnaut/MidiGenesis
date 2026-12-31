// docs-count (CTest governance.r8_docs_count_selftest and governance.r8_docs_spec_absence_fixture, MG-1053,
// R8F44-AC01..AC06): counts the repository's documents wherever they live, against a limit, and checks the counted
// documents' links offline, the absence of active specs, the cited history of retired specs and that no product
// program reads a counted document. The live tree is counted by CTest governance.r8_docs_count_live (MG-1126).
//   mg_repo_check docs-count [--root DIR] [--files LIST] [--max N] [--rules TSV] [--commits FILE]
//                            [--require-no-specs] [--citations TSV] [--reads TSV --product-reader NAME ...]
//                            [--out DIR] [--self-test]
//                            [--live] [--max-file FILE] [--ratchet-record TSV] [--update-record] [--record TSV]
// A document is a file with extension .md .markdown .rst .adoc .txt .html .htm .org .tex, or whose name without
// extension is README, LICENSE, NOTICE, CHANGELOG, CONTRIBUTING, SECURITY or CODE_OF_CONDUCT, in any folder, unless an
// exemption rule matches. A non-document UTF-8 text file whose first non-blank line is a Markdown heading is UNKNOWN
// (a defect) unless a rule names it. Rules: `<pattern>\t<kind>\t<reason>`, kind tool-config or data, pattern an exact
// path or a glob (`*` inside one segment, `**` across segments); an empty reason, another kind or a pattern that
// matches every path or a whole top-level folder is an input error. There is no built-in folder exemption.
// Links: local links of counted Markdown documents (missing file or anchor), source-commit links
// (https://github.com/<o>/<r>/blob|tree|commit/<id>) need a 40-hex id that is in --commits when given; other scheme
// links are listed EXTERNAL and never fetched. --citations lines are `<path>\t<commit>`; the commit must be in --commits when
// given (the caller lists the reachable ones, `git rev-list HEAD`). --reads is the MG-1006
// read-trace reads.tsv (reader, path, status, dynamic_only). Never walks .git, the top-level build and out folders,
// .claude/worktrees or any r6-holdout* folder. Starts no process, opens no connection, writes only --out.
// --live (MG-1126) counts the repository itself: paths below specs/ and paths with "holdout" in their name are dropped
// before anything is read or printed (only their numbers are reported), and links are not checked (the docs.* tests do
// that). --max-file holds the limit (one whole number; lines starting with # are comments). --ratchet-record is the last
// count record (the first column of each line is a path, # starts a comment): a limit above its number of paths is a
// defect, so the limit only goes down. --update-record, for a cleanup that left fewer documents, writes the counted
// list into that record (known paths keep their other columns) and its number into the limit file; it refuses a higher
// number. --record compares the counted list with a record and prints ONLY-LIVE and ONLY-RECORD lines, each a defect.
// Exit 0 no defects, 1 defects, 2 input error.
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

const std::set<std::string> kDocExt = {".md", ".markdown", ".rst", ".adoc", ".txt", ".html", ".htm", ".org", ".tex"};
const std::set<std::string> kDocNames = {"README",   "LICENSE",  "NOTICE",         "CHANGELOG",
                                         "CONTRIBUTING", "SECURITY", "CODE_OF_CONDUCT"};

struct Rule {
    std::string pattern, kind, reason;
};

std::vector<std::string> segments(std::string_view p) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : p) {
        if (ch == '/') {
            out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(ch);
        }
    }
    out.push_back(cur);
    return out;
}

// `*` matches any run of characters inside one segment.
bool segmentMatch(std::string_view pat, std::string_view s) {
    if (pat.empty()) return s.empty();
    if (pat.front() == '*') {
        for (std::size_t k = 0; k <= s.size(); ++k)
            if (segmentMatch(pat.substr(1), s.substr(k))) return true;
        return false;
    }
    return !s.empty() && pat.front() == s.front() && segmentMatch(pat.substr(1), s.substr(1));
}

bool globMatch(const std::vector<std::string>& pat, std::size_t i, const std::vector<std::string>& path, std::size_t j) {
    if (i == pat.size()) return j == path.size();
    if (pat[i] == "**") {
        for (std::size_t k = j; k <= path.size(); ++k)
            if (globMatch(pat, i + 1, path, k)) return true;
        return false;
    }
    return j < path.size() && segmentMatch(pat[i], path[j]) && globMatch(pat, i + 1, path, j + 1);
}

bool ruleMatches(const Rule& r, const std::string& path) {
    return globMatch(segments(r.pattern), 0, segments(path), 0);
}

// A pattern that exempts everything or a whole top-level folder (`docs/**`, `**`, `*`, `**/*`, `*/**`).
bool tooBroad(const std::string& pattern) {
    const auto seg = segments(pattern);
    bool allWild = true;
    for (const auto& s : seg) allWild = allWild && (s == "*" || s == "**");
    if (allWild) return true;
    if (seg.size() == 2 && seg[1] == "**") return true;
    if (seg.size() == 3 && seg[1] == "**" && seg[2] == "*") return true;
    return false;
}

std::vector<std::string> fields(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : line) {
        if (ch == '\t') {
            out.push_back(cur);
            cur.clear();
        } else if (ch != '\r') {
            cur.push_back(ch);
        }
    }
    out.push_back(cur);
    return out;
}

bool readRules(const fs::path& file, std::vector<Rule>* rules, std::string* err) {
    const auto text = readText(file);
    if (!text) {
        *err = "cannot read the rules file";
        return false;
    }
    int ln = 0;
    for (const auto& line : splitLines(*text)) {
        ++ln;
        if (trim(line).empty() || line[0] == '#') continue;
        const auto f = fields(line);
        if (f.size() != 3) {
            *err = "rules line " + std::to_string(ln) + ": expected <pattern>\\t<kind>\\t<reason>";
            return false;
        }
        Rule r{trim(f[0]), trim(f[1]), trim(f[2])};
        if (r.pattern.empty() || r.reason.empty()) {
            *err = "rules line " + std::to_string(ln) + ": empty pattern or reason";
            return false;
        }
        if (r.kind != "tool-config" && r.kind != "data") {
            *err = "rules line " + std::to_string(ln) + ": unknown kind " + r.kind;
            return false;
        }
        if (tooBroad(r.pattern)) {
            *err = "rules line " + std::to_string(ln) + ": pattern " + r.pattern + " exempts a whole folder";
            return false;
        }
        rules->push_back(r);
    }
    return true;
}

bool isHex40(std::string_view s) {
    if (s.size() != 40) return false;
    for (char ch : s)
        if (!std::isxdigit(static_cast<unsigned char>(ch))) return false;
    return true;
}

std::string baseName(const std::string& path) { return path.substr(path.rfind('/') + 1); }

bool isDocument(const std::string& path) {
    const std::string ext = asciiLower(pySuffix(path));
    if (kDocExt.count(ext)) return true;
    std::string stem = baseName(path);
    const auto dot = stem.find('.');
    if (dot != std::string::npos) stem = stem.substr(0, dot);
    return kDocNames.count(stem) > 0;
}

bool validUtf8(std::string_view s) {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        const int n = c < 0x80 ? 0 : (c >> 5) == 6 ? 1 : (c >> 4) == 14 ? 2 : (c >> 3) == 30 ? 3 : -1;
        if (n < 0 || i + static_cast<std::size_t>(n) >= s.size() + (n == 0 ? 1 : 0)) return false;
        for (int k = 1; k <= n; ++k)
            if ((static_cast<unsigned char>(s[i + k]) >> 6) != 2) return false;
        i += static_cast<std::size_t>(n) + 1;
    }
    return true;
}

// Prose without a document extension: UTF-8 text, no NUL, first non-blank line `# ` + text.
bool looksLikeProse(const fs::path& file) {
    const auto text = readText(file);
    if (!text || text->find('\0') != std::string::npos || !validUtf8(*text)) return false;
    for (const auto& line : splitLines(*text)) {
        const std::string t = trim(line);
        if (t.empty()) continue;
        return t.size() > 2 && t.rfind("# ", 0) == 0 && !trim(t.substr(2)).empty();
    }
    return false;
}

bool skippedDir(const std::string& rel, bool top) {
    const std::string name = baseName(rel);
    if (name == ".git" || name.rfind("r6-holdout", 0) == 0) return true;
    if (top && (name == "build" || name == "out")) return true;
    return rel == ".claude/worktrees";
}

std::vector<std::string> walk(const fs::path& root) {
    std::set<std::string> out;
    std::error_code ec;
    fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        const fs::directory_entry& e = *it;
        std::error_code ec2;
        const std::string rel = relPosix(root, e.path());
        if (e.is_directory(ec2)) {
            if (skippedDir(rel, it.depth() == 0)) it.disable_recursion_pending();
            continue;
        }
        if (e.is_regular_file(ec2)) out.insert(rel);
    }
    return {out.begin(), out.end()};
}

// A listed path below a folder the walk never enters.
bool excludedPath(const std::string& rel) {
    const auto seg = segments(rel);
    if (seg.size() > 1 && (seg[0] == "build" || seg[0] == "out")) return true;
    if (seg.size() > 2 && seg[0] == ".claude" && seg[1] == "worktrees") return true;
    for (std::size_t k = 0; k + 1 < seg.size(); ++k)
        if (seg[k] == ".git" || seg[k].rfind("r6-holdout", 0) == 0) return true;
    return false;
}

bool hasFlag(const Context& ctx, std::string_view flag) {
    return std::find(ctx.args.begin(), ctx.args.end(), flag) != ctx.args.end();
}

// The id of a GitHub source link, or nullopt when the link is not one.
std::optional<std::string> sourceCommit(const std::string& target) {
    const std::string prefix = "https://github.com/";
    if (target.rfind(prefix, 0) != 0) return std::nullopt;
    const auto seg = segments(target.substr(prefix.size()));
    if (seg.size() < 4) return std::nullopt;
    if (seg[2] != "blob" && seg[2] != "tree" && seg[2] != "commit") return std::nullopt;
    std::string id = seg[3];
    const auto cut = id.find_first_of("#?");
    if (cut != std::string::npos) id = id.substr(0, cut);
    return id;
}

bool parseCount(const std::string& text, long* out) {
    if (text.empty() || text.size() > 9) return false;
    for (char ch : text)
        if (!std::isdigit(static_cast<unsigned char>(ch))) return false;
    *out = std::strtol(text.c_str(), nullptr, 10);
    return *out > 0;
}

// The limit file: one positive whole number, with comment lines allowed.
bool readMaxFile(const fs::path& file, long* out) {
    const auto text = readText(file);
    if (!text) return false;
    bool found = false;
    for (const auto& line : splitLines(*text)) {
        const std::string t = trim(line);
        if (t.empty() || t[0] == '#') continue;
        if (found || !parseCount(t, out)) return false;
        found = true;
    }
    return found;
}

// A count record: its first comment lines, and each path with its whole line.
struct CountRecord {
    std::string header;
    std::map<std::string, std::string> lines;
};

std::optional<CountRecord> readRecord(const fs::path& file) {
    const auto text = readText(file);
    if (!text) return std::nullopt;
    CountRecord r;
    for (const auto& line : splitLines(*text)) {
        if (trim(line).empty()) continue;
        if (line[0] == '#')
            r.header += line + "\n";
        else
            r.lines[trim(fields(line)[0])] = line;
    }
    return r;
}

bool namesHoldout(const std::string& path) { return asciiLower(path).find("holdout") != std::string::npos; }

int run(const Context& ctx) {
    long maxDocs = 39;
    if (const std::string m = optionValue(ctx, "--max"); !m.empty()) {
        char* endp = nullptr;
        maxDocs = std::strtol(m.c_str(), &endp, 10);
        if (*endp != '\0' || maxDocs < 1) {
            std::cout << "docs-count: --max needs a positive whole number\n";
            return kExitError;
        }
    }
    if (const std::string mf = optionValue(ctx, "--max-file"); !mf.empty()) {
        if (!optionValue(ctx, "--max").empty() || !readMaxFile(pathFromUtf8(mf), &maxDocs)) {
            std::cout << "docs-count: --max-file needs a file with one positive whole number, without --max\n";
            return kExitError;
        }
    }
    std::optional<CountRecord> record, last;
    const std::string lastFile = optionValue(ctx, "--ratchet-record");
    for (const auto& [name, into] : {std::pair{"--record", &record}, std::pair{"--ratchet-record", &last}}) {
        const std::string f = optionValue(ctx, name);
        if (f.empty()) continue;
        *into = readRecord(pathFromUtf8(f));
        if (!*into) {
            std::cout << "docs-count: cannot read the count record of " << name << "\n";
            return kExitError;
        }
    }
    const bool update = hasFlag(ctx, "--update-record");
    if (update && (!last || optionValue(ctx, "--max-file").empty() || !hasFlag(ctx, "--live"))) {
        std::cout << "docs-count: --update-record needs --live, --max-file and --ratchet-record\n";
        return kExitError;
    }
    std::vector<Rule> rules;
    if (const std::string r = optionValue(ctx, "--rules"); !r.empty()) {
        std::string err;
        if (!readRules(pathFromUtf8(r), &rules, &err)) {
            std::cout << "docs-count: " << err << "\n";
            return kExitError;
        }
    }
    std::optional<std::set<std::string>> commits;
    if (const std::string cf = optionValue(ctx, "--commits"); !cf.empty()) {
        const auto text = readText(pathFromUtf8(cf));
        if (!text) {
            std::cout << "docs-count: cannot read the commits file\n";
            return kExitError;
        }
        commits.emplace();
        for (const auto& line : splitLines(*text))
            if (!trim(line).empty()) commits->insert(asciiLower(trim(line)));
    }
    const auto productReaders = optionValues(ctx, "--product-reader");
    const std::string readsArg = optionValue(ctx, "--reads");
    if (!readsArg.empty() && productReaders.empty()) {
        std::cout << "docs-count: --reads needs at least one --product-reader\n";
        return kExitError;
    }

    std::vector<std::string> files = ctx.files ? listFiles(ctx.root, ctx.files) : walk(ctx.root);
    const bool live = hasFlag(ctx, "--live");
    long specDocs = 0;
    const long sealed = static_cast<long>(std::count_if(files.begin(), files.end(), namesHoldout));
    files.erase(std::remove_if(files.begin(), files.end(), excludedPath), files.end());
    if (live) {
        files.erase(std::remove_if(files.begin(), files.end(), namesHoldout), files.end());
        const auto below = [](const std::string& f) { return f.rfind("specs/", 0) == 0; };
        specDocs = static_cast<long>(std::count_if(files.begin(), files.end(),
                                                   [&](const std::string& f) { return below(f) && isDocument(f); }));
        files.erase(std::remove_if(files.begin(), files.end(), below), files.end());
    }

    Reporter rep;
    std::vector<std::string> info;  // printed before the defects; never a defect by itself
    const long lastTotal = last ? static_cast<long>(last->lines.size()) : 0;
    if (last && maxDocs > lastTotal)
        rep.defect("-", 0, "docs-count: the limit " + std::to_string(maxDocs) +
                               " is above the last count record's total " + std::to_string(lastTotal));
    std::vector<std::string> counted, exempt, unknown, specs;
    for (const auto& f : files) {
        if (f.rfind("specs/", 0) == 0) specs.push_back(f);
        const Rule* rule = nullptr;
        for (const auto& r : rules)
            if (ruleMatches(r, f)) {
                rule = &r;
                break;
            }
        if (rule) {
            exempt.push_back(f + " (" + rule->kind + ": " + rule->reason + "; rule " + rule->pattern + ")");
            continue;
        }
        if (isDocument(f)) {
            counted.push_back(f);
        } else if (looksLikeProse(ctx.root / pathFromUtf8(f))) {
            unknown.push_back(f);
        }
    }
    for (const auto& f : counted) info.push_back("COUNTED " + f);
    for (const auto& f : exempt) info.push_back("EXEMPT " + f);
    for (const auto& f : unknown) {
        info.push_back("UNKNOWN " + f + " (prose without a document extension)");
        rep.defect(f, 1, "unknown prose file: give it a document extension or a data rule");
    }
    if (static_cast<long>(counted.size()) > maxDocs)
        rep.defect("-", 0, "docs-count: " + std::to_string(counted.size()) + " documents exceed max " +
                               std::to_string(maxDocs));

    const std::set<std::string> countedSet(counted.begin(), counted.end());
    if (record) {
        for (const auto& f : counted)
            if (!record->lines.count(f)) rep.defect(f, 0, "ONLY-LIVE " + f);
        for (const auto& [f, line] : record->lines)
            if (!countedSet.count(f)) rep.defect(f, 0, "ONLY-RECORD " + f);
    }

    // Links of counted Markdown documents.
    for (const auto& f : counted) {
        if (live) break;
        const std::string ext = asciiLower(pySuffix(f));
        if (ext != ".md" && ext != ".markdown") continue;
        for (const auto& d : brokenLinks(ctx.root, f)) rep.defect(d.file, d.line, d.text);
        const auto text = readText(ctx.root / pathFromUtf8(f));
        if (!text) continue;
        for (const auto& l : markdownLinks(*text)) {
            const auto colon = l.target.find(':');
            const auto slash = l.target.find('/');
            if (colon == std::string::npos || (slash != std::string::npos && slash < colon)) continue;
            if (const auto id = sourceCommit(l.target)) {
                if (!isHex40(*id))
                    rep.defect(f, l.line, "bad commit id " + *id + " in " + l.target);
                else if (commits && !commits->count(asciiLower(*id)))
                    rep.defect(f, l.line, "unknown commit " + *id + " in " + l.target);
                continue;
            }
            info.push_back("EXTERNAL " + f + ":" + std::to_string(l.line) + " " + l.target + " (not checked)");
        }
    }

    if (hasFlag(ctx, "--require-no-specs"))
        for (const auto& s : specs) rep.defect(s, 0, "active spec present (spec absence required)");
    if (const std::string cit = optionValue(ctx, "--citations"); !cit.empty()) {
        const auto text = readText(pathFromUtf8(cit));
        if (!text) {
            std::cout << "docs-count: cannot read the citations file\n";
            return kExitError;
        }
        const std::set<std::string> present(files.begin(), files.end());
        int ln = 0;
        for (const auto& line : splitLines(*text)) {
            ++ln;
            if (trim(line).empty() || line[0] == '#') continue;
            const auto fl = fields(line);
            if (fl.size() != 2) {
                std::cout << "docs-count: citations line " << ln << ": expected <path>\\t<commit>\n";
                return kExitError;
            }
            const std::string path = trim(fl[0]), id = trim(fl[1]);
            if (!isHex40(id)) rep.defect("citations", ln, "citation " + path + " has a malformed commit id " + id);
            else if (commits && !commits->count(asciiLower(id)))
                rep.defect("citations", ln, "citation " + path + " names unknown commit " + id);
            bool still = present.count(path) > 0;
            for (const auto& p : present) still = still || p.rfind(path + "/", 0) == 0;
            if (still) rep.defect("citations", ln, "cited path " + path + " is still present");
        }
    }
    if (!readsArg.empty()) {
        const auto text = readText(pathFromUtf8(readsArg));
        if (!text) {
            std::cout << "docs-count: cannot read the reads file\n";
            return kExitError;
        }
        const std::set<std::string> product(productReaders.begin(), productReaders.end());
        int ln = 0;
        for (const auto& line : splitLines(*text)) {
            ++ln;
            if (ln == 1 || trim(line).empty()) continue;  // header
            const auto fl = fields(line);
            if (fl.size() < 3) {
                std::cout << "docs-count: reads line " << ln << ": expected reader, path, status\n";
                return kExitError;
            }
            if (!product.count(fl[0])) continue;
            if (fl[2] == "not traced")
                rep.defect("reads", ln, "product reader " + fl[0] + " not traced (no evidence is not \"no reads\")");
            else if (countedSet.count(fl[1]))
                rep.defect("reads", ln, "product reader " + fl[0] + " read the document " + fl[1]);
        }
    }

    if (const std::string out = optionValue(ctx, "--out"); !out.empty()) {
        std::string list;
        for (const auto& f : counted) list += f + "\n";
        std::error_code ec;
        fs::create_directories(pathFromUtf8(out), ec);
        if (!writeText(pathFromUtf8(out) / "counted.txt", list)) {
            std::cout << "docs-count: cannot write into the output folder\n";
            return kExitError;
        }
    }
    const long total = static_cast<long>(counted.size());
    if (live) {
        info.push_back("docs-count: " + std::to_string(specDocs) + " more documents below specs/ are not counted");
        info.push_back("docs-count: " + std::to_string(sealed) + " sealed paths were left out (only their number is shown)");
    }
    info.push_back("docs-count: " + std::to_string(total) + " of max " + std::to_string(maxDocs));
    if (live && last && !update && total < lastTotal)
        info.push_back("docs-count: " + std::to_string(lastTotal - total) + " fewer than the last record (" +
                       std::to_string(lastTotal) + "); lower the record and the limit with: cmake -DREPO_CHECK=" +
                       "<path of mg_repo_check> -P cmake/docs_count_record.cmake");
    if (update) {
        if (rep.count() != 0 || total > lastTotal || total == 0) {
            info.push_back("docs-count: the record is not changed: it may only go down, and only when nothing else is wrong");
        } else {
            std::string text = last->header;
            for (const auto& f : counted) {
                const auto known = last->lines.find(f);
                text += (known == last->lines.end() ? f : known->second) + "\n";
            }
            const std::string maxFile = optionValue(ctx, "--max-file");
            const std::string limit = readRecord(pathFromUtf8(maxFile))->header + std::to_string(total) + "\n";
            if (!writeText(pathFromUtf8(lastFile), text) ||
                !writeText(pathFromUtf8(maxFile), limit)) {
                std::cout << "docs-count: cannot write the record or the limit\n";
                return kExitError;
            }
            info.push_back("docs-count: record and limit are now " + std::to_string(total));
        }
    }
    for (const auto& l : info) std::cout << l << "\n";
    return rep.finish();
}

// ---- self-test on planted roots ----

Outcome runOn(const TempTree& t, std::vector<std::string> args) {
    Context k;
    k.root = t.root();
    k.args = std::move(args);
    return runCaptured(&run, k);
}

void plantDocs(const TempTree& t, int docsTree, int root, int other) {
    for (int i = 0; i < docsTree; ++i) t.write("docs/d" + std::to_string(i) + ".md", "# Doc\n");
    for (int i = 0; i < root; ++i) t.write("r" + std::to_string(i) + ".md", "# Root\n");
    for (int i = 0; i < other; ++i) t.write("src/notes" + std::to_string(i) + ".txt", "notes\n");
}

std::set<std::string> treeListing(const fs::path& root) {
    std::set<std::string> out;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec))
        out.insert(relPosix(root, it->path()));
    return out;
}

void selfTest(Cases& c, const Context&) {
    const std::string sha = "0123456789abcdef0123456789abcdef01234567";
    {  // AC01 count boundary and union over docs tree, root and other folders
        TempTree t("docs_count_39");
        plantDocs(t, 20, 10, 9);
        t.write("src/main.cpp", "int main() {}\n");
        const Outcome ok = runOn(t, {});
        c.expect("count-39-passes", ok.exit == kExitOk && ok.contains("docs-count: 39 of max 39") &&
                                        ok.contains("COUNTED docs/d0.md") && ok.contains("COUNTED r0.md") &&
                                        ok.contains("COUNTED src/notes0.txt") && !ok.contains("main.cpp"));
        t.write("LICENSE", "MIT\n");
        const Outcome bad = runOn(t, {});
        c.expect("count-40-fails", bad.exit == kExitDefects && bad.contains("40 documents exceed max 39") &&
                                       bad.contains("COUNTED LICENSE"));
    }
    for (const auto& [d, r] : std::vector<std::pair<int, int>>{{39, 1}, {20, 20}, {0, 40}}) {
        TempTree t("docs_count_split");
        plantDocs(t, d, r, 0);
        const Outcome o = runOn(t, {});
        c.expect("no-loophole-" + std::to_string(d) + "-" + std::to_string(r),
                 o.exit == kExitDefects && o.contains("40 documents exceed max 39"));
    }
    {
        TempTree t("docs_count_empty");
        const Outcome o = runOn(t, {});
        const Outcome m0 = runOn(t, {"--max", "0"});
        const Outcome mx = runOn(t, {"--max", "x"});
        c.expect("empty-tree-and-max", o.exit == kExitOk && o.contains("docs-count: 0 of max 39") &&
                                           m0.exit == kExitError && mx.exit == kExitError);
    }
    {  // AC02 moved prose
        TempTree t("docs_count_moved");
        t.write("tests/fixtures/guide.md", "# Guide\n");
        t.write("tests/resources/generated/catalog/unread.md", "<!-- Generated by a planted tool; do not edit. -->\n# Catalog\n");
        t.write("data/notes.dat", "\n# How to use the studio\nprose\n");
        t.write("data/table.dat", "a,b\n1,2\n");
        const Outcome o = runOn(t, {});
        c.expect("moved-guide-counted", o.contains("COUNTED tests/fixtures/guide.md"));
        // MG-1112 (F43-A): an unread generated page moved out of docs/ into a data folder is still a document.
        c.expect("moved-generated-page-counted", o.contains("COUNTED tests/resources/generated/catalog/unread.md"));
        c.expect("disguised-prose-unknown", o.exit == kExitDefects && o.contains("UNKNOWN data/notes.dat") &&
                                                !o.contains("data/table.dat"));
        t.write("rules.tsv", "data/notes.dat\tdata\tplanted data file read by a test\n");
        const Outcome r = runOn(t, {"--rules", utf8(t.root() / "rules.tsv")});
        c.expect("data-rule-exempts-exact-path", r.exit == kExitOk && r.contains("EXEMPT data/notes.dat (data:"));
        t.write("rules2.tsv", "data/**\tdata\tall data\n");
        c.expect("no-folder-exemption", runOn(t, {"--rules", utf8(t.root() / "rules2.tsv")}).exit == kExitError);
    }
    {  // AC03 config exception
        TempTree t("docs_count_config");
        t.write(".specify/templates/spec-template.md", "# Spec template\n");
        t.write(".claude/skills/x/SKILL.md", "# Skill\n");
        t.write(".claude/guide.md", "# Guide\n");
        t.write(".claude/worktrees/slot-1/README.md", "# never read\n");
        TempTree in("docs_count_config_inputs");  // inputs outside the planted root
        in.write("rules.tsv", "# approved tool configuration\n.specify/templates/*.md\ttool-config\tSpec Kit template\n"
                             ".claude/skills/**\ttool-config\tClaude skill definitions\n");
        const Outcome o = runOn(t, {"--rules", utf8(in.root() / "rules.tsv")});
        c.expect("tool-config-exempt",
                 o.contains("EXEMPT .specify/templates/spec-template.md (tool-config: Spec Kit template") &&
                     o.contains("EXEMPT .claude/skills/x/SKILL.md"));
        c.expect("disguised-guide-counted", o.contains("COUNTED .claude/guide.md") && o.exit == kExitOk &&
                                                o.contains("docs-count: 1 of max 39"));
        c.expect("worktrees-never-read", !o.contains("worktrees"));
        for (const char* bad : {"x.md\ttool-config\t\n", "x.md\tother\treason\n", "**\tdata\tr\n", "*\tdata\tr\n",
                                "docs/**\tdata\tr\n", "**/*\tdata\tr\n", "x.md\tdata\n"}) {
            in.write("bad.tsv", bad);
            c.expect(std::string("bad-rule-refused ") + bad,
                     runOn(t, {"--rules", utf8(in.root() / "bad.tsv")}).exit == kExitError);
        }
    }
    {  // AC04 links offline
        TempTree t("docs_count_links");
        t.write("docs/target.md", "# Present Heading\n");
        t.write("docs/guide.md", "# Guide\n[a](target.md#missing-heading)\n[b](gone.md)\n"
                                 "[c](https://github.com/o/r/blob/abc123/x.md)\n"
                                 "[d](https://github.com/o/r/blob/" + std::string(40, 'f') + "/x.md)\n"
                                 "[e](https://github.com/o/r/commit/" + sha + ")\n"
                                 "[f](target.md#present-heading)\n[g](https://example.org/page)\n");
        t.write("commits.txt", sha + "\n");
        const Outcome o = runOn(t, {"--commits", utf8(t.root() / "commits.txt")});
        c.expect("missing-anchor", o.contains("docs/guide.md:2 broken link target.md#missing-heading (no such anchor)"));
        c.expect("missing-file", o.contains("docs/guide.md:3 broken link gone.md (no such file)"));
        c.expect("bad-commit", o.contains("docs/guide.md:4 bad commit id abc123"));
        c.expect("unknown-commit", o.contains("docs/guide.md:5 unknown commit " + std::string(40, 'f')));
        c.expect("known-commit-and-anchor-pass", !o.contains(":6 ") && !o.contains(":7 "));
        c.expect("external-not-checked", o.contains("EXTERNAL docs/guide.md:8 https://example.org/page (not checked)") &&
                                             o.exit == kExitDefects);
        c.expect("missing-commits-file", runOn(t, {"--commits", utf8(t.root() / "none.txt")}).exit == kExitError);
    }
    {  // AC05 spec absence and citations
        TempTree t("docs_count_specs");
        t.write("specs/001-x/spec.md", "# Spec\n");
        const Outcome present = runOn(t, {"--require-no-specs"});
        c.expect("active-spec-fails", present.exit == kExitDefects && present.contains("specs/001-x/spec.md:0 active spec"));
        t.write("cit.tsv", "specs/001-x\t" + sha + "\n");
        c.expect("cited-path-present-fails",
                 runOn(t, {"--citations", utf8(t.root() / "cit.tsv")}).contains("cited path specs/001-x is still present"));
        t.remove("specs/001-x/spec.md");
        const Outcome clean = runOn(t, {"--require-no-specs", "--citations", utf8(t.root() / "cit.tsv")});
        c.expect("clean-citation-passes", clean.exit == kExitOk);
        t.write("cit2.tsv", "specs/002-y\tdeadbeef\n");
        c.expect("malformed-citation-fails",
                 runOn(t, {"--citations", utf8(t.root() / "cit2.tsv")}).contains("malformed commit id deadbeef"));
        // MG-1099 (from MG-1053 US5): with the list of reachable commits, a citation of any other commit fails.
        t.write("commits.txt", sha + "\n");
        t.write("cit4.tsv", "specs/001-x\t" + sha + "\nspecs/003-z\t" + std::string(40, 'f') + "\n");
        const Outcome gone = runOn(t, {"--citations", utf8(t.root() / "cit4.tsv"), "--commits", utf8(t.root() / "commits.txt")});
        c.expect("unreachable-citation-fails",
                 gone.exit == kExitDefects &&
                     gone.contains("citations:2 citation specs/003-z names unknown commit " + std::string(40, 'f')) &&
                     !gone.contains("citations:1 "));
        c.expect("reachable-citation-passes", runOn(t, {"--citations", utf8(t.root() / "cit.tsv"), "--commits",
                                                        utf8(t.root() / "commits.txt")}).exit == kExitOk);
        t.write("cit3.tsv", "only-one-field\n");
        c.expect("citation-input-errors", runOn(t, {"--citations", utf8(t.root() / "cit3.tsv")}).exit == kExitError &&
                                              runOn(t, {"--citations", utf8(t.root() / "none.tsv")}).exit == kExitError);
    }
    {  // AC06 native independence
        TempTree t("docs_count_reads");
        t.write("docs/guide.md", "# Guide\n");
        t.write("reads.tsv", "reader\tpath\tstatus\tdynamic_only\nmidigenesis_studio\tdocs/guide.md\tok\tno\n"
                             "mg_ledger\tdocs/guide.md\tok\tno\n");
        t.write("clean.tsv", "reader\tpath\tstatus\tdynamic_only\nmg_ledger\tdocs/guide.md\tok\tno\n"
                             "midigenesis_studio\tdocs/other.md\tattempted\tyes\n");
        t.write("untraced.tsv", "reader\tpath\tstatus\tdynamic_only\nmidigenesis_studio\t-\tnot traced\t-\n");
        const std::vector<std::string> pr = {"--product-reader", "midigenesis_studio"};
        auto with = [&](const char* f) {
            std::vector<std::string> a = {"--reads", utf8(t.root() / f)};
            a.insert(a.end(), pr.begin(), pr.end());
            return runOn(t, a);
        };
        const Outcome bad = with("reads.tsv");
        c.expect("product-read-fails", bad.exit == kExitDefects &&
                                           bad.contains("product reader midigenesis_studio read the document docs/guide.md") &&
                                           !bad.contains("mg_ledger read"));
        c.expect("clean-reads-pass", with("clean.tsv").exit == kExitOk);
        c.expect("not-traced-fails", with("untraced.tsv").contains("not traced"));
        c.expect("reads-without-reader", runOn(t, {"--reads", utf8(t.root() / "reads.tsv")}).exit == kExitError);
        const auto before = treeListing(t.root());
        const fs::path out = t.root() / "o";
        const Outcome o = runOn(t, {"--out", utf8(out)});
        auto after = treeListing(t.root());
        after.erase("o");
        after.erase("o/counted.txt");
        c.expect("writes-only-output", o.exit == kExitOk && after == before &&
                                           readText(out / "counted.txt").value_or("") == "docs/guide.md\n");
        const Outcome again = runOn(t, {});
        c.expect("deterministic", again.lines == runOn(t, {}).lines);
    }
    {  // MG-1126: the options of the live count
        TempTree t("docs_count_live");
        plantDocs(t, 20, 19, 0);
        t.write("specs/001-x/spec.md", "# Spec\n[gone](gone.md)\n");
        t.write("docs/d0.md", "# Doc\n[gone](gone.md)\n");
        t.write("tests/fixtures/holdout/brief.md", "# Sealed\n");
        TempTree in("docs_count_live_inputs");
        in.write("max.txt", "# the limit\n39\n");
        in.write("rules.tsv", "tests/fixtures/data/*.md\tdata\tread by a planted test\n");
        const std::string maxFile = utf8(in.root() / "max.txt"), rulesFile = utf8(in.root() / "rules.tsv");
        auto liveRun = [&](std::vector<std::string> more) {
            std::vector<std::string> a = {"--live", "--max-file", maxFile, "--rules", rulesFile};
            a.insert(a.end(), more.begin(), more.end());
            return runOn(t, a);
        };
        std::string record = "# path\n";
        for (int i = 0; i < 20; ++i) record += "docs/d" + std::to_string(i) + ".md\tengineering\n";
        for (int i = 0; i < 19; ++i) record += "r" + std::to_string(i) + ".md\tengineering\n";
        in.write("record.tsv", record);
        const std::string recordFile = utf8(in.root() / "record.tsv");
        const Outcome ok = liveRun({"--ratchet-record", recordFile});
        c.expect("live-39-passes", ok.exit == kExitOk && ok.contains("docs-count: 39 of max 39") &&
                                       ok.contains("1 more documents below specs/ are not counted") &&
                                       !ok.contains("broken link"));
        c.expect("live-never-names-sealed-paths",
                 !ok.contains("holdout") && ok.contains("1 sealed paths were left out") && !ok.contains("fewer than"));
        in.write("short.tsv", "# path\nr0.md\tengineering\n");
        c.expect("limit-above-the-last-record-fails",
                 liveRun({"--ratchet-record", utf8(in.root() / "short.tsv")}).exit == kExitDefects);
        c.expect("max-and-max-file-together", liveRun({"--max", "39"}).exit == kExitError);
        for (const char* bad : {"", "# only a comment\n", "0\n", "39\n40\n", "39 files\n"}) {
            in.write("bad.txt", bad);
            c.expect(std::string("bad-max-file ") + bad,
                     runOn(t, {"--max-file", utf8(in.root() / "bad.txt")}).exit == kExitError);
        }
        c.expect("record-agrees", liveRun({"--record", recordFile}).exit == kExitOk);
        t.write("new.md", "# New\n");
        t.remove("docs/d19.md");
        const Outcome diff = liveRun({"--record", recordFile});
        c.expect("record-differs", diff.exit == kExitDefects && diff.contains("ONLY-LIVE new.md") &&
                                       diff.contains("ONLY-RECORD docs/d19.md"));
        c.expect("record-missing", liveRun({"--record", utf8(in.root() / "none.tsv")}).exit == kExitError);
        t.write("docs/d19.md", "# Doc\n");
        c.expect("live-40th-at-the-root-fails", liveRun({}).exit == kExitDefects);
        t.remove("new.md");
        t.write("docs/new.md", "# New\n");
        c.expect("live-40th-in-docs-fails", liveRun({}).exit == kExitDefects);
        t.remove("docs/new.md");
        t.write("tests/fixtures/guide.md", "# Guide\n");
        c.expect("live-guide-in-a-fixture-folder-fails", liveRun({}).contains("COUNTED tests/fixtures/guide.md") &&
                                                             liveRun({}).exit == kExitDefects);
        t.remove("tests/fixtures/guide.md");
        t.write("tests/fixtures/data/input.md", "# Input\n");
        c.expect("live-data-rule-passes", liveRun({}).exit == kExitOk);
        t.write("docs/guide.json", "# Guide\n");
        const Outcome disguised = liveRun({});
        c.expect("live-renamed-guide-is-unknown", disguised.exit == kExitDefects &&
                                                      disguised.contains("UNKNOWN docs/guide.json"));

        // the record and the limit go down together, and never up
        const std::vector<std::string> down = {"--ratchet-record", recordFile, "--update-record"};
        c.expect("update-refuses-while-a-path-is-unknown",
                 liveRun(down).exit == kExitDefects && readText(in.root() / "record.tsv").value_or("") == record);
        t.remove("docs/guide.json");
        t.remove("r18.md");
        const Outcome fewer = liveRun({"--ratchet-record", recordFile});
        c.expect("fewer-than-the-record-names-the-command",
                 fewer.exit == kExitOk && fewer.contains("1 fewer than the last record (39)") &&
                     fewer.contains("cmake/docs_count_record.cmake"));
        const Outcome lowered = liveRun(down);
        const std::string after = readText(in.root() / "record.tsv").value_or("");
        c.expect("update-lowers-record-and-limit",
                 lowered.exit == kExitOk && lowered.contains("record and limit are now 38") &&
                     after.find("# path\n") == 0 && after.find("r17.md\tengineering\n") != std::string::npos &&
                     after.find("r18.md") == std::string::npos &&
                     readText(in.root() / "max.txt").value_or("").find("\n38\n") != std::string::npos);
        t.write("r18.md", "# Doc\n");
        c.expect("update-never-goes-up", liveRun(down).exit == kExitDefects &&
                                             readText(in.root() / "record.tsv").value_or("") == after);
        c.expect("update-needs-a-record", liveRun({"--update-record"}).exit == kExitError);
    }
    {  // holdout and build trees are never read
        TempTree t("docs_count_skip");
        t.write("out/r6-holdout/a.md", "# x\n");
        t.write("build/b.md", "# x\n");
        t.write("x/r6-holdout-backup/c.md", "# x\n");
        t.write("x/keep.md", "# x\n");
        const Outcome o = runOn(t, {});
        c.expect("skips-holdout-build-out", o.contains("docs-count: 1 of max 39") && !o.contains("holdout"));
    }
}

}  // namespace

MG_REPO_CHECK(docs_count, "docs-count",
              "MG-1053: documentation count against a limit, offline links, spec absence and product reads", run,
              selfTest);

}  // namespace mg::repo_check
