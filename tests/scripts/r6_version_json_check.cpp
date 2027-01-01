// cli.r6_version_json (MG-645, R6-003): build provenance from `--version --json` of every CLI the Round 6 runner
// calls. Converted to C++ by MG-969 (Round 7 HA; was r6_version_json_check.py); same steps (research R7).
// - Each program prints one JSON object with exactly compiler, fpMode, buildType, engineVersion, sourceCommit and qt,
//   exits 0, and the programs of one tree print identical objects; plain --version is unchanged; --version followed by
//   another argument exits 2 with no JSON; no value holds a path separator or the user name (LOGNAME, USER, LNAME or
//   USERNAME from the environment, as the old check read it).
// - The configure-time source commit capture (cmake/MidiGenesisBuildProvenance.cmake in script mode) gives the exact
//   commit for a clean temporary git repository, `<commit>-dirty` after an uncommitted change and `unknown` outside
//   git (git from MG_GIT or the search path; the same isolation variables as before).
// - An exported bundle's reproducibility manifest carries `build` equal to midigenesis --version --json, and a manifest
//   without it (the member removed from the written text) still reproduces.
// Offline: local processes and a local temporary git repository only. JSON is read with the test-only reader of
// tests/harness. Prints "r6_version_json_check: OK" on success; exits 1 with "FAIL: ..." lines otherwise.
// - MG-4111: the commit is taken at every build. The header mode (-DMG_COMMIT_HEADER) writes the clean commit, keeps
//   the file's bytes and time when run again at the same commit, writes `-dirty` after a change and the new commit
//   after a second commit, and `unknown` outside git. `midigenesis --version` (and `mg_evidence --version` when given)
//   names the same commit as its JSON form: `commit <first 10>`, ` with changes` for `-dirty`, or `commit unknown`.
// Usage: mg_core_tests r6_version_json_check MIDIGENESIS CMAKE SOURCE_DIR WORK_DIR [MIDIGENESIS_WS MIDIGENESIS_WS_MCP]
//        [--mg-evidence MG_EVIDENCE]
// Assertion map: specs/969-mg-969-convert-cli-checks/evidence/r6_version_json_check.assertion-map.md
#include "files.h"
#include "json_canon.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace {

using mgh::JsonValue;

int g_fails = 0;

void check(bool cond, const std::string& id, const std::string& msg) {
    if (!cond) {
        ++g_fails;
        std::printf("FAIL: %s\n", msg.c_str());
        std::fflush(stdout);
        (void)id;
    }
}

std::string text(const fs::path& p) {
    const std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}

fs::path u8path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

std::string strip(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n\f\v");
    if (b == std::string::npos) {
        return std::string();
    }
    const auto e = s.find_last_not_of(" \t\r\n\f\v");
    return s.substr(b, e - b + 1);
}

std::string head(const std::string& s, std::size_t n) { return s.substr(0, std::min(n, s.size())); }

std::string envOr(const char* name) {
    const char* v = std::getenv(name);
    return v ? std::string(v) : std::string();
}

struct Out {
    int code = -1;
    std::string out;
    std::string err;
};

Out run(const std::string& exe, const std::vector<std::string>& args, const fs::path& cwd = fs::path(),
        const std::vector<std::pair<std::string, std::string>>& env = {}) {
    mgh::RunSpec spec;
    spec.program = exe;
    spec.args = args;
    spec.env = env;
    if (!cwd.empty()) {
        spec.workingDir = text(cwd);
    }
    spec.timeoutSeconds = 120;
    const auto r = mgh::run(spec);
    return {r.exitCode, r.out, r.err};
}

// Text written as Python's write_text did: LF becomes the platform line ending.
void writeText(const fs::path& p, const std::string& s) {
#ifdef _WIN32
    std::string t;
    for (const char c : s) {
        if (c == '\n') {
            t += "\r\n";
        } else {
            t.push_back(c);
        }
    }
    mgh::writeBytes(p, t);
#else
    mgh::writeBytes(p, s);
#endif
}

// A new folder <dir>/<prefix><unique> (tempfile.mkdtemp).
fs::path makeTemp(const fs::path& dir, const std::string& prefix) {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    for (int n = 0;; ++n) {
        const fs::path p = dir / (prefix + std::to_string(stamp) + "-" + std::to_string(n));
        std::error_code ec;
        if (fs::create_directory(p, ec)) {
            return p;
        }
        if (n > 1000) {
            return p;
        }
    }
}

// shutil.which("git"): the search path with the executable suffixes of the platform.
std::string which(const std::string& name) {
#ifdef _WIN32
    const char sep = ';';
    std::vector<std::string> exts;
    {
        std::string pathext = envOr("PATHEXT");
        if (pathext.empty()) {
            pathext = ".COM;.EXE;.BAT;.CMD";
        }
        std::size_t s = 0;
        while (s <= pathext.size()) {
            const std::size_t e = std::min(pathext.find(';', s), pathext.size());
            if (e > s) {
                exts.push_back(pathext.substr(s, e - s));
            }
            s = e + 1;
        }
    }
#else
    const char sep = ':';
    const std::vector<std::string> exts = {""};
#endif
    const std::string path = envOr("PATH");
    std::size_t s = 0;
    while (s <= path.size()) {
        const std::size_t e = std::min(path.find(sep, s), path.size());
        const std::string dir = path.substr(s, e - s);
        s = e + 1;
        if (dir.empty()) {
            continue;
        }
        for (const auto& ext : exts) {
            std::error_code ec;
            const fs::path cand = u8path(dir) / (name + ext);
            if (fs::is_regular_file(cand, ec)) {
                return text(cand);
            }
        }
    }
    return std::string();
}

std::string gitProgram() {
    const std::string g = envOr("MG_GIT");
    return g.empty() ? which("git") : g;
}

std::string userName() {
    for (const char* n : {"LOGNAME", "USER", "LNAME", "USERNAME"}) {
        std::string u = envOr(n);
        if (!u.empty()) {
            std::transform(u.begin(), u.end(), u.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return u;
        }
    }
    return std::string();
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string pyStrList(const std::vector<std::string>& v) {
    std::string s = "[";
    for (std::size_t k = 0; k < v.size(); ++k) {
        s += (k ? ", '" : "'") + v[k] + "'";
    }
    return s + "]";
}

std::string shownValue(const JsonValue* v) {
    if (!v) {
        return "None";
    }
    return v->kind == JsonValue::Kind::String ? v->text : mgh::canonical(*v);
}

JsonValue emptyObject() {
    JsonValue v;
    v.kind = JsonValue::Kind::Object;
    return v;
}

JsonValue versionJson(const std::string& exe) {
    const std::string name = text(u8path(exe).stem());
    const Out r = run(exe, {"--version", "--json"});
    check(r.code == 0, "VJ-001",
          name + " --version --json exit " + std::to_string(r.code) + ": " + head(strip(r.err), 200));
    std::vector<std::string> lines;
    {
        std::size_t s = 0;
        while (s < r.out.size()) {
            std::size_t nl = r.out.find('\n', s);
            if (nl == std::string::npos) {
                nl = r.out.size();
            }
            std::string ln = r.out.substr(s, nl - s);
            if (!ln.empty() && ln.back() == '\r') {
                ln.pop_back();
            }
            if (!strip(ln).empty()) {
                lines.push_back(ln);
            }
            s = nl + 1;
        }
    }
    check(lines.size() == 1, "VJ-002",
          name + " --version --json prints one line (got " + std::to_string(lines.size()) + ")");
    JsonValue obj = emptyObject();
    if (!lines.empty()) {
        try {
            obj = mgh::parseJson(lines[0]);
        } catch (const mgh::JsonError& e) {
            check(false, "VJ-003", name + " --version --json is not JSON: " + e.what());
            return emptyObject();
        }
    }
    const std::set<std::string> keys = {"buildType", "compiler", "engineVersion", "fpMode", "qt", "sourceCommit"};
    std::set<std::string> got;
    for (const auto& [k, v] : obj.members) {
        got.insert(k);
    }
    check(obj.kind == JsonValue::Kind::Object && got == keys, "VJ-004",
          name + " keys " + pyStrList(std::vector<std::string>(got.begin(), got.end())) + " != " +
              pyStrList(std::vector<std::string>(keys.begin(), keys.end())));
    const JsonValue* qt = obj.find("qt");
    check(qt && qt->kind == JsonValue::Kind::Bool, "VJ-005", name + " qt is a boolean");
    for (const auto& k : keys) {
        if (k == "qt") {
            continue;
        }
        const JsonValue* v = obj.find(k);
        check(v && v->kind == JsonValue::Kind::String && !v->text.empty() && v->text.size() <= 64, "VJ-006",
              name + " " + k + " is a 1..64 byte string");
    }
    const JsonValue* commit = obj.find("sourceCommit");
    static const std::regex commitRe("^([0-9a-f]{40}(-dirty)?|unknown)$");
    check(commit && commit->kind == JsonValue::Kind::String && std::regex_match(commit->text, commitRe), "VJ-007",
          name + " sourceCommit format: " + shownValue(commit));
    const JsonValue* fp = obj.find("fpMode");
    const std::set<std::string> fpModes = {"precise", "fast", "strict", "unknown"};
    check(fp && fp->kind == JsonValue::Kind::String && fpModes.count(fp->text), "VJ-008",
          name + " fpMode " + shownValue(fp));
    const JsonValue* bt = obj.find("buildType");
    const std::set<std::string> buildTypes = {"Debug", "Release", "RelWithDebInfo", "MinSizeRel", "unknown"};
    check(bt && bt->kind == JsonValue::Kind::String && buildTypes.count(bt->text), "VJ-009",
          name + " buildType " + shownValue(bt));
    const JsonValue* ev = obj.find("engineVersion");
    check(ev && ev->kind == JsonValue::Kind::String && ev->text.rfind("midigenesis ", 0) == 0, "VJ-010",
          name + " engineVersion " + shownValue(ev));
    const std::string user = userName();
    for (const auto& [k, v] : obj.members) {
        if (v.kind != JsonValue::Kind::String) {
            continue;
        }
        check(v.text.find('/') == std::string::npos && v.text.find('\\') == std::string::npos, "VJ-011",
              name + " " + k + " holds a path separator");
        check(user.empty() || user.size() < 3 || lower(v.text).find(user) == std::string::npos, "VJ-012",
              name + " " + k + " holds the user name");
    }
    // Plain --version stays one non-JSON line; another argument after --version is a usage error without JSON.
    const Out plain = run(exe, {"--version"});
    const std::string p = strip(plain.out);
    check(plain.code == 0 && !p.empty() && p[0] != '{', "VJ-013", name + " plain --version unchanged");
    const Out bad = run(exe, {"--version", "--yaml"});
    check(bad.code == 2, "VJ-014", name + " --version --yaml exit " + std::to_string(bad.code) + " (want 2)");
    check(bad.out.find('{') == std::string::npos, "VJ-015", name + " --version --yaml prints no JSON");
    std::printf("%s: %s\n", name.c_str(), lines.empty() ? "" : lines[0].c_str());
    return obj;
}

using Env = std::vector<std::pair<std::string, std::string>>;

std::string capture(const std::string& cmake, const fs::path& source, const fs::path& directory, const Env& env) {
    const std::string git = gitProgram();
    std::vector<std::string> args;
    if (!git.empty()) {
        args.push_back("-DGIT_EXECUTABLE=" + git);  // the git the build found; ctest's PATH may not list it
    }
    args.push_back("-DMG_PROVENANCE_DIR=" + text(directory));
    args.push_back("-P");
    args.push_back(text(source / "cmake" / "MidiGenesisBuildProvenance.cmake"));
    const Out r = run(cmake, args, fs::path(), env);
    const std::string both = r.out + r.err;
    std::smatch m;
    static const std::regex re("MG_SOURCE_COMMIT=(\\S+)");
    const bool found = std::regex_search(both, m, re);
    check(r.code == 0 && found, "VJ-016",
          "capture script failed: " + std::to_string(r.code) + " " + head(strip(r.err), 200));
    return found ? m[1].str() : std::string();
}

// MG-4111: the header mode; returns the header's text ("" when it was not written).
std::string captureHeader(const std::string& cmake, const fs::path& source, const fs::path& directory,
                          const fs::path& header, const Env& env) {
    const std::string git = gitProgram();
    std::vector<std::string> args;
    if (!git.empty()) {
        args.push_back("-DGIT_EXECUTABLE=" + git);
    }
    args.push_back("-DMG_PROVENANCE_DIR=" + text(directory));
    args.push_back("-DMG_COMMIT_HEADER=" + text(header));
    args.push_back("-P");
    args.push_back(text(source / "cmake" / "MidiGenesisBuildProvenance.cmake"));
    const Out r = run(cmake, args, fs::path(), env);
    check(r.code == 0, "VJ-030", "header mode failed: " + std::to_string(r.code) + " " + head(strip(r.err), 200));
    std::error_code ec;
    return fs::exists(header, ec) ? mgh::readBytes(header) : std::string();
}

bool namesCommit(const std::string& headerText, const std::string& commit) {
    return headerText.find("#define MG_BUILD_SOURCE_COMMIT \"" + commit + "\"") != std::string::npos;
}

void checkCapture(const std::string& cmake, const fs::path& source, const fs::path& work) {
    const std::string git = gitProgram();  // MG_GIT: the git CMake found (ctest PATH may not list it)
    const fs::path base = makeTemp(work, "r6vj-").make_preferred();
    const fs::path repo = base / "repo";
    const fs::path outside = base / "outside";
    std::error_code ec;
    fs::create_directory(repo, ec);
    fs::create_directory(outside, ec);
    const Env env = {{"GIT_CONFIG_NOSYSTEM", "1"},       {"GIT_AUTHOR_NAME", "t"},
                     {"GIT_AUTHOR_EMAIL", "t@invalid"},  {"GIT_COMMITTER_NAME", "t"},
                     {"GIT_COMMITTER_EMAIL", "t@invalid"}, {"GIT_CEILING_DIRECTORIES", text(base)}};
    check(capture(cmake, source, outside, env) == "unknown", "VJ-017", "outside git -> unknown");
    const fs::path header = base / "gen" / "midigenesis" / "build_commit.h";  // outside the repository
    check(namesCommit(captureHeader(cmake, source, outside, header, env), "unknown"), "VJ-031",
          "header mode outside git -> unknown");
    fs::remove(header, ec);
    if (git.empty()) {
        check(false, "VJ-018", "git not found: clean and -dirty capture cannot be checked");
        return;
    }
    run(git, {"init", "-q"}, repo, env);
    run(git, {"config", "commit.gpgsign", "false"}, repo, env);
    writeText(repo / "a.txt", "one\n");
    run(git, {"add", "a.txt"}, repo, env);
    Out r = run(git, {"commit", "-q", "-m", "one"}, repo, env);
    check(r.code == 0, "VJ-019", "git commit in temp repo: " + head(strip(r.err), 200));
    const std::string headCommit = strip(run(git, {"rev-parse", "HEAD"}, repo, env).out);
    const std::string clean = capture(cmake, source, repo, env);
    check(clean == headCommit && headCommit.size() == 40, "VJ-020", "clean capture " + clean + " != " + headCommit);
    // MG-4111: the header names the clean commit; a second run at the same commit leaves the file untouched.
    const std::string h1 = captureHeader(cmake, source, repo, header, env);
    check(namesCommit(h1, headCommit), "VJ-032", "header does not name the clean commit: " + head(h1, 200));
    const auto old = fs::file_time_type::clock::now() - std::chrono::hours(1);
    fs::last_write_time(header, old, ec);
    const auto before = fs::last_write_time(header, ec);
    const std::string h2 = captureHeader(cmake, source, repo, header, env);
    check(h2 == h1 && fs::last_write_time(header, ec) == before, "VJ-033",
          "a second run at the same commit rewrote the header");
    writeText(repo / "a.txt", "two\n");
    const std::string dirty = capture(cmake, source, repo, env);
    check(dirty == headCommit + "-dirty", "VJ-021", "dirty capture " + dirty + " != " + headCommit + "-dirty");
    check(namesCommit(captureHeader(cmake, source, repo, header, env), headCommit + "-dirty"), "VJ-034",
          "header after a change does not name " + headCommit + "-dirty");
    // MG-4111 planted fault: a second commit after the last header write must reach the header (the old capture kept
    // the commit of the last configure).
    run(git, {"add", "a.txt"}, repo, env);
    r = run(git, {"commit", "-q", "-m", "two"}, repo, env);
    const std::string second = strip(run(git, {"rev-parse", "HEAD"}, repo, env).out);
    check(r.code == 0 && second.size() == 40 && second != headCommit, "VJ-035", "second commit in temp repo");
    check(namesCommit(captureHeader(cmake, source, repo, header, env), second), "VJ-036",
          "header after a second commit does not name " + second);
    std::printf("capture: clean=%s dirty=%s outside=unknown\n", clean.c_str(), dirty.c_str());
}

// MG-4111: the text form names the commit of the JSON form. <prefix> is the fixed start of the line.
void checkText(const std::string& exe, const std::string& prefix, const std::string& commit) {
    const std::string name = text(u8path(exe).stem());
    const Out r = run(exe, {"--version"});
    const std::string line = strip(r.out);
    static const std::regex tail(" commit ([0-9a-f]{10}( with changes)?|unknown)$");
    std::string want = " commit unknown";
    static const std::regex full("^([0-9a-f]{40})(-dirty)?$");
    std::smatch m;
    if (std::regex_match(commit, m, full)) {
        want = " commit " + m[1].str().substr(0, 10) + (m[2].matched ? " with changes" : "");
    }
    check(r.code == 0 && line.rfind(prefix, 0) == 0 && std::regex_search(line, tail), "VJ-037",
          name + " --version text form: " + head(line, 120));
    check(line.size() >= want.size() && line.compare(line.size() - want.size(), want.size(), want) == 0, "VJ-038",
          name + " --version names '" + line + "', its JSON form gives" + want);
}

// MG-4111: mg_evidence's `--version --json` envelope carries result.sourceCommit, the same as midigenesis's.
void checkEvidence(const std::string& exe, const std::string& commit) {
    const Out r = run(exe, {"--version", "--json"});
    std::string got;
    try {
        const JsonValue env = mgh::parseJson(r.out);
        const JsonValue* res = env.find("result");
        const JsonValue* sc = res ? res->find("sourceCommit") : nullptr;
        if (sc && sc->kind == JsonValue::Kind::String) {
            got = sc->text;
        }
    } catch (const mgh::JsonError&) {
    }
    check(r.code == 0 && got == commit, "VJ-039", "mg_evidence result.sourceCommit '" + got + "' != " + commit);
    checkText(exe, "mg_evidence/1 (MG-906) commit ", commit);
}

// Offsets [start, end) of the top-level member `key` of a JSON object text, with one neighbouring comma.
std::optional<std::pair<std::size_t, std::size_t>> topMember(const std::string& t, const std::string& key) {
    auto ws = [&](std::size_t i) {
        while (i < t.size() && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r' || t[i] == '\n')) {
            ++i;
        }
        return i;
    };
    auto strEnd = [&](std::size_t i) -> std::size_t {
        for (std::size_t k = i + 1; k < t.size(); ++k) {
            if (t[k] == '\\') {
                ++k;
            } else if (t[k] == '"') {
                return k + 1;
            }
        }
        return std::string::npos;
    };
    auto valEnd = [&](std::size_t i) -> std::size_t {
        if (i >= t.size()) {
            return std::string::npos;
        }
        if (t[i] == '"') {
            return strEnd(i);
        }
        if (t[i] == '{' || t[i] == '[') {
            int depth = 0;
            for (std::size_t k = i; k < t.size(); ++k) {
                if (t[k] == '"') {
                    k = strEnd(k);
                    if (k == std::string::npos) {
                        return k;
                    }
                    --k;
                } else if (t[k] == '{' || t[k] == '[') {
                    ++depth;
                } else if ((t[k] == '}' || t[k] == ']') && --depth == 0) {
                    return k + 1;
                }
            }
            return std::string::npos;
        }
        std::size_t k = i;
        while (k < t.size() && t[k] != ',' && t[k] != '}' && t[k] != ']' && t[k] != ' ' && t[k] != '\r' &&
               t[k] != '\n' && t[k] != '\t') {
            ++k;
        }
        return k;
    };
    std::size_t i = ws(0);
    if (i >= t.size() || t[i] != '{') {
        return std::nullopt;
    }
    std::size_t prevEnd = i + 1;  // end of the previous member (after '{' for the first)
    i = ws(i + 1);
    bool first = true;
    while (i < t.size() && t[i] == '"') {
        const std::size_t ke = strEnd(i);
        if (ke == std::string::npos) {
            return std::nullopt;
        }
        const std::size_t c = ws(ke);
        if (c >= t.size() || t[c] != ':') {
            return std::nullopt;
        }
        const std::size_t ve = valEnd(ws(c + 1));
        if (ve == std::string::npos) {
            return std::nullopt;
        }
        const std::size_t next = ws(ve);
        if (t.substr(i + 1, ke - i - 2) == key) {
            if (next < t.size() && t[next] == ',') {
                return std::make_pair(i, ws(next + 1));  // this member and the comma after it
            }
            if (!first) {
                return std::make_pair(prevEnd, ve);  // the comma before it and this member
            }
            return std::make_pair(i, ve);
        }
        first = false;
        prevEnd = ve;
        i = next;
        if (i < t.size() && t[i] == ',') {
            i = ws(i + 1);
        }
    }
    return std::nullopt;
}

void checkManifest(const std::string& midigenesis, const fs::path& work, const JsonValue& expected) {
    const fs::path out = makeTemp(work, "r6vj-bundle-").make_preferred();
    const fs::path proj = out / "song.mgproj";
    Out r = run(midigenesis,
                {"generate", "--preset", "pop", "--seed", "7", "--out", text(out / "song.mid"), "--project", text(proj)});
    check(r.code == 0, "VJ-022", "generate exit " + std::to_string(r.code) + ": " + head(strip(r.err), 200));
    r = run(midigenesis, {"export", text(proj), "--dir", text(out), "--name", "Bundle", "--no-audio"});
    check(r.code == 0, "VJ-023", "export exit " + std::to_string(r.code) + ": " + head(strip(r.err), 200));
    const fs::path settings = out / "Bundle" / "generation_settings.json";
    std::error_code ec;
    if (!fs::exists(settings, ec)) {
        check(false, "VJ-024", "no " + text(settings));
        return;
    }
    std::string raw;
    JsonValue m;
    try {
        raw = mgh::readBytes(settings);
        m = mgh::parseJson(raw);
    } catch (const std::exception& e) {
        check(false, "VJ-030", std::string("generation_settings.json unreadable: ") + e.what());
        return;
    }
    const JsonValue* build = m.find("build");
    check(build && !mgh::firstDifference(*build, expected).has_value(), "VJ-025",
          "manifest build " + shownValue(build) + " != " + mgh::canonical(expected));
    r = run(midigenesis, {"reproduce", text(settings)});
    check(r.code == 0 && r.out.find("identical") != std::string::npos, "VJ-026",
          "reproduce with build: " + std::to_string(r.code) + " " + head(strip(r.out), 200));
    std::string old = raw;
    if (const auto span = topMember(raw, "build")) {
        old = raw.substr(0, span->first) + raw.substr(span->second);
    }
    const fs::path legacy = out / "legacy_settings.json";
    mgh::writeBytes(legacy, old);
    r = run(midigenesis, {"reproduce", text(legacy)});
    check(r.code == 0 && r.out.find("identical") != std::string::npos, "VJ-027",
          "reproduce without build: " + std::to_string(r.code) + " " + head(strip(r.out), 200));
    std::printf("manifest build: %s\n", build ? mgh::canonical(*build).c_str() : "null");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_version_json_check, int argc, char** argv) {
    std::vector<std::string> given;
    std::string evidence;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--mg-evidence" && i + 1 < argc) {
            evidence = argv[++i];
        } else {
            given.push_back(argv[i]);
        }
    }
    if (given.size() != 4 && given.size() != 6) {
        std::printf("usage: mg_core_tests r6_version_json_check MIDIGENESIS CMAKE SOURCE_DIR WORK_DIR "
                    "[MIDIGENESIS_WS MIDIGENESIS_WS_MCP] [--mg-evidence MG_EVIDENCE]\n");
        return 2;
    }
    std::vector<std::string> a;
    for (const std::string& g : given) {
        std::error_code ec;
        const fs::path p = u8path(g);
        if (fs::exists(p, ec)) {
            a.push_back(text(fs::weakly_canonical(fs::absolute(p, ec), ec).make_preferred()));
        } else {
            a.push_back(g);
        }
    }
    const std::string midigenesis = a[0], cmake = a[1];
    const fs::path source = u8path(a[2]), work = u8path(a[3]);
    std::error_code ec;
    fs::create_directories(work, ec);
    const JsonValue base = versionJson(midigenesis);
    for (std::size_t i = 4; i < a.size(); ++i) {
        const JsonValue obj = versionJson(a[i]);
        check(!mgh::firstDifference(obj, base).has_value(), "VJ-028",
              text(u8path(a[i]).stem()) + " differs from midigenesis: " + mgh::canonical(obj) + " vs " +
                  mgh::canonical(base));
    }
    if (a.size() == 6) {
        const JsonValue* qt = base.find("qt");
        check(qt && qt->kind == JsonValue::Kind::Bool && qt->boolean, "VJ-029", "Qt programs built: qt must be true");
    }
    const JsonValue* own = base.find("sourceCommit");
    const std::string ownCommit = own && own->kind == JsonValue::Kind::String ? own->text : std::string();
    checkText(midigenesis, "midigenesis ", ownCommit);
    if (a.size() == 6) {
        checkText(a[4], "midigenesis_ws ", ownCommit);
        checkText(a[5], "midigenesis_ws_mcp ", ownCommit);
    }
    if (!evidence.empty()) {
        checkEvidence(evidence, ownCommit);
    }
    checkCapture(cmake, source, work);
    checkManifest(midigenesis, work, base);
    if (g_fails != 0) {
        std::printf("r6_version_json_check: %d failure(s)\n", g_fails);
        return 1;
    }
    std::printf("r6_version_json_check: OK\n");
    return 0;
}
