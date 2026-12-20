# Data model: MG-1533

- `std::vector<roll::LaneValue> rampLine(const ExpressionLane&, Tick t0, int v0, Tick t1, int v1, const std::function<Tick(Tick)>& next)`
- `std::string exporter::dropAudibility(const std::string& kind)`: "audible" | "cosmetic"
- `std::vector<std::string> exporter::exportDropClassLines(const ExportDropReport&)`: `export_drop_class: <kind>=<class>`, kinds sorted
- `std::vector<std::string> exporter::exportReportRows(const ExportDropReport&)`: one row per item, same order
- `struct exporter::RegisterCheck { bool passed; int outside; std::string line; }`, `RegisterCheck registerCheck(const Composition&)`
- New ExportDrop kind `top_voice_accent` (target score.musicxml, disposition dropped).
