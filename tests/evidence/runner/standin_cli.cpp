// MG-915 test stand-in for a studio CLI in a planted --bin-root/--dev-bin folder: `--version --json` prints the
// version.json beside the executable on one line (or its text as is, for the not-JSON case). MG-951: `studio ...`
// prints the studio.json beside it unchanged and exits 0 (the condition 10 missing-key case). Never a product binary.
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

int main(int argc, char** argv) {
    if (argc >= 2 && std::string(argv[1]) == "studio") {
        std::ifstream st(std::filesystem::absolute(argv[0]).parent_path() / "studio.json", std::ios::binary);
        if (!st) return 3;
        std::cout << st.rdbuf();
        return 0;
    }
    if (argc != 3 || std::string(argv[1]) != "--version" || std::string(argv[2]) != "--json") return 2;
    const std::filesystem::path dir = std::filesystem::absolute(argv[0]).parent_path();
    std::ifstream in(dir / "version.json", std::ios::binary);
    if (!in) return 3;
    std::stringstream ss;
    ss << in.rdbuf();
    std::string t = ss.str();
    for (char& c : t)
        if (c == '\n' || c == '\r') c = ' ';
    std::cout << t << "\n";
    return 0;
}
