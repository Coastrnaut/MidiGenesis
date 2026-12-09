// keyboard-journey (CTest governance.keyboard_journey, governance.keyboard_journey_negative): MG-568 check of the
// keyboard-only journey document docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md (and
// records/KB*.md). Port of scripts/keyboard_journey_check.py (MG-846, R6-270) with the same rules, messages and exit
// codes. Rejects: a missing required section or evidence-status marker; a step catalogue other than KJ-01..KJ-21 with
// W1/W3/NR2/NR5 references; automated-result rows that are not `automated`, use another shell or count pointer events;
// malformed failure-register rows; owner checks missing, not owner-walkthrough or with another status; automated
// evidence rows not labelled automated; compliance, Narrator or human-result claims outside `## Forbidden claims`
// unless negated; e-mail addresses or user-profile paths.
//   mg_repo_check keyboard-journey [--root DIR] [--self-test]
// Exit 0 ("keyboard_journey_check: OK (...)"), 1 defects (one 'ERROR ...' line each), 2 unreadable input. The self-test
// copies the document into a temporary folder, plants the 16 defects of the former Python self-test and requires each
// to be reported.
#include <algorithm>
#include <iostream>
#include <map>
#include <regex>

#include "ledger/mgid.h"
#include "pystyle.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kDoc = "docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md";
constexpr const char* kRecDir = "docs/lab/engineering/rounds/round3/evaluation/records";
const std::vector<std::string> kSections = {"## Status",          "## How to run",       "## Step catalogue",
                                            "## Automated result", "## Failure register", "## Owner checks",
                                            "## Owner record form", "## Automated evidence relied on", "## Limitations",
                                            "## Forbidden claims", "## Evidence status"};
constexpr const char* kExempt = "## Forbidden claims";
constexpr const char* kMarker = "No owner, Narrator or human observation is reported in this document.";
const std::vector<std::string> kRefs = {"NR2", "NR5", "W1", "W3"};  // sorted, as printed
const std::vector<std::string> kShells = {"classic", "studio2"};
const std::vector<std::string> kOwner = {"KB1", "NR1", "NR2", "NR3", "NR4", "NR5", "HC1", "HC2", "HC3", "FP1"};

const auto kIcase = std::regex::ECMAScript | std::regex::icase;
const std::vector<std::regex>& claimPatterns() {
    static const std::vector<std::regex> p = [] {
        std::vector<std::regex> v;
        for (const char* s : {R"(\bwcag(?:\s*2(?:\.\d)?)?[\s-]+(?:compliant|conformant|certified|compliance)\b)",
                              R"(\bfully accessible\b)", R"(\baccessible to (?:all|everyone)\b)",
                              R"(\bnarrator[\s-]+(?:verified|confirmed|approved|tested)\b)",
                              R"(\bscreen[\s-]reader[\s-]+(?:verified|certified|approved)\b)",
                              R"(\bpasses (?:wcag|accessibility)\b)", R"(\bconforms to wcag\b)",
                              R"(\baccessibility (?:certified|guaranteed)\b)", R"(\bowner (?:confirmed|verified|observed)\b)",
                              R"(\bnarrator (?:announced|read|said|spoke)\b)", R"(\busers preferred\b)", R"(\busers found\b)",
                              R"(\busability confirmed\b)", R"(\bproven usable\b)", R"(\bvalidated with users\b)",
                              R"(\buser study showed\b)", R"(\bstatistically significant\b)"})
            v.emplace_back(s, kIcase);
        return v;
    }();
    return p;
}
const std::regex kNeg(R"(\b(not|never|no|none|without|neither|nor|cannot|until)\b|n't|instead of|rather than)", kIcase);
const std::regex kEmail(R"([A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,})");
// A drive-letter profile folder, a home folder or a macOS user folder (assembled so this source holds none).
const std::regex kProfile(std::string("[A-Za-z]:[\\\\/][Uu]") + "sers[\\\\/]|/" + "ho" + "me/[a-z]|/" + "Us" + "ers/[A-Za-z]");

bool in(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

std::vector<std::pair<std::string, std::string>> sections(const std::string& text) {
    std::vector<std::pair<std::string, std::vector<std::string>>> out;
    int cur = -1;
    for (const auto& ln : splitLines(text)) {
        if (pyt::startsWith(ln, "## ")) {
            const std::string key = pyt::strip(ln);
            cur = -1;
            for (std::size_t i = 0; i < out.size(); ++i)
                if (out[i].first == key) {
                    out[i].second.clear();
                    cur = static_cast<int>(i);
                }
            if (cur < 0) {
                out.push_back({key, {}});
                cur = static_cast<int>(out.size()) - 1;
            }
            continue;
        }
        if (cur >= 0) out[static_cast<std::size_t>(cur)].second.push_back(ln);
    }
    std::vector<std::pair<std::string, std::string>> joined;
    for (const auto& [k, v] : out) joined.emplace_back(k, pyt::join(v, "\n"));
    return joined;
}

std::string sec(const std::vector<std::pair<std::string, std::string>>& s, const std::string& key, bool* found = nullptr) {
    for (const auto& [k, v] : s)
        if (k == key) {
            if (found) *found = true;
            return v;
        }
    if (found) *found = false;
    return "";
}

std::vector<std::vector<std::string>> tableRows(const std::string& body) {
    std::vector<std::vector<std::string>> rows;
    for (const auto& ln : splitLines(body)) {
        const std::string s = pyt::strip(ln);
        if (!pyt::startsWith(s, "|")) continue;
        // ^\|[\s:|-]+\|$
        if (s.size() >= 3 && s.back() == '|' &&
            std::all_of(s.begin() + 1, s.end() - 1, [](char c) { return pyt::isSpace(c) || c == ':' || c == '|' || c == '-'; }))
            continue;
        std::vector<std::string> c;
        for (const auto& x : pyt::split(pyt::stripChars(s, "|"), '|')) c.push_back(pyt::strip(pyt::stripChars(pyt::strip(x), "`")));
        rows.push_back(c);
    }
    if (!rows.empty()) rows.erase(rows.begin());
    return rows;
}

// re.split(r"(?<=[.!?])\s+|\n\s*\n|\n[-*|]", text)
std::vector<std::string> sentences(const std::string& t) {
    std::vector<std::string> out;
    std::size_t start = 0, i = 0;
    while (i < t.size()) {
        std::size_t end = std::string::npos;
        if (i > 0 && (t[i - 1] == '.' || t[i - 1] == '!' || t[i - 1] == '?') && pyt::isSpace(t[i])) {
            end = i;
            while (end < t.size() && pyt::isSpace(t[end])) ++end;
        } else if (t[i] == '\n') {
            std::size_t k = i + 1, lastNl = std::string::npos;
            while (k < t.size() && pyt::isSpace(t[k])) {
                if (t[k] == '\n') lastNl = k;
                ++k;
            }
            if (lastNl != std::string::npos) end = lastNl + 1;
            else if (i + 1 < t.size() && (t[i + 1] == '-' || t[i + 1] == '*' || t[i + 1] == '|')) end = i + 2;
        }
        if (end != std::string::npos) {
            out.push_back(t.substr(start, i - start));
            start = i = end;
            continue;
        }
        ++i;
    }
    out.push_back(t.substr(start));
    return out;
}

bool isMg3(const std::string& s) {
    // Four-digit chore 2026-12-09: canonical three- or four-digit ids (ledger/mgid.h); every three-digit id as before.
    return mgledger::mgid::isCanonical(s);
}
bool isRegisterId(const std::string& s) {
    return s.size() > 4 && pyt::startsWith(s, "KJ-F") && std::all_of(s.begin() + 4, s.end(), pyt::isDigit);
}

// STATUS_RE; recordName receives group 2 (empty when absent).
bool statusOk(const std::string& s, std::string& recordName) {
    recordName.clear();
    if (s == "pending") return true;
    const std::string np = "not performed (";
    if (pyt::startsWith(s, np) && s.size() >= np.size() + 2 && s.back() == ')') return true;
    const std::string pp = "performed (see records/";
    if (!pyt::startsWith(s, pp) || s.size() < pp.size() + 2 || s.back() != ')') return false;
    const std::string name = s.substr(pp.size(), s.size() - pp.size() - 1);
    // [A-Z]{2}\d+-\d{4}-\d{2}-\d{2}\.md
    std::size_t i = 0;
    const auto upper = [&](std::size_t k) { return k < name.size() && name[k] >= 'A' && name[k] <= 'Z'; };
    if (!upper(0) || !upper(1)) return false;
    i = 2;
    std::size_t d = i;
    while (d < name.size() && pyt::isDigit(name[d])) ++d;
    if (d == i) return false;
    const std::string tail = name.substr(d);
    // -dddd-dd-dd.md
    if (tail.size() != 14 || tail[0] != '-' || tail[5] != '-' || tail[8] != '-' || tail.substr(11) != ".md") return false;
    for (std::size_t k : {1u, 2u, 3u, 4u, 6u, 7u, 9u, 10u})
        if (!pyt::isDigit(tail[k])) return false;
    recordName = name;
    return true;
}

int check(const fs::path& root) {
    const auto text = pyt::readText(root / pathFromUtf8(kDoc));
    if (!text) {
        std::cout << "ERROR " << kDoc << ": unreadable\n";
        return kExitError;
    }
    std::vector<std::string> errors;
    const auto s = sections(*text);
    const auto err = [&](const std::string& m) { errors.push_back(std::string("ERROR ") + kDoc + ": " + m); };
    for (const auto& name : kSections) {
        bool found = false;
        sec(s, name, &found);
        if (!found) err("missing section '" + name + "'");
    }
    if (sec(s, "## Evidence status").find(kMarker) == std::string::npos) err("evidence status marker sentence missing");

    const auto cat = tableRows(sec(s, "## Step catalogue"));
    std::vector<std::string> ids;
    for (const auto& r : cat) ids.push_back(r[0]);
    std::vector<std::string> steps;
    for (int i = 1; i <= 21; ++i) steps.push_back(std::string("KJ-") + (i < 10 ? "0" : "") + std::to_string(i));
    if (ids != steps) err("step catalogue must list exactly KJ-01..KJ-21 in order (found " + (ids.empty() ? std::string("none") : pyt::join(ids, ", ")) + ")");
    for (const auto& r : cat)
        if (r.size() < 2 || !in(kRefs, r[1])) err("step " + r[0] + ": journey reference must be one of " + pyt::reprList(kRefs));

    std::vector<std::string> seen;
    for (const auto& r : tableRows(sec(s, "## Automated result"))) {
        if (r.size() < 6) {
            err("automated result row has " + std::to_string(r.size()) + " cells, expected 6");
            continue;
        }
        if (!in(kShells, r[0])) err("automated result: unknown shell '" + r[0] + "'");
        seen.push_back(r[0]);
        if (r[5] != "automated") err("automated result " + r[0] + ": evidence class must be 'automated' (found '" + r[5] + "')");
        if (r[4] != "0") err("automated result " + r[0] + ": pointer events must be 0 (found '" + r[4] + "')");
    }
    for (const auto& sh : kShells)
        if (!in(seen, sh)) err("automated result: no row for shell " + sh);

    const auto reg = tableRows(sec(s, "## Failure register"));
    std::vector<std::string> regIds;
    for (const auto& r : reg) {
        if (r.size() != 6 || std::any_of(r.begin(), r.end(), [](const std::string& c) { return c.empty(); })) {
            err("failure register row needs six non-empty fields: " + pyt::join(r, " | "));
            continue;
        }
        if (!isRegisterId(r[0]) || in(regIds, r[0])) err("failure register: invalid or duplicate ID '" + r[0] + "'");
        regIds.push_back(r[0]);
        if (!in(kShells, r[1])) err("failure register " + r[0] + ": unknown shell '" + r[1] + "'");
        if (!in(steps, r[2])) err("failure register " + r[0] + ": step '" + r[2] + "' is not in the catalogue");
        if (!isMg3(r[4])) err("failure register " + r[0] + ": owner feature must be MG-NNN (found '" + r[4] + "')");
        if (r[5] != "open" && r[5] != "closed") err("failure register " + r[0] + ": status must be open or closed (found '" + r[5] + "')");
    }

    std::map<std::string, std::vector<std::string>> own;
    for (const auto& r : tableRows(sec(s, "## Owner checks"))) own[r[0]] = r;
    for (const auto& oid : kOwner) {
        const auto it = own.find(oid);
        if (it == own.end()) {
            err("owner check " + oid + " missing");
            continue;
        }
        const auto& r = it->second;
        if (r.size() < 5 || r[3] != "owner-walkthrough") {
            err("owner check " + oid + ": evidence class must be owner-walkthrough");
            continue;
        }
        std::string record;
        if (!statusOk(r[4], record))
            err("owner check " + oid + ": status must be pending, not performed (reason) or performed (see records/<file>)");
        else if (!record.empty()) {
            std::error_code ec;
            if (!fs::is_regular_file(root / pathFromUtf8(kRecDir) / pathFromUtf8(record), ec))
                err("owner check " + oid + ": record " + record + " does not exist");
        }
    }
    for (const auto& r : tableRows(sec(s, "## Automated evidence relied on")))
        if (r.size() < 2 || r[1] != "automated") err("automated evidence row '" + r[0] + "' must be labelled automated");

    std::vector<std::pair<std::string, std::string>> files = {{kDoc, *text}};
    const fs::path recDir = root / pathFromUtf8(kRecDir);
    std::error_code ec;
    if (fs::is_directory(recDir, ec)) {
        std::vector<std::string> names;
        for (fs::directory_iterator it(recDir, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = utf8(it->path().filename());
            if (pyt::startsWith(n, "KB") && pyt::endsWith(n, ".md")) names.push_back(n);
        }
        std::sort(names.begin(), names.end());
        for (const auto& n : names) files.emplace_back(std::string(kRecDir) + "/" + n, pyt::readText(recDir / pathFromUtf8(n)).value_or(""));
    }
    for (const auto& [name, body] : files) {
        std::string scan = body;
        if (name == kDoc) {
            std::vector<std::string> parts;
            for (const auto& [k, v] : s)
                if (k != kExempt) parts.push_back(v);
            scan = pyt::join(parts, "\n");
        }
        for (const auto& snt : sentences(scan))
            for (const auto& pat : claimPatterns())
                if (std::regex_search(snt, pat) && !std::regex_search(snt, kNeg))
                    errors.push_back("ERROR " + name + ": unsupported claim '" + pyt::truncateCodepoints(pyt::strip(snt), 100) + "'");
        if (std::regex_search(body, kEmail)) errors.push_back("ERROR " + name + ": e-mail address");
        if (std::regex_search(body, kProfile)) errors.push_back("ERROR " + name + ": user-profile path");
    }
    for (const auto& e : errors) std::cout << e << "\n";
    if (!errors.empty()) return kExitDefects;
    std::cout << "keyboard_journey_check: OK (" << cat.size() << " steps, " << reg.size() << " register rows, " << own.size()
              << " owner checks)\n";
    return kExitOk;
}

int run(const Context& ctx) {
    if (!ctx.args.empty()) {
        std::cout << "usage: mg_repo_check keyboard-journey [--root DIR] [--self-test]\nerror: unrecognized arguments\n";
        return kExitError;
    }
    return check(ctx.root);
}

// ---- planted cases (the former --self-test of scripts/keyboard_journey_check.py) ----

using Lines = std::vector<std::string>;

// Applies f to the first line accepted by match (re.sub with count=1 and re.M on one line).
template <class Match, class Edit>
std::string firstLine(const std::string& t, Match match, Edit edit) {
    Lines lines = pyt::split(t, '\n');
    for (auto& ln : lines)
        if (match(ln)) {
            ln = edit(ln);
            break;
        }
    return pyt::join(lines, "\n");
}

// Python `^(<prefix>.*<pipe-sep><middle>)<word>( \|)$` on one line: starts with prefix, ends with "| <word> |", the
// two parts not overlapping; returns the position of <word> or npos.
std::size_t tailWord(const std::string& ln, const std::string& prefix, const std::string& before, const std::string& word) {
    const std::string tail = before + word + " |";
    if (!pyt::startsWith(ln, prefix) || !pyt::endsWith(ln, tail) || ln.size() < prefix.size() + tail.size()) return std::string::npos;
    return ln.size() - word.size() - 2;
}

// After the prefix, skips `count` occurrences of "[^|]*|".
std::size_t afterPipes(const std::string& ln, std::size_t from, int count) {
    for (int k = 0; k < count; ++k) {
        from = ln.find('|', from);
        if (from == std::string::npos) return from;
        ++from;
    }
    return from;
}

void selfTest(Cases& c, const Context& ctx) {
    const auto baseOpt = pyt::readText(ctx.root / pathFromUtf8(kDoc));
    c.expect("document_readable", baseOpt.has_value(), "keyboard-journey.md unreadable");
    if (!baseOpt) return;
    const std::string base = *baseOpt;
    using Plant = std::pair<const char*, std::function<std::string(const std::string&)>>;
    const std::vector<Plant> plants = {
        {"missing section", [](const std::string& t) { return pyt::replaceAll(t, "## Limitations", "## Limits"); }},
        {"marker", [](const std::string& t) { return pyt::replaceAll(t, kMarker, "Nothing to add."); }},
        {"catalogue gap",
         [](const std::string& t) {
             Lines lines = pyt::split(t, '\n');
             for (std::size_t i = 0; i + 1 < lines.size(); ++i)
                 if (pyt::startsWith(lines[i], "| KJ-21 |")) {
                     lines.erase(lines.begin() + static_cast<std::ptrdiff_t>(i));
                     break;
                 }
             return pyt::join(lines, "\n");
         }},
        {"bad journey ref",
         [](const std::string& t) {
             return firstLine(t, [](const std::string& l) { return pyt::startsWith(l, "| KJ-05 | NR2"); },
                              [](std::string l) { return l.replace(10, 3, "W9"); });
         }},
        {"result class",
         [](const std::string& t) {
             return firstLine(t, [](const std::string& l) { return tailWord(l, "| classic |", "| ", "automated") != std::string::npos; },
                              [](std::string l) {
                                  const auto p = tailWord(l, "| classic |", "| ", "automated");
                                  return l.replace(p, 9, "owner-walkthrough");
                              });
         }},
        {"pointer events",
         [](const std::string& t) {
             const auto pos = [](const std::string& l) -> std::size_t {
                 if (!pyt::startsWith(l, "| studio2 |")) return std::string::npos;
                 const auto p = afterPipes(l, 11, 3);
                 if (p == std::string::npos || l.compare(p, 4, " 0 |") != 0) return std::string::npos;
                 return p + 1;
             };
             return firstLine(t, [&](const std::string& l) { return pos(l) != std::string::npos; },
                              [&](std::string l) { return l.replace(pos(l), 1, "3"); });
         }},
        {"register step",
         [](const std::string& t) { return pyt::replaceFirst(t, "| KJ-F1 | classic | KJ-", "| KJ-F1 | classic | KJ-9"); }},
        {"register owner",
         [](const std::string& t) {
             const auto pos = [](const std::string& l) -> std::size_t {
                 if (!pyt::startsWith(l, "| KJ-F1 |")) return std::string::npos;
                 const auto p = afterPipes(l, 9, 3);
                 if (p == std::string::npos || l.compare(p, 4, " MG-") != 0 || p + 8 > l.size()) return std::string::npos;
                 if (!pyt::isDigit(l[p + 4]) || !pyt::isDigit(l[p + 5]) || !pyt::isDigit(l[p + 6]) || l[p + 7] != ' ') return std::string::npos;
                 return p;
             };
             return firstLine(t, [&](const std::string& l) { return pos(l) != std::string::npos; },
                              [&](std::string l) { return l.replace(pos(l), 8, " none "); });
         }},
        {"register status",
         [](const std::string& t) {
             const auto pos = [](const std::string& l) -> std::pair<std::size_t, std::size_t> {
                 for (const char* w : {"open", "closed"}) {
                     const auto p = tailWord(l, "| KJ-F1 |", "| ", w);
                     if (p != std::string::npos) return {p, std::string(w).size()};
                 }
                 return {std::string::npos, 0};
             };
             return firstLine(t, [&](const std::string& l) { return pos(l).first != std::string::npos; },
                              [&](std::string l) {
                                  const auto [p, n] = pos(l);
                                  return l.replace(p, n, "fixed");
                              });
         }},
        {"owner pending",
         [](const std::string& t) {
             return firstLine(t, [](const std::string& l) { return tailWord(l, "| NR3 |", "| owner-walkthrough | ", "pending") != std::string::npos; },
                              [](std::string l) { return l.replace(tailWord(l, "| NR3 |", "| owner-walkthrough | ", "pending"), 7, "passed"); });
         }},
        {"owner record missing",
         [](const std::string& t) {
             return firstLine(t, [](const std::string& l) { return tailWord(l, "| HC1 |", "| owner-walkthrough | ", "pending") != std::string::npos; },
                              [](std::string l) {
                                  return l.replace(tailWord(l, "| HC1 |", "| owner-walkthrough | ", "pending"), 7,
                                                   "performed (see records/HC1-2027-01-01.md)");
                              });
         }},
        {"owner class",
         [](const std::string& t) {
             // ^(\| KB1 \|.*\| )owner-walkthrough( \|) : the last "| owner-walkthrough |" after the prefix.
             const auto pos = [](const std::string& l) -> std::size_t {
                 if (!pyt::startsWith(l, "| KB1 |")) return std::string::npos;
                 const auto p = l.rfind("| owner-walkthrough |");
                 if (p == std::string::npos || p < 7) return std::string::npos;
                 return p + 2;
             };
             return firstLine(t, [&](const std::string& l) { return pos(l) != std::string::npos; },
                              [&](std::string l) { return l.replace(pos(l), 17, "automated"); });
         }},
        {"evidence label",
         [](const std::string& t) {
             const auto pos = [](const std::string& l) -> std::size_t {
                 if (!pyt::startsWith(l, "| `test_accessibility_gate`")) return std::string::npos;
                 const auto p = l.find('|', 27);
                 if (p == std::string::npos || l.compare(p, 11, "| automated") != 0) return std::string::npos;
                 return p + 2;
             };
             return firstLine(t, [&](const std::string& l) { return pos(l) != std::string::npos; },
                              [&](std::string l) { return l.replace(pos(l), 9, "owner"); });
         }},
        {"claim",
         [](const std::string& t) {
             return pyt::replaceFirst(t, "## Limitations\n", "## Limitations\n\nNarrator verified every step of this journey.\n");
         }},
        {"email", [](const std::string& t) { return t + "\nContact: someone" + "@" + "example.org\n"; }},
        {"profile path", [](const std::string& t) { return t + "\nC:" + "\\" + "Us" + "ers\\someone\\x\n"; }},
    };
    TempTree tree("keyboard_journey");
    tree.write(std::string(kRecDir) + "/.keep", "");
    tree.remove(std::string(kRecDir) + "/.keep");
    tree.write(kDoc, base);
    const auto quiet = [&]() {
        Context planted;
        planted.root = tree.root();
        return runCaptured(&run, planted).exit;
    };
    c.expect("unmodified document passes", quiet() == 0, "the unmodified document must pass");
    for (const auto& [name, plant] : plants) {
        const std::string planted = plant(base);
        if (planted == base) {
            c.expect(name, false, "plant did not change the document");
            continue;
        }
        tree.write(kDoc, planted);
        c.expect(name, quiet() != 0, "defect not detected");
    }
    // Four-digit chore 2026-12-09 (planted owner ids, ledger/mgid.h): three and four digits pass, the rest fail.
    for (const char* ok : {"MG-001", "MG-568", "MG-999", "MG-1000", "MG-9999"})
        c.expect(std::string("mgid owner accepted ") + ok, isMg3(ok), "a canonical owner id was refused");
    for (const char* bad : {"MG-01000", "MG-0100", "MG-10000", "MG-12", "MG-1a00", "mg-1000", "MG-1000 "})
        c.expect(std::string("mgid owner refused ") + bad, !isMg3(bad), "a malformed owner id was accepted");
}

}  // namespace

MG_REPO_CHECK(keyboard_journey, "keyboard-journey", "MG-568 keyboard-only journey document (register, owner checks, claims)",
              run, selfTest);

}  // namespace mg::repo_check
