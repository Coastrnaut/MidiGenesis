# Data model: MG-1073 (view state only; nothing stored)

## VariantRowView
variant, seed, state (words), candidate (short hash), duplicate ("distinct" | "duplicate of variant N" |
"distinctness unknown" | "" for not stored), difference ("+A -R ~M notes, bars F-T" | "" for not stored).

## JobSummary
"D distinct of S stored" (+ ", U unknown" when U > 0).

## ProviderState
Available | Unavailable(reason) | ConsentDenied(reason "consent denied"); ignored for the native engine.
Transitions only by the host (state) or by the person (offline action).

## AbAuditionState
startBar (>= 1), active side, state playing | stopped | cleared, lastReleaseCount, lastRefusal (text).
stopped -play-> playing -switch-> playing (other side) -stop-> stopped -cancel-> cleared -load-> stopped.
