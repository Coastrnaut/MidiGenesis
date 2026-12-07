// Platform seam, portable part (MG-986): newline conversion and the program runner built on runShellPipe.
#include "midigenesis/core/platform.h"

#include <atomic>
#include <fstream>
#include <iterator>
#include <random>
#include <system_error>

namespace mg::platform {

namespace {

std::atomic<unsigned long long> tempCounter{0};

std::filesystem::path tempFile(const char* tag) {
    static const unsigned long long seed = std::random_device{}();
    std::error_code ec;
    auto dir = std::filesystem::temp_directory_path(ec);
    if (ec) dir = std::filesystem::current_path(ec);
    return dir / ("mg_platform_" + std::to_string(seed) + "_" + std::to_string(++tempCounter) + "_" + tag + ".tmp");
}

std::string utf8Path(const std::filesystem::path& p) {
    const std::u8string s = p.generic_u8string();
    return std::string(s.begin(), s.end());
}

bool writeBytes(const std::filesystem::path& p, const std::string& bytes) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}

std::string readBytes(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return {};
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

}  // namespace

std::string toTextNewlines(std::string_view lf) {
    if constexpr (!kWindows) {
        return std::string(lf);
    } else {
        std::string out;
        out.reserve(lf.size() + lf.size() / 32);
        for (char c : lf) {
            if (c == '\n') out += '\r';
            out += c;
        }
        return out;
    }
}

CommandResult runCommand(const std::string& program, const std::vector<std::string>& args,
                         const CommandOptions& options) {
    CommandResult res;
    if (program.empty()) return res;
    auto qp = quoteArgument(program);
    if (!qp) return res;
    std::string cmd = *qp;
    for (const auto& a : args) {
        auto q = quoteArgument(a);
        if (!q) return res;
        cmd += " " + *q;
    }
    std::filesystem::path in, err = tempFile("err");
    std::error_code ec;
    const auto cleanup = [&] {
        if (!in.empty()) std::filesystem::remove(in, ec);
        std::filesystem::remove(err, ec);
    };
    if (options.stdinText) {
        in = tempFile("in");
        auto qi = quoteArgument(utf8Path(in));
        if (!qi || !writeBytes(in, *options.stdinText)) {
            cleanup();
            return res;
        }
        cmd += " <" + *qi;
    }
    auto qe = quoteArgument(utf8Path(err));
    if (!qe) {
        cleanup();
        return res;
    }
    cmd += " 2>" + *qe;

    std::filesystem::path saved;
    if (options.workingDirectory) {
        saved = std::filesystem::current_path(ec);
        if (ec) {
            cleanup();
            return res;
        }
        std::filesystem::current_path(*options.workingDirectory, ec);
        if (ec) {
            cleanup();
            return res;
        }
    }
    PipeResult p = runShellPipe(cmd);
    if (options.workingDirectory) std::filesystem::current_path(saved, ec);
    res.exitCode = p.exitCode;
    res.out = std::move(p.out);
    if (options.captureStderr) res.err = readBytes(err);
    cleanup();
    return res;
}

// Compiler macros, not platform macros: the same answer on every operating system for the same compiler (chore C47a).
std::string compilerDescription() {
#if defined(_MSC_FULL_VER)
    return "MSVC " + std::to_string(_MSC_FULL_VER);
#elif defined(__clang__)
    return "Clang " + std::to_string(__clang_major__) + "." + std::to_string(__clang_minor__) + "." + std::to_string(__clang_patchlevel__);
#elif defined(__GNUC__)
    return "GCC " + std::to_string(__GNUC__) + "." + std::to_string(__GNUC_MINOR__) + "." + std::to_string(__GNUC_PATCHLEVEL__);
#else
    return "unknown";
#endif
}

}  // namespace mg::platform
