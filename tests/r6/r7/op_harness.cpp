// MG-1083c1 (Round 8, family D): tests/r6/r7/op_check.py converted to a C++ program, one case per CTest
// (evidence.r7_op_plan, _transcript, _replay, _new_experiment; same names, labels, timeouts and pass/fail lines).
//
// MG-956..959 (Round 7 OC): `mg_evidence op` (the subject) against the pre-MG-963 `studio.py op` of the
// evidence.r7_oracle_runner export (the oracle, MG_R7_ORACLE_RUNNER; since MG-963 the repository's studio.py forwards
// every op verb to mg_evidence), run from a launcher copy whose REPO is this repository and whose import path is the
// export (the two path lines only). Both tools run the same steps one after the other at the same paths (the folder is
// moved away in between), so every absolute path a child sees is the same. Inputs are development inputs only
// (checklist 5.1): the planted runner root (built here as tests/r6/runner/plant.py --write-root builds it),
// tests/fixtures/mgl/valid/reference_plan.json and the studio hosts built in the tree. stdout and stderr are compared
// with CRLF read as LF, and stderr is not compared on an internal error of the oracle (exit 1). Each case also checks
// that its comparison catches a planted difference. Expected values are hand-written here (outcome words, error codes,
// lint rules, file names, allowed session.json keys) or are the oracle's own outputs, never the evidence tool's.
// Assertion ids OP-nnn: specs/1083c1-mg-1083c1-op-family-d-tests-converted/evidence/op_check.assertion-map.md.
//
//   mg_core_tests r7_op_harness --case plan|transcript|replay|new-experiment --evidence <mg_evidence>
//       [--bin <folder of midigenesis_ws and midigenesis_studio_core>] --work <dir> --repo <source tree> --python <exe>
// Prints `r7_op_<case>: OK` only when everything matched; otherwise one `FAIL OP-nnn ...` line per problem and
// `r7_op_<case>: FAILED (<n> problem(s))`.
#include "files.h"
#include "json_canon.h"
#include "subprocess.h"

#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using mgh::JsonValue;

namespace {

struct Exit {
    int code;
    std::string msg;
};

struct Args {
    std::string kase, evidence, bin;
    fs::path work, repo, python, oracle;
};

struct Out {
    int code = -1;
    std::string out, err;
};
using Steps = std::vector<std::pair<std::string, Out>>;
using Tree = std::map<std::string, std::string>;

std::vector<std::string> problems;
void problem(const char* id, const std::string& text) { problems.push_back(std::string(id) + " " + text); }

std::string ps(const fs::path& p) { return fs::path(p).make_preferred().string(); }

fs::path resolved(const std::string& s) {
    std::error_code ec;
    fs::path p = fs::weakly_canonical(fs::absolute(fs::path(s)), ec);
    if (ec) p = fs::absolute(fs::path(s)).lexically_normal();
    return p.make_preferred();
}

std::string crlfToLf(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n') continue;
        out += s[i];
    }
    return out;
}

// Python's Path.read_text / write_text (text mode: universal newlines in, os.linesep out).
std::string readText(const fs::path& p) { return crlfToLf(mgh::readBytes(p)); }
void writeText(const fs::path& p, const std::string& s) {
#ifdef _WIN32
    std::string out;
    out.reserve(s.size() + 64);
    for (char c : s) {
        if (c == '\n') out += '\r';
        out += c;
    }
    mgh::writeBytes(p, out);
#else
    mgh::writeBytes(p, s);
#endif
}

std::vector<std::string> splitLines(const std::string& s) {  // str.splitlines for \n and \r\n
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start < s.size()) {
        std::size_t nl = s.find('\n', start);
        std::string line = s.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        out.push_back(line);
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    return out;
}

std::string join(const std::vector<std::string>& v, const std::string& sep) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) out += (i ? sep : "") + v[i];
    return out;
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    std::size_t pos = 0;
    while (!from.empty() && (pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return s;
}

// json.dumps(doc, sort_keys=True, separators=(",", ":")) with ensure_ascii (non-ASCII as \uXXXX, surrogate pairs).
void pyString(std::string& out, const std::string& s) {
    static const char* hex = "0123456789abcdef";
    auto u = [&](unsigned v) {
        out += "\\u";
        for (int sh = 12; sh >= 0; sh -= 4) out += hex[(v >> sh) & 0xf];
    };
    out += '"';
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            switch (c) {
                case '"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                case '\b': out += "\\b"; break;
                case '\f': out += "\\f"; break;
                default:
                    if (c < 0x20) u(c);
                    else out += static_cast<char>(c);
            }
            ++i;
            continue;
        }
        unsigned cp = 0;
        int n = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : 1;
        cp = c & (n == 3 ? 0x07 : n == 2 ? 0x0f : 0x1f);
        for (int k = 1; k <= n && i + k < s.size(); ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3f);
        i += static_cast<std::size_t>(n) + 1;
        if (cp >= 0x10000) {
            cp -= 0x10000;
            u(0xd800 + (cp >> 10));
            u(0xdc00 + (cp & 0x3ff));
        } else {
            u(cp);
        }
    }
    out += '"';
}
void pyDumps(std::string& out, const JsonValue& v) {
    switch (v.kind) {
        case JsonValue::Kind::Null: out += "null"; break;
        case JsonValue::Kind::Bool: out += v.boolean ? "true" : "false"; break;
        case JsonValue::Kind::Number: out += v.text; break;
        case JsonValue::Kind::String: pyString(out, v.text); break;
        case JsonValue::Kind::Array:
            out += '[';
            for (std::size_t i = 0; i < v.items.size(); ++i) {
                if (i) out += ',';
                pyDumps(out, v.items[i]);
            }
            out += ']';
            break;
        case JsonValue::Kind::Object: {
            out += '{';
            bool first = true;
            for (const auto& [k, m] : v.members) {
                if (!first) out += ',';
                first = false;
                pyString(out, k);
                out += ':';
                pyDumps(out, m);
            }
            out += '}';
            break;
        }
    }
}
std::string canon(const JsonValue& v) {
    std::string s;
    pyDumps(s, v);
    return s;
}
JsonValue jstr(const std::string& s) {
    JsonValue v;
    v.kind = JsonValue::Kind::String;
    v.text = s;
    return v;
}
JsonValue jnum(long long n) {
    JsonValue v;
    v.kind = JsonValue::Kind::Number;
    v.text = std::to_string(n);
    return v;
}
const JsonValue* get(const JsonValue& v, const char* k) { return v.kind == JsonValue::Kind::Object ? v.find(k) : nullptr; }
std::string getStr(const JsonValue& v, std::initializer_list<const char*> keys) {
    const JsonValue* cur = &v;
    for (const char* k : keys) {
        cur = get(*cur, k);
        if (!cur) return std::string();
    }
    return cur->kind == JsonValue::Kind::String ? cur->text : std::string();
}

// ---------------------------------------------------------------------------------------------- folders
void removeTree(const fs::path& p) {
    std::error_code ec;
    if (!fs::exists(p, ec)) return;
    for (auto it = fs::recursive_directory_iterator(p, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
        std::error_code e2;
        fs::permissions(it->path(), fs::perms::owner_write, fs::perm_options::add, e2);
    }
    fs::remove_all(p, ec);
}
void copyTree(const fs::path& from, const fs::path& to) {
    fs::create_directories(to);
    fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
}
void copyFile(const fs::path& from, const fs::path& to) {
    fs::create_directories(to.parent_path());
    fs::copy_file(from, to, fs::copy_options::overwrite_existing);
}
bool isDir(const fs::path& p) {
    std::error_code ec;
    return fs::is_directory(p, ec);
}
bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

// {relative posix path: bytes} of every file below folder (op_check.py tree()).
Tree tree(const fs::path& folder) {
    Tree t;
    if (!isDir(folder)) return t;
    for (const auto& e : fs::recursive_directory_iterator(folder)) {
        if (e.is_regular_file()) t[fs::relative(e.path(), folder).generic_string()] = mgh::readBytes(e.path());
    }
    return t;
}
std::vector<std::string> treeDiff(const Tree& a, const Tree& b, const std::function<bool(const std::string&)>& only = {}) {
    std::set<std::string> keys;
    for (const auto& [k, v] : a) keys.insert(k);
    for (const auto& [k, v] : b) keys.insert(k);
    std::vector<std::string> out;
    for (const auto& k : keys) {
        if (only && !only(k)) continue;
        const auto ia = a.find(k), ib = b.find(k);
        const bool same = ia != a.end() && ib != b.end() ? ia->second == ib->second : (ia == a.end() && ib == b.end());
        if (!same) out.push_back(k);
    }
    return out;
}
void compareTrees(const char* id, const std::string& label, const Tree& a, const Tree& b,
                  const std::function<bool(const std::string&)>& only = {}) {
    for (const auto& k : treeDiff(a, b, only)) problem(id, label + ": " + k + " differs");
}

// ---------------------------------------------------------------------------------------------- tools
std::string head(const std::string& s, std::size_t n) { return s.size() > n ? s.substr(0, n) : s; }

// (exit, stdout, stderr) of one `op` call through the oracle studio.py ("old") or mg_evidence ("new").
Out run(const std::string& tool, const std::vector<std::string>& args, const Args& a) {
    mgh::RunSpec s;
    if (tool == "old") {
        s.program = ps(a.python);
        s.args = {"-I", ps(a.oracle), "op"};
    } else {
        s.program = a.evidence;
        s.args = {"op"};
    }
    s.args.insert(s.args.end(), args.begin(), args.end());
    s.env = {{"MG_EVIDENCE_PYTHON", ps(a.python)}};
    s.timeoutSeconds = 1200.0;
    const mgh::RunResult r = mgh::run(s);
    return Out{r.exitCode, crlfToLf(r.out), crlfToLf(r.err)};
}

// op_check.py same_outputs: a description of the difference, or "" when equal (stderr skipped on an oracle exit 1).
std::string sameOutputs(const std::string& label, const Out& o, const Out& n) {
    const bool keep = o.code != 1;
    if (o.code != n.code || o.out != n.out || (keep && o.err != n.err)) {
        return label + ": old exit " + std::to_string(o.code) + " " + head(o.out, 400) + " " + head(o.err, 200) +
               " | new exit " + std::to_string(n.code) + " " + head(n.out, 400) + " " + head(n.err, 200);
    }
    return std::string();
}
void check(const char* id, const std::string& label, const Out& o, const Out& n) {
    const std::string p = sameOutputs(label, o, n);
    if (!p.empty()) problem(id, p);
}
// The comparison must catch a planted difference.
void planted(const char* id, const std::string& label, bool detected) {
    if (!detected) problem(id, "planted difference not detected: " + label);
}

struct Both {
    std::map<std::string, std::pair<Steps, fs::path>> by;
};
// Runs the same steps through both tools at the same paths; folder is moved to folder-<tool> after each tool.
Both both(const std::function<Steps(const std::string&)>& steps, const fs::path& folder,
          const std::function<void()>& setup = {}) {
    Both res;
    for (const std::string tool : {"old", "new"}) {
        removeTree(folder);
        if (setup) setup();
        Steps s = steps(tool);
        const fs::path kept = folder.parent_path() / (folder.filename().string() + "-" + tool);
        removeTree(kept);
        if (fs::exists(folder)) fs::rename(folder, kept);
        res.by[tool] = {std::move(s), kept};
    }
    const Steps& o = res.by["old"].first;
    const Steps& n = res.by["new"].first;
    for (std::size_t i = 0; i < std::min(o.size(), n.size()); ++i) check("OP-001", o[i].first, o[i].second, n[i].second);
    return res;
}

// ---------------------------------------------------------------------------------------------- planted root
// tests/r6/runner/plant.py Planted() with no options (no binaries, no evidence record, no git), as `--write-root`
// writes it: the fixture registry with its Index hashes, the claim-table rules, the validated methods, the fixture
// analyses with _common.py, the fixture manifest, song.json, then freeze.py --write.
const char* const kValidated =
    "{\n  \"methods\": {\n    \"percentile_bootstrap_ci\": {\n      \"evidence\": \"planted\",\n      \"status\": "
    "\"validated\"\n    },\n    \"sign_test\": {\n      \"evidence\": \"planted\",\n      \"status\": \"validated\"\n"
    "    },\n    \"wilcoxon_signed_rank_exact\": {\n      \"evidence\": \"planted\",\n      \"status\": "
    "\"validated\"\n    }\n  },\n  \"schema\": \"midigenesis.r6.validated_methods.v1\"\n}\n";

// freeze.entry_texts: the text from `## Exx` up to the next `## ` line, trailing newlines stripped.
std::map<std::string, std::string> entryTexts(const std::string& text) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (true) {
        const std::size_t nl = text.find('\n', start);
        lines.push_back(text.substr(start, nl == std::string::npos ? std::string::npos : nl - start));
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    std::map<std::string, std::string> out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string& l = lines[i];
        if (l.rfind("## E", 0) != 0) continue;
        std::size_t e = 4;
        while (e < l.size() && std::isdigit(static_cast<unsigned char>(l[e]))) ++e;
        if (e == 4 || l.find_first_not_of(" \t\r", e) != std::string::npos) continue;
        std::size_t j = i + 1;
        while (j < lines.size() && lines[j].rfind("## ", 0) != 0) ++j;
        std::string body;
        for (std::size_t k = i; k < j; ++k) body += (k > i ? "\n" : "") + lines[k];
        while (!body.empty() && body.back() == '\n') body.pop_back();
        out[l.substr(3, e - 3)] = body;
    }
    return out;
}

fs::path freshTemp(const std::string& prefix) {
    std::random_device rd;
    std::mt19937_64 gen((static_cast<unsigned long long>(rd()) << 32) ^ rd());
    for (int i = 0; i < 100; ++i) {
        char buf[32];
        std::snprintf(buf, sizeof buf, "%08llx", static_cast<unsigned long long>(gen() & 0xffffffffULL));
        const fs::path p = fs::temp_directory_path() / (prefix + buf);
        std::error_code ec;
        if (fs::create_directory(p, ec)) return p;
    }
    throw std::runtime_error("cannot create a temporary folder");
}

void plantRoot(const Args& a, const fs::path& dest) {
    const fs::path tmp = freshTemp("mg666-");
    const fs::path r = tmp / "root";
    const fs::path fix = a.repo / "tests" / "r6" / "runner" / "fixtures";
    std::string text = crlfToLf(mgh::readBytes(fix / "entries.md"));
    for (const auto& [eid, body] : entryTexts(text)) text = replaceAll(text, "{" + eid + "}", mgh::sha256Hex(body));
    mgh::writeBytes(r / "docs/lab/round6/experiments-r6.md", text);
    copyFile(a.repo / "docs/lab/engineering/rounds/round6/claim-table-rules.md",
             r / "docs/lab/engineering/rounds/round6/claim-table-rules.md");
    mgh::writeBytes(r / "scripts/experiments/validated_methods.json", kValidated);
    for (const auto& e : fs::directory_iterator(fix / "analyses")) {
        const std::string name = e.path().filename().string();
        if (name.size() < 4 || name[0] != 'e' || e.path().extension() != ".py") continue;
        const fs::path d = r / "scripts/experiments" / e.path().stem();
        copyFile(e.path(), d / "analysis.py");
        copyFile(fix / "analyses/_common.py", d / "_common.py");
    }
    copyFile(a.repo / "tests/fixtures/r6/manifest.json", r / "tests/fixtures/r6/manifest.json");
    copyFile(a.repo / "tests/fixtures/mgl/valid/reference_plan.json", r / "song.json");
    mgh::RunSpec s;
    s.program = ps(a.python);
    s.args = {"-I", ps(a.repo / "scripts/experiments/freeze.py"), "--write", "--root", ps(r)};
    s.workingDir = ps(tmp);
    s.timeoutSeconds = 600.0;
    const mgh::RunResult fr = mgh::run(s);
    if (fr.exitCode != 0) {
        removeTree(tmp);
        throw Exit{1, "OP-030 planting the runner root failed: " + fr.out + fr.err};
    }
    copyTree(r, dest);
    removeTree(tmp);
}

struct Root {
    fs::path root, pristine;
    void reset() const {
        removeTree(root);
        copyTree(pristine, root);
    }
};
Root plantedRoot(const Args& a) {
    Root r{a.work / "root", a.work / "root-pristine"};
    if (!isDir(r.pristine)) plantRoot(a, r.pristine);
    return r;
}

// ---------------------------------------------------------------------------------------------- session recording
fs::path song(const Args& a) { return a.repo / "tests" / "fixtures" / "mgl" / "valid" / "reference_plan.json"; }
const std::vector<std::string> kClock = {"--clock", "2026-01-01T00:00:00Z", "--seed", "7"};
const std::set<std::string> kSessionFiles = {"transcript.jsonl",  "chain-head.txt", "session.json",
                                             "plan.json",         "catalog.json",   "inputs.jsonl",
                                             "scratch-state.json", "rejected.jsonl"};

std::vector<std::string> cat(std::initializer_list<std::vector<std::string>> parts) {
    std::vector<std::string> out;
    for (const auto& p : parts) out.insert(out.end(), p.begin(), p.end());
    return out;
}

// The development sessions of the OC tests: studio requests with a placed input, a failing step, refusals and
// secret-like arguments (session s), and the E93 plan and run on the planted root (session p).
Steps record(const std::string& tool, const Args& a, const fs::path& root, bool withRunner = true) {
    const fs::path sess = a.work / "sessions";
    const std::vector<std::string> S = {"--session", "s", "--sessions", ps(sess), "--root", ps(root)};
    const std::vector<std::string> P = {"--session", "p", "--sessions", ps(sess), "--root", ps(root)};
    const std::string SONG = ps(song(a));
    Steps steps;
    auto op = [&](const std::string& label, const std::vector<std::string>& args) {
        steps.emplace_back(label, run(tool, args, a));
    };
    fs::create_directories(sess / "s" / "scratch");
    copyFile(song(a), sess / "s" / "scratch" / "placed.json");  // placed before the first child
    op("studio info (new session)", cat({{"studio", "info", "--input", SONG}, kClock, S, {"--bin", a.bin}}));
    op("studio snapshot", cat({{"studio", "snapshot", "--input", "placed.json", "--out", "x.mid"}, kClock, S}));
    copyFile(song(a), sess / "s" / "scratch" / "placed2.json");  // placed after two children
    op("studio info on a placed input", cat({{"studio", "info", "--input", "placed2.json"}, kClock, S}));
    const std::string missing = ps(a.work / "missing.json");
    op("studio info on a missing file", cat({{"studio", "info", "--input", missing}, kClock, S}));
    op("studio info --expect", cat({{"studio", "info", "--input", missing}, kClock, S, {"--expect", "3", "--expect", "5"}}));
    const std::vector<std::vector<std::string>> words = {
        {"nope"},
        {"info", "--input", "song.json", "--bogus-op"},
        {"info", "--nope", "1"},
        {"analyze", "seeds", "--n", "abc", "--spec", "plan.mgl"},
        {"analyze", "seeds", "--n", "3"},
        {"snapshot", "--format", "wav", "--out", "x.wav"},
        {"info", "--branch"},
        {"info", "--params", "{\"b\": 1, \"a\": 2}"},
        {"info", "--params", "[1]"},
        {"info", "--input", "x", "extra-word"}};
    for (const auto& w : words) op("studio " + join(w, " "), cat({{"studio"}, w, S}));
    op("studio --expect x", cat({{"studio", "info", "--input", SONG}, S, {"--expect", "x"}}));
    op("secret on a session (sk-ant)", cat({{"studio", "info", "--note", "sk-ant-" + std::string(24, 'a')}, S}));
    op("secret option value", cat({{"studio", "info", "--api-key", "plainvalue"}, S}));
    std::string ab1;
    for (int i = 0; i < 14; ++i) ab1 += "Ab1";
    op("secret long run", cat({{"studio", "info", "--note", ab1}, S}));
    op("secret without a session",
       {"plan", "E93", "--session", "z", "--sessions", ps(sess), "--dev-bin", "bearer abcdef"});
    op("status s", cat({{"status"}, S}));
    op("run without a plan", cat({{"run"}, S}));
    op("unknown verb", cat({{"frobnicate"}, S}));
    op("no verb", {});
    op("unknown option", cat({{"status"}, S, {"--bogus"}}));
    op("missing value", {"status", "--session"});
    op("missing session", {"status", "--sessions", ps(sess)});
    op("invalid session name", {"status", "--session", "bad name!", "--sessions", ps(sess)});
    op("no such session", {"status", "--session", "nosuch", "--sessions", ps(sess)});
    op("invalid clock", cat({{"plan", "E93"}, P, {"--dev-bin", a.bin, "--clock", "2026-02-30T00:00:00Z"}}));
    op("plan without --dev-bin", cat({{"plan", "E93"}, P}));
    op("plan with two entries", cat({{"plan", "E93", "E94"}, P, {"--dev-bin", a.bin}}));
    op("run with a word", cat({{"run", "x"}, S}));
    if (withRunner) {
        op("plan E93", cat({{"plan", "e93"}, P, {"--dev-bin", a.bin, "--clock", "2026-01-01T00:00:00Z"}}));
        op("plan again (session exists)", cat({{"plan", "E93"}, P, {"--dev-bin", a.bin}}));
        op("run", cat({{"run"}, P, {"--clock", "2026-01-01T00:00:00Z"}}));
        op("status p", cat({{"status"}, P}));
        op("studio on a planned session", cat({{"studio", "info", "--input", SONG}, kClock, P}));
    }
    op("verify s", cat({{"verify"}, S, {"--chain", "--schema"}}));
    op("report s", cat({{"report"}, S}));
    return steps;
}

// Re-chain a transcript after an edit (prev_sha256, sha256, chain-head.txt), as studio.py Session.append.
void relink(const fs::path& transcript) {
    std::string prev(64, '0');
    std::string out;
    for (const std::string& line : splitLines(mgh::readBytes(transcript))) {
        JsonValue rec = mgh::parseJson(line);
        rec.members.erase("sha256");
        rec.members["prev_sha256"] = jstr(prev);
        prev = mgh::sha256Hex(canon(rec));
        rec.members["sha256"] = jstr(prev);
        out += canon(rec) + "\n";
    }
    mgh::writeBytes(transcript, out);
    mgh::writeBytes(transcript.parent_path() / "chain-head.txt", prev);
}

// ---------------------------------------------------------------------------------------------- cases
void casePlan(const Args& a) {
    const Root root = plantedRoot(a);
    Both res = both([&](const std::string& tool) { return record(tool, a, root.root); }, a.work / "sessions",
                    [&] { root.reset(); });
    const fs::path o = res.by["old"].second, n = res.by["new"].second;
    compareTrees("OP-002", "plan.json", tree(o / "p"), tree(n / "p"), [](const std::string& k) { return k == "plan.json"; });
    planted("OP-003", "a changed document",
            !sameOutputs("planted", Out{0, "{\"a\": 1}\n", ""}, Out{0, "{\"a\": 2}\n", ""}).empty());
    planted("OP-004", "a changed exit code", !sameOutputs("planted", Out{2, "", ""}, Out{7, "", ""}).empty());
}

// op_check.py ABSOLUTE: rb'(?<![A-Za-z0-9])[A-Za-z]:[\\/]|(?:^|[\s"\'=(\[,])(?:/|\\\\)[A-Za-z0-9._~$-]' (re.M),
// leftmost non-overlapping matches.
std::vector<std::string> absoluteHits(const std::string& d) {
    auto alpha = [](char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0; };
    auto alnum = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; };
    auto tailOk = [](char c) {
        return std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '_' || c == '~' || c == '$' || c == '-';
    };
    auto rooted = [&](std::size_t i) -> std::size_t {  // length of (?:/|\\\\)[A-Za-z0-9._~$-] at i, or 0
        if (i < d.size() && d[i] == '/' && i + 1 < d.size() && tailOk(d[i + 1])) return 2;
        if (i + 1 < d.size() && d[i] == '\\' && d[i + 1] == '\\' && i + 2 < d.size() && tailOk(d[i + 2])) return 3;
        return 0;
    };
    static const std::string pre = std::string(" \t\n\r\f\v") + "\"'=([,";
    std::vector<std::string> hits;
    std::size_t i = 0;
    while (i < d.size()) {
        if (alpha(d[i]) && i + 2 < d.size() && d[i + 1] == ':' && (d[i + 2] == '\\' || d[i + 2] == '/') &&
            (i == 0 || !alnum(d[i - 1]))) {
            hits.push_back(d.substr(i, 3));
            i += 3;
            continue;
        }
        if (i == 0 || d[i - 1] == '\n') {
            if (const std::size_t len = rooted(i)) {
                hits.push_back(d.substr(i, len));
                i += len;
                continue;
            }
        }
        if (pre.find(d[i]) != std::string::npos) {
            if (const std::size_t len = rooted(i + 1)) {
                hits.push_back(d.substr(i, len + 1));
                i += len + 1;
                continue;
            }
        }
        ++i;
    }
    return hits;
}

void caseTranscript(const Args& a) {
    const Root root = plantedRoot(a);
    Both res = both([&](const std::string& tool) { return record(tool, a, root.root); }, a.work / "sessions",
                    [&] { root.reset(); });
    const fs::path old = res.by["old"].second, nw = res.by["new"].second;
    for (const std::string name : {"s", "p"}) {
        const Tree o = tree(old / name), n = tree(nw / name);
        compareTrees("OP-005", "session " + name, o, n, [](const std::string& k) { return kSessionFiles.count(k) > 0; });
        std::vector<std::string> ob, nb;
        for (const auto& [k, v] : o)
            if (k.rfind("blobs/", 0) == 0) ob.push_back(k);
        for (const auto& [k, v] : n)
            if (k.rfind("blobs/", 0) == 0) nb.push_back(k);
        if (ob != nb)
            problem("OP-006", "session " + name + ": blob names differ (" + std::to_string(ob.size()) + " vs " +
                                  std::to_string(nb.size()) + ")");
    }
    // No credential text, and no absolute local path (home folder, repository, build, work folder) in any file the
    // evidence tool recorded (MAC-TEST-036); session.json is the declared exception (its local paths, never part of
    // the chain): its keys are checked instead.
    const char* up = std::getenv("USERPROFILE");
    const char* hm = std::getenv("HOME");
    const std::string home = up && *up ? up : (hm ? hm : "");
    std::vector<std::string> needles = {"sk-ant-"};
    for (const std::string& path : {home, ps(a.repo), a.bin, ps(a.work)}) {
        if (path.size() > 3) {
            const std::string l = lower(path);
            needles.push_back(l);
            needles.push_back(replaceAll(l, "\\", "/"));
            needles.push_back(replaceAll(l, "\\", "\\\\"));
        }
    }
    for (const auto& [f, data] : tree(nw)) {
        const std::string base = f.substr(f.rfind('/') == std::string::npos ? 0 : f.rfind('/') + 1);
        if (!kSessionFiles.count(base)) continue;
        if (base == "session.json") {
            const JsonValue doc = mgh::parseJson(data);
            static const std::set<std::string> allowed = {"bin", "program", "root", "entry"};
            std::string extra;
            for (const auto& [k, v] : doc.members) {
                if (!allowed.count(k)) extra += " " + k;
            }
            if (!extra.empty()) problem("OP-007", f + ": keys beyond the declared local paths:" + extra);
            continue;
        }
        const std::string low = lower(data);
        for (const auto& nd : needles)
            if (low.find(nd) != std::string::npos) problem("OP-008", "recorded file " + f + " holds " + nd);
        const auto hits = absoluteHits(data);
        if (!hits.empty()) {
            std::string h;
            for (std::size_t i = 0; i < std::min<std::size_t>(4, hits.size()); ++i) h += " " + hits[i];
            problem("OP-009", "recorded file " + f + " holds absolute paths:" + h);
        }
    }
    // Tampered copies of each recorded session: both tools give the same verdict.
    const fs::path tam = a.work / "tamper";
    removeTree(tam);
    for (const std::string name : {"s", "p"}) {
        std::vector<std::string> lines;
        {
            const std::string body = mgh::readBytes(old / name / "transcript.jsonl");
            std::size_t start = 0, nl;
            while ((nl = body.find('\n', start)) != std::string::npos) {
                lines.push_back(body.substr(start, nl - start));
                start = nl + 1;
            }
        }
        const std::string key = "\"stdout_sha256\":\"";
        const std::size_t at = lines.at(1).find(key);
        if (at == std::string::npos) throw std::runtime_error("no stdout_sha256 in line 2 of session " + name);
        const std::size_t k = at + key.size();
        std::string flipped = lines[1];
        flipped[k] = lines[1][k] != '0' ? '0' : '1';
        std::vector<std::string> fl = lines, ro = lines, dr = lines, ap = lines;
        fl[1] = flipped;
        std::swap(ro[1], ro[2]);
        dr.erase(dr.begin() + 2);
        ap.push_back(lines.back());
        const std::vector<std::pair<std::string, std::vector<std::string>>> copies = {
            {"untouched", lines}, {"flipped", fl}, {"reordered", ro}, {"dropped", dr}, {"appended", ap}};
        for (const auto& [kind, body] : copies) {
            const std::string dn = name + "-" + kind;
            const fs::path d = tam / dn;
            copyTree(old / name, d);
            mgh::writeBytes(d / "transcript.jsonl", join(body, "\n") + "\n");
            const std::vector<std::string> args = {"verify", "--session", dn, "--sessions", ps(tam), "--chain", "--schema"};
            const Out o = run("old", args, a);
            const Out n = run("new", args, a);
            check("OP-010", "verify " + dn, o, n);
            const JsonValue v = mgh::parseJson(n.out);
            const std::string outcome = getStr(v, {"result", "outcome"});
            if (kind == "untouched") {
                if (outcome != "verified") problem("OP-011", "untouched copy " + dn + " does not verify: " + n.out);
            } else {
                planted("OP-012", "tampered copy " + dn, outcome == "chain_broken");
            }
        }
    }
    planted("OP-013", "a changed transcript byte",
            treeDiff({{"t", "a"}}, {{"t", "b"}}) == std::vector<std::string>{"t"});
}

void caseReplay(const Args& a) {
    const Root root = plantedRoot(a);
    root.reset();
    const fs::path base = a.work / "base";
    removeTree(base);
    record("old", a, root.root);
    fs::rename(a.work / "sessions", base);
    // The root as the recording left it (the runner numbers its runs from out/experiments): restored before each tool.
    const fs::path recorded = a.work / "root-recorded";
    removeTree(recorded);
    copyTree(root.root, recorded);
    auto restore = [&] {
        removeTree(root.root);
        copyTree(recorded, root.root);
    };
    // Planted copies: a rewritten kept output blob, a non-offline provider (chain re-linked), a tampered transcript.
    JsonValue snap;
    for (const std::string& line : splitLines(readText(base / "s" / "transcript.jsonl"))) {
        JsonValue rec = mgh::parseJson(line);
        const JsonValue* argv = get(rec, "argv");
        bool hasSnap = false;
        if (argv)
            for (const auto& x : argv->items) hasSnap = hasSnap || (x.kind == JsonValue::Kind::String && x.text == "snapshot");
        if (getStr(rec, {"kind"}) == "child" && hasSnap) snap = rec;
    }
    const JsonValue* snapSeq = get(snap, "seq");
    if (!snapSeq) throw std::runtime_error("no snapshot child in the recorded session s");
    const std::string seq = snapSeq->text;
    std::map<std::string, std::pair<std::string, std::string>> plantedCopies;  // name -> (outcome or "", field)
    const fs::path d = a.work / "planted";
    removeTree(d);
    // A recorded output file whose kept bytes and hash were rewritten (chain re-linked): the replay must differ.
    auto rewrite = [&](const fs::path& t, const std::function<void(JsonValue&)>& edit) {
        std::vector<std::string> lines = splitLines(readText(t));
        for (auto& line : lines) {
            JsonValue rec = mgh::parseJson(line);
            const JsonValue* s = get(rec, "seq");
            if (s && s->text == seq) {
                edit(rec);
                line = canon(rec);
            }
        }
        writeText(t, join(lines, "\n") + "\n");
        relink(t);
    };
    copyTree(base / "s", d / "s-blob");
    const std::string plantedBytes = "planted divergence";
    const std::string plantedSha = mgh::sha256Hex(plantedBytes);
    rewrite(d / "s-blob" / "transcript.jsonl", [&](JsonValue& rec) {
        for (auto& f : rec.members["files"].items) {
            if (getStr(f, {"path"}) == "x.mid") {
                f.members["sha256"] = jstr(plantedSha);
                f.members["bytes"] = jnum(static_cast<long long>(plantedBytes.size()));
            }
        }
    });
    mgh::writeBytes(d / "s-blob" / "blobs" / plantedSha, plantedBytes);
    plantedCopies["s-blob"] = {"replay_mismatch", "files"};
    copyTree(base / "s", d / "s-provider");
    rewrite(d / "s-provider" / "transcript.jsonl", [&](JsonValue& rec) {
        auto& items = rec.members["argv"].items;
        items.insert(items.begin() + 4, {jstr("--provider"), jstr("anthropic")});
    });
    plantedCopies["s-provider"] = {"replay_mismatch", "provider"};
    copyTree(base / "s", d / "s-tampered");
    {
        const fs::path t = d / "s-tampered" / "transcript.jsonl";
        std::string body = mgh::readBytes(t);
        const std::string from = "\"verb\":\"studio\"";
        const std::size_t at = body.find(from);
        if (at != std::string::npos) body.replace(at, from.size(), "\"verb\":\"Studio\"");
        mgh::writeBytes(t, body);
    }
    plantedCopies["s-tampered"] = {"", ""};

    const fs::path sess = a.work / "sessions";
    std::vector<std::pair<std::string, fs::path>> order = {{"s", base / "s"}, {"p", base / "p"}};
    for (const auto& [name, v] : plantedCopies) order.emplace_back(name, d / name);
    for (const auto& [name, src] : order) {
        auto steps = [&, name = name, src = src](const std::string& tool) {
            copyTree(src, sess / name);
            const std::vector<std::string> S = {"--session", name, "--sessions", ps(sess)};
            Steps st;
            st.emplace_back("replay " + name, run(tool, cat({{"replay"}, S}), a));
            st.emplace_back("report " + name, run(tool, cat({{"report"}, S}), a));
            st.emplace_back("verify " + name + " after replay", run(tool, cat({{"verify"}, S, {"--chain"}}), a));
            return st;
        };
        Both res = both(steps, sess, restore);
        compareTrees("OP-014", "replayed " + name, tree(res.by["old"].second / name), tree(res.by["new"].second / name),
                     [](const std::string& k) {
                         return k == "transcript.jsonl" || k == "chain-head.txt" || k == "replay-scratch/replay-report.json";
                     });
        const std::string first = res.by["new"].first.at(0).second.out;
        const JsonValue doc = mgh::parseJson(first.empty() ? "{}" : first);
        const auto pc = plantedCopies.find(name);
        if (pc != plantedCopies.end()) {
            if (pc->second.first.empty()) {
                planted("OP-015", name + " refused", getStr(doc, {"error", "code"}) == "op.replay.unverified");
            } else {
                bool inFields = false;
                const JsonValue* r = get(doc, "result");
                const JsonValue* steps2 = r ? get(*r, "steps") : nullptr;
                if (steps2)
                    for (const auto& s : steps2->items) inFields = inFields || getStr(s, {"field"}) == pc->second.second;
                planted("OP-016", name + " " + pc->second.second,
                        getStr(doc, {"result", "outcome"}) == pc->second.first && inFields);
            }
        } else if (name == "s" && getStr(doc, {"result", "outcome"}) != "replayed") {
            problem("OP-017", "replay of the untouched session s: " + getStr(doc, {"result", "outcome"}));
        }
    }
    planted("OP-018", "a changed replay report", treeDiff({{"r", "x"}}, {{"r", "y"}}) == std::vector<std::string>{"r"});
}

// MG-959b planted drafts (never run; only read by the lint), verbatim from op_check.py.
const char* const kLintRun = R"PY("""Planted lint draft."""
import random
import time, datetime
import subprocess
import helper
from seeded import value
from socket import socket as sock
from pathlib import Path
import pathlib

x = random.random()
t = time.time()
n = datetime.datetime.now()
d = datetime.date.today()
os.system("x")
y = os.popen(
    "y")
h = hash("a")
for k in {1, 2}:
    pass
for k in {1: 2}:
    pass
s = [v for v in set([3, 4])]
u = {a for a in
     frozenset((1,))}
data = open("../../../../fx/a.txt").read()
other = open("../../../../fx/b.txt")
inside = Path("results/x.json")
far = pathlib.Path("/elsewhere/x")
kw = open(file="../../../../fx/c.txt")
r = random.Random()
q = random.Random(4)
v = (random
     .choice([1]))
msg = f"{time.time()} and {x!r:>{len(msg)}}"
g = foo().time.time()
w = random.seed(a=1)


def later(path="../../../../fx/d.txt"):
    return open(path), open(("../../../../fx/e.txt"))
)PY";
const char* const kLintHelper = R"PY(import requests
import http.client
from urllib import request
for x in {1, 2}:
    print(x)
)PY";
const char* const kLintSeeded = R"PY(import random
import time
random.seed(7)
value = random.random()
rng = random.Random()
stamp = time.time_ns()
)PY";

void caseNewExperiment(const Args& a) {
    const fs::path root = a.work / "exp-root";
    auto fill = [](const fs::path& folder, const std::string& cost) {
        std::vector<std::string> out;
        for (const std::string& line : splitLines(readText(folder / "prereg.md"))) {
            const bool field = line.rfind("- **", 0) == 0 && line.size() >= 8 && line.compare(line.size() - 4, 4, "**: ") == 0;
            if (field) {
                const std::string name = line.substr(4, line.size() - 8);
                out.push_back(line + (name == "Cost class" ? cost : "planted value for " + name));
            } else {
                out.push_back(line);
            }
        }
        writeText(folder / "prereg.md", join(out, "\n") + "\n");
    };
    // json.dumps({"fixtures": entries}, indent=2) + "\n" for entries of {path, sha256}
    auto fixtures = [](const fs::path& folder, const std::vector<std::pair<std::string, std::string>>& entries) {
        std::string s = "{\n  \"fixtures\": [";
        if (entries.empty()) {
            s += "]";
        } else {
            for (std::size_t i = 0; i < entries.size(); ++i) {
                s += std::string(i ? "," : "") + "\n    {\n      \"path\": ";
                pyString(s, entries[i].first);
                s += ",\n      \"sha256\": ";
                pyString(s, entries[i].second);
                s += "\n    }";
            }
            s += "\n  ]";
        }
        s += "\n}\n";
        writeText(folder / "fixtures.json", s);
    };
    auto steps = [&](const std::string& tool) {
        const std::vector<std::string> R = {"--root", ps(root)};
        const fs::path exp = root / "docs" / "lab" / "experiments";
        Steps res;
        auto op = [&](const std::string& label, std::vector<std::string> args) {
            args.insert(args.end(), R.begin(), R.end());
            res.emplace_back(label, run(tool, args, a));
        };
        fs::create_directories(root);
        mgh::writeBytes(root / "fx" / "a.txt", "fixture bytes\n");
        const std::string good = mgh::sha256Hex("fixture bytes\n");
        op("new-experiment demo", {"new-experiment", "demo"});
        op("new-experiment demo again", {"new-experiment", "demo"});
        op("new-experiment bad name", {"new-experiment", "Bad_Name"});
        op("new-experiment no name", {"new-experiment"});
        op("new-experiment two names", {"new-experiment", "a", "b"});
        op("new-experiment unknown option", {"new-experiment", "demo2", "--bogus", "x"});
        op("freeze missing experiment", {"freeze", "nosuch"});
        op("freeze empty draft", {"freeze", "demo"});
        fill(exp / "demo", "paid");
        op("freeze paid cost class", {"freeze", "demo"});
        writeText(exp / "demo" / "prereg.md",
                  replaceAll(readText(exp / "demo" / "prereg.md"), "**Cost class**: paid", "**Cost class**: offline"));
        fixtures(exp / "demo", {{"fx/a.txt", std::string(64, '0')}});
        op("freeze changed fixture byte", {"freeze", "demo"});
        fixtures(exp / "demo", {{"fx/missing.txt", good}});
        op("freeze missing fixture", {"freeze", "demo"});
        fixtures(exp / "demo", {{"fx/a.txt", good}});
        op("freeze valid draft", {"freeze", "demo"});
        const Tree before = tree(exp / "demo");
        op("freeze again", {"freeze", "demo"});
        op("new-experiment demo3", {"new-experiment", "demo3"});
        fill(exp / "demo3", "offline");
        op("freeze demo3", {"freeze", "demo3"});
        if (tree(exp / "demo") != before) problem("OP-019", tool + ": freezing demo3 changed demo (add-only)");
        // MG-959b: the reproducibility lint and its repository domain on planted drafts (findings only, no refusal)
        op("new-experiment lintdemo", {"new-experiment", "lintdemo"});
        fill(exp / "lintdemo", "offline");
        writeText(exp / "lintdemo" / "run.py", kLintRun);
        writeText(exp / "lintdemo" / "helper.py", kLintHelper);
        writeText(exp / "lintdemo" / "seeded.py", kLintSeeded);
        fixtures(exp / "lintdemo", {{"fx/a.txt", good}});
        op("freeze lintdemo", {"freeze", "lintdemo"});
        fs::remove(exp / "lintdemo" / "prereg.lock.json");
        fixtures(exp / "lintdemo", {});
        op("freeze lintdemo without the listed fixture", {"freeze", "lintdemo"});
        return res;
    };
    Both res = both(steps, root);
    compareTrees("OP-020", "experiment files", tree(res.by["old"].second), tree(res.by["new"].second));
    for (const std::string tool : {"old", "new"}) {
        if (!isFile(res.by[tool].second / "docs" / "lab" / "experiments" / "demo" / "prereg.lock.json"))
            problem("OP-021", tool + ": no lock for the valid draft");
    }
    planted("OP-022", "a changed scaffold byte",
            treeDiff({{"prereg.md", "a\r\n"}}, {{"prereg.md", "a\n"}}) == std::vector<std::string>{"prereg.md"});
    // MG-959b: the planted drafts must give findings of every rule (so equal locks are not equal empty lists), and the
    // comparison must catch one changed finding
    const fs::path lock = res.by["new"].second / "docs" / "lab" / "experiments" / "lintdemo" / "prereg.lock.json";
    std::vector<JsonValue> lint;
    if (isFile(lock)) {
        const JsonValue doc = mgh::parseJson(mgh::readBytes(lock));
        if (const JsonValue* l = get(doc, "lint")) lint = l->items;
    }
    std::set<std::string> rules, files;
    for (const auto& f : lint) {
        rules.insert(getStr(f, {"rule"}));
        files.insert(getStr(f, {"file"}));
    }
    const std::set<std::string> want = {"unseeded-random", "wall-clock", "unlisted-read", "subprocess-or-socket", "hash-order"};
    if (rules != want || files != std::set<std::string>{"run.py", "helper.py", "seeded.py"}) {
        std::string r, f;
        for (const auto& x : rules) r += " " + x;
        for (const auto& x : files) f += " " + x;
        problem("OP-023", "lint findings: rules" + r + " files" + f);
    }
    std::vector<Out> oldRes, newRes;
    for (const auto& [label, o] : res.by["old"].first)
        if (label.rfind("freeze lintdemo", 0) == 0) oldRes.push_back(o);
    for (const auto& [label, o] : res.by["new"].first)
        if (label.rfind("freeze lintdemo", 0) == 0) newRes.push_back(o);
    bool outsEqual = oldRes.size() == newRes.size();
    for (std::size_t i = 0; outsEqual && i < oldRes.size(); ++i) outsEqual = oldRes[i].out == newRes[i].out;
    if (oldRes.size() != 2 || !outsEqual) {
        problem("OP-024", "lint: the freeze outputs differ between the tools");
    } else if (oldRes[0].out == oldRes[1].out) {
        problem("OP-025", "lint: listing the fixture did not change the unlisted-read findings (repository domain)");
    }
    if (!lint.empty()) {
        JsonValue all;
        all.kind = JsonValue::Kind::Array;
        all.items = lint;
        JsonValue moved = all;
        JsonValue& line = moved.items[0].members["line"];
        line = jnum(std::stoll(line.text.empty() ? "0" : line.text) + 1);
        planted("OP-026", "a changed lint finding",
                !sameOutputs("lint", Out{0, canon(all), ""}, Out{0, canon(moved), ""}).empty());
    }
}

// The pre-MG-963 studio.py of the oracle export, as a launcher in WORK (REPO and the import path re-pointed).
std::string pyRepr(const std::string& s) {  // repr() of a str without quotes or non-ASCII (a path)
    return "'" + replaceAll(s, "\\", "\\\\") + "'";
}
fs::path oracleStudio(const Args& a) {
    const char* folder = std::getenv("MG_R7_ORACLE_RUNNER");
    if (!folder || !*folder) throw Exit{1, "OP-027 MG_R7_ORACLE_RUNNER is not set (CTest fixture evidence.r7_oracle_runner)"};
    const fs::path lib = resolved(folder) / "scripts" / "experiments";
    std::string text = readText(lib / "studio.py");
    const std::vector<std::pair<std::string, std::string>> edits = {
        {"sys.path.insert(0, str(Path(__file__).resolve().parent))", "sys.path.insert(0, " + pyRepr(ps(lib)) + ")"},
        {"REPO = Path(__file__).resolve().parents[2]", "REPO = Path(" + pyRepr(ps(a.repo)) + ")"}};
    for (const auto& [from, to] : edits) {
        std::size_t count = 0;
        for (std::size_t p = text.find(from); p != std::string::npos; p = text.find(from, p + from.size())) ++count;
        if (count != 1) throw Exit{1, "OP-028 oracle studio.py: expected one line '" + from + "'"};
        text = replaceAll(text, from, to);
    }
    const fs::path launcher = a.work / "oracle-studio.py";
    writeText(launcher, text);
    return launcher;
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_op_harness, int argc, char** argv) {
    Args a;
    std::string work, repo, python;
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string k = argv[i], v = argv[i + 1];
        if (k == "--case") a.kase = v;
        else if (k == "--evidence") a.evidence = v;
        else if (k == "--bin") a.bin = v;
        else if (k == "--work") work = v;
        else if (k == "--repo") repo = v;
        else if (k == "--python") python = v;
    }
    static const std::map<std::string, std::function<void(const Args&)>> cases = {
        {"plan", casePlan}, {"transcript", caseTranscript}, {"replay", caseReplay}, {"new-experiment", caseNewExperiment}};
    const auto it = cases.find(a.kase);
    if (it == cases.end() || a.evidence.empty() || work.empty() || repo.empty() || python.empty()) {
        std::fprintf(stderr, "usage: r7_op_harness --case plan|transcript|replay|new-experiment --evidence EXE [--bin DIR] "
                             "--work DIR --repo DIR --python EXE\n");
        return 2;
    }
    a.evidence = ps(resolved(a.evidence));
    if (!a.bin.empty()) a.bin = ps(resolved(a.bin));
    a.work = resolved(work);
    a.repo = resolved(repo);
    a.python = fs::path(python).make_preferred();
    const std::string name = "r7_op_" + replaceAll(a.kase, "-", "_");
    try {
        fs::create_directories(a.work);
        a.oracle = oracleStudio(a);
        if (a.kase != "new-experiment" && a.bin.empty()) throw Exit{1, "OP-029 --bin is required for this case"};
        it->second(a);
    } catch (const Exit& e) {
        std::fprintf(stderr, "%s\n", e.msg.c_str());
        return e.code;
    } catch (const std::exception& e) {
        std::printf("FAIL %s: exception: %s\n", name.c_str(), e.what());
        return 1;
    }
    if (!problems.empty()) {
        for (const auto& p : problems) std::printf("FAIL %s\n", p.c_str());
        std::printf("%s: FAILED (%zu problem(s))\n", name.c_str(), problems.size());
        return 1;
    }
    std::printf("%s: OK\n", name.c_str());
    return 0;
}
