// tooling-portable (CTest governance.r6_tooling_portable / governance.r6_tooling_portable_selftest; MG-868).
// Holds the owner's portable-tooling rule (docs/lab/process/scripts-consolidation-plan.md): the tooling is standard
// C++20 plus CMake and CTest, without Windows-only headers, COM, .NET, Win32 calls, cmd or PowerShell.
//
// Guarded files (repository-relative, from the git file list or a walk):
//   tools/**, tests/oracles/**   C++ sources and headers, CMake files, Windows shell script files
//   cmake/*.cmake                 top level only (cmake/owner/ is out of scope, see kExclusions)
//   tests/**                      every CMake file (CTest registrations and the cmake -P drivers)
//   tests/repo_check/drivers/**   C++ helper programs of the drivers, Windows shell script files
// Rules: win-header, import-directive, msvc-pragma-lib, win32-call, shell-launch (C++); shell-command, win-cmake,
// win-import-lib (CMake); shell-script-file (any guarded file). Comments are never scanned; C++ string and character
// literals are data (checks carry the patterns they detect), a real call from C++ needs a launching function, which
// is the shell-launch rule. `_WIN32` conditionals that only pick portable behaviour match no rule.
// Output: ALLOWED lines (with the entry reason) and RESOLVED lines, then "tooling portable: OK (...)" (exit 0); one "DEFECT <file>:<line> [<rule>] <text>"
// line per hit outside the allowlist and per stale permanent entry (exit 1); exit 2 when a guarded file cannot be read.
#include <algorithm>
#include <cctype>
#include <functional>
#include <iostream>
#include <map>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

enum class Kind { Permanent, Temporary };

struct AllowEntry {
    std::string file;               // a whole file, never a directory
    std::set<std::string> rules;    // the only rules allowed for the file
    Kind kind = Kind::Permanent;
    std::string successor;          // temporary entries: the feature that removes the hits
    std::string reason;
};

// Lead decisions (MG-868, reversible). Keep this list as small as the tree needs: a permanent entry whose file is gone
// or no longer hits one of its rules is a defect. A temporary entry (Kind::Temporary plus the successor feature) is for
// a file another feature is about to replace; it never fails once resolved and is then removed. (The four MG-860
// entries for the PowerShell MusicXML XSD drivers were removed once MG-860 merged.)
const std::vector<AllowEntry>& realAllowlist() {
    static const std::vector<AllowEntry> list = {
        {"tools/repo_check/checks/offline_probe_os_windows.cpp", {"win-header", "win32-call"}, Kind::Permanent, "",
         "MG-857/MG-988: the offline observer reads the OS network-connection and process tables and starts the observed "
         "program with its handles, which portable C++ cannot do; the Win32 calls are confined to this Windows layer "
         "(CMake builds offline_probe_os_posix.cpp elsewhere)"},
        {"tools/repo_check/checks/offline_probe_os_posix.cpp", {"shell-launch"}, Kind::Permanent, "",
         "MG-988: the POSIX layer of the offline observer starts the observed program with fork/execve and its own pipes "
         "(the counterpart of the Windows layer's process start); confined to this file, built only off Windows"},
        {"tools/repo_check/CMakeLists.txt", {"win-import-lib"}, Kind::Permanent, "",
         "links iphlpapi and ws2_32 (inside if(WIN32)) for offline_probe_os_windows.cpp only"},
        {"cmake/msvc_env.cmake", {"shell-command"}, Kind::Permanent, "",
         "local Ninja builds: loads the MSVC x64 developer environment from vcvars64.bat, which only cmd can run; "
         "Windows-only by nature (the product is native Windows MSVC)"},
        {"tests/evidence/folder_link.cmake", {"shell-command"}, Kind::Permanent, "",
         "the one folder link of the evidence tests (MG-1506 link cases, the run-preflight sealed-path case, MG-1324): a "
         "Windows folder junction (cmd /c mklink /J) needs no special right; CMake's file(CREATE_LINK SYMBOLIC) needs "
         "Developer Mode or elevation there. Inside if(CMAKE_HOST_WIN32); other platforms use file(CREATE_LINK)"},
        {"tests/evidence/record_scan/not_clean.cmake", {"shell-command"}, Kind::Permanent, "",
         "MG-1324 record-scan case that only Windows has: a file that another program holds without sharing (a PowerShell "
         "script, because CMake cannot hold a file open). Inside if(WIN32)"},
        {"tests/repo_check/song_backup/unindexed_songs.cmake", {"shell-command"}, Kind::Permanent, "",
         "MG-4730 case git-list: a stand-in for mg_repo_check that keeps a copy of the list it is given. The cleanup starts "
         "the check as one program without arguments of its own, and the only such file that a CMake script can write on "
         "Windows is a one-line .cmd that starts cmake -P. Inside if(CMAKE_HOST_WIN32); other hosts write a /bin/sh file"},
        {"tests/cli/review_scripts.cmake", {"shell-command"}, Kind::Permanent, "",
         "MG-3678 case sound_parity: a stand-in for midigenesis_ws that gives the program's own answer with one field changed. The "
         "review script starts it as one program, and the only such file that a CMake script can write on Windows is a one-line "
         ".cmd. The cli.review_scripts tests are registered on Windows only (tests/windows_only.cmake)"},
        {"tests/cli/kill_at_write.cmake", {"shell-command"}, Kind::Temporary, "MG-4849",
         "fix/mac-tests-0a: the kill-at-write launcher on Windows is a PowerShell script (launch.ps1) that ends the program "
         "at once when the watcher asks; other hosts use the /bin/sh launcher. Temporary until MG-4849 replaces it with a "
         "launcher without PowerShell"},
    };
    return list;
}

// Scope boundaries, never scanned (documented, not allowlist entries).
struct Exclusion {
    const char* path;
    const char* reason;
};
const Exclusion kExclusions[] = {
    {"cmake/owner/", "owner-only scripts with their own portability check (governance.owner_scripts, MG-865)"},
    {"docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1", "the one PowerShell exception: Hyper-V has no portable interface (MG-865)"},
};

// ---------------------------------------------------------------------------------------------------------------
// classification

enum class Lang { None, Cpp, CMake, Script };

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
bool endsWith(std::string_view s, std::string_view p) { return s.size() >= p.size() && s.substr(s.size() - p.size()) == p; }

std::string baseName(std::string_view rel) {
    const auto p = rel.find_last_of("/\\");
    return std::string(p == std::string_view::npos ? rel : rel.substr(p + 1));
}

Lang fileLang(const std::string& rel) {
    const std::string lower = asciiLower(rel);
    const std::string base = baseName(lower);
    if (base == "cmakelists.txt" || endsWith(base, ".cmake") || endsWith(base, ".cmake.in")) return Lang::CMake;
    for (const char* e : {".cpp", ".cc", ".cxx", ".h", ".hpp", ".hh", ".ipp", ".inl"})
        if (endsWith(base, e)) return Lang::Cpp;
    for (const char* e : {".ps1", ".psm1", ".psd1", ".bat", ".cmd", ".vbs"})
        if (endsWith(base, e)) return Lang::Script;
    return Lang::None;
}

// The language a guarded file is scanned as, or None when it is outside the guarded area.
Lang guardedLang(const std::string& rel) {
    for (const auto& x : kExclusions)
        if (startsWith(rel, x.path)) return Lang::None;
    const Lang lang = fileLang(rel);
    if (lang == Lang::None) return lang;
    if (startsWith(rel, "tools/") || startsWith(rel, "tests/oracles/") || startsWith(rel, "tests/repo_check/drivers/"))
        return lang;
    if (startsWith(rel, "cmake/") && rel.find('/', 6) == std::string::npos && lang == Lang::CMake) return lang;
    if (startsWith(rel, "tests/") && lang == Lang::CMake) return lang;
    return Lang::None;
}

// ---------------------------------------------------------------------------------------------------------------
// hits

struct Hit {
    std::string file;
    int line = 0;
    std::string rule;
    std::string text;
};

class Lines {
public:
    explicit Lines(std::string_view text) {
        starts_.push_back(0);
        for (std::size_t i = 0; i < text.size(); ++i)
            if (text[i] == '\n') starts_.push_back(i + 1);
    }
    int at(std::size_t pos) const {
        return static_cast<int>(std::upper_bound(starts_.begin(), starts_.end(), pos) - starts_.begin());
    }

private:
    std::vector<std::size_t> starts_;
};

bool identStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; }
bool identChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

// ---- C++ ----

struct Directive {
    std::size_t pos = 0;
    std::string text;  // without comments, continuations joined
};

struct CppView {
    std::string code;  // same length as the input: comments and literal contents blanked, newlines kept
    std::vector<Directive> directives;
};

void blank(std::string& s, std::size_t from, std::size_t to) {
    for (std::size_t i = from; i < to && i < s.size(); ++i)
        if (s[i] != '\n') s[i] = ' ';
}

CppView lexCpp(const std::string& in) {
    CppView v;
    v.code = in;
    std::string& c = v.code;
    const std::size_t n = in.size();
    bool lineStart = true;
    std::size_t i = 0;
    while (i < n) {
        const char ch = in[i];
        if (ch == '\n') {
            lineStart = true;
            ++i;
            continue;
        }
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\f' || ch == '\v') {
            ++i;
            continue;
        }
        if (lineStart && ch == '#') {  // preprocessor directive up to an unescaped newline
            Directive d;
            d.pos = i;
            std::size_t j = i;
            while (j < n) {
                if (in[j] == '\\' && j + 1 < n && (in[j + 1] == '\n' || (in[j + 1] == '\r' && j + 2 < n && in[j + 2] == '\n'))) {
                    j += in[j + 1] == '\n' ? 2 : 3;
                    d.text += ' ';
                    continue;
                }
                if (in[j] == '\n') break;
                if (in[j] == '/' && j + 1 < n && in[j + 1] == '/') {
                    while (j < n && in[j] != '\n') ++j;
                    break;
                }
                if (in[j] == '/' && j + 1 < n && in[j + 1] == '*') {
                    const auto e = in.find("*/", j + 2);
                    j = e == std::string::npos ? n : e + 2;
                    d.text += ' ';
                    continue;
                }
                d.text += in[j++];
            }
            blank(c, i, j);
            v.directives.push_back(std::move(d));
            i = j;
            continue;
        }
        lineStart = false;
        if (ch == '/' && i + 1 < n && in[i + 1] == '/') {
            const auto e = in.find('\n', i);
            const std::size_t end = e == std::string::npos ? n : e;
            blank(c, i, end);
            i = end;
            continue;
        }
        if (ch == '/' && i + 1 < n && in[i + 1] == '*') {
            const auto e = in.find("*/", i + 2);
            const std::size_t end = e == std::string::npos ? n : e + 2;
            blank(c, i, end);
            i = end;
            continue;
        }
        if (ch == '"') {
            // raw string: the identifier right before the quote is R, LR, uR, UR or u8R
            std::size_t s = i;
            while (s > 0 && identChar(in[s - 1])) --s;
            const std::string prefix = in.substr(s, i - s);
            if (prefix == "R" || prefix == "LR" || prefix == "uR" || prefix == "UR" || prefix == "u8R") {
                const auto open = in.find('(', i + 1);
                if (open != std::string::npos && open - i - 1 <= 16) {
                    const std::string close = ")" + in.substr(i + 1, open - i - 1) + "\"";
                    const auto e = in.find(close, open + 1);
                    const std::size_t end = e == std::string::npos ? n : e + close.size();
                    blank(c, i + 1, end - 1);
                    i = end;
                    continue;
                }
            }
            std::size_t j = i + 1;
            while (j < n && in[j] != '"' && in[j] != '\n') j += in[j] == '\\' ? 2 : 1;
            blank(c, i + 1, std::min(j, n));
            i = j < n && in[j] == '"' ? j + 1 : j;
            continue;
        }
        if (ch == '\'') {
            // digit separator when the token before it is a number (1'000), else a character literal
            std::size_t s = i;
            while (s > 0 && (identChar(in[s - 1]) || in[s - 1] == '.')) --s;
            if (s < i && std::isdigit(static_cast<unsigned char>(in[s]))) {
                ++i;
                continue;
            }
            std::size_t j = i + 1;
            while (j < n && in[j] != '\'' && in[j] != '\n') j += in[j] == '\\' ? 2 : 1;
            blank(c, i + 1, std::min(j, n));
            i = j < n && in[j] == '\'' ? j + 1 : j;
            continue;
        }
        ++i;
    }
    return v;
}

const std::set<std::string>& winHeaders() {
    static const std::set<std::string> s = {
        "windows.h",   "winsock.h",   "winsock2.h",  "ws2tcpip.h",  "iphlpapi.h", "tlhelp32.h", "psapi.h",
        "shellapi.h",  "shlobj.h",    "shlwapi.h",   "objbase.h",   "combaseapi.h", "comdef.h", "comutil.h",
        "comip.h",     "oleauto.h",   "ole2.h",      "wincrypt.h",  "winreg.h",   "winbase.h",  "winuser.h",
        "wtypes.h",    "processthreadsapi.h", "synchapi.h", "winternl.h", "atlbase.h", "atlcomcli.h", "wrl.h",
        "wbemidl.h",   "winhttp.h",   "wininet.h",   "dbghelp.h",   "userenv.h",  "windef.h",   "winnt.h"};
    return s;
}

const std::set<std::string>& win32Calls() {
    static const std::set<std::string> s = {
        "CreateProcess", "CreateProcessA", "CreateProcessW", "ShellExecute", "ShellExecuteA", "ShellExecuteW",
        "ShellExecuteEx", "ShellExecuteExA", "ShellExecuteExW", "WinExec", "CoInitialize", "CoInitializeEx",
        "CoCreateInstance", "CoUninitialize", "LoadLibrary", "LoadLibraryA", "LoadLibraryW", "LoadLibraryExA",
        "LoadLibraryExW", "GetProcAddress", "FreeLibrary", "RegOpenKeyEx", "RegOpenKeyExA", "RegOpenKeyExW",
        "RegQueryValueEx", "RegQueryValueExA", "RegQueryValueExW", "RegGetValueA", "RegGetValueW",
        "CreateToolhelp32Snapshot", "Process32First", "Process32FirstW", "Process32Next", "Process32NextW",
        "GetExtendedTcpTable", "GetExtendedUdpTable", "WSAStartup", "WaitForSingleObject", "CreatePipe",
        "CreateFileA", "CreateFileW", "CloseHandle", "GetModuleFileNameA", "GetModuleFileNameW", "OpenProcess",
        "TerminateProcess", "MultiByteToWideChar", "WideCharToMultiByte", "SetConsoleOutputCP", "GetStdHandle",
        "SetConsoleMode", "GetEnvironmentVariableA", "GetEnvironmentVariableW", "SHGetKnownFolderPath",
        "SHGetFolderPathA", "SHGetFolderPathW"};
    return s;
}

bool shellLaunchName(const std::string& id) {
    static const std::set<std::string> exact = {"system", "_wsystem", "popen", "_popen", "_wpopen", "fork",
                                                "execv", "execve", "execvp", "execvpe", "execl", "execle", "execlp",
                                                "posix_spawn", "posix_spawnp"};
    if (exact.count(id)) return true;
    for (const char* p : {"_spawn", "_wspawn", "_exec", "_wexec"})
        if (startsWith(id, p) && id.size() > std::string_view(p).size()) return true;
    return false;
}

void scanCpp(const std::string& rel, const std::string& text, std::vector<Hit>& hits) {
    const CppView v = lexCpp(text);
    const Lines lines(text);
    for (const auto& d : v.directives) {
        std::size_t k = 1;
        while (k < d.text.size() && (d.text[k] == ' ' || d.text[k] == '\t')) ++k;
        std::size_t e = k;
        while (e < d.text.size() && identChar(d.text[e])) ++e;
        const std::string name = d.text.substr(k, e - k);
        const std::string rest = d.text.substr(e);
        const int line = lines.at(d.pos);
        if (name == "include") {
            const auto a = rest.find_first_of("<\"");
            if (a == std::string::npos) continue;
            const auto b = rest.find_first_of(rest[a] == '<' ? ">" : "\"", a + 1);
            const std::string header = asciiLower(baseName(rest.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1)));
            if (winHeaders().count(header)) hits.push_back({rel, line, "win-header", header});
        } else if (name == "import" || name == "using") {
            hits.push_back({rel, line, "import-directive", "#" + name});
        } else if (name == "pragma") {
            std::string compact;
            for (char ch : rest)
                if (ch != ' ' && ch != '\t') compact += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            if (startsWith(compact, "comment(lib")) hits.push_back({rel, line, "msvc-pragma-lib", "#pragma comment(lib"});
        }
    }
    const std::string& c = v.code;
    for (std::size_t i = 0; i < c.size();) {
        if (!identStart(c[i]) || (i > 0 && identChar(c[i - 1]))) {
            ++i;
            continue;
        }
        std::size_t e = i;
        while (e < c.size() && identChar(c[e])) ++e;
        const std::string id = c.substr(i, e - i);
        std::size_t after = e;
        while (after < c.size() && (c[after] == ' ' || c[after] == '\t' || c[after] == '\r' || c[after] == '\n')) ++after;
        const bool call = after < c.size() && c[after] == '(';
        std::size_t before = i;
        while (before > 0 && (c[before - 1] == ' ' || c[before - 1] == '\t')) --before;
        const bool member = before > 0 && (c[before - 1] == '.' || (c[before - 1] == '>' && before > 1 && c[before - 2] == '-'));
        if (id == "gcnew") {
            hits.push_back({rel, lines.at(i), "win32-call", id});
        } else if (call && !member) {
            if (win32Calls().count(id)) hits.push_back({rel, lines.at(i), "win32-call", id});
            else if (shellLaunchName(id)) hits.push_back({rel, lines.at(i), "shell-launch", id});
        }
        i = e;
    }
}

// ---- CMake ----

struct CArg {
    std::size_t pos = 0;
    std::string text;
    bool unquoted = true;
};
struct CCommand {
    std::string name;  // lower case
    std::size_t pos = 0;
    std::vector<CArg> args;
};

// Length of a bracket opener "[=*[" at i (0 when none); level receives the number of '='.
std::size_t bracketOpen(const std::string& s, std::size_t i, std::size_t& level) {
    if (i >= s.size() || s[i] != '[') return 0;
    std::size_t j = i + 1;
    while (j < s.size() && s[j] == '=') ++j;
    if (j < s.size() && s[j] == '[') {
        level = j - i - 1;
        return j - i + 1;
    }
    return 0;
}

std::size_t bracketEnd(const std::string& s, std::size_t from, std::size_t level) {
    const std::string close = "]" + std::string(level, '=') + "]";
    const auto e = s.find(close, from);
    return e == std::string::npos ? s.size() : e + close.size();
}

// Skips a comment at i; returns the position after it (i when there is none).
std::size_t skipComment(const std::string& s, std::size_t i) {
    if (i >= s.size() || s[i] != '#') return i;
    std::size_t level = 0;
    if (const std::size_t open = bracketOpen(s, i + 1, level)) return bracketEnd(s, i + 1 + open, level);
    const auto e = s.find('\n', i);
    return e == std::string::npos ? s.size() : e;
}

std::vector<CCommand> lexCMake(const std::string& s) {
    std::vector<CCommand> out;
    const std::size_t n = s.size();
    std::size_t i = 0;
    while (i < n) {
        if (s[i] == '#') {
            i = skipComment(s, i);
            continue;
        }
        if (!identStart(s[i]) || (i > 0 && identChar(s[i - 1]))) {
            ++i;
            continue;
        }
        std::size_t e = i;
        while (e < n && identChar(s[e])) ++e;
        std::size_t p = e;
        while (p < n && (s[p] == ' ' || s[p] == '\t')) ++p;
        if (p >= n || s[p] != '(') {
            i = e;
            continue;
        }
        CCommand cmd;
        cmd.name = asciiLower(s.substr(i, e - i));
        cmd.pos = i;
        std::size_t j = p + 1;
        int depth = 1;
        while (j < n && depth > 0) {
            const char ch = s[j];
            if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
                ++j;
            } else if (ch == '#') {
                j = skipComment(s, j);
            } else if (ch == '(') {
                ++depth;
                ++j;
            } else if (ch == ')') {
                --depth;
                ++j;
            } else if (ch == '"') {
                CArg a;
                a.pos = j;
                a.unquoted = false;
                std::size_t k = j + 1;
                while (k < n && s[k] != '"') {
                    if (s[k] == '\\' && k + 1 < n) {
                        a.text += s[k + 1];
                        k += 2;
                    } else {
                        a.text += s[k++];
                    }
                }
                cmd.args.push_back(std::move(a));
                j = k + 1;
            } else {
                std::size_t level = 0;
                if (const std::size_t open = bracketOpen(s, j, level)) {
                    CArg a;
                    a.pos = j;
                    a.unquoted = false;
                    const std::string close = "]" + std::string(level, '=') + "]";
                    const auto e2 = s.find(close, j + open);
                    a.text = s.substr(j + open, (e2 == std::string::npos ? n : e2) - (j + open));
                    cmd.args.push_back(std::move(a));
                    j = e2 == std::string::npos ? n : e2 + close.size();
                    continue;
                }
                CArg a;
                a.pos = j;
                std::size_t k = j;
                while (k < n && s[k] != ' ' && s[k] != '\t' && s[k] != '\r' && s[k] != '\n' && s[k] != '(' && s[k] != ')' &&
                       s[k] != '#') {
                    if (s[k] == '\\' && k + 1 < n) {
                        a.text += s[k + 1];
                        k += 2;
                    } else if (s[k] == '"') {  // quoted part inside an unquoted argument (legacy syntax)
                        ++k;
                        while (k < n && s[k] != '"') a.text += s[k++];
                        if (k < n) ++k;
                    } else {
                        a.text += s[k++];
                    }
                }
                cmd.args.push_back(std::move(a));
                j = k;
            }
        }
        out.push_back(std::move(cmd));
        i = j;
    }
    return out;
}

std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> w;
    std::string cur;
    for (char ch : s) {
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
            if (!cur.empty()) w.push_back(cur);
            cur.clear();
        } else {
            cur += ch;
        }
    }
    if (!cur.empty()) w.push_back(cur);
    return w;
}

// A Windows shell or Windows-only program named by a command word (path prefix allowed), or a script run as one.
std::string shellProgram(const std::string& word, bool scripts) {
    std::string b = asciiLower(baseName(word));
    for (const char* e : {".ps1", ".bat", ".cmd", ".vbs"})
        if (scripts && endsWith(b, e) && b.size() > std::string_view(e).size()) return b;
    if (b == "cmd.exe") return b;
    if (endsWith(b, ".exe")) b.resize(b.size() - 4);
    for (const char* p : {"powershell", "pwsh", "wmic", "taskkill", "tasklist"})
        if (b == p) return b;
    return {};
}

bool isCmdWord(const std::string& w) {
    const std::string b = asciiLower(baseName(w));
    return b == "cmd" || b == "cmd.exe";
}
bool isSlashC(const std::string& w) {
    const std::string l = asciiLower(w);
    return l == "/c" || l == "/k";
}

const std::set<std::string>& winLibs() {
    static const std::set<std::string> s = {"kernel32", "user32",  "advapi32", "shell32",  "ole32",   "oleaut32", "uuid",
                                            "ws2_32",   "iphlpapi", "wininet", "winhttp",  "wbemuuid", "comsuppw", "psapi",
                                            "shlwapi",  "userenv", "dbghelp",  "crypt32",  "bcrypt",  "ntdll"};
    return s;
}

// Build files of the tooling itself (its programs and drivers). The CMake files of the product test programs under
// tests/ are CTest drivers for the shell rules, but which system libraries a product test program links is product
// build (native Windows by the constitution), not tooling.
bool toolingBuild(const std::string& rel) {
    return startsWith(rel, "tools/") || startsWith(rel, "tests/oracles/") || startsWith(rel, "tests/repo_check/") ||
           startsWith(rel, "cmake/");
}

// Commands that only read, write, test or print a path: a script file named there is data, not a command.
bool pathDataCommand(const std::string& name) {
    static const std::set<std::string> s = {"file",    "if",         "elseif", "while", "string", "list",
                                            "message", "cmake_path", "get_filename_component", "configure_file",
                                            "install"};
    return s.count(name) > 0;
}

void scanCMake(const std::string& rel, const std::string& text, std::vector<Hit>& hits) {
    const Lines lines(text);
    const bool tooling = toolingBuild(rel);
    for (const auto& cmd : lexCMake(text)) {
        if (cmd.name == "include_external_msproject")
            hits.push_back({rel, lines.at(cmd.pos), "win-cmake", "include_external_msproject"});
        const bool link = tooling && (cmd.name == "target_link_libraries" || cmd.name == "link_libraries");
        const bool pathData = pathDataCommand(cmd.name);
        for (std::size_t k = 0; k < cmd.args.size(); ++k) {
            const CArg& a = cmd.args[k];
            const int line = lines.at(a.pos);
            const auto w = words(a.text);
            if (!w.empty()) {
                // a script file counts as a command only as a one-word argument (a sentence naming env.cmd is a message)
                const std::string prog = shellProgram(w.front(), !pathData && w.size() == 1);
                if (!prog.empty()) hits.push_back({rel, line, "shell-command", prog});
                else if (isCmdWord(w.front()) &&
                         ((w.size() > 1 && isSlashC(w[1])) ||
                          (w.size() == 1 && k + 1 < cmd.args.size() && isSlashC(cmd.args[k + 1].text))))
                    hits.push_back({rel, line, "shell-command", "cmd /c"});
            }
            if (a.text.find("WINDOWS_REGISTRY") != std::string::npos)
                hits.push_back({rel, line, "win-cmake", "WINDOWS_REGISTRY"});
            else if (a.text.find("[HKEY_") != std::string::npos)
                hits.push_back({rel, line, "win-cmake", "[HKEY_"});
            if (link && a.unquoted) {
                std::string l = asciiLower(a.text);
                if (endsWith(l, ".lib")) l.resize(l.size() - 4);
                if (winLibs().count(l)) hits.push_back({rel, line, "win-import-lib", l});
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------------------------
// scan and verdict

using Reader = std::function<std::optional<std::string>(const std::string& rel)>;

struct Scan {
    int exit = kExitOk;
    std::vector<std::string> lines;
    std::size_t files = 0;
    std::size_t allowed = 0;
};

Scan scanTree(const std::vector<std::string>& files, const Reader& read, const std::vector<AllowEntry>& allow) {
    Scan r;
    std::vector<Hit> hits;
    for (const auto& rel : files) {
        const Lang lang = guardedLang(rel);
        if (lang == Lang::None) continue;
        ++r.files;
        if (lang == Lang::Script) {
            hits.push_back({rel, 1, "shell-script-file", baseName(rel)});
            continue;
        }
        const auto text = read(rel);
        if (!text) {
            r.lines.push_back("tooling-portable: cannot read " + rel);
            r.exit = kExitError;
            return r;
        }
        if (lang == Lang::Cpp) scanCpp(rel, *text, hits);
        else scanCMake(rel, *text, hits);
    }
    std::vector<bool> used(allow.size(), false);
    std::vector<std::string> defects, allowedLines;
    for (const auto& h : hits) {
        bool ok = false;
        for (std::size_t k = 0; k < allow.size(); ++k) {
            if (allow[k].file == h.file && allow[k].rules.count(h.rule)) {
                used[k] = true;
                ok = true;
                allowedLines.push_back("ALLOWED " + h.file + ":" + std::to_string(h.line) + " [" + h.rule + "] " + h.text + " (" +
                                       allow[k].reason + ")");
                break;
            }
        }
        if (!ok) defects.push_back("DEFECT " + h.file + ":" + std::to_string(h.line) + " [" + h.rule + "] " + h.text);
    }
    std::vector<std::string> resolved;
    for (std::size_t k = 0; k < allow.size(); ++k) {
        if (used[k]) continue;
        std::string rules;
        for (const auto& x : allow[k].rules) rules += (rules.empty() ? "" : ",") + x;
        if (allow[k].kind == Kind::Permanent)
            defects.push_back("DEFECT " + allow[k].file + ":1 stale allowlist entry (" + rules + ")");
        else
            resolved.push_back("RESOLVED " + allow[k].file + " (temporary, " + allow[k].successor + ")");
    }
    r.allowed = allowedLines.size();
    if (!defects.empty()) {
        r.lines = defects;
        r.exit = kExitDefects;
        return r;
    }
    r.lines = allowedLines;
    r.lines.insert(r.lines.end(), resolved.begin(), resolved.end());
    r.lines.push_back("tooling portable: OK (" + std::to_string(r.files) + " files, " + std::to_string(r.allowed) +
                      " allowlisted hits)");
    return r;
}

int run(const Context& ctx) {
    const auto files = listFiles(ctx.root, ctx.files);
    const Reader read = [&](const std::string& rel) { return readText(ctx.root / pathFromUtf8(rel)); };
    const Scan s = scanTree(files, read, realAllowlist());
    for (const auto& l : s.lines) std::cout << l << "\n";
    return s.exit;
}

// ---------------------------------------------------------------------------------------------------------------
// planted cases

using Tree = std::map<std::string, std::string>;

Scan plantScan(const Tree& tree, const std::vector<AllowEntry>& allow = {}) {
    std::vector<std::string> files;
    for (const auto& [k, v] : tree) files.push_back(k);
    const Reader read = [&](const std::string& rel) -> std::optional<std::string> {
        const auto it = tree.find(rel);
        if (it == tree.end() || it->second == "\x01unreadable") return std::nullopt;
        return it->second;
    };
    return scanTree(files, read, allow);
}

bool hasLine(const Scan& s, std::string_view needle) {
    return std::any_of(s.lines.begin(), s.lines.end(), [&](const std::string& l) { return l.find(needle) != std::string::npos; });
}

std::size_t defectCount(const Scan& s) {
    return static_cast<std::size_t>(
        std::count_if(s.lines.begin(), s.lines.end(), [](const std::string& l) { return startsWith(l, "DEFECT "); }));
}

void selfTest(Cases& c, const Context&) {
    struct HitCase {
        const char* name;
        const char* file;
        const char* text;
        const char* needle;  // expected DEFECT text
    };
    const HitCase hitCases[] = {
        // User story 1: C++
        {"win-header-tools", "tools/x/planted.cpp", "#include <string>\n#include <windows.h>\nint f();\n",
         "DEFECT tools/x/planted.cpp:2 [win-header] windows.h"},
        {"win-header-quoted-oracles", "tests/oracles/x/planted.h", "#pragma once\n#  include \"ObjBase.h\"\n",
         "DEFECT tests/oracles/x/planted.h:2 [win-header] objbase.h"},
        {"win-header-comdef", "tools/x/c.cpp", "#include <comdef.h>\n", "DEFECT tools/x/c.cpp:1 [win-header] comdef.h"},
        {"win32-call-createprocess", "tools/x/p.cpp", "void f() {\n  BOOL ok = CreateProcessW(nullptr, cmd, 0);\n}\n",
         "DEFECT tools/x/p.cpp:2 [win32-call] CreateProcessW"},
        {"win32-call-cocreate", "tools/x/com.cpp", "void f() { CoCreateInstance (a, b); }\n",
         "DEFECT tools/x/com.cpp:1 [win32-call] CoCreateInstance"},
        {"win32-call-gcnew", "tools/x/net.cpp", "auto x = gcnew Foo();\n", "DEFECT tools/x/net.cpp:1 [win32-call] gcnew"},
        {"shell-launch-system", "tools/x/s.cpp", "int f() { return std::system(\"cmd /c dir\"); }\n",
         "DEFECT tools/x/s.cpp:1 [shell-launch] system"},
        {"shell-launch-popen", "tools/x/q.cpp", "FILE* p = popen(cmd.c_str(), \"r\");\n",
         "DEFECT tools/x/q.cpp:1 [shell-launch] popen"},
        {"shell-launch-wpopen-oracles", "tests/oracles/y/w.cpp", "auto* p = _wpopen(L\"x\", L\"rb\");\n",
         "DEFECT tests/oracles/y/w.cpp:1 [shell-launch] _wpopen"},
        {"shell-launch-spawn-driver", "tests/repo_check/drivers/d.cpp", "int r = _spawnl(0, a, b, nullptr);\n",
         "DEFECT tests/repo_check/drivers/d.cpp:1 [shell-launch] _spawnl"},
        {"import-directive", "tools/x/i.cpp", "#import \"msxml6.dll\"\n", "DEFECT tools/x/i.cpp:1 [import-directive] #import"},
        {"using-directive", "tools/x/u.cpp", "#using <System.dll>\n", "DEFECT tools/x/u.cpp:1 [import-directive] #using"},
        {"msvc-pragma-lib", "tools/x/l.cpp", "#pragma comment( lib, \"ole32.lib\" )\n",
         "DEFECT tools/x/l.cpp:1 [msvc-pragma-lib] #pragma comment(lib"},
        // User story 2: CMake and script files
        {"shell-command-powershell-driver", "tests/x/driver.cmake",
         "# driver\nexecute_process(COMMAND powershell -NoProfile -Command Get-Date\n    RESULT_VARIABLE rc)\n",
         "DEFECT tests/x/driver.cmake:2 [shell-command] powershell"},
        {"shell-command-pwsh-registration", "tests/x/CMakeLists.txt", "add_test(NAME t COMMAND pwsh.exe -c 1)\n",
         "DEFECT tests/x/CMakeLists.txt:1 [shell-command] pwsh"},
        {"shell-command-cmd-c", "cmake/planted.cmake", "execute_process(COMMAND cmd /c dir)\n",
         "DEFECT cmake/planted.cmake:1 [shell-command] cmd /c"},
        {"shell-command-cmd-c-quoted", "tools/x/CMakeLists.txt", "add_custom_command(OUTPUT o COMMAND \"cmd /C copy a b\")\n",
         "DEFECT tools/x/CMakeLists.txt:1 [shell-command] cmd /c"},
        {"shell-command-cmd-exe", "tests/oracles/z.cmake",
         "set(SHELL \"C:/Windows/System32/cmd.exe\")\nexecute_process(COMMAND ${SHELL})\n",
         "DEFECT tests/oracles/z.cmake:1 [shell-command] cmd.exe"},
        {"shell-command-script", "tests/cmake/x.cmake", "set(SCRIPT \"${ROOT}/scripts/validate.ps1\")\n",
         "DEFECT tests/cmake/x.cmake:1 [shell-command] validate.ps1"},
        {"shell-command-script-define", "tests/cli/CMakeLists.txt",
         "add_test(NAME t COMMAND ${CMAKE_COMMAND} \"-DSCRIPT=${ROOT}/scripts/check.ps1\" -P d.cmake)\n",
         "DEFECT tests/cli/CMakeLists.txt:1 [shell-command] check.ps1"},
        {"win-cmake-registry", "cmake/reg.cmake",
         "cmake_host_system_information(RESULT r QUERY WINDOWS_REGISTRY \"HKLM/SOFTWARE/X\")\n",
         "DEFECT cmake/reg.cmake:1 [win-cmake] WINDOWS_REGISTRY"},
        {"win-cmake-hkey", "tools/x/h.cmake", "get_filename_component(p \"[HKEY_LOCAL_MACHINE\\\\SOFTWARE\\\\X;Path]\" ABSOLUTE)\n",
         "DEFECT tools/x/h.cmake:1 [win-cmake] [HKEY_"},
        {"win-cmake-msproject", "tools/x/CMakeLists.txt", "include_external_msproject(proj proj.vcxproj)\n",
         "DEFECT tools/x/CMakeLists.txt:1 [win-cmake] include_external_msproject"},
        {"win-import-lib", "tools/x/CMakeLists.txt", "target_link_libraries(t PRIVATE mg_core\n    WS2_32.lib)\n",
         "DEFECT tools/x/CMakeLists.txt:2 [win-import-lib] ws2_32"},
        {"shell-script-file-ps1", "tools/x/run.ps1", "Write-Host hi\n", "DEFECT tools/x/run.ps1:1 [shell-script-file] run.ps1"},
        {"shell-script-file-bat", "tests/oracles/x.bat", "@echo off\n", "DEFECT tests/oracles/x.bat:1 [shell-script-file] x.bat"},
    };
    std::set<std::string> rulesSeen;
    for (const auto& h : hitCases) {
        const Scan s = plantScan({{h.file, h.text}});
        c.expect(h.name, s.exit == kExitDefects && hasLine(s, h.needle) && defectCount(s) == 1,
                 std::string("expected exactly: ") + h.needle);
        const std::string needle = h.needle;
        const auto a = needle.find('['), b = needle.find(']');
        rulesSeen.insert(needle.substr(a + 1, b - a - 1));
    }
    c.expect("every-rule-planted", rulesSeen.size() == 9, "each of the 9 rules needs a planted hit");

    // User story 3: rule statements, data and portable conditionals are not hits.
    {
        const Scan s = plantScan({
            {"tools/x/comments.cpp",
             "// no windows.h, no Win32 calls such as CreateProcessW(), no system() or popen()\n"
             "/* #include <windows.h>\n   powershell -c x */\nint g();\n"},
            {"tools/x/comments.cmake",
             "# Portable: no cmd or powershell; never execute_process(COMMAND cmd /c dir)\n"
             "#[[ cmd /c is forbidden\n execute_process(COMMAND powershell) ]]\n"
             "#[=[ include_external_msproject(x y) WINDOWS_REGISTRY ]=]\nset(A 1) # target_link_libraries(t ws2_32)\n"},
        });
        c.expect("nonhit-comments", s.exit == kExitOk && hasLine(s, "tooling portable: OK (2 files, 0 allowlisted hits)"),
                 "comments stating the rule must not be hits");
    }
    {
        const Scan s = plantScan({
            {"tools/x/data.cpp",
             "#if defined(_WIN32)\nconstexpr char kNl[] = \"\\r\\n\";\n#else\nconstexpr char kNl[] = \"\\n\";\n#endif\n"
             "const char* planted = \"execute_process(COMMAND powershell -NoProfile)\";\n"
             "const char* raw = R\"x(#include <windows.h>\nvoid f(){ system(\"cmd /c dir\"); CreateProcessW(); }\n)x\";\n"
             "const char ch = '\"'; int big = 1'000'000; auto w = L\"popen(\";\n"},
            {"tests/x/paths.cmake",
             "file(READ \"${out}/env.cmd\" t)\nif(NOT EXISTS \"${out}/env.ps1\")\n  message(FATAL_ERROR \"x\")\nendif()\n"
             "target_link_libraries(test_perf PRIVATE mg_core psapi)\nfail(\"env.cmd must name the Qt bin directory\")\n"},
            {"cmake/data.cmake",
             "set(GATE_ENV_POWERSHELL \"not used (cmake -P gate runner)\")\n"
             "string(APPEND _t \"    \\\"powershell\\\": ${_q},\\n\")\n"
             "list(APPEND v \"powershell=not used (cmake script)\")\n"
             "set(cmd \"${CMAKE_COMMAND}\")\nmessage(STATUS \"Portable: no cmd or powershell\")\n"
             "if(WIN32)\n  set(_sep \";\")\nendif()\n"},
        });
        c.expect("nonhit-data", s.exit == kExitOk, "string data, manifest keys, a cmd variable and WIN32 conditionals are not hits");
    }
    {
        const Scan s = plantScan({
            {"src/core/x.cpp", "#include <windows.h>\n"},
            {"docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1", "Stop-VM\n"},
            {"cmake/owner/owner_common.cmake", "execute_process(COMMAND powershell)\n"},
            {"cmake/sub/deep.cmake", "execute_process(COMMAND powershell)\n"},
            {"tests/unit/x.cpp", "int r = std::system(\"x\");\n"},
            {"tools/x/readme.md", "powershell -c x and #include <windows.h>\n"},
        });
        c.expect("nonhit-scope", s.exit == kExitOk && hasLine(s, "(0 files, 0 allowlisted hits)"),
                 "files outside the guarded area are not scanned");
    }
    {
        const Scan s = plantScan({{"tools/x/member.cpp",
                                   "obj.system(1); p->popen(2); std::filesystem::path q; auto e = std::system_category();\n"
                                   "int systemx(int); void popenish();\n"}});
        c.expect("nonhit-member", s.exit == kExitOk, "member calls and longer identifiers are not hits");
    }
    {
        const Scan s = plantScan({{"tools/x/lines.cpp",
                                   "const char* r = R\"(line1\nline2\nline3)\";\n/* a\n b */\n#define X \\\n  1\n"
                                   "#include \\\n  <windows.h>\nint v = CreateProcessA(0);\n"},
                                  {"tests/x/lines.cmake", "#[[ a\nb\nc ]]\nset(X \"a\nb\")\nexecute_process(\n  COMMAND\n  pwsh)\n"}});
        c.expect("line-numbers",
                 s.exit == kExitDefects && hasLine(s, "DEFECT tools/x/lines.cpp:8 [win-header] windows.h") &&
                     hasLine(s, "DEFECT tools/x/lines.cpp:10 [win32-call] CreateProcessA") &&
                     hasLine(s, "DEFECT tests/x/lines.cmake:8 [shell-command] pwsh"),
                 "line numbers survive raw strings, block comments, continuations and bracket comments");
    }
    // Allowlist behaviour.
    const std::vector<AllowEntry> allow = {
        {"tools/x/os.cpp", {"win-header", "win32-call"}, Kind::Permanent, "", "planted reason"},
        {"tests/x/old.cmake", {"shell-command"}, Kind::Temporary, "MG-000", "planted temporary"},
    };
    {
        const Scan s = plantScan({{"tools/x/os.cpp", "#include <windows.h>\nvoid f(){ CloseHandle(h); }\n"}}, allow);
        c.expect("allow-used",
                 s.exit == kExitOk && hasLine(s, "ALLOWED tools/x/os.cpp:1 [win-header] windows.h (planted reason)") &&
                     hasLine(s, "ALLOWED tools/x/os.cpp:2 [win32-call] CloseHandle") &&
                     hasLine(s, "RESOLVED tests/x/old.cmake (temporary, MG-000)") && hasLine(s, "(1 files, 2 allowlisted hits)"),
                 "allowed hits are listed and pass; an unused temporary entry is resolved");
    }
    {
        const Scan s = plantScan({{"tools/x/os.cpp", "#include <windows.h>\nint r = popen(a, b);\n"}}, allow);
        c.expect("allow-other-rule", s.exit == kExitDefects && hasLine(s, "DEFECT tools/x/os.cpp:2 [shell-launch] popen"),
                 "a rule the entry does not allow still fails");
    }
    {
        const Scan s = plantScan({{"tools/x/os.cpp", "int portable();\n"}}, allow);
        c.expect("allow-stale",
                 s.exit == kExitDefects && hasLine(s, "DEFECT tools/x/os.cpp:1 stale allowlist entry (win-header,win32-call)"),
                 "a permanent entry without hits is stale");
        const Scan gone = plantScan({}, allow);
        c.expect("allow-stale-missing-file", gone.exit == kExitDefects && hasLine(gone, "stale allowlist entry"),
                 "a permanent entry whose file is gone is stale");
    }
    {
        const Scan s = plantScan({{"tools/x/os.cpp", "#include <windows.h>\n"},
                                  {"tests/x/old.cmake", "execute_process(COMMAND powershell -File x.ps1)\n"}},
                                 allow);
        const Scan done = plantScan({{"tools/x/os.cpp", "#include <windows.h>\n"}, {"tests/x/old.cmake", "set(A 1)\n"}}, allow);
        c.expect("allow-temporary-resolved",
                 s.exit == kExitOk && hasLine(s, "ALLOWED tests/x/old.cmake:1 [shell-command] powershell") &&
                     done.exit == kExitOk && hasLine(done, "RESOLVED tests/x/old.cmake (temporary, MG-000)"),
                 "a temporary entry allows its hits while they exist and never fails once resolved");
    }
    {
        const Scan s = plantScan({{"tools/x/u.cpp", "\x01unreadable"}});
        c.expect("unreadable", s.exit == kExitError && hasLine(s, "tooling-portable: cannot read tools/x/u.cpp"),
                 "an unreadable guarded file is an input error");
    }
    // The real allowlist is well formed: whole guarded files, known rules, a reason, temporary entries name a feature.
    {
        static const std::set<std::string> known = {"win-header",    "import-directive", "msvc-pragma-lib",
                                                    "win32-call",    "shell-launch",     "shell-command",
                                                    "win-cmake",     "win-import-lib",   "shell-script-file"};
        bool ok = true;
        std::size_t permanent = 0;
        for (const auto& e : realAllowlist()) {
            ok = ok && !e.file.empty() && e.file.back() != '/' && guardedLang(e.file) != Lang::None && !e.reason.empty() &&
                 !e.rules.empty() && (e.kind == Kind::Permanent || !e.successor.empty());
            for (const auto& r : e.rules) ok = ok && known.count(r) > 0;
            if (e.kind == Kind::Permanent) ++permanent;
        }
        // The cap is a ratchet: raising it is a deliberate, reviewed change. MG-868 SC-002 held the tree to 5; chore C6
        // (lead brief 2026-12-06: a kill-on-close job object in C++) adds tools/job_run/main.cpp, which has no portable
        // equivalent, so the cap was 6. MG-4730 (lead decision 2026-12-26, reversible): 7, for the one-line .cmd stand-in of
        // unindexed_songs.cmake; a CMake script can write no other program file on Windows.
        c.expect("allowlist-well-formed", ok && permanent <= 7, "allowlist entries must be whole guarded files with reasons (<= 7 permanent)");
    }
    // End to end through the real run function on a scratch tree (file reading and the walk without a list).
    {
        TempTree t("tooling_portable");
        t.write("tools/x/planted.cpp", "#include <windows.h>\n");
        t.write("tests/x/driver.cmake", "execute_process(COMMAND powershell -NoProfile)\n");
        Context k;
        k.root = t.root();
        const auto o = runCaptured(&run, k);
        c.expect("end-to-end", o.exit == kExitDefects && o.contains("DEFECT tools/x/planted.cpp:1 [win-header] windows.h") &&
                                   o.contains("DEFECT tests/x/driver.cmake:1 [shell-command] powershell"),
                 "the run function reports planted hits from files on disk");
    }
}

}  // namespace

MG_REPO_CHECK(tooling_portable, "tooling-portable",
              "tooling stays portable: no Windows headers, Win32/COM calls, shell launches, cmd or PowerShell (MG-868)", run,
              selfTest);

}  // namespace mg::repo_check
