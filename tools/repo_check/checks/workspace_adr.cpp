// workspace-adr (CTest governance.workspace_adr / governance.workspace_adr_negative; MG-317, ported by MG-869 R6-293):
// offline structural check of the Round 3 workspace ADR (docs/lab/engineering/rounds/round3/adr/0001-workspace.md).
// The C++ port of the retired scripts/workspace_adr_check.py (contract specs/317-mg-317-workspace-adr/contracts/
// adr-structure.md): same options, output lines and exit codes; parity in tests/repo_check/parity/r6-293.json.
//
//   mg_repo_check workspace-adr [--root DIR] [--adr PATH] [--sources PATH] [--self-test]
//
// Exit 0 valid ("workspace_adr_check: OK ..."), 1 violations (one "ERROR ..." line each, then "FAIL: <n>
// violation(s)"), 2 unreadable input ("ERROR cannot read input: ..."). Relative --adr/--sources paths resolve against
// the current folder, as in the script. Read-only, offline, no process start.
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "repo_check.h"
#include "helpers/source_register.h"

namespace mg::repo_check {
namespace {

const char* const kDefaultAdr = "docs/lab/engineering/rounds/round3/adr/0001-workspace.md";
const char* const kDefaultSources = "tools/repo_check/data/research";

const std::vector<std::string> kSections = {"Context",          "Sequencing divergence",
                                            "Local availability", "Alternatives",
                                            "Decision",         "Ownership of musical state",
                                            "Commit path",      "Durability and backup",
                                            "Identity, hashing and authorization", "Consequences",
                                            "Sources"};
const std::vector<std::string> kOwners = {"StudioDocument", "composer session", "coordinator state",
                                          "workbench",      "MGL editor",       "CLI",
                                          "MCP workspace sessions", "library index"};
const std::vector<std::string> kPhrases = {"no competing mutable score copies", "compare-and-commit", "detached",
                                           "never authorization", "VACUUM INTO", "3.37.0", "synchronous=FULL",
                                           "foreign_keys=ON", "workspace-enabled", "never credentials"};
constexpr int kMinAlternatives = 3;
constexpr int kMinCriteria = 8;
constexpr int kMinAvailability = 4;
constexpr int kSourceLo = 360, kSourceHi = 380;  // range(360, 380)

// Python's read_text universal newlines: \r\n and \r become \n.
std::string universalNewlines(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    for (std::size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '\r') {
            out += '\n';
            if (i + 1 < in.size() && in[i + 1] == '\n') ++i;
        } else {
            out += in[i];
        }
    }
    return out;
}

std::string join(const std::vector<std::string>& v, const std::string& sep) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) out += (i ? sep : "") + v[i];
    return out;
}

// Python str.strip() of ASCII whitespace and str.strip("|").
std::string stripChars(const std::string& s, const std::string& chars) {
    const auto b = s.find_first_not_of(chars);
    if (b == std::string::npos) return "";
    const auto e = s.find_last_not_of(chars);
    return s.substr(b, e - b + 1);
}
std::string pyStrip(const std::string& s) { return stripChars(s, " \t\n\r\x0b\x0c"); }

std::vector<std::string> splitOn(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) {
            out.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

// Level-2 heading -> body text (later headings of the same name overwrite earlier ones, as a dict does).
std::map<std::string, std::string> sections(const std::string& text) {
    static const std::regex head(R"(^## (.+?)\s*$)");
    std::map<std::string, std::string> out;
    bool have = false;
    std::string cur;
    std::vector<std::string> buf;
    for (const auto& line : splitLines(text)) {
        std::smatch m;
        if (std::regex_match(line, m, head)) {
            if (have) out[cur] = join(buf, "\n");
            cur = m[1].str();
            have = true;
            buf.clear();
        } else if (have) {
            buf.push_back(line);
        }
    }
    if (have) out[cur] = join(buf, "\n");
    return out;
}

using Row = std::vector<std::string>;

// First Markdown table in body -> (header cells, data rows).
std::pair<Row, std::vector<Row>> table(const std::string& body) {
    std::vector<std::string> rows;
    for (const auto& l : splitLines(body)) {
        const std::string s = pyStrip(l);
        if (!s.empty() && s[0] == '|') rows.push_back(s);
    }
    if (rows.size() < 2) return {};
    std::vector<Row> cells;
    for (const auto& r : rows) {
        Row row;
        for (const auto& c : splitOn(stripChars(r, "|"), '|')) row.push_back(pyStrip(c));
        cells.push_back(row);
    }
    std::vector<Row> data;
    for (std::size_t i = 2; i < cells.size(); ++i) {
        const bool separator = std::all_of(cells[i].begin(), cells[i].end(), [](const std::string& x) {
            return x.find_first_not_of("-: ") == std::string::npos;
        });
        if (!separator) data.push_back(cells[i]);
    }
    return {cells[0], data};
}

bool wordByte(unsigned char c) { return std::isalnum(c) || c == '_' || c >= 0x80; }

// Sorted distinct numbers of \bS(\d{3})\b.
std::vector<int> citedSources(const std::string& text) {
    std::set<int> out;
    for (std::size_t i = 0; i + 4 <= text.size(); ++i) {
        if (text[i] != 'S') continue;
        if (i > 0 && wordByte(static_cast<unsigned char>(text[i - 1]))) continue;
        bool digits = true;
        for (std::size_t k = 1; k <= 3; ++k) digits = digits && std::isdigit(static_cast<unsigned char>(text[i + k]));
        if (!digits) continue;
        if (i + 4 < text.size() && wordByte(static_cast<unsigned char>(text[i + 4]))) continue;
        out.insert(std::stoi(text.substr(i + 1, 3)));
    }
    return {out.begin(), out.end()};
}

bool containsCi(const std::string& hay, const std::string& needle) {
    return asciiLower(hay).find(asciiLower(needle)) != std::string::npos;
}

struct Counts {
    int alternatives = 0, criteria = 0, sources = 0, owners = 0;
};

std::vector<std::string> check(const std::string& text, const std::set<std::string>& registered, Counts& n) {
    std::vector<std::string> errs;
    std::vector<std::string> head = splitLines(text);
    if (head.size() > 8) head.resize(8);
    static const std::regex title(R"(^# ADR R3-0001: .+)");
    static const std::regex status(R"(^\*\*Status\*\*: (Proposed|Accepted)\b)");
    static const std::regex date(R"(^\*\*Date\*\*: \d{4}-\d{2}-\d{2}\b)");
    if (head.empty() || !std::regex_search(head[0], title, std::regex_constants::match_continuous))
        errs.push_back("ERROR header: first line must be '# ADR R3-0001: <title>'");
    const auto anyHead = [&](const std::regex& re) {
        return std::any_of(head.begin(), head.end(), [&](const std::string& l) {
            return std::regex_search(l, re, std::regex_constants::match_continuous);
        });
    };
    if (!anyHead(status)) errs.push_back("ERROR header: missing '**Status**: Proposed|Accepted'");
    if (!anyHead(date)) errs.push_back("ERROR header: missing '**Date**: YYYY-MM-DD'");
    const auto secs = sections(text);
    for (const auto& s : kSections)
        if (!secs.count(s)) errs.push_back("ERROR section: missing '## " + s + "'");
    // ^\*\*Decision\*\*: with re.M: lines of the \n-split text.
    std::vector<std::string> decisions;
    for (const auto& l : splitOn(text, '\n'))
        if (l.rfind("**Decision**:", 0) == 0) decisions.push_back(l);
    if (decisions.size() != 1) {
        errs.push_back("ERROR decision: expected exactly one '**Decision**:' line, found " + std::to_string(decisions.size()));
    } else {
        for (const char* need : {"Qt Sql", "mg_workspace_qt"})
            if (decisions[0].find(need) == std::string::npos)
                errs.push_back(std::string("ERROR decision: decision line must name '") + need + "'");
    }
    if (secs.count("Alternatives")) {
        const auto [header, rows] = table(secs.at("Alternatives"));
        n.alternatives = static_cast<int>(rows.size());
        n.criteria = std::max(0, static_cast<int>(header.size()) - 1);
        if (n.alternatives < kMinAlternatives)
            errs.push_back("ERROR alternatives: " + std::to_string(n.alternatives) + " rows, at least " +
                           std::to_string(kMinAlternatives) + " required");
        if (n.criteria < kMinCriteria)
            errs.push_back("ERROR alternatives: " + std::to_string(n.criteria) + " criteria columns, at least " +
                           std::to_string(kMinCriteria) + " required");
        for (const auto& r : rows) {
            const bool empty = std::any_of(r.begin(), r.end(), [](const std::string& c) { return c.empty(); });
            if (r.size() != header.size() || empty)
                errs.push_back("ERROR alternatives: row '" + (r.empty() ? std::string("?") : r[0]) +
                               "' has empty or missing cells");
        }
    }
    if (secs.count("Local availability")) {
        const auto rows = table(secs.at("Local availability")).second;
        const int av = static_cast<int>(rows.size());
        if (av < kMinAvailability)
            errs.push_back("ERROR availability: " + std::to_string(av) + " rows, at least " +
                           std::to_string(kMinAvailability) + " required");
        const bool absent = std::any_of(rows.begin(), rows.end(), [](const Row& r) {
            const std::string j = join(r, " ");
            return containsCi(j, "absent") || containsCi(j, "not downloaded");
        });
        if (!absent) errs.push_back("ERROR availability: no row records an absent / not downloaded candidate");
    }
    if (secs.count("Ownership of musical state")) {
        const auto rows = table(secs.at("Ownership of musical state")).second;
        n.owners = static_cast<int>(rows.size());
        std::vector<std::string> firsts;
        for (const auto& r : rows)
            if (!r.empty()) firsts.push_back(r[0]);
        const std::string f = join(firsts, " ");
        for (const auto& o : kOwners)
            if (!containsCi(f, o)) errs.push_back("ERROR ownership: no row for '" + o + "'");
    }
    for (const auto& p : kPhrases)
        if (!containsCi(text, p)) errs.push_back("ERROR rule: required statement '" + p + "' missing");
    const std::string div = secs.count("Sequencing divergence") ? secs.at("Sequencing divergence") : std::string();
    for (const char* need : {"MG-302", "MG-316"})
        if (div.find(need) == std::string::npos)
            errs.push_back(std::string("ERROR divergence: section must mention ") + need);
    const auto cited = citedSources(text);
    n.sources = static_cast<int>(cited.size());
    if (cited.empty()) errs.push_back("ERROR sources: no source IDs cited");
    for (int s : cited) {
        char sid[8];
        std::snprintf(sid, sizeof sid, "S%03d", s);
        if (s < kSourceLo || s >= kSourceHi)
            errs.push_back(std::string("ERROR sources: ") + sid + " outside the allotted range S360..S379");
        else if (!registered.count(sid))
            errs.push_back(std::string("ERROR sources: ") + sid + " not in the source register");
    }
    return errs;
}

fs::path resolveArg(const std::string& value) {
    fs::path p = pathFromUtf8(value);
    if (p.is_relative()) {
        std::error_code ec;
        p = fs::current_path(ec) / p;
    }
    return p;
}

int runWith(const fs::path& adr, const fs::path& sources) {
    const auto raw = readText(adr);
    if (!raw) {
        std::cout << "ERROR cannot read input: cannot read " << utf8(adr) << "\n";
        return kExitError;
    }
    std::string err;
    const auto reg = sreg::loadRegister(sources, &err);
    const py::Value* list = reg && reg->isObj() ? reg->find("sources") : nullptr;
    if (!reg || !list) {
        std::cout << "ERROR cannot read input: " << (reg ? std::string("'sources'") : err) << "\n";
        return kExitError;
    }
    std::set<std::string> registered;
    if (list->isArr())
        for (const auto& s : list->items())
            if (s.isObj())
                if (const py::Value* id = s.find("id"); id && id->isStr()) registered.insert(id->str());
    Counts n;
    const auto errs = check(universalNewlines(*raw), registered, n);
    if (!errs.empty()) {
        for (const auto& e : errs) std::cout << e << "\n";
        std::cout << "FAIL: " << errs.size() << " violation(s)\n";
        return kExitDefects;
    }
    std::cout << "workspace_adr_check: OK (" << n.alternatives << " alternatives x " << n.criteria << " criteria, "
              << n.sources << " sources, " << n.owners << " ownership rows)\n";
    return kExitOk;
}

int run(const Context& ctx) {
    fs::path adr = ctx.root / pathFromUtf8(kDefaultAdr);
    fs::path sources = ctx.root / pathFromUtf8(kDefaultSources);
    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        const std::string& a = ctx.args[i];
        if ((a == "--adr" || a == "--sources") && i + 1 < ctx.args.size()) {
            (a == "--adr" ? adr : sources) = resolveArg(ctx.args[++i]);
        } else {
            std::cout << "workspace-adr: unknown or incomplete argument " << a << "\n";
            return kExitError;
        }
    }
    return runWith(adr, sources);
}

// ---- planted cases (the real ADR and register of the repository, mutated in a temporary tree) ----

Outcome runPlanted(const Context& ctx, const std::string& adrText) {
    TempTree t("workspace_adr");
    t.write("adr.md", adrText);
    Context k;
    k.root = ctx.root;
    k.args = {"--adr", utf8(t.root() / "adr.md"), "--sources", utf8(ctx.root / pathFromUtf8(kDefaultSources))};
    return runCaptured(&run, k);
}

std::string replaceFirst(std::string s, const std::string& from, const std::string& to) {
    const auto p = s.find(from);
    if (p != std::string::npos) s.replace(p, from.size(), to);
    return s;
}

void selfTest(Cases& c, const Context& ctx) {
    const auto real = readText(ctx.root / pathFromUtf8(kDefaultAdr));
    if (!real) {
        c.expect("real-adr-readable", false, "the committed ADR must be readable");
        return;
    }
    const std::string text = universalNewlines(*real);
    {
        Context k;
        k.root = ctx.root;
        const auto o = runCaptured(&run, k);
        c.expect("real-adr-passes", o.exit == kExitOk && o.contains("workspace_adr_check: OK ("), "the committed ADR passes");
    }
    {
        Context k;
        k.root = ctx.root;
        k.args = {"--adr", utf8(ctx.root / "tests/fixtures/workspace/adr_negative.md")};
        const auto o = runCaptured(&run, k);
        c.expect("negative-fixture-fails", o.exit == kExitDefects && o.contains("FAIL: "), "the negative fixture fails");
    }
    {
        const auto o = runPlanted(ctx, replaceFirst(text, "## Consequences", "## Consequence notes"));
        c.expect("missing-section", o.exit == kExitDefects && o.contains("ERROR section: missing '## Consequences'"),
                 "a missing section is named");
    }
    {
        const auto o = runPlanted(ctx, text + "\n**Decision**: a second one\n");
        c.expect("two-decisions", o.exit == kExitDefects &&
                                      o.contains("ERROR decision: expected exactly one '**Decision**:' line, found 2"),
                 "a second decision line is refused");
    }
    {
        const auto o = runPlanted(ctx, text + "\nSee also S359.\n");
        c.expect("source-out-of-range", o.exit == kExitDefects &&
                                            o.contains("ERROR sources: S359 outside the allotted range S360..S379"),
                 "a source outside the range is refused");
    }
    {
        Context k;
        k.root = ctx.root;
        k.args = {"--adr", utf8(ctx.root / "tests/fixtures/workspace/no-such-adr.md")};
        const auto o = runCaptured(&run, k);
        c.expect("missing-adr", o.exit == kExitError && o.contains("ERROR cannot read input"), "a missing ADR exits 2");
    }
}

}  // namespace

MG_REPO_CHECK(workspace_adr, "workspace-adr",
              "Round 3 workspace ADR structure, ownership, rules and sources (MG-317; port of workspace_adr_check.py)", run,
              selfTest);

}  // namespace mg::repo_check
