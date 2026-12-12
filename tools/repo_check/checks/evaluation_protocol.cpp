// evaluation-protocol (CTest governance.evaluation_protocol, governance.evaluation_protocol_negative): MG-315 Round 3
// evaluation protocol and its filled records. Port of scripts/evaluation_protocol_check.py (MG-851, R6-275) with the
// same rules, messages and exit codes; the negative cases are those of the former
// tests/scripts/test_evaluation_protocol_check.py.
//   mg_repo_check evaluation-protocol [--root DIR] [--self-test] [--plant DIR]
// Reads docs/lab/engineering/rounds/round3/evaluation/protocol.md, every records/*.md except README.md, and the
// research register. Rejects missing sections, marker, walkthrough fields, record-form fields or owner decisions; fewer
// than 6 walkthroughs or any not pending / not owner-walkthrough; accessibility checks without a S410..S412 source, an
// allowed class or a pending result, and missing keyboard/focus/Narrator/contrast coverage; wording that presents
// automation or the owner walkthrough as participant research, outcome claims about people and participant counts
// (outside `## Forbidden wording`); cited sources missing from the register or not informing MG-315; record defects
// (date, revision, performer, consent, owner class, e-mail addresses, user-profile paths).
// Exit 0 OK, 1 defects (one 'ERROR <file>: ...' line each), 2 unreadable input.
#include <algorithm>
#include <cctype>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "checks/gov_text.h"
#include "helpers/source_register.h"

namespace mg::repo_check {
namespace {

constexpr const char* kFeature = "MG-315";
constexpr const char* kProto = "docs/lab/engineering/rounds/round3/evaluation/protocol.md";
constexpr const char* kRecDir = "docs/lab/engineering/rounds/round3/evaluation/records";
constexpr const char* kReg = "tools/repo_check/data/research/register";
constexpr std::size_t kMinWalkthroughs = 6, kMinA11y = 6;
const char* const kRequiredSources[] = {"S410", "S411", "S412", "S413"};
const std::set<std::string> kA11ySources = {"S410", "S411", "S412"};
const char* const kSections[] = {"## Purpose and owner decision", "## Evidence classes", "## Owner walkthrough scripts",
                                 "## Record form", "## Optional consenting human session", "## Accessibility checks",
                                 "## Local instrumentation", "## Owner decisions", "## Forbidden wording",
                                 "## Limitations", "## Evidence status"};
constexpr const char* kExempt = "## Forbidden wording";
constexpr const char* kMarker = "No participant study is required, and no human result in this protocol has been observed.";
const char* const kWalkFields[] = {"**Journey:**", "**Preconditions:**", "**Steps:**", "**Success criteria:**",
                                   "**Features:**", "**Evidence class:**", "**Status:**"};
const std::vector<std::string> kRecordFields = {"Walkthrough", "Status", "Performer role", "Date", "Source revision",
                                                "Build", "Evidence class", "Consent record", "Observations", "Issues",
                                                "Owner decisions"};
const std::set<std::string> kClasses = {"automated", "scripted-measurement", "owner-walkthrough", "participant-session"};
const std::set<std::string> kA11yClasses = {"automated", "owner-walkthrough"};
const char* const kA11yTopics[] = {"keyboard", "focus", "narrator", "contrast"};
const char* const kForbidden[] = {"users preferred", "participants preferred", "users loved", "users found",
                                  "participants found", "participants rated", "users rated", "user testing showed",
                                  "user research shows", "user study showed", "validated with users",
                                  "usability confirmed", "proven usable", "our participants", "our users",
                                  "users told us", "we interviewed", "musicians told us", "statistically significant"};
const char* const kResearchTerms[] = {"participant research", "participant study", "user research", "user study",
                                      "usability study", "human-subject", "human subject"};
const char* const kSubjects[] = {"owner walkthrough", "walkthrough", "automat", "scripted", "ctest", "self-test",
                                 "checker", "measurement"};

using Errs = std::vector<std::string>;
using Register = std::map<std::string, py::Value>;

bool contains(const std::string& s, std::string_view n) { return s.find(n) != std::string::npos; }

std::string cut120(const std::string& s) { return py::cpPrefix(py::strip(s), 120); }

// sections(): '## ' heading line (stripped) -> body (later duplicates replace earlier bodies).
std::map<std::string, std::string> sectionsOf(const std::string& text) {
    std::map<std::string, std::vector<std::string>> out;
    std::string cur;
    bool have = false;
    for (const auto& ln : splitLines(text)) {
        if (py::startsWith(ln, "## ")) {
            cur = py::strip(ln);
            out[cur].clear();
            have = true;
            continue;
        }
        if (have) out[cur].push_back(ln);
    }
    std::map<std::string, std::string> r;
    for (const auto& [k, v] : out) r[k] = gov::joinLines(v);
    return r;
}

std::string get(const std::map<std::string, std::string>& m, const std::string& k) {
    const auto it = m.find(k);
    return it == m.end() ? std::string() : it->second;
}

std::string stripExempt(const std::string& text) {
    std::vector<std::string> out;
    bool skip = false;
    for (const auto& ln : splitLines(text)) {
        if (py::startsWith(ln, "## ")) skip = py::strip(ln) == kExempt;
        if (!skip) out.push_back(ln);
    }
    return gov::joinLines(out);
}

// sentences(): per line, re.split(r"(?<=[.;:!?])\s+", ln), non-blank pieces.
std::vector<std::string> sentences(const std::string& text) {
    std::vector<std::string> out;
    for (const auto& ln : splitLines(text)) {
        const auto cps = py::codepoints(ln);
        std::string piece;
        std::size_t i = 0;
        while (i < cps.size()) {
            const char32_t c = cps[i];
            if (py::isSpace(c) && i > 0 && std::u32string_view(U".;:!?").find(cps[i - 1]) != std::u32string_view::npos) {
                std::size_t j = i;
                while (j < cps.size() && py::isSpace(cps[j])) ++j;
                if (!py::strip(piece).empty()) out.push_back(piece);
                piece.clear();
                i = j;
                continue;
            }
            py::appendUtf8(piece, c);
            ++i;
        }
        if (!py::strip(piece).empty()) out.push_back(piece);
    }
    return out;
}

Errs wordingErrors(const std::string& text, const std::string& where) {
    static const std::regex neg(R"(\b(not|never|no|none|without|neither|nor|cannot)\b|n't|instead of|rather than)",
                                std::regex::icase);
    Errs errs;
    for (const auto& s : sentences(text)) {
        const std::string low = py::lowerAscii(s);
        for (const char* p : kForbidden)
            if (contains(low, p)) errs.push_back("ERROR " + where + ": forbidden claim '" + p + "' in: " + cut120(s));
        bool term = false, subj = false;
        for (const char* t : kResearchTerms) term = term || contains(low, t);
        for (const char* x : kSubjects) subj = subj || contains(low, x);
        if (term && subj && !std::regex_search(low, neg))
            errs.push_back("ERROR " + where + ": presents automation or the owner walkthrough as participant research: " +
                           cut120(s));
    }
    return errs;
}

// table_rows(body, first_cell_re): cells of every '|' line whose first cell matches.
std::vector<std::vector<std::string>> tableRows(const std::string& body, const std::regex& first) {
    std::vector<std::vector<std::string>> rows;
    for (const auto& ln : splitLines(body)) {
        if (!py::startsWith(ln, "|")) continue;
        std::string s = py::strip(ln);
        std::size_t a = 0, b = s.size();
        while (a < b && s[a] == '|') ++a;
        while (b > a && s[b - 1] == '|') --b;
        s = s.substr(a, b - a);
        std::vector<std::string> cells;
        std::size_t p = 0;
        while (true) {
            const std::size_t q = s.find('|', p);
            cells.push_back(py::strip(s.substr(p, q == std::string::npos ? std::string::npos : q - p)));
            if (q == std::string::npos) break;
            p = q + 1;
        }
        if (!cells.empty() && std::regex_match(cells[0], first)) rows.push_back(std::move(cells));
    }
    return rows;
}

std::set<std::string> sourceIds(const std::string& s) {
    static const std::regex rx(R"(\bS(\d{3})\b)");
    std::set<std::string> out;
    for (auto it = std::sregex_iterator(s.begin(), s.end(), rx); it != std::sregex_iterator(); ++it)
        out.insert("S" + (*it)[1].str());
    return out;
}

bool hasMg(const std::string& s) {
    static const std::regex rx(R"(\bMG-(?:\d{3}|[1-9]\d{3})\b)");  // three- or four-digit ids (chore 2026-12-09)
    return std::regex_search(s, rx);
}

// re.search(r"\*\*<label>\*\*\s*(\S+)", w): first occurrence followed by a non-space token.
std::optional<std::string> labelToken(const std::string& w, const std::string& label) {
    std::size_t pos = 0;
    while ((pos = w.find(label, pos)) != std::string::npos) {
        std::size_t k = pos + label.size();
        while (k < w.size() && std::isspace(static_cast<unsigned char>(w[k]))) ++k;
        std::size_t e = k;
        while (e < w.size() && !std::isspace(static_cast<unsigned char>(w[e]))) ++e;
        if (e > k) return w.substr(k, e - k);
        ++pos;
    }
    return std::nullopt;
}

bool anyLineStartsAfterSpace(const std::string& w, std::string_view prefix) {
    for (const auto& ln : splitLines(w)) {
        std::size_t k = 0;
        while (k < ln.size() && std::isspace(static_cast<unsigned char>(ln[k]))) ++k;
        if (ln.compare(k, prefix.size(), prefix) == 0) return true;
    }
    return false;
}

struct ProtoResult {
    Errs errs;
    std::size_t walks = 0, a11y = 0;
};

ProtoResult checkProtocol(const std::string& text, const Register& reg) {
    ProtoResult res;
    Errs& errs = res.errs;
    const std::string where = kProto;
    const auto secs = sectionsOf(text);
    for (const char* h : kSections)
        if (!secs.count(h)) errs.push_back("ERROR " + where + ": missing section '" + h + "'");
    if (!contains(get(secs, "## Evidence status"), kMarker))
        errs.push_back("ERROR " + where + ": Evidence status section lacks the marker sentence '" + kMarker + "'");

    // Owner walkthrough scripts: re.split(r"^### ", body, flags=re.M)[1:], those starting "W<n> "
    const std::string body = get(secs, "## Owner walkthrough scripts");
    std::vector<std::size_t> starts;
    for (std::size_t p = 0; p < body.size();) {
        if (body.compare(p, 4, "### ") == 0) starts.push_back(p);
        const std::size_t e = body.find('\n', p);
        if (e == std::string::npos) break;
        p = e + 1;
    }
    static const std::regex wHead(R"(^W\d+ )");
    std::vector<std::string> walks;
    for (std::size_t i = 0; i < starts.size(); ++i) {
        const std::size_t a = starts[i] + 4, b = i + 1 < starts.size() ? starts[i + 1] : body.size();
        const std::string w = body.substr(a, b - a);
        if (std::regex_search(w, wHead)) walks.push_back(w);
    }
    res.walks = walks.size();
    if (walks.size() < kMinWalkthroughs)
        errs.push_back("ERROR " + where + ": " + std::to_string(walks.size()) + " walkthrough scripts, at least " +
                       std::to_string(kMinWalkthroughs) + " required");
    for (const auto& w : walks) {
        const std::string wid = py::split(w).front();
        for (const char* f : kWalkFields)
            if (!contains(w, f)) {
                std::string name = f;
                std::size_t a = 0, b = name.size();
                while (a < b && (name[a] == '*' || name[a] == ':')) ++a;
                while (b > a && (name[b - 1] == '*' || name[b - 1] == ':')) --b;
                errs.push_back("ERROR " + where + ": walkthrough " + wid + " lacks field " + name.substr(a, b - a) + " ");
            }
        if (!anyLineStartsAfterSpace(w, "1. ")) errs.push_back("ERROR " + where + ": walkthrough " + wid + " has no numbered steps");
        if (auto m = labelToken(w, "**Status:**"); m && *m != "pending")
            errs.push_back("ERROR " + where + ": walkthrough " + wid + " status must be pending in the protocol (got " + *m + ")");
        if (auto m = labelToken(w, "**Evidence class:**"); m && *m != "owner-walkthrough")
            errs.push_back("ERROR " + where + ": walkthrough " + wid + " evidence class must be owner-walkthrough (got " +
                           *m + ")");
        if (const auto fp = w.find("**Features:**"); fp != std::string::npos) {
            const std::size_t s = fp + 13;
            const std::size_t e = w.find('\n', s);
            if (!hasMg(w.substr(s, e == std::string::npos ? std::string::npos : e - s)))
                errs.push_back("ERROR " + where + ": walkthrough " + wid + " names no MG feature");
        }
    }

    // Record form template
    const std::string form = get(secs, "## Record form");
    for (const auto& f : kRecordFields) {
        bool found = false;
        for (const auto& ln : splitLines(form)) found = found || py::startsWith(ln, "- " + f + ":");
        if (!found) errs.push_back("ERROR " + where + ": record form lacks field '" + f + "'");
    }

    // Accessibility checks
    static const std::regex aRow(R"(A\d+)");
    const auto a11y = tableRows(get(secs, "## Accessibility checks"), aRow);
    res.a11y = a11y.size();
    if (a11y.size() < kMinA11y)
        errs.push_back("ERROR " + where + ": " + std::to_string(a11y.size()) + " accessibility checks, at least " +
                       std::to_string(kMinA11y) + " required");
    std::string joined;
    for (std::size_t i = 0; i < a11y.size(); ++i) {
        std::string row;
        for (std::size_t k = 0; k < a11y[i].size(); ++k) row += (k ? " " : "") + a11y[i][k];
        joined += (i ? " " : "") + row;
    }
    joined = py::lowerAscii(joined);
    for (const char* t : kA11yTopics)
        if (!contains(joined, t)) errs.push_back("ERROR " + where + ": accessibility checks do not cover '" + t + "'");
    for (const auto& r : a11y) {
        if (r.size() < 7) {
            errs.push_back("ERROR " + where + ": accessibility check " + r[0] + " needs 7 columns");
            continue;
        }
        const auto ids = sourceIds(r[3]);
        bool hit = false;
        for (const auto& s : ids) hit = hit || kA11ySources.count(s);
        if (!(!ids.empty() && hit))
            errs.push_back("ERROR " + where + ": accessibility check " + r[0] + " cites no source from S410..S412");
        if (!kA11yClasses.count(r[4]))
            errs.push_back("ERROR " + where + ": accessibility check " + r[0] + " has evidence class '" + r[4] +
                           "' (allowed: automated, owner-walkthrough)");
        if (!hasMg(r[5])) errs.push_back("ERROR " + where + ": accessibility check " + r[0] + " names no owning MG feature");
        if (r[6] != "pending")
            errs.push_back("ERROR " + where + ": accessibility check " + r[0] + " result must be pending in the protocol (got '" +
                           r[6] + "')");
    }

    // Owner decisions
    static const std::regex odRow(R"(OD-E\d+)");
    if (tableRows(get(secs, "## Owner decisions"), odRow).empty())
        errs.push_back("ERROR " + where + ": no owner decision rows (OD-E<n>)");

    // Sources
    const auto cited = sourceIds(text);
    for (const char* sid : kRequiredSources)
        if (!cited.count(sid)) errs.push_back("ERROR " + where + ": required source " + sid + " not cited");
    for (const auto& sid : cited) {
        const auto it = reg.find(sid);
        if (it == reg.end()) {
            errs.push_back("ERROR " + where + ": cited source " + sid + " missing from " + kReg);
            continue;
        }
        if (sid.rfind("S4", 0) != 0) continue;
        const py::Value* inf = it->second.find("informs");
        bool informs = false;
        if (inf && inf->truthy()) {
            if (inf->isArr()) {
                for (const auto& x : inf->items()) informs = informs || (x.isStr() && x.str() == kFeature);
            } else if (inf->isStr()) {
                informs = contains(inf->str(), kFeature);
            }
        }
        if (!informs) errs.push_back("ERROR " + where + ": cited source " + sid + " does not list " + kFeature + " in informs");
    }

    // Wording (outside the exempt section)
    const std::string scan = stripExempt(text);
    const auto w = wordingErrors(scan, where);
    errs.insert(errs.end(), w.begin(), w.end());
    static const std::regex countRe(R"(\b(\d+)\s+(participants|users|testers|musicians|people)\b)", std::regex::icase);
    static const std::regex nRe(R"(\bn\s*=\s*(\d+))", std::regex::icase);
    for (const auto& s : sentences(scan)) {
        std::vector<std::string> nums;
        for (auto it = std::sregex_iterator(s.begin(), s.end(), countRe); it != std::sregex_iterator(); ++it)
            nums.push_back((*it)[1].str());
        for (auto it = std::sregex_iterator(s.begin(), s.end(), nRe); it != std::sregex_iterator(); ++it)
            nums.push_back((*it)[1].str());
        const std::string low = py::lowerAscii(s);
        for (const auto& d : nums) {
            const long long n = py::parseInt(d).value_or(0);
            if (n > 1 || (n == 1 && !contains(low, "owner")))
                errs.push_back("ERROR " + where + ": participant count stated in the protocol: " + cut120(s));
        }
    }
    return res;
}

Errs checkRecord(const std::string& where, const std::string& text) {
    Errs errs;
    std::map<std::string, std::string> f;
    static const std::regex fieldRe(R"(^- ([A-Za-z ]+):\s*(.*)$)");
    for (const auto& ln : splitLines(text)) {
        std::smatch m;
        if (std::regex_match(ln, m, fieldRe) &&
            std::find(kRecordFields.begin(), kRecordFields.end(), m[1].str()) != kRecordFields.end())
            f[m[1].str()] = py::strip(m[2].str());
    }
    for (const auto& k : kRecordFields)
        if (!f.count(k)) errs.push_back("ERROR " + where + ": record lacks field '" + k + "'");
    const auto val = [&](const std::string& k) { return f.count(k) ? f[k] : std::string(); };
    const std::string status = val("Status"), perf = val("Performer role"), cls = val("Evidence class");
    static const std::regex dateRe(R"(\d{4}-\d{2}-\d{2})"), revRe(R"([0-9a-f]{7,40})"), perfRe(R"(owner|P\d+)"),
        consentRe(R"(C\d+)"), pRe(R"(P\d+)"), notPerf(R"(not performed \(.+\))");
    if (status == "performed") {
        if (!std::regex_match(val("Date"), dateRe)) errs.push_back("ERROR " + where + ": performed record needs Date YYYY-MM-DD");
        if (!std::regex_match(val("Source revision"), revRe))
            errs.push_back("ERROR " + where + ": performed record needs Source revision (7-40 hex)");
        if (!std::regex_match(perf, perfRe))
            errs.push_back("ERROR " + where + ": performed record needs Performer role 'owner' or a pseudonym P<n>");
    } else if (py::startsWith(status, "not performed")) {
        if (!std::regex_match(status, notPerf))
            errs.push_back("ERROR " + where + ": 'not performed' needs a reason in parentheses");
    } else if (status != "pending") {
        errs.push_back("ERROR " + where + ": Status must be pending, performed or not performed (reason)");
    }
    if (!cls.empty() && !kClasses.count(cls)) errs.push_back("ERROR " + where + ": unknown evidence class '" + cls + "'");
    if ((cls == "participant-session" || std::regex_match(perf, pRe)) && !std::regex_match(val("Consent record"), consentRe))
        errs.push_back("ERROR " + where + ": participant session without a Consent record C<n>");
    if (cls == "owner-walkthrough" && !perf.empty() && perf != "owner")
        errs.push_back("ERROR " + where + ": evidence class owner-walkthrough requires Performer role owner (got '" + perf + "')");
    static const std::regex email(R"([A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,})");
    static const std::regex profile(std::string(R"([A-Za-z]:[\\/][Uu]sers[\\/]|/ho)") + R"(me/[a-z]|/Us)" + R"(ers/[A-Za-z])");
    if (std::regex_search(text, email)) errs.push_back("ERROR " + where + ": e-mail address in a record (use a role or pseudonym)");
    if (std::regex_search(text, profile)) errs.push_back("ERROR " + where + ": user profile path in a record");
    const auto w = wordingErrors(text, where);
    errs.insert(errs.end(), w.begin(), w.end());
    return errs;
}

int run(const Context& ctx);

// ---- planted cases (the former tests/scripts/test_evaluation_protocol_check.py) ----

const char* kGoodRecord = R"(# W1 owner walkthrough record

- Walkthrough: W1
- Status: performed
- Performer role: owner
- Date: 2026-12-01
- Source revision: a52d4c0
- Build: Release
- Evidence class: owner-walkthrough
- Consent record: n/a
- Observations: Took four primary actions; one label was unclear.
- Issues: none filed
- Owner decisions: none
)";

using Mutate = std::function<void(const fs::path&)>;

// make_root(): the protocol copied, the register written as one legacy sources.json, an empty records folder.
void makeRoot(const fs::path& dst, const fs::path& repo) {
    gov::copyFile(repo / pathFromUtf8(kProto), dst / pathFromUtf8(kProto));
    py::Value doc = py::Value::object();
    py::Value list = py::Value::array();
    try {
        for (const auto& s : sreg::loadSources(repo / "tools" / "repo_check" / "data" / "research")) {
            if (!s.isObj()) continue;
            py::Value e = py::Value::object();
            if (const auto* id = s.find("id")) e.set("id", *id);
            if (const auto* inf = s.find("informs")) e.set("informs", *inf);
            list.push(e);
        }
    } catch (const std::exception&) {
    }
    doc.set("sources", list);
    py::writeText(dst / "tools" / "repo_check" / "data" / "research" / "sources.json", py::dumps(doc, 2, false));
    std::error_code ec;
    fs::create_directories(dst / pathFromUtf8(kRecDir), ec);
}

Mutate editProto(std::string from, std::string to, int count = 1) {
    return [=](const fs::path& r) {
        const fs::path p = r / pathFromUtf8(kProto);
        std::string t = py::readText(p).value_or(std::string());
        if (t.find(from) == std::string::npos) {
            std::cout << "fixture text not found in protocol: " << from << "\n";
            return;
        }
        std::size_t pos = 0;
        int done = 0;
        while ((count < 0 || done < count) && (pos = t.find(from, pos)) != std::string::npos) {
            t.replace(pos, from.size(), to);
            pos += to.size();
            ++done;
        }
        py::writeText(p, t);
    };
}

Mutate addRecord(std::string text, std::string name = "W1-2026-12-01.md") {
    return [=](const fs::path& r) { py::writeText(r / pathFromUtf8(kRecDir) / name, text); };
}

std::string rep(std::string s, const std::string& a, const std::string& b) {
    const auto p = s.find(a);
    if (p != std::string::npos) s.replace(p, a.size(), b);
    return s;
}

// Lines of the protocol with their newlines (splitlines(keepends=True) on LF text).
std::vector<std::string> keepLines(const std::string& t) {
    std::vector<std::string> out;
    std::size_t p = 0;
    while (p < t.size()) {
        const std::size_t e = t.find('\n', p);
        out.push_back(t.substr(p, e == std::string::npos ? std::string::npos : e + 1 - p));
        if (e == std::string::npos) break;
        p = e + 1;
    }
    return out;
}

Mutate dropSection(std::string heading) {
    return [=](const fs::path& r) {
        const fs::path p = r / pathFromUtf8(kProto);
        std::string out;
        bool skip = false;
        for (const auto& ln : keepLines(py::readText(p).value_or(std::string()))) {
            if (py::strip(ln) == heading) {
                skip = true;
                continue;
            }
            if (skip && py::startsWith(ln, "## ")) skip = false;
            if (!skip) out += ln;
        }
        py::writeText(p, out);
    };
}

Mutate keepWalkthroughs(int n) {
    return [=](const fs::path& r) {
        const fs::path p = r / pathFromUtf8(kProto);
        std::string out;
        int seen = 0;
        bool skip = false;
        for (const auto& ln : keepLines(py::readText(p).value_or(std::string()))) {
            if (py::startsWith(ln, "### W")) {
                ++seen;
                skip = seen > n;
            } else if (py::startsWith(ln, "## ") || py::startsWith(ln, "### ")) {
                skip = false;
            }
            if (!skip) out += ln;
        }
        py::writeText(p, out);
    };
}

std::vector<gov::Plant> plants() {
    const std::string G = kGoodRecord;
    const std::string slash = "\\";
    struct C {
        std::string name;
        Mutate mutate;
        std::string expect;
    };
    const std::string lim = "## Limitations\n";
    const std::vector<C> cases = {
        {"missing_section", dropSection("## Forbidden wording"), "missing section"},
        {"missing_marker", editProto(kMarker, "All good."), "marker"},
        {"walkthrough_missing_field", editProto("**Preconditions:**", "**Setup:**"), "Preconditions"},
        {"too_few_walkthroughs", keepWalkthroughs(5), "walkthrough scripts"},
        {"filled_status_in_protocol", editProto("**Status:** pending", "**Status:** performed"), "pending"},
        {"walkthrough_evidence_class",
         editProto("**Evidence class:** owner-walkthrough", "**Evidence class:** participant-session"), "evidence class"},
        {"accessibility_result_filled", editProto("| pending |", "| pass |"), "result"},
        {"accessibility_evidence_class", editProto("| S410 | automated |", "| S410 | guessed |"), "evidence class"},
        {"accessibility_without_source", editProto("| S410 |", "| none |"), "source"},
        {"forbidden_claim", editProto(lim, lim + "\nUsers preferred the new piano roll.\n"), "forbidden"},
        {"owner_walkthrough_as_research",
         editProto(lim, lim + "\nThe owner walkthrough is participant research for Round 3.\n"), "participant research"},
        {"automation_as_user_study", editProto(lim, lim + "\nThe scripted journeys form a user study of the studio.\n"),
         "participant research"},
        {"participant_count_in_protocol", editProto(lim, lim + "\nWe ran 5 participants through W1.\n"), "participant count"},
        {"unknown_source", editProto(lim, lim + "\nSee S419 for details.\n"), "S419"},
        {"record_form_field_missing", editProto("- Consent record:", "- Consent:"), "Consent record"},
        {"owner_decision_table_empty", editProto("| OD-E", "| XX-E", -1), "owner decision"},
        {"record_performed_without_date", addRecord(rep(G, "- Date: 2026-12-01\n", "- Date: \n")), "Date"},
        {"record_performed_without_revision", addRecord(rep(G, "a52d4c0", "latest")), "Source revision"},
        {"record_performer_missing", addRecord(rep(G, "- Performer role: owner", "- Performer role: ")), "Performer role"},
        {"participant_without_consent",
         addRecord(rep(rep(G, "Performer role: owner", "Performer role: P1"), "Evidence class: owner-walkthrough",
                       "Evidence class: participant-session")),
         "Consent record"},
        {"owner_class_with_participant",
         addRecord(rep(rep(G, "Performer role: owner", "Performer role: P2"), "Consent record: n/a", "Consent record: C2")),
         "owner-walkthrough"},
        {"record_e-mail", addRecord(rep(G, "one label was unclear", std::string("contact someone") + "@" + "example.org")),
         "e-mail"},
        {"record_profile_path",
         addRecord(rep(G, "one label was unclear", "log in C:" + slash + "Us" + "ers" + slash + "x")), "profile path"},
        {"record_forbidden_claim", addRecord(rep(G, "one label was unclear", "users preferred it")), "forbidden"},
        {"record_not_performed_without_reason", addRecord(rep(G, "Status: performed", "Status: not performed")), "reason"},
    };
    std::vector<gov::Plant> p;
    p.push_back({"clean", [](const fs::path& d, const fs::path& repo) { makeRoot(d, repo); }, 0, {"evaluation protocol: OK"}});
    p.push_back({"goodrecord",
                 [G](const fs::path& d, const fs::path& repo) {
                     makeRoot(d, repo);
                     addRecord(G)(d);
                 },
                 0, {"evaluation protocol: OK"}});
    for (const auto& c : cases) {
        gov::Plant pl{c.name,
                      [m = c.mutate](const fs::path& d, const fs::path& repo) {
                          makeRoot(d, repo);
                          m(d);
                      },
                      1, {c.expect}};
        pl.ci = true;
        p.push_back(pl);
    }
    return p;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) return gov::writePlants(plants(), *dir, ctx.root, "evaluation-protocol");
    const fs::path pp = ctx.root / pathFromUtf8(kProto);
    const auto text = py::readText(pp);
    if (!text) {
        // the OSError text of Path.read_text: the joined path in native form, as repr()
        std::string native = utf8(pp);
        if constexpr (fs::path::preferred_separator == '\\') std::replace(native.begin(), native.end(), '/', '\\');
        std::cout << "ERROR cannot read inputs: [Errno 2] No such file or directory: " << py::reprString(native) << "\n";
        return kExitError;
    }
    Register reg;
    try {
        for (const auto& s : sreg::loadSources(ctx.root / "tools" / "repo_check" / "data" / "research")) {
            if (!s.isObj()) continue;
            const py::Value* id = s.find("id");
            reg[id && id->isStr() ? id->str() : std::string("\x01None")] = s;
        }
    } catch (const std::exception& e) {
        std::cout << "ERROR cannot read inputs: " << e.what() << "\n";
        return kExitError;
    }
    auto res = checkProtocol(*text, reg);
    std::vector<fs::path> records;
    std::error_code ec;
    for (const auto& p : gov::globExt(ctx.root / pathFromUtf8(kRecDir), ".md"))
        if (utf8(p.filename()) != "README.md") records.push_back(p);
    for (const auto& p : records) {
        const auto e = checkRecord(relPosix(ctx.root, p), py::readText(p).value_or(std::string()));
        res.errs.insert(res.errs.end(), e.begin(), e.end());
    }
    if (!res.errs.empty()) {
        for (const auto& e : res.errs) std::cout << e << "\n";
        std::cout << "FAIL: " << res.errs.size() << " defect(s)\n";
        return kExitDefects;
    }
    std::cout << "evaluation protocol: OK (" << res.walks << " walkthroughs, " << records.size() << " records, "
              << res.a11y << " accessibility checks)\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) {
    const int before = c.failed();
    const auto ps = plants();
    gov::runPlants(c, ps, ctx.root, &run);
    if (c.failed() == before) std::cout << "evaluation protocol selftest: all " << ps.size() - 2 << " defects detected\n";
}

}  // namespace

MG_REPO_CHECK(evaluation_protocol, "evaluation-protocol", "MG-315 Round 3 evaluation protocol and records", run, selfTest);

}  // namespace mg::repo_check
