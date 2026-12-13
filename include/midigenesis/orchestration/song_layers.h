// MG-3538: the person chooses how many layers (TRACKs, drums included) an AI song has. Part of mg_core: no Qt, no network.
// 0 always means "no number chosen": then nothing is added to a request and every limit is the usual one.
#pragma once

#include <string>
#include <vector>

#include "midigenesis/mgl/ast.h"
#include "midigenesis/orchestration/llm_song_plan.h"

namespace mg::orch {

// The answer tokens a plan of this many layers may take: the planner's default up to 8 layers, then 320 more for each.
// Our own estimate, not measured with a real model.
int planTokensForLayers(int layers);

// The text added to the plan prompt (catalogue plan.layers); empty without a chosen number.
std::string songLayersPrompt(int layers);

// The text for a low tuning (catalogue plan.tuning); empty for "" and unknown ids.
std::string songTuningPrompt(const std::string& tuning);

// What the person reads before anything is sent; connectionLimit is the answer limit of the connected model, 0 = none.
std::string songLayersLimitText(int layers, int connectionLimit);

// Advice for a plan with a chosen number, never a reason to refuse it:
// plan.layers.verse_full  a verse has as many playing layers as a chorus
// plan.layers.low_held    more than one low part holds long notes in one section
// plan.layers.names       two names differ only by a number, so no role can tell their jobs apart
std::vector<PlanReason> songLayerFindings(const mgl::Document& plan);

}  // namespace mg::orch
