// MG-275 metric catalog target (see metric_catalog.h). Deduplication merges metrics whose overlap field declares
// "high-overlap: partners" (transitively, union-find); "shared-input" and "independent" never merge. Qt-free.
#include "midigenesis/analysis/metric_catalog.h"

#include <algorithm>
#include <functional>
#include <set>
#include <sstream>

namespace mg::analysis {

namespace {
std::vector<std::string> partnersOf(const std::string& overlap, std::string& cls) {
    std::vector<std::string> out;
    cls.clear();
    if (overlap == "independent") { cls = "independent"; return out; }
    const auto colon = overlap.find(':');
    if (colon == std::string::npos) return out;
    cls = overlap.substr(0, colon);
    std::stringstream ss(overlap.substr(colon + 1));
    std::string p;
    while (std::getline(ss, p, ',')) {
        while (!p.empty() && p.front() == ' ') p.erase(p.begin());
        while (!p.empty() && p.back() == ' ') p.pop_back();
        if (!p.empty()) out.push_back(p);
    }
    return out;
}
}  // namespace

MetricCatalogSummary summarizeCatalog(const std::vector<MetricSpec>& specs) {
    MetricCatalogSummary s;
    s.registered = specs.size();
    std::vector<const MetricSpec*> unique;
    std::map<std::string, std::size_t> index;
    for (const auto& m : specs) {
        if (index.count(m.id)) { s.incomplete.push_back(m.id + ": duplicate id"); continue; }
        index[m.id] = unique.size();
        unique.push_back(&m);
    }
    s.uniqueIds = unique.size();
    std::vector<std::size_t> parent(unique.size());
    for (std::size_t i = 0; i < parent.size(); ++i) parent[i] = i;
    std::function<std::size_t(std::size_t)> find = [&](std::size_t x) { return parent[x] == x ? x : parent[x] = find(parent[x]); };
    for (std::size_t i = 0; i < unique.size(); ++i) {
        const MetricSpec& m = *unique[i];
        const std::string& id = m.id;
        auto missing = [&](const std::string& v, const char* field) { if (v.empty()) s.incomplete.push_back(id + ": missing " + field); };
        missing(m.family, "family");
        missing(m.formula, "formula");
        missing(m.units, "units");
        missing(m.direction, "direction");
        missing(m.scope, "scope");
        missing(m.confidence, "confidence");
        missing(m.unknownWhen, "unknown rule");
        missing(m.source, "source");
        missing(m.fixture, "fixture");
        for (auto& p : metricCardProblems(m)) s.incomplete.push_back(std::move(p));  // MG-646 validity card
        if (m.direction.find("better") != std::string::npos) s.incomplete.push_back(id + ": direction claims better");
        if (!(m.targetLow >= 0.0 && m.targetLow <= m.targetHigh && m.targetHigh <= 1.0)) s.incomplete.push_back(id + ": bad target range");
        if (m.version < 1) s.incomplete.push_back(id + ": bad version");
        std::string cls;
        auto partners = partnersOf(m.overlap, cls);
        if (cls != "independent" && cls != "shared-input" && cls != "high-overlap") { s.incomplete.push_back(id + ": bad overlap class"); continue; }
        if (cls != "independent" && partners.empty()) s.incomplete.push_back(id + ": bad overlap class");
        for (const auto& p : partners) {
            auto it = index.find(p);
            if (it == index.end()) { s.incomplete.push_back(id + ": unknown overlap partner " + p); continue; }
            if (cls == "high-overlap") parent[find(i)] = find(it->second);
        }
    }
    std::map<std::size_t, std::vector<std::string>> groups;
    std::vector<std::size_t> order;
    for (std::size_t i = 0; i < unique.size(); ++i) {
        const std::size_t r = find(i);
        if (!groups.count(r)) order.push_back(r);
        groups[r].push_back(unique[i]->id);
        ++s.perFamily[unique[i]->family];
        ++s.perKind[kindName(unique[i]->kind)];
        if (unique[i]->baseline) ++s.baseline;
    }
    s.distinctAfterDedup = groups.size();
    for (auto r : order)
        if (groups[r].size() > 1) s.mergedClusters.push_back(groups[r]);
    s.meetsTarget = s.distinctAfterDedup >= kMetricCatalogTarget && s.incomplete.empty();
    return s;
}

MetricCatalogSummary metricCatalogSummary() { return summarizeCatalog(metricRegistry()); }

}  // namespace mg::analysis
