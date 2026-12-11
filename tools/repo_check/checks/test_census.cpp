// test-census (CTest governance.r8_test_census, MG-1005, Round 8 R8F05-AC02/AC05): one row per registered CTest test
// and configuration, taken only from `ctest --show-only=json-v1` listings (no test is run), for the OD-R8-10/15
// every-test audit.
//   mg_repo_check test-census --revision SHA --list CONFIG=PLATFORM=FILE [--list ...] --out DIR
//                             [--timing CONFIG=FILE ...] [--previous CENSUS.tsv] [--inventory-root REL ...]
//                             [--source-root DIR] [--build-root DIR]
// Writes DIR/census.tsv (schema mg.test_census/1), DIR/summary.txt and DIR/scope.log. Registrations are counted;
// cases and assertions stay `unknown` unless a reviewer recorded them (never one test per assertion). With --previous,
// review columns carry over only across an unchanged fingerprint; changed, added, uncertain and critical rows are
// marked needs-review (Q-R8-2). The tool never writes a reviewer. The inventory walk stays inside the checkout, never
// follows a link or junction and never descends into an excluded name (r6-holdout*, root out, .git, .claude, build,
// node_modules); a directory it cannot open is recorded, not read. Starts no process, opens no network.
// Exit 0 written without defect, 1 written with defects (DEFECT lines), 2 input error.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/core/hash.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kSchema = "mg.test_census/1";

const std::vector<std::string>& columns() {
    static const std::vector<std::string> cols = {
        "revision", "config", "platform", "name", "registration", "command", "runner", "family_size", "labels",
        "run_serial", "processors", "timeout", "resource_lock", "fixtures_setup", "fixtures_required",
        "fixtures_cleanup", "depends", "pass_regex", "fail_regex", "skip_regex", "skip_return_code", "disabled",
        "will_fail", "working_directory", "skip_reason", "other_properties", "environment_files", "files_named",
        "python", "timing_s", "timing_kind", "timing_source", "fingerprint", "needs_review", "cases", "assertions",
        "subject", "consumers", "safety_group", "disposition", "replacement", "trigger", "last_proof", "reviewer_1",
        "reviewer_2", "reason"};
    return cols;
}

std::size_t col(std::string_view name) {
    const auto& c = columns();
    return static_cast<std::size_t>(std::find(c.begin(), c.end(), name) - c.begin());
}

// Columns copied from a previous census across an unchanged fingerprint (written by reviewers only).
const std::vector<std::string>& reviewColumns() {
    static const std::vector<std::string> r = {"cases", "assertions", "subject", "consumers", "safety_group",
                                               "disposition", "replacement", "trigger", "last_proof", "reviewer_1",
                                               "reviewer_2", "reason"};
    return r;
}

// Columns excluded from the fingerprint (clarification Q1): revision, timing, family size, markings and review.
bool inFingerprint(const std::string& c) {
    static const std::set<std::string> out = {"revision", "family_size", "timing_s", "timing_kind", "timing_source",
                                              "fingerprint", "needs_review"};
    if (out.count(c)) return false;
    const auto& r = reviewColumns();
    return std::find(r.begin(), r.end(), c) == r.end();
}

// Property name -> column (every other property goes to other_properties).
const std::map<std::string, std::string>& propertyColumns() {
    static const std::map<std::string, std::string> m = {
        {"LABELS", "labels"},
        {"RUN_SERIAL", "run_serial"},
        {"PROCESSORS", "processors"},
        {"TIMEOUT", "timeout"},
        {"RESOURCE_LOCK", "resource_lock"},
        {"FIXTURES_SETUP", "fixtures_setup"},
        {"FIXTURES_REQUIRED", "fixtures_required"},
        {"FIXTURES_CLEANUP", "fixtures_cleanup"},
        {"DEPENDS", "depends"},
        {"PASS_REGULAR_EXPRESSION", "pass_regex"},
        {"FAIL_REGULAR_EXPRESSION", "fail_regex"},
        {"SKIP_REGULAR_EXPRESSION", "skip_regex"},
        {"SKIP_RETURN_CODE", "skip_return_code"},
        {"DISABLED", "disabled"},
        {"WILL_FAIL", "will_fail"},
        {"WORKING_DIRECTORY", "working_directory"},
        {"MG_SKIP_REASON", "skip_reason"}};
    return m;
}

// Directory names never descended into (clarification Q3), ASCII case-insensitive; `out` only at the checkout root.
bool excludedName(const std::string& name, bool atRoot) {
    const std::string n = asciiLower(name);
    if (n == ".git" || n == ".claude" || n == "build" || n == "node_modules") return true;
    if (n.rfind("r6-holdout", 0) == 0) return true;
    return atRoot && n == "out";
}
constexpr const char* kExclusionText = ".git .claude build node_modules r6-holdout* out(root)";

// Self-test seam: when set, the inventory treats a directory as unopenable when this returns true.
std::function<bool(const std::string&)> g_failOpen;

// ---- text helpers ----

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

std::string slashes(std::string s) {
    std::replace(s.begin(), s.end(), '\\', '/');
    return s;
}

std::string baseNameOf(const std::string& p) {
    const auto pos = p.find_last_of("/\\");
    return pos == std::string::npos ? p : p.substr(pos + 1);
}

std::string numberText(const mg::Json& v) {
    if (v.isInt()) return std::to_string(v.asInt());
    const double d = v.asDouble();
    char buf[64];
    if (d == static_cast<double>(static_cast<long long>(d))) std::snprintf(buf, sizeof buf, "%lld", static_cast<long long>(d));
    else std::snprintf(buf, sizeof buf, "%.6g", d);
    return buf;
}

std::string valueText(const mg::Json& v) {
    if (v.isArray()) {
        std::string o;
        for (const auto& e : v.asArray()) o += (o.empty() ? "" : ";") + valueText(e);
        return o;
    }
    if (v.isBool()) return v.asBool() ? "TRUE" : "FALSE";
    if (v.isNumber()) return numberText(v);
    return v.asString();
}

// Path placeholders (FR-017): longest prefix first, ASCII case-insensitive, at a path boundary.
struct Placeholders {
    std::vector<std::pair<std::string, std::string>> prefixes;  // (lower-case prefix, token)

    void add(const std::string& path, const std::string& token) {
        std::string p = slashes(path);
        while (p.size() > 1 && p.back() == '/') p.pop_back();
        if (p.size() < 2) return;
        prefixes.emplace_back(asciiLower(p), token);
        std::sort(prefixes.begin(), prefixes.end(),
                  [](const auto& a, const auto& b) { return a.first.size() > b.first.size(); });
    }

    static bool boundary(char c) {
        const bool word = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
                          c == '-' || c == '.';
        return !word;
    }

    std::string apply(const std::string& in) const {
        std::string out;
        const std::string lower = asciiLower(in);
        std::size_t i = 0;
        while (i < in.size()) {
            bool hit = false;
            for (const auto& [pre, tok] : prefixes) {
                if (lower.compare(i, pre.size(), pre) == 0 && (i + pre.size() == in.size() || boundary(in[i + pre.size()]))) {
                    out += tok;
                    i += pre.size();
                    hit = true;
                    break;
                }
            }
            if (!hit) out += in[i++];
        }
        return out;
    }

    // True when the (slash-normalised) token starts with a prefix whose token is one of `tokens`.
    bool startsWithAny(const std::string& s, const std::set<std::string>& tokens) const {
        const std::string lower = asciiLower(slashes(s));
        for (const auto& [pre, tok] : prefixes)
            if (tokens.count(tok) && lower.compare(0, pre.size(), pre) == 0 &&
                (lower.size() == pre.size() || boundary(lower[pre.size()])))
                return true;
        return false;
    }
};

// ---- timing files (research R4) ----

struct Timing {
    std::string kind;    // single-run | running-average
    std::string source;  // file name only
    std::map<std::string, double> seconds;
};

std::optional<Timing> readTiming(const fs::path& p, std::string* error) {
    const auto text = readText(p);
    if (!text) {
        *error = "cannot read timing file " + utf8(p.filename());
        return std::nullopt;
    }
    Timing t;
    t.source = utf8(p.filename());
    const auto lines = splitLines(*text);
    bool lastTest = text->find("Test time =") != std::string::npos;
    if (lastTest) {
        t.kind = "single-run";
        std::string current;
        for (const auto& l : lines) {
            const auto tp = l.find(" Test: ");
            if (tp != std::string::npos && l.find('/') < tp) {
                current = trim(l.substr(tp + 7));
                continue;
            }
            const auto tt = l.find("Test time =");
            if (tt != std::string::npos && !current.empty()) {
                t.seconds[current] = std::atof(l.substr(tt + 11).c_str());
                current.clear();
            }
        }
        return t;
    }
    t.kind = "running-average";
    bool any = false;
    for (const auto& l : lines) {
        if (l == "---") break;
        if (trim(l).empty()) continue;
        std::istringstream in(l);
        std::string name, runs, avg, extra;
        if (!(in >> name >> runs >> avg) || (in >> extra) ||
            runs.find_first_not_of("0123456789") != std::string::npos ||
            avg.find_first_not_of("0123456789.eE+-") != std::string::npos) {
            *error = "timing file " + t.source + " is neither a LastTest.log nor a CTestCostData.txt";
            return std::nullopt;
        }
        t.seconds[name] = std::atof(avg.c_str());
        any = true;
    }
    if (!any) {
        *error = "timing file " + t.source + " holds no timing";
        return std::nullopt;
    }
    return t;
}

std::string secondsText(double s) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.3f", s);
    return buf;
}

// ---- census ----

using Row = std::vector<std::string>;

struct Census {
    std::map<std::pair<std::string, std::string>, Row> rows;  // (config, name) -> row
    std::vector<std::string> configs;                          // in --list order
    std::map<std::string, std::string> platformOf;
    std::set<std::string> chainFiles;                          // registration files named by a row (placeholder form)
    std::map<std::string, std::vector<std::string>> addedBy, removedBy, changedBy, renamedBy;
    std::set<std::string> notCompared;
};

const std::set<std::string>& runnerHosts() {
    static const std::set<std::string> h = {"mg_core_tests", "mg_qt_tests", "mg_studio_tests"};
    return h;
}

std::string runnerKey(const mg::Json& wrapped) {
    const mg::Json command = ctestRealCommand(wrapped);
    if (!command.isArray() || command.size() == 0) return "unresolved";
    std::string key = ctestProgramKey(command);
    if (key.size() > 4 && key.compare(key.size() - 4, 4, ".exe") == 0) key.resize(key.size() - 4);
    if (runnerHosts().count(key) && command.size() > 1) key += " " + command.asArray()[1].asString();
    return key;
}

bool isPython(const std::string& token) {
    const std::string b = asciiLower(baseNameOf(slashes(token)));
    return b.rfind("python", 0) == 0 || (b.size() > 3 && b.compare(b.size() - 3, 3, ".py") == 0);
}

// Value part of `-DNAME=value` or `NAME=value`, else the token.
std::string tokenValue(const std::string& t) {
    const auto eq = t.find('=');
    if (eq == std::string::npos) return t;
    const std::string head = t.substr(0, eq);
    if (head.find('/') != std::string::npos || head.find('\\') != std::string::npos) return t;
    return t.substr(eq + 1);
}

std::string fingerprintOf(const Row& r) {
    std::string joined;
    const auto& c = columns();
    for (std::size_t i = 0; i < c.size(); ++i)
        if (inFingerprint(c[i])) joined += c[i] + "=" + r[i] + "\t";
    return mg::sha256Hex(std::string(joined)).substr(0, 16);
}

std::string commandNameFree(const std::string& command, const std::string& name) {
    if (command == "unresolved" || name.empty()) return command;
    std::string out = command;
    for (std::size_t p = out.find(name); p != std::string::npos; p = out.find(name, p + 6)) out.replace(p, name.size(), "{name}");
    return out;
}

struct Args {
    std::string revision;
    struct List {
        std::string config, platform, file;
    };
    std::vector<List> lists;
    std::map<std::string, std::string> timings;
    std::string out, previous, sourceRoot, buildRoot;
    std::vector<std::string> roots;
};

std::optional<Args> parseArgs(const Context& ctx, std::string* error) {
    Args a;
    a.revision = optionValue(ctx, "--revision");
    a.out = optionValue(ctx, "--out");
    a.previous = optionValue(ctx, "--previous");
    a.sourceRoot = optionValue(ctx, "--source-root");
    a.buildRoot = optionValue(ctx, "--build-root");
    a.roots = optionValues(ctx, "--inventory-root");
    if (a.sourceRoot.empty()) a.sourceRoot = utf8(ctx.root);
    if (a.revision.empty() || a.out.empty()) {
        *error = "--revision SHA and --out DIR are required";
        return std::nullopt;
    }
    for (const auto& v : optionValues(ctx, "--list")) {
        const auto e1 = v.find('=');
        const auto e2 = e1 == std::string::npos ? std::string::npos : v.find('=', e1 + 1);
        if (e2 == std::string::npos) {
            *error = "--list needs CONFIG=PLATFORM=FILE: " + v;
            return std::nullopt;
        }
        Args::List l{v.substr(0, e1), v.substr(e1 + 1, e2 - e1 - 1), v.substr(e2 + 1)};
        if (l.platform != "windows" && l.platform != "linux" && l.platform != "macos") {
            *error = "unknown platform '" + l.platform + "' (windows, linux or macos)";
            return std::nullopt;
        }
        if (l.config.empty()) {
            *error = "--list has an empty configuration name";
            return std::nullopt;
        }
        a.lists.push_back(l);
    }
    if (a.lists.empty()) {
        *error = "at least one --list CONFIG=PLATFORM=FILE is required";
        return std::nullopt;
    }
    for (const auto& v : optionValues(ctx, "--timing")) {
        const auto e = v.find('=');
        if (e == std::string::npos) {
            *error = "--timing needs CONFIG=FILE: " + v;
            return std::nullopt;
        }
        a.timings[v.substr(0, e)] = v.substr(e + 1);
    }
    for (const auto& r : a.roots) {
        const fs::path p = pathFromUtf8(r);
        bool up = p.is_absolute() || p.has_root_name() || p.has_root_directory() || r.empty();
        for (const auto& part : p) up = up || part == "..";
        if (up) {
            *error = "root outside the checkout: " + r;
            return std::nullopt;
        }
    }
    return a;
}

// Bounded inventory walk (FR-012). Records decisions in scope; registration files in files.
void walkInventory(const fs::path& src, const std::string& root, std::vector<std::string>& scope,
                   std::vector<std::string>& files) {
    scope.push_back("root " + root);
    std::vector<std::string> stack;
    const std::string rootRel = slashes(root);
    {
        // Every component of the root is checked against the exclusion names before anything is opened.
        std::string acc;
        bool first = true;
        for (const auto& part : pathFromUtf8(rootRel)) {
            const std::string name = utf8(part);
            if (name.empty() || name == ".") continue;
            acc += (acc.empty() ? "" : "/") + name;
            if (excludedName(name, first)) {
                scope.push_back("excluded " + acc + " (name)");
                return;
            }
            first = false;
        }
        std::error_code ec;
        const auto st = fs::symlink_status(src / pathFromUtf8(acc), ec);
        if (ec || st.type() == fs::file_type::not_found) {
            scope.push_back("missing " + acc);
            return;
        }
        if (st.type() != fs::file_type::directory) {
            scope.push_back("not-followed " + acc + " (link)");
            return;
        }
        stack.push_back(acc);
    }
    while (!stack.empty()) {
        const std::string rel = stack.back();
        stack.pop_back();
        std::vector<std::pair<std::string, fs::file_type>> entries;
        std::error_code ec;
        bool open = !(g_failOpen && g_failOpen(rel));
        if (open) {
            fs::directory_iterator it(src / pathFromUtf8(rel), ec);
            if (ec) open = false;
            for (; open && it != fs::directory_iterator(); it.increment(ec)) {
                if (ec) break;
                std::error_code sec;
                entries.emplace_back(utf8(it->path().filename()), it->symlink_status(sec).type());
            }
        }
        if (!open) {
            scope.push_back("inaccessible " + rel);
            continue;
        }
        std::sort(entries.begin(), entries.end());
        for (auto e = entries.rbegin(); e != entries.rend(); ++e) {
            const std::string childRel = rel + "/" + e->first;
            if (e->second == fs::file_type::directory) {
                if (excludedName(e->first, false)) scope.push_back("excluded " + childRel + " (name)");
                else stack.push_back(childRel);
            } else if (e->second == fs::file_type::regular) {
                const std::string low = asciiLower(e->first);
                if (low == "cmakelists.txt" || (low.size() > 6 && low.compare(low.size() - 6, 6, ".cmake") == 0)) {
                    files.push_back(childRel);
                    scope.push_back("file " + childRel);
                }
            } else {
                scope.push_back("not-followed " + childRel + " (link)");
            }
        }
    }
}

int run(const Context& ctx) {
    std::string err;
    const auto args = parseArgs(ctx, &err);
    if (!args) {
        std::cout << "test-census: " << err << "\n";
        return kExitError;
    }
    Placeholders ph;
    ph.add(args->sourceRoot, "<src>");
    if (!args->buildRoot.empty()) ph.add(args->buildRoot, "<build>");
    {
        const char* home = std::getenv("USERPROFILE");  // NOLINT(concurrency-mt-unsafe): read once, single thread
        if (!home || !*home) home = std::getenv("HOME");  // NOLINT(concurrency-mt-unsafe)
        if (home && *home) ph.add(home, "<home>");
    }
    const std::set<std::string> rootTokens = {"<src>", "<build>"};

    std::map<std::string, Timing> timings;
    for (const auto& [config, file] : args->timings) {
        auto t = readTiming(pathFromUtf8(file), &err);
        if (!t) {
            std::cout << "test-census: " << err << "\n";
            return kExitError;
        }
        timings[config] = std::move(*t);
    }

    Reporter rep;
    Census census;
    const auto& cols = columns();
    for (const auto& l : args->lists) {
        const auto listing = readCtestListing(pathFromUtf8(l.file), &err);
        const std::string shown = ph.apply(slashes(l.file));
        if (!listing) {
            std::cout << "test-census: cannot read the CTest list " << shown << " " << err << "\n";
            return kExitError;
        }
        if (!census.platformOf.count(l.config)) census.configs.push_back(l.config);
        census.platformOf[l.config] = l.platform;
        for (const auto& t : (*listing)["tests"].asArray()) {
            Row r(cols.size());
            const std::string name = t["name"].asString();
            r[col("revision")] = args->revision;
            r[col("config")] = l.config;
            r[col("platform")] = l.platform;
            r[col("name")] = name;
            bool resolved = false;
            const auto chain = ctestBacktrace(*listing, t, &resolved);
            if (!resolved) {
                r[col("registration")] = "unresolved-backtrace";
            } else {
                std::string reg;
                for (const auto& c : chain) {
                    const std::string p = ph.apply(slashes(c));
                    reg += (reg.empty() ? "" : " < ") + p;
                    census.chainFiles.insert(p.substr(0, p.rfind(':')));
                }
                r[col("registration")] = reg;
            }
            const mg::Json command = ctestRealCommand(t["command"]);
            std::vector<std::string> named, envNamed;
            bool python = false;
            if (command.isArray() && command.size() > 0) {
                std::string cmd;
                for (const auto& a : command.asArray()) {
                    std::string s = a.asString();
                    python = python || isPython(tokenValue(s));
                    if (ph.startsWithAny(tokenValue(s), rootTokens)) named.push_back(ph.apply(slashes(tokenValue(s))));
                    s = ph.apply(slashes(s));
                    cmd += (cmd.empty() ? "" : " ") + (s.find(' ') != std::string::npos ? "\"" + s + "\"" : s);
                }
                r[col("command")] = cmd;
            } else {
                r[col("command")] = "unresolved";
            }
            r[col("runner")] = runnerKey(command);
            std::vector<std::string> other;
            std::set<std::string> seenLabels;
            if (t["properties"].isArray()) {
                for (const auto& p : t["properties"].asArray()) {
                    const std::string pn = p["name"].asString();
                    const auto& v = p["value"];
                    if (pn == "ENVIRONMENT" && v.isArray()) {
                        for (const auto& e : v.asArray()) {
                            const std::string s = e.asString();
                            python = python || isPython(tokenValue(s));
                            if (ph.startsWithAny(tokenValue(s), rootTokens)) envNamed.push_back(ph.apply(slashes(tokenValue(s))));
                        }
                    }
                    if (pn == "LABELS" && v.isArray()) {
                        for (const auto& lab : v.asArray())
                            if (!seenLabels.insert(lab.asString()).second)
                                rep.defect(shown, 1, "duplicate label '" + lab.asString() + "' on '" + name + "' in " + l.config);
                    }
                    const auto pc = propertyColumns().find(pn);
                    const bool pathish = pn == "WORKING_DIRECTORY" || pn == "ENVIRONMENT" || pn == "ENVIRONMENT_MODIFICATION";
                    std::string text = valueText(v);
                    text = ph.apply(pathish ? slashes(text) : text);
                    if (pc != propertyColumns().end()) r[col(pc->second)] = text;
                    else other.push_back(pn + "=" + text);
                }
            }
            std::sort(other.begin(), other.end());
            std::string otherText;
            for (const auto& o : other) otherText += (otherText.empty() ? "" : " | ") + o;
            r[col("other_properties")] = otherText;
            auto join = [](const std::vector<std::string>& v) {
                std::string o;
                for (const auto& s : v) o += (o.empty() ? "" : ";") + s;
                return o;
            };
            r[col("files_named")] = join(named);
            r[col("environment_files")] = join(envNamed);
            r[col("python")] = python ? "yes" : "no";
            const auto ti = timings.find(l.config);
            if (ti == timings.end()) {
                r[col("timing_kind")] = "not-given";
            } else {
                r[col("timing_source")] = ti->second.source;
                const auto s = ti->second.seconds.find(name);
                if (s == ti->second.seconds.end()) {
                    r[col("timing_kind")] = "unknown";
                } else {
                    r[col("timing_kind")] = ti->second.kind;
                    r[col("timing_s")] = secondsText(s->second);
                }
            }
            r[col("fingerprint")] = fingerprintOf(r);
            const auto key = std::make_pair(l.config, name);
            if (census.rows.count(key)) {
                rep.defect(shown, 1, "duplicate test name '" + name + "' in " + l.config);
                continue;
            }
            census.rows.emplace(key, std::move(r));
        }
    }

    // Runner families (resolved commands only).
    std::map<std::pair<std::string, std::string>, std::size_t> families;
    for (const auto& [k, r] : census.rows)
        if (r[col("runner")] != "unresolved") ++families[{k.first, r[col("runner")]}];
    for (auto& [k, r] : census.rows)
        if (r[col("runner")] != "unresolved") r[col("family_size")] = std::to_string(families[{k.first, r[col("runner")]}]);

    // Previous census (FR-010).
    std::set<std::pair<std::string, std::string>> added, changed;
    if (!args->previous.empty()) {
        const auto text = readText(pathFromUtf8(args->previous));
        std::string header;
        for (const auto& c : cols) header += (header.empty() ? "" : "\t") + c;
        const auto lines = text ? splitLines(*text) : std::vector<std::string>{};
        if (lines.size() < 2 || lines[0] != std::string("# schema ") + kSchema || lines[1] != header) {
            std::cout << "test-census: previous census has an unknown or missing header (schema " << kSchema << ")\n";
            return kExitError;
        }
        std::map<std::pair<std::string, std::string>, Row> prev;
        std::set<std::string> prevConfigs;
        for (std::size_t i = 2; i < lines.size(); ++i) {
            if (lines[i].empty()) continue;
            Row r;
            for (const auto& cell : splitTabs(lines[i])) r.push_back(unescapeCell(cell));
            if (r.size() != cols.size()) {
                std::cout << "test-census: previous census line " << (i + 1) << " has " << r.size() << " cells\n";
                return kExitError;
            }
            prevConfigs.insert(r[col("config")]);
            prev[{r[col("config")], r[col("name")]}] = std::move(r);
        }
        const std::set<std::string> current(census.configs.begin(), census.configs.end());
        for (const auto& c : prevConfigs)
            if (!current.count(c)) census.notCompared.insert(c);
        for (auto& [k, r] : census.rows) {
            const auto p = prev.find(k);
            if (p == prev.end()) {
                added.insert(k);
                census.addedBy[k.first].push_back(k.second);
            } else if (p->second[col("fingerprint")] != r[col("fingerprint")]) {
                changed.insert(k);
                census.changedBy[k.first].push_back(k.second);
            } else {
                for (const auto& rc : reviewColumns()) r[col(rc)] = p->second[col(rc)];
            }
        }
        for (const auto& [k, r] : prev) {
            if (!current.count(k.first) || census.rows.count(k)) continue;
            census.removedBy[k.first].push_back(k.second);
            const std::string freeOld = commandNameFree(r[col("command")], k.second);
            if (freeOld == "unresolved") continue;
            for (const auto& a : census.addedBy[k.first]) {
                const auto& nr = census.rows.at({k.first, a});
                if (commandNameFree(nr[col("command")], a) == freeOld)
                    census.renamedBy[k.first].push_back(k.second + " -> " + a);
            }
        }
    }

    // Markings and review defects (FR-011). The tool never writes a reviewer.
    for (auto& [k, r] : census.rows) {
        std::vector<std::string> marks;
        if (added.count(k)) marks.push_back("added");
        if (changed.count(k)) marks.push_back("changed");
        const bool uncertain = r[col("command")] == "unresolved" || r[col("registration")] == "unresolved-backtrace" ||
                               r[col("timing_kind")] == "unknown";
        const bool critical = !trim(r[col("safety_group")]).empty();
        if (uncertain) marks.push_back("uncertain");
        if (critical) marks.push_back("critical");
        std::string m;
        for (const auto& s : marks) m += (m.empty() ? "" : ";") + s;
        r[col("needs_review")] = m;
        const bool disposition = !trim(r[col("disposition")]).empty();
        if (disposition && trim(r[col("reviewer_1")]).empty())
            rep.defect("census.tsv", 1, "'" + k.second + "' in " + k.first + ": disposition without reviewer");
        if (disposition && (critical || uncertain) && trim(r[col("reviewer_2")]).empty())
            rep.defect("census.tsv", 1, "'" + k.second + "' in " + k.first + ": second reviewer required (" + m + ")");
    }

    // Inventory (FR-012).
    std::vector<std::string> scope, regFiles;
    for (const auto& root : args->roots) walkInventory(pathFromUtf8(args->sourceRoot), root, scope, regFiles);
    std::sort(scope.begin(), scope.end());
    std::vector<std::string> unreferenced;
    for (const auto& f : regFiles)
        if (!census.chainFiles.count("<src>/" + f)) unreferenced.push_back(f);
    std::sort(unreferenced.begin(), unreferenced.end());

    // Outputs.
    const fs::path out = pathFromUtf8(args->out);
    std::error_code ec;
    fs::create_directories(out, ec);
    std::string table = std::string("# schema ") + kSchema + "\n";
    {
        std::string header;
        for (const auto& c : cols) header += (header.empty() ? "" : "\t") + c;
        table += header + "\n";
    }
    for (const auto& [k, r] : census.rows) {
        std::string line;
        for (std::size_t i = 0; i < r.size(); ++i) line += (i ? "\t" : "") + escapeCell(r[i]);
        table += line + "\n";
    }
    std::string summary = std::string("schema ") + kSchema + " revision=" + args->revision +
                          " registrations are listing entries; cases and assertions are reviewer-supplied only\n";
    std::vector<std::string> configs = census.configs;
    std::sort(configs.begin(), configs.end());
    std::map<std::string, std::set<std::string>> namesBy;
    for (const auto& [k, r] : census.rows) namesBy[k.first].insert(k.second);
    for (const auto& c : configs) {
        std::size_t regs = 0, unresolved = 0, reviewed = 0, uncertain = 0;
        std::string keys;
        for (const auto& [k, r] : census.rows) {
            if (k.first != c) continue;
            ++regs;
            unresolved += r[col("command")] == "unresolved";
            reviewed += !trim(r[col("cases")]).empty();
            uncertain += r[col("needs_review")].find("uncertain") != std::string::npos;
            keys += k.first + "\t" + k.second + "\n";
        }
        std::size_t nf = 0, largest = 0;
        std::string largestKey = "-";
        for (const auto& [fk, n] : families) {
            if (fk.first != c) continue;
            ++nf;
            if (n > largest) {
                largest = n;
                largestKey = fk.second;
            }
        }
        summary += "config=" + c + " platform=" + census.platformOf[c] + " registrations=" + std::to_string(regs) +
                   " families=" + std::to_string(nf) + " largest-family=" + largestKey + ":" + std::to_string(largest) +
                   " cases=unknown assertions=unknown cases-reviewed=" + std::to_string(reviewed) +
                   " command-unresolved=" + std::to_string(unresolved) + " uncertain=" + std::to_string(uncertain) +
                   " digest=" + mg::sha256Hex(std::string(keys)) + "\n";
    }
    auto list = [&summary](const std::string& label, std::vector<std::string> v) {
        std::sort(v.begin(), v.end());
        summary += label + " (" + std::to_string(v.size()) + "):";
        for (const auto& s : v) summary += " " + s;
        summary += "\n";
    };
    for (const auto& c : configs) {
        std::vector<std::string> only;
        for (const auto& n : namesBy[c]) {
            bool elsewhere = configs.size() > 1;
            for (const auto& o : configs)
                if (o != c && !namesBy[o].count(n)) elsewhere = false;
            if (!elsewhere && configs.size() > 1) only.push_back(n);
        }
        list("only-in " + c, only);
    }
    if (!args->previous.empty()) {
        for (const auto& c : configs) {
            list("added " + c, census.addedBy[c]);
            list("removed " + c, census.removedBy[c]);
            list("changed " + c, census.changedBy[c]);
            list("renamed-candidate " + c, census.renamedBy[c]);
        }
        list("not-compared", std::vector<std::string>(census.notCompared.begin(), census.notCompared.end()));
    }
    if (!args->roots.empty()) list("unreferenced-registration-files", unreferenced);
    std::string scopeText = std::string("# exclusions: ") + kExclusionText + "; links and junctions never followed\n";
    for (const auto& s : scope) scopeText += s + "\n";
    if (!writeText(out / "census.tsv", table) || !writeText(out / "summary.txt", summary) ||
        !writeText(out / "scope.log", scopeText)) {
        std::cout << "test-census: cannot write into " << ph.apply(slashes(args->out)) << "\n";
        return kExitError;
    }
    std::cout << summary;
    if (rep.count() == 0)
        std::cout << "test census: OK rows=" << census.rows.size() << " configs=" << configs.size() << "\n";
    else
        std::cout << "test census: DEFECTS " << rep.count() << "\n";
    return rep.finish();
}

// ---- self-test ----

std::string testEntry(const std::string& name, const std::vector<std::string>& command, const std::string& props,
                      int backtrace = 2) {
    std::string cmd;
    if (!command.empty()) {
        cmd = ", \"command\": [";
        for (std::size_t i = 0; i < command.size(); ++i) cmd += (i ? ", " : "") + Json(command[i]).dump();
        cmd += "]";
    }
    return "{\"name\": " + Json(name).dump() + ", \"backtrace\": " + std::to_string(backtrace) + cmd +
           ", \"properties\": [" + props + "]}";
}

std::string listingText(const std::string& src, const std::vector<std::string>& tests) {
    std::string t = "{\"kind\": \"ctestInfo\", \"version\": {\"major\": 1, \"minor\": 0}, \"backtraceGraph\": "
                    "{\"commands\": [\"add_test\"], \"files\": [" +
                    Json(src + "/tests/CMakeLists.txt").dump() + ", " + Json(src + "/tests/a/list.cmake").dump() +
                    "], \"nodes\": [{\"file\": 0}, {\"file\": 0, \"line\": 5, \"command\": 0, \"parent\": 0},"
                    " {\"file\": 1, \"line\": 3, \"command\": 0, \"parent\": 1}]}, \"tests\": [";
    for (std::size_t i = 0; i < tests.size(); ++i) t += (i ? ", " : "") + tests[i];
    return t + "]}";
}

struct Run {
    Outcome o;
    std::string table, summary, scope;
};

Run censusRun(const TempTree& t, std::vector<std::string> args) {
    Context k;
    k.root = t.root();
    args.insert(args.end(), {"--out", utf8(t.root() / "census-out")});
    k.args = args;
    Run r;
    r.o = runCaptured(&run, k);
    r.table = readText(t.root() / "census-out" / "census.tsv").value_or("");
    r.summary = readText(t.root() / "census-out" / "summary.txt").value_or("");
    r.scope = readText(t.root() / "census-out" / "scope.log").value_or("");
    t.remove("census-out");
    return r;
}

std::size_t dataRows(const std::string& table) {
    std::size_t n = 0;
    for (const auto& l : splitLines(table))
        if (!l.empty() && l[0] != '#' && l.rfind("revision\t", 0) != 0) ++n;
    return n;
}

std::string cellOf(const std::string& table, const std::string& name, const std::string& column) {
    for (const auto& l : splitLines(table)) {
        const auto cells = splitTabs(l);
        if (cells.size() == columns().size() && cells[col("name")] == name) return unescapeCell(cells[col(column)]);
    }
    return "<absent>";
}

// Rewrites one cell of one row of a census table (simulates a reviewer edit).
std::string setCell(const std::string& table, const std::string& name, const std::string& column, const std::string& v) {
    std::string out;
    for (const auto& l : splitLines(table)) {
        auto cells = splitTabs(l);
        if (cells.size() == columns().size() && cells[col("name")] == name) {
            cells[col(column)] = escapeCell(v);
            std::string j;
            for (std::size_t i = 0; i < cells.size(); ++i) j += (i ? "\t" : "") + cells[i];
            out += j + "\n";
        } else {
            out += l + "\n";
        }
    }
    return out;
}

void selfTest(Cases& c, const Context&) {
    TempTree t("test_census");
    const std::string src = utf8(t.root());
    const std::string bld = src + "/bld";
    const std::string label = R"({"name": "LABELS", "value": ["governance"]})";
    const std::vector<std::string> base = {
        testEntry("gov.a", {"C:/cmake/bin/cmake.exe", "-DWORK=" + bld + "/w", "-P", src + "/tests/a_check.cmake"}, label),
        testEntry("gov.b", {"C:/py/python.exe", "-I", src + "/tests/b.py"},
                  R"({"name": "RUN_SERIAL", "value": true}, {"name": "TIMEOUT", "value": 900.0},)"
                  R"( {"name": "ENVIRONMENT_MODIFICATION", "value": ["PATH=path_list_prepend:C:/Qt/bin"]})"),
        testEntry("core.c", {}, ""),
    };
    t.write("rel.json", listingText(src, base));
    auto dbg = base;
    dbg.push_back(testEntry("perf.debug_only", {bld + "/mg_core_tests.exe", "perf"}, ""));
    t.write("dbg.json", listingText(src, dbg));
    const std::vector<std::string> common = {"--revision", "abc123", "--source-root", src, "--build-root", bld};
    auto with = [&common](std::vector<std::string> extra) {
        auto a = common;
        a.insert(a.end(), extra.begin(), extra.end());
        return a;
    };
    const std::string rel = "rel=windows=" + utf8(t.root() / "rel.json");
    const std::string dbgL = "dbg=windows=" + utf8(t.root() / "dbg.json");

    // US1: rows, unresolved command, config-only test, placeholders, determinism.
    const auto r1 = censusRun(t, with({"--list", rel, "--list", dbgL}));
    const auto r2 = censusRun(t, with({"--list", rel, "--list", dbgL}));
    c.expect("rows-per-test-and-config", r1.o.exit == kExitOk && dataRows(r1.table) == 7 &&
                                             r1.o.contains("config=rel platform=windows registrations=3") &&
                                             r1.o.contains("test census: OK rows=7 configs=2"),
             "3 + 4 listing entries give 7 rows");
    c.expect("config-only-listed", r1.summary.find("only-in dbg (1): perf.debug_only") != std::string::npos);
    c.expect("unresolved-command-kept",
             cellOf(r1.table, "core.c", "command") == "unresolved" &&
                 r1.summary.find("command-unresolved=1") != std::string::npos &&
                 cellOf(r1.table, "core.c", "needs_review") == "uncertain",
             "a missing command is shown, counted and uncertain, never dropped");
    c.expect("deterministic", !r1.table.empty() && r1.table == r2.table && r1.summary == r2.summary);
    c.expect("placeholders", r1.table.find(src) == std::string::npos && r1.summary.find(src) == std::string::npos &&
                                 cellOf(r1.table, "gov.a", "files_named") == "<build>/w;<src>/tests/a_check.cmake" &&
                                 cellOf(r1.table, "gov.a", "registration") == "<src>/tests/a/list.cmake:3 < <src>/tests/CMakeLists.txt:5",
             "build root inside the source root becomes <build>; no checkout path in output");
    c.expect("properties-and-python",
             cellOf(r1.table, "gov.b", "run_serial") == "TRUE" && cellOf(r1.table, "gov.b", "timeout") == "900" &&
                 cellOf(r1.table, "gov.b", "python") == "yes" &&
                 cellOf(r1.table, "gov.b", "other_properties") == "ENVIRONMENT_MODIFICATION=PATH=path_list_prepend:C:/Qt/bin",
             "unmapped properties go to other_properties");

    // Timing kinds.
    t.write("cost.txt", "gov.a 4 2.5\ngov.b 1 10\n---\ngov.b\n");
    t.write("last.log", "1/3 Testing: gov.a\n1/3 Test: gov.a\nCommand: x\n<end of output>\nTest time =   0.53 sec\n");
    t.write("junk.txt", "hello world\n");
    const auto rc = censusRun(t, with({"--list", rel, "--timing", "rel=" + utf8(t.root() / "cost.txt")}));
    const auto rl = censusRun(t, with({"--list", rel, "--timing", "rel=" + utf8(t.root() / "last.log")}));
    const auto rj = censusRun(t, with({"--list", rel, "--timing", "rel=" + utf8(t.root() / "junk.txt")}));
    c.expect("timing-kinds",
             cellOf(rc.table, "gov.a", "timing_kind") == "running-average" && cellOf(rc.table, "gov.a", "timing_s") == "2.500" &&
                 cellOf(rc.table, "core.c", "timing_kind") == "unknown" && cellOf(rl.table, "gov.a", "timing_kind") == "single-run" &&
                 cellOf(rl.table, "gov.a", "timing_s") == "0.530" && cellOf(r1.table, "gov.a", "timing_kind") == "not-given" &&
                 cellOf(r1.table, "gov.a", "needs_review").empty() && rj.o.exit == kExitError,
             "cost data, last-test log, absent test unknown, no file not-given (not uncertain), junk refused");

    // Input errors.
    t.write("bad.json", R"({"kind": "other", "tests": []})");
    const auto e1 = censusRun(t, {"--list", rel});
    const auto e2 = censusRun(t, with({"--list", "rel=" + utf8(t.root() / "rel.json")}));
    const auto e3 = censusRun(t, with({"--list", "rel=solaris=" + utf8(t.root() / "rel.json")}));
    const auto e4 = censusRun(t, with({"--list", "rel=windows=" + utf8(t.root() / "bad.json")}));
    c.expect("input-errors-exit-2", e1.o.exit == kExitError && e2.o.exit == kExitError && e3.o.exit == kExitError &&
                                        e4.o.exit == kExitError,
             "missing --revision, bad --list, unknown platform, non-json-v1 listing");

    // US2: families, cases/assertions unknown, duplicates.
    std::vector<std::string> fam;
    for (int i = 0; i < 4; ++i) fam.push_back(testEntry("core.p" + std::to_string(i), {bld + "/mg_core_tests.exe", "param", std::to_string(i)}, ""));
    t.write("fam.json", listingText(src, fam));
    const auto rf = censusRun(t, with({"--list", "f=linux=" + utf8(t.root() / "fam.json")}));
    c.expect("family-not-assertions", rf.o.exit == kExitOk && rf.o.contains("registrations=4 families=1 largest-family=mg_core_tests param:4 cases=unknown assertions=unknown cases-reviewed=0"),
             "four registrations of one hosted program: one family, cases and assertions unknown");
    auto dup = base;
    dup.push_back(testEntry("gov.a", {"x.exe"}, ""));
    t.write("dup.json", listingText(src, dup));
    const auto rd = censusRun(t, with({"--list", "d=windows=" + utf8(t.root() / "dup.json")}));
    c.expect("duplicate-name", rd.o.exit == kExitDefects && rd.o.contains("duplicate test name 'gov.a' in d") && dataRows(rd.table) == 3,
             "defect reported, outputs still written");
    t.write("lab.json", listingText(src, {testEntry("gov.l", {"x.exe"}, R"({"name": "LABELS", "value": ["a", "b", "a"]})")}));
    const auto rlab = censusRun(t, with({"--list", "l=windows=" + utf8(t.root() / "lab.json")}));
    c.expect("duplicate-label", rlab.o.exit == kExitDefects && rlab.o.contains("duplicate label 'a' on 'gov.l'"));

    // US3: previous census.
    std::string prev = setCell(setCell(r1.table, "gov.a", "cases", "3"), "gov.a", "assertions", "7");
    prev = setCell(setCell(prev, "gov.a", "disposition", "retain"), "gov.a", "reviewer_1", "eng");
    prev = setCell(setCell(prev, "gov.b", "disposition", "retain"), "gov.b", "reviewer_1", "eng");
    t.write("prev.tsv", prev);
    const auto rs = censusRun(t, with({"--list", rel, "--list", dbgL, "--previous", utf8(t.root() / "prev.tsv")}));
    c.expect("unchanged-carries", rs.o.exit == kExitOk && cellOf(rs.table, "gov.a", "reviewer_1") == "eng" &&
                                      cellOf(rs.table, "gov.a", "cases") == "3" && rs.summary.find("cases-reviewed=1") != std::string::npos,
             "review columns carry over across an unchanged fingerprint");
    auto chg = base;
    chg[1] = testEntry("gov.b", {"C:/py/python.exe", "-I", src + "/tests/b2.py"}, "");
    chg.push_back(testEntry("gov.new", {"C:/cmake/bin/cmake.exe", "-P", src + "/tests/new.cmake"}, ""));
    chg.erase(chg.begin());
    chg.push_back(testEntry("gov.a2", {"C:/cmake/bin/cmake.exe", "-DWORK=" + bld + "/w", "-P", src + "/tests/a_check.cmake"}, label));
    t.write("chg.json", listingText(src, chg));
    const auto rx = censusRun(t, with({"--list", "rel=windows=" + utf8(t.root() / "chg.json"), "--previous", utf8(t.root() / "prev.tsv")}));
    c.expect("changed-drops-signoff", cellOf(rx.table, "gov.b", "reviewer_1").empty() &&
                                          cellOf(rx.table, "gov.b", "disposition").empty() &&
                                          cellOf(rx.table, "gov.b", "needs_review") == "changed" &&
                                          rx.summary.find("changed rel (1): gov.b") != std::string::npos,
             "a changed fingerprint clears review columns and marks changed");
    c.expect("added-removed-renamed", cellOf(rx.table, "gov.new", "needs_review") == "added" &&
                                          rx.summary.find("removed rel (1): gov.a") != std::string::npos &&
                                          rx.summary.find("renamed-candidate rel (1): gov.a -> gov.a2") != std::string::npos &&
                                          rx.summary.find("not-compared (1): dbg") != std::string::npos,
             "added, removed, renamed candidate and a previous config not listed now");
    c.expect("never-writes-reviewer", rx.table.find("\teng\t") == std::string::npos || cellOf(rx.table, "gov.b", "reviewer_1").empty());
    std::string noRev = setCell(r1.table, "core.c", "disposition", "retain");
    t.write("norev.tsv", noRev);
    const auto rn = censusRun(t, with({"--list", rel, "--previous", utf8(t.root() / "norev.tsv")}));
    std::string noSecond = setCell(noRev, "core.c", "reviewer_1", "eng");
    t.write("nosecond.tsv", noSecond);
    const auto rn2 = censusRun(t, with({"--list", rel, "--previous", utf8(t.root() / "nosecond.tsv")}));
    std::string crit = setCell(setCell(setCell(r1.table, "gov.a", "safety_group", "export"), "gov.a", "disposition", "retain"),
                               "gov.a", "reviewer_1", "eng");
    t.write("crit.tsv", crit);
    const auto rcr = censusRun(t, with({"--list", rel, "--previous", utf8(t.root() / "crit.tsv")}));
    c.expect("reviewer-rules", rn.o.exit == kExitDefects && rn.o.contains("'core.c' in rel: disposition without reviewer") &&
                                   rn2.o.exit == kExitDefects && rn2.o.contains("'core.c' in rel: second reviewer required") &&
                                   rcr.o.exit == kExitDefects && rcr.o.contains("'gov.a' in rel: second reviewer required (critical)"),
             "disposition needs reviewer 1; uncertain or critical rows need reviewer 2");
    t.write("badprev.tsv", "# schema other\nx\n");
    const auto rbp = censusRun(t, with({"--list", rel, "--previous", utf8(t.root() / "badprev.tsv")}));
    c.expect("unknown-previous-header", rbp.o.exit == kExitError);

    // US4: bounded inventory.
    t.write("tests/CMakeLists.txt", "add_test()\n");
    t.write("tests/a/list.cmake", "add_test()\n");
    t.write("tests/a/orphan.cmake", "add_test()\n");
    t.write("tests/out/r6-holdout/secret.cmake", "x\n");
    t.write("tests/R6-HOLDOUT-copy/secret2.cmake", "x\n");
    t.write("out/r6-holdout/sealed.cmake", "x\n");
    t.write("tests/locked/inner.cmake", "x\n");
    g_failOpen = [](const std::string& dir) { return dir == "tests/locked"; };
    const auto ri = censusRun(t, with({"--list", rel, "--inventory-root", "tests", "--inventory-root", "out/r6-holdout"}));
    g_failOpen = nullptr;
    const std::string all = ri.table + ri.summary + ri.scope;
    c.expect("unreferenced-registration-file", ri.o.exit == kExitOk && ri.summary.find("unreferenced-registration-files (1): tests/a/orphan.cmake") != std::string::npos,
             "tests/CMakeLists.txt and tests/a/list.cmake are on a chain; orphan.cmake is not");
    c.expect("holdout-excluded-by-name",
             ri.scope.find("excluded tests/out/r6-holdout (name)") != std::string::npos &&
                 ri.scope.find("excluded tests/R6-HOLDOUT-copy (name)") != std::string::npos &&
                 ri.scope.find("excluded out (name)") != std::string::npos && all.find("secret") == std::string::npos &&
                 all.find("sealed") == std::string::npos,
             "nothing below an excluded name appears anywhere");
    c.expect("inaccessible-recorded", ri.scope.find("inaccessible tests/locked") != std::string::npos &&
                                          all.find("inner.cmake") == std::string::npos);
    const auto ro1 = censusRun(t, with({"--list", rel, "--inventory-root", "../other"}));
    const auto ro2 = censusRun(t, with({"--list", rel, "--inventory-root", utf8(t.root())}));
    c.expect("root-outside-exit-2", ro1.o.exit == kExitError && ro1.o.contains("root outside the checkout") && ro2.o.exit == kExitError);
    {
        std::error_code ec;
        fs::create_directories(t.root() / "sibling" / "inner", ec);
        writeText(t.root() / "sibling" / "inner" / "far.cmake", "x\n");
        fs::create_directory_symlink(t.root() / "sibling", t.root() / "tests" / "link", ec);
        bool made = !ec;
        fs::create_directory_symlink(t.root() / "sibling", t.root() / "linkroot", ec);
        made = made && !ec;
        if (made) {
            const auto rk = censusRun(t, with({"--list", rel, "--inventory-root", "tests", "--inventory-root", "linkroot"}));
            c.expect("links-not-followed", rk.scope.find("not-followed tests/link (link)") != std::string::npos &&
                                               rk.scope.find("not-followed linkroot (link)") != std::string::npos &&
                                               (rk.table + rk.summary + rk.scope).find("far.cmake") == std::string::npos);
        } else {
            std::cout << "test-census self-test: note: this host cannot create a directory link; links-not-followed skipped\n";
        }
        fs::remove(t.root() / "tests" / "link", ec);
        fs::remove(t.root() / "linkroot", ec);
    }
}

}  // namespace

MG_REPO_CHECK(test_census, "test-census",
              "MG-1005: test census from the CTest json-v1 listing (registrations, review columns, bounded inventory)",
              run, selfTest);

}  // namespace mg::repo_check
