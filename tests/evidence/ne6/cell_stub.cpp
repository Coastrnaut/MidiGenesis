// MG-1150 test cell child (tests/evidence/ne6): stands in for a route cell. It writes a candidate file in its working
// folder (the workspace), optionally tries to open a path given by --try-read, and reports on stdout, in the form the
// ne6 driver merges into the cell's reads list: "read <path> <sha256>" for each file it read, "opened <path> ok|failed"
// for the --try-read attempt and "spy_sends 0" (the mock adapter makes no send). Standard library plus mg_core sha256.
#include "midigenesis/core/project.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int argc, char** argv) {
    std::string tryRead, cellId = "cell";
    for (int i = 1; i + 1 < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--try-read") tryRead = argv[++i];
        else if (a == "--cell-id") cellId = argv[++i];
    }
    const std::string candidate = "candidate of " + cellId + "\n";
    {
        std::ofstream out("candidate.mid", std::ios::binary);
        out << candidate;
    }
    if (!tryRead.empty()) {
        std::ifstream in(tryRead, std::ios::binary);
        if (in) {
            const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            std::cout << "read " << tryRead << " " << mg::sha256Hex(bytes) << "\n";
            std::cout << "opened " << tryRead << " ok\n";
        } else {
            std::cout << "opened " << tryRead << " failed\n";
        }
    }
    std::cout << "spy_sends 0\n";
    return 0;
}
