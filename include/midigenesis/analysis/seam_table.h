#pragma once
// MG-921 (Round 7 G4): E17's per-boundary seam rows and realisation checks for one realised (plan, seed, engine mode),
// ported from scripts/experiments/e17/analysis.py `realise`, `boundary_rows`, `density`, `bar_of` and `seed_values`.
// The caller realises the plan (unhumanised: the MGL route never humanises and applies no groove) and hands over the
// scored song and the default user realisation of the same plan, seed and mode; everything else (the SMF bytes and
// their density cross-check, the seam report of both songs, the note-identity check, the registry metrics, the MG-766
// check) is computed here. Qt-free.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kSeamTableSchema = "mg.seam_table/1";
// E17 NO_MG766_CHECK (chore C14): the reason mg766_differs is null, never false, on a build without a transition-off
// engine mode and without transition_counts in the analysis output.
inline constexpr const char* kSeamTableNoMg766Check = "no transition-off mode and no transition_counts on this build";

struct SeamTableRealisation {
    std::uint64_t seed = 1;
    std::string engineMode = "default";  // "default" | "boundary-aware"
    const Composition* scored = nullptr;       // the unhumanised realisation that is scored
    const Composition* userDefault = nullptr;  // the default user realisation (identity check, scope diagnostic)
    std::vector<std::string> warnings;         // realisation warnings (engine fallbacks), as the studio prints them
    bool humanizeOff = true;                   // the realisation applied no humanisation
    int groove = 0;                            // the groove amount the realisation applied
};

// One E17 record: seed, engine_mode, realisation, smf_sha256, assert_ok, notes_sha256, smf_notes_match, identity_same,
// identity_check, overlap_rewrites, scope, default_scope, sep1, boundaries (rows), metrics, transition_counts (null),
// track_notes, transition_fallback, density_problems, mg766_differs (null), mg766_reason, summary (seed_values).
// MG-3083: each row also shows "bar" (first bar of the next section, from 1) and "cadence" (PAC, IAC, HC, PC, DC, or
// "undefined" when the section ends without a cadence or none can be read; never "none" and never empty).
Json seamTableRecord(const SeamTableRealisation& r);

}  // namespace mg::analysis
