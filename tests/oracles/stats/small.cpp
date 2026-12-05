// Independent small reference oracles (MG-863, R6-287). Standard C++20 only; the printed text equals the former
// Python oracles' output byte for byte.
//   math:    MG-054/MG-055 reference values: Lorenz and Rossler attractors (classical RK4), logistic and Henon maps,
//            elementary cellular automata (rules 30, 90, 110) and a Game of Life glider.
//   euclid:  MG-038 Euclidean rhythms by Bjorklund's recursive construction (G. Toussaint, "The Euclidean Algorithm
//            Generates Traditional Musical Rhythms", 2005), rotated to start on a pulse.
//   xoshiro: MG-019 SplitMix64 seeding plus xoshiro256** (Blackman and Vigna, https://prng.di.unimi.it/, public domain).
#include <array>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "stats.h"

namespace oracle {

namespace {

using V3 = std::array<double, 3>;
using F3 = std::function<V3(double, double, double)>;

V3 rk4(const F3& f, V3 p, double dt, int steps) {
    double x = p[0];
    double y = p[1];
    double z = p[2];
    for (int s = 0; s < steps; ++s) {
        const V3 k1 = f(x, y, z);
        const V3 k2 = f(x + dt / 2 * k1[0], y + dt / 2 * k1[1], z + dt / 2 * k1[2]);
        const V3 k3 = f(x + dt / 2 * k2[0], y + dt / 2 * k2[1], z + dt / 2 * k2[2]);
        const V3 k4 = f(x + dt * k3[0], y + dt * k3[1], z + dt * k3[2]);
        x += dt / 6 * (k1[0] + 2 * k2[0] + 2 * k3[0] + k4[0]);
        y += dt / 6 * (k1[1] + 2 * k2[1] + 2 * k3[1] + k4[1]);
        z += dt / 6 * (k1[2] + 2 * k2[2] + 2 * k3[2] + k4[2]);
    }
    return {x, y, z};
}

std::vector<std::string> eca(int rule, int width, int gens) {
    std::vector<int> row(static_cast<std::size_t>(width), 0);
    row[static_cast<std::size_t>(width / 2)] = 1;
    std::vector<std::vector<int>> out{row};
    for (int g = 0; g < gens; ++g) {
        std::vector<int> next(static_cast<std::size_t>(width));
        for (int i = 0; i < width; ++i) {
            const int l = row[static_cast<std::size_t>((i - 1 + width) % width)];
            const int c = row[static_cast<std::size_t>(i)];
            const int r = row[static_cast<std::size_t>((i + 1) % width)];
            next[static_cast<std::size_t>(i)] = (rule >> (l << 2 | c << 1 | r)) & 1;
        }
        row = next;
        out.push_back(row);
    }
    std::vector<std::string> s;
    for (const auto& r : out) {
        std::string t;
        for (int c : r) t.push_back(c ? 'x' : '.');
        s.push_back(t);
    }
    return s;
}

std::vector<std::vector<int>> life(std::vector<std::vector<int>> grid, int steps) {
    const int h = static_cast<int>(grid.size());
    const int w = static_cast<int>(grid[0].size());
    for (int s = 0; s < steps; ++s) {
        std::vector<std::vector<int>> next(static_cast<std::size_t>(h), std::vector<int>(static_cast<std::size_t>(w), 0));
        for (int r = 0; r < h; ++r) {
            for (int c = 0; c < w; ++c) {
                int n = 0;
                for (int dr = -1; dr <= 1; ++dr) {
                    for (int dc = -1; dc <= 1; ++dc) {
                        if (dr || dc) n += grid[static_cast<std::size_t>((r + dr + h) % h)][static_cast<std::size_t>((c + dc + w) % w)];
                    }
                }
                next[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] =
                    (n == 3 || (grid[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] && n == 2)) ? 1 : 0;
            }
        }
        grid = next;
    }
    return grid;
}

std::vector<int> bjorklund(int pulses, int steps) {
    if (pulses <= 0) return std::vector<int>(static_cast<std::size_t>(steps), 0);
    if (pulses >= steps) return std::vector<int>(static_cast<std::size_t>(steps), 1);
    std::vector<int> pattern;
    std::vector<int> counts;
    std::vector<int> remainders{pulses};
    int divisor = steps - pulses;
    int level = 0;
    while (true) {
        counts.push_back(divisor / remainders[static_cast<std::size_t>(level)]);
        remainders.push_back(divisor % remainders[static_cast<std::size_t>(level)]);
        divisor = remainders[static_cast<std::size_t>(level)];
        ++level;
        if (remainders[static_cast<std::size_t>(level)] <= 1) break;
    }
    counts.push_back(divisor);
    std::function<void(int)> build = [&](int lv) {
        if (lv == -1) {
            pattern.push_back(0);
        } else if (lv == -2) {
            pattern.push_back(1);
        } else {
            for (int k = 0; k < counts[static_cast<std::size_t>(lv)]; ++k) build(lv - 1);
            if (remainders[static_cast<std::size_t>(lv)] != 0) build(lv - 2);
        }
    };
    build(level);
    std::size_t first = 0;
    while (first < pattern.size() && pattern[first] != 1) ++first;
    std::vector<int> out(pattern.begin() + static_cast<std::ptrdiff_t>(first), pattern.end());
    out.insert(out.end(), pattern.begin(), pattern.begin() + static_cast<std::ptrdiff_t>(first));
    return out;
}

constexpr std::uint64_t GOLDEN = 0x9E3779B97F4A7C15ULL;

std::uint64_t rotl(std::uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }

}  // namespace

int mathReference() {
    char buf[256];
    const double b83 = 8.0 / 3.0;
    const F3 lorenz = [&](double x, double y, double z) -> V3 { return {10 * (y - x), x * (28 - z) - y, x * y - b83 * z}; };
    const F3 rossler = [](double x, double y, double z) -> V3 { return {-y - z, x + 0.2 * y, 0.2 + z * (x - 5.7)}; };
    V3 l = rk4(lorenz, {1, 1, 1}, 0.01, 1000);
    std::snprintf(buf, sizeof buf, "lorenz1000 %.12f %.12f %.12f\n", l[0], l[1], l[2]);
    std::cout << buf;
    V3 r = rk4(rossler, {1, 1, 1}, 0.01, 2000);
    std::snprintf(buf, sizeof buf, "rossler2000 %.12f %.12f %.12f\n", r[0], r[1], r[2]);
    std::cout << buf;
    double x = 0.4;
    for (int i = 0; i < 100; ++i) x = 3.7 * x * (1 - x);
    std::snprintf(buf, sizeof buf, "logistic3.7_100 %.15f\n", x);
    std::cout << buf;
    double hx = 0.1;
    double hy = 0.1;
    for (int i = 0; i < 50; ++i) {
        const double nx = 1 - 1.4 * hx * hx + hy;
        hy = 0.3 * hx;
        hx = nx;
    }
    std::snprintf(buf, sizeof buf, "henon50 %.15f\n", hx);
    std::cout << buf;
    for (int rule : {30, 90, 110}) {
        std::cout << "rule " << rule;
        for (const std::string& row : eca(rule, 11, 5)) std::cout << " " << row;
        std::cout << "\n";
    }
    std::vector<std::vector<int>> g(6, std::vector<int>(6, 0));
    g[1][2] = g[2][3] = g[3][1] = g[3][2] = g[3][3] = 1;
    const auto out = life(g, 4);
    std::cout << "glider4 [";
    for (std::size_t i = 0; i < out.size(); ++i) {
        std::cout << (i ? ", '" : "'");
        for (int c : out[i]) std::cout << c;
        std::cout << "'";
    }
    std::cout << "]" << std::endl;
    return 0;
}

int euclidReference(const std::vector<std::string>& args) {
    for (const std::string& a : args) {
        const auto comma = a.find(',');
        if (comma == std::string::npos) throw InputError("euclid: argument " + a + " is not k,n");
        int k = 0;
        int n = 0;
        try {
            k = std::stoi(a.substr(0, comma));
            n = std::stoi(a.substr(comma + 1));
        } catch (const std::exception&) {
            throw InputError("euclid: argument " + a + " is not k,n");
        }
        if (n < 0) throw InputError("euclid: negative step count in " + a);
        std::cout << "E(" << k << "," << n << ")=";
        for (int b : bjorklund(k, n)) std::cout << (b ? 'x' : '.');
        std::cout << "\n";
    }
    std::cout.flush();
    return 0;
}

int xoshiroReference(const std::vector<std::string>& args) {
    std::uint64_t seed = 0;
    if (!args.empty()) {
        try {
            seed = std::stoull(args[0]);
        } catch (const std::exception&) {
            throw InputError("xoshiro: seed " + args[0] + " is not a non-negative integer");
        }
    }
    std::uint64_t s[4];
    std::uint64_t st = seed;
    for (auto& v : s) {
        st += GOLDEN;
        std::uint64_t z = st;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        v = z ^ (z >> 31);
    }
    for (int i = 0; i < 3; ++i) {
        const std::uint64_t result = rotl(s[1] * 5, 7) * 9;
        const std::uint64_t t = s[1] << 17;
        s[2] ^= s[0];
        s[3] ^= s[1];
        s[1] ^= s[2];
        s[0] ^= s[3];
        s[2] ^= t;
        s[3] = rotl(s[3], 45);
        char buf[32];
        std::snprintf(buf, sizeof buf, "%s0x%llx", i ? " " : "", static_cast<unsigned long long>(result));
        std::cout << buf;
    }
    std::cout << std::endl;
    return 0;
}

}  // namespace oracle
