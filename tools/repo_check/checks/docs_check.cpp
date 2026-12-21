// docs-check (CTest docs.check, docs.check_negative; MG-300, MG-853, was scripts/docs_check.py and its
// negative harness tests/scripts/test_docs_check.py).
//
// Driven by the built product tools, so it can be rerun after every merge:
//   mg_repo_check docs-check --midigenesis EXE [--mcp EXE] [--metric-tool EXE [--program NAME]] [--ws EXE] [--root DIR]
//                            [--only examples,counts,generated,models,links,hosts] [--self-test]
//                            [--host windows|linux|macos] [--scope commands] [--work DIR --round N]
// Sections
//   examples   every fenced block tagged `mg-verify` is run command by command in a fresh scratch directory
//              (a copy of examples/ available as `examples/`); `$ ` lines are
//              commands (product tools only, no shell: midigenesis, midigenesis_mcp and, with --ws, the song
//              workspace command line midigenesis_ws), following lines are expected output matched in order,
//              `...` matches any text, `[exit N]` sets the expected exit code, `# ` lines are comments.
//   counts     `<!--count:KIND-->N` markers equal the product's own counts.
//   generated  tests/resources/generated/reference/mgl/model-reference.md, coverage-matrix.md (RP-186) and docs/mgl/mgl-1.schema.json
//              equal `midigenesis mgl ...` output.
//   models     removed neural-model names (term list tools/repo_check/data/removed-model-terms.txt) only on lines
//              that state removal.
//   links      relative links and anchors resolve (external links are never fetched).
//   hosts      MG-1856: in README.md and the quickstart, engines, ai-composer and professional guides, every fenced block
//              with a product-tool command line is a run example (`mg-verify` with `host=` naming windows, linux or
//              macos; HOST otherwise) or a usage synopsis (`mg-usage`, no `$ ` lines; USAGE otherwise); any other such
//              block is UNVERIFIED. A run example naming --endpoint, --key-file, an http(s) address or a --provider other
//              than offline, mock... or replay... is NETWORK and is not run (every page).
// --host NAME skips run examples whose host list leaves NAME out (counted as blocks for other hosts); --scope commands
// limits every section to the five pages above (test docs.documented_commands_run).
// The former `samples` section retired with docs/samples (owner decision 97, phase 2 wave 1): the sample MIDI files
// left the documentation; examples/ keeps the product's example inputs, and generation determinism stays covered by
// the golden and determinism tests.
// The program runs happen in the job driver tests/repo_check/drivers/r6-277-jobs.cmake (checks/doc_jobs.h);
// mg_repo_check itself starts no process and compares what the programs printed and wrote.
// Output: `<CLASS> <file>:<line> <detail>` per defect, then a summary line. Exit codes: 0 clean, 1 defects, 2 usage
// error or required tool missing. No network access, no key files read. Portable standard C++20.
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "checks/doc_jobs.h"
#include "midigenesis/core/project.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using std::string;
using std::vector;

const vector<string> kSections = {"examples", "counts", "generated", "models", "links", "hosts"};
// MG-1856: the pages whose product-tool commands must carry a host tag, and the hosts and tools.
const vector<string> kCommandPages = {"README.md", "docs/guides/quickstart.md", "docs/guides/engines.md",
                                      "docs/guides/ai-composer.md", "docs/guides/professional.md"};
const vector<string> kHosts = {"windows", "linux", "macos"};
const vector<string> kProductTools = {"midigenesis", "midigenesis_ws", "midigenesis_mcp"};
const vector<string> kCountKinds = {"strategies", "presets", "metrics", "mgl-constructs", "mcp-tools"};
// RP-186 (owner 2026-12-05): docs/cli and docs/architecture hold public pages now.
const vector<string> kDocDirs = {"docs/guides",  "docs/mgl",     "docs/mcp",     "docs/cli",
                                 "docs/architecture", "docs/metrics"};
const vector<string> kDocFiles = {"README.md", "examples/README.md"};
const char* const kModelExempt = "docs/lab/engineering/reports/feature-evidence.md";
const vector<string> kRemovalContext = {"removed", "retired", "historical", "legacy", "round-1", "round 1", "no longer", "archive"};
const vector<std::pair<string, string>> kGenerated = {{"tests/resources/generated/reference/mgl/model-reference.md", "examples"},
                                                      {"tests/resources/generated/reference/mgl/coverage-matrix.md", "coverage"},
                                                      {"docs/mgl/mgl-1.schema.json", "schema"}};
const char* const kTermsFile = "tools/repo_check/data/removed-model-terms.txt";
constexpr int kTimeout = 300;

string lower(string s) {
    for (auto& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}
bool startsWith(const string& s, const string& p) { return s.rfind(p, 0) == 0; }
string head(const string& s, std::size_t n) { return py::cpPrefix(s, n); }
string rstrip(const string& s) {
    std::size_t e = s.size();
    while (e > 0 && docjobs::isSpace(s[e - 1])) --e;
    return s.substr(0, e);
}
string lstrip(const string& s) {
    std::size_t b = 0;
    while (b < s.size() && docjobs::isSpace(s[b])) ++b;
    return s.substr(b);
}

// Python sorted() of Windows paths: case-folded parts compared as lists.
bool pathLess(const fs::path& a, const fs::path& b) {
    auto parts = [](const fs::path& p) {
        vector<string> out;
        for (const auto& part : p) out.push_back(lower(utf8(part)));
        return out;
    };
    return parts(a) < parts(b);
}

// ---------------------------------------------------------------------------------------------- fences

struct Fence {
    string mark;  // the run of backticks or tildes
    string rest;  // group 3
};

// ^(\s*)(`{3,}|~{3,})(.*)$
std::optional<Fence> fence(const string& line) {
    std::size_t i = 0;
    while (i < line.size() && docjobs::isSpace(line[i])) ++i;
    if (i >= line.size() || (line[i] != '`' && line[i] != '~')) return std::nullopt;
    const char ch = line[i];
    std::size_t j = i;
    while (j < line.size() && line[j] == ch) ++j;
    if (j - i < 3) return std::nullopt;
    return Fence{line.substr(i, j - i), line.substr(j)};
}

// (line_no, line) outside fenced code blocks
vector<std::pair<int, string>> linesWithoutFences(const string& text) {
    vector<std::pair<int, string>> out;
    std::optional<string> open;
    int n = 0;
    for (const auto& line : docjobs::splitNl(text)) {
        ++n;
        if (const auto m = fence(line)) {
            if (!open) {
                open = string(m->mark.size(), m->mark[0]);
                continue;
            }
            if (startsWith(m->mark, *open) && py::strip(m->rest).empty()) {
                open.reset();
                continue;
            }
        }
        if (!open) out.emplace_back(n, line);
    }
    return out;
}

struct VBlock {
    int line = 0;
    vector<std::pair<int, string>> lines;
    vector<string> info;  // the fence's info words (language, mg-verify, mg-usage, host=...)
};

// Every fenced block with its info words (MG-1856 hosts section).
vector<VBlock> fencedBlocks(const string& text) {
    vector<VBlock> out;
    std::optional<VBlock> cur;
    std::optional<string> open;
    int n = 0;
    for (const auto& line : docjobs::splitNl(text)) {
        ++n;
        const auto m = fence(line);
        if (!open) {
            if (m) {
                open = string(m->mark.size(), m->mark[0]);
                cur = VBlock{n, {}, py::split(m->rest)};
            }
            continue;
        }
        if (m && startsWith(m->mark, *open) && py::strip(m->rest).empty()) {
            out.push_back(*cur);
            open.reset();
            cur.reset();
            continue;
        }
        cur->lines.emplace_back(n, line);
    }
    return out;
}

bool hasWord(const vector<string>& words, const string& w) { return std::find(words.begin(), words.end(), w) != words.end(); }

// The host names of `host=a,b`; nullopt when the block has no host word.
std::optional<vector<string>> hostList(const vector<string>& info) {
    for (const auto& w : info)
        if (startsWith(w, "host=")) {
            vector<string> hosts;
            std::size_t start = 5;
            for (std::size_t i = 5; i <= w.size(); ++i)
                if (i == w.size() || w[i] == ',') {
                    hosts.push_back(w.substr(start, i - start));
                    start = i + 1;
                }
            return hosts;
        }
    return std::nullopt;
}

// A product-tool command line: its first word (after an optional `$ `) is a product console tool.
bool isProductLine(const string& line, bool* prompted = nullptr) {
    string s = lstrip(line);
    const bool dollar = startsWith(s, "$ ");
    if (dollar) s = s.substr(2);
    const auto w = py::split(s);
    const bool product = !w.empty() && hasWord(kProductTools, w[0]);
    if (prompted) *prompted = dollar;
    return product;
}

// A word of a command that reaches the network (MG-1856 NETWORK); empty when the command stays offline.
string networkWord(const vector<string>& argv) {
    for (std::size_t i = 1; i < argv.size(); ++i) {
        const string& a = argv[i];
        if (a == "--endpoint" || startsWith(a, "--endpoint=") || a == "--key-file" || startsWith(a, "--key-file=")) return a;
        if (a.find("http://") != string::npos || a.find("https://") != string::npos) return a;
        if (a == "--provider" || startsWith(a, "--provider=")) {
            const string v = a == "--provider" ? (i + 1 < argv.size() ? argv[i + 1] : string()) : a.substr(11);
            if (v != "offline" && !startsWith(v, "mock") && !startsWith(v, "replay")) return a + " " + v;
        }
    }
    return {};
}

vector<VBlock> verifyBlocks(const string& text) {
    vector<VBlock> out;
    std::optional<VBlock> cur;
    std::optional<string> open;
    int n = 0;
    for (const auto& line : docjobs::splitNl(text)) {
        ++n;
        const auto m = fence(line);
        if (!open) {
            if (m) {
                open = string(m->mark.size(), m->mark[0]);
                const auto info = py::split(m->rest);
                if (std::find(info.begin(), info.end(), "mg-verify") != info.end()) cur = VBlock{n, {}, info};
                else cur.reset();
            }
            continue;
        }
        if (m && startsWith(m->mark, *open) && py::strip(m->rest).empty()) {
            if (cur) out.push_back(*cur);
            open.reset();
            cur.reset();
            continue;
        }
        if (cur) cur->lines.emplace_back(n, line);
    }
    return out;
}

struct Step {
    int line = 0;
    string cmd;
    vector<std::pair<int, string>> expect;
    long long exit = 0;
};

std::optional<long long> exitMarker(const string& s) {
    static const std::regex rx(R"(\[exit (\d+)\])");
    std::smatch m;
    if (!std::regex_match(s, m, rx)) return std::nullopt;
    return py::parseInt(m[1].str()).value_or(0);
}

vector<Step> parseSteps(const VBlock& b) {
    vector<Step> steps;
    for (const auto& [n, line] : b.lines) {
        const string s = rstrip(line);
        if (startsWith(s, "$ ")) {
            steps.push_back({n, py::strip(s.substr(2)), {}, 0});
        } else if (steps.empty() || py::strip(s).empty() || startsWith(lstrip(s), "# ")) {
            continue;
        } else if (const auto e = exitMarker(py::strip(s))) {
            steps.back().exit = *e;
        } else {
            steps.back().expect.emplace_back(n, py::strip(s));
        }
    }
    return steps;
}

// re.fullmatch(".*".join(re.escape(p) for p in expected.split("...")), actual)
bool wildcardMatch(const string& expected, const string& actual) {
    vector<string> parts;
    std::size_t pos = 0;
    for (std::size_t at; (at = expected.find("...", pos)) != string::npos; pos = at + 3) parts.push_back(expected.substr(pos, at - pos));
    parts.push_back(expected.substr(pos));
    if (actual.find('\n') != string::npos && parts.size() > 1) return false;  // `.` never matches a newline
    if (parts.size() == 1) return actual == parts[0];
    if (!startsWith(actual, parts.front())) return false;
    std::size_t at = parts.front().size();
    for (std::size_t k = 1; k + 1 < parts.size(); ++k) {
        const auto hit = actual.find(parts[k], at);
        if (hit == string::npos) return false;
        at = hit + parts[k].size();
    }
    const string& last = parts.back();
    return actual.size() >= at + last.size() && actual.compare(actual.size() - last.size(), last.size(), last) == 0;
}

// ---------------------------------------------------------------------------------------------- links

bool isUrlScheme(const string& t) {
    if (t.empty() || !std::isalpha(static_cast<unsigned char>(t[0]))) return false;
    for (std::size_t i = 1; i < t.size(); ++i) {
        const char c = t[i];
        if (c == ':') return true;
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '+' || c == '.' || c == '-')) return false;
    }
    return false;
}

// LINK_RE = !?\[(?:[^\]\[]|\[[^\]]*\])*\]\(\s*<?([^)\s>]+)>?(?:\s+"[^"]*")?\s*\) , finditer group 1.
std::optional<std::pair<std::size_t, string>> linkAt(const string& s, std::size_t i) {
    std::size_t j = i;
    if (j < s.size() && s[j] == '!') ++j;
    if (j >= s.size() || s[j] != '[') return std::nullopt;
    std::size_t k = j + 1;
    while (k < s.size()) {
        if (s[k] != '[' && s[k] != ']') {
            ++k;
        } else if (s[k] == '[') {
            const auto close = s.find(']', k + 1);
            if (close == string::npos) break;
            k = close + 1;
        } else {
            break;
        }
    }
    if (k + 1 >= s.size() || s[k] != ']' || s[k + 1] != '(') return std::nullopt;
    std::size_t p = k + 2;
    while (p < s.size() && docjobs::isSpace(s[p])) ++p;
    auto tryFrom = [&](std::size_t q) -> std::optional<std::pair<std::size_t, string>> {
        std::size_t e = q;
        while (e < s.size() && s[e] != ')' && s[e] != '>' && !docjobs::isSpace(s[e])) ++e;
        if (e == q) return std::nullopt;
        const string target = s.substr(q, e - q);
        std::size_t r = e;
        auto closeAt = [&](std::size_t x) -> std::optional<std::size_t> {
            while (x < s.size() && docjobs::isSpace(s[x])) ++x;
            if (x < s.size() && s[x] == ')') return x + 1;
            return std::nullopt;
        };
        for (int withGt = (r < s.size() && s[r] == '>') ? 1 : 0; withGt >= 0; --withGt) {
            const std::size_t afterGt = r + static_cast<std::size_t>(withGt);
            // optional title: \s+"[^"]*"
            std::size_t t = afterGt;
            while (t < s.size() && docjobs::isSpace(s[t])) ++t;
            if (t > afterGt && t < s.size() && s[t] == '"') {
                const auto q2 = s.find('"', t + 1);
                if (q2 != string::npos)
                    if (const auto end = closeAt(q2 + 1)) return std::make_pair(*end, target);
            }
            if (const auto end = closeAt(afterGt)) return std::make_pair(*end, target);
        }
        return std::nullopt;
    };
    if (p < s.size() && s[p] == '<')
        if (auto r = tryFrom(p + 1)) return r;
    return tryFrom(p);
}

vector<string> linkTargets(const string& line) {
    vector<string> out;
    std::size_t i = 0;
    while (i < line.size()) {
        if (const auto m = linkAt(line, i)) {
            out.push_back(m->second);
            i = m->first;
        } else {
            ++i;
        }
    }
    return out;
}

// Python str.isalnum() for one code point (ASCII exact; other scripts treated as letters except common punctuation
// and symbol blocks).
bool isAlnumCp(char32_t c) {
    if (c < 0x80) return std::isalnum(static_cast<int>(c)) != 0;
    if (c >= 0xA0 && c <= 0xBF) return c == 0xAA || c == 0xB2 || c == 0xB3 || c == 0xB5 || c == 0xB9 || c == 0xBA || c >= 0xBC;
    if (c == 0xD7 || c == 0xF7) return false;
    if (c >= 0x2000 && c <= 0x2BFF) return false;
    if (c >= 0x3000 && c <= 0x303F) return false;
    if (c >= 0xFE30 && c <= 0xFE4F) return false;
    if (c >= 0xFF00 && c <= 0xFF0F) return false;
    if (c >= 0x1F000) return false;
    return true;
}

string slug(const string& heading) {
    static const std::regex link(R"(!?\[([^\]]*)\]\([^)]*\))");
    static const std::regex tag(R"(<[^>]+>)");
    string h = std::regex_replace(heading, link, "$1");
    h = std::regex_replace(h, tag, "");
    h = lower(py::strip(docjobs::replaceAll(h, "`", "")));
    string out;
    for (char32_t cp : py::codepoints(h)) {
        if (isAlnumCp(cp) || cp == ' ' || cp == '-' || cp == '_') py::appendUtf8(out, cp == ' ' ? U'-' : cp);
    }
    return out;
}

// ^\s{0,3}#{1,6}\s+(.*?)\s*#*\s*$ -> group 1
std::optional<string> headingText(const string& line) {
    std::size_t i = 0;
    while (i < 3 && i < line.size() && docjobs::isSpace(line[i])) ++i;
    std::size_t h = i;
    while (h < line.size() && line[h] == '#') ++h;
    if (h == i || h - i > 6) return std::nullopt;
    if (h >= line.size() || !docjobs::isSpace(line[h])) return std::nullopt;
    std::size_t b = h;
    while (b < line.size() && docjobs::isSpace(line[b])) ++b;
    std::size_t e = line.size();
    while (e > b && docjobs::isSpace(line[e - 1])) --e;
    while (e > b && line[e - 1] == '#') --e;
    while (e > b && docjobs::isSpace(line[e - 1])) --e;
    return line.substr(b, e - b);
}

// ---------------------------------------------------------------------------------------------- checker

struct Tools {
    std::optional<string> midigenesis, mcp, metricTool, ws;
};

class Checker {
public:
    Checker(fs::path root, Tools tools, std::optional<string> program, docjobs::Jobs& jobs, string ns, fs::path termsFallback)
        : root_(std::move(root)), tools_(std::move(tools)), program_(std::move(program)), jobs_(jobs), ns_(std::move(ns)),
          termsFallback_(std::move(termsFallback)) {}

    vector<string> defects;
    std::map<string, int> stats = {{"blocks", 0}, {"commands", 0}, {"counts", 0}, {"generated", 0}, {"links", 0}, {"other_hosts", 0}};
    std::optional<string> host;  // MG-1856 --host: run examples for other hosts are skipped
    bool scopeCommands = false;  // MG-1856 --scope commands: only kCommandPages

    void run(const string& section) {
        if (section == "examples") checkExamples();
        else if (section == "counts") checkCounts();
        else if (section == "generated") checkGenerated();
        else if (section == "models") checkModels();
        else if (section == "links") checkLinks();
        else if (section == "hosts") checkHosts();
    }

    string summary() const {
        if (scopeCommands)
            return "documented commands: " + std::to_string(stats.at("blocks")) + " blocks/" + std::to_string(stats.at("commands")) +
                   " commands run on " + host.value_or("every host") + ", " + std::to_string(stats.at("other_hosts")) +
                   " blocks for other hosts; " + std::to_string(defects.size()) + " defects";
        return "docs check: " + std::to_string(stats.at("blocks")) + " blocks/" + std::to_string(stats.at("commands")) +
               " commands verified, " + std::to_string(stats.at("counts")) + " count markers, " +
               std::to_string(stats.at("generated")) + " generated pages, " + std::to_string(stats.at("links")) + " links; " + std::to_string(defects.size()) + " defects";
    }

private:
    void defect(const string& cls, const string& rel, int line, const string& detail) {
        defects.push_back(cls + " " + rel + ":" + std::to_string(line) + " " + detail);
    }

    const vector<fs::path>& docs() {
        if (!docs_) {
            vector<fs::path> files;
            std::error_code ec;
            for (const auto& d : scopeCommands ? vector<string>{} : kDocDirs) {
                const fs::path base = root_ / pathFromUtf8(d);
                if (!fs::is_directory(base, ec)) continue;
                for (fs::recursive_directory_iterator it(base, ec), end; !ec && it != end; it.increment(ec))
                    if (it->is_regular_file(ec) && lower(pySuffix(utf8(it->path().filename()))) == ".md") files.push_back(it->path());
            }
            for (const auto& f : scopeCommands ? kCommandPages : kDocFiles)
                if (fs::is_regular_file(root_ / pathFromUtf8(f), ec)) files.push_back(root_ / pathFromUtf8(f));
            for (auto& f : files) f = f.lexically_normal();
            std::sort(files.begin(), files.end(), pathLess);
            files.erase(std::unique(files.begin(), files.end(),
                                    [](const fs::path& a, const fs::path& b) { return !pathLess(a, b) && !pathLess(b, a); }),
                        files.end());
            docs_ = files;
        }
        return *docs_;
    }

    string rel(const fs::path& p) const { return relPosix(root_, p); }
    static string read(const fs::path& p) { return docjobs::universal(docjobs::readBytes(p)); }

    // ---------- examples
    void checkExamples() {
        const std::map<string, std::optional<string>> toolNames = {
            {"midigenesis", tools_.midigenesis}, {"midigenesis_mcp", tools_.mcp}, {"midigenesis_ws", tools_.ws}};
        int blockNo = 0;
        for (const auto& doc : docs()) {
            const string r = rel(doc);
            for (const auto& block : verifyBlocks(read(doc))) {
                ++blockNo;
                if (const auto hosts = hostList(block.info); host && hosts && !hasWord(*hosts, *host)) {
                    ++stats["other_hosts"];
                    continue;
                }
                ++stats["blocks"];
                const auto steps = parseSteps(block);
                if (steps.empty()) {
                    defect("DRIFT", r, block.line, "mg-verify block has no `$ ` command");
                    continue;
                }
                bool online = false;
                for (const auto& st : steps) {
                    try {
                        if (const string w = networkWord(docjobs::shlexSplit(st.cmd)); !w.empty()) {
                            defect("NETWORK", r, st.line, "a documented command must run offline (" + w + "): " + head(st.cmd, 60));
                            online = true;
                        }
                    } catch (const std::exception&) {
                    }
                }
                if (online) continue;  // never run a command that would reach the network
                const string bid = ns_ + "ex" + std::to_string(blockNo);
                fs::path scratch;
                if (jobs_.enabled()) {
                    bool fresh = false;
                    scratch = jobs_.scratch(bid, &fresh);
                    if (fresh)
                        docjobs::copyTree(root_ / "examples", scratch / "examples");
                }
                // Queue every statically runnable step of the block at once (they run in order in one scratch folder).
                vector<std::optional<vector<string>>> argvs;
                for (const auto& st : steps) {
                    try {
                        auto argv = docjobs::shlexSplit(st.cmd);
                        if (argv.empty() || !toolNames.count(argv[0]) || !toolNames.at(argv[0])) break;
                        argv[0] = *toolNames.at(argv[0]);
                        argvs.push_back(argv);
                    } catch (const std::exception&) {
                        break;
                    }
                }
                vector<std::optional<docjobs::JobResult>> results;
                bool waiting = false;
                for (std::size_t k = 0; k < argvs.size(); ++k) {
                    results.push_back(jobs_.get(bid + "-" + std::to_string(k + 1), scratch, *argvs[k], kTimeout));
                    waiting = waiting || !results.back();
                }
                if (waiting) continue;  // evaluated in a later round
                for (std::size_t k = 0; k < steps.size(); ++k)
                    if (!runStep(r, steps[k], toolNames, k < results.size() ? results[k] : std::nullopt)) break;
            }
        }
    }

    bool runStep(const string& r, const Step& st, const std::map<string, std::optional<string>>& toolNames,
                 const std::optional<docjobs::JobResult>& res) {
        vector<string> argv;
        try {
            argv = docjobs::shlexSplit(st.cmd);
        } catch (const std::exception& e) {
            defect("DRIFT", r, st.line, string("cannot split command: ") + e.what());
            return false;
        }
        if (argv.empty() || !toolNames.count(argv[0])) {
            defect("FOREIGN", r, st.line, "only product tools may run in mg-verify blocks: " + head(st.cmd, 60));
            return false;
        }
        if (!toolNames.at(argv[0])) {
            defect("FOREIGN", r, st.line, "tool " + argv[0] + " was not supplied to the checker");
            return false;
        }
        ++stats["commands"];
        if (!res) return false;  // no driver
        if (res->timeout || res->startFailed) {
            defect("EXIT", r, st.line, "timeout after " + std::to_string(kTimeout) + "s: " + head(st.cmd, 60));
            return false;
        }
        const string out = docjobs::replaceAll(docjobs::decodeReplace(res->out) + "\n" + docjobs::decodeReplace(res->err), "\r\n", "\n");
        vector<string> actual;
        for (const auto& ln : docjobs::splitNl(out)) actual.push_back(py::strip(ln));
        bool ok = true;
        if (res->exit != st.exit) {
            defect("EXIT", r, st.line,
                   "exit " + std::to_string(res->exit) + ", documented " + std::to_string(st.exit) + ": " + head(st.cmd, 60));
            ok = false;
        }
        std::size_t i = 0;
        for (const auto& [n, exp] : st.expect) {
            if (exp == "...") continue;
            while (i < actual.size() && !wildcardMatch(exp, actual[i])) ++i;
            if (i == actual.size()) {
                defect("DRIFT", r, n, "documented output not found (in order): " + head(exp, 80));
                ok = false;
                break;
            }
            ++i;
        }
        return ok;
    }

    // ---------- hosts (MG-1856)
    void checkHosts() {
        for (const auto& doc : docs()) {
            const string r = rel(doc);
            if (!hasWord(kCommandPages, r)) continue;
            for (const auto& block : fencedBlocks(read(doc))) {
                int productLine = 0, promptLine = 0;
                for (const auto& [n, line] : block.lines) {
                    bool prompted = false;
                    if (isProductLine(line, &prompted) && !productLine) productLine = n;
                    if (startsWith(lstrip(line), "$ ") && !promptLine) promptLine = n;
                    (void)prompted;
                }
                const bool verify = hasWord(block.info, "mg-verify"), usage = hasWord(block.info, "mg-usage");
                if (usage) {
                    if (promptLine) defect("USAGE", r, promptLine, "a usage synopsis (mg-usage) holds no `$ ` command; make it a run example");
                    continue;
                }
                if (verify) {
                    const auto hosts = hostList(block.info);
                    if (!hosts) {
                        defect("HOST", r, block.line, "run example has no host tag (host=windows,linux,macos or a subset)");
                        continue;
                    }
                    for (const auto& h : *hosts)
                        if (!hasWord(kHosts, h)) defect("HOST", r, block.line, "unknown host '" + h + "' (windows, linux or macos)");
                    continue;
                }
                if (productLine)
                    defect("UNVERIFIED", r, productLine,
                           "product-tool command outside a run example (mg-verify host=...) or usage synopsis (mg-usage)");
            }
        }
    }

    // ---------- counts
    struct Count {
        std::optional<long long> value;
        string why;
        bool waiting = false;
    };

    static std::optional<long long> lastLineCount(const docjobs::JobResult& r, const string& noun) {
        vector<string> lines;
        for (const auto& ln : splitLines(docjobs::decodeReplace(r.out)))
            if (!py::strip(ln).empty()) lines.push_back(py::strip(ln));
        if (r.exit != 0 || lines.empty()) return std::nullopt;
        const std::regex rx("(\\d+) " + noun);
        std::smatch m;
        if (!std::regex_match(lines.back(), m, rx)) return std::nullopt;
        return py::parseInt(m[1].str());
    }

    Count actualCount(const string& kind) {
        if (auto it = counts_.find(kind); it != counts_.end()) return it->second;
        Count c;
        const string id = ns_ + "count-" + kind;
        const fs::path tmp = jobs_.enabled() ? jobs_.scratch(id) : fs::path();
        const string mg = tools_.midigenesis.value_or("");
        auto timedOut = [&](const docjobs::JobResult& r) {
            if (r.timeout || r.startFailed) {
                c.why = r.rcText;
                return true;
            }
            return false;
        };
        if (kind == "strategies" || kind == "presets") {
            const auto r = jobs_.get(id, tmp, {mg, kind == "strategies" ? "catalog" : "presets"}, kTimeout);
            if (!r) c.waiting = true;
            else if (!timedOut(*r)) c.value = lastLineCount(*r, kind);
        } else if (kind == "mgl-constructs") {
            const auto r = jobs_.get(id, tmp, {mg, "mgl", "coverage"}, kTimeout);
            if (!r) {
                c.waiting = true;
            } else if (!timedOut(*r)) {
                static const std::regex rx(R"((\d+) constructs)");
                std::smatch m;
                const string out = docjobs::decodeReplace(r->out);
                if (r->exit == 0 && std::regex_search(out, m, rx)) c.value = py::parseInt(m[1].str());
            }
        } else if (kind == "metrics") {
            if (!tools_.metricTool) {
                c.why = "metric_tool not supplied (--metric-tool)";
            } else {
                vector<string> argv{*tools_.metricTool};
                if (program_) argv.push_back(*program_);
                argv.push_back("write-docs");
                argv.push_back(utf8(tmp));
                const auto r = jobs_.get(id, tmp, argv, kTimeout);
                if (!r) {
                    c.waiting = true;
                } else if (!timedOut(*r)) {
                    static const std::regex rx(R"(Registered metrics: \*\*(\d+)\*\*)");
                    std::smatch m;
                    std::error_code ec;
                    const fs::path cat = tmp / "metric-catalog.md";
                    const string text = fs::is_regular_file(cat, ec) ? read(cat) : string();
                    if (r->exit == 0 && std::regex_search(text, m, rx)) c.value = py::parseInt(m[1].str());
                }
            }
        } else if (kind == "mcp-tools") {
            if (!tools_.mcp) c.why = "midigenesis_mcp not supplied (--mcp)";
            else mcpToolCount(tmp, id, c);
        }
        if (c.waiting) return c;  // not cached: asked again next round
        if (!c.value && c.why.empty()) c.why = "the product did not report a count";
        counts_[kind] = c;
        return c;
    }

    // tools/list over stdio (legacy initialize handshake); follows nextCursor pagination.
    void mcpToolCount(const fs::path& cwd, const string& id, Count& c) {
        std::set<string> names;
        std::optional<string> cursor;  // JSON text of nextCursor
        for (int page = 0; page < 50; ++page) {
            const string params = cursor ? "{\"cursor\": " + *cursor + "}" : "{}";
            const string stdinText =
                "{\"jsonrpc\": \"2.0\", \"id\": 1, \"method\": \"initialize\", \"params\": {\"protocolVersion\": "
                "\"2025-11-25\", \"capabilities\": {}, \"clientInfo\": {\"name\": \"docs-check\", \"version\": \"1\"}}}\n"
                "{\"jsonrpc\": \"2.0\", \"method\": \"notifications/initialized\"}\n"
                "{\"jsonrpc\": \"2.0\", \"id\": 2, \"method\": \"tools/list\", \"params\": " + params + "}\n";
            const auto r = jobs_.get(id + "-p" + std::to_string(page), cwd, {*tools_.mcp, "--quiet", "--root", utf8(cwd)},
                                     kTimeout, &stdinText);
            if (!r) {
                c.waiting = true;
                return;
            }
            if (r->timeout || r->startFailed) {
                c.why = r->rcText;
                return;
            }
            std::optional<py::Value> result;
            for (const auto& line : splitLines(docjobs::decodeReplace(r->out))) {
                const auto msg = py::loads(line);
                if (!msg || !msg->isObj()) continue;
                const py::Value* mid = msg->find("id");
                if (mid && mid->isNumber() && !mid->isBool() && mid->real() == 2.0) {
                    const py::Value* res = msg->find("result");
                    result = res ? *res : py::Value();
                }
            }
            if (!result || !result->isObj()) return;  // value None
            if (const py::Value* tools = result->find("tools"); tools && tools->isArr())
                for (const auto& t : tools->items()) names.insert(t.isObj() && t.find("name") ? py::dumps(*t.find("name")) : "null");
            const py::Value* next = result->find("nextCursor");
            if (!next || !next->truthy()) {
                c.value = static_cast<long long>(names.size());
                return;
            }
            cursor = py::dumps(*next);
        }
    }

    void checkCounts() {
        static const std::regex countRe(R"(<!--\s*count:([A-Za-z0-9_-]+)\s*-->\s*(\d+))");
        for (const auto& doc : docs()) {
            const string r = rel(doc);
            for (const auto& [n, line] : linesWithoutFences(read(doc))) {
                for (std::sregex_iterator it(line.begin(), line.end(), countRe), end; it != end; ++it) {
                    const string kind = (*it)[1].str();
                    const string documentedText = (*it)[2].str();
                    ++stats["counts"];
                    if (std::find(kCountKinds.begin(), kCountKinds.end(), kind) == kCountKinds.end()) {
                        defect("COUNT-KIND", r, n, "unknown count kind '" + kind + "' (known: " + docjobs::join(kCountKinds, ", ") + ")");
                        continue;
                    }
                    const Count c = actualCount(kind);
                    if (c.waiting) continue;
                    const auto documented = py::parseInt(documentedText);
                    if (!c.value) defect("COUNT", r, n, kind + ": cannot obtain the product count (" + c.why + ")");
                    else if (!documented || *c.value != *documented)
                        defect("COUNT", r, n, kind + ": documented " + std::to_string(documented.value_or(-1)) + ", product reports " +
                                                  std::to_string(*c.value));
                }
            }
        }
    }

    // ---------- generated pages
    void checkGenerated() {
        const string mg = tools_.midigenesis.value_or("");
        for (const auto& [r, sub] : kGenerated) {
            const fs::path page = root_ / pathFromUtf8(r);
            std::error_code ec;
            if (!fs::is_regular_file(page, ec)) continue;
            ++stats["generated"];
            const string id = ns_ + "gen-" + sub;
            const fs::path tmp = jobs_.enabled() ? jobs_.scratch(id) : fs::path();
            const fs::path out = tmp / "page";
            const auto res = jobs_.get(id, tmp, {mg, "mgl", sub, "--out", utf8(out)}, kTimeout);
            if (!res) continue;
            if (res->exit != 0 || !fs::is_regular_file(out, ec)) {
                defect("GENERATED", r, 1, "`midigenesis mgl " + sub + "` failed (exit " + std::to_string(res->exit) + ")");
                continue;
            }
            const string want = docjobs::replaceAll(docjobs::readBytes(out), "\r\n", "\n");
            const string have = docjobs::replaceAll(docjobs::readBytes(page), "\r\n", "\n");
            if (have != want)
                defect("GENERATED", r, 1, "stale: differs from `midigenesis mgl " + sub + "` (regenerate with --out " + r + ")");
        }
    }

    // ---------- removed models
    vector<string> removedTerms() const {
        std::error_code ec;
        fs::path p = root_ / pathFromUtf8(kTermsFile);
        if (!fs::is_regular_file(p, ec)) p = termsFallback_ / pathFromUtf8(kTermsFile);
        vector<string> out;
        for (const auto& t : splitLines(read(p)))
            if (!py::strip(t).empty()) out.push_back(lower(py::strip(t)));
        return out;
    }

    void checkModels() {
        const auto terms = removedTerms();
        for (const auto& doc : docs()) {
            const string r = rel(doc);
            if (r == kModelExempt) continue;
            int n = 0;
            for (const auto& line : docjobs::splitNl(read(doc))) {
                ++n;
                const string low = lower(line);
                std::optional<string> hit;
                for (const auto& t : terms)
                    if (low.find(t) != string::npos) {
                        hit = t;
                        break;
                    }
                if (!hit) continue;
                bool context = false;
                for (const auto& c : kRemovalContext) context = context || low.find(c) != string::npos;
                if (!context) defect("MODEL", r, n, "removed model named without removal context: " + *hit);
            }
        }
    }

    // ---------- links
    const std::set<string>& anchors(const fs::path& path) {
        const string key = utf8(path);
        auto it = anchorCache_.find(key);
        if (it != anchorCache_.end()) return it->second;
        std::set<string> out;
        std::map<string, int> seen;
        const string text = read(path);
        for (const auto& [n, line] : linesWithoutFences(text)) {
            if (const auto h = headingText(line)) {
                const string s = slug(*h);
                const int k = seen[s];
                out.insert(k == 0 ? s : s + "-" + std::to_string(k));
                seen[s] = k + 1;
            }
        }
        static const std::regex named(R"x(<a\s+(?:name|id)="([^"]+)")x");
        for (std::sregex_iterator m(text.begin(), text.end(), named), end; m != end; ++m) out.insert((*m)[1].str());
        return anchorCache_.emplace(key, std::move(out)).first->second;
    }

    void checkLinks() {
        static const std::regex codespan("`+[^`]*`+");
        static const std::regex refdef(R"(^\s*\[[^\]]+\]:\s*(\S+))");
        std::error_code ec;
        const fs::path rootResolved = fs::weakly_canonical(root_, ec);
        for (const auto& doc : docs()) {
            const string r = rel(doc);
            for (const auto& [n, rawLine] : linesWithoutFences(read(doc))) {
                const string line = std::regex_replace(rawLine, codespan, "");
                auto targets = linkTargets(line);
                std::smatch m;
                if (std::regex_search(line, m, refdef)) targets.push_back(m[1].str());
                for (const auto& t : targets) {
                    if (isUrlScheme(t)) continue;
                    ++stats["links"];
                    const auto hash = t.find('#');
                    const string pathPart = t.substr(0, hash);
                    const string anchor = hash == string::npos ? string() : t.substr(hash + 1);
                    const fs::path target = pathPart.empty() ? doc : doc.parent_path() / pathFromUtf8(docjobs::replaceAll(pathPart, "%20", " "));
                    const fs::path resolved = fs::weakly_canonical(target, ec);
                    const auto relToRoot = resolved.lexically_relative(rootResolved);
                    const string relText = utf8(relToRoot);
                    if (relToRoot.empty() || relText == ".." || startsWith(relText, "../")) {
                        // a path equal to the root is inside it (relative_to gives ".")
                        if (lower(utf8(resolved)) != lower(utf8(rootResolved))) {
                            defect("LINK", r, n, "link leaves the repository: " + t);
                            continue;
                        }
                    }
                    if (!fs::exists(target, ec)) {
                        defect("LINK", r, n, "missing link target: " + t);
                        continue;
                    }
                    if (!anchor.empty() && fs::is_regular_file(target, ec) && lower(pySuffix(utf8(target.filename()))) == ".md")
                        if (!anchors(target).count(lower(anchor))) defect("ANCHOR", r, n, "no heading for anchor: " + t);
                }
            }
        }
    }

    fs::path root_;
    Tools tools_;
    std::optional<string> program_;
    docjobs::Jobs& jobs_;
    string ns_;
    fs::path termsFallback_;
    std::optional<vector<fs::path>> docs_;
    std::map<string, Count> counts_;
    std::map<string, std::set<string>> anchorCache_;
};

// ---------------------------------------------------------------------------------------------- options

struct Options {
    Tools tools;
    std::optional<string> program, only, root, host, scope;
    docjobs::Jobs jobs;
    string usageError;
};

Options parse(const Context& ctx) {
    vector<string> args = ctx.args;
    Options o;
    o.jobs = docjobs::Jobs::fromArgs(args);
    for (std::size_t i = 0; i < args.size(); ++i) {
        const string& a = args[i];
        auto value = [&](std::optional<string>& slot) {
            if (i + 1 < args.size()) slot = args[++i];
            else o.usageError = "argument " + a + ": expected one argument";
        };
        if (a == "--midigenesis") value(o.tools.midigenesis);
        else if (a == "--mcp") value(o.tools.mcp);
        else if (a == "--metric-tool") value(o.tools.metricTool);
        else if (a == "--ws") value(o.tools.ws);
        else if (a == "--program") value(o.program);
        else if (a == "--only") value(o.only);
        else if (a == "--host") value(o.host);
        else if (a == "--scope") value(o.scope);
        else o.usageError = "unrecognized arguments: " + a;
    }
    return o;
}

fs::path termsFallback(const Context& ctx) {
    std::error_code ec;
    if (const auto found = findRoot(fs::current_path(ec))) return *found;
    return ctx.root;
}

// Resolves the tool paths (exit 2 when one is not a file). Returns false after printing the message.
bool resolveTools(Tools& t) {
    for (auto* slot : {&t.midigenesis, &t.mcp, &t.metricTool, &t.ws}) {
        if (!*slot) continue;
        std::error_code ec;
        const fs::path p = fs::absolute(pathFromUtf8(**slot), ec).lexically_normal();
        if (!fs::is_regular_file(p, ec)) {
            std::cout << "docs check: tool not found: " << **slot << "\n";
            return false;
        }
        *slot = utf8(p);
    }
    return true;
}

int needDriver() {
    std::cout << "docs-check: program runs need the CMake driver (--work)\n";
    return kExitError;
}

int run(const Context& ctx) {
    Options o = parse(ctx);
    if (!o.usageError.empty()) {
        std::cout << "docs check: " << o.usageError << "\n";
        return kExitError;
    }
    if (!o.tools.midigenesis) {
        std::cout << "docs check: the following arguments are required: --midigenesis\n";
        return kExitError;
    }
    if (!resolveTools(o.tools)) return kExitError;
    vector<string> only = kSections;
    if (o.only) {
        // [s.strip() for s in only.split(",") if s.strip()]
        only.clear();
        std::size_t start = 0;
        const string& s = *o.only;
        for (std::size_t i = 0; i <= s.size(); ++i)
            if (i == s.size() || s[i] == ',') {
                const string part = py::strip(s.substr(start, i - start));
                if (!part.empty()) only.push_back(part);
                start = i + 1;
            }
    }
    vector<string> bad;
    for (const auto& s : only)
        if (std::find(kSections.begin(), kSections.end(), s) == kSections.end()) bad.push_back(s);
    if (!bad.empty()) {
        std::cout << "docs check: unknown section(s) " << docjobs::join(bad, ", ") << "; known: " << docjobs::join(kSections, ", ") << "\n";
        return kExitError;
    }
    if (o.host && !hasWord(kHosts, *o.host)) {
        std::cout << "docs check: --host must be windows, linux or macos\n";
        return kExitError;
    }
    if (o.scope && *o.scope != "commands") {
        std::cout << "docs check: --scope must be commands\n";
        return kExitError;
    }
    Checker c(ctx.root, o.tools, o.program, o.jobs, "", termsFallback(ctx));
    c.host = o.host;
    c.scopeCommands = o.scope.has_value();
    for (const auto& s : only) c.run(s);
    if (o.jobs.missingDriver()) return needDriver();
    if (o.jobs.pending()) return o.jobs.flush();
    for (const auto& d : c.defects) std::cout << d << "\n";
    std::cout << c.summary() << "\n";
    return c.defects.empty() ? kExitOk : kExitDefects;
}

// ---------------------------------------------------------------------------------------------- self-test
// Folds tests/scripts/test_docs_check.py: a small documentation tree that passes, nine copies with one planted
// defect class each, and a missing tool. Needs the driver and --midigenesis; without them (the global
// `mg_repo_check self-test`) only the in-process cases run (command splitting, wildcard, link and heading parsing).

const char* const kCleanReadme =
    "# Clean\n\nSee [guide](docs/guides/g.md#second-heading) and [top](#clean) and [web](https://example.invalid/x).\n\n"
    "```console mg-verify host=windows,linux,macos\n"
    "$ midigenesis generate --preset ambient --form a:4 --seed 5 --out a.mid\n"
    "wrote a.mid bars=4 ...\n"
    "$ midigenesis validate a.mid\n"
    "# comment lines are ignored\n"
    "$ midigenesis validate does-not-exist.mid\n"
    "[exit 3]\n"
    "```\n\n"
    "The catalog has <!--count:strategies-->{n} strategies.\n";
const char* const kGuide = "# Guide\n\n## Second heading\n\n```text\n[not a link](missing.md)\n```\n";

void inProcessCases(Cases& c) {
    auto split = [](const string& s) {
        try {
            return docjobs::join(docjobs::shlexSplit(s), "|");
        } catch (const std::exception& e) {
            return string("ERR ") + e.what();
        }
    };
    c.expect("shlex quotes", split("a 'b c' \"d \\\" e\" f\\ g") == "a|b c|d \" e|f g");
    c.expect("shlex empty quoted", split("a '' b") == "a||b");
    c.expect("shlex unclosed", split("a 'b") == "ERR No closing quotation");
    c.expect("shlex trailing escape", split("a \\") == "ERR No escaped character");
    c.expect("wildcard", wildcardMatch("wrote a.mid bars=4 ...", "wrote a.mid bars=4 notes=12") &&
                             !wildcardMatch("wrote a.mid bars=5 ...", "wrote a.mid bars=4 notes=12") &&
                             wildcardMatch("a...b...c", "aXbYc") && !wildcardMatch("ab...ba", "aba"));
    c.expect("links", linkTargets("See [g](docs/g.md#x) and [a [b] c](u) and ![i](<p.png> \"t\")") ==
                          vector<string>{"docs/g.md#x", "u", "p.png"});
    c.expect("heading slug", headingText("## Second heading ##") == std::optional<string>("Second heading") &&
                                 slug("Second `heading` [x](y)") == "second-heading-x" && !headingText("##x"));
}

struct SelfCase {
    string cls, only;
    std::function<void(const fs::path&)> plant;
};

void editFile(const fs::path& root, const string& relPath, const string& from, const string& to) {
    const fs::path p = root / pathFromUtf8(relPath);
    string text = docjobs::readBytes(p);
    const auto at = text.find(from);
    if (at != string::npos) text = text.substr(0, at) + to + text.substr(at + from.size());
    docjobs::writeBytes(p, text);
}

void appendFile(const fs::path& root, const string& relPath, const string& extra) {
    const fs::path p = root / pathFromUtf8(relPath);
    docjobs::writeBytes(p, docjobs::readBytes(p) + extra);
}

void selfTest(Cases& c, const Context& ctx) {
    inProcessCases(c);
    Options o = parse(ctx);
    if (!o.jobs.enabled() || !o.tools.midigenesis) return;
    if (!resolveTools(o.tools)) {
        c.expect("tool", false, "midigenesis not found");
        return;
    }
    docjobs::Jobs& jobs = o.jobs;
    const string mg = *o.tools.midigenesis;
    const fs::path self = jobs.work() / "self";
    const fs::path baseOut = jobs.scratch("self-base");
    const auto catalog = jobs.get("self-catalog", baseOut, {mg, "catalog"}, 120);
    const auto modelRef = jobs.get("self-examples", baseOut, {mg, "mgl", "examples", "--out", utf8(baseOut / "model-reference.md")});
    const auto coverage = jobs.get("self-coverage", baseOut, {mg, "mgl", "coverage", "--out", utf8(baseOut / "coverage-matrix.md")});
    if (jobs.pending()) std::exit(jobs.flush());
    if (!catalog || !modelRef || !coverage || modelRef->exit || coverage->exit) {
        c.expect("clean tree inputs", false, "the product commands for the clean tree failed");
        return;
    }
    // Independent count: number of catalog rows (tab-separated), not the summary line the checker reads.
    int rows = 0;
    for (const auto& ln : splitLines(docjobs::universal(docjobs::decodeReplace(catalog->out))))
        if (std::count(ln.begin(), ln.end(), '\t') >= 3) ++rows;
    const string term = py::split(docjobs::readBytes(ctx.root / pathFromUtf8(kTermsFile))).at(0);

    const fs::path clean = self / "clean";
    std::error_code ec;
    if (!fs::exists(clean / ".ready", ec)) {
        docjobs::writeBytes(clean / "README.md", docjobs::replaceAll(kCleanReadme, "{n}", std::to_string(rows)));
        docjobs::writeBytes(clean / "docs" / "guides" / "g.md", string(kGuide) + "\nThe " + term + " engine was removed in round 2.\n");
        const fs::path labMgl = clean / "tests" / "resources" / "generated" / "reference" / "mgl";
        docjobs::writeBytes(labMgl / "model-reference.md", docjobs::readBytes(baseOut / "model-reference.md"));
        docjobs::writeBytes(labMgl / "coverage-matrix.md", docjobs::readBytes(baseOut / "coverage-matrix.md"));
        docjobs::writeBytes(clean / ".ready", "");
    }
    const vector<SelfCase> cases = {
        {"DRIFT", "examples", [](const fs::path& r) { editFile(r, "README.md", "wrote a.mid bars=4", "wrote a.mid bars=5"); }},
        {"EXIT", "examples", [](const fs::path& r) { editFile(r, "README.md", "[exit 3]", "[exit 0]"); }},
        {"FOREIGN", "examples", [](const fs::path& r) { editFile(r, "README.md", "$ midigenesis validate a.mid", "$ git --version"); }},
        {"COUNT", "counts", [](const fs::path& r) { editFile(r, "README.md", "-->", "-->1"); }},
        {"COUNT-KIND", "counts", [](const fs::path& r) { editFile(r, "README.md", "count:strategies", "count:widgets"); }},
        {"GENERATED", "generated", [](const fs::path& r) { appendFile(r, "tests/resources/generated/reference/mgl/coverage-matrix.md", "stale line\n"); }},
        {"MODEL", "models", [term](const fs::path& r) { appendFile(r, "docs/guides/g.md", "Use the " + term + " engine for melodies.\n"); }},
        {"LINK", "links", [](const fs::path& r) { appendFile(r, "docs/guides/g.md", "[gone](nowhere.md)\n"); }},
        {"ANCHOR", "links", [](const fs::path& r) { editFile(r, "README.md", "#second-heading", "#third-heading"); }},
        // MG-1856
        {"HOST", "hosts", [](const fs::path& r) { editFile(r, "README.md", " host=windows,linux,macos", ""); }},
        {"UNVERIFIED", "hosts", [](const fs::path& r) { appendFile(r, "README.md", "\n```text\nmidigenesis presets\n```\n"); }},
        {"USAGE", "hosts", [](const fs::path& r) { appendFile(r, "README.md", "\n```text mg-usage\n$ midigenesis presets\n```\n"); }},
        {"NETWORK", "examples", [](const fs::path& r) {
             editFile(r, "README.md", "$ midigenesis validate a.mid\n", "$ midigenesis validate a.mid --endpoint http://127.0.0.1:1234\n");
         }},
    };
    const fs::path fallback = ctx.root;
    auto evaluate = [&](const fs::path& root, const string& onlyList, const string& ns) {
        Checker chk(root, o.tools, std::nullopt, jobs, ns, fallback);
        std::size_t start = 0;
        for (std::size_t i = 0; i <= onlyList.size(); ++i)
            if (i == onlyList.size() || onlyList[i] == ',') {
                chk.run(onlyList.substr(start, i - start));
                start = i + 1;
            }
        return chk;
    };
    vector<string> failures;
    int detected = 0;
    const Checker cleanRun = evaluate(clean, "examples,counts,generated,models,links,hosts", "clean-");
    vector<std::pair<const SelfCase*, Checker>> runs;
    for (std::size_t i = 0; i < cases.size(); ++i) {
        const fs::path root = self / ("case" + std::to_string(i));
        if (!fs::exists(root / ".ready", ec)) {
            fs::remove_all(root, ec);
            docjobs::copyTree(clean, root);
            cases[i].plant(root);
        }
        runs.emplace_back(&cases[i], evaluate(root, cases[i].only, "case" + std::to_string(i) + "-"));
    }
    if (jobs.pending()) std::exit(jobs.flush());
    if (!cleanRun.defects.empty()) {
        failures.push_back("clean tree must pass, got exit 1:\n" + docjobs::join(cleanRun.defects, "\n"));
    }
    c.expect("clean tree passes", cleanRun.defects.empty());
    for (const auto& [k, chk] : runs) {
        bool hit = false;
        for (const auto& d : chk.defects) hit = hit || d.substr(0, d.find(' ')) == k->cls;
        if (!chk.defects.empty() && hit) ++detected;
        else failures.push_back(k->cls + ": not detected (exit " + std::to_string(chk.defects.empty() ? 0 : 1) + "):\n" +
                                docjobs::join(chk.defects, "\n"));
        c.expect("planted " + k->cls, !chk.defects.empty() && hit);
    }
    // missing tool must exit 2
    {
        Tools t = o.tools;
        t.midigenesis = utf8(self / "no-such.exe");
        std::ostringstream sink;
        auto* old = std::cout.rdbuf(sink.rdbuf());
        const bool refused = !resolveTools(t);
        std::cout.rdbuf(old);
        if (refused) ++detected;
        else failures.push_back("missing tool must exit 2");
        c.expect("missing tool exits 2", refused);
    }
    for (const auto& f : failures) std::cout << "FAIL " << f << "\n";
    if (failures.empty()) std::cout << "docs check selftest: all " << detected << " defects detected\n";
}

}  // namespace

MG_REPO_CHECK(docs_check, "docs-check", "MG-300: documented commands, counts, generated pages and links", run, selfTest);

}  // namespace mg::repo_check
