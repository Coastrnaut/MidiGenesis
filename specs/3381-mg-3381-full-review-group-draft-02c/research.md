# Research: MG-3381

- **Decision**: keep a bare tonic's key major; add provenance only. **Rationale**: the ai.h grammar documents "bare tonic: a note with no mode word is a MAJOR key", and changing the value would change seeded songs from every bare-tonic prompt. The draft allows "a default or unknown mode". **Alternatives**: use the preset's default mode (changes output, rejected); leave the mode empty (every reader of `c.key->scale` would need a fallback, rejected).
- **Decision**: AC-2 is proven, not built. **Rationale**: `planFromConstraints` sets `p.key = c.key.value_or(preset.defaultKey)` (src/ai/ai.cpp), so a stated key always wins; a test over every preset pins it. **Alternatives**: none needed.
- **Decision**: no other route prints its own key line (grep of `keyResolution` finds only src/ai/ai.cpp and src/cli/main.cpp's `--key` override line, which keeps its text). **Rationale**: one shared announcement.
- **Decision**: byte-identity oracle = plan the same compiled prompt with `modeStated` flipped and compare plan JSON and MIDI bytes. **Rationale**: no old binary needed in the test; proves the flag is provenance only.
