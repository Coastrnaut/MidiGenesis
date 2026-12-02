#pragma once
// Score validation (MG-012 policies, MG-018 diagnostics, MG-077 hard gate building block).
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg {

enum class Severity { Info, Warning, Error };

struct Diagnostic {
    Severity severity = Severity::Error;
    std::string code;
    std::string message;
    StableId trackId = 0;
    StableId noteId = 0;
    Tick tick = -1;
};

struct ValidationOptions {
    OverlapPolicy overlap = OverlapPolicy::Allow;  // same-pitch overlap on one track
    std::size_t maxEvents = 2'000'000;
    Tick maxDuration = Tick(1) << 36;
    bool requirePercussionChannel = true;  // drum roles must use channel 9
    int maxTracksPerChannel = 4;            // channel collisions beyond this are flagged
    bool errorsOnly = false;                // MG-551 follow-up: report only Error diagnostics (same errors, same order)
};

std::vector<Diagnostic> validateComposition(const Composition& c, const ValidationOptions& opt = {});
bool hasErrors(const std::vector<Diagnostic>& d);
std::string formatDiagnostics(const std::vector<Diagnostic>& d);

// Applies an overlap policy to a single track. Reject -> returns error if overlaps exist.
Status applyOverlapPolicy(Track& t, OverlapPolicy p);

// Assigns channels to tracks: drums -> 9, melodic tracks -> 0..15 except 9, explicit error when exhausted.
Status assignChannels(Composition& c);

}  // namespace mg
