#pragma once
// MG-250 genre profile catalog (Qt-free): the 10 historical MG-060 presets followed by new documented profiles.
// Each profile is a composable GenrePreset plus family, metre and documentation of rhythmic feel and harmonic
// tendency. Descriptions are generic stylistic conventions: no artist, work or recording is named or imitated,
// and no profile claims stylistic authenticity.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/generators/song.h"

namespace mg::gen {

// MG-635 calibrated metric band: the normalized value range of one catalogued metric that the profile's own songs
// (compose seeds 1..8, default request) fall in, widened by 0.05 and clamped to 0..1. A convention description,
// never a quality judgement. `basis` names the seeds and any register source.
struct GenreBand {
    std::string metricId;
    double low = 0.0, high = 1.0;
    std::string basis;
};

struct GenreProfile {
    GenrePreset preset;
    std::string family;            // electronic, acoustic, jazz, classical, ambient, experimental, popular
    int meterNumerator = 4, meterDenominator = 4;
    std::string rhythmicFeel;      // documented groove / metric feel
    std::string harmonicTendency;  // documented harmonic language
    std::string sources;           // research register ids and/or "general practice convention"
    bool historical = false;       // true for the 10 MG-060 presets (unchanged)
    std::vector<GenreBand> bands;  // MG-635: calibrated bands (empty for the profiles before MG-635)
};

// Historical presets first (MG-060 order, identical parameters), then the new profiles.
const std::vector<GenreProfile>& genreProfiles();
// Fails with "song.unknown_preset" for an unknown id.
Result<GenreProfile> findGenreProfile(const std::string& id);
// MG-4135: the program's style list, the ids of genreProfiles() in their order (the ten historical presets first). The
// brief's genre check, the command line's brief option, the studio's brief list and the song flow's "available" read it.
const std::vector<std::string>& genreProfileIds();
const std::vector<std::string>& genreFamilies();

// 12 categorical descriptor fields used for the distinctness check (see specs/250-mg-250-genre-profiles/data-model.md):
// family, metre, tempo band, groove@amount, grammar, key mode, bars per chord, form signature, role set,
// drum engine, bass engine, melodic engine.
std::vector<std::string> genreDescriptor(const GenreProfile& p);
int descriptorHamming(const GenreProfile& a, const GenreProfile& b);

// A compose request for the profile: preset id, default tempo, the profile's metre and the seed.
ComposeRequest profileRequest(const GenreProfile& p, std::uint64_t seed);

}  // namespace mg::gen
