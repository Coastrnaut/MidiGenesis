// round3-guides (CTest docs.round3_guide_mg572/573/574, docs.round4_guide_mg604, docs.round3_guides_negative): checks
// the user guides (workspace format, quickstart, professional guide) and the AI-first quickstart against their rules,
// with fixed defect lines, summary and exit codes; the planted negative cases are the self-test. Provenance: MG-850.
//   mg_repo_check round3-guides --feature MG-572|MG-573|MG-574|MG-604 [--root DIR]
//                               [--ctest-json FILE | --tests-file FILE]
//   mg_repo_check round3-guides --self-test | --plant DIR
// The registered CTest names come from `ctest --show-only=json-v1`, written to a file by the CMake driver
// tests/repo_check/r6-274/guides_driver.cmake (the program starts no process); `--tests-file` (one name per line) is
// the self-test's list; without either the CMake files and test sources are scanned (labelled `static`).
// Output: `<CLASS> <file>:<line> <detail>` per defect, then `round3 guide MG-XXX: OK (...)` or
// `round3 guide MG-XXX: N defects (...)`. Exit 0 clean, 1 defects, 2 usage error (unknown feature, missing guide,
// unreadable test list).
// RP-186 (owner 2026-12-05) and owner decision 97 (phase 2 wave 1): the full copies of the workspace format guide, the
// quickstart and the professional guide are folded into kept pages, each under one "## Reference: ..." heading
// (folded_doc.h). The workspace format rules read that part of docs/architecture/README.md (Guide::part). The public
// quickstart and professional guide no longer cite tests per workflow, so the per-workflow test citations (TRACE) and
// the offline section's test citation (FLOW) are read from their folded full copies (Guide::citePart), while every
// other rule (menus, keys, cited tests, screenshots, links, the 11 flow steps, the offline section itself, consent,
// obsolete paths) still reads the public page's own text (before its first "## Reference: " part). Planted copies
// are written back into their place in the kept page (folded::splice).
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "checks/folded_doc.h"
#include "checks/note_text.h"

namespace mg::repo_check {
namespace {

using notetext::contains;
using notetext::endsWith;
using notetext::startsWith;

struct Guide {
    std::string feature, rel;
    std::vector<std::string> sections;
    std::string citeRel;   // page carrying the per-workflow test citations (empty: rel itself)
    std::string part;      // the folded part of rel that is checked (empty: the page's own text)
    std::string citePart;  // the folded part of citeRel that carries the citations
};

const std::vector<Guide>& guides() {
    static const std::vector<Guide> g = {
        {"MG-572", "docs/architecture/README.md", {"schema", "menus", "keys", "tests", "links"}, "",
         "## Reference: Song workspace format", ""},
        {"MG-573", "docs/guides/quickstart.md", {"menus", "keys", "tests", "shots", "links"}, "", "", ""},
        {"MG-574", "docs/guides/professional.md", {"menus", "keys", "tests", "trace", "links"},
         "docs/guides/professional.md", "", "## Reference: Professional guide"},
        {"MG-604", "docs/guides/quickstart.md", {"menus", "keys", "tests", "trace", "shots", "links", "flow", "obsolete"},
         "docs/guides/quickstart.md", "", "## Reference: Quickstart: your first song with AI"},
    };
    return g;
}

// The checked page of a guide file: its own text, or the folded part named by `part`; nullopt when that heading is
// missing (a named defect, never the whole kept page; planted roots are written in the kept form).
std::optional<std::string> pageOf(const std::string& full, const std::string& part) {
    return folded::foldedPart(full, part, folded::Form::Kept);
}
const Guide* findGuide(const std::string& f) {
    for (const auto& g : guides())
        if (g.feature == f) return &g;
    return nullptr;
}

const char* kCatalogue = "resources/ux/ia-catalogue.json";
const std::vector<std::string> kFlowSteps = {"open", "compose with ai", "accept", "connect", "brief", "plan",
                                             "generate", "approve", "edit", "review", "export"};
const std::vector<std::pair<std::string, std::string>> kObsoletePaths = {
    {"View > Composer workbench",
     "Round 3 first-run step; proposals are reviewed in the AI composer Approvals tab (MG-592)"}};
const char* kSchemaDir = "src/workspace/schema";
const char* kKeyboard = "tools/repo_check/data/ux/keyboard.md";
const char* kInventory = "tools/repo_check/data/ux/inventory.json";
// Owner 2026-12-05: .autonomy/evidence/ is local only (not in git); guide images, when a guide has any, are tracked under docs/guides/images/.
const std::vector<std::string> kShotDirs = {"docs/guides/images/", ".autonomy/evidence/MG-302/",
                                           "tools/repo_check/data/ux/screenshots/"};
const std::vector<std::string> kFileSuffixes = {".sqlite", ".lock", ".json", ".md",   ".sql", ".mid",  ".midi",
                                                ".mgproj", ".mgarchive", ".mgl", ".cpp", ".h",   ".py",   ".png",
                                                ".txt",    ".log",  ".exe",  ".mgj"};
const std::vector<std::string> kInputs = {"src/workspace/schema", "tools/repo_check/data/ux/keyboard.md",
                                          "tools/repo_check/data/ux/inventory.json",
                                          "resources/ux/ia-catalogue.json"};

const std::regex& fenceRe() {
    static const std::regex re(R"(^\s*(`{3,}|~{3,})(.*)$)");
    return re;
}
const std::regex& codespanRe() {
    static const std::regex re("`([^`\\n]+)`");
    return re;
}
const std::regex& boldRe() {
    static const std::regex re(R"(\*\*([^*\n]+?)\*\*)");
    return re;
}
const std::regex& kbdRe() {
    static const std::regex re("<kbd>([^<]+)</kbd>");
    return re;
}
const std::regex& linkRe() {
    static const std::regex re(R"re(!?\[(?:[^\]\[]|\[[^\]]*\])*\]\(\s*<?([^)\s>]+)>?(?:\s+"[^"]*")?\s*\))re");
    return re;
}
const std::regex& imgRe() {
    static const std::regex re(R"(!\[[^\]]*\]\(\s*<?([^)\s>]+)>?)");
    return re;
}
const std::regex& testRe() {
    static const std::regex re(R"((test_[a-z0-9_]+|[a-z][a-z0-9]*\.[a-z0-9_.]+))");
    return re;
}
const std::regex& schemeRe() {
    static const std::regex re(R"(^[a-z][a-z0-9+.-]*:)");
    return re;
}

std::string subAll(const std::regex& re, const std::string& s) { return std::regex_replace(s, re, ""); }

bool endsWithAny(const std::string& s, const std::vector<std::string>& suffixes) {
    for (const auto& x : suffixes)
        if (endsWith(s, x)) return true;
    return false;
}

std::string norm(const std::string& path) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    for (std::size_t k = 0; k <= path.size(); ++k)
        if (k == path.size() || path[k] == '>') {
            std::string p = py::strip(std::string_view(path).substr(start, k - start));
            p = notetext::rstripChars(p, ".");
            while (endsWith(p, "\xE2\x80\xA6")) p.resize(p.size() - 3);
            parts.push_back(py::strip(p));
            start = k + 1;
        }
    return notetext::join(parts, " > ");
}

std::vector<std::string> splitOn(const std::string& s, const std::string& sep) {
    std::vector<std::string> out;
    std::size_t start = 0, pos;
    while ((pos = s.find(sep, start)) != std::string::npos) {
        out.push_back(s.substr(start, pos - start));
        start = pos + sep.size();
    }
    out.push_back(s.substr(start));
    return out;
}

bool isAsciiAlpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool isAsciiAlnum(char c) { return isAsciiAlpha(c) || (c >= '0' && c <= '9'); }

// The menu top-level matcher of check_menus: (?<![A-Za-z])(<tops, longest first>) >
struct TopMatcher {
    std::vector<std::string> tops;  // longest first
    explicit TopMatcher(const std::set<std::string>& t) : tops(t.begin(), t.end()) {
        std::stable_sort(tops.begin(), tops.end(), [](const auto& a, const auto& b) { return a.size() > b.size(); });
    }
    // Match length at pos (0 when none), ignoring the lookbehind.
    std::size_t at(const std::string& s, std::size_t pos) const {
        for (const auto& t : tops)
            if (s.compare(pos, t.size(), t) == 0 && s.compare(pos + t.size(), 3, " > ") == 0) return t.size() + 3;
        return 0;
    }
    bool matchStart(const std::string& s) const { return at(s, 0) > 0; }
    std::vector<std::size_t> finditer(const std::string& s) const {
        std::vector<std::size_t> starts;
        std::size_t pos = 0;
        while (pos < s.size()) {
            if (pos > 0 && isAsciiAlpha(s[pos - 1])) {
                ++pos;
                continue;
            }
            const std::size_t len = at(s, pos);
            if (len) {
                starts.push_back(pos);
                pos += len;
            } else {
                ++pos;
            }
        }
        return starts;
    }
};

bool keyDocumented(const std::string& key, const std::string& text) {
    if (key.empty()) return true;
    auto bad = [](char c) { return isAsciiAlnum(c) || c == '+'; };
    for (std::size_t pos = text.find(key); pos != std::string::npos; pos = text.find(key, pos + 1)) {
        if (pos > 0 && bad(text[pos - 1])) continue;
        const std::size_t end = pos + key.size();
        if (end < text.size() && bad(text[end])) continue;
        return true;
    }
    return false;
}

std::string slug(const std::string& heading) {
    std::string s = py::lowerAscii(py::strip(heading));
    std::string out;
    for (char c : s) {
        if (c == '`' || c == '*' || c == '_') continue;
        const bool keep = isAsciiAlnum(c) || c == '-' || c == ' ' || static_cast<unsigned char>(c) >= 0x80;
        if (keep) out += (c == ' ' ? '-' : c);
    }
    return out;
}

std::set<std::string> anchors(const fs::path& path) {
    static const std::regex head(R"(^#{1,6}\s+(.*?)\s*#*\s*$)");
    std::set<std::string> out;
    std::map<std::string, int> seen;
    const std::string text = py::readText(path).value_or(std::string());
    for (const auto& line : notetext::splitNl(text)) {
        std::smatch m;
        if (!std::regex_match(line, m, head)) continue;
        const std::string s = slug(m[1].str());
        const int k = seen.count(s) ? seen[s] : 0;
        out.insert(k == 0 ? s : s + "-" + std::to_string(k));
        seen[s] = k + 1;
    }
    return out;
}

fs::path resolved(const fs::path& p) {
    std::error_code ec;
    auto r = fs::weakly_canonical(p, ec);
    return ec ? p.lexically_normal() : r;
}

std::string fileName(const fs::path& p) {
    const auto u = p.filename().u8string();
    return std::string(u.begin(), u.end());
}

struct Stats {
    int migrations = 0, menus = 0, keys = 0, tests = 0, workflows = 0, shots = 0, pending = 0, links = 0, steps = 0;
};

class GuideChecker {
public:
    GuideChecker(fs::path root, const Guide& g, std::set<std::string> registered, std::string source)
        : root_(std::move(root)), g_(g), registered_(std::move(registered)), source_(std::move(source)) {
        const auto page = pageOf(py::readText(notetext::joinPath(root_, g_.rel)).value_or(std::string()), g_.part);
        if (!page) missing_.push_back(folded::missingPart(g_.rel, g_.part));
        text_ = page.value_or(std::string());
        prose_ = proseLines(notetext::splitNl(text_));
        citeRel_ = g_.citeRel.empty() ? g_.rel : g_.citeRel;
        if (!g_.citeRel.empty()) {
            const auto cite =
                pageOf(py::readText(notetext::joinPath(root_, g_.citeRel)).value_or(std::string()), g_.citePart);
            if (!cite) missing_.push_back(folded::missingPart(g_.citeRel, g_.citePart));
            citeProse_ = proseLines(notetext::splitNl(cite.value_or(std::string())));
        } else {
            citeProse_ = prose_;
        }
        for (const auto& t : registered_) {
            const auto dot = t.find('.');
            if (dot != std::string::npos) prefixes_.insert(t.substr(0, dot));
        }
    }
    const std::vector<std::string>& run() {
        for (const auto& m : missing_) defects_.push_back(m);
        const bool keys = std::find(g_.sections.begin(), g_.sections.end(), "keys") != g_.sections.end();
        for (const auto& s : g_.sections) {
            if (s == "menus") checkMenus(keys);
            else if (s == "schema") checkSchema();
            else if (s == "tests") checkTests();
            else if (s == "trace") checkTrace();
            else if (s == "shots") checkShots();
            else if (s == "links") checkLinks();
            else if (s == "flow") checkFlow();
            else if (s == "obsolete") checkObsolete();
        }
        return defects_;
    }
    const Stats& stats() const { return st_; }

private:
    fs::path root_;
    const Guide& g_;
    std::set<std::string> registered_, prefixes_;
    std::string source_, text_, citeRel_;
    std::vector<std::pair<int, std::string>> prose_, citeProse_;  // citeProse_: lines of citeRel_ (TRACE, offline cite)
    std::vector<std::string> defects_, missing_;
    Stats st_;

    void defect(const std::string& cls, long long line, const std::string& detail, const std::string& rel = {}) {
        defects_.push_back(cls + " " + (rel.empty() ? g_.rel : rel) + ":" + std::to_string(line) + " " + detail);
    }

    static std::vector<std::pair<int, std::string>> proseLines(const std::vector<std::string>& lines) {
        std::vector<std::pair<int, std::string>> prose;
        std::optional<std::string> fence;
        for (std::size_t i = 0; i < lines.size(); ++i) {
            const std::string& line = lines[i];
            std::smatch m;
            if (std::regex_match(line, m, fenceRe())) {
                const std::string mark = m[1].str();
                if (!fence) {
                    fence = std::string(mark.size(), mark[0]);
                    continue;
                }
                if (startsWith(mark, *fence) && py::strip(m[2].str()).empty()) {
                    fence.reset();
                    continue;
                }
            }
            if (!fence) prose.emplace_back(static_cast<int>(i + 1), line);
        }
        return prose;
    }

    // ---------- schema ----------
    struct Migration {
        std::string num, file;
        std::set<std::string> tables;
        std::optional<long long> uv;
    };
    std::vector<Migration> migrations() {
        static const std::regex name(R"([0-9]{4}_.*\.sql)");
        static const std::regex create(R"(CREATE\s+TABLE\s+(?:IF\s+NOT\s+EXISTS\s+)?([A-Za-z_][A-Za-z0-9_]*))",
                                       std::regex::icase);
        static const std::regex alter(
            R"(ALTER\s+TABLE\s+([A-Za-z_][A-Za-z0-9_]*)\s+ADD\s+COLUMN\s+([A-Za-z_][A-Za-z0-9_]*))", std::regex::icase);
        static const std::regex uvRe(R"(PRAGMA\s+user_version\s*=\s*(\d+))", std::regex::icase);
        std::vector<std::string> files;
        std::error_code ec;
        for (fs::directory_iterator it(notetext::joinPath(root_, kSchemaDir), ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = fileName(it->path());
            if (notetext::fullmatch(name, n)) files.push_back(n);
        }
        std::sort(files.begin(), files.end(),
                  [](const std::string& a, const std::string& b) { return py::lowerAscii(a) < py::lowerAscii(b); });
        std::vector<Migration> out;
        for (const auto& f : files) {
            const std::string sql = py::readText(notetext::joinPath(root_, std::string(kSchemaDir) + "/" + f)).value_or("");
            std::vector<std::string> bodyLines;
            for (const auto& ln : notetext::splitNl(sql)) bodyLines.push_back(ln.substr(0, ln.find("--")));
            const std::string body = notetext::join(bodyLines, "\n");
            Migration m{f.substr(0, 4), f, {}, std::nullopt};
            for (const auto& t : notetext::findall(create, body)) m.tables.insert(t);
            const std::string bs(body);
            for (std::sregex_iterator it(bs.begin(), bs.end(), alter), end; it != end; ++it)
                m.tables.insert((*it)[1].str() + "." + (*it)[2].str());
            std::smatch u;
            if (std::regex_search(bs, u, uvRe)) m.uv = std::stoll(u[1].str());
            bool replaced = false;
            for (auto& x : out)
                if (x.num == m.num) {
                    x = m;
                    replaced = true;
                }
            if (!replaced) out.push_back(m);
        }
        return out;
    }

    void checkSchema() {
        static const std::regex rowRe(R"(^\|\s*(\d{4})\s*\|\s*`([^`]+\.sql)`\s*\|([^|]*)\|)");
        static const std::regex versionRe(R"(current schema version is \*\*(\d+)\*\*)");
        const auto mig = migrations();
        if (mig.empty()) {
            defect("SCHEMA", 0, std::string("no migrations found in ") + kSchemaDir);
            return;
        }
        for (const auto& m : mig) {
            const long long num = std::stoll(m.num);
            if (!m.uv || *m.uv != num)
                defect("SCHEMA", 0,
                       m.file + " sets user_version " + (m.uv ? std::to_string(*m.uv) : std::string("None")) +
                           ", file number " + std::to_string(num),
                       std::string(kSchemaDir) + "/" + m.file);
        }
        struct DocRow {
            std::string num;
            int line;
            std::string file;
            std::set<std::string> tables;
        };
        std::vector<DocRow> rows;
        auto findRow = [&](const std::string& num) -> DocRow* {
            for (auto& r : rows)
                if (r.num == num) return &r;
            return nullptr;
        };
        for (const auto& [n, line] : prose_) {
            std::smatch r;
            if (!std::regex_search(line, r, rowRe, std::regex_constants::match_continuous)) continue;
            const std::string num = r[1].str();
            if (findRow(num)) {
                defect("SCHEMA", n, "migration " + num + " listed twice");
                continue;
            }
            std::set<std::string> tables;
            for (const auto& s : notetext::findall(codespanRe(), r[3].str())) tables.insert(py::strip(s));
            rows.push_back({num, n, r[2].str(), tables});
        }
        for (const auto& m : mig) {
            const DocRow* r = findRow(m.num);
            if (!r) {
                defect("SCHEMA", 0, "migration " + m.num + " (" + m.file + ") is not listed in the schema table");
                continue;
            }
            ++st_.migrations;
            if (r->file != m.file) defect("SCHEMA", r->line, "migration " + m.num + " is " + m.file + ", guide says " + r->file);
            for (const auto& t : m.tables)
                if (!r->tables.count(t)) defect("SCHEMA", r->line, "migration " + m.num + " creates " + t + ", not listed");
            for (const auto& t : r->tables)
                if (!m.tables.count(t)) defect("SCHEMA", r->line, "migration " + m.num + " does not create " + t);
        }
        for (const auto& r : rows) {
            bool exists = false;
            for (const auto& m : mig) exists = exists || m.num == r.num;
            if (!exists) defect("SCHEMA", r.line, "migration " + r.num + " (" + r.file + ") does not exist");
        }
        long long newest = 0;
        for (const auto& m : mig) newest = std::max(newest, std::stoll(m.num));
        std::smatch v;
        if (!std::regex_search(text_, v, versionRe)) {
            defect("SCHEMA", 0, "missing the sentence 'current schema version is **N**'");
        } else if (std::stoll(v[1].str()) != newest) {
            const auto pos = static_cast<std::size_t>(v.position(0));
            const long long line = std::count(text_.begin(), text_.begin() + static_cast<std::ptrdiff_t>(pos), '\n') + 1;
            defect("SCHEMA", line, "current schema version is " + std::to_string(newest) + ", guide says " + v[1].str());
        }
    }

    // ---------- menus and keys ----------
    struct CommandMap {
        std::vector<std::pair<std::string, std::string>> cmds;  // dict order
        std::set<std::string> prefixes, tops;
        std::string keysText;
        const std::string* find(const std::string& p) const {
            for (const auto& [k, v] : cmds)
                if (k == p) return &v;
            return nullptr;
        }
    };
    CommandMap commandMap() {
        CommandMap c;
        const std::string kb = py::readText(notetext::joinPath(root_, kKeyboard)).value_or("");
        c.keysText = kb;
        auto setCmd = [&](const std::string& k, const std::string& v, bool overwrite) {
            for (auto& [key, val] : c.cmds)
                if (key == k) {
                    if (overwrite) val = v;
                    return;
                }
            c.cmds.emplace_back(k, v);
        };
        for (const auto& line : notetext::splitNl(kb)) {
            const auto cells = notetext::cells(line);
            if (startsWith(line, "| `") && cells.size() >= 4 && contains(cells[1], " > ")) setCmd(norm(cells[1]), cells[3], true);
        }
        const auto inv = py::loads(py::readText(notetext::joinPath(root_, kInventory)).value_or("{}")).value_or(py::Value::object());
        std::vector<std::pair<std::string, std::string>> menuTitles;
        if (const py::Value* menus = inv.find("menus"); menus && menus->isArr())
            for (const auto& m : menus->items()) {
                const std::string title = m["title"].str();
                menuTitles.emplace_back(py::str(m.get("id")), notetext::replaceAll(title, "/", " > "));
                c.tops.insert(title.substr(0, title.find('/')));
            }
        if (const py::Value* actions = inv.find("actions"); actions && actions->isArr())
            for (const auto& a : actions->items()) {
                const py::Value menu = a.get("menu");
                std::string title;
                for (const auto& [id, t] : menuTitles)
                    if (!menu.isNull() && py::str(menu) == id) title = t;  // last duplicate wins like a dict
                const py::Value text = a.get("text");
                if (!title.empty() && text.truthy()) {
                    const py::Value sc = a.get("shortcut");
                    setCmd(norm(title + " > " + py::str(text)), sc.truthy() ? py::str(sc) : std::string("none"), false);
                }
            }
        for (const auto& [p, v] : c.cmds) c.tops.insert(splitOn(p, " > ")[0]);
        for (const auto& [p, v] : c.cmds) {
            const auto parts = splitOn(p, " > ");
            for (std::size_t i = 1; i < parts.size(); ++i)
                c.prefixes.insert(notetext::join(std::vector<std::string>(parts.begin(), parts.begin() + static_cast<std::ptrdiff_t>(i)), " > "));
        }
        return c;
    }

    void checkMenus(bool keys) {
        static const std::regex keyAfter(R"(\s*\(<kbd>([^<]+)</kbd>\))");
        const CommandMap c = commandMap();
        const TopMatcher top(c.tops);
        const std::string cls = g_.feature == "MG-573" ? "OBSOLETE" : "MENU";
        for (const auto& [n, line] : prose_) {
            const std::string stripped = subAll(codespanRe(), line);
            for (std::sregex_iterator it(stripped.begin(), stripped.end(), boldRe()), end; it != end; ++it) {
                const std::string content = (*it)[1].str();
                if (!top.matchStart(content)) continue;
                ++st_.menus;
                const std::string path = norm(content);
                if (!c.find(path) && !c.prefixes.count(path)) {
                    defect(cls, n, "menu path not in the current command map: " + content);
                    continue;
                }
                if (keys) {
                    const std::string after = stripped.substr(static_cast<std::size_t>(it->position(0) + it->length(0)));
                    std::smatch k;
                    if (std::regex_search(after, k, keyAfter, std::regex_constants::match_continuous) && c.find(path)) {
                        ++st_.keys;
                        if (k[1].str() != *c.find(path))
                            defect("SHORTCUT", n, content + " has key " + *c.find(path) + ", guide says " + k[1].str());
                    }
                }
            }
            const std::string rest = subAll(boldRe(), stripped);
            for (std::size_t s : top.finditer(rest))
                defect("MENU", n, "menu path not in bold (unverifiable): " + py::cpPrefix(rest.substr(s), 40));
            if (keys)
                for (const auto& k : notetext::findall(kbdRe(), rest)) {
                    ++st_.keys;
                    if (!keyDocumented(k, c.keysText)) defect("SHORTCUT", n, std::string("key not in ") + kKeyboard + ": " + k);
                }
        }
    }

    // ---------- tests and trace ----------
    std::vector<std::pair<int, std::string>> citedTests(const std::vector<std::pair<int, std::string>>& lines) const {
        std::vector<std::pair<int, std::string>> out;
        for (const auto& [n, line] : lines)
            for (const auto& span : notetext::findall(codespanRe(), line)) {
                const std::string s = py::strip(span);
                if (!notetext::fullmatch(testRe(), s) || endsWithAny(s, kFileSuffixes)) continue;
                if (startsWith(s, "test_") || prefixes_.count(s.substr(0, s.find('.')))) out.emplace_back(n, s);
            }
        return out;
    }
    void checkTests() {
        for (const auto& [n, name] : citedTests(prose_)) {
            ++st_.tests;
            if (!registered_.count(name))
                defect("TEST", n, "cited test is not registered in CTest (" + source_ + "): " + name);
        }
    }
    bool citesRegistered(const std::vector<std::pair<int, std::string>>& lines) const {
        for (const auto& [n, name] : citedTests(lines))
            if (registered_.count(name)) return true;
        return false;
    }
    void checkTrace() {
        struct Sec {
            int line;
            std::string title;
            std::vector<std::pair<int, std::string>> lines;
        };
        std::vector<Sec> secs;
        bool cur = false;
        for (const auto& [n, line] : citeProse_) {
            if (startsWith(line, "### ")) {
                secs.push_back({n, py::strip(line.substr(4)), {}});
                cur = true;
            } else if (startsWith(line, "## ")) {
                cur = false;
            } else if (cur) {
                secs.back().lines.emplace_back(n, line);
            }
        }
        for (const auto& s : secs) {
            ++st_.workflows;
            if (!citesRegistered(s.lines)) defect("TRACE", s.line, "workflow cites no registered test: " + s.title, citeRel_);
        }
    }

    // ---------- screenshots ----------
    void checkShots() {
        const fs::path base = notetext::joinPath(root_, g_.rel).parent_path();
        const fs::path rootRes = resolved(root_);
        for (const auto& [n, line] : prose_) {
            if (contains(line, "Screenshot pending")) ++st_.pending;
            for (const auto& target : notetext::findall(imgRe(), line)) {
                ++st_.shots;
                const fs::path p = resolved(base / pathFromUtf8(target.substr(0, target.find('#'))));
                const fs::path relP = p.lexically_relative(rootRes);
                const auto relU = relP.generic_u8string();
                const std::string rel(relU.begin(), relU.end());
                if (relP.empty() || startsWith(rel, "..")) {
                    defect("SHOT", n, "image outside the repository: " + target);
                    continue;
                }
                std::error_code ec;
                if (!fs::is_regular_file(p, ec)) {
                    defect("SHOT", n, "image missing: " + target);
                    continue;
                }
                bool inDir = false;
                for (const auto& d : kShotDirs) inDir = inDir || startsWith(rel, d);
                const std::string name = fileName(p), parent = fileName(p.parent_path());
                const auto ext8 = p.extension().u8string();
                const std::string ext(ext8.begin(), ext8.end());
                if (!(inDir && (startsWith(name, "native-") || startsWith(parent, "native-")) && ext == ".png")) {
                    defect("SHOT", n, "not a native capture (native-*.png under " + notetext::join(kShotDirs, " or ") + "): " + target);
                    continue;
                }
                const std::string bytes = py::readText(p).value_or("");
                if (bytes.size() < 8 || bytes.compare(0, 8, std::string("\x89PNG\r\n\x1a\n", 8)) != 0) {
                    // read_bytes()[:8]: re-read raw (readText folds CR LF)
                    std::ifstream in(p, std::ios::binary);
                    char head[8] = {};
                    in.read(head, 8);
                    if (in.gcount() < 8 || std::string(head, 8) != std::string("\x89PNG\r\n\x1a\n", 8))
                        defect("SHOT", n, "not a PNG file: " + target);
                }
            }
        }
    }

    // ---------- links ----------
    void checkLinks() {
        const fs::path base = notetext::joinPath(root_, g_.rel).parent_path();
        for (const auto& [n, line] : prose_) {
            for (const auto& target : notetext::findall(linkRe(), subAll(codespanRe(), line))) {
                if (notetext::search(schemeRe(), target)) continue;
                ++st_.links;
                const auto hash = target.find('#');
                const std::string pathPart = target.substr(0, hash);
                const std::string anchor = hash == std::string::npos ? std::string() : target.substr(hash + 1);
                const fs::path p = pathPart.empty() ? resolved(notetext::joinPath(root_, g_.rel)) : resolved(base / pathFromUtf8(pathPart));
                std::error_code ec;
                if (!fs::exists(p, ec)) {
                    defect("LINK", n, "missing target: " + target);
                    continue;
                }
                if (!anchor.empty() && p.extension() == ".md" && !anchors(p).count(anchor))
                    defect("LINK", n, "missing anchor: " + target);
            }
        }
    }

    // ---------- flow and obsolete (MG-604) ----------
    void checkFlow() {
        static const std::regex stepRe(R"(### Step (\d+): (.+))");
        struct Step {
            int line;
            long long num;
            std::string name;
        };
        std::vector<Step> seen;
        for (const auto& [n, line] : prose_) {
            std::smatch m;
            if (std::regex_match(line, m, stepRe)) seen.push_back({n, std::stoll(m[1].str()), py::strip(m[2].str())});
        }
        const long long nSteps = static_cast<long long>(kFlowSteps.size());
        for (std::size_t i = 0; i < seen.size(); ++i) {
            const auto& s = seen[i];
            const long long want = static_cast<long long>(i) + 1;
            if (s.num != want) {
                defect("FLOW", s.line, "step " + std::to_string(s.num) + " found where step " + std::to_string(want) +
                                           " belongs (steps 1.." + std::to_string(nSteps) + " in order)");
                continue;
            }
            if (s.num > nSteps) {
                defect("FLOW", s.line, "step " + std::to_string(s.num) + " is beyond the " + std::to_string(nSteps) + " AI-first steps");
                continue;
            }
            ++st_.steps;
            const std::string& kw = kFlowSteps[static_cast<std::size_t>(s.num - 1)];
            if (!contains(py::lowerAscii(s.name), kw))
                defect("FLOW", s.line, "step " + std::to_string(s.num) + " must be about '" + kw + "': " + s.name);
        }
        for (long long want = 1; want <= nSteps; ++want) {
            bool found = false;
            for (const auto& s : seen) found = found || s.num == want;
            if (!found)
                defect("FLOW", 0, "missing ### Step " + std::to_string(want) + ": (" + kFlowSteps[static_cast<std::size_t>(want - 1)] + ")");
        }
        using Section = std::optional<std::pair<int, std::vector<std::pair<int, std::string>>>>;
        auto offlineSection = [](const std::vector<std::pair<int, std::string>>& prose) {
            Section offline;
            int curIdx = -1;  // -1: no current section; otherwise collecting into `offline`
            for (const auto& [n, line] : prose) {
                if (startsWith(line, "## ")) {
                    if (startsWith(py::lowerAscii(py::strip(line.substr(3))), "offline")) {
                        offline = std::make_pair(n, std::vector<std::pair<int, std::string>>{});
                        curIdx = 1;
                    } else {
                        curIdx = -1;
                    }
                } else if (curIdx == 1) {
                    offline->second.emplace_back(n, line);
                }
            }
            return offline;
        };
        const Section offline = offlineSection(prose_);
        const Section citedOffline = g_.citeRel.empty() ? offline : offlineSection(citeProse_);
        if (!offline)
            defect("FLOW", 0, "missing the '## Offline' section (Compose offline and the announced fallback)");
        if (!citedOffline) {
            if (!g_.citeRel.empty())
                defect("FLOW", 0, "missing the '## Offline' section (Compose offline and the announced fallback)", citeRel_);
        } else if (!citesRegistered(citedOffline->second)) {
            defect("FLOW", citedOffline->first, "the offline section cites no registered test", citeRel_);
        }
        std::vector<std::string> plain;
        for (const auto& [n, line] : prose_) plain.push_back(line);
        static const std::regex ws(R"(\s+)"), consent(R"(nothing connects[^.]*until you[^.]*agree)");
        const std::string flat = std::regex_replace(py::lowerAscii(notetext::join(plain, " ")), ws, " ");
        if (!notetext::search(consent, flat))
            defect("CONSENT", 0, "missing the sentence that nothing connects until you choose AI and agree");
        if (!contains(flat, "billed to your")) defect("CONSENT", 0, "missing the sentence that Claude use is billed to your own key");
    }

    std::vector<std::pair<std::string, std::string>> obsoletePaths() {
        std::vector<std::pair<std::string, std::string>> out;
        auto set = [&](const std::string& k, const std::string& v) {
            for (auto& [key, val] : out)
                if (key == k) {
                    val = v;
                    return;
                }
            out.emplace_back(k, v);
        };
        for (const auto& [k, v] : kObsoletePaths) set(norm(k), v);
        std::string err;
        const auto text = py::readText(notetext::joinPath(root_, kCatalogue));
        std::optional<py::Value> cat;
        if (text) cat = py::loads(*text, &err);
        else err = "[Errno 2] No such file or directory: " + sreg::pathRepr(notetext::joinPath(root_, kCatalogue));
        if (!cat) {
            defect("OBSOLETE", 0, std::string("cannot read ") + kCatalogue + ": " + err);
            return out;
        }
        if (const py::Value* items = cat->find("items"); items && items->isArr())
            for (const auto& it : items->items()) {
                const py::Value homeV = it.get("home");
                const py::Value home = homeV.truthy() ? homeV : py::Value::object();
                const py::Value type = home.get("type"), kind = it.get("kind"), id = it.get("id", py::Value::string(""));
                const std::string idStr = py::str(id);
                if (type.isStr() && type.str() == "retire" && kind.isStr() && kind.str() == "menu" && startsWith(idStr, "menu:")) {
                    const std::string path = norm(notetext::replaceAll(idStr.substr(5), "/", " > "));
                    set(path, "retired (" + py::str(home.get("reason", py::Value::string("see the IA catalogue"))) + ")");
                }
            }
        return out;
    }

    void checkObsolete() {
        const auto obsolete = obsoletePaths();
        for (const auto& [n, line] : prose_) {
            const std::string stripped = subAll(codespanRe(), line);
            for (const auto& content : notetext::findall(boldRe(), stripped)) {
                const std::string path = norm(content);
                for (const auto& [o, why] : obsolete)
                    if (path == o || startsWith(path, o + " > ")) defect("OBSOLETE", n, content + ": " + why);
            }
        }
    }
};

// Registered test names; nullopt plus a message when the list cannot be read.
std::optional<std::set<std::string>> registeredTests(const Context& ctx, std::string* source, std::string* err) {
    if (auto tf = notetext::option(ctx.args, "--tests-file")) {
        const auto text = py::readText(pathFromUtf8(*tf));
        if (!text) {
            *err = "[Errno 2] No such file or directory: " + sreg::pathRepr(pathFromUtf8(*tf));
            return std::nullopt;
        }
        const auto names = py::split(*text);
        *source = "list";
        return std::set<std::string>(names.begin(), names.end());
    }
    if (auto cj = notetext::option(ctx.args, "--ctest-json")) {
        const auto text = py::readText(pathFromUtf8(*cj));
        std::string jerr;
        const auto data = text ? py::loads(*text, &jerr) : std::nullopt;
        if (!data) {
            *err = text ? jerr : "ctest list not written: " + sreg::nativeStr(pathFromUtf8(*cj));
            return std::nullopt;
        }
        std::set<std::string> names;
        if (const py::Value* tests = data->find("tests"); tests && tests->isArr())
            for (const auto& t : tests->items())
                if (const py::Value* n = t.find("name"); n && n->isStr()) names.insert(n->str());
        *source = "ctest";
        return names;
    }
    static const std::regex addTest(R"((?:add_test|mg_add_repo_check)\(\s*NAME\s+([A-Za-z0-9_.\-]+))");
    static const std::regex qtest(R"(mg_add_qtest\(\s*(?:mg_\w+_tests\s+)?([A-Za-z0-9_]+))");
    std::vector<fs::path> cmakeFiles = {ctx.root / "CMakeLists.txt"};
    for (const auto& rel : listFiles(ctx.root, ctx.files)) {
        if (!(startsWith(rel, "tests/") || startsWith(rel, "src/"))) continue;
        const auto slash = rel.rfind('/');
        if (rel.substr(slash + 1) == "CMakeLists.txt") cmakeFiles.push_back(notetext::joinPath(ctx.root, rel));
    }
    {
        std::vector<fs::path> extra;
        std::error_code ec;
        for (fs::recursive_directory_iterator it(ctx.root / "tests" / "repo_check", ec), end; !ec && it != end; it.increment(ec))
            if (it->is_regular_file(ec) && it->path().extension() == ".cmake") extra.push_back(it->path());
        std::sort(extra.begin(), extra.end());
        cmakeFiles.insert(cmakeFiles.end(), extra.begin(), extra.end());
    }
    std::set<std::string> names;
    for (const auto& cm : cmakeFiles) {
        const std::string txt = py::readText(cm).value_or("");
        for (const auto& x : notetext::findall(addTest, txt)) names.insert(x);
        for (const auto& x : notetext::findall(qtest, txt)) names.insert(x);
    }
    for (const char* d : {"tests/unit", "tests/qt"}) {
        std::error_code ec;
        for (fs::directory_iterator it(ctx.root / pathFromUtf8(d), ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = fileName(it->path());
            if (startsWith(n, "test_") && endsWith(n, ".cpp")) names.insert(n.substr(0, n.size() - 4));
        }
    }
    *source = "static";
    return names;
}

int run(const Context& ctx);

// ---- planted cases (the former tests/scripts/test_round3_guides_check.py) ----

struct Mutation {
    std::string cls, label;
    enum Kind { Text, NewMigration, DrawnImage } kind = Text;
    std::string text;  // mutated guide (Text kind)
    bool anchorMissing = false;
    bool cite = false;  // text replaces the guide's citeRel copy instead of the guide
};

std::string append(const std::string& s, const std::string& t) { return s + "\n" + t + "\n"; }

std::vector<Mutation> mutations(const std::string& feature, const std::string& clean, const std::string& citeClean) {
    auto replace = [&](const std::string& old, const std::string& nw, bool* missing) {
        if (!contains(clean, old)) *missing = true;
        return notetext::replaceFirst(clean, old, nw);
    };
    auto subStep = [&](int num, const std::string& heading, bool* missing) {
        const std::regex re("### Step " + std::to_string(num) + ": .*");
        auto lines = notetext::splitNl(clean);
        for (auto& ln : lines)
            if (std::regex_match(ln, re)) {
                ln = heading;
                return notetext::join(lines, "\n");
            }
        *missing = true;
        return clean;
    };
    auto swapSteps = [&](int a, int b, bool* missing) {
        const std::regex ra("### Step " + std::to_string(a) + ": (.*)"), rb("### Step " + std::to_string(b) + ": (.*)");
        std::string la, lb, ta, tb;
        for (const auto& ln : notetext::splitNl(clean)) {
            std::smatch m;
            if (la.empty() && std::regex_match(ln, m, ra)) {
                la = m.str();
                ta = m[1].str();
            }
            if (lb.empty() && std::regex_match(ln, m, rb)) {
                lb = m.str();
                tb = m[1].str();
            }
        }
        if (la.empty() || lb.empty()) {
            *missing = true;
            return clean;
        }
        std::string s = notetext::replaceFirst(clean, la, std::string("\0A\0", 3));
        s = notetext::replaceFirst(s, lb, "### Step " + std::to_string(a) + ": " + tb);
        return notetext::replaceFirst(s, std::string("\0A\0", 3), "### Step " + std::to_string(b) + ": " + ta);
    };
    std::vector<Mutation> common = {
        {"MENU", "unknown menu path", Mutation::Text, append(clean, "Use **File > Save everything** now.")},
        {"MENU", "menu path not in bold", Mutation::Text, append(clean, "Use File > Save now.")},
        {"SHORTCUT", "wrong key after a command", Mutation::Text, append(clean, "Undo with **Edit > Undo** (<kbd>Ctrl+U</kbd>).")},
        {"SHORTCUT", "undocumented key", Mutation::Text, append(clean, "Press <kbd>Ctrl+Alt+Shift+F12</kbd>.")},
        {"TEST", "unregistered test", Mutation::Text, append(clean, "Covered by `test_does_not_exist_mg572`.")},
        {"LINK", "missing link target", Mutation::Text, append(clean, "See [nothing](does-not-exist.md).")},
        {"LINK", "missing anchor", Mutation::Text, append(clean, "See [nowhere](#no-such-heading-here).")},
    };
    std::vector<Mutation> out;
    auto add = [&](const std::string& cls, const std::string& label, std::string text, bool missing = false) {
        Mutation m{cls, label, Mutation::Text, std::move(text)};
        m.anchorMissing = missing;
        out.push_back(std::move(m));
    };
    auto addCite = [&](const std::string& cls, const std::string& label, std::string text) {
        Mutation m{cls, label, Mutation::Text, std::move(text)};
        m.cite = true;
        out.push_back(std::move(m));
    };
    if (feature == "MG-572") {
        out = common;
        bool miss = false;
        add("SCHEMA", "migration row removed", notetext::dropLinesStartingWith(clean, "| 0008 |"));
        miss = false;
        add("SCHEMA", "wrong table name", replace("`provider_budgets`, `provider_attempts`", "`provider_budget`, `provider_attempts`", &miss), miss);
        miss = false;
        add("SCHEMA", "wrong file name", replace("`0003_provider_audit.sql`", "`0003_audit.sql`", &miss), miss);
        miss = false;
        add("SCHEMA", "wrong current version", replace("current schema version is **12**", "current schema version is **11**", &miss), miss);
        out.push_back({"SCHEMA", "new migration not documented", Mutation::NewMigration, clean});
    } else if (feature == "MG-573") {
        out.push_back({"OBSOLETE", "unknown menu path", Mutation::Text, common[0].text});
        out.insert(out.end(), common.begin() + 1, common.end());
        add("OBSOLETE", "obsolete menu name", append(clean, "Press **Transport > Play** to listen."));
        add("SHOT", "missing screenshot", append(clean, "![Gone](../../.autonomy/evidence/MG-302/native-missing.png)"));
        out.push_back({"SHOT", "drawn (non-native) image", Mutation::DrawnImage, clean + "\n![Drawn](drawn.png)\n"});
    } else if (feature == "MG-574") {
        out = common;
        addCite("TRACE", "workflow without a test", append(citeClean, "### Untested workflow\n\nDo something without a citation."));
    } else if (feature == "MG-604") {
        out = common;
        bool miss = false;
        add("FLOW", "AI-first step missing", subStep(5, "### Your words", &miss), miss);
        miss = false;
        add("FLOW", "AI-first steps out of order", swapSteps(2, 3, &miss), miss);
        miss = false;
        add("FLOW", "AI-first step without its subject", subStep(7, "### Step 7: Wait a moment", &miss), miss);
        miss = false;
        add("FLOW", "AI-first step duplicated", subStep(9, "### Step 8: Approve again", &miss), miss);
        add("OBSOLETE", "retired menu (View > Panels)", append(clean, "Open **View > Panels > Tracks** to see the tracks."));
        add("OBSOLETE", "obsolete first-run path", append(clean, "Open **View > Composer workbench** to review."));
        out.push_back({"SHOT", "drawn (non-native) image", Mutation::DrawnImage, clean + "\n![Drawn](drawn.png)\n"});
        addCite("TRACE", "step without a test", append(citeClean, "### Untested note\n\nNo citation here."));
        miss = false;
        add("FLOW", "offline section missing", replace("## Offline: the same song without AI", "## Other notes", &miss), miss);
        miss = false;
        add("CONSENT", "consent wording missing",
            replace("Nothing connects to any provider until you choose AI and\nagree.", "The studio is ready.", &miss), miss);
        add("CONSENT", "billing wording missing", notetext::replaceAll(clean, "billed to your", "available with your"));
    }
    return out;
}

// build_root(): the checker's inputs, the guide and every relative link/image target it names.
void buildRoot(const fs::path& repo, const fs::path& tmp, const std::string& guideRel, const std::string& citeRel) {
    std::error_code ec;
    for (const auto& rel : kInputs) {
        const fs::path src = notetext::joinPath(repo, rel), dst = notetext::joinPath(tmp, rel);
        if (fs::is_directory(src, ec)) py::copyTree(src, dst);
        else notetext::copyFile(src, dst);
    }
    const fs::path guide = notetext::joinPath(repo, guideRel);
    notetext::copyFile(guide, notetext::joinPath(tmp, guideRel));
    if (!citeRel.empty()) notetext::copyFile(notetext::joinPath(repo, citeRel), notetext::joinPath(tmp, citeRel));
    const fs::path repoRes = resolved(repo);
    // Line by line, as checkLinks() reads links: over the whole page a '[' with no closing ']' made the bracket group
    // repeat across many lines, and the recursive std::regex of older MSVC STLs threw error_stack (self-test abort).
    std::vector<std::string> targets;
    for (const auto& line : notetext::splitNl(py::readText(guide).value_or("")))
        for (auto& t : notetext::findall(linkRe(), line)) targets.push_back(std::move(t));
    for (const auto& target : targets) {
        if (notetext::search(schemeRe(), target)) continue;
        const std::string part = target.substr(0, target.find('#'));
        if (part.empty()) continue;
        const fs::path src = resolved(guide.parent_path() / pathFromUtf8(part));
        const fs::path rel = src.lexically_relative(repoRes);
        const auto relU = rel.generic_u8string();
        if (rel.empty() || std::string(relU.begin(), relU.end()).rfind("..", 0) == 0) continue;
        const fs::path dst = tmp / rel;
        if (fs::is_regular_file(src, ec) && !fs::exists(dst, ec)) notetext::copyFile(src, dst);
        else if (fs::is_directory(src, ec) && !fs::exists(dst, ec)) fs::create_directories(dst, ec);
    }
}

std::string testsList(const std::string& clean) {
    std::set<std::string> names;
    for (const auto& span : notetext::findall(codespanRe(), clean)) {
        const std::string s = py::strip(span);
        if (notetext::fullmatch(testRe(), s) && !endsWithAny(s, kFileSuffixes)) names.insert(s);
    }
    return notetext::join(std::vector<std::string>(names.begin(), names.end()), "\n");
}

// Applies a mutation to a prepared root; returns the extra file to remove afterwards (empty if none).
fs::path applyMutation(const fs::path& root, const Guide& g, const Mutation& m) {
    fs::path extra;
    if (m.kind == Mutation::NewMigration) {
        extra = root / "src/workspace/schema/0099_future.sql";
        py::writeText(extra, "PRAGMA user_version = 99;\nCREATE TABLE future_table (x INTEGER) STRICT;\n");
    } else if (m.kind == Mutation::DrawnImage) {
        extra = notetext::joinPath(root, g.rel).parent_path() / "drawn.png";  // beside the guide, which names drawn.png
        py::writeText(extra, std::string("\x89PNG\r\n\x1a\n", 8) + std::string(16, '\0'));
    }
    // m.text is a page of the checked form; it goes back into its place in the kept page.
    const fs::path page = notetext::joinPath(root, m.cite ? g.citeRel : g.rel);
    const std::string full = py::readText(page).value_or(std::string());
    const folded::Region region = folded::region(full, m.cite ? g.citePart : g.part);
    if (!region.found) return extra;  // no part to replace: never write the part over the whole kept page
    py::writeText(page, folded::splice(region, m.text));
    return extra;
}

int plant(const Context& ctx, const fs::path& out) {
    int n = 0;
    for (const auto& g : guides()) {
        const auto clean = py::readText(notetext::joinPath(ctx.root, g.rel));
        if (!clean) continue;
        const std::string citeClean = g.citeRel.empty() ? *clean : py::readText(notetext::joinPath(ctx.root, g.citeRel)).value_or("");
        auto prepare = [&](const std::string& name) {
            const fs::path dir = out / notetext::caseDir(g.feature + " " + name);
            buildRoot(ctx.root, dir, g.rel, g.citeRel);
            py::writeText(dir / "tests.txt", testsList(*clean + "\n" + citeClean));
            ++n;
            return dir;
        };
        const fs::path cleanDir = prepare("clean copy");
        py::writeText(notetext::joinPath(cleanDir, g.rel), *clean);
        for (const auto& m : mutations(g.feature, pageOf(*clean, g.part).value_or(""), pageOf(citeClean, g.citePart).value_or("")))
            applyMutation(prepare(m.label), g, m);
    }
    std::cout << "round3 guides plant: " << n << " cases written\n";
    return kExitOk;
}

int run(const Context& ctx) {
    if (auto out = notetext::option(ctx.args, "--plant")) return plant(ctx, pathFromUtf8(*out));
    const std::string feature = notetext::option(ctx.args, "--feature").value_or("");
    const Guide* g = findGuide(feature);
    if (!g) {
        std::cout << "round3 guide: unknown feature " << feature << "; known: MG-572, MG-573, MG-574, MG-604\n";
        return kExitError;
    }
    std::error_code ec;
    if (!fs::is_regular_file(notetext::joinPath(ctx.root, g->rel), ec)) {
        std::cout << "round3 guide " << feature << ": guide missing: " << g->rel << "\n";
        return kExitError;
    }
    if (!g->citeRel.empty() && !fs::is_regular_file(notetext::joinPath(ctx.root, g->citeRel), ec)) {
        std::cout << "round3 guide " << feature << ": guide missing: " << g->citeRel << "\n";
        return kExitError;
    }
    std::string source, err;
    auto registered = registeredTests(ctx, &source, &err);
    if (!registered) {
        std::cout << "round3 guide " << feature << ": cannot list tests: " << err << "\n";
        return kExitError;
    }
    GuideChecker c(ctx.root, *g, std::move(*registered), source);
    const auto& defects = c.run();
    for (const auto& d : defects) std::cout << d << "\n";
    const Stats& st = c.stats();
    const bool flow = std::find(g->sections.begin(), g->sections.end(), "flow") != g->sections.end();
    const std::string detail = std::to_string(st.migrations) + " migrations, " + std::to_string(st.menus) + " menu paths, " +
                               std::to_string(st.keys) + " keys, " + std::to_string(st.tests) + " cited tests (" + source +
                               "), " + std::to_string(st.workflows) + " workflows, " + std::to_string(st.shots) +
                               " screenshots, " + std::to_string(st.pending) + " pending, " + std::to_string(st.links) +
                               " links" + (flow ? ", " + std::to_string(st.steps) + " flow steps" : std::string());
    if (!defects.empty()) {
        std::cout << "round3 guide " << feature << ": " << defects.size() << " defects (" << detail << ")\n";
        return kExitDefects;
    }
    std::cout << "round3 guide " << feature << ": OK (" << detail << ")\n";
    return kExitOk;
}

void selfTest(Cases& cs, const Context& ctx) {
    int total = 0;
    std::vector<std::string> failures;
    for (const auto& g : guides()) {
        const auto clean = py::readText(notetext::joinPath(ctx.root, g.rel));
        if (!clean) continue;
        const std::string citeClean = g.citeRel.empty() ? *clean : py::readText(notetext::joinPath(ctx.root, g.citeRel)).value_or("");
        TempTree t("r3g");
        buildRoot(ctx.root, t.root(), g.rel, g.citeRel);
        py::writeText(t.root() / "tests.txt", testsList(*clean + "\n" + citeClean));
        Context c;
        c.root = t.root();
        c.args = {"--feature", g.feature, "--tests-file", sreg::nativeStr(t.root() / "tests.txt")};
        const auto base = runCaptured(run, c);
        if (base.exit != kExitOk) {
            failures.push_back(g.feature + ": clean copy does not pass");
            continue;
        }
        for (const auto& m : mutations(g.feature, pageOf(*clean, g.part).value_or(""), pageOf(citeClean, g.citePart).value_or(""))) {
            ++total;
            if (m.anchorMissing) {
                failures.push_back(g.feature + ": " + m.label + ": mutation anchor not found");
                continue;
            }
            const fs::path extra = applyMutation(t.root(), g, m);
            const auto o = runCaptured(run, c);
            py::writeText(notetext::joinPath(t.root(), g.rel), *clean);
            if (!g.citeRel.empty()) py::writeText(notetext::joinPath(t.root(), g.citeRel), citeClean);
            std::error_code ec;
            if (!extra.empty()) fs::remove(extra, ec);
            bool hit = false;
            for (const auto& line : o.lines) hit = hit || startsWith(line, m.cls + " ");
            if (o.exit != kExitDefects || !hit)
                failures.push_back(g.feature + ": " + m.label + ": expected a " + m.cls + " defect, got exit " + std::to_string(o.exit));
        }
    }
    for (const auto& f : failures) std::cout << "FAIL " << f << "\n";
    if (!failures.empty() || total == 0)
        std::cout << "round3 guides selftest: " << failures.size() << " of " << total << " defects missed\n";
    else
        std::cout << "round3 guides selftest: all " << total << " defects detected\n";
    cs.expect("planted", failures.empty() && total > 0, "see FAIL lines");
    cs.expect("count", total == 48, "expected 48 planted defects");
}

}  // namespace

MG_REPO_CHECK(user_guides, "round3-guides", "Round 3 user guides and the Round 4 AI-first quickstart (MG-572..574, MG-604)",
              run, selfTest);

}  // namespace mg::repo_check
