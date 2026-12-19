#pragma once
// MG-1647: the explanation of the MG-225 melodic expectancy of each note of one melody. Every scored note names exactly
// the model's inputs (gen::expect::kExpectancyInputNames, read through gen::expect::ExpectancyInputs), the four parts of
// the score and the total; nothing the model does not read (loudness, length, instrument, channel, other tracks) can
// appear or change the result. Model estimate, not a perceptual measurement. Read-only, deterministic, Qt-free.
// Contract: specs/1647-mg-1647-studio-song-cli-musician-guard/contracts/melody-expectancy.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/melodic_expectation.h"

namespace mg::analysis {

inline constexpr const char* kMelodyExpectancySchema = "mg.studio.melody_expectancy/1";

// The track a melody is read from: `requested` when given (it must be a pitched, non-drum track), else the first lead-role
// track, else the first pitched track that is not drums or percussion. Error code melody.track.
Result<int> melodyTrack(const Composition& c, std::optional<int> requested = std::nullopt);
// The melody of one track: the highest note at each start time, in time order.
std::vector<Note> melodyLine(const Track& t);

struct ExpectancyNoteExplanation {
    std::size_t index = 0;  // position in the melody, from 0 (the first scored note is index 1)
    Note note;
    gen::expect::ExpectancyInputs inputs;
    gen::expect::ExpectancyBreakdown parts;
};

struct ExpectancyExplanation {
    int track = -1;
    std::string trackName;
    std::size_t melodyNotes = 0;
    std::vector<ExpectancyNoteExplanation> notes;  // every note after the first
};

Result<ExpectancyExplanation> explainExpectancy(const Composition& c, std::optional<int> track = std::nullopt);
// The inputs of one note as JSON: exactly the model's input names; an absent input is null.
Json expectancyInputsJson(const gen::expect::ExpectancyInputs& in);
// {schema, track, track_name, model_inputs, melody_notes, scored, notes[...], outcome explained|too_short, note}.
Json expectancyExplanationJson(const Composition& c, const ExpectancyExplanation& e);

}  // namespace mg::analysis
