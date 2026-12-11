# Research: MG-1067

1. **Meter source of truth.** Decision: the source's time map (single meter). Rationale: AC02 "no unsupported
   conversion"; the composer cannot know how to re-bar a 7/8 idea into 4/4.
2. **x/8 drums.** Decision: the MG-1065 additive unit (default groupings 2+3, 2+2+3, 2+2+2+3). Alternative: the 4/4
   grid engine (rejected: its kick lands by modulo, not on the grouping - MG-1065 audit).
3. **Pickup representation.** Decision: a declared length at the end of the source's bar 8 plus a policy. Alternative:
   notes before tick 0 (rejected: ticks are non-negative in the score model).
4. **Cancel and deadline.** Decision: cooperative checks between steps with the existing `jobs::CancelToken` and an
   injectable millisecond clock; errors, never partial results. Alternative: return the part made so far (rejected:
   AC05 "no accepted partial").
5. **Note limit.** Decision: 200000 notes default, counted on the finished song.
