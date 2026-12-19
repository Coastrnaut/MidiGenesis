# Contract: MG-2034 (library, Qt-free)

- `SectionContrastReport sectionContrastReport(const Composition&)`; `Json sectionContrastReportJson(const SectionContrastReport&)` (schema mg.section_contrast_report/1). Mean of pair contrasts == song.section_contrast raw (1e-12) when known.
- `SectionFitReport sectionFitReport(const Composition&)`; `Json sectionFitReportJson(...)` (schema mg.section_fit_report/1). minimum == song.melody_fit_section_min raw when known; tied lists every section at the minimum (exact equality); excluded = strong < 4.
- `const std::vector<ArtifactContract>& artifactContracts()`; `ArtifactComparison compareArtifacts(const std::string& kind, const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b)`; unknown kind -> repeatable false, difference "no repeatability contract for kind <k>".
- `ThresholdText thresholdText(double value, double threshold, int decimals)`; text "<value> (threshold <threshold>, below|at|above)".
