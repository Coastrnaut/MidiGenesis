// mg_repo_check timing-summary and coverage-denominator (MG-1009, Round 8 F06-a, R8F06-AC02/AC03).
//
// timing-summary --manifest FILE... --out DIR
// timing-summary --baseline FILE... --candidate FILE... --out DIR
//   Reads MG-1008 timing sample manifests (schema mg.timing_sample/1) only. Groups the included samples by host id,
//   preset, configuration, jobs, kind and step and writes count, median, minimum, maximum and every raw value in input
//   order (summary.tsv). A sample of a not-comparable manifest, a stale sample and a failed sample (exit code non-zero
//   or null, or no time) are excluded with the reason (excluded.tsv) and never enter a median. Comparing, a baseline
//   and a candidate group of one kind and step are refused (exit 1, compare.tsv) when host id, preset, configuration or
//   jobs differ, or for kinds list and test when the test set differs; a group on one side only is reported. A ratio
//   is flagged `insufficient samples` below 3 clean, 5 warm or 3 other samples. Input errors exit 2. No timing sample
//   is taken here: product samples come after the paid window, in a quiet window.
//
// coverage-denominator --catalog FILE --config C --platform P --junit FILE [--mutations FILE] --out DIR
//   Reads the MG-1007 capability catalog (mg.capability_catalog/1) for one configuration and platform and one CTest
//   JUnit result file. Every catalog test is counted once as passed, failed, skipped or not run (absent from the
//   results), per capability, for critical tests and in total (denominator.tsv). A result the catalog does not list,
//   a duplicated result and a mutation group naming an unknown test are defects (exit 1). Mutation groups
//   (mg.mutation_map/1) are covered when at least one catching test passed. Measured branch coverage and planted-fault
//   runs are F24 work and are only named as deferred.
//
// Outputs are TSV with a schema line, sorted, with no checkout path. Exit codes 0 / 1 defects or refusal / 2 input.
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <tuple>

#include "helpers/xml_lite.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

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
    std::string cur;
    for (char ch : line) {
        if (ch == '\t') {
            out.push_back(cur);
            cur.clear();
        } else if (ch != '\r') {
            cur += ch;
        }
    }
    out.push_back(cur);
    return out;
}

std::string fmt3(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.3f", v);
    return buf;
}

std::string joinRow(const std::vector<std::string>& cells) {
    std::string s;
    for (std::size_t i = 0; i < cells.size(); ++i) s += (i ? "\t" : "") + escapeCell(cells[i]);
    return s + "\n";
}

// ---------------------------------------------------------------------------------------------------------------
// timing-summary

constexpr const char* kSampleSchema = "mg.timing_sample/1";

struct Sample {
    std::string step, kind;
    double seconds = 0.0;
    bool included = false;
    std::string reason;  // exclusion reason when not included
};

struct Manifest {
    std::string file, label, preset, configuration, host;
    std::int64_t jobs = 0;
    bool comparable = false;
    std::vector<std::string> reasons;
    std::string testSet;  // "" (null) or "<count>:<sha256>"
    std::vector<Sample> samples;
};

bool readManifest(const std::string& file, Manifest* m, std::string* err) {
    std::string e;
    const auto j = readJson(pathFromUtf8(file), &e);
    const std::string name = utf8(pathFromUtf8(file).filename());
    if (!j) {
        *err = name + ": " + e;
        return false;
    }
    const mg::Json& d = *j;
    if (!d.isObject() || d["schema"].asString() != kSampleSchema) {
        *err = name + ": schema is not " + std::string(kSampleSchema);
        return false;
    }
    for (const char* k : {"label", "preset", "configuration", "host_id"})
        if (!d[k].isString()) {
            *err = name + ": missing field " + k;
            return false;
        }
    if (!d["jobs"].isInt() || !d["comparable"].isBool() || !d["not_comparable_reasons"].isArray() ||
        !d.contains("test_set") || !d["samples"].isArray()) {
        *err = name + ": missing field (jobs, comparable, not_comparable_reasons, test_set or samples)";
        return false;
    }
    m->file = name;
    m->label = d["label"].asString();
    m->preset = d["preset"].asString();
    m->configuration = d["configuration"].asString();
    m->host = d["host_id"].asString();
    m->jobs = d["jobs"].asInt();
    m->comparable = d["comparable"].asBool();
    for (const auto& r : d["not_comparable_reasons"].asArray()) m->reasons.push_back(r.asString());
    const mg::Json& ts = d["test_set"];
    if (ts.isObject()) {
        if (!ts["count"].isInt() || !ts["sha256"].isString()) {
            *err = name + ": test_set needs count and sha256";
            return false;
        }
        m->testSet = std::to_string(ts["count"].asInt()) + ":" + ts["sha256"].asString();
    } else if (!ts.isNull()) {
        *err = name + ": test_set must be null or an object";
        return false;
    }
    for (const auto& s : d["samples"].asArray()) {
        if (!s.isObject() || !s["step"].isString() || !s["kind"].isString() || !s.contains("seconds") ||
            !s.contains("exit_code") || !s.contains("stale")) {
            *err = name + ": sample needs step, kind, seconds, exit_code and stale";
            return false;
        }
        Sample x;
        x.step = s["step"].asString();
        x.kind = s["kind"].asString();
        const bool hasTime = s["seconds"].isNumber();
        const bool hasExit = s["exit_code"].isInt();
        x.seconds = hasTime ? s["seconds"].asDouble() : 0.0;
        if (!m->comparable) {
            std::string r;
            for (const auto& q : m->reasons) r += (r.empty() ? "" : "; ") + q;
            x.reason = "not comparable: " + (r.empty() ? std::string("no reason given") : r);
        } else if (s["stale"].isBool() && s["stale"].asBool()) {
            x.reason = "stale";
        } else if (!hasExit || !hasTime) {
            x.reason = "failed (exit null)";
        } else if (s["exit_code"].asInt() != 0) {
            x.reason = "failed (exit " + std::to_string(s["exit_code"].asInt()) + ")";
        } else {
            x.included = true;
        }
        m->samples.push_back(x);
    }
    return true;
}

struct GroupKey {
    std::string host, preset, configuration;
    std::int64_t jobs = 0;
    std::string kind, step;
    bool operator<(const GroupKey& o) const {
        return std::tie(host, preset, configuration, jobs, kind, step) <
               std::tie(o.host, o.preset, o.configuration, o.jobs, o.kind, o.step);
    }
};

struct Group {
    std::vector<double> raw;
    std::set<std::string> testSets;
};

double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    const std::size_t n = v.size();
    return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0;
}

using Groups = std::map<GroupKey, Group>;

struct Side {
    std::string name;
    std::vector<Manifest> manifests;
    Groups groups;
    std::size_t included = 0, excluded = 0;
};

void summarise(Side* side, std::string* summaryTsv, std::string* excludedTsv) {
    for (const auto& m : side->manifests)
        for (const auto& s : m.samples) {
            if (!s.included) {
                ++side->excluded;
                *excludedTsv += joinRow({side->name, m.label, s.step, s.reason});
                // a group left empty by exclusions is still reported, with count 0
                side->groups[{m.host, m.preset, m.configuration, m.jobs, s.kind, s.step}];
                continue;
            }
            ++side->included;
            Group& g = side->groups[{m.host, m.preset, m.configuration, m.jobs, s.kind, s.step}];
            g.raw.push_back(s.seconds);
            if (s.kind == "list" || s.kind == "test") g.testSets.insert(m.testSet.empty() ? "null" : m.testSet);
        }
    for (const auto& [k, g] : side->groups) {
        std::string raw, med, lo, hi;
        for (double v : g.raw) raw += (raw.empty() ? "" : ";") + fmt3(v);
        if (!g.raw.empty()) {
            med = fmt3(median(g.raw));
            lo = fmt3(*std::min_element(g.raw.begin(), g.raw.end()));
            hi = fmt3(*std::max_element(g.raw.begin(), g.raw.end()));
        }
        *summaryTsv += joinRow({side->name, k.host, k.preset, k.configuration, std::to_string(k.jobs), k.kind, k.step,
                                std::to_string(g.raw.size()), med, lo, hi, raw});
    }
}

std::size_t minimumFor(const std::string& kind) {
    if (kind == "warm") return 5;
    return 3;  // clean and every other kind
}

int runTimingSummary(const Context& ctx) {
    const auto all = optionValues(ctx, "--manifest");
    const auto base = optionValues(ctx, "--baseline");
    const auto cand = optionValues(ctx, "--candidate");
    const std::string outArg = optionValue(ctx, "--out");
    const bool comparing = !base.empty() || !cand.empty();
    if (outArg.empty() || (comparing && (base.empty() || cand.empty() || !all.empty())) || (!comparing && all.empty())) {
        std::cout << "timing-summary: usage: --manifest FILE... --out DIR, or --baseline FILE... --candidate FILE... "
                     "--out DIR\n";
        return kExitError;
    }
    std::set<std::string> seen;
    auto load = [&](const std::vector<std::string>& files, Side* side) -> bool {
        for (const auto& f : files) {
            std::error_code ec;
            const auto canon = fs::weakly_canonical(pathFromUtf8(f), ec);
            const std::string key = utf8(ec ? pathFromUtf8(f) : canon);
            if (!seen.insert(key).second) {
                std::cout << "timing-summary: duplicate manifest " << utf8(pathFromUtf8(f).filename()) << "\n";
                return false;
            }
            Manifest m;
            std::string err;
            if (!readManifest(f, &m, &err)) {
                std::cout << "timing-summary: " << err << "\n";
                return false;
            }
            side->manifests.push_back(std::move(m));
        }
        return true;
    };
    std::vector<Side> sides;
    if (comparing) {
        sides.push_back({"baseline", {}, {}, 0, 0});
        sides.push_back({"candidate", {}, {}, 0, 0});
        if (!load(base, &sides[0]) || !load(cand, &sides[1])) return kExitError;
    } else {
        sides.push_back({"all", {}, {}, 0, 0});
        if (!load(all, &sides[0])) return kExitError;
    }
    std::string summary = "# schema mg.timing_summary/1\n" +
                          joinRow({"side", "host_id", "preset", "configuration", "jobs", "kind", "step", "count",
                                   "median", "min", "max", "raw"});
    std::string excluded = "# schema mg.timing_excluded/1\n" + joinRow({"side", "label", "step", "reason"});
    std::size_t groups = 0, included = 0, excl = 0;
    for (auto& s : sides) {
        summarise(&s, &summary, &excluded);
        groups += s.groups.size();
        included += s.included;
        excl += s.excluded;
    }

    std::vector<std::string> compareLines;
    std::string compare;
    int refused = 0;
    if (comparing) {
        compare = "# schema mg.timing_compare/1\n" +
                  joinRow({"host_id", "preset", "configuration", "jobs", "kind", "step", "baseline_median",
                           "candidate_median", "ratio", "flag"});
        // Pair groups by (kind, step); the other key fields must agree.
        std::map<std::pair<std::string, std::string>, std::vector<const std::pair<const GroupKey, Group>*>> b, c;
        for (const auto& e : sides[0].groups) b[{e.first.kind, e.first.step}].push_back(&e);
        for (const auto& e : sides[1].groups) c[{e.first.kind, e.first.step}].push_back(&e);
        std::set<std::pair<std::string, std::string>> keys;
        for (const auto& e : b) keys.insert(e.first);
        for (const auto& e : c) keys.insert(e.first);
        for (const auto& ks : keys) {
            const std::string what = ks.first + " " + ks.second;
            if (!b.count(ks) || !c.count(ks)) {
                const std::string side = b.count(ks) ? "only in baseline" : "only in candidate";
                compare += joinRow({"", "", "", "", ks.first, ks.second, "", "", "", side});
                compareLines.push_back("compare " + what + ": " + side);
                continue;
            }
            auto refuse = [&](const std::string& field, const std::string& x, const std::string& y) {
                ++refused;
                compare += joinRow({"refused", field, x, y, ks.first, ks.second, "", "", "", ""});
                compareLines.push_back("refused: " + what + ": " + field + " differs (" + x + " vs " + y + ")");
            };
            // More than one group on a side means mixed settings within that side.
            auto mixed = [&](const std::vector<const std::pair<const GroupKey, Group>*>& v, const std::string& side) {
                const GroupKey& f = v.front()->first;
                for (const auto* e : v) {
                    const GroupKey& k = e->first;
                    if (k.host != f.host) return refuse("host_id", side + " mixed", f.host + "," + k.host), true;
                    if (k.preset != f.preset) return refuse("preset", side + " mixed", f.preset + "," + k.preset), true;
                    if (k.configuration != f.configuration)
                        return refuse("configuration", side + " mixed", f.configuration + "," + k.configuration), true;
                    if (k.jobs != f.jobs)
                        return refuse("jobs", side + " mixed", std::to_string(f.jobs) + "," + std::to_string(k.jobs)),
                               true;
                }
                return false;
            };
            if (mixed(b[ks], "baseline") || mixed(c[ks], "candidate")) continue;
            const GroupKey& x = b[ks].front()->first;
            const GroupKey& y = c[ks].front()->first;
            const Group& gx = b[ks].front()->second;
            const Group& gy = c[ks].front()->second;
            if (x.host != y.host) { refuse("host_id", x.host, y.host); continue; }
            if (x.preset != y.preset) { refuse("preset", x.preset, y.preset); continue; }
            if (x.configuration != y.configuration) { refuse("configuration", x.configuration, y.configuration); continue; }
            if (x.jobs != y.jobs) { refuse("jobs", std::to_string(x.jobs), std::to_string(y.jobs)); continue; }
            if (ks.first == "list" || ks.first == "test") {
                auto setText = [](const std::set<std::string>& s) {
                    std::string t;
                    for (const auto& v : s) t += (t.empty() ? "" : ",") + v;
                    return t.empty() ? std::string("none") : t;
                };
                if (gx.testSets.size() > 1 || gy.testSets.size() > 1 || gx.testSets != gy.testSets) {
                    refuse("test_set", setText(gx.testSets), setText(gy.testSets));
                    continue;
                }
            }
            if (gx.raw.empty() || gy.raw.empty()) {
                compare += joinRow({x.host, x.preset, x.configuration, std::to_string(x.jobs), ks.first, ks.second,
                                    gx.raw.empty() ? "" : fmt3(median(gx.raw)), gy.raw.empty() ? "" : fmt3(median(gy.raw)),
                                    "", "no included samples"});
                compareLines.push_back("compare " + what + ": no included samples");
                continue;
            }
            const double mb = median(gx.raw), mc = median(gy.raw);
            const std::string ratio = mb == 0.0 ? "n/a" : fmt3(mc / mb);
            const std::size_t need = minimumFor(ks.first);
            const std::string flag = (gx.raw.size() < need || gy.raw.size() < need) ? "insufficient samples" : "";
            compare += joinRow({x.host, x.preset, x.configuration, std::to_string(x.jobs), ks.first, ks.second,
                                fmt3(mb), fmt3(mc), ratio, flag});
            compareLines.push_back("compare " + what + ": baseline=" + fmt3(mb) + " candidate=" + fmt3(mc) +
                                   " ratio=" + ratio + (flag.empty() ? "" : " " + flag));
        }
    }

    std::error_code ec;
    const fs::path out = pathFromUtf8(outArg);
    fs::create_directories(out, ec);
    if (!writeText(out / "summary.tsv", summary) || !writeText(out / "excluded.tsv", excluded) ||
        (comparing && !writeText(out / "compare.tsv", compare))) {
        std::cout << "timing-summary: cannot write into the output folder\n";
        return kExitError;
    }
    std::cout << "timing summary: OK groups=" << groups << " included=" << included << " excluded=" << excl << "\n";
    for (const auto& l : compareLines) std::cout << l << "\n";
    if (refused > 0) {
        std::cout << "timing summary: comparison refused for " << refused << " group(s)\n";
        return kExitDefects;
    }
    return kExitOk;
}

// ---------------------------------------------------------------------------------------------------------------
// coverage-denominator

enum Outcome4 { kPassed = 0, kSkipped = 1, kFailed = 2, kNotRun = 3 };
const char* outcomeName(int o) {
    switch (o) {
        case kPassed: return "passed";
        case kSkipped: return "skipped";
        case kFailed: return "failed";
        default: return "not run";
    }
}

struct CatRow {
    std::string name, capability;
    bool critical = false;
};

bool readCatalog(const std::string& file, const std::string& config, const std::string& platform,
                 std::vector<CatRow>* rows, std::string* err) {
    const auto text = readText(pathFromUtf8(file));
    if (!text) {
        *err = "cannot read the catalog";
        return false;
    }
    const auto lines = splitLines(*text);
    if (lines.empty() || trim(lines[0]) != "# schema mg.capability_catalog/1") {
        *err = "catalog: schema line `# schema mg.capability_catalog/1` missing";
        return false;
    }
    if (lines.size() < 2) {
        *err = "catalog: header missing";
        return false;
    }
    const auto head = splitTabs(lines[1]);
    std::map<std::string, std::size_t> col;
    for (std::size_t i = 0; i < head.size(); ++i) col[head[i]] = i;
    for (const char* k : {"name", "config", "platform", "capability", "critical"})
        if (!col.count(k)) {
            *err = std::string("catalog: column ") + k + " missing";
            return false;
        }
    std::set<std::string> names;
    for (std::size_t i = 2; i < lines.size(); ++i) {
        if (trim(lines[i]).empty() || lines[i][0] == '#') continue;
        const auto c = splitTabs(lines[i]);
        auto cell = [&](const char* k) { return col[k] < c.size() ? unescapeCell(c[col[k]]) : std::string(); };
        if (cell("config") != config || cell("platform") != platform) continue;
        CatRow r{cell("name"), cell("capability"), cell("critical") == "yes"};
        if (names.insert(r.name).second) rows->push_back(r);
    }
    if (rows->empty()) {
        *err = "catalog: no rows for " + config + "/" + platform;
        return false;
    }
    return true;
}

int runCoverage(const Context& ctx) {
    const std::string catArg = optionValue(ctx, "--catalog"), config = optionValue(ctx, "--config"),
                      platform = optionValue(ctx, "--platform"), junitArg = optionValue(ctx, "--junit"),
                      mutArg = optionValue(ctx, "--mutations"), outArg = optionValue(ctx, "--out");
    if (catArg.empty() || config.empty() || platform.empty() || junitArg.empty() || outArg.empty()) {
        std::cout << "coverage-denominator: usage: --catalog FILE --config C --platform P --junit FILE "
                     "[--mutations FILE] --out DIR\n";
        return kExitError;
    }
    std::vector<CatRow> rows;
    std::string err;
    if (!readCatalog(catArg, config, platform, &rows, &err)) {
        std::cout << "coverage-denominator: " << err << "\n";
        return kExitError;
    }
    const auto jtext = readText(pathFromUtf8(junitArg));
    if (!jtext) {
        std::cout << "coverage-denominator: cannot read the result file\n";
        return kExitError;
    }
    const auto doc = xml::parse(*jtext, &err);
    if (!doc) {
        std::cout << "coverage-denominator: result file: " << err << "\n";
        return kExitError;
    }
    Reporter rep;
    std::map<std::string, int> result;  // name -> worst outcome
    std::vector<std::string> order;
    xml::iter(*doc, [&](const xml::Node& n) {
        if (n.tag != "testcase") return;
        const std::string name = n.getOr("name");
        const std::string status = n.getOr("status");
        int o = kPassed;
        bool failed = status == "fail", skipped = status == "notrun" || status == "disabled";
        for (const auto& ch : n.children) {
            if (ch.tag == "failure" || ch.tag == "error") failed = true;
            if (ch.tag == "skipped") skipped = true;
        }
        if (failed) o = kFailed;
        else if (skipped) o = kSkipped;
        auto it = result.find(name);
        if (it != result.end()) {
            rep.defect("junit", 1, "duplicate result " + name);
            it->second = std::max(it->second, o);
        } else {
            result[name] = o;
            order.push_back(name);
        }
    });
    std::set<std::string> catalogNames;
    for (const auto& r : rows) catalogNames.insert(r.name);
    std::vector<std::string> unknown;
    for (const auto& n : order)
        if (!catalogNames.count(n)) unknown.push_back(n);
    std::sort(unknown.begin(), unknown.end());
    for (const auto& n : unknown) rep.defect("junit", 1, "uncatalogued test " + n);

    struct Counts {
        int registered = 0, passed = 0, failed = 0, skipped = 0, notRun = 0;
        void add(int o) {
            ++registered;
            if (o == kPassed) ++passed;
            else if (o == kFailed) ++failed;
            else if (o == kSkipped) ++skipped;
            else ++notRun;
        }
    };
    std::map<std::string, Counts> byCap;
    Counts critical, total;
    std::map<std::string, int> outcomeOf;
    std::vector<std::string> notRunNames, criticalBad;
    std::vector<CatRow> sorted = rows;
    std::sort(sorted.begin(), sorted.end(), [](const CatRow& a, const CatRow& b) { return a.name < b.name; });
    std::string tests = "# schema mg.coverage_tests/1\n" + joinRow({"name", "capability", "critical", "outcome"});
    for (const auto& r : sorted) {
        const int o = result.count(r.name) ? result[r.name] : kNotRun;
        outcomeOf[r.name] = o;
        byCap[r.capability].add(o);
        total.add(o);
        if (r.critical) {
            critical.add(o);
            if (o != kPassed) criticalBad.push_back(r.name + " (" + outcomeName(o) + ")");
        }
        if (o == kNotRun) notRunNames.push_back(r.name);
        tests += joinRow({r.name, r.capability, r.critical ? "yes" : "no", outcomeName(o)});
    }
    std::string den = "# schema mg.coverage_denominator/1\n" +
                      joinRow({"scope", "registered", "executed", "passed", "failed", "skipped", "not_run"});
    auto denRow = [&](const std::string& scope, const Counts& c) {
        den += joinRow({scope, std::to_string(c.registered), std::to_string(c.passed + c.failed),
                        std::to_string(c.passed), std::to_string(c.failed), std::to_string(c.skipped),
                        std::to_string(c.notRun)});
    };
    for (const auto& [cap, c] : byCap) denRow(cap, c);
    denRow("CRITICAL", critical);
    denRow("TOTAL", total);

    std::string mutation;
    int covered = 0, notCovered = 0;
    if (!mutArg.empty()) {
        const auto mtext = readText(pathFromUtf8(mutArg));
        if (!mtext) {
            std::cout << "coverage-denominator: cannot read the mutation map\n";
            return kExitError;
        }
        const auto lines = splitLines(*mtext);
        if (lines.size() < 2 || trim(lines[0]) != "# schema mg.mutation_map/1") {
            std::cout << "coverage-denominator: mutation map: schema line `# schema mg.mutation_map/1` or header "
                         "missing\n";
            return kExitError;
        }
        std::map<std::string, std::vector<std::string>> groups;
        for (std::size_t i = 2; i < lines.size(); ++i) {
            if (trim(lines[i]).empty() || lines[i][0] == '#') continue;
            const auto c = splitTabs(lines[i]);
            const std::string g = unescapeCell(c[0]);
            if (groups.count(g)) {
                std::cout << "coverage-denominator: mutation map: repeated group " << g << "\n";
                return kExitError;
            }
            std::vector<std::string> killers;
            std::stringstream ss(c.size() > 1 ? unescapeCell(c[1]) : std::string());
            std::string k;
            while (std::getline(ss, k, ';'))
                if (!trim(k).empty()) killers.push_back(trim(k));
            groups[g] = killers;
        }
        mutation = "# schema mg.coverage_mutation/1\n" + joinRow({"group", "killers", "status", "detail"});
        for (const auto& [g, killers] : groups) {
            bool ok = false;
            std::string detail, ks;
            for (const auto& k : killers) {
                ks += (ks.empty() ? "" : ";") + k;
                if (!outcomeOf.count(k)) {
                    rep.defect("mutations", 1, "unknown mutation killer " + k + " in group " + g);
                    detail += (detail.empty() ? "" : ";") + k + "=unknown";
                    continue;
                }
                ok = ok || outcomeOf[k] == kPassed;
                detail += (detail.empty() ? "" : ";") + k + "=" + outcomeName(outcomeOf[k]);
            }
            (ok ? covered : notCovered)++;
            mutation += joinRow({g, ks, ok ? "covered" : "not covered", detail});
        }
    }

    std::string summary = "# mg_repo_check coverage-denominator (MG-1009, R8F06-AC03) for " + config + "/" + platform +
                          "\n";
    summary += "registered=" + std::to_string(total.registered) + " executed=" +
               std::to_string(total.passed + total.failed) + " passed=" + std::to_string(total.passed) +
               " failed=" + std::to_string(total.failed) + " skipped=" + std::to_string(total.skipped) +
               " not_run=" + std::to_string(total.notRun) + "\n";
    summary += "critical registered=" + std::to_string(critical.registered) + " passed=" +
               std::to_string(critical.passed) + "\n";
    for (const auto& n : criticalBad) summary += "critical not passed " + n + "\n";
    for (const auto& n : notRunNames) summary += "not run " + n + "\n";
    if (!mutArg.empty())
        summary += "mutation groups covered=" + std::to_string(covered) + " not-covered=" +
                   std::to_string(notCovered) + "\n";
    for (const auto& l : rep.lines()) summary += l + "\n";
    summary += "deferred: branch coverage and planted-fault runs (F24)\n";
    summary += "review: rows marked needs_review in the catalog are counted, not signed off (Q-R8-2)\n";

    std::error_code ec;
    const fs::path out = pathFromUtf8(outArg);
    fs::create_directories(out, ec);
    if (!writeText(out / "denominator.tsv", den) || !writeText(out / "tests.tsv", tests) ||
        !writeText(out / "summary.txt", summary) || (!mutArg.empty() && !writeText(out / "mutation.tsv", mutation))) {
        std::cout << "coverage-denominator: cannot write into the output folder\n";
        return kExitError;
    }
    if (rep.count() == 0)
        std::cout << "coverage denominator: OK registered=" << total.registered << " passed=" << total.passed
                  << " failed=" << total.failed << " skipped=" << total.skipped << " not_run=" << total.notRun
                  << " critical=" << critical.registered << "\n";
    else
        std::cout << "coverage denominator: DEFECTS " << rep.count() << "\n";
    std::cout << "deferred: branch coverage and planted-fault runs (F24)\n";
    return rep.finish();
}

// ---------------------------------------------------------------------------------------------------------------
// self-tests

std::string manifestJson(const std::string& label, const std::string& host, const std::string& samples,
                         bool comparable = true, const std::string& reasons = "", const std::string& testSet = "null",
                         int jobs = 8, const std::string& preset = "timing-ninja-release",
                         const std::string& configuration = "Release") {
    return "{\"schema\": \"mg.timing_sample/1\", \"label\": \"" + label + "\", \"preset\": \"" + preset +
           "\", \"configuration\": \"" + configuration + "\", \"jobs\": " + std::to_string(jobs) + ", \"host_id\": \"" + host +
           "\", \"comparable\": " + (comparable ? "true" : "false") + ", \"not_comparable_reasons\": [" + reasons +
           "], \"test_set\": " + testSet + ", \"samples\": [" + samples + "]}";
}

std::string sample(const std::string& step, const std::string& kind, const std::string& secs,
                   const std::string& exit = "0", const std::string& stale = "null") {
    return "{\"step\": \"" + step + "\", \"kind\": \"" + kind + "\", \"seconds\": " + secs + ", \"exit_code\": " +
           exit + ", \"stale\": " + stale + ", \"outputs\": []}";
}

std::string lineWith(const std::string& text, const std::string& prefix) {
    for (const auto& l : splitLines(text))
        if (l.rfind(prefix, 0) == 0) return l;
    return {};
}

void timingSelfTest(Cases& c, const Context&) {
    TempTree t("timing_summary");
    const std::string root = utf8(t.root());
    auto p = [&](const char* rel) { return utf8(t.root() / rel); };
    // host a: clean 3 samples (odd median), warm 4 (even median), a stale and a failed edit, a not-comparable manifest.
    t.write("a1.json", manifestJson("a1", "aaaa", sample("clean-build", "clean", "30") + "," +
                                                      sample("warm-rebuild", "warm", "10") + "," +
                                                      sample("edit", "edit", "2", "0", "true")));
    t.write("a2.json", manifestJson("a2", "aaaa", sample("clean-build", "clean", "20") + "," +
                                                      sample("warm-rebuild", "warm", "12") + "," +
                                                      sample("edit", "edit", "3", "1")));
    t.write("a3.json", manifestJson("a3", "aaaa", sample("clean-build", "clean", "40") + "," +
                                                      sample("warm-rebuild", "warm", "11") + "," +
                                                      sample("warm-rebuild", "warm", "13") + "," +
                                                      sample("ctest-list", "list", "1", "null")));
    t.write("a4.json", manifestJson("a4", "aaaa", sample("clean-build", "clean", "99"), false,
                                    "\"a gate was running\", \"source tree dirty\""));
    const fs::path out = t.root() / "o";
    Context k;
    k.root = t.root();
    k.args = {"--manifest", p("a1.json"), "--manifest", p("a2.json"), "--manifest", p("a3.json"), "--manifest",
              p("a4.json"), "--out", utf8(out)};
    const Outcome r1 = runCaptured(&runTimingSummary, k);
    const std::string sum = readText(out / "summary.tsv").value_or("");
    const std::string exc = readText(out / "excluded.tsv").value_or("");
    c.expect("summary-ok", r1.exit == kExitOk && r1.contains("timing summary: OK groups=4 included=7 excluded=4"),
             sum + exc);
    c.expect("odd-median-range-raw",
             lineWith(sum, "all\taaaa\ttiming-ninja-release\tRelease\t8\tclean\tclean-build\t") ==
                 "all\taaaa\ttiming-ninja-release\tRelease\t8\tclean\tclean-build\t3\t30.000\t20.000\t40.000\t"
                 "30.000;20.000;40.000",
             sum);
    c.expect("even-median", lineWith(sum, "all\taaaa\ttiming-ninja-release\tRelease\t8\twarm\t").find(
                                "\t4\t11.500\t10.000\t13.000\t10.000;12.000;11.000;13.000") != std::string::npos);
    c.expect("clean-and-warm-separate", sum.find("\tclean\twarm") == std::string::npos);
    c.expect("not-comparable-excluded-with-reasons",
             exc.find("all\ta4\tclean-build\tnot comparable: a gate was running; source tree dirty") != std::string::npos);
    c.expect("stale-excluded", exc.find("all\ta1\tedit\tstale") != std::string::npos);
    c.expect("failed-excluded", exc.find("all\ta2\tedit\tfailed (exit 1)") != std::string::npos &&
                                    exc.find("all\ta3\tctest-list\tfailed (exit null)") != std::string::npos);
    c.expect("empty-group-count-zero",
             lineWith(sum, "all\taaaa\ttiming-ninja-release\tRelease\t8\tedit\tedit\t") ==
                 "all\taaaa\ttiming-ninja-release\tRelease\t8\tedit\tedit\t0\t\t\t\t");
    c.expect("no-checkout-path", sum.find(root) == std::string::npos && exc.find(root) == std::string::npos);
    runCaptured(&runTimingSummary, k);
    c.expect("deterministic", readText(out / "summary.tsv").value_or("") == sum &&
                                  readText(out / "excluded.tsv").value_or("") == exc);

    // Comparisons.
    t.write("b1.json", manifestJson("b1", "bbbb", sample("clean-build", "clean", "30")));
    t.write("c1.json", manifestJson("c1", "aaaa", sample("clean-build", "clean", "15") + "," +
                                                      sample("noop-build", "noop", "1")));
    t.write("j4.json", manifestJson("j4", "aaaa", sample("clean-build", "clean", "15"), true, "", "null", 4));
    t.write("p1.json", manifestJson("p1", "aaaa", sample("clean-build", "clean", "15"), true, "", "null", 8,
                                    "timing-vs-release"));
    t.write("d1.json", manifestJson("d1", "aaaa", sample("clean-build", "clean", "15"), true, "", "null", 8,
                                    "timing-ninja-release", "Debug"));
    auto cmp = [&](std::vector<std::string> b, std::vector<std::string> cand) {
        Context q;
        q.root = t.root();
        for (const auto& f : b) q.args.insert(q.args.end(), {"--baseline", p(f.c_str())});
        for (const auto& f : cand) q.args.insert(q.args.end(), {"--candidate", p(f.c_str())});
        q.args.insert(q.args.end(), {"--out", utf8(t.root() / "cmp")});
        return runCaptured(&runTimingSummary, q);
    };
    const Outcome ok = cmp({"a1.json", "a2.json", "a3.json"}, {"c1.json"});
    c.expect("compare-ratio-insufficient",
             ok.exit == kExitOk && ok.contains("compare clean clean-build: baseline=30.000 candidate=15.000 ratio=0.500 "
                                               "insufficient samples"));
    c.expect("one-sided-groups", ok.contains("compare noop noop-build: only in candidate") &&
                                     ok.contains("compare warm warm-rebuild: only in baseline"));
    const Outcome host = cmp({"a1.json"}, {"b1.json"});
    c.expect("refuse-host", host.exit == kExitDefects &&
                                host.contains("refused: clean clean-build: host_id differs (aaaa vs bbbb)") &&
                                !host.contains("ratio="));
    const Outcome jobs = cmp({"a1.json"}, {"j4.json"});
    c.expect("refuse-jobs", jobs.exit == kExitDefects && jobs.contains("jobs differs (8 vs 4)"));
    const Outcome preset = cmp({"a1.json"}, {"p1.json"});
    c.expect("refuse-preset",
             preset.exit == kExitDefects &&
                 preset.contains("refused: clean clean-build: preset differs (timing-ninja-release vs timing-vs-release)") &&
                 !preset.contains("ratio="));
    const Outcome config = cmp({"a1.json"}, {"d1.json"});
    c.expect("refuse-configuration",
             config.exit == kExitDefects &&
                 config.contains("refused: clean clean-build: configuration differs (Release vs Debug)") &&
                 !config.contains("ratio="));
    const Outcome mixedSide = cmp({"a1.json", "b1.json"}, {"c1.json"});
    c.expect("refuse-mixed-side", mixedSide.exit == kExitDefects && mixedSide.contains("host_id differs (baseline mixed"));
    t.write("l1.json", manifestJson("l1", "aaaa", sample("ctest-list", "list", "1"), true, "",
                                    "{\"count\": 10, \"sha256\": \"aa\"}"));
    t.write("l2.json", manifestJson("l2", "aaaa", sample("ctest-list", "list", "1"), true, "",
                                    "{\"count\": 11, \"sha256\": \"bb\"}"));
    const Outcome ts = cmp({"l1.json"}, {"l2.json"});
    c.expect("refuse-test-set", ts.exit == kExitDefects && ts.contains("test_set differs (10:aa vs 11:bb)"));
    t.write("w5.json", manifestJson("w5", "aaaa", sample("warm-rebuild", "warm", "10") + "," +
                                                      sample("warm-rebuild", "warm", "10") + "," +
                                                      sample("warm-rebuild", "warm", "10") + "," +
                                                      sample("warm-rebuild", "warm", "10") + "," +
                                                      sample("warm-rebuild", "warm", "10")));
    t.write("w5c.json", manifestJson("w5c", "aaaa", sample("warm-rebuild", "warm", "5") + "," +
                                                        sample("warm-rebuild", "warm", "5") + "," +
                                                        sample("warm-rebuild", "warm", "5") + "," +
                                                        sample("warm-rebuild", "warm", "5") + "," +
                                                        sample("warm-rebuild", "warm", "5")));
    const Outcome enough = cmp({"w5.json"}, {"w5c.json"});
    c.expect("warm-five-enough", enough.exit == kExitOk &&
                                     enough.contains("compare warm warm-rebuild: baseline=10.000 candidate=5.000 "
                                                     "ratio=0.500") &&
                                     !enough.contains("insufficient"));
    t.write("z0.json", manifestJson("z0", "aaaa", sample("noop-build", "noop", "0")));
    const Outcome zero = cmp({"z0.json"}, {"c1.json"});
    c.expect("zero-baseline-na", zero.contains("compare noop noop-build: baseline=0.000 candidate=1.000 ratio=n/a"));

    // Input errors.
    t.write("bad.json", "{not json");
    t.write("other.json", "{\"schema\": \"mg.other/1\"}");
    t.write("nofield.json", "{\"schema\": \"mg.timing_sample/1\", \"label\": \"x\"}");
    auto single = [&](std::vector<std::string> args) {
        Context q;
        q.root = t.root();
        q.args = args;
        q.args.insert(q.args.end(), {"--out", utf8(t.root() / "e")});
        return runCaptured(&runTimingSummary, q);
    };
    c.expect("invalid-json-exit2", single({"--manifest", p("bad.json")}).exit == kExitError);
    c.expect("wrong-schema-exit2", single({"--manifest", p("other.json")}).contains("schema is not"));
    c.expect("missing-field-exit2", single({"--manifest", p("nofield.json")}).exit == kExitError);
    c.expect("duplicate-manifest-exit2", single({"--manifest", p("a1.json"), "--manifest", p("a1.json")})
                                             .contains("duplicate manifest a1.json"));
    c.expect("usage-exit2", single({"--baseline", p("a1.json")}).exit == kExitError);
}

std::string catalogTsv() {
    return "# schema mg.capability_catalog/1\n"
           "name\tconfig\tplatform\tcapability\torigin\tcritical\tflags\tneeds_review\treason\n"
           "midi.read\tRelease\twindows\tmidi-io\tcore\tyes\t\t\t\n"
           "midi.write\tRelease\twindows\tmidi-io\tcore\t\t\t\t\n"
           "gen.a\tRelease\twindows\tgeneration\tcore\tyes\t\tyes\tcritical\n"
           "gen.b\tRelease\twindows\tgeneration\tcore\t\t\t\t\n"
           "gen.c\tRelease\twindows\tgeneration\tcore\t\t\t\t\n"
           "gen.d\tRelease\twindows\tgeneration\tcore\t\tdisabled\tyes\tflagged\n"
           "debug.only\tDebug\twindows\tgeneration\tcore\t\t\t\t\n";
}

std::string junit(const std::string& cases) {
    return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<testsuite name=\"x\" tests=\"9\">\n" + cases +
           "</testsuite>\n";
}

void coverageSelfTest(Cases& c, const Context&) {
    TempTree t("coverage_denominator");
    const std::string root = utf8(t.root());
    t.write("catalog.tsv", catalogTsv());
    t.write("ok.xml", junit("<testcase name=\"midi.read\" status=\"run\" time=\"1\"/>\n"
                            "<testcase name=\"midi.write\" status=\"fail\"><failure message=\"x\"/></testcase>\n"
                            "<testcase name=\"gen.a\" status=\"run\"/>\n"
                            "<testcase name=\"gen.b\" status=\"notrun\"><skipped message=\"x\"/></testcase>\n"
                            "<testcase name=\"gen.d\" status=\"disabled\"><skipped message=\"d\"/></testcase>\n"));
    t.write("mut.tsv", "# schema mg.mutation_map/1\ngroup\tkillers\tnote\n"
                       "m.read\tmidi.read;midi.write\tplanted\n"
                       "m.gen\tgen.b;gen.c\tplanted\n");
    const fs::path out = t.root() / "o";
    auto runWith = [&](const char* xml, std::vector<std::string> extra) {
        Context k;
        k.root = t.root();
        k.args = {"--catalog", utf8(t.root() / "catalog.tsv"), "--config", "Release", "--platform", "windows",
                  "--junit", utf8(t.root() / xml), "--out", utf8(out)};
        k.args.insert(k.args.end(), extra.begin(), extra.end());
        return runCaptured(&runCoverage, k);
    };
    const Outcome r1 = runWith("ok.xml", {"--mutations", utf8(t.root() / "mut.tsv")});
    const std::string den = readText(out / "denominator.tsv").value_or("");
    const std::string tests = readText(out / "tests.tsv").value_or("");
    const std::string mut = readText(out / "mutation.tsv").value_or("");
    const std::string sum = readText(out / "summary.txt").value_or("");
    c.expect("ok-counts", r1.exit == kExitOk &&
                              r1.contains("coverage denominator: OK registered=6 passed=2 failed=1 skipped=2 not_run=1 "
                                          "critical=2"),
             den + sum);
    c.expect("deferral-line", r1.contains("deferred: branch coverage and planted-fault runs (F24)") &&
                                  sum.find("deferred: branch coverage and planted-fault runs (F24)") != std::string::npos);
    c.expect("per-capability", den.find("generation\t4\t1\t1\t0\t2\t1\n") != std::string::npos &&
                                   den.find("midi-io\t2\t2\t1\t1\t0\t0\n") != std::string::npos, den);
    c.expect("critical-and-total", den.find("CRITICAL\t2\t2\t2\t0\t0\t0\n") != std::string::npos &&
                                       den.find("TOTAL\t6\t3\t2\t1\t2\t1\n") != std::string::npos, den);
    c.expect("state-mapping", tests.find("gen.b\tgeneration\tno\tskipped") != std::string::npos &&
                                  tests.find("gen.d\tgeneration\tno\tskipped") != std::string::npos &&
                                  tests.find("midi.write\tmidi-io\tno\tfailed") != std::string::npos &&
                                  tests.find("gen.c\tgeneration\tno\tnot run") != std::string::npos);
    c.expect("not-run-listed", sum.find("not run gen.c") != std::string::npos);
    c.expect("other-config-ignored", tests.find("debug.only") == std::string::npos);
    c.expect("mutation-status", mut.find("m.read\tmidi.read;midi.write\tcovered\tmidi.read=passed;midi.write=failed") !=
                                        std::string::npos &&
                                    mut.find("m.gen\tgen.b;gen.c\tnot covered\tgen.b=skipped;gen.c=not run") !=
                                        std::string::npos,
             mut);
    c.expect("no-checkout-path", den.find(root) == std::string::npos && sum.find(root) == std::string::npos &&
                                     tests.find(root) == std::string::npos);
    runWith("ok.xml", {"--mutations", utf8(t.root() / "mut.tsv")});
    c.expect("deterministic", readText(out / "denominator.tsv").value_or("") == den &&
                                  readText(out / "tests.tsv").value_or("") == tests);

    t.write("crit.xml", junit("<testcase name=\"midi.read\" status=\"fail\"><failure/></testcase>\n"));
    const Outcome cr = runWith("crit.xml", {});
    const std::string csum = readText(out / "summary.txt").value_or("");
    c.expect("critical-not-passed-listed", cr.exit == kExitOk &&
                                               csum.find("critical not passed midi.read (failed)") != std::string::npos &&
                                               csum.find("critical not passed gen.a (not run)") != std::string::npos);
    t.write("extra.xml", junit("<testcase name=\"midi.read\" status=\"run\"/>\n<testcase name=\"ghost\" status=\"run\"/>\n"));
    const Outcome ex = runWith("extra.xml", {});
    c.expect("uncatalogued-defect", ex.exit == kExitDefects && ex.contains("uncatalogued test ghost"));
    t.write("dup.xml", junit("<testcase name=\"midi.read\" status=\"run\"/>\n"
                             "<testcase name=\"midi.read\" status=\"fail\"><failure/></testcase>\n"));
    const Outcome dup = runWith("dup.xml", {});
    c.expect("duplicate-worst-outcome", dup.exit == kExitDefects && dup.contains("duplicate result midi.read") &&
                                            readText(out / "tests.tsv").value_or("").find("midi.read\tmidi-io\tyes\tfailed") !=
                                                std::string::npos);
    t.write("empty.xml", junit(""));
    c.expect("empty-results-all-not-run",
             runWith("empty.xml", {}).contains("coverage denominator: OK registered=6 passed=0 failed=0 skipped=0 "
                                               "not_run=6"));
    t.write("badmut.tsv", "# schema mg.mutation_map/1\ngroup\tkillers\tnote\nm.x\tnope\t\n");
    c.expect("unknown-killer-defect",
             runWith("ok.xml", {"--mutations", utf8(t.root() / "badmut.tsv")}).contains("unknown mutation killer nope in group m.x"));
    t.write("repmut.tsv", "# schema mg.mutation_map/1\ngroup\tkillers\tnote\nm.x\tgen.a\t\nm.x\tgen.b\t\n");
    c.expect("repeated-group-exit2", runWith("ok.xml", {"--mutations", utf8(t.root() / "repmut.tsv")}).exit == kExitError);
    Context k;
    k.root = t.root();
    k.args = {"--catalog", utf8(t.root() / "catalog.tsv"), "--config", "Release", "--platform", "linux", "--junit",
              utf8(t.root() / "ok.xml"), "--out", utf8(out)};
    c.expect("no-rows-exit2", runCaptured(&runCoverage, k).contains("no rows for Release/linux"));
    t.write("bad.xml", "<testsuite><testcase name=\"a\"></testsuite>");
    c.expect("bad-xml-exit2", runWith("bad.xml", {}).exit == kExitError);
    t.write("nocat.tsv", "name\tconfig\n");
    k.args = {"--catalog", utf8(t.root() / "nocat.tsv"), "--config", "Release", "--platform", "windows", "--junit",
              utf8(t.root() / "ok.xml"), "--out", utf8(out)};
    c.expect("catalog-schema-exit2", runCaptured(&runCoverage, k).exit == kExitError);
}

}  // namespace

MG_REPO_CHECK(timing_summary, "timing-summary",
              "MG-1009: timing summary of MG-1008 sample manifests (groups, medians, exclusions, refused comparisons)",
              runTimingSummary, timingSelfTest);
MG_REPO_CHECK(coverage_denominator, "coverage-denominator",
              "MG-1009: coverage denominator from the capability catalog and a CTest JUnit result (mutation groups; "
              "branch coverage and planted faults deferred to F24)",
              runCoverage, coverageSelfTest);
}  // namespace mg::repo_check
