// The MG-706 deviation report of run_experiment.py (MG-915, Round 7 G6): deviation_findings, deviation_report
// (schema midigenesis.r6.deviations.v1), run_inputs, render_section, merge_section and render_summary, with
// run_experiment.py's texts and order.
#pragma once
#include "files.h"
#include "midigenesis/core/json.h"
#include <string>
#include <vector>

namespace mgevidence {

// run_inputs + deviation_report for one run folder; throws EvidenceError(kExitIo) when the folder has no readable
// manifest ("<folder>: manifest.json missing or not JSON"). MG-952: `manifest` replaces the file read, as
// run_inputs(run_dir, root, manifest) does in run_experiment.py's finish (the in-memory manifest, not yet written).
mg::Json deviationReportOf(const fs::path& runDir, const fs::path& root, const mg::Json* manifest = nullptr);
std::string renderDeviationSection(const mg::Json& report);
std::string mergeDeviationSection(const std::string& text, const std::string& section);
std::string renderDeviationSummary(const std::vector<mg::Json>& reports);

}  // namespace mgevidence
