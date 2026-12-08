// MG-969 (Round 7 HA): mg_cli_mutant, a test-only forwarding stand-in for the mutation runs of the converted CLI
// checks (research R8). A mutation case passes this executable in place of a CLI path to both the old and the new
// check, so both sides see the same planted output defect. It runs the real program named by MG_MUTANT_REAL with the
// same arguments (stdin forwarded when an argument is `-` or MG_MUTANT_STDIN=1), then applies the mutation named by
// MG_MUTANT, only when MG_MUTANT_WHEN is unset or occurs in the space-joined arguments, and MG_MUTANT_UNLESS is unset
// or does not occur in them:
//   exit=<n>             passes the output through and exits with <n> instead of the real status
//   fake=<n>             does not run the real program; prints nothing and exits with <n>
//   drop-line=<regex>    removes every stdout and stderr line that matches <regex> (ECMAScript search)
//   replace=<from>=><to> replaces every <from> by <to> in stdout and stderr, or in the files of MG_MUTANT_FILE
//   json-drop=<key>      removes every `"<key>": <value>` member from stdout, or from the files of MG_MUTANT_FILE
//   truncate=<glob>      cuts every file matching <glob> to half its size (an unreadable written file)
//   append=<text>        appends <text> to every file of MG_MUTANT_FILE (a file changed by a refused command)
//   touch=<path>         creates <path> with one line (something written by a refused command)
// A file glob is `<folder>/<pattern>`: <pattern> (with * and ?) is matched against file names in <folder> and every
// folder below it. With MG_MUTANT unset the stand-in is a transparent proxy (the baseline of every mutation case).
// MG_MUTANT_LOG, when set, receives one line per call (arguments and the mutation applied) for the mutation log.
// Arguments are read as UTF-8 (wide command line on Windows). Never registered as a test; never points at the tree:
// every case gives it paths under the mutation work folder.
#include "subprocess.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <regex>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

namespace {

namespace fs = std::filesystem;

fs::path utf8Path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

std::string envOr(const char* name, const std::string& fallback) {
    const char* v = std::getenv(name);
    return v ? std::string(v) : fallback;
}

bool globMatch(const std::string& pattern, const std::string& name) {
    std::size_t p = 0, n = 0, starP = std::string::npos, starN = 0;
    while (n < name.size()) {
        if (p < pattern.size() && (pattern[p] == '?' || pattern[p] == name[n])) {
            ++p;
            ++n;
        } else if (p < pattern.size() && pattern[p] == '*') {
            starP = p++;
            starN = n;
        } else if (starP != std::string::npos) {
            p = starP + 1;
            n = ++starN;
        } else {
            return false;
        }
    }
    while (p < pattern.size() && pattern[p] == '*') {
        ++p;
    }
    return p == pattern.size();
}

// Files matching `<folder>/<pattern>`, searched recursively below <folder>.
std::vector<fs::path> globFiles(const std::string& glob) {
    std::vector<fs::path> out;
    const std::size_t slash = glob.find_last_of("/\\");
    if (slash == std::string::npos) {
        return out;
    }
    const fs::path folder = utf8Path(glob.substr(0, slash));
    const std::string pattern = glob.substr(slash + 1);
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) {
        return out;
    }
    for (fs::recursive_directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        if (it->is_regular_file(ec)) {
            const std::u8string u = it->path().filename().u8string();
            if (globMatch(pattern, std::string(u.begin(), u.end()))) {
                out.push_back(it->path());
            }
        }
    }
    return out;
}

std::string readAll(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

void writeAll(const fs::path& p, const std::string& bytes) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

std::string dropLines(const std::string& text, const std::regex& re) {
    std::string out;
    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t nl = text.find('\n', start);
        const std::size_t stop = nl == std::string::npos ? text.size() : nl + 1;
        std::string line = text.substr(start, stop - start);
        std::string body = line;
        while (!body.empty() && (body.back() == '\n' || body.back() == '\r')) {
            body.pop_back();
        }
        if (!std::regex_search(body, re)) {
            out += line;
        }
        start = stop;
    }
    return out;
}

std::string replaceAll(std::string text, const std::string& from, const std::string& to) {
    if (from.empty()) {
        return text;
    }
    std::size_t at = 0;
    while ((at = text.find(from, at)) != std::string::npos) {
        text.replace(at, from.size(), to);
        at += to.size();
    }
    return text;
}

std::size_t skipSpace(const std::string& t, std::size_t i) {
    while (i < t.size() && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r' || t[i] == '\n')) {
        ++i;
    }
    return i;
}

// End offset of the JSON value starting at i (strings, nested containers and scalars), or npos.
std::size_t skipValue(const std::string& t, std::size_t i) {
    if (i >= t.size()) {
        return std::string::npos;
    }
    if (t[i] == '"') {
        for (std::size_t k = i + 1; k < t.size(); ++k) {
            if (t[k] == '\\') {
                ++k;
            } else if (t[k] == '"') {
                return k + 1;
            }
        }
        return std::string::npos;
    }
    if (t[i] == '{' || t[i] == '[') {
        int depth = 0;
        bool inString = false;
        for (std::size_t k = i; k < t.size(); ++k) {
            const char c = t[k];
            if (inString) {
                if (c == '\\') {
                    ++k;
                } else if (c == '"') {
                    inString = false;
                }
            } else if (c == '"') {
                inString = true;
            } else if (c == '{' || c == '[') {
                ++depth;
            } else if (c == '}' || c == ']') {
                if (--depth == 0) {
                    return k + 1;
                }
            }
        }
        return std::string::npos;
    }
    std::size_t k = i;
    while (k < t.size() && t[k] != ',' && t[k] != '}' && t[k] != ']' && t[k] != '\n' && t[k] != '\r') {
        ++k;
    }
    return k;
}

// Removes every `"key": value` member (with one neighbouring comma) from JSON text; other bytes are kept.
std::string jsonDrop(std::string t, const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    std::size_t from = 0;
    while (true) {
        const std::size_t at = t.find(needle, from);
        if (at == std::string::npos) {
            return t;
        }
        std::size_t colon = skipSpace(t, at + needle.size());
        if (colon >= t.size() || t[colon] != ':') {
            from = at + needle.size();
            continue;
        }
        const std::size_t end = skipValue(t, skipSpace(t, colon + 1));
        if (end == std::string::npos) {
            return t;
        }
        std::size_t cutStart = at;
        std::size_t cutEnd = end;
        const std::size_t after = skipSpace(t, end);
        if (after < t.size() && t[after] == ',') {
            cutEnd = after + 1;
        } else {
            std::size_t before = at;
            while (before > 0 && (t[before - 1] == ' ' || t[before - 1] == '\t' || t[before - 1] == '\r' ||
                                  t[before - 1] == '\n')) {
                --before;
            }
            if (before > 0 && t[before - 1] == ',') {
                cutStart = before - 1;
            }
        }
        t.erase(cutStart, cutEnd - cutStart);
        from = cutStart;
    }
}

int mutantMain(const std::vector<std::string>& args) {
    const std::string real = envOr("MG_MUTANT_REAL", "");
    std::string mode = envOr("MG_MUTANT", "");
    std::string joined;
    for (const auto& a : args) {
        joined += (joined.empty() ? "" : " ") + a;
    }
    const std::string when = envOr("MG_MUTANT_WHEN", "");
    const std::string unless = envOr("MG_MUTANT_UNLESS", "");
    if ((!when.empty() && joined.find(when) == std::string::npos) ||
        (!unless.empty() && joined.find(unless) != std::string::npos)) {
        mode.clear();
    }
    const std::string logPath = envOr("MG_MUTANT_LOG", "");
    if (!logPath.empty()) {
        std::ofstream log(utf8Path(logPath), std::ios::binary | std::ios::app);
        log << "cli_mutant: [" << (mode.empty() ? "proxy" : mode) << "] " << joined << "\n";
    }
    if (mode.rfind("fake=", 0) == 0) {
        return std::atoi(mode.c_str() + 5);
    }
    if (real.empty()) {
        std::fprintf(stderr, "cli_mutant: MG_MUTANT_REAL is not set\n");
        return 125;
    }
    std::string input;
    bool readsStdin = envOr("MG_MUTANT_STDIN", "") == "1";
    for (const auto& a : args) {
        readsStdin = readsStdin || a == "-";
    }
    if (readsStdin) {
#ifdef _WIN32
        (void)_setmode(_fileno(stdin), _O_BINARY);
#endif
        input.assign(std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>());
    }
    mgh::RunSpec spec;
    spec.program = real;
    spec.args = args;
    spec.stdinText = input;
    spec.timeoutSeconds = 600;
    const auto r = mgh::run(spec);
    if (r.startFailed) {
        std::fprintf(stderr, "cli_mutant: the real program did not start\n");
        return 125;
    }
    std::string out = r.out;
    std::string err = r.err;
    int code = r.exitCode;
    const std::string fileGlob = envOr("MG_MUTANT_FILE", "");
    if (mode.rfind("exit=", 0) == 0) {
        code = std::atoi(mode.c_str() + 5);
    } else if (mode.rfind("drop-line=", 0) == 0) {
        const std::regex re(mode.substr(10));
        out = dropLines(out, re);
        err = dropLines(err, re);
    } else if (mode.rfind("replace=", 0) == 0) {
        const std::string spec2 = mode.substr(8);
        const std::size_t arrow = spec2.find("=>");
        const std::string from = arrow == std::string::npos ? spec2 : spec2.substr(0, arrow);
        const std::string to = arrow == std::string::npos ? std::string() : spec2.substr(arrow + 2);
        if (fileGlob.empty()) {
            out = replaceAll(out, from, to);
            err = replaceAll(err, from, to);
        } else {
            for (const auto& f : globFiles(fileGlob)) {
                writeAll(f, replaceAll(readAll(f), from, to));
            }
        }
    } else if (mode.rfind("json-drop=", 0) == 0) {
        const std::string key = mode.substr(10);
        if (fileGlob.empty()) {
            out = jsonDrop(out, key);
        } else {
            for (const auto& f : globFiles(fileGlob)) {
                writeAll(f, jsonDrop(readAll(f), key));
            }
        }
    } else if (mode.rfind("truncate=", 0) == 0) {
        for (const auto& f : globFiles(mode.substr(9))) {
            const std::string bytes = readAll(f);
            writeAll(f, bytes.substr(0, bytes.size() / 2));
        }
    } else if (mode.rfind("append=", 0) == 0) {
        for (const auto& f : globFiles(fileGlob)) {
            std::ofstream a(f, std::ios::binary | std::ios::app);
            a << mode.substr(7);
        }
    } else if (mode.rfind("touch=", 0) == 0) {
        std::ofstream t(utf8Path(mode.substr(6)), std::ios::binary | std::ios::app);
        t << "cli_mutant\n";
    }
    std::fwrite(out.data(), 1, out.size(), stdout);
    std::fwrite(err.data(), 1, err.size(), stderr);
    std::fflush(stdout);
    std::fflush(stderr);
    return code;
}

}  // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    (void)_setmode(_fileno(stdout), _O_BINARY);
    (void)_setmode(_fileno(stderr), _O_BINARY);
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) {
        const int n = WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, nullptr, 0, nullptr, nullptr);
        std::string s(n > 0 ? static_cast<std::size_t>(n - 1) : 0, '\0');
        if (n > 1) {
            WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, s.data(), n, nullptr, nullptr);
        }
        args.push_back(s);
    }
    return mutantMain(args);
}
#else
int main(int argc, char** argv) { return mutantMain(std::vector<std::string>(argv + 1, argv + argc)); }
#endif
