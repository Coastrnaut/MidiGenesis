// MG-1006 (R8F05-AC03) test-only fixture program for governance.r8_read_trace_fixture. It joins its arguments after
// the root into one relative path at run time (so no source text names the file), reads that file and, when
// MG_TRACE_READS names a file, appends one record-format trace line: `read_trace_fixture<TAB><path><TAB>ok|attempted`.
// It reads nothing else under docs/.
//   mg_r8_read_trace_fixture <root> <part> [<part> ...]
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: mg_r8_read_trace_fixture <root> <part> [<part> ...]\n";
        return 2;
    }
    std::string rel;
    for (int i = 2; i < argc; ++i) rel += argv[i];
    const std::string path = std::string(argv[1]) + "/" + rel;
    std::ifstream in(path, std::ios::binary);
    const bool ok = static_cast<bool>(in);
    std::string first;
    if (ok) std::getline(in, first);
    if (const char* trace = std::getenv("MG_TRACE_READS"); trace != nullptr && *trace != '\0') {
        std::ofstream out(trace, std::ios::binary | std::ios::app);
        out << "read_trace_fixture\t" << path << "\t" << (ok ? "ok" : "attempted") << "\n";
    }
    std::cout << "read_trace_fixture: " << (ok ? "read" : "could not read") << " a file under the root\n";
    return ok ? 0 : 1;
}
