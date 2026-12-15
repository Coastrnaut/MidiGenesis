// round6-migration (CTest governance.round6_migration): read-only, offline audit of the Round 6 ledger migration
// (records, manifests, id map, proposals and experiments against their sources), with the helpers it shares from the
// earlier audits; the --self-test cases are its planted negatives. Provenance: MG-867.
//
//   mg_repo_check round6-migration [--root DIR] [--work DIR --round N] [--git EXE]
//       [--ledger P] [--manifest P] [--amend-manifest P ...] [--id-map P] [--proposal P] [--experiments P]
//       [--plans R1 R2 R3 R4 R5 ACTIVE] [--round6-plan P] [--round5-source P | --round5-source-rev REV]
//       [--baseline-ledger P] [--no-validators] [--no-paths] [--self-test] [--parity DIR]
//
// Proves that the Round 6 activation kept the cumulative plan and ledger consistent: the Round 5 archive equals
// autocreator.md at the Round 5 plan revision; the six plan documents define MG-001 to the last amendment id once each,
// in their own ranges, with a dependency line; the active plan's index rows; Round 6 entries match round6-plan.md, which
// matches a fresh render of the research proposal through the frozen id map plus the amendment pairs; the id map; the
// append and amendment manifests; the ledger state (pre-extend, extended or amended) with the prior records unchanged
// against the ledger at round6.baseline_revision, or at REWRITE_REV after the 2026-12-05 history rewrite (re-gated,
// annotation and evidence-backed changes allowed); the Round 6
// path rules; and the ledger validator (run in process). The Round 5 audit validator is retired (MG-867).
// The plan comparisons are structural (chore/plan-render-robust-checks, 2026-12-05): MG ids once each and in order,
// titles, phases, predecessor sets, spec slugs and research ids, with whitespace, padding and line wrapping ignored and
// the scope/acceptance wording of round6-plan.md not compared; a harmless re-render passes, a real change still fails.
//
// mg_repo_check starts no process: `git show` and `git merge-base --is-ancestor` go through the R6-277 job protocol
// (doc_jobs.h; driver tests/repo_check/drivers/r6-277-jobs.cmake). Without the driver, --round5-source and
// --baseline-ledger replace the git reads and a re-gated record cannot be accepted.
// Exit 0 OK, 1 problems (or a failed self-test case), 2 unreadable input or unavailable git revision.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "ledger/archive.h"
#include "ledger/canon.h"
#include "ledger/commands.h"
#include "ledger/json.h"
#include "ledger/ledger.h"
#include "ledger/pyfmt.h"
#include "doc_jobs.h"
#include "repo_check.h"
#include "ledger/round.h"
#include "ledger/sha256.h"
#include "ledger/text.h"

namespace mg::repo_check {
namespace {

using mgledger::Value;
using std::string;
using std::vector;
namespace docjobs = mg::repo_check::docjobs;

const char* const ROUND5_SOURCE_REV = "267597a384439e5e656c085303ecb348b267f1f3";
// History rewrite 2026-12-05 (owner-authorized force push): filter-branch removed .autonomy/evidence, logs and
// checkpoints from every commit, so every commit id changed; REWRITE_REV remapped the ledger's ids (old -> new) and
// nothing else (proved before commit: map-substituted old blobs == new blobs, byte-identical; the map is not tracked).
// The ledger blob at round6.baseline_revision keeps the old ids, so the historical records are audited against the
// ledger at REWRITE_REV; the records' identity and state must not have regressed from round6.baseline_revision to it,
// and the baseline digest still binds round6.baseline_revision. Changes before the rewrite were audited by the gates
// that recorded them.
const char* const REWRITE_REV = "745d60617bc6b819f0e71b2d0113fc4331ad6585";
const char* const REWRITE_DECISION =
    "history rewrite 2026-12-05 (owner-authorized force push): source_revision ids remapped, no other field changed";
const char* const ARCHIVE = "docs/lab/engineering/rounds/archive/autocreator-round5.md";
const char* const ACTIVE = "docs/lab/engineering/autocreator.md";
const char* const ROUND6_DIR = "docs/lab/engineering/rounds/round6";
const char* const ROUND6_PLAN = "docs/lab/engineering/rounds/round6/round6-plan.md";
const char* const MANIFEST = "docs/lab/engineering/rounds/round6/ledger-append.json";
const char* const ID_MAP = "docs/lab/engineering/rounds/round6/id-map.json";
const char* const RESEARCH_DIR = "docs/lab/round6";
const char* const PROPOSAL = "docs/lab/round6/ledger-proposal.json";
const char* const EXPERIMENTS = "docs/lab/round6/experiments-r6.md";
const char* const OWNER_PLAN = "docs/lab/round6/round6-plan.md";
const char* const RESEARCH_TEXTS[] = {"docs/lab/round6/round6-plan.md", "docs/lab/round6/prompts.md",
                                      "docs/lab/round6/experiments-r6.md"};
const char* const MANIFEST_FORMAT = "midigenesis.round6.ledger_append_provenance";
const char* const AMEND_FORMAT = "midigenesis.round6.ledger_amendment_provenance";
const long long HIST = 643, NEW = 184, FIRST = 644, TOTAL = 827;
const std::pair<const char*, const char*> DEFAULT_PLANS[] = {
    {"round1", "docs/lab/engineering/rounds/archive/autocreator-round1.md"},
    {"round2", "docs/lab/engineering/rounds/archive/autocreator-round2.md"},
    {"round3", "docs/lab/engineering/rounds/archive/autocreator-round3.md"},
    {"round4", "docs/lab/engineering/rounds/archive/autocreator-round4.md"},
    {"round5", "docs/lab/engineering/rounds/archive/autocreator-round5.md"},
    {"active", "docs/lab/engineering/autocreator.md"}};
const char* const ENGINEERING_OUTPUTS[] = {"results/",         "evidence-build.json", "id-map.json",
                                           "claim-table-rules.md", "evidence-release/", "ledger-append.json",
                                           "final-reconciliation.md"};
const char* const IDENTITY[] = {"id", "name", "phase", "predecessors", "slug", "spec_path", "scope", "acceptance"};
const char* const EM = " \xE2\x80\x94 ";  // " — "
const char* const PHASE_PREFIX = "### Phase \xE2\x80\x94 ";
const int kPending = 3;

// ---------------------------------------------------------------------------------------------- small helpers

struct InputError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Report {
    vector<string> problems, allowed, info;
    string state;
};

string mg3(long long n) {
    char b[32];
    std::snprintf(b, sizeof b, "MG-%03lld", n);
    return b;
}

long long num(const string& fid) {  // int(fid.split("-")[1]), -1 on failure
    const auto d = fid.find('-');
    if (d == string::npos) return -1;
    const auto rest = fid.substr(d + 1);
    const auto d2 = rest.find('-');
    const string part = d2 == string::npos ? rest : rest.substr(0, d2);
    try {
        return mgledger::pyIntOfString(part);
    } catch (...) {
        return -1;
    }
}
long long numV(const Value& v) { return v.isString() ? num(v.text) : -1; }

bool isMgId(const string& s) {  // re.fullmatch(r"MG-\d{3}", s)
    return s.size() == 6 && s.compare(0, 3, "MG-") == 0 && std::isdigit(static_cast<unsigned char>(s[3])) &&
           std::isdigit(static_cast<unsigned char>(s[4])) && std::isdigit(static_cast<unsigned char>(s[5]));
}

const Value kNull{};
const Value& get(const Value& d, std::string_view k) {  // d.get(k) on a dict, None otherwise
    if (!d.isObject()) return kNull;
    const Value* v = d.find(k);
    return v ? *v : kNull;
}
string cj(const Value& v) { return mgledger::canon(v); }
string repr(const Value& v) { return mgledger::pyRepr(v); }
string str(const Value& v) { return mgledger::pyStr(v); }
bool eq(const Value& a, const Value& b) { return mgledger::pyEq(a, b); }
bool truthy(const Value& v) { return mgledger::pyTruthy(v); }
Value S_(const string& s) { return Value::str(s); }
Value I(long long n) { return Value::integer(n); }
vector<Value> items(const Value& v) {  // v or [] as a list (non-lists: empty)
    return v.isArray() ? v.arr : vector<Value>{};
}
string join(const vector<string>& v, const string& sep) {
    string o;
    for (size_t i = 0; i < v.size(); ++i) o += (i ? sep : "") + v[i];
    return o;
}
string span(const vector<string>& ids) { return ids.empty() ? string("none") : ids.front() + ".." + ids.back(); }
string lf(string s) { return docjobs::replaceAll(std::move(s), "\r\n", "\n"); }
string rstripWs(string s) {
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\n' || s.back() == '\r' ||
                          s.back() == '\v' || s.back() == '\f'))
        s.pop_back();
    return s;
}
string stripWs(const string& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\n' || s[a] == '\r' || s[a] == '\v' || s[a] == '\f')) ++a;
    return rstripWs(s.substr(a));
}
bool startsWith(const string& s, const string& p) { return s.compare(0, p.size(), p) == 0; }
bool asciiWs(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; }
// Runs of ASCII whitespace as one space, none at either end: the form in which a re-render's whitespace, padding and
// line wrapping no longer matter.
string collapseWs(const string& s) {
    string o;
    bool gap = false;
    for (char c : s) {
        if (asciiWs(c)) {
            gap = !o.empty();
            continue;
        }
        if (gap) o += ' ';
        gap = false;
        o += c;
    }
    return o;
}

// check_ids(ids, first, last, label, r) of the Round 3 audit
bool checkIds(const vector<Value>& ids, long long first, long long last, const string& label, Report& r) {
    vector<string> expected;
    for (long long i = first; i <= last; ++i) expected.push_back(mg3(i));
    bool same = ids.size() == expected.size();
    for (size_t i = 0; same && i < ids.size(); ++i) same = ids[i].isString() && ids[i].text == expected[i];
    if (same) return true;
    std::map<string, int> counts;  // str(id) -> n (ids are strings in practice)
    vector<string> order;
    for (const auto& i : ids) {
        const string k = str(i);
        if (!counts.count(k)) order.push_back(k);
        ++counts[k];
    }
    const std::set<string> exp(expected.begin(), expected.end());
    for (const auto& fid : expected)
        if (!counts.count(fid)) r.problems.push_back(fid + " id: missing from " + label);
    for (const auto& [fid, n] : counts) {
        if (n > 1) r.problems.push_back(fid + " id: duplicate in " + label + " (" + std::to_string(n) + " times)");
        if (!exp.count(fid))
            r.problems.push_back(fid + " id: unexpected in " + label + " (expected " +
                                 (expected.empty() ? string() : expected.front()) + ".." +
                                 (expected.empty() ? string() : expected.back()) + ")");
    }
    if (ids.size() != expected.size()) {
        r.problems.push_back(label + " count: " + std::to_string(ids.size()) + " records, expected " +
                             std::to_string(expected.size()));
    } else {
        std::set<string> got;
        for (const auto& i : ids) got.insert(str(i));
        if (got == exp) {
            size_t k = 0;
            while (k < ids.size() && str(ids[k]) == expected[k]) ++k;
            r.problems.push_back(str(ids[k]) + " id: out of order in " + label + " at position " + std::to_string(k + 1) +
                                 " (expected " + expected[k] + ")");
        }
    }
    return false;
}

// ---------------------------------------------------------------------------------------------- plan parsing

struct PlanEntry {
    string id, name, doc;
    std::optional<string> phase;
    bool dep = false;
    vector<string> preds;
    string slug, scope, acceptance;
    string research;  // the research id of the "**Research id:** R6-NNN." line, empty when none
};

std::optional<std::pair<string, string>> heading(const string& line) {  // ^#### (MG-\d{3}) — (.+)$
    if (!startsWith(line, "#### MG-") || line.size() < 11) return std::nullopt;
    const string id = line.substr(5, 6);
    if (!isMgId(id)) return std::nullopt;
    if (line.compare(11, std::string(EM).size(), EM) != 0) return std::nullopt;
    const string rest = line.substr(11 + std::string(EM).size());
    if (rest.empty()) return std::nullopt;
    return std::make_pair(id, rest);
}

string stripPeriod(string s) {
    s = stripWs(s);
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

bool slugChars(const string& s) {
    if (s.empty()) return false;
    for (char c : s)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
    return true;
}

// DEP regex of the Round 3 audit
bool depLine(const string& line, string& dep, string& slug, string& scope, string& acc) {
    const string p0 = "**Dependency:** ";
    if (!startsWith(line, p0)) return false;
    const size_t dot = line.find('.', p0.size());
    if (dot == string::npos || dot == p0.size()) return false;
    dep = line.substr(p0.size(), dot - p0.size());
    const string p1 = ". **Spec slug:** ";
    if (line.compare(dot, p1.size(), p1) != 0) return false;
    const size_t s0 = dot + p1.size();
    const string p2 = ". **Scope:** ";
    // ([a-z0-9-]+) followed by ". **Scope:** ": the slug run ends at the first character outside the class
    size_t s1 = s0;
    while (s1 < line.size() && slugChars(string(1, line[s1]))) ++s1;
    if (s1 == s0 || line.compare(s1, p2.size(), p2) != 0) return false;
    slug = line.substr(s0, s1 - s0);
    const size_t c0 = s1 + p2.size();
    const string p3 = " **Acceptance:** ";
    const size_t a = line.find(p3, c0 + 1);
    if (a == string::npos) return false;
    const size_t acc0 = a + p3.size();
    if (acc0 >= line.size()) return false;
    scope = line.substr(c0, a - c0);
    acc = line.substr(acc0);
    return true;
}

// A "### Phase — X" heading in any whitespace form: X with its whitespace collapsed.
std::optional<string> phaseHeading(const string& line) {
    const string t = collapseWs(line);
    if (startsWith(t, PHASE_PREFIX) && t.size() > std::string(PHASE_PREFIX).size())
        return t.substr(std::string(PHASE_PREFIX).size());
    return std::nullopt;
}
// A "#### MG-NNN — Title" heading in any whitespace form: (id, title with its whitespace collapsed).
std::optional<std::pair<string, string>> looseHeading(const string& line) {
    if (line.empty() || line[0] != '#') return std::nullopt;
    return heading(collapseWs(line));
}

// Plan entries of one document. Whitespace-tolerant: headings in any spacing, and the dependency paragraph may be
// wrapped over several lines (joined up to the next blank or heading line, whitespace collapsed), so a re-render that
// only changes spacing, padding or line wrapping parses to the same entries.
vector<PlanEntry> parsePlan(const string& doc, const string& text) {
    vector<PlanEntry> out;
    std::optional<string> phase;
    const vector<string> lines = splitLines(text);
    for (size_t i = 0; i < lines.size(); ++i) {
        const string& line = lines[i];
        if (auto ph = phaseHeading(line)) {
            phase = *ph;
            continue;
        }
        if (auto h = looseHeading(line)) {
            PlanEntry e;
            e.id = h->first;
            e.name = h->second;
            e.phase = phase;
            e.doc = doc;
            out.push_back(e);
            continue;
        }
        if (!out.empty() && out.back().research.empty() && startsWith(stripWs(line), "**Research id:** ")) {
            const string t = collapseWs(line);
            size_t a = std::string("**Research id:** ").size(), b = a;
            while (b < t.size() && t[b] != '.' && t[b] != ' ' && t[b] != ',') ++b;
            out.back().research = t.substr(a, b - a);
            continue;
        }
        if (out.empty() || out.back().dep || !startsWith(stripWs(line), "**Dependency:** ")) continue;
        string para = stripWs(line);
        while (i + 1 < lines.size() && !stripWs(lines[i + 1]).empty() && stripWs(lines[i + 1])[0] != '#')
            para += " " + stripWs(lines[++i]);
        para = collapseWs(para);
        string dep, slug, scope, acc;
        if (depLine(para, dep, slug, scope, acc)) {
            auto& e = out.back();
            e.dep = true;
            dep = stripWs(dep);
            e.preds.clear();
            if (dep != "none") {
                size_t st = 0;
                for (;;) {
                    const size_t c = dep.find(',', st);
                    e.preds.push_back(stripWs(dep.substr(st, c == string::npos ? string::npos : c - st)));
                    if (c == string::npos) break;
                    st = c + 1;
                }
            }
            e.slug = slug;
            e.scope = stripPeriod(scope);
            e.acceptance = stripPeriod(acc);
        }
    }
    return out;
}

// entry_blocks(text): ID -> entry text from its heading to the next heading line, first occurrence wins
std::pair<vector<string>, std::map<string, string>> entryBlocks(const string& text) {
    vector<string> order;
    std::map<string, string> out;
    std::optional<string> cur;
    vector<string> buf;
    auto lines = docjobs::splitNl(lf(text));
    lines.push_back("## end");
    for (const auto& line : lines) {
        if (startsWith(line, "#### ") || startsWith(line, "### ") || startsWith(line, "## ")) {
            if (cur && !out.count(*cur)) {
                out[*cur] = rstripWs(join(buf, "\n"));
                order.push_back(*cur);
            }
            if (auto h = heading(line)) {
                cur = h->first;
                buf = {line};
            } else {
                cur.reset();
                buf.clear();
            }
            continue;
        }
        if (cur) buf.push_back(line);
    }
    return {order, out};
}

// ---------------------------------------------------------------------------------------------- inputs

struct Paths6 {
    std::map<string, string> texts;  // relative path -> text (read_text: replace errors, universal newlines)
    std::set<string> files;
};

struct Inputs {
    Value ledger, manifest, idMap, proposal;
    string experiments;
    vector<std::pair<string, string>> plans;  // (doc, text)
    string round6Plan, archive, source;
    std::optional<Value> baseline;
    std::optional<Value> rewriteBaseline;  // the ledger at REWRITE_REV (history rewrite 2026-12-05), when readable
    std::optional<Paths6> paths;
    std::map<string, std::optional<Value>> amendManifests;  // name -> manifest (nullopt: given as None)
};

// ---------------------------------------------------------------------------------------------- scope

struct Am {
    string name, date, provenance, manifest, note;
    vector<string> ids;
    vector<std::pair<string, string>> pairs;
    long long baseCount = 0;
};
struct Scope {
    vector<string> appliedNames;
    vector<Am> amendments;
    vector<string> amended, errors;
    std::set<string> engineering;  // MG ids of engineering amendments: ledger records without a research plan entry
    vector<mgledger::R6PredEdit> predEdits;  // followups1205: predecessor edits of existing entries, in order
    long long newAll = NEW, totalAll = TOTAL;
};

Scope scope(const Value& idMap, const Value& proposal) {
    Scope s;
    const auto sc = mgledger::round6Scope(idMap.isObject() ? idMap : Value{Value::Kind::Object}, proposal);
    s.appliedNames = sc.appliedNames;
    s.errors = sc.errors;
    long long base = TOTAL;
    for (const auto& a : sc.resolved) {
        Am m;
        m.name = a.name;
        m.date = a.date;
        m.provenance = a.provenance;
        for (const auto& [researchId, id] : a.pairs) m.ids.push_back(id);
        m.ids.insert(m.ids.end(), a.mgOnly.begin(), a.mgOnly.end());  // MG-870: engineering amendment MG ids
        s.engineering.insert(a.mgOnly.begin(), a.mgOnly.end());
        s.predEdits.insert(s.predEdits.end(), a.predEdits.begin(), a.predEdits.end());
        m.pairs = a.pairs;
        m.baseCount = base;
        m.manifest = string(ROUND6_DIR) + "/ledger-amend-" + a.name + ".json";
        m.note = "R6 amendment " + a.name + ": " + a.provenance;
        base += static_cast<long long>(m.ids.size());
        s.amendments.push_back(m);
    }
    for (const auto& a : s.amendments) s.amended.insert(s.amended.end(), a.ids.begin(), a.ids.end());
    s.newAll = NEW + static_cast<long long>(s.amended.size() - s.engineering.size());
    s.totalAll = TOTAL + static_cast<long long>(s.amended.size());
    return s;
}

std::pair<long long, long long> docRange(const string& doc, const Scope& S) {
    if (doc == "round1") return {1, 136};
    if (doc == "round2") return {137, 301};
    if (doc == "round3") return {302, 581};
    if (doc == "round4") return {582, 611};
    if (doc == "round5") return {612, 643};
    if (doc == "active") return {FIRST, S.totalAll};
    return {0, -1};
}

// ---------------------------------------------------------------------------------------------- audit parts

using PlanMap = std::map<string, PlanEntry>;

void auditArchive(const string& archive, const string& source, Report& r) {
    if (lf(archive) == lf(source))
        r.info.push_back("archive: byte-identical to autocreator.md at " + string(ROUND5_SOURCE_REV).substr(0, 7) + " (" +
                         std::to_string(lf(source).size()) + " committed bytes)");
    else
        r.problems.push_back("archive " + string(ARCHIVE) + " differs from autocreator.md at " +
                             string(ROUND5_SOURCE_REV).substr(0, 7) + " (must be byte-identical)");
}

// A feature index row "| MG-NNN | Name | state |" in any cell padding: (id, name). The name keeps any inner "|" (the
// cells between the id and the last cell); the state cell is one word.
std::optional<std::pair<string, string>> indexRow(const string& line) {
    const string t = stripWs(line);
    if (t.size() < 2 || t.front() != '|' || t.back() != '|') return std::nullopt;
    vector<string> cells;
    size_t st = 1;
    for (;;) {
        const size_t p = t.find('|', st);
        if (p == string::npos || p == t.size() - 1) {
            cells.push_back(t.substr(st, t.size() - 1 - st));
            break;
        }
        cells.push_back(t.substr(st, p - st));
        st = p + 1;
    }
    if (cells.size() < 3) return std::nullopt;
    const string id = stripWs(cells.front()), state = stripWs(cells.back());
    if (!isMgId(id) || state.empty()) return std::nullopt;
    for (char c : state)
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || static_cast<unsigned char>(c) >= 0x80))
            return std::nullopt;
    const string name = stripWs(join(vector<string>(cells.begin() + 1, cells.end() - 1), "|"));
    if (name.empty()) return std::nullopt;
    return std::make_pair(id, name);
}

// The structure of one plan entry that a re-render must keep: title, phase, predecessors (as a set), spec slug and
// research id. Scope and acceptance wording are not part of it (the ledger and manifests bind them, see auditRecords).
vector<std::pair<string, string>> structureFields(const PlanEntry& e) {
    vector<string> preds = e.preds;
    std::sort(preds.begin(), preds.end());
    return {{"title", e.name},
            {"phase", e.phase ? *e.phase : string("(none)")},
            {"predecessors", preds.empty() ? string("none") : join(preds, ", ")},
            {"spec slug", e.dep ? e.slug : string("(no dependency line)")},
            {"research id", e.research.empty() ? string("(none)") : e.research}};
}

// Compares the entry structure of `got` (the document under audit) with `want` (the reference): the MG ids, each once
// and in the same order, and every structure field. Problems name the id, the field and both values; `what` prefixes
// each message and `against` names the reference.
void compareStructure(const vector<PlanEntry>& want, const vector<PlanEntry>& got, const string& what,
                      const string& against, Report& r) {
    vector<string> wi, gi;
    for (const auto& e : want) wi.push_back(e.id);
    for (const auto& e : got) gi.push_back(e.id);
    if (wi != gi) {
        std::map<string, int> wc, gc;
        for (const auto& i : wi) ++wc[i];
        for (const auto& i : gi) ++gc[i];
        const size_t before = r.problems.size();
        for (const auto& [id, n] : wc) {
            if (!gc.count(id)) r.problems.push_back(what + " " + id + " missing; it is in " + against);
            if (n > 1) r.problems.push_back(against + " " + id + " appears " + std::to_string(n) + " times");
        }
        for (const auto& [id, n] : gc) {
            if (!wc.count(id)) r.problems.push_back(what + " " + id + " is not in " + against);
            if (n > 1) r.problems.push_back(what + " " + id + " appears " + std::to_string(n) + " times (duplicate)");
        }
        const bool sets = r.problems.size() == before;
        if (sets)
            for (size_t k = 0; k < gi.size(); ++k)
                if (gi[k] != wi[k]) {
                    r.problems.push_back(what + " " + gi[k] + " out of order at position " + std::to_string(k + 1) + " (" +
                                         against + " has " + wi[k] + ")");
                    break;
                }
    }
    std::map<string, const PlanEntry*> wm;
    for (const auto& e : want) wm.emplace(e.id, &e);
    std::set<string> seen;
    for (const auto& g : got) {
        auto it = wm.find(g.id);
        if (it == wm.end() || !seen.insert(g.id).second) continue;
        const auto gf = structureFields(g), wf = structureFields(*it->second);
        for (size_t k = 0; k < gf.size(); ++k)
            if (gf[k].second != wf[k].second)
                r.problems.push_back(what + " " + g.id + " " + gf[k].first + " differs from " + against + ": " +
                                     mgledger::pyReprString(gf[k].second) + " vs " + mgledger::pyReprString(wf[k].second));
    }
}

PlanMap auditPlans(const Inputs& x, Report& r, const Scope& S) {
    vector<PlanEntry> entries;
    for (const auto& [doc, text] : x.plans) {
        auto es = parsePlan(doc, text);
        entries.insert(entries.end(), es.begin(), es.end());
    }
    vector<Value> ids;
    for (const auto& e : entries) ids.push_back(S_(e.id));
    const bool ok = checkIds(ids, 1, S.totalAll, "plans", r);
    std::map<string, int> perDoc;
    for (const auto& e : entries) ++perDoc[e.doc];
    for (const auto& e : entries) {
        const auto [lo, hi] = docRange(e.doc, S);
        if (!(lo <= num(e.id) && num(e.id) <= hi))
            r.problems.push_back(e.id + " plan: declared in " + e.doc + ", expected range " + mg3(lo) + ".." + mg3(hi));
        if (!e.dep) r.problems.push_back(e.id + " plan: heading in " + e.doc + " has no dependency/slug/scope line");
    }
    if (ok) {
        vector<string> parts;
        for (const char* d : {"round1", "round2", "round3", "round4", "round5", "active"})
            parts.push_back(string(d) + " " + std::to_string(perDoc[d]));
        r.info.push_back("ids: plans " + std::to_string(entries.size()) + " contiguous (" + join(parts, ", ") + ")");
    }
    string active;
    for (const auto& [doc, text] : x.plans)
        if (doc == "active") active = text;  // dict(plans): the last wins
    vector<const PlanEntry*> activeEntries;
    for (const auto& e : entries)
        if (e.doc == "active") activeEntries.push_back(&e);
    std::map<string, int> rows;
    std::map<string, string> names;
    for (const auto& line : docjobs::splitNl(active))
        if (auto row = indexRow(line)) {
            ++rows[row->first];
            names[row->first] = row->second;
        }
    for (const auto* e : activeEntries) {
        if (rows[e->id] != 1)
            r.problems.push_back(e->id + " index: " + std::to_string(rows[e->id]) +
                                 " row(s) in the active plan's feature index (expected 1)");
        else if (collapseWs(names[e->id]) != e->name)
            r.problems.push_back(e->id + " index: row name differs from the entry heading");
    }
    // Structure, not bytes (owner-approved speed-up 2026-12-05): a re-render that changes only whitespace, wording of
    // scope or acceptance, table padding or line wrapping passes; an MG id dropped, renumbered, duplicated or moved, or a
    // changed title, phase, predecessor, spec slug or research id fails. The scope and acceptance text of every Round 6
    // record stays bound to the active plan through the manifests and the ledger (auditRecords).
    const vector<PlanEntry> own = parsePlan("round6-plan", lf(x.round6Plan));
    std::set<string> ownIds;
    for (const auto& e : own) ownIds.insert(e.id);
    {
        vector<PlanEntry> act;  // the active plan's copies of the round6-plan.md entries, in the active plan's order
        for (const auto* e : activeEntries)
            if (ownIds.count(e->id)) act.push_back(*e);
        vector<PlanEntry> ownInAct;
        std::set<string> actIds;
        for (const auto& e : act) actIds.insert(e.id);
        for (const auto& e : own)
            if (actIds.count(e.id)) ownInAct.push_back(e);
        const size_t before = r.problems.size();
        compareStructure(ownInAct, act, "plan: active entry", ROUND6_PLAN, r);
        for (size_t i = before; i < r.problems.size(); ++i)  // "MG-NNN plan: active entry ..." as before
            if (startsWith(r.problems[i], "plan: active entry MG-")) {
                const string id = r.problems[i].substr(19, 6);
                r.problems[i] = id + " plan: active entry differs from " + ROUND6_PLAN + " (" +
                                r.problems[i].substr(26) + ")";
            }
    }
    for (const auto* e : activeEntries)
        if (!ownIds.count(e->id) && FIRST <= num(e->id) && num(e->id) <= S.totalAll &&
            !S.engineering.count(e->id))
            r.problems.push_back(e->id + " plan: not in " + ROUND6_PLAN);
    if (static_cast<long long>(ownIds.size()) != S.newAll)
        r.problems.push_back(string(ROUND6_PLAN) + ": " + std::to_string(ownIds.size()) + " entries, expected " +
                             std::to_string(S.newAll));
    const auto rr = mgledger::round6RenderAmended(fs::path(), x.proposal,
                                                  x.idMap.isObject() ? x.idMap : Value{Value::Kind::Object});
    vector<string> errs = rr.errors;  // S["errors"] + prepare_amended refusals (the facade returns both)
    if (!errs.empty()) {
        for (size_t i = 0; i < errs.size() && i < 20; ++i) r.problems.push_back("proposal: " + errs[i]);
    } else {
        const vector<PlanEntry> fresh = parsePlan("render", lf(rr.section));
        const size_t before = r.problems.size();
        compareStructure(fresh, own, ROUND6_PLAN,
                         string("a fresh render of ") + PROPOSAL + " (frozen id map plus the amendment pairs)", r);
        if (r.problems.size() == before) {
            std::map<string, int> perPhase;
            vector<string> phaseOrder;
            for (const auto& e : own) {
                const string p = e.phase ? *e.phase : string("(none)");
                if (!perPhase.count(p)) phaseOrder.push_back(p);
                ++perPhase[p];
            }
            r.info.push_back("plan section: " + std::to_string(rr.entries) +
                             " entries equal a fresh render of the proposal in structure (ids and order, titles, "
                             "phases, predecessors, spec slugs, research ids; frozen id map, " +
                             std::to_string(S.amended.size() - S.engineering.size()) + " amended; " + std::to_string(phaseOrder.size()) +
                             " phases)");
        }
    }
    if (!rr.deferred.empty() && errs.empty()) {
        std::set<string> held;
        for (const auto& d : rr.deferred) {
            const auto a = d.find(" (");
            if (a == string::npos) continue;
            const string rest = d.substr(a + 2);
            held.insert(rest.substr(0, rest.find(')')));
        }
        r.info.push_back("deferred: " + std::to_string(rr.deferred.size()) + " proposal predecessor(s) of existing entries (" +
                         join(vector<string>(held.begin(), held.end()), ", ") +
                         ") name later amended ids; existing predecessors kept");
    }
    PlanMap out;
    for (const auto& e : entries) out[e.id] = e;
    return out;
}

// proposal_notes(entry) of ledger.py
vector<string> proposalNotes(const Value& e) {
    vector<string> out = {"R6 id: " + str(get(e, "r6"))};
    for (const char* k : {"speckit_prompts", "paper_claims", "theme", "experiments", "evidence_expected", "files", "kind",
                          "cost"}) {
        const Value* v = e.find(k);
        if (!v) continue;
        out.push_back(string("R6 proposal ") + k + ": " + (v->isString() ? v->text : mgledger::dumpCompact(*v, false, false)));
    }
    return out;
}

Value strList(const vector<string>& v) {
    Value a{Value::Kind::Array};
    for (const auto& s : v) a.arr.push_back(S_(s));
    return a;
}

using Notes = std::map<string, vector<string>>;

// Counter keyed by Python hash key, with str() of the key for sorting and messages
struct Count {
    Value key;
    int n = 0;
};
vector<Count> counter(const vector<Value>& vals) {
    vector<Count> out;
    std::map<string, size_t> idx;
    for (const auto& v : vals) {
        const string k = mgledger::pyHashKey(v);
        auto it = idx.find(k);
        if (it == idx.end()) {
            idx[k] = out.size();
            out.push_back({v, 1});
        } else {
            ++out[it->second].n;
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const Count& a, const Count& b) { return str(a.key) < str(b.key); });
    return out;
}

string textSha256(const string& data) { return mgledger::sha256Hex(lf(data)); }

Notes auditIdMap(const Inputs& x, Report& r, const Scope& S) {
    const Value& idMap = x.idMap;
    vector<Value> feats;
    for (const auto& f : items(get(idMap, "features")))
        if (f.isObject()) feats.push_back(f);
    vector<Value> r6v, mgv;
    for (const auto& f : feats) {
        r6v.push_back(get(f, "r6"));
        mgv.push_back(get(f, "mg"));
    }
    const auto r6s = counter(r6v), mgs = counter(mgv);
    const size_t before = r.problems.size();
    const std::pair<const char*, Value> hdr[] = {{"format", S_("midigenesis.round6.id_map")},
                                                 {"first", S_(mg3(FIRST))},
                                                 {"count", I(S.newAll)},
                                                 {"frozen_count", I(NEW)}};
    for (const auto& [k, v] : hdr) {
        const Value* g = idMap.isObject() ? idMap.find(k) : nullptr;
        if (!g || !eq(*g, v))
            r.problems.push_back(string("id map ") + k + ": " + (g ? repr(*g) : "None") + ", expected " + repr(v));
    }
    for (const auto& e : S.errors) r.problems.push_back("id map: " + e);
    for (const auto& c : r6s)
        if (c.n > 1) r.problems.push_back("id map: R6 id " + str(c.key) + " appears " + std::to_string(c.n) + " times");
    for (const auto& c : mgs) {
        if (c.n > 1) r.problems.push_back("id map: MG id " + str(c.key) + " appears " + std::to_string(c.n) + " times");
        if (!(c.key.isString() && isMgId(c.key.text) && FIRST <= num(c.key.text) && num(c.key.text) <= S.totalAll))
            r.problems.push_back("id map: MG id " + repr(c.key) + " outside " + mg3(FIRST) + ".." + mg3(S.totalAll));
    }
    std::map<string, Value> got;  // hash key of r6 -> mg (last wins)
    for (const auto& f : feats) got[mgledger::pyHashKey(get(f, "r6"))] = get(f, "mg");
    auto gotGet = [&](const Value& k) -> Value {
        auto it = got.find(mgledger::pyHashKey(k));
        return it == got.end() ? Value{} : it->second;
    };
    std::map<string, Value> pids;
    for (const auto& f : items(get(x.proposal, "features"))) pids[mgledger::pyHashKey(get(f, "id"))] = get(f, "id");
    std::map<string, Value> r6set;
    for (const auto& c : r6s) r6set[mgledger::pyHashKey(c.key)] = c.key;
    auto sortedByStr = [](vector<Value> v) {
        std::stable_sort(v.begin(), v.end(), [](const Value& a, const Value& b) { return str(a) < str(b); });
        return v;
    };
    vector<Value> missing, notIn;
    for (const auto& [k, v] : pids)
        if (!r6set.count(k)) missing.push_back(v);
    for (const auto& [k, v] : r6set)
        if (!pids.count(k)) notIn.push_back(v);
    for (const auto& v : sortedByStr(missing)) r.problems.push_back("id map: proposal R6 id " + str(v) + " missing");
    for (const auto& v : sortedByStr(notIn)) r.problems.push_back("id map: R6 id " + str(v) + " not in the proposal");
    // frozen part
    {
        std::map<string, Value> frozen;  // str(note)[7:] -> manifest id
        for (const auto& f : items(get(x.manifest, "features"))) {
            for (const auto& n : items(get(f, "notes"))) {
                const string s = str(n);
                if (startsWith(s, "R6 id: ")) {
                    frozen[mgledger::pySliceFrom(s, 7)] = get(f, "id");
                    break;
                }
            }
        }
        vector<string> diff;
        for (const auto& [k, v] : frozen)
            if (!eq(gotGet(S_(k)), v)) diff.push_back(k);
        if (!diff.empty())
            r.problems.push_back("id map: " + std::to_string(diff.size()) +
                                 " R6 id(s) map differently from the frozen extend mapping (R6 id notes of " + MANIFEST +
                                 "), first " + diff[0] + ": " + str(gotGet(S_(diff[0]))) + " vs " + str(frozen[diff[0]]));
    }
    vector<std::pair<string, string>> pairs;
    for (const auto& a : S.amendments) pairs.insert(pairs.end(), a.pairs.begin(), a.pairs.end());
    for (const auto& [researchId, m] : pairs)
        if (!eq(gotGet(S_(researchId)), S_(m)))
            r.problems.push_back("id map: amended " + researchId + " maps to " + str(gotGet(S_(researchId))) +
                                 ", expected " + m +
                                 " (round6_bootstrap.AMENDMENTS)");
    if (r.problems.size() == before) {
        std::set<string> amendedR6;
        for (const auto& p : pairs) amendedR6.insert(p.first);
        Value base = idMap;
        Value fv{Value::Kind::Array};
        for (const auto& e : feats) {
            const Value& rv = get(e, "r6");
            if (!(rv.isString() && amendedR6.count(rv.text))) fv.arr.push_back(e);
        }
        base.set("features", fv);
        const Value want = mgledger::round6AmendedIdMap(fs::path(), base, x.proposal, S.appliedNames);
        std::map<string, Value> wf;
        for (const auto& e : items(get(want, "features"))) wf[str(get(e, "r6"))] = e;
        auto unbatched = [](const Value* v) {
            Value o{Value::Kind::Object};
            if (v && v->isObject())
                for (const auto& m : v->obj)
                    if (m.key != "batch") o.set(m.key, m.value);
            return o;
        };
        for (const auto& [researchId, m] : pairs) {
            const Value* e = nullptr;
            for (const auto& f : feats)
                if (eq(get(f, "r6"), S_(researchId))) {
                    e = &f;
                    break;
                }
            auto w = wf.find(researchId);
            if (e && cj(unbatched(e)) != cj(unbatched(w == wf.end() ? nullptr : &w->second)))
                r.problems.push_back("id map: amended entry " + researchId +
                                     " differs from the proposal (name or proposal-only keys)");
        }
        if (cj(get(idMap, "amendments")) != cj(get(want, "amendments")))
            r.problems.push_back("id map: `amendments` header differs from round6_bootstrap.AMENDMENTS");
    }
    const string sha = textSha256(x.experiments);
    const Value& have = get(idMap, "experiments_r6_sha256");
    if (!eq(have, S_(sha)))
        r.problems.push_back("id map experiments_r6_sha256 " + repr(have) + " is not the sha256 of " + EXPERIMENTS + " (" +
                             sha + "); the preregistration freeze reference does not match");
    if (r.problems.size() == before)
        r.info.push_back("id map: " + std::to_string(r6s.size()) + " R6 ids <-> " + std::to_string(mgs.size()) + " MG ids (" +
                         std::to_string(NEW) + " frozen, " + std::to_string(S.amended.size() - S.engineering.size()) +
                         " amended), equal to the extend manifest and the amendment pairs; freeze reference sha256 " +
                         sha.substr(0, 12));
    Notes notes;
    for (const auto& f : feats)
        if (get(f, "mg").isString() && truthy(get(f, "r6"))) notes[get(f, "mg").text] = proposalNotes(f);
    return notes;
}

Value planIdentityValue(const PlanEntry& p, const string& k) {
    if (k == "name") return S_(p.name);
    if (k == "phase") return p.phase ? S_(*p.phase) : Value{};
    if (k == "predecessors") return strList(p.preds);
    if (k == "slug") return S_(p.slug);
    if (k == "scope") return S_(p.scope);
    if (k == "acceptance") return S_(p.acceptance);
    char b[16];
    std::snprintf(b, sizeof b, "%03lld", num(p.id));
    return S_("specs/" + string(b) + "-" + p.slug);  // spec_path
}

Value sortedList(const Value& v) {
    Value o{Value::Kind::Array};
    o.arr = mgledger::pySorted(items(v));
    return o;
}

// Notes as the plan wrote them: `mg_ledger set --reopen-owner` appends an "owner reopen <time> (pass -> <state>): 
// <reason>" entry to a passed feature it reopens (MG-882, 2026-12-06); that entry is ledger history, not plan text, so
// it is left out before notes are compared with the manifest or the id map. Likewise an "amendment note: ..." entry
// (lead decision 2026-12-07, reversible): `mg_ledger lint` requires an amendment added after the gate to be named in
// the ledger notes (AMENDMENT-UNREFERENCED), and that note is ledger history too (first case: MG-663 amendments/001.md
// for the paper archive move). A "Path note <date>: ..." entry is ledger history as well: the lead records there where a
// file named in the plan text moved to (first case 2026-12-12: scripts/owner -> cmake/owner on MG-865, MG-868, MG-869);
// the plan text itself is unchanged.
Value planNotes(const Value& v) {
    if (v.kind != Value::Kind::Array) return v;
    Value o{Value::Kind::Array};
    for (const auto& n : v.arr)
        if (!(n.isString() && (n.text.rfind("owner reopen ", 0) == 0 || n.text.rfind("amendment note: ", 0) == 0 ||
                               n.text.rfind("Path note ", 0) == 0)))
            o.arr.push_back(n);
    return o;
}

void auditRecords(const vector<Value>& records, const PlanMap& plan, const Notes& notes, const string& label, Report& r,
                  const std::map<string, Value>* ref) {
    for (const auto& f : records) {
        const string fid = str(get(f, "id"));
        if (ref) {
            auto it = ref->find(fid);
            if (it != ref->end()) {
                vector<string> keys(std::begin(IDENTITY), std::end(IDENTITY));
                keys.push_back("notes");
                for (const auto& k : keys)
                    if (k == "notes" ? cj(planNotes(get(it->second, k))) != cj(planNotes(get(f, k)))
                                     : cj(get(it->second, k)) != cj(get(f, k)))
                        r.problems.push_back(fid + " " + k + ": ledger value differs from manifest");
            }
        } else {
            auto n = notes.find(fid);
            const Value want = n == notes.end() ? Value{} : strList(n->second);
            if (cj(planNotes(get(f, "notes"))) != cj(want)) r.problems.push_back(fid + " notes: " + label + " notes differ from the id map");
        }
        auto p = plan.find(fid);
        if (p == plan.end() || !p->second.dep) continue;
        for (const char* k : {"name", "phase", "predecessors", "slug", "scope", "acceptance", "spec_path"}) {
            Value v = planIdentityValue(p->second, k), cur = get(f, k);
            if (string(k) == "predecessors") {
                v = sortedList(v);
                cur = sortedList(cur);
            } else if (cur.isString() && string(k) != "slug" && string(k) != "spec_path") {
                cur = S_(collapseWs(cur.text));  // the plan side is parsed whitespace-collapsed (re-render tolerance)
            }
            if (cj(v) != cj(cur)) r.problems.push_back(fid + " " + k + ": " + label + " value differs from plan");
        }
    }
}

bool pendingNone(const Value& f) {
    return eq(get(f, "state"), S_("pending")) && !truthy(get(f, "evidence")) && !truthy(get(f, "checks")) &&
           !truthy(get(f, "source_revision"));
}

vector<Value> auditManifest(const Value& manifest, const PlanMap& plan, const Notes& notes, Report& r) {
    const std::pair<const char*, Value> hdr[] = {
        {"format", S_(MANIFEST_FORMAT)}, {"historical_count", I(HIST)}, {"new_count", I(NEW)}, {"cumulative_count", I(TOTAL)}};
    for (const auto& [k, v] : hdr) {
        const Value* g = manifest.isObject() ? manifest.find(k) : nullptr;
        if (!g || !eq(*g, v))
            r.problems.push_back(string("manifest ") + k + ": " + (g ? repr(*g) : "None") + ", expected " + repr(v));
    }
    const vector<Value> mf = items(get(manifest, "features"));
    vector<Value> ids;
    for (const auto& f : mf) ids.push_back(get(f, "id"));
    checkIds(ids, FIRST, TOTAL, "manifest", r);
    for (const auto& f : mf)
        if (!pendingNone(f))
            r.problems.push_back(str(get(f, "id")) + " manifest: state " + repr(get(f, "state")) +
                                 " with evidence/checks, expected pending with none");
    auditRecords(mf, plan, notes, "manifest", r, nullptr);
    return mf;
}

Notes amendNotes(const Notes& notes, const Am& a) {
    Notes o;
    for (const auto& fid : a.ids) {
        auto it = notes.find(fid);
        vector<string> v = it == notes.end() ? vector<string>{} : it->second;
        v.push_back(a.note);
        o[fid] = v;
    }
    return o;
}

vector<Value> auditAmendManifest(const Value& manifest, const PlanMap& plan, const Notes& notes, Report& r, const Am& a) {
    const string label = a.baseCount == TOTAL ? string("amendment manifest") : "amendment manifest " + a.name;
    const long long n = static_cast<long long>(a.ids.size());
    const std::pair<const char*, Value> hdr[] = {{"format", S_(AMEND_FORMAT)},
                                                 {"amendment", S_(a.name)},
                                                 {"base_count", I(a.baseCount)},
                                                 {"new_count", I(n)},
                                                 {"cumulative_count", I(a.baseCount + n)}};
    for (const auto& [k, v] : hdr) {
        const Value* g = manifest.isObject() ? manifest.find(k) : nullptr;
        if (!g || !eq(*g, v)) r.problems.push_back(label + " " + k + ": " + (g ? repr(*g) : "None") + ", expected " + repr(v));
    }
    const vector<Value> mf = items(get(manifest, "features"));
    if (!a.ids.empty()) {
        vector<Value> ids;
        for (const auto& f : mf) ids.push_back(get(f, "id"));
        checkIds(ids, num(a.ids.front()), num(a.ids.back()), label, r);
    }
    for (const auto& f : mf)
        if (!pendingNone(f))
            r.problems.push_back(str(get(f, "id")) + " " + label + ": state " + repr(get(f, "state")) +
                                 " with evidence/checks, expected pending with none");
    auditRecords(mf, plan, amendNotes(notes, a), label, r, nullptr);
    return mf;
}

// ---------------------------------------------------------------------------------------------- historical records

// Answers `git merge-base --is-ancestor old new` through the job protocol (or not at all without the driver).
struct Ancestry {
    docjobs::Jobs* jobs = nullptr;
    fs::path root;
    string git = "git";
    bool query(const string& oldRev, const string& newRev) {
        if (!jobs || !jobs->enabled()) return false;
        const string id = "anc-" + mgledger::sha256Hex(oldRev + " " + newRev).substr(0, 16);
        auto res = jobs->get(id, root, {git, "merge-base", "--is-ancestor", oldRev, newRev}, 120);
        return res && res->exit == 0;
    }
};

bool allChecksZero(const vector<Value>& checks) {
    for (const auto& c : checks)
        if (!eq(get(c, "exit_code"), I(0))) return false;
    return true;
}
// Owner 2026-12-05: .autonomy/evidence/ is local only (not in git). A recorded file there that is absent from this
// checkout is accepted (a fresh clone or CI has none); any other recorded file must exist.
bool localOnlyAbsent(const fs::path& root, const string& rel) {
    std::error_code ec;
    return rel.rfind(".autonomy/evidence/", 0) == 0 && !fs::exists(root / pathFromUtf8(rel), ec);
}

bool evidenceFiles(const fs::path& root, const vector<Value>& ev) {
    std::error_code ec;
    for (const auto& e : ev)
        if (!fs::is_regular_file(root / pathFromUtf8(str(e)), ec) && !localOnlyAbsent(root, str(e))) return false;
    return true;
}

bool regated(const Value& b, const Value& c, const fs::path& root, Ancestry& anc) {
    const Value &oldV = get(b, "source_revision"), &newV = get(c, "source_revision");
    const vector<Value> checks = items(get(c, "checks")), ev = items(get(c, "evidence"));
    if (!truthy(oldV) || !truthy(newV) || checks.empty() || ev.empty() || !allChecksZero(checks)) return false;
    if (!evidenceFiles(root, ev)) return false;
    return anc.query(str(oldV), str(newV));
}

const char* const REFREEZE_ID = "MG-104";
const char* const REFREEZE_DECISION = "owner 2026-12-01 \"Re-freeze and update\" (REAPER 7.86 import)";
const char* const REFREEZE_EVIDENCE = ".autonomy/evidence/MG-104/reaper-20261201T2020Z/README.md";

bool refrozen(const Value& c, const fs::path& root) {
    const vector<Value> checks = items(get(c, "checks")), ev = items(get(c, "evidence"));
    if (checks.empty() || ev.empty() || !allChecksZero(checks)) return false;
    if (!evidenceFiles(root, ev)) return false;
    std::error_code ec;
    if (!fs::is_regular_file(root / pathFromUtf8(REFREEZE_EVIDENCE), ec) && !localOnlyAbsent(root, REFREEZE_EVIDENCE))
        return false;
    for (const auto& e : items(get(get(c, "real_validation"), "evidence")))
        if (eq(get(e, "path"), S_(REFREEZE_EVIDENCE))) return true;
    return false;
}

bool resetTarget(const Value& bs, const Value& cs) {
    if (!bs.isString() || !cs.isString()) return false;
    const string b = bs.text, c = cs.text;
    if (b == "pass") return c == "pending" || c == "in_progress" || c == "blocked" || c == "failed";
    if (b == "blocked" || b == "failed") return c == "pending" || c == "in_progress";
    return false;
}

void auditHistorical(const std::map<string, Value>& cur, const Value& baseline, Report& r, long long count,
                     const string& rev, const fs::path& root, Ancestry& anc) {
    const size_t allowedBefore = r.allowed.size();
    vector<Value> base = items(get(baseline, "features"));
    if (static_cast<long long>(base.size()) > count) base.resize(static_cast<size_t>(count));
    vector<Value> ids;
    for (const auto& f : base) ids.push_back(get(f, "id"));
    if (!checkIds(ids, 1, count, "baseline ledger", r)) return;
    long long unchanged = 0;
    const std::set<string> annotation = {"divergence", "next_action", "updated_utc"};
    for (const auto& b : base) {
        const string fid = str(get(b, "id"));
        auto it = cur.find(fid);
        if (it == cur.end()) continue;
        const Value& c = it->second;
        if (cj(b) == cj(c)) {
            ++unchanged;
            continue;
        }
        bool bad = false;
        for (const char* k : IDENTITY)
            if (cj(get(b, k)) != cj(get(c, k))) {
                r.problems.push_back(fid + " " + k + ": identity field changed since baseline " + mgledger::pySliceTo(rev, 7));
                bad = true;
            }
        const Value &bs = get(b, "state"), &cs = get(c, "state");
        if (resetTarget(bs, cs)) {
            r.problems.push_back(fid + " state: status reset " + str(bs) + " -> " + str(cs));
            bad = true;
        }
        if (bad) continue;
        std::set<string> keys;
        for (const auto& m : b.obj) keys.insert(m.key);
        for (const auto& m : c.obj) keys.insert(m.key);
        vector<string> changed;
        for (const auto& k : keys)
            if (cj(get(b, k)) != cj(get(c, k))) changed.push_back(k);
        const string ch = "(changed: " + join(changed, ", ") + ")";
        const vector<Value> be = items(get(b, "evidence")), ce = items(get(c, "evidence"));
        bool extended = ce.size() > be.size();
        for (size_t i = 0; extended && i < be.size(); ++i) extended = eq(ce[i], be[i]);
        const string nNew = std::to_string(static_cast<long long>(ce.size()) - static_cast<long long>(be.size()));
        const bool stateChanged = !eq(bs, cs);
        bool onlyAnnotation = true;
        for (const auto& k : changed) onlyAnnotation = onlyAnnotation && annotation.count(k);
        const bool bothPass = eq(bs, S_("pass")) && eq(cs, S_("pass"));
        if (stateChanged && extended) {
            r.allowed.push_back(fid + " state " + str(bs) + " -> " + str(cs) + " backed by " + nNew + " new evidence entries " + ch);
        } else if (stateChanged) {
            r.problems.push_back(fid + " evidence: state " + str(bs) + " -> " + str(cs) +
                                 " without strictly extending baseline evidence");
        } else if (extended) {
            r.allowed.push_back(fid + " re-gated in state " + str(cs) + ": " + nNew + " new evidence entries appended " + ch);
        } else if (onlyAnnotation) {
            r.allowed.push_back(fid + " lead annotation only " + ch);
        } else if (bothPass && regated(b, c, root, anc)) {
            r.allowed.push_back(fid + " re-gated pass: newer gate at " + mgledger::pySliceTo(str(get(c, "source_revision")), 10) +
                                " descends from " + mgledger::pySliceTo(str(get(b, "source_revision")), 10) +
                                ", all checks exit 0 " + ch);
        } else if (fid == REFREEZE_ID && bothPass && refrozen(c, root)) {
            r.allowed.push_back(fid + " owner-authorized re-freeze: " + REFREEZE_DECISION + " " + ch);
        } else {
            r.problems.push_back(fid + " " + join(changed, ", ") +
                                 ": changed without a state change backed by new evidence (tampered)");
        }
    }
    const long long nAllowed = static_cast<long long>(r.allowed.size() - allowedBefore);
    r.info.push_back("historical: " + std::to_string(count) + " records, " + std::to_string(unchanged) + " unchanged, " +
                     std::to_string(nAllowed) + " allowed, " + std::to_string(count - unchanged - nAllowed) + " not accepted");
}

bool isHex40(const string& s) {
    if (s.size() != 40) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

string auditLedger(const Inputs& x, const vector<Value>& mf, const PlanMap& plan, const Notes& notes, Report& r,
                   const std::map<string, vector<Value>>& amf, const Scope& S, const fs::path& root, Ancestry& anc) {
    const Value& ledger = x.ledger;
    const auto& ams = S.amendments;
    // Round 8 allocation 2026-12-09: the records after round8.baseline_count are Round 8's (MG-1000 and up, checked
    // by mg_ledger validate); the Round 6 migration covers the records before them.
    const vector<Value> feats = [&] {
        vector<Value> all = items(get(ledger, "features"));
        const Value* block = ledger.isObject() ? ledger.find("round8") : nullptr;
        const Value* bc = block && block->isObject() ? block->find("baseline_count") : nullptr;
        if (bc && bc->kind == Value::Kind::Int && bc->text.find('-') == string::npos) {
            const size_t n = static_cast<size_t>(std::stoull(bc->text));
            // MG-1001 (research QA item 1): prove the split the cut relies on. Records before baseline_count are
            // MG-993 or lower, records from it on are MG-1000 or higher, and the count equals the ids up to MG-993.
            size_t low = 0;
            for (size_t i = 0; i < all.size(); ++i) {
                const long long id = numV(get(all[i], "id"));
                if (id >= 0 && id <= 993) ++low;
                if (i < n && id > 993)
                    r.problems.push_back("round8 split: " + str(get(all[i], "id")) + " is before baseline_count " +
                                         std::to_string(n) + " but is above MG-993");
                if (i >= n && id < 1000)
                    r.problems.push_back("round8 split: " + str(get(all[i], "id")) + " is after baseline_count " +
                                         std::to_string(n) + " but is below MG-1000");
            }
            if (low != n)
                r.problems.push_back("round8 baseline_count " + std::to_string(n) + " does not equal the " +
                                     std::to_string(low) + " records up to MG-993");
            if (n < all.size()) all.resize(n);
        }
        return all;
    }();
    vector<Value> ids;
    std::set<string> idSet;
    for (const auto& f : feats) {
        ids.push_back(get(f, "id"));
        idSet.insert(str(get(f, "id")));
    }
    const Value* block = ledger.isObject() ? ledger.find("round6") : nullptr;
    if (!get(ledger, "round5").isObject())
        r.problems.push_back("round5: not declared; the Round 6 baseline is the Round 5 ledger (MG-001..MG-643)");
    if (!block || block->isNull()) {
        if (checkIds(ids, 1, HIST, "ledger (pre-extend)", r))
            r.info.push_back("state: pre-extend (643 records MG-001..MG-643; MG-644..MG-827 planned, appended by the lead "
                             "with `mg_ledger extend --round 6`, then " + span(S.amended) +
                             " with `amend-round6`)");
        return "pre-extend";
    }
    if (!block->isObject()) {
        r.problems.push_back("round6: block is not an object");
        return "extended";
    }
    const std::pair<const char*, Value> want[] = {{"baseline_count", I(HIST)},     {"new_count", I(NEW)},
                                                  {"plan", S_(ACTIVE)},            {"historical_plan", S_(ARCHIVE)},
                                                  {"append_manifest", S_(MANIFEST)}, {"owner_plan", S_(OWNER_PLAN)}};
    for (const auto& [k, v] : want) {
        const Value* g = block->find(k);
        if (!g || !eq(*g, v)) r.problems.push_back(string("round6 ") + k + ": " + (g ? repr(*g) : "None") + ", expected " + repr(v));
    }
    const Value& revV = get(*block, "baseline_revision");
    const string rev = truthy(revV) ? str(revV) : string();
    if (!isHex40(rev)) r.problems.push_back("round6 baseline_revision: " + mgledger::pyReprString(rev) + " is not a full commit id");
    const Value* amends = ledger.find("round6_amendments");
    vector<string> present;
    for (const auto& i : S.amended)
        if (idSet.count(i)) present.push_back(i);
    const bool amendedState = (amends && !amends->isNull()) || !present.empty();
    const string state = amendedState ? "amended" : "extended";
    vector<const Am*> done;
    if (amendedState) {
        const Value amendsV = amends ? *amends : Value{};
        const vector<Value> entries = items(amendsV);
        const string got = mgledger::pySliceTo(str(amendsV), 200);
        if (!amendsV.isArray() || entries.empty())
            r.problems.push_back("round6_amendments: " + span(present) +
                                 " present but no amendment is recorded (`mg_ledger amend-round6`), got " + got);
        vector<Value> names;
        for (const auto& e : entries) names.push_back(e.isObject() ? get(e, "name") : Value{});
        bool same = names.size() <= ams.size();
        for (size_t i = 0; same && i < names.size(); ++i) same = eq(names[i], S_(ams[i].name));
        if (!same) {
            vector<string> all;
            for (const auto& a : ams) all.push_back(a.name);
            r.problems.push_back("round6_amendments: expected the amendments " + repr(strList(all)) +
                                 " in order (`mg_ledger amend-round6`), got " + got);
        } else {
            for (size_t i = 0; i < names.size(); ++i) done.push_back(&ams[i]);
            for (size_t i = 0; i < done.size(); ++i) {
                const Am& a = *done[i];
                const Value& e = entries[i];
                const std::pair<const char*, Value> w[] = {
                    {"ids", S_(span(a.ids))},     {"count", I(static_cast<long long>(a.ids.size()))},
                    {"base_count", I(a.baseCount)}, {"manifest", S_(a.manifest)},
                    {"plan", S_(ACTIVE)},          {"id_map", S_(ID_MAP)}};
                for (const auto& [k, v] : w) {
                    const Value* g = e.isObject() ? e.find(k) : nullptr;
                    if (!g || !eq(*g, v))
                        r.problems.push_back("round6_amendments " + a.name + " " + k + ": " + (g ? repr(*g) : "None") +
                                             ", expected " + repr(v));
                }
            }
        }
        long long last = TOTAL;
        for (const auto* a : done) last += static_cast<long long>(a->ids.size());
        if (checkIds(ids, 1, last, "ledger (round6 amended)", r)) {
            vector<string> planned, parts;
            for (size_t i = done.size(); i < ams.size(); ++i)
                planned.insert(planned.end(), ams[i].ids.begin(), ams[i].ids.end());
            for (const auto* a : done) parts.push_back("amendment " + a->name + " " + span(a->ids));
            r.info.push_back("state: amended (" + std::to_string(last) + " records MG-001.." + mg3(last) + "; " + join(parts, ", ") +
                             ")" +
                             (planned.empty() ? string()
                                              : "; " + span(planned) +
                                                    " planned, appended by the lead with `mg_ledger amend-round6`"));
        }
    } else if (checkIds(ids, 1, TOTAL, "ledger (round6 declared)", r)) {
        r.info.push_back("state: extended (827 records MG-001..MG-827; " + span(S.amended) +
                         " planned, appended by the lead with `mg_ledger amend-round6`)");
    }
    std::map<string, Value> cur;
    // owner decision 97: an archived row is audited as its full row at the ledger's archived_from (mg_ledger validate
    // verifies the stub against it); an unresolvable stub stays as it is and its differences are reported
    const auto archived = mgledger::archiveSource(ledger);
    mgledger::ArchiveResolver resolver(root);
    for (const auto& f : feats) {
        std::optional<Value> full;
        std::string why;
        if (archived && mgledger::isArchivedRow(f)) full = resolver.fullRow(*archived, str(get(f, "id")), why);
        cur.emplace(str(get(f, "id")), full ? *full : f);
    }
    if (!x.baseline) {
        r.problems.push_back("round6 baseline: the ledger at round6.baseline_revision is unavailable; prior records "
                             "cannot be compared");
    } else {
        Value prior{Value::Kind::Array};
        for (const auto& f : items(get(*x.baseline, "features"))) {
            if (static_cast<long long>(prior.arr.size()) >= HIST) break;
            prior.arr.push_back(f);
        }
        const string digest = mgledger::sha256Hex(cj(prior));
        if (!eq(get(*block, "baseline_records_sha256"), S_(digest)))
            r.problems.push_back("round6 baseline_records_sha256: does not match the first 643 records of the baseline "
                                 "ledger at " + mgledger::pySliceTo(rev, 10));
        if (x.rewriteBaseline) {
            // the rewrite ledger keeps every historical record's identity and never resets a state
            std::map<string, Value> rw;
            for (const auto& f : items(get(*x.rewriteBaseline, "features"))) rw.emplace(str(get(f, "id")), f);
            const string rw7 = mgledger::pySliceTo(string(REWRITE_REV), 7);
            for (const auto& b : prior.arr) {
                const string fid = str(get(b, "id"));
                auto it = rw.find(fid);
                if (it == rw.end()) {
                    r.problems.push_back(fid + ": missing from the ledger at the history rewrite " + rw7);
                    continue;
                }
                for (const char* k : IDENTITY)
                    if (cj(get(b, k)) != cj(get(it->second, k)))
                        r.problems.push_back(fid + " " + k + ": identity field differs between baseline " +
                                             mgledger::pySliceTo(rev, 7) + " and the history rewrite " + rw7);
                if (resetTarget(get(b, "state"), get(it->second, "state")))
                    r.problems.push_back(fid + " state: status reset " + str(get(b, "state")) + " -> " +
                                         str(get(it->second, "state")) + " before the history rewrite " + rw7);
            }
            r.info.push_back("historical: audited against the ledger at " + rw7 + " (" + REWRITE_DECISION + ")");
            auditHistorical(cur, *x.rewriteBaseline, r, HIST, REWRITE_REV, root, anc);
        } else {
            auditHistorical(cur, *x.baseline, r, HIST, rev.empty() ? "unknown" : rev, root, anc);
        }
    }
    const size_t before = r.problems.size();
    std::map<string, Value> ref;
    for (const auto& f : mf) ref.emplace(str(get(f, "id")), f);
    vector<Value> recs;
    for (long long n = FIRST; n <= TOTAL; ++n)
        if (auto it = cur.find(mg3(n)); it != cur.end()) recs.push_back(it->second);
    auditRecords(recs, plan, notes, "ledger", r, &ref);
    for (const auto* a : done) {
        vector<Value> ar;
        for (const auto& i : a->ids)
            if (auto it = cur.find(i); it != cur.end()) ar.push_back(it->second);
        std::map<string, Value> aref;
        if (auto it = amf.find(a->name); it != amf.end())
            for (const auto& f : it->second) aref.emplace(str(get(f, "id")), f);
        auditRecords(ar, plan, amendNotes(notes, *a), "ledger", r, &aref);
    }
    if (r.problems.size() == before) {
        long long n = NEW;
        for (const auto* a : done) n += static_cast<long long>(a->ids.size());
        r.info.push_back("round6: " + std::to_string(n) + " records match the manifest" + (amendedState ? "s" : "") +
                         " and the plan (identity fields and notes; progress allowed)");
    }
    return state;
}

// ---------------------------------------------------------------------------------------------- path rules

Paths6 pathTexts(const fs::path& root) {
    Paths6 p;
    vector<string> names = {ACTIVE};
    vector<string> sub;
    std::error_code ec;
    auto walk = [&](const char* dir, vector<string>& out) {
        const fs::path d = root / pathFromUtf8(dir);
        if (!fs::is_directory(d, ec)) return;
        for (fs::recursive_directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec))
            if (it->is_regular_file(ec)) out.push_back(relPosix(root, it->path()));
    };
    walk(ROUND6_DIR, sub);
    std::sort(sub.begin(), sub.end());
    names.insert(names.end(), sub.begin(), sub.end());
    for (const char* n : RESEARCH_TEXTS)
        if (fs::is_regular_file(root / pathFromUtf8(n), ec)) names.push_back(n);
    for (const auto& n : names) {
        const auto bytes = readText(root / pathFromUtf8(n)).value_or(string());
        p.texts[n] = docjobs::universal(docjobs::decodeReplace(bytes));
    }
    vector<string> files;
    walk(ROUND6_DIR, files);
    walk(RESEARCH_DIR, files);
    p.files.insert(files.begin(), files.end());
    return p;
}

int lineAt(const string& text, size_t pos) { return static_cast<int>(std::count(text.begin(), text.begin() + pos, '\n')) + 1; }

bool planRefChar(char32_t c) { return c == '.' || c == '/' || c == '-' || mgledger::isPyWord(c); }

void auditPaths(const Paths6& paths, Report& r, const Scope& S) {
    const size_t before = r.problems.size();
    long long refs = 0;
    const string retired = "docs/round6/";
    for (const auto& [name, text] : paths.texts) {
        for (size_t at = text.find(retired); at != string::npos; at = text.find(retired, at + 1)) {
            if (at >= 4 && text.compare(at - 4, 4, "lab/") == 0) continue;
            const size_t from = at >= 8 ? at - 8 : 0;
            if (text.substr(from, at - from) != "retired ")
                r.problems.push_back("path: " + name + ":" + std::to_string(lineAt(text, at)) +
                                     " names the retired path docs/round6/");
        }
        // [\w./-]*autocreator\.md: per maximal run of allowed characters, from the run start (or the previous match
        // end) to the end of the last "autocreator.md" inside the run
        const std::u32string u = mgledger::wtf8ToU32(text);
        const std::u32string needle = U"autocreator.md";
        size_t i = 0;
        while (i < u.size()) {
            if (!planRefChar(u[i])) {
                ++i;
                continue;
            }
            size_t j = i;
            while (j < u.size() && planRefChar(u[j])) ++j;
            const std::u32string run = u.substr(i, j - i);
            const size_t last = run.rfind(needle);
            if (last != std::u32string::npos) {
                ++refs;
                const string m = mgledger::u32ToWtf8(run.substr(0, last + needle.size()));
                if (m != ACTIVE) {
                    const string prefix = mgledger::u32ToWtf8(u.substr(0, i));
                    r.problems.push_back("path: " + name + ":" + std::to_string(lineAt(prefix, prefix.size())) +
                                         " names the active plan as " + mgledger::pyReprString(m) + ", expected " + ACTIVE);
                }
            }
            i = j;
        }
        const string mis = "docs/lab/round6/";
        size_t at = 0;
        while ((at = text.find(mis, at)) != string::npos) {
            bool hit = false;
            for (const char* out : ENGINEERING_OUTPUTS)
                if (text.compare(at + mis.size(), std::string(out).size(), out) == 0) {
                    r.problems.push_back("path: " + name + ":" + std::to_string(lineAt(text, at)) +
                                         " places an engineering output under research: " + mis + out);
                    at += mis.size() + std::string(out).size();
                    hit = true;
                    break;
                }
            if (!hit) ++at;
        }
    }
    for (const char* out : ENGINEERING_OUTPUTS) {
        const string pre = string(RESEARCH_DIR) + "/" + out;
        for (const auto& f : paths.files)
            if (startsWith(f, pre)) {
                r.problems.push_back("path: engineering output " + f + " is under " + RESEARCH_DIR + "/");
                break;
            }
    }
    vector<string> need = {ID_MAP, MANIFEST};
    for (const auto& a : S.amendments) need.push_back(a.manifest);
    for (const auto& n : need)
        if (!paths.files.count(n)) r.problems.push_back("path: " + n + " missing");
    if (r.problems.size() == before)
        r.info.push_back("paths: " + std::to_string(paths.texts.size()) + " texts, " + std::to_string(refs) +
                         " active-plan references, no retired path, engineering outputs under " + ROUND6_DIR + "/");
}

// ---------------------------------------------------------------------------------------------- audit

// followups1205: a manifest as audited, with the predecessor edits of the applied amendments applied (idempotent).
// The plan entry and the ledger record carry the edit (`amend-round6` applies it to the record); the extend manifest
// follows the plan like a re-render (`mg_ledger extend --round 6 --check-manifest` stays up to date), and a manifest
// that still lists the old predecessors is audited as edited.
Value withPredEdits(const Value& manifest, const Scope& S) {
    if (S.predEdits.empty() || !manifest.isObject()) return manifest;
    Value m = manifest;
    Value* fs_ = m.find("features");
    if (!fs_ || !fs_->isArray()) return m;
    for (auto& f : fs_->arr)
        for (const auto& e : S.predEdits) {
            if (!f.isObject() || str(get(f, "id")) != e.id) continue;
            vector<string> cur;
            for (const auto& p : items(get(f, "predecessors"))) cur.push_back(str(p));
            f.set("predecessors", strList(mgledger::applyPredEdit(cur, e)));
        }
    return m;
}

Report audit(const Inputs& x, const fs::path& root, Ancestry& anc) {
    Report r;
    const Scope S = scope(x.idMap, x.proposal);
    auditArchive(x.archive, x.source, r);
    const PlanMap plan = auditPlans(x, r, S);
    const Notes notes = auditIdMap(x, r, S);
    const vector<Value> mf = auditManifest(withPredEdits(x.manifest, S), plan, notes, r);
    std::map<string, vector<Value>> amf;
    for (const auto& a : S.amendments) {
        auto it = x.amendManifests.find(a.name);
        if (it == x.amendManifests.end() || !it->second)
            r.problems.push_back("amendment manifest " + a.manifest + " not given");
        else
            amf[a.name] = auditAmendManifest(withPredEdits(*it->second, S), plan, notes, r, a);
    }
    r.state = auditLedger(x, mf, plan, notes, r, amf, S, root, anc);
    if (x.paths) auditPaths(*x.paths, r, S);
    return r;
}

// ---------------------------------------------------------------------------------------------- command line

struct Options {
    std::map<string, string> one;  // single-valued options
    vector<string> amendManifests, plans;
    bool noValidators = false, noPaths = false;
    string git = "git";
    std::optional<string> parity;
    string error;
};

Options parseOptions(vector<string> args) {
    Options o;
    const std::set<string> single = {"--ledger",     "--manifest",      "--id-map",            "--proposal",
                                     "--experiments", "--round6-plan",  "--round5-source",     "--round5-source-rev",
                                     "--baseline-ledger"};
    for (size_t i = 0; i < args.size(); ++i) {
        const string& a = args[i];
        if (single.count(a) && i + 1 < args.size()) {
            o.one[a] = args[++i];
        } else if (a == "--amend-manifest" && i + 1 < args.size()) {
            o.amendManifests.push_back(args[++i]);
        } else if (a == "--plans") {
            if (i + 6 >= args.size()) {
                o.error = "--plans needs 6 paths";
                break;
            }
            for (int k = 0; k < 6; ++k) o.plans.push_back(args[++i]);
        } else if (a == "--git" && i + 1 < args.size()) {
            o.git = args[++i];
        } else if (a == "--parity" && i + 1 < args.size()) {
            o.parity = args[++i];
        } else if (a == "--no-validators") {
            o.noValidators = true;
        } else if (a == "--no-paths") {
            o.noPaths = true;
        } else {
            o.error = "unknown or incomplete argument: " + a;
            break;
        }
    }
    if (o.error.empty() && !o.plans.empty() && o.plans.size() != 6) o.error = "--plans needs 6 paths";
    return o;
}

fs::path opt(const Options& o, const fs::path& root, const string& key, const string& def) {
    auto it = o.one.find(key);
    return it == o.one.end() ? root / pathFromUtf8(def) : pathFromUtf8(it->second);
}

Value readJsonIn(const fs::path& p) {
    std::string err;
    auto v = mgledger::readJsonFile(p, utf8(p), err);
    if (!v) throw InputError("input " + utf8(p) + ": unreadable (" + err + ")");
    return *v;
}

string readBytesIn(const fs::path& p) {
    auto b = readText(p);
    if (!b) throw InputError("input " + utf8(p) + ": unreadable");
    return *b;
}

string utf8Text(const string& b, const fs::path& p) {
    if (!mgledger::decodeUtf8Strict(b)) throw InputError("input " + utf8(p) + ": not UTF-8");
    return b;
}

// git show <rev>:<path> through the job protocol; nullopt while pending.
std::optional<string> gitShow(docjobs::Jobs& jobs, const fs::path& root, const string& git, const string& rev,
                              const string& path, const string& tag) {
    if (!jobs.enabled())
        throw InputError("revision " + rev + ": " + path + " not available (git reads need the job driver "
                         "tests/repo_check/drivers/r6-277-jobs.cmake, or pass the file); a full-history clone is required");
    auto res = jobs.get("show-" + tag + "-" + mgledger::sha256Hex(rev + ":" + path).substr(0, 16), root,
                        {git, "show", rev + ":" + path}, 120);
    if (!res) return std::nullopt;
    if (res->exit != 0)
        throw InputError("revision " + rev + ": " + path + " not available (" + stripWs(docjobs::decodeReplace(res->err)) +
                         "); a full-history clone is required");
    return res->out;
}

struct Loaded {
    bool pending = false;
    Inputs x;
};

// Reads every input like main() of the Python audit. Throws InputError (exit 2).
Loaded load(const Options& o, const fs::path& root, docjobs::Jobs& jobs) {
    Loaded L;
    Inputs& x = L.x;
    x.ledger = readJsonIn(opt(o, root, "--ledger", ".autonomy/ledger.json"));
    x.manifest = readJsonIn(opt(o, root, "--manifest", MANIFEST));
    x.idMap = readJsonIn(opt(o, root, "--id-map", ID_MAP));
    x.proposal = readJsonIn(opt(o, root, "--proposal", PROPOSAL));
    const Scope S = scope(x.idMap, x.proposal);
    vector<fs::path> mpaths;
    if (!o.amendManifests.empty())
        for (const auto& m : o.amendManifests) mpaths.push_back(pathFromUtf8(m));
    else
        for (const auto& a : S.amendments) mpaths.push_back(root / pathFromUtf8(a.manifest));
    vector<Value> ams;
    for (const auto& m : mpaths) ams.push_back(readJsonIn(m));
    for (size_t i = 0; i < ams.size() && i < S.amendments.size(); ++i) x.amendManifests[S.amendments[i].name] = ams[i];
    x.experiments = readBytesIn(opt(o, root, "--experiments", EXPERIMENTS));
    vector<fs::path> planPaths;
    for (size_t i = 0; i < 6; ++i)
        planPaths.push_back(o.plans.empty() ? root / pathFromUtf8(DEFAULT_PLANS[i].second) : pathFromUtf8(o.plans[i]));
    for (size_t i = 0; i < 6; ++i) x.plans.emplace_back(DEFAULT_PLANS[i].first, utf8Text(readBytesIn(planPaths[i]), planPaths[i]));
    const fs::path r6p = opt(o, root, "--round6-plan", ROUND6_PLAN);
    x.round6Plan = utf8Text(readBytesIn(r6p), r6p);
    x.archive = readBytesIn(planPaths[4]);
    if (auto it = o.one.find("--round5-source"); it != o.one.end()) {
        x.source = readBytesIn(pathFromUtf8(it->second));
    } else {
        auto rv = o.one.count("--round5-source-rev") ? o.one.at("--round5-source-rev") : string(ROUND5_SOURCE_REV);
        auto s = gitShow(jobs, root, o.git, rv, "autocreator.md", "src");
        if (!s) L.pending = true;
        else x.source = *s;
    }
    if (get(x.ledger, "round6").isObject()) {
        if (auto it = o.one.find("--baseline-ledger"); it != o.one.end()) {
            x.baseline = readJsonIn(pathFromUtf8(it->second));
        } else {
            const Value& rv = get(get(x.ledger, "round6"), "baseline_revision");
            const string rev = truthy(rv) ? str(rv) : string();
            auto s = gitShow(jobs, root, o.git, rev, ".autonomy/ledger.json", "base");
            if (!s) {
                L.pending = true;
            } else {
                try {
                    x.baseline = mgledger::parse(utf8Text(*s, ".autonomy/ledger.json"));
                } catch (const mgledger::ParseError& e) {
                    throw InputError(string("baseline ledger at ") + rev + ": unreadable (" + e.what() + ")");
                }
            }
            // the rewrite ledger, when this history has it (otherwise the stricter audit against the baseline runs)
            auto w = jobs.get("show-rewrite-" + mgledger::sha256Hex(string(REWRITE_REV) + ":.autonomy/ledger.json").substr(0, 16),
                              root, {o.git, "show", string(REWRITE_REV) + ":.autonomy/ledger.json"}, 120);
            if (!w) {
                L.pending = true;
            } else if (w->exit == 0) {
                try {
                    x.rewriteBaseline = mgledger::parse(utf8Text(w->out, ".autonomy/ledger.json"));
                } catch (const mgledger::ParseError& e) {
                    throw InputError(string("ledger at ") + REWRITE_REV + ": unreadable (" + e.what() + ")");
                }
            }
        }
    }
    if (!o.noPaths) x.paths = pathTexts(root);
    return L;
}

struct Outcome6 {
    int exit = 0;
    vector<string> lines;
    vector<string> problems;
    string state;
};

// The whole command on parsed options; kPending when jobs were queued (nothing printed).
Outcome6 runAudit(const Options& o, const fs::path& root, docjobs::Jobs& jobs) {
    Outcome6 out;
    const auto t0 = std::chrono::steady_clock::now();
    Loaded L;
    try {
        L = load(o, root, jobs);
    } catch (const InputError& e) {
        if (jobs.pending()) {
            out.exit = kPending;
            return out;
        }
        out.lines = {string("FAIL: ") + e.what(), "round6 migration: FAILED (1 problem)"};
        out.problems = {"<input error>"};
        out.exit = kExitError;
        return out;
    }
    if (L.pending) {
        out.exit = kPending;
        return out;
    }
    Ancestry anc{&jobs, root, o.git};
    Report r = audit(L.x, root, anc);
    if (jobs.pending()) {
        out.exit = kPending;
        return out;
    }
    if (o.noValidators) {
        r.info.push_back("validators: skipped");
    } else {
        auto paths = mgledger::resolvePaths(root);
        int rc = 1;
        string text = "no repository root";
        if (paths) std::tie(rc, text) = mgledger::validateText(*paths);
        if (rc) {
            const auto ls = splitLines(text);
            r.problems.push_back("validator ledger validate: exit " + std::to_string(rc) + ": " + (ls.empty() ? string() : ls.back()));
        }
        r.info.push_back(string("validators: ledger validate ") + (rc == 0 ? "ok" : "FAILED"));
    }
    out.lines = r.info;
    for (const auto& a : r.allowed) out.lines.push_back("allowed: " + a);
    for (const auto& p : r.problems) out.lines.push_back("FAIL: " + p);
    out.problems = r.problems;
    out.state = r.state;
    if (!r.problems.empty()) {
        const size_t n = r.problems.size();
        out.lines.push_back("round6 migration: FAILED (" + std::to_string(n) + " problem" + (n != 1 ? "s" : "") + ")");
        out.exit = kExitDefects;
    } else {
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        char b[64];
        std::snprintf(b, sizeof b, "%.1f", s);
        out.lines.push_back("round6 migration: OK (" + r.state + ") (" + b + "s)");
        out.exit = kExitOk;
    }
    return out;
}

int run(const Context& ctx) {
    vector<string> args = ctx.args;
    docjobs::Jobs jobs = docjobs::Jobs::fromArgs(args);
    const Options o = parseOptions(args);
    if (!o.error.empty()) {
        std::cout << "round6-migration: " << o.error << "\n";
        return kExitError;
    }
    Outcome6 res = runAudit(o, ctx.root, jobs);
    if (res.exit == kPending) return jobs.flush();
    for (const auto& l : res.lines) std::cout << l << "\n";
    return res.exit;
}

// ---------------------------------------------------------------------------------------------- self-test
// Folds tests/scripts/test_round6_migration.py: the live audit, then every AuditTest case on in-memory copies of the
// repository inputs (pre-extend, extended and amended ledgers derived from the repository ledger), and the CLI cases on
// files in a temporary folder. The Round5ScopeTest cases went with the retired Round 5 audit. Needs the job driver for
// the git reads; without it (the global `mg_repo_check self-test`) only the parser cases run.

struct Fixture {
    Inputs base;  // pre-extend ledger, every input loaded, baseline unset
    Value pre, extended, amended;
    vector<Value> amendManifestList;
};

Value& rec(Value& d, const string& fid) {
    for (auto& f : d.find("features")->arr)
        if (get(f, "id").isString() && get(f, "id").text == fid) return f;
    throw std::runtime_error("record " + fid + " not found");
}

Value cutLedger(const Value& d, long long last, bool keepRound6, bool keepAmendments) {
    Value o = d;
    Value fv{Value::Kind::Array};
    for (const auto& f : items(get(d, "features")))
        if (numV(get(f, "id")) <= last) fv.arr.push_back(f);
    o.set("features", fv);
    if (!keepRound6) {
        Value n{Value::Kind::Object};
        for (const auto& m : o.obj)
            if (m.key != "round6" && m.key != "round6_amendments") n.obj.push_back(m);
        o = n;
    } else if (!keepAmendments) {
        Value n{Value::Kind::Object};
        for (const auto& m : o.obj)
            if (m.key != "round6_amendments") n.obj.push_back(m);
        o = n;
    }
    return o;
}

string replaceOnce(const string& s, const string& from, const string& to) {
    const auto at = s.find(from);
    if (at == string::npos) return s;
    return s.substr(0, at) + to + s.substr(at + from.size());
}

struct Case {
    string name;
    std::function<void(Inputs&, const Fixture&)> mutate;
    vector<string> needles;  // empty: must pass
    vector<string> info;     // info needles that must appear
};

string infoText(const Report& r) { return join(r.info, "\n"); }

void selfTest(Cases& c, const Context& ctx) {
    // parser cases (no git needed)
    {
        string dep, slug, scope, acc;
        c.expect("dependency line", depLine("**Dependency:** MG-001, MG-002. **Spec slug:** a-b1. **Scope:** S. x. "
                                            "**Acceptance:** A.",
                                            dep, slug, scope, acc) &&
                                        dep == "MG-001, MG-002" && slug == "a-b1" && scope == "S. x." && acc == "A.");
        c.expect("dependency line refused", !depLine("**Dependency:** none. **Spec slug:** A. **Scope:** s **Acceptance:** a",
                                                     dep, slug, scope, acc));
        const auto row = indexRow("| MG-700 | Name | with pipe | pending |  ");
        c.expect("index row lazy name", row && row->first == "MG-700" && row->second == "Name | with pipe");
        Report r;
        c.expect("check ids order", !checkIds({S_("MG-002"), S_("MG-001")}, 1, 2, "x", r) && r.problems.size() == 1 &&
                                        r.problems[0] == "MG-002 id: out of order in x at position 1 (expected MG-001)");
    }
    vector<string> args = ctx.args;
    docjobs::Jobs jobs = docjobs::Jobs::fromArgs(args);
    const Options o = parseOptions(args);
    if (!jobs.enabled()) return;
    const fs::path root = ctx.root;
    // live audit (test_live_repository_passes)
    Outcome6 live = runAudit(o, root, jobs);
    Options noVal = o;
    noVal.noValidators = true;
    // fixture inputs: repository files, pre-extend ledger
    Options fx = noVal;
    fx.one.erase("--ledger");
    Loaded L;
    try {
        L = load(fx, root, jobs);
    } catch (const InputError& e) {
        if (jobs.pending()) std::exit(jobs.flush());
        c.expect("fixture inputs", false, e.what());
        return;
    }
    // the harness built the extended and amended ledgers with `extend` at HEAD: round6.baseline_revision is HEAD
    const auto head = jobs.get("r6m-head", root, {o.git, "rev-parse", "HEAD"}, 120);
    if (live.exit == kPending || L.pending || jobs.pending()) std::exit(jobs.flush());
    for (const auto& l : live.lines) std::cout << l << "\n";
    c.expect("live repository passes", live.exit == kExitOk, live.lines.empty() ? "" : live.lines.back());

    Fixture F;
    // Round 8 allocation 2026-12-09: the fixtures are Round 6 ledgers, so the live ledger's round8 block and its
    // records (MG-1000 and up) are left out.
    const Value repo = [&] {
        Value o{Value::Kind::Object};
        for (const auto& m : L.x.ledger.obj)
            if (m.key != "round8") o.obj.push_back(m);
        if (const Value* fs = L.x.ledger.find("features")) {
            Value fv{Value::Kind::Array};
            for (const auto& f : items(*fs))
                if (numV(get(f, "id")) < 1000) fv.arr.push_back(f);
            o.set("features", fv);
        }
        return o;
    }();
    F.pre = cutLedger(repo, HIST, false, false);
    if (F.pre.find("current") && numV(get(F.pre, "current")) > HIST) F.pre.set("current", S_("MG-643"));
    Value prior{Value::Kind::Array};
    for (const auto& f : items(get(F.pre, "features"))) prior.arr.push_back(f);
    const string digest = mgledger::sha256Hex(cj(prior));
    F.extended = cutLedger(repo, TOTAL, true, false);
    F.extended.find("round6")->set("baseline_records_sha256", S_(digest));
    F.amended = repo;
    F.amended.find("round6")->set("baseline_records_sha256", S_(digest));
    if (head && head->exit == 0) {
        const string rev = stripWs(docjobs::decodeReplace(head->out));
        F.extended.find("round6")->set("baseline_revision", S_(rev));
        F.amended.find("round6")->set("baseline_revision", S_(rev));
    }
    F.base = L.x;
    // the harness read the plan texts with read_text (universal newlines); archive, source and experiments stay bytes
    for (auto& pl : F.base.plans) pl.second = docjobs::universal(pl.second);
    F.base.round6Plan = docjobs::universal(F.base.round6Plan);
    F.base.ledger = F.pre;
    F.base.baseline.reset();
    F.base.rewriteBaseline.reset();
    const Scope S0 = scope(F.base.idMap, F.base.proposal);
    // MG-870: r6n and na count research-mapped ids only (an engineering amendment adds ledger records, not research ids)
    const long long last = S0.totalAll, n6 = last - HIST, r6n = S0.newAll, na = S0.newAll - NEW;
    const string first6 = S0.amendments.empty() || S0.amendments[0].ids.empty() ? string() : S0.amendments[0].ids.front();
    string firstPass = "MG-001";  // the first historical record in state pass
    for (const auto& f : items(get(F.pre, "features")))
        if (eq(get(f, "state"), S_("pass"))) {
            firstPass = str(get(f, "id"));
            break;
        }

    auto extended = [](Inputs& x, const Fixture& f) {
        x.ledger = f.extended;
        x.baseline = f.pre;
    };
    auto amended = [](Inputs& x, const Fixture& f) {
        x.ledger = f.amended;
        x.baseline = f.pre;
    };
    auto setPlan = [](Inputs& x, const string& name, const string& text) {
        for (auto& [n, t] : x.plans)
            if (n == name) t = text;
    };
    auto plan = [](const Inputs& x, const string& name) {
        string out;
        for (const auto& [n, t] : x.plans)
            if (n == name) out = t;
        return out;
    };
    auto block = [](const string& text, const string& id) { return entryBlocks(text).second.at(id); };
    auto idFeat = [](Inputs& x, size_t i) -> Value& { return x.idMap.find("features")->arr.at(i); };
    auto idFeatR6 = [](Inputs& x, const string& researchId) -> Value& {
        for (auto& f : x.idMap.find("features")->arr)
            if (get(f, "r6").isString() && get(f, "r6").text == researchId) return f;
        throw std::runtime_error("no " + researchId);
    };
    auto scopeDrift = [&](Inputs& x, const string& id) {
        const string a = plan(x, "active"), b = block(a, id);
        setPlan(x, "active", replaceOnce(a, b, replaceOnce(b, "**Scope:** ", "**Scope:** Drifted. ")));
    };

    // MG-1001 (research QA item 1): a Round 8 block on the amended fixture; the split assertion of auditLedger
    auto round8 = [amended](Inputs& x, const Fixture& f, long long baseline, const string& extraId) {
        amended(x, f);
        Value& fs = *x.ledger.find("features");
        const long long n = baseline < 0 ? static_cast<long long>(fs.arr.size()) : baseline;
        Value extra = fs.arr.back();
        extra.set("id", S_(extraId));
        fs.arr.push_back(extra);
        Value b{Value::Kind::Object};
        b.set("baseline_count", I(n));
        b.set("first_id", S_("MG-1000"));
        x.ledger.set("round8", b);
    };
    vector<Case> cases = {
        {"pre_extend_passes", [](Inputs&, const Fixture&) {}, {},
         {"state: pre-extend", "round1 136, round2 165, round3 280, round4 30, round5 32, active " + std::to_string(n6)}},
        {"archive_byte_drift", [](Inputs& x, const Fixture&) { x.archive = replaceOnce(x.archive, "Round 5", "Round five"); },
         {"archive", "byte-identical"}, {}},
        {"archive_single_character_drift",
         [](Inputs& x, const Fixture&) {
             if (x.archive.size() >= 2) x.archive[x.archive.size() - 2] = 'X';
         },
         {"archive"}, {}},
        {"archive_checkout_line_endings_accepted",
         [](Inputs& x, const Fixture&) { x.archive = docjobs::replaceAll(lf(x.archive), "\n", "\r\n"); }, {}, {}},
        {"round6_id_missing_from_active_plan",
         [&](Inputs& x, const Fixture&) {
             setPlan(x, "active", docjobs::replaceAll(plan(x, "active"), string("#### MG-700") + EM, string("#### MG-70x") + EM));
         },
         {"MG-700"}, {}},
        {"round6_id_duplicated",
         [&](Inputs& x, const Fixture&) {
             const string a = plan(x, "active");
             setPlan(x, "active", a + "\n\n" + block(a, "MG-700") + "\n");
         },
         {"MG-700"}, {}},
        // scope wording of the active plan stays bound to the manifests and the ledger (the copy in round6-plan.md is
        // compared in structure only)
        {"active_entry_drift", [&](Inputs& x, const Fixture&) { scopeDrift(x, "MG-700"); },
         {"MG-700 scope: manifest value differs from plan"}, {}},
        {"round6_plan_stale_against_proposal",
         [](Inputs& x, const Fixture&) { x.proposal.find("features")->arr.at(3).set("name", S_("Renamed by research")); },
         {"round6-plan.md", "title differs from a fresh render"}, {}},
        {"feature_index_row_missing",
         [&](Inputs& x, const Fixture&) { setPlan(x, "active", replaceOnce(plan(x, "active"), "| MG-700 |", "| MG-7000 |")); },
         {"MG-700 index"}, {}},
        {"feature_index_row_name_drift",
         [&](Inputs& x, const Fixture&) {
             const string name = str(get(rec(x.manifest, "MG-700"), "name"));
             setPlan(x, "active", replaceOnce(plan(x, "active"), "| MG-700 | " + name + " |", "| MG-700 | Other name |"));
         },
         {"MG-700 index: row name differs"}, {}},
        {"round5_entry_in_active_plan",
         [&](Inputs& x, const Fixture&) {
             setPlan(x, "active", plan(x, "active") + "\n\n" + block(plan(x, "round5"), "MG-620") + "\n");
         },
         {"MG-620"}, {}},
        {"id_map_bijection_passes", [](Inputs&, const Fixture&) {}, {},
         {"id map: " + std::to_string(r6n) + " R6 ids <-> " + std::to_string(r6n) + " MG ids (184 frozen, " +
          std::to_string(na) + " amended)"}},
        {"id_map_duplicate_mg", [&](Inputs& x, const Fixture&) { idFeat(x, 5).set("mg", get(idFeat(x, 4), "mg")); },
         {"id map", str(get(F.base.idMap.find("features")->arr.at(4), "mg"))}, {}},
        {"id_map_missing_r6",
         [](Inputs& x, const Fixture&) {
             auto& f = x.idMap.find("features")->arr;
             f.erase(f.begin() + 7);
         },
         {"id map", str(get(F.base.idMap.find("features")->arr.at(7), "r6"))}, {}},
        {"id_map_differs_from_proposal_order",
         [&](Inputs& x, const Fixture&) {
             const Value a = get(idFeat(x, 10), "mg"), b = get(idFeat(x, 11), "mg");
             idFeat(x, 10).set("mg", b);
             idFeat(x, 11).set("mg", a);
         },
         {"id map", "map differently from the frozen extend mapping"}, {}},
        {"freeze_sha_mismatch", [](Inputs& x, const Fixture&) { x.experiments += "\nedited\n"; },
         {"experiments_r6_sha256", "freeze reference"}, {}},
        {"freeze_sha_crlf_checkout_accepted",
         [](Inputs& x, const Fixture&) { x.experiments = docjobs::replaceAll(lf(x.experiments), "\n", "\r\n"); }, {}, {}},
        {"manifest_header", [](Inputs& x, const Fixture&) { x.manifest.set("new_count", I(183)); }, {"manifest new_count"}, {}},
        {"manifest_record_not_pending", [](Inputs& x, const Fixture&) { rec(x.manifest, "MG-650").set("state", S_("pass")); },
         {"MG-650 manifest"}, {}},
        {"manifest_notes_differ_from_id_map",
         [](Inputs& x, const Fixture&) { rec(x.manifest, "MG-650").set("notes", strList({"R6 id: R6-999"})); },
         {"MG-650 notes"}, {}},
        {"manifest_identity_drift", [](Inputs& x, const Fixture&) { rec(x.manifest, "MG-650").set("scope", S_("drifted")); },
         {"MG-650 scope"}, {}},
        {"pre_extend_with_round6_block_fails",
         [](Inputs& x, const Fixture& f) { x.ledger.set("round6", get(f.extended, "round6")); }, {"ledger"}, {}},
        {"pre_extend_without_round5_fails",
         [](Inputs& x, const Fixture&) {
             Value n{Value::Kind::Object};
             for (const auto& m : x.ledger.obj)
                 if (m.key != "round5") n.obj.push_back(m);
             x.ledger = n;
         },
         {"round5: not declared"}, {}},
        {"extended_passes", extended, {}, {"state: extended"}},
        {"extended_without_baseline_fails",
         [&](Inputs& x, const Fixture& f) {
             extended(x, f);
             x.baseline.reset();
         },
         {"baseline"}, {}},
        {"extended_digest_mismatch",
         [&](Inputs& x, const Fixture& f) {
             extended(x, f);
             x.ledger.find("round6")->set("baseline_records_sha256", S_(string(64, '0')));
         },
         {"baseline_records_sha256"}, {}},
        {"extended_tampered_historical_record",
         [&](Inputs& x, const Fixture& f) {
             extended(x, f);
             rec(x.ledger, "MG-020").set("name", S_("Renamed"));
         },
         {"MG-020"}, {}},
        // history rewrite (REWRITE_REV): a source_revision remapped in the rewrite ledger is accepted; any other change
        // after it, or an identity drift before it, is not
        {"rewrite_id_remap_accepted",
         [&](Inputs& x, const Fixture& f) {
             extended(x, f);
             rec(x.ledger, "MG-020").set("source_revision", S_(string(40, 'a')));
             x.rewriteBaseline = x.ledger;
         },
         {}, {"historical: audited against the ledger at 745d606"}},
        {"rewrite_id_remap_without_rewrite_ledger_fails",
         [&](Inputs& x, const Fixture& f) {
             extended(x, f);
             rec(x.ledger, "MG-020").set("source_revision", S_(string(40, 'a')));
         },
         {"MG-020 source_revision", "tampered"}, {}},
        {"rewrite_non_id_change_after_rewrite_fails",
         [&](Inputs& x, const Fixture& f) {
             extended(x, f);
             rec(x.ledger, "MG-020").set("source_revision", S_(string(40, 'a')));
             x.rewriteBaseline = x.ledger;
             rec(x.ledger, "MG-020").set("attempts", I(99));
         },
         {"MG-020 attempts", "tampered"}, {}},
        {"rewrite_ledger_identity_drift_fails",
         [&](Inputs& x, const Fixture& f) {
             extended(x, f);
             rec(x.ledger, "MG-020").set("name", S_("Renamed"));
             x.rewriteBaseline = x.ledger;
         },
         {"MG-020 name: identity field differs between baseline"}, {}},
        {"extended_round6_identity_drift",
         [&](Inputs& x, const Fixture& f) {
             extended(x, f);
             rec(x.ledger, "MG-700").set("slug", S_("other"));
         },
         {"MG-700 slug"}, {}},
        {"extended_round6_progress_allowed",
         [&](Inputs& x, const Fixture& f) {
             extended(x, f);
             rec(x.ledger, "MG-700").set("state", S_("in_progress"));
             rec(x.ledger, "MG-700").set("next_action", S_("implementing"));
         },
         {}, {}},
        {"extended_block_fields",
         [&](Inputs& x, const Fixture& f) {
             extended(x, f);
             x.ledger.find("round6")->set("historical_plan", S_("autocreator.md"));
         },
         {"round6 historical_plan"}, {}},
        {"extended_count_mismatch",
         [&](Inputs& x, const Fixture& f) {
             extended(x, f);
             x.ledger.find("features")->arr.pop_back();
         },
         {"MG-827"}, {}},
        {"plan_render_uses_frozen_id_map_not_mg_order", [](Inputs&, const Fixture&) {}, {},
         {std::to_string(r6n) + " entries equal a fresh render of the proposal in structure",
          "frozen id map, " + std::to_string(na) + " amended;",
          "deferred:", "MG-769, MG-827"}},
        {"amended_passes", amended, {},
         {"state: amended (" + std::to_string(last) + " records MG-001.." + mg3(last) + "; amendment rp178 MG-828..MG-835",
          "round6: " + std::to_string(n6) + " records match the manifests"}},
        {"round8_split_passes", [round8](Inputs& x, const Fixture& f) { round8(x, f, -1, "MG-1000"); }, {}, {}},
        {"round8_below_1000_after_baseline", [round8](Inputs& x, const Fixture& f) { round8(x, f, -1, "MG-994"); },
         {"round8 split: MG-994 is after baseline_count"}, {}},
        {"round8_wrong_baseline_count",
         [round8](Inputs& x, const Fixture& f) {
             round8(x, f, static_cast<long long>(items(get(f.amended, "features")).size()) - 1, "MG-1000");
         },
         {"round8 baseline_count"}, {}},
        {"amended_progress_allowed",
         [&](Inputs& x, const Fixture& f) {
             amended(x, f);
             rec(x.ledger, "MG-830").set("state", S_("in_progress"));
             rec(x.ledger, "MG-830").set("next_action", S_("implementing"));
         },
         {}, {}},
        {"amended_identity_drift",
         [&](Inputs& x, const Fixture& f) {
             amended(x, f);
             rec(x.ledger, "MG-830").set("scope", S_("drifted"));
         },
         {"MG-830 scope"}, {}},
        {"amended_notes_drift",
         [&](Inputs& x, const Fixture& f) {
             amended(x, f);
             auto& n = rec(x.ledger, "MG-831").find("notes")->arr;
             if (!n.empty()) n.pop_back();
         },
         {"MG-831 notes"}, {}},
        {"amended_owner_reopen_note_ignored",
         [&](Inputs& x, const Fixture& f) {
             amended(x, f);
             rec(x.ledger, "MG-831").find("notes")->arr.push_back(
                 S_("owner reopen 2026-12-06T00:00:00+00:00 (pass -> in_progress): planted"));
         },
         {}, {}},
        {"amended_missing_block",
         [&](Inputs& x, const Fixture& f) {
             amended(x, f);
             Value n{Value::Kind::Object};
             for (const auto& m : x.ledger.obj)
                 if (m.key != "round6_amendments") n.obj.push_back(m);
             x.ledger = n;
         },
         {"round6_amendments"}, {}},
        {"amended_partial",
         [&](Inputs& x, const Fixture& f) {
             amended(x, f);
             x.ledger.find("features")->arr.pop_back();
         },
         {mg3(last)}, {}},
        {"amended_frozen_record_tampered",
         [&](Inputs& x, const Fixture& f) {
             amended(x, f);
             rec(x.ledger, "MG-700").set("slug", S_("other"));
         },
         {"MG-700 slug"}, {}},
        {"amendment_pair_drift_in_id_map",
         [&](Inputs& x, const Fixture&) {
             Value& a = idFeatR6(x, "R6-252");
             Value& b = idFeatR6(x, "R6-253");
             const Value am = get(a, "mg"), bm = get(b, "mg");
             a.set("mg", bm);
             b.set("mg", am);
         },
         {"id map: amended R6-252 maps to MG-829, expected MG-828"}, {}},
        {"amended_id_map_entry_drift", [&](Inputs& x, const Fixture&) { idFeatR6(x, "R6-255").set("theme", S_("T99")); },
         {"amended entry R6-255 differs from the proposal"}, {}},
        {"amended_id_map_batch_drift_allowed", [&](Inputs& x, const Fixture&) { idFeatR6(x, "R6-255").set("batch", I(99)); },
         {}, {}},
        {"new_proposal_feature_without_mg_id",
         [](Inputs& x, const Fixture&) {
             auto& fs_ = x.proposal.find("features")->arr;
             Value extra = fs_.back();
             extra.set("id", S_("R6-299"));
             fs_.push_back(extra);
             x.proposal.find("mg_order")->arr.push_back(S_("R6-299"));
             x.proposal.set("new_count", I(mgledger::pyIntOfString(str(get(x.proposal, "new_count"))) + 1));
             x.proposal.set("cumulative_count", I(mgledger::pyIntOfString(str(get(x.proposal, "cumulative_count"))) + 1));
         },
         {"R6-299"}, {}},
        {"amend_manifest_header_and_drift",
         [](Inputs& x, const Fixture&) { x.amendManifests["rp178"]->set("new_count", I(7)); },
         {"amendment manifest new_count"}, {}},
        {"amend_manifest_header_and_drift_2",
         [](Inputs& x, const Fixture&) { rec(*x.amendManifests["rp178"], "MG-833").set("name", S_("Renamed")); },
         {"MG-833 name"}, {}},
        {"amend_manifest_missing", [](Inputs& x, const Fixture&) { x.amendManifests["rp178"].reset(); },
         {"amendment manifest"}, {}},
        {"amended_entry_drift_against_round6_plan", [&](Inputs& x, const Fixture&) { scopeDrift(x, "MG-832"); },
         {"MG-832 scope: amendment manifest value differs from plan"}, {}},
        // structural plan checks (chore/plan-render-robust-checks): a pure re-render passes ...
        {"rerender_proposal_scope_wording_accepted",
         [](Inputs& x, const Fixture&) { x.proposal.find("features")->arr.at(3).set("scope", S_("Changed by research.")); },
         {}, {}},
        {"rerender_round6_plan_wording_accepted",
         [&](Inputs& x, const Fixture&) {
             const string b = block(x.round6Plan, "MG-700");
             x.round6Plan = replaceOnce(x.round6Plan, b,
                                        replaceOnce(replaceOnce(b, "**Scope:** ", "**Scope:** Reworded. "),
                                                    "**Acceptance:** ", "**Acceptance:** Reworded. "));
         },
         {}, {}},
        {"rerender_whitespace_accepted",
         [&](Inputs& x, const Fixture&) {
             auto ws = [](string t) {
                 t = docjobs::replaceAll(std::move(t), "\n\n", "\n  \n\n");
                 t = docjobs::replaceAll(std::move(t), ". **Spec slug:** ", ".   **Spec slug:**  ");
                 t = docjobs::replaceAll(std::move(t), string("#### MG-"), string("####   MG-"));
                 t = docjobs::replaceAll(std::move(t), EM, string("  \xE2\x80\x94   "));
                 return docjobs::replaceAll(std::move(t), "\n", "  \r\n");
             };
             x.round6Plan = ws(x.round6Plan);
             setPlan(x, "active", ws(plan(x, "active")));
         },
         {}, {"entries equal a fresh render of the proposal in structure"}},
        {"rerender_line_wrap_accepted",
         [&](Inputs& x, const Fixture&) {
             auto wrap = [](string t) {
                 t = docjobs::replaceAll(std::move(t), ". **Scope:** ", ".\n**Scope:** ");
                 return docjobs::replaceAll(std::move(t), " **Acceptance:** ", "\n    **Acceptance:** ");
             };
             x.round6Plan = wrap(x.round6Plan);
             setPlan(x, "active", wrap(plan(x, "active")));
         },
         {}, {"entries equal a fresh render of the proposal in structure"}},
        {"rerender_table_padding_accepted",
         [&](Inputs& x, const Fixture&) {
             string a = docjobs::replaceAll(plan(x, "active"), "| MG-", "|   MG-");
             setPlan(x, "active", docjobs::replaceAll(std::move(a), " | pending |", "  |  pending    |"));
         },
         {}, {}},
        {"rerender_amended_ledger_accepted",
         [&](Inputs& x, const Fixture& f) {
             amended(x, f);
             const string b = block(x.round6Plan, "MG-830");
             x.round6Plan = replaceOnce(x.round6Plan, b, replaceOnce(b, "**Scope:** ", "**Scope:**   Reworded. "));
             setPlan(x, "active", docjobs::replaceAll(plan(x, "active"), "\n\n", "\n \n\n"));
         },
         {}, {}},
        // ... and every real change still fails
        {"round6_plan_id_dropped",
         [&](Inputs& x, const Fixture&) { x.round6Plan = replaceOnce(x.round6Plan, block(x.round6Plan, "MG-700"), ""); },
         {"round6-plan.md MG-700 missing"}, {}},
        {"round6_plan_id_renumbered",
         [&](Inputs& x, const Fixture&) {
             x.round6Plan = replaceOnce(x.round6Plan, string("#### MG-700") + EM, string("#### MG-999") + EM);
         },
         {"round6-plan.md MG-700 missing", "round6-plan.md MG-999 is not in"}, {}},
        {"round6_plan_id_duplicated",
         [&](Inputs& x, const Fixture&) { x.round6Plan += "\n\n" + block(x.round6Plan, "MG-700") + "\n"; },
         {"round6-plan.md MG-700 appears 2 times (duplicate)"}, {}},
        {"round6_plan_ids_reordered",
         [&](Inputs& x, const Fixture&) {
             const string a = block(x.round6Plan, "MG-700"), b = block(x.round6Plan, "MG-701");
             string t = replaceOnce(x.round6Plan, a, "@A@");
             t = replaceOnce(t, b, a);
             x.round6Plan = replaceOnce(t, "@A@", b);
         },
         {"round6-plan.md MG-701 out of order"}, {}},
        {"round6_plan_predecessor_changed",
         [&](Inputs& x, const Fixture&) {
             const string b = block(x.round6Plan, "MG-700");
             x.round6Plan = replaceOnce(x.round6Plan, b, replaceOnce(b, "**Dependency:** ", "**Dependency:** MG-650, "));
         },
         {"round6-plan.md MG-700 predecessors differs from a fresh render"}, {}},
        {"round6_plan_title_changed",
         [&](Inputs& x, const Fixture&) {
             const string b = block(x.round6Plan, "MG-700");
             x.round6Plan = replaceOnce(x.round6Plan, b, replaceOnce(b, EM, string(EM) + "Renamed "));
         },
         {"round6-plan.md MG-700 title differs from a fresh render"}, {}},
        {"round6_plan_slug_changed",
         [&](Inputs& x, const Fixture&) {
             const string b = block(x.round6Plan, "MG-700");
             x.round6Plan = replaceOnce(x.round6Plan, b, replaceOnce(b, "**Spec slug:** ", "**Spec slug:** x"));
         },
         {"round6-plan.md MG-700 spec slug differs from a fresh render"}, {}},
        {"round6_plan_research_id_changed",
         [&](Inputs& x, const Fixture&) {
             const string b = block(x.round6Plan, "MG-700");
             x.round6Plan = replaceOnce(x.round6Plan, b, replaceOnce(b, "**Research id:** R6-", "**Research id:** R6-9"));
         },
         {"round6-plan.md MG-700 research id differs from a fresh render"}, {}},
        {"round6_plan_phase_changed",
         [&](Inputs& x, const Fixture&) {
             x.round6Plan = replaceOnce(x.round6Plan, string("#### MG-700") + EM,
                                        string(PHASE_PREFIX) + "Moved\n\n#### MG-700" + EM);
         },
         {"round6-plan.md MG-700 phase differs from a fresh render"}, {}},
        {"active_entry_predecessor_changed",
         [&](Inputs& x, const Fixture&) {
             const string a = plan(x, "active"), b = block(a, "MG-700");
             setPlan(x, "active", replaceOnce(a, b, replaceOnce(b, "**Dependency:** ", "**Dependency:** MG-650, ")));
         },
         {"MG-700 plan: active entry differs from", "predecessors", "MG-700 predecessors: manifest value differs"}, {}},
        {"active_entry_title_changed",
         [&](Inputs& x, const Fixture&) {
             const string a = plan(x, "active"), b = block(a, "MG-700");
             setPlan(x, "active", replaceOnce(a, b, replaceOnce(b, EM, string(EM) + "Renamed ")));
         },
         {"MG-700 plan: active entry differs from", "MG-700 index: row name differs"}, {}},
        {"extended_passed_record_reset_fails",
         [&](Inputs& x, const Fixture& f) {
             extended(x, f);
             rec(x.ledger, firstPass).set("state", S_("pending"));
         },
         {firstPass + " state: status reset pass -> pending"}, {}},
        {"extended_record_deleted_fails",
         [&](Inputs& x, const Fixture& f) {
             extended(x, f);
             auto& fs_ = x.ledger.find("features")->arr;
             fs_.erase(fs_.begin() + 19);
         },
         {"MG-020 id: missing"}, {}},
        {"paths_clean", [](Inputs&, const Fixture&) {}, {}, {"paths:"}},
        {"retired_path_flagged",
         [](Inputs& x, const Fixture&) { x.paths->texts[ACTIVE] += "\nSee docs/round6/results/E-01.\n"; },
         {"retired path docs/round6/"}, {}},
        {"retired_rule_text_allowed",
         [](Inputs& x, const Fixture&) {
             x.paths->texts[ACTIVE] += "\nA check finds no reference to the retired docs/round6/ path.\n";
         },
         {}, {}},
        {"wrong_active_plan_path_flagged",
         [](Inputs& x, const Fixture&) { x.paths->texts[ACTIVE] += "\nRead autocreator.md and docs/autocreator.md.\n"; },
         {"autocreator.md"}, {}},
        {"engineering_output_under_research_flagged",
         [](Inputs& x, const Fixture&) { x.paths->texts[ROUND6_PLAN] += "\nWrite docs/lab/round6/evidence-build.json.\n"; },
         {"docs/lab/round6/evidence-build.json"}, {}},
        {"engineering_output_file_misplaced",
         [](Inputs& x, const Fixture&) { x.paths->files.insert("docs/lab/round6/id-map.json"); },
         {"docs/lab/round6/id-map.json"}, {}},
    };

    // followups1205: a predecessor edit of an existing entry (MG-753 drops MG-742 and adds MG-725). The plan entry and
    // the ledger record carry the edit, the extend manifest is audited with it; reverting either side, or dropping the
    // edit from the id-map header, fails.
    if (!S0.predEdits.empty()) {
        const mgledger::R6PredEdit pe = S0.predEdits.front();
        auto unedit = [pe](vector<string> v) {  // the predecessors before the edit, in the edited order
            vector<string> out;
            for (const auto& p : v)
                if (std::find(pe.add.begin(), pe.add.end(), p) == pe.add.end()) out.push_back(p);
            out.insert(out.end(), pe.drop.begin(), pe.drop.end());
            return out;
        };
        cases.push_back({"predecessor_edit_applied_passes", amended, {}, {}});
        cases.push_back({"predecessor_edit_ledger_not_applied",
                         [=](Inputs& x, const Fixture& f) {
                             amended(x, f);
                             Value& r = rec(x.ledger, pe.id);
                             vector<string> cur;
                             for (const auto& p : items(get(r, "predecessors"))) cur.push_back(str(p));
                             r.set("predecessors", strList(unedit(cur)));
                         },
                         {pe.id + " predecessors: ledger value differs from manifest"},
                         {}});
        cases.push_back({"predecessor_edit_plan_reverted",
                         [=](Inputs& x, const Fixture&) {
                             const string a = plan(x, "active"), b = block(a, pe.id);
                             const string key = "**Dependency:** ";
                             const size_t i = b.find(key), j = b.find(". **Spec slug:**", i);
                             const string deps = b.substr(i + key.size(), j - i - key.size());
                             vector<string> cur;
                             for (size_t st = 0;;) {
                                 const size_t k = deps.find(", ", st);
                                 cur.push_back(deps.substr(st, k == string::npos ? string::npos : k - st));
                                 if (k == string::npos) break;
                                 st = k + 2;
                             }
                             setPlan(x, "active",
                                     replaceOnce(a, b, replaceOnce(b, key + deps + ".", key + join(unedit(cur), ", ") + ".")));
                         },
                         {pe.id + " plan: active entry differs from", "predecessors"},
                         {}});
        cases.push_back({"predecessor_edit_dropped_from_id_map_header",
                         [](Inputs& x, const Fixture&) {
                             for (auto& h : x.idMap.find("amendments")->arr) {
                                 Value n{Value::Kind::Object};
                                 for (const auto& m : h.obj)
                                     if (m.key != "predecessor_edits") n.obj.push_back(m);
                                 h = n;
                             }
                         },
                         {"id map: `amendments` header differs"},
                         {}});
    }

    Ancestry noAnc;  // fixture baselines equal the prior records: no ancestry question arises
    int passed = 0, total = 0;
    vector<string> dump;  // --parity
    auto record = [&](const string& name, int exit, const vector<string>& problems) {
        if (!o.parity) return;
        string t = "exit " + std::to_string(exit) + "\n";
        for (const auto& p : problems) t += p + "\n";
        docjobs::writeBytes(pathFromUtf8(*o.parity) / (name + ".txt"), t);
    };
    record("current-tree", live.exit, live.problems);
    for (const auto& k : cases) {
        Inputs x = F.base;
        string why;
        bool ok = true;
        try {
            k.mutate(x, F);
            const Report r = audit(x, root, noAnc);
            record(k.name, r.problems.empty() ? 0 : 1, r.problems);
            const string text = join(r.problems, "\n");
            if (k.needles.empty()) {
                ok = r.problems.empty();
                if (!ok) why = "expected a pass:\n" + text;
            } else {
                ok = !r.problems.empty();
                if (!ok) why = "expected the audit to fail";
                for (const auto& n : k.needles)
                    if (ok && text.find(n) == string::npos) {
                        ok = false;
                        why = "missing '" + n + "' in:\n" + text;
                    }
            }
            const string info = infoText(r);
            for (const auto& n : k.info)
                if (ok && info.find(n) == string::npos) {
                    ok = false;
                    why = "missing info '" + n + "' in:\n" + info;
                }
        } catch (const std::exception& e) {
            ok = false;
            why = string("exception: ") + e.what();
        }
        ++total;
        if (ok) ++passed;
        else std::cout << "FAIL case " << k.name << ": " << why << "\n";
        c.expect(k.name, ok, why);
    }

    // CLI cases (CliTest): files in a temporary folder, validators off
    {
        // Chore C11 (2026-12-06): under the job driver the check exits (std::exit, no destructors) to let the driver run
        // its jobs and is called again, so a TempTree here was left in %TEMP% on every pass (hundreds of
        // mg_repo_check_r6m-cli_* folders). With the driver the files live in its <work>/scratch, which it empties.
        std::optional<TempTree> owned;
        if (!jobs.enabled()) owned.emplace("r6m-cli");
        const fs::path tmpRoot = jobs.enabled() ? jobs.scratch("r6m-cli") : owned->root();
        auto write = [&](const string& n, const Value& v) {
            docjobs::writeBytes(tmpRoot / n, mgledger::dumpIndent2(v));
            return utf8(tmpRoot / n);
        };
        struct Cli {
            string name;
            vector<string> args;
            int exit;
            string needle;
        };
        Value tampered = F.extended;
        rec(tampered, "MG-020").set("name", S_("Renamed"));
        const vector<Cli> clis = {
            {"cli_pre_extend_ok", {"--ledger", write("pre.json", F.pre)}, 0, "round6 migration: OK (pre-extend)"},
            {"cli_extended_ok_with_baseline_file",
             {"--ledger", write("post.json", F.extended), "--baseline-ledger", write("base.json", F.pre)}, 0,
             "round6 migration: OK (extended)"},
            {"cli_amended_ok", {"--ledger", write("amended.json", F.amended), "--baseline-ledger", utf8(tmpRoot / "base.json")},
             0, "round6 migration: OK (amended)"},
            {"cli_tampered_exits_1",
             {"--ledger", write("tampered.json", tampered), "--baseline-ledger", utf8(tmpRoot / "base.json")}, 1,
             "FAIL: MG-020"},
            {"cli_unreadable_exits_2", {"--ledger", utf8(tmpRoot / "missing.json")}, 2, "round6 migration: FAILED (1 problem)"},
            {"cli_bad_source_revision_exits_2", {"--round5-source-rev", string(40, '0')}, 2, "round6 migration: FAILED (1 problem)"},
        };
        for (const auto& k : clis) {
            vector<string> a = k.args;
            a.push_back("--no-validators");
            Options co = parseOptions(a);
            co.git = o.git;
            Outcome6 res = runAudit(co, root, jobs);
            if (res.exit == kPending) std::exit(jobs.flush());
            record(k.name, res.exit, res.problems);
            const string text = join(res.lines, "\n");
            const bool ok = res.exit == k.exit && text.find(k.needle) != string::npos;
            ++total;
            if (ok) ++passed;
            else std::cout << "FAIL case " << k.name << ": exit " << res.exit << "\n" << text << "\n";
            c.expect(k.name, ok);
        }
    }
    if (passed == total && c.failed() == 0) std::cout << "round6 migration selftest: all " << total << " cases passed\n";
    else std::cout << "round6 migration selftest: " << (total - passed) << " of " << total << " cases failed\n";
}

}  // namespace
}  // namespace mg::repo_check

MG_REPO_CHECK(migration_audit, "round6-migration",
              "MG-644/MG-867: Round 6 migration audit (archive, plans, id map, manifests, ledger states, path rules)",
              mg::repo_check::run, mg::repo_check::selfTest);
