// task-analysis (CTest ux.task_analysis, ux.task_analysis_negative): MG-303 check of
// docs/lab/engineering/rounds/round3/ux/task-analysis.md against the committed MG-302 UX inventory. Port of
// scripts/task_analysis_check.py (MG-846, R6-270) with the same parsing, messages and exit codes.
//   mg_repo_check task-analysis [--root DIR] [--doc PATH] [--inventory PATH] [--self-test]
// Checks the six journeys J1..J6 (goal, preconditions, "Completable today", one Mermaid diagram, novice, experienced
// and failure tables), consecutive step ids, inventory references, methods, primary flags, who-values, "addressed by"
// feature ids, diagram node ids, the summary and the Round 3 targets tables, and that novices and experienced users
// are each affected by at least one failure point. Exit 0 ok, 1 violations ('ERROR ...' lines then
// 'FAIL: <n> problem(s)'), 2 unreadable input. The self-test plants the 13 cases of the former
// tests/scripts/test_task_analysis_check.py.
#include <algorithm>
#include <iostream>
#include <map>
#include <optional>
#include <set>

#include "pystyle.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kDoc = "docs/lab/engineering/rounds/round3/ux/task-analysis.md";
constexpr const char* kInventory = "docs/lab/engineering/rounds/round3/ux/inventory.json";
const std::vector<std::pair<int, std::string>> kJourneys = {{1, "First song"},       {2, "Edit"},    {3, "Revise"},
                                                            {4, "Pause and resume"}, {5, "Recover"}, {6, "Export"}};
const std::set<std::string> kMethods = {"menu", "button", "shortcut", "typing", "dialog", "selection", "view"};
const std::set<std::string> kWho = {"novice", "experienced", "both"};
const std::vector<std::string> kRefKinds = {"menu", "action", "dock", "control", "dialog", "shortcut"};

using Row = std::vector<std::string>;

struct Journey {
    std::string name, goal, pre, completable;
    std::vector<std::string> diagrams;
    std::vector<Row> novice, experienced, failures;
};

struct Doc {
    std::map<int, Journey> journeys;
    std::vector<Row> summary, targets;
};

bool isDigits(const std::string& s) { return !s.empty() && std::all_of(s.begin(), s.end(), pyt::isDigit); }

std::vector<Row> tableAfter(const std::vector<std::string>& lines, std::size_t start) {
    std::size_t i = start;
    while (i < lines.size() && !pyt::startsWith(lines[i], "|")) {
        if (pyt::startsWith(lines[i], "#") && i > start) return {};
        ++i;
    }
    std::vector<Row> rows;
    while (i < lines.size() && pyt::startsWith(lines[i], "|")) rows.push_back(pyt::cells(lines[i++]));
    if (rows.size() < 2) return {};
    return std::vector<Row>(rows.begin() + 2, rows.end());
}

// re.search(r"\*\*<label>:\*\*\s*(.+)", text).group(1).strip(), or "".
std::string labelled(const std::string& text, const std::string& label) {
    const std::string needle = "**" + label + ":**";
    for (std::size_t pos = text.find(needle); pos != std::string::npos; pos = text.find(needle, pos + 1)) {
        std::size_t j = pos + needle.size();
        std::size_t k = j;
        while (k < text.size() && pyt::isSpace(text[k])) ++k;
        if (k < text.size()) {
            std::size_t e = text.find('\n', k);
            if (e == std::string::npos) e = text.size();
            return pyt::strip(std::string_view(text).substr(k, e - k));
        }
        for (std::size_t q = j; q < text.size(); ++q)
            if (text[q] != '\n') return "";  // .+ matches trailing whitespace only
    }
    return "";
}

// re.findall(r"```mermaid\n(.*?)```", text, flags=re.S)
std::vector<std::string> mermaid(const std::string& text) {
    std::vector<std::string> out;
    const std::string open = "```mermaid\n";
    std::size_t pos = 0;
    while ((pos = text.find(open, pos)) != std::string::npos) {
        const auto close = text.find("```", pos + open.size());
        if (close == std::string::npos) {
            ++pos;
            continue;
        }
        out.push_back(text.substr(pos + open.size(), close - pos - open.size()));
        pos = close + 3;
    }
    return out;
}

// REF_RE.findall: `((?:menu|action|dock|control|dialog|shortcut):[^`\n]+)`
std::vector<std::string> refs(const std::string& s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < s.size()) {
        if (s[i] == '`') {
            bool matched = false;
            for (const auto& k : kRefKinds) {
                if (s.compare(i + 1, k.size() + 1, k + ":") != 0) continue;
                std::size_t j = i + 1 + k.size() + 1;
                const std::size_t bodyStart = j;
                while (j < s.size() && s[j] != '`' && s[j] != '\n') ++j;
                if (j > bodyStart && j < s.size() && s[j] == '`') {
                    out.push_back(s.substr(i + 1, j - i - 1));
                    i = j + 1;
                    matched = true;
                }
                break;
            }
            if (matched) continue;
        }
        ++i;
    }
    return out;
}

// NODE_RE.findall: (?<![\w-])([NEFC]\d+)\s*(?:\[|\(|\{)
std::vector<std::string> nodes(const std::string& s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < s.size()) {
        const char c = s[i];
        if ((c == 'N' || c == 'E' || c == 'F' || c == 'C') && (i == 0 || !(pyt::isWord(s[i - 1]) || s[i - 1] == '-'))) {
            std::size_t j = i + 1;
            while (j < s.size() && pyt::isDigit(s[j])) ++j;
            if (j > i + 1) {
                std::size_t k = j;
                while (k < s.size() && pyt::isSpace(s[k])) ++k;
                if (k < s.size() && (s[k] == '[' || s[k] == '(' || s[k] == '{')) {
                    out.push_back(s.substr(i, j - i));
                    i = k + 1;
                    continue;
                }
            }
        }
        ++i;
    }
    return out;
}

// FEATURE_RE.findall: MG-(\d{3})
std::vector<int> features(const std::string& s) {
    std::vector<int> out;
    std::size_t i = 0;
    while ((i = s.find("MG-", i)) != std::string::npos) {
        if (i + 6 <= s.size() && pyt::isDigit(s[i + 3]) && pyt::isDigit(s[i + 4]) && pyt::isDigit(s[i + 5])) {
            out.push_back(std::stoi(s.substr(i + 3, 3)));
            i += 6;
        } else {
            ++i;
        }
    }
    return out;
}

Doc parse(const std::string& text) {
    const auto lines = pyt::split(pyt::replaceAll(text, "\r\n", "\n"), '\n');
    std::vector<std::pair<std::size_t, std::string>> heads;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (!pyt::startsWith(lines[i], "## ")) continue;
        const std::string rest = lines[i].substr(3);
        if (rest.empty()) continue;
        std::string title = pyt::rstrip(rest);
        if (title.empty()) title = rest.substr(0, 1);
        heads.emplace_back(i, title);
    }
    std::vector<std::pair<std::string, std::pair<std::size_t, std::size_t>>> sections;  // insertion order, last value
    for (std::size_t k = 0; k < heads.size(); ++k) {
        const std::size_t end = k + 1 < heads.size() ? heads[k + 1].first : lines.size();
        bool found = false;
        for (auto& [t, range] : sections)
            if (t == heads[k].second) {
                range = {heads[k].first, end};
                found = true;
            }
        if (!found) sections.push_back({heads[k].second, {heads[k].first, end}});
    }
    Doc doc;
    for (const auto& [title, range] : sections) {
        const std::vector<std::string> body(lines.begin() + static_cast<std::ptrdiff_t>(range.first),
                                            lines.begin() + static_cast<std::ptrdiff_t>(range.second));
        // ^J(\d) (.+)$
        if (title.size() >= 4 && title[0] == 'J' && pyt::isDigit(title[1]) && title[2] == ' ') {
            Journey j;
            j.name = title.substr(3);
            const std::string textBody = pyt::join(body, "\n");
            j.goal = labelled(textBody, "Goal");
            j.pre = labelled(textBody, "Preconditions");
            j.completable = labelled(textBody, "Completable today");
            j.diagrams = mermaid(textBody);
            for (std::size_t idx = 0; idx < body.size(); ++idx) {
                if (pyt::startsWith(body[idx], "### Novice plan")) j.novice = tableAfter(body, idx);
                else if (pyt::startsWith(body[idx], "### Experienced plan")) j.experienced = tableAfter(body, idx);
                else if (pyt::startsWith(body[idx], "### Failure points")) j.failures = tableAfter(body, idx);
            }
            doc.journeys[title[1] - '0'] = j;
        } else if (pyt::startsWith(title, "Summary")) {
            doc.summary = tableAfter(body, 0);
        } else if (pyt::startsWith(title, "Round 3 targets")) {
            doc.targets = tableAfter(body, 0);
        }
    }
    return doc;
}

std::string sortedRepr(const std::set<std::string>& s) { return pyt::reprList(std::vector<std::string>(s.begin(), s.end())); }

// A Python value of the summary comparison: an int, a string or None.
struct Val {
    enum Kind { None, Int, Str } kind = None;
    long long i = 0;
    std::string s;
    bool operator==(const Val& o) const { return kind == o.kind && i == o.i && s == o.s; }
    std::string repr() const { return kind == None ? "None" : kind == Int ? std::to_string(i) : pyt::repr(s); }
};
std::string reprVals(const std::vector<Val>& v) {
    std::string out = "[";
    for (std::size_t k = 0; k < v.size(); ++k) out += (k ? ", " : "") + v[k].repr();
    return out + "]";
}

std::vector<std::string> check(const Doc& doc, const std::set<std::string>& ids) {
    std::vector<std::string> errs;
    std::map<std::pair<int, std::string>, long long> counts;
    std::set<std::string> whoSeen;
    for (const auto& [n, name] : kJourneys) {
        const std::string tag = "J" + std::to_string(n);
        const auto it = doc.journeys.find(n);
        if (it == doc.journeys.end()) {
            errs.push_back("ERROR " + tag + ": journey '## " + tag + " " + name + "' missing");
            continue;
        }
        const Journey& j = it->second;
        if (j.name != name) errs.push_back("ERROR " + tag + ": name '" + j.name + "' should be '" + name + "'");
        if (j.goal.empty()) errs.push_back("ERROR " + tag + ": **Goal:** missing");
        if (j.pre.empty()) errs.push_back("ERROR " + tag + ": **Preconditions:** missing");
        if (j.completable != "yes" && j.completable != "no")
            errs.push_back("ERROR " + tag + ": **Completable today:** must be yes or no");
        std::set<std::string> tableIds;
        for (const auto& [level, prefix] : {std::pair<std::string, std::string>{"novice", "N"}, {"experienced", "E"}}) {
            const auto& rows = level == "novice" ? j.novice : j.experienced;
            if (rows.empty()) errs.push_back("ERROR " + tag + ": " + level + " plan table missing or empty");
            long long primary = 0;
            for (std::size_t k = 1; k <= rows.size(); ++k) {
                const Row& r = rows[k - 1];
                if (r.size() != 5) {
                    errs.push_back("ERROR " + tag + " " + level + " row " + std::to_string(k) +
                                   ": expected 5 cells (Step, Action, References, Method, Primary)");
                    continue;
                }
                const std::string& sid = r[0];
                const std::string expect = prefix + std::to_string(k);
                if (sid != expect)
                    errs.push_back("ERROR " + tag + " " + sid + ": step ids must be consecutive " + prefix + "1.." + prefix +
                                   std::to_string(rows.size()) + " (expected " + expect + ")");
                tableIds.insert(sid);
                const auto found = refs(r[2]);
                if (found.empty()) errs.push_back("ERROR " + tag + " " + sid + ": step has no inventory reference");
                for (const auto& ref : found)
                    if (!ids.count(ref)) errs.push_back("ERROR " + tag + " " + sid + ": unknown reference " + ref);
                if (!kMethods.count(r[3]))
                    errs.push_back("ERROR " + tag + " " + sid + ": method '" + r[3] + "' not in " + sortedRepr(kMethods));
                if (r[4] != "yes" && r[4] != "no") errs.push_back("ERROR " + tag + " " + sid + ": primary must be yes or no");
                primary += r[4] == "yes";
            }
            counts[{n, level}] = static_cast<long long>(rows.size());
            counts[{n, level + "_primary"}] = primary;
        }
        const auto& fails = j.failures;
        if (fails.empty()) errs.push_back("ERROR " + tag + ": at least one failure point required");
        for (std::size_t k = 1; k <= fails.size(); ++k) {
            const Row& r = fails[k - 1];
            if (r.size() != 6) {
                errs.push_back("ERROR " + tag + " failure row " + std::to_string(k) +
                               ": expected 6 cells (Id, Reference, Failure, Who, Current recovery, Addressed by)");
                continue;
            }
            const std::string& fid = r[0];
            const std::string expect = "F" + std::to_string(k);
            if (fid != expect)
                errs.push_back("ERROR " + tag + " " + fid + ": failure ids must be consecutive F1..F" +
                               std::to_string(fails.size()) + " (expected " + expect + ")");
            tableIds.insert(fid);
            const auto found = refs(r[1]);
            if (found.empty()) errs.push_back("ERROR " + tag + " " + fid + ": failure has no inventory reference");
            for (const auto& ref : found)
                if (!ids.count(ref)) errs.push_back("ERROR " + tag + " " + fid + ": unknown reference " + ref);
            if (!kWho.count(r[3]))
                errs.push_back("ERROR " + tag + " " + fid + ": who '" + r[3] + "' not in " + sortedRepr(kWho));
            else
                whoSeen.insert(r[3]);
            if (r[2].empty() || r[4].empty())
                errs.push_back("ERROR " + tag + " " + fid + ": failure and current recovery must be described");
            const auto feats = features(r[5]);
            if (feats.empty() || std::any_of(feats.begin(), feats.end(), [](int x) { return x < 302 || x > 581; }))
                errs.push_back("ERROR " + tag + " " + fid + ": addressed by must list Round 3 features MG-302..MG-581");
        }
        counts[{n, "failures"}] = static_cast<long long>(fails.size());
        if (j.diagrams.size() != 1) {
            errs.push_back("ERROR " + tag + ": exactly one mermaid diagram required (found " + std::to_string(j.diagrams.size()) + ")");
        } else {
            std::set<std::string> ns;
            for (const auto& x : nodes(j.diagrams[0]))
                if (x[0] != 'C') ns.insert(x);
            for (const auto& x : tableIds)
                if (!ns.count(x)) errs.push_back("ERROR " + tag + " " + x + ": missing from diagram");
            for (const auto& x : ns)
                if (!tableIds.count(x)) errs.push_back("ERROR " + tag + " " + x + ": diagram node without a table row");
        }
    }
    if (!whoSeen.count("novice") && !whoSeen.count("both")) errs.push_back("ERROR global: no failure point affects novice users");
    if (!whoSeen.count("experienced") && !whoSeen.count("both"))
        errs.push_back("ERROR global: no failure point affects experienced users");

    std::set<int> seen;
    for (const auto& r : doc.summary) {
        if (r.size() != 6 || !(r[0].size() == 2 && r[0][0] == 'J' && pyt::isDigit(r[0][1]))) {
            errs.push_back("ERROR summary: malformed row " + pyt::reprList(r));
            continue;
        }
        const int n = r[0][1] - '0';
        seen.insert(n);
        std::vector<Val> want, got;
        for (const char* key : {"novice", "experienced", "novice_primary", "experienced_primary", "failures"}) {
            const auto it = counts.find({n, key});
            want.push_back(it == counts.end() ? Val{} : Val{Val::Int, it->second, ""});
        }
        for (std::size_t k = 1; k < r.size(); ++k)
            got.push_back(isDigits(r[k]) ? Val{Val::Int, std::stoll(r[k]), ""} : Val{Val::Str, 0, r[k]});
        if (!(got == want))
            errs.push_back("ERROR summary J" + std::to_string(n) + ": stated " + reprVals(got) + " but tables give " + reprVals(want));
    }
    for (const auto& [n, name] : kJourneys)
        if (!seen.count(n)) errs.push_back("ERROR summary: row J" + std::to_string(n) + " missing");

    if (doc.targets.empty()) errs.push_back("ERROR targets: '## Round 3 targets' table missing");
    for (const auto& r : doc.targets) {
        if (r.size() != 5) {
            errs.push_back("ERROR targets: malformed row " + pyt::reprList(r));
            continue;
        }
        const std::string &target = r[0], &scope = r[1], &limit = r[2], &baseline = r[3], &verdict = r[4];
        // ^J(\d)\s*(.*)$
        const bool scopeOk = scope.size() >= 2 && scope[0] == 'J' && pyt::isDigit(scope[1]);
        const int jn = scopeOk ? scope[1] - '0' : 0;
        if (!scopeOk || !doc.journeys.count(jn) || !isDigits(limit)) {
            errs.push_back("ERROR targets '" + target + "': scope must be 'J<n> [E-steps]' and limit a number");
            continue;
        }
        std::size_t p = 2;
        while (p < scope.size() && pyt::isSpace(scope[p])) ++p;
        const std::string rest = scope.substr(p);
        std::set<std::string> steps;
        for (std::size_t i = 0; i < rest.size(); ++i)
            if (rest[i] == 'E' && i + 1 < rest.size() && pyt::isDigit(rest[i + 1])) {
                std::size_t e = i + 1;
                while (e < rest.size() && pyt::isDigit(rest[e])) ++e;
                steps.insert(rest.substr(i, e - i));
                i = e - 1;
            }
        const Journey& j = doc.journeys.at(jn);
        long long prim = 0;
        for (const auto& x : j.experienced)
            if (x.size() == 5 && (steps.empty() || steps.count(x[0])) && x[4] == "yes") ++prim;
        if (baseline != std::to_string(prim))
            errs.push_back("ERROR targets '" + target + "': baseline " + baseline + " but experienced primary actions give " +
                           std::to_string(prim));
        const std::string want = j.completable == "no" ? "not possible today"
                                 : prim <= std::stoll(limit) ? "met"
                                                             : "not met";
        if (verdict != want) errs.push_back("ERROR targets '" + target + "': verdict '" + verdict + "' should be '" + want + "'");
    }
    return errs;
}

int run(const Context& ctx) {
    fs::path doc = ctx.root / pathFromUtf8(kDoc), inv = ctx.root / pathFromUtf8(kInventory);
    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        const std::string& a = ctx.args[i];
        if ((a == "--doc" || a == "--inventory") && i + 1 < ctx.args.size()) {
            (a == "--doc" ? doc : inv) = pathFromUtf8(ctx.args[++i]);
        } else {
            std::cout << "usage: mg_repo_check task-analysis [--doc PATH] [--inventory PATH]\nerror: unrecognized argument " << a
                      << "\n";
            return kExitError;
        }
    }
    const auto text = pyt::readText(doc);
    const auto invText = pyt::readText(inv);
    if (!text || !invText) {
        std::cout << "ERROR cannot read input: " << utf8((!text ? doc : inv).filename()) << "\n";
        return kExitError;
    }
    auto parsed = Json::parse(*invText);
    if (!parsed) {
        std::cout << "ERROR cannot read input: " << utf8(inv.filename()) << " is not valid JSON\n";
        return kExitError;
    }
    const Json invJson = std::move(parsed).value();
    std::set<std::string> ids;
    for (const char* sec : {"menus", "actions", "docks", "controls", "dialogs", "local_shortcuts"})
        for (const auto& x : pyt::get(invJson, sec, pyt::emptyArray()).isArray() ? pyt::get(invJson, sec, pyt::emptyArray()).asArray()
                                                                              : JsonArray{})
            ids.insert(pyt::str(pyt::get(x, "id", pyt::nullJson())));
    const Doc d = parse(*text);
    const auto errs = check(d, ids);
    if (!errs.empty()) {
        for (const auto& e : errs) std::cout << e << "\n";
        std::cout << "FAIL: " << errs.size() << " problem(s)\n";
        return kExitDefects;
    }
    std::size_t steps = 0, fails = 0;
    for (const auto& [n, j] : d.journeys) {
        steps += j.novice.size() + j.experienced.size();
        fails += j.failures.size();
    }
    std::cout << "OK: 6 journeys, " << steps << " steps, " << fails
              << " failure points, all references resolve to the MG-302 inventory\n";
    return kExitOk;
}

// ---- planted cases (the former tests/scripts/test_task_analysis_check.py) ----

// sub_row: replace cell `cell` of the first `count` rows whose line starts with "| <id> |".
std::string subRow(const std::string& text, const std::string& id, std::size_t cell, const std::string& value) {
    auto lines = pyt::split(text, '\n');
    for (auto& ln : lines)
        if (pyt::startsWith(ln, "| " + id + " |")) {
            auto c = pyt::split(pyt::stripChars(pyt::strip(ln), "|"), '|');
            if (cell < c.size()) c[cell] = " " + value + " ";
            ln = "|" + pyt::join(c, "|") + "|";
            break;
        }
    return pyt::join(lines, "\n");
}

// re.sub(r"^\s*N1[\[\(\{].*$\n", "", text, count=1, flags=re.M)
std::string dropFirstN1Node(const std::string& text) {
    std::size_t lineStart = 0;
    while (lineStart < text.size()) {
        const std::size_t e = text.find('\n', lineStart);
        if (e == std::string::npos) break;
        std::size_t k = lineStart;
        while (k < e && pyt::isSpace(text[k])) ++k;
        if (text.compare(k, 2, "N1") == 0 && k + 2 < e && (text[k + 2] == '[' || text[k + 2] == '(' || text[k + 2] == '{')) {
            std::size_t start = lineStart;  // ^\s* also takes the blank lines right above
            while (start > 0) {
                const std::size_t prevEnd = start - 1;  // the '\n' ending the previous line
                std::size_t prevStart = 0;
                if (prevEnd > 0) {
                    const auto nl = text.rfind('\n', prevEnd - 1);
                    prevStart = nl == std::string::npos ? 0 : nl + 1;
                }
                bool blank = true;
                for (std::size_t q = prevStart; q < prevEnd; ++q)
                    if (!pyt::isSpace(text[q])) blank = false;
                if (!blank) break;
                start = prevStart;
            }
            return text.substr(0, start) + text.substr(e + 1);
        }
        lineStart = e + 1;
    }
    return text;
}

// re.sub(r"\| (novice|both) \|", "| experienced |", text)
std::string allExperienced(const std::string& t) {
    std::string out;
    std::size_t i = 0;
    while (i < t.size()) {
        bool done = false;
        for (const char* w : {"| novice |", "| both |"}) {
            const std::string s = w;
            if (t.compare(i, s.size(), s) == 0) {
                out += "| experienced |";
                i += s.size();
                done = true;
                break;
            }
        }
        if (!done) out.push_back(t[i++]);
    }
    return out;
}

std::string flipVerdict(const std::string& text) {
    auto lines = pyt::split(text, '\n');
    std::size_t start = 0;
    while (start < lines.size() && !pyt::startsWith(lines[start], "## Round 3 targets")) ++start;
    for (std::size_t i = start; i < lines.size(); ++i) {
        const std::string r = pyt::rstrip(lines[i]);
        if (pyt::startsWith(lines[i], "| ") && pyt::endsWith(r, "| met |")) {
            lines[i] = r.substr(0, r.size() - 7) + "| not met |";
            break;
        }
        if (pyt::startsWith(lines[i], "| ") && pyt::endsWith(r, "| not met |")) {
            lines[i] = r.substr(0, r.size() - 11) + "| met |";
            break;
        }
    }
    return pyt::join(lines, "\n");
}

void selfTest(Cases& c, const Context& ctx) {
    const auto base = pyt::readText(ctx.root / pathFromUtf8(kDoc));
    c.expect("document_readable", base.has_value(), "task-analysis.md unreadable");
    if (!base) return;
    {
        Context real;
        real.root = ctx.root;
        const auto o = runCaptured(&run, real);
        c.expect("committed_document_passes", o.exit == 0 && o.contains("OK: 6 journeys"), "committed document did not pass");
    }
    struct Plant {
        const char* name;
        std::string text, needle;
    };
    const std::string& t = *base;
    const std::vector<Plant> plants = {
        {"unknown_reference", pyt::replaceFirst(t, "`action:actionCompose`", "`action:actionInvented`"), "action:actionInvented"},
        {"step_without_reference", subRow(t, "N1", 2, "the compose command"), "no inventory reference"},
        {"step_ids_not_consecutive", pyt::replaceFirst(t, "| N2 |", "| N9 |"), "consecutive"},
        {"diagram_missing_node", dropFirstN1Node(t), "missing from diagram"},
        {"extra_diagram_node", pyt::replaceFirst(t, "```mermaid\nflowchart TD\n", "```mermaid\nflowchart TD\n    N99[extra]\n"), "N99"},
        {"summary_mismatch", subRow(t, "J1", 1, "99"), "summary"},
        {"invalid_who", subRow(t, "F1", 3, "everyone"), "who"},
        {"invalid_method", subRow(t, "E1", 3, "telepathy"), "method"},
        {"addressed_by_out_of_range", subRow(t, "F1", 5, "MG-100"), "addressed by"},
        {"journey_missing", pyt::replaceFirst(t, "## J6 Export", "## X6 Export"), "J6"},
        {"verdict_inconsistent", flipVerdict(t), "verdict"},
        {"novices_must_be_affected_somewhere", allExperienced(t), "novice"},
    };
    TempTree tree("task_analysis");
    for (const auto& p : plants) {
        if (p.text == t) {
            c.expect(p.name, false, "mutation did not change the document");
            continue;
        }
        const std::string rel = std::string(p.name) + ".md";
        tree.write(rel, p.text);
        Context planted;
        planted.root = ctx.root;
        planted.args = {"--doc", utf8(tree.root() / rel)};
        const auto o = runCaptured(&run, planted);
        c.expect(p.name, o.exit == 1 && o.contains(p.needle), "expected exit 1 and: " + p.needle);
    }
}

}  // namespace

MG_REPO_CHECK(task_analysis, "task-analysis", "MG-303 task analysis against the MG-302 UX inventory", run, selfTest);

}  // namespace mg::repo_check
