# Research: MG-3009

## R1 How the pickup is reassigned
Decision: with `PickupRule::LeadsInto`, a note that is part of a pickup into bar b (MG-1160 rule in `pickupsInto`: it starts in the last beat before b, the track has nothing earlier in bar b-1, and it has a note on b's bar line; drums excluded) is mapped by `plan.shift(b)` instead of `plan.shift(bar of its onset)`. The same goes for copies: in duplicate, a pickup into the copied range's first bar is copied, and a pickup into bar e (the following section) moves with the tail.
Rationale: one rule ("a pickup belongs to the bar it leads into") gives both "pickup kept" and "return point kept". Alternative considered: special-casing only the moved section. Rejected because it leaves the return point stranded.

## R2 Uniform-meter region
Decision: when the rule applies, the edited region starts one bar earlier (s-1 and, for a forward move, also e-1 is inside it), so `Mapper::barOf` can place the pickup. If bar s-1 has another length, the existing `section.meter_varies` refusal applies.
Alternative considered: mapping pickups by absolute ticks. Rejected because it breaks the one-length assumption the mapper uses.

## R3 Bar 1
Decision: a pickup whose target position would fall before tick 0 is dropped from the result. The notice says "N pickup notes into '<label>' cannot go before bar 1 and are left out".

## R4 Audition controller
Decision: the shell creates `refrainAb_` (an AbAuditionController on the same transport) and calls `setBeforeLoad` on it, findingAb_ and the Compare dock's controller so that each cancels the others (the existing MG-3794 pattern, extended to three). Side labels are "now" and "after the edit". Start bar = the first chorus of the preview minus one (not below 0), looping the chorus bars.
Alternative considered: reusing findingAb_. Rejected because it would unload a finding pair the person set up.

## R5 Refrain choice
Decision: the first section in start-bar order of the preview whose `type` is "chorus", or whose label is "refrain" (case-insensitive).
