#pragma once
#include "midigenesis/generators/performance_edit.h"

namespace mg::gen {
double performanceContour(Contour c, double x, double climax);
const PerformanceEditor* curveEditor(const std::string& id);
Result<std::vector<Note>> editCurve(const std::string& id, std::vector<Note> supplied,
                                    const StrategyInput& in, RandomStream& rng);
} // namespace mg::gen
