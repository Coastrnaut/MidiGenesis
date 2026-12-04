// Starting git portably (MG-837, R6-261). See process.h.
#include "process.h"

#include "text.h"

#include <atomic>
#include <cstdio>
#include <random>
#include <system_error>

#if !defined(_WIN32)
#include <sys/wait.h>
#endif

namespace mgledger {

namespace {

std::atomic<unsigned long long> counter{0};

std::filesystem::path tempFile(const char* tag) {
    static const unsigned long long seed = std::random_device{}();
    std::error_code ec;
    auto dir = std::filesystem::temp_directory_path(ec);
    if (ec) dir = std::filesystem::current_path();
    return dir / ("mg_ledger_" + std::to_string(seed) + "_" + std::to_string(++counter) + "_" + tag + ".tmp");
}

// Quote one argument for the platform shell that popen uses; nullopt when that cannot be done safely.
std::optional<std::string> quote(const std::string& a) {
    for (char c : a)
        if (c == '\0' || c == '\r' || c == '\n') return std::nullopt;
#if defined(_WIN32)
    // Inside double quotes the shell keeps & | < > ^ literally; % and " cannot be protected (plan K1).
    std::string q = "\"";
    size_t bs = 0;
    for (char c : a) {
        if (c == '"' || c == '%') return std::nullopt;
        if (c == '\\') {
            ++bs;
            continue;
        }
        q.append(bs, '\\');
        bs = 0;
        q.push_back(c);
    }
    q.append(bs * 2, '\\');  // backslashes before the closing quote are doubled (C runtime argument rules)
    q.push_back('"');
    return q;
#else
    std::string q = "'";
    for (char c : a) {
        if (c == '\'') q += "'\\''";
        else q.push_back(c);
    }
    q.push_back('\'');
    return q;
#endif
}

}  // namespace

ProcessResult runGit(const std::filesystem::path& root, const std::vector<std::string>& args,
                     const std::optional<std::string>& stdinText) {
    ProcessResult res;
    std::vector<std::string> all = {"-C", root.generic_string()};
    all.insert(all.end(), args.begin(), args.end());
    std::string cmd = "git";  // starts with the program name, never with a quote
    for (const auto& a : all) {
        auto q = quote(a);
        if (!q) return res;
        cmd += " " + *q;
    }
    std::filesystem::path in, err = tempFile("err");
    if (stdinText) {
        in = tempFile("in");
        if (!writeFileBytes(in, *stdinText)) return res;
        auto qi = quote(in.generic_string());
        if (!qi) return res;
        cmd += " <" + *qi;
    }
    auto qe = quote(err.generic_string());
    if (!qe) return res;
    cmd += " 2>" + *qe;

#if defined(_WIN32)
    std::FILE* p = _popen(cmd.c_str(), "rb");
#else
    std::FILE* p = popen(cmd.c_str(), "r");
#endif
    if (p) {
        char buf[65536];
        size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) res.out.append(buf, n);
#if defined(_WIN32)
        res.rc = _pclose(p);
#else
        int st = pclose(p);
        res.rc = (st != -1 && WIFEXITED(st)) ? WEXITSTATUS(st) : -1;
#endif
    }
    std::error_code ec;
    if (!in.empty()) std::filesystem::remove(in, ec);
    std::filesystem::remove(err, ec);
    return res;
}

}  // namespace mgledger
