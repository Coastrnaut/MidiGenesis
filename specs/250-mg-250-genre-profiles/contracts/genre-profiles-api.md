# Contract: genre profile API (`midigenesis/generators/genre_profiles.h`, Qt-free)

```cpp
namespace mg::gen {
struct GenreProfile {
    GenrePreset preset;
    std::string family;
    int meterNumerator = 4, meterDenominator = 4;
    std::string rhythmicFeel, harmonicTendency, sources;
    bool historical = false;
};
const std::vector<GenreProfile>& genreProfiles();            // historical (10) then new (>= 40)
Result<GenreProfile> findGenreProfile(const std::string& id); // fails "song.unknown_preset"
const std::vector<std::string>& genreFamilies();             // 7 families
std::vector<std::string> genreDescriptor(const GenreProfile& p);   // 12 fields
int descriptorHamming(const GenreProfile& a, const GenreProfile& b);
ComposeRequest profileRequest(const GenreProfile& p, std::uint64_t seed);
}
```

Behaviour changes elsewhere: `findPreset(id)` also resolves new profile ids (so `composeSong`, CLI `--preset`, AI
plan validation and campaign jobs accept them). `genrePresets()` is unchanged (10 entries).
