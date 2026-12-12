// python-census (CTest governance.r8_python_census / governance.r8_python_census_selftest; MG-1082, Round 8 F35-A,
// R8F35-AC01). Three committed engineering data files are checked against the tracked tree:
//   tests/governance/repo_structure/python_census.tsv          one row per tracked Python file: path, class, successor, reason
//   tests/governance/r8/mg965_reconciliation.tsv   the actual state of MG-965 T007/T008/T009/T013/T018
//   tests/governance/portability/thin_wrappers_retained.txt each whole-file residual tagged [census: <class> <successor>]
//
//   mg_repo_check python-census [--root DIR] [--files FILE] [--census F] [--reconciliation F] [--retained F] [--self-test]
//
// Classes: native (successor: native command / parity test), exception (successor: one of the approved set speckit,
// daw-host, stats-oracle, theory-reference, citations; the documentation-system exception is not active and admits no
// file), pending (successor: an MG id), historical (kept for the record, never run by a build or test).
// Defects: unknown, stale, unclassified, pending-without-successor, unapproved-exception, empty-reason, duplicate,
// reconciliation-drift, reconciliation-missing, retained-but-not-pending, retention-mismatch, retention-untagged.
// A consumer of a module M is a tracked text file outside specs/, .autonomy/, docs/lab/ and the three data files whose
// text has `import M`, `from M import` or `M.py` as whole words. Hashes are sha256 of the bytes with CRLF -> LF.
// Output: DEFECT lines, CLASS lines, then "python census: OK (...)" (exit 0) or "python census: FAIL (<d> defects)"
// (exit 1); exit 2 when an input cannot be read. Read-only, offline, no process start, no Python.
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <optional>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/hash.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

const char* const kCensus = "tests/governance/repo_structure/python_census.tsv";
const char* const kRecon = "tests/governance/r8/mg965_reconciliation.tsv";
const char* const kRetained = "tests/governance/portability/thin_wrappers_retained.txt";
const char* const kFamilyD = "tests/governance/repo_structure/family_d.tsv";          // MG-1083 slice A
const char* const kSlices = "tests/governance/repo_structure/family_d_slices.tsv";
const char* const kAudit = "tests/governance/repo_structure/family_d_audit.tsv";       // MG-1083 US3, OD-R8-15 rows (rulings section 21)
const std::vector<std::string> kDispositions = {"migrate", "keep-then-migrate", "keep"};
const std::vector<std::string> kKinds = {"active-check", "historical-parity", "helper", "oracle"};
const char* const kRoute = "extended-after-audit";
const std::vector<std::string> kClasses = {"native", "exception", "pending", "historical"};
const std::set<std::string> kApproved = {"speckit", "daw-host", "stats-oracle", "theory-reference", "citations"};
const std::vector<std::string> kTasks = {"T007", "T008", "T009", "T013", "T018"};

bool isPython(const std::string& path) {
    const std::string s = asciiLower(pySuffix(path));
    return s == ".py" || s == ".pyw";
}

std::vector<std::string> splitOn(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : s) {
        if (ch == sep) {
            out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(ch);
        }
    }
    out.push_back(cur);
    return out;
}

// Data rows of a tab-separated file: comment (#) and empty lines skipped, the first remaining line is the header.
std::vector<std::pair<int, std::vector<std::string>>> tsvRows(const std::string& text) {
    std::vector<std::pair<int, std::vector<std::string>>> rows;
    bool header = true;
    int n = 0;
    for (const auto& raw : splitLines(text)) {
        ++n;
        const std::string line = trim(raw);
        if (line.empty() || line[0] == '#') continue;
        if (header) {
            header = false;
            continue;
        }
        rows.emplace_back(n, splitOn(raw, '\t'));
    }
    return rows;
}

bool wordChar(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }

// True when `needle` occurs in `text` with no word character directly before or after it.
bool hasWord(const std::string& text, const std::string& needle) {
    for (std::size_t p = text.find(needle); p != std::string::npos; p = text.find(needle, p + 1)) {
        const bool before = p == 0 || !wordChar(text[p - 1]);
        const std::size_t e = p + needle.size();
        const bool after = e >= text.size() || !wordChar(text[e]);
        if (before && after) return true;
    }
    return false;
}

std::string moduleOf(const std::string& path) {
    std::string base = path.substr(path.find_last_of('/') == std::string::npos ? 0 : path.find_last_of('/') + 1);
    const auto dot = base.rfind('.');
    return dot == std::string::npos ? base : base.substr(0, dot);
}

std::regex globRegex(const std::string& glob) {
    std::string rx;
    for (char c : glob) {
        if (c == '*') rx += "[^/]*";
        else if (c == '?') rx += "[^/]";
        else if (c == '[' || c == ']') rx += c;
        else if (std::string(".^$|()+{}\\").find(c) != std::string::npos) rx += std::string("\\") + c;
        else rx += c;
    }
    return std::regex(rx);
}

struct Inputs {
    std::vector<std::string> files;  // every tracked file
    std::function<std::optional<std::string>(const std::string&)> read;
    std::string census, recon, retained;  // repository-relative paths of the data files
    std::string familyD, slices;          // MG-1083 slice A
    std::string audit;                    // MG-1083 US3 (OD-R8-15 audit rows)
};

struct Scan {
    std::vector<std::string> lines;
    int defects = 0;
    int exit = kExitOk;
    void defect(const std::string& kind, const std::string& where, const std::string& detail) {
        lines.push_back("DEFECT " + kind + " " + where + ": " + detail);
        ++defects;
    }
};

// Consumers of the given modules (sorted, unique), excluding the files that define them.
std::vector<std::string> consumers(const Inputs& in, const std::vector<std::string>& modules, const std::set<std::string>& self,
                                   std::map<std::string, std::string>& cache) {
    std::set<std::string> out;
    for (const auto& f : in.files) {
        if (self.count(f) || f.rfind("specs/", 0) == 0 || f.rfind(".autonomy/", 0) == 0 || f.rfind("docs/lab/", 0) == 0 ||
            f == in.census || f == in.recon || f == in.retained || f == in.familyD || f == in.slices)
            continue;
        auto it = cache.find(f);
        if (it == cache.end()) {
            auto t = in.read(f);
            std::string text = t ? *t : std::string();
            if (text.size() > 8u * 1024u * 1024u || text.substr(0, 8000).find('\0') != std::string::npos) text.clear();
            it = cache.emplace(f, std::move(text)).first;
        }
        const std::string& text = it->second;
        if (text.empty()) continue;
        for (const auto& m : modules) {
            if (hasWord(text, "import " + m) || hasWord(text, "from " + m + " import") || hasWord(text, m + ".py")) {
                out.insert(f);
                break;
            }
        }
    }
    return {out.begin(), out.end()};
}

std::string join(const std::vector<std::string>& v, const char* sep) {
    std::string s;
    for (std::size_t i = 0; i < v.size(); ++i) s += (i ? sep : "") + v[i];
    return s;
}

Scan scan(const Inputs& in) {
    Scan r;
    const auto censusText = in.read(in.census);
    const auto reconText = in.read(in.recon);
    const auto retainedText = in.read(in.retained);
    const auto familyText = in.read(in.familyD);
    const auto slicesText = in.read(in.slices);
    const auto auditText = in.read(in.audit);
    const std::vector<std::pair<std::string, const std::optional<std::string>*>> inputs = {
        {in.census, &censusText}, {in.recon, &reconText}, {in.retained, &retainedText}, {in.familyD, &familyText}, {in.slices, &slicesText},
        {in.audit, &auditText}};
    for (const auto& [path, t] : inputs) {
        if (!*t) {
            r.lines.push_back("ERROR cannot read " + path);
            r.exit = kExitError;
        }
    }
    if (r.exit == kExitError) return r;

    std::set<std::string> tracked;
    for (const auto& f : in.files)
        if (isPython(f)) tracked.insert(f);

    // ---- census ----
    struct Row {
        std::string cls, successor;
    };
    std::map<std::string, Row> census;
    std::map<std::string, int> counts;
    for (const auto& [line, cells] : tsvRows(*censusText)) {
        const std::string where = in.census + ":" + std::to_string(line);
        if (cells.size() < 4) {
            r.defect("unclassified", where, "expected path, class, successor, reason");
            continue;
        }
        const std::string path = trim(cells[0]), cls = trim(cells[1]), succ = trim(cells[2]), reason = trim(cells[3]);
        if (census.count(path)) {
            r.defect("duplicate", path, "more than one census row");
            continue;
        }
        census[path] = Row{cls, succ};
        if (std::find(kClasses.begin(), kClasses.end(), cls) == kClasses.end()) {
            r.defect("unclassified", path, "class '" + cls + "' is not native, exception, pending or historical");
            continue;
        }
        if (reason.empty()) r.defect("empty-reason", path, "a census row needs a reason");
        if (cls == "pending" && !std::regex_match(succ, std::regex("MG-[0-9]+[a-z]?"))) {
            r.defect("pending-without-successor", path, "a pending row names its successor MG id");
        } else if (cls == "exception" && !kApproved.count(succ)) {
            r.defect("unapproved-exception", path, "'" + succ + "' is not in the approved exception set");
        } else if (cls == "native" && (succ.empty() || succ == "-")) {
            r.defect("unclassified", path, "a native row names its native command and parity test");
        }
        if (!tracked.count(path)) r.defect("stale", path, "census row for a file that is not tracked");
        ++counts[cls];
    }
    for (const auto& f : tracked)
        if (!census.count(f)) r.defect("unknown", f, "tracked Python file with no census row");

    // ---- MG-965 reconciliation ----
    std::map<std::string, std::string> cache;
    std::set<std::string> seenTasks;
    for (const auto& [line, cells] : tsvRows(*reconText)) {
        const std::string where = in.recon + ":" + std::to_string(line);
        if (cells.size() < 9) {
            r.defect("reconciliation-drift", where, "expected 9 columns");
            continue;
        }
        const std::string task = trim(cells[0]);
        seenTasks.insert(task);
        const std::string fileCell = trim(cells[1]);
        std::vector<std::string> paths;
        if (fileCell != "-")
            for (const auto& p : splitOn(fileCell, ';')) paths.push_back(trim(p));
        std::vector<std::string> actual, bytes, sha, modules;
        for (const auto& p : paths) {
            const bool present = std::find(in.files.begin(), in.files.end(), p) != in.files.end();
            const auto t = present ? in.read(p) : std::nullopt;
            actual.push_back(t ? "present" : "removed");
            const std::string lf = t ? mg::text::crlfToLf(*t) : std::string();
            bytes.push_back(t ? std::to_string(lf.size()) : "-");
            sha.push_back(t ? mg::sha256Hex(lf) : "-");
            modules.push_back(moduleOf(p));
        }
        const std::set<std::string> self(paths.begin(), paths.end());
        const std::string cons = paths.empty() ? "-" : join(consumers(in, modules, self, cache), ";");
        const std::string want[4] = {paths.empty() ? "-" : join(actual, ";"), paths.empty() ? "-" : join(bytes, ";"),
                                     paths.empty() ? "-" : join(sha, ";"), cons.empty() ? "-" : cons};
        const char* names[4] = {"actual", "bytes", "sha256", "consumers"};
        for (int i = 0; i < 4; ++i) {
            const std::string have = trim(cells[3 + i]);
            if (have != want[i]) r.defect("reconciliation-drift", task, std::string(names[i]) + " recorded '" + have + "', tree '" + want[i] + "'");
        }
        if (trim(cells[7]).empty() || trim(cells[8]).empty()) r.defect("reconciliation-drift", task, "decision and successor are required");
    }
    for (const auto& t : kTasks)
        if (!seenTasks.count(t)) r.defect("reconciliation-missing", t, "MG-965 task has no reconciliation row");

    // ---- thin-wrapper retention list ----
    const std::regex tag(R"(\[census: ([a-z]+) ([A-Za-z0-9-]+)\])");
    int ln = 0;
    for (const auto& raw : splitLines(*retainedText)) {
        ++ln;
        const std::string line = trim(raw);
        if (line.empty() || line[0] == '#') continue;
        const auto parts = splitOn(line, '|');
        if (parts.size() < 4) continue;
        const std::string glob = trim(parts[0]);
        if (!trim(parts[1]).empty() || !trim(parts[2]).empty()) continue;  // region rows are out of scope
        std::smatch m;
        const std::string reason = parts[3];
        if (!std::regex_search(reason, m, tag)) {
            r.defect("retention-untagged", glob, "a whole-file residual names its census class and successor");
            continue;
        }
        const std::string cls = m[1], succ = m[2];
        if (cls != "pending" && cls != "exception") {
            r.defect("retained-but-not-pending", glob, "retained as " + cls);
            continue;
        }
        const std::regex g = globRegex(glob);
        int matched = 0;
        for (const auto& [path, row] : census) {
            if (!std::regex_match(path, g)) continue;
            ++matched;
            if (row.cls == "native" || row.cls == "historical")
                r.defect("retained-but-not-pending", path, "census class " + row.cls + " (" + kRetained + ":" + std::to_string(ln) + ")");
            else if (row.cls != cls || row.successor != succ)
                r.defect("retention-mismatch", path, "census " + row.cls + " " + row.successor + ", retention " + cls + " " + succ);
        }
        if (!matched) r.defect("retention-mismatch", glob, "no census row matches the retained path");
    }

    // ---- MG-1083 slice A: family D map and slice plan ----
    std::map<std::string, std::string> sliceHours;
    for (const auto& [line, cells] : tsvRows(*slicesText)) {
        const std::string id = cells.empty() ? std::string() : trim(cells[0]);
        if (cells.size() < 6 || id.empty()) {
            r.defect("map-slice", in.slices + ":" + std::to_string(line), "expected slice, area, tests, assertions, expected, hours");
            continue;
        }
        if (sliceHours.count(id)) r.defect("map-duplicate", id, "slice listed twice");
        const std::string h = trim(cells[5]);
        char* end = nullptr;
        const double hours = std::strtod(h.c_str(), &end);
        if (h.empty() || end == nullptr || *end != '\0' || hours <= 0 || hours > 4) r.defect("map-slice", id, "hours '" + h + "' is not a number in (0, 4]");
        sliceHours[id] = h;
    }
    std::set<std::string> familySet;
    for (const auto& [path, row] : census)
        if (row.cls == "pending" && row.successor == "MG-1083") familySet.insert(path);
    std::set<std::string> mapped, usedSlices, historical;
    std::map<std::string, int> kindCounts;
    for (const auto& [line, cells] : tsvRows(*familyText)) {
        if (cells.size() < 5) {
            r.defect("map-kind", in.familyD + ":" + std::to_string(line), "expected path, kind, tests, slice, reason");
            continue;
        }
        const std::string path = trim(cells[0]), kind = trim(cells[1]), slice = trim(cells[3]);
        if (!mapped.insert(path).second) {
            r.defect("map-duplicate", path, "more than one family D map row");
            continue;
        }
        if (!familySet.count(path)) r.defect("map-stale", path, "map row for a file the census does not class pending MG-1083");
        if (std::find(kKinds.begin(), kKinds.end(), kind) == kKinds.end()) {
            r.defect("map-kind", path, "kind '" + kind + "' is not active-check, historical-parity, helper or oracle");
            continue;
        }
        ++kindCounts[kind];
        if (kind == "historical-parity") historical.insert(path);
        if (kind == "historical-parity" && slice != kRoute) r.defect("map-route", path, "historical parity takes the extended-after-audit route");
        if ((kind == "active-check" || kind == "oracle") && slice == kRoute) r.defect("map-route", path, "an active check or oracle is converted in a slice");
        if (slice != kRoute) {
            if (!sliceHours.count(slice)) r.defect("map-slice", path, "slice '" + slice + "' is not in the slice plan");
            usedSlices.insert(slice);
        }
    }
    for (const auto& f : familySet)
        if (!mapped.count(f)) r.defect("map-unknown", f, "family D file with no map row");
    for (const auto& [id, h] : sliceHours)
        if (!usedSlices.count(id)) r.defect("slice-unused", id, "a planned slice with no map row");

    // ---- MG-1083 US3: OD-R8-15 audit rows, exactly one per historical-parity map row (research rulings section 21) ----
    std::set<std::string> audited;
    std::map<std::string, int> dispositionCounts;
    for (const auto& [line, cells] : tsvRows(*auditText)) {
        if (cells.size() < 4) {
            r.defect("audit-row", in.audit + ":" + std::to_string(line), "expected path, disposition, condition, notes");
            continue;
        }
        const std::string path = trim(cells[0]), disp = trim(cells[1]), cond = trim(cells[2]), notes = trim(cells[3]);
        if (!audited.insert(path).second) {
            r.defect("audit-duplicate", path, "more than one audit row");
            continue;
        }
        if (!historical.count(path)) r.defect("audit-stale", path, "audit row for a file that is not a historical-parity map row");
        if (std::find(kDispositions.begin(), kDispositions.end(), disp) == kDispositions.end()) {
            r.defect("audit-disposition", path, "disposition '" + disp + "' is not migrate, keep-then-migrate or keep (no row is retire)");
            continue;
        }
        ++dispositionCounts[disp];
        if (disp == "migrate" && cond != "-") r.defect("audit-condition", path, "a migrate row has no condition (`-`)");
        if (disp != "migrate" && (cond.empty() || cond == "-")) r.defect("audit-condition", path, "a " + disp + " row names the condition it waits for");
        if (notes.empty()) r.defect("audit-row", path, "no notes");
    }
    for (const auto& h : historical)
        if (!audited.count(h)) r.defect("audit-missing", h, "historical-parity file with no OD-R8-15 audit row");

    for (const auto& c : kClasses) r.lines.push_back("CLASS " + c + " " + std::to_string(counts[c]));
    for (const auto& k : kKinds) r.lines.push_back("FAMILY_D " + k + " " + std::to_string(kindCounts[k]));
    for (const auto& d : kDispositions) r.lines.push_back("AUDIT " + d + " " + std::to_string(dispositionCounts[d]));
    if (r.defects) {
        r.lines.push_back("python census: FAIL (" + std::to_string(r.defects) + " defects)");
        r.exit = kExitDefects;
    } else {
        r.lines.push_back("python census: OK (" + std::to_string(tracked.size()) + " files: " + std::to_string(counts["native"]) +
                          " native, " + std::to_string(counts["exception"]) + " exception, " + std::to_string(counts["pending"]) +
                          " pending, " + std::to_string(counts["historical"]) + " historical)");
    }
    return r;
}

std::string orDefault(const Context& ctx, std::string_view name, const char* def) {
    const std::string v = optionValue(ctx, name);
    return v.empty() ? def : v;
}

int run(const Context& ctx) {
    if (ctx.files && !readText(*ctx.files)) {
        std::cout << "ERROR cannot read the file list " << utf8(*ctx.files) << "\n";
        return kExitError;
    }
    Inputs in;
    in.files = listFiles(ctx.root, ctx.files);
    in.read = [&](const std::string& rel) { return readText(ctx.root / pathFromUtf8(rel)); };
    in.census = orDefault(ctx, "--census", kCensus);
    in.recon = orDefault(ctx, "--reconciliation", kRecon);
    in.retained = orDefault(ctx, "--retained", kRetained);
    in.familyD = orDefault(ctx, "--family-d", kFamilyD);
    in.slices = orDefault(ctx, "--slices", kSlices);
    in.audit = orDefault(ctx, "--audit", kAudit);
    const Scan r = scan(in);
    for (const auto& l : r.lines) std::cout << l << "\n";
    return r.exit;
}

// ---------------------------------------------------------------------------------------------------------------
// self-test (planted trees; nothing planted is ever committed)

const char* const kHead = "path\tclass\tsuccessor\treason\n";

struct Planted {
    std::map<std::string, std::string> files;
    std::string census, recon, retained;
    std::string familyD = std::string("path\tkind\ttests\tslice\treason\n") + "tests/t.py\tactive-check\tx.t\tMG-1083-B\tactive\n";
    std::string slices = "slice\tarea\ttests\tassertions\texpected\thours\nMG-1083-B\ttests\tx.t\tall\thand\t3\n";
    std::string audit = "path\tdisposition\tcondition\tnotes\n";
};

// A clean planted tree: two modules (a.py imported by tests/t.py), one exception, one historical file.
Planted clean() {
    Planted p;
    p.files["scripts/experiments/a.py"] = "x = 1\r\n";
    p.files["scripts/experiments/stats.py"] = "y = 2\n";
    p.files["docs/lab/old/tool.py"] = "import a\n";  // docs/lab is never a consumer
    p.files["tests/t.py"] = "import a\n";
    p.files["tests/run.cmake"] = "# runs scripts/experiments/a.py\n";
    p.files["tests/u.cmake"] = "# runs data.py and import abc\n";  // not a whole-word consumer of a
    p.census = std::string(kHead) + "scripts/experiments/a.py\tpending\tMG-1084\tthe runner\n" +
               "scripts/experiments/stats.py\texception\tstats-oracle\tparity oracle\n" +
               "docs/lab/old/tool.py\thistorical\t-\tone-off study tool\n" + "tests/t.py\tpending\tMG-1083\tfamily D test\n";
    const std::string lf = "x = 1\n";
    std::string recon = "task\tfile\ttasks_state\tactual\tbytes\tsha256\tconsumers\tdecision\tsuccessor\n";
    for (const char* t : {"T007", "T008", "T009", "T018"})
        recon += std::string(t) + "\tscripts/experiments/a.py\tticked\tpresent\t" + std::to_string(lf.size()) + "\t" + mg::sha256Hex(lf) +
                 "\ttests/run.cmake;tests/t.py\tamendment 001\tMG-1084\n";
    recon += "T013\t-\tticked\t-\t-\t-\t-\tamendment 001\tMG-1084\n";
    p.recon = recon;
    p.retained = "# comment\nscripts/experiments/a.py |  |  | runner [census: pending MG-1084]\n"
                 "scripts/experiments/stats.py |  |  | oracle [census: exception stats-oracle]\n"
                 "scripts/experiments/x.py | # BEGIN | # END | a region row is out of scope\n";
    return p;
}

Outcome runPlanted(const Planted& p) {
    TempTree t("python_census");
    for (const auto& [rel, text] : p.files) t.write(rel, text);
    t.write(kCensus, p.census);
    t.write(kRecon, p.recon);
    t.write(kRetained, p.retained);
    t.write(kFamilyD, p.familyD);
    t.write(kSlices, p.slices);
    t.write(kAudit, p.audit);
    Context k;
    k.root = t.root();
    return runCaptured(&run, k);
}

void replaceFirst(std::string& s, const std::string& a, const std::string& b) {
    const auto pos = s.find(a);
    if (pos != std::string::npos) s.replace(pos, a.size(), b);
}

void selfTest(Cases& c, const Context&) {
    {
        const auto o = runPlanted(clean());
        c.expect("clean-pass", o.exit == kExitOk && o.contains("python census: OK (4 files: 0 native, 1 exception, 2 pending, 1 historical)") &&
                                   o.contains("FAMILY_D active-check 1"),
                 "a consistent planted tree passes");
    }
    auto expectDefect = [&](const char* name, const Planted& p, const std::string& needle) {
        const auto o = runPlanted(p);
        c.expect(name, o.exit == kExitDefects && o.contains(needle) && o.contains("python census: FAIL"), needle);
    };
    {  // unknown
        Planted p = clean();
        p.files["tests/new.py"] = "";
        expectDefect("unknown", p, "DEFECT unknown tests/new.py");
    }
    {  // stale
        Planted p = clean();
        p.census += "tests/gone.py\tpending\tMG-1083\tdeleted file\n";
        expectDefect("stale", p, "DEFECT stale tests/gone.py");
    }
    {  // unclassified
        Planted p = clean();
        replaceFirst(p.census, "tests/t.py\tpending", "tests/t.py\tmaybe");
        expectDefect("unclassified", p, "DEFECT unclassified tests/t.py");
    }
    {  // pending without successor
        Planted p = clean();
        replaceFirst(p.census, "tests/t.py\tpending\tMG-1083", "tests/t.py\tpending\t-");
        expectDefect("pending-without-successor", p, "DEFECT pending-without-successor tests/t.py");
    }
    {  // unapproved exception
        Planted p = clean();
        replaceFirst(p.census, "tests/t.py\tpending\tMG-1083", "tests/t.py\texception\tconvenience");
        expectDefect("unapproved-exception", p, "DEFECT unapproved-exception tests/t.py");
    }
    {  // empty reason
        Planted p = clean();
        replaceFirst(p.census, "family D test", " ");
        expectDefect("empty-reason", p, "DEFECT empty-reason tests/t.py");
    }
    {  // duplicate
        Planted p = clean();
        p.census += "tests/t.py\tpending\tMG-1083\tagain\n";
        expectDefect("duplicate", p, "DEFECT duplicate tests/t.py");
    }
    {  // reconciliation: a consumer missing from the record
        Planted p = clean();
        p.files["tests/v.py"] = "from a import x\n";
        p.census += "tests/v.py\tpending\tMG-1083\tnew importer\n";
        expectDefect("reconciliation-consumer", p, "DEFECT reconciliation-drift T007: consumers");
    }
    {  // reconciliation: wrong hash
        Planted p = clean();
        replaceFirst(p.recon, mg::sha256Hex(std::string("x = 1\n")), std::string(64, '0'));
        expectDefect("reconciliation-sha", p, "DEFECT reconciliation-drift T007: sha256");
    }
    {  // reconciliation: a task row missing
        Planted p = clean();
        const auto pos = p.recon.find("T013\t");
        p.recon.erase(pos);
        expectDefect("reconciliation-missing", p, "DEFECT reconciliation-missing T013");
    }
    {  // retention untagged
        Planted p = clean();
        replaceFirst(p.retained, " [census: pending MG-1084]", "");
        expectDefect("retention-untagged", p, "DEFECT retention-untagged scripts/experiments/a.py");
    }
    {  // retained but historical in the census
        Planted p = clean();
        p.retained += "docs/lab/old/*.py |  |  | old [census: pending MG-1084]\n";
        expectDefect("retained-historical", p, "DEFECT retained-but-not-pending docs/lab/old/tool.py");
    }
    {  // retention successor differs from the census
        Planted p = clean();
        replaceFirst(p.retained, "[census: pending MG-1084]", "[census: pending MG-1085]");
        expectDefect("retention-mismatch", p, "DEFECT retention-mismatch scripts/experiments/a.py");
    }
    // MG-1083 slice A: family D map and slice plan.
    {
        Planted p = clean();
        p.files["tests/u.py"] = "";
        p.census += "tests/u.py\tpending\tMG-1083\tfamily D\n";
        expectDefect("map-unknown", p, "DEFECT map-unknown tests/u.py");
    }
    {
        Planted p = clean();
        p.familyD += "tests/zz.py\thelper\t-\tMG-1083-B\tgone\n";
        expectDefect("map-stale", p, "DEFECT map-stale tests/zz.py");
    }
    {
        Planted p = clean();
        replaceFirst(p.familyD, "\tactive-check\t", "\tmaybe\t");
        expectDefect("map-kind", p, "DEFECT map-kind tests/t.py");
    }
    {
        Planted p = clean();
        p.familyD += "tests/t.py\thelper\t-\tMG-1083-B\tagain\n";
        expectDefect("map-duplicate", p, "DEFECT map-duplicate tests/t.py");
    }
    {
        Planted p = clean();
        replaceFirst(p.familyD, "\tMG-1083-B\tactive", "\tMG-1083-Z\tactive");
        expectDefect("map-slice", p, "DEFECT map-slice tests/t.py");
    }
    {
        Planted p = clean();
        replaceFirst(p.familyD, "\tMG-1083-B\tactive", "\textended-after-audit\tactive");
        expectDefect("map-route", p, "DEFECT map-route tests/t.py");
    }
    {
        Planted p = clean();
        p.slices += "MG-1083-C\tr7\t-\t-\t-\t2\n";
        expectDefect("slice-unused", p, "DEFECT slice-unused MG-1083-C");
    }
    {
        Planted p = clean();
        replaceFirst(p.slices, "\thand\t3", "\thand\t9");
        expectDefect("slice-hours", p, "DEFECT map-slice MG-1083-B: hours");
    }
    {  // MG-1083 US3 (OD-R8-15): a historical-parity map row needs exactly one audit row
        Planted p = clean();
        p.files["tests/h.py"] = "y = 3\n";
        p.census += "tests/h.py\tpending\tMG-1083\thistorical parity\n";
        p.familyD += "tests/h.py\thistorical-parity\tx.h\textended-after-audit\told vs native\n";
        expectDefect("audit-missing", p, "DEFECT audit-missing tests/h.py");
        Planted ok = p;
        ok.audit += "tests/h.py\tmigrate\t-\tP cases native\n";
        const auto o = runPlanted(ok);
        c.expect("audit-pass", o.exit == kExitOk && o.contains("AUDIT migrate 1") && o.contains("AUDIT keep 0"),
                 "one migrate audit row for the one historical-parity row passes");
        Planted bad = p;
        bad.audit += "tests/h.py\tretire\t-\tgone\n";
        expectDefect("audit-disposition", bad, "DEFECT audit-disposition tests/h.py");
        Planted nocond = p;
        nocond.audit += "tests/h.py\tkeep\t-\tsealed\n";
        expectDefect("audit-condition", nocond, "DEFECT audit-condition tests/h.py");
        Planted stale = ok;
        stale.audit += "tests/t.py\tmigrate\t-\tnot historical\n";
        expectDefect("audit-stale", stale, "DEFECT audit-stale tests/t.py");
        Planted dup = ok;
        dup.audit += "tests/h.py\tkeep\tE43 run of record\tagain\n";
        expectDefect("audit-duplicate", dup, "DEFECT audit-duplicate tests/h.py");
    }
    {  // unreadable input is an error, not a verdict
        TempTree t("python_census_err");
        t.write("tests/t.py", "");
        Context k;
        k.root = t.root();
        const auto o = runCaptured(&run, k);
        c.expect("unreadable-input", o.exit == kExitError && o.contains("ERROR cannot read " + std::string(kCensus)) &&
                                         !o.contains("python census: OK"),
                 "a missing data file exits 2");
    }
    {  // whole-word consumer rule
        c.expect("word-boundary", hasWord("import a\n", "import a") && !hasWord("import abc\n", "import a") &&
                                      !hasWord("data.py", "a.py") && hasWord("x/a.py", "a.py"),
                 "consumers match whole words only");
    }
}

}  // namespace

MG_REPO_CHECK(python_census, "python-census",
              "every tracked Python file has one census class; MG-965 reconciliation and thin-wrapper retention match the tree (MG-1082)",
              run, selfTest);

}  // namespace mg::repo_check
