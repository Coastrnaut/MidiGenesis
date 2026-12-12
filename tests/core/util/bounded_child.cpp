// MG-1027 test helper mg_test_bounded_child: the child program of the core.util_run_bounded_* tests (never a product
// program; standard library plus the operating system's argument and binary-mode calls, no product headers). Modes:
//   exit3                 print "x" and exit 3
//   tree_sleep <beat>     start this program again as `beat <beat>.grand` in the background (the grandchild), then
//                         append one byte to <beat>.child every 100 ms for 120 s
//   beat <file>           append one byte to <file> every 100 ms for 120 s
//   badjson               print `{"a":` and exit 0
//   flood_err <MiB>       write that many MiB of 'e' to standard error, exit 0
//   echo_args <args...>   print each argument followed by "\n" (bytes as UTF-8)
//   cat_stdin             copy standard input to standard output
//   print_env <name>      print the value of the environment variable <name> as UTF-8 (nothing when unset)
//   pwd                   print the current folder as UTF-8
// Output is binary (no CRLF translation), so the runner test compares exact bytes.
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

namespace {

std::string envUtf8(const std::string& name) {
#ifdef _WIN32
    const std::wstring wname(name.begin(), name.end());  // ASCII names only
    const wchar_t* v = _wgetenv(wname.c_str());
    if (!v) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, v, -1, nullptr, 0, nullptr, nullptr);
    std::string s(n > 0 ? static_cast<std::size_t>(n - 1) : 0, '\0');
    if (n > 1) WideCharToMultiByte(CP_UTF8, 0, v, -1, s.data(), n, nullptr, nullptr);
    return s;
#else
    const char* v = std::getenv(name.c_str());
    return v ? std::string(v) : std::string();
#endif
}

void beat(const std::string& file) {
    for (int i = 0; i < 1200; ++i) {
        {
            std::ofstream f(file, std::ios::binary | std::ios::app);
            f << '.';
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

// Starts `self beat <file>` in the background and returns at once; the grandchild stays in the caller's process tree.
void startGrandchild(const std::string& self, const std::string& file) {
#ifdef _WIN32
    const std::string cmd = "start \"\" /b \"" + self + "\" beat \"" + file + "\"";
#else
    const std::string cmd = "'" + self + "' beat '" + file + "' &";
#endif
    (void)std::system(cmd.c_str());
}

int run(const std::string& self, const std::vector<std::string>& a) {
    if (a.empty()) return 2;
    const std::string& mode = a[0];
    if (mode == "exit3") {
        std::fputs("x", stdout);
        std::fflush(stdout);
        return 3;
    }
    if (mode == "tree_sleep" && a.size() == 2) {
        startGrandchild(self, a[1] + ".grand");
        beat(a[1] + ".child");
        return 0;
    }
    if (mode == "beat" && a.size() == 2) {
        beat(a[1]);
        return 0;
    }
    if (mode == "badjson") {
        std::fputs("{\"a\":", stdout);
        return 0;
    }
    if (mode == "flood_err" && a.size() == 2) {
        const std::string block(1 << 20, 'e');
        const int n = std::atoi(a[1].c_str());
        for (int i = 0; i < n; ++i) std::fwrite(block.data(), 1, block.size(), stderr);
        return 0;
    }
    if (mode == "echo_args") {
        for (std::size_t i = 1; i < a.size(); ++i) {
            std::fwrite(a[i].data(), 1, a[i].size(), stdout);
            std::fputc('\n', stdout);
        }
        return 0;
    }
    if (mode == "cat_stdin") {
        const std::string in((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());
        std::fwrite(in.data(), 1, in.size(), stdout);
        return 0;
    }
    if (mode == "print_env" && a.size() == 2) {
        const std::string v = envUtf8(a[1]);
        std::fwrite(v.data(), 1, v.size(), stdout);
        return 0;
    }
    if (mode == "pwd") {
        const auto u = std::filesystem::current_path().u8string();
        std::fwrite(u.data(), 1, u.size(), stdout);
        return 0;
    }
    return 2;
}

}  // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    (void)_setmode(_fileno(stdin), _O_BINARY);
    (void)_setmode(_fileno(stdout), _O_BINARY);
    (void)_setmode(_fileno(stderr), _O_BINARY);
    std::vector<std::string> args;
    for (int i = 0; i < argc; ++i) {
        const int n = WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, nullptr, 0, nullptr, nullptr);
        std::string s(n > 0 ? static_cast<std::size_t>(n - 1) : 0, '\0');
        if (n > 1) WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, s.data(), n, nullptr, nullptr);
        args.push_back(std::move(s));
    }
    std::wstring self(32768, L'\0');
    self.resize(GetModuleFileNameW(nullptr, self.data(), static_cast<DWORD>(self.size())));
    const int n = WideCharToMultiByte(CP_UTF8, 0, self.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string selfUtf8(n > 0 ? static_cast<std::size_t>(n - 1) : 0, '\0');
    if (n > 1) WideCharToMultiByte(CP_UTF8, 0, self.c_str(), -1, selfUtf8.data(), n, nullptr, nullptr);
    return run(selfUtf8, std::vector<std::string>(args.begin() + 1, args.end()));
}
#else
int main(int argc, char** argv) {
    return run(argv[0], std::vector<std::string>(argv + 1, argv + argc));
}
#endif
