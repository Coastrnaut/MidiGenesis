// release-docs (CTest governance.release_docs, governance.release_docs_negative; MG-579, batch R6-277 / MG-853, was
// scripts/release_docs_check.py in its MG-865 version with the cmake/owner/ scripts).
//
// Checks docs/lab/engineering/release/packaging.md and README.md against the build files, the ledger and the owner
// scripts:
//   QT   the Qt module table (`| Qt6::<Module> | shipped/optional/test-only | ...`) equals the modules the build
//        requests: cmake/MidiGenesisQt.cmake MG_QT_COMPONENTS (Test is test-only, the rest shipped), QUIET
//        find_package components under src/ (optional) and under tests/ (test-only)
//   OD   owner decisions OD-1..OD-5 each stated with their recorded words
//   OWN  a separate "## Owner-only checks" section; every owner script it names exists; the clean-VM row names
//        docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1; a row's state is owner-pending unless its ledger sub-gate records a pass
//   CLM  no publication claim at all (release hold OD-4); no clean-VM/clean-machine or MIDI device success claim
//        unless the matching ledger real-validation sub-gate is pass; negated or pending sentences are not claims
//   RDM  README: research preview, release hold, links to the packaging document, the release readiness report and
//        the Round 3 guides; none of the stale statements
//   PRV  no e-mail address and no user-profile path in either document
//   mg_repo_check release-docs [--root DIR] [--self-test]
// Exit 0 OK, 1 violations (one 'ERROR <rule> ...' line each), 2 missing input. Portable standard C++20; read-only, no
// process start, no network.
#include <algorithm>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "checks/doc_jobs.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using std::string;
using std::vector;

const char* const kPackaging = "docs/lab/engineering/release/packaging.md";
const char* const kReadme = "README.md";
const char* const kLedger = ".autonomy/ledger.json";
const char* const kQtCmake = "cmake/MidiGenesisQt.cmake";
const char* const kHyperv = "docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1";  // moved from scripts/owner (owner request 2026-12-05, MG-869)
const char* const kRepoUrl = "github.com/Coastrnaut/MidiGenesis";

constexpr auto kI = std::regex::ECMAScript | std::regex::icase;
constexpr auto kS = std::regex::ECMAScript;

struct Missing : std::runtime_error {
    using std::runtime_error::runtime_error;
};

string read(const fs::path& root, const string& rel) {
    const fs::path p = root / pathFromUtf8(rel);
    std::error_code ec;
    bool ok = false;
    const string bytes = docjobs::readBytes(p, &ok);
    if (!fs::is_regular_file(p, ec) || !ok) throw Missing(rel);
    return docjobs::universal(bytes);
}

string lower(string s) {
    for (auto& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

// Python \w+ on ASCII ([A-Za-z0-9_]; bytes >= 0x80 count as word characters).
[[maybe_unused]] bool isWordChar(char c) {
    const auto u = static_cast<unsigned char>(c);
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || u >= 0x80;
}

// [c.strip() for c in r.strip().strip("|").split("|")]
vector<string> cells(const string& row) {
    string s = py::strip(row);
    std::size_t b = 0, e = s.size();
    while (b < e && s[b] == '|') ++b;
    while (e > b && s[e - 1] == '|') --e;
    s = s.substr(b, e - b);
    vector<string> out;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= s.size(); ++i)
        if (i == s.size() || s[i] == '|') {
            out.push_back(py::strip(s.substr(start, i - start)));
            start = i + 1;
        }
    return out;
}

// Qt modules the build requests -> group (shipped, optional, test-only).
std::map<string, string> buildModules(const fs::path& root) {
    const string text = read(root, kQtCmake);
    static const std::regex comps(R"(set\(MG_QT_COMPONENTS([^)]*)\))", kS);
    std::smatch m;
    if (!std::regex_search(text, m, comps)) throw Missing(string(kQtCmake) + " (MG_QT_COMPONENTS)");
    std::map<string, string> mods;
    for (const auto& name : py::split(m[1].str())) mods.emplace(name, name == "Test" ? "test-only" : "shipped");
    static const std::regex findQt(R"(find_package\(\s*Qt6\b([^)]*)\))", kS);
    static const std::regex compWord(R"([A-Z]\w+)", kS);
    for (const auto& [base, group] : {std::pair<string, string>{"src", "optional"}, {"tests", "test-only"}}) {
        std::error_code ec;
        const fs::path dir = root / base;
        if (!fs::is_directory(dir, ec)) continue;
        vector<fs::path> lists;
        for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
            if (it->is_regular_file(ec) && lower(utf8(it->path().filename())) == "cmakelists.txt") lists.push_back(it->path());
        std::sort(lists.begin(), lists.end());
        for (const auto& cm : lists) {
            const string body = docjobs::decodeReplace(docjobs::universal(docjobs::readBytes(cm)));
            for (std::sregex_iterator it(body.begin(), body.end(), findQt), end; it != end; ++it) {
                const auto words = py::split((*it)[1].str());
                const auto at = std::find(words.begin(), words.end(), "COMPONENTS");
                if (at == words.end()) continue;
                for (auto w = at + 1; w != words.end(); ++w)
                    if (std::regex_match(*w, compWord)) mods.emplace(*w, group);
            }
        }
    }
    return mods;
}

bool subGatePass(const py::Value& ledger, const vector<string>& ids) {
    if (!ledger.isObj()) return false;
    const py::Value* feats = ledger.find("features");
    if (!feats || !feats->isArr()) return false;
    for (const auto& f : feats->items()) {
        if (!f.isObj()) continue;
        const py::Value* id = f.find("id");
        if (!id || !id->isStr() || std::find(ids.begin(), ids.end(), id->str()) == ids.end()) continue;
        const py::Value* rv = f.find("real_validation");
        if (!rv || !rv->isObj()) continue;
        const py::Value* st = rv->find("state");
        if (st && st->isStr() && st->str() == "pass") return true;
    }
    return false;
}

std::optional<string> section(const string& text, const string& heading) {
    vector<string> out;
    bool inside = false;
    for (const auto& ln : splitLines(text)) {
        if (py::strip(ln) == heading) {
            inside = true;
            continue;
        }
        if (inside && ln.rfind("## ", 0) == 0) break;
        if (inside) out.push_back(ln);
    }
    if (!inside) return std::nullopt;
    return docjobs::join(out, "\n");
}

std::optional<string> odText(const string& text, const string& od) {
    const auto lines = splitLines(text);
    const std::regex start("^\\s*[-*|]\\s*\\*\\*" + od + "\\*\\*", kS);
    static const std::regex bullet(R"(^\s*[-*]\s)", kS);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (!std::regex_search(lines[i], start)) continue;
        vector<string> buf{lines[i]};
        for (std::size_t k = i + 1; k < lines.size(); ++k) {
            const string& nxt = lines[k];
            if (nxt.rfind("  ", 0) == 0 && !py::strip(nxt).empty() && !std::regex_search(nxt, bullet))
                buf.push_back(py::strip(nxt));
            else
                break;
        }
        return docjobs::join(buf, " ");
    }
    return std::nullopt;
}

// for each line (splitlines): re.split(r"(?<=[.;])\s+|\s\|\s", line)
vector<std::pair<int, string>> sentences(const string& text) {
    vector<std::pair<int, string>> out;
    int n = 0;
    for (const auto& ln : splitLines(text)) {
        ++n;
        std::size_t start = 0, i = 0;
        while (i < ln.size()) {
            if (i > 0 && (ln[i - 1] == '.' || ln[i - 1] == ';') && docjobs::isSpace(ln[i])) {
                std::size_t j = i;
                while (j < ln.size() && docjobs::isSpace(ln[j])) ++j;
                out.emplace_back(n, ln.substr(start, i - start));
                start = i = j;
            } else if (docjobs::isSpace(ln[i]) && i + 2 < ln.size() && ln[i + 1] == '|' && docjobs::isSpace(ln[i + 2])) {
                out.emplace_back(n, ln.substr(start, i - start));
                start = i = i + 3;
            } else {
                ++i;
            }
        }
        out.emplace_back(n, ln.substr(start));
    }
    return out;
}

struct Claim {
    string rule;
    std::regex rx;
    vector<string> gates;
};

const vector<Claim>& claims() {
    static const vector<Claim> c = {
        {"publication",
         std::regex(R"(\b(release (is|was|has been) (published|available)|download the (release|binary)|published (a |the )?release|v0\.1\.0 (is|was|has been) released)\b)",
                    kI),
         {}},
        {"clean-vm",
         std::regex(R"(\bclean (windows )?(vm|machine|virtual machine)\b[^.\n|]{0,60}\b(passed|verified|succeeded|confirmed|works)\b|\b(verified|tested|confirmed|passed) on a clean (windows )?(vm|machine)\b)",
                    kI),
         {"MG-123", "MG-135", "MG-299", "MG-579"}},
        {"midi-device", std::regex(R"(\bmidi (input|output) (device|port)s?\b[^.\n|]{0,40}\b(verified|passed|confirmed)\b)", kI),
         {"MG-521", "MG-523"}},
    };
    return c;
}

bool hasEmail(const string& ln) {
    if (ln.find('@') == string::npos) return false;
    static const std::regex email(R"([A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,})", kS);
    return std::regex_search(ln, email);
}

bool hasProfile(const string& ln) {
    const string low = lower(ln);
    for (std::size_t p = low.find(":\\users\\"); p != string::npos; p = low.find(":\\users\\", p + 1))
        if (p > 0 && low[p - 1] >= 'a' && low[p - 1] <= 'z') return true;
    return false;
}

vector<string> check(const fs::path& root) {
    vector<string> errs;
    const string pkg = read(root, kPackaging), rdm = read(root, kReadme);
    string err;
    const auto ledgerOpt = py::loads(read(root, kLedger), &err);
    if (!ledgerOpt) throw Missing(string(kLedger) + " unreadable: " + err);
    const py::Value& ledger = *ledgerOpt;

    // QT
    const auto want = buildModules(root);
    std::map<string, string> have;
    static const std::regex qtRow(R"(^\|\s*`?Qt6::(\w+)`?\s*\|\s*(shipped|optional|test-only)\s*\|)", kS);
    for (const auto& ln : docjobs::splitNl(pkg)) {
        std::smatch m;
        if (!std::regex_search(ln, m, qtRow)) continue;
        if (have.count(m[1].str())) errs.push_back("ERROR QT " + string(kPackaging) + ": Qt6::" + m[1].str() + " listed twice");
        have[m[1].str()] = m[2].str();
    }
    for (const auto& [mod, grp] : want) {
        const auto h = have.find(mod);
        if (h == have.end())
            errs.push_back("ERROR QT " + string(kPackaging) + ": Qt6::" + mod + " (" + grp + ") requested by the build but not documented");
        else if (h->second != grp)
            errs.push_back("ERROR QT " + string(kPackaging) + ": Qt6::" + mod + " documented as " + h->second + ", build says " + grp);
    }
    for (const auto& [mod, grp] : have)
        if (!want.count(mod)) errs.push_back("ERROR QT " + string(kPackaging) + ": Qt6::" + mod + " documented but not requested by the build");

    // OD
    const vector<std::pair<string, vector<string>>> odWords = {{"OD-1", {"written offer", "issue", kRepoUrl}},
                                                               {"OD-2", {"verify, then ship"}},
                                                               {"OD-3", {"generate full page"}},
                                                               {"OD-4", {"hold"}},
                                                               {"OD-5", {"tested example"}}};
    for (const auto& [od, words] : odWords) {
        const auto t = odText(pkg, od);
        if (!t) {
            errs.push_back("ERROR OD " + string(kPackaging) + ": owner decision " + od + " not stated");
            continue;
        }
        for (const auto& w : words)
            if (lower(*t).find(lower(w)) == string::npos) errs.push_back("ERROR OD " + string(kPackaging) + ": " + od + " lacks '" + w + "'");
    }

    // OWN
    const auto own = section(pkg, "## Owner-only checks");
    if (!own) {
        errs.push_back("ERROR OWN " + string(kPackaging) + ": no separate '## Owner-only checks' section");
    } else {
        static const std::regex sepRow(R"(^\|\s*-)", kS);
        vector<string> rows;
        for (const auto& ln : splitLines(*own))
            if (ln.rfind("|", 0) == 0 && !std::regex_search(ln, sepRow)) rows.push_back(ln);
        if (!rows.empty()) rows.erase(rows.begin());
        static const std::regex cleanVm("clean windows vm", kI);
        bool anyClean = false, allHyperv = true;
        for (const auto& r : rows) {
            if (!std::regex_search(cells(r)[0], cleanVm)) continue;
            anyClean = true;
            if (r.find(kHyperv) == string::npos) allHyperv = false;
        }
        if (!anyClean || !allHyperv)
            errs.push_back("ERROR OWN " + string(kPackaging) + ": the clean Windows VM row must name " + kHyperv);
        static const std::regex scriptRef(R"(docs/lab/engineering/owner-tools/[\w./-]+\.ps1|cmake/owner/[\w.-]+\.cmake)", kS);
        static const std::regex gateRef(R"(\bMG-(?:\d{3}|[1-9]\d{3})\b)", kS);  // three or four digits (chore 2026-12-09)
        for (const auto& r : rows) {
            for (std::sregex_iterator it(r.begin(), r.end(), scriptRef), end; it != end; ++it) {
                std::error_code ec;
                if (!fs::is_regular_file(root / pathFromUtf8(it->str()), ec))
                    errs.push_back("ERROR OWN " + string(kPackaging) + ": owner script " + it->str() + " does not exist");
            }
            const auto cs = cells(r);
            const string state = lower(cs.back());
            vector<string> gates;
            for (std::sregex_iterator it(r.begin(), r.end(), gateRef), end; it != end; ++it) gates.push_back(it->str());
            if (state.find("owner-pending") == string::npos && !(!gates.empty() && subGatePass(ledger, gates)))
                errs.push_back("ERROR OWN " + string(kPackaging) + ": row '" + cs.front() + "' state '" + cs.back() +
                               "' is not owner-pending and no ledger sub-gate records a pass");
        }
    }

    // CLM, PRV
    static const std::regex negation(
        R"(\b(not|never|no|pending|until|unless|without|owner-pending|has not|have not|nothing)\b)", kI);
    for (const auto& [rel, text] : {std::pair<string, const string*>{kPackaging, &pkg}, {kReadme, &rdm}}) {
        for (const auto& [lnNo, s] : sentences(*text))
            for (const auto& cl : claims())
                if (std::regex_search(s, cl.rx) && !std::regex_search(s, negation) &&
                    !(!cl.gates.empty() && subGatePass(ledger, cl.gates)))
                    errs.push_back("ERROR CLM " + rel + ":" + std::to_string(lnNo) + ": unsupported " + cl.rule +
                                   " claim: " + py::cpPrefix(py::strip(s), 120));
        int n = 0;
        for (const auto& ln : splitLines(*text)) {
            ++n;
            if (hasEmail(ln)) errs.push_back("ERROR PRV " + rel + ":" + std::to_string(n) + ": e-mail address");
            if (hasProfile(ln)) errs.push_back("ERROR PRV " + rel + ":" + std::to_string(n) + ": user-profile path");
        }
    }

    // RDM
    static const std::regex preview("research preview", kI);
    static const std::regex hold(R"(\bon hold\b|\bHOLD\b)", kS);
    if (!std::regex_search(rdm, preview)) errs.push_back("ERROR RDM " + string(kReadme) + ": missing research preview statement");
    if (!std::regex_search(rdm, hold)) errs.push_back("ERROR RDM " + string(kReadme) + ": missing release hold statement");
    const vector<string> links = {"docs/lab/engineering/release/packaging.md", "tests/resources/generated/engineering/release/release-readiness.md",
                                  "docs/guides/quickstart.md", "docs/guides/professional.md", "docs/guides/ai-composer.md",
                                  "docs/guides/privacy-security.md",
                                  // RP-186 (owner 2026-12-05): workspace-format.md and developer-architecture.md left the
                                  // public set (lab copies under docs/lab/reference/guides/); README links their public
                                  // successors, the CLI reference (merged workspace CLI) and the architecture overview.
                                  "docs/cli/README.md", "docs/architecture/README.md"};
    for (const auto& link : links)
        if (rdm.find("(" + link) == string::npos) errs.push_back("ERROR RDM " + string(kReadme) + ": missing link to " + link);
    const vector<string> stale = {R"(Studio 2\.0 is planned)", "pending, not implemented", R"(builds and tests every push to main\.)"};
    for (const auto& pat : stale)
        if (std::regex_search(rdm, std::regex(pat, kI)))
            errs.push_back("ERROR RDM " + string(kReadme) + ": stale statement '" + pat + "'");
    if (subGatePass(ledger, {"MG-104", "MG-295"}) && std::regex_search(rdm, std::regex("never observed", kI)))
        errs.push_back("ERROR RDM " + string(kReadme) +
                       ": says the DAW import was never observed, but the ledger records a real DAW import");
    return errs;
}

int run(const Context& ctx) {
    vector<string> errs;
    std::size_t mods = 0;
    try {
        errs = check(ctx.root);
        if (errs.empty()) mods = buildModules(ctx.root).size();
    } catch (const Missing& e) {
        std::cout << "release docs: missing input " << e.what() << "\n";
        return kExitError;
    }
    for (const auto& e : errs) std::cout << e << "\n";
    if (!errs.empty()) {
        std::cout << "release docs: " << errs.size() << " violation(s)\n";
        return kExitDefects;
    }
    std::cout << "release docs: OK (" << mods << " Qt modules match the build, 5 owner decisions, owner-only checks "
                 "separated, README accurate, no publication claim)\n";
    return kExitOk;
}

// ---------------------------------------------------------------------------------------------- self-test

struct Fixture {
    const fs::path& repo;
    fs::path root;
    bool ok = true;  // every mutation applied
    string get(const string& rel) const { return docjobs::readBytes(root / pathFromUtf8(rel)); }
    void put(const string& rel, const string& text) const { docjobs::writeBytes(root / pathFromUtf8(rel), text); }
    void edit(const string& rel, const string& from, const string& to) {
        const string s = get(rel);
        const auto at = s.find(from);
        if (at == string::npos) {
            ok = false;
            return;
        }
        put(rel, s.substr(0, at) + to + s.substr(at + from.size()));
    }
    void replaceAll(const string& rel, const string& from, const string& to, bool icase) {
        const string s = get(rel);
        string out;
        const string ls = icase ? lower(s) : s, lf = icase ? lower(from) : from;
        std::size_t pos = 0, hits = 0;
        for (std::size_t at; (at = ls.find(lf, pos)) != string::npos; pos = at + from.size(), ++hits)
            out += s.substr(pos, at - pos) + to;
        out += s.substr(pos);
        if (!hits) ok = false;
        put(rel, out);
    }
    // re.sub(pattern, repl, s, count=1, flags=re.M) for one line: `lineEdit` returns the new line or nullopt.
    template <class F>
    void editFirstLine(const string& rel, F lineEdit) {
        const string s = get(rel);
        std::size_t start = 0;
        while (start <= s.size()) {
            const auto nl = s.find('\n', start);
            const string line = s.substr(start, nl == string::npos ? string::npos : nl - start);
            if (auto rep = lineEdit(line)) {
                const std::size_t endLine = nl == string::npos ? s.size() : nl;
                put(rel, s.substr(0, start) + *rep + s.substr(endLine));
                return;
            }
            if (nl == string::npos) break;
            start = nl + 1;
        }
        ok = false;
    }
};

vector<string> fixtureFiles(const fs::path& repo) {
    vector<string> files = {kPackaging, kReadme, kLedger, kQtCmake, kHyperv, "cmake/owner/midi_device_check.cmake",
                            "cmake/owner/gpu_console_check.cmake", "src/gui/CMakeLists.txt", "src/qt/CMakeLists.txt",
                            "tests/CMakeLists.txt"};  // src/qt: MG-989 optional Qt6::DBus (Linux)
    // MG-652: test registrations (and their find_package(Qt6 ...) calls) live in per-area lists tests/<area>/CMakeLists.txt
    vector<string> areas;
    std::error_code ec;
    for (fs::directory_iterator it(repo / "tests", ec), end; !ec && it != end; it.increment(ec))
        if (it->is_directory(ec) && fs::is_regular_file(it->path() / "CMakeLists.txt", ec))
            areas.push_back("tests/" + utf8(it->path().filename()) + "/CMakeLists.txt");
    std::sort(areas.begin(), areas.end());
    files.insert(files.end(), areas.begin(), areas.end());
    return files;
}

bool makeFixture(const fs::path& repo, const fs::path& root) {
    bool ok = true;
    for (const auto& rel : fixtureFiles(repo)) {
        bool readOk = false;
        const string bytes = docjobs::readBytes(repo / pathFromUtf8(rel), &readOk);
        ok = readOk && docjobs::writeBytes(root / pathFromUtf8(rel), bytes) && ok;
    }
    return ok;
}

vector<string> checkOrMissing(const fs::path& root, bool* missing) {
    try {
        return check(root);
    } catch (const Missing&) {
        if (missing) *missing = true;
        return {};
    }
}

bool startsWithRule(const vector<string>& errs, const string& rule) {
    for (const auto& e : errs)
        if (e.rfind("ERROR " + rule + " ", 0) == 0) return true;
    return false;
}

struct Case {
    const char* name;
    const char* rule;
    void (*mutate)(Fixture&);
};

const vector<Case>& cases() {
    static const vector<Case> c = {
        {"module missing", "QT",
         [](Fixture& f) {
             f.editFirstLine(kPackaging, [](const string& ln) -> std::optional<string> {
                 static const std::regex rx(R"(^\|\s*`?Qt6::Sql`?\s*\|)", kS);
                 if (!std::regex_search(ln, rx)) return std::nullopt;
                 return string("\x01");  // marker: drop the line and its newline
             });
             f.put(kPackaging, docjobs::replaceAll(f.get(kPackaging), "\x01\n", ""));
         }},
        {"extra module", "QT",
         [](Fixture& f) { f.edit(kPackaging, "| `Qt6::Core` |", "| `Qt6::Quick` | shipped | fixture |\n| `Qt6::Core` |"); }},
        {"wrong group", "QT",
         [](Fixture& f) {
             const string s = f.get(kPackaging);
             static const std::regex rx(R"((`Qt6::OpenGL`\s*\|\s*)optional)", kS);
             const string out = std::regex_replace(s, rx, "$1shipped", std::regex_constants::format_first_only);
             if (out == s) f.ok = false;
             f.put(kPackaging, out);
         }},
        {"build gains module", "QT",
         [](Fixture& f) { f.edit(kQtCmake, "set(MG_QT_COMPONENTS Core", "set(MG_QT_COMPONENTS Core Svg"); }},
        {"OD-1 without issue", "OD",
         [](Fixture& f) { f.edit(kPackaging, "through an issue in the GitHub", "through a letter in the GitHub"); }},
        {"OD-3 without its decision", "OD",
         [](Fixture& f) { f.edit(kPackaging, "**\"Generate full page\"**", "**open**"); }},
        {"OD-4 not hold", "OD",
         [](Fixture& f) {
             f.editFirstLine(kPackaging, [](const string& ln) -> std::optional<string> {
                 const auto od = ln.find("**OD-4**");
                 if (od == string::npos) return std::nullopt;
                 static const std::regex hold(R"(\bhold\b)", kS);
                 std::smatch m;
                 const string tail = ln.substr(od + 8);
                 if (!std::regex_search(tail, m, hold)) return std::nullopt;
                 return ln.substr(0, od + 8) + tail.substr(0, static_cast<std::size_t>(m.position(0))) + "go" +
                        tail.substr(static_cast<std::size_t>(m.position(0)) + 4);
             });
         }},
        {"OD-5 missing", "OD", [](Fixture& f) { f.edit(kPackaging, "**OD-5**", "**OD-9**"); }},
        {"e-mail", "PRV",
         [](Fixture& f) { f.edit(kPackaging, "## Owner-only checks", "Contact: someone@example.org\n\n## Owner-only checks"); }},
        {"profile path", "PRV", [](Fixture& f) { f.edit(kReadme, "## License", "See C:\\Users\\someone\\x.\n\n## License"); }},
        {"owner section removed", "OWN", [](Fixture& f) { f.edit(kPackaging, "## Owner-only checks", "## Owner checks"); }},
        {"owner script missing", "OWN",
         [](Fixture& f) { f.edit(kPackaging, "cmake/owner/midi_device_check.cmake", "cmake/owner/none.cmake"); }},
        {"hyperv row gone", "OWN", [](Fixture& f) { f.edit(kPackaging, kHyperv, "cmake/owner/gpu_console_check.cmake"); }},
        {"owner row passed", "OWN",
         [](Fixture& f) {
             f.editFirstLine(kPackaging, [](const string& ln) -> std::optional<string> {
                 const auto hv = ln.find("hyperv-clean-vm.ps1");
                 if (hv == string::npos || ln.find('|') > hv) return std::nullopt;
                 static const std::regex tail(R"(\|\s*owner-pending)", kS);
                 std::size_t last = string::npos, len = 0;
                 const string after = ln.substr(hv);
                 for (std::sregex_iterator it(after.begin(), after.end(), tail), end; it != end; ++it) {
                     last = hv + static_cast<std::size_t>(it->position(0));
                     len = static_cast<std::size_t>(it->length(0));
                 }
                 if (last == string::npos) return std::nullopt;
                 return ln.substr(0, last + len - 13) + "passed" + ln.substr(last + len);
             });
         }},
        {"clean VM claim", "CLM",
         [](Fixture& f) {
             f.edit(kPackaging, "## Owner-only checks", "The ZIP was verified on a clean Windows VM.\n\n## Owner-only checks");
         }},
        {"publication claim", "CLM",
         [](Fixture& f) { f.edit(kReadme, "## License", "Download the release from GitHub.\n\n## License"); }},
        {"README research preview", "RDM", [](Fixture& f) { f.replaceAll(kReadme, "research preview", "preview build", true); }},
        {"README stale planned", "RDM", [](Fixture& f) { f.edit(kReadme, "## Quick start", "Studio 2.0 is planned.\n\n## Quick start"); }},
        {"README never observed", "RDM",
         [](Fixture& f) { f.edit(kReadme, "## Quick start", "DAW import: never observed.\n\n## Quick start"); }},
        {"README link missing", "RDM",
         [](Fixture& f) {
             f.replaceAll(kReadme, "(docs/lab/engineering/release/packaging.md", "(docs/lab/engineering/release/other.md", false);
         }},
    };
    return c;
}

// The ledger with MG-123 carrying a recorded real pass (positive case).
bool ledgerPass(Fixture& f, const string& fid) {
    string err;
    auto doc = py::loads(f.get(kLedger), &err);
    if (!doc || !doc->isObj() || !doc->find("features")) return false;
    for (auto& feat : (*doc)["features"].items()) {
        if (!feat.isObj() || !feat.find("id") || !feat["id"].isStr() || feat["id"].str() != fid) continue;
        py::Value rv = py::Value::object();
        rv.set("state", py::Value::string("pass"));
        rv.set("scope", py::Value::string("fixture"));
        rv.set("note", py::Value::string("fixture"));
        py::Value ev = py::Value::object();
        ev.set("kind", py::Value::string("clean-vm"));
        ev.set("path", py::Value::string("x"));
        rv.set("evidence", py::Value::array({ev}));
        feat.set("real_validation", rv);
    }
    f.put(kLedger, py::dumps(*doc));
    return true;
}

void selfTest(Cases& c, const Context& ctx) {
    vector<string> missed;
    int ran = 0;
    {
        TempTree base("release_docs");
        makeFixture(ctx.root, base.root());
        const auto errs = checkOrMissing(base.root(), nullptr);
        if (!errs.empty()) {
            std::cout << "release docs selftest: baseline (live documents) not clean:\n";
            for (const auto& e : errs) std::cout << "  " << e << "\n";
            c.expect("baseline clean", false, "the live documents report violations");
            return;
        }
    }
    for (const auto& k : cases()) {
        TempTree t("release_docs_case");
        Fixture f{ctx.root, t.root()};
        makeFixture(ctx.root, t.root());
        k.mutate(f);
        ++ran;
        const auto found = checkOrMissing(t.root(), nullptr);
        const bool ok = f.ok && startsWithRule(found, k.rule);
        if (!ok) missed.push_back(string(k.name) + " (expected " + k.rule + (f.ok ? "" : "; mutation did not apply") + ")");
        c.expect(k.name, ok, "planted defect not detected");
    }
    {
        // positive: a clean VM claim is allowed once the sub-gate records a real pass
        TempTree t("release_docs_pos");
        Fixture f{ctx.root, t.root()};
        makeFixture(ctx.root, t.root());
        f.edit(kPackaging, "## Owner-only checks", "The ZIP was verified on a clean Windows VM.\n\n## Owner-only checks");
        const bool applied = ledgerPass(f, "MG-123") && f.ok;
        ++ran;
        const bool ok = applied && !startsWithRule(checkOrMissing(t.root(), nullptr), "CLM");
        if (!ok) missed.push_back("allowed clean VM claim with a real MG-123 pass was refused");
        c.expect("allowed clean VM claim", ok);
    }
    {
        TempTree t("release_docs_miss");
        makeFixture(ctx.root, t.root());
        t.remove(kPackaging);
        ++ran;
        bool missing = false;
        checkOrMissing(t.root(), &missing);
        if (!missing) missed.push_back("missing packaging document not reported as missing input");
        c.expect("missing input", missing);
    }
    if (!missed.empty()) {
        std::cout << "release docs selftest: " << missed.size() << " of " << ran << " defects missed:\n";
        for (const auto& m : missed) std::cout << "  " << m << "\n";
        return;
    }
    std::cout << "release docs selftest: all " << ran << " defects detected\n";
}

}  // namespace

MG_REPO_CHECK(release_docs, "release-docs", "MG-579: release and packaging documentation match the build and ledger", run,
              selfTest);

}  // namespace mg::repo_check
