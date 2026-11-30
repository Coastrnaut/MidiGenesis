# Contract: discovery lab (MG-255)

## C++ (mg_core, `midigenesis/generators/discovery_lab.h`)

```cpp
Result<LabBrief> parseLabBrief(const Json& doc);                 // lab.* errors
Result<LabReport> runLabCycle(const LabBrief& b, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
Json labReportJson(const LabReport& r);
std::string labReportMarkdown(const LabReport& r);
Result<LabReview> parseLabReview(const Json& doc);
Result<std::vector<PromotedPreset>> promoteCandidates(const LabReport& r, const LabReview& review);
Json promotedJson(const std::vector<PromotedPreset>& p);
Result<std::vector<PromotedPreset>> parsePromoted(const Json& doc);
Status reproducePreset(const PromotedPreset& p, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
```

## Tool (`lab_tool`, Qt-free)

```
lab_tool run BRIEF.json [--out-dir DIR]     # writes report.json + report.md (default: next to the brief)
lab_tool promote ROOT                       # rebuilds docs/lab/promoted.json from all cycles' reviews
lab_tool check ROOT                         # CTest catalog.discovery_lab
lab_tool selftest                           # CTest catalog.discovery_lab_negative
```

Outputs: `lab check: N cycles reproduced, S successful, P promoted presets reproduced` (exit 0 only when every
report reproduces, S >= 5 and all presets reproduce); `lab selftest: all K defects detected`.
