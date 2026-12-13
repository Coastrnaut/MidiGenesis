// accessibility-claims (CTest governance.accessibility_claims, governance.accessibility_claims_negative): MG-541, no
// document or user-visible studio text makes an unsupported accessibility claim. Port of
// scripts/accessibility_claims_check.py (MG-848) with the same rules and messages.
//   mg_repo_check accessibility-claims [--root DIR] [--self-test] [--plant DIR]
// Scans every Markdown file under docs/ (except docs/lab/engineering/rounds/archive/ and fixture folders), README.md,
// the specs of the accessibility phase (specs/527..541) and the translatable strings tr("...") of src/gui/*.cpp. A
// sentence that claims conformance or compliance, full accessibility, or a verified screen-reader / high-contrast
// result is rejected unless it negates the claim; the `## Forbidden claims` / `## Forbidden wording` sections that
// define the patterns are exempt, and a short phrase in double quotes in Markdown is a mention, not a claim. The claim
// patterns and the negation rule are a private verbatim copy of the MG-540 accessibility review ones (MG-847 ports
// that check). Exit 0 OK, 1 defects (one 'ERROR <file>: ...' line each).
#include <iostream>
#include <regex>

#include "checks/gov_text.h"

namespace mg::repo_check {
namespace {

// MG-540 CLAIMS (verbatim), applied to the lower-cased sentence.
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
    R"(\bowner (?:confirmed|verified) (?:that )?(?:narrator|high[\s-]contrast)\b)",
};
// Every claim pattern needs one of these words (a fast pre-filter; the regexes decide).
const char* const kClaimWords[] = {"wcag", "fully", "accessible", "narrator", "screen", "passes", "accessibility",
                                   "contrast", "owner"};

const std::vector<std::regex>& claimRes() {
    static const std::vector<std::regex> res = [] {
        std::vector<std::regex> v;
        for (const char* p : kClaims) v.emplace_back(p);
        return v;
    }();
    return res;
}

bool negated(const std::string& sentence) {
    static const std::regex neg(R"(\b(not|never|no|none|without|neither|nor|cannot)\b|n't|instead of|rather than)",
                                std::regex::icase);
    return std::regex_search(sentence, neg);
}

// Byte length of a Python str.isspace() character at pos (UTF-8), 0 when none.
std::size_t wsLen(const std::string& s, std::size_t i) {
    const auto u = [&](std::size_t k) { return static_cast<unsigned char>(s[k]); };
    const unsigned char c = u(i);
    if ((c >= 0x09 && c <= 0x0D) || (c >= 0x1C && c <= 0x20)) return 1;
    if (c == 0xC2 && i + 1 < s.size() && (u(i + 1) == 0x85 || u(i + 1) == 0xA0)) return 2;
    if (c == 0xE1 && i + 2 < s.size() && u(i + 1) == 0x9A && u(i + 2) == 0x80) return 3;
    if (c == 0xE2 && i + 2 < s.size()) {
        const unsigned char b = u(i + 1), d = u(i + 2);
        if (b == 0x80 && (d <= 0x8A || d == 0xA8 || d == 0xA9 || d == 0xAF)) return 3;
        if (b == 0x81 && d == 0x9F) return 3;
    }
    if (c == 0xE3 && i + 2 < s.size() && u(i + 1) == 0x80 && u(i + 2) == 0x80) return 3;
    return 0;
}

// re.split(r"(?<=[.!?])\s+|\n", text)
std::vector<std::string> sentences(const std::string& t) {
    std::vector<std::string> out;
    std::size_t start = 0, i = 0;
    const std::size_t n = t.size();
    while (i < n) {
        if (i > 0 && (t[i - 1] == '.' || t[i - 1] == '!' || t[i - 1] == '?') && wsLen(t, i)) {
            out.push_back(t.substr(start, i - start));
            while (i < n && wsLen(t, i)) i += wsLen(t, i);
            start = i;
        } else if (t[i] == '\n') {
            out.push_back(t.substr(start, i - start));
            start = ++i;
        } else {
            ++i;
        }
    }
    out.push_back(t.substr(start));
    return out;
}

std::vector<std::string> scanText(const std::string& name, const std::string& text) {
    std::vector<std::string> errs;
    for (const auto& sentence : sentences(text)) {
        const std::string low = gov::lowerAscii(sentence);
        bool any = false;
        for (const char* w : kClaimWords)
            if (low.find(w) != std::string::npos) any = true;
        if (!any) continue;
        bool hit = false;
        for (const auto& re : claimRes())
            if (std::regex_search(low, re)) {
                hit = true;
                break;
            }
        if (hit && !negated(sentence))
            errs.push_back("ERROR " + name + ": unsupported accessibility claim: " + py::cpPrefix(py::strip(sentence), 110));
    }
    return errs;
}

std::string stripExempt(const std::string& text) {
    std::vector<std::string> out;
    bool skip = false;
    for (const auto& ln : splitLines(text)) {
        if (ln.rfind("## ", 0) == 0) {
            const std::string s = py::strip(ln);
            skip = s == "## Forbidden claims" || s == "## Forbidden wording";
        }
        if (!skip) out.push_back(ln);
    }
    return gov::joinLines(out);
}

// QUOTED_RE.sub('""', text): "[^"\n]{1,80}" or “[^”\n]{1,80}” (lengths in code points).
std::string blankQuoted(const std::string& t) {
    static const std::string lq = "\xE2\x80\x9C", rq = "\xE2\x80\x9D";
    std::string out;
    std::size_t i = 0;
    const std::size_t n = t.size();
    while (i < n) {
        const bool ascii = t[i] == '"';
        const bool curly = t.compare(i, 3, lq) == 0;
        if (ascii || curly) {
            const std::size_t open = ascii ? 1 : 3;
            const std::string& close = ascii ? std::string("\"") : rq;
            std::size_t k = i + open;
            std::size_t cps = 0;
            bool ok = false;
            while (k < n && t[k] != '\n') {
                if (t.compare(k, close.size(), close) == 0) {
                    ok = cps >= 1 && cps <= 80;
                    break;
                }
                const unsigned char c = static_cast<unsigned char>(t[k]);
                k += c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
                if (++cps > 80) break;
            }
            if (ok) {
                out += "\"\"";
                i = k + close.size();
                continue;
            }
        }
        out += t[i++];
    }
    return out;
}

// tr\(\s*"((?:[^"\\]|\\.)*)" groups joined by newlines.
std::string trStrings(const std::string& t) {
    std::vector<std::string> found;
    const std::size_t n = t.size();
    for (std::size_t i = 0; i + 3 < n; ++i) {
        if (t.compare(i, 3, "tr(") != 0 || (i > 0 && gov::isIdent(t[i - 1]))) continue;
        std::size_t k = i + 3;
        while (k < n && wsLen(t, k)) k += wsLen(t, k);
        if (k >= n || t[k] != '"') continue;
        std::size_t j = k + 1;
        bool closed = false;
        while (j < n) {
            if (t[j] == '"') {
                closed = true;
                break;
            }
            if (t[j] == '\\') {
                if (j + 1 < n && t[j + 1] != '\n') {
                    j += 2;
                    continue;
                }
                break;
            }
            ++j;
        }
        if (!closed) continue;
        found.push_back(t.substr(k + 1, j - k - 1));
        i = j;
    }
    return gov::joinLines(found);
}

bool specDir(const std::string& name) {
    // ^(52[7-9]|53\d|54[01])-mg-
    if (name.size() < 7 || name.compare(3, 4, "-mg-") != 0) return false;
    const std::string num = name.substr(0, 3);
    return (num >= "527" && num <= "529") || (num.compare(0, 2, "53") == 0 && num[2] >= '0' && num[2] <= '9') ||
           num == "540" || num == "541";
}

std::pair<std::vector<std::string>, int> check(const fs::path& root) {
    std::vector<std::pair<fs::path, bool>> files;  // (path, markdown)
    for (const auto& p : gov::rglobFiles(root / "docs")) {
        const std::string name = utf8(p.filename());
        if (name.size() < 3 || gov::lowerAscii(name.substr(name.size() - 3)) != ".md") continue;
        const std::string r = relPosix(root, p);
        if (r.rfind("docs/lab/engineering/rounds/archive/", 0) == 0 || r.find("/fixtures/") != std::string::npos) continue;
        files.emplace_back(p, true);
    }
    // the interface pages that the checks read live beside the tool; they are held to the same wording
    for (const char* dir : {"tools/repo_check/data/ux", "tools/repo_check/data/design"})
        for (const auto& p : gov::globExt(root / pathFromUtf8(dir), ".md")) files.emplace_back(p, true);
    std::error_code ec;
    if (fs::is_regular_file(root / "README.md", ec)) files.emplace_back(root / "README.md", true);
    std::vector<std::pair<std::string, fs::path>> specs;
    for (fs::directory_iterator it(root / "specs", ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (it->is_directory(e2) && specDir(utf8(it->path().filename())))
            specs.emplace_back(utf8(it->path().filename()), it->path());
    }
    std::sort(specs.begin(), specs.end(), [](const auto& a, const auto& b) { return gov::pyPathLess(a.first, b.first); });
    for (const auto& [name, d] : specs)
        for (const auto& p : gov::rglobFiles(d)) {
            const std::string fn = utf8(p.filename());
            if (fn.size() >= 3 && gov::lowerAscii(fn.substr(fn.size() - 3)) == ".md") files.emplace_back(p, true);
        }
    for (const auto& p : gov::globExt(root / "src" / "gui", ".cpp")) files.emplace_back(p, false);
    std::vector<std::string> errs;
    for (const auto& [p, md] : files) {
        const std::string text = gov::readUniversal(p);
        const std::string r = relPosix(root, p);
        auto e = md ? scanText(r, blankQuoted(stripExempt(text))) : scanText(r, trStrings(text));
        errs.insert(errs.end(), e.begin(), e.end());
    }
    return {errs, static_cast<int>(files.size())};
}

int run(const Context& ctx);

struct Planted {
    const char* label;
    const char* rel;
    const char* body;
};
const Planted kClaimsCases[] = {
    {"doc compliance", "docs/lab/engineering/rounds/round3/ux/x.md", "# X\n\nThe studio is WCAG 2.2 compliant.\n"},
    {"doc full", "docs/guides/x.md", "The editor is fully accessible.\n"},
    {"doc narrator", "docs/lab/engineering/rounds/round3/evaluation/x.md", "Narrator verified the whole journey.\n"},
    {"doc conforms", "README.md", "MidiGenesis conforms to WCAG.\n"},
    {"spec claim", "specs/541-mg-541-accessibility-gate/x.md", "The gate passes accessibility.\n"},
    {"ui string", "src/gui/x.cpp", "auto s = tr(\"This studio is accessible to everyone\");\n"},
    {"high contrast", "docs/lab/engineering/rounds/round3/ux/y.md", "High contrast verified on all themes.\n"},
    {"tool page", "tools/repo_check/data/ux/x.md", "# X\n\nThe studio is WCAG 2.2 compliant.\n"},
};
const Planted kAllowed[] = {
    {"negated", "docs/lab/engineering/rounds/round3/ux/ok.md",
     "WCAG 2.2 is a design target, not a WCAG compliance claim.\n"},
    {"exempt", "docs/lab/engineering/rounds/round3/ux/ok2.md",
     "## Forbidden claims\n\nNever write fully accessible.\n\n## Next\n\nFine.\n"},
    {"archive", "docs/lab/engineering/rounds/archive/old.md", "The studio is fully accessible.\n"},
    {"other spec", "specs/400-mg-400-x/spec.md", "fully accessible\n"},
    {"quoted mention", "docs/lab/engineering/rounds/round3/ux/ok3.md",
     "The checker rejects claims such as \"WCAG compliant\" in records.\n"},
};

std::vector<gov::Plant> plants() {
    std::vector<gov::Plant> p;
    const auto add = [&](const Planted& c, int want) {
        std::string name = c.label;
        std::replace(name.begin(), name.end(), ' ', '_');
        const std::string rel = c.rel, body = c.body;
        p.push_back({name, [rel, body](const fs::path& d, const fs::path&) { gov::writeFile(d, rel, body); }, want, {}});
    };
    for (const auto& c : kClaimsCases) add(c, 1);
    for (const auto& c : kAllowed) add(c, 0);
    return p;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) return gov::writePlants(plants(), *dir, ctx.root, "accessibility-claims");
    const auto [errs, n] = check(ctx.root);
    for (const auto& e : errs) std::cout << e << "\n";
    if (!errs.empty()) return kExitDefects;
    std::cout << "accessibility claims: OK (" << n << " files scanned, 0 unsupported claims)\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) {
    const int before = c.failed();
    gov::runPlants(c, plants(), ctx.root, &run);
    if (c.failed() == before)
        std::cout << "accessibility claims selftest: all " << std::size(kClaimsCases) << " claims detected, "
                  << std::size(kAllowed) << " allowed texts accepted\n";
}

}  // namespace

MG_REPO_CHECK(accessibility_claims, "accessibility-claims", "MG-541: no unsupported accessibility claim", run, selfTest);

}  // namespace mg::repo_check
