// MG-543 stress-case tool (Qt-free, links mg_core). Measures creating the named stress cases on this host and writes a
// case as a Standard MIDI File for use in other tools. Offline; writes only the path it is given.
//   stress_fixture_tool list                          name seed notes bars and per-track counts of every case
//   stress_fixture_tool measure [--reps N]            per case (smallest first): creation p50/max ms over N runs, note
//                                                     storage bytes, process peak working set after the case, fingerprint
//   stress_fixture_tool write CASE FILE [--overwrite] SMF of the case; an existing FILE is refused (exit 3, untouched)
// Exit 0 ok, 1 failure, 2 usage or unknown case, 3 FILE exists.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <intrin.h>
#include <psapi.h>

#include "midigenesis/midi/smf.h"
#include "midigenesis/pianoroll/backend_select.h"
#include "midigenesis/pianoroll/stress.h"

using namespace mg;
using namespace mg::roll;

namespace {

int usage() {
    std::fprintf(stderr, "usage: stress_fixture_tool list | measure [--reps N] | write CASE FILE [--overwrite]\n");
    return 2;
}

std::string cpuName() {
    int regs[4] = {};
    char brand[49] = {};
    __cpuid(regs, int(0x80000000));
    if (unsigned(regs[0]) < 0x80000004u) return "unknown CPU";
    for (int i = 0; i < 3; ++i) {
        __cpuid(regs, int(0x80000002 + i));
        std::memcpy(brand + 16 * i, regs, 16);
    }
    std::string s = brand;
    s.erase(0, s.find_first_not_of(' '));
    return s;
}

std::uint64_t ft(const FILETIME& f) { return (std::uint64_t(f.dwHighDateTime) << 32) | f.dwLowDateTime; }
double cpuLoad() {
    FILETIME i0, k0, u0, i1, k1, u1;
    if (!GetSystemTimes(&i0, &k0, &u0)) return 0;
    std::this_thread::sleep_for(std::chrono::seconds(1));
    if (!GetSystemTimes(&i1, &k1, &u1)) return 0;
    const double total = double(ft(k1) - ft(k0)) + double(ft(u1) - ft(u0));
    return total > 0 ? std::clamp(1.0 - double(ft(i1) - ft(i0)) / total, 0.0, 1.0) : 0.0;
}

std::size_t peakWorkingSet() {
    PROCESS_MEMORY_COUNTERS_EX pmc{};
    pmc.cb = sizeof(pmc);
    GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc));
    return pmc.PeakWorkingSetSize;
}

int list() {
    for (const StressCase& c : stressCatalog()) {
        std::printf("%-10s seed %llu notes %zu bars %d tracks", std::string(c.name).c_str(), static_cast<unsigned long long>(c.seed),
                    c.notes, c.bars);
        for (std::size_t n : stressTrackCounts(c.notes)) std::printf(" %zu", n);
        std::printf("\n");
    }
    std::printf("stress_fixture_tool: list done\n");
    return 0;
}

int measure(int reps) {
#if defined(NDEBUG)
    const char* build = "optimized";
#else
    const char* build = "debug";
#endif
    std::printf("host: %s, %u hardware threads, %s build, CPU load before %.2f\n", cpuName().c_str(),
                std::thread::hardware_concurrency(), build, cpuLoad());
    for (const StressCase& sc : stressCatalog()) {
        std::vector<double> ms;
        std::string fp;
        std::size_t storage = 0, notes = 0;
        for (int r = 0; r < reps; ++r) {
            const auto t0 = std::chrono::steady_clock::now();
            auto made = makeStressCase(sc.name);
            const auto t1 = std::chrono::steady_clock::now();
            if (!made.ok()) {
                std::printf("%s: %s\n", std::string(sc.name).c_str(), made.error().message.c_str());
                return 1;
            }
            ms.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
            if (r == 0) {
                const Composition& c = made.value();
                fp = stressFingerprint(c);
                for (const Track& t : c.tracks) {
                    storage += t.notes.capacity() * sizeof(Note);
                    notes += t.notes.size();
                }
            }
        }
        const FrameStats s = summarize(ms);
        std::printf("%-10s %8zu notes: creation n=%zu p50 %.1f ms, max %.1f ms; note storage %.1f MiB (%zu bytes/note); "
                    "process peak working set %.1f MiB; fingerprint %s\n",
                    std::string(sc.name).c_str(), notes, s.n, s.median, s.max, double(storage) / 1048576.0, sizeof(Note),
                    double(peakWorkingSet()) / 1048576.0, fp.c_str());
    }
    std::printf("CPU load after %.2f\nstress_fixture_tool: measure done\n", cpuLoad());
    return 0;
}

int write(const std::string& name, const std::string& path, bool overwrite) {
    namespace fs = std::filesystem;
    if (!findStressCase(name)) {
        std::fprintf(stderr, "stress_fixture_tool: unknown case '%s'\n", name.c_str());
        return 2;
    }
    std::error_code ec;
    if (fs::exists(fs::path(path), ec) && !overwrite) {
        std::fprintf(stderr, "stress_fixture_tool: %s exists; refusing to overwrite (use --overwrite)\n", path.c_str());
        return 3;
    }
    auto made = makeStressCase(name);
    if (!made.ok()) return 1;
    const std::vector<std::uint8_t> bytes = midi::writeSmf(midi::compositionToSmf(made.value()));
    std::ofstream out(fs::path(path), std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    if (!out) {
        std::fprintf(stderr, "stress_fixture_tool: cannot write %s\n", path.c_str());
        return 1;
    }
    std::printf("stress_fixture_tool: wrote %s (%zu notes, %zu bytes, fingerprint %s)\n", name.c_str(),
                findStressCase(name)->notes, bytes.size(), stressFingerprint(made.value()).c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(stress_fixture_tool, int argc, char** argv) {
    if (argc < 2) return usage();
    const std::string cmd = argv[1];
    if (cmd == "list" && argc == 2) return list();
    if (cmd == "measure") {
        int reps = 5;
        if (argc == 4 && std::strcmp(argv[2], "--reps") == 0) reps = std::max(1, std::atoi(argv[3]));
        else if (argc != 2) return usage();
        return measure(reps);
    }
    if (cmd == "write" && (argc == 4 || (argc == 5 && std::strcmp(argv[4], "--overwrite") == 0)))
        return write(argv[2], argv[3], argc == 5);
    return usage();
}
