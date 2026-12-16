// MG-1163 (OD-R8-15): every-test audit record, tests/test-audit.tsv, one row per test x configuration of the MG-1005
// census. Contract: specs/1163-mg-1163-every-test-audit-record-od-r8-15/contracts/test-audit.md.
//
//   mg_repo_check test-audit --write   --census CENSUS.tsv [--table tests/test-audit.tsv]
//   mg_repo_check test-audit --check   --census CENSUS.tsv [--table ...] [--tiers ENTRIES.tsv] [--dispositions FILE]
//   mg_repo_check test-audit --slowest --census CENSUS.tsv [--table ...] [--limit N]
//
// The census gives the facts columns only (its review columns are never read, FR-011); the table keeps the review
// columns, which only reviewers write (FR-003). Ids AUDIT-NNNNN are assigned from the highest + 1 in (config, name)
// order and never reused (FR-009). Only the configurations present in the census are compared or marked (FR-012).
// Exit codes: 0 ok, 1 defects, 2 input error.
#include "../repo_check.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

namespace mg::repo_check {
namespace {

constexpr const char* kCensusSchema = "# schema mg.test_census/1";
constexpr const char* kSchemaLine = "# schema: mg.test_audit/1";
constexpr const char* kDefaultTable = "tests/test-audit.tsv";
constexpr const char* kDefaultDispositions = "tests/governance/dispositions.json";

const std::vector<std::string>& tableColumns() {
    static const std::vector<std::string> c = {"audit_id",    "test",         "config",         "platform",
                                               "registration", "properties",  "wall_s",         "cpu_s",
                                               "fingerprint", "needs_review", "status",         "assertions",
                                               "consumers",   "mutation_group", "disposition",  "signoff"};
    return c;
}
std::size_t tcol(std::string_view n) {
    const auto& c = tableColumns();
    return static_cast<std::size_t>(std::find(c.begin(), c.end(), n) - c.begin());
}
const std::vector<std::string> kFactColumns = {"test", "config", "platform", "registration", "properties", "wall_s",
                                               "cpu_s", "fingerprint", "needs_review", "status"};
const std::vector<std::string> kRequiredReview = {"assertions", "consumers", "mutation_group", "disposition"};
const std::set<std::string> kDispositions = {"keep", "fast", "extended", "release", "retire-candidate", "unknown"};

// The census facts columns this tool reads (FR-011: never cases, assertions, consumers, safety_group, disposition or
// the reviewer columns).
const std::vector<std::string> kCensusFacts = {"config", "platform", "name", "registration", "labels", "run_serial",
                                               "timeout", "resource_lock", "processors", "disabled", "timing_s",
                                               "timing_kind", "fingerprint", "needs_review"};

std::string escapeCell(std::string_view s) {
    std::string o;
    for (char ch : s) {
        if (ch == '\\') o += "\\\\";
        else if (ch == '\t') o += "\\t";
        else if (ch == '\n') o += "\\n";
        else if (ch == '\r') o += "\\r";
        else o += ch;
    }
    return o;
}
std::string unescapeCell(std::string_view s) {
    std::string o;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            const char n = s[++i];
            o += n == 't' ? '\t' : n == 'n' ? '\n' : n == 'r' ? '\r' : n;
        } else {
            o += s[i];
        }
    }
    return o;
}
std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (true) {
        const auto t = line.find('\t', start);
        out.push_back(unescapeCell(line.substr(start, t == std::string::npos ? std::string::npos : t - start)));
        if (t == std::string::npos) break;
        start = t + 1;
    }
    return out;
}
std::vector<std::string> fileLines(const std::string& text) {
    std::vector<std::string> lines;
    std::istringstream in(text);
    std::string l;
    while (std::getline(in, l)) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        lines.push_back(l);
    }
    return lines;
}
std::optional<std::string> readText(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return std::nullopt;
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

using Row = std::vector<std::string>;
using Key = std::pair<std::string, std::string>;  // (test, config)

struct Census {
    std::set<std::string> configs;
    std::set<std::string> platforms;  // MAC-FF-2: the platforms the census was taken on
    std::map<Key, Row> facts;  // a table row with the facts columns filled
};

std::optional<Census> readCensus(const fs::path& p, std::string* error) {
    const auto text = readText(p);
    if (!text) {
        *error = "cannot read the census " + utf8(p.filename());
        return std::nullopt;
    }
    const auto lines = fileLines(*text);
    if (lines.size() < 2 || lines[0] != kCensusSchema) {
        *error = "the census has no '" + std::string(kCensusSchema) + "' header";
        return std::nullopt;
    }
    const auto header = splitTabs(lines[1]);
    std::map<std::string, std::size_t> at;
    for (std::size_t i = 0; i < header.size(); ++i) at[header[i]] = i;
    for (const auto& c : kCensusFacts)
        if (!at.count(c)) {
            *error = "the census has no column " + c;
            return std::nullopt;
        }
    Census c;
    for (std::size_t i = 2; i < lines.size(); ++i) {
        if (lines[i].empty()) continue;
        const auto cells = splitTabs(lines[i]);
        if (cells.size() != header.size()) {
            *error = "census line " + std::to_string(i + 1) + ": " + std::to_string(cells.size()) + " cells for " +
                     std::to_string(header.size()) + " columns";
            return std::nullopt;
        }
        auto f = [&](const char* n) { return cells[at[n]]; };
        Row r(tableColumns().size());
        r[tcol("test")] = f("name");
        r[tcol("config")] = f("config");
        r[tcol("platform")] = f("platform");
        r[tcol("registration")] = f("registration");
        r[tcol("properties")] = "labels=" + f("labels") + ";run_serial=" + f("run_serial") + ";timeout=" + f("timeout") +
                                ";resource_lock=" + f("resource_lock") + ";processors=" + f("processors") +
                                ";disabled=" + f("disabled");
        r[tcol("wall_s")] = f("timing_s").empty() ? "unknown" : f("timing_s");
        r[tcol("cpu_s")] = f("timing_kind") == "cpu" && !f("timing_s").empty() ? f("timing_s") : "unknown";
        r[tcol("fingerprint")] = f("fingerprint");
        r[tcol("needs_review")] = f("needs_review");
        r[tcol("status")] = "in census";
        c.configs.insert(f("config"));
        c.platforms.insert(f("platform"));
        c.facts[{f("name"), f("config")}] = r;
    }
    return c;
}

struct Table {
    std::string signoffRequired = "no";
    std::string signers = "the lead names the reviewers (OD-R8-15); a row is signed by one of them";
    std::vector<Row> rows;
};

std::optional<Table> readTable(const fs::path& p, bool mayBeAbsent, std::string* error) {
    Table t;
    std::error_code ec;
    if (!fs::exists(p, ec)) {
        if (mayBeAbsent) return t;
        *error = "cannot read the audit table " + utf8(p.filename());
        return std::nullopt;
    }
    const auto text = readText(p);
    if (!text) {
        *error = "cannot read the audit table " + utf8(p.filename());
        return std::nullopt;
    }
    const auto lines = fileLines(*text);
    std::string header;
    for (const auto& c : tableColumns()) header += (header.empty() ? "" : "\t") + c;
    if (lines.size() < 4 || lines[0] != kSchemaLine || lines[1].rfind("# signoff_required: ", 0) != 0 ||
        lines[2].rfind("# signers: ", 0) != 0 || lines[3] != header) {
        *error = "the audit table header is not mg.test_audit/1 (schema, signoff_required, signers, column line)";
        return std::nullopt;
    }
    t.signoffRequired = lines[1].substr(std::string("# signoff_required: ").size());
    if (t.signoffRequired != "yes" && t.signoffRequired != "no") {
        *error = "signoff_required must be yes or no";
        return std::nullopt;
    }
    t.signers = lines[2].substr(std::string("# signers: ").size());
    for (std::size_t i = 4; i < lines.size(); ++i) {
        if (lines[i].empty()) continue;
        auto cells = splitTabs(lines[i]);
        if (cells.size() != tableColumns().size()) {
            *error = "audit table line " + std::to_string(i + 1) + ": " + std::to_string(cells.size()) + " cells for " +
                     std::to_string(tableColumns().size()) + " columns";
            return std::nullopt;
        }
        t.rows.push_back(std::move(cells));
    }
    return t;
}

std::string tableText(const Table& t) {
    std::string s = std::string(kSchemaLine) + "\n# signoff_required: " + t.signoffRequired + "\n# signers: " + t.signers + "\n";
    std::string header;
    for (const auto& c : tableColumns()) header += (header.empty() ? "" : "\t") + c;
    s += header + "\n";
    for (const auto& r : t.rows) {
        std::string line;
        for (std::size_t i = 0; i < r.size(); ++i) line += (i ? "\t" : "") + escapeCell(r[i]);
        s += line + "\n";
    }
    return s;
}

// AUDIT-NNNNN -> NNNNN, or -1
long idNumber(const std::string& id) {
    if (id.size() != 11 || id.rfind("AUDIT-", 0) != 0) return -1;
    for (std::size_t i = 6; i < id.size(); ++i)
        if (id[i] < '0' || id[i] > '9') return -1;
    return std::stol(id.substr(6));
}
std::string idText(long n) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "AUDIT-%05ld", n);
    return buf;
}

bool signoffForm(const std::string& s) {
    const auto sp = s.rfind(' ');
    if (sp == std::string::npos || sp == 0) return false;
    const std::string d = s.substr(sp + 1);
    if (d.size() != 10 || d[4] != '-' || d[7] != '-') return false;
    for (std::size_t i : {0, 1, 2, 3, 5, 6, 8, 9})
        if (d[i] < '0' || d[i] > '9') return false;
    return trim(s.substr(0, sp)) == s.substr(0, sp) && !s.substr(0, sp).empty();
}

void sortById(Table& t) {
    std::stable_sort(t.rows.begin(), t.rows.end(), [](const Row& a, const Row& b) {
        return idNumber(a[0]) < idNumber(b[0]) || (idNumber(a[0]) == idNumber(b[0]) && a[0] < b[0]);
    });
}

struct Options {
    std::string mode;
    fs::path census, table, tiers, dispositions;
    long limit = -1;
};

int runWrite(const Options& o, const Census& c) {
    std::string error;
    auto t = readTable(o.table, true, &error);
    if (!t) {
        std::cout << "test-audit: " << error << "\n";
        return kExitError;
    }
    long next = 0;
    std::set<Key> have;
    int vanished = 0;
    for (auto& r : t->rows) {
        next = std::max(next, idNumber(r[0]));
        const Key k{r[tcol("test")], r[tcol("config")]};
        have.insert(k);
        if (!c.configs.count(k.second)) continue;  // FR-012: other configurations untouched
        const auto f = c.facts.find(k);
        if (f == c.facts.end()) {
            if (r[tcol("status")] != "not in census") ++vanished;
            r[tcol("status")] = "not in census";
            continue;
        }
        for (const auto& col : kFactColumns) r[tcol(col)] = f->second[tcol(col)];
    }
    // new pairs in (config, name) order
    std::vector<Key> fresh;
    for (const auto& [k, row] : c.facts)
        if (!have.count(k)) fresh.push_back(k);
    std::sort(fresh.begin(), fresh.end(), [](const Key& a, const Key& b) {
        return a.second != b.second ? a.second < b.second : a.first < b.first;
    });
    for (const auto& k : fresh) {
        Row r = c.facts.at(k);
        r[0] = idText(++next);
        t->rows.push_back(std::move(r));
    }
    sortById(*t);
    std::ofstream out(o.table, std::ios::binary | std::ios::trunc);
    out << tableText(*t);
    if (!out) {
        std::cout << "test-audit: cannot write the audit table\n";
        return kExitError;
    }
    std::cout << "test audit: written rows=" << t->rows.size() << " added=" << fresh.size() << " vanished=" << vanished << "\n";
    return kExitOk;
}

int runCheck(const Options& o, const Census& c) {
    std::string error;
    auto t = readTable(o.table, false, &error);
    if (!t) {
        std::cout << "test-audit: " << error << "\n";
        return kExitError;
    }
    std::vector<std::string> defects;
    std::map<Key, int> pairs;
    std::map<std::string, int> ids;
    std::set<std::string> knownIds;
    const bool yes = t->signoffRequired == "yes";
    int unsigned_ = 0;
    std::set<std::string> dispositionTests;
    bool dispositionsRead = false;
    for (const auto& r : t->rows) {
        const std::string& id = r[0];
        knownIds.insert(id);
        if (idNumber(id) < 0) defects.push_back("DEFECT bad-id " + (id.empty() ? std::string("(empty)") : id));
        if (++ids[id] == 2) defects.push_back("DEFECT duplicate-id " + id);
        const Key k{r[tcol("test")], r[tcol("config")]};
        if (++pairs[k] == 2) defects.push_back("DEFECT duplicate-pair " + k.first + " " + k.second);
        // structural columns (always required); other facts may be empty in the census (needs_review without a
        // previous census, registration of an unresolved test)
        for (const char* col : {"test", "config", "platform", "status"})
            if (r[tcol(col)].empty()) defects.push_back("DEFECT empty-column " + id + " " + col);
        if (c.configs.count(k.second)) {
            const bool inCensus = c.facts.count(k) > 0;
            // MAC-FF-2: a windows_only test is never registered by a census taken on another platform (macOS, Linux),
            // so its absence there is expected, not a stale row. A Windows census checks every row as before.
            const bool otherPlatformOnly = !inCensus && !c.platforms.count(r[tcol("platform")]) &&
                                           r[tcol("properties")].find("windows_only") != std::string::npos;
            if (!otherPlatformOnly && inCensus != (r[tcol("status")] == "in census"))
                defects.push_back("DEFECT stale-status " + id + " " + r[tcol("status")]);
        }
        const std::string& disp = r[tcol("disposition")];
        if (!disp.empty() && !kDispositions.count(disp)) defects.push_back("DEFECT bad-disposition " + id + " " + disp);
        const std::string& sign = r[tcol("signoff")];
        if (!sign.empty() && !signoffForm(sign)) defects.push_back("DEFECT bad-signoff " + id);
        if (sign.empty()) ++unsigned_;
        if (yes) {
            for (const auto& col : kRequiredReview)
                if (r[tcol(col)].empty()) defects.push_back("DEFECT empty-column " + id + " " + col);
            if (sign.empty()) defects.push_back("DEFECT unsigned " + id);
        }
        // FR-008: governance rows that point at dispositions.json need a row there
        const bool pointsAtDispositions = r[tcol("consumers")] == "dispositions.json" ||
                                          r[tcol("mutation_group")] == "dispositions.json" ||
                                          r[tcol("assertions")] == "dispositions.json";
        if (pointsAtDispositions) {
            if (!dispositionsRead) {
                dispositionsRead = true;
                const auto text = readText(o.dispositions);
                const auto j = mg::Json::parse(text.value_or(""));
                if (!text || !j.ok()) {
                    std::cout << "test-audit: cannot read the dispositions file " << utf8(o.dispositions.filename()) << "\n";
                    return kExitError;
                }
                for (const auto& d : j.value()["rows"].asArray()) dispositionTests.insert(d["test"].asString());
            }
            if (!dispositionTests.count(k.first)) defects.push_back("DEFECT no-dispositions-row " + id + " " + k.first);
        }
    }
    for (const auto& [k, row] : c.facts)
        if (!pairs.count(k)) defects.push_back("DEFECT missing-pair " + k.first + " " + k.second);
    // FR-005: extended and release tier entries name an audit row id of the table
    if (!o.tiers.empty()) {
        const auto text = readText(o.tiers);
        if (!text) {
            std::cout << "test-audit: cannot read the tier entries " << utf8(o.tiers.filename()) << "\n";
            return kExitError;
        }
        const auto lines = fileLines(*text);
        if (lines.empty() || lines[0] != "test\ttier\tdisposition") {
            std::cout << "test-audit: the tier entries have no 'test<TAB>tier<TAB>disposition' header\n";
            return kExitError;
        }
        for (std::size_t i = 1; i < lines.size(); ++i) {
            if (lines[i].empty()) continue;
            const auto cells = splitTabs(lines[i]);
            if (cells.size() != 3) {
                std::cout << "test-audit: tier entries line " << i + 1 << ": expected 3 cells\n";
                return kExitError;
            }
            if ((cells[1] == "extended" || cells[1] == "release") && !knownIds.count(cells[2]))
                defects.push_back("DEFECT tier-unknown-id " + cells[0] + " " + cells[2]);
        }
    }
    for (const auto& d : defects) std::cout << d << "\n";
    if (!defects.empty()) {
        std::cout << "test audit: " << defects.size() << " defects\n";
        return kExitDefects;
    }
    std::cout << "test audit: OK rows=" << t->rows.size() << " unsigned=" << unsigned_ << "\n";
    return kExitOk;
}

int runSlowest(const Options& o) {
    std::string error;
    auto t = readTable(o.table, false, &error);
    if (!t) {
        std::cout << "test-audit: " << error << "\n";
        return kExitError;
    }
    auto wall = [](const Row& r) -> std::optional<double> {
        const std::string& w = r[tcol("wall_s")];
        if (w.empty() || w == "unknown") return std::nullopt;
        try {
            return std::stod(w);
        } catch (...) {
            return std::nullopt;
        }
    };
    std::vector<const Row*> rows;
    for (const auto& r : t->rows) rows.push_back(&r);
    std::stable_sort(rows.begin(), rows.end(), [&](const Row* a, const Row* b) {
        const auto wa = wall(*a), wb = wall(*b);
        if (wa && wb && *wa != *wb) return *wa > *wb;
        if (wa.has_value() != wb.has_value()) return wa.has_value();
        return idNumber((*a)[0]) < idNumber((*b)[0]);
    });
    long n = 0;
    for (const Row* r : rows) {
        if (o.limit >= 0 && n++ >= o.limit) break;
        std::cout << (*r)[0] << "\t" << (*r)[tcol("wall_s")] << "\t" << (*r)[tcol("test")] << "\t" << (*r)[tcol("config")] << "\n";
    }
    return kExitOk;
}

int run(const Context& ctx) {
    Options o;
    int modes = 0;
    for (const char* m : {"--write", "--check", "--slowest"})
        if (std::find(ctx.args.begin(), ctx.args.end(), m) != ctx.args.end()) {
            o.mode = m;
            ++modes;
        }
    const std::string census = optionValue(ctx, "--census");
    if (modes != 1 || census.empty()) {
        std::cout << "test-audit: usage: test-audit --write|--check|--slowest --census CENSUS.tsv [--table FILE] "
                     "[--tiers FILE] [--dispositions FILE] [--limit N]\n";
        return kExitError;
    }
    auto resolve = [&](const std::string& v, const char* def) {
        const fs::path p = pathFromUtf8(v.empty() ? def : v);
        return p.is_absolute() ? p : ctx.root / p;
    };
    o.census = resolve(census, "");
    o.table = resolve(optionValue(ctx, "--table"), kDefaultTable);
    o.dispositions = resolve(optionValue(ctx, "--dispositions"), kDefaultDispositions);
    if (const auto tiers = optionValue(ctx, "--tiers"); !tiers.empty()) o.tiers = resolve(tiers, "");
    if (const auto lim = optionValue(ctx, "--limit"); !lim.empty()) {
        try {
            o.limit = std::stol(lim);
        } catch (...) {
            std::cout << "test-audit: --limit takes a number\n";
            return kExitError;
        }
    }
    std::string error;
    const auto c = readCensus(o.census, &error);
    if (!c) {
        std::cout << "test-audit: " << error << "\n";
        return kExitError;
    }
    if (o.mode == "--write") return runWrite(o, *c);
    if (o.mode == "--check") return runCheck(o, *c);
    return runSlowest(o);
}

void selfTest(Cases& cases, const Context&) {
    cases.expect("id-format", idText(7) == "AUDIT-00007" && idNumber("AUDIT-00007") == 7 && idNumber("AUDIT-7") == -1);
    cases.expect("signoff-form", signoffForm("lead 2026-12-11") && !signoffForm("eng") && !signoffForm("lead 2026-12-1"));
    cases.expect("cell-escape", unescapeCell(escapeCell("a\tb\\c\n")) == "a\tb\\c\n");
}

}  // namespace

MG_REPO_CHECK(test_audit, "test-audit",
              "MG-1163: every-test audit record tests/test-audit.tsv (write from the census, check completeness, slowest)",
              run, selfTest);

}  // namespace mg::repo_check
