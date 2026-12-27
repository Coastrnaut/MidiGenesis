# Data Model: MG-2277

| Entity | Fields | Rules |
|---|---|---|
| NotationCorrection | `key` optional (tonic, scale); `meter` optional (numerator, denominator) | tonic 0..11; scale known to the theory library; numerator 1..64; denominator a power of two <= 64 dividing 4 x PPQ |
| CorrectionOutcome | `applied`, `changed`, `code`, `reason`, `changes` | refused: applied=false, code in {notation.bad_key, notation.bad_meter, notation.would_move}, one sentence, song unchanged; accepted unchanged: applied=true, changed=false, "nothing was changed"; accepted changed: plain change lines |

State: song before -> (correction) -> song after (accepted) or song before (refused). No stored state.
Assumed key: a song whose key is not declared becomes declared when a key is set (counts as a change).
