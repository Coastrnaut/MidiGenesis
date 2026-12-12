// Percentile and two-stage cluster bootstrap of mg_oracle_stats_methods (MG-1048). Efron and Tibshirani 1993 (percentile
// interval); the MG-721 contract text for the quantile rule (type 7, analyze-seeds.md `bootstrap` row) and the cluster
// resampling unit (two-stage: clusters, then units within each chosen cluster). Two modes: exact on an index matrix
// file (`mg.stats.indices/1`, specs/1048-.../research.md R10) and Monte Carlo on the oracle's own PCG32 draws.
#pragma once

#include "out.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace sm {

// One resample row per entry: unit rows hold n indices; cluster rows hold k (cluster, unit indices) groups.
struct UnitMatrix {
    std::size_t n = 0;
    std::vector<std::vector<std::size_t>> rows;
};
struct ClusterMatrix {
    std::vector<std::size_t> sizes;
    std::vector<std::vector<std::pair<std::size_t, std::vector<std::size_t>>>> rows;
};

struct McSettings {
    std::uint64_t seed = 0;
    std::uint64_t stream = 0;
    std::size_t resamples = 0;
};

// Index files; every defect is refused naming the field `indices`. offByOne is the test-only planted defect: every
// unit index v is read as v - 1 (1-based), cyclic so that 0 reads the last unit of its row or cluster.
UnitMatrix readUnitIndices(const std::string& path, std::size_t n, bool offByOne);
ClusterMatrix readClusterIndices(const std::string& path, const std::vector<std::size_t>& sizes, bool offByOne);
void writeUnitIndices(const std::string& path, const UnitMatrix& m);
void writeClusterIndices(const std::string& path, const ClusterMatrix& m);

UnitMatrix drawUnits(std::size_t n, const McSettings& mc);
ClusterMatrix drawClusters(const std::vector<std::size_t>& sizes, const McSettings& mc);

// Mean of each resample (cluster: of all units in the resample), in row order.
std::vector<double> unitMeans(const std::vector<double>& values, const UnitMatrix& m);
std::vector<double> clusterMeans(const std::vector<std::vector<double>>& clusters, const ClusterMatrix& m);

double meanOf(const std::vector<double>& values);
// Type 7 quantile of ascending values: h = (B - 1) q, x_floor(h) + (h - floor(h)) (x_floor(h)+1 - x_floor(h)).
double quantile7(const std::vector<double>& ascending, double q);

// estimate, low, high (type 7 at alpha / 2 and 1 - alpha / 2, alpha = 1 - level) and resamples.
Result percentileInterval(double estimate, std::vector<double> means, double level);

}  // namespace sm
