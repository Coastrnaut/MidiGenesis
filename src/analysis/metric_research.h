#pragma once
// Research-ruled catalogue families of 2026-12-19 (owner start "run the features from research"), declared in their own
// internal header so the seam-frozen metric_families.h stays byte-identical:
//   relative_register (MG-1485): octave bands counted from the song's lowest pitched note.
//   coordination (MG-2051): onset alignment beyond chance, pitch-range overlap, late-song surprise, hierarchy depth.
//   versioned (MG-2063, MG-2074): fixes under new _v2 ids beside the unchanged old ids, and weighted chromaticism.
// All are catalogue descriptors only: no CHART family, lock rule or composite weight profile reads them.
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis::detail {

std::vector<MetricSpec> relativeRegisterSpecs();
std::vector<MetricValue> computeRelativeRegisterMetrics(const Composition& c);

std::vector<MetricSpec> coordinationSpecs();
std::vector<MetricValue> computeCoordinationMetrics(const Composition& c);

std::vector<MetricSpec> versionedSpecs();
std::vector<MetricValue> computeVersionedMetrics(const Composition& c);

// MG-2074: tick offsets (from the bar start) of the group starts of `bar`: the song metadata `analysis.grouping`
// ("3+3+2", positive integers in units of the metre's denominator) when its sum equals the bar's numerator, else the
// default grouping (x/8 with x divisible by 3: threes; other x/8 with x >= 4: twos with a final three when x is odd;
// x/8 below 4: one group; every other metre: one group per beat).
std::vector<Tick> barGroupStarts(const Composition& c, int bar);

// Card text of the research families (drum exclusion, invariance scope, doubt status); other ids are left untouched.
void applyResearchCard(MetricSpec& s);

}  // namespace mg::analysis::detail
