// governance.qt_tests_headless driver (Qt-free, mg_core_tests; tests/qt_headless.cmake).
//
//   qt_headless_check --qt-bin DIR --work DIR --qt-runner EXE --studio-runner EXE [--qtest RUNNER_EXE PROGRAM]...
//
// Runs the Qt test runners the way a person runs them from a plain shell: no QT_* variables (nor QTDIR), every PATH
// entry holding Qt6Core.dll removed and the Qt bin folder appended last (only so Qt6Gui/Qt6Widgets can load; the
// build folder holds a partial Qt runtime next to midigenesis_ws). Each run:
//   - happens on a private, never-shown desktop, so even a failure cannot put a dialog in front of the person;
//   - must exit on its own within 30 s (a modal dialog would block until the timeout);
//   - must not create a visible top-level window (checked on the private and on the current desktop while it runs);
//   - must give the expected exit status and output.
// Cases: both runners' --list; the trivial probes (QGuiApplication + QWindow, QApplication + QWidget) on the default
// platform (must be offscreen), on an explicit "minimal" platform (explicit values are respected), and on a missing
// platform plugin (must print FATAL to stderr and exit non-zero, no dialog); each --qtest program with QtTest's
// list-only -functions argument.
#include <windows.h>

#include <chrono>
#include <cwchar>
#include <cwctype>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "mg_test_main.h"

namespace {

constexpr DWORD kTimeoutMs = 30000;

struct Case {
    std::string label;
    std::wstring exe;
    std::vector<std::wstring> args;
    std::vector<std::pair<std::wstring, std::wstring>> env;
    bool expectSuccess = true;
    std::string needOut;  // substring of stdout ("" = none)
    std::string needErr;  // substring of stderr ("" = none)
};

std::wstring widen(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

std::string narrow(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

std::wstring lower(std::wstring s) {
    for (auto& c : s) c = static_cast<wchar_t>(towlower(c));
    return s;
}

std::wstring normalizeDir(std::wstring d) {
    for (auto& c : d) if (c == L'/') c = L'\\';
    while (!d.empty() && (d.back() == L'\\' || d.back() == L' ')) d.pop_back();
    wchar_t full[MAX_PATH * 4];
    if (GetFullPathNameW(d.c_str(), static_cast<DWORD>(std::size(full)), full, nullptr) > 0) d = full;
    return lower(d);
}

bool fileExists(const std::wstring& p) {
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

// The stripped environment: no QT_* / QTDIR, PATH without Qt folders plus the Qt bin folder last, then the case's own.
std::vector<wchar_t> buildEnvironment(const std::wstring& qtBin, const std::vector<std::pair<std::wstring, std::wstring>>& extra,
                                      std::wstring& pathOut) {
    std::vector<std::wstring> entries;
    std::wstring path;
    wchar_t* block = GetEnvironmentStringsW();
    for (const wchar_t* p = block; *p; p += wcslen(p) + 1) {
        const std::wstring e(p);
        const size_t eq = e.find(L'=', 1);  // entries such as "=C:=C:\dir" start with '='
        const std::wstring name = lower(eq == std::wstring::npos ? e : e.substr(0, eq));
        if (name.rfind(L"qt_", 0) == 0 || name == L"qtdir") continue;
        if (name == L"path") {
            path = eq == std::wstring::npos ? L"" : e.substr(eq + 1);
            continue;
        }
        entries.push_back(e);
    }
    FreeEnvironmentStringsW(block);
    const std::wstring qtBinNorm = normalizeDir(qtBin);
    std::wstring kept;
    size_t start = 0;
    while (start <= path.size()) {
        size_t end = path.find(L';', start);
        if (end == std::wstring::npos) end = path.size();
        const std::wstring dir = path.substr(start, end - start);
        start = end + 1;
        if (dir.empty()) continue;
        if (normalizeDir(dir) == qtBinNorm || fileExists(dir + L"\\Qt6Core.dll")) continue;
        kept += dir + L";";
    }
    kept += qtBin;
    pathOut = kept;
    entries.push_back(L"PATH=" + kept);
    for (const auto& [k, v] : extra) entries.push_back(k + L"=" + v);
    std::vector<wchar_t> out;
    for (const auto& e : entries) {
        out.insert(out.end(), e.begin(), e.end());
        out.push_back(L'\0');
    }
    out.push_back(L'\0');
    return out;
}

std::wstring quoteArg(const std::wstring& a) {
    if (!a.empty() && a.find_first_of(L" \t\"") == std::wstring::npos) return a;
    std::wstring q = L"\"";
    size_t backslashes = 0;
    for (wchar_t c : a) {
        if (c == L'\\') { ++backslashes; continue; }
        if (c == L'"') q.append(backslashes * 2 + 1, L'\\');
        else q.append(backslashes, L'\\');
        backslashes = 0;
        q.push_back(c);
    }
    q.append(backslashes * 2, L'\\');
    q.push_back(L'"');
    return q;
}

struct WindowScan {
    DWORD pid = 0;
    std::wstring found;  // "class 'title'" of the first visible top-level window of pid
};

BOOL CALLBACK scanWindow(HWND hwnd, LPARAM lp) {
    auto* scan = reinterpret_cast<WindowScan*>(lp);
    DWORD owner = 0;
    GetWindowThreadProcessId(hwnd, &owner);
    if (owner != scan->pid || !IsWindowVisible(hwnd)) return TRUE;
    wchar_t cls[256] = {};
    wchar_t title[512] = {};
    GetClassNameW(hwnd, cls, 256);
    GetWindowTextW(hwnd, title, 512);
    scan->found = std::wstring(cls) + L" '" + title + L"'";
    return FALSE;
}

std::string readFile(const std::wstring& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

HANDLE openOutput(const std::wstring& p) {
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    return CreateFileW(p.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
}

struct Runner {
    std::wstring qtBin;
    std::wstring work;
    HDESK desktop = nullptr;
    std::wstring desktopPath;  // "<window station>\<desktop>" or empty (inherit)
    int failures = 0;
    int runs = 0;

    void fail(const Case& c, const std::string& why, const std::string& out = {}, const std::string& err = {}) {
        ++failures;
        std::printf("qt_headless_check: FAIL %s: %s\n", c.label.c_str(), why.c_str());
        if (!out.empty()) std::printf("  stdout: %s\n", out.substr(0, 2000).c_str());
        if (!err.empty()) std::printf("  stderr: %s\n", err.substr(0, 2000).c_str());
    }

    void run(const Case& c) {
        ++runs;
        std::wstring path;
        std::vector<wchar_t> env = buildEnvironment(qtBin, c.env, path);
        std::wstring cmd = quoteArg(c.exe);
        for (const auto& a : c.args) cmd += L" " + quoteArg(a);
        const std::wstring outPath = work + L"\\" + widen(c.label) + L".out.txt";
        const std::wstring errPath = work + L"\\" + widen(c.label) + L".err.txt";
        HANDLE hOut = openOutput(outPath);
        HANDLE hErr = openOutput(errPath);
        SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
        HANDLE hIn = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
        if (hOut == INVALID_HANDLE_VALUE || hErr == INVALID_HANDLE_VALUE || hIn == INVALID_HANDLE_VALUE) {
            fail(c, "cannot open the output files in " + narrow(work));
            return;
        }
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = hIn;
        si.hStdOutput = hOut;
        si.hStdError = hErr;
        if (!desktopPath.empty()) si.lpDesktop = desktopPath.data();
        PROCESS_INFORMATION pi{};
        // CREATE_NO_WINDOW: no console window either. CREATE_DEFAULT_ERROR_MODE: the child does not inherit this
        // driver's error mode, so the probes' errormode=quiet shows that each runner turns off error dialogs itself
        // (and passes that on to the product binaries it starts). The private desktop keeps any box off screen.
        const BOOL ok = CreateProcessW(c.exe.c_str(), cmd.data(), nullptr, nullptr, TRUE,
                                       CREATE_UNICODE_ENVIRONMENT | CREATE_NO_WINDOW | CREATE_DEFAULT_ERROR_MODE,
                                       env.data(), nullptr, &si, &pi);
        CloseHandle(hOut);
        CloseHandle(hErr);
        CloseHandle(hIn);
        if (!ok) {
            fail(c, "CreateProcess failed with error " + std::to_string(GetLastError()));
            return;
        }
        const auto t0 = std::chrono::steady_clock::now();
        std::wstring window;
        bool timedOut = false;
        for (;;) {
            const DWORD w = WaitForSingleObject(pi.hProcess, 25);
            WindowScan scan;
            scan.pid = pi.dwProcessId;
            if (desktop) EnumDesktopWindows(desktop, scanWindow, reinterpret_cast<LPARAM>(&scan));
            if (scan.found.empty()) EnumWindows(scanWindow, reinterpret_cast<LPARAM>(&scan));
            if (!scan.found.empty()) {
                window = scan.found;
                TerminateProcess(pi.hProcess, 99);
                WaitForSingleObject(pi.hProcess, 5000);
                break;
            }
            if (w == WAIT_OBJECT_0) break;
            if (std::chrono::steady_clock::now() - t0 > std::chrono::milliseconds(kTimeoutMs)) {
                timedOut = true;
                TerminateProcess(pi.hProcess, 98);
                WaitForSingleObject(pi.hProcess, 5000);
                break;
            }
        }
        const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        DWORD code = 0;
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        const std::string out = readFile(outPath);
        const std::string err = readFile(errPath);
        if (!window.empty()) return fail(c, "created a visible top-level window " + narrow(window) + " (killed)", out, err);
        if (timedOut) return fail(c, "did not exit within 30 s (a dialog or a hang; killed)", out, err);
        if (c.expectSuccess && code != 0) return fail(c, "exit code " + std::to_string(code) + ", expected 0", out, err);
        if (!c.expectSuccess && code == 0) return fail(c, "exit code 0, expected a failure", out, err);
        if (!c.needOut.empty() && out.find(c.needOut) == std::string::npos)
            return fail(c, "stdout lacks '" + c.needOut + "'", out, err);
        if (!c.needErr.empty() && err.find(c.needErr) == std::string::npos)
            return fail(c, "stderr lacks '" + c.needErr + "'", out, err);
        std::printf("qt_headless_check: ok %s (exit %lu, %.1f s, no window)\n", c.label.c_str(), static_cast<unsigned long>(code), secs);
    }
};

}  // namespace

MG_TEST_MAIN_ARGS(qt_headless_check, int argc, char** argv) {
    std::wstring qtBin, work, qtRunner, studioRunner;
    std::vector<std::pair<std::wstring, std::wstring>> qtests;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto next = [&]() -> std::wstring { return i + 1 < argc ? widen(argv[++i]) : std::wstring(); };
        if (a == "--qt-bin") qtBin = next();
        else if (a == "--work") work = next();
        else if (a == "--qt-runner") qtRunner = next();
        else if (a == "--studio-runner") studioRunner = next();
        else if (a == "--qtest" && i + 2 < argc) {
            std::wstring exe = next();
            qtests.emplace_back(exe, next());
        } else {
            std::fprintf(stderr, "usage: qt_headless_check --qt-bin DIR --work DIR --qt-runner EXE --studio-runner EXE "
                                 "[--qtest RUNNER_EXE PROGRAM]...\n");
            return 2;
        }
    }
    if (qtBin.empty() || work.empty() || qtRunner.empty() || studioRunner.empty()) {
        std::fprintf(stderr, "qt_headless_check: --qt-bin, --work, --qt-runner and --studio-runner are required\n");
        return 2;
    }
    for (auto* p : {&qtBin, &work, &qtRunner, &studioRunner})
        for (auto& ch : *p) if (ch == L'/') ch = L'\\';
    CreateDirectoryW(work.c_str(), nullptr);

    Runner r;
    r.qtBin = qtBin;
    r.work = work;
    // A private desktop that is never switched to: whatever a child might show stays invisible to the person.
    const std::wstring deskName = L"mg_qt_headless_" + std::to_wstring(GetCurrentProcessId());
    r.desktop = CreateDesktopW(deskName.c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr);
    if (r.desktop) {
        wchar_t station[256] = {};
        DWORD needed = 0;
        if (GetUserObjectInformationW(GetProcessWindowStation(), UOI_NAME, station, sizeof(station), &needed))
            r.desktopPath = std::wstring(station) + L"\\" + deskName;
        std::printf("qt_headless_check: children run on the private desktop %s\n", narrow(r.desktopPath).c_str());
    } else {
        std::printf("qt_headless_check: note: no private desktop (error %lu); children use the current desktop\n",
                    static_cast<unsigned long>(GetLastError()));
    }

    const std::wstring missing = L"mg_no_such_platform";
    std::vector<Case> cases;
    cases.push_back({"qt_list", qtRunner, {L"--list"}, {}, true, "headless_probe_gui", ""});
    cases.push_back({"studio_list", studioRunner, {L"--list"}, {}, true, "headless_probe_widgets", ""});
    cases.push_back({"qt_probe_default", qtRunner, {L"headless_probe_gui"}, {}, true, "errormode=quiet platform=offscreen", ""});
    cases.push_back({"studio_probe_default", studioRunner, {L"headless_probe_widgets"}, {}, true,
                     "errormode=quiet platform=offscreen", ""});
    cases.push_back({"studio_probe_explicit_minimal", studioRunner, {L"headless_probe_widgets"},
                     {{L"QT_QPA_PLATFORM", L"minimal"}}, true, "platform=minimal", ""});
    cases.push_back({"qt_probe_missing_plugin", qtRunner, {L"headless_probe_gui"}, {{L"QT_QPA_PLATFORM", missing}}, false,
                     "", "FATAL"});
    cases.push_back({"studio_probe_missing_plugin", studioRunner, {L"headless_probe_widgets"},
                     {{L"QT_QPA_PLATFORM", missing}}, false, "", "FATAL"});
    for (const auto& [exe, program] : qtests)
        cases.push_back({"qtest_" + narrow(program), exe, {program, L"-functions"}, {}, true, "", ""});

    for (const auto& c : cases) r.run(c);
    if (r.desktop) CloseDesktop(r.desktop);
    if (r.failures) {
        std::printf("qt_headless_check: FAILED (%d of %d runs)\n", r.failures, r.runs);
        return 1;
    }
    std::printf("qt_headless_check: OK (%d runs, every one exited by itself within 30 s without a window)\n", r.runs);
    return 0;
}
