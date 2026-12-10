// test-select (CTest governance.r8_test_select_selftest and governance.r8_test_select_fixture, MG-1036, Round 8
// R8F26-AC01..AC04, R8F03-AC03/AC04): dependency-aware test selection with a full-gate fallback.
//   mg_repo_check test-select --map FILE --listing JSON --changes FILE --out DIR --source-root DIR
//                             [--build-root DIR] [--max-changes N] [--no-smoke]
//   mg_repo_check test-select --check-map --map FILE --listing JSON
//   mg_repo_check test-select --verify --selection DIR --junit FILE [--junit FILE ...]
// A changed path selects the tests of every map row whose pattern matches it (selector `test:<regex>` on the name,
// `label:<regex>` on any label) and every test whose declared inputs (command arguments, ENVIRONMENT values,
// WORKING_DIRECTORY; only paths strictly below the source root and outside the build root) name the path or a folder
// holding it. The verdict is `full-gate` when a path matches nothing (unknown path), a `full` row (mapped full), a row
// whose selector matches no listed test (stale map row), or when there are more than --max-changes paths. Every run
// rewrites DIR/selection.txt, DIR/selected.txt and DIR/run.txt from the current inputs only (no earlier selection or
// pass is read). run.txt is the set the caller must run: the selected tests plus the smoke set (label tier_fast) for
// `selected` and `no-changes`, the gate set (label tier_gate, or every test when no test has it) for `full-gate`.
// --verify reads the JUnit files of that run and prints one status per case of run.txt (pass, fail, not-run) and an
// aggregate pass, fail or incomplete (exit 0 only for pass). Paths compare ASCII case-insensitively. Starts no process.
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

std::string norm(std::string s) {
    std::replace(s.begin(), s.end(), '\\', '/');
    while (s.size() > 1 && s.back() == '/') s.pop_back();
    return asciiLower(s);
}

bool hasFlag(const Context& ctx, std::string_view f) {
    return std::find(ctx.args.begin(), ctx.args.end(), f) != ctx.args.end();
}

// Glob match on lower-case '/' paths: `**` any run of characters (across parts), `*` any run without '/', `?` one
// character other than '/'. A pattern `x/**` also matches `x` itself; `**/x` also matches `x`.
bool globAt(const std::string& p, std::size_t pi, const std::string& s, std::size_t si) {
    while (pi < p.size()) {
        if (p[pi] == '*') {
            const bool dbl = pi + 1 < p.size() && p[pi + 1] == '*';
            std::size_t next = pi + (dbl ? 2 : 1);
            if (dbl && next < p.size() && p[next] == '/' && globAt(p, next + 1, s, si)) return true;  // `**/` empty
            for (std::size_t k = si; k <= s.size(); ++k) {
                if (globAt(p, next, s, k)) return true;
                if (k < s.size() && !dbl && s[k] == '/') break;
            }
            return false;
        }
        if (si >= s.size()) return false;
        if (p[pi] == '?' ? s[si] == '/' : p[pi] != s[si]) return false;
        ++pi;
        ++si;
    }
    return si == s.size();
}

bool glob(const std::string& pattern, const std::string& path) {
    const std::string p = norm(pattern), s = norm(path);
    if (globAt(p, 0, s, 0)) return true;
    return p.size() > 3 && p.compare(p.size() - 3, 3, "/**") == 0 && s == p.substr(0, p.size() - 3);
}

struct Row {
    int line = 0;
    std::string pattern, kind, value, note;  // kind: test, label, full
};

std::optional<std::vector<Row>> loadMap(const fs::path& file, std::string* err) {
    const auto text = readText(file);
    if (!text) {
        *err = "cannot read the map " + utf8(file);
        return std::nullopt;
    }
    std::vector<Row> rows;
    bool header = false;
    int n = 0;
    for (const auto& raw : splitLines(*text)) {
        ++n;
        const std::string line = trim(raw);
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> cells;
        std::stringstream ss(raw);
        std::string c;
        while (std::getline(ss, c, '\t')) cells.push_back(trim(c));
        if (!header) {
            if (cells != std::vector<std::string>{"pattern", "selector", "note"}) {
                *err = utf8(file) + ":" + std::to_string(n) + ": header must be `pattern<TAB>selector<TAB>note`";
                return std::nullopt;
            }
            header = true;
            continue;
        }
        if (cells.size() != 3 || cells[0].empty() || cells[2].empty()) {
            *err = utf8(file) + ":" + std::to_string(n) + ": a row needs a pattern, a selector and a note (3 cells)";
            return std::nullopt;
        }
        Row r{n, cells[0], "", "", cells[2]};
        const std::string& sel = cells[1];
        if (sel == "full") {
            r.kind = "full";
        } else if (sel.rfind("test:", 0) == 0 || sel.rfind("label:", 0) == 0) {
            r.kind = sel.substr(0, sel.find(':'));
            r.value = sel.substr(sel.find(':') + 1);
            try {
                std::regex check(r.value);
            } catch (const std::regex_error&) {
                *err = utf8(file) + ":" + std::to_string(n) + ": invalid regular expression '" + r.value + "'";
                return std::nullopt;
            }
            if (r.value.empty()) {
                *err = utf8(file) + ":" + std::to_string(n) + ": empty selector pattern";
                return std::nullopt;
            }
        } else {
            *err = utf8(file) + ":" + std::to_string(n) + ": unknown selector '" + sel + "' (test:, label: or full)";
            return std::nullopt;
        }
        rows.push_back(r);
    }
    if (!header) {
        *err = utf8(file) + ": no header";
        return std::nullopt;
    }
    return rows;
}

struct TestInfo {
    std::string name;
    std::vector<std::string> labels;
    std::vector<std::string> inputs;  // normalised source-relative declared inputs
};

// Source-relative declared input of one value, if it names a path strictly below the source root and outside the
// build root.
void declared(const std::string& value, const std::string& src, const std::string& bld, std::set<std::string>& out) {
    std::vector<std::string> candidates{value};
    const auto eq = value.find('=');
    if (eq != std::string::npos) candidates.push_back(value.substr(eq + 1));
    for (const auto& c : candidates) {
        std::stringstream ss(c);
        std::string part;
        while (std::getline(ss, part, ';')) {
            const std::string p = norm(trim(part));
            if (p.size() <= src.size() + 1 || p.compare(0, src.size(), src) != 0 || p[src.size()] != '/') continue;
            if (!bld.empty() && (p == bld || (p.size() > bld.size() && p.compare(0, bld.size(), bld) == 0 &&
                                              p[bld.size()] == '/')))
                continue;
            out.insert(p.substr(src.size() + 1));
        }
    }
}

std::vector<TestInfo> listTests(const mg::Json& listing, const std::string& src, const std::string& bld) {
    std::vector<TestInfo> out;
    for (const auto& t : listing["tests"].asArray()) {
        TestInfo ti{t["name"].asString(), {}, {}};
        std::set<std::string> in;
        if (t["command"].isArray())
            for (const auto& a : t["command"].asArray()) declared(a.asString(), src, bld, in);
        if (t["properties"].isArray()) {
            for (const auto& p : t["properties"].asArray()) {
                const std::string pn = p["name"].asString();
                const auto& v = p["value"];
                if (pn == "LABELS" && v.isArray())
                    for (const auto& l : v.asArray()) ti.labels.push_back(l.asString());
                if (pn == "ENVIRONMENT" && v.isArray())
                    for (const auto& e : v.asArray()) declared(e.asString(), src, bld, in);
                if (pn == "WORKING_DIRECTORY" && v.isString()) declared(v.asString(), src, bld, in);
            }
        }
        ti.inputs.assign(in.begin(), in.end());
        out.push_back(ti);
    }
    return out;
}

bool hasLabel(const TestInfo& t, std::string_view l) {
    return std::find(t.labels.begin(), t.labels.end(), l) != t.labels.end();
}

std::vector<std::string> rowTests(const Row& r, const std::vector<TestInfo>& tests) {
    std::vector<std::string> out;
    const std::regex re(r.value);
    for (const auto& t : tests) {
        if (r.kind == "test" && std::regex_search(t.name, re)) out.push_back(t.name);
        if (r.kind == "label" && std::any_of(t.labels.begin(), t.labels.end(),
                                             [&](const std::string& l) { return std::regex_search(l, re); }))
            out.push_back(t.name);
    }
    return out;
}

std::optional<mg::Json> readListing(const Context& ctx, std::string* err) {
    const std::string arg = optionValue(ctx, "--listing");
    if (arg.empty()) {
        *err = "--listing JSON is required";
        return std::nullopt;
    }
    return readCtestListing(fs::absolute(pathFromUtf8(arg)), err);
}

int checkMap(const Context& ctx) {
    std::string err;
    const auto rows = loadMap(fs::absolute(pathFromUtf8(optionValue(ctx, "--map"))), &err);
    const auto listing = rows ? readListing(ctx, &err) : std::nullopt;
    if (!rows || !listing) {
        std::cout << "test-select: " << err << "\n";
        return kExitError;
    }
    const auto tests = listTests(*listing, "", "");
    int stale = 0;
    for (const auto& r : *rows) {
        if (r.kind == "full" || !rowTests(r, tests).empty()) continue;
        std::cout << "stale map row map:" << r.line << " (" << r.kind << ":" << r.value << ")\n";
        ++stale;
    }
    if (stale) return kExitDefects;
    std::cout << "test-select check-map: OK rows=" << rows->size() << "\n";
    return kExitOk;
}

std::string unescapeXml(std::string s) {
    const std::pair<const char*, const char*> ents[] = {
        {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}, {"&amp;", "&"}};
    for (const auto& [e, r] : ents)
        for (std::size_t i = s.find(e); i != std::string::npos; i = s.find(e, i + 1)) s.replace(i, strlen(e), r);
    return s;
}

std::string attr(const std::string& tag, const std::string& name) {
    const std::string key = " " + name + "=\"";
    const auto i = tag.find(key);
    if (i == std::string::npos) return {};
    const auto j = tag.find('"', i + key.size());
    return j == std::string::npos ? std::string() : unescapeXml(tag.substr(i + key.size(), j - i - key.size()));
}

// Case statuses of one CTest JUnit file: status run and no <failure> = pass, status fail or a <failure> = fail,
// anything else (notrun, disabled, <skipped>) = not-run.
bool readJunit(const fs::path& file, std::map<std::string, std::string>& status, std::string* err) {
    const auto text = readText(file);
    if (!text) {
        *err = "cannot read the results " + utf8(file);
        return false;
    }
    std::size_t pos = 0;
    while ((pos = text->find("<testcase", pos)) != std::string::npos) {
        const auto end = text->find('>', pos);
        if (end == std::string::npos) break;
        const std::string tag = text->substr(pos, end - pos + 1);
        const bool selfClosed = tag.size() > 1 && tag[tag.size() - 2] == '/';
        std::string body;
        if (!selfClosed) {
            const auto close = text->find("</testcase>", end);
            body = text->substr(end + 1, close == std::string::npos ? std::string::npos : close - end - 1);
        }
        const std::string st = attr(tag, "status");
        const bool failure = body.find("<failure") != std::string::npos;
        const bool skipped = body.find("<skipped") != std::string::npos;
        std::string s = "not-run";
        if (st == "fail" || failure) s = "fail";
        else if (st == "run" && !skipped) s = "pass";
        const std::string name = attr(tag, "name");
        // the worst status wins when a case appears in several files
        auto& slot = status[name];
        if (slot.empty() || s == "fail" || (s == "not-run" && slot == "pass")) slot = s;
        pos = end;
    }
    return true;
}

std::vector<std::string> readNames(const fs::path& file) {
    std::vector<std::string> out;
    if (const auto text = readText(file))
        for (const auto& l : splitLines(*text))
            if (!trim(l).empty()) out.push_back(trim(l));
    return out;
}

int verify(const Context& ctx) {
    const std::string sel = optionValue(ctx, "--selection");
    const auto junits = optionValues(ctx, "--junit");
    if (sel.empty() || junits.empty()) {
        std::cout << "test-select: --verify needs --selection DIR and at least one --junit FILE\n";
        return kExitError;
    }
    const fs::path runFile = fs::absolute(pathFromUtf8(sel)) / "run.txt";
    if (!fs::exists(runFile)) {
        std::cout << "test-select: no run.txt in " << sel << "\n";
        return kExitError;
    }
    const auto expected = readNames(runFile);
    std::map<std::string, std::string> status;
    std::string err;
    for (const auto& j : junits)
        if (!readJunit(fs::absolute(pathFromUtf8(j)), status, &err)) {
            std::cout << "test-select: " << err << "\n";
            return kExitError;
        }
    int passed = 0, failed = 0, notRun = 0;
    const std::set<std::string> exp(expected.begin(), expected.end());
    for (const auto& n : expected) {
        const auto it = status.find(n);
        const std::string s = it == status.end() ? "not-run" : it->second;
        (s == "pass" ? passed : s == "fail" ? failed : notRun)++;
        std::cout << "case " << n << " " << s << (it == status.end() ? " (absent from the results)" : "") << "\n";
    }
    for (const auto& [n, s] : status)
        if (!exp.count(n)) std::cout << "extra " << n << " " << s << "\n";
    const std::string agg = failed ? "fail" : notRun ? "incomplete" : "pass";
    std::cout << "test-select verify: " << agg << " selected=" << expected.size() << " passed=" << passed
              << " failed=" << failed << " not_run=" << notRun << "\n";
    return agg == "pass" ? kExitOk : kExitDefects;
}

int selectRun(const Context& ctx) {
    for (const char* o : {"--map", "--listing", "--changes", "--out", "--source-root"})
        if (optionValue(ctx, o).empty()) {
            std::cout << "test-select: " << o << " is required\n";
            return kExitError;
        }
    std::string err;
    const auto rows = loadMap(fs::absolute(pathFromUtf8(optionValue(ctx, "--map"))), &err);
    if (!rows) {
        std::cout << "test-select: " << err << "\n";
        return kExitError;
    }
    const auto listing = readListing(ctx, &err);
    if (!listing) {
        std::cout << "test-select: " << err << "\n";
        return kExitError;
    }
    const fs::path changesFile = fs::absolute(pathFromUtf8(optionValue(ctx, "--changes")));
    const auto changesText = readText(changesFile);
    if (!changesText) {
        std::cout << "test-select: cannot read the changes " << utf8(changesFile) << "\n";
        return kExitError;
    }
    std::size_t maxChanges = 200;
    if (const std::string m = optionValue(ctx, "--max-changes"); !m.empty()) maxChanges = std::stoul(m);
    const std::string src = norm(utf8(fs::absolute(pathFromUtf8(optionValue(ctx, "--source-root")))));
    const std::string bldArg = optionValue(ctx, "--build-root");
    const std::string bld = bldArg.empty() ? std::string() : norm(utf8(fs::absolute(pathFromUtf8(bldArg))));
    const auto tests = listTests(*listing, src, bld);

    static const std::set<std::string> kinds = {"A", "M", "D", "R-old", "R-new", "U"};
    std::vector<std::pair<std::string, std::string>> changes;
    std::set<std::string> seen;
    int ln = 0;
    for (const auto& l : splitLines(*changesText)) {
        ++ln;
        if (trim(l).empty()) continue;
        const auto tab = l.find('\t');
        const std::string kind = tab == std::string::npos ? std::string() : l.substr(0, tab);
        if (!kinds.count(kind)) {
            std::cout << "test-select: " << utf8(changesFile) << ":" << ln << ": expected `<A|M|D|R-old|R-new|U>\\t<path>`\n";
            return kExitError;
        }
        std::string p = l.substr(tab + 1);
        std::replace(p.begin(), p.end(), '\\', '/');
        if (seen.insert(kind + "\t" + norm(p)).second) changes.emplace_back(kind, p);
    }

    std::vector<std::string> record{"test-select v1"};
    std::vector<std::string> reasons;
    std::map<std::string, std::set<std::string>> selected;  // test -> reasons
    std::map<int, std::vector<std::string>> rowCache;
    for (const auto& [kind, path] : changes) {
        const std::string np = norm(path);
        int rowHits = 0, inputHits = 0;
        bool full = false;
        for (const auto& r : *rows) {
            if (!glob(r.pattern, np)) continue;
            ++rowHits;
            if (r.kind == "full") {
                reasons.push_back("mapped full " + path + " (map:" + std::to_string(r.line) + ")");
                full = true;
                continue;
            }
            auto it = rowCache.find(r.line);
            if (it == rowCache.end()) it = rowCache.emplace(r.line, rowTests(r, tests)).first;
            if (it->second.empty())
                reasons.push_back("stale map row map:" + std::to_string(r.line) + " (" + r.kind + ":" + r.value + ")");
            for (const auto& t : it->second) selected[t].insert("map:" + std::to_string(r.line));
        }
        for (const auto& t : tests)
            for (const auto& in : t.inputs)
                if (np == in || (np.size() > in.size() && np.compare(0, in.size(), in) == 0 && np[in.size()] == '/')) {
                    selected[t.name].insert("input:" + in);
                    ++inputHits;
                    break;
                }
        if (!rowHits && !inputHits) reasons.push_back("unknown path " + path);
        record.push_back("change " + kind + " " + path + " rows=" + std::to_string(rowHits) +
                         " inputs=" + std::to_string(inputHits) + (full ? " full" : ""));
    }
    if (changes.size() > maxChanges)
        reasons.push_back("too many changes " + std::to_string(changes.size()) + " > " + std::to_string(maxChanges));
    const bool smoke = !hasFlag(ctx, "--no-smoke");
    const std::string verdict = changes.empty() ? "no-changes" : reasons.empty() ? "selected" : "full-gate";

    std::set<std::string> run;
    std::string runMode;
    if (verdict == "full-gate") {
        const bool tiers = std::any_of(tests.begin(), tests.end(), [](const TestInfo& t) { return hasLabel(t, "tier_gate"); });
        runMode = tiers ? "gate-label" : "all";
        for (const auto& t : tests)
            if (!tiers || hasLabel(t, "tier_gate")) run.insert(t.name);
    } else {
        runMode = "names";
        for (const auto& [t, why] : selected) run.insert(t);
        if (smoke)
            for (const auto& t : tests)
                if (hasLabel(t, "tier_fast")) run.insert(t.name);
    }
    record.insert(record.begin() + 1, "verdict " + verdict);
    record.insert(record.begin() + 2, std::string("run ") + runMode + " smoke=" + (smoke ? "on" : "off"));
    for (const auto& r : reasons) record.push_back("reason " + r);
    if (verdict != "full-gate")
        for (const auto& [t, why] : selected)
            for (const auto& w : why) record.push_back("select " + t + " " + w);

    const fs::path out = fs::absolute(pathFromUtf8(optionValue(ctx, "--out")));
    std::error_code ec;
    fs::create_directories(out, ec);
    for (const char* f : {"selection.txt", "selected.txt", "run.txt"}) fs::remove(out / f, ec);
    std::string recText, selText, runText;
    for (const auto& l : record) recText += l + "\n";
    if (verdict != "full-gate")
        for (const auto& [t, why] : selected) selText += t + "\n";
    for (const auto& t : run) runText += t + "\n";
    if (!writeText(out / "selection.txt", recText) || !writeText(out / "selected.txt", selText) ||
        !writeText(out / "run.txt", runText)) {
        std::cout << "test-select: cannot write to " << utf8(out) << "\n";
        return kExitError;
    }
    for (const auto& r : reasons) std::cout << "full-gate reason: " << r << "\n";
    std::cout << "test-select: OK verdict=" << verdict << " selected=" << (verdict == "full-gate" ? 0 : selected.size())
              << " run=" << run.size() << " changes=" << changes.size() << "\n";
    return kExitOk;
}

int run(const Context& ctx) {
    if (hasFlag(ctx, "--verify")) return verify(ctx);
    if (hasFlag(ctx, "--check-map")) return checkMap(ctx);
    return selectRun(ctx);
}

// ---- self-test ----

std::string listingJson(const std::string& src) {
    // a.t reads area_a (named folder), b.t names area_b/data.txt, g.smoke is the smoke set, w.t has only its build
    // work folder and the source root itself (neither is a declared input), l.t carries the label area_l.
    auto test = [&](const std::string& name, const std::string& args, const std::string& labels,
                    const std::string& extra = "") {
        return "{\"name\":\"" + name + "\",\"command\":[\"cmake\"" + args +
               "],\"properties\":[{\"name\":\"LABELS\",\"value\":[" + labels + "]}" + extra + "]}";
    };
    return "{\"kind\":\"ctestInfo\",\"version\":{\"major\":1,\"minor\":0},\"tests\":[" +
           test("a.t", ",\"-DDATA=" + src + "/area_a\"", "\"tier_gate\"") + "," +
           test("b.t", ",\"" + src + "/area_b/data.txt\"", "\"tier_gate\"",
                ",{\"name\":\"ENVIRONMENT\",\"value\":[\"X=" + src + "/env_dir;" + src + "/env2\"]}") +
           "," + test("g.smoke", "", "\"tier_gate\",\"tier_fast\"") + "," +
           test("w.t", ",\"" + src + "/build/w\",\"" + src + "\"", "\"tier_gate\"",
                ",{\"name\":\"WORKING_DIRECTORY\",\"value\":\"" + src + "/wd_dir\"}") +
           "," + test("l.t", "", "\"tier_gate\",\"area_l\"") + "]}";
}

void selfTest(Cases& c, const Context&) {
    c.expect("glob-star", glob("a/*.txt", "A/x.TXT") && !glob("a/*.txt", "a/b/x.txt"));
    c.expect("glob-dstar", glob("a/**", "a/b/c.txt") && glob("a/**", "a") && glob("**/x.h", "x.h") &&
                               glob("**/x.h", "p/q/x.h") && !glob("a/**", "ab/c"));
    c.expect("glob-qmark", glob("f?.txt", "f1.txt") && !glob("f?.txt", "f/.txt"));

    TempTree t("test_select");
    const std::string src = utf8(t.root() / "src");
    std::string listing = listingJson(src);
    std::replace(listing.begin(), listing.end(), '\\', '/');
    t.write("listing.json", listing);
    t.write("map.tsv",
            "pattern\tselector\tnote\n"
            "# comment\n"
            "area_a/**\ttest:^a\\.t$\tarea A\n"
            "area_c/**\ttest:^a\\.t$\tC also covered by a.t\n"
            "area_c/**\tlabel:^area_l$\tand by the area_l label\n"
            "shared/**\tfull\tshared code\n"
            "old/**\ttest:^gone\\.t$\tstale row\n");
    auto ctxFor = [&](const std::string& changes, std::vector<std::string> extra = {}) {
        t.write("changes.txt", changes);
        Context k{t.root(), std::nullopt, {}};
        k.args = {"--map", utf8(t.root() / "map.tsv"), "--listing", utf8(t.root() / "listing.json"), "--changes",
                  utf8(t.root() / "changes.txt"), "--out", utf8(t.root() / "out"), "--source-root", src,
                  "--build-root", src + "/build"};
        k.args.insert(k.args.end(), extra.begin(), extra.end());
        return k;
    };
    auto rd = [&](const char* f) { return readText(t.root() / "out" / f).value_or(""); };

    auto o = runCaptured(run, ctxFor("M\tarea_a/data.txt\n"));
    c.expect("leaf-selected", o.exit == kExitOk && o.contains("verdict=selected") &&
                                  rd("selected.txt") == "a.t\n" && rd("run.txt") == "a.t\ng.smoke\n",
             rd("selection.txt"));
    c.expect("leaf-record", rd("selection.txt").find("select a.t map:3") != std::string::npos &&
                                rd("selection.txt").find("select a.t input:area_a") != std::string::npos);
    o = runCaptured(run, ctxFor("M\tAREA_B\\Data.txt\n"));
    c.expect("declared-input-case", o.contains("verdict=selected") && rd("selected.txt") == "b.t\n", rd("selection.txt"));
    o = runCaptured(run, ctxFor("A\tenv2/new.txt\n"));
    c.expect("env-input", o.contains("verdict=selected") && rd("selected.txt") == "b.t\n");
    o = runCaptured(run, ctxFor("A\twd_dir/f.txt\n"));
    c.expect("workdir-input", o.contains("verdict=selected") && rd("selected.txt") == "w.t\n");
    o = runCaptured(run, ctxFor("M\tarea_c/x.txt\n"));
    c.expect("row-union-label", o.contains("verdict=selected") && rd("selected.txt") == "a.t\nl.t\n");
    o = runCaptured(run, ctxFor("M\tbuild/w/x.txt\n"));
    c.expect("build-root-ignored", o.contains("verdict=full-gate") && o.contains("unknown path build/w/x.txt"));
    o = runCaptured(run, ctxFor("M\tother.txt\n"));
    c.expect("source-root-not-input", o.contains("verdict=full-gate") && o.contains("unknown path other.txt"));
    c.expect("full-gate-run-set", rd("run.txt") == "a.t\nb.t\ng.smoke\nl.t\nw.t\n" && rd("selected.txt").empty());
    o = runCaptured(run, ctxFor("M\tshared/h.h\nM\tarea_a/data.txt\n"));
    c.expect("mapped-full-wins", o.contains("verdict=full-gate") && o.contains("mapped full shared/h.h (map:6)"));
    o = runCaptured(run, ctxFor("D\told/x.txt\n"));
    c.expect("stale-row", o.contains("verdict=full-gate") && o.contains("stale map row map:7"));
    o = runCaptured(run, ctxFor("D\tarea_a/gone.txt\n"));
    c.expect("delete-mapped", o.contains("verdict=selected") && rd("selected.txt") == "a.t\n");
    o = runCaptured(run, ctxFor("R-old\tarea_a/x.txt\nR-new\tarea_b/data.txt\n"));
    c.expect("rename-both", o.contains("verdict=selected") && rd("selected.txt") == "a.t\nb.t\n" &&
                                rd("selection.txt").find("change R-old area_a/x.txt") != std::string::npos);
    o = runCaptured(run, ctxFor("R-old\tarea_a/x.txt\nR-new\tnowhere/x.txt\n"));
    c.expect("rename-to-unmapped", o.contains("verdict=full-gate") && o.contains("unknown path nowhere/x.txt"));
    o = runCaptured(run, ctxFor("M\tarea_a/1\nM\tarea_a/2\nM\tarea_a/3\n", {"--max-changes", "2"}));
    c.expect("too-many", o.contains("verdict=full-gate") && o.contains("too many changes 3 > 2"));
    o = runCaptured(run, ctxFor(""));
    c.expect("no-changes-smoke", o.contains("verdict=no-changes") && rd("run.txt") == "g.smoke\n");
    o = runCaptured(run, ctxFor("", {"--no-smoke"}));
    c.expect("no-changes-no-smoke", o.contains("verdict=no-changes") && rd("run.txt").empty());
    o = runCaptured(run, ctxFor("X\tbad\n"));
    c.expect("bad-change-kind", o.exit == kExitError);
    t.write("out/selection.txt", "verdict selected\nselect stale.t cached\n");
    o = runCaptured(run, ctxFor("M\tarea_a/data.txt\n"));
    c.expect("no-cache", rd("selection.txt").find("stale.t") == std::string::npos);

    t.write("badmap.tsv", "pattern\tselector\tnote\narea/**\tfoo:x\tbad\n");
    Context bad = ctxFor("M\tarea_a/data.txt\n");
    bad.args[1] = utf8(t.root() / "badmap.tsv");
    o = runCaptured(run, bad);
    c.expect("malformed-map", o.exit == kExitError && o.contains("badmap.tsv:2"));
    Context noListing = ctxFor("M\tarea_a/data.txt\n");
    noListing.args[3] = utf8(t.root() / "missing.json");
    c.expect("unreadable-listing", runCaptured(run, noListing).exit == kExitError);

    Context cm{t.root(), std::nullopt,
               {"--check-map", "--map", utf8(t.root() / "map.tsv"), "--listing", utf8(t.root() / "listing.json")}};
    o = runCaptured(run, cm);
    c.expect("check-map-stale", o.exit == kExitDefects && o.contains("stale map row map:7"));

    // verify
    t.write("sel/run.txt", "a.t\nb.t\nc.t\n");
    auto junit = [&](const std::string& cases) {
        t.write("j.xml", "<?xml version=\"1.0\"?>\n<testsuite tests=\"3\">\n" + cases + "</testsuite>\n");
        return Context{t.root(), std::nullopt,
                       {"--verify", "--selection", utf8(t.root() / "sel"), "--junit", utf8(t.root() / "j.xml")}};
    };
    const std::string pa = "<testcase name=\"a.t\" status=\"run\"><properties/></testcase>\n";
    const std::string pb = "<testcase name=\"b.t\" status=\"run\"></testcase>\n";
    const std::string pc = "<testcase name=\"c.t\" status=\"run\"></testcase>\n";
    o = runCaptured(run, junit(pa + pb + pc));
    c.expect("verify-pass", o.exit == kExitOk && o.contains("test-select verify: pass selected=3 passed=3"));
    o = runCaptured(run, junit(pa + "<testcase name=\"b.t\" status=\"fail\"><failure message=\"Failed\"/></testcase>\n" + pc));
    c.expect("verify-fail", o.exit == kExitDefects && o.contains("case b.t fail") && o.contains("verify: fail"));
    o = runCaptured(run, junit(pa + pb + "<testcase name=\"c.t\" status=\"notrun\"><skipped message=\"x\"/></testcase>\n"));
    c.expect("verify-skip", o.exit == kExitDefects && o.contains("case c.t not-run") && o.contains("verify: incomplete"));
    o = runCaptured(run, junit(pa + pb));
    c.expect("verify-absent", o.exit == kExitDefects && o.contains("case c.t not-run (absent from the results)") &&
                                  o.contains("verify: incomplete"));
    o = runCaptured(run, junit(pa + pb + pc + "<testcase name=\"x &amp; y\" status=\"run\"/>\n"));
    c.expect("verify-extra", o.exit == kExitOk && o.contains("extra x & y pass"));
    o = runCaptured(run, junit(pa + pb + "<testcase name=\"c.t\" status=\"disabled\"></testcase>\n"));
    c.expect("verify-disabled", o.contains("case c.t not-run") && o.contains("verify: incomplete"));
}

}  // namespace

MG_REPO_CHECK(test_select, "test-select",
              "MG-1036: dependency-aware test selection (path map + declared inputs, full-gate fallback) and verify",
              run, selfTest);

}  // namespace mg::repo_check
