# Research: MG-3664

## R1: Which songs
- Decision: the most different delivered songs, by farthest-point selection over recorded facts.
- Rationale: the old factory's play-first list was chosen for variety; ranking by metric numbers would present guards as quality, which the owner's rules forbid.
- Alternatives: top-N by a judge score (rejected for that reason); random choice (rejected: not reproducible, and it gives less variety).

## R2: Distance
- Decision: min(1, |tempo difference| / 40) plus one point for each differing category (family, metre, scale, feel); a missing value is its own category, "unknown".
- Rationale: simple, explainable in one sentence, and bounded so that tempo cannot dominate.

## R3: Start and ties
- Decision: start from the delivered song with the lowest cell; break ties by the lower cell.
- Rationale: deterministic, and matches "starting from the first delivered song" in the parity gap G-5.

## R4: Earlier picks
- Decision: move everything in `0 Play first` except `earlier picks` into `earlier picks/K` (K = number of existing numbered folders + 1).
- Rationale: nothing a person may have listened to is lost; re-running is safe.

## R5: MIDI file
- Decision: the first `.mid` file of the latest `midi` step whose bytes on disk match the recorded hash (`after`); otherwise skip with reason `midi`.
- Rationale: picks must play exactly the recorded song; the record check already proves the files match.
