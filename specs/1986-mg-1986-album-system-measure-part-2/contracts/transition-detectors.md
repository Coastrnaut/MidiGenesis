# Transition design doc (MG-1986): note-level detector rules

Each rule reads notes only. A detection confirms that the device is present in the window; it is not a quality
judgement, and no score uses it as a target.

**Boundaries**: every section start after the first section (in start-bar order; sections with no bars skipped). The
song end is not a boundary. **Window**: the last bar before the boundary bar. **Window before**: the bar before the
window. Bars follow the song's time map.

1. **Thinning**. Sounding tracks = tracks with at least one note (duration > 0) overlapping the bar. Onsets = notes
   starting inside the bar. Thinning is present when the window has fewer sounding tracks or fewer onsets than the
   window before. When the window is the song's first bar there is no window before: not evaluated, reason
   `no_window_before`. Percussion counts.
2. **Sweep**. For each pitched track (not channel 10, not a drums or percussion role), take its top line inside the
   window: the highest pitch at each onset, in onset order. A sweep is present when the top line has a run of at least
   **3** consecutive onsets whose pitches all rise (each step > 0) or all fall (each step < 0), and the run lasts at
   least **1 beat** from its first onset to its last onset. Evidence: track, direction, notes and beats of the longest
   run (ties: the earliest; track order breaks ties between tracks).
3. **Ramp**. Divide the window into beats; keep beats that hold at least one onset (all tracks). With at least **3**
   such beats, a velocity ramp is present when the mean onset velocity per beat never falls from beat to beat and the
   last is greater than the first; a density ramp likewise for the onset count per beat. Velocity is checked first;
   evidence lists the per-beat values of the kind found.

**Schemas**: song `mg.transitions/1`, album `mg.album_transitions/1`; canonical JSON (sorted keys), byte-identical on
rerun.
