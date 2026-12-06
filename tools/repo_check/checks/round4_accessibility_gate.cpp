// round4-accessibility-gate (CTest governance.round4_accessibility_gate, governance.round4_accessibility_gate_negative):
// MG-608 offline check of the Round 4 accessibility gate report. Port of scripts/round4_accessibility_gate_check.py
// (MG-855, R6-279) with the same rules, lines and exit codes.
//   mg_repo_check round4-accessibility-gate [--root DIR] [--self-test] [--plant DIR]
// The surface ids come from `kSurfaces` in tests/gui/test_round4_accessibility_gate.cpp (the automated gate). The report
// docs/lab/engineering/rounds/round4/accessibility-gate.md must have exactly one `## Automated checks` row per surface
// with result `pass`, the owner rows NR-R4, HC-R4 and AX-R4 with result `pending`, and no unsupported accessibility
// claim (the MG-540 claim patterns, negated sentences allowed). One 'ERROR ...' line per defect; exit 0 OK, 1 defects,
// 2 usage. --self-test applies 6 mutations to a temporary copy of the live report; --plant DIR writes one root each.
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "checks/a11y_text.h"
#include "checks/gov_text.h"
#include "checks/pystyle.h"

namespace mg::repo_check {
namespace {

constexpr const char* kTest = "tests/gui/test_round4_accessibility_gate.cpp";
constexpr const char* kDoc = "docs/lab/engineering/rounds/round4/accessibility-gate.md";
const char* const kOwnerRows[] = {"NR-R4", "HC-R4", "AX-R4"};
// The MG-540 claim patterns, a private verbatim copy (as in the Python original). Source: kClaims in
// tools/repo_check/checks/accessibility_review.cpp (MG-847, the port of the MG-540 accessibility review check).
const char* const kClaims[] = {
    R"(\bwcag(?:\s*2(?:\.\d)?)?[\s-]+(?:compliant|conformant|certified|compliance)\b)",
    R"(\bfully accessible\b)",
    R"(\baccessible to (?:all|everyone)\b)",
    R"(\bnarrator[\s-]+(?:verified|confirmed|approved|tested)\b)",
    R"(\bscreen[\s-]reader[\s-]+(?:verified|certified|approved)\b)",
    R"(\bpasses (?:wcag|accessibility)\b)",
    R"(\bconforms to wcag\b)",
    R"(\baccessibility (?:certified|guaranteed)\b)",
    R"(\bhigh[\s-]contrast (?:verified|confirmed)\b)",
    R"(\bowner (?:confirmed|verified) (?:that )?(?:narrator|high[\s-]contrast)\b)"};

struct Res {
    std::vector<std::regex> claims;
    std::regex neg;
    Res() {
        for (const char* p : kClaims) claims.push_back(a11y::compile(p));
        neg = a11y::compile(R"(\b(not|never|no|none|without|neither|nor|cannot)\b|n't|instead of|rather than)", true);
    }
};
const Res& res() {
    static const Res r;
    return r;
}

std::vector<std::string> surfaces(const fs::path& root) {
    const std::string src = py::readText(root / pathFromUtf8(kTest)).value_or(std::string());
    const std::string open = "const QStringList kSurfaces{";
    const auto b = src.find(open);
    if (b == std::string::npos) return {};
    const auto e = src.find("};", b + open.size());
    if (e == std::string::npos) return {};
    static const std::regex id(R"rx("([a-z_]+)")rx");
    return a11y::findall(id, std::string_view(src).substr(b + open.size(), e - b - open.size()));
}

// section(text, "## Title"): lines after a "## " line equal to the title (or starting with "<title> ("), up to the next
// "## " line.
std::vector<std::string> section(const std::string& text, const std::string& title) {
    std::vector<std::string> out;
    bool on = false;
    for (const auto& ln : splitLines(text)) {
        if (pyt::startsWith(ln, "## ")) {
            const std::string s = py::strip(ln);
            on = s == title || pyt::startsWith(s, title + " (");
            continue;
        }
        if (on) out.push_back(ln);
    }
    return out;
}

std::vector<std::vector<std::string>> rows(const std::vector<std::string>& lines) {
    std::vector<std::vector<std::string>> out;
    for (const auto& ln : lines)
        if (pyt::startsWith(ln, "|") && !pyt::startsWith(ln, "|---")) out.push_back(pyt::cells(ln));
    return out;
}

std::vector<std::string> check(const fs::path& root) {
    std::vector<std::string> errors;
    const auto ids = surfaces(root);
    const std::set<std::string> idSet(ids.begin(), ids.end());
    if (ids.size() != idSet.size() || ids.empty()) errors.push_back("ERROR test: kSurfaces missing or duplicated");
    const fs::path doc = root / pathFromUtf8(kDoc);
    std::error_code ec;
    if (!fs::is_regular_file(doc, ec)) {
        // f"ERROR {DOC}: missing" with DOC a WindowsPath: backslash separators on Windows
        std::string shown = kDoc;
        if constexpr (fs::path::preferred_separator == '\\')
            for (auto& ch : shown)
                if (ch == '/') ch = '\\';
        errors.push_back("ERROR " + shown + ": missing");
        return errors;
    }
    const std::string text = py::readText(doc).value_or(std::string());
    std::vector<std::string> order;
    std::map<std::string, std::vector<std::string>> seen;
    for (const auto& cells : rows(section(text, "## Automated checks"))) {
        if (cells.empty() || cells[0] == "Surface") continue;
        const std::string sid = pyt::stripChars(cells[0], "`");
        if (!seen.count(sid)) order.push_back(sid);
        seen[sid] = cells;
    }
    for (const auto& sid : ids) {
        const auto it = seen.find(sid);
        if (it == seen.end()) errors.push_back("ERROR surface missing: " + sid);
        else if (it->second.size() < 4 || it->second[2] != "pass") errors.push_back("ERROR result not pass: " + sid);
    }
    for (const auto& sid : order)
        if (!idSet.count(sid)) errors.push_back("ERROR surface extra: " + sid);
    std::map<std::string, std::vector<std::string>> owners;
    for (const auto& c : rows(section(text, "## Owner-available checks")))
        if (!c.empty() && c[0] != "Check") owners[c[0]] = c;
    for (const char* o : kOwnerRows) {
        const auto it = owners.find(o);
        if (it == owners.end()) errors.push_back(std::string("ERROR owner row missing: ") + o);
        else if (it->second.back() != "pending") errors.push_back(std::string("ERROR owner row not pending: ") + o);
    }
    for (const auto& sentence : a11y::splitSentencesA11y(text)) {
        const std::string low = a11y::lower(sentence);
        bool hit = false;
        for (const auto& re : res().claims)
            if (a11y::search(re, low)) {
                hit = true;
                break;
            }
        if (hit && !a11y::search(res().neg, sentence)) errors.push_back("ERROR claim: " + a11y::head(a11y::strip(sentence), 80));
    }
    return errors;
}

using Mutation = std::pair<std::string, std::string (*)(const std::string&)>;

const std::vector<Mutation>& mutations() {
    static const std::vector<Mutation> m = {
        {"surface missing",
         [](const std::string& t) { return std::regex_replace(t, std::regex(R"(\| `guided_tour` \|[^\n]*\n)"), ""); }},
        {"surface extra", [](const std::string& t) { return pyt::replaceFirst(t, "| `start_screen` |", "| `start_screen_x` |"); }},
        {"result not pass",
         [](const std::string& t) { return std::regex_replace(t, std::regex(R"((\| `level_switch` \| [^|]+ \| )pass)"), "$1fail"); }},
        {"owner row missing", [](const std::string& t) { return std::regex_replace(t, std::regex(R"(\| AX-R4 \|[^\n]*\n)"), ""); }},
        {"owner row not pending",
         [](const std::string& t) { return std::regex_replace(t, std::regex(R"((\| NR-R4 \|[^\n]*\| )pending)"), "$1pass"); }},
        {"claim",
         [](const std::string& t) {
             return pyt::replaceAll(t, "## Limitations", "The studio is fully accessible.\n\n## Limitations");
         }},
    };
    return m;
}

std::string slug(const std::string& name) {
    std::string out;
    for (char c : name) out += (c == ' ' ? '_' : c);
    return out;
}

void makeRoot(const fs::path& d, const fs::path& repo, const std::string& doc) {
    gov::copyFile(repo / pathFromUtf8(kTest), d / pathFromUtf8(kTest));
    gov::writeFile(d, kDoc, doc);
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) {
        const std::string original = py::readText(ctx.root / pathFromUtf8(kDoc)).value_or(std::string());
        std::vector<gov::Plant> plants;
        plants.push_back({"unmutated", [original](const fs::path& d, const fs::path& repo) { makeRoot(d, repo, original); }});
        for (const auto& [name, mutate] : mutations()) {
            const std::string doc = mutate(original);
            plants.push_back({slug(name), [doc](const fs::path& d, const fs::path& repo) { makeRoot(d, repo, doc); }});
        }
        plants.push_back({"missing_report", [](const fs::path& d, const fs::path& repo) {
                              gov::copyFile(repo / pathFromUtf8(kTest), d / pathFromUtf8(kTest));
                          }});
        return gov::writePlants(plants, *dir, ctx.root, "round4-accessibility-gate");
    }
    if (!ctx.args.empty()) {
        std::cout << "usage: mg_repo_check round4-accessibility-gate [--root DIR] [--self-test] [--plant DIR]\n";
        return kExitError;
    }
    const auto errors = check(ctx.root);
    for (const auto& e : errors) std::cout << e << "\n";
    if (!errors.empty()) return kExitDefects;
    std::cout << "round4 accessibility gate: OK surfaces=" << surfaces(ctx.root).size() << "\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) {
    if (!check(ctx.root).empty()) {
        std::cout << "round4 accessibility gate selftest: FAIL the live report has defects\n";
        c.expect("live report clean", false);
        return;
    }
    const std::string original = py::readText(ctx.root / pathFromUtf8(kDoc)).value_or(std::string());
    TempTree t("round4-accessibility-gate");
    gov::copyFile(ctx.root / pathFromUtf8(kTest), t.root() / pathFromUtf8(kTest));
    std::size_t detected = 0;
    for (const auto& [name, mutate] : mutations()) {
        gov::writeFile(t.root(), kDoc, mutate(original));
        bool ok = false;
        for (const auto& e : check(t.root()))
            if (pyt::startsWith(e, "ERROR " + name)) ok = true;
        c.expect(name, ok, "not detected");
        if (!ok) {
            std::cout << "round4 accessibility gate selftest: FAIL " << name << " not detected\n";
            return;
        }
        ++detected;
    }
    std::cout << "round4 accessibility gate selftest: all " << detected << " defects detected\n";
}

}  // namespace

MG_REPO_CHECK(round4_accessibility_gate, "round4-accessibility-gate", "MG-608 Round 4 accessibility gate report", run,
              selfTest);

}  // namespace mg::repo_check
