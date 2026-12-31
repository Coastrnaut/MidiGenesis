#pragma once
// MG-877 cadence checker entry point for theory definitions version 2 (contracts/theory-definitions-v2.md V13). It runs
// the unchanged MG-753 checker (checkers_harmony.h, frozen in the MG-756 seam code map) with the MG-885 version 2
// quantisation guard; for declared performed input it first applies pre/1 to a copy of every pitched track (channel 10
// and Drums / Percussion tracks are left as they are) and records `preprocessing: "pre/1"`. A performed input without
// the declared step is refused (theory.preprocessing_missing, naming the song title). Version 2 rules V5-V8 and V11 do
// not change cad.type; sep/1 in the realised-notes scope is MG-890. Pure, Qt-free, no I/O.
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/theory/checkers.h"
#include "midigenesis/theory/checkers_harmony.h"

namespace mg::theory {

struct CadenceV2Options {
    CadenceOptions base;  // its quantisationGuard is set to V2
    CheckInput input = CheckInput::Score;
    std::string preprocessing;  // "" or "pre/1"
};

struct CadenceV2Result {
    CadenceResult result;
    std::string preprocessing;   // "pre/1" when applied
    std::size_t offGridNotes = 0;  // different onset ticks per track at which a note still starts off the grid (diagnostic through the guard)
};

// Errors: theory.preprocessing_missing, theory.notes_invalid (unknown step), and the errors of checkCadences.
Result<CadenceV2Result> checkCadencesDefinitionsV2(const Composition& c, const CadenceV2Options& o = {});
// The MG-753 cadence result JSON plus definitions_version 2, definitions_sha256 (version 2) and, when applied,
// preprocessing "pre/1" with off_grid_notes_after_pre1.
Json toJson(const CadenceV2Result& r);

}  // namespace mg::theory
