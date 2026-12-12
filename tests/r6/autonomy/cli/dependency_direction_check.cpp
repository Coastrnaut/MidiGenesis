// MG-767 (R6-096) governance.r6_auto_dependency_direction: the studio CLI depends on mg_core, never the reverse. Every
// source and header under the mg_core module folders (src/<module> and include/midigenesis/<module> for each module of
// MG_CORE_MODULES, passed by CMake) is scanned for an #include of a studio CLI header (src/cli/..., cli/..., studio_*.h).
// A planted include in a temporary copy of a core file must be detected (the scan is not vacuous).
// Usage: r6_auto_dependency_direction_check ROOT WORK MODULE...
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

#define CHECK(x)                                                                    \
    do {                                                                            \
        if (!(x)) {                                                                 \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                               \
        }                                                                           \
    } while (0)

namespace {

bool isSource(const fs::path& p) {
    const auto e = p.extension().string();
    return e == ".cpp" || e == ".h" || e == ".hpp" || e == ".inl";
}

// The offending include lines of one file ("" when none).
std::vector<std::string> cliIncludes(const fs::path& file) {
    static const std::regex inc(R"(^\s*#\s*include\s*[<"]([^>"]+)[>"])");
    static const std::regex cli(R"((^|/)(src/)?cli/|(^|/)studio_[A-Za-z0-9_]*\.h$)");
    std::vector<std::string> out;
    std::ifstream in(file, std::ios::binary);
    std::string line;
    while (std::getline(in, line)) {
        std::smatch m;
        if (std::regex_search(line, m, inc) && std::regex_search(m[1].str(), cli)) out.push_back(m[1].str());
    }
    return out;
}

int scan(const fs::path& dir, std::vector<std::string>& hits, int& files) {
    if (!fs::exists(dir)) return 0;
    for (const auto& e : fs::recursive_directory_iterator(dir))
        if (e.is_regular_file() && isSource(e.path())) {
            ++files;
            for (const auto& h : cliIncludes(e.path())) hits.push_back(e.path().generic_string() + ": " + h);
        }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_dependency_direction_check, int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: r6_auto_dependency_direction_check ROOT WORK MODULE...\n");
        return 2;
    }
    const fs::path root = argv[1], work = argv[2];
    std::vector<std::string> hits;
    int files = 0, modules = 0;
    for (int i = 3; i < argc; ++i) {
        ++modules;
        scan(root / "src" / argv[i], hits, files);
        scan(root / "include/midigenesis" / argv[i], hits, files);
    }
    for (const auto& h : hits) std::fprintf(stderr, "core includes the CLI: %s\n", h.c_str());
    CHECK(files > 0);
    CHECK(hits.empty());

    // planted: a copy of the orchestration loop with a studio header include is detected
    fs::remove_all(work);
    fs::create_directories(work / "orchestration");
    const fs::path src = root / "src/orchestration/autonomy/autonomy_loop.cpp";
    std::ifstream in(src, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    {
        std::ofstream out(work / "orchestration/autonomy_loop.cpp", std::ios::binary);
        out << "#include \"cli/studio_core.h\"\n" << ss.str();
    }
    std::vector<std::string> planted;
    int plantedFiles = 0;
    scan(work, planted, plantedFiles);
    CHECK(planted.size() == 1);
    fs::remove_all(work);
    std::printf("r6_auto_dependency_direction: OK modules=%d files=%d planted=detected\n", modules, files);
    return 0;
}
