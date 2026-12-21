# Research: Genre catalogue blocks and energy entry (MG-2964)

## R1 Block boundaries
- Decision: historical = the 10 profiles with `historical` set, first; MG-250 = indices 10..51 (not historical, no bands);
  MG-635 = indices 52..56 (pop, rock, lofi_hiphop, rnb, trap, family popular, with bands); MG-3743 = 57..58
  (industrial_metal, metal). Rationale: the source order of genre_profiles.cpp and the MG-635 check (52 earlier profiles).

## R2 Track to role
- Decision: the song engine names a track after the role's name, or the role name when empty (song.cpp); the check maps
  tracks to role specs by that name. A name used by two roles is skipped and counted.

## R3 Section of a note
- Decision: the section whose [start, end) holds start + 60 ticks (1/8 beat at 480 per quarter); a note after the last
  section counts for the last section.

## Implementation notes
(Filled after the first run.)
