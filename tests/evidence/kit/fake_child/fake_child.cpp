// MG-1043 test helper mg_kit_fake_child: a planted child for kit cli_export/1 (never a product program). In order:
// --marker FILE writes FILE; --write-outside DIR writes DIR/escaped.txt; --sleep S sleeps S seconds; --out DIR writes
// DIR/export.mid (only when the exit code is 0); --exit N ends with N (default 0) after one stderr line.
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>
#include <thread>

int main(int argc, char** argv) {
    std::string marker, outside, out;
    int sleepS = 0, exitCode = 0;
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string k = argv[i], v = argv[i + 1];
        if (k == "--marker") marker = v;
        else if (k == "--write-outside") outside = v;
        else if (k == "--sleep") sleepS = std::stoi(v);
        else if (k == "--exit") exitCode = std::stoi(v);
        else if (k == "--out") out = v;
    }
    if (!marker.empty()) std::ofstream(marker) << "started\n";
    if (!outside.empty()) std::ofstream(outside + "/escaped.txt") << "outside\n";
    if (sleepS > 0) std::this_thread::sleep_for(std::chrono::seconds(sleepS));
    if (exitCode == 0 && !out.empty()) std::ofstream(out + "/export.mid", std::ios::binary) << "MThd-fake";
    std::fprintf(stderr, "fake child: first line\nfake child: ending with exit %d\n", exitCode);
    return exitCode;
}
