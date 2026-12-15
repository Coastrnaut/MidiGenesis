// song-album-guide (CTest docs.song_album_guide_mg640, docs.song_album_guide_negative; MG-849): MG-640
// check of the song and album guide (folded into docs/guides/ai-composer.md under kGuidePart, owner decision 97; the
// part is read as the page was before the fold, folded_doc.h) against the live
// product catalogues. Port of the former scripts/song_album_guide_check.py with the same rules, defect lines and exit
// codes. The product tools are started by tests/repo_check/r6-273/song_album_driver.cmake (cmake -P), which writes
// their output into a catalogue folder; this subcommand reads only those files and the guide (it starts no process).
//   mg_repo_check song-album-guide --catalogue DIR [--guide PATH] [--write]
//   mg_repo_check song-album-guide --catalogue DIR self-test          (the old --self-test on the live catalogues)
//   mg_repo_check song-album-guide --plant DIR [--guide PATH]         (writes the planted guides, parity record)
//   mg_repo_check song-album-guide mcp-request --page OUT --err ERR --out REQUEST
//       (driver helper: writes the next tools/list request; exit 0 next page, 3 no further page, 2 no answer)
// Live catalogues: usage texts of `midigenesis` (no arguments, mgl, judge, listen), `midigenesis_ws` (no arguments,
// album), `midigenesis_mcp --help`, `midigenesis_ws_mcp --help`; `tools/list` of both MCP servers (the ws server on a
// fresh workspace); `metric_tool write-docs` -> metric-registry.json ids; `midigenesis presets` ids.
// Guide rules (contract: specs/640-mg-640-song-and-album-guide/contracts/guide-check.md): commands and options exist
// (or are run in an mg-verify block), presets are live, dotted spans are known tools or metrics, every step under
// `## One song` / `## An album` names a verified command or tool, policy phrases present, no musical-quality claims,
// pending ids only under `## Not yet available`, and the generated reference block equals the live catalogue text.
// Output: `<CLASS> <file>:<line> <detail>` per defect, then
//   `song album guide: S steps, C commands, T tools, M metrics, P presets checked; D defects`.
// Exit 0 clean, 1 defects, 2 usage error or missing tool/catalogue. No network access.
#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "a11y_text.h"
#include "checks/folded_doc.h"
#include "helpers/py_json.h"
#include "repo_check.h"
#include "ux_json.h"

namespace mg::repo_check {
namespace {

const char* kGuideRel = "docs/guides/ai-composer.md";
const char* kGuidePart = "## Reference: Making a full song and an album (MG-640)";
const std::vector<std::string> kTools = {"midigenesis", "midigenesis_ws", "midigenesis_mcp", "midigenesis_ws_mcp"};
const std::string kGenStart = "<!-- mg640:generated:start -->";
const std::string kGenEnd = "<!-- mg640:generated:end -->";
const std::vector<std::string> kStepSections = {"One song", "An album"};
const std::string kPendingSection = "Not yet available";
// MG-642 (real song production check) passed on 2026-12-03; the Budget section cites its record (RP-178 F8-02), so it
// is no longer a pending id. MG-636, MG-637, MG-638 and MG-641 passed and are described in the stages where they apply
// (RP-178 F8-08). MG-633 passed as a core-only feature that no command runs yet: the guide describes it under
// 'Not yet available' without naming the id, and the id stays guarded so no stage advertises it as runnable.
const std::vector<std::string> kPendingIds = {"MG-633"};
const std::vector<std::string> kPolicyPhrases = {
    "nothing connects", "consent", "reserve", "never silent", "never resent automatically", "never switches", "guards",
    "blind", "both orders", "spend cap", "approve", "locked", "stale", "draft", "every reason",
    "cannot be saved, nothing is sent", "reopening a workspace never contacts a provider"};
const std::vector<std::string> kQualityClaims = {
    "sounds good", "sounds great", "great-sounding", "good-sounding", "high-quality music", "high quality music",
    "better music", "better songs", "better song", "hit song", "radio-ready", "professional-sounding", "beautiful",
    "catchy", "guaranteed"};
const std::vector<std::string> kFileExt = {".mgl", ".mid", ".json", ".jsonl", ".md", ".mgproj", ".csv", ".wav",
                                           ".txt", ".exe", ".py", ".cpp", ".h"};
const std::vector<std::string> kClasses = {"UNKNOWN-COMMAND", "UNKNOWN-OPTION", "UNKNOWN-TOOL", "UNKNOWN-METRIC",
                                           "UNKNOWN-PRESET", "STEP-NO-COMMAND", "POLICY-MISSING", "QUALITY-CLAIM",
                                           "PENDING-OUTSIDE", "GENERATED-STALE", "GENERATED-MISSING"};

bool contains(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

bool isWord(const std::string& a) {  // ^[a-z][a-z0-9-]*$
    if (a.empty() || !(a[0] >= 'a' && a[0] <= 'z')) return false;
    return std::all_of(a.begin(), a.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'; });
}

std::vector<std::string> options(const std::string& s) {  // OPT_RE.findall
    static const std::regex re("--[a-z][a-z0-9-]*");
    std::vector<std::string> out;
    for (std::sregex_iterator m(s.begin(), s.end(), re), e; m != e; ++m) out.push_back(m->str());
    return out;
}

std::string joinSp(const std::vector<std::string>& v, std::size_t from = 0) {
    std::string out;
    for (std::size_t k = from; k < v.size(); ++k) {
        if (k > from) out += ' ';
        out += v[k];
    }
    return out;
}

// ---------------------------------------------------------------------------------------------- shlex.split(posix)
struct ShlexError {
    std::string what;
};

std::vector<std::string> shlexSplit(const std::string& s) {
    std::vector<std::string> out;
    std::string tok;
    bool have = false;
    std::size_t i = 0;
    auto ws = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    while (i < s.size()) {
        const char c = s[i];
        if (ws(c)) {
            if (have) out.push_back(tok);
            tok.clear();
            have = false;
            ++i;
        } else if (c == '\\') {
            if (i + 1 >= s.size()) throw ShlexError{"No escaped character"};
            tok += s[i + 1];
            have = true;
            i += 2;
        } else if (c == '\'') {
            const auto e = s.find('\'', i + 1);
            if (e == std::string::npos) throw ShlexError{"No closing quotation"};
            tok += s.substr(i + 1, e - i - 1);
            have = true;
            i = e + 1;
        } else if (c == '"') {
            ++i;
            bool closed = false;
            while (i < s.size()) {
                if (s[i] == '"') {
                    closed = true;
                    ++i;
                    break;
                }
                if (s[i] == '\\') {
                    if (i + 1 >= s.size()) throw ShlexError{"No escaped character"};
                    const char n = s[i + 1];
                    if (n != '"' && n != '\\') tok += '\\';
                    tok += n;
                    i += 2;
                    continue;
                }
                tok += s[i++];
            }
            if (!closed) throw ShlexError{"No closing quotation"};
            have = true;
        } else {
            tok += c;
            have = true;
            ++i;
        }
    }
    if (have) out.push_back(tok);
    return out;
}

// ---------------------------------------------------------------------------------------------- catalogue
using Path = std::vector<std::string>;
struct Catalogue {
    std::map<std::string, std::map<Path, std::set<std::string>>> commands;
    std::map<std::string, std::pair<std::string, std::string>> tools;  // name -> (server, description)
    std::map<std::string, std::string> metrics;
    std::map<std::string, std::string> presets;
};

struct CatalogueError {
    std::string what;
};

void parseUsage(const std::string& tool, const std::string& text, Catalogue& cat) {
    std::vector<Path> last;
    bool haveLast = false;
    for (const auto& raw : a11y::splitNl(ux::replaceAll(text, "\r\n", "\n"))) {
        auto toks = py::split(raw);
        if (!toks.empty() && toks[0] == "usage:") toks.erase(toks.begin());
        if (!toks.empty() && haveLast && std::string("[(-").find(toks[0][0]) != std::string::npos) {
            for (const auto& p : last)
                for (const auto& o : options(joinSp(toks))) cat.commands[tool][p].insert(o);
            continue;
        }
        haveLast = false;
        if (toks.empty() || toks[0] != tool) continue;
        std::vector<std::string> rest(toks.begin() + 1, toks.end());
        std::vector<Path> paths = {Path{}};
        std::size_t i = 0;
        while (i < rest.size()) {
            std::vector<std::string> alts;
            std::size_t start = 0;
            while (true) {
                const auto bar = rest[i].find('|', start);
                alts.push_back(rest[i].substr(start, bar == std::string::npos ? std::string::npos : bar - start));
                if (bar == std::string::npos) break;
                start = bar + 1;
            }
            if (!std::all_of(alts.begin(), alts.end(), isWord)) break;
            std::vector<Path> next;
            for (const auto& p : paths)
                for (const auto& a : alts) {
                    Path q = p;
                    q.push_back(a);
                    next.push_back(q);
                }
            paths = std::move(next);
            ++i;
        }
        const auto opts = options(joinSp(rest, i));
        for (const auto& p : paths) cat.commands[tool][p].insert(opts.begin(), opts.end());
        last = paths;
        haveLast = true;
    }
}


struct Run {
    std::string rc;
    std::string out;  // stdout + "\n" + stderr, as the Python check combined them
};

class CatalogueFiles {
public:
    explicit CatalogueFiles(fs::path dir) : dir_(std::move(dir)) {}
    std::optional<Run> run(const std::string& stem) const {
        const auto rc = readText(dir_ / pathFromUtf8(stem + ".rc"));
        if (!rc) return std::nullopt;
        Run r;
        r.rc = trim(*rc);
        r.out = readText(dir_ / pathFromUtf8(stem + ".out")).value_or("") + "\n" +
                readText(dir_ / pathFromUtf8(stem + ".err")).value_or("");
        return r;
    }
    const fs::path& dir() const { return dir_; }

private:
    fs::path dir_;
};

bool numericRc(const std::string& rc) {
    if (rc.empty()) return false;
    std::size_t k = rc[0] == '-' ? 1 : 0;
    if (k >= rc.size()) return false;
    for (; k < rc.size(); ++k)
        if (rc[k] < '0' || rc[k] > '9') return false;
    return true;
}

// A recorded step; CatalogueError when the driver could not start it (Python: OSError or timeout).
Run need(const CatalogueFiles& files, const std::string& stem, const std::string& exeName) {
    const auto r = files.run(stem);
    if (!r) throw CatalogueError{"cannot run " + exeName + ": not run by the driver"};
    if (!numericRc(r->rc)) throw CatalogueError{"cannot run " + exeName + ": " + r->rc};
    return *r;
}

// The tools/list result of one page (the message with id 2, last one wins), or nullopt when it is not an object.
std::optional<py::Value> pageResult(const std::string& out) {
    std::optional<py::Value> result;
    for (const auto& line : splitLines(out)) {
        const auto msg = py::loads(line);
        if (!msg || !msg->isObj()) continue;
        const py::Value* id = msg->find("id");
        if (id && (id->isInt() || id->isFloat()) && id->num() == 2) result = msg->get("result");
    }
    if (result && !result->isObj()) return std::nullopt;
    return result;
}

std::string requestText(const std::optional<py::Value>& cursor) {
    py::Value init = py::Value::object();
    init.set("jsonrpc", py::Value::string("2.0"));
    init.set("id", py::Value::integer(1));
    init.set("method", py::Value::string("initialize"));
    py::Value params = py::Value::object();
    params.set("protocolVersion", py::Value::string("2025-11-25"));
    params.set("capabilities", py::Value::object());
    py::Value client = py::Value::object();
    client.set("name", py::Value::string("song-album-guide-check"));
    client.set("version", py::Value::string("1"));
    params.set("clientInfo", client);
    init.set("params", params);
    py::Value note = py::Value::object();
    note.set("jsonrpc", py::Value::string("2.0"));
    note.set("method", py::Value::string("notifications/initialized"));
    py::Value list = py::Value::object();
    list.set("jsonrpc", py::Value::string("2.0"));
    list.set("id", py::Value::integer(2));
    list.set("method", py::Value::string("tools/list"));
    py::Value lp = py::Value::object();
    if (cursor) lp.set("cursor", *cursor);
    list.set("params", lp);
    return py::dumps(init) + "\n" + py::dumps(note) + "\n" + py::dumps(list) + "\n";
}

std::map<std::string, std::string> mcpTools(const CatalogueFiles& files, const std::string& server, const std::string& exeName) {
    std::map<std::string, std::string> names;
    for (int page = 0; page < 50; ++page) {
        const auto r = need(files, "mcp-" + server + "-" + std::to_string(page), exeName);
        const auto result = pageResult(r.out);
        if (!result) throw CatalogueError{exeName + ": no tools/list answer"};
        const py::Value toolList = result->get("tools", py::Value::array());
        for (const auto& t : toolList.items()) {
            const py::Value* d = t.find("description");
            const std::string desc = d ? py::str(*d) : std::string();
            const py::Value* n = t.find("name");
            names[n ? py::str(*n) : std::string("None")] = ux::join(py::split(desc), " ");
        }
        const py::Value* cursor = result->find("nextCursor");
        if (!cursor || !cursor->truthy()) return names;
    }
    throw CatalogueError{"tools/list pagination did not end"};
}

struct ToolPaths {
    std::map<std::string, std::string> path;  // midigenesis, midigenesis_ws, midigenesis_mcp, midigenesis_ws_mcp, metric_tool
    std::string program;
};

std::string exeName(const ToolPaths& tp, const std::string& key) {
    const auto it = tp.path.find(key);
    return it == tp.path.end() ? key : utf8(pathFromUtf8(it->second).filename());
}

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> cols;
    std::size_t start = 0;
    while (true) {
        const auto tab = line.find('\t', start);
        cols.push_back(line.substr(start, tab == std::string::npos ? std::string::npos : tab - start));
        if (tab == std::string::npos) break;
        start = tab + 1;
    }
    return cols;
}

Catalogue collect(const CatalogueFiles& files, const ToolPaths& tp) {
    Catalogue cat;
    const std::vector<std::pair<std::string, int>> usage = {
        {"midigenesis", 4}, {"midigenesis_ws", 2}, {"midigenesis_mcp", 1}, {"midigenesis_ws_mcp", 1}};
    for (const auto& [tool, n] : usage)
        for (int k = 0; k < n; ++k)
            parseUsage(tool, need(files, "usage-" + tool + "-" + std::to_string(k), exeName(tp, tool)).out, cat);
    for (const auto& tool : kTools)
        if (cat.commands[tool].empty()) throw CatalogueError{"no usage lines read from " + tool};
    for (const auto& [name, desc] : mcpTools(files, "midigenesis_mcp", exeName(tp, "midigenesis_mcp")))
        cat.tools[name] = {"midigenesis_mcp", desc};
    const auto create = need(files, "ws-create", exeName(tp, "midigenesis_ws"));
    if (create.rc != "0")
        throw CatalogueError{"midigenesis_ws create failed (exit " + create.rc + "): " + py::cpPrefix(py::strip(create.out), 120)};
    for (const auto& [name, desc] : mcpTools(files, "midigenesis_ws_mcp", exeName(tp, "midigenesis_ws_mcp")))
        cat.tools.emplace(name, std::make_pair(std::string("midigenesis_ws_mcp"), desc));
    const auto metric = need(files, "metric", exeName(tp, "metric_tool"));
    const fs::path reg = files.dir() / "metric-docs" / "metric-registry.json";
    std::error_code ec;
    if (metric.rc != "0" || !fs::is_regular_file(reg, ec))
        throw CatalogueError{"metric_tool write-docs failed (exit " + metric.rc + ")"};
    const auto doc = py::loads(ux::readUniversal(reg).value_or(""));
    if (!doc) throw CatalogueError{"metric_tool write-docs failed (exit " + metric.rc + ")"};
    const py::Value metricList = doc->get("metrics", py::Value::array());
    for (const auto& m : metricList.items()) {
        const py::Value* kind = m.find("kind");
        const py::Value* category = m.find("category");
        const py::Value* scope = m.find("scope");
        cat.metrics[py::str(m["id"])] = (kind ? py::str(*kind) : std::string("?")) + ", " +
                                        (category ? py::str(*category) : std::string("?")) + ", scope " +
                                        (scope ? py::str(*scope) : std::string("song"));
    }
    const auto presets = need(files, "presets", exeName(tp, "midigenesis"));
    static const std::regex presetId("[a-z0-9_]+");
    for (const auto& line : splitLines(presets.out)) {
        const auto cols = splitTabs(line);
        if (cols.size() >= 5 && std::regex_match(cols[0], presetId))
            cat.presets[cols[0]] = cols[4] + " (" + cols[1] + ", " + cols[2] + ", " + cols[3] + " BPM)";
    }
    if (presets.rc != "0" || cat.presets.empty()) throw CatalogueError{"midigenesis presets returned no presets"};
    if (cat.tools.empty() || cat.metrics.empty()) throw CatalogueError{"empty tool or metric catalogue"};
    return cat;
}

// ---------------------------------------------------------------------------------------------- guide
struct GLine {
    int n = 0;
    std::string line;
    int fence = 0;  // 0 outside, 1 inside, -1 the fence line itself (Python None)
    std::string info;
};

std::vector<GLine> guideLines(const std::string& text) {
    static const std::regex fenceRe(R"(^(\s*)(`{3,}|~{3,})(.*)$)");
    std::vector<GLine> out;
    std::string fence, info;
    bool open = false;
    int n = 0;
    for (const auto& line : a11y::splitNl(text)) {
        ++n;
        std::smatch m;
        const bool isFence = std::regex_match(line, m, fenceRe);
        if (isFence && !open) {
            fence = std::string(static_cast<std::size_t>(m[2].length()), m[2].str()[0]);
            info = py::strip(m[3].str());
            open = true;
            out.push_back({n, line, -1, info});
            continue;
        }
        if (isFence && open && m[2].str().rfind(fence, 0) == 0 && py::strip(m[3].str()).empty()) {
            open = false;
            info.clear();
            out.push_back({n, line, -1, ""});
            continue;
        }
        out.push_back({n, line, open ? 1 : 0, info});
    }
    return out;
}

bool endsWithAny(const std::string& s, const std::vector<std::string>& ends) {
    return std::any_of(ends.begin(), ends.end(), [&](const std::string& e) { return ux::endsWith(s, e); });
}

std::string firstWord(const std::string& s) { return s.substr(0, s.find(' ')); }

std::string rstripPy(const std::string& s) {
    const auto cps = py::codepoints(s);
    std::size_t e = cps.size();
    while (e > 0 && py::isSpace(cps[e - 1])) --e;
    std::string out;
    for (std::size_t k = 0; k < e; ++k) py::appendUtf8(out, cps[k]);
    return out;
}

using Verified = std::map<std::pair<std::string, Path>, std::set<std::string>>;

class Checker {
public:
    explicit Checker(const Catalogue& cat) : cat_(&cat) {
        for (const auto& [name, _] : cat.tools)
            if (name.find('.') != std::string::npos) toolGroups_.insert(name.substr(0, name.find('.')));
        for (const auto& [name, _] : cat.metrics) metricFamilies_.insert(name.substr(0, name.find('.')));
    }
    std::vector<std::pair<std::string, std::string>> defects;
    int commands = 0, steps = 0;
    std::set<std::string> tools, metrics, presets;

    void check(const std::string& text) {
        const auto lines = guideLines(text);
        std::vector<int> genLines;
        for (const auto& l : lines) {
            const std::string s = py::strip(l.line);
            if (s == kGenStart || s == kGenEnd) genLines.push_back(l.n);
        }
        auto inGen = [&](int n) { return genLines.size() == 2 && n >= genLines[0] && n <= genLines[1]; };
        Verified verified;
        for (const auto& l : lines) {
            if (l.fence != 1) continue;
            if (!contains(py::split(l.info), "mg-verify") || py::strip(l.line).rfind("$ ", 0) != 0) continue;
            std::vector<std::string> argv;
            try {
                argv = shlexSplit(py::strip(l.line).substr(2));
            } catch (const ShlexError&) {
                continue;
            }
            if (argv.empty() || !contains(kTools, argv[0])) continue;
            const auto& paths = commandsOf(argv[0]);
            const Path words = leadingWords(argv);
            for (std::size_t k = words.size() + 1; k-- > 0;) {
                const Path p(words.begin(), words.begin() + static_cast<std::ptrdiff_t>(k));
                if (paths.count(p)) {
                    auto& set = verified[{argv[0], p}];
                    for (std::size_t a = 1; a < argv.size(); ++a)
                        if (argv[a].rfind("--", 0) == 0) set.insert(argv[a].substr(0, argv[a].find('=')));
                    break;
                }
            }
        }
        std::optional<std::string> section, step;
        int stepLine = 0;
        bool stepOk = false;
        auto closeStep = [&]() {
            if (step && section && contains(kStepSections, *section)) {
                ++steps;
                if (!stepOk) defect("STEP-NO-COMMAND", stepLine, "step '" + *step + "' names no reachable command or MCP tool");
            }
        };
        static const std::regex h2Re(R"(^##\s+(.*?)\s*$)");
        static const std::regex h3Re(R"(^###\s+(.*?)\s*$)");
        static const std::regex presetBefore(R"(\bpresets?\s*$)");
        static const std::regex presetSpan("[a-z0-9_]+");
        static const std::regex spanRe("`([^`\\n]+)`");
        for (const auto& l : lines) {
            if (inGen(l.n)) continue;
            const std::string& line = l.line;
            if (l.fence == 0) {
                std::smatch m;
                if (std::regex_match(line, m, h2Re)) {
                    closeStep();
                    section = m[1].str();
                    step.reset();
                    continue;
                }
                if (std::regex_match(line, m, h3Re)) {
                    closeStep();
                    step = m[1].str();
                    stepLine = l.n;
                    stepOk = false;
                    continue;
                }
            }
            const std::string low = ux::pyLower(line);
            for (const auto& pid : kPendingIds)
                if (line.find(pid) != std::string::npos && (!section || *section != kPendingSection))
                    defect("PENDING-OUTSIDE", l.n, pid + " is pending; name it only under '## " + kPendingSection + "'");
            if (l.fence == -1) continue;
            if (l.fence == 1) {
                const std::string s = py::strip(line);
                if (s.rfind("$ ", 0) == 0) {
                    const std::string cmd = py::strip(s.substr(2));
                    if (contains(kTools, firstWord(cmd)) && checkCommand(l.n, cmd, verified)) stepOk = true;
                }
                continue;
            }
            for (const auto& claim : kQualityClaims)
                if (low.find(claim) != std::string::npos) defect("QUALITY-CLAIM", l.n, "musical-quality claim '" + claim + "'");
            std::size_t prevEnd = 0;
            for (std::sregex_iterator m(line.begin(), line.end(), spanRe), e; m != e; ++m) {
                const std::string span = py::strip((*m)[1].str());
                const auto mstart = static_cast<std::size_t>(m->position(0));
                const std::string before = ux::pyLower(line.substr(prevEnd, mstart - prevEnd));
                prevEnd = mstart + static_cast<std::size_t>(m->length(0));
                const std::string first = firstWord(span);
                if (contains(kTools, first)) {
                    if (span.find(' ') != std::string::npos || contains(kTools, span))
                        if (checkCommand(l.n, span, verified)) stepOk = true;
                    continue;
                }
                if (std::regex_search(before, presetBefore) && std::regex_match(span, presetSpan)) {
                    checkPreset(l.n, span);
                    continue;
                }
                if (checkName(l.n, span)) stepOk = true;
            }
        }
        closeStep();
        const std::string full = ux::pyLower(text);
        for (const auto& p : kPolicyPhrases)
            if (full.find(p) == std::string::npos) defect("POLICY-MISSING", 1, "required statement missing: '" + p + "'");
        checkGenerated(text, genLines);
    }

    std::string renderBlock() const {
        std::vector<std::string> rows = {"| Kind | Name | Live catalogue entry |", "|---|---|---|"};
        auto cell = [](const std::string& s0) {
            const std::string s = ux::replaceAll(ux::join(py::split(s0), " "), "|", "\\|");
            if (py::cpLen(s) <= 160) return s;
            return rstripPy(py::cpPrefix(s, 157)) + "...";
        };
        for (const auto& name : tools) {
            const auto& entry = cat_->tools.at(name);
            rows.push_back("| MCP tool (" + entry.first + ") | `" + name + "` | " + cell(entry.second) + " |");
        }
        for (const auto& name : metrics) rows.push_back("| metric | `" + name + "` | " + cell(cat_->metrics.at(name)) + " |");
        for (const auto& name : presets) rows.push_back("| preset | `" + name + "` | " + cell(cat_->presets.at(name)) + " |");
        return a11y::joinLines(rows);
    }

    std::string summary() const {
        return "song album guide: " + std::to_string(steps) + " steps, " + std::to_string(commands) + " commands, " +
               std::to_string(tools.size()) + " tools, " + std::to_string(metrics.size()) + " metrics, " +
               std::to_string(presets.size()) + " presets checked; " + std::to_string(defects.size()) + " defects";
    }

private:
    static Path leadingWords(const std::vector<std::string>& argv) {
        Path words;
        for (std::size_t k = 1; k < argv.size(); ++k) {
            if (argv[k].rfind("-", 0) == 0 || !isWord(argv[k])) break;
            words.push_back(argv[k]);
        }
        return words;
    }
    const std::map<Path, std::set<std::string>>& commandsOf(const std::string& tool) const {
        static const std::map<Path, std::set<std::string>> empty;
        const auto it = cat_->commands.find(tool);
        return it == cat_->commands.end() ? empty : it->second;
    }
    void defect(const std::string& cls, int line, const std::string& detail) {
        defects.emplace_back(cls, cls + " " + kGuideRel + ":" + std::to_string(line) + " " + detail);
    }
    bool checkCommand(int n, const std::string& cmd, const Verified& verified) {
        std::vector<std::string> argv;
        try {
            argv = shlexSplit(cmd);
        } catch (const ShlexError& e) {
            defect("UNKNOWN-COMMAND", n, "cannot split: " + e.what);
            return false;
        }
        if (argv.empty()) return false;
        const std::string tool = argv[0];
        const auto& paths = commandsOf(tool);
        const Path words = leadingWords(argv);
        std::optional<Path> path;
        for (std::size_t k = words.size() + 1; k-- > 0;) {
            const Path p(words.begin(), words.begin() + static_cast<std::ptrdiff_t>(k));
            if (paths.count(p)) {
                path = p;
                break;
            }
        }
        if (!path || (path->empty() && !words.empty())) {
            defect("UNKNOWN-COMMAND", n, "`" + tool + " " + joinSp(words) + "` is not in the live usage of " + tool);
            return false;
        }
        ++commands;
        bool ok = true;
        std::set<std::string> allowed = paths.at(*path);
        const auto v = verified.find({tool, *path});
        if (v != verified.end()) allowed.insert(v->second.begin(), v->second.end());
        Path full = {tool};
        full.insert(full.end(), path->begin(), path->end());
        for (std::size_t i = 1; i < argv.size(); ++i) {
            const std::string& a = argv[i];
            if (a.rfind("--", 0) != 0) continue;
            const std::string opt = a.substr(0, a.find('='));
            if (!allowed.count(opt)) {
                defect("UNKNOWN-OPTION", n, opt + " is not an option of `" + joinSp(full) + "`");
                ok = false;
            }
            if (opt == "--preset" && i + 1 < argv.size()) ok = checkPreset(n, argv[i + 1]) && ok;
        }
        return ok;
    }
    bool checkPreset(int n, const std::string& value) {
        static const std::regex placeholder("[A-Z_]+|ID|<.*>");
        if (std::regex_match(value, placeholder)) return true;
        if (cat_->presets.count(value)) {
            presets.insert(value);
            return true;
        }
        defect("UNKNOWN-PRESET", n, "preset " + value + " is not in `midigenesis presets`");
        return false;
    }
    bool checkName(int n, const std::string& span) {
        static const std::regex dotted("[a-z][a-z0-9_]*\\.[a-z][a-z0-9_]*");
        if (cat_->tools.count(span)) {
            tools.insert(span);
            return true;
        }
        if (cat_->metrics.count(span)) {
            metrics.insert(span);
            return false;
        }
        if (!std::regex_match(span, dotted) || endsWithAny(span, kFileExt)) return false;
        const std::string prefix = span.substr(0, span.find('.'));
        if (metricFamilies_.count(prefix)) defect("UNKNOWN-METRIC", n, span + " is not in the live metric catalogue");
        else if (toolGroups_.count(prefix))
            defect("UNKNOWN-TOOL", n, span + " is not in the tools/list of midigenesis_mcp or midigenesis_ws_mcp");
        return false;
    }
    void checkGenerated(const std::string& text, const std::vector<int>& genLines) {
        if (genLines.size() != 2) {
            defect("GENERATED-MISSING", 1, "the guide needs one block between " + kGenStart + " and " + kGenEnd);
            return;
        }
        const auto all = a11y::splitNl(text);
        std::vector<std::string> mid;
        for (int k = genLines[0]; k < genLines[1] - 1 && k < static_cast<int>(all.size()); ++k)
            mid.push_back(all[static_cast<std::size_t>(k)]);
        if (py::strip(a11y::joinLines(mid)) != renderBlock())
            defect("GENERATED-STALE", genLines[0], "reference block differs from the live catalogues; regenerate with --write");
    }

    const Catalogue* cat_;
    std::set<std::string> toolGroups_, metricFamilies_;
};

std::optional<std::string> rewrite(const std::string& text, const std::string& block) {
    const auto lines = a11y::splitNl(text);
    std::vector<std::size_t> idx;
    for (std::size_t k = 0; k < lines.size(); ++k) {
        const std::string s = py::strip(lines[k]);
        if (s == kGenStart || s == kGenEnd) idx.push_back(k);
    }
    if (idx.size() != 2) return std::nullopt;
    std::vector<std::string> out(lines.begin(), lines.begin() + static_cast<std::ptrdiff_t>(idx[0] + 1));
    out.push_back(block);
    out.insert(out.end(), lines.begin() + static_cast<std::ptrdiff_t>(idx[1]), lines.end());
    return a11y::joinLines(out);
}

// ---------------------------------------------------------------------------------------------- mutations
std::string replaceOnce(const std::string& t, const std::string& from, const std::string& to) {
    std::string s = t;
    const auto p = s.find(from);
    if (p != std::string::npos) s.replace(p, from.size(), to);
    return s;
}

using MutationFn = std::function<std::string(const std::string&)>;

std::string insertAfter(const std::string& t, const std::string& heading, const std::string& text) {
    return replaceOnce(t, "\n" + heading + "\n", "\n" + heading + "\n\n" + text + "\n");
}

const std::vector<std::pair<std::string, MutationFn>>& mutations() {
    static const std::vector<std::pair<std::string, MutationFn>> m = {
        {"UNKNOWN-COMMAND", [](const std::string& t) { return insertAfter(t, "## One song", "Run `midigenesis mgl lintify plan.mgl`."); }},
        {"UNKNOWN-OPTION", [](const std::string& t) { return insertAfter(t, "## An album", "Run `midigenesis_ws album show DIR --colour`."); }},
        {"UNKNOWN-TOOL", [](const std::string& t) { return insertAfter(t, "## One song", "Ask `evaluate.vibes`."); }},
        {"UNKNOWN-METRIC", [](const std::string& t) { return insertAfter(t, "## One song", "Watch `melody.sparkle_index`."); }},
        {"UNKNOWN-PRESET", [](const std::string& t) { return insertAfter(t, "## One song", "Use the preset `no_such_genre`."); }},
        {"STEP-NO-COMMAND", [](const std::string& t) { return insertAfter(t, "## An album", "### Think about it\n\nNo command here."); }},
        {"POLICY-MISSING",
         [](const std::string& t) {
             static const std::regex re("never resent automatically", std::regex::icase);
             return std::regex_replace(t, re, "not resent");
         }},
        {"QUALITY-CLAIM", [](const std::string& t) { return insertAfter(t, "## One song", "This makes great-sounding songs."); }},
        {"PENDING-OUTSIDE", [](const std::string& t) { return insertAfter(t, "## One song", "Batch runs use MG-633."); }},
        {"GENERATED-STALE", [](const std::string& t) { return replaceOnce(t, kGenEnd, "| extra | row | x |\n" + kGenEnd); }},
        {"GENERATED-MISSING", [](const std::string& t) { return replaceOnce(t, kGenStart, ""); }},
    };
    return m;
}

// Python self_test(cat, text): prints its lines and returns the exit code.
int liveSelfTest(const Catalogue& cat, const std::string& text, Cases* cases, bool quiet) {
    Checker base(cat);
    base.check(text);
    if (!base.defects.empty()) {
        if (!quiet) {
            for (const auto& d : base.defects) std::cout << d.second << "\n";
            std::cout << "song album guide selftest: the committed guide is not clean; fix it first\n";
        }
        if (cases) cases->expect("clean guide", false, "the guide is not clean");
        return kExitDefects;
    }
    std::vector<std::string> missed;
    std::set<std::string> covered;
    for (const auto& [cls, mutate] : mutations()) {
        covered.insert(cls);
        const std::string mutated = mutate(text);
        if (mutated == text) {
            missed.push_back(cls + "(mutation did not apply)");
            if (cases) cases->expect(cls, false, "mutation did not apply");
            continue;
        }
        Checker c(cat);
        c.check(mutated);
        const std::string want = cls;
        const bool hit = std::any_of(c.defects.begin(), c.defects.end(), [&](const auto& d) { return d.first == want; });
        if (!hit) missed.push_back(cls);
        if (cases) cases->expect(cls, hit, "planted defect not detected");
    }
    for (const auto& c : kClasses)
        if (!covered.count(c)) missed.push_back(c + "(no case)");
    if (!missed.empty()) {
        if (!quiet) std::cout << "song album guide selftest: MISSED " << ux::join(missed, ", ") << "\n";
        return kExitDefects;
    }
    if (!quiet) std::cout << "song album guide selftest: all " << mutations().size() << " defects detected\n";
    return kExitOk;
}

// ---------------------------------------------------------------------------------------------- entry points
int mcpRequest(const Context& ctx) {
    std::optional<fs::path> page, err, out;
    for (std::size_t k = 0; k + 1 < ctx.args.size(); ++k) {
        if (ctx.args[k] == "--page") page = pathFromUtf8(ctx.args[k + 1]);
        else if (ctx.args[k] == "--err") err = pathFromUtf8(ctx.args[k + 1]);
        else if (ctx.args[k] == "--out") out = pathFromUtf8(ctx.args[k + 1]);
    }
    if (!out) {
        std::cout << "song album guide: mcp-request needs --out\n";
        return kExitError;
    }
    if (!page) {  // the first page
        writeText(*out, requestText(std::nullopt));
        return kExitOk;
    }
    const std::string text = readText(*page).value_or("") + "\n" + (err ? readText(*err).value_or("") : std::string());
    const auto result = pageResult(text);
    if (!result) return kExitError;
    const py::Value* cursor = result->find("nextCursor");
    if (!cursor || !cursor->truthy()) return 3;
    writeText(*out, requestText(*cursor));
    return kExitOk;
}

std::optional<ToolPaths> readToolPaths(const fs::path& dir) {
    const auto text = readText(dir / "tools.txt");
    if (!text) return std::nullopt;
    ToolPaths tp;
    for (const auto& line : splitLines(*text)) {
        const auto tab = line.find('\t');
        if (tab == std::string::npos) continue;
        const std::string key = line.substr(0, tab), value = line.substr(tab + 1);
        if (key == "program") tp.program = value;
        else tp.path[key] = value;
    }
    return tp;
}

int run(const Context& ctx) {
    if (!ctx.args.empty() && ctx.args[0] == "mcp-request") return mcpRequest(ctx);
    std::optional<fs::path> catalogue, guideArg, plant;
    bool write = false, selfTestMode = false;
    for (std::size_t k = 0; k < ctx.args.size(); ++k) {
        const std::string& a = ctx.args[k];
        if (a == "--catalogue" && k + 1 < ctx.args.size()) catalogue = pathFromUtf8(ctx.args[++k]);
        else if (a == "--guide" && k + 1 < ctx.args.size()) guideArg = pathFromUtf8(ctx.args[++k]);
        else if (a == "--plant" && k + 1 < ctx.args.size()) plant = pathFromUtf8(ctx.args[++k]);
        else if (a == "--write") write = true;
        else if (a == "self-test") selfTestMode = true;
    }
    std::error_code ec;
    const fs::path guide = guideArg ? fs::absolute(*guideArg, ec).lexically_normal() : ctx.root / pathFromUtf8(kGuideRel);
    // The kept page must hold the folded part (a missing heading is an error and nothing is written); only an explicit
    // --guide file (a planted page in the page's own form) is read whole when it has no such heading.
    const folded::Form form = guideArg ? folded::Form::PageForm : folded::Form::Kept;
    const auto missing = [&]() {
        std::cout << "song album guide: " << folded::missingPart(kGuideRel, kGuidePart) << "\n";
        return kExitError;
    };
    if (plant) {
        auto text = ux::readUniversal(guide);
        if (!text) {
            std::cout << "song album guide: guide not found: " << ux::nativePath(guide) << "\n";
            return kExitError;
        }
        text = folded::foldedPart(*text, kGuidePart, form);
        if (!text) return missing();
        int k = 0;
        for (const auto& [cls, mutate] : mutations()) {
            char idx[8];
            std::snprintf(idx, sizeof idx, "%02d", ++k);
            ux::writeLf(*plant / pathFromUtf8(std::string(idx) + "-" + cls + ".md"), mutate(*text));
        }
        std::cout << "song-album-guide: " << mutations().size() << " planted guides written to " << utf8(*plant) << "\n";
        return kExitOk;
    }
    if (!catalogue) {
        std::cout << "song album guide: --catalogue DIR is required (tests/repo_check/r6-273/song_album_driver.cmake writes it)\n";
        return kExitError;
    }
    const auto tp = readToolPaths(*catalogue);
    if (!tp) {
        std::cout << "song album guide: catalogue unavailable: no tools.txt in " << utf8(*catalogue) << "\n";
        return kExitError;
    }
    for (const char* key : {"midigenesis", "midigenesis_ws", "midigenesis_mcp", "midigenesis_ws_mcp", "metric_tool"}) {
        const auto it = tp->path.find(key);
        const std::string val = it == tp->path.end() ? std::string() : it->second;
        if (val.empty() || !fs::is_regular_file(pathFromUtf8(val), ec)) {
            std::cout << "song album guide: tool not found: " << val << "\n";
            return kExitError;
        }
    }
    if (!fs::is_regular_file(guide, ec)) {
        std::cout << "song album guide: guide not found: " << ux::nativePath(guide) << "\n";
        return kExitError;
    }
    Catalogue cat;
    try {
        cat = collect(CatalogueFiles(*catalogue), *tp);
    } catch (const CatalogueError& e) {
        std::cout << "song album guide: catalogue unavailable: " << e.what << "\n";
        return kExitError;
    } catch (const std::exception& e) {
        std::cout << "song album guide: catalogue unavailable: " << e.what() << "\n";
        return kExitError;
    }
    const std::string full = ux::readUniversal(guide).value_or("");
    const auto part = folded::foldedPart(full, kGuidePart, form);
    if (!part) return missing();
    const std::string text = *part;
    if (selfTestMode) return liveSelfTest(cat, text, nullptr, false);
    Checker c(cat);
    c.check(text);
    if (write) {
        std::vector<std::string> others;
        for (const auto& [cls, d] : c.defects)
            if (cls.rfind("GENERATED", 0) != 0) others.push_back(d);
        if (!others.empty()) {
            for (const auto& d : others) std::cout << d << "\n";
            std::cout << "song album guide: --write refused while other defects exist\n";
            return kExitDefects;
        }
        const auto updated = rewrite(text, c.renderBlock());
        if (!updated) {
            std::cout << "song album guide: no generated block markers to write into\n";
            return kExitDefects;
        }
        const folded::Region region = folded::region(full, kGuidePart);
        if (!region.found && form == folded::Form::Kept) return missing();  // never write the part over the whole page
        ux::writeLf(guide, region.found ? folded::splice(region, *updated) : *updated);
        c = Checker(cat);
        c.check(*updated);
    }
    for (const auto& d : c.defects) std::cout << d.second << "\n";
    std::cout << c.summary() << "\n";
    return c.defects.empty() ? kExitOk : kExitDefects;
}

// Planted cases on a synthetic catalogue (no product tool needed, so governance.r6_repo_check_helpers stays tool-free).
void selfTest(Cases& cases, const Context&) {
    Catalogue cat;
    cat.commands["midigenesis"][Path{}] = {};
    cat.commands["midigenesis"][Path{"mgl", "lint"}] = {"--json"};
    cat.commands["midigenesis_ws"][Path{"album", "show"}] = {"--json"};
    cat.tools["evaluate.metrics"] = {"midigenesis_mcp", "Compute the metric report | of a song"};
    cat.metrics["melody.range"] = "float, melody, scope song";
    cat.presets["pop"] = "Pop (4/4, C, 120 BPM)";
    Catalogue usageCat;
    parseUsage("midigenesis", "usage: midigenesis mgl lint|format FILE [--json]\n  [--strict]\nother line\n", usageCat);
    cases.expect("usage alternatives and continuation lines",
                 usageCat.commands["midigenesis"][Path{"mgl", "format"}] == std::set<std::string>{"--json", "--strict"});
    bool splitOk = false;
    try {
        splitOk = shlexSplit("a \"b c\" 'd' e\\ f \"\"") == std::vector<std::string>{"a", "b c", "d", "e f", ""};
        shlexSplit("unterminated \"quote");
        splitOk = false;
    } catch (const ShlexError& e) {
        splitOk = splitOk && e.what == "No closing quotation";
    }
    cases.expect("shlex split and its error", splitOk);
    const std::string policy =
        "Policy: nothing connects without consent; we reserve budget, are never silent, never resent automatically, "
        "never switches, guards, blind, both orders, spend cap, approve, locked, stale, draft, every reason; if it "
        "cannot be saved, nothing is sent, and reopening a workspace never contacts a provider.\n";
    const std::string head = "# Guide\n\n" + policy +
                             "\n## One song\n\n### S1 Lint\n\nRun `midigenesis mgl lint plan.mgl --json` with the preset `pop`.\n"
                             "\n### S2 Measure\n\nAsk `evaluate.metrics` for `melody.range`.\n"
                             "\n## An album\n\n### A1 Show\n\nRun `midigenesis_ws album show DIR`.\n"
                             "\n## Not yet available\n\nNothing here.\n\n## Reference (generated)\n\n" +
                             kGenStart + "\n";
    Checker probe(cat);
    probe.check(head + "x\n" + kGenEnd + "\n");
    const std::string guide = head + probe.renderBlock() + "\n" + kGenEnd + "\n";
    Checker c(cat);
    c.check(guide);
    cases.expect("synthetic guide is clean with the expected counts",
                 c.summary() == "song album guide: 3 steps, 2 commands, 1 tools, 1 metrics, 1 presets checked; 0 defects",
                 c.summary());
    cases.expect("synthetic guide self-test", liveSelfTest(cat, guide, &cases, true) == kExitOk);
}

}  // namespace

MG_REPO_CHECK(song_album_guide, "song-album-guide", "MG-640 song and album guide against the live product catalogues",
              run, selfTest);

}  // namespace mg::repo_check
