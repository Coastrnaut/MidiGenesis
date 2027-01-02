// accessibility-review (CTest governance.accessibility_review, governance.accessibility_review_negative; batch R6-271,
// MG-847): MG-540 offline checker for the owner Narrator and high-contrast walkthrough. Port of the former
// scripts/accessibility_review_check.py with the same rules, defect lines and exit codes; its self-test cases are the
// planted cases below.
//   mg_repo_check accessibility-review [--root DIR] [--self-test] [--plant DIR]
// Reads docs/lab/engineering/rounds/round3/evaluation/accessibility-review.md and every records/NR*.md / HC*.md.
// Rejects: missing sections, scripts NR1..NR7 / HC1..HC5 / AX1..AX2, script fields, or a script class other than
// owner-walkthrough; a script status other than `pending`, `not performed (reason)` or
// `performed (see records/<ID>-YYYY-MM-DD.md)`, and a performed status whose record file is missing or invalid;
// records without the MG-315 record fields, performed records without performer role (`owner`, or `P<n>` with consent
// `C<n>`), ISO date or hexadecimal source revision, a record whose Walkthrough differs from its file name; compliance
// or verification claims and the MG-315 forbidden outcome wording unless the sentence negates them or the text sits in
// the `## Forbidden claims` section; fewer than 45 expected-announcement rows, an unknown shell or script id, a
// Narrator script without a row; a limitations table without a row per category (automated-finding, platform,
// design); automated-evidence rows not labelled automated; missing MG-315 links or sources; e-mail addresses or
// user-profile paths anywhere. Exit 0 OK, 1 defects (one 'ERROR <file>: ...' line each), 2 unreadable input.
// No network, no process start. --plant DIR writes every planted case as its own root (for the parity record).
#include <algorithm>
#include <iostream>
#include <optional>
#include <set>

#include "a11y_text.h"
#include "repo_check.h"
#include "ux_json.h"

namespace mg::repo_check {
namespace {

using a11y::compile;
using a11y::search;

const char* kDoc = "docs/lab/engineering/rounds/round3/evaluation/accessibility-review.md";
const char* kRecDir = "docs/lab/engineering/rounds/round3/evaluation/records";
const std::vector<std::string> kScripts = {"NR1", "NR2", "NR3", "NR4", "NR5", "NR6", "NR7", "HC1", "HC2", "HC3", "HC4", "HC5", "AX1", "AX2"};
const char* kCatalogue = "resources/ux/ia-catalogue.json";
// The scripts of MG-540: a surface that none of them covers came later and needs all three kinds (MG-2560).
const std::set<std::string> kFirstScripts = {"NR1", "NR2", "NR3", "NR4", "NR5", "HC1", "HC2", "HC3"};
const std::vector<std::string> kSections = {"## How to start", "## Narrator scripts", "## High-contrast scripts",
                                            "## Axe.Windows scripts", "## Surfaces", "## Expected announcements", "## Automated evidence relied on",
                                            "## Record form", "## Remaining limitations", "## Forbidden claims",
                                            "## Evidence status"};
const char* kExempt = "## Forbidden claims";
const char* kMarker =
    "No Narrator, high-contrast or human result in this document has been observed by anyone but its recorded "
    "performer.";
const std::vector<std::string> kFields = {"**Preconditions:**", "**Steps:**",          "**Expected:**", "**MG-315:**",
                                          "**Features:**",      "**Evidence class:**", "**Status:**"};
const std::vector<std::string> kRecordFields = {
    "Walkthrough", "Status",        "Performer role", "Date",             "Source revision", "Build",  "Evidence class",
    "Consent record", "Windows build", "Narrator version", "Steps performed", "Observations", "Issues", "Owner decisions"};
const std::vector<std::string> kRefs = {"W7", "A3", "A4", "A5", "A6", "A8", "S411", "S783", "S784"};
const std::set<std::string> kShells = {"studio2", "both"};
const std::vector<std::string> kCategories = {"automated-finding", "platform", "design"};
constexpr std::size_t kMinRows = 45;

// The claim patterns, verbatim Python source (printed inside defect lines). Other checks keep a private copy
// (checks/accessibility_claims.cpp, MG-848; checks/accessibility_gate_report.cpp, MG-855).
const std::vector<std::string> kClaims = {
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
const std::vector<std::string> kForbidden = {
    "users preferred", "participants preferred", "users loved", "users found", "participants found",
    "participants rated", "users rated", "user testing showed", "user research shows", "user study showed",
    "validated with users", "usability confirmed", "proven usable", "our participants", "our users",
    "users told us", "we interviewed", "musicians told us", "statistically significant"};

struct Res {
    std::vector<std::regex> claims;
    std::regex neg, email, profile, date, rev, status, recName, roleRe, consentRe, notPerformed, scriptHead, ref[9];
    Res() {
        for (const auto& p : kClaims) claims.push_back(compile(p));
        neg = compile(R"(\b(not|never|no|none|without|neither|nor|cannot)\b|n't|instead of|rather than)", true);
        email = compile(R"([A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,})");
        // Split so this source file is no profile path itself (same as the Python original).
        profile = compile(std::string(R"([A-Za-z]:[\\/])") + "[Uu]" + R"(sers[\\/]|/)" + "ho" + R"(me/[a-z]|/)" + "Us" +
                          R"(ers/[A-Za-z])");
        date = compile(R"(\d{4}-\d{2}-\d{2})");
        rev = compile(R"([0-9a-f]{7,40})");
        status = compile(R"((pending|not performed \(.+\)|performed \(see records/((?:NR|HC|AX)\d+-\d{4}-\d{2}-\d{2}\.md)\)))");
        recName = compile(R"(((?:NR|HC|AX)\d+)-(\d{4}-\d{2}-\d{2})\.md)");
        roleRe = compile(R"((owner|P\d+))");
        consentRe = compile(R"(C\d+)");
        notPerformed = compile(R"(not performed \(.+\))");
        scriptHead = compile(R"(### ((?:NR|HC|AX)\d+) - .*)");
        for (std::size_t k = 0; k < kRefs.size(); ++k) ref[k] = compile("\\b" + kRefs[k] + "\\b");
    }
};
const Res& res() {
    static const Res r;
    return r;
}

bool match(const std::regex& re, const std::string& s, std::smatch* m = nullptr) {
    return m ? std::regex_match(s, *m, re) : std::regex_match(s, re);
}

// '### <ID> - title' blocks -> body.
std::map<std::string, std::string> scriptBlocks(const std::string& text) {
    std::map<std::string, std::vector<std::string>> out;
    std::string cur;
    for (const auto& ln : splitLines(text)) {
        std::smatch m;
        if (std::regex_match(ln, m, res().scriptHead)) {
            cur = m[1].str();
            out[cur].clear();
            continue;
        }
        if (ux::startsWith(ln, "## ") || ux::startsWith(ln, "### ")) {
            cur.clear();
            continue;
        }
        if (!cur.empty()) out[cur].push_back(ln);
    }
    std::map<std::string, std::string> r;
    for (const auto& [k, v] : out) r[k] = a11y::joinLines(v);
    return r;
}

std::optional<std::string> field(const std::string& body, const std::string& name) {
    for (const auto& ln : splitLines(body))
        if (ux::startsWith(ln, name)) return a11y::strip(std::string_view(ln).substr(name.size()));
    return std::nullopt;
}

void claims(std::vector<std::string>& errs, const std::string& name, const std::string& text, bool exempt) {
    std::string scan = text;
    if (exempt) {
        const auto secs = a11y::sections(text);
        if (secs.has(kExempt)) scan = a11y::replaceAll(text, secs.get(kExempt), "");
    }
    for (const auto& sentence : a11y::splitSentencesA11y(scan)) {
        const std::string low = a11y::lower(sentence);
        std::optional<std::string> hit;
        for (std::size_t k = 0; k < kClaims.size() && !hit; ++k)
            if (search(res().claims[k], low)) hit = kClaims[k];
        for (std::size_t k = 0; k < kForbidden.size() && !hit; ++k)
            if (low.find(kForbidden[k]) != std::string::npos) hit = kForbidden[k];
        if (hit && !search(res().neg, sentence))
            errs.push_back("ERROR " + name + ": unsupported claim (" + *hit + "): " + a11y::head(a11y::strip(sentence), 100));
    }
}

void privacy(std::vector<std::string>& errs, const std::string& name, const std::string& text) {
    if (search(res().email, text)) errs.push_back("ERROR " + name + ": e-mail address");
    if (search(res().profile, text)) errs.push_back("ERROR " + name + ": user-profile path");
}

std::map<std::string, std::string> recordFields(const std::string& text) {
    static const std::regex re = compile(R"(\s*-\s*([A-Za-z0-9 ]+):\s*(.*))");
    std::map<std::string, std::string> vals;
    for (const auto& ln : splitLines(text)) {
        std::smatch m;
        if (std::regex_match(ln, m, re)) vals[a11y::strip(m[1].str())] = a11y::strip(m[2].str());
    }
    return vals;
}

std::vector<std::string> checkRecord(const fs::path& path) {
    const std::string name = utf8(path.filename());
    const std::string text = ux::readUniversal(path).value_or(std::string());
    std::vector<std::string> errs;
    privacy(errs, name, text);
    claims(errs, name, text, false);
    std::smatch m;
    if (!match(res().recName, name, &m)) {
        errs.push_back("ERROR " + name + ": record name must be <NR|HC|AX><n>-YYYY-MM-DD.md");
        return errs;
    }
    const std::string sid = m[1].str(), fileDate = m[2].str();
    auto vals = recordFields(text);
    auto get = [&](const std::string& k) -> std::optional<std::string> {
        const auto it = vals.find(k);
        return it == vals.end() ? std::nullopt : std::optional<std::string>(it->second);
    };
    for (const auto& f : kRecordFields)
        if (!vals.count(f)) errs.push_back("ERROR " + name + ": record field '" + f + "' missing");
    if (get("Walkthrough") && *get("Walkthrough") != sid)
        errs.push_back("ERROR " + name + ": Walkthrough '" + *get("Walkthrough") + "' differs from the file name");
    const std::string status = get("Status").value_or("");
    if (status == "performed") {
        const std::string role = get("Performer role").value_or("");
        if (!match(res().roleRe, role)) errs.push_back("ERROR " + name + ": performed record needs Performer role owner or P<n>");
        if (ux::startsWith(role, "P") && !match(res().consentRe, get("Consent record").value_or("")))
            errs.push_back("ERROR " + name + ": P<n> performer needs Consent record C<n>");
        const auto d = get("Date");
        if (!match(res().date, d.value_or("")) || !d || *d != fileDate)
            errs.push_back("ERROR " + name + ": performed record needs Date YYYY-MM-DD equal to the file name");
        if (!match(res().rev, get("Source revision").value_or("")))
            errs.push_back("ERROR " + name + ": performed record needs a hexadecimal Source revision");
        const auto ec = get("Evidence class");
        if (!ec || (*ec != "owner-walkthrough" && *ec != "participant-session"))
            errs.push_back("ERROR " + name + ": evidence class must be owner-walkthrough or participant-session");
    } else if (!(status == "pending" || match(res().notPerformed, status))) {
        errs.push_back("ERROR " + name + ": Status must be pending, performed or not performed (reason)");
    }
    return errs;
}

bool isRecordName(const std::string& n) {
    return ux::endsWith(n, ".md") && (ux::startsWith(n, "NR") || ux::startsWith(n, "HC") || ux::startsWith(n, "AX"));
}

// MG-2560: the Surfaces table against the catalogue's pages, docks, panels and dialogs.
void surfaces(std::vector<std::string>& errs, const std::string& name, const fs::path& root, const std::string& section,
              const std::map<std::string, std::string>& blocks) {
    const auto text = ux::readUniversal(root / pathFromUtf8(kCatalogue));
    const auto parsed = ux::parse(text.value_or(std::string()));
    const ux::PJ* items = parsed.value ? parsed.value->get("items") : nullptr;
    if (!items) {
        errs.push_back(std::string("ERROR ") + kCatalogue + ": cannot be read");
        return;
    }
    std::set<std::string> missing;
    for (const auto& item : items->list()) {
        const std::string kind = item.str("kind");
        if (kind == "page" || kind == "dock" || kind == "panel" || kind == "dialog") missing.insert(item.str("id"));
    }
    const std::set<std::string> known = missing;
    static const std::string kOut = "out of scope:";
    for (const auto& row : a11y::tableRowsA11y(section)) {
        const std::string id = row.empty() ? "" : ux::replaceAll(row[0], "`", "");
        const std::string at = "ERROR " + name + ": surface " + id + ": ";
        if (row.size() != 3) errs.push_back(at + "row needs 3 cells");
        else if (!known.count(id)) errs.push_back(at + "not in the catalogue");
        else if (!missing.erase(id)) errs.push_back(at + "listed twice");
        else if (ux::startsWith(row[2], kOut)) {
            if (a11y::strip(std::string_view(row[2]).substr(kOut.size())).empty()) errs.push_back(at + "no reason given");
        } else {
            bool first = false;
            std::set<std::string> kinds;
            std::string ids = ux::replaceAll(row[2], " ", "");
            for (std::size_t from = 0; from <= ids.size();) {
                const std::size_t to = std::min(ids.find(',', from), ids.size());
                const std::string sid = ids.substr(from, to - from);
                if (!blocks.count(sid)) errs.push_back(at + "script '" + sid + "' has no heading");
                first = first || kFirstScripts.count(sid) > 0;
                kinds.insert(sid.substr(0, 2));
                from = to + 1;
            }
            if (!first && !(kinds.count("NR") && kinds.count("HC") && kinds.count("AX")))
                errs.push_back(at + "needs a Narrator, a high-contrast and an Axe.Windows script, or a reason");
        }
    }
    for (const auto& id : missing) errs.push_back("ERROR " + name + ": surface " + id + " of the catalogue is not listed");
}

struct Result {
    std::vector<std::string> errs;
    std::size_t rows = 0, lims = 0, recs = 0;
};

// nullopt when the document cannot be read (its message already printed).
std::optional<Result> check(const fs::path& root) {
    const fs::path doc = root / pathFromUtf8(kDoc);
    const auto read = ux::readUniversal(doc);
    if (!read) {
        std::cout << "ERROR cannot read " << ux::nativePath(pathFromUtf8(kDoc)) << ": " << ux::notFoundError(doc) << "\n";
        return std::nullopt;
    }
    const std::string& text = *read;
    const std::string name = "accessibility-review.md";
    Result r;
    auto& errs = r.errs;
    privacy(errs, name, text);
    claims(errs, name, text, true);
    const auto secs = a11y::sections(text);
    for (const auto& s : kSections)
        if (!secs.has(s)) errs.push_back("ERROR " + name + ": section '" + s + "' missing");
    if (text.find(kMarker) == std::string::npos) errs.push_back("ERROR " + name + ": evidence-status marker missing");
    for (std::size_t k = 0; k < kRefs.size(); ++k)
        if (!search(res().ref[k], text)) errs.push_back("ERROR " + name + ": reference " + kRefs[k] + " missing");
    const auto blocks = scriptBlocks(text);
    surfaces(errs, name, root, secs.get("## Surfaces"), blocks);
    const fs::path recDir = root / pathFromUtf8(kRecDir);
    std::error_code ec;
    for (const auto& sid : kScripts) {
        const auto it = blocks.find(sid);
        if (it == blocks.end()) {
            errs.push_back("ERROR " + name + ": script " + sid + " missing");
            continue;
        }
        const std::string& body = it->second;
        for (const auto& f : kFields)
            if (!field(body, f)) errs.push_back("ERROR " + name + ": " + sid + " field " + f + " missing");
        const auto cls = field(body, "**Evidence class:**");
        if (cls && *cls != "owner-walkthrough") errs.push_back("ERROR " + name + ": " + sid + " evidence class must be owner-walkthrough");
        if (ux::startsWith(sid, "NR") && body.find("Narrator") == std::string::npos)
            errs.push_back("ERROR " + name + ": " + sid + " does not mention Narrator");
        if (ux::startsWith(sid, "AX") && body.find("http") != std::string::npos)
            errs.push_back("ERROR " + name + ": " + sid + " holds a link; the scanner is the owner's own install");
        const auto status = field(body, "**Status:**");
        if (!status) continue;
        std::smatch sm;
        if (!match(res().status, *status, &sm)) {
            errs.push_back("ERROR " + name + ": " + sid + " status '" + *status + "' not allowed");
        } else if (sm[2].matched && !sm[2].str().empty()) {
            const std::string recName = sm[2].str();
            const fs::path rec = recDir / pathFromUtf8(recName);
            if (!ux::startsWith(recName, sid + "-")) {
                errs.push_back("ERROR " + name + ": " + sid + " cites a record of another script");
            } else if (!fs::is_regular_file(rec, ec)) {
                errs.push_back("ERROR " + name + ": " + sid + " is performed but " + recName + " does not exist");
            } else {
                const auto vals = recordFields(ux::readUniversal(rec).value_or(std::string()));
                const auto st = vals.find("Status");
                if (st == vals.end() || st->second != "performed")
                    errs.push_back("ERROR " + name + ": " + sid + " is performed but its record is not");
            }
        }
    }
    const auto rows = a11y::tableRowsA11y(secs.get("## Expected announcements"));
    r.rows = rows.size();
    if (rows.size() < kMinRows)
        errs.push_back("ERROR " + name + ": " + std::to_string(rows.size()) + " expected-announcement rows, minimum " +
                       std::to_string(kMinRows));
    std::set<std::string> used;
    for (const auto& row : rows) {
        if (row.size() != 5) {
            errs.push_back("ERROR " + name + ": announcement row needs 5 cells: " + a11y::head(ux::join(row, " | "), 80));
            continue;
        }
        if (!kShells.count(row[1]))
            errs.push_back("ERROR " + name + ": announcement row " + row[0] + ": shell '" + row[1] +
                           "' not in ['both', 'studio2']");
        // re.split(r"[,\s]+", r[4])
        std::vector<std::string> ids;
        std::string cur;
        bool inSep = false;
        for (char c : row[4]) {
            if (c == ',' || ux::isSpace(c)) {
                if (!inSep) ids.push_back(cur), cur.clear();
                inSep = true;
            } else {
                cur.push_back(c);
                inSep = false;
            }
        }
        ids.push_back(cur);
        for (const auto& sid : ids) {
            if (!sid.empty() && std::find(kScripts.begin(), kScripts.end(), sid) == kScripts.end())
                errs.push_back("ERROR " + name + ": announcement row " + row[0] + ": unknown script '" + sid + "'");
            used.insert(sid);
        }
    }
    for (const auto& sid : kScripts)
        if (ux::startsWith(sid, "NR") && !used.count(sid)) errs.push_back("ERROR " + name + ": no expected announcement for " + sid);
    const auto lim = a11y::tableRowsA11y(secs.get("## Remaining limitations"));
    r.lims = lim.size();
    std::set<std::string> cats;
    for (const auto& row : lim)
        if (row.size() >= 4) cats.insert(row[1]);
    for (const auto& c : kCategories)
        if (!cats.count(c)) errs.push_back("ERROR " + name + ": no remaining limitation of category " + c);
    for (const auto& row : a11y::tableRowsA11y(secs.get("## Automated evidence relied on")))
        if (a11y::lower(ux::join(row, " ")).find("automated") == std::string::npos)
            errs.push_back("ERROR " + name + ": automated-evidence row not labelled automated: " +
                           a11y::head(ux::join(row, " | "), 60));
    if (fs::is_directory(recDir, ec)) {
        const auto records = ux::listDir(recDir, &isRecordName);
        r.recs = records.size();
        for (const auto& p : records) {
            auto e = checkRecord(p);
            errs.insert(errs.end(), e.begin(), e.end());
        }
    }
    return r;
}

// ---- planted cases (the former --self-test of the Python script) ----

struct Plant {
    std::string label;
    std::string doc;
    std::vector<std::pair<std::string, std::string>> records;
};

const char* kGoodRecord =
    "- Walkthrough: NR1\n- Status: performed\n- Performer role: owner\n- Date: 2026-12-02\n"
    "- Source revision: abcdef1\n- Build: Release\n- Evidence class: owner-walkthrough\n- Consent record:\n"
    "- Windows build: 26100\n- Narrator version: built-in\n- Steps performed: 1-5\n- Observations: x\n"
    "- Issues:\n- Owner decisions:\n";

std::vector<Plant> plants(const std::string& base) {
    using a11y::replaceAll;
    using a11y::replaceFirst;
    const std::string good = kGoodRecord;
    const std::string performed =
        replaceFirst(base, "**Status:** pending", "**Status:** performed (see records/NR1-2026-12-02.md)");
    const std::string rec = "NR1-2026-12-02.md";
    // re.sub(r"^\| L\d+ \| design \|.*\n", "", base, flags=re.M)
    const std::string noDesign = a11y::subLines(base, [](const std::string& l) {
        static const std::regex re(R"(\| L\d+ \| design \|.*\n)");
        return std::regex_match(l, re) ? a11y::LineEdit{true, ""} : a11y::LineEdit{};
    }, 0);
    // re.sub(r"^\| `[A-Za-z]+` \| (?:studio2|both) \|.*\n", "", base, count=10, flags=re.M)
    const std::string fewRows = a11y::subLines(base, [](const std::string& l) {
        static const std::regex re(R"(\| `[A-Za-z]+` \| (?:studio2|both) \|.*\n)");
        return std::regex_match(l, re) ? a11y::LineEdit{true, ""} : a11y::LineEdit{};
    }, 10);
    return {
        {"performed without record", performed, {}},
        {"record missing date", performed, {{rec, replaceAll(good, "- Date: 2026-12-02\n", "- Date:\n")}}},
        {"record missing revision", base, {{rec, replaceAll(good, "abcdef1", "")}}},
        {"participant without consent", base, {{rec, replaceAll(good, "Performer role: owner", "Performer role: P1")}}},
        {"record wrong walkthrough", base, {{rec, replaceAll(good, "Walkthrough: NR1", "Walkthrough: NR2")}}},
        {"compliance claim", base + "\nThe studio is WCAG 2.2 compliant.\n", {}},
        {"narrator verified claim", base + "\nNarrator verified every control.\n", {}},
        {"forbidden outcome wording", base + "\nUsers preferred the new page.\n", {}},
        {"status not allowed", replaceFirst(base, "**Status:** pending", "**Status:** pass"), {}},
        {"script field missing", replaceFirst(base, "**Expected:**", "**Expect:**"), {}},
        {"script missing", replaceFirst(base, "### HC3 - ", "### XX3 - "), {}},
        {"empty limitation category", noDesign, {}},
        {"too few announcements", fewRows, {}},
        {"e-mail address", base + "\nContact: someone@example.com\n", {}},
        {"profile path", base + "\nRecord kept in C:" + "\\" + "Us" + "ers" + "\\" + "x\\notes.md\n", {}},
        {"marker missing", replaceAll(base, kMarker, "Status unknown."), {}},
        // MG-2560
        {"surfaces section removed", replaceFirst(base, "## Surfaces", "### Surfaces"), {}},
        {"surface missing", replaceFirst(base, "| `dock:dockChords` |", "| `dock:dockQuality` |"), {}},
        {"surface unknown", replaceFirst(base, "| `dock:dockChords` |", "| `dock:noSuchDock` |"), {}},
        {"surface twice", replaceFirst(base, "| `dock:dockChords` |", "| `dock:dockChords` | x | NR6, HC4, AX1 |\n| `dock:dockChords` |"), {}},
        {"surface without scanner script", replaceFirst(base, "| NR6, HC4, AX1 |", "| NR6, HC4 |"), {}},
        {"surface without reason", replaceFirst(base, "| out of scope: no menu or button opens it yet |", "| out of scope: |"), {}},
        {"surface script without heading", replaceFirst(base, "| NR6, HC4, AX1 |", "| NR6, HC4, AX9 |"), {}},
        {"scanner script with a link", replaceFirst(base, "Run the scanner on", "Get it from https://example.com and run it on"), {}},
    };
}

void writePlant(const fs::path& repo, const fs::path& root, const std::string& doc, const std::vector<std::pair<std::string, std::string>>& recs) {
    ux::writeLf(root / pathFromUtf8(kDoc), doc);
    ux::writeLf(root / pathFromUtf8(kCatalogue), ux::readUniversal(repo / pathFromUtf8(kCatalogue)).value_or(std::string()));
    std::error_code ec;
    fs::create_directories(root / pathFromUtf8(kRecDir), ec);
    for (const auto& [fn, body] : recs) ux::writeLf(root / pathFromUtf8(kRecDir) / pathFromUtf8(fn), body);
}

std::string slug(const std::string& label) { return ux::replaceAll(label, " ", "_"); }

int writePlants(const fs::path& repo, const fs::path& dir) {
    const auto base = ux::readUniversal(repo / pathFromUtf8(kDoc));
    if (!base) {
        std::cout << "accessibility-review: cannot read " << kDoc << "\n";
        return kExitError;
    }
    std::error_code ec;
    int n = 0;
    for (const auto& p : plants(*base)) {
        const fs::path dest = dir / slug(p.label);
        fs::remove_all(dest, ec);
        writePlant(repo, dest, p.doc, p.records);
        ++n;
    }
    const fs::path clean = dir / "clean_copy";
    fs::remove_all(clean, ec);
    writePlant(repo, clean, *base, {});
    std::cout << "accessibility-review: " << n << " planted cases and clean_copy written to " << utf8(dir) << "\n";
    return kExitOk;
}

int selfTestRun(const fs::path& repo, Cases* cases) {
    const auto base = ux::readUniversal(repo / pathFromUtf8(kDoc));
    if (!base) {
        std::cout << "ERROR selftest: cannot read " << kDoc << "\n";
        if (cases) cases->expect("read", false, "document unreadable");
        return kExitError;
    }
    std::vector<std::string> missed;
    const auto ps = plants(*base);
    for (const auto& p : ps) {
        TempTree t("a11y");
        writePlant(repo, t.root(), p.doc, p.records);
        const auto o = runCaptured(
            [](const Context& c) -> int {
                const auto res = check(c.root);
                return !res ? 2 : (res->errs.empty() ? 0 : 1);
            },
            Context{t.root(), std::nullopt, {}});
        const bool detected = o.exit != 0;
        if (cases) cases->expect(p.label, detected, "planted defect not detected");
        if (!detected) missed.push_back(p.label);
    }
    {
        TempTree t("a11y_clean");
        writePlant(repo, t.root(), *base, {});
        const auto o = runCaptured(
            [](const Context& c) -> int {
                const auto r = check(c.root);
                if (!r) return 2;
                for (const auto& e : r->errs) std::cout << e << "\n";
                return r->errs.empty() ? 0 : 1;
            },
            Context{t.root(), std::nullopt, {}});
        if (cases) cases->expect("clean copy", o.exit == 0, "the unchanged document fails in isolation");
        if (o.exit != 0) {
            std::string first;
            for (std::size_t k = 0; k < o.lines.size() && k < 2; ++k) first += (k ? "; " : "") + o.lines[k];
            missed.push_back("clean copy rejected: " + first);
        }
    }
    if (!missed.empty()) {
        for (const auto& m : missed) std::cout << "ERROR selftest: not detected: " << m << "\n";
        return kExitDefects;
    }
    std::cout << "accessibility review selftest: all " << ps.size() << " defects detected\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) { selfTestRun(ctx.root, &c); }

int run(const Context& ctx) {
    for (std::size_t k = 0; k < ctx.args.size(); ++k) {
        if (ctx.args[k] == "--plant" && k + 1 < ctx.args.size()) return writePlants(ctx.root, pathFromUtf8(ctx.args[k + 1]));
    }
    const auto r = check(ctx.root);
    if (!r) return kExitError;
    for (const auto& e : r->errs) std::cout << e << "\n";
    if (!r->errs.empty()) return kExitDefects;
    std::cout << "accessibility review: OK (" << kScripts.size() << " scripts, " << r->rows << " expected announcements, "
              << r->lims << " limitations, " << r->recs << " records)\n";
    return kExitOk;
}

}  // namespace

MG_REPO_CHECK(accessibility_review, "accessibility-review",
              "MG-540 owner Narrator and high-contrast walkthrough document and records", run, selfTest);

}  // namespace mg::repo_check
