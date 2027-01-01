#pragma once
// MG-3327: labels several previews of a song against one of them: reference, identical, changed, silent or unavailable.
// "identical" means the same notes and no heard difference; "changed" means that anything heard differs, and changed_in names it.
// No score or metric takes part. Contract: specs/3327-mg-3327-full-review-group-draft-05c/contracts/preview-outcomes.md. Qt-free.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/engine_swap.h"

namespace mg::orch {

struct EngineRow {  // one part of a plan
    std::string track;
    std::string declared;                // the engine named by the plan; empty = none (written notes)
    std::vector<gen::EngineSwap> swaps;  // the bars another engine played, or that are silent; empty = the declared engine played
};

// What a MIDI file holds that the song model does not keep.
struct FileEvents {
    std::vector<std::string> texts;  // names, texts, lyrics, markers and the other events that are not heard
    std::vector<std::string> sysex;  // system exclusive messages; heard, counted as controllers
};

struct PreviewInput {
    std::string name;
    std::string kind;  // plan or midi
    std::optional<Composition> song;
    std::optional<Error> refusal;  // why there is no song
    std::vector<EngineRow> engines;
    std::optional<FileEvents> file;
};

struct PreviewRow {
    std::string name, kind, label;
    std::optional<Error> refusal;
    std::size_t notes = 0;               // heard notes
    std::optional<int> group;            // number of its distinct output, from 1 in input order; none when silent or unavailable
    std::vector<std::string> changedIn;  // notes, tempo, programs, controllers; against the reference
    bool metadataDiffers = false;        // against the reference; not heard
    std::vector<EngineRow> engines;
};

struct OutcomeReport {
    std::uint64_t seed = 1;
    std::optional<std::size_t> reference;  // index of the first preview with notes
    std::vector<PreviewRow> previews;
    int distinctOutputs = 0;
    bool insufficient = false;  // fewer than two previews are neither unavailable nor silent
};

OutcomeReport labelPreviews(const std::vector<PreviewInput>& inputs, std::uint64_t seed);
Json toJson(const OutcomeReport& r);  // mg.preview.outcomes/1, with one line per preview in `text`

}  // namespace mg::orch
