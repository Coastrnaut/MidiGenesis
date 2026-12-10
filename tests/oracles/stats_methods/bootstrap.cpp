// Percentile and cluster bootstrap (MG-1048); see bootstrap.h for the sources and the index-file format.
#include "bootstrap.h"

#include "pcg32.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace sm {

namespace {

const char* const kSchema = "mg.stats.indices/1";

std::string trimmed(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r");
    if (b == std::string::npos) return "";
    const auto e = s.find_last_not_of(" \t\r");
    return s.substr(b, e - b + 1);
}

std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> out;
    std::istringstream in(s);
    for (std::string w; in >> w;) out.push_back(w);
    return out;
}

// Data lines of the file (comments and blank lines skipped); the first is the header.
std::vector<std::string> dataLines(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw Refusal("indices", "cannot read " + path);
    std::vector<std::string> lines;
    std::size_t number = 0;
    for (std::string line; std::getline(in, line);) {
        ++number;
        const std::string t = trimmed(line);
        if (t.empty() || t[0] == '#') continue;
        // Canonical bytes (research rulings 2026-12-10 section 21, a5 item 3.6): single spaces, no tab, no leading or
        // trailing blank, so a matrix file hashes the same in any evidence manifest. A trailing CR is a checkout
        // artifact (the manifest hashes LF-normalised text) and is accepted.
        std::string body = line;
        if (!body.empty() && body.back() == '\r') body.pop_back();
        if (body != t || body.find('\t') != std::string::npos || body.find("  ") != std::string::npos)
            throw Refusal("indices", "line " + std::to_string(number) + ": not canonical (single spaces, no tab, no leading or trailing blank)");
        lines.push_back(t);
    }
    if (lines.empty()) throw Refusal("indices", "malformed header: empty file");
    return lines;
}

std::size_t parseCount(const std::string& text, const std::string& what) {
    if (text.empty() || text.size() > 9 || text.find_first_not_of("0123456789") != std::string::npos)
        throw Refusal("indices", what);
    return static_cast<std::size_t>(std::stoul(text));
}

// Header `mg.stats.indices/1 resamples=<B> <dimName>=<d>`; returns B and checks d.
std::size_t parseHeader(const std::string& line, const std::string& dimName, std::size_t dim) {
    const std::vector<std::string> w = words(line);
    if (w.size() != 3 || w[0] != kSchema || w[1].rfind("resamples=", 0) != 0 || w[2].rfind(dimName + "=", 0) != 0)
        throw Refusal("indices", "malformed header (expected '" + std::string(kSchema) + " resamples=<B> " + dimName +
                                     "=<n>')");
    const std::size_t b = parseCount(w[1].substr(10), "malformed header: resamples is not a count");
    const std::size_t d = parseCount(w[2].substr(dimName.size() + 1), "malformed header: " + dimName + " is not a count");
    if (b == 0) throw Refusal("indices", "malformed header: resamples is 0");
    if (d != dim)
        throw Refusal("indices", "header " + dimName + "=" + std::to_string(d) + " but the case has " + std::to_string(dim));
    return b;
}

std::size_t readIndex(const std::string& token, std::size_t bound, std::size_t row, bool offByOne) {
    const std::size_t v = parseCount(token, "row " + std::to_string(row) + ": '" + token + "' is not an index");
    if (v >= bound)
        throw Refusal("indices", "row " + std::to_string(row) + ": index " + std::to_string(v) + " out of range (" +
                                     std::to_string(bound) + ")");
    if (!offByOne) return v;
    return v == 0 ? bound - 1 : v - 1;
}

void checkRowCount(std::size_t have, std::size_t want) {
    if (have != want)
        throw Refusal("indices", std::to_string(want) + " rows declared, " + std::to_string(have) + " found");
}

}  // namespace

UnitMatrix readUnitIndices(const std::string& path, std::size_t n, bool offByOne) {
    const std::vector<std::string> lines = dataLines(path);
    const std::size_t b = parseHeader(lines[0], "units", n);
    checkRowCount(lines.size() - 1, b);
    UnitMatrix m;
    m.n = n;
    for (std::size_t r = 0; r < b; ++r) {
        const std::vector<std::string> w = words(lines[r + 1]);
        if (w.size() != n)
            throw Refusal("indices", "row " + std::to_string(r) + ": length " + std::to_string(w.size()) + ", expected " +
                                         std::to_string(n));
        std::vector<std::size_t> row;
        for (const std::string& t : w) row.push_back(readIndex(t, n, r, offByOne));
        m.rows.push_back(std::move(row));
    }
    return m;
}

ClusterMatrix readClusterIndices(const std::string& path, const std::vector<std::size_t>& sizes, bool offByOne) {
    const std::vector<std::string> lines = dataLines(path);
    const std::size_t k = sizes.size();
    const std::size_t b = parseHeader(lines[0], "clusters", k);
    checkRowCount(lines.size() - 1, b);
    ClusterMatrix m;
    m.sizes = sizes;
    for (std::size_t r = 0; r < b; ++r) {
        std::vector<std::string> groups;
        std::string rest = lines[r + 1];
        for (std::size_t at; (at = rest.find('|')) != std::string::npos; rest = rest.substr(at + 1))
            groups.push_back(trimmed(rest.substr(0, at)));
        groups.push_back(trimmed(rest));
        if (groups.size() != k)
            throw Refusal("indices", "row " + std::to_string(r) + ": length " + std::to_string(groups.size()) +
                                         " groups, expected " + std::to_string(k));
        std::vector<std::pair<std::size_t, std::vector<std::size_t>>> row;
        for (const std::string& g : groups) {
            const auto colon = g.find(':');
            if (colon == std::string::npos)
                throw Refusal("indices", "row " + std::to_string(r) + ": group '" + g + "' has no ':'");
            const std::size_t c = readIndex(trimmed(g.substr(0, colon)), k, r, false);
            const std::vector<std::string> w = words(g.substr(colon + 1));
            if (w.size() != sizes[c])
                throw Refusal("indices", "row " + std::to_string(r) + ": length " + std::to_string(w.size()) +
                                             " for cluster " + std::to_string(c) + ", expected " + std::to_string(sizes[c]));
            std::vector<std::size_t> units;
            for (const std::string& t : w) units.push_back(readIndex(t, sizes[c], r, offByOne));
            row.emplace_back(c, std::move(units));
        }
        m.rows.push_back(std::move(row));
    }
    return m;
}

void writeUnitIndices(const std::string& path, const UnitMatrix& m) {
    std::ofstream out(path, std::ios::binary);
    out << kSchema << " resamples=" << m.rows.size() << " units=" << m.n << "\n";
    for (const auto& row : m.rows) {
        for (std::size_t i = 0; i < row.size(); ++i) out << (i ? " " : "") << row[i];
        out << "\n";
    }
    if (!out) throw std::runtime_error("cannot write " + path);
}

void writeClusterIndices(const std::string& path, const ClusterMatrix& m) {
    std::ofstream out(path, std::ios::binary);
    out << kSchema << " resamples=" << m.rows.size() << " clusters=" << m.sizes.size() << "\n";
    for (const auto& row : m.rows) {
        for (std::size_t g = 0; g < row.size(); ++g) {
            out << (g ? " | " : "") << row[g].first << ":";
            for (std::size_t u : row[g].second) out << " " << u;
        }
        out << "\n";
    }
    if (!out) throw std::runtime_error("cannot write " + path);
}

UnitMatrix drawUnits(std::size_t n, const McSettings& mc) {
    Pcg32 rng(mc.seed, mc.stream);
    UnitMatrix m;
    m.n = n;
    m.rows.reserve(mc.resamples);
    for (std::size_t b = 0; b < mc.resamples; ++b) {
        std::vector<std::size_t> row(n);
        for (std::size_t& v : row) v = rng.below(static_cast<std::uint32_t>(n));
        m.rows.push_back(std::move(row));
    }
    return m;
}

ClusterMatrix drawClusters(const std::vector<std::size_t>& sizes, const McSettings& mc) {
    Pcg32 rng(mc.seed, mc.stream);
    ClusterMatrix m;
    m.sizes = sizes;
    const auto k = static_cast<std::uint32_t>(sizes.size());
    m.rows.reserve(mc.resamples);
    for (std::size_t b = 0; b < mc.resamples; ++b) {
        std::vector<std::pair<std::size_t, std::vector<std::size_t>>> row;
        for (std::uint32_t g = 0; g < k; ++g) {
            const std::size_t c = rng.below(k);
            std::vector<std::size_t> units(sizes[c]);
            for (std::size_t& u : units) u = rng.below(static_cast<std::uint32_t>(sizes[c]));
            row.emplace_back(c, std::move(units));
        }
        m.rows.push_back(std::move(row));
    }
    return m;
}

double meanOf(const std::vector<double>& values) {
    double s = 0.0;
    for (double v : values) s += v;
    return s / static_cast<double>(values.size());
}

std::vector<double> unitMeans(const std::vector<double>& values, const UnitMatrix& m) {
    std::vector<double> out;
    out.reserve(m.rows.size());
    for (const auto& row : m.rows) {
        double s = 0.0;
        for (std::size_t i : row) s += values[i];
        out.push_back(s / static_cast<double>(row.size()));
    }
    return out;
}

std::vector<double> clusterMeans(const std::vector<std::vector<double>>& clusters, const ClusterMatrix& m) {
    std::vector<double> out;
    out.reserve(m.rows.size());
    for (const auto& row : m.rows) {
        double s = 0.0;
        std::size_t count = 0;
        for (const auto& [c, units] : row)
            for (std::size_t u : units) {
                s += clusters[c][u];
                ++count;
            }
        out.push_back(s / static_cast<double>(count));
    }
    return out;
}

double quantile7(const std::vector<double>& ascending, double q) {
    const double h = static_cast<double>(ascending.size() - 1) * q;
    const auto lo = static_cast<std::size_t>(std::floor(h));
    if (lo + 1 >= ascending.size()) return ascending.back();
    return ascending[lo] + (h - static_cast<double>(lo)) * (ascending[lo + 1] - ascending[lo]);
}

Result percentileInterval(double estimate, std::vector<double> means, double level) {
    std::sort(means.begin(), means.end());
    const double alpha = 1.0 - level;
    Result r;
    r["estimate"] = num(estimate);
    r["low"] = num(quantile7(means, alpha / 2.0));
    r["high"] = num(quantile7(means, 1.0 - alpha / 2.0));
    r["resamples"] = integer(static_cast<std::int64_t>(means.size()));
    return r;
}

}  // namespace sm
