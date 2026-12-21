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
First run: 28 failures, all on the theme track (lead, or guitar in breakbeat) of 17 profiles: the theme recurrence
(song.cpp, recurTheme over the theme sections) places the theme in intros and breakdowns below the track's minimum energy.
Decision R4: a declared, bounded exemption recomputed from the song engine's theme-section rule; songs unchanged.
Final run: 59 profiles in 4 blocks; 70 thresholded roles, 0 never reached, 0 shared names; 19 theme statements below
threshold (declared); MG-635 minimum descriptor distances pop 5, rock 5, lofi_hiphop 7, rnb 7, trap 6; 6 planted faults
rejected. Follow-up for the lead: should theme statements honour the threshold (would change most default songs, a new
id)?
