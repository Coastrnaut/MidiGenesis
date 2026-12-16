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

// One track name for each instrument of a brief, in the same order: valid MGL names that all differ, made by the program so that
// the AI has nothing to work out. "808 bass" gives BASS_808, a second "hi hat" gives HI_HAT_B.
std::vector<std::string> layerTrackNames(const std::vector<std::string>& instruments);

// The lines of the request that give these names next to the person's own; empty without a chosen number or instruments.
std::string layerNamesText(const PlanBrief& brief);

// Lines the AI forgot and whose meaning is clear: CHANNELS REPEAT for more melodic tracks than free channels, and the INSTRUMENT of
// the chosen tuning on a bass or guitar that goes below its usual range and has no INSTRUMENT. Line numbers of the text stay. `said` is empty when nothing was added.
struct AddedLines {
    std::string mgl;
    std::vector<PlanPart> said;  // result kPartAdded
};
AddedLines addForgottenLines(const std::string& mgl, const mgl::Document& plan, const PlanBrief& brief);

// One row (kPartShared) when a plan with CHANNELS REPEAT has tracks that share a channel.
std::vector<PlanPart> sharedChannelRows(const mgl::Document& plan);

// For notes below the range of a track: which INSTRUMENT the chosen tuning needs there; empty when that is not the reason.
std::string lowNotesHint(const mgl::Document& plan, const std::string& trackName, const PlanBrief& brief);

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
