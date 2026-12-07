#pragma once
// MG-919 (Round 7 G3): the E59 trivial-generator controls (scripts/experiments/e59/analysis.py shape, triad,
// make_control and write_smf) for `studio lab control`. A control copies a realised song's length (whole bars), first
// tempo and first metre and writes one format-0 SMF track (PPQ 480, C major) of a constant chord, a diatonic arpeggio
// loop or uniform random notes, drawn from the core RandomStream seeded with the control's seed. Qt-free; contract
// specs/919-mg-919-studio-lab-control-and-perturb/contracts/lab-inputs-cli.md.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/midi/smf_doc.h"

namespace mg::gen::lab {

enum class ControlKind { Constant, Arpeggio, Random };  // constant is E59's "chord"
std::optional<ControlKind> controlKindFromName(const std::string& name);  // constant, arpeggio, random
const char* controlKindName(ControlKind k);

struct ControlShape {
    std::int64_t tempoUsec = 500000;
    int num = 4, den = 4;
    double quarters = 0.0;  // the song's last note end rounded up to whole bars, in quarter notes
    double bars = 0.0;      // quarters / bar length in quarters
};
// e59 shape(): from the song's notes, tempo map and metre map (defaults 500000 us and 4/4).
ControlShape controlShape(const midi::doc::Doc& song);

// e59 make_control(): refused (lab.control.metre) for a metre with numerator 0 or a denominator above 1920, where the
// Python divides by zero.
Result<std::vector<midi::doc::ControlNote>> controlNotes(ControlKind kind, const ControlShape& shape, std::uint64_t seed);

// The SMF bytes of one control (writeControl of controlNotes).
Result<std::vector<std::uint8_t>> controlSmf(ControlKind kind, const ControlShape& shape, std::uint64_t seed);

}  // namespace mg::gen::lab
