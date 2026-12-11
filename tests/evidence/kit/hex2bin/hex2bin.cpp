// MG-1045 test helper mg_kit_hex2bin IN.hex OUT: writes the bytes of a commented hex listing (pairs of hex digits
// separated by white space; '#' starts a comment to the end of the line). The planted SMF fixtures of
// tests/evidence/kit/verify are kept as such listings so that no product code writes the goldens (FR-004, FR-012).
#include <cctype>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "usage: mg_kit_hex2bin IN.hex OUT\n";
        return 2;
    }
    std::ifstream in(argv[1], std::ios::binary);
    if (!in) {
        std::cerr << "cannot read " << argv[1] << "\n";
        return 3;
    }
    std::string out, line;
    long long lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (const auto hash = line.find('#'); hash != std::string::npos) line.erase(hash);
        std::istringstream words(line);
        for (std::string w; words >> w;) {
            if (w.size() != 2 || !std::isxdigit(static_cast<unsigned char>(w[0])) || !std::isxdigit(static_cast<unsigned char>(w[1]))) {
                std::cerr << argv[1] << ":" << lineNo << ": '" << w << "' is not a hex byte\n";
                return 5;
            }
            out.push_back(static_cast<char>(std::stoi(w, nullptr, 16)));
        }
    }
    std::ofstream o(argv[2], std::ios::binary | std::ios::trunc);
    o.write(out.data(), static_cast<std::streamsize>(out.size()));
    return o ? 0 : 3;
}
