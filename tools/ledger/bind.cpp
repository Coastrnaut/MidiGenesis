// `mg_ledger bind MG-NNN` (MG-840): port of scripts/speckit_feature.py. Binds a ledger feature (or a planned
// feature from its plan entry) to its Spec Kit directory: starts Spec Kit's own Python template scripts
// (create_new_feature.py, setup_plan.py, setup_tasks.py; `.specify/` stays Python, plan A6), writes
// .specify/feature.json and the first-bind {spec_dir}/started.json, with the same stdout lines, stderr message and exit
// codes as the Python script.
//
// Differences kept on purpose (parity.md): the ledger path honours MG_LEDGER_PATH as ledger.py does (the Python script
// always reads ROOT/.autonomy/ledger.json; equal when the variable is unset); the interpreter is MG_PYTHON or `python`
// (the Python script uses its own sys.executable); MG_LEDGER_NOW fixes the started.json time (tests only).
//
// Start failures (2026-12-06 chore): under a loaded machine a child process can fail to initialise
// (STATUS_DLL_INIT_FAILED, 0xC0000142, before any script code runs). bind used to return that raw status as its own
// exit code, which Git Bash reports as 127 ("command not found") although Python is installed. A Spec Kit step whose
// status is a start failure is now started again (3 attempts, 1 s and 2 s apart), and a status that is still not an
// ordinary exit code (0..255) ends bind with exit 3 and a message naming the step, the interpreter and the status.
#include "part4_cli.h"

#include "archive.h"
#include "clock.h"
#include "ledger.h"
#include "mgid.h"
#include "output.h"
#include "process.h"
#include "pyfmt.h"
#include "text.h"

#include "midigenesis/core/platform.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <string_view>
#include <system_error>
#include <thread>

namespace mgledger {

namespace {

using mg::platform::kWindows;  // platform seam (MG-987)

// Path.write_text(text, encoding="utf-8"): "\n" becomes the platform line end (os.linesep).
void writeText(const fs::path& p, const std::string& text) {
    std::string out;
    if (kWindows) {
        for (char c : text) {
            if (c == '\n') out += "\r\n";
            else out.push_back(c);
        }
    } else {
        out = text;
    }
    if (!writeFileBytes(p, out)) throw PythonError("OSError: cannot write " + pathToUtf8(p));
}

// Path.read_text(encoding="utf-8") as code points; nullopt when the file cannot be read (OSError), PythonError on a
// decoding error when `strict` (UnicodeDecodeError propagates in the Python script).
std::optional<std::u32string> readTextU32(const fs::path& p) {
    auto bytes = readFileBytes(p);
    if (!bytes) return std::nullopt;
    auto dec = decodeUtf8Strict(universalNewlines(*bytes));
    if (!dec) throw PythonError("UnicodeDecodeError: " + pathToUtf8(p) + " is not valid UTF-8");
    return dec;
}

bool isLineBreak(char32_t c) {
    return c == U'\n' || c == U'\r' || c == 0x0B || c == 0x0C || c == 0x1C || c == 0x1D || c == 0x1E || c == 0x85 ||
           c == 0x2028 || c == 0x2029;
}

// str.splitlines() (no line ends kept)
std::vector<std::u32string> splitLines(const std::u32string& s) {
    std::vector<std::u32string> lines;
    size_t i = 0, start = 0;
    while (i < s.size()) {
        if (isLineBreak(s[i])) {
            lines.push_back(s.substr(start, i - start));
            if (s[i] == U'\r' && i + 1 < s.size() && s[i + 1] == U'\n') ++i;
            start = ++i;
        } else {
            ++i;
        }
    }
    if (start < s.size()) lines.push_back(s.substr(start));
    return lines;
}

bool startsWith(const std::u32string& s, size_t at, std::u32string_view p) {
    return s.size() >= at + p.size() && std::u32string_view(s).substr(at, p.size()) == p;
}

// HEADING = ^#### (MG-(?:\d{3}|[1-9]\d{3})) (?:—|-) (.+)$  -> (id, name stripped)
// Four-digit chore 2026-12-09: canonical three- or four-digit ids (mgid.h); three-digit headings match as before.
bool matchHeading(const std::u32string& line, std::string& id, std::string& name) {
    if (!startsWith(line, 0, U"#### MG-")) return false;
    const size_t nd = mgid::digitsAt(line, 8);
    if (nd == 0) return false;
    size_t i = 8 + nd;
    if (i >= line.size() || line[i] != U' ') return false;
    ++i;
    if (i >= line.size() || (line[i] != U'—' && line[i] != U'-')) return false;
    ++i;
    if (i >= line.size() || line[i] != U' ') return false;
    ++i;
    if (i >= line.size()) return false;  // (.+) needs one character
    id = u32ToWtf8(line.substr(5, 3 + nd));
    name = u32ToWtf8(pyStrip(line.substr(i)));
    return true;
}

// DEP = ^\*\*Dependency:\*\* ([^.]+)\. \*\*Spec slug:\*\* ([a-z0-9-]+)\.  -> slug
bool matchDep(const std::u32string& line, std::string& slug) {
    static constexpr std::u32string_view pre = U"**Dependency:** ";
    static constexpr std::u32string_view mid = U". **Spec slug:** ";
    if (!startsWith(line, 0, pre)) return false;
    size_t dot = line.find(U'.', pre.size());
    if (dot == std::u32string::npos || dot == pre.size()) return false;  // [^.]+ ends right before the first '.'
    if (!startsWith(line, dot, mid)) return false;
    size_t i = dot + mid.size(), s = i;
    while (i < line.size() && ((line[i] >= U'a' && line[i] <= U'z') || (line[i] >= U'0' && line[i] <= U'9') ||
                               line[i] == U'-'))
        ++i;
    if (i == s || !startsWith(line, i, U". ")) return false;
    slug = u32ToWtf8(line.substr(s, i - s));
    return true;
}

std::string asciiLower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

// fnmatch of "<prefix>*<suffix>" (pathlib glob: case-insensitive on Windows)
bool globMatch(const std::string& nameIn, const std::string& prefix, const std::string& suffix) {
    std::string name = kWindows ? asciiLower(nameIn) : nameIn;
    return name.size() >= prefix.size() + suffix.size() && name.compare(0, prefix.size(), prefix) == 0 &&
           name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// plan_files(root): the active plan, then sorted(rounds.glob("round*/round*-plan.md")), then the backlog plan (CR-19)
std::vector<fs::path> planFiles(const fs::path& root) {
    std::vector<fs::path> files = {root / "docs" / "lab" / "engineering" / "autocreator.md"};
    const fs::path rounds = root / "docs" / "lab" / "engineering" / "rounds";
    std::vector<std::pair<std::vector<std::string>, fs::path>> found;
    std::error_code ec;
    if (fs::is_directory(rounds, ec)) {
        for (const auto& d : fs::directory_iterator(rounds, ec)) {
            const std::string dn = pathToUtf8(d.path().filename());
            std::error_code e2;
            if (!globMatch(dn, "round", "") || !d.is_directory(e2)) continue;
            for (const auto& f : fs::directory_iterator(d.path(), e2)) {
                const std::string fn = pathToUtf8(f.path().filename());
                if (!globMatch(fn, "round", "-plan.md")) continue;
                // PurePath ordering: the parts compared one by one (lower-cased on Windows)
                std::vector<std::string> key = {dn, fn};
                if (kWindows)
                    for (auto& k : key) k = u32ToWtf8(pyLower(wtf8ToU32(k)));
                found.push_back({key, f.path()});
            }
        }
    }
    std::sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (auto& f : found) files.push_back(f.second);
    // CR-19 (living backlog): the entries `mg_ledger allocate --apply` writes
    files.push_back(root / "docs" / "lab" / "engineering" / "backlog" / "plan.md");
    return files;
}

// plan_entry(fid, root)
std::optional<Value> planEntry(const std::string& fid, const fs::path& root) {
    for (const auto& p : planFiles(root)) {
        std::error_code ec;
        if (!fs::is_regular_file(p, ec)) continue;
        auto text = readTextU32(p);
        if (!text) throw PythonError("OSError: cannot read " + pathToUtf8(p));
        bool haveCur = false;
        std::string curId, curName;
        for (const auto& line : splitLines(*text)) {
            std::string id, name, slug;
            if (matchHeading(line, id, name)) {
                haveCur = true;
                curId = id;
                curName = name;
                continue;
            }
            if (matchDep(line, slug) && haveCur && curId == fid) {
                const long long num = std::stoll(fid.substr(3));
                char buf[32];
                std::snprintf(buf, sizeof buf, "%03lld", num);
                Value v;
                v.kind = Value::Kind::Object;
                v.set("id", Value::str(curId));
                v.set("name", Value::str(curName));
                v.set("slug", Value::str(slug));
                v.set("spec_path", Value::str(std::string("specs/") + buf + "-" + slug));
                return v;
            }
        }
    }
    return std::nullopt;
}

// Child output as Python's subprocess text mode gives it (locale decoding, universal newlines), stripped.
std::string childText(const std::string& raw) {
    auto dec = decodeLocale(universalNewlines(raw));
    if (!dec) throw PythonError("UnicodeDecodeError: child output cannot be decoded");
    return u32ToWtf8(pyStrip(*dec));
}

// write_started(spec_dir, fid, existing): the start time in effect
Value writeStarted(const fs::path& specDir, const std::string& fid, const Value* existing) {
    const fs::path path = specDir / "started.json";
    if (auto bytes = readFileBytes(path)) {
        if (auto dec = decodeUtf8Strict(universalNewlines(*bytes))) {
            try {
                Value d = parse(u32ToWtf8(*dec));
                if (d.isObject()) {
                    const Value* cur = d.find("started_utc");
                    if (cur && pyTruthy(*cur)) return *cur;
                }
            } catch (const ParseError&) {
            }
        }
    }
    Value value = (existing && pyTruthy(*existing)) ? *existing : Value::str(nowIso());
    std::error_code ec;
    fs::create_directories(specDir, ec);
    if (ec && !fs::is_directory(specDir)) throw PythonError("OSError: cannot create " + pathToUtf8(specDir));
    Value rec;
    rec.kind = Value::Kind::Object;
    rec.set("id", Value::str(fid));
    rec.set("started_utc", value);
    writeText(path, dumpIndent2(rec) + "\n");
    return value;
}

// A status that means the child never ran its script: the pipe failed (-1) or Windows could not initialise the process
// (STATUS_DLL_INIT_FAILED). Such a step is safe to start again: it has written nothing.
bool startFailure(int rc) {
    return rc == -1 || static_cast<unsigned int>(rc) == 0xC0000142u;
}

// runProgram with start failures retried; `attempts` reports how many starts were made.
ProgramResult runSpecKitStep(const std::string& py, const std::vector<std::string>& args, const fs::path& root,
                             int& attempts) {
    ProgramResult r;
    for (attempts = 1;; ++attempts) {
        r = runProgram(py, args, root);
        if (!startFailure(r.rc) || attempts == 3) return r;
        std::this_thread::sleep_for(std::chrono::seconds(attempts));
    }
}

// Exit 3 with a message when a step's status is not an ordinary exit code; nullopt when it is (0..255).
std::optional<int> abnormalStatus(int rc, const std::string& script, const std::string& py, int attempts) {
    if (rc >= 0 && rc <= 255) return std::nullopt;
    char hex[16];
    std::snprintf(hex, sizeof hex, "0x%08X", static_cast<unsigned int>(rc));
    std::fprintf(stderr,
                 "mg_ledger: the Spec Kit step %s did not run (status %s after %d start%s; interpreter %s); "
                 "nothing was bound, run bind again\n",
                 script.c_str(), hex, attempts, attempts == 1 ? "" : "s", py.c_str());
    return 3;
}

std::string interpreter() {
    const char* v = std::getenv("MG_PYTHON");  // NOLINT(concurrency-mt-unsafe): read once
    return (v && *v) ? std::string(v) : std::string("python");
}

}  // namespace

int runBind(const std::vector<std::string>& args, const std::optional<std::filesystem::path>& rootOpt) {
    if (args.empty()) {
        // exit 1 as the retired Python binder (MG-873), which failed with IndexError here
        std::fprintf(stderr, "mg_ledger: bind needs a feature id\n");
        return 1;
    }
    const std::string fid = args[0];
    auto paths = resolvePaths(rootOpt);
    if (!paths) {
        std::fprintf(stderr, "mg_ledger: no repository root (no .git above the working directory); use --root\n");
        return 2;
    }
    const fs::path root = paths->root;

    // lookup(fid): the ledger record, else the plan entry
    LoadedLedger led = loadLedger(paths->ledger);
    const Value fidV = Value::str(fid);
    std::optional<Value> f;
    for (const auto& x : pyIter(pyItem(led.doc, "features"))) {
        if (pyEq(pyItem(x, "id"), fidV)) {
            f = x;
            break;
        }
    }
    const bool fromPlan = !f;
    if (!f) f = planEntry(fid, root);
    if (!f) {
        auto msg = encodeStdout(wtf8ToU32("unknown feature " + fid + ": not in the ledger or any plan"));
        if (msg) std::fwrite(msg->data(), 1, msg->size(), stderr);
        std::fputs("\n", stderr);
        return 2;
    }
    if (!fromPlan && isArchivedRow(*f)) {  // owner decision 97: a passed, archived feature is never bound again
        std::fputs(("mg_ledger bind: " + fid + " is an archived pass row; a passed feature is never bound again (use a "
                    "new MG id)\n").c_str(), stderr);
        return 2;
    }
    if (fromPlan)
        printLine(fid + " is not in the ledger yet; binding from its plan entry (" + pyStr(pyItem(*f, "spec_path")) +
                  ")");
    const size_t dash = fid.find('-');
    if (dash == std::string::npos) throw PythonError("IndexError: list index out of range");
    const size_t dash2 = fid.find('-', dash + 1);
    const std::string num = fid.substr(dash + 1, dash2 == std::string::npos ? std::string::npos : dash2 - dash - 1);
    const Value& specPath = pyItem(*f, "spec_path");
    const fs::path specDir = root / pathFromUtf8(pyRequireStr(specPath, "spec_path"));
    const std::string py = interpreter();
    std::error_code ec;
    if (!fs::exists(specDir / "spec.md", ec)) {
        const std::string& slug = pyRequireStr(pyItem(*f, "slug"), "slug");
        // The Windows command line cannot protect " or % inside a quoted argument (platform quoteArgument refuses
        // them), so a ledger name such as `Metrics say "unknown" ...` made every start fail. The description only
        // seeds create_new_feature.py's branch-name fallback (--short-name is given), so plain substitutes are enough.
        std::string desc = fid + " ";
        for (char c : pyStr(pyItem(*f, "name"))) {
            if (c == '"') desc += '\'';
            else if (c == '%') desc += " percent";
            else if (c == '\r' || c == '\n') desc += ' ';
            else desc += c;
        }
        int attempts = 0;
        ProgramResult r = runSpecKitStep(py, {"-I", ".specify/scripts/python/create_new_feature.py", "--json",
                                              "--number", num, "--short-name", slug, desc},
                                         root, attempts);
        if (auto bad = abnormalStatus(r.rc, "create_new_feature.py", py, attempts)) return *bad;
        const std::string out = childText(r.out), err = childText(r.err);
        printLine(out.empty() ? err : out);
        if (r.rc) return r.rc;
    }
    Value fj;
    fj.kind = Value::Kind::Object;
    fj.set("feature_directory", specPath);
    writeText(root / ".specify" / "feature.json", dumpIndent2(fj) + "\n");
    for (const char* script : {"setup_plan.py", "setup_tasks.py"}) {
        const fs::path plan = specDir / "plan.md";
        if (std::string_view(script) == "setup_plan.py" && fs::exists(plan, ec)) {
            auto text = readTextU32(plan);
            if (!text) throw PythonError("OSError: cannot read " + pathToUtf8(plan));
            if (text->find(U"[FEATURE]") == std::u32string::npos) continue;
        }
        int attempts = 0;
        ProgramResult r =
            runSpecKitStep(py, {"-I", std::string(".specify/scripts/python/") + script, "--json"}, root, attempts);
        if (auto bad = abnormalStatus(r.rc, script, py, attempts)) return *bad;
        childText(r.out);  // text=True decodes both streams even when unused
        childText(r.err);
        printArgs({script, "exit", std::to_string(r.rc)});
    }
    const Value started = writeStarted(specDir, fid, pyGet(*f, "started_utc"));
    printArgs({"started_utc", pyStr(started)});
    printArgs({"bound", pyStr(specPath)});
    return 0;
}

}  // namespace mgledger
