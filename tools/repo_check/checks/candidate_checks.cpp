// candidate-checks (CTest governance.r8_candidate_checks_selftest, governance.r8_candidate_checks_data and
// governance.r8_disposable_candidate, MG-1052, Round 8 R8F42-AC02, AC04, AC06): status of the candidate-run evidence
// for the MG-1051 typed release checklist.
//   mg_repo_check candidate-checks trace --trace FILE [--out FILE]
//   mg_repo_check candidate-checks mutation --coverage FILE [--critical FILE] [--out FILE]
//   mg_repo_check candidate-checks performance --summary FILE [--targets FILE] [--baseline-tests JSON
//                 --candidate-tests JSON] [--retired FILE] [--out FILE]
//   mg_repo_check candidate-checks --validate-data [--critical FILE] [--targets FILE] [--retired FILE]
// trace (AC02) reads the trace written by cmake/disposable_candidate.cmake: blocker when docs/ was not removed, Python
// was not hidden or a step failed; not_run when a step did not run; else technical_pass (skipped tests are counted and
// listed only). mutation (AC04) reads MG-1009's coverage-mutation.tsv: every tracked critical group must be present
// and covered, else blocker; an empty list is not_run. performance (AC06) reads MG-1009's timing summary.tsv against
// the tracked targets (met, miss listed with median and target, unmeasured not_run; misses never change the status)
// and the baseline and candidate CTest listings: a baseline test absent from the candidate and not retired with a
// reason is a lost check (blocker). Defaults for the data files: tools/release/*.tsv under --root. The last line is
// always `candidate-checks <mode>: status=<status> ...`; --out is rewritten each run. Exit 0 when a status was
// derived, 2 on input errors. Reads files only; starts no process.
#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

bool hasFlag(const Context& ctx, std::string_view f) {
    return std::find(ctx.args.begin(), ctx.args.end(), f) != ctx.args.end();
}

std::vector<std::string> cells(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : line) {
        if (ch == '\t') {
            out.push_back(trim(cur));
            cur.clear();
        } else {
            cur += ch;
        }
    }
    out.push_back(trim(cur));
    return out;
}

// A tracked TSV: schema line, header line, rows (blank and '#' lines skipped). Rows keep their 1-based line.
struct Table {
    std::vector<std::pair<int, std::vector<std::string>>> rows;
};
std::optional<Table> readTable(const fs::path& file, const std::string& schema, const std::string& header,
                               std::string* err) {
    const auto text = readText(file);
    if (!text) {
        *err = utf8(file) + ": cannot read";
        return std::nullopt;
    }
    const auto lines = splitLines(*text);
    if (lines.size() < 2 || trim(lines[0]) != "# schema " + schema || trim(lines[1]) != header) {
        *err = utf8(file) + ":1: expected `# schema " + schema + "` and the header line";
        return std::nullopt;
    }
    Table t;
    for (std::size_t i = 2; i < lines.size(); ++i) {
        const std::string l = trim(lines[i]);
        if (l.empty() || l[0] == '#') continue;
        t.rows.push_back({static_cast<int>(i + 1), cells(lines[i])});
    }
    return t;
}

fs::path dataPath(const Context& ctx, std::string_view opt, const char* file) {
    const auto v = optionValue(ctx, opt);
    return v.empty() ? ctx.root / "tools" / "release" / file : pathFromUtf8(v);
}

std::optional<std::vector<std::string>> loadCritical(const fs::path& f, std::string* err) {
    auto t = readTable(f, "mg.critical_mutation_groups/1", "group\tnote", err);
    if (!t) return std::nullopt;
    std::vector<std::string> groups;
    for (const auto& [line, c] : t->rows) {
        if (c[0].empty() || std::find(groups.begin(), groups.end(), c[0]) != groups.end()) {
            *err = utf8(f) + ":" + std::to_string(line) + ": empty or repeated group";
            return std::nullopt;
        }
        groups.push_back(c[0]);
    }
    return groups;
}

struct Target {
    std::string kind, step;
    double seconds = 0;
};
std::optional<std::vector<Target>> loadTargets(const fs::path& f, std::string* err) {
    auto t = readTable(f, "mg.performance_targets/1", "kind\tstep\ttarget_seconds\tnote", err);
    if (!t) return std::nullopt;
    std::vector<Target> out;
    std::set<std::string> seen;
    for (const auto& [line, c] : t->rows) {
        const std::string where = utf8(f) + ":" + std::to_string(line) + ": ";
        if (c.size() < 3 || c[0].empty() || c[1].empty()) {
            *err = where + "kind, step and target_seconds are required";
            return std::nullopt;
        }
        double v = 0;
        try {
            std::size_t used = 0;
            v = std::stod(c[2], &used);
            if (used != c[2].size()) v = -1;
        } catch (...) {
            v = -1;
        }
        if (!(v > 0)) {
            *err = where + "target_seconds must be a positive number";
            return std::nullopt;
        }
        if (!seen.insert(c[0] + "/" + c[1]).second) {
            *err = where + "repeated target " + c[0] + "/" + c[1];
            return std::nullopt;
        }
        out.push_back({c[0], c[1], v});
    }
    return out;
}

std::optional<std::map<std::string, std::string>> loadRetired(const fs::path& f, std::string* err) {
    auto t = readTable(f, "mg.retired_tests/1", "name\treason", err);
    if (!t) return std::nullopt;
    std::map<std::string, std::string> out;
    for (const auto& [line, c] : t->rows) {
        if (c.size() < 2 || c[0].empty() || c[1].empty()) {
            *err = utf8(f) + ":" + std::to_string(line) + ": a retired test needs a name and a reason";
            return std::nullopt;
        }
        out[c[0]] = c[1];
    }
    return out;
}

std::string fmt(double v) {
    std::ostringstream s;
    s << v;
    return s.str();
}

// Prints and writes the findings and the final line.
int finish(const Context& ctx, const std::string& mode, const std::string& status, const std::string& counts,
           const std::vector<std::string>& findings) {
    std::string text;
    for (const auto& f : findings) text += f + "\n";
    text += "candidate-checks " + mode + ": status=" + status + (counts.empty() ? "" : " " + counts) + "\n";
    std::cout << text;
    const auto out = optionValue(ctx, "--out");
    if (!out.empty() && !writeText(pathFromUtf8(out), text)) {
        std::cout << "candidate-checks: cannot write " << out << "\n";
        return kExitError;
    }
    return kExitOk;
}

int inputError(const std::string& msg) {
    std::cout << "candidate-checks: " << msg << "\n";
    return kExitError;
}

int traceMode(const Context& ctx) {
    const auto file = optionValue(ctx, "--trace");
    if (file.empty()) return inputError("trace needs --trace FILE");
    const auto text = readText(pathFromUtf8(file));
    if (!text) return inputError("cannot read " + file);
    const auto lines = splitLines(*text);
    if (lines.empty() || trim(lines[0]) != "# schema mg.candidate_trace/1")
        return inputError(file + ":1: expected `# schema mg.candidate_trace/1`");
    std::vector<std::string> blockers, notRun, info;
    bool docsRemoved = false, pythonHidden = false, sawPython = false;
    std::set<std::string> steps;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        if (trim(lines[i]).empty()) continue;
        const auto c = cells(lines[i]);
        const std::string& k = c[0];
        if (k == "removed" && c.size() >= 3) {
            if (c[1] == "docs") docsRemoved = true;
        } else if (k == "python_hidden" && c.size() >= 2) {
            sawPython = true;
            pythonHidden = c[1] == "yes";
        } else if (k == "limit" && c.size() >= 2) {
            info.push_back("limit " + c[1]);
        } else if (k == "selection" && c.size() >= 2) {
            info.push_back("selection " + c[1]);
        } else if (k == "step" && c.size() >= 3) {
            steps.insert(c[1]);
            if (c[2] == "not_run") notRun.push_back("not_run step " + c[1] + " did not run");
            else if (c[2] != "0") blockers.push_back("blocker step " + c[1] + " exit " + c[2]);
        } else if (k == "tests" && c.size() >= 4) {
            info.push_back("tests passed=" + c[1] + " failed=" + c[2] + " not_run=" + c[3]);
            if (c[3] != "0") info.push_back("skipped-tests " + c[3]);
        } else if (k != "candidate" && k != "path_removed" && k != "removed") {
            return inputError(file + ":" + std::to_string(i + 1) + ": unknown trace line " + k);
        }
    }
    if (!docsRemoved) blockers.push_back("blocker docs/ was not removed");
    if (!sawPython || !pythonHidden) blockers.push_back("blocker Python was not hidden");
    for (const char* s : {"configure", "build", "test"})
        if (!steps.count(s)) notRun.push_back(std::string("not_run step ") + s + " missing from the trace");
    const std::string status = !blockers.empty() ? "blocker" : !notRun.empty() ? "not_run" : "technical_pass";
    std::vector<std::string> f = blockers;
    f.insert(f.end(), notRun.begin(), notRun.end());
    f.insert(f.end(), info.begin(), info.end());
    return finish(ctx, "trace", status, "", f);
}

int mutationMode(const Context& ctx) {
    const auto cov = optionValue(ctx, "--coverage");
    if (cov.empty()) return inputError("mutation needs --coverage FILE (MG-1009 coverage-mutation.tsv)");
    std::string err;
    const auto critical = loadCritical(dataPath(ctx, "--critical", "critical_mutations.tsv"), &err);
    if (!critical) return inputError(err);
    const auto t = readTable(pathFromUtf8(cov), "mg.coverage_mutation/1", "group\tkillers\tstatus\tdetail", &err);
    if (!t) return inputError(err);
    std::map<std::string, std::string> status;
    for (const auto& [line, c] : t->rows) status[c[0]] = c.size() > 2 ? c[2] : "";
    std::vector<std::string> f;
    int missing = 0, uncovered = 0;
    for (const auto& g : *critical) {
        auto it = status.find(g);
        if (it == status.end()) {
            ++missing;
            f.push_back("blocker missing group " + g);
        } else if (it->second != "covered") {
            ++uncovered;
            f.push_back("blocker critical regression " + g + " (" + it->second + ")");
        } else {
            f.push_back("covered " + g);
        }
    }
    std::string st = critical->empty() ? "not_run" : (missing + uncovered) ? "blocker" : "technical_pass";
    if (critical->empty()) f.push_back("not_run no critical groups defined");
    return finish(ctx, "mutation", st,
                  "groups=" + std::to_string(critical->size()) + " missing=" + std::to_string(missing) +
                      " uncovered=" + std::to_string(uncovered),
                  f);
}

std::optional<std::set<std::string>> listingNames(const std::string& file, std::string* err) {
    const auto text = readText(pathFromUtf8(file));
    if (!text) {
        *err = "cannot read " + file;
        return std::nullopt;
    }
    auto parsed = Json::parse(*text);
    if (!parsed.ok() || !parsed.value()["tests"].isArray()) {
        *err = file + ": not a CTest --show-only=json-v1 listing";
        return std::nullopt;
    }
    std::set<std::string> names;
    for (const auto& t : parsed.value()["tests"].asArray()) names.insert(t["name"].asString());
    return names;
}

int performanceMode(const Context& ctx) {
    const auto sum = optionValue(ctx, "--summary");
    if (sum.empty()) return inputError("performance needs --summary FILE (MG-1009 summary.tsv)");
    std::string err;
    const auto targets = loadTargets(dataPath(ctx, "--targets", "performance_targets.tsv"), &err);
    if (!targets) return inputError(err);
    const auto text = readText(pathFromUtf8(sum));
    if (!text) return inputError("cannot read " + sum);
    const auto lines = splitLines(*text);
    if (lines.size() < 2 || trim(lines[0]) != "# schema mg.timing_summary/1")
        return inputError(sum + ":1: expected `# schema mg.timing_summary/1`");
    const auto head = cells(lines[1]);
    auto col = [&](const char* n) -> int {
        auto it = std::find(head.begin(), head.end(), n);
        return it == head.end() ? -1 : static_cast<int>(it - head.begin());
    };
    const int cSide = col("side"), cKind = col("kind"), cStep = col("step"), cMed = col("median"),
              cHost = col("host_id"), cPreset = col("preset");
    if (cSide < 0 || cKind < 0 || cStep < 0 || cMed < 0) return inputError(sum + ":2: summary header lacks side/kind/step/median");
    std::vector<std::string> f;
    int met = 0, missed = 0, unmeasured = 0;
    for (const auto& tg : *targets) {
        double worst = -1;
        std::vector<std::string> rows;
        for (std::size_t i = 2; i < lines.size(); ++i) {
            const auto c = cells(lines[i]);
            if (c.size() <= static_cast<std::size_t>(std::max({cSide, cKind, cStep, cMed}))) continue;
            if ((c[cSide] != "all" && c[cSide] != "candidate") || c[cKind] != tg.kind || c[cStep] != tg.step) continue;
            double m = 0;
            try {
                m = std::stod(c[cMed]);
            } catch (...) {
                continue;
            }
            worst = std::max(worst, m);
            rows.push_back((cHost >= 0 ? c[cHost] : "?") + "/" + (cPreset >= 0 ? c[cPreset] : "?") + "=" + fmt(m));
        }
        const std::string name = tg.kind + "/" + tg.step;
        std::string rowsText;
        for (const auto& r : rows) rowsText += (rowsText.empty() ? "" : ";") + r;
        if (worst < 0) {
            ++unmeasured;
            f.push_back("not_run target " + name + " not measured");
        } else if (worst > tg.seconds) {
            ++missed;
            f.push_back("miss " + name + " median=" + fmt(worst) + " target=" + fmt(tg.seconds) + " rows=" + rowsText);
        } else {
            ++met;
            f.push_back("met " + name + " median=" + fmt(worst) + " target=" + fmt(tg.seconds));
        }
    }
    if (targets->empty()) f.push_back("not_run no targets defined");
    int lost = 0;
    bool listed = false;
    const auto base = optionValue(ctx, "--baseline-tests"), cand = optionValue(ctx, "--candidate-tests");
    if (!base.empty() || !cand.empty()) {
        if (base.empty() || cand.empty()) return inputError("--baseline-tests and --candidate-tests go together");
        const auto b = listingNames(base, &err);
        if (!b) return inputError(err);
        const auto c = listingNames(cand, &err);
        if (!c) return inputError(err);
        const auto retired = loadRetired(dataPath(ctx, "--retired", "retired_tests.tsv"), &err);
        if (!retired) return inputError(err);
        listed = true;
        for (const auto& n : *b) {
            if (c->count(n)) continue;
            auto r = retired->find(n);
            if (r != retired->end()) f.push_back("retired " + n + " (" + r->second + ")");
            else {
                ++lost;
                f.push_back("blocker lost check " + n);
            }
        }
    } else {
        f.push_back("not_run lost checks not compared (no test listings)");
    }
    const std::string st =
        lost ? "blocker" : (unmeasured || targets->empty() || !listed) ? "not_run" : "technical_pass";
    return finish(ctx, "performance", st,
                  "targets=" + std::to_string(targets->size()) + " met=" + std::to_string(met) + " missed=" +
                      std::to_string(missed) + " unmeasured=" + std::to_string(unmeasured) + " lost=" +
                      std::to_string(lost),
                  f);
}

int validateData(const Context& ctx) {
    std::string err;
    const auto c = loadCritical(dataPath(ctx, "--critical", "critical_mutations.tsv"), &err);
    if (!c) {
        std::cout << "DEFECT " << err << "\n";
        return kExitDefects;
    }
    const auto t = loadTargets(dataPath(ctx, "--targets", "performance_targets.tsv"), &err);
    if (!t) {
        std::cout << "DEFECT " << err << "\n";
        return kExitDefects;
    }
    const auto r = loadRetired(dataPath(ctx, "--retired", "retired_tests.tsv"), &err);
    if (!r) {
        std::cout << "DEFECT " << err << "\n";
        return kExitDefects;
    }
    std::cout << "candidate-checks data: OK critical=" << c->size() << " targets=" << t->size()
              << " retired=" << r->size() << "\n";
    return kExitOk;
}

int run(const Context& ctx) {
    if (hasFlag(ctx, "--validate-data")) return validateData(ctx);
    if (hasFlag(ctx, "trace")) return traceMode(ctx);
    if (hasFlag(ctx, "mutation")) return mutationMode(ctx);
    if (hasFlag(ctx, "performance")) return performanceMode(ctx);
    return inputError("use trace, mutation, performance or --validate-data (see the MG-1052 contract)");
}

// ---- self-test ----

void selfTest(Cases& c, const Context&) {
    TempTree t("candidate_checks");
    auto p = [&](const char* f) { return utf8(t.root() / f); };
    auto ctx = [&](std::vector<std::string> args) { return Context{t.root(), std::nullopt, std::move(args)}; };

    // data files
    t.write("crit.tsv", "# schema mg.critical_mutation_groups/1\ngroup\tnote\nmidi.off\tn\ngen.swap\tn\n");
    t.write("targets.tsv", "# schema mg.performance_targets/1\nkind\tstep\ttarget_seconds\tnote\nwarm\tbuild\t60\tn\n"
                           "clean\tconfigure\t30\tn\n");
    t.write("retired.tsv", "# schema mg.retired_tests/1\nname\treason\nold.t\tmerged into new.t\n");
    auto o = runCaptured(run, ctx({"--validate-data", "--critical", p("crit.tsv"), "--targets", p("targets.tsv"),
                                   "--retired", p("retired.tsv")}));
    c.expect("data-ok", o.exit == kExitOk && o.contains("candidate-checks data: OK critical=2 targets=2 retired=1"));
    t.write("bad.tsv", "# schema mg.performance_targets/1\nkind\tstep\ttarget_seconds\tnote\nwarm\tbuild\t-1\tn\n");
    o = runCaptured(run, ctx({"--validate-data", "--critical", p("crit.tsv"), "--targets", p("bad.tsv"), "--retired",
                              p("retired.tsv")}));
    c.expect("data-bad-target", o.exit == kExitDefects && o.contains("bad.tsv:3") && o.contains("positive"));
    t.write("bad.tsv", "# schema mg.retired_tests/1\nname\treason\nold.t\t\n");
    o = runCaptured(run, ctx({"--validate-data", "--critical", p("crit.tsv"), "--targets", p("targets.tsv"),
                              "--retired", p("bad.tsv")}));
    c.expect("data-retired-reason", o.exit == kExitDefects && o.contains("needs a name and a reason"));
    t.write("bad.tsv", "# schema mg.critical_mutation_groups/1\ngroup\tnote\na\tn\na\tn\n");
    o = runCaptured(run, ctx({"--validate-data", "--critical", p("bad.tsv")}));
    c.expect("data-repeated-group", o.exit == kExitDefects && o.contains("repeated group"));
    t.write("bad.tsv", "group\tnote\n");
    o = runCaptured(run, ctx({"--validate-data", "--critical", p("bad.tsv")}));
    c.expect("data-schema", o.exit == kExitDefects && o.contains("expected `# schema"));

    // trace
    const std::string good = "# schema mg.candidate_trace/1\ncandidate\tabc\nremoved\tdocs\tpresent\n"
                             "path_removed\tC:/py\npython_hidden\tyes\nlimit\tpy launcher folder kept: C:/Windows\n"
                             "selection\tlabel:tier_gate\nstep\tconfigure\t0\nstep\tbuild\t0\nstep\ttest\t0\n"
                             "tests\t5\t0\t0\n";
    auto trace = [&](const std::string& text) {
        t.write("trace.tsv", text);
        return runCaptured(run, ctx({"trace", "--trace", p("trace.tsv"), "--out", p("trace-out.txt")}));
    };
    o = trace(good);
    c.expect("trace-pass", o.exit == kExitOk && o.contains("candidate-checks trace: status=technical_pass") &&
                               o.contains("limit py launcher folder kept: C:/Windows"));
    c.expect("trace-out", readText(t.root() / "trace-out.txt").value_or("").find("status=technical_pass") !=
                              std::string::npos);
    std::string s = good;
    s.replace(s.find("step\ttest\t0"), 11, "step\ttest\t8");
    o = trace(s);
    c.expect("trace-step-fail", o.contains("status=blocker") && o.contains("blocker step test exit 8"));
    c.expect("trace-out-rewritten", readText(t.root() / "trace-out.txt").value_or("").find("technical_pass") ==
                                        std::string::npos);
    s = good;
    s.replace(s.find("python_hidden\tyes"), 17, "python_hidden\tno");
    c.expect("trace-python", trace(s).contains("blocker Python was not hidden"));
    s = good;
    s.erase(s.find("removed\tdocs\tpresent\n"), 21);
    c.expect("trace-docs", trace(s).contains("blocker docs/ was not removed"));
    s = good;
    s.replace(s.find("step\tbuild\t0"), 12, "step\tbuild\tnot_run");
    o = trace(s);
    c.expect("trace-not-run", o.contains("status=not_run") && o.contains("not_run step build did not run"));
    s = good;
    s.replace(s.find("tests\t5\t0\t0"), 11, "tests\t5\t0\t2");
    o = trace(s);
    c.expect("trace-skipped-listed", o.contains("status=technical_pass") && o.contains("skipped-tests 2"));
    c.expect("trace-bad", trace("nope\n").exit == kExitError);

    // mutation
    auto mutation = [&](const std::string& rows, const char* crit = "crit.tsv") {
        t.write("cov.tsv", "# schema mg.coverage_mutation/1\ngroup\tkillers\tstatus\tdetail\n" + rows);
        return runCaptured(run, ctx({"mutation", "--coverage", p("cov.tsv"), "--critical", p(crit)}));
    };
    o = mutation("midi.off\ta\tcovered\ta=passed\ngen.swap\tb\tcovered\tb=passed\nextra\tc\tnot covered\tc=failed\n");
    c.expect("mutation-pass", o.contains("status=technical_pass groups=2 missing=0 uncovered=0"));
    o = mutation("midi.off\ta\tcovered\ta=passed\n");
    c.expect("mutation-missing", o.contains("status=blocker") && o.contains("blocker missing group gen.swap"));
    o = mutation("midi.off\ta\tcovered\ta=passed\ngen.swap\tb\tnot covered\tb=skipped\n");
    c.expect("mutation-regression", o.contains("status=blocker") && o.contains("critical regression gen.swap"));
    t.write("empty.tsv", "# schema mg.critical_mutation_groups/1\ngroup\tnote\n");
    o = mutation("midi.off\ta\tcovered\ta=passed\n", "empty.tsv");
    c.expect("mutation-empty", o.contains("status=not_run") && o.contains("no critical groups defined"));

    // performance
    t.write("sum.tsv", "# schema mg.timing_summary/1\nside\thost_id\tpreset\tconfiguration\tjobs\tkind\tstep\tcount\t"
                       "median\tmin\tmax\traw\nall\th1\tp\tRelease\t8\twarm\tbuild\t5\t50\t48\t55\t-\n"
                       "all\th1\tp\tRelease\t8\tclean\tconfigure\t3\t40\t39\t41\t-\n");
    auto listing = [&](const char* f, const std::string& names) {
        std::string tests;
        std::stringstream ss(names);
        std::string n;
        while (ss >> n) tests += std::string(tests.empty() ? "" : ",") + "{\"name\":\"" + n + "\"}";
        t.write(f, "{\"kind\":\"ctestInfo\",\"tests\":[" + tests + "]}");
    };
    listing("base.json", "a.t b.t old.t");
    listing("cand.json", "a.t b.t c.t");
    auto perf = [&](std::vector<std::string> extra = {}) {
        std::vector<std::string> a = {"performance", "--summary", p("sum.tsv"), "--targets", p("targets.tsv"),
                                      "--retired", p("retired.tsv"), "--baseline-tests", p("base.json"),
                                      "--candidate-tests", p("cand.json")};
        a.insert(a.end(), extra.begin(), extra.end());
        return runCaptured(run, ctx(a));
    };
    o = perf();
    c.expect("perf-miss-disclosed", o.contains("status=technical_pass") && o.contains("met warm/build median=50") &&
                                        o.contains("miss clean/configure median=40 target=30") &&
                                        o.contains("retired old.t (merged into new.t)"));
    listing("cand.json", "a.t c.t");
    o = perf();
    c.expect("perf-lost", o.contains("status=blocker") && o.contains("blocker lost check b.t") && o.contains("lost=1"));
    listing("cand.json", "a.t b.t");
    t.write("targets2.tsv", "# schema mg.performance_targets/1\nkind\tstep\ttarget_seconds\tnote\nedit\tgenerate\t5\tn\n");
    o = perf({"--targets", p("targets2.tsv")});
    c.expect("perf-unmeasured", o.contains("status=not_run") && o.contains("target edit/generate not measured"));
    t.write("targets3.tsv", "# schema mg.performance_targets/1\nkind\tstep\ttarget_seconds\tnote\n");
    o = perf({"--targets", p("targets3.tsv")});
    c.expect("perf-empty-targets", o.contains("status=not_run") && o.contains("no targets defined"));
    o = runCaptured(run, ctx({"performance", "--summary", p("sum.tsv"), "--targets", p("targets.tsv")}));
    c.expect("perf-no-listings", o.contains("status=not_run") && o.contains("lost checks not compared"));
    o = runCaptured(run, ctx({"performance", "--summary", p("sum.tsv"), "--targets", p("targets.tsv"),
                              "--baseline-tests", p("base.json")}));
    c.expect("perf-half-listing", o.exit == kExitError);
}

}  // namespace

MG_REPO_CHECK(candidate_checks, "candidate-checks",
              "MG-1052: disposable candidate trace, critical mutation groups and performance/lost-check status",
              run, selfTest);

}  // namespace mg::repo_check
