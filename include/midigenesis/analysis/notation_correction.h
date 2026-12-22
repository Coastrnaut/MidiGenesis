#pragma once
// MG-2277 (extends MG-017): correct an imported song's notation (its opening key and opening meter) before it is opened,
// without changing its timing. Notes, tempo changes and chord events are never touched; later meter changes, key changes
// and sections keep their time positions and are re-anchored to the bar that starts there. A correction that would move
// any of them, or an invalid key or meter, is refused and the song is left unchanged. Nothing runs unless a caller applies
// a correction. Contract: specs/2277-mg-2277-extends-mg-017-import-and-normalization/contracts/notation-correction.md.
// Qt-free.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::analysis {

struct NotationMeter {
    int numerator = 4;
    int denominator = 4;
};

struct NotationCorrection {
    std::optional<KeySignature> key;     // tonic 0..11, a scale known to the theory library
    std::optional<NotationMeter> meter;  // numerator 1..64, denominator a power of two up to 64 dividing 4 x PPQ
};

struct CorrectionOutcome {
    bool applied = false;   // the song now carries the correction (also when nothing needed changing)
    bool changed = false;   // false when the song already had this notation
    std::string code;       // empty, notation.bad_key, notation.bad_meter or notation.would_move
    std::string reason;     // one plain sentence when refused
    std::vector<std::string> changes;  // plain lines: what changed and what was re-anchored
};

CorrectionOutcome correctNotation(Composition& song, const NotationCorrection& correction);

}  // namespace mg::analysis
