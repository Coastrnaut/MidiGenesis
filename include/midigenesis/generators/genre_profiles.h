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

struct GenreProfile {
    GenrePreset preset;
    std::string family;            // electronic, acoustic, jazz, classical, ambient, experimental, popular
    int meterNumerator = 4, meterDenominator = 4;
    std::string rhythmicFeel;      // documented groove / metric feel
    std::string harmonicTendency;  // documented harmonic language
    std::string sources;           // research register ids and/or "general practice convention"
    bool historical = false;       // true for the 10 MG-060 presets (unchanged)
};

// Historical presets first (MG-060 order, identical parameters), then the new profiles.
const std::vector<GenreProfile>& genreProfiles();
// Fails with "song.unknown_preset" for an unknown id.
Result<GenreProfile> findGenreProfile(const std::string& id);
const std::vector<std::string>& genreFamilies();

// 12 categorical descriptor fields used for the distinctness check (see specs/250-mg-250-genre-profiles/data-model.md):
// family, metre, tempo band, groove@amount, grammar, key mode, bars per chord, form signature, role set,
// drum engine, bass engine, melodic engine.
std::vector<std::string> genreDescriptor(const GenreProfile& p);
int descriptorHamming(const GenreProfile& a, const GenreProfile& b);

// A compose request for the profile: preset id, default tempo, the profile's metre and the seed.
ComposeRequest profileRequest(const GenreProfile& p, std::uint64_t seed);

}  // namespace mg::gen
