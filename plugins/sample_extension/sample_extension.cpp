// Sample MidiGenesis extension (MG-120): an isolated generator speaking the JSON-lines worker protocol.
// Build target `sample_extension`; manifest in extension.json. MIT licensed, original code.
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>

static long field(const std::string& line, const std::string& key, long def) {
    auto p = line.find("\"" + key + "\":");
    return p == std::string::npos ? def : std::strtol(line.c_str() + p + key.size() + 3, nullptr, 10);
}

int main() {
    std::ios::sync_with_stdio(false);
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.find("\"type\":\"hello\"") != std::string::npos) {
            std::cout << "{\"type\":\"hello\",\"protocol\":1,\"name\":\"sample-extension\",\"version\":\"1.0.0\",\"capabilities\":[\"generator\"],"
                         "\"license\":{\"code\":\"MIT\",\"weights\":\"none\",\"approved\":true},\"resources\":{\"maxMemoryMb\":8}}\n"
                      << std::flush;
            continue;
        }
        if (line.find("\"type\":\"shutdown\"") != std::string::npos) return 0;
        if (line.find("\"type\":\"generate\"") != std::string::npos) {
            long id = field(line, "id", 0), start = field(line, "start", 0), end = field(line, "end", 1920);
            long low = field(line, "low", 60), high = field(line, "high", 84);
            const int pent[] = {0, 2, 4, 7, 9};
            std::cout << "{\"type\":\"result\",\"id\":" << id << ",\"notes\":[";
            int i = 0;
            for (long t = start; t < end; t += 240, ++i) {
                long pitch = low + (12 * (i / 5) + pent[i % 5]) % (high - low + 1);
                std::cout << (i ? "," : "") << "{\"start\":" << t << ",\"duration\":220,\"pitch\":" << pitch << ",\"velocity\":" << 70 + (i % 4) * 8 << "}";
            }
            std::cout << "]}\n" << std::flush;
        }
    }
    return 0;
}
