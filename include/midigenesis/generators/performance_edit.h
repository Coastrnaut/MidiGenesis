#pragma once

#include "midigenesis/generators/expression_generation.h"
#include "midigenesis/generators/groove_algorithms.h"

namespace mg::gen {

// Only functions that preserve every supplied attack and its pitch belong here.
// In particular, gv_ghost_variation can append notes.
inline bool grooveEditor(const std::string& id) {
    return id == "gv_accent_redistribution" || id == "gv_correlated_timing" ||
           id == "gv_laid_back_bass" || id == "gv_push_pull" || id == "gv_swing_curve";
}

inline bool performanceEditor(const std::string& id) {
    return grooveEditor(id) || id == "ex_accent_shaping" || id == "ex_phrase_crescendo" ||
           id == "ex_articulation_contrast" || id == "ex_cadence_ritardando" ||
           id == "ex_rubato_compensation" || id == "ex_ensemble_timing";
}

inline Result<std::vector<Note>> editPerformance(const std::string& id, const std::vector<Note>& original,
                                                 const StrategyInput& in, RandomStream& rng) {
    using R = Result<std::vector<Note>>;
    if (!performanceEditor(id)) return R::fail("edit.unsupported", "No existing-note editor");
    if (grooveEditor(id)) {
        const auto start = in.ctx.barTick(in.startBar);
        const auto end = in.ctx.barTick(in.startBar + in.bars);
        const auto pulse = in.ctx.timeMap.ticksPerBeat(in.startBar) / 2;
        if (in.bars < 2 || pulse <= 0 || (in.ctx.barTick(in.startBar + 1) - start) / pulse < 2)
            return R::fail("edit.grid", "Groove needs two bars and two pulses per bar");
        for (int b = in.startBar; b < in.startBar + in.bars; ++b)
            if (in.ctx.timeMap.ticksPerBeat(b) / 2 != pulse)
                return R::fail("edit.grid", "Groove requires a constant pulse");
        for (const auto& n : original)
            if (n.start < start || n.start >= end || n.duration <= 0 || n.duration > end - n.start)
                return R::fail("edit.scope", "Groove requires fully contained events");
    }
    auto out = grooveEditor(id)
        ? groovealg::applyGrooveAlgorithm(id, original, in, in.params.contains("amount") ? in.param("amount") : 0.6, rng)
        : ex::shapeExpression(id, original, in, rng);
    if (!out) return out.error();
    if (out->size() != original.size()) return R::fail("edit.count", "Attack count changed");
    for (std::size_t i = 0; i < original.size(); ++i)
        if (out->at(i).pitch != original[i].pitch || out->at(i).id != original[i].id)
            return R::fail("edit.identity", "Existing event identity changed");
    return out;
}

} // namespace mg::gen
