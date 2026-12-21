// MG-1043 test helper mg_kit_fake_child: a planted child for kit cli_export/1 (never a product program). In order:
// --marker FILE writes FILE; --write-outside DIR writes DIR/escaped.txt; --sleep S sleeps S seconds; --out DIR writes
// DIR/export.mid (only when the exit code is 0); --exit N ends with N (default 0) after one stderr line.
// MG-1043 T031: --grandchild FILE first runs this program again as a child of its own (blocking) that sleeps 4 s and then
// writes FILE; --late-marker FILE writes FILE after the sleep. A child stopped at its timeout, with the child it
// started, therefore leaves both files absent.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <thread>

int main(int argc, char** argv) {
    std::string marker, outside, out, grandchild, late;
    int sleepS = 0, exitCode = 0;
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string k = argv[i], v = argv[i + 1];
        if (k == "--marker") marker = v;
        else if (k == "--write-outside") outside = v;
        else if (k == "--sleep") sleepS = std::stoi(v);
        else if (k == "--exit") exitCode = std::stoi(v);
        else if (k == "--out") out = v;
        else if (k == "--grandchild") grandchild = v;
        else if (k == "--late-marker") late = v;
    }
    if (!marker.empty()) std::ofstream(marker) << "started\n";
    if (!outside.empty()) std::ofstream(outside + "/escaped.txt") << "outside\n";
    if (!grandchild.empty()) {
        std::string cmd = "\"" + std::string(argv[0]) + "\" --sleep 4 --late-marker \"" + grandchild + "\"";
#ifdef _WIN32
        cmd = "\"" + cmd + "\"";  // cmd /c removes one outer pair of quotes
#endif
        (void)std::system(cmd.c_str());
    }
    if (sleepS > 0) std::this_thread::sleep_for(std::chrono::seconds(sleepS));
    if (!late.empty()) std::ofstream(late) << "late\n";
    if (exitCode == 0 && !out.empty()) std::ofstream(out + "/export.mid", std::ios::binary) << "MThd-fake";
    std::fprintf(stderr, "fake child: first line\nfake child: ending with exit %d\n", exitCode);
    return exitCode;
}
