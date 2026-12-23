// guide-facts (CTest docs.guide_ai_composer, docs.guide_privacy_security, docs.guide_developer_architecture,
// docs.guide_facts_negative; MG-849): MG-575..MG-577 offline fact checker for the studio guides. Port of
// the former scripts/guide_facts_check.py with the same rules, defect lines and exit codes; its self-test mutations are
// the planted cases below.
//   mg_repo_check guide-facts --guide NAME [--root DIR] [--text FILE]
//   mg_repo_check guide-facts --self-test
//   mg_repo_check guide-facts --plant DIR          (writes every planted guide text, for the parity record)
// Every guide carries a `## Source facts` table (Claim | File | Symbol | Test | Code). Rules: section, facts, file,
// symbol, test (registered CTest name or <file>::<function>), code (string literal in src/ or include/),
// required-code, path (backticked repository paths exist), link (relative links and anchors resolve), adr, claim
// (blanket privacy phrases only when attributed), secret (e-mail, user-profile path, key-shaped text), wording; plus
// threat/retention (privacy-security) and dependency/adr-index (developer-architecture).
// Output: `ERROR <file>:<line> <class>: <detail>` per finding and a summary line. Exit 0 OK, 1 findings, 2 input error.
// No network, no process start, no writes (except --plant).
#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "a11y_text.h"
#include "checks/decisions_page.h"
#include "checks/folded_doc.h"
#include "helpers/py_json.h"
#include "repo_check.h"
#include "ux_json.h"

namespace mg::repo_check {
namespace {

struct Finding {
    int line = 0;
    std::string cls;
    std::string detail;
};
using Findings = std::vector<Finding>;

// ---------------------------------------------------------------------------------------------- repository facts
class Repo {
public:
    Repo(fs::path root, std::optional<fs::path> files) : root_(std::move(root)), files_(std::move(files)) {}
    const fs::path& root() const { return root_; }
    // For the self-test: from now on the file has this text.
    void setText(const std::string& rel, const std::string& text) { texts_[rel] = text; }

    const std::optional<std::string>& text(const std::string& rel) {
        auto it = texts_.find(rel);
        if (it == texts_.end()) it = texts_.emplace(rel, ux::readUniversal(root_ / pathFromUtf8(rel))).first;
        return it->second;
    }
    bool exists(const std::string& rel) const {
        std::error_code ec;
        return fs::exists(root_ / pathFromUtf8(rel), ec);
    }
    const std::set<std::string>& tests() {
        if (tests_) return *tests_;
        std::set<std::string> names;
        std::vector<std::string> files;
        for (const auto& rel : listFiles(root_, files_)) {
            const auto slash = rel.rfind('/');
            if ((slash == std::string::npos ? rel : rel.substr(slash + 1)) == "CMakeLists.txt") files.push_back(rel);
        }
        std::error_code ec;
        for (fs::directory_iterator it(root_ / "tests", ec), end; !ec && it != end; it.increment(ec))
            if (it->is_regular_file() && pySuffix(utf8(it->path())) == ".cmake") files.push_back(relPosix(root_, it->path()));
        for (fs::recursive_directory_iterator it(root_ / "tests" / "repo_check", ec), end; !ec && it != end; it.increment(ec))
            if (it->is_regular_file() && pySuffix(utf8(it->path())) == ".cmake") files.push_back(relPosix(root_, it->path()));
        static const std::regex addRe(R"((?:add_test|mg_add_repo_check)\s*\(\s*NAME\s+([A-Za-z0-9_.\-]+))");
        static const std::regex qtRe(R"(mg_add_qtest\s*\(\s*(?:mg_\w+_tests\s+)?([A-Za-z0-9_.\-]+))");
        for (const auto& rel : files) {
            if (rel.rfind("build/", 0) == 0 || rel.rfind(".claude/", 0) == 0 || rel.rfind("out/", 0) == 0) continue;
            const auto t = ux::readUniversal(root_ / pathFromUtf8(rel));
            if (!t) continue;
            for (const auto* re : {&addRe, &qtRe})
                for (std::sregex_iterator m(t->begin(), t->end(), *re), e; m != e; ++m) names.insert((*m)[1].str());
        }
        for (const char* sub : {"unit", "qt", "gui"}) {
            for (fs::directory_iterator it(root_ / "tests" / sub, ec), end; !ec && it != end; it.increment(ec)) {
                const std::string name = utf8(it->path().filename());
                if (name.size() > 9 && name.rfind("test_", 0) == 0 && ux::endsWith(name, ".cpp"))
                    names.insert(name.substr(0, name.size() - 4));
            }
            ec.clear();
        }
        tests_ = std::move(names);
        return *tests_;
    }
    const std::set<std::string>& literals() {
        if (literals_) return *literals_;
        static const std::set<std::string> suffixes = {".cpp", ".h", ".hpp", ".cc", ".cxx", ".inl"};
        std::set<std::string> lits;
        for (const char* d : {"src", "include"}) {
            std::error_code ec;
            for (fs::recursive_directory_iterator it(root_ / d, ec), end; !ec && it != end; it.increment(ec)) {
                if (!suffixes.count(pySuffix(utf8(it->path()))) || !it->is_regular_file()) continue;
                const auto t = readText(it->path());
                if (!t) continue;
                const std::string& s = *t;
                // findall(r'"([A-Za-z0-9_.\-]+)"'): non-overlapping, leftmost.
                std::size_t i = 0;
                while (i < s.size()) {
                    if (s[i] != '"') {
                        ++i;
                        continue;
                    }
                    std::size_t j = i + 1;
                    while (j < s.size() && (ux::isAlnum(s[j]) || s[j] == '_' || s[j] == '.' || s[j] == '-')) ++j;
                    if (j > i + 1 && j < s.size() && s[j] == '"') {
                        lits.insert(s.substr(i + 1, j - i - 1));
                        i = j + 1;
                    } else {
                        ++i;
                    }
                }
            }
        }
        literals_ = std::move(lits);
        return *literals_;
    }
    bool testExists(const std::string& ref) {
        const auto pos = ref.find("::");
        if (pos != std::string::npos) {
            const auto& t = text(ref.substr(0, pos));
            if (!t) return false;
            const std::regex re("\\b" + escapeRegex(ref.substr(pos + 2)) + "\\s*\\(");
            return std::regex_search(*t, re);
        }
        return tests().count(ref) != 0;
    }
    static std::string escapeRegex(const std::string& s) {
        std::string out;
        for (char c : s) {
            if (!(ux::isAlnum(c) || c == '_')) out += '\\';
            out += c;
        }
        return out;
    }

private:
    fs::path root_;
    std::optional<fs::path> files_;
    std::map<std::string, std::optional<std::string>> texts_;
    std::optional<std::set<std::string>> tests_;
    std::optional<std::set<std::string>> literals_;
};

// ---------------------------------------------------------------------------------------------- text helpers
std::string joinLf(const std::vector<std::string>& lines) {
    std::string out;
    for (std::size_t k = 0; k < lines.size(); ++k) {
        if (k) out += '\n';
        out += lines[k];
    }
    return out;
}

std::string replaceFirst(std::string s, const std::string& from, const std::string& to) {
    const auto pos = s.find(from);
    if (pos != std::string::npos) s.replace(pos, from.size(), to);
    return s;
}

// str.strip(chars) for an ASCII character set.
std::string stripChars(const std::string& s, std::string_view chars) {
    std::size_t b = 0, e = s.size();
    while (b < e && chars.find(s[b]) != std::string_view::npos) ++b;
    while (e > b && chars.find(s[e - 1]) != std::string_view::npos) --e;
    return s.substr(b, e - b);
}

[[maybe_unused]] std::vector<std::string> rowCells(const std::string& line) { return a11y::cells(py::strip(line)); }

bool isSeparatorCell(const std::string& c) {
    static const std::regex re(":?-{3,}:?");
    return std::regex_match(c, re);
}

struct Table {
    bool hasHeader = false;
    std::vector<std::string> header;
    std::vector<std::pair<int, std::vector<std::string>>> rows;
};

// First table under `heading` (header missing when the section or table is missing).
Table sectionTable(const std::vector<std::string>& lines, const std::string& heading) {
    Table t;
    std::size_t start = lines.size();
    for (std::size_t i = 0; i < lines.size(); ++i)
        if (py::strip(lines[i]) == heading) {
            start = i;
            break;
        }
    if (start == lines.size()) return t;
    for (std::size_t i = start + 1; i < lines.size(); ++i) {
        if (lines[i].rfind("## ", 0) == 0) break;
        const std::string s = py::strip(lines[i]);
        if (s.rfind("|", 0) != 0) continue;
        auto cells = a11y::cells(s);
        if (!t.hasHeader) {
            t.hasHeader = true;
            t.header = cells;
        } else if (!std::all_of(cells.begin(), cells.end(), isSeparatorCell)) {
            t.rows.emplace_back(static_cast<int>(i) + 1, cells);
        }
    }
    return t;
}

std::string reprHeader(const Table& t) { return t.hasHeader ? ux::pyReprList(t.header) : std::string("None"); }

const std::regex& tickRe() {
    static const std::regex re("`([^`\\n]+)`");
    return re;
}
std::vector<std::string> ticks(const std::string& s) {
    std::vector<std::string> out;
    for (std::sregex_iterator m(s.begin(), s.end(), tickRe()), e; m != e; ++m) out.push_back((*m)[1].str());
    return out;
}
const std::regex& linkRe() {
    static const std::regex re(R"(!?\[(?:[^\]\[]|\[[^\]]*\])*\]\(\s*<?([^)\s>]+)>?(?:\s+"[^"]*")?\s*\))");
    return re;
}
std::vector<std::string> links(const std::string& s) {
    std::vector<std::string> out;
    for (std::sregex_iterator m(s.begin(), s.end(), linkRe()), e; m != e; ++m) out.push_back((*m)[1].str());
    return out;
}

// Python str.lower() for the characters the guides use (ASCII and Latin-1 capitals).
std::string pyLowerText(std::string_view s) {
    std::string out;
    for (const char32_t c : py::codepoints(s)) {
        char32_t l = c;
        if (c >= 'A' && c <= 'Z') l = c + 32;
        else if (c >= 0xC0 && c <= 0xDE && c != 0xD7) l = c + 32;
        py::appendUtf8(out, l);
    }
    return out;
}

// Python \w for one code point (str pattern): ASCII word characters, plus non-ASCII letters and digits. Non-ASCII
// punctuation and symbol blocks are not word characters.
bool isWordCp(char32_t c) {
    if (c < 0x80) return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
    if (c < 0xC0) return c == 0xAA || c == 0xB5 || c == 0xBA || c == 0xB2 || c == 0xB3 || c == 0xB9 ||
                         (c >= 0xBC && c <= 0xBE);
    if (c == 0xD7 || c == 0xF7) return false;
    if (c >= 0x2000 && c <= 0x2BFF) return false;  // punctuation, symbols, arrows, box drawing, dingbats
    if (c >= 0x3000 && c <= 0x303F) return false;
    if (c >= 0xFE00 && c <= 0xFE6F) return false;
    if (c >= 0x1F000) return false;  // emoji and pictographs
    return true;
}

std::string slug(std::string_view heading) {
    const std::string s = pyLowerText(py::strip(heading));
    std::string out;
    for (const char32_t c : py::codepoints(s)) {
        if (c == ' ') out += '-';
        else if (c == '-' || isWordCp(c)) py::appendUtf8(out, c);
    }
    return out;
}

bool isPySpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }

// {slug(m.group(1)) for m in re.finditer(r"^#{1,6}\s+(.+?)\s*$", text, re.M)}
std::set<std::string> headings(const std::string& text) {
    std::set<std::string> out;
    std::size_t p = 0;
    const std::size_t n = text.size();
    while (p < n) {
        if (p == 0 || text[p - 1] == '\n') {
            std::size_t h = 0;
            while (p + h < n && h < 6 && text[p + h] == '#') ++h;
            if (h > 0 && p + h < n && isPySpace(text[p + h])) {
                std::size_t q = p + h;
                while (q < n && isPySpace(text[q])) ++q;
                if (q < n) {
                    std::size_t e = text.find('\n', q);
                    if (e == std::string::npos) e = n;
                    std::size_t te = e;
                    while (te > q && isPySpace(text[te - 1])) --te;
                    // GitHub numbers a repeated heading: the second "x" is "x-1" (folded pages repeat headings).
                    const std::string s = slug(std::string_view(text).substr(q, te - q));
                    std::string unique = s;
                    for (int k = 1; out.count(unique); ++k) unique = s + "-" + std::to_string(k);
                    out.insert(unique);
                    p = e;
                    continue;
                }
            }
        }
        ++p;
    }
    return out;
}

std::string stripTick(const std::string& cell) {
    const std::string c = py::strip(cell);
    if (c.size() >= 2 && c.front() == '`' && c.back() == '`' && c.find('`', 1) == c.size() - 1)
        return py::strip(c.substr(1, c.size() - 2));
    return c;
}

fs::path resolved(const fs::path& p) {
    std::error_code ec;
    auto r = fs::weakly_canonical(fs::absolute(p, ec), ec);
    if (ec) r = fs::absolute(p, ec).lexically_normal();
    return r;
}

std::string pathKey(const fs::path& p) { return ux::pyLower(utf8(p)); }

// ---------------------------------------------------------------------------------------------- guide configuration
using ExtraRule = std::function<Findings(const std::string&, Repo&)>;
using Mutation = std::function<std::string(const std::string&)>;

struct Guide {
    std::string name;
    std::string path;
    std::string part;  // the `## ` heading the former page is folded under in `path` (folded_doc.h)
    std::vector<std::string> sections;
    int minFacts = 0;
    std::vector<std::string> requiredCodes;
    std::vector<ExtraRule> extra;
    std::vector<std::pair<std::string, Mutation>> mutations;
};

// The blanket phrase list of the provider privacy check (tools/repo_check/checks/provider_privacy.cpp; keep both lists
// identical), used when the root holds that check (the repository); otherwise the minimal list (planted roots), as the
// former scripts/guide_facts_check.py did.
const std::vector<std::string> kBlanket = {
    "zero retention", "zero data retention", "zero-retention", "zero-data-retention", "never stored",
    "never retained", "never logged", "never kept", "never saved", "fully private", "completely private",
    "100% private", "totally private", "entirely private", "private by design", "guaranteed privacy",
    "privacy guaranteed", "guaranteed private", "no data leaves", "no data ever leaves", "nothing leaves",
    "never leaves", "nothing is stored", "nothing is retained", "nothing is kept", "stays on this computer",
    "stay on this computer", "stays on your computer", "stay on your computer", "stays local", "stay local",
    "stays on the device", "stay on the device", "not used for training"};
const std::vector<std::string> kFallbackBlanket = {"zero retention", "never stored", "fully private", "never leaves",
                                                   "stays on this computer"};

const std::vector<std::string> kFactHeader = {"Claim", "File", "Symbol", "Test", "Code"};
const std::vector<std::string> kPathPrefixes = {"src/", "include/", "tests/", "scripts/", "docs/", "specs/", ".autonomy/"};

// ---- MG-576: privacy and security guide
const char* kRegister = "docs/architecture/threat-register.json";
const std::vector<std::string> kThreatHeader = {"Threat", "What could go wrong", "Tests"};
const std::vector<std::string> kRequiredOldThreats = {"T09", "T10", "T11", "T25"};
const int kRound3FirstThreat = 26;
const std::vector<std::string> kRetentionPromises = {
    "permanently deleted", "permanently erased", "completely erased", "cannot be recovered", "no copies remain",
    "no copy remains", "gone forever", "securely erased", "erased everywhere", "deleted everywhere"};
const std::vector<std::string> kRetentionQualifiers = {"not", "can remain", "may remain", "cannot reach"};

Findings threatRule(const std::string& text, Repo& repo) {
    Findings f;
    std::map<std::string, std::set<std::string>> testsOf;
    std::vector<std::string> threatOrder;
    try {
        const auto& raw = repo.text(kRegister);
        const auto reg = py::loads(raw ? *raw : std::string());
        if (!reg) return {{0, "threat", std::string(kRegister) + " unreadable"}};
        const auto threats = reg->isObj() ? reg->get("threats", py::Value::array({})) : py::Value::array({});
        for (const auto& t : threats.items()) {
            std::set<std::string> tests;
            const py::Value mitigations = t.get("mitigations", py::Value::array({}));
            for (const auto& m : mitigations.items()) {
                const py::Value mtests = m.get("tests", py::Value::array({}));
                for (const auto& x : mtests.items()) tests.insert(x.str());
            }
            const std::string id = t["id"].str();
            if (!testsOf.count(id)) threatOrder.push_back(id);
            testsOf[id] = std::move(tests);
        }
    } catch (const std::exception&) {
        return {{0, "threat", std::string(kRegister) + " unreadable"}};
    }
    const auto table = sectionTable(splitLines(text), "## Threat model alignment");
    if (!table.hasHeader || table.header != kThreatHeader)
        return {{0, "threat", "threat table header " + reprHeader(table) + " != " + ux::pyReprList(kThreatHeader)}};
    std::set<std::string> seen;
    for (const auto& [ln, cells] : table.rows) {
        if (cells.size() != 3) {
            f.push_back({ln, "threat", "threat row needs 3 cells"});
            continue;
        }
        const std::string tid = stripChars(cells[0], "` ");
        seen.insert(tid);
        const auto it = testsOf.find(tid);
        if (it == testsOf.end()) {
            f.push_back({ln, "threat", tid + " is not in " + kRegister});
            continue;
        }
        const auto cited = ticks(cells[2]);
        if (cited.empty()) f.push_back({ln, "threat", tid + " cites no test"});
        for (const auto& test : cited)
            if (!it->second.count(test)) f.push_back({ln, "threat", test + " is not a register test of " + tid});
    }
    std::set<std::string> required(kRequiredOldThreats.begin(), kRequiredOldThreats.end());
    static const std::regex tnum("T[0-9]+");
    for (const auto& id : threatOrder)
        if (std::regex_match(id, tnum) && std::stoll(id.substr(1)) >= kRound3FirstThreat) required.insert(id);
    for (const auto& tid : required)
        if (!seen.count(tid)) f.push_back({0, "threat", "register threat " + tid + " has no row in the threat table"});
    return f;
}

Findings retentionRule(const std::string& text, Repo&) {
    Findings f;
    std::vector<std::regex> quals;
    for (const auto& q : kRetentionQualifiers) quals.emplace_back("\\b" + Repo::escapeRegex(q) + "\\b");
    int i = 0;
    for (const auto& ln : splitLines(text)) {
        ++i;
        const std::string low = pyLowerText(ln);
        for (const auto& p : kRetentionPromises) {
            if (low.find(p) == std::string::npos) continue;
            const bool qualified = std::any_of(quals.begin(), quals.end(), [&](const std::regex& r) { return std::regex_search(low, r); });
            if (!qualified) f.push_back({i, "retention", "retention promise '" + p + "' without a qualifier"});
        }
    }
    return f;
}

std::string dropThreatRow(const std::string& text, const std::string& tid) {
    std::vector<std::string> out;
    for (const auto& ln : splitLines(text))
        if (ln.rfind("| " + tid + " |", 0) != 0) out.push_back(ln);
    return joinLf(out) + "\n";
}

std::string rebuildRow(const std::string& ln, std::size_t col, const std::string& value) {
    auto cells = a11y::cells(py::strip(ln));
    if (col < cells.size()) cells[col] = value;
    return "| " + ux::join(cells, " | ") + " |";
}

std::string replaceThreatCell(const std::string& text, const std::string& tid, std::size_t col, const std::string& value) {
    std::vector<std::string> out;
    for (auto ln : splitLines(text)) {
        if (ln.rfind("| " + tid + " |", 0) == 0) ln = rebuildRow(ln, col, value);
        out.push_back(ln);
    }
    return joinLf(out) + "\n";
}

// ---- MG-577: developer architecture guide
const char* kRulesFile = "docs/architecture/dependency-rules.json";
const std::vector<std::pair<std::string, std::string>> kRuleKinds = {
    {"include_rules", "include"}, {"link_rules", "link"}, {"construct_rules", "construct"}};
const std::vector<std::string> kDepHeader = {"Rule", "Kind", "ADR", "What it forbids"};
const std::vector<std::string> kAdrHeader = {"ADR", "Decision"};
// Owner decision 97 (phase 2 wave 1): the ADR page (decisions_page.h) and the full copies of the three guides checked
// here are folded into the kept pages (ai-composer and privacy-security into docs/guides/, developer-architecture into
// docs/architecture/README.md), each under one "## Reference: ..." heading; the checks read that part (folded_doc.h).
const std::string kRound3AdrDir = "docs/lab/engineering/rounds/round3/adr";
const std::vector<std::string> kArchRequiredNames = {"core-no-qt", "core-links-no-qt", "workspace-writes-service-only",
                                                     "workspace-open-hosts-only", "governance.architecture",
                                                     "governance.edit_paths"};

Findings dependencyRule(const std::string& text, Repo& repo) {
    Findings f;
    std::map<std::string, std::pair<std::string, std::string>> want;
    try {
        const auto& raw = repo.text(kRulesFile);
        const auto rules = py::loads(raw ? *raw : std::string());
        if (!rules) return {{0, "dependency", std::string(kRulesFile) + " unreadable"}};
        for (const auto& [key, kind] : kRuleKinds)
        {
            const py::Value list = rules->get(key, py::Value::array({}));
            for (const auto& r : list.items()) want[r["id"].str()] = {kind, py::cpPrefix(r["adr"].str(), 4)};
        }
    } catch (const std::exception&) {
        return {{0, "dependency", std::string(kRulesFile) + " unreadable"}};
    }
    const auto table = sectionTable(splitLines(text), "## Dependency rules");
    if (!table.hasHeader || table.header != kDepHeader)
        return {{0, "dependency", "dependency table header " + reprHeader(table) + " != " + ux::pyReprList(kDepHeader)}};
    std::set<std::string> seen;
    static const std::regex adrRe(R"(\bADR ([0-9]{4})\b)");
    for (const auto& [ln, cells] : table.rows) {
        if (cells.size() != 4) {
            f.push_back({ln, "dependency", "rule row needs 4 cells"});
            continue;
        }
        const std::string rid = stripChars(cells[0], "` "), kind = stripChars(cells[1], "` "), adr = cells[2];
        seen.insert(rid);
        const auto it = want.find(rid);
        if (it == want.end()) {
            f.push_back({ln, "dependency", "'" + rid + "' is not a rule in " + kRulesFile});
            continue;
        }
        if (kind != it->second.first)
            f.push_back({ln, "dependency", "'" + rid + "' is a " + it->second.first + " rule, not '" + kind + "'"});
        std::smatch m;
        if (!std::regex_search(adr, m, adrRe) || m[1].str() != it->second.second)
            f.push_back({ln, "dependency", "'" + rid + "' belongs to ADR " + it->second.second + ", not '" + adr + "'"});
    }
    for (const auto& [rid, _] : want)
        if (!seen.count(rid)) f.push_back({0, "dependency", "rule '" + rid + "' of " + kRulesFile + " has no row"});
    for (const auto& name : kArchRequiredNames)
        if (text.find(name) == std::string::npos) f.push_back({0, "dependency", "the guide must name '" + name + "'"});
    return f;
}

Findings adrIndexRule(const std::string& text, Repo& repo) {
    Findings f;
    const auto table = sectionTable(splitLines(text), "## ADR index");
    if (!table.hasHeader || table.header != kAdrHeader)
        return {{0, "adr-index", "ADR index header " + reprHeader(table) + " != " + ux::pyReprList(kAdrHeader)}};
    const fs::path base = resolved(repo.root() / "docs" / "architecture");
    std::set<std::string> linked;
    std::set<std::string> anchors;  // the link ends of the decision page that the rows use
    const std::string page = pathKey(resolved(repo.root() / pathFromUtf8(decisions::kPage)));
    for (const auto& [_, cells] : table.rows)
        for (const auto& target : links(ux::join(cells, " | "))) {
            const auto hash = target.find('#');
            // A bare #anchor points into the guide's own page: the developer architecture guide is folded into the
            // decisions page (owner decision 97, phase 2 wave 1).
            const std::string key =
                hash == 0 ? page : pathKey(resolved(base / pathFromUtf8(target.substr(0, hash))));
            linked.insert(key);
            if (key == page && hash != std::string::npos) anchors.insert(target.substr(hash + 1));
        }
    const auto& text0 = repo.text(decisions::kPage);
    const auto decided = decisions::read(text0 ? *text0 : std::string());
    const auto& records = decided.records;
    if (!decided.partFound && text0 && !text0->empty())
        f.push_back({0, "adr-index", folded::missingPart(decisions::kPage, decisions::kPart)});
    if (records.empty()) f.push_back({0, "adr-index", std::string(decisions::kPage) + " has no decisions"});
    for (const auto& [name, record] : records)
        if (const std::string anchor = decisions::headingAnchor(record); !anchors.count(anchor))
            f.push_back({0, "adr-index", "decision " + name + " is not linked from the ADR index (expected #" + anchor + ")"});
    std::vector<fs::path> found;
    std::error_code ec;
    for (fs::directory_iterator it(repo.root() / pathFromUtf8(kRound3AdrDir), ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file() && pySuffix(utf8(it->path())) == ".md") found.push_back(it->path());
    std::sort(found.begin(), found.end());
    for (const auto& p : found)
        if (!linked.count(pathKey(resolved(p))))
            f.push_back({0, "adr-index", relPosix(repo.root(), p) + " is not linked from the ADR index"});
    return f;
}

std::string dropRowStarting(const std::string& text, const std::string& prefix) {
    std::vector<std::string> out;
    for (const auto& ln : splitLines(text))
        if (ln.rfind(prefix, 0) != 0) out.push_back(ln);
    return joinLf(out) + "\n";
}

std::string firstDepRowCell(const std::string& text, std::size_t col, const std::string& value) {
    std::vector<std::string> out;
    bool done = false, inDep = false;
    for (auto ln : splitLines(text)) {
        if (ln.rfind("## ", 0) == 0) inDep = py::strip(ln) == "## Dependency rules";
        if (inDep && !done && ln.rfind("| `", 0) == 0) {
            ln = rebuildRow(ln, col, value);
            done = true;
        }
        out.push_back(ln);
    }
    return joinLf(out) + "\n";
}

const std::vector<Guide>& guides() {
    static const std::vector<Guide> g = [] {
        std::vector<Guide> v;
        v.push_back(Guide{"ai-composer", "docs/guides/ai-composer.md", "## Reference: AI composer guide (MG-575)",
                          {"## Local or cloud", "## Two composer surfaces", "## Modes", "## Routing roles to providers",
                           "## Task map", "## Consent", "## Cost", "## What is saved and when", "## Interrupted work",
                           "## What real runs have shown", "## Limitations", "## Related guides", "## Source facts"},
                          30,
                          {"budget.persistent_refused", "budget.persistent_unavailable", "ws.toolloop.confirmation",
                           "ws.toolloop.not_permitted", "payload.mismatch", "factory.consent_missing"},
                          {},
                          {}});
        v.push_back(Guide{"privacy-security", "docs/guides/privacy-security.md", "## Reference: Privacy and security guide (MG-576)",
                          {"## Provider data flow", "## What is sent and what is not", "## Transcripts and retention",
                           "## Archives, backups and exports", "## Credentials", "## Audit records",
                           "## Threat model alignment", "## Limitations", "## Related documents", "## Source facts"},
                          30,
                          {"privacy.raw_media", "privacy.text_too_long", "payload.mismatch", "response.injection", "response.unexpected_tool",
                           "consent.revoked", "net.offline"},
                          {threatRule, retentionRule},
                          {{"threat", [](const std::string& t) { return replaceFirst(t, "| T26 |", "| T99 |"); }},
                           {"threat", [](const std::string& t) { return replaceThreatCell(t, "T27", 2, "`core.not_a_register_test_mg576`"); }},
                           {"threat", [](const std::string& t) { return dropThreatRow(t, "T28"); }},
                           {"retention", [](const std::string& t) { return t + "\nDeleted transcripts are permanently deleted.\n"; }}}});
        v.push_back(Guide{"developer-architecture", "docs/architecture/README.md", "## Reference: Developer architecture guide (MG-577)",
                          {"## Layers", "## The one authority: the workspace service", "## Command bus", "## State graphs",
                           "## Render backends", "## Extension contracts", "## Dependency rules", "## ADR index",
                           "## Limitations", "## Related documents", "## Source facts"},
                          30,
                          {"ws.service.stale", "ws.queue.full", "ws.command.unknown", "factory.consent_missing",
                           "jobs.queue.full"},
                          {dependencyRule, adrIndexRule},
                          {{"dependency", [](const std::string& t) { return dropRowStarting(t, "| `core-no-network` |"); }},
                           {"dependency", [](const std::string& t) { return firstDepRowCell(t, 0, "`no-such-rule-mg577`"); }},
                           {"dependency", [](const std::string& t) { return firstDepRowCell(t, 2, "ADR 0005"); }},
                           {"dependency", [](const std::string& t) { return firstDepRowCell(t, 1, "construct"); }},
                           {"adr-index", [](const std::string& t) { return dropRowStarting(t, "| ADR 0004 |"); }},
                           // the digits are right, the rest of the link is not
                           {"adr-index", [](const std::string& t) {
                                return replaceFirst(t, "#adr-0002-mgl-lives-in-the-core", "#adr-0002-mgl-in-the-core");
                            }}}});
        return v;
    }();
    return g;
}

const Guide* findGuide(const std::string& name) {
    for (const auto& g : guides())
        if (g.name == name) return &g;
    return nullptr;
}

// ---------------------------------------------------------------------------------------------- the check
struct Stats {
    int facts = 0;
    std::size_t codes = 0;
    int links = 0;
    int paths = 0;
};

Table factRows(const std::vector<std::string>& lines) { return sectionTable(lines, "## Source facts"); }

Findings checkGuide(const Guide& cfg, const std::string& text, Repo& repo, Stats* stats) {
    Findings findings;
    auto err = [&](int line, const std::string& cls, const std::string& detail) { findings.push_back({line, cls, detail}); };
    const auto lines = splitLines(text);
    std::set<std::string> present;
    for (const auto& ln : lines)
        if (ln.rfind("## ", 0) == 0) present.insert(py::strip(ln));
    for (const auto& sec : cfg.sections)
        if (!present.count(sec)) err(0, "section", "missing heading '" + sec + "'");

    // fact_rows: a missing section and a section without a table both give "no table".
    bool sectionFound = false;
    for (const auto& ln : lines)
        if (py::strip(ln) == "## Source facts") sectionFound = true;
    const auto table = factRows(lines);
    std::set<std::string> codesSeen;
    int nfacts = 0;
    if (!sectionFound || !table.hasHeader) {
        err(0, "facts", "no '## Source facts' table");
    } else if (table.header != kFactHeader) {
        err(0, "facts", "facts header " + ux::pyReprList(table.header) + " != " + ux::pyReprList(kFactHeader));
    } else {
        for (const auto& [ln, cells] : table.rows) {
            if (cells.size() != 5) {
                err(ln, "facts", "row has " + std::to_string(cells.size()) + " cells, expected 5");
                continue;
            }
            const std::string claim = cells[0], f = stripTick(cells[1]), sym = stripTick(cells[2]),
                              test = stripTick(cells[3]), code = stripTick(cells[4]);
            ++nfacts;
            if (claim.empty()) err(ln, "facts", "empty claim");
            const auto& t = repo.text(f);
            if (!t) err(ln, "file", "'" + f + "' does not exist");
            else if (sym.empty() || t->find(sym) == std::string::npos) err(ln, "symbol", "'" + sym + "' not found in " + f);
            if (test.empty() || !repo.testExists(test)) err(ln, "test", "'" + test + "' is not a registered test or file::function");
            if (!code.empty() && code != "-") {
                std::size_t start = 0;
                while (true) {
                    const auto comma = code.find(',', start);
                    const std::string c = stripChars(py::strip(code.substr(start, comma == std::string::npos ? std::string::npos : comma - start)), "`");
                    codesSeen.insert(c);
                    if (!repo.literals().count(c)) err(ln, "code", "'" + c + "' is not a string literal in src/ or include/");
                    if (comma == std::string::npos) break;
                    start = comma + 1;
                }
            }
        }
        if (nfacts < cfg.minFacts)
            err(0, "facts", std::to_string(nfacts) + " facts, at least " + std::to_string(cfg.minFacts) + " required");
    }
    for (const auto& c : cfg.requiredCodes)
        if (!codesSeen.count(c)) err(0, "required-code", "'" + c + "' must appear in the Code column");

    static const std::regex schemeRe("^[a-z][a-z0-9+.-]*:", std::regex::icase);
    static const std::regex adrRe(R"(\bADR (R3-)?([0-9]{4})\b)");
    static const std::regex emailRe(R"([A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,})");
    static const std::regex profileRe(std::string(R"([A-Za-z]:[\\/])") + "[Uu]" + R"(sers[\\/]|/)" + "ho" +
                                      R"(me/[a-z]|/)" + "Us" + R"(ers/[A-Za-z])");
    static const std::regex keyRe(std::string("sk") + R"(-ant-[A-Za-z0-9]{3,}-[A-Za-z0-9_-]{20,})");
    static const std::regex attribRe(R"(\b(states?|stated|says|said|calls|according to|describes|documents)\b|")",
                                     std::regex::icase);
    static const std::vector<std::string> wording = {std::string("pat") + "ent", std::string("ip ") + "policy"};
    std::error_code blanketEc;
    const auto& blanket =
        fs::is_regular_file(repo.root() / "tools" / "repo_check" / "checks" / "provider_privacy.cpp", blanketEc)
            ? kBlanket
            : kFallbackBlanket;
    const fs::path rootResolved = resolved(repo.root());
    const fs::path guideDir = (repo.root() / pathFromUtf8(cfg.path)).parent_path();
    bool inFence = false;
    int paths = 0, nlinks = 0;
    int i = 0;
    for (const auto& ln : lines) {
        ++i;
        std::size_t lead = 0;
        while (lead < ln.size() && isPySpace(ln[lead])) ++lead;
        if (ln.compare(lead, 3, "```") == 0) {
            inFence = !inFence;
            continue;
        }
        const std::string low = pyLowerText(ln);
        for (auto tok : ticks(ln)) {
            tok = py::strip(tok);
            std::string p = tok.substr(0, tok.find("::"));
            const bool prefixed = std::any_of(kPathPrefixes.begin(), kPathPrefixes.end(),
                                              [&](const std::string& pre) { return p.rfind(pre, 0) == 0; });
            if (prefixed && p.find_first_of("*?<> {}") == std::string::npos) {
                ++paths;
                while (!p.empty() && p.back() == '/') p.pop_back();
                if (!repo.exists(p) && !localEvidenceAbsent(repo.root(), p)) err(i, "path", "'" + p + "' does not exist");
            }
        }
        if (!inFence) {
            for (const auto& target : links(ln)) {
                if (std::regex_search(target, schemeRe)) continue;
                ++nlinks;
                const auto hash = target.find('#');
                const std::string filePart = target.substr(0, hash);
                const std::string anchor = hash == std::string::npos ? std::string() : target.substr(hash + 1);
                const fs::path tgt = filePart.empty() ? resolved(repo.root() / pathFromUtf8(cfg.path))
                                                      : resolved(guideDir / pathFromUtf8(filePart));
                const fs::path relp = tgt.lexically_relative(rootResolved);
                const std::string relStr = utf8(relp);
                if (relp.empty() || relStr == ".." || relStr.rfind("../", 0) == 0 || relp.is_absolute()) {
                    err(i, "link", "'" + target + "' leaves the repository");
                    continue;
                }
                std::error_code ec;
                if (!filePart.empty() && !fs::exists(tgt, ec)) {
                    err(i, "link", "'" + target + "' does not resolve");
                    continue;
                }
                if (!anchor.empty() && ux::endsWith(relStr, ".md")) {
                    // The guide's own page: the whole kept page around the checked text, and the text itself.
                    std::optional<std::string> ttext = repo.text(relStr);
                    if (relStr == cfg.path) ttext = ttext.value_or(std::string()) + "\n" + text;
                    if (!ttext || !headings(*ttext).count(anchor))
                        err(i, "link", "anchor '#" + anchor + "' not found in " + relStr);
                }
            }
        }
        for (std::sregex_iterator m(ln.begin(), ln.end(), adrRe), e; m != e; ++m) {
            const bool r3 = (*m)[1].matched;
            const std::string num = (*m)[2].str();
            bool found = false;
            if (r3) {
                std::error_code ec;
                for (fs::directory_iterator it(repo.root() / pathFromUtf8(kRound3AdrDir), ec), end; !ec && it != end; it.increment(ec)) {
                    const std::string name = utf8(it->path().filename());
                    if (name.rfind(num + "-", 0) == 0 && ux::endsWith(name, ".md")) found = true;
                }
            } else {
                const auto& text0 = repo.text(decisions::kPage);
                const auto records = decisions::read(text0 ? *text0 : std::string()).records;
                const auto it = records.lower_bound(num + "-");
                found = it != records.end() && it->first.compare(0, 5, num + "-") == 0;
            }
            if (!found)
                err(i, "adr", "ADR " + std::string(r3 ? "R3-" : "") + num + " is not in " + (r3 ? kRound3AdrDir : std::string(decisions::kPage)));
        }
        for (const auto& phrase : blanket)
            if (low.find(phrase) != std::string::npos && !std::regex_search(ln, attribRe))
                err(i, "claim", "blanket claim '" + phrase + "' not attributed to a provider");
        if (std::regex_search(ln, emailRe) || std::regex_search(ln, profileRe) || std::regex_search(ln, keyRe))
            err(i, "secret", "e-mail address, user-profile path or key-shaped text");
        for (const auto& w : wording)
            if (low.find(w) != std::string::npos) err(i, "wording", "word excluded by the repository wording policy");
    }
    for (const auto& extra : cfg.extra) {
        auto more = extra(text, repo);
        findings.insert(findings.end(), more.begin(), more.end());
    }
    if (stats) *stats = Stats{nfacts, codesSeen.size(), nlinks, paths};
    return findings;
}

// ---------------------------------------------------------------------------------------------- mutations
std::string replaceFact(const std::string& text, std::size_t col, const std::string& value) {
    auto lines = splitLines(text);
    const auto table = factRows(lines);
    if (table.rows.empty()) return text;
    const auto& [ln, cells0] = table.rows.front();
    auto cells = cells0;
    if (col < cells.size()) cells[col] = value;
    lines[static_cast<std::size_t>(ln) - 1] = "| " + ux::join(cells, " | ") + " |";
    return joinLf(lines) + "\n";
}

std::string dropCode(const std::string& text, const std::string& code) {
    std::vector<std::string> out;
    for (const auto& ln : splitLines(text)) {
        if (ln.rfind("|", 0) == 0 && ln.find("`" + code + "`") != std::string::npos) continue;
        out.push_back(ln);
    }
    return joinLf(out) + "\n";
}

std::vector<std::pair<std::string, std::string>> mutations(const Guide& cfg, const std::string& text) {
    std::vector<std::pair<std::string, std::string>> out;
    out.emplace_back("section", replaceFirst(text, cfg.sections.front() + "\n", "## Renamed section\n"));
    out.emplace_back("file", replaceFact(text, 1, "`src/does_not_exist_mg575.cpp`"));
    out.emplace_back("symbol", replaceFact(text, 2, "`noSuchSymbolMg575`"));
    out.emplace_back("test", replaceFact(text, 3, "`core.no_such_test_mg575`"));
    out.emplace_back("code", replaceFact(text, 4, "`no.such_code_mg575`"));
    out.emplace_back("required-code", dropCode(text, cfg.requiredCodes.front()));
    out.emplace_back("path", text + "\nSee `src/no_such_dir_mg575/file.cpp`.\n");
    out.emplace_back("link", text + "\nSee [missing](no-such-guide-mg575.md).\n");
    out.emplace_back("adr", text + "\nAs ADR 0999 decides.\n");
    out.emplace_back("claim", text + "\nYour music is fully private.\n");
    out.emplace_back("secret", text + "\nContact someone" + "@" + "example.com.\n");
    out.emplace_back("wording", text + "\nA " + "pat" + "ent note.\n");
    for (const auto& [cls, mut] : cfg.mutations) out.emplace_back(cls, mut(text));
    return out;
}

// The checked text: the part of the kept page that holds the former guide page. Unreadable file or missing part:
// nullopt, with the reason in *why.
std::optional<std::string> guideText(Repo& repo, const Guide& cfg, std::string* why = nullptr) {
    const auto& text = repo.text(cfg.path);
    if (!text) {
        if (why) *why = cfg.path + ": guide unreadable";
        return std::nullopt;
    }
    auto part = folded::foldedPart(*text, cfg.part, folded::Form::Kept);
    if (!part && why) *why = folded::missingPart(cfg.path, cfg.part);
    return part;
}

// ---------------------------------------------------------------------------------------------- entry points
int runGuide(const Context& ctx, const std::string& name, const std::optional<fs::path>& textFile) {
    const Guide* cfg = findGuide(name);
    if (!cfg) {
        std::cout << "unknown guide '" << name << "'; known: ai-composer, developer-architecture, privacy-security\n";
        return kExitError;
    }
    Repo repo(ctx.root, ctx.files);
    std::string why = cfg->path + ": guide unreadable";
    // An explicit --text file is a planted page in the page's own form: read whole.
    const auto text = textFile ? ux::readUniversal(*textFile) : guideText(repo, *cfg, &why);
    if (!text) {
        std::cout << "ERROR " << why << "\n";
        return kExitError;
    }
    Stats st;
    const auto findings = checkGuide(*cfg, *text, repo, &st);
    for (const auto& f : findings) std::cout << "ERROR " << cfg->path << ":" << f.line << " " << f.cls << ": " << f.detail << "\n";
    if (!findings.empty()) {
        std::cout << "guide facts " << name << ": " << findings.size() << " defects\n";
        return kExitDefects;
    }
    std::cout << "guide facts " << name << ": OK (" << st.facts << " facts, " << st.codes << " codes, " << st.links
              << " links, " << st.paths << " paths)\n";
    return kExitOk;
}

int writePlants(const Context& ctx, const fs::path& dir) {
    Repo repo(ctx.root, ctx.files);
    int n = 0;
    for (const auto& cfg : guides()) {
        std::string why;
        const auto text = guideText(repo, cfg, &why);
        if (!text) {
            std::cout << "ERROR " << why << "\n";
            return kExitError;
        }
        int k = 0;
        for (const auto& [cls, mutated] : mutations(cfg, *text)) {
            char idx[8];
            std::snprintf(idx, sizeof idx, "%02d", ++k);
            ux::writeLf(dir / pathFromUtf8(cfg.name + "-" + idx + "-" + cls + ".md"), mutated);
            ++n;
        }
    }
    std::cout << "guide-facts: " << n << " planted texts written to " << utf8(dir) << "\n";
    return kExitOk;
}

int run(const Context& ctx) {
    std::optional<std::string> guide;
    std::optional<fs::path> textFile, plant;
    for (std::size_t k = 0; k < ctx.args.size(); ++k) {
        const std::string& a = ctx.args[k];
        if (k + 1 < ctx.args.size() && a == "--guide") guide = ctx.args[++k];
        else if (k + 1 < ctx.args.size() && a == "--text") textFile = pathFromUtf8(ctx.args[++k]);
        else if (k + 1 < ctx.args.size() && a == "--plant") plant = pathFromUtf8(ctx.args[++k]);
    }
    if (plant) return writePlants(ctx, *plant);
    if (!guide) {
        std::cout << "usage: mg_repo_check guide-facts --guide NAME [--root DIR] [--text FILE] | --self-test | --plant DIR\n";
        return kExitError;
    }
    return runGuide(ctx, *guide, textFile);
}

void selfTest(Cases& c, const Context& ctx) {
    Repo repo(ctx.root, ctx.files);
    int total = 0;
    std::vector<std::string> missed;
    for (const auto& cfg : guides()) {
        std::string why;
        const auto text = guideText(repo, cfg, &why);
        if (!text) {
            std::cout << "MISSED " << cfg.name << ": " << why << "\n";
            c.expect(cfg.name + " readable", false, why);
            return;
        }
        const auto base = checkGuide(cfg, *text, repo, nullptr);
        if (!base.empty()) {
            std::cout << "MISSED " << cfg.name << ": live guide not clean (" << base.size() << " findings)\n";
            c.expect(cfg.name + " clean", false, "live guide not clean");
            return;
        }
        c.expect(cfg.name + " clean", true);
        for (const auto& [cls, mutated] : mutations(cfg, *text)) {
            ++total;
            const auto found = checkGuide(cfg, mutated, repo, nullptr);
            const bool hit = std::any_of(found.begin(), found.end(), [&](const Finding& f) { return f.cls == cls; });
            if (!hit) missed.push_back(cfg.name + ":" + cls);
            c.expect(cfg.name + ":" + cls + "#" + std::to_string(total), hit, "planted defect not detected");
        }
    }
    {  // the page of decisions is empty: every row of the index links to nothing
        ++total;
        Repo emptied(ctx.root, ctx.files);
        const Guide& guide = *findGuide("developer-architecture");
        const std::string text = *guideText(repo, guide);
        emptied.setText(decisions::kPage, "");
        const auto found = checkGuide(guide, text, emptied, nullptr);
        const bool hit = std::any_of(found.begin(), found.end(), [](const Finding& f) {
            return f.cls == "adr-index" && f.detail.find("has no decisions") != std::string::npos;
        });
        if (!hit) missed.push_back("developer-architecture:empty decisions page");
        c.expect("empty decisions page", hit, "planted defect not detected");
    }
    {  // the folded guide's heading is renamed: a named defect, never the whole kept page (owner decision 97, M1)
        ++total;
        Repo renamed(ctx.root, ctx.files);
        const Guide& guide = *findGuide("ai-composer");
        std::string page = repo.text(guide.path).value_or(std::string());
        const auto at = page.find(guide.part);
        if (at != std::string::npos) page.replace(at, guide.part.size(), "## Reference: AI composer guide (renamed)");
        renamed.setText(guide.path, page);
        std::string why;
        const bool hit = !guideText(renamed, guide, &why) && why.find("FOLDED-PART-MISSING") != std::string::npos;
        if (!hit) missed.push_back("ai-composer:renamed folded heading");
        c.expect("renamed folded heading", hit, "planted defect not detected");
    }
    for (const auto& m : missed) std::cout << "MISSED " << m << "\n";
    if (missed.empty()) std::cout << "guide facts selftest: all " << total << " defects detected\n";
}

}  // namespace

MG_REPO_CHECK(guide_facts, "guide-facts", "MG-575..577 Round 3 guide facts (source facts, paths, links, ADRs, claims)",
              run, selfTest);

}  // namespace mg::repo_check
