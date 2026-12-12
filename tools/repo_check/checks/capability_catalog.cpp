// capability-catalog (CTest governance.r8_capability_catalog_selftest and governance.r8_capability_catalog, MG-1007,
// Round 8 R8F24-AC01/AC05/AC06): maps every census row (MG-1005, schema mg.test_census/1) to a capability from a
// reviewed taxonomy table, with origin (core, r6, r7), the critical flag, honesty flags and review marking, and prints
// the coverage denominator per capability and config/platform.
//   mg_repo_check capability-catalog --census FILE [--census FILE ...] --taxonomy TSV [--critical FILE]
//                                    [--removals FILE] [--known-flaky FILE] [--previous CATALOG] --out DIR
// Taxonomy rows: `pattern<TAB>capability[<TAB>origin]`, pattern `name:<prefix>` (CTest name) or `reg:<prefix>` (the
// first registration-chain file outside <src>/cmake/, checkout-relative). A name pattern beats a registration
// pattern; within a kind the longest prefix wins; no match is `unmapped`. Origin: tests/r6/ or r6_* registration file
// is r6, tests/r7/ or r7_* is r7, otherwise core, unless the matching taxonomy row names one. Critical comes only from
// --critical or a filled census safety_group. Removals (`name<TAB>successor`) of an unmapped test, or of a critical
// test whose successor is not in the same config/platform, are blocked (defect). Honesty flags: will-fail, disabled,
// may-skip, retry (command `until-pass[:n]` or a known-flaky name); retry rows never count in the honest
// denominator. The tool never writes a reviewer, runs no test and starts no process. Writes DIR/catalog.tsv and
// DIR/summary.txt; exit 0 clean, 1 defects, 2 input errors.
#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <tuple>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kCensusSchema = "# schema mg.test_census/1";
constexpr const char* kCatalogSchema = "# schema mg.capability_catalog/1";
const std::vector<std::string>& catalogColumns() {
    static const std::vector<std::string> c = {"name", "config", "platform", "capability", "origin",
                                               "critical", "flags", "needs_review", "reason"};
    return c;
}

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
        out.push_back(line.substr(start, t == std::string::npos ? std::string::npos : t - start));
        if (t == std::string::npos) break;
        start = t + 1;
    }
    return out;
}

std::vector<std::string> fileLines(const std::string& text) {
    std::vector<std::string> out;
    for (auto l : splitLines(text)) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        out.push_back(l);
    }
    return out;
}

bool truthy(std::string v) {
    v = asciiLower(trim(v));
    return v == "true" || v == "1" || v == "on" || v == "yes" || v == "y";
}

struct Row {
    std::string name, config, platform, capability, origin, flags, reason;
    bool critical = false, needsReview = false, retry = false;
    std::string key() const { return config + "/" + platform; }
};

// First registration-chain file outside <src>/cmake/, without <src>/ and :line; empty when none.
std::string registrationKey(const std::string& chain) {
    std::size_t start = 0;
    while (start <= chain.size()) {
        auto end = chain.find(" < ", start);
        std::string el = chain.substr(start, end == std::string::npos ? std::string::npos : end - start);
        const auto colon = el.rfind(':');
        if (colon != std::string::npos && colon + 1 < el.size() &&
            std::all_of(el.begin() + static_cast<std::ptrdiff_t>(colon) + 1, el.end(), [](char ch) { return ch >= '0' && ch <= '9'; }))
            el = el.substr(0, colon);
        if (el.rfind("<src>/", 0) == 0) {
            el = el.substr(6);
            if (el.rfind("cmake/", 0) != 0) return el;
        }
        if (end == std::string::npos) break;
        start = end + 3;
    }
    return {};
}

std::string originOf(const std::string& reg) {
    const std::string file = reg.substr(reg.rfind('/') == std::string::npos ? 0 : reg.rfind('/') + 1);
    if (reg.rfind("tests/r6/", 0) == 0 || file.rfind("r6_", 0) == 0) return "r6";
    if (reg.rfind("tests/r7/", 0) == 0 || file.rfind("r7_", 0) == 0) return "r7";
    return "core";
}

struct Pattern {
    bool byName = false;
    std::string prefix, capability, origin;
};

bool readTaxonomy(const fs::path& file, std::vector<Pattern>* out, std::string* err) {
    const auto text = readText(file);
    if (!text) {
        *err = "cannot read the taxonomy";
        return false;
    }
    std::set<std::string> seen;
    int ln = 0;
    for (const auto& l : fileLines(*text)) {
        ++ln;
        if (trim(l).empty() || l[0] == '#') continue;
        const auto cells = splitTabs(l);
        if (cells[0] == "pattern") continue;  // header
        const std::string where = "taxonomy line " + std::to_string(ln) + ": ";
        if (cells.size() < 2 || cells.size() > 3) {
            *err = where + "needs pattern, capability and an optional origin";
            return false;
        }
        Pattern p;
        if (cells[0].rfind("name:", 0) == 0) {
            p.byName = true;
            p.prefix = cells[0].substr(5);
        } else if (cells[0].rfind("reg:", 0) == 0) {
            p.prefix = cells[0].substr(4);
        } else {
            *err = where + "unknown pattern kind (use name: or reg:)";
            return false;
        }
        p.capability = trim(cells[1]);
        p.origin = cells.size() == 3 ? trim(cells[2]) : "";
        if (p.prefix.empty() || p.capability.empty()) {
            *err = where + "empty pattern or capability";
            return false;
        }
        if (!p.origin.empty() && p.origin != "core" && p.origin != "r6" && p.origin != "r7") {
            *err = where + "origin must be core, r6 or r7";
            return false;
        }
        if (!seen.insert(cells[0]).second) {
            *err = where + "repeated pattern " + cells[0];
            return false;
        }
        out->push_back(p);
    }
    return true;
}

bool readNameList(const std::string& arg, std::set<std::string>* out, std::string* err, const char* what) {
    if (arg.empty()) return true;
    const auto text = readText(pathFromUtf8(arg));
    if (!text) {
        *err = std::string("cannot read the ") + what;
        return false;
    }
    for (const auto& l : fileLines(*text)) {
        const std::string n = trim(l);
        if (!n.empty() && n[0] != '#') out->insert(n);
    }
    return true;
}

const Pattern* match(const std::vector<Pattern>& tax, const std::string& name, const std::string& reg) {
    const Pattern* best = nullptr;
    for (const auto& p : tax) {
        const std::string& subject = p.byName ? name : reg;
        if (subject.empty() || subject.rfind(p.prefix, 0) != 0) continue;
        if (!best || (p.byName && !best->byName) ||
            (p.byName == best->byName && p.prefix.size() > best->prefix.size()))
            best = &p;
    }
    return best;
}

bool readCensus(const fs::path& file, const std::vector<Pattern>& tax, const std::set<std::string>& critical,
                const std::set<std::string>& flaky, std::vector<Row>* rows, std::string* err) {
    const auto text = readText(file);
    if (!text) {
        *err = "cannot read the census " + utf8(file.filename());
        return false;
    }
    auto lines = fileLines(*text);
    while (!lines.empty() && lines.back().empty()) lines.pop_back();
    if (lines.size() < 2 || lines[0] != kCensusSchema) {
        *err = "census " + utf8(file.filename()) + " lacks the schema line mg.test_census/1";
        return false;
    }
    const auto header = splitTabs(lines[1]);
    std::map<std::string, std::size_t> col;
    for (std::size_t i = 0; i < header.size(); ++i) col[header[i]] = i;
    for (const char* need : {"config", "platform", "name", "registration", "command", "skip_regex", "skip_return_code",
                             "disabled", "will_fail", "safety_group", "reviewer_1", "reviewer_2"})
        if (!col.count(need)) {
            *err = "census " + utf8(file.filename()) + " has no column " + need;
            return false;
        }
    for (std::size_t i = 2; i < lines.size(); ++i) {
        if (lines[i].empty() || lines[i][0] == '#') continue;
        auto cells = splitTabs(lines[i]);
        if (cells.size() != header.size()) {
            *err = "census " + utf8(file.filename()) + " line " + std::to_string(i + 1) + " has " +
                   std::to_string(cells.size()) + " cells, header has " + std::to_string(header.size());
            return false;
        }
        for (auto& c : cells) c = unescapeCell(c);
        auto at = [&](const char* k) { return cells[col[k]]; };
        Row r;
        r.name = at("name");
        r.config = at("config");
        r.platform = at("platform");
        const std::string reg = registrationKey(at("registration"));
        const Pattern* p = match(tax, r.name, reg);
        r.capability = p ? p->capability : "unmapped";
        r.origin = p && !p->origin.empty() ? p->origin : originOf(reg);
        r.critical = critical.count(r.name) > 0 || !trim(at("safety_group")).empty();
        std::vector<std::string> flags;
        if (truthy(at("will_fail"))) flags.push_back("will-fail");
        if (truthy(at("disabled"))) flags.push_back("disabled");
        if (!trim(at("skip_regex")).empty() || !trim(at("skip_return_code")).empty()) flags.push_back("may-skip");
        bool retry = flaky.count(r.name) > 0;
        std::stringstream cmd(at("command"));
        std::string tok;
        while (cmd >> tok)
            if (tok == "until-pass" || tok.rfind("until-pass:", 0) == 0 || tok.find("--repeat=until-pass") == 0)
                retry = true;
        if (retry) flags.push_back("retry");
        r.retry = retry;
        for (const auto& f : flags) r.flags += (r.flags.empty() ? "" : ";") + f;
        const bool reviewed = !trim(at("reviewer_1")).empty() && (!r.critical || !trim(at("reviewer_2")).empty());
        std::vector<std::string> why;
        if (!p) why.push_back("unmapped");
        if (!flags.empty() && !reviewed) why.push_back("flagged");
        if (r.critical && !reviewed) why.push_back("critical");
        for (const auto& w : why) r.reason += (r.reason.empty() ? "" : ";") + w;
        r.needsReview = !why.empty();
        rows->push_back(r);
    }
    return true;
}

struct Counts {
    int registrations = 0, critical = 0, honest = 0;
};
using Denominators = std::map<std::pair<std::string, std::string>, Counts>;  // (capability, config/platform)

void count(Denominators* d, const std::string& cap, const std::string& key, bool critical, bool retry) {
    auto& c = (*d)[{cap, key}];
    ++c.registrations;
    if (critical) ++c.critical;
    if (!retry) ++c.honest;
}

bool readPrevious(const std::string& arg, std::vector<Row>* rows, std::string* err) {
    const auto text = readText(pathFromUtf8(arg));
    if (!text) {
        *err = "cannot read the previous catalog";
        return false;
    }
    auto lines = fileLines(*text);
    while (!lines.empty() && lines.back().empty()) lines.pop_back();
    if (lines.size() < 2 || lines[0] != kCatalogSchema || splitTabs(lines[1]) != catalogColumns()) {
        *err = "previous catalog has an unknown or missing header (schema mg.capability_catalog/1)";
        return false;
    }
    for (std::size_t i = 2; i < lines.size(); ++i) {
        auto c = splitTabs(lines[i]);
        if (c.size() != catalogColumns().size()) {
            *err = "previous catalog line " + std::to_string(i + 1) + " has the wrong cell count";
            return false;
        }
        for (auto& s : c) s = unescapeCell(s);
        Row r;
        r.name = c[0];
        r.config = c[1];
        r.platform = c[2];
        r.capability = c[3];
        r.origin = c[4];
        r.critical = c[5] == "yes";
        r.flags = c[6];
        r.retry = (";" + c[6] + ";").find(";retry;") != std::string::npos;
        rows->push_back(r);
    }
    return true;
}

int run(const Context& ctx) {
    const auto censuses = optionValues(ctx, "--census");
    const std::string taxArg = optionValue(ctx, "--taxonomy");
    const std::string outArg = optionValue(ctx, "--out");
    if (censuses.empty() || taxArg.empty() || outArg.empty()) {
        std::cout << "capability-catalog: needs --census FILE, --taxonomy TSV and --out DIR\n";
        return kExitError;
    }
    std::string err;
    std::vector<Pattern> tax;
    std::set<std::string> critical, flaky;
    if (!readTaxonomy(pathFromUtf8(taxArg), &tax, &err) ||
        !readNameList(optionValue(ctx, "--critical"), &critical, &err, "critical list") ||
        !readNameList(optionValue(ctx, "--known-flaky"), &flaky, &err, "known-flaky list")) {
        std::cout << "capability-catalog: " << err << "\n";
        return kExitError;
    }
    std::vector<Row> rows;
    for (const auto& c : censuses)
        if (!readCensus(pathFromUtf8(c), tax, critical, flaky, &rows, &err)) {
            std::cout << "capability-catalog: " << err << "\n";
            return kExitError;
        }
    std::vector<Row> previous;
    const std::string prevArg = optionValue(ctx, "--previous");
    if (!prevArg.empty() && !readPrevious(prevArg, &previous, &err)) {
        std::cout << "capability-catalog: " << err << "\n";
        return kExitError;
    }
    std::vector<std::pair<std::string, std::string>> removals;  // name, successor
    const std::string remArg = optionValue(ctx, "--removals");
    if (!remArg.empty()) {
        const auto text = readText(pathFromUtf8(remArg));
        if (!text) {
            std::cout << "capability-catalog: cannot read the removals list\n";
            return kExitError;
        }
        for (const auto& l : fileLines(*text)) {
            if (trim(l).empty() || l[0] == '#') continue;
            const auto c = splitTabs(l);
            if (c.size() > 2) {
                std::cout << "capability-catalog: removal line needs name and an optional successor\n";
                return kExitError;
            }
            removals.push_back({trim(c[0]), c.size() == 2 ? trim(c[1]) : ""});
        }
    }
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
        return std::tie(a.config, a.platform, a.name) < std::tie(b.config, b.platform, b.name);
    });

    Reporter rep;
    std::set<std::string> present;  // name \t config/platform
    for (const auto& r : rows) present.insert(r.name + "\t" + r.key());
    Denominators now, before;
    int unmapped = 0, review = 0, retry = 0, honest = 0;
    std::map<std::string, int> flagCounts;
    std::string table = std::string(kCatalogSchema) + "\n";
    for (std::size_t i = 0; i < catalogColumns().size(); ++i) table += (i ? "\t" : "") + catalogColumns()[i];
    table += "\n";
    for (const auto& r : rows) {
        const std::vector<std::string> cells = {r.name, r.config, r.platform, r.capability, r.origin,
                                                r.critical ? "yes" : "", r.flags, r.needsReview ? "yes" : "", r.reason};
        for (std::size_t i = 0; i < cells.size(); ++i) table += (i ? "\t" : "") + escapeCell(cells[i]);
        table += "\n";
        count(&now, r.capability, r.key(), r.critical, r.retry);
        if (r.capability == "unmapped") ++unmapped;
        if (r.needsReview) ++review;
        if (r.retry) ++retry;
        else ++honest;
        std::stringstream ss(r.flags);
        std::string f;
        while (std::getline(ss, f, ';')) ++flagCounts[f];
    }

    // Removals: per config/platform where the name occurs now, or occurred in the previous catalog.
    std::vector<std::string> removalLines;
    std::set<std::string> renamedOk;  // name \t config/platform covered by a removal with a present successor
    for (std::size_t i = 0; i < removals.size(); ++i) {
        const std::string name = removals[i].first, succ = removals[i].second;
        bool found = false;
        auto judge = [&](const Row& r, bool current) {
            found = true;
            const bool succPresent = !succ.empty() && present.count(succ + "\t" + r.key());
            std::string outcome = "mapped";
            if (current && r.capability == "unmapped") outcome = "blocked (unmapped)";
            else if (r.critical && !succPresent) outcome = "blocked (critical without a successor in " + r.key() + ")";
            if (outcome != "mapped") rep.defect("removals", static_cast<int>(i + 1), "removal blocked " + name + " (" + r.key() + "): " + outcome.substr(9, outcome.size() - 10));
            else if (!current) renamedOk.insert(r.name + "\t" + r.key());
            removalLines.push_back("removal " + name + " -> " + (succ.empty() ? "-" : succ) + " " + r.key() + ": " + outcome);
        };
        for (const auto& r : rows)
            if (r.name == name) judge(r, true);
        for (const auto& r : previous)
            if (r.name == name && !present.count(r.name + "\t" + r.key())) judge(r, false);
        if (!found) {
            rep.defect("removals", static_cast<int>(i + 1), "unknown removal " + name);
            removalLines.push_back("removal " + name + " -> " + (succ.empty() ? "-" : succ) + ": unknown");
        }
    }

    std::vector<std::string> changes;
    if (!prevArg.empty()) {
        for (const auto& r : previous) {
            count(&before, r.capability, r.key(), r.critical, r.retry);
            if (r.critical && !present.count(r.name + "\t" + r.key()) && !renamedOk.count(r.name + "\t" + r.key()))
                rep.defect("previous", 1, "critical test dropped " + r.name + " (" + r.key() + ")");
        }
        std::set<std::pair<std::string, std::string>> keys;
        for (const auto& [k, v] : now) keys.insert(k);
        for (const auto& [k, v] : before) keys.insert(k);
        for (const auto& k : keys) {
            const int o = before.count(k) ? before[k].registrations : 0;
            const int n = now.count(k) ? now[k].registrations : 0;
            if (o != n)
                changes.push_back("denominator-change " + k.first + " " + k.second + " " + std::to_string(o) + " -> " +
                                  std::to_string(n));
        }
    }

    std::string summary = "# mg_repo_check capability-catalog (MG-1007, R8F24-AC01/AC05/AC06): capability catalog from "
                          "the census listing; no test was run\n";
    summary += "rows=" + std::to_string(rows.size()) + " unmapped=" + std::to_string(unmapped) +
               " needs-review=" + std::to_string(review) + " honest=" + std::to_string(honest) +
               " retry-is-not-pass=" + std::to_string(retry) + "\n";
    for (const auto& [f, n] : flagCounts) summary += "flag " + f + "=" + std::to_string(n) + "\n";
    for (const auto& [k, c] : now)
        summary += "denominator " + k.first + " " + k.second + " registrations=" + std::to_string(c.registrations) +
                   " critical=" + std::to_string(c.critical) + " honest=" + std::to_string(c.honest) + "\n";
    for (const auto& l : removalLines) summary += l + "\n";
    if (!prevArg.empty()) summary += "denominator-changes=" + std::to_string(changes.size()) + "\n";
    for (const auto& l : changes) summary += l + "\n";
    summary += "measured branch and mutation coverage: later F24 features (denominator only here)\n";
    summary += "review: unmapped, flagged and critical rows without reviewers need a second reviewer (Q-R8-2); this "
               "tool writes no reviewer\n";

    std::error_code ec;
    const fs::path out = pathFromUtf8(outArg);
    fs::create_directories(out, ec);
    if (!writeText(out / "catalog.tsv", table) || !writeText(out / "summary.txt", summary)) {
        std::cout << "capability-catalog: cannot write into the output folder\n";
        return kExitError;
    }
    for (const auto& l : changes) std::cout << l << "\n";
    if (rep.count() == 0)
        std::cout << "capability catalog: OK rows=" << rows.size() << " unmapped=" << unmapped
                  << " needs-review=" << review << " retry-is-not-pass=" << retry << "\n";
    else
        std::cout << "capability catalog: DEFECTS " << rep.count() << "\n";
    return rep.finish();
}

// ---- self-test ----

const std::vector<std::string>& testColumns() {
    static const std::vector<std::string> c = {"revision", "config", "platform", "name", "registration", "command",
                                               "skip_regex", "skip_return_code", "disabled", "will_fail",
                                               "safety_group", "reviewer_1", "reviewer_2", "reason"};
    return c;
}

struct T {
    std::string name, reg, command = "<build>/x.exe", skipRe, skipRc, disabled, willFail, safety, r1, r2,
                                    config = "Release";
};

std::string census(const std::vector<T>& rows) {
    std::string s = std::string(kCensusSchema) + "\n";
    for (std::size_t i = 0; i < testColumns().size(); ++i) s += (i ? "\t" : "") + testColumns()[i];
    s += "\n";
    for (const auto& r : rows)
        s += "abc\t" + r.config + "\twindows\t" + r.name + "\t" + r.reg + "\t" + r.command + "\t" + r.skipRe + "\t" +
             r.skipRc + "\t" + r.disabled + "\t" + r.willFail + "\t" + r.safety + "\t" + r.r1 + "\t" + r.r2 + "\t\n";
    return s;
}

std::string rowOf(const std::string& table, const std::string& name, const std::string& config = "Release") {
    for (const auto& l : splitLines(table))
        if (l.rfind(name + "\t" + config + "\t", 0) == 0) return l;
    return {};
}

void selfTest(Cases& c, const Context&) {
    TempTree t("capability_catalog");
    const std::string root = utf8(t.root());
    t.write("taxonomy.tsv",
            "# reviewed draft\npattern\tcapability\torigin\n"
            "reg:tests/core/\tcore-engine\n"
            "reg:tests/core/midi/\tmidi-io\n"
            "reg:tests/r6/\texperiments\n"
            "reg:tests/r7/\tevidence-tools\n"
            "name:governance.\tgovernance\n"
            "name:special.\tspecial\tr7\n");
    const std::vector<T> base = {
        {"core.a", "<src>/tests/core/CMakeLists.txt:3 < <src>/tests/CMakeLists.txt:9"},
        {"core.midi", "<src>/tests/core/midi/CMakeLists.txt:4 < <src>/tests/CMakeLists.txt:9"},
        {"r6.a", "<src>/cmake/Helper.cmake:12 < <src>/tests/r6/list.cmake:2 < <src>/tests/CMakeLists.txt:9"},
        {"r7.a", "<src>/tests/r7/list.cmake:2"},
        {"governance.x", "<src>/tests/core/CMakeLists.txt:8"},
        {"special.y", "<src>/tests/core/CMakeLists.txt:9"},
        {"stray.z", "<src>/tools/other.cmake:1"},
        {"crit.a", "<src>/tests/core/CMakeLists.txt:10", "<build>/x.exe", "", "", "", "", "S1", "eng", "res"},
        {"crit.b", "<src>/tests/core/CMakeLists.txt:11"},
        {"succ.b", "<src>/tests/core/CMakeLists.txt:12"},
        {"wf", "<src>/tests/core/CMakeLists.txt:13", "<build>/x.exe", "", "", "", "true"},
        {"dis", "<src>/tests/core/CMakeLists.txt:14", "<build>/x.exe", "", "", "ON"},
        {"skipre", "<src>/tests/core/CMakeLists.txt:15", "<build>/x.exe", "SKIPPED:"},
        {"skiprc", "<src>/tests/core/CMakeLists.txt:16", "<build>/x.exe", "", "77"},
        {"rep", "<src>/tests/core/CMakeLists.txt:17", "ctest --repeat until-pass:2 -R x"},
        {"flaky", "<src>/tests/core/CMakeLists.txt:18"},
        {"flagged.reviewed", "<src>/tests/core/CMakeLists.txt:19", "<build>/x.exe", "", "", "", "true", "", "eng"},
    };
    t.write("census.tsv", census(base));
    t.write("critical.txt", "# reviewed list\ncrit.b\n");
    t.write("flaky.txt", "flaky\n");
    const fs::path out = t.root() / "o";
    auto runWith = [&](std::vector<std::string> extra) {
        Context k;
        k.root = t.root();
        std::vector<std::string> args = {"--census", utf8(t.root() / "census.tsv"), "--taxonomy",
                                         utf8(t.root() / "taxonomy.tsv"), "--critical", utf8(t.root() / "critical.txt"),
                                         "--known-flaky", utf8(t.root() / "flaky.txt"), "--out", utf8(out)};
        args.insert(args.end(), extra.begin(), extra.end());
        k.args = args;
        return runCaptured(&run, k);
    };
    const Outcome r1 = runWith({});
    const std::string tab = readText(out / "catalog.tsv").value_or("");
    const std::string sum = readText(out / "summary.txt").value_or("");
    c.expect("clean-run-ok", r1.exit == kExitOk && r1.contains("capability catalog: OK rows=17 unmapped=1"), sum);
    c.expect("longest-reg-prefix", rowOf(tab, "core.midi").find("\tmidi-io\tcore\t") != std::string::npos &&
                                       rowOf(tab, "core.a").find("\tcore-engine\tcore\t") != std::string::npos);
    c.expect("helper-skipped-origin-r6", rowOf(tab, "r6.a").find("\texperiments\tr6\t") != std::string::npos);
    c.expect("origin-r7", rowOf(tab, "r7.a").find("\tevidence-tools\tr7\t") != std::string::npos);
    c.expect("name-beats-reg", rowOf(tab, "governance.x").find("\tgovernance\tcore\t") != std::string::npos);
    c.expect("taxonomy-origin-override", rowOf(tab, "special.y").find("\tspecial\tr7\t") != std::string::npos);
    c.expect("unmapped-needs-review", rowOf(tab, "stray.z") == "stray.z\tRelease\twindows\tunmapped\tcore\t\t\tyes\tunmapped");
    c.expect("critical-from-safety-group-reviewed", rowOf(tab, "crit.a") == "crit.a\tRelease\twindows\tcore-engine\tcore\tyes\t\t\t");
    c.expect("critical-from-list-needs-review", rowOf(tab, "crit.b").find("\tyes\t\tyes\tcritical") != std::string::npos);
    c.expect("honesty-flags", rowOf(tab, "wf").find("\twill-fail\tyes\tflagged") != std::string::npos &&
                                  rowOf(tab, "dis").find("\tdisabled\t") != std::string::npos &&
                                  rowOf(tab, "skipre").find("\tmay-skip\t") != std::string::npos &&
                                  rowOf(tab, "skiprc").find("\tmay-skip\t") != std::string::npos);
    c.expect("retry-by-command-and-flaky", rowOf(tab, "rep").find("\tretry\tyes") != std::string::npos &&
                                               rowOf(tab, "flaky").find("\tretry\tyes") != std::string::npos);
    c.expect("retry-is-not-pass", sum.find("honest=15 retry-is-not-pass=2") != std::string::npos &&
                                      sum.find("denominator core-engine Release/windows registrations=11 critical=2 honest=9") != std::string::npos,
             sum);
    c.expect("reviewed-flagged-no-review", rowOf(tab, "flagged.reviewed").find("\twill-fail\t\t") != std::string::npos);
    c.expect("no-checkout-path", tab.find(root) == std::string::npos && sum.find(root) == std::string::npos);
    const Outcome r2 = runWith({});
    c.expect("deterministic", r2.exit == kExitOk && readText(out / "catalog.tsv").value_or("") == tab);

    // Removals (US1).
    t.write("rem.tsv", "stray.z\tcore.a\ncrit.b\t\ncrit.a\tsucc.b\ncore.a\t\nghost\tcore.a\n");
    const Outcome rm = runWith({"--removals", utf8(t.root() / "rem.tsv")});
    const std::string rsum = readText(out / "summary.txt").value_or("");
    c.expect("removal-unmapped-blocked", rm.exit == kExitDefects && rm.contains("removal blocked stray.z (Release/windows): unmapped"));
    c.expect("removal-critical-without-successor-blocked", rm.contains("removal blocked crit.b (Release/windows): critical without a successor"));
    c.expect("removal-critical-with-successor-mapped", rsum.find("removal crit.a -> succ.b Release/windows: mapped") != std::string::npos &&
                                                           rsum.find("removal core.a -> - Release/windows: mapped") != std::string::npos,
             rsum);
    c.expect("unknown-removal", rm.contains("unknown removal ghost"));
    // Successor present only in another config does not count.
    auto other = base;
    other.push_back({"only.debug", "<src>/tests/core/CMakeLists.txt:30", "<build>/x.exe", "", "", "", "", "", "", "", "Debug"});
    t.write("census.tsv", census(other));
    t.write("rem2.tsv", "crit.a\tonly.debug\n");
    const Outcome rm2 = runWith({"--removals", utf8(t.root() / "rem2.tsv")});
    c.expect("successor-same-config-only", rm2.exit == kExitDefects && rm2.contains("removal blocked crit.a (Release/windows)"));
    t.write("census.tsv", census(base));

    // Denominator disclosure against a previous catalog (US2).
    const fs::path prevFile = t.root() / "prev.tsv";
    writeText(prevFile, tab);
    auto next = base;
    next.erase(std::remove_if(next.begin(), next.end(), [](const T& x) { return x.name == "core.a" || x.name == "crit.b"; }), next.end());
    next.push_back({"core.new", "<src>/tests/core/CMakeLists.txt:40"});
    next.push_back({"core.new2", "<src>/tests/core/CMakeLists.txt:41"});
    t.write("census.tsv", census(next));
    const Outcome pv = runWith({"--previous", utf8(prevFile)});
    c.expect("equal-denominator-no-change", !pv.contains("denominator-change") &&
                                                 readText(out / "summary.txt").value_or("").find("denominator-changes=0") != std::string::npos,
             readText(out / "summary.txt").value_or(""));
    c.expect("critical-dropped-defect", pv.exit == kExitDefects && pv.contains("critical test dropped crit.b (Release/windows)"));
    next.push_back({"core.new3", "<src>/tests/core/CMakeLists.txt:42"});
    t.write("census.tsv", census(next));
    t.write("rename.tsv", "crit.b\tcore.new\n");
    const Outcome rn = runWith({"--previous", utf8(prevFile), "--removals", utf8(t.root() / "rename.tsv")});
    c.expect("rename-with-successor-ok-and-change-listed",
             rn.exit == kExitOk && rn.contains("denominator-change core-engine Release/windows 11 -> 12"),
             readText(out / "summary.txt").value_or(""));

    // Input errors.
    t.write("census.tsv", census(base));
    t.write("badtax1.tsv", "path:x\tcap\n");
    t.write("badtax2.tsv", "name:x\t\n");
    t.write("badtax3.tsv", "name:x\tcap\nname:x\tother\n");
    t.write("badtax4.tsv", "name:x\tcap\tr9\n");
    auto withTax = [&](const char* f) {
        Context k;
        k.root = t.root();
        k.args = {"--census", utf8(t.root() / "census.tsv"), "--taxonomy", utf8(t.root() / f), "--out", utf8(out)};
        return runCaptured(&run, k);
    };
    c.expect("taxonomy-input-errors", withTax("badtax1.tsv").exit == kExitError && withTax("badtax2.tsv").exit == kExitError &&
                                          withTax("badtax3.tsv").contains("repeated pattern") &&
                                          withTax("badtax4.tsv").exit == kExitError);
    t.write("badcensus.tsv", "revision\tname\n");
    t.write("badprev.tsv", "name\tconfig\n");
    Context k;
    k.root = t.root();
    k.args = {"--census", utf8(t.root() / "badcensus.tsv"), "--taxonomy", utf8(t.root() / "taxonomy.tsv"), "--out", utf8(out)};
    const Outcome e1 = runCaptured(&run, k);
    const Outcome e2 = runWith({"--previous", utf8(t.root() / "badprev.tsv")});
    k.args = {"--taxonomy", utf8(t.root() / "taxonomy.tsv"), "--out", utf8(out)};
    const Outcome e3 = runCaptured(&run, k);
    c.expect("census-and-previous-input-errors", e1.exit == kExitError && e1.contains("schema line") &&
                                                     e2.exit == kExitError && e3.exit == kExitError);
    t.write("empty.tsv", census({}));
    k.args = {"--census", utf8(t.root() / "empty.tsv"), "--taxonomy", utf8(t.root() / "taxonomy.tsv"), "--out", utf8(out)};
    c.expect("empty-census-valid", runCaptured(&run, k).contains("capability catalog: OK rows=0 unmapped=0"));
}

}  // namespace

MG_REPO_CHECK(capability_catalog, "capability-catalog",
              "MG-1007: capability catalog per preset/platform from the census (taxonomy, removals, denominator, "
              "honesty flags)",
              run, selfTest);
}  // namespace mg::repo_check
