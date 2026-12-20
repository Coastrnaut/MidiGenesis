// mg_package_standin (MG-856, R6-281): a stand-in for the shipped programs in CTest governance.r6_install_without_python.
// Standard C++ only. The test copies it to <package>/bin/<program>.exe for every program of the launch plan, so the
// clean-PATH launch path of cmake/check_package.cmake runs without starting a real Qt program (no window, no Qt).
//   - named midigenesis_visualhost: exits 2 (the real visualiser host prints its usage and exits 2 without arguments);
//   - named as MG_STANDIN_FAIL: writes "standin failure" to stderr and exits 3 (an unexpected exit), or the decimal
//     code in MG_STANDIN_FAIL_CODE when set (MG-1734: 3221225781 = 0xC0000135, the Windows "DLL not found" status);
//   - otherwise exits 0.
// Every start appends "<program name>\t<arguments>\t<PATH>" to the file named by MG_STANDIN_LOG (outside the package,
// so the package report is unchanged). It opens no other file, window or socket.
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

namespace {
std::string env(const char* name) {
    const char* v = std::getenv(name);  // NOLINT(concurrency-mt-unsafe): single-threaded test helper
    return v ? std::string(v) : std::string();
}

std::string programName(const char* argv0) {
    std::string s = argv0 ? argv0 : "";
    const auto slash = s.find_last_of("/\\");
    if (slash != std::string::npos) s = s.substr(slash + 1);
    if (s.size() > 4) {
        std::string ext = s.substr(s.size() - 4);
        for (auto& c : ext) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
        if (ext == ".exe") s.resize(s.size() - 4);
    }
    return s;
}
}  // namespace

int main(int argc, char** argv) {
    const std::string name = programName(argc > 0 ? argv[0] : nullptr);
    const std::string log = env("MG_STANDIN_LOG");
    if (!log.empty()) {
        std::ofstream out(log, std::ios::app | std::ios::binary);
        out << name << '\t';
        for (int i = 1; i < argc; ++i) out << (i > 1 ? " " : "") << argv[i];
        out << '\t' << env("PATH") << '\n';
    }
    if (name == env("MG_STANDIN_FAIL")) {
        std::cerr << "standin failure\n";
        const std::string code = env("MG_STANDIN_FAIL_CODE");
        return code.empty() ? 3 : static_cast<int>(std::stoul(code));
    }
    return name == "midigenesis_visualhost" ? 2 : 0;
}
