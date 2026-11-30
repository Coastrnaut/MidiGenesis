# Data model: MG-261

Family `voice`, category harmony, version 1, kind descriptor for all six.

Sonority stream: T = sorted distinct start ticks of pitched notes with duration > 0; S(t) = sorted distinct
pitches of pitched notes with start <= t < end. Transition = consecutive (S(t_k), S(t_k+1)) with S different.

| id | raw | units | normalized | unknown when | overlap | confidence |
|---|---|---|---|---|---|---|
| voice.assignment_cost | mean minimal pc assignment cost over transitions where both sonorities have >= 2 pitch classes | semitones per transition | min(1, raw/12) | no such transition | shared-input: harmony.voice_leading_smoothness | min(1, n/32) |
| voice.outer_contrary_motion | transitions (both >= 2 pitches) with bass and soprano both moving in opposite directions / those with both moving | share | raw | no transition with both outer voices moving | independent | min(1, n/32) |
| voice.crossing_rate | crossing observations / observations (track pairs ordered by median, both sounding at an onset) | share | raw | no observation | shared-input: arrangement.register_collisions | min(1, n/64) |
| voice.spacing_wide_rate | sonorities (>= 3 pitches, every onset) with an adjacent gap > 12 above the lowest pitch / such sonorities | share | raw | no sonority with >= 3 pitches | independent | min(1, n/32) |
| voice.unresolved_tendency | unresolved tendency tones / tendency tones with a following note (per-track skyline) | share | raw | no tendency tone with a following note | shared-input: harmony.accented_nct_resolution | min(1, n/16) |
| voice.parallel_perfect_rate | parallel perfect voice-pair transitions / voice-pair transitions with both voices moving (equal-size sonorities) | share | raw | no such voice-pair transition | independent | min(1, n/32) |

StyleTarget { style, metricId, low, high, rationale } — advisory range on the normalized value.
TargetFit { Unknown, Below, Within, Above }.
Style source: explicit argument or metadata `analysis.style`.
