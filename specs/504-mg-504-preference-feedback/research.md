# Research: MG-504 Preference feedback

Sources: S892 (new, Christiano et al. 2017: human pairwise comparisons of short segments as feedback), S039
(registered, Bradley & Terry 1952: paired-comparison model), S310 (registered, Amershi et al.: granular feedback,
global controls).

## Decision: pairwise choices, not ratings
- Rationale: S892 shows people can give useful feedback by choosing the better of two short segments, needing little
  effort per judgement; auditioning two alternatives of a part is exactly such a comparison. Ties are allowed ("no
  preference").
- Alternatives: 1-5 star ratings (rejected: absolute scales drift and are harder to give consistently); thumbs up/down
  per candidate (rejected: loses the comparison).

## Decision: the existing local Bradley-Terry model with its sufficiency label
- Rationale: S039 model already implemented and tested (MG-283); its sufficiency rule prevents presenting a few choices
  as a learned preference.

## Decision: reset by a marker, not deletion of music
- Rationale: acceptance requires music to survive; the reset record retires choices while candidates stay. Honest notice
  that earlier choices remain in history (S310: global controls with clear consequences).
