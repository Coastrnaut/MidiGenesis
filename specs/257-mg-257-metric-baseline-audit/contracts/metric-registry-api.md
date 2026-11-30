# Contract: metric registry API (`midigenesis/analysis/metric_registry.h`, namespace `mg::analysis`)

```cpp
inline constexpr const char* kMetricSchemaVersion = "mg.metrics.v1";
inline constexpr std::size_t kBaselineMetricCount = 39;
enum class MetricKind { Descriptor, Conformance };
std::string kindName(MetricKind);
struct MetricSpec { ... see data-model ... };
const std::vector<MetricSpec>& metricRegistry();      // baseline first (catalog order), then later families
std::size_t metricCount();                             // == metricRegistry().size(), unique IDs
const MetricSpec* findMetricSpec(const std::string& id);
struct MetricValue { std::string id; double raw; std::string units; double value; double confidence; bool unknown; std::string explanation; };
std::vector<MetricValue> computeAllMetrics(const Composition& c);   // registry order
std::string baselineSnapshot(const std::vector<std::pair<std::string, Composition>>& fixtures);
std::vector<std::string> diffSnapshots(const std::string& expected, const std::string& actual); // CRLF-tolerant; empty == identical
std::string registryJson();      // canonical JSON export (schema, count, specs)
std::string registryMarkdown();  // generated catalog report
```

Guarantees: `metricCatalog()` and `computeMetrics()` unchanged; first 39 registry IDs equal the catalog
IDs in order; every spec field non-empty; `computeAllMetrics` baseline values equal `computeMetrics`.
