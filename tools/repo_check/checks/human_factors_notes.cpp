// round3-research (CTest research.round3_mg304 .. research.round3_mg308, research.round3_negative): checks the
// human-factors research notes (MG-304..MG-308) for their required sections, rows and sources, with fixed ERROR lines,
// OK lines and exit codes; the seeded defects are the self-test. Provenance: MG-850.
//   mg_repo_check round3-research [--feature MG-304|...|MG-308|all] [--root DIR]
//   mg_repo_check round3-research --self-test | --plant DIR
// Common rules: required sections, the Evidence status marker sentence, no observed-user wording, every cited S###
// registered, Round 3 sources (S310..S349) inform the feature and carry the Round 3 fields, every informing Round 3
// source cited, every profile source cited. Each feature then has its own profile (traceability completeness).
// Exit 0 all OK, 1 violations (one 'ERROR <feature> ...' line each), 2 unreadable input. Never touches the network.
#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>

#include "checks/note_text.h"

namespace mg::repo_check {
namespace {

using notetext::contains;
using notetext::startsWith;

const char* kRegister = "tools/repo_check/data/research/register";
const char* kResearchDir = "tools/repo_check/data/research";
const char* kMarker = "No statement in this note is observed MidiGenesis user evidence.";
const std::vector<std::string> kCommonSections = {"## Scope and non-goals", "## Sources", "## Method", "## Limitations",
                                                  "## Evidence status"};
const std::vector<std::string> kRound3Fields = {"locator",      "claim",       "method",             "limitations",
                                                "decision",     "alternatives", "test",              "access_date",
                                                "verification_level", "verified_via", "url"};
const std::vector<std::string> kForbidden = {
    "our users", "we observed", "users told us", "our participants", "our study", "user testing showed",
    "validated with users", "usability confirmed", "proven usable", "users preferred", "users loved",
    "in our user test", "we interviewed", "musicians told us"};

const std::regex& srcRe() {
    static const std::regex re(R"(\bS(\d{3})\b)");
    return re;
}
const std::regex& mgRe() {
    static const std::regex re(R"(\bMG-(\d{3})\b)");
    return re;
}
const std::regex& tickRe() {
    static const std::regex re("`([^`]+)`");
    return re;
}
const std::regex& pathLineRe() {
    static const std::regex re(R"(([A-Za-z0-9_.\-/]+):(\d+))");
    return re;
}

std::string pad3(long long n) {
    std::string s = std::to_string(n);
    while (s.size() < 3) s = "0" + s;
    return s;
}

std::string tupleRepr(const std::vector<std::string>& v) {
    std::string out = "(";
    for (std::size_t i = 0; i < v.size(); ++i) out += (i ? ", " : "") + py::reprString(v[i]);
    if (v.size() == 1) out += ",";
    return out + ")";
}

// ---- register view ----
struct Register {
    const py::Value* value = nullptr;
    std::vector<std::string> order;                  // by_id insertion order (string ids)
    std::map<std::string, const py::Value*> byId;    // last value wins
    std::set<std::string> biblio;
};

Register view(const py::Value& reg) {
    Register r;
    r.value = &reg;
    if (const py::Value* list = reg.find("sources"); list && list->isArr())
        for (const auto& s : list->items()) {
            if (!s.isObj()) continue;
            const py::Value* id = s.find("id");
            if (!id || !id->isStr()) continue;
            if (!r.byId.count(id->str())) r.order.push_back(id->str());
            r.byId[id->str()] = &s;
        }
    for (const auto& [id, s] : r.byId) {
        const py::Value* v = s->find("verification_level");
        if (v && v->isStr() && v->str() == "bibliographic record") r.biblio.insert(id);
    }
    return r;
}

std::string strOf(const py::Value* v) { return v ? py::str(*v) : std::string("None"); }

// ---- note context ----
struct Ctx {
    std::string fid;
    fs::path root;
    std::string text;
    const Register* reg;
    std::vector<std::string> errs;
    void err(const std::string& msg) { errs.push_back("ERROR " + fid + " " + msg); }
};

// section(text, heading): body until the next '## ' line, or nullopt.
std::optional<std::string> section(const std::string& text, const std::string& heading) {
    std::vector<std::string> out;
    bool inside = false;
    for (const auto& ln : splitLines(text)) {
        if (py::strip(ln) == heading) {
            inside = true;
            continue;
        }
        if (inside && startsWith(ln, "## ")) break;
        if (inside) out.push_back(ln);
    }
    if (!inside) return std::nullopt;
    return notetext::join(out, "\n");
}

struct Row {
    bool malformed = false;
    std::string raw;
    std::vector<std::pair<std::string, std::string>> cells;  // header order (dict(zip()))
    std::string get(const std::string& k) const {
        for (const auto& [h, v] : cells)
            if (h == k) return v;
        return {};
    }
    bool has(const std::string& k) const {
        for (const auto& [h, v] : cells)
            if (h == k) return true;
        return false;
    }
    std::string operator[](const std::string& k) const { return get(k); }
};

struct Table {
    bool present = false;
    std::vector<std::string> header;
    std::vector<Row> rows;
};

Table table(const std::string& text, const std::string& heading) {
    Table t;
    const auto body = section(text, heading);
    if (!body) return t;
    std::vector<std::string> rows;
    for (const auto& ln : splitLines(*body))
        if (startsWith(py::strip(ln), "|")) rows.push_back(ln);
    if (rows.size() < 2) return t;
    t.present = true;
    t.header = notetext::cells(rows[0]);
    for (std::size_t i = 2; i < rows.size(); ++i) {
        const auto c = notetext::cells(rows[i]);
        Row r;
        if (c.size() != t.header.size()) {
            r.malformed = true;
            r.raw = rows[i];
            t.rows.push_back(std::move(r));
            continue;
        }
        for (std::size_t k = 0; k < c.size(); ++k) {
            bool dup = false;
            for (auto& [h, v] : r.cells)
                if (h == t.header[k]) {
                    v = c[k];
                    dup = true;
                }
            if (!dup) r.cells.emplace_back(t.header[k], c[k]);
        }
        t.rows.push_back(std::move(r));
    }
    return t;
}

std::vector<long long> featureIds(const std::string& cell) {
    std::vector<long long> out;
    for (const auto& n : notetext::findall(mgRe(), cell)) out.push_back(std::stoll(n));
    return out;
}

void checkFeatureCell(Ctx& ctx, const std::string& where, const std::string& cell, std::size_t minimum = 1) {
    const auto ids = featureIds(cell);
    if (ids.size() < minimum)
        ctx.err(where + ": needs at least " + std::to_string(minimum) + " feature id(s) MG-302..MG-581");
    for (long long n : ids)
        if (n < 302 || n >= 582) ctx.err(where + ": feature MG-" + pad3(n) + " outside MG-302..MG-581");
}

std::vector<std::string> existingPaths(const Ctx& ctx, const std::string& cell) {
    std::vector<std::string> found;
    for (const auto& raw : notetext::findall(tickRe(), cell)) {
        const std::string tok = py::strip(raw);
        std::error_code ec;
        if (contains(tok, "/") && !contains(tok, " ") && fs::exists(notetext::joinPath(ctx.root, tok), ec)) found.push_back(tok);
    }
    return found;
}

bool expectHeader(Ctx& ctx, const std::string& heading, const Table& t, const std::vector<std::string>& wanted) {
    if (!t.present) {
        ctx.err(heading + ": table missing");
        return false;
    }
    if (t.header != wanted) {
        ctx.err(heading + ": table header " + py::reprList(t.header) + " != " + py::reprList(wanted));
        return false;
    }
    return true;
}

bool nonemptyCells(Ctx& ctx, const std::string& rowname, const Row& row, const std::vector<std::string>& cols) {
    bool ok = true;
    for (const auto& c : cols) {
        const std::string v = row.get(c);
        if (v.empty() || v == "-" || v == "TBD" || v == "TODO" || v == "?") {
            ctx.err("row " + rowname + ": column '" + c + "' empty");
            ok = false;
        }
    }
    return ok;
}

std::string rowValuesJoined(const Row& r) {
    std::vector<std::string> v;
    for (const auto& [h, x] : r.cells) v.push_back(x);
    return notetext::join(v, " ");
}

// ---- MG-304 ----
const std::vector<std::string> kMg304Cols = {"ID",   "Guideline", "Phase",  "Requirement", "Non-goal or adaptation",
                                             "Failure case", "Test", "Features", "Status", "Sources"};
const std::vector<std::string> kStatus = {"planned", "partially present (baseline)"};

std::string phaseOf(int g) {
    if (g <= 2) return "Initially";
    if (g <= 6) return "During interaction";
    if (g <= 11) return "When wrong";
    return "Over time";
}

std::string profile304(Ctx& ctx) {
    static const std::regex gid(R"(G(\d{1,2}))");
    const std::string h = "## Traceability matrix";
    const Table t = table(ctx.text, h);
    if (!expectHeader(ctx, h, t, kMg304Cols)) return "0/18 guidelines";
    std::map<int, bool> seen;
    for (const auto& r : t.rows) {
        if (r.malformed) {
            ctx.err(h + ": malformed row '" + py::cpPrefix(r.raw, 60) + "'");
            continue;
        }
        std::smatch m;
        const std::string id = r["ID"];
        int g = 0;
        if (std::regex_match(id, m, gid)) g = std::stoi(m[1].str());
        if (g < 1 || g > 18) {
            ctx.err(h + ": bad guideline id '" + id + "'");
            continue;
        }
        const std::string gs = "G" + std::to_string(g);
        if (seen.count(g)) ctx.err("row " + gs + ": duplicate");
        seen[g] = true;
        nonemptyCells(ctx, gs, r, kMg304Cols);
        if (r["Phase"] != phaseOf(g)) ctx.err("row " + gs + ": phase '" + r["Phase"] + "' != '" + phaseOf(g) + "'");
        bool na = false;
        for (const auto& [k, v] : r.cells) na = na || contains(py::lowerAscii(v), "not applicable");
        if (na) ctx.err("row " + gs + ": 'not applicable' is not allowed; state an adaptation or non-goal");
        if (!(startsWith(r["Test"], "Automated:") || startsWith(r["Test"], "Owner walkthrough:")))
            ctx.err("row " + gs + ": Test must start with 'Automated:' or 'Owner walkthrough:'");
        checkFeatureCell(ctx, "row " + gs + " Features", r["Features"]);
        const std::string status = r["Status"];
        if (status != kStatus[0] && status != kStatus[1])
            ctx.err("row " + gs + ": status '" + status + "' not in " + tupleRepr(kStatus));
        else if (status == kStatus[1] && existingPaths(ctx, rowValuesJoined(r)).empty())
            ctx.err("row " + gs + ": 'partially present (baseline)' needs an existing repository path in backticks");
        std::set<std::string> srcs;
        for (const auto& x : notetext::findall(srcRe(), r["Sources"])) srcs.insert(x);
        for (const char* need : {"310", "311"})
            if (!srcs.count(need)) ctx.err("row " + gs + ": Sources must cite S" + need);
    }
    for (int g = 1; g <= 18; ++g)
        if (!seen.count(g)) ctx.err("row G" + std::to_string(g) + ": guideline missing from traceability matrix");
    return std::to_string(seen.size()) + "/18 guidelines traced";
}

// ---- evidence references (MG-305, MG-308) ----
void verifyEvidence(Ctx& ctx, const std::string& fid, const std::string& cell) {
    std::vector<std::string> toks;
    for (const auto& t : notetext::findall(tickRe(), cell)) toks.push_back(py::strip(t));
    std::vector<std::string> texts;
    int refs = 0;
    for (const auto& t : toks) {
        std::smatch m;
        if (!std::regex_match(t, m, pathLineRe())) continue;
        ++refs;
        const std::string rel = m[1].str(), lineStr = m[2].str();
        const fs::path p = notetext::joinPath(ctx.root, rel);
        std::error_code ec;
        if (!fs::is_regular_file(p, ec)) {
            ctx.err(fid + ": evidence file " + rel + " does not exist");
            continue;
        }
        const std::string body = py::readText(p).value_or(std::string());
        const long long n = static_cast<long long>(std::count(body.begin(), body.end(), '\n')) +
                            (notetext::endsWith(body, "\n") ? 0 : 1);
        long long line = 0;
        bool big = lineStr.size() > 15;
        if (!big) line = std::stoll(lineStr);
        if (big || line < 1 || line > n)
            ctx.err(fid + ": evidence line " + lineStr + " beyond " + rel + " (" + std::to_string(n) + " lines)");
        texts.push_back(body);
    }
    if (refs == 0) ctx.err(fid + ": evidence needs at least one backticked path:line reference");
    for (const auto& t : toks) {
        if (std::regex_match(t, pathLineRe()) || contains(t, "/")) continue;
        bool found = false;
        for (const auto& b : texts) found = found || contains(b, t);
        if (!texts.empty() && !found) ctx.err(fid + ": identifier '" + t + "' not found in the cited files");
    }
}

// ---- MG-305 ----
std::vector<std::string> heuristics() {
    std::vector<std::string> out;
    for (int i = 1; i <= 10; ++i) out.push_back("H" + std::to_string(i));
    for (int i = 1; i <= 8; ++i) out.push_back("C" + std::to_string(i));
    return out;
}
const std::vector<std::string> kMg305Cov = {"ID", "Heuristic", "Findings", "Assessment"};
const std::vector<std::string> kMg305Cols = {"ID",       "Severity", "Heuristics",         "Location",
                                             "Evidence", "Reproduction steps", "Frequency, impact, persistence",
                                             "Recommendation", "Features"};

std::string profile305(Ctx& ctx) {
    static const std::regex commit(R"(\b[0-9a-f]{7,40}\b)"), fidRe(R"(F\d{2})"), sevRe(R"([1-4])"),
        hRe(R"(\b([HC]\d{1,2})\b)"), step1(R"((^|\s)1\.\s)"), step2(R"(\s2\.\s)"), fRe(R"(\bF\d{2}\b)");
    const auto hs18 = heuristics();
    const std::set<std::string> hset(hs18.begin(), hs18.end());
    const std::string method = section(ctx.text, "## Method").value_or(std::string());
    if (!contains(py::lowerAscii(method), "one evaluator"))
        ctx.err("Method must disclose the evaluator count ('one evaluator')");
    if (!notetext::search(commit, method)) ctx.err("Method must record the reviewed revision (commit id)");
    std::string h = "## Findings";
    Table t = table(ctx.text, h);
    std::vector<std::pair<std::string, std::set<std::string>>> findings;
    auto hasFinding = [&](const std::string& f) {
        for (const auto& [k, v] : findings)
            if (k == f) return true;
        return false;
    };
    if (expectHeader(ctx, h, t, kMg305Cols)) {
        int prev = 5;
        for (const auto& r : t.rows) {
            if (r.malformed) {
                ctx.err(h + ": malformed row '" + py::cpPrefix(r.raw, 60) + "'");
                continue;
            }
            const std::string fid = r["ID"];
            if (!notetext::fullmatch(fidRe, fid) || hasFinding(fid)) {
                ctx.err(h + ": bad or duplicate finding id '" + fid + "'");
                continue;
            }
            nonemptyCells(ctx, fid, r, kMg305Cols);
            std::string sev = r["Severity"];
            if (!notetext::fullmatch(sevRe, sev)) {
                ctx.err(fid + ": severity '" + sev + "' must be 1-4");
                sev = "0";
            } else if (std::stoi(sev) > prev) {
                ctx.err(fid + ": findings not sorted by severity (highest first)");
            }
            if (sev != "0") prev = std::min(prev, std::stoi(sev));
            const auto hs = notetext::findall(hRe, r["Heuristics"]);
            bool bad = hs.empty();
            for (const auto& x : hs) bad = bad || !hset.count(x);
            if (bad) ctx.err(fid + ": heuristics '" + r["Heuristics"] + "' must name H1-H10 or C1-C8");
            findings.emplace_back(fid, std::set<std::string>(hs.begin(), hs.end()));
            verifyEvidence(ctx, fid, r["Evidence"]);
            const std::string steps = r["Reproduction steps"];
            if (!(notetext::search(step1, steps) && notetext::search(step2, steps)))
                ctx.err(fid + ": reproduction steps need numbered steps '1.' and '2.'");
            checkFeatureCell(ctx, fid + " Features", r["Features"]);
        }
    }
    if (findings.empty()) ctx.err(h + ": no findings");
    h = "## Heuristic coverage";
    t = table(ctx.text, h);
    std::set<std::string> seen;
    if (expectHeader(ctx, h, t, kMg305Cov)) {
        for (const auto& r : t.rows) {
            if (r.malformed || !hset.count(r["ID"]) || seen.count(r["ID"])) {
                const std::string label = r.malformed ? r.raw : r["ID"];
                ctx.err(h + ": bad or duplicate row '" + py::cpPrefix(label, 40) + "'");
                continue;
            }
            const std::string id = r["ID"];
            seen.insert(id);
            nonemptyCells(ctx, id, r, kMg305Cov);
            const auto listedV = notetext::findall(fRe, r["Findings"], 0);
            const std::set<std::string> listed(listedV.begin(), listedV.end());
            for (const auto& f : listed)
                if (!hasFinding(f)) ctx.err("coverage row " + id + ": unknown finding " + f);
            std::set<std::string> expected;
            for (const auto& [f, hs] : findings)
                if (hs.count(id)) expected.insert(f);
            if (listed != expected)
                ctx.err("coverage row " + id + ": findings " +
                        py::reprList(std::vector<std::string>(listed.begin(), listed.end())) + " != findings naming it " +
                        py::reprList(std::vector<std::string>(expected.begin(), expected.end())));
            if (listed.empty() && py::lowerAscii(py::strip(r["Findings"])) != "none")
                ctx.err("coverage row " + id + ": write 'none' when no finding applies");
        }
    }
    for (const auto& x : hs18)
        if (!seen.count(x)) ctx.err("coverage row " + x + " missing");
    return std::to_string(findings.size()) + " findings, " + std::to_string(seen.size()) + "/18 heuristics assessed";
}

// ---- MG-306 ----
const std::vector<std::pair<std::string, std::vector<std::string>>> kDaws = {
    {"Ableton Live 12", {"S320"}}, {"Cubase Pro 16", {"S321"}}, {"Bitwig Studio", {"S323", "S324"}},
    {"FL Studio", {"S325"}},       {"Logic Pro", {"S322"}}};
const std::vector<std::string> kAltCols = {"ID", "Option", "Description", "Benefits", "Costs", "Decision"};
const std::vector<std::string> kAltDecisions = {"adopt", "adopt as option", "reject", "defer"};
const char* kNoCopy = "No vendor screenshots, icons, artwork, manual text or code are reproduced in this note.";

std::string profile306(Ctx& ctx) {
    std::vector<std::string> cols = {"Convention"};
    for (const auto& [d, s] : kDaws) cols.push_back(d);
    for (const char* c : {"MidiGenesis decision", "Sources", "Features"}) cols.push_back(c);
    if (!contains(section(ctx.text, "## Assets and copying").value_or(std::string()), kNoCopy))
        ctx.err("Assets and copying section lacks the no-copy statement");
    const auto& biblio = ctx.reg->biblio;
    for (const auto& ln : splitLines(ctx.text)) {
        std::set<std::string> ids;
        for (const auto& n : notetext::findall(srcRe(), ln))
            if (biblio.count("S" + n)) ids.insert("S" + n);
        for (const auto& sid : ids)
            if (!contains(py::lowerAscii(ln), "unverified"))
                ctx.err(sid + " is a bibliographic-record source; mark the line 'unverified': '" +
                        py::cpPrefix(py::strip(ln), 60) + "'");
    }
    std::string h = "## Convention comparison";
    Table t = table(ctx.text, h);
    int n = 0;
    if (expectHeader(ctx, h, t, cols)) {
        for (const auto& r : t.rows) {
            if (r.malformed) {
                ctx.err(h + ": malformed row '" + py::cpPrefix(r.raw, 60) + "'");
                continue;
            }
            ++n;
            const std::string conv = r["Convention"];
            nonemptyCells(ctx, conv.empty() ? "row " + std::to_string(n) : conv, r, cols);
            if (!notetext::search(srcRe(), r["Sources"])) ctx.err("row " + conv + ": Sources must cite registered source ids");
            checkFeatureCell(ctx, "row " + conv + " Features", r["Features"]);
        }
        if (n < 8) ctx.err(h + ": " + std::to_string(n) + " conventions; at least 8 conventions required");
    }
    std::set<std::string> cited;
    for (const auto& x : notetext::findall(srcRe(), ctx.text)) cited.insert("S" + x);
    int verified = 0;
    for (const auto& [d, sids] : kDaws) {
        bool ok = false;
        for (const auto& s : sids) ok = ok || (cited.count(s) && ctx.reg->byId.count(s) && !biblio.count(s));
        verified += ok ? 1 : 0;
    }
    if (verified < 4)
        ctx.err("only " + std::to_string(verified) + " DAWs backed by verified sources; at least 4 required");
    h = "## Alternatives";
    t = table(ctx.text, h);
    int alts = 0;
    if (expectHeader(ctx, h, t, kAltCols)) {
        for (const auto& r : t.rows) {
            if (r.malformed) {
                ctx.err(h + ": malformed row");
                continue;
            }
            ++alts;
            nonemptyCells(ctx, r["ID"], r, kAltCols);
            if (std::find(kAltDecisions.begin(), kAltDecisions.end(), r["Decision"]) == kAltDecisions.end())
                ctx.err(r["ID"] + ": decision '" + r["Decision"] + "' not in " + tupleRepr(kAltDecisions));
        }
        if (alts < 4) ctx.err(h + ": at least 4 alternatives required");
    }
    return std::to_string(n) + " conventions, " + std::to_string(verified) + " verified DAWs, " + std::to_string(alts) +
           " alternatives";
}

// ---- MG-307 ----
const std::vector<std::string> kMg307Cols = {"Source", "Study",  "Method",
                                             "Sample", "Verification", "Key findings",
                                             "Limits", "Design implications", "Features"};
const std::vector<std::string> kMg307Themes = {"Theme", "Studies", "Decision", "Features"};

std::string profile307(Ctx& ctx) {
    static const std::regex sid3(R"(S\d{3})");
    std::string h = "## Studies";
    Table t = table(ctx.text, h);
    std::set<std::string> studies;
    int full = 0;
    if (expectHeader(ctx, h, t, kMg307Cols)) {
        for (const auto& r : t.rows) {
            if (r.malformed) {
                ctx.err(h + ": malformed row");
                continue;
            }
            const std::string sid = r["Source"];
            if (!notetext::fullmatch(sid3, sid) || !ctx.reg->byId.count(sid) || studies.count(sid)) {
                ctx.err(h + ": bad, unknown or duplicate source '" + sid + "'");
                continue;
            }
            studies.insert(sid);
            nonemptyCells(ctx, sid, r, kMg307Cols);
            const py::Value* want = ctx.reg->byId.at(sid)->find("verification_level");
            const bool wantStr = want && want->isStr();
            if (!wantStr || r["Verification"] != want->str())
                ctx.err(sid + ": verification '" + r["Verification"] + "' != register '" + strOf(want) + "'");
            if (wantStr && want->str() == "bibliographic record")
                ctx.err(sid + ": a bibliographic-only record cannot count as a reviewed primary study");
            if (wantStr && want->str() == "full text") ++full;
            checkFeatureCell(ctx, sid + " Features", r["Features"]);
        }
        if (studies.size() < 5)
            ctx.err(h + ": " + std::to_string(studies.size()) + " studies; at least 5 primary studies required");
        if (full < 2) ctx.err(h + ": " + std::to_string(full) + " full-text studies; at least 2 required");
    }
    h = "## Synthesis";
    t = table(ctx.text, h);
    int themes = 0;
    if (expectHeader(ctx, h, t, kMg307Themes)) {
        for (const auto& r : t.rows) {
            if (r.malformed) {
                ctx.err(h + ": malformed row");
                continue;
            }
            ++themes;
            const std::string theme = r["Theme"];
            nonemptyCells(ctx, theme.empty() ? "theme " + std::to_string(themes) : theme, r, kMg307Themes);
            std::set<std::string> ids;
            for (const auto& x : notetext::findall(srcRe(), r["Studies"])) ids.insert("S" + x);
            int common = 0;
            for (const auto& x : ids) common += studies.count(x) ? 1 : 0;
            if (common < 2) ctx.err("theme '" + theme + "' needs at least 2 studies from the study table");
            checkFeatureCell(ctx, "theme '" + theme + "' Features", r["Features"]);
        }
        if (themes < 4) ctx.err(h + ": at least 4 themes required");
    }
    return std::to_string(studies.size()) + " primary studies, " + std::to_string(full) + " full text, " +
           std::to_string(themes) + " themes";
}

// ---- MG-308 ----
const std::vector<std::string> kMg308Check = {"ID", "Requirement", "Reference", "Measurable criterion", "Qt mapping", "Test",
                                              "Features"};
const std::vector<std::string> kMg308Contrast = {"ID",    "Context", "Foreground", "Background",
                                                 "Ratio", "Target",  "Result",     "Colour source"};
const std::vector<std::string> kWcag = {"1.1.1", "1.3.1", "1.4.1", "1.4.3", "1.4.11", "2.1.1", "2.1.2", "2.1.4", "2.2.2",
                                        "2.4.3", "2.4.7", "2.4.11", "2.5.7", "2.5.8", "3.3.1", "4.1.2", "4.1.3"};
const std::vector<std::string> kPlatform = {"S339", "S341", "S342"};
const std::vector<std::string> kKeys = {"Tab", "Enter", "Esc", "Space", "arrow", "Shift", "Ctrl", "Alt", "F6", "Delete"};

double lin(int c) {
    const double x = c / 255.0;
    return x <= 0.04045 ? x / 12.92 : std::pow((x + 0.055) / 1.055, 2.4);
}
double luminance(const std::string& hex) {
    const int r = std::stoi(hex.substr(0, 2), nullptr, 16), g = std::stoi(hex.substr(2, 2), nullptr, 16),
              b = std::stoi(hex.substr(4, 2), nullptr, 16);
    return 0.2126 * lin(r) + 0.7152 * lin(g) + 0.0722 * lin(b);
}
double contrastRatio(const std::string& a, const std::string& b) {
    double la = luminance(a), lb = luminance(b);
    if (la < lb) std::swap(la, lb);
    return (la + 0.05) / (lb + 0.05);
}

std::string profile308(Ctx& ctx) {
    static const std::regex iidRe(R"(A11Y-\d{2})"), scRe(R"(\b(\d\.\d\.\d{1,2})\b)"), digit(R"(\d)"),
        prop(R"(\b(Name|Role|ControlType|Value|State)\b)"), hexRe(R"(#([0-9A-Fa-f]{6}))"), ratioRe(R"((\d+\.\d\d):1)"),
        targetRe(R"((\d+(?:\.\d)?):1)");
    std::string h = "## Desktop checklist";
    Table t = table(ctx.text, h);
    int items = 0;
    std::set<std::string> covered, refs;
    if (expectHeader(ctx, h, t, kMg308Check)) {
        for (const auto& r : t.rows) {
            if (r.malformed) {
                ctx.err(h + ": malformed row");
                continue;
            }
            const std::string iid = r["ID"];
            if (!notetext::fullmatch(iidRe, iid)) {
                ctx.err(h + ": bad item id '" + iid + "'");
                continue;
            }
            ++items;
            nonemptyCells(ctx, iid, r, kMg308Check);
            for (const auto& x : notetext::findall(scRe, r["Reference"])) covered.insert(x);
            for (const auto& x : notetext::findall(srcRe(), r["Reference"])) refs.insert("S" + x);
            const std::string crit = r["Measurable criterion"];
            bool ok = notetext::search(digit, crit) || notetext::search(prop, crit);
            for (const auto& k : kKeys) ok = ok || contains(py::lowerAscii(crit), py::lowerAscii(k));
            if (!ok) ctx.err(iid + ": measurable criterion needs a number, key name or named property");
            if (!(startsWith(r["Test"], "Automated:") || startsWith(r["Test"], "Manual:")))
                ctx.err(iid + ": Test must start with 'Automated:' or 'Manual:'");
            checkFeatureCell(ctx, iid + " Features", r["Features"]);
        }
        if (items < 20) ctx.err(h + ": " + std::to_string(items) + " items; at least 20 required");
        for (const auto& sc : kWcag)
            if (!covered.count(sc)) ctx.err(h + ": WCAG criterion " + sc + " not covered by any item");
        for (const auto& sid : kPlatform)
            if (!refs.count(sid)) ctx.err(h + ": platform source " + sid + " not referenced by any item");
    }
    h = "## Contrast measurements";
    t = table(ctx.text, h);
    int n = 0;
    if (expectHeader(ctx, h, t, kMg308Contrast)) {
        for (const auto& r : t.rows) {
            if (r.malformed) {
                ctx.err(h + ": malformed row");
                continue;
            }
            const std::string cid = r["ID"];
            ++n;
            nonemptyCells(ctx, cid, r, kMg308Contrast);
            std::smatch fg, bg, ratio, target;
            const std::string fgs = r["Foreground"], bgs = r["Background"], rs = r["Ratio"], ts = r["Target"];
            if (!(std::regex_match(fgs, fg, hexRe) && std::regex_match(bgs, bg, hexRe) && std::regex_match(rs, ratio, ratioRe) &&
                  std::regex_match(ts, target, targetRe))) {
                ctx.err(cid + ": colours must be #RRGGBB, ratio N.NN:1 and target N:1");
                continue;
            }
            const double actual = contrastRatio(fg[1].str(), bg[1].str());
            const double stated = std::stod(ratio[1].str());
            if (std::abs(actual - stated) > 0.01)
                ctx.err(cid + ": stated ratio " + ratio[1].str() + " != computed " + py::fixed(actual, 2));
            const std::string want = actual >= std::stod(target[1].str()) ? "meets" : "below";
            if (r["Result"] != want) ctx.err(cid + ": result '" + r["Result"] + "' != '" + want + "'");
            verifyEvidence(ctx, cid, r["Colour source"]);
        }
        if (n < 6) ctx.err(h + ": at least 6 contrast rows required");
    }
    int req = 0;
    for (const auto& sc : kWcag) req += covered.count(sc) ? 1 : 0;
    return std::to_string(items) + " checklist items, " + std::to_string(req) + "/" + std::to_string(kWcag.size()) +
           " required criteria, " + std::to_string(n) + " contrast rows recomputed";
}

// ---- features ----
// The page that holds the five notes; notetext::notePart takes the part of one feature.
const char* const kNotesPage = "docs/lab/engineering/research/studio-research-notes.md";

struct Feature {
    std::string fid, doc;
    std::vector<std::string> sources, sections;
    std::string (*profile)(Ctx&);
};

const std::vector<Feature>& features() {
    static const std::vector<Feature> f = {
        {"MG-304", kNotesPage, {"S310", "S311"},
         {"## Traceability matrix", "## Trade-offs"}, profile304},
        {"MG-305", kNotesPage, {"S313", "S315", "S316", "S317"},
         {"## Heuristic coverage", "## Findings", "## Positive observations"}, profile305},
        {"MG-306", kNotesPage, {"S320", "S321", "S322", "S323", "S325"},
         {"## Convention comparison", "## Alternatives", "## Assets and copying"}, profile306},
        {"MG-307", kNotesPage,
         {"S326", "S327", "S328", "S329", "S330", "S331", "S332"}, {"## Studies", "## Synthesis"}, profile307},
        {"MG-308", kNotesPage,
         {"S335", "S336", "S337", "S340", "S341", "S342"}, {"## Desktop checklist", "## Contrast measurements"}, profile308},
    };
    return f;
}

const Feature* findFeature(const std::string& fid) {
    for (const auto& f : features())
        if (f.fid == fid) return &f;
    return nullptr;
}

std::size_t common(Ctx& ctx, const Feature& spec) {
    static const std::regex sid3(R"(S\d{3})");
    std::vector<std::string> secs = kCommonSections;
    secs.insert(secs.end(), spec.sections.begin(), spec.sections.end());
    for (const auto& s : secs)
        if (!section(ctx.text, s)) ctx.err("section '" + s + "' missing");
    if (!contains(section(ctx.text, "## Evidence status").value_or(std::string()), kMarker))
        ctx.err("Evidence status section lacks the marker sentence");
    const std::string low = py::lowerAscii(ctx.text);
    for (const auto& p : kForbidden)
        if (contains(low, p)) ctx.err("observed-user-evidence wording '" + p + "' is not allowed");
    std::set<std::string> cited;
    for (const auto& n : notetext::findall(srcRe(), ctx.text)) cited.insert("S" + n);
    auto informsFid = [&](const py::Value* s) {
        const py::Value* inf = s->find("informs");
        if (!inf || !inf->truthy() || !inf->isArr()) return false;
        for (const auto& x : inf->items())
            if (x.isStr() && x.str() == ctx.fid) return true;
        return false;
    };
    for (const auto& sid : cited) {
        const auto it = ctx.reg->byId.find(sid);
        if (it == ctx.reg->byId.end()) {
            ctx.err("cites unknown source " + sid + " (not in " + kRegister + ")");
            continue;
        }
        const int n = std::stoi(sid.substr(1));
        if (n >= 310 && n < 350) {
            if (!informsFid(it->second)) ctx.err("source " + sid + " does not list " + ctx.fid + " in informs");
            for (const auto& f : kRound3Fields) {
                const py::Value* v = it->second->find(f);
                if (!(v && v->isStr() && !py::strip(v->str()).empty()))
                    ctx.err("source " + sid + " lacks Round 3 field '" + f + "'");
            }
        }
    }
    for (const auto& sid : ctx.reg->order) {
        if (!notetext::fullmatch(sid3, sid)) continue;
        const int n = std::stoi(sid.substr(1));
        if (n >= 310 && n < 350 && informsFid(ctx.reg->byId.at(sid)) && !cited.count(sid))
            ctx.err("register source " + sid + " informs " + ctx.fid + " but the note never cites it");
    }
    for (const auto& need : spec.sources)
        if (!cited.count(need)) ctx.err("required source " + need + " not cited");
    return cited.size();
}

struct FeatureResult {
    std::vector<std::string> errs;
    std::optional<std::string> summary;  // nullopt: unreadable note
};

FeatureResult evaluate(const Feature& spec, const fs::path& root, const Register& reg, const std::string* textOverride) {
    std::string text;
    if (textOverride) {
        text = *textOverride;
    } else {
        std::string err;
        auto t = notetext::readUtf8(notetext::joinPath(root, spec.doc), &err);
        if (t && (text = notetext::notePart(*t, spec.fid)).empty()) err = "no note part for this feature";
        if (text.empty()) return {{"ERROR " + spec.fid + " cannot read " + spec.doc + ": " + err}, std::nullopt};
    }
    Ctx ctx{spec.fid, root, text, &reg, {}};
    const std::size_t n = common(ctx, spec);
    const std::string summary = spec.profile(ctx);
    return {ctx.errs, summary + ", " + std::to_string(n) + " sources cited"};
}

// The program run on one root with optional in-memory overrides (used by the CLI and the planted cases).
struct Overrides {
    const py::Value* reg = nullptr;
    std::string fid;  // feature whose note text is replaced
    const std::string* text = nullptr;
};

int runAll(const fs::path& root, const std::string& feature, const Overrides& ov) {
    std::vector<const Feature*> fids;
    if (feature == "all") {
        for (const auto& f : features()) fids.push_back(&f);
    } else {
        const Feature* f = findFeature(feature);
        if (!f) {
            std::cout << "ERROR unknown feature " << feature << "; known: MG-304, MG-305, MG-306, MG-307, MG-308\n";
            return kExitError;
        }
        fids.push_back(f);
    }
    py::Value loaded;
    const py::Value* regV = ov.reg;
    if (!regV) {
        std::string err;
        auto r = sreg::loadRegister(notetext::joinPath(root, kResearchDir), &err);
        if (!r) {
            std::cout << "ERROR cannot read " << kRegister << ": " << err << "\n";
            return kExitError;
        }
        loaded = std::move(*r);
        regV = &loaded;
    }
    const Register reg = view(*regV);
    std::vector<std::string> errs, oks;
    for (const Feature* f : fids) {
        const std::string* text = (ov.text && ov.fid == f->fid) ? ov.text : nullptr;
        auto res = evaluate(*f, root, reg, text);
        if (!res.summary) {
            std::cout << notetext::join(res.errs, "\n") << "\n";
            return kExitError;
        }
        errs.insert(errs.end(), res.errs.begin(), res.errs.end());
        if (res.errs.empty()) oks.push_back("round3 research " + f->fid + ": OK (" + *res.summary + ")");
    }
    if (!errs.empty()) {
        std::cout << notetext::join(errs, "\n") << "\n";
        std::cout << "FAIL: " << errs.size() << " violation(s)\n";
        return kExitDefects;
    }
    std::cout << notetext::join(oks, "\n") << "\n";
    return kExitOk;
}

// ---- planted cases (the former tests/scripts/test_round3_research_check.py) ----

std::string lineSub(const std::string& text, const char* pattern, const char* repl, int count = 0) {
    return notetext::subLines(text, std::regex(pattern), repl, count);
}

// Replaces the first match of `pattern` (searched over each line) with `fn(match)`.
template <class Fn>
std::string firstLineMatch(const std::string& text, const char* pattern, Fn fn) {
    const std::regex re(pattern);
    auto lines = notetext::splitNl(text);
    for (auto& ln : lines) {
        std::smatch m;
        if (std::regex_search(ln, m, re, std::regex_constants::match_continuous)) {
            ln = fn(m) + m.suffix().str();
            break;
        }
    }
    return notetext::join(lines, "\n");
}

// Lines with their '\n' (str.splitlines(keepends=True) on LF text).
std::vector<std::string> keepends(const std::string& s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (s[i] == '\n') {
            out.push_back(s.substr(start, i + 1 - start));
            start = i + 1;
        }
    if (start < s.size()) out.push_back(s.substr(start));
    return out;
}

// section_rows(t, heading, first_col) of the harness, then drop rows[keep:].
std::string cutRows(const std::string& t, const std::string& heading, const std::string& firstCol, std::size_t keep,
                    bool requireNext) {
    const auto a = t.find(heading);
    if (a == std::string::npos) return t;
    auto b = t.find("\n## ", a + 5);
    if (b == std::string::npos) {
        if (requireNext) return t;
        b = t.size();
    }
    const auto sec = keepends(t.substr(a, b - a));
    std::vector<std::size_t> rows;
    for (std::size_t i = 0; i < sec.size(); ++i)
        if (startsWith(sec[i], "| ") && !startsWith(sec[i], "| " + firstCol)) rows.push_back(i);
    std::set<std::size_t> drop(rows.begin() + static_cast<std::ptrdiff_t>(std::min(keep, rows.size())), rows.end());
    std::string out = t.substr(0, a);
    for (std::size_t i = 0; i < sec.size(); ++i)
        if (!drop.count(i)) out += sec[i];
    return out + t.substr(b);
}

py::Value* sourceById(py::Value& reg, const std::string& id) {
    for (auto& s : reg["sources"].items())
        if (s.isObj() && s.find("id") && s["id"].isStr() && s["id"].str() == id) return &s;
    return nullptr;
}

struct Case {
    std::string name, fid, needle;
    std::string text;     // mutated note (empty when the register is mutated)
    bool noteMutation = true;
    py::Value reg;
    bool missingNote = false;
};

std::vector<Case> cases(const std::map<std::string, std::string>& notes, const py::Value& reg) {
    std::vector<Case> out;
    auto note = [&](const std::string& name, const std::string& fid, const std::string& needle, std::string text) {
        out.push_back({name, fid, needle, std::move(text), true, reg, false});
    };
    auto regCase = [&](const std::string& name, const std::string& fid, const std::string& needle, py::Value r) {
        out.push_back({name, fid, needle, notes.at(fid), false, std::move(r), false});
    };
    const std::string& n304 = notes.at("MG-304");
    const std::string& n305 = notes.at("MG-305");
    const std::string& n306 = notes.at("MG-306");
    const std::string& n307 = notes.at("MG-307");
    const std::string& n308 = notes.at("MG-308");
    // common rules
    note("missing_evidence_marker", "MG-304", "marker sentence",
         notetext::replaceAll(n304, "No statement in this note is observed", "Nothing here is"));
    note("observed_evidence_wording", "MG-304", "our users", n304 + "\nOur users preferred the ghost layers.\n");
    note("unknown_source", "MG-304", "unknown source S349", n304 + "\nSee also S349.\n");
    {
        py::Value r = reg;
        if (py::Value* s = sourceById(r, "S311")) {
            auto& items = (*s)["informs"].items();
            for (auto it = items.begin(); it != items.end(); ++it)
                if (it->isStr() && it->str() == "MG-304") {
                    items.erase(it);
                    break;
                }
        }
        regCase("source_not_informing_feature", "MG-304", "S311 does not list MG-304", std::move(r));
    }
    {
        py::Value r = reg;
        if (py::Value* s = sourceById(r, "S310")) s->erase("method");
        regCase("source_missing_round3_field", "MG-304", "S310 lacks Round 3 field 'method'", std::move(r));
    }
    note("missing_section", "MG-304", "section '## Limitations' missing", notetext::replaceAll(n304, "## Limitations", "## Caveats"));
    out.push_back({"missing_note_exit_2", "MG-304", "", "", true, reg, true});
    // MG-304
    note("mg304_missing_guideline_row", "MG-304", "row G9: guideline missing", notetext::dropLinesStartingWith(n304, "| G9 |"));
    note("mg304_blank_cell", "MG-304", "row G4: column 'Requirement' empty",
         firstLineMatch(n304, R"(\| G4 \|[^|]*\|[^|]*\|[^|]*\|)", [](const std::smatch& m) {
             const std::string s = m.str();
             const auto cut = s.rfind('|', s.size() - 2);
             return s.substr(0, cut + 1) + "  |";
         }));
    note("mg304_wrong_phase", "MG-304", "row G7: phase", lineSub(n304, R"((\| G7 \|[^|]*\|) When wrong \|)", "$1 Over time |"));
    note("mg304_feature_out_of_range", "MG-304", "MG-999 outside", lineSub(n304, R"((\| G1 \|.*?)MG-(\d{3}))", "$1MG-999", 1));
    {
        std::string outText;
        for (const auto& ln : keepends(n304)) {
            if (startsWith(ln, "| G") && contains(ln, "partially present (baseline)"))
                outText += std::regex_replace(ln, std::regex("`[^`]*/[^`]*`"), "the code");
            else
                outText += ln;
        }
        note("mg304_partial_without_path", "MG-304", "needs an existing repository path", outText);
    }
    note("mg304_not_applicable", "MG-304", "'not applicable' is not allowed",
         lineSub(n304, R"((\| G5 \|[^|]*\|[^|]*\|[^|]*\|)[^|]*\|)", "$1 not applicable |"));
    note("mg304_test_prefix", "MG-304", "row G2: Test must start",
         lineSub(n304, R"((\| G2 \|(?:[^|]*\|){5}) (Automated|Owner walkthrough):)", "$1 Maybe:"));
    note("mg304_missing_required_source_in_row", "MG-304", "row G18: Sources must cite S311",
         lineSub(n304, R"((\| G18 \|.*)S311)", "$1S312"));
    // MG-305
    note("mg305_unknown_identifier", "MG-305", "identifier 'actionDoesNotExist' not found",
         lineSub(n305, R"((\| F01 \|(?:[^|]*\|){3}))", "$1 `actionDoesNotExist`", 1));
    note("mg305_missing_file", "MG-305", "src/gui/nope.cpp does not exist",
         lineSub(n305, R"((\| F02 \|(?:[^|]*\|){3}))", "$1 `src/gui/nope.cpp:1`", 1));
    note("mg305_line_out_of_range", "MG-305", "line 99999 beyond",
         lineSub(n305, R"((\| F03 \|(?:[^|]*\|){3}))", "$1 `src/gui/editors.cpp:99999`", 1));
    {
        // swap: move the last finding row before the first one.
        static const std::regex frow(R"(\| F\d\d \|)");
        auto lines = keepends(n305);
        std::vector<std::size_t> rows;
        for (std::size_t i = 0; i < lines.size(); ++i)
            if (notetext::endsWith(lines[i], "\n") && std::regex_search(lines[i], frow, std::regex_constants::match_continuous))
                rows.push_back(i);
        std::string moved;
        if (!rows.empty()) {
            const std::string last = lines[rows.back()];
            lines.erase(lines.begin() + static_cast<std::ptrdiff_t>(rows.back()));
            for (std::size_t i = 0; i < lines.size(); ++i)
                if (std::regex_search(lines[i], frow, std::regex_constants::match_continuous)) {
                    lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(i), last);
                    break;
                }
        }
        for (const auto& l : lines) moved += l;
        note("mg305_severity_order", "MG-305", "not sorted by severity", moved);
    }
    note("mg305_missing_coverage_row", "MG-305", "coverage row H6 missing", notetext::dropLinesStartingWith(n305, "| H6 |"));
    note("mg305_missing_steps", "MG-305", "F01: reproduction steps",
         firstLineMatch(n305, R"(\| F01 \|.*)", [](const std::smatch& m) {
             return std::regex_replace(m.str(), std::regex(R"(\b2\. )"), "then ");
         }));
    note("mg305_coverage_inconsistent", "MG-305", "coverage row H1",
         firstLineMatch(n305, R"(\| H1 \|[^|]*\|([^|]*)\|)", [](const std::smatch& m) {
             std::vector<std::string> ids;
             for (const auto& x : notetext::splitNl(notetext::replaceAll(m[1].str(), ",", "\n")))
                 if (startsWith(py::strip(x), "F")) ids.push_back(py::strip(x));
             std::vector<std::string> rest(ids.size() > 1 ? ids.begin() + 1 : ids.end(), ids.end());
             if (rest.empty()) rest = {"none"};
             const std::string whole = m.str();
             const auto g1 = static_cast<std::size_t>(m.position(1));
             return whole.substr(0, g1) + " " + notetext::join(rest, ", ") + " " + whole.substr(g1 + m[1].length());
         }));
    note("mg305_bad_severity", "MG-305", "F01: severity", lineSub(n305, R"((\| F01 \|) \d \|)", "$1 5 |"));
    // MG-306
    note("mg306_no_copy_statement_missing", "MG-306", "no-copy statement",
         notetext::replaceAll(n306, kNoCopy, "Assets were handled carefully."));
    {
        py::Value r = reg;
        if (py::Value* s = sourceById(r, "S322")) s->set("verification_level", py::Value::string("bibliographic record"));
        regCase("mg306_unverified_not_marked", "MG-306", "S322 is a bibliographic-record source", std::move(r));
    }
    note("mg306_too_few_conventions", "MG-306", "at least 8 conventions",
         cutRows(n306, "## Convention comparison", "Convention", 7, true));
    note("mg306_empty_decision", "MG-306", "column 'MidiGenesis decision' empty",
         firstLineMatch(n306, R"((\| Edit scope control \|(?:[^|]*\|){5})[^|]*\|)",
                        [](const std::smatch& m) { return m[1].str() + "  |"; }));
    note("mg306_bad_alternative_decision", "MG-306", "A1: decision",
         lineSub(n306, R"((\| A1 \|(?:[^|]*\|){4}) [^|]*\|)", "$1 maybe |", 1));
    // MG-307
    note("mg307_too_few_studies", "MG-307", "at least 5 primary studies", cutRows(n307, "## Studies", "Source", 4, false));
    note("mg307_empty_limits", "MG-307", "column 'Limits' empty",
         lineSub(n307, R"((\| S328 \|(?:[^|\n]*\|){5})[^|\n]*\|)", "$1  |", 1));
    note("mg307_verification_mismatch", "MG-307", "S327: verification",
         lineSub(n307, R"((\| S327 \|(?:[^|\n]*\|){3}) abstract \|)", "$1 full text |", 1));
    {
        std::string t = n307;
        const auto a = t.find("## Synthesis");
        if (a != std::string::npos) {
            auto b = t.find("\n## ", a + 5);
            if (b == std::string::npos) b = t.size();
            auto sec = keepends(t.substr(a, b - a));
            for (auto& ln : sec)
                if (startsWith(ln, "| ") && !startsWith(ln, "| Theme")) {
                    std::vector<std::string> parts;  // ln.split("|")
                    std::size_t start = 0;
                    for (std::size_t k = 0; k <= ln.size(); ++k)
                        if (k == ln.size() || ln[k] == '|') {
                            parts.push_back(ln.substr(start, k - start));
                            start = k + 1;
                        }
                    static const std::regex s3(R"(S\d{3})");
                    const auto ids = notetext::findall(s3, parts.size() > 2 ? parts[2] : "", 0);
                    if (parts.size() > 2 && !ids.empty()) parts[2] = " " + ids[0] + " ";
                    ln = notetext::join(parts, "|");
                    break;
                }
            std::string joined;
            for (const auto& l : sec) joined += l;
            t = t.substr(0, a) + joined + t.substr(b);
        }
        note("mg307_single_study_theme", "MG-307", "needs at least 2 studies", t);
    }
    // MG-308
    note("mg308_wrong_ratio", "MG-308", "C01: stated ratio",
         firstLineMatch(n308, R"((\| C01 \|(?:[^|\n]*\|){3}) (\d+\.\d\d):1 \|)", [](const std::smatch& m) {
             return m[1].str() + " " + py::fixed(std::stod(m[2].str()) + 0.5, 2) + ":1 |";
         }));
    note("mg308_wrong_result", "MG-308", "C01: result", firstLineMatch(n308, R"(\| C01 \|.*)", [](const std::smatch& m) {
             const std::string row = m.str();
             return contains(row, "| meets |") ? notetext::replaceAll(row, "| meets |", "| below |")
                                               : notetext::replaceAll(row, "| below |", "| meets |");
         }));
    note("mg308_missing_criterion", "MG-308", "criterion 2.5.7 not covered", notetext::replaceAll(n308, "2.5.7", "2.5.x"));
    note("mg308_unlabelled_test", "MG-308", "A11Y-01: Test must start",
         lineSub(n308, R"((\| A11Y-01 \|(?:[^|\n]*\|){4}) (Automated|Manual):)", "$1 Someday:", 1));
    return out;
}

bool loadInputs(const fs::path& root, std::map<std::string, std::string>* notes, py::Value* reg) {
    std::string err;
    for (const auto& f : features()) {
        auto t = notetext::readUtf8(notetext::joinPath(root, f.doc), &err);
        if (!t) return false;
        (*notes)[f.fid] = notetext::notePart(*t, f.fid);
        if ((*notes)[f.fid].empty()) return false;
    }
    auto r = sreg::loadRegister(notetext::joinPath(root, kResearchDir), &err);
    if (!r) return false;
    *reg = std::move(*r);
    return true;
}

int plant(const fs::path& root, const fs::path& out) {
    std::map<std::string, std::string> notes;
    py::Value reg;
    if (!loadInputs(root, &notes, &reg)) {
        std::cout << "ERROR cannot read the Round 3 notes or the register\n";
        return kExitError;
    }
    // Every backticked repository file of the notes (':<line>' removed), as the harness's make_root copied them.
    std::set<std::string> refs = {"src/gui/editors.cpp"};
    for (const auto& [fid, text] : notes)
        for (const auto& tok : notetext::findall(tickRe(), text)) {
            std::string rel = py::strip(tok);
            static const std::regex lineSuffix(R"(:\d+$)");
            rel = std::regex_replace(rel, lineSuffix, "");
            if (contains(rel, "/") && !contains(rel, " ")) refs.insert(rel);
        }
    auto write = [&](const std::string& name, const std::string& mutFid, const std::string* text, const py::Value& r,
                     bool dropNote) {
        const fs::path dir = out / notetext::caseDir(name);
        notetext::writeFile(dir, "tools/repo_check/data/research/sources.json", sreg::legacyText(r));
        std::string page;  // all notes of the case in the one page they share
        for (const auto& f : features()) {
            if (f.fid == mutFid && dropNote) continue;
            const std::string& body = (f.fid == mutFid && text) ? *text : notes.at(f.fid);
            page += "<!-- note: " + f.fid + " -->\n" + body + (body.ends_with('\n') ? "" : "\n");
        }
        notetext::writeFile(dir, kNotesPage, page);
        for (const auto& rel : refs) notetext::copyFile(notetext::joinPath(root, rel), notetext::joinPath(dir, rel));
    };
    write("clean copy", "", nullptr, reg, false);
    int n = 1;
    for (const auto& c : cases(notes, reg)) {
        write(c.name, c.fid, c.missingNote ? nullptr : &c.text, c.reg, c.missingNote);
        ++n;
    }
    std::cout << "round3 research plant: " << n << " cases written\n";
    return kExitOk;
}

int run(const Context& ctx) {
    if (auto out = notetext::option(ctx.args, "--plant")) return plant(ctx.root, pathFromUtf8(*out));
    const std::string feature = notetext::option(ctx.args, "--feature").value_or("all");
    return runAll(ctx.root, feature, Overrides{});
}

void selfTest(Cases& cs, const Context& ctx) {
    std::map<std::string, std::string> notes;
    py::Value reg;
    if (!loadInputs(ctx.root, &notes, &reg)) {
        cs.expect("inputs", false, "cannot read the Round 3 notes or the register");
        return;
    }
    int total = 0, detected = 0;
    // live tree and unmodified copy pass
    {
        Context live = ctx;
        live.args = {"--feature", "all"};
        const auto o = runCaptured(run, live);
        bool allOk = o.exit == kExitOk;
        for (const auto& f : features()) allOk = allOk && o.contains("round3 research " + f.fid + ": OK");
        cs.expect("live_repository_passes", allOk, "the live notes must pass");
    }
    for (const auto& c : cases(notes, reg)) {
        ++total;
        if (c.missingNote) {
            TempTree t("r3");
            t.write("tools/repo_check/data/research/sources.json", sreg::legacyText(reg));
            const auto o = [&] {
                std::ostringstream buf;
                std::streambuf* old = std::cout.rdbuf(buf.rdbuf());
                const int e = runAll(t.root(), "MG-304", Overrides{});
                std::cout.rdbuf(old);
                return e;
            }();
            const bool ok = o == kExitError;
            detected += ok ? 1 : 0;
            cs.expect(c.name, ok, "expected exit 2");
            continue;
        }
        if (c.noteMutation && c.text == notes.at(c.fid)) {
            cs.expect(c.name, false, "mutation did not change the note");
            continue;
        }
        std::ostringstream buf;
        std::streambuf* old = std::cout.rdbuf(buf.rdbuf());
        const int e = runAll(ctx.root, c.fid, Overrides{&c.reg, c.fid, &c.text});
        std::cout.rdbuf(old);
        const bool ok = e == kExitDefects && contains(buf.str(), c.needle);
        detected += ok ? 1 : 0;
        cs.expect(c.name, ok, "expected exit 1 with '" + c.needle + "'");
    }
    if (detected == total)
        std::cout << "round3 research selftest: all " << total << " defects detected\n";
    else
        std::cout << "round3 research selftest: " << (total - detected) << " of " << total << " defects missed\n";
}

}  // namespace

MG_REPO_CHECK(human_factors_notes, "round3-research", "Round 3 human-factors research notes (MG-304..MG-308)", run, selfTest);

}  // namespace mg::repo_check
