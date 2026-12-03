// Mock model worker for protocol tests (MG-068). NOT a model: returns fixed placeholder notes.
// Modes: normal | crash | hang | badjson | wrongversion
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

static long field(const std::string& line, const std::string& key, long def) {
    auto p = line.find("\"" + key + "\":");
    if (p == std::string::npos) return def;
    return std::strtol(line.c_str() + p + key.size() + 3, nullptr, 10);
}

MG_TEST_MAIN_ARGS(mock_worker, int argc, char** argv) {
    std::string mode = argc > 1 ? argv[1] : "normal";
    std::ios::sync_with_stdio(false);
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.find("\"type\":\"hello\"") != std::string::npos) {
            int proto = mode == "wrongversion" ? 99 : 1;
            std::cout << "{\"type\":\"hello\",\"protocol\":" << proto
                      << ",\"name\":\"mock-worker\",\"version\":\"0.1-test\",\"capabilities\":[\"text-to-midi\",\"infill\",\"continuation\",\"audio-preview\"],"
                         "\"license\":{\"code\":\"MIT (test fixture)\",\"weights\":\"none\",\"approved\":false},\"resources\":{\"maxMemoryMb\":16}}\n"
                      << std::flush;
            continue;
        }
        if (line.find("\"type\":\"cancel\"") != std::string::npos) {
            std::cout << "{\"type\":\"cancelled\",\"id\":" << field(line, "id", 0) << "}\n" << std::flush;
            if (mode == "hang") return 0;
            continue;
        }
        if (line.find("\"type\":\"shutdown\"") != std::string::npos) return 0;
        long id = field(line, "id", 0);
        if (mode == "crash") return 3;
        if (mode == "hang") { while (std::getline(std::cin, line)) { if (line.find("cancel") != std::string::npos) { std::cout << "{\"type\":\"cancelled\",\"id\":" << id << "}\n" << std::flush; return 0; } } return 0; }
        if (mode == "badjson") { std::cout << "not json{\n" << std::flush; continue; }
        long start = field(line, "start", 0), end = field(line, "end", 1920);
        long step = (end - start) / 4;
        std::cout << "{\"type\":\"result\",\"id\":" << id << ",\"mock\":true,\"notes\":[";
        for (int i = 0; i < 4; ++i) std::cout << (i ? "," : "") << "{\"start\":" << start + i * step << ",\"duration\":" << step + 60 << ",\"pitch\":" << 60 + 2 * i << ",\"velocity\":80}";
        std::cout << ",{\"start\":" << end + 480 << ",\"duration\":240,\"pitch\":72,\"velocity\":80}]}\n" << std::flush;  // deliberately outside the window
    }
    return 0;
}
